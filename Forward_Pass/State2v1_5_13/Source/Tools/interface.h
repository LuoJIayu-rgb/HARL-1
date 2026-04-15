#pragma once
#include <iostream>
#include <string.h>
#include <conio.h>
#include <stdio.h>
#include <math.h>
#include <vector>
#include <map>

#include "../CombatSimulation/UnitDefine.h"
#include "../TacView/TacViewOutput.h"
#include "../TacView/wgua.h"

using namespace std;
using namespace TacView;
using namespace Eigen;
using namespace CombatSimulation;

#define Max_Friend_Count			1							//!<最大友方数量
#define Max_Plane_Count				8							//!<最大飞机数量
#define Max_Missile_Count			6							//!<每架飞机最大挂载导弹数量
#define Max_Warn_Count				16							//!<最大警告数量

#define YAW_BASE_SPEED				0.2
#define PITCH_BASE_SPEED			0.2
#define ROLL_BASE_SPEED				0.2
#define DEFAULT_THROTTLE			20

#pragma pack(1)

typedef enum
{
	Close,														//!< 雷达关闭
	Scan,														//!< 雷达扫描
	Track														//!< 雷达跟踪
} RadarState_E;

typedef enum
{
	RM_Normal,													//!< 正常扫描模式
	HGSynergy,													//!< 双机HG模式
	HGSingle,													//!< 单机HG模式
	ESMSynergy,													//!< ESM(电子支援措施)协同模式
	RelayGuidance												//!< 接力制导
} RadarMode_E;

typedef enum
{
	GM_Normal,													//!< 正常
	Relay														//!< 接力
} GuidanceMode_E;

typedef struct
{
	int			_planeID;
	int			_targetID;
	int			_missileID;
} RelayGuidance_S;

typedef struct
{
	bool		_isOpen;
	double		_radarLength;
	double		_overlapHAngle;
	double		_overlapVAngle;
	double		_overlapLength;
	double		_originX;
	double		_originY;
	double		_originZ;
} HGSynergy_S;

typedef struct
{
	bool	_isOpen;
	bool	_isUsable;
	bool	_isMaster;
	int		_friendId;
	int		_enemyId;
} ESMSynergy_S;

typedef enum
{
	RECV_RADAR_WAVES = 1,										//!< 接收到雷达波
} WarnType_E;

typedef struct
{
	int				_targetID;									//!< 目标飞机ID
	double			_tarLongitude;								//!< 目标坐标，经度，单位：度
	double			_tarLatitude;								//!< 目标坐标，纬度，单位：度
	double			_tarAltitude;								//!< 目标坐标，高度，单位：米
	double			_time;										//!< 加入告警的时间
} WarnState_S;

typedef struct
{
	int				_missileID;									//!< 导弹ID
	int				_targetID;									//!< 目标飞机ID
	int				_missile_live;								//!< 导弹状态 （1）-运行中 （0）-未发射 （-1）-失去引导 （-2）-未命中 （-3）-命中
	int				_radar_state;								//!< 末制导雷达状态 0-雷达未捕获目标  1-末制导雷达捕获目标
	GuidanceMode_E	_ruidanceMode;								//!< 制导模式
	double			_longitude;									//!< 坐标，经度，单位：度
	double			_latitude;									//!< 坐标，纬度，单位：度
	double			_altitude;									//!< 坐标，高度，单位：米
} MissileState_S;

