#include "RedDecision.h"
bool RedIsRecfile = false;
bool RedTiming = true;
double RedFiredist[MAX_MISSILE_NUM];
int RedEnemyMissilenumber;
bool rl_flag = false;
ofstream RedOutMemeoryData;
using Eigen::MatrixXd;
using Eigen::VectorXd;
int redTarNum_1 = 2; // 目标一
int redTarNum_2 = 3; // 目标二
int tar_num = 1;	 // 总目标数

RedAirplaneUnit::~RedAirplaneUnit()
{
	if (RedIsRecfile == true)
	{
		if (RedOutMemeoryData.is_open())
		{
			RedOutMemeoryData.close();
		}
	}
}

void RedGlobalInit()
{
	RedTiming = false;
	RedEnemyMissilenumber = 0;
	memset(RedFiredist, 0, MAX_MISSILE_NUM);
}

void RedAirplaneUnit::RedResetData()
{
	RedOutData.Reset();
	sVs.Reset();
	eVs.Reset();
	mVs.Reset();
	dVs.Reset();
	aVs.Reset();
	frVs1.Reset();
	frVs2.Reset();
	rVs.Reset();
}

void RedAirplaneUnit::RedGetInitData(const RedDecInit &RedInData)
{
	if (RedIsRecfile)
	{
		memcpy(&RedInitData, &RedInData, sizeof(RedDecInit));
	}
}

