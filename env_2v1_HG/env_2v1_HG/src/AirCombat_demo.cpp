#include "../Tools/interface.h"
#include <iomanip>
#include "../BlueDecision/BlueDecison.h"
#include "../NEU/RedDecision.h"
#include "../NEU/uavsInterface.h"
#include "../NEU/Control.h"
#include <cmath>
#include <random>
#include <fstream>
#include <TacView/TacViewOutput.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/stl_bind.h>
#include <pybind11/numpy.h>

#define _PLANECOUNT 3
namespace py = pybind11;

// 随机数生成
namespace CombatEnv
{
	static std::mt19937 rng_engine;
	static std::uniform_real_distribution<double> pos_dist(-0.2, 0.2);
	static bool is_seeded = false;
}

BlueAirplaneUnit PlaneBlue1;
BlueAirplaneUnit PlaneBlue2;
RedAirplaneUnit PlaneRed1;
RedAirplaneUnit PlaneRed2;
PlaneState_S planes[_PLANECOUNT];
GlobalState_S global_state;

// 定义特征维度常量
const int FEATURE_PER_PLANE = 9;   // id, alive, lon, lat, alt, yaw, pitch, roll, tas
const int FEATURE_PER_MISSILE = 6; // alive, radar, target, lon, lat, alt
const int MAX_PLANES = 3;
const int MAX_MISSILES_TOTAL = 3 * 12; // 3架飞机 * 每架12枚

// 新增函数：直接返回 Numpy 数组
py::array_t<double> GetGlobalStateArray()
{
	// 1. 计算总维度
	// 飞机: 4 * 9 = 36
	// 导弹: 48 * 6 = 288
	// 总大小 = 324
	size_t size = MAX_PLANES * FEATURE_PER_PLANE + MAX_MISSILES_TOTAL * FEATURE_PER_MISSILE;

	// 2. 分配 Numpy 内存 (在 Python 堆上分配，由 Python 管理生命周期)
	auto result = py::array_t<double>(size);
	auto ptr = result.mutable_data(); // 获取指针直接写入，速度极快

	int offset = 0;

	// 3. 填充飞机数据
	for (int i = 0; i < MAX_PLANES; ++i)
	{
		ptr[offset++] = (double)planes[i]._planeID;
		ptr[offset++] = planes[i]._isAlive ? 1.0 : 0.0;
		ptr[offset++] = planes[i]._longitude;
		ptr[offset++] = planes[i]._latitude;
		ptr[offset++] = planes[i]._altitude;
		ptr[offset++] = planes[i]._yaw;
		ptr[offset++] = planes[i]._pitch;
		ptr[offset++] = planes[i]._roll;
		ptr[offset++] = planes[i].TAS;
	}

	// 4. 填充导弹数据 (遍历所有挂架)
	for (int i = 0; i < MAX_PLANES; ++i)
	{
		for (int j = 0; j < Max_Missile_Count; ++j)
		{
			// 如果导弹存活(发射了且未爆炸)，或者你需要显示挂载状态
			// 这里假设只关心发射出的导弹，未发射或死亡填0
			if (planes[i]._missileState[j]._missile_live == 1)
			{
				ptr[offset++] = 1.0; // is_alive
				ptr[offset++] = (double)planes[i]._missileState[j]._radar_state;
				ptr[offset++] = (double)planes[i]._missileState[j]._targetID;
				ptr[offset++] = planes[i]._missileState[j]._longitude;
				ptr[offset++] = planes[i]._missileState[j]._latitude;
				ptr[offset++] = planes[i]._missileState[j]._altitude;
			}
			else
			{
				// 填充 0 或 -1 表示无效
				for (int k = 0; k < FEATURE_PER_MISSILE; k++)
					ptr[offset++] = 0.0;
			}
		}
	}

	return result;
}

