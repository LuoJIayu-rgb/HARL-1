//#include "../NEU/RedPlaneGetData.h"
#include "../Tools/interface.h"
#include <iomanip>
#include"../BlueDecision/BlueDecison.h"
#include "../NEU/RedDecision.h"
#include "../NEU/uavsInterface.h"
#include "../NEU/Control.h"
#include <cmath>
#include <fstream>
//#include <pybind11/pybind11.h>
//#include <pybind11/stl.h>
//#include <pybind11/stl_bind.h>
#include <algorithm>  

#define _PLANECOUNT		3
#define XXX				90
//namespace py = pybind11;
bool RecFile = true;
ofstream reData,remissler, remissleb;

BlueAirplaneUnit	PlaneBlue1;
RedAirplaneUnit		PlaneRed1; //制导机
RedAirplaneUnit		PlaneRed2; //攻击机
PlaneState_S planes[_PLANECOUNT]; 
CGetState CState;

// 生成指定区间内的随机浮点数
double generate_random_double(double min, double max) {
	return min + (max - min) * (rand() / (double)RAND_MAX);
}
// 边界判断
bool CheckBoundary(double longitude, double latitude)
{
	if (longitude < 117.8 || longitude > 120 || latitude < 23.5 || latitude > 25)	return true;
	else return false;
}
void CEnvInit()
{
	// 设置随机数种子
	srand((unsigned int)time(0));

	// 矩形的边界
	double x_min = 118.5, x_max = 119;
	double enem_x_min = 119.5, enem_x_max = 120;
	double y_min = 24, y_max = 24.5;

	cout << fixed << setprecision(6);
	memset(planes, 0, sizeof(PlaneState_S));
	planes[0]._planeID = 10010;
	//planes[0]._longitude = 118.7;//118.563042
	//planes[0]._latitude = 24.357106;//24
	planes[0]._longitude = generate_random_double(x_min, x_max);
	planes[0]._latitude = generate_random_double(y_min, y_max);
	planes[0]._altitude = 8000;
	//新增 速度初始化为0
	planes[0].TAS = 0;
	planes[0]._yaw = XXX;
	planes[0]._roll = 0;
	planes[0]._pitch = 0;
	planes[0]._team = 1;
	planes[0]._targetID = -1;
	planes[0]._raderState = 1;
	planes[0]._roll_ctrl = 0.2;
	planes[0]._pitch_ctrl = 0.2;
	planes[0]._yaw_ctrl = 0.2;
	planes[0]._throttle = 80;
	planes[0].initRadar();

	memset(planes + 1, 0, sizeof(PlaneState_S));
	planes[1]._planeID = 10011;
	//planes[1]._longitude = 118.7;
	//planes[1]._latitude = /*24.177106*/  24.007106;
	planes[1]._longitude = generate_random_double(planes[0]._longitude, x_max);		// 攻击机位置在制导机前面
	planes[1]._latitude = generate_random_double(y_min, y_max);
	planes[1]._altitude = 8000;
	planes[1].TAS = 0;
	planes[1]._yaw = 90;
	planes[1]._roll = 0;
	planes[1]._pitch = 0;
	planes[1]._team = 1;
	planes[1]._targetID = -1;
	planes[1]._raderState = 1;
	planes[1]._roll_ctrl = 0.2;
	planes[1]._pitch_ctrl = 0.2;
	planes[1]._yaw_ctrl = 0.2;
	planes[1]._throttle = 80;
	planes[1].initRadar();

	memset(planes + 2, 0, sizeof(PlaneState_S));
	planes[2]._planeID = 20010;
	//planes[2]._longitude = 119.9;//118.563042
	//planes[2]._latitude = 24.057106;
	planes[2]._longitude = generate_random_double(enem_x_min, enem_x_max);
	planes[2]._latitude = generate_random_double(y_min, y_max);

	planes[2]._altitude = 8000;
	//新增 速度初始化为0
	planes[2].TAS = 0;
	planes[2]._yaw = -90;
	planes[2]._roll = 0;
	planes[2]._pitch = 0;
	planes[2]._team = 2;
	planes[2]._targetID = -1;
	planes[2]._raderState = 1;
	planes[2]._roll_ctrl = 0.2;
	planes[2]._pitch_ctrl = 0.2;
	planes[2]._yaw_ctrl = 0.2;
	planes[2]._throttle = 80;
	planes[2].initRadar();

	if (RecFile)
	{
		string  acmi;
		time_t RealTime = time(0);
		tm YearDayTime;
		localtime_s(&YearDayTime, &RealTime);
		char con = '-';
		char filxarray[] = ".acmi";
		char* filx = filxarray;
		acmi.append(std::to_string(YearDayTime.tm_mon + 1));
		acmi.push_back(con);
		acmi.append(std::to_string(YearDayTime.tm_mday));
		acmi.push_back(con);
		acmi.append(std::to_string(YearDayTime.tm_hour));
		acmi.push_back(con);
		acmi.append(std::to_string(YearDayTime.tm_min));
		acmi.push_back(con);
		acmi.append(std::to_string(YearDayTime.tm_sec));
		acmi.append(filx);
		const char* cstr = acmi.c_str();

		InitEnv(cstr, planes, _PLANECOUNT);
		string outFileName;
		time_t nowTime = time(0);
		tm dateTime;
		localtime_s(&dateTime, &nowTime);

		reData.close();
		outFileName += "D:/combat/onerelay/Ctest2/data_csv/";
		//file name: planId-MM-dd-HH-mm.csv
		outFileName.append("2v1");
		outFileName.push_back(con);
		outFileName.append(std::to_string(dateTime.tm_mon + 1));
		outFileName.push_back(con);
		outFileName.append(std::to_string(dateTime.tm_mday));
		outFileName.push_back(con);
		outFileName.append(std::to_string(dateTime.tm_hour));
		outFileName.push_back(con);
		outFileName.append(std::to_string(dateTime.tm_min));
		outFileName.push_back(con);
		outFileName.append(std::to_string(dateTime.tm_sec));
		outFileName.append(".csv");
		reData.open(outFileName, ios::out);
		reData 
			<< "★红二机Mode" << ','
			<< "红二机航向角" << ','
			<< "红二机横滚角" << ','
			<< "红二机俯仰角" << ','
			<< "红二机高度" << ','
			<< "红二机速度" << ','
			<< "红二期望航向"<< ','
			<< "红二期望高度"<< ','
			<< "红二期望速度"<< ','
			<< "红一捕获目标数量" << ','
			<< " " << endl;


	}
	else
	{
		InitEnv(0, planes, _PLANECOUNT);
	}

	PlaneRed1.RedReInit();
	PlaneRed2.RedReInit();
	PlaneBlue1.BlueReInit();	
	//planes[0]._missileCount = 0;
	PlaneRed1.RedGetInitData({ planes[0]._team,planes[0]._planeID,planes[0]._missileCount,0 });
	PlaneRed2.RedGetInitData({ planes[1]._team,planes[1]._planeID,planes[1]._missileCount,0 });
	// PlaneRed.RedGetInputData(planes);
	PlaneBlue1.BlueGetInitData({ planes[2]._team, planes[2]._planeID, planes[2]._missileCount, 0 });
	int		ShootFlag = 0;
	bool	radar_opened = 1;
	PlaneRed1.RedGetInputData(planes, 0);
	PlaneRed2.RedGetInputData(planes, 1);
}

