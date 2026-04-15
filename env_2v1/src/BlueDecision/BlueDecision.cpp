#include "BlueDecison.h"

bool BlueIsRecfile = true;
bool BlueTiming = true;
double BlueFiredist[MAX_MISSILE_NUM];
int BlueEnemyMissilenumber;
int BlueDDWarnNum = -1; // 敌方导弹编号
int BlueDDFlag = 0;		// 进入末制导敌方导弹计数
int BluePreMozhidao = 0;
ofstream BlueOutMemeoryData;
using Eigen::MatrixXd;
using Eigen::VectorXd;

int blueTarNum_1 = 0; // 目标一
int blueTarNum_2 = 1; // 目标二
int blue_tar_num = 2; // 总目标数

BlueAirplaneUnit::~BlueAirplaneUnit()
{
	if (BlueIsRecfile == true)
	{
		if (BlueOutMemeoryData.is_open())
		{
			BlueOutMemeoryData.close();
		}
	}
}

void BlueGlobalInit()
{
	BlueTiming = false;
	BlueEnemyMissilenumber = 0;
	memset(BlueFiredist, 0, MAX_MISSILE_NUM);
}

void BlueAirplaneUnit::BlueResetData()
{
	BlueDataProcess.Reset();
	BlueOutData.Reset();
	sVs.Reset();
	eVs.Reset();
	mVs.Reset();
	dVs.Reset();
	aVs.Reset();
}

void BlueAirplaneUnit::BlueGetInitData(const BLUEDecInit &BlueInData)
{
	if (BlueIsRecfile)
	{
	}
}

