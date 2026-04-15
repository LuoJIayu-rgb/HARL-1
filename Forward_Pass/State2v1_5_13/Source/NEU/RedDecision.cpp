#include "RedDecision.h"
bool RuleGetMode = false;
bool RedIsRecfile = false;
bool RedTiming = true;
double RedFiredist[MAX_MISSILE_NUM];
int RedEnemyMissilenumber;
int RedDDWarnNum = -1; //敌方导弹编号
int RedDDFlag = 0;  //进入末制导敌方导弹计数
int RedPreMozhidao = 0;
bool rl_flag = true;
ofstream RedOutMemeoryData;
using Eigen::VectorXd;
using Eigen::MatrixXd;
int redTarNum = 2;//敌机编号
//MyRedPlane = p;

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

void RedAirplaneUnit::RedGetInitData(const RedDecInit& RedInData)
{
	RedResetData();
	if (RedIsRecfile)
	{
		memcpy(&RedInitData, &RedInData, sizeof(RedDecInit));
		//RedIsRecfile = true;
		string  outFileName;
		outFileName += "D:/combat/onerelay/Ctest2/data_csv";
		//RedPlane.open("D:/2v1test/RedPlane.csv", ios::out);
		time_t nowTime = time(0);
		tm dataTime;
		string RedPlaneNum = to_string(RedInitData.planeNum);
		localtime_s(&dataTime, &nowTime);
		char con = '-';
		char filxarray[] = ".csv";
		char* filx = filxarray;
		outFileName.append(RedPlaneNum);
		outFileName.push_back(con);
		outFileName.append(std::to_string(dataTime.tm_mon + 1));
		outFileName.push_back(con);
		outFileName.append(std::to_string(dataTime.tm_mday));
		outFileName.push_back(con);
		outFileName.append(std::to_string(dataTime.tm_hour));
		outFileName.push_back(con);
		outFileName.append(std::to_string(dataTime.tm_min));
		outFileName.append(filx);
		RedOutMemeoryData.open(outFileName, ios::out);
		RedOutMemeoryData
			<< "红机当前模式" << ','
			<< "红机上一模式" << ','
			<< "红机当前航向" << ','
			<< "红机当前速度" << ','
			<< "红机当前高度" << ','
			<< "红机目标数量" << ','
			<< "红机告警数量" << ','
			<< "红机导弹0是否存活" << ','
			<< "红机导弹1是否存活" << ','
			<< "红机导弹2是否存活" << ','
			<< "红机导弹3是否存活" << ','
			<< "红机导弹4是否存活" << ','
			<< "红机导弹5是否存活" << ','
			<< endl;
	}
}