void RedAirplaneUnit::RedGetInputData(/*DecInput& RedInData,*/ PlaneState_S *p, int num)
{
	int RedPlaneindex = num;
	RedDataProcess.RedTime = p[RedPlaneindex]._battleTime;
	RedInData.uavInput.planeNum = p[RedPlaneindex]._planeID;
	RedInData.uavInput.mIsCrash = !p[RedPlaneindex]._isAlive; // 添加高度超限判定
	RedInData.uavInput.mYawRad = Angle_Range_conversion(p[RedPlaneindex]._yaw);
	RedInData.uavInput.mYaw = p[RedPlaneindex]._yaw;
	RedInData.uavInput.mRollRad = Angle_Range_conversion(p[RedPlaneindex]._roll);
	RedInData.uavInput.mPitchRad = Angle_Range_conversion(p[RedPlaneindex]._pitch);
	RedInData.uavInput.mVE = p[RedPlaneindex]._velocity_east;
	RedInData.uavInput.mVN = p[RedPlaneindex]._velocity_north;
	RedInData.uavInput.mVS = -p[RedPlaneindex]._velocity_downward;
	RedInData.uavInput.mTAS = p[RedPlaneindex].TAS;
	RedInData.uavInput.mLongitude = p[RedPlaneindex]._longitude;
	RedInData.uavInput.mLatitude = p[RedPlaneindex]._latitude;
	RedInData.uavInput.mAltitude = p[RedPlaneindex]._altitude;
	RedInData.uavInput.battlefieldtime = p[RedPlaneindex]._battleTime;
	// RedInData.uavInput.TarIsAlive = p[redTarNum]._isAlive;

	// 全局态势下存活敌机数量
	RedInData.uavInput.tAliveCnt = 0;
	if (p[redTarNum_1]._isAlive)
	{
		RedInData.uavInput.tAliveCnt += 1;
	}

	// 如果飞机已经坠毁，则填充“死亡状态”观测数据并提前返回
	if (RedInData.uavInput.mIsCrash)
	{
		// 2. 动态信息清零：坠毁的飞机没有速度
		RedInData.uavInput.mVE = 0.0;
		RedInData.uavInput.mVN = 0.0;
		RedInData.uavInput.mVS = 0.0;
		RedInData.uavInput.mTAS = 0.0;

		// 3. 传感器信息清零：坠毁的飞机无法进行探测
		RedInData.radarInput.targetCnt = 0;
		RedInData.radarInput.warnCnt = 0;
		RedInData.electronicMissileInput.MisslesWarnCnt = 0;

		// 4. 清空所有复杂输入，防止旧的“存活时”的数据污染观测空间
		// 对于友方信息，坠毁的飞机无法感知，也应清空
		memset(&RedInData.uavFriInput, 0, sizeof(RedInData.uavFriInput));
		// 对于所有目标信息，全部清空
		memset(&RedInData.targetInput, 0, sizeof(RedInData.targetInput));
		// 对于所有本机导弹信息，全部设为非存活
		for (int i = 0; i < Max_Missile_Count; ++i)
		{
			RedInData.missileInput.misIsLive[i] = false;
			RedInData.missileInput.misIsOpenEye[i] = false;
			RedInData.missileInput.targetID[i] = -1;
		}
		// 对于所有电子告警信息，全部清空
		memset(&RedInData.electronicPlaneInput, 0, sizeof(RedInData.electronicPlaneInput));
		memset(&RedInData.electronicMissileInput.hTargetAngle, 0, sizeof(RedInData.electronicMissileInput.hTargetAngle));

		// 5. 冻结位置和部分姿态信息，这本身也是一种有用的状态信息
		// 位置停留在坠毁地点
		RedInData.uavInput.mLongitude = p[RedPlaneindex]._longitude;
		RedInData.uavInput.mLatitude = p[RedPlaneindex]._latitude;
		RedInData.uavInput.mAltitude = p[RedPlaneindex]._altitude;
		// 姿态可以固定为零或者坠毁时的最终姿态，这里我们固定一部分
		RedInData.uavInput.mYawRad = Angle_Range_conversion(p[RedPlaneindex]._yaw);
		RedInData.uavInput.mYaw = p[RedPlaneindex]._yaw;
		RedInData.uavInput.mRollRad = 0.0;	// 坠毁后无翻滚
		RedInData.uavInput.mPitchRad = 0.0; // 坠毁后无俯仰

		// 6. 填充时间戳等基础信息
		RedInData.uavInput.planeNum = p[RedPlaneindex]._planeID;
		RedInData.uavInput.battlefieldtime = p[RedPlaneindex]._battleTime;

		// 7. 提前返回，不再执行后续针对“存活”飞机的复杂逻辑
		return;
	}

	// 友方信息输入（经纬高+航向）
	int friNum = (num == 0) ? 1 : 0;
	RedInData.uavFriInput.isAlive = p[friNum]._isAlive;
	if (p[friNum]._isAlive)
	{
		RedInData.uavFriInput.Longitude = p[friNum]._longitude;
		RedInData.uavFriInput.Latitude = p[friNum]._latitude;
		RedInData.uavFriInput.Altitude = p[friNum]._altitude;
		RedInData.uavFriInput.Yaw = p[friNum]._yaw;
		RedInData.uavFriInput.distance_friend = DisOfTwoPoint(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude,
															  p[friNum]._longitude, p[friNum]._latitude);
		RedInData.uavFriInput.azimuth_friend = Cal_Heading_T(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude,
															 p[friNum]._longitude, p[friNum]._latitude);

		// ++++++++ 新增：填充友方探测到的目标信息 ++++++++
		int friendLivingTargetCount = 0;
		// 循环遍历友机的雷达目标列表
		for (int i = 0; i < p[friNum]._raderCaptureCount && friendLivingTargetCount < 2; ++i)
		{
			int capturedID = p[friNum]._raderCapturePlanesID[i];
			if (capturedID == 20010 || capturedID == 20011)
			{
				int tarNum = (capturedID == 20010) ? 2 : 3;
				// 关键检查：确保友机探测到的目标是存活的
				if (p[tarNum]._isAlive)
				{
					RedInData.uavFriInput.target_id[friendLivingTargetCount] = p[tarNum]._planeID;
					RedInData.uavFriInput.target_longitude[friendLivingTargetCount] = p[tarNum]._longitude;
					RedInData.uavFriInput.target_latitude[friendLivingTargetCount] = p[tarNum]._latitude;
					friendLivingTargetCount++;
				}
			}
		}
		// 设置友方探测到的存活目标总数
		RedInData.uavFriInput.target_count = friendLivingTargetCount;

		// 清理未使用的槽位
		for (int i = friendLivingTargetCount; i < 2; ++i)
		{
			RedInData.uavFriInput.target_id[i] = 0;
			RedInData.uavFriInput.target_longitude[i] = 0.0;
			RedInData.uavFriInput.target_latitude[i] = 0.0;
		}
		// ++++++++++++++++++++++++++++++++++++++++++++++
	}
	else
	{
		// 如果友机不存活，也应该清空友方信息
		memset(&RedInData.uavFriInput, 0, sizeof(RedInData.uavFriInput));
	}

	// 友方导弹状态和ID
	for (int i = 0; i < MAX_MISSILE_NUM; i++)
	{
		RedInData.uavFriInput.MissileLive = 0;
		RedInData.uavFriInput.radar_state = -1;
		if (p[friNum]._missileState[i]._missile_live == 1)
		{
			RedInData.uavFriInput.MissileLive = 1;
			RedInData.uavFriInput.radar_state = 0; // 默认未锁定
			RedInData.uavFriInput.MissileID = p[friNum]._missileState[i]._missileID;
			if (p[friNum]._missileState[i]._radar_state == 1)
			{
				RedInData.uavFriInput.radar_state = 1;
			}
			break;
		}
	}

	// 初始化一个计数器，用于统计我们找到的 *实际存活* 的目标。
	int livingTargetCount = 0;

	// 循环遍历雷达最初探测到的所有目标。
	// 我们需要检查的最大目标数是 p[blueplaneindex]._raderCaptureCount。
	// 同时，我们也要确保写入操作不会超出 targetInput 数组的边界（假设其大小为2）。
	for (int i = 0; i < p[RedPlaneindex]._raderCaptureCount && livingTargetCount < 2; ++i)
	{
		// 获取当前探测到的飞机的ID。
		int capturedID = p[RedPlaneindex]._raderCapturePlanesID[i];

		// 检查该ID是否对应已知的敌机（20010或20011）。
		if (capturedID == 20010 || capturedID == 20011)
		{
			// 根据飞机ID确定 'p' 数组的索引。
			int tarNum = (capturedID == 20010) ? 2 : 3;

			// *** 关键检查 ***
			// 在复制数据之前，验证这个目标飞机是否确实存活。
			if (p[tarNum]._isAlive)
			{
				// 如果目标存活，就填充 targetInput 数组中的下一个可用位置。
				// 我们使用 'livingTargetCount' 作为索引。
				RedInData.targetInput[livingTargetCount].tID = p[tarNum]._planeID;
				RedInData.targetInput[livingTargetCount].tVE = p[tarNum]._velocity_east;
				RedInData.targetInput[livingTargetCount].tVN = p[tarNum]._velocity_north;
				RedInData.targetInput[livingTargetCount].tVS = -p[tarNum]._velocity_downward;
				RedInData.targetInput[livingTargetCount].tYaw = p[tarNum]._yaw;
				RedInData.targetInput[livingTargetCount].tPitch = p[tarNum]._pitch;
				RedInData.targetInput[livingTargetCount].tLongitude = p[tarNum]._longitude;
				RedInData.targetInput[livingTargetCount].tLatitude = p[tarNum]._latitude;
				RedInData.targetInput[livingTargetCount].tAltitutde = p[tarNum]._altitude;

				RedInData.targetInput[livingTargetCount].RedLastEnemyLongitude = p[tarNum]._longitude;
				RedInData.targetInput[livingTargetCount].RedLastEnemyLatitude = p[tarNum]._latitude;

				// 递增存活目标的计数器，因为我们找到了一个并已添加。
				livingTargetCount++;
			}
		}
	}
	// 最后，将官方的目标数量设置为我们找到的 *存活* 目标的数量。
	RedInData.radarInput.targetCnt = livingTargetCount;

	// 红方导弹状态更新
	for (int i = 0; i < Max_Missile_Count; i++)
	{
		RedInData.missileInput.misIsLive[i] = p[RedPlaneindex]._missileState[i]._missile_live == 1 ? true : false;
		RedInData.missileInput.misIsOpenEye[i] = p[RedPlaneindex]._missileState[i]._radar_state == 1 ? true : false;
		RedInData.missileInput.targetID[i] = p[RedPlaneindex]._missileState[i]._targetID;
	}

	// 雷达告警
	// 初始化一个计数器，用于统计来自 *存活敌机* 的有效告警。
	int livingWarnCount = 0;

	// 为了代码的通用性和可扩展性，我们将潜在的威胁源（敌机索引）放入一个数组。
	const int THREAT_SOURCE_COUNT = 1; // 或直接使用 tar_num
	int enemyIndices[THREAT_SOURCE_COUNT] = {redTarNum_1};

	// 循环遍历所有潜在的威胁源。
	for (int i = 0; i < THREAT_SOURCE_COUNT; ++i)
	{
		int currentEnemyIndex = enemyIndices[i];

		// *** 关键检查 1 ***
		// 首先，也是最重要的，检查这个威胁源（敌机）是否还存活。
		// 如果敌机已经坠毁，就没必要进行后续的任何检查了。
		if (p[currentEnemyIndex]._isAlive)
		{
			// 如果敌机存活，再检查它是否正在锁定我方飞机。
			// 遍历这架存活敌机的雷达目标列表。
			// 注意：这里的循环上限应该是敌机实际的雷达捕获数。
			for (int j = 0; j < p[currentEnemyIndex]._raderCaptureCount; j++)
			{
				// *** 关键检查 2 ***
				// 判断我方飞机的ID是否在敌机的雷达目标列表中。
				if (p[currentEnemyIndex]._raderCapturePlanesID[j] == p[RedPlaneindex]._planeID)
				{
					// 确认存活的敌机正在锁定我方，这是一个有效告警。
					// 将告警信息填入电子告警输入数组的下一个可用位置。
					RedInData.electronicPlaneInput[livingWarnCount].tID = p[currentEnemyIndex]._planeID;
					RedInData.electronicPlaneInput[livingWarnCount].hTargetAngle = Cal_Heading_T(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude, p[currentEnemyIndex]._longitude, p[currentEnemyIndex]._latitude);

					// 有效告警计数器加一。
					livingWarnCount++;

					// 既然已经确认这架敌机在锁定我方，就无需再检查它的其他雷达目标了。
					// 跳出内层循环，继续检查下一个潜在的威胁源。
					break;
				}
			}
		}
	}

	// 循环结束后，livingWarnCount 就是来自存活敌机的有效告警总数。
	// 将这个准确的计数值赋给最终的输出。
	RedInData.radarInput.warnCnt = livingWarnCount;

	// 清理输入数组中所有未被使用的槽位，确保没有旧的脏数据。
	// 这个循环从最后一个有效告警的位置开始，将后面的所有位置清零。
	for (int i = livingWarnCount; i < tar_num; i++)
	{
		RedInData.electronicPlaneInput[i].tID = 0;
		RedInData.electronicPlaneInput[i].hTargetAngle = 0;
	}

	// 导弹末制导告警
	RedInData.electronicMissileInput.MisslesWarnCnt = 0;

	// 处理第一个敌机的导弹告警
	for (int j = 0; j < Max_Missile_Count; j++)
	{
		if (p[redTarNum_1]._missileState[j]._radar_state == 1 &&
			p[redTarNum_1]._missileState[j]._targetID == p[RedPlaneindex]._planeID &&
			p[redTarNum_1]._missileState[j]._missile_live == 1)
		{
			if (RedInData.electronicMissileInput.MisslesWarnCnt < Max_Missile_Count)
			{
				RedInData.electronicMissileInput.hTargetAngle[RedInData.electronicMissileInput.MisslesWarnCnt] =
					Cal_Heading_T(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude,
								  p[redTarNum_1]._missileState[j]._longitude, p[redTarNum_1]._missileState[j]._latitude);
				RedInData.electronicMissileInput.distance_to_target[RedInData.electronicMissileInput.MisslesWarnCnt] =
					DisOfTwoPoint(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude,
								  p[redTarNum_1]._missileState[j]._longitude, p[redTarNum_1]._missileState[j]._latitude);
				RedInData.electronicMissileInput.MisslesWarnCnt++;
			}
			else
			{
				break; // 达到最大告警数量时跳出循环
			}
		}
	}

	// 如果还有剩余的输入槽位，清零
	for (int i = RedInData.electronicMissileInput.MisslesWarnCnt; i < Max_Missile_Count; i++)
	{
		RedInData.electronicMissileInput.hTargetAngle[i] = 0;
	}
}