void BlueAirplaneUnit::BlueGetInputData(const PlaneState_S *p, int num)
{
	int blueplaneindex = num;
	BlueDataProcess.BlueTime = p[blueplaneindex]._battleTime;
	BlueInData.uavInput.planeNum = p[blueplaneindex]._planeID;
	BlueInData.uavInput.mIsCrash = !p[blueplaneindex]._isAlive;
	BlueInData.uavInput.mYawRad = Angle_Range_conversion(p[blueplaneindex]._yaw);
	BlueInData.uavInput.mRollRad = Angle_Range_conversion(p[blueplaneindex]._roll);
	BlueInData.uavInput.mPitchRad = Angle_Range_conversion(p[blueplaneindex]._pitch);
	BlueInData.uavInput.mVE = p[blueplaneindex]._velocity_east;
	BlueInData.uavInput.mVN = p[blueplaneindex]._velocity_north;
	BlueInData.uavInput.mVS = -p[blueplaneindex]._velocity_downward;
	BlueInData.uavInput.mTAS = p[blueplaneindex].TAS;
	BlueInData.uavInput.mLongitude = p[blueplaneindex]._longitude;
	BlueInData.uavInput.mLatitude = p[blueplaneindex]._latitude;
	BlueInData.uavInput.mAltitude = p[blueplaneindex]._altitude;

	// 初始化一个计数器，用于统计我们找到的 *实际存活* 的目标。
	int livingTargetCount = 0;

	// 循环遍历雷达最初探测到的所有目标。
	// 我们需要检查的最大目标数是 p[blueplaneindex]._raderCaptureCount。
	// 同时，我们也要确保写入操作不会超出 targetInput 数组的边界（假设其大小为2）。
	for (int i = 0; i < p[blueplaneindex]._raderCaptureCount && livingTargetCount < 2; ++i)
	{
		// 获取当前探测到的飞机的ID。
		int capturedID = p[blueplaneindex]._raderCapturePlanesID[i];

		// 检查该ID是否对应已知的敌机（10010或10011）。
		if (capturedID == 10010 || capturedID == 10011)
		{
			// 根据飞机ID确定 'p' 数组的索引。
			// 这部分逻辑保留了您原始代码的设计。
			int tarNum = (capturedID == 10010) ? 0 : 1;

			// *** 关键检查 ***
			// 在复制数据之前，验证这个目标飞机是否确实存活。
			if (p[tarNum]._isAlive)
			{
				// 如果目标存活，就填充 targetInput 数组中的下一个可用位置。
				// 我们使用 'livingTargetCount' 作为索引。
				BlueInData.targetInput[livingTargetCount].tID = p[tarNum]._planeID;
				BlueInData.targetInput[livingTargetCount].tVE = p[tarNum]._velocity_east;
				BlueInData.targetInput[livingTargetCount].tVN = p[tarNum]._velocity_north;
				BlueInData.targetInput[livingTargetCount].tVS = -p[tarNum]._velocity_downward;
				BlueInData.targetInput[livingTargetCount].tYaw = p[tarNum]._yaw;
				BlueInData.targetInput[livingTargetCount].tPitch = p[tarNum]._pitch;
				BlueInData.targetInput[livingTargetCount].tLongitude = p[tarNum]._longitude;
				BlueInData.targetInput[livingTargetCount].tLatitude = p[tarNum]._latitude;
				BlueInData.targetInput[livingTargetCount].tAltitutde = p[tarNum]._altitude;

				// 递增存活目标的计数器，因为我们找到了一个并已添加。
				livingTargetCount++;
			}
		}
	}
	// 最后，将官方的目标数量设置为我们找到的 *存活* 目标的数量。
	BlueInData.radarInput.targetCnt = livingTargetCount;

	// 蓝方导弹
	for (int i = 0; i < Max_Missile_Count; i++)
	{
		BlueInData.missileInput.misIsLive[i] = p[blueplaneindex]._missileState[i]._missile_live == 1 ? true : false;
		BlueInData.missileInput.misIsOpenEye[i] = p[blueplaneindex]._missileState[i]._radar_state == 1 ? true : false;
		BlueInData.missileInput.targetID[i] = p[blueplaneindex]._missileState[i]._targetID;
	}
	// 蓝方电子战告警
	// 雷达告警输入
	int livingWarnCount = 0;

	// 为了代码的通用性和可扩展性，我们将潜在的威胁源（敌机索引）放入一个数组。
	// 这里的 tar_num 应该理解为潜在威胁源的总数，这里是 2。
	const int THREAT_SOURCE_COUNT = 2; // 或直接使用 tar_num
	int enemyIndices[THREAT_SOURCE_COUNT] = {blueTarNum_1, blueTarNum_2};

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
				if (p[currentEnemyIndex]._raderCapturePlanesID[j] == p[blueplaneindex]._planeID)
				{
					// 确认存活的敌机正在锁定我方，这是一个有效告警。
					// 将告警信息填入电子告警输入数组的下一个可用位置。
					BlueInData.electronicPlaneInput[livingWarnCount].tID = p[currentEnemyIndex]._planeID;
					BlueInData.electronicPlaneInput[livingWarnCount].hTargetAngle = Cal_Heading_T(p[blueplaneindex]._longitude, p[blueplaneindex]._latitude, p[currentEnemyIndex]._longitude, p[currentEnemyIndex]._latitude);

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
	BlueInData.radarInput.warnCnt = livingWarnCount;

	// 清理输入数组中所有未被使用的槽位，确保没有旧的脏数据。
	// 这个循环从最后一个有效告警的位置开始，将后面的所有位置清零。
	for (int i = livingWarnCount; i < blue_tar_num; i++)
	{
		BlueInData.electronicPlaneInput[i].tID = 0;
		BlueInData.electronicPlaneInput[i].hTargetAngle = 0;
	}

	// 导弹末制导告警
	BlueInData.electronicMissileInput.MisslesWarnCnt = 0;

	for (int j = 0; j < Max_Missile_Count; j++)
	{
		if (p[1]._missileState[j]._radar_state == 1 && p[1]._missileState[j]._targetID == p[blueplaneindex]._planeID && p[1]._missileState[j]._missile_live == 1)
		{
			BlueInData.electronicMissileInput.MisslesWarnCnt++;
			BlueInData.electronicMissileInput.hTargetAngle[BlueInData.electronicMissileInput.MisslesWarnCnt - 1] = Cal_Heading_T(p[blueplaneindex]._longitude, p[blueplaneindex]._latitude, p[1]._missileState[j]._longitude, p[1]._missileState[j]._latitude);
		}

		if (p[0]._missileState[j]._radar_state == 1 && p[0]._missileState[j]._targetID == p[blueplaneindex]._planeID && p[0]._missileState[j]._missile_live == 1)
		{
			BlueInData.electronicMissileInput.MisslesWarnCnt++;
			BlueInData.electronicMissileInput.hTargetAngle[BlueInData.electronicMissileInput.MisslesWarnCnt - 1] = Cal_Heading_T(p[blueplaneindex]._longitude, p[blueplaneindex]._latitude, p[0]._missileState[j]._longitude, p[0]._missileState[j]._latitude);
		}
	}
}

void BlueAirplaneUnit::BlueReInit()
{
	BlueDataProcess.BlueOffAxisAngle = -1;
	BlueDataProcess.BlueLastMode = -1;
	BlueDataProcess.BlueMode = -1;
	BlueDataProcess.BlueisLastWarn = false;
	BlueDataProcess.BluecurMissleNumber = 0;
	BlueDataProcess.BlueMissleNumber = 0;
	BlueDataProcess.BlueEnemyCurMissleNumber = 0;
	BlueDataProcess.BlueTime = 0;
	BlueDataProcess.BlueTempTime = 0;
	memset(&BlueDataProcess.BlueFireDist, 0, sizeof(double) * MAX_MISSILE_NUM);
	BlueDataProcess.BlueLastEnemyLocation = {-1, -1};

	// 全局初始化
	BlueGlobalInit();
	// 决策变量初始化
	BlueResetData();
}

int BlueAirplaneUnit::BlueGetMode()
{
	if (BlueInData.radarInput.targetCnt == 0) // 无定位信息（选搜索、躲避、迂回）
	{
		if (BlueDataProcess.BlueWarnNum == 0) // 无敌机导弹末制导告警（选搜索、迂回）
		{
			if (BlueDataProcess.BlueLastMode == -1) // 初始（搜索）
			{
				return Search_Mode;
			}
			else if (BlueDataProcess.BlueLastMode == Detour_Mode) // 非初始状态，迂回中（搜索、迂回）
			{
				if (BlueDataProcess.BlueTime - BlueDataProcess.BlueTempTime > 10) // 之前是迂回，且超时（搜索）
				{
					BlueDataProcess.BlueTempTime = 0;
					BlueTiming = true;
					return Search_Mode;
				}
				else // 未超时，迂回
				{
					return Detour_Mode;
				}
			}
			else // 先前是其他场景，搜索
			{
				return Search_Mode;
			}
		}
		else // 有敌机导弹末制导告警（选躲避）
		{
			/*if (modelTime[DD_warnNum] == 0)
			{
				return Search_Mode;
			}*/
			BlueDataProcess.BlueTempTime = 0;
			BlueTiming = true;
			return Evade_Mode;
		}
	}
	else // 有定位信息（躲避、中制导、攻击、迂回）
	{
		if (BlueDataProcess.BlueWarnNum == 0) // 无敌机导弹末制导（选中制导、攻击、迂回）  //|| modelTime[DD_warnNum] == 0
		{
			if (BlueDataProcess.BlueMissleNumber > 0 && BlueInData.missileInput.misIsLive[BlueDataProcess.BlueMissleNumber - 1]) // 导弹存活（选中制导、迂回）
			{
				if (BlueInData.missileInput.misIsOpenEye[BlueDataProcess.BlueMissleNumber - 1]) // 导弹末制导且存活（选迂回）
				{
					if (BlueTiming)
					{
						BlueDataProcess.BlueTempTime = BlueDataProcess.BlueTime;
						BlueTiming = false;
						return Detour_Mode;
					}
					return Detour_Mode;
				}
				else // 未开启末制导且存活，选中制导
				{
					return Medium_Guidance_Mode;
				}
			}
			else // 未发射导弹，选攻击
			{
				return Attack_Mode;
			}
		}
		else // 有敌机导弹末制导，选躲避
		{
			BlueDataProcess.BlueTempTime = 0;
			BlueTiming = true;
			return Evade_Mode;
		}
	}
	// return BlueDataProcess.BlueMode;
}

void BlueAirplaneUnit::BlueSearchDec(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{
	int idx = -100;
	if (BlueInput.uavInput.planeNum == 20010)
	{
		idx = 2;
	}
	else if (BlueInput.uavInput.planeNum == 20011)
	{
		idx = 3;
	}

	if (BlueDataProcess.BlueLastMode != Search_Mode)
	{
		sVs.Desire_Angle = angleStandardization(BlueInput.uavInput.mYawRad * R_to_GR);
		sVs.done1 = 0;
		sVs.done2 = 0;
		sVs.searchState = -1;
		sVs.finish_flag = false;
	}
	if (BlueDataProcess.BlueRadatWarnNum != 0) // 敌机雷达告警dataProcess.RadatWarnNum.size() != 0
	{
		if (sVs.done1 == 0)
		{
			sVs.Desire_Angle = BlueInput.electronicPlaneInput[0].hTargetAngle; // 方位角
			sVs.searchState = 1;
			BlueControlCommand.controlCmd[idx].Yaw_expect = sVs.Desire_Angle;
			BlueControlCommand.controlCmd[idx].Velocity_expect = 340;
			BlueControlCommand.controlCmd[idx].Height_expect = 8000;

			sVs.done1 = 1;
		}
	}
	else if (sVs.done2 == 0)
	{
		if (BlueDataProcess.BlueLastEnemyLocation[0] == -1 && BlueDataProcess.BlueLastEnemyLocation[1] == -1)
		{
			sVs.Desire_Angle = angleStandardization(BlueInput.uavInput.mYawRad * R_to_GR);
			sVs.searchState = 0;
		}
		else
		{
			sVs.Desire_Angle = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueDataProcess.BlueLastEnemyLocation[0], BlueDataProcess.BlueLastEnemyLocation[1]);
			sVs.searchState = 1;
		}

		BlueControlCommand.controlCmd[idx].Yaw_expect = sVs.Desire_Angle;
		BlueControlCommand.controlCmd[idx].Velocity_expect = 340;
		BlueControlCommand.controlCmd[idx].Height_expect = 8000;
		sVs.done2 = 1;
	}
	BlueOutData.radarCtrl.isOpen = true;
	BlueOutData.radarCtrl.radarMode == RM_Normal;
}

void BlueAirplaneUnit::BlueAttackDec(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{
	int idx = -100;
	if (BlueInput.uavInput.planeNum == 20010)
	{
		idx = 2;
	}
	else if (BlueInput.uavInput.planeNum == 20011)
	{
		idx = 3;
	}

	if (BlueDataProcess.BlueLastMode != Attack_Mode)
	{
		aVs.done1 = 0;
		aVs.manneuver = false;
	}
	double Expect_Heading_Angle = 0; // 期望航向角
	if (BlueInput.radarInput.targetCnt == 2)
	{
		Point BluePlane(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.uavInput.mAltitude, BlueInput.uavInput.mYawRad * 57.3, BlueInput.uavInput.mTAS);
		Point red1(BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude, BlueInput.targetInput[0].tAltitutde, BlueInput.targetInput[0].tYaw, sqrt(pow(BlueInput.targetInput[0].tVE, 2) + pow(BlueInput.targetInput[0].tVN, 2) + pow(BlueInput.targetInput[0].tVS, 2)));
		Point red2(BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude, BlueInput.targetInput[1].tAltitutde, BlueInput.targetInput[1].tYaw, sqrt(pow(BlueInput.targetInput[1].tVE, 2) + pow(BlueInput.targetInput[1].tVN, 2) + pow(BlueInput.targetInput[1].tVS, 2)));
		if (attack_grade(BluePlane, red2) > attack_grade(BluePlane, red1)) // 根据攻击得分判断向哪里飞
		{
			Expect_Heading_Angle = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
												 BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude);
		}
		else
		{
			Expect_Heading_Angle = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
												 BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
		}
	}
	else
	{
		Expect_Heading_Angle = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
											 BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
	}
	double Yaw_Angle = radtoangle(BlueInput.uavInput.mYawRad); // 当前航向角
	double Delta_Yaw_Angle = 20;
	aVs.Desire_Angle = Expect_Heading_Angle; // 期望航向角
	// int a = BlueInput.uavInput.planeNum;
	if (isAngleEnough(Delta_Yaw_Angle, Expect_Heading_Angle, Yaw_Angle)) // 满足航向角条件
	{
		aVs.manneuver = true;
		BlueDataProcess.BlueIsManeuverRight = true;
		return;
	}
	else
	{
		aVs.manneuver = false;
	}
	if (aVs.done1 == 0)
	{
		BlueControlCommand.controlCmd[idx].Yaw_expect = aVs.Desire_Angle;
		BlueControlCommand.controlCmd[idx].Velocity_expect = 340;
		BlueControlCommand.controlCmd[idx].Height_expect = 8000;
		aVs.done1 = 1;
	}
}

void BlueAirplaneUnit::BlueMidGuidanceDec(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{
	int idx = -100;
	if (BlueInput.uavInput.planeNum == 20010)
	{
		idx = 2;
	}
	else if (BlueInput.uavInput.planeNum == 20011)
	{
		idx = 3;
	}

	if (BlueDataProcess.BlueLastMode != Medium_Guidance_Mode)
	{
		mVs.done1 = 0;
		mVs.finish_flag = false;
		mVs.Desire_Angle = 0;
	}
	double Azimuth = 0;
	// 新增，根据导弹目标判断中制导航向
	// int id = BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber - 1];
	if (BlueInput.targetInput[0].tID == BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber - 1])
	{
		Azimuth = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
								BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
	}
	else
	{
		Azimuth = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
								BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude);
	}

	if (radtoangle(BlueInput.uavInput.mYawRad) > Azimuth) //+15
	{
		mVs.Desire_Angle = angleStandardization(Azimuth + 30);
	}
	else //-15
	{
		mVs.Desire_Angle = angleStandardization(Azimuth - 30);
	}

	if (mVs.done1 == 0)
	{
		BlueControlCommand.controlCmd[idx].Yaw_expect = mVs.Desire_Angle;
		BlueControlCommand.controlCmd[idx].Velocity_expect = 330;
		BlueControlCommand.controlCmd[idx].Height_expect = 8000;

		// mVs.done1 = 1;
	}
}