void RedAirplaneUnit::RedGetInputData(/*DecInput& RedInData,*/ PlaneState_S* p, int num)
{
	int RedPlaneindex = num;
	RedDataProcess.RedTime = p[RedPlaneindex]._battleTime;
	RedInData.uavInput.planeNum = p[RedPlaneindex]._planeID;
	RedInData.uavInput.mIsCrash = !p[RedPlaneindex]._isAlive;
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
	RedInData.uavInput.TarIsAlive = p[redTarNum]._isAlive;
	RedInData.uavInput.battlefieldtime = p[RedPlaneindex]._battleTime;

	//// 高度检测
	//if (RedInData.uavInput.mAltitude < 3000)
	//{
	//	cout << "高度过低" << endl;
	//}

	int friNum = 0;
	if (num == 0)	friNum = 1;
	else if (num == 1) friNum = 0;
	// 友方信息输入（经纬高+航向）
	RedInData.uavFriInput.Longitude = p[friNum]._longitude;
	RedInData.uavFriInput.Latitude = p[friNum]._latitude;
	RedInData.uavFriInput.Altitude = p[friNum]._altitude;
	RedInData.uavFriInput.YawRad = Angle_Range_conversion(p[friNum]._yaw);
	// 友方导弹状态和ID
	for (int i = 0; i < MAX_MISSILE_NUM; i++)
	{
		RedInData.uavFriInput.MissileLive = 0;
		RedInData.uavFriInput.radar_state = -1;
		if (p[friNum]._missileState[i]._missile_live == 1)
		{
			RedInData.uavFriInput.MissileLive = 1;
			RedInData.uavFriInput.radar_state = 0;
			RedInData.uavFriInput.MissileID = p[friNum]._missileState[i]._missileID;
			if (p[friNum]._missileState[i]._radar_state == 1)
			{
				RedInData.uavFriInput.radar_state = 1;
			}
			break;
		}
	}

	///雷达扫描敌方信息 + 友方目标信息 
	if (p[RedPlaneindex]._raderCaptureCount == 1)
	{
		// 接受雷达/告警信息(传入本机id和雷达模式)
		vector<TargetInfo> TarInfo = GetTargetInfo(p + RedPlaneindex, RedOutData.radarCtrl.radarMode);
		RedInData.targetInput[0].infoType = TarInfo[0].infoType;
		if (TarInfo[0].infoType == 0)
		{
			RedInData.targetInput[0].tmAzi = TarInfo[0].tmAzi + 90;
			RedInData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
		}
		else if (TarInfo[0].infoType == 1)//	全维粗信息（如HG和ESM告警）
		{
			//inData.targetInput[0].tmAzi = TarInfo[0].tmAzi;
			RedInData.targetInput[0].tmAzi = Cal_Heading_T(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude,
				TarInfo[0].tLongitude, TarInfo[0].tLatitude);
			RedInData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
			RedInData.targetInput[0].tAltitutde = TarInfo[0].tAltitutde;
			RedInData.targetInput[0].tID = TarInfo[0].tID;
			RedInData.targetInput[0].tLatitude = TarInfo[0].tLatitude;
			RedInData.targetInput[0].tLongitude = TarInfo[0].tLongitude;
			RedInData.targetInput[0].tmDict = TarInfo[0].tmDict;
			RedInData.targetInput[0].tPitch = TarInfo[0].tPitch;
			RedInData.targetInput[0].tRoll = TarInfo[0].tRoll;
			RedInData.targetInput[0].tVE = TarInfo[0].tVE;
			RedInData.targetInput[0].tVN = TarInfo[0].tVN;
			RedInData.targetInput[0].tVS = TarInfo[0].tVS;
			RedInData.targetInput[0].tYaw = TarInfo[0].tYaw;
		}
		else//全维精信息（如雷达扫描）
		{
			//inData.targetInput[0].tmAzi = TarInfo[0].tmAzi;
			RedInData.targetInput[0].tmAzi = Cal_Heading_T(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude,
				TarInfo[0].tLongitude, TarInfo[0].tLatitude);
			RedInData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
			RedInData.targetInput[0].tAltitutde = TarInfo[0].tAltitutde;
			RedInData.targetInput[0].tID = TarInfo[0].tID;
			RedInData.targetInput[0].tLatitude = TarInfo[0].tLatitude;
			RedInData.targetInput[0].tLongitude = TarInfo[0].tLongitude;
			RedInData.targetInput[0].tmDict = TarInfo[0].tmDict;
			RedInData.targetInput[0].tPitch = TarInfo[0].tPitch;
			RedInData.targetInput[0].tRoll = TarInfo[0].tRoll;
			RedInData.targetInput[0].tVE = TarInfo[0].tVE;
			RedInData.targetInput[0].tVN = TarInfo[0].tVN;
			RedInData.targetInput[0].tVS = TarInfo[0].tVS;
			RedInData.targetInput[0].tYaw = TarInfo[0].tYaw;
		}

	}
	else if (p[friNum]._raderCaptureCount == 1)		// 友方雷达捕获到目标
	{
		// 接受雷达/告警信息(传入本机id和雷达模式)
		vector<TargetInfo> TarInfo = GetTargetInfo(p + friNum, RedOutData.radarCtrl.radarMode);
		RedInData.targetInput[0].infoType = TarInfo[0].infoType;
		if (TarInfo[0].infoType == 0)
		{
			RedInData.targetInput[0].tmAzi = TarInfo[0].tmAzi + 90;
			RedInData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
		}
		else if (TarInfo[0].infoType == 1)//	全维粗信息（如HG和ESM告警）
		{
			//inData.targetInput[0].tmAzi = TarInfo[0].tmAzi;
			RedInData.targetInput[0].tmAzi = Cal_Heading_T(p[friNum]._longitude, p[friNum]._latitude,
				TarInfo[0].tLongitude, TarInfo[0].tLatitude);
			RedInData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
			RedInData.targetInput[0].tAltitutde = TarInfo[0].tAltitutde;
			RedInData.targetInput[0].tID = TarInfo[0].tID;
			RedInData.targetInput[0].tLatitude = TarInfo[0].tLatitude;
			RedInData.targetInput[0].tLongitude = TarInfo[0].tLongitude;
			RedInData.targetInput[0].tmDict = TarInfo[0].tmDict;
			RedInData.targetInput[0].tPitch = TarInfo[0].tPitch;
			RedInData.targetInput[0].tRoll = TarInfo[0].tRoll;
			RedInData.targetInput[0].tVE = TarInfo[0].tVE;
			RedInData.targetInput[0].tVN = TarInfo[0].tVN;
			RedInData.targetInput[0].tVS = TarInfo[0].tVS;
			RedInData.targetInput[0].tYaw = TarInfo[0].tYaw;
		}
		else//全维精信息（如雷达扫描）
		{
			//inData.targetInput[0].tmAzi = TarInfo[0].tmAzi;
			RedInData.targetInput[0].tmAzi = Cal_Heading_T(p[friNum]._longitude, p[friNum]._latitude,
				TarInfo[0].tLongitude, TarInfo[0].tLatitude);
			RedInData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
			RedInData.targetInput[0].tAltitutde = TarInfo[0].tAltitutde;
			RedInData.targetInput[0].tID = TarInfo[0].tID;
			RedInData.targetInput[0].tLatitude = TarInfo[0].tLatitude;
			RedInData.targetInput[0].tLongitude = TarInfo[0].tLongitude;
			RedInData.targetInput[0].tmDict = TarInfo[0].tmDict;
			RedInData.targetInput[0].tPitch = TarInfo[0].tPitch;
			RedInData.targetInput[0].tRoll = TarInfo[0].tRoll;
			RedInData.targetInput[0].tVE = TarInfo[0].tVE;
			RedInData.targetInput[0].tVN = TarInfo[0].tVN;
			RedInData.targetInput[0].tVS = TarInfo[0].tVS;
			RedInData.targetInput[0].tYaw = TarInfo[0].tYaw;
		}
	}
	else 
	{
		RedInData.targetInput[0].tmAzi = 0;
		RedInData.targetInput[0].tmPitch = 0;
		RedInData.targetInput[0].tAltitutde = 0;
		RedInData.targetInput[0].tID = 0;
		RedInData.targetInput[0].tLatitude = 0;
		RedInData.targetInput[0].tLongitude = 0;
		RedInData.targetInput[0].tmDict = 0;
		RedInData.targetInput[0].tPitch = 0;
		RedInData.targetInput[0].tRoll = 0;
		RedInData.targetInput[0].tVE = 0;
		RedInData.targetInput[0].tVN = 0;
		RedInData.targetInput[0].tVS = 0;
		RedInData.targetInput[0].tYaw = 0;
	}


	// 雷达目标数量输入
	//if (p[RedPlaneindex]._raderCaptureCount == 1 || p[friNum]._raderCaptureCount == 1)
	//{
	//	RedInData.radarInput.targetCnt = 1;
	//	p[RedPlaneindex]._raderCaptureCount = 1;
	//	p[friNum]._raderCaptureCount = 1;
	//}
	//else RedInData.radarInput.targetCnt = 0;

	RedInData.radarInput.targetCnt = p[RedPlaneindex]._raderCaptureCount;
	//红方导弹状态更新
	for (int i = 0; i < Max_Missile_Count; i++)
	{
		RedInData.missileInput.misIsLive[i] = p[RedPlaneindex]._missileState[i]._missile_live == 1 ? true : false;
		RedInData.missileInput.misIsOpenEye[i] = p[RedPlaneindex]._missileState[i]._radar_state == 1 ? true : false;
		RedInData.missileInput.targetID[i] = p[RedPlaneindex]._missileState[i]._targetID;
		// 新增
		RedInData.missileInput.mState[i] = p[RedPlaneindex]._missileState[i]._missile_live;
	}
	//蓝方电子战告警
	//雷达告警输入
	RedInData.radarInput.warnCnt = p[RedPlaneindex]._recvRadarWarnCount;

	int k = 0;
	for (int i = 0; i < Max_Plane_Count; i++)
	{
		if (p[redTarNum]._raderCapturePlanesID[i] == p[RedPlaneindex]._planeID)
		{
			RedInData.electronicPlaneInput[k].tID = p[redTarNum]._planeID;
			RedInData.electronicPlaneInput[k].hTargetAngle = Cal_Heading_T(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude, p[redTarNum]._longitude, p[redTarNum]._latitude);
			k++;
		}
		else
		{
			RedInData.electronicPlaneInput[k].tID = 0;
			RedInData.electronicPlaneInput[k].hTargetAngle = 0;
		}

	}

	//导弹末制导告警

	RedInData.electronicMissileInput.MisslesWarnCnt = 0;

	for (int j = 0; j < Max_Missile_Count; j++)
	{
		RedInData.electronicMissileInput.hTargetAngle[j] = 0;
		if (p[redTarNum]._missileState[j]._radar_state == 1 && p[redTarNum]._missileState[j]._targetID == p[RedPlaneindex]._planeID && p[redTarNum]._missileState[j]._missile_live == 1)
		{
			RedInData.electronicMissileInput.MisslesWarnCnt++;
			RedInData.electronicMissileInput.hTargetAngle[RedInData.electronicMissileInput.MisslesWarnCnt - 1] = Cal_Heading_T(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude, p[redTarNum]._longitude, p[redTarNum]._latitude);

			// 新增
			RedInData.electronicMissileInput.missile_longitude = p[redTarNum]._missileState[j]._longitude;	// 敌方导弹经度
			RedInData.electronicMissileInput.missile_latitude = p[redTarNum]._missileState[j]._latitude;
			RedInData.electronicMissileInput.distance_to_target = DisOfTwoPoint(p[RedPlaneindex]._longitude, p[RedPlaneindex]._latitude, p[redTarNum]._missileState[j]._longitude, p[redTarNum]._missileState[j]._latitude);  // 敌方导弹距离自身的距离
		}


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
	RedDataProcess.RedLastEnemyLocation = { -1, -1 };

	// 全局初始化 
	RedGlobalInit();

}

int  RedAirplaneUnit::RedGetModeRelay()
{
	if (RedInData.radarInput.targetCnt == 0)    //无定位信息（选搜索、躲避、迂回）
	{
		if (RedDataProcess.RedWarnNum == 0) //无敌机导弹末制导告警（选搜索、迂回）
		{
			return RedSearch_Mode;
		}
		else //有敌机导弹末制导告警（选躲避）
		{
			RedDataProcess.RedTempTime = 0;
			RedTiming = true;
			return RedEvade_Mode;
		}
	}
	else //有定位信息（躲避、中制导、攻击、迂回）
	{
		if (RedDataProcess.RedWarnNum == 0) //无敌机导弹末制导（选中制导、攻击、迂回）  //|| modelTime[DD_warnNum] == 0
		{
			// 满足自身发射条件且友方有导弹存活(最好有我方导弹在中制导)
			if (RedInData.uavFriInput.MissileLive==1)
			{
				// 有定位信息+导弹锁定
				return FireRelayMode;
			}
			else {
				return RedSearch_Mode;
			}
			//return FireRelayMode;
		}
		else  //有敌机导弹末制导，选躲避
		{
			RedDataProcess.RedTempTime = 0;
			RedTiming = true;
			return RedEvade_Mode;
		}
	}
	//return RedDataProcess.RedMode;
}

int RedAirplaneUnit::RedGetModeAttack()
{
	if (RedInData.radarInput.targetCnt == 0 && RedDataProcess.RedMissleNumber > 0 && RedInData.missileInput.misIsLive[RedDataProcess.RedMissleNumber - 1]
		&& RedInData.missileInput.misIsOpenEye[RedDataProcess.RedMissleNumber - 1] == false && PlaneRed1.RedDataProcess.isRedRelayCaptured == 1)
	{
		return RedRollout_Mode;
	}
	if (RedInData.radarInput.targetCnt == 0)    //无定位信息（选搜索、躲避、迂回）
	{
		if (RedDataProcess.RedWarnNum == 0) //无敌机导弹末制导告警（选搜索、迂回）
		{
			return RedSearch_Mode;
		}
		else //有敌机导弹末制导告警（选躲避）
		{
			RedDataProcess.RedTempTime = 0;
			RedTiming = true;
			return RedEvade_Mode;
		}
	}
	else //有定位信息（躲避、中制导、攻击、迂回）
	{
		if (RedDataProcess.RedWarnNum == 0) //无敌机导弹末制导
		{
			if (RedDataProcess.RedMissleNumber > 0 && RedInData.missileInput.misIsLive[RedDataProcess.RedMissleNumber - 1] 
				&& RedInData.missileInput.misIsOpenEye[RedDataProcess.RedMissleNumber - 1]==false)
			{
				// 制导机有目标
				if (PlaneRed1.RedDataProcess.isRedRelayCaptured == 1)
				{
					return RedRollout_Mode;
				}
				else return RedMedium_Guidance_Mode;

			}
			else return RedAttack_Mode;

		}
		else  //有敌机导弹末制导，选躲避
		{
			return RedEvade_Mode;
		}
	}
}

void RedAirplaneUnit::RedSearchDec(const RedDecInput& RedInput, RedDecOutput& RedOutput)
{
	int idx = -100;
	if (RedInput.uavInput.planeNum == 10010)
	{
		idx = 0;
	}
	else if(RedInput.uavInput.planeNum == 10011)
	{
		idx = 1;
	}
	double lat1 = PlaneRed2.RedInData.uavInput.mLatitude;
	double lon1 = PlaneRed2.RedInData.uavInput.mLongitude;
	double heading = PlaneRed2.RedInData.uavInput.mYawRad;
	lat1 *= GR_to_R;
	lon1 *= GR_to_R;
	double angularDistance = -20000 / EARTH_RADIUS;

	// 计算终点纬度
	double lat2 = asin(sin(lat1) * cos(angularDistance) +
		cos(lat1) * sin(angularDistance) * cos(heading));

	// 计算终点经度
	double lon2 = lon1 + atan2(sin(heading) * sin(angularDistance) * cos(lat1),
		cos(angularDistance) - sin(lat1) * sin(lat2));
	if (idx == 0)
	{
		sVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, lon2 * R_to_GR, lat2 * R_to_GR);
	}
	else
	{
		sVs.Desire_Angle = angleStandardization(RedInput.uavInput.mYawRad * R_to_GR);
	}
	if (RedDataProcess.RedRadatWarnNum != 0) //敌机雷达告警dataProcess.RadatWarnNum.size() != 0
	{
		sVs.Desire_Angle = RedInput.electronicPlaneInput[0].hTargetAngle; //方位角
		sVs.searchState = 1;
		RedControlCommand.controlCmd[idx].Yaw_expect = sVs.Desire_Angle;	// 攻击机转弯是因为有雷达告警
		RedControlCommand.controlCmd[idx].Velocity_expect = 340;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;
		sVs.done1 = 1;
	}
	else 
	{
		if (RedDataProcess.RedLastEnemyLocation[0] == -1 && RedDataProcess.RedLastEnemyLocation[1] == -1)
		{
			if (idx == 0)
			{
				//sVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, lon2 * R_to_GR, lat2 * R_to_GR);
				sVs.Desire_Angle = angleStandardization(RedInput.uavInput.mYawRad * R_to_GR);
			}
			else
			{
				sVs.Desire_Angle = angleStandardization(RedInput.uavInput.mYawRad * R_to_GR);
			}		
			sVs.searchState = 0;
		}
		else
		{
			sVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedDataProcess.RedLastEnemyLocation[0], RedDataProcess.RedLastEnemyLocation[1]);
			sVs.searchState = 1;
		}
		RedControlCommand.controlCmd[idx].Yaw_expect = sVs.Desire_Angle;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;
	}
	if (idx == 0)
	{
		if (RedInput.radarInput.targetCnt > 0)
		{
			// 朝着目标飞
			RedControlCommand.controlCmd[idx].Yaw_expect = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, PlaneRed2.RedInData.targetInput[0].tLongitude, PlaneRed2.RedInData.targetInput[0].tLatitude);
		}
		RedControlCommand.controlCmd[idx].Velocity_expect = 340;
	}
	else if(idx == 1)
	{
		RedControlCommand.controlCmd[idx].Velocity_expect = 340;
	}
	RedOutData.radarCtrl.isOpen = true;
	RedOutData.radarCtrl.radarMode = RM_Normal;
}

