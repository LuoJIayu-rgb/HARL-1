#pragma once
#include <iostream>
#include <vector>
#include <random>

const double PI = 3.14159265358;
const double R_to_GR = (180.0 / PI);
const double GR_to_R = (PI / 180.0);
const double EARTH_RADIUS = 6371000.0;
const double EARTH_G = 9.8;
const float KNOT_ONE = 0.5144f;

// 11.10���������������������ο�����ʦ�ĵ������ڸ�������Ͳ��Ա仯��
const double MAX_Speed = 1.6;                           // ����ٶ�MA
const double Cruising_Speed = 1.0;                      // Ѳ���ٶ�
const double Overloading_RangeLow = -2;                 // ��������
const double Overloading_RangeHigh = 7.5;               // ��������
const double MAX_Height = 18300;                        // ���߶�
const double MIN_Height = 0;                            // ��С�߶�
const double MAX_AttackDis = 120000;                    // ��󹥻�����
const double Min_AttackDis = 10000;						// ��С��������
const double radarMinDis = 5000;						// �״���С̽�����
const double MAX_DecTime = 30;                          // ���̽��ʱ��
const double OpenCloseRadarPeriod = 7;                  // ��Ъ�����״�����

const float Max_Off_Axis_Angle = 30;                    // ������ᷢ��ǣ��ǿ�������
const double Optimal_Speed = 408;						// ����ٶȣ��̶�1.2MA��
const double Optimal_Height = 10000;					// ��Ѹ߶ȣ�ÿ�غϼ���һ�Σ������ɺ���㣡��
const double Cruise_Height = 8000;						// Ѳ���߶�
const double Maneuver_Speed = 340;						// �����ٶ�
const double Crusie_Speed = 340;						// Ѳ���ٶ�

// 12.11--�߶Ⱥ��ٶȷּ�
const double Speed_Level1 = 1.4 * 340;
const double Speed_Level2 = 1.2 * 340;
const double Speed_Level3 = 1.0 * 340;
const double Speed_Level4 = 0.8 * 340;
const double Speed_Level5 = 0.6 * 340;
const double Height_Level1 = 11000;
const double Height_Level2 = 10000;
const double Height_Level3 = 8000;
const double Height_Level4 = 6000;
const double Height_Level5 = 4000;

// 11.11��������ģʽ����





struct Point {
	//�߸�����ĵ�
	int planeID;
	double x;
	double y;
	double z;
	double roll;
	double pitch;
	double azimuth;
	double v;
	double time;

	float V_cmd;
	float H_cmd;
	float A_cmd;

	Point();
	Point(double x, double y, double z, double azimuth, double v, float V_cmd, float H_cmd, float A_cmd);
	Point(double x, double y, double z);
	Point(double x, double y, double z, double azimuth, double pitch, double v);
	Point(double x, double y, double z, double azimuth, double v);
	Point(int planeID, double x, double y, double z, double azimuth, double pitch, double roll, double v, float V_cmd, float H_cmd, float A_cmd);
	bool operator == (const Point& p)
	{
		return x == p.x && y == p.y;
	}
	bool operator < (const Point& pk) const
	{
		return  x < pk.x;
	}
	//Point(int planeID, double x, double y, double z, double azimuth, double v);
};





double DisOfTwoPoint(double slog, double slat, double elog, double elat);                                           // ����������֮��ľ��� 
float Cal_Heading_T(double Long, double Lat, double long_T, double lat_T);                                          // �����������  ����ϵΪ ����0�ȣ�˳ʱ��Ϊ���� 0��360
std::pair<double, double> CompPosition(float delta_de_inm, float delta_dn_inm, double longitude, double latitude);  // ��λ���þ�γ�ȼ���,��λ�ǵ�λ�Ƕ�
std::pair<double, double> generateLon_Lat(double s_lon, double s_lat, double angle, double distance);               // ����λ�� ����λ��    ������γ������

Point toXYZ(double lon, double lat, double h);                                                                      // ��γ��ת��XYZ         
double angleStandardization(double angle);																			// �Ƕȱ�׼��
double angletorad(double angle);																					//�Ƕ�ת������,�Ƕ�ת����0-2pi
double radtoangle(double rad);																						//�Ƕ�ת�����������ȱ�ɽǶȣ��� 0 �� 360 ֮��
double Pinth_Angle_Range_conversion(double angle);																	//ȷ�����Ƕ�ת��Ϊ[-pi/2, pi/2)
double Angle_Range_conversion(double angle);																		//ȷ�����Ƕ�ת��Ϊ[-pi,pi)
double Get_Desire_Speed(const double Velocity); //��ȡ�׶��ٶ�
double Get_Desire_Height(const double Height); //��ȡ�׶θ߶�
bool isAngleEnough(double eDelta,double angle1,double angle2);     // ����Ƕ�Ϊ�Ƕ�
double isAngleEnough_off_axis(double angle1, double angle2);                                                   // ����Ƕ�Ϊ�Ƕ�

double distance(double mine_x, double mine_y, double mine_z, double enemy_x, double enemy_y, double enemy_z);       //������Ҿ���
double distance(double mine_x, double mine_y, double enemy_x, double enemy_y);                                      //������Ҿ���