void BlueAirplaneUnit::BlueEvadeDec(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{
	// EvadeDec(input, output, dataProcess);
	if (BlueDataProcess.BlueLastMode != Evade_Mode || (BlueDataProcess.BlueLastMode == Evade_Mode && BlueDataProcess.BlueAgainevade == 1))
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
		if (BlueDataProcess.BlueLastMode == Evade_Mode && BlueDataProcess.BlueAgainevade)
		{
			BlueDataProcess.BlueAgainevade = 2;
		}
	}
	if (BlueDataProcess.BlueWarnNum > eVs.Missile_Warning_Number)
	{
		eVs.Missile_Warning_Number = BlueDataProcess.BlueWarnNum;
		eVs.Done2 = false;
		eVs.Escaping = false;
	}
	else
	{
		eVs.Missile_Warning_Number = BlueDataProcess.BlueWarnNum;
	}
	if (eVs.IsFirst)
	{
		// eVs.desire_Speed = Get_Desire_Speed(BlueInput.uavInput.mTAS); //基于态势计算
		eVs.desire_Speed = 440;
		eVs.desire_Height = Get_Desire_Height(BlueInput.uavInput.mAltitude); // 基于态势计算
	}

	// Horizontal_Rotation_Maneuver(input, output, dataProcess.warnNum, dataProcess);
	double base_heading_angle = BlueInput.electronicPlaneInput[0].hTargetAngle; // 敌（导弹）我方位角
	// 判断导弹告警角度和敌机告警角度的差值
	base_heading_angle = BlueInput.electronicMissileInput.hTargetAngle[BlueInData.electronicMissileInput.MisslesWarnCnt - 1];
	// std::cout << "&&&&&&&&&&&&&&&&&&&&&&&&&base_heading_angle = " << base_heading_angle << std::endl;
	double angle1 = 0, angle2 = 0;
	double myYaw = radtoangle(BlueInput.uavInput.mYawRad);
	// Dist = DisOfTwoPoint(input.uavInput.mLongitude, input.uavInput.mLatitude, input.targetInput.tLongitude[input.targetInput.cnt - 1], input.targetInput.tLatitude[input.targetInput.cnt - 1]); //敌我距离

	if (eVs.Escaping == false)
	{
		if (BlueDataProcess.BlueDist > 47000)
		{
			eVs.Maneuver = 1;
			eVs.Escaping = true;
		}
		else if (BlueDataProcess.BlueDist >= 35000)
		{
			eVs.Maneuver = 2;
			eVs.Escaping = true;
		}
		else if (BlueDataProcess.BlueDist >= 0)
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
				eVs.LR = -1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 90); // 大过载期望航向
				eVs.LR = 1;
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
				eVs.LR = -1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 150); // 大过载期望航向
				eVs.LR = 1;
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

	case (1):
	{
		BlueEvade39(eVs, BlueInData, BlueControlCommand);
		break;
	}
	case (2):
	{
		BlueEvade848(eVs, BlueInData, BlueControlCommand);
		break;
	}
	case (3):
	{
		BlueEvadeBack(eVs, BlueInData, BlueControlCommand);
		break;
	}
	default:
	{
		BlueEvadeBack(eVs, BlueInData, BlueControlCommand);
		break;
	}
	}
}