void RedAirplaneUnit::RedAttackDec(const RedDecInput& RedInput, RedDecOutput& RedOutput)
{
	//dataProcess.Is_Maneuver_Right = AttackDec(input, output, dataProcess);
	//dataProcess.Is_Maneuver_Right = true;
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
		RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); //期望航向角
	double Yaw_Angle = radtoangle(RedInput.uavInput.mYawRad); //当前航向角
	double Delta_Yaw_Angle = 20;
	aVs.Desire_Angle = angleStandardization(Expect_Heading_Angle); //期望航向角
	int a = RedInput.uavInput.planeNum;
	if (isAngleEnough(Delta_Yaw_Angle, Expect_Heading_Angle, Yaw_Angle)) //满足航向角条件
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
		RedControlCommand.controlCmd[idx].Yaw_expect = aVs.Desire_Angle;	// 给的svs
		RedControlCommand.controlCmd[idx].Velocity_expect = 400;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;
		aVs.done1 = 1;
	}

}

void RedAirplaneUnit::oneFireAndoneRelay(const RedDecInput& RedInput, RedDecOutput& RedOutput, PlaneState_S* p, int index)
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
	if (RedInput.radarInput.targetCnt != 0)
	{
		if (friendID != -1 && !frVs1.radar_change)
		{
			SetRelayGuidanceMode(p + 1, missileID, friendID);	// 设置制导机雷达状态和目标
			// frVs1.radar_change = true;
		}
	}
	double Azimuth = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
		RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);
	//cout << "RedInput.uavInput.mLongitude:" << RedInput.uavInput.mLongitude << " RedInput.uavInput.mLatitude:" << RedInput.uavInput.mLatitude
	//	<< " RedInput.targetInput[0].tLongitude:" << RedInput.targetInput[0].tLongitude << " RedInput.targetInput[0].tLatitude:" << RedInput.targetInput[0].tLatitude << endl;
	//cout << "Azimuth: " << Azimuth << endl;

	//if (radtoangle(RedInput.uavInput.mYawRad) > Azimuth) //+15
	//{
	//	frVs1.Desire_Angle = angleStandardization(Azimuth + 15);
	//}
	//else //-15
	//{
	//	frVs1.Desire_Angle = angleStandardization(Azimuth - 15);
	//}
	frVs1.Desire_Angle = angleStandardization(Azimuth + 15 * (index - 2));
	//frVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
	//	RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); //期望航向角
	//if (frVs1.done1 == 0)
	//{
	RedControlCommand.controlCmd[0].Yaw_expect = frVs1.Desire_Angle;
	RedControlCommand.controlCmd[0].Velocity_expect = 300;
	RedControlCommand.controlCmd[0].Height_expect = 8000;

		/*RedOutput.radarCtrl.radarMode = RelayGuidance;*/
	//}
}

