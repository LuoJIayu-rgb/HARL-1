### 场景说明（接力制导）
1. 选取三种宏动作类型: 搜索, 制导和躲避(将制导拆分成不同角度), 共7个宏动作
2. 攻击机初始位置固定, 制导机经度(在攻击机前)小范围随机, 纬度随机, 攻击机自己扫到目标才可以发弹(近距离)
3. 制导机（RL）+攻击机（规则）



```c++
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
```