void RedAirplaneUnit::RedReInit()
{
	RedDataProcess.RedOffAxisAngle = -1;
	RedDataProcess.RedLastMode = -1;
	RedDataProcess.RedMode = -1;
	RedDataProcess.RedisLastWarn = false;
	RedDataProcess.RedcurMissleNumber = 0;
	RedDataProcess.RedMissleNumber = 0;
	RedDataProcess.RedEnemyCurMissleNumber = 0;
	RedDataProcess.RedTime = 0;
	RedDataProcess.RedTempTime = 0;
	memset(&RedDataProcess.RedFireDist, 0, sizeof(double) * MAX_MISSILE_NUM);
	RedDataProcess.RedLastEnemyLocation = {-1, -1};

	// 全局初始化
	RedGlobalInit();
	// 决策变量初始化
	RedResetData();
}

int RedAirplaneUnit::RedGetMode()
{
	if (RedInData.radarInput.targetCnt == 0) // 无定位信息（选搜索、躲避、迂回）
	{
		if (RedDataProcess.RedWarnNum == 0) // 无敌机导弹末制导告警（选搜索、迂回）
		{
			return RedSearch_Mode;
		}
		else // 有敌机导弹末制导告警（选躲避）
		{
			RedDataProcess.RedTempTime = 0;
			RedTiming = true;
			return RedEvade_Mode;
		}
	}
	else // 有定位信息（躲避、中制导、攻击、迂回）
	{
		if (RedDataProcess.RedWarnNum == 0) // 无敌机导弹末制导
		{
			if (RedDataProcess.RedMissleNumber > 0 && RedInData.missileInput.misIsLive[RedDataProcess.RedMissleNumber - 1])
			{
				if (RedInData.missileInput.misIsOpenEye[RedDataProcess.RedMissleNumber - 1])
					return RedAttack_Mode;
				else
					return RedMedium_Guidance_Mode;
			}
			else
				return RedAttack_Mode;
		}
		else // 有敌机导弹末制导，选躲避
		{
			return RedEvade_Mode;
		}
	}
}

void RedAirplaneUnit::RedSearchDec(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	int idx = -100;
	if (RedInput.uavInput.planeNum == 10010)
	{
		idx = 0;
	}
	else if (RedInput.uavInput.planeNum == 10011)
	{
		idx = 1;
	}
	if (RedDataProcess.RedLastMode != RedSearch_Mode)
	{
		sVs.Desire_Angle = angleStandardization(RedInput.uavInput.mYawRad * R_to_GR);
		sVs.done1 = 0;
		sVs.done2 = 0;
		sVs.searchState = -1;
		sVs.finish_flag = false;
	}
	if (RedDataProcess.RedWarnNum != 0) // 敌机雷达告警dataProcess.RadatWarnNum.size() != 0
	{
		sVs.Desire_Angle = RedInput.electronicPlaneInput[0].hTargetAngle; // 方位角
		sVs.searchState = 1;
		RedControlCommand.controlCmd[idx].Yaw_expect = sVs.Desire_Angle;
		RedControlCommand.controlCmd[idx].Velocity_expect = 340;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;
	}
	else
	{
		if (RedDataProcess.RedLastEnemyLocation[0] == -1 && RedDataProcess.RedLastEnemyLocation[1] == -1)
		{
			sVs.Desire_Angle = angleStandardization(RedInput.uavInput.mYawRad * R_to_GR);
			sVs.searchState = 0;
		}
		else
		{
			sVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedDataProcess.RedLastEnemyLocation[0], RedDataProcess.RedLastEnemyLocation[1]);
			sVs.searchState = 1;
		}

		RedControlCommand.controlCmd[idx].Yaw_expect = sVs.Desire_Angle;
		RedControlCommand.controlCmd[idx].Velocity_expect = 340;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;
		sVs.done2 = 1;
	}

	// RedOutData.radarCtrl.isOpen = true;
	// RedOutData.radarCtrl.radarMode == RM_Normal;
}

void RedAirplaneUnit::RedAttackDec(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	int idx = -100;
	if (RedInput.uavInput.planeNum == 10010)
	{
		idx = 0;
	}
	else if (RedInput.uavInput.planeNum == 10011)
	{
		idx = 1;
	}
	if (RedDataProcess.RedLastMode != RedAttack_Mode)
	{
		aVs.done1 = 0;
		aVs.manneuver = false;
	}
	double Expect_Heading_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
												RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); // 期望航向角
	double Yaw_Angle = radtoangle(RedInput.uavInput.mYawRad);															// 当前航向角
	double Delta_Yaw_Angle = 20;
	aVs.Desire_Angle = angleStandardization(Expect_Heading_Angle); // 期望航向角
	int a = RedInput.uavInput.planeNum;
	if (isAngleEnough(Delta_Yaw_Angle, Expect_Heading_Angle, Yaw_Angle)) // 满足航向角条件
	{
		aVs.manneuver = true;
		RedDataProcess.RedIsManeuverRight = true;
		return;
	}
	else
	{
		aVs.manneuver = false;
	}
	if (aVs.done1 == 0)
	{
		RedControlCommand.controlCmd[idx].Yaw_expect = aVs.Desire_Angle; // 给的svs
		RedControlCommand.controlCmd[idx].Velocity_expect = 400;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;
		aVs.done1 = 1;
	}
}

void RedAirplaneUnit::oneFireAndoneRelay(const RedDecInput &RedInput, RedDecOutput &RedOutput, PlaneState_S *p)
{
	if (RedDataProcess.RedLastMode != FireRelayMode)
	{
		frVs1.done1 = 0;
		frVs1.finish_flag = false;
		frVs1.Desire_Angle = 0;
		frVs1.radar_change = false;
	}

	// 设置制导机为10010
	if (p[1]._missileState[5 - p[1]._missileCount]._radar_state == 1)
	{
		frVs1.finish_flag = true;
	}
	int missileID = RedInput.uavFriInput.MissileID;

	// 制导机雷达状态和目标
	int friendID = GetRelayGuidancePlaneID(p + 1, missileID);
	friendID = 10010;
	if (friendID != -1 && !frVs1.radar_change)
	{
		SetRelayGuidanceMode(p + 1, missileID, friendID); // 设置制导机雷达状态和目标
														  // frVs1.radar_change = true;
	}
	double Azimuth = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
								   RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);
	if (radtoangle(RedInput.uavInput.mYawRad) > Azimuth) //+15
	{
		frVs1.Desire_Angle = angleStandardization(Azimuth + 30);
	}
	else //-15
	{
		frVs1.Desire_Angle = angleStandardization(Azimuth - 30);
	}
	// frVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
	//	RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); //期望航向角
	if (frVs1.done1 == 0)
	{
		RedControlCommand.controlCmd[0].Yaw_expect = frVs1.Desire_Angle;
		RedControlCommand.controlCmd[0].Velocity_expect = 300;
		RedControlCommand.controlCmd[0].Height_expect = 8000;

		frVs1.done1 = 1;
		/*RedOutput.radarCtrl.radarMode = RelayGuidance;*/
	}
}

