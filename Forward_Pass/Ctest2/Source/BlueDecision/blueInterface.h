#pragma once
#include"../NEU/constVariables.h"
#include"../Tools/interface.h"

enum BLUEActionMode {
	FirstSearch_Mode = 0,	///< 单机初次搜索
	Search_Mode,			///< 单机寻敌模式 1
	Medium_Guidance_Mode,	///< 单机中制导模式 2
	Attack_Mode,			///< 单机攻击模式3 
	Evade_Mode,				///< 单机转出模式4
	Detour_Mode           ///< 单机转入模式5
};

struct BlueDecProcess
{
	int BlueLastMode;		  //上一时刻处于什么场景
	int BlueMode;			  // 判断当前场景
	int BlueWarnNum; //敌机导弹末制导告警数量
	int BlueRadatWarnNum; //敌机雷达告警信息
	bool BlueisLastWarn;      // 上一时刻是否有末制导
	int BlueAgainevade;       //连续两次躲避标志位   0不需要  1开始躲避  2躲避后续标志
	int BluecurMissleNumber;  // 当前发射导弹序号
	int BlueEnemyCurMissleNumber; //敌机导弹发射统计
	long long BlueTime;     //实际战场时间（单位s）
	long long BlueTempTime; //临时计时标志位（在不同模块重复使用)
	double BlueFireDist[MAX_MISSILE_NUM];    //导弹发射距离
	std::vector<double> BlueLastEnemyLocation;				  // 上时刻敌机经纬信息
	double BlueDesireHeight; //最佳高度(每回合计算一次)
	double BlueAttackCount;
	int BlueMissleNumber; //导弹发射数
	double BlueDist; //敌我距离
	double BlueLastDist; //历史敌我距离
	double BlueAzimuth; //敌我方位角
	double BlueDist_new[2]; //敌我距离
	double BlueAzimuth_new[2]; //敌我方位角
	double BlueAzimuth_H; //历史敌我方位角
	float BlueOffAxisAngle; //离轴角
	double BlueMissileDist[MAX_MISSILE_NUM]; //导弹与敌机的距离
	int BlueAttackSitutation;                 // 敌我的攻击态势
	int BlueSituationScore;
	int BlueMissileLiveNumber; //当前导弹存活数

	bool BlueIsManeuverRight; //是否满足攻击约束
	int BlueTgtWaringTimes;    // 敌方雷达可以扫描到本机的时间记录 
	int BlueMissileShootTimeSpace;  //发射一枚导弹的时间间隔 

	int BlueEvadeCurWarnNum;         // 连续躲避此时告警数量      
	double BlueModelTime[6];
	double BlueStartTimeOfMozhidao;

	BlueDecProcess()
	{
		BlueOffAxisAngle = -1;
		BlueLastMode = -1;
		BlueMode = -1;
		BlueisLastWarn = false;
		BluecurMissleNumber = 0;
		BlueEnemyCurMissleNumber = 0;
		BlueTime = 0;
		BlueTempTime = 0;
		BlueDesireHeight = 10000; //初始10000m
		memset(&BlueFireDist, 0, sizeof(double) * MAX_MISSILE_NUM);
		BlueLastEnemyLocation = { -1, -1 };
		BlueAttackCount = 0;
		BlueMissleNumber = 0;
		BlueDist = 0;
		BlueAzimuth = 0;
		BlueAzimuth_H = 0;
		memset(&BlueMissileDist, 0, sizeof(double) * MAX_MISSILE_NUM);
		BlueAttackSitutation = 0;
		BlueIsManeuverRight = false;
		BlueTgtWaringTimes = 0;
		BlueSituationScore = -1;
		BlueMissileLiveNumber = 0;
		BlueMissileShootTimeSpace = 0;
		BlueAgainevade = 0;
		BlueEvadeCurWarnNum = 0;
		BlueStartTimeOfMozhidao = -1;
		for (int i = 0; i < 6; i++)
		{
			BlueModelTime[i] = -1;
		}
	};

	void Reset()
	{
		BlueOffAxisAngle = -1;
		BlueLastMode = -1;
		BlueMode = -1;
		BlueisLastWarn = false;
		BluecurMissleNumber = 0;
		BlueEnemyCurMissleNumber = 0;
		BlueTime = 0;
		BlueTempTime = 0;
		BlueDesireHeight = 10000; //初始10000m
		memset(&BlueFireDist, 0, sizeof(double) * MAX_MISSILE_NUM);
		BlueLastEnemyLocation = { -1, -1 };
		BlueAttackCount = 0;
		BlueMissleNumber = 0;
		BlueDist = 0;
		BlueAzimuth = 0;
		BlueAzimuth_H = 0;
		memset(&BlueMissileDist, 0, sizeof(double) * MAX_MISSILE_NUM);
		BlueAttackSitutation = 0;
		BlueIsManeuverRight = false;
		BlueTgtWaringTimes = 0;
		BlueSituationScore = -1;
		BlueMissileLiveNumber = 0;
		BlueMissileShootTimeSpace = 0;
		BlueAgainevade = 0;
		BlueEvadeCurWarnNum = 0;
		BlueStartTimeOfMozhidao = -1;
		for (int i = 0; i < 6; i++)
		{
			BlueModelTime[i] = -1;
		}
	}
};




