#ifndef UAVSINTERFACE_H
#define UAVSINTERFACE_H

#include "iostream"
#include <vector>
#include "../Tools/eigen337/Eigen/Dense"
#include "../Tools/interface.h"
#include "constVariables.h"
#include <array>
enum RedActionMode
{
	RedFirstSearch_Mode = 0, ///< 单机初次搜索
	RedSearch_Mode,			 ///< 单机寻敌模式 1
	ZhanWei_Mode,			 ///< 攻击机发弹占位（接力制导）
	FireRelayMode,			 ///< 接力制导
	RedLure1_Mode,			 /// 勾引模式1，攻击机有危险，冲过去吸引敌机 2
	RedLure2_Mode,			 /// 勾引模式2，勾引机的威胁变高，调离敌机，与攻击机分开 3
	RedEvade_Mode,			 ///< 单机躲避模式4
	RedMedium_Guidance_Mode, ///< 单机中制导模式 5
	RedAttack_Mode,			 ///< 单机攻击模式6
	RedDetour_Mode,			 ///< 单机迂回模式7
	RedRollout_Mode,		 // 单机转出模式	8
	RedRollin_Mode			 // 单机转入模式 9
};

struct RedDecProcess
{
	int RedLastMode;						  // 上一时刻处于什么场景
	int RedMode;							  // 判断当前场景
	int RedWarnNum;							  // 敌机导弹末制导告警数量
	int RedRadatWarnNum;					  // 敌机雷达告警信息
	bool RedisLastWarn;						  // 上一时刻是否有末制导
	int RedAgainevade;						  // 连续两次躲避标志位   0不需要  1开始躲避  2躲避后续标志
	int RedcurMissleNumber;					  // 当前发射导弹序号
	int RedEnemyCurMissleNumber;			  // 敌机导弹发射统计
	long long RedTime;						  // 实际战场时间（单位s）
	long long RedTempTime;					  // 临时计时标志位（在不同模块重复使用)
	double RedFireDist[MAX_MISSILE_NUM];	  // 导弹发射距离
	std::vector<double> RedLastEnemyLocation; // 上时刻敌机经纬信息
	double RedDesireHeight;					  // 最佳高度(每回合计算一次)
	double RedAttackCount;
	int RedMissleNumber;					// 导弹发射数
	double RedDist;							// 敌我距离
	double RedLastDist;						// 历史敌我距离
	double RedAzimuth;						// 敌我方位角
	double RedAzimuth_new[2];				// 敌我方位角
	double RedDist_new[2];					// 敌我距离
	double RedAzimuth_H;					// 历史敌我方位角
	float RedOffAxisAngle;					// 离轴角
	double RedMissileDist[MAX_MISSILE_NUM]; // 导弹与敌机的距离
	int RedAttackSitutation;				// 敌我的攻击态势
	int RedSituationScore;
	int RedMissileLiveNumber; // 当前导弹存活数
	int isRedRelayCaptured;	  // 制导机是否捕获目标

	bool RedIsManeuverRight;	  // 是否满足攻击约束
	int RedTgtWaringTimes;		  // 敌方雷达可以扫描到本机的时间记录
	int RedMissileShootTimeSpace; // 发射一枚导弹的时间间隔

	int RedEvadeCurWarnNum; // 连续躲避此时告警数量
	double RedModelTime[6];
	double RedStartTimeOfMozhidao;
	bool rollout_to_search_flag;

	RedDecProcess()
	{
		RedOffAxisAngle = -1;
		RedLastMode = -1;
		RedMode = -1;
		RedisLastWarn = false;
		RedcurMissleNumber = 0;
		RedEnemyCurMissleNumber = 0;
		RedTime = 0;
		RedTempTime = 0;
		RedDesireHeight = 10000; // 初始10000m
		memset(&RedFireDist, 0, sizeof(double) * MAX_MISSILE_NUM);
		RedLastEnemyLocation = {-1, -1};
		RedAttackCount = 0;
		RedMissleNumber = 0;
		RedDist = 0;
		RedAzimuth = 0;
		RedAzimuth_H = 0;
		memset(&RedMissileDist, 0, sizeof(double) * MAX_MISSILE_NUM);
		RedAttackSitutation = 0;
		RedIsManeuverRight = false;
		RedTgtWaringTimes = 0;
		RedSituationScore = -1;
		RedMissileLiveNumber = 0;
		RedMissileShootTimeSpace = 0;
		RedAgainevade = 0;
		RedEvadeCurWarnNum = 0;
		RedStartTimeOfMozhidao = -1;
		isRedRelayCaptured = 0;
		for (int i = 0; i < 6; i++)
		{
			RedModelTime[i] = -1;
		}
		bool rollout_to_search_flag = false;
	};