// --- 新增：获取全局状态的函数 ---
GlobalState_S GetGlobalState()
{
	// GlobalState_S global_state;

	// 1. 填充所有飞机的信息
	for (int i = 0; i < 3; ++i)
	{
		global_state.planes[i].id = planes[i]._planeID;
		global_state.planes[i].is_alive = planes[i]._isAlive;
		global_state.planes[i].longitude = planes[i]._longitude;
		global_state.planes[i].latitude = planes[i]._latitude;
		global_state.planes[i].altitude = planes[i]._altitude;
		global_state.planes[i].yaw = planes[i]._yaw;
		global_state.planes[i].pitch = planes[i]._pitch;
		global_state.planes[i].roll = planes[i]._roll;
		global_state.planes[i].tas = planes[i].TAS;
	}

	// 2. 填充所有存活导弹的信息
	int current_missile_idx = 0;
	for (int i = 0; i < 3; ++i)
	{ // 遍历所有飞机
		for (int j = 0; j < Max_Missile_Count; ++j)
		{ // 遍历该飞机的导弹挂架
			if (planes[i]._missileState[j]._missile_live == 1 && current_missile_idx < 12)
			{
				global_state.missiles[current_missile_idx].is_alive = true;
				global_state.missiles[current_missile_idx].radar_state = planes[i]._missileState[j]._radar_state;
				global_state.missiles[current_missile_idx].target_id = planes[i]._missileState[j]._targetID;
				global_state.missiles[current_missile_idx].longitude = planes[i]._missileState[j]._longitude;
				global_state.missiles[current_missile_idx].latitude = planes[i]._missileState[j]._latitude;
				global_state.missiles[current_missile_idx].altitude = planes[i]._missileState[j]._altitude;

				current_missile_idx++;
			}
		}
	}
	global_state.active_missile_count = current_missile_idx;

	// 将未使用的导弹槽位清零
	for (int i = current_missile_idx; i < 12; ++i)
	{
		memset(&global_state.missiles[i], 0, sizeof(GlobalMissileInfo));
	}

	return global_state;
}

// 生成指定区间内的随机浮点数
double generate_random_double(double min, double max)
{
	return min + (max - min) * (rand() / (double)RAND_MAX);
}
// 边界判断
bool CheckBoundary(double longitude, double latitude)
{
	if (longitude < 117.8 || longitude > 120 || latitude < 23 || latitude > 25.5)
		return true;
	else
		return false;
}

std::tuple<RedDecInput, RedDecInput> CEnvInit(bool RecFile = false)
{
	// 设置随机数种子
	srand((unsigned int)time(0));

	// 矩形的边界
	// double x_min = 118.5, x_max = 119;
	double enem_x_min = 119.4, enem_x_max = 119.6;
	double y_min = 24, y_max = 24.35;

	cout << fixed << setprecision(6);
	memset(planes, 0, sizeof(PlaneState_S));
	planes[0]._planeID = 10010;
	planes[0]._longitude = 116.7;	 // 118.563042
	planes[0]._latitude = 24.107106; // 24
	// planes[0]._longitude = generate_random_double(x_min, x_max);
	// planes[0]._latitude = generate_random_double(y_min, y_max);
	planes[0]._altitude = 8000;
	// 新增 速度初始化为0
	planes[0].TAS = 0;
	planes[0]._yaw = 90;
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
	planes[1]._longitude = 116.7;
	planes[1]._latitude = 23.98106;
	// planes[1]._longitude = generate_random_double(planes[0]._longitude, x_max);
	// planes[1]._latitude = generate_random_double(y_min, y_max);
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
	// planes[2]._longitude = 119.6; // 118.563042
	// planes[2]._latitude = 24.357106;
	planes[2]._longitude = 119;	   // 118.563042 120.175
	planes[2]._latitude = 24.0606; // 24.157106  24.14106

	planes[2]._altitude = 8000;
	// 新增 速度初始化为0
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
		// --- 修改后 (纯 C 风格，无 ABI 风险) ---
		char acmi_path[256];
		memset(acmi_path, 0, sizeof(acmi_path));

		// 1. 获取时间字符串
		getCurrentUTCTime(acmi_path, sizeof(acmi_path));

		// 2. 拼接后缀 (需包含 <cstring>)
		strcat(acmi_path, ".acmi");

		// 3. 传入 InitEnv
		InitEnv(acmi_path, planes, _PLANECOUNT);

		// std::cout << "acmi_file_name = " << acmi_path << std::endl;
	}
	else
	{
		InitEnv(0, planes, _PLANECOUNT);
	}
	PlaneRed1.RedReInit();
	PlaneRed2.RedReInit();
	PlaneBlue1.BlueReInit();

	PlaneRed1.RedGetInitData({planes[0]._team, planes[0]._planeID, planes[0]._missileCount, 0});
	PlaneRed2.RedGetInitData({planes[1]._team, planes[1]._planeID, planes[1]._missileCount, 0});
	PlaneBlue1.BlueGetInitData({planes[2]._team, planes[2]._planeID, planes[2]._missileCount, 0});

	PlaneRed1.RedGetInputData(planes, 0);
	PlaneRed2.RedGetInputData(planes, 1);
	return std::make_tuple(PlaneRed1.RedInData, PlaneRed2.RedInData);
}