void BlueAirplaneUnit::BlueDetourDec(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{
	double eSpeed;
	double eHeight;
	if (BlueDataProcess.BlueLastMode != Detour_Mode)
	{
		dVs.done1 = 0;
		dVs.Desire_Angle = 0;
		dVs.finish_flag = false;
	}
	if (BlueInput.radarInput.targetCnt == 1) //  有定位信息
	{
		double AZI = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
								   BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude); // 计算方位角

		double angle1 = 0, angle2 = 0;
		double myYaw = radtoangle(BlueInput.uavInput.mYawRad);

		angle1 = fabs((myYaw - (AZI + 90))) > 180 ? 360 - fabs((myYaw - (AZI + 90))) : fabs((myYaw - (AZI + 90)));
		angle2 = fabs((myYaw - (AZI - 90))) > 180 ? 360 - fabs((myYaw - (AZI - 90))) : fabs((myYaw - (AZI - 90)));

		// std::cout << "myYaw: " << myYaw << " AZI: " << AZI << " +90: " << angle1 << " -90: " << angle2 << std::endl;

		if (angle1 <= angle2)
		{
			dVs.Desire_Angle = angleStandardization(AZI + 20);
			eSpeed = Crusie_Speed;
			eHeight = Optimal_Height;

			// output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
		}
		else
		{
			dVs.Desire_Angle = angleStandardization(AZI - 20);
			eSpeed = Crusie_Speed;
			eHeight = Optimal_Height;

			// output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
		}
	}
	else if (BlueInput.radarInput.targetCnt == 2)
	{
		double AZI = 0; // 期望航向角
		Point BluePlane(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.uavInput.mAltitude, BlueInput.uavInput.mYawRad * 57.3, BlueInput.uavInput.mTAS);
		Point red1(BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude, BlueInput.targetInput[0].tAltitutde, BlueInput.targetInput[0].tYaw, sqrt(pow(BlueInput.targetInput[0].tVE, 2) + pow(BlueInput.targetInput[0].tVN, 2) + pow(BlueInput.targetInput[0].tVS, 2)));
		Point red2(BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude, BlueInput.targetInput[1].tAltitutde, BlueInput.targetInput[1].tYaw, sqrt(pow(BlueInput.targetInput[1].tVE, 2) + pow(BlueInput.targetInput[1].tVN, 2) + pow(BlueInput.targetInput[1].tVS, 2)));
		if (attack_grade(BluePlane, red2) > attack_grade(BluePlane, red1))
		{
			AZI = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
								BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude);
		}
		else
		{
			AZI = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
								BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
		}
		double angle1 = 0, angle2 = 0;
		double myYaw = radtoangle(BlueInput.uavInput.mYawRad);

		angle1 = fabs((myYaw - (AZI + 90))) > 180 ? 360 - fabs((myYaw - (AZI + 90))) : fabs((myYaw - (AZI + 90)));
		angle2 = fabs((myYaw - (AZI - 90))) > 180 ? 360 - fabs((myYaw - (AZI - 90))) : fabs((myYaw - (AZI - 90)));

		// std::cout << "myYaw: " << myYaw << " AZI: " << AZI << " +90: " << angle1 << " -90: " << angle2 << std::endl;

		if (angle1 <= angle2)
		{
			dVs.Desire_Angle = angleStandardization(AZI + 20);
			eSpeed = Crusie_Speed;
			eHeight = Optimal_Height;

			// output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
		}
		else
		{
			dVs.Desire_Angle = angleStandardization(AZI - 20);
			eSpeed = Crusie_Speed;
			eHeight = Optimal_Height;

			// output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
		}
	}
	else //  无定位信息
	{
		dVs.Desire_Angle = radtoangle(BlueInput.uavInput.mYawRad); //  固定航向
		eSpeed = Crusie_Speed;
		eHeight = Optimal_Height;

		// output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
	}
	if (dVs.done1 == 0)
	{
		BlueControlCommand.controlCmd[2].Height_expect = 8000;
		BlueControlCommand.controlCmd[2].Yaw_expect = dVs.Desire_Angle;
		BlueControlCommand.controlCmd[2].Velocity_expect = 420;
		dVs.done1 = 1;
	}
}

