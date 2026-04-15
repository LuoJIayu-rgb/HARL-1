#pragma once
#include <iostream>
#include <string.h>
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

// ��ƽ̨������
#ifdef _WIN32
#define EXPORT_API __declspec(dllexport)  // Windows
#else
#define EXPORT_API __attribute__((visibility("default")))  // Linux/macOS
#endif

#define Max_Friend_Count			1							//!<����ѷ�����
#define Max_Plane_Count				8							//!<���ɻ�����
#define Max_Missile_Count			12							//!<ÿ�ܷɻ������ص�������
#define Max_Warn_Count				16							//!<��󾯸�����

#define YAW_BASE_SPEED				0.2
#define PITCH_BASE_SPEED			0.2
#define ROLL_BASE_SPEED				0.2
#define DEFAULT_THROTTLE			20

#pragma pack(1)

typedef enum
{
	Close,														//!< �״�ر�
	Scan,														//!< �״�ɨ��
	Track														//!< �״����
} RadarState_E;

typedef enum
{
	RM_Normal,													//!< ����ɨ��ģʽ
	HGSynergy,													//!< ˫��HGģʽ
	HGSingle,													//!< ����HGģʽ
	ESMSynergy,													//!< ESM(����֧Ԯ��ʩ)Эͬģʽ
	RelayGuidance												//!< �����Ƶ�
} RadarMode_E;

typedef enum
{
	GM_Normal,													//!< ����
	Relay														//!< ����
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
	RECV_RADAR_WAVES = 1,										//!< ���յ��״ﲨ
} WarnType_E;

typedef struct
{
	int				_targetID;									//!< Ŀ��ɻ�ID
	double			_tarLongitude;								//!< Ŀ�����꣬���ȣ���λ����
	double			_tarLatitude;								//!< Ŀ�����꣬γ�ȣ���λ����
	double			_tarAltitude;								//!< Ŀ�����꣬�߶ȣ���λ����
	double			_time;										//!< ����澯��ʱ��
} WarnState_S;

typedef struct
{
	int				_missileID;									//!< ����ID
	int				_targetID;									//!< Ŀ��ɻ�ID
	int				_missile_live;								//!< (ע��������)����״̬ ��1��-������ ��0��-δ���� ��-1��-ʧȥ���� ��-2��-δ���� ��-3��-����
	int				_radar_state;								//!< ĩ�Ƶ��״�״̬ 0-�״�δ����Ŀ��  1-ĩ�Ƶ��״ﲶ��Ŀ��
	GuidanceMode_E	_ruidanceMode;								//!< �Ƶ�ģʽ
	double			_longitude;									//!< ���꣬���ȣ���λ����
	double			_latitude;									//!< ���꣬γ�ȣ���λ����
	double			_altitude;									//!< ���꣬�߶ȣ���λ����
} MissileState_S;