typedef struct PlaneState_S
{
	bool			_isAlive;									//!< 是否存活
	bool			_isShoot;									//!< 发射导弹

	int				_raderState;								//!< 雷达状态 0-关机 1-搜索 2-锁定
	int				_raderCaptureCount;							//!< 雷达捕获敌机数量

	int				_planeID;									//!< 飞机ID
	int				_team;										//!< 团队

	int				_targetID;									//!< 攻击的目标ID
	int				_missileCount;								//!< 导弹数量

	int				_recvRadarWarnCount;						//!< 警告数量

	int				_friendCount;								//!< 友方数量

	RadarMode_E		_radarMode;									//!< 当前雷达模式

	double			_battleTime;								//!< 战场时间
	double			_longitude;									//!< 坐标，经度，单位：度
	double			_latitude;									//!< 坐标，纬度，单位：度
	double			_altitude;									//!< 坐标，高度，单位：米

	double			_roll;										//!< 坐标，滚转角，单位：度
	double			_pitch;										//!< 坐标，俯仰角，单位：度
	double			_yaw;										//!< 坐标，偏航角，单位：度，原始点：正北，正方向：顺时针

	double			_roll_ctrl;									//!< 滚转角控制（范围 -1 至 1）
	double			_pitch_ctrl;								//!< 俯仰角控制（范围 -1 至 1）
	double			_yaw_ctrl;									//!< 偏航角控制（范围 -1 至 1）
	double			_throttle;									//!< 油门控制（范围 0 至 100）

	double			_velocity_north;							//!< 速度，北向，单位：米/秒
	double			_velocity_east;								//!< 速度，东向，单位：米/秒
	double			_velocity_downward;							//!< 速度，地面方向，单位：米/秒

	double			TAS;										//!< 真空速

	double			_radar_range;								//!< 雷达扫描距离，单位 米
	double			_radar_hBeamWidth; 							//!< 雷达水平波束宽度（角度）
	double			_radar_vBeamWidth;							//!< 雷达波束垂直高度（角度）
	double			_radar_all_hBeamWidth;						//!< 雷达扫描全部水平宽度（角度）
	double			_radar_all_vBeamWidth;						//!< 雷达扫描全部垂直宽度（角度）
	double			_radar_azimuth;								//!< 当前雷达扫描的偏航角度
	double			_radar_elevation;							//!< 当前雷达扫描的俯仰角度

	HGSynergy_S		_HGSynergy;									//!< 双机HG使用的数据
	ESMSynergy_S	_ESMSynergy;								//!< ESM协同模式使用的数据
	RelayGuidance_S	_relayGuidance;								//!< 接力制导

	int				_friendList[Max_Friend_Count];				//!< 友方ID列表
	int				_raderCapturePlanesID[Max_Plane_Count];		//!< 雷达捕获到飞机ID列表

	MissileState_S	_missileState[Max_Missile_Count];			//!< 导弹状态
	WarnState_S		_recvRadarWarnState[Max_Warn_Count];		//!< 接收到雷达波警告状态

	PlaneState_S():
		_roll_ctrl(YAW_BASE_SPEED), 
		_pitch_ctrl(PITCH_BASE_SPEED), 
		_yaw_ctrl(ROLL_BASE_SPEED), 
		_throttle(DEFAULT_THROTTLE),
		_radar_range(RADAR_RANGE),
		_radar_hBeamWidth(RADAR_HBEAMWIDTH),
		_radar_vBeamWidth(RADAR_VBEAMWIDTH),
		_radar_all_hBeamWidth(RADAR_ALL_HBEAMWIDTH),
		_radar_all_vBeamWidth(RADAR_ALL_VBEAMWIDTH)
	{}

	void initRadar()
	{
		_radar_range			= RADAR_RANGE;
		_radar_hBeamWidth		= RADAR_HBEAMWIDTH;
		_radar_vBeamWidth		= RADAR_VBEAMWIDTH;
		_radar_all_hBeamWidth	= RADAR_ALL_HBEAMWIDTH;
		_radar_all_vBeamWidth	= RADAR_ALL_VBEAMWIDTH;
		_radarMode				= RadarMode_E::RM_Normal;
	}

	void initCtrl()
	{
		_roll_ctrl	= YAW_BASE_SPEED;
		_pitch_ctrl = PITCH_BASE_SPEED;
		_yaw_ctrl	= ROLL_BASE_SPEED;
		_throttle	= DEFAULT_THROTTLE;
	}
} PlaneState_S;