void CEnvStep(int mode)
{
	// cout << "Time" << planes[0]._battleTime << endl;
	PlaneBlue1.BlueDecisionRun(planes);
	PlaneRed1.RedDecisionRun(planes, mode, 0);
	PlaneRed2.RedDecisionRun(planes, mode, 1);
	EnvStep(0.1, planes);
	RadarStep(6);
	const PlaneState_S* obj = GetPlaneState(10010);
	const PlaneState_S* obj1 = GetPlaneState(10011);
	const PlaneState_S* obj2 = GetPlaneState(20010);
	memcpy(planes, obj, sizeof(PlaneState_S));
	memcpy(planes + 1, obj1, sizeof(PlaneState_S));
	memcpy(planes + 2, obj2, sizeof(PlaneState_S));
	// RedGetInputData(planes);
	PlaneRed1.RedGetInputData(planes, 0);
	PlaneRed2.RedGetInputData(planes, 1);
	//if (planes[0]._missileState[0]._missile_live)
	//{
	//	remissler
	//		<< planes[0]._missileState[0]._longitude << ','
	//		<< planes[0]._missileState[0]._latitude << ','
	//		<< planes[0]._missileState[0]._altitude << ',' << endl;
	//}
	//if (planes[2]._missileState[0]._missile_live)
	//{
	//	remissleb
	//		<< planes[2]._missileState[0]._longitude << ','
	//		<< planes[2]._missileState[0]._latitude << ','
	//		<< planes[2]._missileState[0]._altitude << ',' << endl;
	//}
	reData
		<< PlaneRed2.RedDataProcess.RedMode << ','
		<< planes[1]._yaw << ','
		<< planes[1]._roll << ','
		<< planes[1]._pitch << ','
		<< planes[1]._altitude << ','
		<< planes[1].TAS << ','
		<< PlaneRed2.RedControlCommand.controlCmd[1].Yaw_expect << ','
		<< PlaneRed2.RedControlCommand.controlCmd[1].Height_expect << ','
		<< PlaneRed2.RedControlCommand.controlCmd[1].Velocity_expect << ','
		<< planes[0]._raderCaptureCount << ','
		<< endl;
	 //Sleep(10);
}