void RedAirplaneUnit::oneFireAndoneRelay_10011(const RedDecInput &RedInput, RedDecOutput &RedOutput, PlaneState_S *p)
{
	if (RedDataProcess.RedLastMode != FireRelayMode)
	{
		frVs2.done1 = 0;
		frVs2.finish_flag = false;
		frVs2.Desire_Angle = 0;
		frVs2.radar_change = false;
	}

	// 设置制导机为10011
	if (p[0]._missileState[5 - p[0]._missileCount]._radar_state == 1)
	{
		frVs2.finish_flag = true;
	}
	int missileID = RedInput.uavFriInput.MissileID;

	// 制导机雷达状态和目标
	int friendID = GetRelayGuidancePlaneID(p, missileID);
	friendID = 10011;
	if (friendID != -1 && !frVs2.radar_change)
	{
		SetRelayGuidanceMode(p, missileID, friendID); // 设置制导机雷达状态和目标
		frVs2.radar_change = true;
	}
	double Azimuth = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
								   RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);
	if (radtoangle(RedInput.uavInput.mYawRad) > Azimuth) //+15
	{
		frVs2.Desire_Angle = angleStandardization(Azimuth + 30);
	}
	else //-15
	{
		frVs2.Desire_Angle = angleStandardization(Azimuth - 30);
	}
	// frVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
	//	RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); //期望航向角
	if (frVs2.done1 == 0)
	{
		RedControlCommand.controlCmd[0].Yaw_expect = frVs2.Desire_Angle;
		RedControlCommand.controlCmd[0].Velocity_expect = 300;
		RedControlCommand.controlCmd[0].Height_expect = 8000;

		frVs2.done1 = 1;
		/*RedOutput.radarCtrl.radarMode = RelayGuidance;*/
	}
}

void RedAirplaneUnit::RedZhanWeiDec(const RedDecInput &RedInput, RedDecOutput &RedOutput, PlaneState_S *p)
{
	if (RedDataProcess.RedLastMode != ZhanWei_Mode)
	{
		zVs.done1 = 0;
		zVs.Desire_Angle = 0;
		zVs.finish_flag = false;
	}
	// 根据时间判断占位
	float time_ratio = 0;
	float time_delta = (DisOfTwoPoint(p[0]._longitude, p[0]._latitude, p[2]._longitude, p[2]._latitude) - 80) / 340 / 2;
	time_ratio = time_delta / 18;
	zVs.Desire_Angle = time_ratio * 90;
	// zVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); //期望航向角
	if (zVs.done1 == 0)
	{
		RedControlCommand.controlCmd[1].Height_expect = 8000;
		RedControlCommand.controlCmd[1].Yaw_expect = RedInput.uavInput.mYawRad * R_to_GR;
		RedControlCommand.controlCmd[1].Velocity_expect = 340;
		zVs.done1 = 1;
	}
}

void RedAirplaneUnit::RedMidGuidanceDec(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	// Mid_Guidance_Decision(input, output, dataProcess);
	int idx = -100;
	if (RedInput.uavInput.planeNum == 10010)
	{
		idx = 0;
	}
	else if (RedInput.uavInput.planeNum == 10011)
	{
		idx = 1;
	}
	if (RedDataProcess.RedLastMode != RedMedium_Guidance_Mode)
	{
		mVs.done1 = 0;
		mVs.finish_flag = false;
		mVs.Desire_Angle = 0;
	}
	double Azimuth = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
								   RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);
	// 新增，根据导弹目标判断中制导航向
	// int id = BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber - 1];
	if (RedInput.targetInput[0].tID == RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber - 1])
	{
		Azimuth = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
								RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);
	}
	else
	{
		Azimuth = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
								RedInput.targetInput[1].tLongitude, RedInput.targetInput[1].tLatitude);
	}

	if (radtoangle(RedInput.uavInput.mYawRad) > Azimuth) //+15
	{
		mVs.Desire_Angle = angleStandardization(Azimuth + 30);
	}
	else //-15
	{
		mVs.Desire_Angle = angleStandardization(Azimuth - 30);
	}

	RedControlCommand.controlCmd[idx].Yaw_expect = mVs.Desire_Angle;
	RedControlCommand.controlCmd[idx].Velocity_expect = 340;
	RedControlCommand.controlCmd[idx].Height_expect = 8000;
}

void RedAirplaneUnit::RedEvadeDec(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	// EvadeDec(input, output, dataProcess);
	if (RedDataProcess.RedLastMode != RedEvade_Mode || (RedDataProcess.RedLastMode == RedEvade_Mode && RedDataProcess.RedAgainevade == 1))
	{
		eVs.IsFirst = true;
		eVs.Done = false;
		eVs.Done1 = 0;
		eVs.Done2 = false;
		eVs.LR = -1;
		eVs.Missile_Warning_Number = 0;
		eVs.nStep = 0;
		eVs.Escaping = false;
		eVs.finish_flag = false;
		eVs.t1 = 0;
		if (RedDataProcess.RedLastMode == RedEvade_Mode && RedDataProcess.RedAgainevade)
		{
			RedDataProcess.RedAgainevade = 2;
		}
	}
	if (RedDataProcess.RedWarnNum > eVs.Missile_Warning_Number)
	{
		eVs.Missile_Warning_Number = RedDataProcess.RedWarnNum;
		eVs.Done2 = false;
		eVs.Escaping = false;
	}
	else
	{
		eVs.Missile_Warning_Number = RedDataProcess.RedWarnNum;
	}
	if (eVs.IsFirst)
	{
		eVs.desire_Speed = 440;
		eVs.desire_Height = Get_Desire_Height(RedInput.uavInput.mAltitude); // 基于态势计算
		RedEnemyMissilenumber++;
	}

	if (eVs.Escaping == false)
	{
		if (RedDataProcess.RedDist > 47000)
		{
			eVs.Maneuver = 1;
			eVs.Escaping = true;
		}
		else if (RedDataProcess.RedDist > 35000)
		{
			eVs.Maneuver = 2;
			eVs.Escaping = true;
		}
		else if (RedDataProcess.RedDist >= 0)
		{
			eVs.Maneuver = 3;
			eVs.Escaping = true;
		}
		else
		{
			eVs.Maneuver = 3;
			eVs.Escaping = true;
		}
	}

	double base_heading_angle = RedInput.electronicPlaneInput[0].hTargetAngle; // 敌（导弹）我方位角
	double angle1 = 0, angle2 = 0;
	double myYaw = radtoangle(RedInput.uavInput.mYawRad);
	if (eVs.Maneuver == 1)
	{
		angle1 = fabs((myYaw - (base_heading_angle + 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle + 90))) : fabs((myYaw - (base_heading_angle + 90)));
		angle2 = fabs((myYaw - (base_heading_angle - 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle - 90))) : fabs((myYaw - (base_heading_angle - 90)));
		if (eVs.Done2 == false) // 仅计算一次
		{
			if (angle1 <= angle2)
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) + 150);
				eVs.desire_angle = angleStandardization(base_heading_angle + 90); // 大过载期望航向
				eVs.LR = 1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 90); // 大过载期望航向
				eVs.LR = -1;
			}
			eVs.Done2 = true;
			eVs.IsFirst = false;
			eVs.type = 1;
		}
	}
	else if (eVs.Maneuver == 2)
	{
		angle1 = fabs((myYaw - (base_heading_angle + 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle + 90))) : fabs((myYaw - (base_heading_angle + 90)));
		angle2 = fabs((myYaw - (base_heading_angle - 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle - 90))) : fabs((myYaw - (base_heading_angle - 90)));
		if (eVs.Done2 == false) // 仅计算一次
		{
			if (angle1 <= angle2)
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) + 150);
				eVs.desire_angle = angleStandardization(base_heading_angle + 150); // 大过载期望航向
				eVs.LR = 1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 150); // 大过载期望航向
				eVs.LR = -1;
			}
			eVs.Done2 = true;
			eVs.IsFirst = false;
			eVs.type = 1;
		}
	}
	else if (eVs.Maneuver == 3)
	{
		angle1 = fabs((myYaw - (base_heading_angle + 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle + 90))) : fabs((myYaw - (base_heading_angle + 90)));
		angle2 = fabs((myYaw - (base_heading_angle - 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle - 90))) : fabs((myYaw - (base_heading_angle - 90)));
		if (eVs.Done2 == false) // 仅计算一次
		{
			if (angle1 <= angle2)
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) + 150);
				eVs.desire_angle = angleStandardization(base_heading_angle + 180); // 大过载期望航向
				eVs.LR = 1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 180); // 大过载期望航向
				eVs.LR = -1;
			}
			eVs.Done2 = true;
			eVs.IsFirst = false;
			eVs.type = 1;
		}
	}
	else
	{
		angle1 = fabs((myYaw - (base_heading_angle + 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle + 90))) : fabs((myYaw - (base_heading_angle + 90)));
		angle2 = fabs((myYaw - (base_heading_angle - 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle - 90))) : fabs((myYaw - (base_heading_angle - 90)));
		if (eVs.Done2 == false) // 仅计算一次
		{
			if (angle1 <= angle2)
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) + 150);
				eVs.desire_angle = angleStandardization(base_heading_angle + 180); // 大过载期望航向
				eVs.LR = 1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 180); // 大过载期望航向
				eVs.LR = -1;
			}
			eVs.Done2 = true;
			eVs.IsFirst = false;
			eVs.type = 1;
		}
	}

	switch (eVs.Maneuver)
	{

		//	break;
	case (1):
	{
		Evade39(eVs, RedInData, RedControlCommand);
		break;
	}
	case (2):
	{
		Evade848(eVs, RedInData, RedControlCommand);
		break;
	}
	case (3):
	{
		EvadeBack(eVs, RedInData, RedControlCommand);
		break;
	}
	default:
	{
		EvadeBack(eVs, RedInData, RedControlCommand);
		break;
	}
	}
}