bool BlueAirplaneUnit::BlueIsPosRight(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{
	// return BlueDataProcess.BlueIsManeuverRight;
	double Expect_Roll_Angle = 0;
	double Roll_Angle = radtoangle(BlueInput.uavInput.mRollRad);
	double Pitch_Angle = radtoangle(BlueInput.uavInput.mPitchRad);
	double Yaw_Angle = radtoangle(BlueInput.uavInput.mYawRad);
	double Delta_Roll_Angle = 5;
	double Delta_Pitch_Angle = 5;
	if (BlueDataProcess.BlueIsManeuverRight == true) // 非攻击状态一直为false
	{
		// 主动配平
		bool test2 = false;
		if (isAngleEnough(Delta_Roll_Angle, 0, Roll_Angle) && isAngleEnough(Delta_Pitch_Angle, 0, Pitch_Angle)) // 满足配平条件
		{
			return true;
		}
		else
		{
			if (BlueDataProcess.BlueDist > 50000) // 远距离主动配平，否则直接甩弹
			{
				++BlueDataProcess.BlueAttackCount;
				if (BlueDataProcess.BlueAttackCount > 2)
				{
					return true;
				}
				else
				{
					return false;
				}
			}
			// 最小攻击距离约束
			else if (BlueDataProcess.BlueDist > 20000) // 小于20KM不会发弹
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
		BlueDataProcess.BlueAttackCount = 0;
		return false;
	}
}

bool BlueAirplaneUnit::BlueIsNeedShoot(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{

	if (BlueDataProcess.BlueMissleNumber == 0)
	{
		if (BlueDataProcess.BlueAttackSitutation == 0 || BlueDataProcess.BlueAttackSitutation == 1 || BlueDataProcess.BlueAttackSitutation == 2)
			return true;
		else
			return false;
	}
	else if (BlueDataProcess.BlueMissleNumber > 0 && BlueInput.missileInput.misIsLive[BlueDataProcess.BlueMissleNumber - 1] == 0)
	{
		// cout << " MissleNumber : " << MissleNumber << " misIsLive " << input.missileInput.misIsLive[MissleNumber - 1] << " eye:  " << input.missileInput.misIsOpenEye[MissleNumber - 1] << endl;
		if (BlueDataProcess.BlueAttackSitutation == 0 || BlueDataProcess.BlueAttackSitutation == 1 || BlueDataProcess.BlueAttackSitutation == 2)
			return true;
		else
			return false;
	}
	else
		return false;
}

void BlueAirplaneUnit::BlueFireControl(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{
	BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] = false;
	if (BlueDataProcess.BlueMissleNumber < 6)
	{
		if (BlueInput.radarInput.targetCnt > 0 && BlueIsPosRight(BlueInput, BlueOutput) && BlueIsNeedShoot(BlueInput, BlueOutput))
		{
			BlueDataProcess.BlueAttackCount = 0;
			BlueDataProcess.BlueTgtWaringTimes = 0; // 刷新一轮攻击的记录目标雷达的探测时长
			BlueDataProcess.BlueMissileShootTimeSpace = 0;
			// 导弹发射指令

			BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] = true;
			if (BlueInput.radarInput.targetCnt == 2)
			{
				Point BluePlane(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.uavInput.mAltitude, BlueInput.uavInput.mYawRad * 57.3, BlueInput.uavInput.mTAS);
				Point red1(BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude, BlueInput.targetInput[0].tAltitutde, BlueInput.targetInput[0].tYaw, sqrt(pow(BlueInput.targetInput[0].tVE, 2) + pow(BlueInput.targetInput[0].tVN, 2) + pow(BlueInput.targetInput[0].tVS, 2)));
				Point red2(BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude, BlueInput.targetInput[1].tAltitutde, BlueInput.targetInput[1].tYaw, sqrt(pow(BlueInput.targetInput[1].tVE, 2) + pow(BlueInput.targetInput[1].tVN, 2) + pow(BlueInput.targetInput[1].tVS, 2)));
				if (attack_grade(BluePlane, red2) > attack_grade(BluePlane, red1))
				{
					BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[1].tID;
					// cout << "Fire" << BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] << endl;
					// cout << "FireNum!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << BlueDataProcess.BlueMissleNumber << endl;
					// 记录发射距离
					BlueDataProcess.BlueFireDist[BlueDataProcess.BlueMissleNumber] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
																								   BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude);
				}
				else
				{
					BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[0].tID;
					// cout << "Fire" << BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] << endl;
					// cout << "FireNum!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << BlueDataProcess.BlueMissleNumber << endl;
					// 记录发射距离
					BlueDataProcess.BlueFireDist[BlueDataProcess.BlueMissleNumber] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
																								   BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
				}
			}
			else
			{
				BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[0].tID;
				// cout << "Fire" << BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] << endl;
				// cout << "FireNum!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << BlueDataProcess.BlueMissleNumber << endl;
				// 记录发射距离
				BlueDataProcess.BlueFireDist[BlueDataProcess.BlueMissleNumber] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
																							   BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
				++BlueDataProcess.BlueMissleNumber;
			}

			// cout << "FireNum" << BlueDataProcess.BlueMissleNumber << endl;
			// cout << "mode1:  " << "Fire " << BlueDataProcess.BlueMissleNumber << " tgtWaringTimes  " << BlueDataProcess.BlueTgtWaringTimes << endl;
		}
		else if (BlueInput.radarInput.targetCnt > 0 && BlueIsNeedAgainShoot(BlueInput) && BlueDataProcess.BlueMissileLiveNumber > 0 && BlueDataProcess.BlueMissileLiveNumber < 2)
		{
			BlueDataProcess.BlueAttackCount = 0;
			BlueDataProcess.BlueTgtWaringTimes = 0; // 刷新一轮攻击的记录目标雷达的探测时长
			BlueDataProcess.BlueMissileShootTimeSpace = 0;
			// 导弹发射指令

			BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] = true;
			if (BlueInput.radarInput.targetCnt == 2)
			{
				Point BluePlane(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.uavInput.mAltitude, BlueInput.uavInput.mYawRad * 57.3, BlueInput.uavInput.mTAS);
				Point red1(BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude, BlueInput.targetInput[0].tAltitutde, BlueInput.targetInput[0].tYaw, sqrt(pow(BlueInput.targetInput[0].tVE, 2) + pow(BlueInput.targetInput[0].tVN, 2) + pow(BlueInput.targetInput[0].tVS, 2)));
				Point red2(BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude, BlueInput.targetInput[1].tAltitutde, BlueInput.targetInput[1].tYaw, sqrt(pow(BlueInput.targetInput[1].tVE, 2) + pow(BlueInput.targetInput[1].tVN, 2) + pow(BlueInput.targetInput[1].tVS, 2)));
				if (attack_grade(BluePlane, red2) > attack_grade(BluePlane, red1))
				{
					BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[1].tID;
					// cout << "Fire" << BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] << endl;
					// cout << "FireNum!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << BlueDataProcess.BlueMissleNumber << endl;
					// 记录发射距离
					BlueDataProcess.BlueFireDist[BlueDataProcess.BlueMissleNumber] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
																								   BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude);
				}
				else
				{
					BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[0].tID;
					// cout << "Fire" << BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] << endl;
					// cout << "FireNum!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << BlueDataProcess.BlueMissleNumber << endl;
					// 记录发射距离
					BlueDataProcess.BlueFireDist[BlueDataProcess.BlueMissleNumber] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
																								   BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
				}
			}
			else
			{
				BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[0].tID;
				// cout << "Fire" << BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] << endl;
				// cout << "FireNum!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << BlueDataProcess.BlueMissleNumber << endl;
				// 记录发射距离
				BlueDataProcess.BlueFireDist[BlueDataProcess.BlueMissleNumber] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
																							   BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
			}

			++BlueDataProcess.BlueMissleNumber;
			// cout << "mode2:  " << "Fire " << BlueDataProcess.BlueMissleNumber << " tgtWaringTimes  " << BlueDataProcess.BlueTgtWaringTimes << endl;
		}
		else if (BlueInput.radarInput.targetCnt > 0 && BlueDataProcess.BlueDist <= 36000 &&
				 isAngleEnough(30, BlueInput.uavInput.mYawRad * R_to_GR, BlueDataProcess.BlueAzimuth) &&
				 BlueDataProcess.BlueMode == Evade_Mode && BlueDataProcess.BlueMissileLiveNumber == 0)
		{
			BlueDataProcess.BlueAttackCount = 0;
			BlueDataProcess.BlueTgtWaringTimes = 0; // 刷新一轮攻击的记录目标雷达的探测时长
			BlueDataProcess.BlueMissileShootTimeSpace = 0;
			// 导弹发射指令

			BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] = true;
			if (BlueInput.radarInput.targetCnt == 2)
			{
				Point BluePlane(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.uavInput.mAltitude, BlueInput.uavInput.mYawRad * 57.3, BlueInput.uavInput.mTAS);
				Point red1(BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude, BlueInput.targetInput[0].tAltitutde, BlueInput.targetInput[0].tYaw, sqrt(pow(BlueInput.targetInput[0].tVE, 2) + pow(BlueInput.targetInput[0].tVN, 2) + pow(BlueInput.targetInput[0].tVS, 2)));
				Point red2(BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude, BlueInput.targetInput[1].tAltitutde, BlueInput.targetInput[1].tYaw, sqrt(pow(BlueInput.targetInput[1].tVE, 2) + pow(BlueInput.targetInput[1].tVN, 2) + pow(BlueInput.targetInput[1].tVS, 2)));
				if (attack_grade(BluePlane, red2) > attack_grade(BluePlane, red1))
				{
					BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[1].tID;
					// cout << "Fire" << BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] << endl;
					// cout << "FireNum!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << BlueDataProcess.BlueMissleNumber << endl;
					// 记录发射距离
					BlueDataProcess.BlueFireDist[BlueDataProcess.BlueMissleNumber] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
																								   BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude);
				}
				else
				{
					BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[0].tID;
					// cout << "Fire" << BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] << endl;
					// cout << "FireNum!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << BlueDataProcess.BlueMissleNumber << endl;
					// 记录发射距离
					BlueDataProcess.BlueFireDist[BlueDataProcess.BlueMissleNumber] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
																								   BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
				}
			}
			else
			{
				BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[0].tID;
				// cout << "Fire" << BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] << endl;
				// cout << "FireNum!!!!!!!!!!!!!!!!!!!!!!!!!!!!!" << BlueDataProcess.BlueMissleNumber << endl;
				// 记录发射距离
				BlueDataProcess.BlueFireDist[BlueDataProcess.BlueMissleNumber] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude,
																							   BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude);
			}

			++BlueDataProcess.BlueMissleNumber;
			// cout << "mode3:  " << "Fire " << BlueDataProcess.BlueMissleNumber << " tgtWaringTimes  " << BlueDataProcess.BlueTgtWaringTimes << endl;
		}
	}
}