std::tuple<RedDecInput, RedDecInput> step(const float heading_1, const float altitude_1, const float tas_1,
										  const float heading_2, const float altitude_2, const float tas_2)
{
	// 若开启HG则会拔radarState置为搜索(攻击决策会更新radarState值,故将HG开关放在决策函数前)
	// 后续可用RL输出HG开关量
	if (planes[0]._battleTime > 40 && IsHGSynergy(planes))
	{
		// 双机HG模式判断
		// cout << "双机HG可用" << endl;
		SetRadarMode(planes, RadarMode_E::HGSynergy); // 这里雷达状态变为扫描，因为发弹条件：雷达状态为跟踪->只有下面那架飞机才会发弹
	}

	PlaneBlue1.BlueDecisionRun(planes, 2);

	PlaneRed1.RedDecisionRun(planes, heading_1, altitude_1, tas_1, 0);

	PlaneRed2.RedDecisionRun(planes, heading_2, altitude_2, tas_2, 1);

	EnvStep(0.1, planes);

	RadarStep(6);

	const PlaneState_S *obj = GetPlaneState(10010);
	const PlaneState_S *obj1 = GetPlaneState(10011);
	const PlaneState_S *obj2 = GetPlaneState(20010);
	memcpy(planes, obj, sizeof(PlaneState_S));
	memcpy(planes + 1, obj1, sizeof(PlaneState_S));
	memcpy(planes + 2, obj2, sizeof(PlaneState_S));
	PlaneRed1.RedGetInputData(planes, 0);
	PlaneRed2.RedGetInputData(planes, 1);

	// DebugLog("Step End");
	return std::make_tuple(PlaneRed1.RedInData, PlaneRed2.RedInData);
}

int get_result()
{
	// 红方无异常行为（高度,位置均在给定范围中且存活） 蓝负 无蓝方运行中导弹
	if ((planes[0]._isAlive == true || planes[1]._isAlive == true) && (planes[2]._isAlive == false) &&
		std::none_of(std::begin(planes[2]._missileState), std::end(planes[2]._missileState), [](const auto &missile)
					 { return missile._missile_live == 1; }))
	{
		// cout << "red win" << endl;
		return 1;
	}
	// 蓝胜 红负（红方攻击机被击中或坠毁或超出边界）
	else if ((planes[1]._isAlive == false) && (planes[2]._isAlive == true))
	{
		// cout << "blue win" << endl;
		return -1;
	}

	// 红蓝方都死亡
	else if (planes[0]._isAlive == false && planes[1]._isAlive == false && planes[2]._isAlive == false)
	{
		return -2;
	}

	// 超时
	else if (planes[0]._battleTime > 800 || planes[1]._battleTime > 800)
	{
		// cout << "time out" << endl;
		return -3;
	}
	else
		return 0;
}