int GetFireNum()
{
	int FireNum = PlaneRed2.RedDataProcess.RedMissileLiveNumber;
	return FireNum;
}

bool IsDone()
{
	// double Dist = DisOfTwoPoint(planes[0]._longitude, planes[0]._latitude, planes[1]._longitude, planes[1]._latitude);
	//红胜 蓝负
	if ((planes[0]._isAlive == true || planes[1]._isAlive == true) && planes[2]._isAlive == false)
	{
		cout << "red win" << endl;
		return true;
	}
	//蓝胜 红负
	if ((planes[0]._isAlive == false && planes[1]._isAlive == false) && planes[2]._isAlive == true)
	{
		cout << "blue win" << endl;
		return true;
	}
	if ((planes[0]._isAlive == false && planes[1]._isAlive == true) && planes[2]._isAlive == true)
	{
		cout << "blue win" << endl;
		return true;
	}
	// 红蓝方都死亡
	if (planes[0]._isAlive == false && planes[1]._isAlive == false && planes[2]._isAlive == false)
	{
		return true;
	}
	 //导弹打完了
	if ((PlaneRed1.RedDataProcess.RedMissleNumber == 6 && PlaneRed1.RedDataProcess.RedMissileLiveNumber == 0)&&(PlaneBlue1.BlueDataProcess.BlueMissleNumber == 6 && PlaneBlue1.BlueDataProcess.BlueMissileLiveNumber == 0))
	{
		return true;
	}
	//超时
	if (planes[2]._battleTime > 1000)
	{
		cout << "time out" << endl;
		return true;
	}
	else if (CheckBoundary(planes[0]._longitude, planes[0]._latitude))
	{
		cout << "out of boundary" << endl;
		return true;
	}
	// 平局结束 这里条件不一定对
	//else if (planes[0]._missileCount > 4 && planes[1]._missileCount > 4)
	//{
	//	return true;
	//}
	//if (Dist >100000)
	//{
	//	return true;
	//}
	else
		return false;
}