void RedAirplaneUnit::RedDetourDec(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	double eSpeed;
	double eHeight;
	if (RedDataProcess.RedLastMode != RedDetour_Mode)
	{
		dVs.done1 = 0;
		dVs.Desire_Angle = 0;
		dVs.finish_flag = false;
	}
	if (RedInput.radarInput.targetCnt != 0) //  有定位信息
	{
		double AZI = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
								   RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); // 计算方位角

		double angle1 = 0, angle2 = 0;
		double myYaw = radtoangle(RedInput.uavInput.mYawRad);

		angle1 = fabs((myYaw - (AZI + 90))) > 180 ? 360 - fabs((myYaw - (AZI + 90))) : fabs((myYaw - (AZI + 90)));
		angle2 = fabs((myYaw - (AZI - 90))) > 180 ? 360 - fabs((myYaw - (AZI - 90))) : fabs((myYaw - (AZI - 90)));

		// std::cout << "myYaw: " << myYaw << " AZI: " << AZI << " +90: " << angle1 << " -90: " << angle2 << std::endl;

		if (angle1 <= angle2)
		{
			dVs.Desire_Angle = angleStandardization(AZI + 180);
			eSpeed = Crusie_Speed;
			eHeight = Optimal_Height;

			// output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
		}
		else
		{
			dVs.Desire_Angle = angleStandardization(AZI - 180);
			eSpeed = Crusie_Speed;
			eHeight = Optimal_Height;

			// output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
		}
	}
	else //  无定位信息
	{
		dVs.Desire_Angle = radtoangle(RedInput.uavInput.mYawRad); //  固定航向
		eSpeed = Crusie_Speed;
		eHeight = Optimal_Height;

		// output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
	}
	if (dVs.done1 == 0)
	{
		RedControlCommand.controlCmd[0].Height_expect = 8000;
		RedControlCommand.controlCmd[0].Yaw_expect = dVs.Desire_Angle;
		RedControlCommand.controlCmd[0].Velocity_expect = 420;
		dVs.done1 = 1;
	}
}

void RedAirplaneUnit::RedRolloutDec(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	if (RedDataProcess.RedLastMode != RedRollout_Mode)
	{
		rVs.done1 = 0;
	}
	if (rVs.done1 == 0)
	{
		RedControlCommand.controlCmd[1].Height_expect = 8000;
		RedControlCommand.controlCmd[1].Yaw_expect = angleStandardization(RedInput.uavInput.mYawRad * R_to_GR + 160);
		RedControlCommand.controlCmd[1].Velocity_expect = 360;
		rVs.done1 = 1;
	}
}

bool RedAirplaneUnit::RedIsPosRight(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	// return RedDataProcess.RedIsManeuverRight;
	double Expect_Roll_Angle = 0;
	double Expect_Pitch_Angle = 0;
	double Roll_Angle = radtoangle(RedInput.uavInput.mRollRad);
	double Pitch_Angle = radtoangle(RedInput.uavInput.mPitchRad);
	double Delta_Roll_Angle = 5;
	double Delta_Pitch_Angle = 5;

	if (RedDataProcess.RedIsManeuverRight == true) // 非攻击状态一直为false
	{
		// 主动配平
		bool test2 = false;
		if (isAngleEnough(Delta_Roll_Angle, 0, Roll_Angle) && isAngleEnough(Delta_Pitch_Angle, 0, Pitch_Angle)) // 满足配平条件
		{
			return true;
		}
		else
		{
			if (RedDataProcess.RedDist > 50000) // 远距离主动配平，否则直接甩弹
			{
				++RedDataProcess.RedAttackCount;
				if (RedDataProcess.RedAttackCount > 2)
				{
					return true;
				}
				else
				{
					return false;
				}
			}
			// 最小攻击距离约束
			else if (RedDataProcess.RedDist > 20000) // 小于20KM不会发弹
			{
				return true;
			}
			else
			{
				return false;
			}
		}
	}
	else
	{
		RedDataProcess.RedAttackCount = 0;
		return false;
	}
}