void BlueAirplaneUnit::BlueFireControl_new(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{
	if (BlueDataProcess.BlueMissleNumber < Max_Missile_Count)
	{
		if (BlueInput.radarInput.targetCnt == 1) // 目前视野里一个目标
		{
			bool isShootOldTar = false;
			for (int i = 0; i < BlueDataProcess.BlueMissleNumber; i++)
			{
				if (BlueInput.missileInput.misIsLive[i] && BlueOutData.missileCtrl.lockOn[i] == BlueInput.targetInput[0].tID)
				{
					isShootOldTar = true;
					break;
				}
			}
			if (!isShootOldTar && isAngleEnough(30, BlueInput.uavInput.mYawRad * R_to_GR, BlueDataProcess.BlueAzimuth) && BlueDataProcess.BlueDist < 65000) // 如果战场中没有存活的导弹射过相同的目标
			{
				BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] = true;
				BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[0].tID;
				++BlueDataProcess.BlueMissleNumber;
			}
		}
		else if (BlueInput.radarInput.targetCnt == 2)
		{
			bool isShootOldTar0 = false;
			bool isShootOldTar1 = false;
			for (int i = 0; i < BlueDataProcess.BlueMissleNumber; i++)
			{
				if (BlueInput.missileInput.misIsLive[i] && BlueOutData.missileCtrl.lockOn[i] == BlueInput.targetInput[0].tID)
				{
					isShootOldTar0 = true;
					break;
				}
			}
			for (int j = 0; j < BlueDataProcess.BlueMissleNumber; j++)
			{
				if (BlueInput.missileInput.misIsLive[j] && BlueOutData.missileCtrl.lockOn[j] == BlueInput.targetInput[1].tID)
				{
					isShootOldTar1 = true;
					break;
				}
			}
			if (!isShootOldTar0 && isAngleEnough(40, BlueInput.uavInput.mYawRad * R_to_GR, BlueDataProcess.BlueAzimuth_new[0]) && BlueDataProcess.BlueDist_new[0] < 70000) // 如果战场中没有存活的导弹射过相同的目标
			{
				BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] = true;
				BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[0].tID;
				++BlueDataProcess.BlueMissleNumber;
			}
			// cout << BlueInput.uavInput.mYawRad * R_to_GR << " " << BlueDataProcess.BlueAzimuth[1] << endl;
			if (!isShootOldTar1 && isAngleEnough(40, BlueInput.uavInput.mYawRad * R_to_GR, BlueDataProcess.BlueAzimuth_new[1]) && BlueDataProcess.BlueDist_new[1] < 70000) // 如果战场中没有存活的导弹射过相同的目标
			{
				BlueOutData.missileCtrl.isLaunch[BlueDataProcess.BlueMissleNumber] = true;
				BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber] = BlueInput.targetInput[1].tID;
				++BlueDataProcess.BlueMissleNumber;
			}
		}
	}
}

int BlueAirplaneUnit::BlueGetAttackSituation(const BLUEDecInput &BlueInput)
{
	double Blue_Angle = 0;
	double Base_Yaw_Angle = 90;
	double Red_Angle = radtoangle(BlueInput.uavInput.mYawRad);
	Point BluePlane(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.uavInput.mAltitude, BlueInput.uavInput.mYawRad * 57.3, BlueInput.uavInput.mTAS);
	Point red1(BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude, BlueInput.targetInput[0].tAltitutde, BlueInput.targetInput[0].tYaw, sqrt(pow(BlueInput.targetInput[0].tVE, 2) + pow(BlueInput.targetInput[0].tVN, 2) + pow(BlueInput.targetInput[0].tVS, 2)));
	Point red2(BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude, BlueInput.targetInput[1].tAltitutde, BlueInput.targetInput[1].tYaw, sqrt(pow(BlueInput.targetInput[1].tVE, 2) + pow(BlueInput.targetInput[1].tVN, 2) + pow(BlueInput.targetInput[1].tVS, 2)));
	if (attack_grade(BluePlane, red2) > attack_grade(BluePlane, red1))
	{
		Blue_Angle = BlueInput.targetInput[1].tYaw;
	}
	else
	{
		Blue_Angle = BlueInput.targetInput[0].tYaw;
	}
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

void BlueAirplaneUnit::BlueGetProcessedData(const BLUEDecInput &BlueInput, BLUEDecOutput &BlueOutput)
{
	if (BlueInput.radarInput.targetCnt == 1)
	{
		BlueDataProcess.BlueAzimuth = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[0].tLongitude,
													BlueInput.targetInput[0].tLatitude);																								// 当前敌我方位角
		BlueDataProcess.BlueDist = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude); // 敌我距离
	}
	else if (BlueInput.radarInput.targetCnt == 2)
	{
		Point BluePlane(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.uavInput.mAltitude, BlueInput.uavInput.mYawRad * 57.3, BlueInput.uavInput.mTAS);
		Point red1(BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude, BlueInput.targetInput[0].tAltitutde, BlueInput.targetInput[0].tYaw, sqrt(pow(BlueInput.targetInput[0].tVE, 2) + pow(BlueInput.targetInput[0].tVN, 2) + pow(BlueInput.targetInput[0].tVS, 2)));
		Point red2(BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude, BlueInput.targetInput[1].tAltitutde, BlueInput.targetInput[1].tYaw, sqrt(pow(BlueInput.targetInput[1].tVE, 2) + pow(BlueInput.targetInput[1].tVN, 2) + pow(BlueInput.targetInput[1].tVS, 2)));
		if (attack_grade(BluePlane, red2) > attack_grade(BluePlane, red1))
		{
			BlueDataProcess.BlueAzimuth = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[1].tLongitude,
														BlueInput.targetInput[1].tLatitude);																								// 当前敌我方位角
			BlueDataProcess.BlueDist = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude); // 敌我距离
		}
		else
		{
			BlueDataProcess.BlueAzimuth = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[0].tLongitude,
														BlueInput.targetInput[0].tLatitude);																								// 当前敌我方位角
			BlueDataProcess.BlueDist = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude); // 敌我距离
		}
		// 新增
		BlueDataProcess.BlueAzimuth_new[0] = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[0].tLongitude,
														   BlueInput.targetInput[0].tLatitude);																								   // 当前敌我方位角
		BlueDataProcess.BlueDist_new[0] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[0].tLongitude, BlueInput.targetInput[0].tLatitude); // 敌我距离
		BlueDataProcess.BlueAzimuth_new[1] = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[1].tLongitude,
														   BlueInput.targetInput[1].tLatitude);																								   // 当前敌我方位角
		BlueDataProcess.BlueDist_new[1] = DisOfTwoPoint(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueInput.targetInput[1].tLongitude, BlueInput.targetInput[1].tLatitude); // 敌我距离
	}
	else
	{
		if (BlueDataProcess.BlueRadatWarnNum != 0)
		{
			BlueDataProcess.BlueAzimuth = BlueInput.electronicPlaneInput[0].hTargetAngle;
		}
		else
		{
			BlueDataProcess.BlueAzimuth = 0;
		}
		BlueDataProcess.BlueDist = 0;
	}
	BlueDataProcess.BlueAzimuth_H = Cal_Heading_T(BlueInput.uavInput.mLongitude, BlueInput.uavInput.mLatitude, BlueDataProcess.BlueLastEnemyLocation[0], BlueDataProcess.BlueLastEnemyLocation[1]); // 历史敌我方位角

	// 更新敌我方位角
	if (BlueDataProcess.BlueRadatWarnNum != 0)
	{
		BlueDataProcess.BlueAzimuth_H = BlueInput.electronicPlaneInput[0].hTargetAngle;
	}
	// 记录历史距离
	if (BlueInput.radarInput.targetCnt > 0)
	{
		BlueDataProcess.BlueLastDist = BlueDataProcess.BlueDist;
	}

	BlueDataProcess.BlueAttackSitutation = BlueGetAttackSituation(BlueInput); // 攻击态势
	BlueDataProcess.BlueIsManeuverRight = false;							  // 初始化机动标志位

	// 判断当前导弹存活数量
	BlueDataProcess.BlueMissileLiveNumber = 0; // 初始化
	for (int i = 0; i < 6; i++)
	{
		if (BlueInput.missileInput.misIsLive[i] == 1)
		{
			BlueDataProcess.BlueMissileLiveNumber++;
		}
	}
	if (BlueDataProcess.BlueMissileLiveNumber >= 1)
	{
		BlueDataProcess.BlueMissileShootTimeSpace += 0.1;
	}
}