typedef struct PlaneState_S
{
	bool			_isAlive;									//!< �Ƿ���
	bool			_isShoot;									//!< ���䵼��

	int				_raderState;								//!< �״�״̬ 0-�ػ� 1-���� 2-����
	int				_raderCaptureCount;							//!< �״ﲶ��л�����

	int				_planeID;									//!< �ɻ�ID
	int				_team;										//!< �Ŷ�

	int				_targetID;									//!< ������Ŀ��ID
	int				_missileCount;								//!< ���䵼������

	int				_recvRadarWarnCount;						//!< ��������

	int				_friendCount;								//!< �ѷ�����

	RadarMode_E		_radarMode;									//!< ��ǰ�״�ģʽ

	double			_battleTime;								//!< ս��ʱ��
	double			_longitude;									//!< ���꣬���ȣ���λ����
	double			_latitude;									//!< ���꣬γ�ȣ���λ����
	double			_altitude;									//!< ���꣬�߶ȣ���λ����

	double			_roll;										//!< ���꣬��ת�ǣ���λ����
	double			_pitch;										//!< ���꣬�����ǣ���λ����
	double			_yaw;										//!< ���꣬ƫ���ǣ���λ���ȣ�ԭʼ�㣺������������˳ʱ��

	double			_roll_ctrl;									//!< ��ת�ǿ��ƣ���Χ -1 �� 1��
	double			_pitch_ctrl;								//!< �����ǿ��ƣ���Χ -1 �� 1��
	double			_yaw_ctrl;									//!< ƫ���ǿ��ƣ���Χ -1 �� 1��
	double			_throttle;									//!< ���ſ��ƣ���Χ 0 �� 100��

	double			_velocity_north;							//!< �ٶȣ����򣬵�λ����/��
	double			_velocity_east;								//!< �ٶȣ����򣬵�λ����/��
	double			_velocity_downward;							//!< �ٶȣ����淽�򣬵�λ����/��

	double			TAS;										//!< �����

	double			_radar_range;								//!< �״�ɨ����룬��λ ��
	double 			_radar_view_range;							//!< 雷达视觉范围，单位：米
	double			_radar_hBeamWidth; 							//!< �״�ˮƽ�������ȣ��Ƕȣ�
	double			_radar_vBeamWidth;							//!< �״ﲨ����ֱ�߶ȣ��Ƕȣ�
	double			_radar_all_hBeamWidth;						//!< �״�ɨ��ȫ��ˮƽ���ȣ��Ƕȣ�
	double			_radar_all_vBeamWidth;						//!< �״�ɨ��ȫ����ֱ���ȣ��Ƕȣ�
	double			_radar_azimuth;								//!< ��ǰ�״�ɨ���ƫ���Ƕ�
	double			_radar_elevation;							//!< ��ǰ�״�ɨ��ĸ����Ƕ�

	HGSynergy_S		_HGSynergy;									//!< ˫��HGʹ�õ�����
	ESMSynergy_S	_ESMSynergy;								//!< ESMЭͬģʽʹ�õ�����
	RelayGuidance_S	_relayGuidance;								//!< �����Ƶ�

	int				_friendList[Max_Friend_Count];				//!< �ѷ�ID�б�
	int				_raderCapturePlanesID[Max_Plane_Count];		//!< �״ﲶ�񵽷ɻ�ID�б�

	MissileState_S	_missileState[Max_Missile_Count];			//!< ����״̬
	WarnState_S		_recvRadarWarnState[Max_Warn_Count];		//!< ���յ��״ﲨ����״̬

	// ���캯������ʼ���б���д��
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

//Ŀ��״̬��Ϣ����ӿ� (�����Ŷ��ṩ)
typedef struct
{
	int	   infoType;						// 0����ȱά��Ϣ   1ȫά��Ϣ��  2ȫά��Ϣ��
	int	   tID;								// �з��ɻ��ı��
	double tVE;								// �з��ɻ��Ķ����ٶ�
	double tVN;								// �з��ɻ��ı����ٶ�
	double tVS;								// �з��ɻ��ĵ����ٶ�
	double tYaw;							// �з��ɻ�������λ�ǣ�ƫ���ǣ���
	double tPitch;							// �з��ɻ�������б�ǣ������ǣ���
	double tRoll;							// �з��ɻ�������б�ǣ���ת�ǣ���

	//�������ϵ
	double tLongitude;						// �з��ɻ��ľ���
	double tLatitude;						// �з��ɻ���γ��
	double tAltitutde;						// �з��ɻ�����

	//������ϵ 
	double tmAzi;							// ���ҷ�λ��
	double tmPitch;							// ���Ҹ�����
	double tmDict;							// ���Ҿ���
} TargetInfo;
#pragma pack()

extern "C++"
{
	/**
	*   @brief          ������ʼ������
	*   @param[in]      acmiPath            ACMI�ļ�����·��
	*   @param[in]      planes				�ɻ���ʼ������
	*   @param[in]      size				�ɻ�����
	*   @retval         bool
	*/
	EXPORT_API bool InitEnv(const char* acmiPath, PlaneState_S* planes, uint32_t size);

	/**
	*   @brief          ��������
	*   @param[in]      dt					����ʱ���� ��λ����
	*   @param[in]      planes				�ɻ�����
	*   @retval         bool
	*/
	EXPORT_API bool EnvStep(double dt, PlaneState_S* planes);

	/**
	*   @brief          �״������������
	*   @param[in]      speed				ɨ���ٶȣ������ٶȣ�
	*   @retval         bool
	*/
	EXPORT_API void RadarStep(int speed);

	/**
	*   @brief          ����ս���߽�
	*	@param[in]      num					�߽���
	*	@param[in]      baseLongitude		���㾭�ȣ����Ͻǣ�
	*	@param[in]      baseLatitude		����γ�ȣ����Ͻǣ�
	*	@param[in]      baseAltitude		����߶ȣ����Ͻǣ�
	*	@param[in]      xLen				����(��)
	*	@param[in]      yLen				����(��)
	*	@param[in]      zLen				�߶�(��)
	* 	@param[in]      color				��ɫ
	*/
	EXPORT_API void AddBoundary(int num, double baseLongitude, double baseLatitude, double baseAltitude,
											double xLen, double yLen, double zLen, Color_E color);

	/**
	*   @brief          ��÷ɻ���ǰ״̬
	*   @param[in]      in_id		�ɻ�ID
	*   @retval         const PlaneState_S*
	*/
	EXPORT_API const PlaneState_S* GetPlaneState(const int in_id);

	/**
	*   @brief          �ж�ָ��HG�״�Эͬģʽ�Ƿ����
	*   @param[in]      selfPlane	���ƻ���PlaneState_Sָ��
	*   @retval         bool		�Ƿ����
	*/
	EXPORT_API bool IsHGSynergy(PlaneState_S* selfPlane);

	/**
	*   @brief          �ж�ָ��ESM�״�Эͬģʽ�Ƿ����
	*   @param[in]      selfPlane		���ƻ���PlaneState_Sָ��
	*	@param[in]      enemyPlaneID	�л�ID
	*   @retval         bool			�Ƿ����
	*/
	EXPORT_API bool IsESMSynergy(PlaneState_S* selfPlane, int enemyPlaneID);

	/**
	*   @brief          �����״�ģʽ
	*   @param[in]      selfPlane	���ƻ���PlaneState_Sָ��
	*	@param[in]		radarMode	�״�ģʽ
	*/
	EXPORT_API void SetRadarMode(PlaneState_S* selfPlane, RadarMode_E radarMode);

	/**
	*   @brief          ���TargetInfo����
	*   @param[in]      selfPlane		���ƻ���PlaneState_Sָ��
	*   @param[in]      inRadarMode		�״�ģʽ
	*/
	EXPORT_API vector<TargetInfo> GetTargetInfo(PlaneState_S* selfPlane, RadarMode_E inRadarMode);

	/**
	*   @brief          ��ÿɽ����Ƶ��ķɻ�ID
	*   @param[in]      selfPlane			�����ػ���PlaneState_Sָ��
	*	@param[in]      missileID			��Ҫ�����Ƶ��ĵ���ID
	*   @retval         int					�ɽ����Ƶ��ѷ��ɻ�ID
	*/
	EXPORT_API int GetRelayGuidancePlaneID(PlaneState_S* selfPlane, int missileID);

	/**
	*   @brief          ���ý����Ƶ�ģʽ
	*   @param[in]      selfPlane			�����ػ���PlaneState_Sָ��
	*	@param[in]      missileID			��Ҫ�����Ƶ��ĵ���ID
	*   @retval         friendID			�ɽ����Ƶ��ѷ��ɻ�ID
	*/
	EXPORT_API void SetRelayGuidanceMode(PlaneState_S* selfPlane, int missileID, int friendID);
}

