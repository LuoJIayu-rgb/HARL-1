//#include "RedPlaneGetData.h"
//
//void InitSinglePlane(const DecInit& data)
//{
//	memcpy(&initData, &data, sizeof(DecInit));
//}
//void getInputData(PlaneState_S* p)
//{
//	int planeindex = 0;
//	if (initData.planeNum == 10010)
//	{
//		planeindex = 0;
//
//	}
//	else if(initData.planeNum == 10011)
//	{
//		planeindex = 1;
//	}
//
//	inData.uavInput.planeNum = p[planeindex]._planeID;
//	inData.uavInput.mAltitude = p[planeindex]._altitude;
//	inData.uavInput.mIsCrash = !p[planeindex]._isAlive;
//	inData.uavInput.mYawRad = angletorad(p[planeindex]._yaw);
//	inData.uavInput.mRollRad = angletorad(p[planeindex]._roll);
//	inData.uavInput.mPitchRad = angletorad(p[planeindex]._pitch);
//	inData.uavInput.mVE = p[planeindex]._velocity_east;
//	inData.uavInput.mVN = p[planeindex]._velocity_north;
//	inData.uavInput.mVS = -p[planeindex]._velocity_downward;
//	inData.uavInput.mTAS = p[planeindex].TAS;
//	inData.uavInput.mLongitude = p[planeindex]._longitude;
//	inData.uavInput.mLatitude = p[planeindex]._latitude;
//	inData.uavInput.mAltitude = p[planeindex]._altitude;
//
//	///雷达告警输入
//	inData.radarInput.targetCnt = p[planeindex]._raderCaptureCount;
//	inData.radarInput.warnCnt = p[planeindex]._recvRadarWarnCount;
//	//cout << "inData.radarInput.targetCnt			" << inData.radarInput.targetCnt << endl;
//	/*cout << "p[planeindex]._recvRadarWarnCount;		" << p[planeindex]._recvRadarWarnCount << endl;
//	cout << "inData.radarInput.warnCnt				" << inData.radarInput.warnCnt << endl;*/
//	///雷达扫描敌方信息
//	int targetID = -1;
//	if (p[planeindex]._raderCaptureCount == 1)
//	{
//		if (p[planeindex]._raderCapturePlanesID[0] == 20010)
//		{
//			targetID = 2;
//		}
//		else if (p[planeindex]._raderCapturePlanesID[0] = 20011)
//		{
//			targetID = 3;
//		}
//		vector<TargetInfo> TarInfo = GetTargetInfo(p + planeindex, outData.radarCtrl.radarMode);
//		inData.targetInput[0].infoType = TarInfo[0].infoType;
//		if (TarInfo[0].infoType == 0)
//		{
//			inData.targetInput[0].tmAzi = TarInfo[0].tmAzi + 90 ;
//			inData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
//		}
//		else if (TarInfo[0].infoType == 1)//全维粗信息
//		{
//			inData.targetInput[0].tmAzi = Cal_Heading_T(p[planeindex]._longitude, p[planeindex]._latitude, TarInfo[0].tLongitude, TarInfo[0].tLatitude);
//				//TarInfo[0].tmAzi;
//			inData.targetInput[0].tmPitch =		TarInfo[0].tmPitch;
//			inData.targetInput[0].tAltitutde =	TarInfo[0].tAltitutde;
//			inData.targetInput[0].tID =			TarInfo[0].tID;
//			inData.targetInput[0].tLatitude =	TarInfo[0].tLatitude;
//			inData.targetInput[0].tLongitude =	TarInfo[0].tLongitude;
//			inData.targetInput[0].tmDict =		TarInfo[0].tmDict;
//			inData.targetInput[0].tPitch =		TarInfo[0].tPitch;
//			inData.targetInput[0].tRoll =		TarInfo[0].tRoll;
//			inData.targetInput[0].tVE =			TarInfo[0].tVE;
//			inData.targetInput[0].tVN =			TarInfo[0].tVN;
//			inData.targetInput[0].tVS =			TarInfo[0].tVS;
//			inData.targetInput[0].tYaw =		TarInfo[0].tYaw;
//		}
//		else//全维精信息
//		{
//			inData.targetInput[0].tmAzi = Cal_Heading_T(p[planeindex]._longitude, p[planeindex]._latitude, TarInfo[0].tLongitude, TarInfo[0].tLatitude);
//			inData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
//			inData.targetInput[0].tAltitutde = TarInfo[0].tAltitutde;
//			inData.targetInput[0].tID = TarInfo[0].tID;
//			inData.targetInput[0].tLatitude = TarInfo[0].tLatitude;
//			inData.targetInput[0].tLongitude = TarInfo[0].tLongitude;
//			inData.targetInput[0].tmDict = TarInfo[0].tmDict;
//			inData.targetInput[0].tPitch = TarInfo[0].tPitch;
//			inData.targetInput[0].tRoll = TarInfo[0].tRoll;
//			inData.targetInput[0].tVE = TarInfo[0].tVE;
//			inData.targetInput[0].tVN = TarInfo[0].tVN;
//			inData.targetInput[0].tVS = TarInfo[0].tVS;
//			inData.targetInput[0].tYaw = TarInfo[0].tYaw;
//		}
//
//	}
//	else if (p[planeindex]._raderCaptureCount == 2)
//	{
//		if (p[planeindex]._raderCapturePlanesID[0] == 20010)
//		{
//			targetID = 2;
//		}
//		else if (p[planeindex]._raderCapturePlanesID[0] = 20011)
//		{
//			targetID = 3;
//		}
//		vector<TargetInfo> TarInfo = GetTargetInfo(p + planeindex, outData.radarCtrl.radarMode);
//		if (TarInfo[0].infoType == 0)
//		{
//			inData.targetInput[0].tID = TarInfo[0].tID;
//			inData.targetInput[0].tmAzi = TarInfo[0].tmAzi +90 ;
//			inData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
//
//			inData.targetInput[1].tID = TarInfo[1].tID;
//			inData.targetInput[1].tmAzi = TarInfo[1].tmAzi;
//			inData.targetInput[1].tmPitch = TarInfo[1].tmPitch;
//		}
//		else if (TarInfo[0].infoType == 1)
//		{
//			inData.targetInput[0].tID = TarInfo[0].tID;
//			inData.targetInput[0].tmAzi = Cal_Heading_T(p[planeindex]._longitude, p[planeindex]._latitude, TarInfo[0].tLongitude, TarInfo[0].tLatitude);
//			inData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
//			inData.targetInput[0].tAltitutde = TarInfo[0].tAltitutde;
//			inData.targetInput[0].tID = TarInfo[0].tID;
//			inData.targetInput[0].tLatitude = TarInfo[0].tLatitude;
//			inData.targetInput[0].tLongitude = TarInfo[0].tLongitude;
//			inData.targetInput[0].tmDict = TarInfo[0].tmDict;
//			inData.targetInput[0].tPitch = TarInfo[0].tPitch;
//			inData.targetInput[0].tRoll = TarInfo[0].tRoll;
//			inData.targetInput[0].tVE = TarInfo[0].tVE;
//			inData.targetInput[0].tVN = TarInfo[0].tVN;
//			inData.targetInput[0].tVS = TarInfo[0].tVS;
//			inData.targetInput[0].tYaw = TarInfo[0].tYaw;
//
//			inData.targetInput[1].tID = TarInfo[1].tID;
//			inData.targetInput[1].tmAzi = Cal_Heading_T(p[planeindex]._longitude, p[planeindex]._latitude, TarInfo[1].tLongitude, TarInfo[1].tLatitude);
//			inData.targetInput[1].tmPitch = TarInfo[1].tmPitch;
//			inData.targetInput[1].tAltitutde = TarInfo[1].tAltitutde;
//			inData.targetInput[1].tID = TarInfo[1].tID;
//			inData.targetInput[1].tLatitude = TarInfo[1].tLatitude;
//			inData.targetInput[1].tLongitude = TarInfo[1].tLongitude;
//			inData.targetInput[1].tmDict = TarInfo[1].tmDict;
//			inData.targetInput[1].tPitch = TarInfo[1].tPitch;
//			inData.targetInput[1].tRoll = TarInfo[1].tRoll;
//			inData.targetInput[1].tVE = TarInfo[1].tVE;
//			inData.targetInput[1].tVN = TarInfo[1].tVN;
//			inData.targetInput[1].tVS = TarInfo[1].tVS;
//			inData.targetInput[1].tYaw = TarInfo[1].tYaw;
//		}
//		else
//		{
//			inData.targetInput[0].tID = TarInfo[0].tID;
//			inData.targetInput[0].tmAzi = Cal_Heading_T(p[planeindex]._longitude, p[planeindex]._latitude, TarInfo[0].tLongitude, TarInfo[0].tLatitude);
//			inData.targetInput[0].tmPitch = TarInfo[0].tmPitch;
//			inData.targetInput[0].tAltitutde = TarInfo[0].tAltitutde;
//			inData.targetInput[0].tID = TarInfo[0].tID;
//			inData.targetInput[0].tLatitude = TarInfo[0].tLatitude;
//			inData.targetInput[0].tLongitude = TarInfo[0].tLongitude;
//			inData.targetInput[0].tmDict = TarInfo[0].tmDict;
//			inData.targetInput[0].tPitch = TarInfo[0].tPitch;
//			inData.targetInput[0].tRoll = TarInfo[0].tRoll;
//			inData.targetInput[0].tVE = TarInfo[0].tVE;
//			inData.targetInput[0].tVN = TarInfo[0].tVN;
//			inData.targetInput[0].tVS = TarInfo[0].tVS;
//			inData.targetInput[0].tYaw = TarInfo[0].tYaw;
//
//			inData.targetInput[1].tID = TarInfo[1].tID;
//			inData.targetInput[1].tmAzi = Cal_Heading_T(p[planeindex]._longitude, p[planeindex]._latitude, TarInfo[1].tLongitude, TarInfo[1].tLatitude);
//			inData.targetInput[1].tmPitch = TarInfo[1].tmPitch;
//			inData.targetInput[1].tAltitutde = TarInfo[1].tAltitutde;
//			inData.targetInput[1].tID = TarInfo[1].tID;
//			inData.targetInput[1].tLatitude = TarInfo[1].tLatitude;
//			inData.targetInput[1].tLongitude = TarInfo[1].tLongitude;
//			inData.targetInput[1].tmDict = TarInfo[1].tmDict;
//			inData.targetInput[1].tPitch = TarInfo[1].tPitch;
//			inData.targetInput[1].tRoll = TarInfo[1].tRoll;
//			inData.targetInput[1].tVE = TarInfo[1].tVE;
//			inData.targetInput[1].tVN = TarInfo[1].tVN;
//			inData.targetInput[1].tVS = TarInfo[1].tVS;
//			inData.targetInput[1].tYaw = TarInfo[1].tYaw;
//		}
//	}
//
//
//
//	//自身导弹信息
//	for (int i = 0; i < 4; i++)
//	{
//		inData.missileInput.misIsLive[i] = p[planeindex]._missileState[i]._missile_live;
//		inData.missileInput.misIsOpenEye[i] = p[planeindex]._missileState[i]._radar_state;
//		inData.missileInput.targetID[i] = p[planeindex]._missileState[i]._targetID;
//	}
//
//
//	//电子战告警
//	inData.electronicPlaneInput[planeindex].tID = p[planeindex]._recvRadarWarnState[targetID]._targetID;
//	inData.electronicPlaneInput[planeindex].hTargetAngle = Cal_Heading_T(p[planeindex]._longitude, p[planeindex]._latitude, p[planeindex]._recvRadarWarnState[targetID]._tarLongitude, p[planeindex]._recvRadarWarnState[targetID]._tarLatitude);
//
//
//	//导弹末制导告警
//	inData.electronicMissileInput.hTargetAngle[planeindex] = Cal_Heading_T(p[planeindex]._longitude, p[planeindex]._latitude, p[targetID]._longitude, p[targetID]._latitude);
//	for (int i = 0; i < 4; i++)
//	{
//		if (p[2]._missileState[i]._radar_state == 1 && p[2]._missileState[i]._missile_live ==1)
//		{
//			inData.electronicMissileInput.MisslesWarnCnt++;
//		}
//	}
//
//}
//