void RedAirplaneUnit::oneFireAndoneRelay_10011(const RedDecInput& RedInput, RedDecOutput& RedOutput, PlaneState_S* p)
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
		SetRelayGuidanceMode(p, missileID, friendID);	// 设置制导机雷达状态和目标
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
	//frVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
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

void RedAirplaneUnit::RedZhanWeiDec(const RedDecInput& RedInput, RedDecOutput& RedOutput, PlaneState_S* p)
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
	//zVs.Desire_Angle = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); //期望航向角
	if (zVs.done1 == 0)
	{
		RedControlCommand.controlCmd[1].Height_expect = 8000;
		RedControlCommand.controlCmd[1].Yaw_expect = RedInput.uavInput.mYawRad * R_to_GR;
		RedControlCommand.controlCmd[1].Velocity_expect = 340;
		zVs.done1 = 1;
	}
}

void RedAirplaneUnit::RedMidGuidanceDec(const RedDecInput& RedInput, RedDecOutput& RedOutput)
{
	//Mid_Guidance_Decision(input, output, dataProcess);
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
	if (radtoangle(RedInput.uavInput.mYawRad) > Azimuth) //+15
	{
		mVs.Desire_Angle = angleStandardization(Azimuth + 30);
	}
	else //-15
	{
		mVs.Desire_Angle = angleStandardization(Azimuth - 30);
	}

	if (mVs.done1 == 0)
	{
		RedControlCommand.controlCmd[idx].Yaw_expect = mVs.Desire_Angle;
		RedControlCommand.controlCmd[idx].Velocity_expect = 340;
		RedControlCommand.controlCmd[idx].Height_expect = 8000;

		//mVs.done1 = 1;
	}
	//RedControlCommand.controlCmd[0].Height_expect = 8000;
	//RedControlCommand.controlCmd[0].Yaw_expect = dVs.Desire_Angle;
	//RedControlCommand.controlCmd[0].Velocity_expect = 420;

}