// 决策变量接口（输出)
PYBIND11_MODULE(AirCombat_demo_hg, m)
{
	// UAVDecInput binding
	py::class_<RedUAVDecInput>(m, "RedUAVDecInput")
		.def(py::init<>())
		.def_readwrite("planeNum", &RedUAVDecInput::planeNum)
		.def_readwrite("mIsCrash", &RedUAVDecInput::mIsCrash)
		.def_readwrite("tAliveCnt", &RedUAVDecInput::tAliveCnt)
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
		.def_readwrite("isAlive", &RedUAVFriInput::isAlive)
		.def_readwrite("MissileLive", &RedUAVFriInput::MissileLive)
		.def_readwrite("radar_state", &RedUAVFriInput::radar_state)
		.def_readwrite("azimuth_friend", &RedUAVFriInput::azimuth_friend)
		.def_readwrite("distance_friend", &RedUAVFriInput::distance_friend)
		// ++++++++ 添加对新成员的绑定 ++++++++
		.def_readwrite("target_count", &RedUAVFriInput::target_count)
		.def_readwrite("target_id", &RedUAVFriInput::target_id)
		.def_readwrite("target_longitude", &RedUAVFriInput::target_longitude)
		.def_readwrite("target_latitude", &RedUAVFriInput::target_latitude);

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
		.def_readwrite("RedLastEnemyLongitude", &RedEnemyDecInput::RedLastEnemyLongitude)
		.def_readwrite("RedLastEnemyLatitude", &RedEnemyDecInput::RedLastEnemyLatitude)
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

	// --- 新增：为全局状态绑定 ---
	py::class_<GlobalPlaneInfo>(m, "GlobalPlaneInfo")
		.def(py::init<>())
		.def_readwrite("id", &GlobalPlaneInfo::id)
		.def_readwrite("is_alive", &GlobalPlaneInfo::is_alive)
		.def_readwrite("longitude", &GlobalPlaneInfo::longitude)
		.def_readwrite("latitude", &GlobalPlaneInfo::latitude)
		.def_readwrite("altitude", &GlobalPlaneInfo::altitude)
		.def_readwrite("yaw", &GlobalPlaneInfo::yaw)
		.def_readwrite("pitch", &GlobalPlaneInfo::pitch)
		.def_readwrite("roll", &GlobalPlaneInfo::roll)
		.def_readwrite("tas", &GlobalPlaneInfo::tas);

	py::class_<GlobalMissileInfo>(m, "GlobalMissileInfo")
		.def(py::init<>())
		.def_readwrite("is_alive", &GlobalMissileInfo::is_alive)
		.def_readwrite("radar_state", &GlobalMissileInfo::radar_state)
		.def_readwrite("target_id", &GlobalMissileInfo::target_id)
		.def_readwrite("longitude", &GlobalMissileInfo::longitude)
		.def_readwrite("latitude", &GlobalMissileInfo::latitude)
		.def_readwrite("altitude", &GlobalMissileInfo::altitude);

	py::class_<GlobalState_S>(m, "GlobalState_S")
		.def(py::init<>())
		.def_readwrite("planes", &GlobalState_S::planes)
		.def_readwrite("missiles", &GlobalState_S::missiles)
		.def_readwrite("active_missile_count", &GlobalState_S::active_missile_count);

	// 暴露获取全局状态的函数
	m.def("GetGlobalState", &GetGlobalState, "Get the true global state of the environment");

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
	m.def("GetInData_Red1", []()
		  { return PlaneRed1.RedInData; });
	m.def("GetInData_Red2", []()
		  { return PlaneRed2.RedInData; });

	// 仿真运行接口
	m.def("CEnvInit", &CEnvInit, "CEnvInit");
	m.def("step", &step, "step");
	m.def("get_result", &get_result, "get_result");
	m.def("GetGlobalStateArray", &GetGlobalStateArray, "Get global state as numpy array");
}