void GetCState()
{
	//CState.MissileIsAilve = 0;
	//// 我方导弹是否存活
	//for (int i=0 ;i < 6 ;i++)
	//{
	//	if (PlaneRed2.RedInData.missileInput.misIsLive[i])
	//	{
	//		CState.MissileIsAilve = 1;
	//		break;
	//	}
	//}
	//// 已发射导弹数量
	//CState.MissileFireNum = PlaneRed2.RedDataProcess.RedMissileLiveNumber;
	// 目标数量
	CState.TargetCnt = PlaneRed2.RedInData.radarInput.targetCnt;
	CState.MissileWarnCnt = PlaneRed2.RedInData.electronicMissileInput.MisslesWarnCnt;
	Point BluePlane(PlaneBlue1.BlueInData.uavInput.mLongitude, PlaneBlue1.BlueInData.uavInput.mLatitude, PlaneBlue1.BlueInData.uavInput.mAltitude, PlaneBlue1.BlueInData.uavInput.mYawRad * 57.3, PlaneBlue1.BlueInData.uavInput.mTAS);
	Point AttPlane(PlaneRed1.RedInData.uavInput.mLongitude, PlaneRed1.RedInData.uavInput.mLatitude, PlaneRed1.RedInData.uavInput.mAltitude, PlaneRed1.RedInData.uavInput.mYawRad * 57.3, PlaneRed1.RedInData.uavInput.mTAS);
	Point LurePlane(PlaneRed2.RedInData.uavInput.mLongitude, PlaneRed2.RedInData.uavInput.mLatitude, PlaneRed2.RedInData.uavInput.mAltitude, PlaneRed2.RedInData.uavInput.mYawRad * 57.3, PlaneRed2.RedInData.uavInput.mTAS);
	CState.TarToAttScore = attack_grade(BluePlane, AttPlane);
	CState.TarToLureScore = attack_grade(BluePlane, LurePlane);
	//cout << "Distance" << DisOfTwoPoint(planes[0]._longitude, planes[0]._latitude, planes[1]._longitude, planes[1]._latitude) << endl;
	//reData
	//	<< attack_grade1(BluePlane,AttPlane) << ','
	//	<< attack_grade1(BluePlane, LurePlane) << ','
	//	<< attack_grade1(AttPlane, BluePlane) << ',' << endl;
	if (PlaneRed2.RedInData.radarInput.targetCnt || PlaneRed1.RedInData.radarInput.targetCnt)
	{
		CState.FindTar = 1;
	}
	else
	{
		CState.FindTar = 0;
	}
	// 红方胜利
	if ((planes[0]._isAlive || planes[1]._isAlive) && planes[2]._isAlive == false)
	{
		CState.WinGame = 1;
	}
	else if ((planes[0]._isAlive == false && planes[1]._isAlive == false) && planes[2]._isAlive)
	{
		CState.WinGame = -1;
	}
	else if ((planes[0]._isAlive == true && planes[1]._isAlive == false) && planes[2]._isAlive)
	{
		CState.WinGame = -0.5;
	}
	else if ((planes[0]._isAlive == false && planes[1]._isAlive == true) && planes[2]._isAlive)
	{
		CState.WinGame = -1;
	}
	else
	{
		CState.WinGame = 0;
	}
	//if ((PlaneRed1.RedDataProcess.RedMissleNumber == 6 && PlaneRed1.RedDataProcess.RedMissileLiveNumber == 0) && (PlaneBlue1.BlueDataProcess.BlueMissleNumber == 6 && PlaneBlue1.BlueDataProcess.BlueMissileLiveNumber == 0))
	//{
	//	CState.WinGame = -1;
	//}
	if (planes[2]._battleTime > 1000)
	{
		CState.WinGame = -1;
	}
}

int main()
{
	for (int i = 0; i < 10; i++)
	{
		CEnvInit();
		while (1)
		{
			CEnvStep(0);
			GetCState();
			if (IsDone())
			{
				break;
			}
		}
	}
	return 0;
}
