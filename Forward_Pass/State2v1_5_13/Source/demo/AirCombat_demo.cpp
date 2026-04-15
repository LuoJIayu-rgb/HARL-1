//#include "../NEU/RedPlaneGetData.h"
#include "../Tools/interface.h"
#include <iomanip>
#include"../BlueDecision/BlueDecison.h"
#include "../NEU/RedDecision.h"
#include "../NEU/uavsInterface.h"
#include "../NEU/Control.h"
#include <cmath>
#include <fstream>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/stl_bind.h>
#include <algorithm>  

#define _PLANECOUNT		3
#define XXX				90
namespace py = pybind11;

ofstream reData,remissler, remissleb;

BlueAirplaneUnit	PlaneBlue1;
RedAirplaneUnit		PlaneRed1; //制导机
RedAirplaneUnit		PlaneRed2; //攻击机
PlaneState_S planes[_PLANECOUNT]; 
CGetState CState;

// 边界判断
bool CheckBoundary(double longitude, double latitude)
{
	if (longitude < 117.8 || longitude > 120 || latitude < 23.5 || latitude > 25)	return true;
	else return false;
}
// 生成指定区间内的随机浮点数
double generate_random_double(double min, double max) {
	return min + (max - min) * (rand() / (double)RAND_MAX);
}

RedDecInput CEnvInit(bool RecFile = false)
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
	//planes[0]._longitude = 118.8;//118.563042
	//planes[0]._latitude = 24.357106;//24
	planes[0]._longitude = generate_random_double(118.7, x_max);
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
	planes[1]._longitude = 118.7;
	planes[1]._latitude = /*24.177106*/  24.007106;
	//planes[1]._longitude = generate_random_double(planes[0]._longitude, x_max);		// 攻击机位置在制导机前面
	//planes[1]._latitude = generate_random_double(y_min, y_max);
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
	planes[2]._longitude = 119.9;//118.563042
	//planes[2]._latitude = 24.157106;
	//planes[2]._longitude = generate_random_double(enem_x_min, enem_x_max);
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
		outFileName += "D:/combat/onerelay/rl_2v1_5_13/data_csv/";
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
			<< "★红一机Mode" << ','
			<< "红一机航向角" << ','
			<< "红一机横滚角" << ','
			<< "红一机俯仰角" << ','
			<< "红一机高度" << ','
			<< "红一机速度" << ','
			<< "红一期望航向"<< ','
			<< "红一期望高度"<< ','
			<< "红一期望速度"<< ','
			<< "红一目标数"<< ','
			<< "红一雷达状态"<< ','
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
	// 初始化输出
	PlaneRed1.RedGetInputData(planes, 0);
	PlaneRed2.RedGetInputData(planes, 1);
	return PlaneRed1.RedInData;
}


RedDecInput step(int mode)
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

	reData
		<< PlaneRed1.RedDataProcess.RedMode << ','
		<< planes[0]._yaw << ','
		<< planes[0]._roll << ','
		<< planes[0]._pitch << ','
		<< planes[0]._altitude << ','
		<< planes[0].TAS << ','
		<< PlaneRed1.RedControlCommand.controlCmd[0].Yaw_expect << ','
		<< PlaneRed1.RedControlCommand.controlCmd[0].Height_expect << ','
		<< PlaneRed1.RedControlCommand.controlCmd[0].Velocity_expect << ','
		<< PlaneRed1.RedInData.radarInput.targetCnt << ','
		<< planes[0]._raderState << ','
		<< endl;
	 //Sleep(10);
	return PlaneRed1.RedInData;
}