void RedAirplaneUnit::RedEvadeDec(const RedDecInput& RedInput, RedDecOutput& RedOutput)
{
	//cout << "RedEvadeDec" << endl;
	//EvadeDec(input, output, dataProcess);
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
		// eVs.desire_Speed = Get_Desire_Speed(RedInput.uavInput.mTAS); //基于态势计算
		eVs.desire_Speed = 440;
		eVs.desire_Height = Get_Desire_Height(RedInput.uavInput.mAltitude); //基于态势计算
		RedEnemyMissilenumber++;
	}

	//Horizontal_Rotation_Maneuver(input, output, dataProcess.warnNum, dataProcess);
	double base_heading_angle = RedInput.electronicPlaneInput[0].hTargetAngle;//敌（导弹）我方位角
	//std::cout << "&&&&&&&&&&&&&&&&&&&&&&&&&base_heading_angle = " << base_heading_angle << std::endl;
	double angle1 = 0, angle2 = 0;
	double myYaw = radtoangle(RedInput.uavInput.mYawRad);
	//Dist = DisOfTwoPoint(input.uavInput.mLongitude, input.uavInput.mLatitude, input.targetInput.tLongitude[input.targetInput.cnt - 1], input.targetInput.tLatitude[input.targetInput.cnt - 1]); //敌我距离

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
	if (eVs.Maneuver == 1)
	{
		angle1 = fabs((myYaw - (base_heading_angle + 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle + 90))) : fabs((myYaw - (base_heading_angle + 90)));
		angle2 = fabs((myYaw - (base_heading_angle - 90))) > 180 ? 360 - fabs((myYaw - (base_heading_angle - 90))) : fabs((myYaw - (base_heading_angle - 90)));
		if (eVs.Done2 == false) //仅计算一次
		{
			if (angle1 <= angle2)
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) + 150);
				eVs.desire_angle = angleStandardization(base_heading_angle + 90); //大过载期望航向
				eVs.LR = 1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 90); //大过载期望航向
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
		if (eVs.Done2 == false) //仅计算一次
		{
			if (angle1 <= angle2)
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) + 150);
				eVs.desire_angle = angleStandardization(base_heading_angle + 150); //大过载期望航向
				eVs.LR = 1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 150); //大过载期望航向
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
		if (eVs.Done2 == false) //仅计算一次
		{
			if (angle1 <= angle2)
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) + 150);
				eVs.desire_angle = angleStandardization(base_heading_angle + 180); //大过载期望航向
				eVs.LR = 1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 180); //大过载期望航向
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
		if (eVs.Done2 == false) //仅计算一次
		{
			if (angle1 <= angle2)
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) + 150);
				eVs.desire_angle = angleStandardization(base_heading_angle + 180); //大过载期望航向
				eVs.LR = 1;
			}
			else
			{
				// desire_angle = angleStandardization(radtoangle(input.uavInput.mYawRad) - 150);
				eVs.desire_angle = angleStandardization(base_heading_angle - 180); //大过载期望航向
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
	case(1):
	{
		Evade39(eVs, RedInData, RedControlCommand);
		break;
	}
	case(2):
	{
		Evade848(eVs, RedInData, RedControlCommand);
		break;
	}
	case(3):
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

void RedAirplaneUnit::RedDetourDec(const RedDecInput& RedInput, RedDecOutput& RedOutput)
{
	double eSpeed;
	double eHeight;
	if (RedDataProcess.RedLastMode != RedDetour_Mode)
	{
		dVs.done1 = 0;
		dVs.Desire_Angle = 0;
		dVs.finish_flag = false;
	}
	if (RedInput.radarInput.targetCnt != 0)                                 //  有定位信息
	{
		double AZI = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
			RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); //计算方位角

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

			//output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
		}
		else
		{
			dVs.Desire_Angle = angleStandardization(AZI - 180);
			eSpeed = Crusie_Speed;
			eHeight = Optimal_Height;

			//output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
		}
	}
	else                                        //  无定位信息
	{
		dVs.Desire_Angle = radtoangle(RedInput.uavInput.mYawRad);      //  固定航向
		eSpeed = Crusie_Speed;
		eHeight = Optimal_Height;

		//output.uavCtrl.ePitchPath_rad = Pinth_Angle_Range_conversion(0);
	}
	if (dVs.done1 == 0)
	{
		RedControlCommand.controlCmd[0].Height_expect = 8000;
		RedControlCommand.controlCmd[0].Yaw_expect = dVs.Desire_Angle;
		RedControlCommand.controlCmd[0].Velocity_expect = 420;
		dVs.done1 = 1;
	}

}

void RedAirplaneUnit::RedRolloutDec(const RedDecInput& RedInput, RedDecOutput& RedOutput)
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