bool BlueAirplaneUnit::BlueIsNeedAgainShoot(const BLUEDecInput &BlueInput)
{
	if (BlueDataProcess.BlueMissleNumber > 0 && BlueInput.missileInput.misIsOpenEye[BlueDataProcess.BlueMissleNumber - 1] == 1)
	{

		if (BlueDataProcess.BlueDist <= 50000 && isAngleEnough(30, BlueInput.uavInput.mYawRad * R_to_GR, BlueDataProcess.BlueAzimuth) && BlueDataProcess.BlueMissileShootTimeSpace > 10) // 满足压制条件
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

void BlueAirplaneUnit::BlueEvade39(BlueEvadeVariables &evs, const BLUEDecInput &BlueInput, Control &BlueControlCommand)
{
	int idx = -100;
	if (BlueInput.uavInput.planeNum == 20010)
	{
		idx = 2;
	}
	else if (BlueInput.uavInput.planeNum == 20011)
	{
		idx = 3;
	}
	if (evs.Done1 == 0)
	{
		BlueControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		BlueControlCommand.controlCmd[idx].Velocity_expect = evs.desire_Speed;
		BlueControlCommand.controlCmd[idx].Height_expect = evs.desire_Height;
		evs.nStep = 0;
		evs.Done1 = 1;
	}
	bool isangleok = fabs(angleStandardization(BlueInput.uavInput.mYawRad) - evs.desire_angle) < 5;

	if (evs.nStep == 0 && fabs(radtoangle(BlueInput.uavInput.mYawRad) - evs.desire_angle) < 5)
	{
		evs.t1 = BlueDataProcess.BlueTime;
		evs.nStep++;
	}
	if (evs.nStep == 1)
	{
		if (BlueDataProcess.BlueTime - evs.t1 >= 55)
		{
			evs.nStep += 1;
		}
	}
	if (evs.nStep == 2)
	{
		evs.desire_angle += evs.LR * 120;
		BlueControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		BlueControlCommand.controlCmd[idx].Height_expect = 8000;
		BlueControlCommand.controlCmd[idx].Velocity_expect = 400;
		evs.nStep++;
	}
}

void BlueAirplaneUnit::BlueEvade848(BlueEvadeVariables &evs, const BLUEDecInput &BlueInput, Control &ControlCommand)
{
	int idx = -100;
	if (BlueInput.uavInput.planeNum == 20010)
	{
		idx = 2;
	}
	else if (BlueInput.uavInput.planeNum == 20011)
	{
		idx = 3;
	}
	if (evs.Done1 == 0)
	{
		BlueControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		BlueControlCommand.controlCmd[idx].Velocity_expect = evs.desire_Speed;
		BlueControlCommand.controlCmd[idx].Height_expect = evs.desire_Height;
		evs.nStep = 0;
		evs.Done1 = 1;
	}
	bool isangleok = fabs(angleStandardization(BlueInput.uavInput.mYawRad) - evs.desire_angle) < 5;

	if (evs.nStep == 0 && fabs(radtoangle(BlueInput.uavInput.mYawRad) - evs.desire_angle) < 5)
	{
		evs.t1 = BlueDataProcess.BlueTime;
		evs.nStep++;
	}
	if (evs.nStep == 1)
	{
		if (BlueDataProcess.BlueTime - evs.t1 >= 70)
		{
			evs.nStep += 1;
		}
	}
	if (evs.nStep == 2)
	{
		evs.desire_angle -= evs.LR * 170;
		BlueControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		BlueControlCommand.controlCmd[idx].Height_expect = 8000;
		BlueControlCommand.controlCmd[idx].Velocity_expect = 400;
		evs.nStep++;
	}
}

void BlueAirplaneUnit::BlueEvadeBack(BlueEvadeVariables &evs, const BLUEDecInput &BlueInput, Control &ControlCommand)
{
	int idx = -100;
	if (BlueInput.uavInput.planeNum == 20010)
	{
		idx = 2;
	}
	else if (BlueInput.uavInput.planeNum == 20011)
	{
		idx = 3;
	}
	if (evs.Done1 == 0)
	{
		BlueControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		BlueControlCommand.controlCmd[idx].Velocity_expect = evs.desire_Speed;
		BlueControlCommand.controlCmd[idx].Height_expect = evs.desire_Height;
		evs.nStep = 0;
		evs.Done1 = 1;
	}
	bool isangleok = fabs(angleStandardization(BlueInput.uavInput.mYawRad) - evs.desire_angle) < 5;

	if (evs.nStep == 0 && fabs(radtoangle(BlueInput.uavInput.mYawRad) - evs.desire_angle) < 5)
	{
		evs.t1 = BlueDataProcess.BlueTime;
		evs.nStep++;
	}
	if (evs.nStep == 1)
	{
		if (BlueDataProcess.BlueTime - evs.t1 >= 180)
		{
			evs.nStep += 1;
		}
	}
	if (evs.nStep == 2)
	{
		evs.desire_angle += evs.LR * 180;
		BlueControlCommand.controlCmd[idx].Yaw_expect = evs.desire_angle;
		BlueControlCommand.controlCmd[idx].Height_expect = 8000;
		BlueControlCommand.controlCmd[idx].Velocity_expect = 400;
		evs.nStep++;
	}
}

void BlueAirplaneUnit::DecisionInit(const BLUEDecInit &BlueDecison_Plane)
{
	BlueReInit();
	BlueGetInitData(BlueDecison_Plane);
}

void BlueAirplaneUnit::BlueDecMaking()
{
	if (1) // 1s周期
	{
		BlueGetProcessedData(BlueInData, BlueOutData);
		BlueDataProcess.BlueWarnNum = BlueInData.electronicMissileInput.MisslesWarnCnt; // 导弹末制导告警
		BlueDataProcess.BlueRadatWarnNum = BlueInData.radarInput.warnCnt;				// 雷达告警
		// GetTgtRadarWarningTimes();

		// 机动决策
		BlueDataProcess.BlueMode = BlueGetMode();

		switch (BlueDataProcess.BlueMode)
		{
		case (Search_Mode):
		{
			BlueSearchDec(BlueInData, BlueOutData);
			break;
		}
		case (Medium_Guidance_Mode):
		{
			BlueMidGuidanceDec(BlueInData, BlueOutData);
			break;
		}
		case (Attack_Mode):
		{
			// dataProcess.Off_Axis_Angle = Get_OffAxis_Angle(inData.uavInput.mLongitude, inData.uavInput.mLatitude, inData.targetInput.tLongitude[inData.targetInput.cnt - 1], inData.targetInput.tLatitude[inData.targetInput.cnt - 1]); //计算离轴角
			BlueAttackDec(BlueInData, BlueOutData);
			break;
		}
		case (Evade_Mode):
		{
			BlueEvadeDec(BlueInData, BlueOutData);
			break;
		}
		case (Detour_Mode):
		{
			BlueDetourDec(BlueInData, BlueOutData);
			break;
		}
		default:
		{
			break;
		}
		}
		// 火控决策
		BlueFireControl_new(BlueInData, BlueOutData); // 火控函数

		// 状态更新
		BlueDataProcess.BlueLastMode = BlueDataProcess.BlueMode; // 2024.6.8加

		if (BlueInData.radarInput.targetCnt == 1) // 记录敌机坐标
		{
			BlueDataProcess.BlueLastEnemyLocation[0] = BlueInData.targetInput[0].tLongitude;
			BlueDataProcess.BlueLastEnemyLocation[1] = BlueInData.targetInput[0].tLatitude;
		}
		else if (BlueInData.radarInput.targetCnt == 2)
		{
			Point BluePlane(BlueInData.uavInput.mLongitude, BlueInData.uavInput.mLatitude, BlueInData.uavInput.mAltitude, BlueInData.uavInput.mYawRad * 57.3, BlueInData.uavInput.mTAS);
			Point red1(BlueInData.targetInput[0].tLongitude, BlueInData.targetInput[0].tLatitude, BlueInData.targetInput[0].tAltitutde, BlueInData.targetInput[0].tYaw, sqrt(pow(BlueInData.targetInput[0].tVE, 2) + pow(BlueInData.targetInput[0].tVN, 2) + pow(BlueInData.targetInput[0].tVS, 2)));
			Point red2(BlueInData.targetInput[1].tLongitude, BlueInData.targetInput[1].tLatitude, BlueInData.targetInput[1].tAltitutde, BlueInData.targetInput[1].tYaw, sqrt(pow(BlueInData.targetInput[1].tVE, 2) + pow(BlueInData.targetInput[1].tVN, 2) + pow(BlueInData.targetInput[1].tVS, 2)));
			if (attack_grade(BluePlane, red2) > attack_grade(BluePlane, red1))
			{
				BlueDataProcess.BlueLastEnemyLocation[0] = BlueInData.targetInput[1].tLongitude;
				BlueDataProcess.BlueLastEnemyLocation[1] = BlueInData.targetInput[1].tLatitude;
			}
			else
			{
				BlueDataProcess.BlueLastEnemyLocation[0] = BlueInData.targetInput[0].tLongitude;
				BlueDataProcess.BlueLastEnemyLocation[1] = BlueInData.targetInput[0].tLatitude;
			}
		}
	}
}

void BlueAirplaneUnit::BlueOutputData(PlaneState_S *p, int num)
{

	SetRadarMode(p + num, RM_Normal);
	p[num]._pitch = MyBluePlane[num]._pitch;
	p[num]._pitch_ctrl = MyBluePlane[num]._pitch_ctrl;
	p[num]._roll = MyBluePlane[num]._roll;
	p[num]._roll_ctrl = MyBluePlane[num]._roll_ctrl;
	p[num]._yaw = MyBluePlane[num]._yaw;
	p[num]._yaw_ctrl = MyBluePlane[num]._yaw_ctrl;
	p[num]._throttle = MyBluePlane[num]._throttle;
	if (BlueOutData.missileCtrl.isLaunch[12 - p[num]._missileCount] && p[num]._isAlive)
	{

		p[num]._raderState = 2;
		p[num]._isShoot = true;
		p[num]._targetID = BlueOutData.missileCtrl.lockOn[BlueDataProcess.BlueMissleNumber - 1];
		// cout << "Lock" << p[blueplaneindex]._raderState << endl;
	}
}

void BlueAirplaneUnit::BlueDecisionRun(PlaneState_S *p, int num)
{
	BlueGetInputData(p, num);
	BlueDecMaking();
	// 将 p + 2 开始的内存区域复制到 MyBluePlane 的第 2 个元素开始的位置（和BlueControlCommand中元素对齐）
	memcpy(&MyBluePlane[2], p + 2, sizeof(MyBluePlane) / 2); // 获取状态
	int memID[2] = {20010, 20011};
	controlRun(MyBluePlane, memID, BlueControlCommand, 2);
	BlueOutputData(p, num);
	if (BlueIsRecfile)
	{
		BlueOutMemeoryData
			<< BlueDataProcess.BlueMode << ','
			<< BlueDataProcess.BlueLastMode << ','
			<< radtoangle(BlueInData.uavInput.mYawRad) << ','
			<< BlueInData.uavInput.mTAS << ','
			<< BlueInData.uavInput.mAltitude << ','
			<< BlueInData.radarInput.targetCnt << ','
			<< BlueInData.radarInput.warnCnt << ','
			<< BlueInData.missileInput.misIsLive[0] << ','
			<< BlueInData.missileInput.misIsLive[1] << ','
			<< BlueInData.missileInput.misIsLive[2] << ','
			<< BlueInData.missileInput.misIsLive[3] << ','
			<< BlueInData.missileInput.misIsLive[4] << ','
			<< BlueInData.missileInput.misIsLive[5] << ','
			<< endl;
	}
}