struct BLUEDecInit {
	int planeType;                                      // 红方有人机1 ， 蓝方有人机 2 ，...
	int planeNum;										// 我方飞机编号
	int misNum;											// 我方初始载弹量
	int role;                                           // 0僚机 1长机
};
struct BLUEUAVDecInput {
	int	  planeNum;                                    // 我方飞机编号
	bool  mIsCrash;      							   // 飞行器是否坠毁 , true  毁坏, false 健康  
	float mYawRad;                                     // 航迹方位角（偏航角）,取值范围[-pi, pi]
	float mRollRad;                                    // 航迹滚转角（滚转角）,取值范围[-pi, pi]
	float mPitchRad;                                   // 航迹倾斜角（俯仰角）,取值范围[-pi/2, pi/2]
	float mVE;                                         // 地面坐标系下，飞机的东向速度
	float mVN;                                         // 地面坐标系下，飞机的北向速度
	float mVS;                                         // 地面坐标系下，飞机的天向速度
	float mTAS;                                        // 真空速
	double mLongitude;                                 // 飞机的经度，范围[-180, 180]
	double mLatitude;								   // 飞机的纬度，范围[-90, 90]
	double mAltitude;								   // 飞机海拔
};

/*!
 * \struct EnemyDecInput
 *
 * \brief 目标状态信息输入接口,从数据融合获取目标数据
 *	从状态转移获取敌方状态信息的接口
 * \author LP
 * \date 2024/07/19
 */
struct BLUEEnemyDecInput {
	int	   infoType;						// 0距离缺维信息   1全维信息粗  2全维信息精
	int	   tID;								// 敌方飞机的编号
	double tVE;								// 敌方飞机的东向速度
	double tVN;								// 敌方飞机的北向速度
	double tVS;								// 敌方飞机的地向速度
	double tYaw;							// 敌方飞机航迹方位角（偏航角）度
	double tPitch;							// 敌方飞机航迹倾斜角（俯仰角）度
	double tRoll;							// 敌方飞机航迹倾斜角（滚转角）度

	//大地坐标系
	double tLongitude;						// 敌方飞机的经度
	double tLatitude;						// 敌方飞机的纬度
	double tAltitutde;						// 敌方飞机海拔

	//极坐标系 
	double tmAzi;							// 敌我方位角
	double tmPitch;							// 敌我俯仰角
	double tmDict;							// 敌我距离
};

/*!
 * \struct struct FireCtrlDecInput
 *
 * \brief  火控信息输入接口
 * 火控信息的一些基本参数设置
 * \author LP
 * \date 2024/07/19
 */
struct BLUEFireCtrlDecInput {
	float D_PI[MAX_MISSILE_NUM];                                      // 概率截获距离,正实数：120000m    
	float D_MKmax[MAX_MISSILE_NUM];									// 不可逃逸区最大攻击距离,正实数：30000m
	float D_MKmin[MAX_MISSILE_NUM];									// 不可逃逸区最小攻击距离,正实数：20000m
	float Phi_MKmax[MAX_MISSILE_NUM];									// 不可逃逸区圆锥角,范围 [-pi, pi]：2.0944（120°）
	float Phi_Mmax[MAX_MISSILE_NUM];									// 最大离轴发射角,范围 [-pi, pi]：0.610865（35°）
};

/*!
 * \struct MissileDecInput
 *
 * \brief 导弹信息的输入接口
 * 从仿真环境中获取导弹状态信息
 * \author LP
 * \date 2024/07/19
 */
struct BLUEMissileDecInput {
	int targetID[MAX_MISSILE_NUM];                       // 导弹目标ID
	bool misIsOpenEye[MAX_MISSILE_NUM];                 // 导弹是否开启末制导， true 开启，false 未开启
	int misIsLive[MAX_MISSILE_NUM];                    // 导弹是否存活 
};

/*!
 * \struct RadarDecInput {
 *
 * \brief  雷达信息输入接口
 *	从状态转移中获取目标数量和告警数量
 * \author LP
 * \date 2024/07/19
 */
struct BLUERadarDecInput {
	int targetCnt;
	int warnCnt;                                        // 警告目标数量(敌机雷达波告警)
};
/*!
 * \struct ElectronicPlaneDecInput
 *
 * \brief 电子战信息输入接口（敌机雷达波告警）
 * 从状态转移中获取电子战告警信息
 * \author LP
 * \date 2024/07/19
 */
struct BLUEElectronicPlaneDecInput {
	int tID;
	double hTargetAngle;				// 目标方位角信息   0-360
};

/*!
 * \struct ElectronicMissileDecInput
 *
 * \brief 电子战信息输入接口（导弹末制导告警）
 * 从状态转移中获取电子战告警、敌导弹末制导告警
 * \author LP
 * \date 2024/07/19
 */
