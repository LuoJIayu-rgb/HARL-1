#pragma once
#ifndef CONTROL_H
#define CONTROL_H
//#include "../Tools/coordinate.h"
#include "../Tools/interface.h"
#include<vector>
#define A2R 3.1415926/180
#define lne 2.71828183
using namespace std;
using namespace Eigen;

class ControlInput
{
public:
	double Yaw_expect;
	double Height_expect;
	double Velocity_expect;
};
class ARP_Data
{
public:
	ARP_Data(){};
	~ARP_Data(){};

	bool Roll_arrive_flag;
	bool Pitch_arrive_flag;
	bool Yaw_arrive_flag;
	//bool Enable[3];//航向角，俯仰角，横滚角使能；
	double last_Yaw_expect;
	double aircraft_A_expect;
	double aircraft_P_expect;
	double aircraft_R_expect;
	double aircraft_V_expect;
	double aircraft_errV;
	double aircraft_errVsum;
	double aircraft_errHei;
	double aircraft_errHeisum;
	int cc=0; //横滚角判定计数器
	std::vector<ControlInput> ContUAV;
};

class Control
{
public:
	//基础控制过程量
	 ControlInput     controlCmd[Max_Plane_Count];//东北大学
	 ARP_Data         aircraftARP[Max_Plane_Count];//东北大学
	 bool             maneuver[Max_Plane_Count] = {false,false,false,false};                    //东北大学

	//编队量
	 Vector3d FormationInfo[4];
	 Vector3d virtualForInfo;
	 Vector3d FormationExpect[4];//世界坐标系 期望点位置
	 double   virtualVelocity;
	 double   virtualHeading;
	 int Command_c[4] = {0,0,0,0};

	 int Point_counter[Max_Plane_Count] = { 0,0,0,0 };
	 bool wayPointarrive[Max_Plane_Count] = { 0,0,0,0 };
	 vector<double>delta_u;//PID偏差，[2]为最新的，[0]为最旧的
	 double yaw_err_max = 40;
};

bool Maximum_turning_maneuver_8(
	ARP_Data& err,
	const double accelerator,
	PlaneState_S& planes);

void controlRun(PlaneState_S* planes, int memberID[], Control &controlCommand);
/**
*   @brief          设置队形信息
*   @param[in]      Mode                虚拟坐标点模式 1：坐标点给定轨迹运动 2：坐标点固定轨迹运动
*   @param[in]      coordinate		    虚拟坐标点位置
*   @param[in]      x                   队形相对于虚拟点载体坐标系的x轴位置
*   @param[in]      y                   队形相对于虚拟点载体坐标系的y轴位置
*   @param[in]      z                   队形相对于虚拟点载体坐标系的z轴位置
*   @param[in]      heading             队形整体形成方向（虚拟点航向）
*   @retval         Void
*/
void setFormation(int Mode, Vector3d coordinate_LLA, Vector3d Formation[], double heading, Control& controlCommand,int team);

void standard_angle(double& Angle);


#endif