bool RedAirplaneUnit::RedIsNeedShoot(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{

	if (RedDataProcess.RedMissleNumber == 0)
	{
		if (RedDataProcess.RedAttackSitutation == 0 || RedDataProcess.RedAttackSitutation == 1 || RedDataProcess.RedAttackSitutation == 2)
			return true;
		else
			return false;
	}
	else if (RedDataProcess.RedMissleNumber > 0 && RedInput.missileInput.misIsLive[RedDataProcess.RedMissleNumber - 1] == 0)
	{
		// cout << " MissleNumber : " << MissleNumber << " misIsLive " << input.missileInput.misIsLive[MissleNumber - 1] << " eye:  " << input.missileInput.misIsOpenEye[MissleNumber - 1] << endl;
		if (RedDataProcess.RedAttackSitutation == 0 || RedDataProcess.RedAttackSitutation == 1 || RedDataProcess.RedAttackSitutation == 2)
			return true;
		else
			return false;
	}
	else
		return false;
}

void RedAirplaneUnit::RedFireControl(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = false;
	if (RedDataProcess.RedMissleNumber < 6)
	{
		if (RedDataProcess.RedMissleNumber > 3)
		{
			cout << "连续发弹bug" << endl;
		}
		if (RedInput.radarInput.targetCnt > 0 && RedIsPosRight(RedInput, RedOutput) && RedIsNeedShoot(RedInput, RedOutput))
		{
			RedDataProcess.RedAttackCount = 0;
			RedDataProcess.RedTgtWaringTimes = 0; // 刷新一轮攻击的记录目标雷达的探测时长
			RedDataProcess.RedMissileShootTimeSpace = 0;
			// 导弹发射指令

			RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = true;
			RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber] = RedInput.targetInput[0].tID;

			// 记录发射距离
			RedDataProcess.RedFireDist[RedDataProcess.RedMissleNumber] = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
																					   RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);

			++RedDataProcess.RedMissleNumber;
			// cout << "mode1:  " << "Fire " << RedDataProcess.RedMissleNumber << " tgtWaringTimes  " << RedDataProcess.RedTgtWaringTimes << endl;
		}
		else if (RedInput.radarInput.targetCnt > 0 && RedIsNeedAgainShoot(RedInput) && RedDataProcess.RedMissileLiveNumber > 0 && RedDataProcess.RedMissileLiveNumber < 2)
		{
			RedDataProcess.RedAttackCount = 0;
			RedDataProcess.RedTgtWaringTimes = 0; // 刷新一轮攻击的记录目标雷达的探测时长
			RedDataProcess.RedMissileShootTimeSpace = 0;
			// 导弹发射指令

			RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = true;
			RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber] = RedInput.targetInput[0].tID;

			// 记录发射距离

			RedDataProcess.RedFireDist[RedDataProcess.RedMissleNumber] = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
																					   RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);

			++RedDataProcess.RedMissleNumber;
			// cout << "mode2:  " << "Fire " << RedDataProcess.RedMissleNumber << " tgtWaringTimes  " << RedDataProcess.RedTgtWaringTimes << endl;
		}
		else if (RedInput.radarInput.targetCnt > 0 && RedDataProcess.RedDist <= 36000 && isAngleEnough(30, RedInput.uavInput.mYawRad * R_to_GR, RedDataProcess.RedAzimuth) && RedDataProcess.RedMode == RedEvade_Mode && RedDataProcess.RedMissileLiveNumber == 0)
		{
			RedDataProcess.RedAttackCount = 0;
			RedDataProcess.RedTgtWaringTimes = 0; // 刷新一轮攻击的记录目标雷达的探测时长
			RedDataProcess.RedMissileShootTimeSpace = 0;
			// 导弹发射指令

			RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = true;
			RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber] = RedInput.targetInput[0].tID;

			// 记录发射距离

			RedDataProcess.RedFireDist[RedDataProcess.RedMissleNumber] = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
																					   RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);

			++RedDataProcess.RedMissleNumber;
			// cout << "mode3:  " << "Fire " << RedDataProcess.RedMissleNumber << " tgtWaringTimes  " << RedDataProcess.RedTgtWaringTimes << endl;
		}
		//// 用于接力制导，制导机不发弹
		// if (RedInput.uavInput.planeNum == 10010)
		//{
		//	RedDataProcess.RedMissleNumber = 0;		// 火控函数里红1不发弹
		//	RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = false;
		// }
	}
}

void RedAirplaneUnit::RedFireControl_new(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	double mYaw = radtoangle(RedInput.uavInput.mYawRad * R_to_GR);
	RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = false;

	// 制导机 (10010) 不具备发射能力
	if (RedInput.uavInput.planeNum == 10010)
	{
		return;
	}

	if (RedDataProcess.RedMissleNumber < Max_Missile_Count)
	{
		if (RedInput.radarInput.targetCnt == 1)
		{
			bool isShootOldTar = false;
			for (int i = 0; i < RedDataProcess.RedMissleNumber; i++)
			{
				if (RedInData.missileInput.misIsLive[i] == 1 && RedOutData.missileCtrl.lockOn[i] == RedInput.targetInput[0].tID)
				{
					isShootOldTar = true;
					break;
				}
			}
			if (!isShootOldTar && isAngleEnough(30, mYaw, RedDataProcess.RedAzimuth) && RedDataProcess.RedDist <= 65000) // 如果战场中没有存活的导弹射过相同的目标
			{
				RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = true;
				RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber] = RedInput.targetInput[0].tID;
				++RedDataProcess.RedMissleNumber;
			}
		}
	}
}

int RedAirplaneUnit::RedGetAttackSituation(const RedDecInput &RedInput)
{
	double Base_Yaw_Angle = 90;
	double Red_Angle = radtoangle(RedInput.uavInput.mYawRad);
	double Blue_Angle = RedInput.targetInput[0].tYaw;
	double Delta_Angle = Base_Yaw_Angle - Red_Angle;
	double Red_Yaw_Angle = angleStandardization(Red_Angle + Delta_Angle);
	double Blue_Yaw_Angle = angleStandardization(Blue_Angle + Delta_Angle);
	double Delta_Yaw_Angle = Red_Yaw_Angle - Blue_Yaw_Angle;

	if (Delta_Yaw_Angle >= -225 && Delta_Yaw_Angle <= -135)
	{
		return 0; // 迎击
	}
	else if ((Delta_Yaw_Angle > -270 && Delta_Yaw_Angle <= -225) || (Delta_Yaw_Angle >= -135 && Delta_Yaw_Angle <= -45) || (Delta_Yaw_Angle >= 45 && Delta_Yaw_Angle <= 90))
	{
		return 1; // 侧击
	}
	else if (Delta_Yaw_Angle > -45 && Delta_Yaw_Angle <= 45)
	{
		return 2; // 追击
	}
	else
	{
		return -1; // 不满足进攻条件
	}
}

void RedAirplaneUnit::RedGetProcessedData(const RedDecInput &RedInput, RedDecOutput &RedOutput)
{
	RedDataProcess.isRedRelayCaptured = 0;
	if (RedInput.radarInput.targetCnt == 1)
	{
		RedDataProcess.RedAzimuth = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[0].tLongitude,
												  RedInput.targetInput[0].tLatitude);																							  // 当前敌我方位角
		RedDataProcess.RedDist = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); // 敌我距离
		RedDataProcess.isRedRelayCaptured = 1;
	}
	else if (RedInput.radarInput.targetCnt == 2)
	{
		RedDataProcess.RedAzimuth_new[0] = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); // 当前敌我方位角
		RedDataProcess.RedDist_new[0] = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);	// 敌我距离
		RedDataProcess.RedAzimuth_new[1] = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[1].tLongitude, RedInput.targetInput[1].tLatitude); // 当前敌我方位角
		RedDataProcess.RedDist_new[1] = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[1].tLongitude, RedInput.targetInput[1].tLatitude);	// 敌我距离
	}
	else
	{
		RedDataProcess.RedAzimuth = 0;
		RedDataProcess.RedDist = 0;
	}
	// RedDataProcess.RedAzimuth_H = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedDataProcess.RedLastEnemyLocation[0], RedDataProcess.RedLastEnemyLocation[1]); //历史敌我方位角

	// 更新敌我方位角
	if (RedDataProcess.RedRadatWarnNum != 0)
	{
		RedDataProcess.RedAzimuth = RedInput.electronicPlaneInput[0].hTargetAngle;
		// RedDataProcess.RedAzimuth_H = RedInput.electronicPlaneInput[0].hTargetAngle;
	}
	// 记录历史距离
	if (RedInput.radarInput.targetCnt > 0)
	{
		RedDataProcess.RedLastDist = RedDataProcess.RedDist;
	}

	RedDataProcess.RedAttackSitutation = RedGetAttackSituation(RedInput); // 攻击态势
	RedDataProcess.RedIsManeuverRight = false;							  // 初始化机动标志位

	// 判断当前导弹存活数量
	RedDataProcess.RedMissileLiveNumber = 0; // 初始化
	for (int i = 0; i < 6; i++)
	{
		if (RedInput.missileInput.misIsLive[i] == 1)
		{
			RedDataProcess.RedMissileLiveNumber++;
		}
	}
	if (RedDataProcess.RedMissileLiveNumber >= 1)
	{
		RedDataProcess.RedMissileShootTimeSpace += 0.1;
	}
}