//目标状态信息输入接口 (东大团队提供)
typedef struct
{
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
} TargetInfo;
#pragma pack()

extern "C++"
{
	/**
	*   @brief          单机初始化环境
	*   @param[in]      acmiPath            ACMI文件保存路径
	*   @param[in]      planes				飞机初始化数据
	*   @param[in]      size				飞机数量
	*   @retval         bool
	*/
	__declspec(dllexport) bool InitEnv(const char* acmiPath, PlaneState_S* planes, uint32_t size);

	/**
	*   @brief          单步解算
	*   @param[in]      dt					单步时间间隔 单位：秒
	*   @param[in]      planes				飞机数据
	*   @retval         bool
	*/
	__declspec(dllexport) bool EnvStep(double dt, PlaneState_S* planes);

	/**
	*   @brief          雷达独立单步解算
	*   @param[in]      speed				扫描速度（几倍速度）
	*   @retval         bool
	*/
	__declspec(dllexport) void RadarStep(int speed);

	/**
	*   @brief          添加战场边界
	*	@param[in]      num					边界编号
	*	@param[in]      baseLongitude		基点经度（左上角）
	*	@param[in]      baseLatitude		基点纬度（左上角）
	*	@param[in]      baseAltitude		基点高度（左上角）
	*	@param[in]      xLen				长度(米)
	*	@param[in]      yLen				宽度(米)
	*	@param[in]      zLen				高度(米)
	* 	@param[in]      color				颜色
	*/
	__declspec(dllexport) void AddBoundary(int num, double baseLongitude, double baseLatitude, double baseAltitude,
											double xLen, double yLen, double zLen, Color_E color);

	/**
	*   @brief          获得飞机当前状态
	*   @param[in]      in_id		飞机ID
	*   @retval         const PlaneState_S*
	*/
	__declspec(dllexport) const PlaneState_S* GetPlaneState(const int in_id);

	/**
	*   @brief          判断指定HG雷达协同模式是否可用
	*   @param[in]      selfPlane	控制机的PlaneState_S指针
	*   @retval         bool		是否可用
	*/
	__declspec(dllexport) bool IsHGSynergy(PlaneState_S* selfPlane);

	/**
	*   @brief          判断指定ESM雷达协同模式是否可用
	*   @param[in]      selfPlane		控制机的PlaneState_S指针
	*	@param[in]      enemyPlaneID	敌机ID
	*   @retval         bool			是否可用
	*/
	__declspec(dllexport) bool IsESMSynergy(PlaneState_S* selfPlane, int enemyPlaneID);

	/**
	*   @brief          设置雷达模式
	*   @param[in]      selfPlane	控制机的PlaneState_S指针
	*	@param[in]		radarMode	雷达模式
	*/
	__declspec(dllexport) void SetRadarMode(PlaneState_S* selfPlane, RadarMode_E radarMode);

	/**
	*   @brief          获得TargetInfo数据
	*   @param[in]      selfPlane		控制机的PlaneState_S指针
	*   @param[in]      inRadarMode		雷达模式
	*/
	__declspec(dllexport) vector<TargetInfo> GetTargetInfo(PlaneState_S* selfPlane, RadarMode_E inRadarMode);

	/**
	*   @brief          获得可接力制导的飞机ID
	*   @param[in]      selfPlane			导弹载机的PlaneState_S指针
	*	@param[in]      missileID			需要接力制导的导弹ID
	*   @retval         int					可接力制导友方飞机ID
	*/
	__declspec(dllexport) int GetRelayGuidancePlaneID(PlaneState_S* selfPlane, int missileID);

	/**
	*   @brief          设置接力制导模式
	*   @param[in]      selfPlane			导弹载机的PlaneState_S指针
	*	@param[in]      missileID			需要接力制导的导弹ID
	*   @retval         friendID			可接力制导友方飞机ID
	*/
	__declspec(dllexport) void SetRelayGuidanceMode(PlaneState_S* selfPlane, int missileID, int friendID);
}