	void Reset()
	{
		RedOffAxisAngle = -1;
		RedLastMode = -1;
		RedMode = -1;
		RedisLastWarn = false;
		RedcurMissleNumber = 0;
		RedEnemyCurMissleNumber = 0;
		RedTime = 0;
		RedTempTime = 0;
		RedDesireHeight = 10000; // 初始10000m
		memset(&RedFireDist, 0, sizeof(double) * MAX_MISSILE_NUM);
		RedLastEnemyLocation = {-1, -1};
		RedAttackCount = 0;
		RedMissleNumber = 0;
		RedDist = 0;
		RedAzimuth = 0;
		RedAzimuth_H = 0;
		memset(&RedMissileDist, 0, sizeof(double) * MAX_MISSILE_NUM);
		RedAttackSitutation = 0;
		RedIsManeuverRight = false;
		RedTgtWaringTimes = 0;
		RedSituationScore = -1;
		RedMissileLiveNumber = 0;
		RedMissileShootTimeSpace = 0;
		RedAgainevade = 0;
		RedEvadeCurWarnNum = 0;
		RedStartTimeOfMozhidao = -1;
		isRedRelayCaptured = 0;
		bool rollout_to_search_flag = false;
		for (int i = 0; i < 6; i++)
		{
			RedModelTime[i] = -1;
		}
	}
};

/*!
 * \struct DecInit
 *
 * \brief 无人机决策初始化接口
 * 无人机初始化接口
 * \author LP
 * \date 2024/07/19
 */
struct RedDecInit
{
	int planeType; // 红方有人机1 ， 蓝方有人机 2 ，...
	int planeNum;  // 我方飞机编号
	int misNum;	   // 我方初始载弹量
	int role;	   // 0僚机 1长机
};
//**********************************************************************************

// UAVDecInput
struct RedUAVDecInput
{
	int planeNum;
	int tAliveCnt;
	bool mIsCrash;
	float mYawRad;
	float mYaw;
	float mRollRad;
	float mPitchRad;
	float mVE;
	float mVN;
	float mVS;
	float mTAS;
	double mLongitude;
	double mLatitude;
	double mAltitude;
	double battlefieldtime;
	bool TarIsAlive;
};

// EnemyDecInput
struct RedEnemyDecInput
{
	int infoType;
	int tID;
	bool tIsAlive;
	double tVE;
	double tVN;
	double tVS;
	double tYaw;
	double tPitch;
	double tRoll;
	double tLongitude;
	double tLatitude;
	double tAltitutde;
	double tmAzi;
	double tmPitch;
	double tmDict;
	double RedLastEnemyLongitude;
	double RedLastEnemyLatitude;
};

// FriendDecInput
struct RedUAVFriInput
{
	bool isAlive;
	float Yaw;
	double Longitude;
	double Latitude;
	double Altitude;
	double distance_friend;
	double azimuth_friend;
	int MissileLive;	// 友方导弹存活状态
	int MissileID;
	int radar_state;	// 友方导弹雷达状态
	// ++++++++ 新增的友方目标信息变量 ++++++++
	int target_count;						// 友方探测到的存活目标数量
	std::array<int, 2> target_id;			// 友方探测到的目标ID列表
	std::array<double, 2> target_longitude; // 友方探测到的目标经度列表
	std::array<double, 2> target_latitude;	// 友方探测到的目标纬度列表
};

// MissileDecInput
struct RedMissileDecInput
{
	std::array<int, MAX_MISSILE_NUM> targetID;		// 导弹目标ID
	std::array<bool, MAX_MISSILE_NUM> misIsOpenEye; // 导弹是否开启末制导， true 开启，false 未开启
	std::array<int, MAX_MISSILE_NUM> misIsLive;		// 导弹是否存活
	// 新增
	std::array<int, MAX_MISSILE_NUM> mState; // 导弹状态
											 // int targetID[MAX_MISSILE_NUM];                       // 导弹目标ID
	// bool misIsOpenEye[MAX_MISSILE_NUM];                 // 导弹是否开启末制导， true 开启，false 未开启
	// int misIsLive[MAX_MISSILE_NUM];                    // 导弹是否存活
};