bool RedAirplaneUnit::RedIsNeedAgainShoot(const RedDecInput &RedInput)
{
	if (RedDataProcess.RedMissleNumber > 0 && RedInput.missileInput.misIsOpenEye[RedDataProcess.RedMissleNumber - 1] == 1)
	{

		if (RedDataProcess.RedDist <= 50000 && isAngleEnough(30, RedInput.uavInput.mYawRad * R_to_GR, RedDataProcess.RedAzimuth) && RedDataProcess.RedMissileShootTimeSpace > 27) // 满足压制条件
		// if (RedDataProcess.RedDist <= 50000 && isAngleEnough(30, RedInput.uavInput.mYawRad * R_to_GR, RedDataProcess.RedAzimuth))   // 满足压制条件
		{
			// cout << " again shoot !!!!!!" << endl;
			return true;
		}
		else
		{
			return false;
		}
	}
	else
		return false;
}

void RedAirplaneUnit::Evade39(RedEvadeVariables &evs, const RedDecInput &RedInput, Control &RedControlCommand)
{
	int idx = -100;
	if (RedInput.uavInput.planeNum == 10010)
	{
		idx = 0;
	}
	else if (RedInput.uavInput.planeNum == 10011)
	{
		idx = 1;
	}
	if (evs.Done1 == 0)
	{
		RedControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		RedControlCommand.controlCmd[idx].Velocity_expect = evs.desire_Speed;
		RedControlCommand.controlCmd[idx].Height_expect = evs.desire_Height;
		evs.nStep = 0;
		evs.Done1 = 1;
	}
	bool isangleok = fabs(angleStandardization(RedInData.uavInput.mYawRad) - evs.desire_angle) < 5;

	if (evs.nStep == 0 && fabs(radtoangle(RedInData.uavInput.mYawRad) - evs.desire_angle) < 5)
	{
		evs.t1 = RedDataProcess.RedTime;
		evs.nStep++;
	}
	if (evs.nStep == 1)
	{
		if (RedDataProcess.RedTime - evs.t1 >= 60)
		{
			evs.nStep += 1;
		}
	}
	if (evs.nStep == 2)
	{
		evs.desire_angle += evs.LR * 120;
		RedControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;
		RedControlCommand.controlCmd[idx].Velocity_expect = 400;
		evs.nStep++;
	}
}

void RedAirplaneUnit::Evade848(RedEvadeVariables &evs, const RedDecInput &RedInput, Control &RedControlCommand)
{
	int idx = -100;
	if (RedInput.uavInput.planeNum == 10010)
	{
		idx = 0;
	}
	else if (RedInput.uavInput.planeNum == 10011)
	{
		idx = 1;
	}
	if (evs.Done1 == 0)
	{
		RedControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		RedControlCommand.controlCmd[idx].Velocity_expect = evs.desire_Speed;
		RedControlCommand.controlCmd[idx].Height_expect = evs.desire_Height;
		evs.nStep = 0;
		evs.Done1 = 1;
	}
	bool isangleok = fabs(angleStandardization(RedInData.uavInput.mYawRad) - evs.desire_angle) < 5;

	if (evs.nStep == 0 && fabs(radtoangle(RedInData.uavInput.mYawRad) - evs.desire_angle) < 5)
	{
		evs.t1 = RedDataProcess.RedTime;
		evs.nStep++;
	}
	if (evs.nStep == 1)
	{
		if (RedDataProcess.RedTime - evs.t1 >= 90)
		{
			evs.nStep += 1;
		}
	}
	if (evs.nStep == 2)
	{
		evs.desire_angle -= evs.LR * 170;
		RedControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;
		RedControlCommand.controlCmd[idx].Velocity_expect = 400;
		evs.nStep++;
	}
}

void RedAirplaneUnit::EvadeBack(RedEvadeVariables &evs, const RedDecInput &RedInput, Control &RedControlCommand)
{
	int idx = -100;
	if (RedInput.uavInput.planeNum == 10010)
	{
		idx = 0;
	}
	else if (RedInput.uavInput.planeNum == 10011)
	{
		idx = 1;
	}
	if (evs.Done1 == 0)
	{
		RedControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		RedControlCommand.controlCmd[idx].Velocity_expect = evs.desire_Speed;
		RedControlCommand.controlCmd[idx].Height_expect = evs.desire_Height;
		evs.nStep = 0;
		evs.Done1 = 1;
	}
	bool isangleok = fabs(angleStandardization(RedInData.uavInput.mYawRad) - evs.desire_angle) < 5;

	if (evs.nStep == 0 && fabs(radtoangle(RedInData.uavInput.mYawRad) - evs.desire_angle) < 5)
	{
		evs.t1 = RedDataProcess.RedTime;
		evs.nStep++;
	}
	if (evs.nStep == 1)
	{
		if (RedDataProcess.RedTime - evs.t1 >= 120)
		{
			evs.nStep += 1;
		}
	}
	if (evs.nStep == 2)
	{
		evs.desire_angle += evs.LR * 180;
		RedControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;
		RedControlCommand.controlCmd[idx].Velocity_expect = 400;
		evs.nStep++;
	}
}

void RedAirplaneUnit::DecisionInit(const RedDecInit &RedDecison_Plane)
{
	RedReInit();
	RedGetInitData(RedDecison_Plane);
}

void RedAirplaneUnit::RedDecMaking(PlaneState_S *p, const float heading, const float altitude, const float tas, int num)
{
	if (1)
	{
		RedGetProcessedData(RedInData, RedOutData);
		RedDataProcess.RedWarnNum = RedInData.electronicMissileInput.MisslesWarnCnt; // 导弹末制导告警
		RedDataProcess.RedRadatWarnNum = RedInData.radarInput.warnCnt;				 // 雷达告警

		RedControlCommand.controlCmd[num].Height_expect = altitude;
		RedControlCommand.controlCmd[num].Yaw_expect = heading;
		RedControlCommand.controlCmd[num].Velocity_expect = tas;
		// 火控决策
		RedFireControl_new(RedInData, RedOutData); // 火控函数

		RedDataProcess.RedLastMode = RedDataProcess.RedMode; // 2024.6.8加
		if (RedInData.radarInput.targetCnt != 0)			 // 记录敌机坐标
		{
			RedDataProcess.RedLastEnemyLocation[0] = RedInData.targetInput[0].tLongitude;
			RedDataProcess.RedLastEnemyLocation[1] = RedInData.targetInput[0].tLatitude;
		}
	}
}

void RedAirplaneUnit::RedOutputData(PlaneState_S *p, int num)
{

	// SetRadarMode(p + num , RM_Normal);
	p[num]._pitch = MyRedPlane[num]._pitch;
	p[num]._pitch_ctrl = MyRedPlane[num]._pitch_ctrl;
	p[num]._roll = MyRedPlane[num]._roll;
	p[num]._roll_ctrl = MyRedPlane[num]._roll_ctrl;
	p[num]._yaw = MyRedPlane[num]._yaw;
	p[num]._yaw_ctrl = MyRedPlane[num]._yaw_ctrl;
	p[num]._throttle = MyRedPlane[num]._throttle;
	if (RedOutData.missileCtrl.isLaunch[12 - p[num]._missileCount] && p[num]._isAlive)
	{
		p[num]._raderState = 2; // track模式
		p[num]._isShoot = true;
		p[num]._targetID = RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber - 1];
	}
	// 新增制导机雷达锁定
	if(RedInData.radarInput.targetCnt > 0 && p[num]._planeID == 10010)
	{
		p[num]._raderState = 2; // track模式
		p[num]._targetID = RedInData.targetInput[0].tID;
	}
}