bool RedAirplaneUnit::RedIsPosRight(const RedDecInput& RedInput, RedDecOutput& RedOutput)
{
	// return RedDataProcess.RedIsManeuverRight;
	double Expect_Roll_Angle = 0;
	double Expect_Pitch_Angle = 0;
	double Roll_Angle = radtoangle(RedInput.uavInput.mRollRad);
	double Pitch_Angle = radtoangle(RedInput.uavInput.mPitchRad);
	double Delta_Roll_Angle = 5;
	double Delta_Pitch_Angle = 5;

	if (RedDataProcess.RedIsManeuverRight == true) //非攻击状态一直为false
	{
		//主动配平
		bool test2 = false;
		if (isAngleEnough(Delta_Roll_Angle, 0, Roll_Angle) && isAngleEnough(Delta_Pitch_Angle, 0,Pitch_Angle)) //满足配平条件
		{
			return true;
		}
		else
		{
			if (RedDataProcess.RedDist > 50000) //远距离主动配平，否则直接甩弹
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
			else if (RedDataProcess.RedDist > 20000) //小于20KM不会发弹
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

bool RedAirplaneUnit::RedIsNeedShoot(const RedDecInput& RedInput, RedDecOutput& RedOutput)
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

void RedAirplaneUnit::RedFireControl(const RedDecInput& RedInput, RedDecOutput& RedOutput)
{
	RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = false;
	if (RedDataProcess.RedMissleNumber < 6)
	{
		if (RedDataProcess.RedMissleNumber > 5)
		{
			cout << "连续发弹bug" << endl;
		}
		if (RedInput.radarInput.targetCnt > 0 && RedIsPosRight(RedInput, RedOutput) && RedIsNeedShoot(RedInput, RedOutput))
		{
			RedDataProcess.RedAttackCount = 0;
			RedDataProcess.RedTgtWaringTimes = 0;                                     // 刷新一轮攻击的记录目标雷达的探测时长
			RedDataProcess.RedMissileShootTimeSpace = 0;
			// 导弹发射指令

			RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = true;
			RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber] = RedInput.targetInput[0].tID;

			//记录发射距离
			RedDataProcess.RedFireDist[RedDataProcess.RedMissleNumber] = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
				RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);

			++RedDataProcess.RedMissleNumber;
			//cout << "mode1:  " << "Fire " << RedDataProcess.RedMissleNumber << " tgtWaringTimes  " << RedDataProcess.RedTgtWaringTimes << endl;
		}
		else if (RedInput.radarInput.targetCnt > 0 && RedIsNeedAgainShoot(RedInput) && RedDataProcess.RedMissileLiveNumber > 0 && RedDataProcess.RedMissileLiveNumber < 2)
		{
			RedDataProcess.RedAttackCount = 0;
			RedDataProcess.RedTgtWaringTimes = 0;                                     // 刷新一轮攻击的记录目标雷达的探测时长
			RedDataProcess.RedMissileShootTimeSpace = 0;
			// 导弹发射指令

			RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = true;
			RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber] = RedInput.targetInput[0].tID;

			//记录发射距离

			RedDataProcess.RedFireDist[RedDataProcess.RedMissleNumber] = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
				RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);

			++RedDataProcess.RedMissleNumber;
			//cout << "mode2:  " << "Fire " << RedDataProcess.RedMissleNumber << " tgtWaringTimes  " << RedDataProcess.RedTgtWaringTimes << endl;
		}
		//else if (RedInput.radarInput.targetCnt > 0 && RedDataProcess.RedDist <= 36000 && isAngleEnough(30, RedInput.uavInput.mYawRad * R_to_GR, RedDataProcess.RedAzimuth) && RedDataProcess.RedMode == RedEvade_Mode && RedDataProcess.RedMissileLiveNumber == 0)
		//{
		//	RedDataProcess.RedAttackCount = 0;
		//	RedDataProcess.RedTgtWaringTimes = 0;                                     // 刷新一轮攻击的记录目标雷达的探测时长
		//	RedDataProcess.RedMissileShootTimeSpace = 0;
		//	// 导弹发射指令

		//	RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = true;
		//	RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber] = RedInput.targetInput[0].tID;

		//	//记录发射距离

		//	RedDataProcess.RedFireDist[RedDataProcess.RedMissleNumber] = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude,
		//		RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude);

		//	++RedDataProcess.RedMissleNumber;
		//	//cout << "mode3:  " << "Fire " << RedDataProcess.RedMissleNumber << " tgtWaringTimes  " << RedDataProcess.RedTgtWaringTimes << endl;
		//}
		//// 用于接力制导，制导机不发弹
		//if (RedInput.uavInput.planeNum == 10010)
		//{
		//	RedDataProcess.RedMissleNumber = 0;		// 火控函数里红1不发弹
		//	RedOutData.missileCtrl.isLaunch[RedDataProcess.RedMissleNumber] = false;
		//}
	}
}

int  RedAirplaneUnit::RedGetAttackSituation(const RedDecInput& RedInput)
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
		return 0; //迎击
	}
	else if ((Delta_Yaw_Angle > -270 && Delta_Yaw_Angle <= -225) || (Delta_Yaw_Angle >= -135 && Delta_Yaw_Angle <= -45) || (Delta_Yaw_Angle >= 45 && Delta_Yaw_Angle <= 90))
	{
		return 1; //侧击
	}
	else if (Delta_Yaw_Angle > -45 && Delta_Yaw_Angle <= 45)
	{
		return 2; //追击
	}
	else
	{
		return -1; //不满足进攻条件
	}
}

void RedAirplaneUnit::RedGetProcessedData(const RedDecInput& RedInput, RedDecOutput& RedOutput)
{
	RedDataProcess.isRedRelayCaptured = 0;
	if (RedInput.radarInput.targetCnt != 0)
	{
		RedDataProcess.RedAzimuth = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[0].tLongitude,
			RedInput.targetInput[0].tLatitude); //当前敌我方位角
		RedDataProcess.RedDist = DisOfTwoPoint(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedInput.targetInput[0].tLongitude, RedInput.targetInput[0].tLatitude); //敌我距离
		RedDataProcess.isRedRelayCaptured = 1;
	}
	else
	{
		RedDataProcess.RedAzimuth = 0;
		RedDataProcess.RedDist = 0;
	}
	RedDataProcess.RedAzimuth_H = Cal_Heading_T(RedInput.uavInput.mLongitude, RedInput.uavInput.mLatitude, RedDataProcess.RedLastEnemyLocation[0], RedDataProcess.RedLastEnemyLocation[1]); //历史敌我方位角

	// 更新敌我方位角
	if (RedDataProcess.RedRadatWarnNum != 0)
	{
		RedDataProcess.RedAzimuth = RedInput.electronicPlaneInput[0].hTargetAngle;
		RedDataProcess.RedAzimuth_H = RedInput.electronicPlaneInput[0].hTargetAngle;
	}
	// 记录历史距离
	if (RedInput.radarInput.targetCnt > 0)
	{
		RedDataProcess.RedLastDist = RedDataProcess.RedDist;
	}

	RedDataProcess.RedAttackSitutation = RedGetAttackSituation(RedInput); //攻击态势
	RedDataProcess.RedIsManeuverRight = false; //初始化机动标志位

	// 判断当前导弹存活数量
	RedDataProcess.RedMissileLiveNumber = 0; //初始化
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