// RadarDecInput
struct RedRadarDecInput
{
	int targetCnt;
	int warnCnt;
};

// ElectronicPlaneDecInput
struct RedElectronicPlaneDecInput
{
	int tID;
	double hTargetAngle;
};

// ElectronicMissileDecInput
struct RedElectronicMissileDecInput
{
	int MisslesWarnCnt;										// 警告目标数量
	std::array<double, MAX_MISSILE_NUM> hTargetAngle;		// 目标方位角信息   0-360
	std::array<double, MAX_MISSILE_NUM> distance_to_target; // 目标距离信息
															// double hTargetAngle[MAX_MISSILEWARNING_NUM];				// 目标方位角信息   0-360
	// double distance_to_target[MAX_MISSILEWARNING_NUM];			// 目标距离信息
};

// DecInput
struct RedDecInput
{
	RedUAVDecInput uavInput;	// 正常
	RedUAVFriInput uavFriInput; //	新增
	// RedEnemyDecInput targetInput[2];
	std::array<RedEnemyDecInput, 2> targetInput;
	RedMissileDecInput missileInput;
	RedRadarDecInput radarInput;
	// RedElectronicPlaneDecInput electronicPlaneInput[2];
	std::array<RedElectronicPlaneDecInput, 2> electronicPlaneInput;
	RedElectronicMissileDecInput electronicMissileInput;
};

// 描述单架飞机的核心信息
struct GlobalPlaneInfo
{
	int id;
	bool is_alive;
	double longitude;
	double latitude;
	double altitude;
	double yaw;
	double pitch;
	double roll;
	double tas; // 真速
};

// 描述单枚导弹的核心信息
struct GlobalMissileInfo
{
	bool is_alive;
	int target_id;
	int missile_father_id;
	int radar_state;
	double longitude;
	double latitude;
	double altitude;
};

// 最终的全局状态结构体
struct GlobalState_S
{
	// 战场中所有飞机 (0,1号为红方; 2,3号为蓝方)
	std::array<GlobalPlaneInfo, 4> planes;
	// 战场中所有存活的导弹 (这里假设最多追踪12枚)
	std::array<GlobalMissileInfo, 12> missiles;
	int active_missile_count; // 当前存活的导弹数量
};

struct RedUAVexpectControl
{
};
/*!
 * \struct UAVDecOutput
 *
 * \brief 无人机输出接口
 * 无人机控制的输出接口
 * \author LP
 * \date 2024/07/19
 */
struct RedUAVDecOutput
{
};

/*!
 * \struct MissileDecOutput
 *
 * \brief  导弹输出接口
 * 导弹的输出接口、导弹是否发射、锁定目标的id
 * \author LP
 * \date 2024/07/19
 */
struct RedMissileDecOutput
{
	std::array<bool, MAX_MISSILE_NUM> isLaunch; // 我方飞行器的第i枚导弹是否发射,  true 发射，false 未发射（能不能取到导弹的是否存活？我先默认能取到，后续再改变量）
	std::array<int, MAX_MISSILE_NUM> lockOn;	// 我方飞行器的第i枚导弹锁定的目标id
												// bool isLaunch[MAX_MISSILE_NUM];                   // 我方飞行器的第i枚导弹是否发射,  true 发射，false 未发射（能不能取到导弹的是否存活？我先默认能取到，后续再改变量）
	// int lockOn[MAX_MISSILE_NUM];                      // 我方飞行器的第i枚导弹锁定的目标id
};

/*!
 * \struct RadarDecOutput
 *
 * \brief  雷达输出接口
 * 雷达开关以及模式的选择
 * \author LP
 * \date 2024/07/19
 */
struct RedRadarDecOutput
{
	bool isOpen;		   // 是否开启雷达， true 开启，false 关闭
	RadarMode_E radarMode; // 0:正常扫描模式 1:双机HG模式  2:单机HG模式
};

/*!
 * \struct DecOutput
 *
 * \brief 无人机决策输出接口
 *
 * \author LP
 * \date 2024/07/19
 */