void RedAirplaneUnit::RedDecisionRun(PlaneState_S *p, const float heading, const float altitude, const float tas, int num)
{
	// RedGetInputData(p, num);		// 更新决策输入数据
	RedDecMaking(p, heading, altitude, tas, num);
	memcpy(&MyRedPlane, p, sizeof(MyRedPlane)); // 获取状态
	int memID[2] = {10010, 10011};
	controlRun(MyRedPlane, memID, RedControlCommand, 2);
	RedOutputData(p, num);
	if (RedIsRecfile)
	{
		RedOutMemeoryData
			<< RedDataProcess.RedMode << ','
			<< RedDataProcess.RedLastMode << ','
			<< radtoangle(RedInData.uavInput.mYawRad) << ','
			<< RedInData.uavInput.mTAS << ','
			<< RedInData.uavInput.mAltitude << ','
			<< RedInData.radarInput.targetCnt << ','
			<< RedInData.radarInput.warnCnt << ','
			<< RedInData.missileInput.misIsLive[0] << ','
			<< RedInData.missileInput.misIsLive[1] << ','
			<< RedInData.missileInput.misIsLive[2] << ','
			<< RedInData.missileInput.misIsLive[3] << ','
			<< RedInData.missileInput.misIsLive[4] << ','
			<< RedInData.missileInput.misIsLive[5] << ','
			<< endl;
	}
}
double dis_superiority(Point &mine, Point &enemy)
{
	double final_dist = DisOfTwoPoint(mine.x, mine.y, enemy.x, enemy.y);
	final_dist = sqrt(pow(final_dist, 2) + pow(abs(mine.z - enemy.z), 2));
	if (final_dist > RADAR_RANGE)
	{
		return 0.1839 * exp((final_dist - 40000) / (40000 - RADAR_RANGE)); // 40000自己设的数（导弹最大发射距离）
	}
	else if (final_dist > 40000)
	{
		return 0.5 * exp((final_dist - 40000) / (40000 - RADAR_RANGE));
	}
	else if (final_dist > 20000) // 20000自己设的数（目标不可逃逸最大距离）
	{
		return pow(2, ((final_dist - 20000) / (20000 - 40000)));
	}
	else if (final_dist > 15000) // 15000自己设的数（目标不可逃逸最小距离）
	{
		return 1;
	}
	else
	{
		return pow(2, ((final_dist - 20000) / (20000 - 100)));
	}
}

double tar_ang_superiority(Point &mine, Point &enemy) // 看我机对目标的方位角和我机航向角之间差值，差值越小，攻击得分越高
{
	if (mine.x == enemy.x && mine.y == enemy.y)
		return 1;
	double azimuthal = Cal_Heading_T(mine.x, mine.y, enemy.x, enemy.y);
	double course_angle = angleStandardization(mine.azimuth);
	double target_azimuthal = abs(azimuthal - course_angle);
	if (target_azimuthal > 180)
		target_azimuthal = 360 - target_azimuthal;
	return 1 - target_azimuthal / 180;
}

double ang_superiority(Point &mine, Point &enemy) // 看我机对目标的方位角和目标航向角之间差值，差值越小，代表我机朝着敌机屁股，不利于攻击
{
	if (mine.x == enemy.x && mine.y == enemy.y)
		return 1;
	double azimuthal = Cal_Heading_T(mine.x, mine.y, enemy.x, enemy.y);
	double course_angle = angleStandardization(enemy.azimuth);
	double target_azimuthal = abs(azimuthal - course_angle);
	if (target_azimuthal > 180)
		target_azimuthal = 360 - target_azimuthal;
	return target_azimuthal / 180;
}
double vel_superiority(Point &mine, Point &enemy)
{
	double velRatio = mine.v / enemy.v;
	if (velRatio > 1.5)
		return 1;
	else if (velRatio > 0.6)
		return velRatio - 0.5;
	else
		return 0.1;
}
double height_superiority(Point &mine, Point &enemy)
{
	auto heightDiffFinall = mine.z - enemy.z;
	double finallGrade;
	if (heightDiffFinall <= -5000)
	{
		finallGrade = 0;
	}

	else if (heightDiffFinall <= 5000)
	{
		finallGrade = 0.5 + 0.1 * heightDiffFinall / 5000;
	}
	else
	{
		finallGrade = 1;
	}
	return finallGrade;
}
double attack_grade(Point &mine, Point &enemy) // 计算总的攻击得分
{
	double dis_grade = dis_superiority(mine, enemy);
	double angle_grade1 = ang_superiority(mine, enemy);
	double angle_grade2 = tar_ang_superiority(mine, enemy);
	double vel_grade = vel_superiority(mine, enemy);
	double hei_grade = height_superiority(mine, enemy);
	return 0.3 * dis_grade + 0.25 * angle_grade1 + 0.25 * angle_grade2 + 0.1 * vel_grade + 0.1 * hei_grade;
}

double dis_superiority1(Point &mine, Point &enemy)
{
	double final_dist = DisOfTwoPoint(mine.x, mine.y, enemy.x, enemy.y);
	final_dist = sqrt(pow(final_dist, 2) + pow(abs(mine.z - enemy.z), 2));
	return exp(-((final_dist - 20000) / 80000));
}

double tar_ang_superiority1(Point &mine, Point &enemy) // 看我机对目标的方位角和我机航向角之间差值，差值越小，攻击得分越高
{
	if (mine.x == enemy.x && mine.y == enemy.y)
		return 1;
	double azimuthal = Cal_Heading_T(mine.x, mine.y, enemy.x, enemy.y);
	double course_angle = angleStandardization(mine.azimuth);
	double target_azimuthal = abs(azimuthal - course_angle);
	if (target_azimuthal > 180)
		target_azimuthal = 360 - target_azimuthal;
	return 1 - target_azimuthal / 180;
}

double ang_superiority1(Point &mine, Point &enemy) // 看我机对目标的方位角和目标航向角之间差值，差值越小，代表我机朝着敌机屁股，不利于攻击
{
	if (mine.x == enemy.x && mine.y == enemy.y)
		return 1;
	double azimuthal = Cal_Heading_T(mine.x, mine.y, enemy.x, enemy.y);
	double course_angle = angleStandardization(enemy.azimuth);
	double target_azimuthal = abs(azimuthal - course_angle);
	if (target_azimuthal > 180)
		target_azimuthal = 360 - target_azimuthal;
	return target_azimuthal / 180;
}
double vel_superiority1(Point &mine, Point &enemy)
{
	double velRatio = mine.v / enemy.v;
	if (velRatio > 1.5)
		return 1;
	else if (velRatio > 0.6)
		return velRatio - 0.5;
	else
		return 0.1;
}
double height_superiority1(Point &mine, Point &enemy)
{
	double hr = mine.z / enemy.z;
	return 1 - exp(-hr);
}
double attack_grade1(Point &mine, Point &enemy) // 计算总的攻击得分
{
	double dis_grade = dis_superiority1(mine, enemy);
	double angle_grade2 = tar_ang_superiority1(mine, enemy);
	double vel_grade = vel_superiority1(mine, enemy);
	double hei_grade = height_superiority1(mine, enemy);
	double final_dist = DisOfTwoPoint(mine.x, mine.y, enemy.x, enemy.y);
	if (final_dist > 75000)
	{
		return 0.8 * dis_grade + 0.1 * angle_grade2 + 0.1 * vel_grade + 0.1 * hei_grade;
	}
	else
	{
		return 0.3 * dis_grade + 0.3 * angle_grade2 + 0.1 * vel_grade + 0.2 * hei_grade;
	}
}