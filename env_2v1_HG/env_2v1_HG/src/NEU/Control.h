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
	//bool Enable[3];//����ǣ������ǣ������ʹ�ܣ�
	double last_Yaw_expect;
	double aircraft_A_expect;
	double aircraft_P_expect;
	double aircraft_R_expect;
	double aircraft_V_expect;
	double aircraft_errV;
	double aircraft_errVsum;
	double aircraft_errHei;
	double aircraft_errHeisum;
	int cc=0; //������ж�������
	std::vector<ControlInput> ContUAV;
};

class Control
{
public:
	//�������ƹ�����
	 ControlInput     controlCmd[Max_Plane_Count];//������ѧ
	 ARP_Data         aircraftARP[Max_Plane_Count];//������ѧ
	 bool             maneuver[Max_Plane_Count] = {false,false,false,false};                    //������ѧ

	//�����
	 Vector3d FormationInfo[4];
	 Vector3d virtualForInfo;
	 Vector3d FormationExpect[4];//��������ϵ ������λ��
	 double   virtualVelocity;
	 double   virtualHeading;
	 int Command_c[4] = {0,0,0,0};

	 int Point_counter[Max_Plane_Count] = { 0,0,0,0 };
	 bool wayPointarrive[Max_Plane_Count] = { 0,0,0,0 };
	 vector<double>delta_u;//PIDƫ�[2]Ϊ���µģ�[0]Ϊ��ɵ�
	 double yaw_err_max = 40;
};

bool Maximum_turning_maneuver_8(
	ARP_Data& err,
	const double accelerator,
	PlaneState_S& planes);

void controlRun(PlaneState_S *planes, int memberID[], Control &controlCommand, int planes_count);
/**
*   @brief          ���ö�����Ϣ
*   @param[in]      Mode                ���������ģʽ 1�����������켣�˶� 2�������̶��켣�˶�
*   @param[in]      coordinate		    ���������λ��
*   @param[in]      x                   ����������������������ϵ��x��λ��
*   @param[in]      y                   ����������������������ϵ��y��λ��
*   @param[in]      z                   ����������������������ϵ��z��λ��
*   @param[in]      heading             ���������γɷ�������㺽��
*   @retval         Void
*/
void setFormation(int Mode, Vector3d coordinate_LLA, Vector3d Formation[], double heading, Control& controlCommand,int team);

void standard_angle(double& Angle);


#endif