int get_result()
{
	// 攻击机被击毁且无运行中攻击机导弹
	if (!planes[1]._isAlive &&std::none_of(std::begin(planes[1]._missileState), std::end(planes[1]._missileState),
			[](const auto& missile) { return missile._missile_live == 1; }))
	{
		if (!planes[0]._isAlive)
		{
			return 2;
		}
		else return 3;
		//cout << "attack plane is dead" << endl;
		//return -1;
	}
	else if (!planes[0]._isAlive)
	{
		return -1;
	}
	else if (planes[0]._battleTime > 800)
	{
		//cout << "out of time" << endl;
		return -2;
	}
	else if (planes[0]._altitude < 2000 || planes[0]._altitude>12000)
	{
		//cout << "out of height" << endl;
		return -3;
	}
	else if (CheckBoundary(planes[0]._longitude, planes[0]._latitude))
	{
		//cout << "out of boundary" << endl;
		return -4;
	}
	// 蓝方被击毁且无运行中蓝方导弹
	else if ((planes[0]._isAlive || planes[1]._isAlive) && !planes[2]._isAlive &&
		std::none_of(std::begin(planes[2]._missileState), std::end(planes[2]._missileState),
			[](const auto& missile) { return missile._missile_live == 1; }))
	{
		cout << "blue is dead" << endl;
		return 1;
	}
	else return 0;
}