bool RedAirplaneUnit::RedIsNeedAgainShoot(const RedDecInput& RedInput)
{
	if (RedDataProcess.RedMissleNumber > 0 && RedInput.missileInput.misIsOpenEye[RedDataProcess.RedMissleNumber - 1] == 1)
	{

		if (RedDataProcess.RedDist <= 50000 && isAngleEnough(30, RedInput.uavInput.mYawRad * R_to_GR, RedDataProcess.RedAzimuth) && RedDataProcess.RedMissileShootTimeSpace > 27)   // 满足压制条件
		//if (RedDataProcess.RedDist <= 50000 && isAngleEnough(30, RedInput.uavInput.mYawRad * R_to_GR, RedDataProcess.RedAzimuth))   // 满足压制条件
		{
			//cout << " again shoot !!!!!!" << endl;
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

void RedAirplaneUnit::Evade39(RedEvadeVariables& evs, const RedDecInput& RedInput, Control& RedControlCommand)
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
	bool  isangleok = fabs(angleStandardization(RedInData.uavInput.mYawRad) - evs.desire_angle) < 5;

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

void RedAirplaneUnit::Evade848(RedEvadeVariables& evs, const RedDecInput& RedInput, Control& RedControlCommand)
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
	bool  isangleok = fabs(angleStandardization(RedInData.uavInput.mYawRad) - evs.desire_angle) < 5;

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

void RedAirplaneUnit::EvadeBack(RedEvadeVariables& evs, const RedDecInput& RedInput, Control& RedControlCommand)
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
	bool  isangleok = fabs(angleStandardization(RedInData.uavInput.mYawRad) - evs.desire_angle) < 5;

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

void RedAirplaneUnit::DecisionInit(const RedDecInit& RedDecison_Plane)
{
	RedReInit();
	RedGetInitData(RedDecison_Plane);
}

void RedAirplaneUnit::RedDecMaking(PlaneState_S* p, const int mode, int num)
{
	int modified_mode = 0;	// 初始化映射后mode
	int index = 0;			// 接力制导对应角度index
	int Missile_Count = 0; //导弹计数
	//Count_Time = dataProcess.Time;
	int lastwarn_num = 0;
	lastwarn_num = RedDataProcess.RedWarnNum;
	RedDataProcess.RedWarnNum = RedInData.electronicMissileInput.MisslesWarnCnt; //导弹末制导告警
	// cout << "目标数量" << RedInData.radarInput.targetCnt << endl;

	//无危胁时间的二次躲避
	if (lastwarn_num > RedDataProcess.RedWarnNum && lastwarn_num > 1 && RedDataProcess.RedLastMode == 6)
	{
		//cout << "lastwarn_num = " << lastwarn_num << "    dataProcess.warnNum = " << RedDataProcess.RedWarnNum << endl;
		RedDataProcess.RedAgainevade = 1;
		RedDataProcess.RedEvadeCurWarnNum = RedDataProcess.RedWarnNum;
	}
	if (RedDataProcess.RedEvadeCurWarnNum - RedDataProcess.RedWarnNum == 1 && RedDataProcess.RedAgainevade > 0)
	{
		RedDataProcess.RedAgainevade = 0;
	}

	//有威胁时间的二次躲避
	/*if (modelTime[DD_warnNum] == 0 && lastwarn_num > 1 && dataProcess.Last_Mode == 3)
	{
		cout << "lastwarn_num = " << lastwarn_num << "    dataProcess.warnNum = " << dataProcess.warnNum.size() << endl;
		dataProcess.againevade = 1;
		dataProcess.evadeCurWarnNum = dataProcess.warnNum.size();
	}
	if (dataProcess.evadeCurWarnNum - dataProcess.warnNum.size() == 1 && dataProcess.againevade > 0)
	{
		dataProcess.againevade = 0;
	}*/

	if (1) //1s周期
	{
		RedGetProcessedData(RedInData, RedOutData);
		RedDataProcess.RedWarnNum = RedInData.electronicMissileInput.MisslesWarnCnt; //导弹末制导告警
		RedDataProcess.RedRadatWarnNum = RedInData.radarInput.warnCnt; //雷达告警
		//GetTgtRadarWarningTimes();


		//机动决策
		if (num == 0)
		{
			if (rl_flag)
			{
				if (mode > 2)
				{
					modified_mode = 3;
					index = mode - 3;
					RedDataProcess.RedMode = modified_mode;
				}
				else RedDataProcess.RedMode = mode;
			}
			else		RedDataProcess.RedMode = RedGetModeRelay();
		}
		else
		{
			//if(rl_flag)	RedDataProcess.RedMode = mode;
			//else	RedDataProcess.RedMode = RedGetModeAttack();
			RedDataProcess.RedMode = RedGetModeAttack();
		}
		/*if(initData.planeType == 0)
		cout << "(1001)Red dataProcess.mode = " << dataProcess.mode << endl;
		else
		cout << "(1002)Red dataProcess.mode = " << dataProcess.mode << endl;*/

		if (RedDataProcess.RedMode != 6)
		{
			RedDataProcess.RedAgainevade = 0;
		}
		if (RedDataProcess.RedLastMode == 6 && RedDataProcess.RedMode != 6) //回合完成，重新计算最佳高度
		{
			RedDataProcess.RedDesireHeight = RedDataProcess.RedDesireHeight - 2000;
		}

		if (RedDataProcess.RedMode != 5 && RedDataProcess.RedMode != 0 && RedDataProcess.RedMissleNumber > 0 && RedInData.missileInput.misIsOpenEye[RedDataProcess.RedMissleNumber - 1])
		{

			//cout << "missile number:" << RedDataProcess.RedMissleNumber << "    MisIsOpenEye!!!!!!!!!!!!!!!!!" << endl;
		}

		switch (RedDataProcess.RedMode)
		{
			case(RedSearch_Mode):
			{
				RedSearchDec(RedInData, RedOutData);
				break;
			}
			case(FireRelayMode):
			{
				oneFireAndoneRelay(RedInData, RedOutData, p, index);
				break;
			}
			case(ZhanWei_Mode):
			{
				RedZhanWeiDec(RedInData, RedOutData, p);
				break;
			}
			case(RedMedium_Guidance_Mode):
			{
				RedMidGuidanceDec(RedInData, RedOutData);
				break;
			}
			case(RedAttack_Mode):
			{
				//dataProcess.Off_Axis_Angle = Get_OffAxis_Angle(inData.uavInput.mLongitude, inData.uavInput.mLatitude, inData.targetInput.tLongitude[inData.targetInput.cnt - 1], inData.targetInput.tLatitude[inData.targetInput.cnt - 1]); //计算离轴角
				RedAttackDec(RedInData, RedOutData);
				break;
			}
			case(RedEvade_Mode):
			{
				RedEvadeDec(RedInData, RedOutData);
				RedDataProcess.RedEnemyCurMissleNumber = RedEnemyMissilenumber;
				break;
			}
			case(RedDetour_Mode):
			{
				RedDetourDec(RedInData, RedOutData);
				break;
			}
			case(RedRollout_Mode):
			{
				RedRolloutDec(RedInData, RedOutData);
				break;
			}
			default:
			{
				break;
			}
		}
		//火控决策
		RedFireControl(RedInData, RedOutData); //火控函数
		//if (num == 1)
		//{
		//	cout << "RedControlCommand.controlCmd[1].Yaw_expect:" << RedControlCommand.controlCmd[1].Yaw_expect << endl;
		//}
		//状态更新
		if (RedDataProcess.RedLastMode == -1 && RedDataProcess.RedMode == RedSearch_Mode)
		{
			RedDataProcess.RedLastMode = -1;
		}
		else
		{
			RedDataProcess.RedLastMode = RedDataProcess.RedMode;
		}
		RedDataProcess.RedLastMode = RedDataProcess.RedMode; //2024.6.8加
		if (RedInData.radarInput.targetCnt != 0) // 记录敌机坐标
		{
			RedDataProcess.RedLastEnemyLocation[0] = RedInData.targetInput[0].tLongitude;
			RedDataProcess.RedLastEnemyLocation[1] = RedInData.targetInput[0].tLatitude;
		}

	}

}

void RedAirplaneUnit::RedOutputData(PlaneState_S* p, int num)
{

	//SetRadarMode(p + num , RM_Normal);
	p[num]._pitch = MyRedPlane[num]._pitch;
	p[num]._pitch_ctrl = MyRedPlane[num]._pitch_ctrl;
	p[num]._roll = MyRedPlane[num]._roll;
	p[num]._roll_ctrl = MyRedPlane[num]._roll_ctrl;
	p[num]._yaw = MyRedPlane[num]._yaw;
	p[num]._yaw_ctrl = MyRedPlane[num]._yaw_ctrl;
	p[num]._throttle = MyRedPlane[num]._throttle;
	if (RedOutData.missileCtrl.isLaunch[6 - p[num]._missileCount] && p[num]._isAlive)
	{
		p[num]._raderState = 2;		// track模式
		p[num]._isShoot = true;
		p[num]._targetID = RedOutData.missileCtrl.lockOn[RedDataProcess.RedMissleNumber - 1];
	}
	
}

void RedAirplaneUnit::RedDecisionRun(PlaneState_S* p,int mode, int num)
{
	//RedGetInputData(p, num);		// 更新决策输入数据
	RedDecMaking(p, mode, num);
	memcpy(&MyRedPlane, p, sizeof(MyRedPlane));//获取状态
	int memID[2] = { 10010,10011 };
	controlRun(MyRedPlane, memID, RedControlCommand);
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
double dis_superiority(Point& mine, Point& enemy)
{
	double final_dist = DisOfTwoPoint(mine.x, mine.y, enemy.x, enemy.y);
	final_dist = sqrt(pow(final_dist, 2) + pow(abs(mine.z-enemy.z), 2));
	if (final_dist > RADAR_RANGE)
	{
		return 0.1839 * exp((final_dist - 40000) / (40000 - RADAR_RANGE)); //40000自己设的数（导弹最大发射距离）
	}
	else if (final_dist > 40000)
	{
		return 0.5 * exp((final_dist - 40000) / (40000 - RADAR_RANGE));
	}
	else if (final_dist > 20000)  //20000自己设的数（目标不可逃逸最大距离）
	{
		return pow(2, ((final_dist - 20000) / (20000 - 40000)));
	}
	else if (final_dist > 15000) //15000自己设的数（目标不可逃逸最小距离）
	{
		return 1;
	}
	else
	{
		return pow(2, ((final_dist - 20000) / (20000 - 100)));
	}
}

double tar_ang_superiority(Point& mine, Point& enemy) //看我机对目标的方位角和我机航向角之间差值，差值越小，攻击得分越高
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

double ang_superiority(Point& mine, Point& enemy) //看我机对目标的方位角和目标航向角之间差值，差值越小，代表我机朝着敌机屁股，不利于攻击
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
double vel_superiority(Point& mine, Point& enemy)
{
	double velRatio = mine.v / enemy.v;
	if (velRatio > 1.5)
		return 1;
	else if (velRatio > 0.6)
		return velRatio - 0.5;
	else
		return 0.1;
}
double height_superiority(Point& mine, Point& enemy)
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
double attack_grade(Point& mine, Point& enemy)   //计算总的攻击得分
{
	double dis_grade = dis_superiority(mine, enemy);
	double angle_grade1 = ang_superiority(mine, enemy);
	double angle_grade2 = tar_ang_superiority(mine, enemy);
	double vel_grade = vel_superiority(mine, enemy);
	double hei_grade = height_superiority(mine, enemy);
	return 0.3 * dis_grade + 0.25 * angle_grade1 + 0.25 * angle_grade2 + 0.1 * vel_grade + 0.1 * hei_grade;
}



double dis_superiority1(Point& mine, Point& enemy)
{
	double final_dist = DisOfTwoPoint(mine.x, mine.y, enemy.x, enemy.y);
	final_dist = sqrt(pow(final_dist, 2) + pow(abs(mine.z - enemy.z), 2));
	return exp(-((final_dist - 20000) / 80000));
}

double tar_ang_superiority1(Point& mine, Point& enemy) //看我机对目标的方位角和我机航向角之间差值，差值越小，攻击得分越高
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

double ang_superiority1(Point& mine, Point& enemy) //看我机对目标的方位角和目标航向角之间差值，差值越小，代表我机朝着敌机屁股，不利于攻击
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
double vel_superiority1(Point& mine, Point& enemy)
{
	double velRatio = mine.v / enemy.v;
	if (velRatio > 1.5)
		return 1;
	else if (velRatio > 0.6)
		return velRatio - 0.5;
	else
		return 0.1;
}
double height_superiority1(Point& mine, Point& enemy)
{
	double hr = mine.z / enemy.z;
	return 1 - exp(-hr);
}
double attack_grade1(Point& mine, Point& enemy)   //计算总的攻击得分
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