struct BLUEElectronicMissileDecInput {
	int MisslesWarnCnt;                                        // 警告目标数量
	double hTargetAngle[MAX_MISSILEWARNING_NUM];				// 目标方位角信息   0-360
};

/*!
 * \struct DecInput
 *
 * \brief 无人机决策输入接口
 * 无人机决策的输入接口
 * \author LP
 * \date 2024/07/19
 */
struct BLUEDecInput {
	BLUEUAVDecInput uavInput; //正常
	BLUEEnemyDecInput targetInput[2]; //
	BLUEFireCtrlDecInput fireInput; // 均为常量，正常
	BLUEMissileDecInput missileInput;
	BLUERadarDecInput radarInput;
	BLUEElectronicPlaneDecInput electronicPlaneInput[2];
	BLUEElectronicMissileDecInput electronicMissileInput;
};


struct BLUEUAVDecOutput {

};

/*!
 * \struct MissileDecOutput
 *
 * \brief  导弹输出接口
 * 导弹的输出接口、导弹是否发射、锁定目标的id
 * \author LP
 * \date 2024/07/19
 */
struct BLUEMissileDecOutput {
	bool isLaunch[MAX_MISSILE_NUM];                   // 我方飞行器的第i枚导弹是否发射,  true 发射，false 未发射（能不能取到导弹的是否存活？我先默认能取到，后续再改变量）
	int lockOn[MAX_MISSILE_NUM];                      // 我方飞行器的第i枚导弹锁定的目标id 
};

/*!
 * \struct RadarDecOutput
 *
 * \brief  雷达输出接口
 * 雷达开关以及模式的选择
 * \author LP
 * \date 2024/07/19
 */
struct BLUERadarDecOutput {
	bool isOpen;									 // 是否开启雷达， true 开启，false 关闭
	RadarMode_E radarMode;                                   //0:正常扫描模式 1:双机HG模式  2:单机HG模式									
};

/*!
 * \struct DecOutput
 *
 * \brief 无人机决策输出接口
 *
 * \author LP
 * \date 2024/07/19
 */

struct BLUEDecOutput {
	BLUEUAVDecOutput uavCtrl;                                            //这个没有用
	BLUEMissileDecOutput missileCtrl;
	BLUERadarDecOutput radarCtrl;
	// 重置函数
	void Reset() {
		// Reset UAV control (no members to reset)

		// Reset Missile control
		std::fill(std::begin(missileCtrl.isLaunch), std::end(missileCtrl.isLaunch), false);
		std::fill(std::begin(missileCtrl.lockOn), std::end(missileCtrl.lockOn), -1);  // 假设 -1 为未锁定

		// Reset Radar control
		radarCtrl.isOpen = false;
		radarCtrl.radarMode = RadarMode_E::RM_Normal; // 假设正常扫描模式为默认模式

	}
};



//蓝机所需结构体
struct BlueSearchVariables {
	double Desire_Angle = 0;
	int done1 = 0;
	int done2 = 0;
	bool finish_flag = false;
	int  searchState = -1; // 0直飞  1转弯  2转圈
	// 重置函数
	void Reset() {
		Desire_Angle = 0.0;
		done1 = 0;
		done2 = 0;
		finish_flag = false;
		searchState = -1;  // 0直飞 1转弯 2转圈
	}
};
struct BlueMidVariables {

	double Desire_Angle = 0;
	int done1 = 0;
	bool finish_flag = false;
	// 重置函数
	void Reset() {
		Desire_Angle = 0.0;
		done1 = 0;
		finish_flag = false;
	}
};
struct BlueDetourVariables {
	double Desire_Angle = 0;
	int done1 = 0;
	bool finish_flag = false;
	// 重置函数
	void Reset() {
		Desire_Angle = 0.0;
		done1 = 0;
		finish_flag = false;
	}
};

struct BlueAttackVariables {
	double Desire_Angle = 0;
	int done1 = 0;
	bool manneuver = false;
	bool finish_flag = false;
	// 重置函数
	void Reset() {
		Desire_Angle = 0.0;
		done1 = 0;
		manneuver = false;
		finish_flag = false;
	}
};

struct BlueEvadeVariables {
	bool IsFirst = true; //主函数用
	int nStep = -1;
	double Estimate_Dist[6] = { 0, 0, 0, 0, 0, 0 };
	int Enemy_Missile_number = 0;
	double desire_Speed = 0; //基于态势计算
	double desire_Height = 0; //基于态势计算
	double desire_angle = 0; //期望航向角
	bool Done = false;
	int Done1 = 0;  //我的
	bool Done2 = false;
	int LR = -1;
	int type = -1;
	double Dist = -1;
	int Missile_Warning_Number = 0;
	bool Escaping = false;
	int Maneuver = -1; //躲避机动
	bool finish_flag = false;
	double t1 = 0;//我的计时

	// 重置函数
	void Reset() {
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
		//base_heading_angle = 0.0;
		//blueToAttDist = 0.0;
	}

};