struct RedDecOutput
{
	RedUAVDecOutput uavCtrl; // 这个没有用
	RedMissileDecOutput missileCtrl;
	RedRadarDecOutput radarCtrl;
	void Reset()
	{
		// Reset UAV control (no members to reset)

		// Reset Missile control
		std::fill(std::begin(missileCtrl.isLaunch), std::end(missileCtrl.isLaunch), false);
		std::fill(std::begin(missileCtrl.lockOn), std::end(missileCtrl.lockOn), -1); // 假设 -1 为未锁定

		// Reset Radar control
		radarCtrl.isOpen = false;
		radarCtrl.radarMode = RadarMode_E::RM_Normal; // 假设正常扫描模式为默认模式
	}
};

// 红机所需结构体
struct RedSearchVariables
{
	double Desire_Angle = 0;
	int done1 = 0;
	int done2 = 0;
	bool finish_flag = false;
	int searchState = -1; // 0直飞  1转弯  2转圈
	// 重置函数
	void Reset()
	{
		Desire_Angle = 0.0;
		done1 = 0;
		done2 = 0;
		finish_flag = false;
		searchState = -1; // 0直飞 1转弯 2转圈
	}
};
struct RedMidVariables
{

	double Desire_Angle = 0;
	int done1 = 0;
	bool finish_flag = false;
	// 重置函数
	void Reset()
	{
		Desire_Angle = 0.0;
		done1 = 0;
		finish_flag = false;
	}
};
struct RedDetourVariables
{
	double Desire_Angle = 0;
	int done1 = 0;
	bool finish_flag = false;
	// 重置函数
	void Reset()
	{
		Desire_Angle = 0.0;
		done1 = 0;
		finish_flag = false;
	}
};

struct RedAttackVariables
{
	double Desire_Angle = 0;
	int done1 = 0;
	bool manneuver = false;
	bool finish_flag = false;
	// 重置函数
	void Reset()
	{
		Desire_Angle = 0.0;
		done1 = 0;
		manneuver = false;
		finish_flag = false;
	}
};

struct RedEvadeVariables
{
	bool IsFirst = true; // 主函数用
	int nStep = -1;
	double Estimate_Dist[6] = {0, 0, 0, 0, 0, 0};
	int Enemy_Missile_number = 0;
	double desire_Speed = 0;  // 基于态势计算
	double desire_Height = 0; // 基于态势计算
	double desire_angle = 0;  // 期望航向角
	bool Done = false;
	int Done1 = 0; // 我的
	bool Done2 = false;
	int LR = -1;
	int type = -1;
	double Dist = -1;
	int Missile_Warning_Number = 0;
	bool Escaping = false;
	int Maneuver = -1; // 躲避机动
	bool finish_flag = false;
	double t1 = 0; // 我的计时
	// 重置函数
	void Reset()
	{
		IsFirst = true;
		nStep = -1;
		std::fill(std::begin(Estimate_Dist), std::end(Estimate_Dist), 0.0);
		Enemy_Missile_number = 0;
		desire_Speed = 0.0;
		desire_Height = 0.0;
		desire_angle = 0.0;
		Done = false;
		Done1 = 0;
		Done2 = false;
		LR = -1;
		type = -1;
		Dist = -1.0;
		Missile_Warning_Number = 0;
		Escaping = false;
		Maneuver = -1;
		finish_flag = false;
		t1 = 0.0;
	}
};

struct RedRolloutVariables
{
	int done1 = 0;

	void Reset()
	{
		done1 = 0;
	}
};

struct RedFireAndRelayVariables
{
	double Desire_Angle = 0;
	int done1 = 0;
	bool finish_flag = false;
	bool radar_change = false;
	// 重置函数
	void Reset()
	{
		Desire_Angle = 0.0;
		done1 = 0;
		finish_flag = false;
		radar_change = false;
	}
};

struct RedZhanWeiVariables
{
	double Desire_Angle = 0;
	int done1 = 0;
	bool finish_flag = false;
	// 重置函数
	void Reset()
	{
		Desire_Angle = 0.0;
		done1 = 0;
		finish_flag = false;
	}
};

struct CGetState
{
	// int MissileIsAilve = 0;
	// int MissileFireNum = 0;
	int TargetCnt = 0;
	int MissileWarnCnt = 0;
	double WinGame = 0;
	double TarToAttScore = 0;  // 敌机对攻击机的攻击得分
	double TarToLureScore = 0; // 敌机对勾引机的攻击得分
	int FindTar = 0;		   // 两架飞机有其中一架发现敌机为1，都没发现为0
};

#endif

