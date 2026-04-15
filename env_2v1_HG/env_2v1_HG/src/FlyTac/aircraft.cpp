// --------------------------------------------------------------------------------------------------------------------------------
/**
*   @file           aircft.cpp
*   @brief          ����������ѧ
*   @details		��������ϵԭ��λ�ڲο��㣬X��ָ�򱱱ߣ�Y��ָ�򶫱ߣ�Z��ָ����¡�
					��������ϵԭ��λ�����ĵ㣬X��ָ���ͷǰ����Y��ָ���Ҳ࣬Z��ָ���·���
					��������ϵ��Ϊ����ϵ��
					��
					��
					��
					��
*   @author         LiDaiwei
*   @date           20191212
*   @version        1.0.0.1
*   @par Copyright
*                   LiDaiwei
*   @par History
*                   1.0.0.1: LiDaiwei, 20191212, �״δ���
*

*/

// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @name           ͷ�ļ���
 *   @{
 */

#include "aircraft.h"
#include <algorithm>

#include <iostream>
using namespace std;
using namespace Eigen;
/** @}  */

// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @brief          �ɽ��ٶ�����Ԫ����΢��
 *   @details        �ɽ��ٶ�����Ԫ����΢��
 *   @param[out]     dq              �ӻ���ϵ������ϵ��ת����Ԫ��΢��:4ά����
 *   @param[in]      q0              ��ʼ�ӻ���ϵ������ϵ��ת����Ԫ��:4ά����
 *   @param[in]      wx              ������Ե���ϵ�Ľ��ٶ��ڻ���ϵX���ͶӰ
 *   @param[in]      wy              ������Ե���ϵ�Ľ��ٶ��ڻ���ϵY���ͶӰ
 *   @param[in]      wz              ������Ե���ϵ�Ľ��ٶ��ڻ���ϵZ���ͶӰ
 *   @retval         0               ����
 *   @retval         1               ����
 */
int angularvelocity_to_d_quaternion(
	Vector4d *dq,
	const Vector4d &q0, // ����'&'�ᱨ�������� __declspec(align('16')) ���βν���������
	const double wx,
	const double wy,
	const double wz)
{

	Matrix4d W;
	W << 0, -wx, -wy, -wz,
		wx, 0, wz, -wy,
		wy, -wz, 0, wx,
		wz, wy, -wx, 0;

	*dq = 0.5 * (W * q0);

	return 0;
}

// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @name           ״̬�������塣
 *   @{
 */
/*****
//�ɻ�״̬
Matrix4d state=[X,Y,Z,0;//λ��
			   Vx,Vy,Vz,0;//�ٶ�
			   q0,q1,q2,q3;//��̬(�ɻ���ϵ������ϵ����Ԫ��)
			   0,0,0,0]
//���Ƹ���
Vector3d handle=[w_roll,//��ת���ٶ�(����/��)
				 w_pitch,//�������ٶ�(����/��)
				 w_yaw,//ƫ�����ٶ�(����/��)
				 a_body]//����

	  *****/
/** @}  */

// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @brief          ��״ֵ̬��״̬��΢��
 *   @details        ��״ֵ̬��״̬��΢��
 *   @param[out]     out_d_state           �ɻ�״̬
 *   @param[in]      in_state              �ɻ�״̬
 *   @param[in]      accelerator           ����
 *   @param[in]      angular_velocity      ���ٶ�
 *   @retval         0               ����
 *   @retval         1               ����
 */
int __f(
	Matrix4d *out_d_state,
	const Matrix4d &in_state,
	const double accelerator,
	const Vector3d angular_velocity)
{

	Vector4d X0 = in_state.row(0),
			 V0 = in_state.row(1),
			 q0 = in_state.row(2);
	Vector4d dX, dV, dq;
	// ��λ�õ�΢��
	dX = V0;

	// ���ٶȵ�΢��
	Matrix3d Rnb, Rbn;

	quaternion_to_rotation(&Rbn, q0);
	Rnb = Rbn.transpose();
	double aL,		// �ɻ�����
		ax, ay, az; // ��������

	Vector3d v_body, // ����ϵ�ٶ�
		v_n;		 // ����ϵ�ٶ�
	v_n << V0(0), V0(1), V0(2);
	v_body = Rnb * v_n;
	aL = -(v_body(0) < 0 ? -1 : 1) * 5e-5 * v_body(0) * v_body(0); // ����-Լ220KM/Hʱ���
	if (X0(2) > 0)
		aL *= exp((X0(2)) / 5000);
	ax = -(v_body(0) < 0 ? -1 : 1) * 1e-9 * fabs(pow(v_body(0), 4)); // ����
	ay = -(v_body(1) < 0 ? -1 : 1) * 1e-8 * fabs(pow(v_body(1), 4)); // ����
	az = -(v_body(2) < 0 ? -1 : 1) * 1e-6 * fabs(pow(v_body(2), 4)); // ����
	// ����������ٶȷ����෴

	Vector3d Acceleration, // ����ϵ���ٶ�
		acceleration;	   // ����ϵ���ٶ�
	// cout << "vn" << v_n << endl << endl;
	// cout << "R" << Rnb << endl;
	// cout << "vb"<<v_body << endl << endl;
	if (X0(2) > 33000)
		acceleration << 0 + ax, ay, aL + az;
	else
		acceleration << accelerator + ax, ay, aL + az;

	// cout <<"a"<< acceleration << endl<<endl;
	Acceleration = Rbn * acceleration;
	Acceleration(2) = Acceleration(2) + simple_gravity; // ������������
	dV << Acceleration(0), Acceleration(1), Acceleration(2), 0;
	// cout << dV << endl;
	// cin.get();
	for (int i = 0; i < 4; i++)
	{
		if (fabs(V0(i)) > 340 && fabs(dV(i)) > fabs(V0(i)) && dV(i) * V0(i) < 0)
			dV(i) = -V0(i);
	}
	// cout <<"dV" << Acceleration(0)<<"  "<< Acceleration(1) << "  " << Acceleration(2) << endl<<endl;

	// ����Ԫ����΢��
	angularvelocity_to_d_quaternion(&dq, q0,
									angular_velocity(0), angular_velocity(1), angular_velocity(2));

	(*out_d_state).row(0) = dX;
	(*out_d_state).row(1) = dV;
	(*out_d_state).row(2) = dq;
	(*out_d_state).row(3) << 0, 0, 0, 0;

	return 0;
}

// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @brief          �Ľ����������
 *   @details        �Ľ����������
 *   @param[out]     out_state             �ɻ�״̬
 *   @param[in]      in_state              �ɻ�״̬
 *   @param[in]      in_timeslice          ʱ����
 *   @param[in]      accelerator           ����
 *   @param[in]      angular_velocity      ���ٶ�
 *   @retval         0               ����
 *   @retval         1               ����
 */
int runge4(
	Matrix4d *out_state,
	const Matrix4d &in_state,
	const double in_timeslice,
	const double accelerator,
	const Vector3d angular_velocity)
{
	double dt = in_timeslice;
	Matrix4d k1, k2, k3, k4; // for Runge-Kutta
	Matrix4d xn;
	// cout << in_state(1, 0) << "|" << in_state(1, 1) << "|" << in_state(1, 2) << "=====" << endl;
	//  K1 = f(tn,xn)
	xn = in_state;
	__f(&k1, xn, accelerator, angular_velocity);

	// K2 = f(t[n]+h/2,xn+h/2*K1)
	xn = in_state + 0.5 * dt * k1;
	__f(&k2, xn, accelerator, angular_velocity);

	// K3 = f(t[n]+h/2,xn+h/2*K2)
	xn = in_state + 0.5 * dt * k2;
	__f(&k3, xn, accelerator, angular_velocity);

	// K4 = f(t[n]+h/2,xn+h*K3)
	xn = in_state + dt * k3;
	__f(&k4, xn, accelerator, angular_velocity);

	// x[n+1]=x[n]+h/6*(K1+2*K2+2*K3+K4)
	*out_state = in_state + dt * (k1 + 2 * k2 + 2 * k3 + k4) / 6.0;
	// cout << in_state(1, 0) << "|" << in_state(1, 1) << "|" << in_state(1, 2) << endl;
	// ��Ԫ����һ��
	Vector4d qa, qb;
	qa = (*out_state).row(2);
	quaterntion_normalized(&qb, qa);
	(*out_state).row(2) = qb;

	return 0;
}

//
// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @brief          ����ɻ�״̬
 *   @details        ����ɻ�״̬
 *   @param[out]     out_state             �ɻ�״̬
 *   @param[in]      in_state              �ɻ�״̬
 *   @param[in]      in_timeslice          ʱ����
 *   @param[in]      in_handle             ���������������ٶȣ���ת���ٶ�,���ţ�
 *   @retval         0               ����
 *   @retval         1               ����
 */
int Flight(
	Matrix4d *out_state,
	const Matrix4d &in_state,
	const double in_timeslice,
	const Vector4d &in_handle)
{
	Vector3d angular_velocity;

	double wx, wy, wz, maxw, maxw2;
	maxw = M_PI_2;	   // 180
	maxw2 = M_PI / 12; // 30
	wx = (fabs(in_handle(0)) < maxw) ? in_handle(0) : (maxw * fabs(in_handle(0)) / in_handle(0));
	wy = (fabs(in_handle(1)) < maxw) ? in_handle(1) : (maxw * fabs(in_handle(1)) / in_handle(1));

	wz = (fabs(in_handle(2)) < maxw2) ? in_handle(2) : (maxw2 * fabs(in_handle(2)) / in_handle(2));

	angular_velocity << wx, wy, wz; // Wnbb:x-��תy-����z-ƫ��

	// angular_velocity << in_handle(1), in_handle(0), 0;//Wnbb:x-��תy-����z-ƫ��
	// cout << angular_velocity << endl << endl;

	runge4(out_state, in_state, in_timeslice, in_handle(3), angular_velocity);

	return 0;
}

// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @brief          ��ת��PID
 *   @details        ��ת��PID
 *   @param[out]     dRoll_out             ���ֵ
 *   @param[in]      error           ��ǰ���
 *   @param[in]      inte_point      �ۻ����
 *   @param[in]      dif_error_      ���΢��
 *   @retval         0               ����
 *   @retval         1               ����
 */
int PID_Roll(
	double *dRoll_out,
	const double error,
	const double inte_error,
	const double dif_error_)
{
	double Kp = 1.,
		   Ki = 0.5,
		   Kd = 10.;
	*dRoll_out = Kp * error + Ki * inte_error + Kd * dif_error_;

	return 0;
}

// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @brief          ������PID
 *   @details        ������PID
 *   @param[out]     dPitch_out             ���ֵ
 *   @param[in]      error           ��ǰ���
 *   @param[in]      inte_point      �ۻ����
 *   @param[in]      dif_error_      ���΢��
 *   @retval         0               ����
 *   @retval         1               ����
 */
int PID_Pitch(
	double *dPitch_out,
	const double error,
	const double inte_error,
	const double dif_error_)
{
	double Kp = 1,
		   Ki = 0.0,
		   Kd = 2;
	*dPitch_out = Kp * error + Ki * inte_error + Kd * dif_error_;

	return 0;
}

// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @brief          ������PID
 *   @details        ������PID
 *   @param[out]     dYaw_out             ���ֵ
 *   @param[in]      error           ��ǰ���
 *   @param[in]      inte_point      �ۻ����
 *   @param[in]      dif_error_      ���΢��
 *   @retval         0               ����
 *   @retval         1               ����
 */
int PID_Yaw(
	double *dYaw_out,
	const double error,
	const double inte_error,
	const double dif_error_)
{
	double Kp = 1,
		   Ki = 0.0,
		   Kd = 20;
	*dYaw_out = Kp * error + Ki * inte_error + Kd * dif_error_;

	return 0;
}

//
// --------------------------------------------------------------------------------------------------------------------------------
/**
 *   @brief          �����
 *   @details        PID���Ʒɻ������
 *   @param[out]     out_handle            ���������������ٶȣ���ת���ٶ�,���ţ�
 *   @param[out&in]  errA_last             ��һʱ�̷�λ�����
 *   @param[out&in]  errP_last             ��һʱ�̸��������
 *   @param[out&in]  errR_last             ��һʱ�̹�ת�����
 *   @param[out&in]  errA_sum              �ۻ���λ�����
 *   @param[out&in]  errP_sum              �ۻ����������
 *   @param[in]      in_state              �ɻ�����״̬
 *   @param[in]      accelerator           ����
 *   @param[in]      in_timeslice          ʱ����
 *   @param[in]      target_point          Ŀ���
 *   @retval         0               ����
 *   @retval         1               ����
 */
int Flight_find_point(
	Vector4d *out_handle,
	double *errA_last,
	double *errP_last,
	double *errR_last,
	double *errA_sum,
	double *errP_sum,
	const Matrix4d &in_state,
	const double accelerator,
	const double in_timeslice,
	const Vector3d target_point)
{
	Vector3d flight_point;
	flight_point << in_state(0, 0), in_state(0, 1), in_state(0, 2);
	Matrix3d Rnb, Rbn;
	quaternion_to_rotation(&Rbn, in_state.row(2));
	Rnb = Rbn.transpose();

	// ����Ŀ�����Էɻ��ľ���
	double distance = (target_point - flight_point).norm();
	// cout << distance << endl;
	// cout << flight_point << endl << endl;
	// cout << target_point << endl << endl;

	// if (distance > 9900 || _isnan(distance)) {

	//	cin.get();
	//	cin.get();
	//}

	double roll = 0, pitch = 0, yaw = 90, errRoll = 0;
	quaternion_bn_to_euler(&roll, &pitch, &yaw, in_state.row(2));

	if (distance > 30)
	{
		// �ֱ����Ŀ�����Էɻ��ķ�λ�Ǻ͸����ǣ�
		Vector3d vector_flight_to_target;
		vector_flight_to_target = Rnb * (target_point - flight_point);
		// Ŀ�귽λ��
		double Azimuth = atan2(vector_flight_to_target(1), vector_flight_to_target(0));
		// Ŀ�긩����
		double Pitch = atan2(
			-vector_flight_to_target(2), sqrt(
											 pow(vector_flight_to_target(0), 2) + pow(vector_flight_to_target(1), 2)));

		// �����ٶ�ʸ����Էɻ��ĵķ�λ�Ǻ͸����ǣ�
		Vector3d vector_velocity;
		vector_velocity << in_state(1, 0), in_state(1, 1), in_state(1, 2);
		vector_velocity = Rnb * vector_velocity;
		// �ٶȷ�λ��
		double Azimuth_V = atan2(vector_velocity(1), vector_velocity(0));
		// �ٶȸ�����
		double Pitch_V = atan2(
			-vector_velocity(2), sqrt(
									 pow(vector_velocity(0), 2) + pow(vector_velocity(1), 2)));

		// cout << Rnb << endl << endl;

		// cout << flight_point << endl << endl;
		// cout << vector_flight_to_target << endl << endl;
		// cout << Azimuth << "  " << Pitch << " |||  " << Azimuth_V << "  " << Pitch_V << endl;

		// cin.get();

		// ���������Ƕ����
		double errA = Azimuth - Azimuth_V;
		double errP = Pitch - Pitch_V;

		// ��֤�ɻ���̬�ȶ�
		errRoll = ((errA >= 0) ? 1 : -1) * 0.4 * (roll * M_PI / 180);

		double d_roll = 0, d_pitch = 0, d_yaw = 0;

		if (fabs(errA) > M_PI / 18)
		{
			// errA += errRoll;
			*errA_sum += errA;
			*errP_sum += errP;
			if (fabs(roll) <= 90)
			{
				PID_Roll(&d_roll, errA + errRoll, *errA_sum, errA - (*errA_last) + errRoll - (*errR_last));
			}
			else
			{
				PID_Roll(&d_roll, errRoll, 0, 0);
			}
			PID_Pitch(&d_pitch, errP, *errP_sum, errP - (*errP_last));
			PID_Yaw(&d_yaw, errA, *errA_sum, errA - (*errA_last));
		}
		else
		{
			*errA_sum += errA;
			*errP_sum += errP;
			PID_Roll(&d_roll, errRoll, 0, errRoll - (*errR_last));
			PID_Pitch(&d_pitch, errP, *errP_sum, errP - (*errP_last));
			PID_Yaw(&d_yaw, errA, *errA_sum, errA - (*errA_last));

			if (roll >= 170)
			{
				d_roll = -2;
			}
			if (roll <= -170)
			{
				d_roll = 2;
			}
		}

		*errA_last = errA;
		*errP_last = errP;
		(*out_handle)(0) = d_roll;
		(*out_handle)(1) = d_pitch;
		(*out_handle)(2) = d_yaw;
		(*out_handle)(3) = accelerator;
	}
	else
	{
		(*out_handle)(0) = 0;
		(*out_handle)(1) = 0;
		(*out_handle)(2) = 0;
		(*out_handle)(3) = accelerator;

		*errA_last = 0;
		*errP_last = 0;
	}

	*errR_last = errRoll;

	return 0;
}

/**
 * ��������������������γ�ȵľ���
 *
 * @param lon1 ��һ��ľ���
 * @param lat1 ��һ���γ��
 * @param lon2 �ڶ���ľ���
 * @param lat2 �ڶ����γ��
 * @return ���صľ��룬��λm
 * @description: ����googleMap�е��㷨�õ�����γ��֮��ľ���, ���㾫����ȸ��ͼ�ľ��뾫�Ȳ��
 */
double GetDistance(double lon1, double lat1, double lon2, double lat2)
{
	double radLat1 = rad(lat1);
	double radLat2 = rad(lat2);
	double a = radLat1 - radLat2;
	double b = rad(lon1) - rad(lon2);
	double s = 2 * asin(sqrt(pow(sin(a / 2), 2) + cos(radLat1) * cos(radLat2) * pow(sin(b / 2), 2)));
	s = s * 6371000;
	s = round(s * 10000) / 10000;
	return s;
}

Eigen::Vector2d GetIntersection2(Eigen::Vector2d aP1, Eigen::Vector2d aP2, Eigen::Vector2d bP1, Eigen::Vector2d bP2)
{
	Eigen::Hyperplane<double, 2> ac = Eigen::Hyperplane<double, 2>::Through(aP1, aP2);
	Eigen::Hyperplane<double, 2> bd = Eigen::Hyperplane<double, 2>::Through(bP1, bP2);
	return ac.intersection(bd);
}

bool intersection(Eigen::Vector2d aP1, Eigen::Vector2d aP2, Eigen::Vector2d bP1, Eigen::Vector2d bP2)
{
	// �����ų�ʵ��
	if ((aP1.x() > aP2.x() ? aP1.x() : aP2.x()) < (bP1.x() < bP2.x() ? bP1.x() : bP2.x()) ||
		(aP1.y() > aP2.y() ? aP1.y() : aP2.y()) < (bP1.y() < bP2.y() ? bP1.y() : bP2.y()) ||
		(bP1.x() > bP2.x() ? bP1.x() : bP2.x()) < (aP1.x() < aP2.x() ? aP1.x() : aP2.x()) ||
		(bP1.y() > bP2.y() ? bP1.y() : bP2.y()) < (aP1.y() < aP2.y() ? aP1.y() : aP2.y()))
	{
		return false;
	}
	// ����ʵ��
	if ((((aP1.x() - bP1.x()) * (bP2.y() - bP1.y()) - (aP1.y() - bP1.y()) * (bP2.x() - bP1.x())) *
		 ((aP2.x() - bP1.x()) * (bP2.y() - bP1.y()) - (aP2.y() - bP1.y()) * (bP2.x() - bP1.x()))) > 0 ||
		(((bP1.x() - aP1.x()) * (aP2.y() - aP1.y()) - (bP1.y() - aP1.y()) * (aP2.x() - aP1.x())) *
		 ((bP2.x() - aP1.x()) * (aP2.y() - aP1.y()) - (bP2.y() - aP1.y()) * (aP2.x() - aP1.x()))) > 0)
	{
		return false;
	}
	return true;
}

bool judgeWhetherLineSegmentsIntersect(Eigen::Vector2d aP1, Eigen::Vector2d aP2, Eigen::Vector2d bP1, Eigen::Vector2d bP2)
{
	double x1, y1, x2, y2, x3, y3, x4, y4;
	double a, b, c, d; // ��ʾ�������
	x1 = aP1.x();
	y1 = aP1.y();
	x2 = aP2.x();
	y2 = aP2.y();
	x3 = bP1.x();
	y3 = bP1.y();
	x4 = bP2.x();
	y4 = bP2.y();
	a = (x2 - x1) * (y3 - y1) - (y2 - y1) * (x3 - x1); // ����AB * AC�Ĳ��
	b = (x2 - x1) * (y4 - y1) - (y2 - y1) * (x4 - x1); // AB * AD
	c = (x4 - x3) * (y1 - y3) - (y4 - y3) * (x1 - x3); // CD * CA
	d = (x4 - x3) * (y2 - y3) - (y4 - y3) * (x2 - x3); // CD * CB
	if (max(x1, x2) < min(x3, x4) || max(x3, x4) < min(x1, x2) || max(y1, y2) < min(y3, y4) || max(y3, y4) < min(y1, y2))
		return false;
	else if (a * b <= 0 && c * d <= 0)
		return true;
	else
		return false;
}

double Covert180To360(const double &angle)
{
	double res = angle;
	if (angle < 0)
	{
		res = 360 - fabs(angle);
		res = res == 360 ? 0 : res;
	}

	return res;
}

bool isInTheValue(double a1, double a2, double value)
{

	return true;
}

std::pair<double, double> TargetPoint(double yaw, std::pair<double, double> radarBeginPoint, std::pair<double, double> radarEndPoint, int length)
{
	enum
	{
		top,
		bottom,
		right,
		left,
		one,
		two,
		three,
		four
	};
	int p2fx;
	yaw = yaw == -180 ? 180 : yaw;

	double x1, x2, y1, y2;
	double w, h;
	x1 = radarBeginPoint.first;
	x2 = radarEndPoint.first;
	y1 = radarBeginPoint.second;
	y2 = radarEndPoint.second;

	double distance = sqrt(pow(fabs(x1 - x2), 2) + pow(fabs(y1 - y2), 2));
	double ratio = length / distance;
	//    std::cout << "targetPoint:" << distance << "|" << ratio << std::endl;

	if (x1 == x2)
	{
		if (y2 < y1)
		{
			p2fx = top;
			h = y2 - ((y1 - y2) * ratio);
			//            h = y1 - y2;
			w = x1;
		}
		else
		{
			p2fx = bottom;
			h = y2 + ((y2 - y1) * ratio);
			//            h = y2 - y1;
			w = x1;
		}
	}
	else if (y1 == y2)
	{
		if (x2 > x1)
		{
			p2fx = right;
			h = y1;
			//            w = x2 - x1;
			w = x2 + ((x2 - x1) * ratio);
		}
		else
		{
			p2fx = left;
			h = y1;
			//            w = x1 - x2;
			w = x2 - ((x1 - x2) * ratio);
		}
	}
	else
	{
		if (yaw > 0 && yaw < 90)
		{
			p2fx = one;
			h = y2 - ((y1 - y2) * ratio);
			w = x2 + ((x2 - x1) * ratio);
			//            h = y1 - y2;
			//            w = x2 - x1;
		}
		else if (yaw > 90 && yaw < 180)
		{
			p2fx = four;
			h = y2 + ((y2 - y1) * ratio);
			w = x2 + ((x2 - x1) * ratio);
			//            h = y2 - y1;
			//            w = x2 - x1;
		}
		else if (yaw < -90 && yaw > -180)
		{
			p2fx = three;
			h = y2 + ((y2 - y1) * ratio);
			w = x2 - ((x1 - x2) * ratio);
			//            h = y2 - y1;
			//            w = x1 - x2;
		}
		else if (yaw < 0 && yaw > -90)
		{
			p2fx = two;
			h = y2 - ((y1 - y2) * ratio);
			w = x2 - ((x1 - x2) * ratio);
			//            h = y1 - y2;
			//            w = x1 - x2;
		}
	}

	std::pair<double, double> res;
	res.first = w;
	res.second = h;
	return res;
}

std::pair<double, double> PerpendicularFoot(const std::pair<double, double> &p, const std::pair<double, double> &p1, const std::pair<double, double> &p2)
{
	std::pair<double, double> res;
	auto dotmultiply = (p.first - p1.first) * (p2.first - p1.first) + (p.second - p1.second) * (p2.second - p1.second);
	auto relation = dotmultiply / ((p2.first - p1.first) * (p2.first - p1.first) + (p2.second - p1.second) * (p2.second - p1.second));
	res.first = p1.first + relation * (p2.first - p1.first);
	res.second = p1.second + relation * (p2.second - p1.second);
	return res;
}

std::pair<double, double> Vector2dToPair(const Eigen::Vector2d &v1)
{
	std::pair<double, double> p1;
	p1.first = v1.x();
	p1.second = v1.y();
	return p1;
}

Eigen::Vector2d PairToVector2d(std::pair<double, double> &p1)
{
	Eigen::Vector2d v1(p1.first, p1.second);
	return v1;
}

std::pair<double, double> LongLatOffset(double lon, double lat, double a, double dst)
{
	a = rad(a);
	double arc = 6371.393 * 1000;
	lat += dst * cos(a) / (arc * 2 * M_PI / 360);
	lon += dst * sin(a) / (arc * cos(lat * M_PI / 180) * 2 * M_PI / 360);
	return std::pair<double, double>(lon, lat);
}

int GetQuadrant(double angle)
{
	int newAngle = Covert180To360(angle);
	if (newAngle >= 0 && newAngle < 90)
		return 1;
	else if (newAngle >= 91 && newAngle <= 180)
		return 4;
	else if (newAngle >= 181 && newAngle <= 270)
		return 3;
	else if (newAngle >= 271 && newAngle <= 360)
		return 2;
	else
		return -1;
}

double CrossProduct(double ax, double ay, double bx, double by)
{
	// > 0, b��a����ࣨ��ʱ�뷽��
	// < 0, b��a���Ҳࣨ˳ʱ�뷽��
	return (ax * by) - (bx * ay);
}

bool isUp(double ay, double by, double angle)
{
	int q = GetQuadrant(angle);
	if (q == 1 || q == 2)
		return ay - by > 0 ? true : false;
	else
		return ay - by < 0 ? true : false;
}