// 决策变量接口（输出)
PYBIND11_MODULE(AirCombat_demo, m)
{
	// UAVDecInput binding
	py::class_<RedUAVDecInput>(m, "RedUAVDecInput")
		.def(py::init<>())
		.def_readwrite("planeNum", &RedUAVDecInput::planeNum)
		.def_readwrite("mIsCrash", &RedUAVDecInput::mIsCrash)
		.def_readwrite("mYawRad", &RedUAVDecInput::mYawRad)
		.def_readwrite("mYaw", &RedUAVDecInput::mYaw)
		.def_readwrite("mRollRad", &RedUAVDecInput::mRollRad)
		.def_readwrite("mPitchRad", &RedUAVDecInput::mPitchRad)
		.def_readwrite("mVE", &RedUAVDecInput::mVE)
		.def_readwrite("mVN", &RedUAVDecInput::mVN)
		.def_readwrite("mVS", &RedUAVDecInput::mVS)
		.def_readwrite("mTAS", &RedUAVDecInput::mTAS)
		.def_readwrite("mLongitude", &RedUAVDecInput::mLongitude)
		.def_readwrite("mLatitude", &RedUAVDecInput::mLatitude)
		.def_readwrite("mAltitude", &RedUAVDecInput::mAltitude)
		.def_readwrite("battlefieldtime", &RedUAVDecInput::battlefieldtime);

	py::class_<RedUAVFriInput>(m, "RedUAVFriInput")
		.def(py::init<>())
		.def_readwrite("MissileLive", &RedUAVFriInput::MissileLive)
		.def_readwrite("radar_state", &RedUAVFriInput::radar_state);

	//// RedEnemyDecInput binding
	py::class_<RedEnemyDecInput>(m, "RedEnemyDecInput")
		.def(py::init<>())
		.def_readwrite("infoType", &RedEnemyDecInput::infoType)
		.def_readwrite("tIsAlive", &RedEnemyDecInput::tIsAlive)
		.def_readwrite("tID", &RedEnemyDecInput::tID)
		.def_readwrite("tVE", &RedEnemyDecInput::tVE)
		.def_readwrite("tVN", &RedEnemyDecInput::tVN)
		.def_readwrite("tVS", &RedEnemyDecInput::tVS)
		.def_readwrite("tYaw", &RedEnemyDecInput::tYaw)
		.def_readwrite("tPitch", &RedEnemyDecInput::tPitch)
		.def_readwrite("tRoll", &RedEnemyDecInput::tRoll)
		.def_readwrite("tLongitude", &RedEnemyDecInput::tLongitude)
		.def_readwrite("tLatitude", &RedEnemyDecInput::tLatitude)
		.def_readwrite("tAltitutde", &RedEnemyDecInput::tAltitutde)
		.def_readwrite("tmAzi", &RedEnemyDecInput::tmAzi)
		.def_readwrite("tmPitch", &RedEnemyDecInput::tmPitch)
		.def_readwrite("tmDict", &RedEnemyDecInput::tmDict);

	//// MissileDecInput binding
	py::class_<RedMissileDecInput>(m, "RedMissileDecInput")
		.def(py::init<>())
		.def_readwrite("targetID", &RedMissileDecInput::targetID)
		.def_readwrite("misIsOpenEye", &RedMissileDecInput::misIsOpenEye)
		.def_readwrite("misIsLive", &RedMissileDecInput::misIsLive)
		.def_readwrite("mState", &RedMissileDecInput::mState);

	//// RadarDecInput binding
	py::class_<RedRadarDecInput>(m, "RedRadarDecInput")
		.def(py::init<>())
		.def_readwrite("targetCnt", &RedRadarDecInput::targetCnt)
		.def_readwrite("warnCnt", &RedRadarDecInput::warnCnt);

	// RedElectronicPlaneDecInput binding
	py::class_<RedElectronicPlaneDecInput>(m, "RedElectronicPlaneDecInput")
		.def(py::init<>())
		.def_readwrite("tID", &RedElectronicPlaneDecInput::tID)
		.def_readwrite("hTargetAngle", &RedElectronicPlaneDecInput::hTargetAngle);

	// RedElectronicMissileDecInput binding
	py::class_<RedElectronicMissileDecInput>(m, "RedElectronicMissileDecInput")
		.def(py::init<>())
		.def_readwrite("MisslesWarnCnt", &RedElectronicMissileDecInput::MisslesWarnCnt)
		.def_readwrite("hTargetAngle", &RedElectronicMissileDecInput::hTargetAngle)
		.def_readwrite("distance_to_target", &RedElectronicMissileDecInput::distance_to_target);
	// --------------------------------------------------------------------------------------
	// RedDecInput binding(红方全部决策输入信息)
	py::class_<RedDecInput>(m, "RedDecInput")
		.def(py::init<>())
		.def_readwrite("uavInput", &RedDecInput::uavInput)
		.def_readwrite("uavFriInput", &RedDecInput::uavFriInput)
		.def_readwrite("targetInput", &RedDecInput::targetInput)
		.def_readwrite("missileInput", &RedDecInput::missileInput)
		.def_readwrite("radarInput", &RedDecInput::radarInput)
		.def_readwrite("electronicPlaneInput", &RedDecInput::electronicPlaneInput)
		.def_readwrite("electronicMissileInput", &RedDecInput::electronicMissileInput);

	// 决策输出信息封库（）
	py::class_<RedMissileDecOutput>(m, "RedMissileDecOutput")
		.def(py::init<>())
		.def_readwrite("isLaunch", &RedMissileDecOutput::isLaunch)
		.def_readwrite("lockOn", &RedMissileDecOutput::lockOn);

	py::class_<RedRadarDecOutput>(m, "RedRadarDecOutput")
		.def(py::init<>())
		.def_readwrite("isOpen", &RedRadarDecOutput::isOpen);
	//.def_readwrite("radarMode", &RedRadarDecOutput::radarMode);

	py::class_<RedDecOutput>(m, "RedDecOutput")
		.def(py::init<>())
		.def_readwrite("missileCtrl", &RedDecOutput::missileCtrl)
		.def_readwrite("radarCtrl", &RedDecOutput::radarCtrl);

	// 红方决策接口
	m.def("GetInData_Red1", []() -> RedDecInput& {
		return PlaneRed1.RedInData;
		}, py::return_value_policy::reference);
	m.def("GetInData_Red2", []() -> RedDecInput& {
		return PlaneRed2.RedInData;
		}, py::return_value_policy::reference);

	// 仿真运行接口
	m.def("CEnvInit", &CEnvInit, "CEnvInit");
	m.def("step", &step, "step");
	m.def("get_result", &get_result, "get_result");

	// 模式输出（规则）
	//m.def("ModeOutput", &ModeOutput, "ModeOutput");
}
