#include "Control.h"
#include "../CombatSimulation/UnitDefine.h"
#include <algorithm>
#include <vector>
#include <iostream>
#include <unordered_map>

#define roll_max 87
#define base_v 340
static std::unordered_map<int, int> neuMapIndex = {{10010, 0}, {10011, 1}, {20010, 2}, {20011, 3}};

// ofstream forma;

void standard_angle(double &Angle)
{
	if (Angle > 360)
	{
		Angle -= 360;
	}
	if (Angle < 0)
	{
		Angle += 360;
	}
}
double PID_delta(vector<double> err)
{
	double Kp = 200,
		   Ki = 0,
		   Kd = 0;
	double delta_u;
	delta_u = Kp * (err[2] - err[1]) + Ki * err[2] + Kd * (err[2] - 2 * err[1] + err[0]);
	return delta_u;
}

int PID_Height(
	double *dVelocity_out,
	const double error,
	const double inte_error,
	const double dif_error_)
{
	double Kp = 0.04,
		   Ki = 0.001,
		   Kd = 0;
	*dVelocity_out = Kp * error + Ki * inte_error + Kd * dif_error_;

	return 0;
}

int PID_Velocity(
	double *dVelocity_out,
	const double error,
	const double inte_error,
	const double dif_error_)
{
	double Kp = 3,
		   Ki = 2.0,
		   Kd = 0;
	*dVelocity_out = Kp * error + Ki * inte_error + Kd * dif_error_;

	return 0;
}

bool Maximum_turning_maneuver_8(
	ARP_Data &err,
	const double accelerator,
	PlaneState_S &planes)
{
	planes._roll_ctrl = 0.2;
	planes._yaw_ctrl = 0.2;
	planes._pitch_ctrl = 0.2;
	err.aircraft_V_expect = err.ContUAV[err.ContUAV.size() - 1].Velocity_expect;
	// ���������
	Vector2d expect, heading;
	double yaw;
	double d_v;
	double e_v = err.aircraft_V_expect - planes.TAS;
	double e_al = err.ContUAV[err.ContUAV.size() - 1].Height_expect - planes._altitude;
	// ����Ǳ�׼��
	yaw = planes._yaw;
	standard_angle(yaw);
	standard_angle(err.ContUAV[err.ContUAV.size() - 1].Yaw_expect);
	// ���ƽ׶�����
	expect << (100 * sin(err.ContUAV[err.ContUAV.size() - 1].Yaw_expect * 3.1415926 / 180)), (100 * cos(err.ContUAV[err.ContUAV.size() - 1].Yaw_expect * 3.1415926 / 180));
	heading << (100 * sin(yaw * 3.1415926 / 180)), (100 * cos(yaw * 3.1415926 / 180));

	if (err.ContUAV[err.ContUAV.size() - 1].Yaw_expect != err.last_Yaw_expect)
	{
		err.Roll_arrive_flag = false;
		err.Pitch_arrive_flag = false;
		err.Yaw_arrive_flag = false;
		err.cc = 0;
	}
	if (fabs(yaw - err.ContUAV[err.ContUAV.size() - 1].Yaw_expect) < 10)
	{
		err.Roll_arrive_flag = true;
		err.Pitch_arrive_flag = true;
		err.Yaw_arrive_flag = true;
	}
	err.last_Yaw_expect = err.ContUAV[err.ContUAV.size() - 1].Yaw_expect;
	if ((expect(0) * heading(1) - expect(1) * heading(0)) > 0)
	{
		if (planes._roll > (roll_max - 2) && err.aircraft_R_expect != 0)
		{
			err.Roll_arrive_flag = true;
		}
	}
	else
	{
		if (planes._roll < -(roll_max - 2) && err.aircraft_R_expect != 0)
		{
			err.Roll_arrive_flag = true;
		}
	}
	if (fabs(yaw - err.ContUAV[err.ContUAV.size() - 1].Yaw_expect) < 10)
	{
		err.Yaw_arrive_flag = true;
	}
	if (!err.Roll_arrive_flag)
	{
		err.aircraft_P_expect = 0;
		if (err.cc == 0)
		{
			if ((expect(0) * heading(1) - expect(1) * heading(0)) > 0)
			{
				err.aircraft_R_expect = roll_max;
			}
			else
			{
				err.aircraft_R_expect = -roll_max;
			}
			err.cc++;
		}
	}
	else if (err.Roll_arrive_flag && !err.Yaw_arrive_flag)
	{
		// err.aircraft_R_expect = err.aircraft_R_expect;
		err.aircraft_P_expect = 80;
		// err.aircraft_A_expect = yaw;
	}
	if (err.Roll_arrive_flag && err.Yaw_arrive_flag)
	{
		err.aircraft_R_expect = 0;
		err.aircraft_P_expect = e_al * 0.01;
		if (planes._roll < 5)
		{
			err.aircraft_A_expect = err.ContUAV[err.ContUAV.size() - 1].Yaw_expect;
			if (err.aircraft_A_expect > 180)
				planes._yaw = err.aircraft_A_expect - 360;
			else
				planes._yaw = err.aircraft_A_expect;
		}
	}

	// 速度PID
	PID_Velocity(&d_v, e_v, err.aircraft_errV, err.aircraft_V_expect);
	err.aircraft_errV = e_v;
	err.aircraft_errVsum += e_v;
	// 补丁
	if (std::isnan(d_v))
	{
		planes._throttle = accelerator;
	}
	else
	{
		planes._throttle = accelerator + d_v;
	}

	if (planes._throttle < 0)
		planes._throttle = 0;
	if (planes._throttle > 100)
		planes._throttle = 100;
	if (err.Roll_arrive_flag && err.Yaw_arrive_flag && fabs(planes._roll) < 5)
	{
		return true;
	}
	planes._roll = err.aircraft_R_expect;
	planes._pitch = err.aircraft_P_expect;
	if (!err.Roll_arrive_flag || !err.Yaw_arrive_flag || planes._roll > 5)
	{
		// err.cc = 0;
		return false;
	}
}

void controlRun(PlaneState_S *planes, int memberID[], Control &controlCommand, int planes_count)
{
	int Command_count;
	// int planes_count = sizeof(memberID) / sizeof(memberID[0]);
	double pitch_cmds[4];

	for (int i = 0; i < planes_count; i++)
	{
		int idxUav = neuMapIndex[memberID[i]];

		if (controlCommand.Command_c[idxUav] == 0)
		{
			controlCommand.aircraftARP[idxUav].ContUAV.push_back({90, 8000, 400});
			controlCommand.Command_c[idxUav]++;
		}

		Vector2d expect, heading;
		double yaw = planes[idxUav]._yaw;
		standard_angle(yaw);
		expect << (100 * sin(controlCommand.controlCmd[idxUav].Yaw_expect * 3.1415926 / 180)), (100 * cos(controlCommand.controlCmd[idxUav].Yaw_expect * 3.1415926 / 180));
		heading << (100 * sin(yaw * 3.1415926 / 180)), (100 * cos(yaw * 3.1415926 / 180));

		// cout << idxUav << ":" << planes[idxUav]._throttle <<"         " << planes[idxUav].TAS << endl;

		// controlCommand.controlCmd[idxUav].Height_expect = 8000;
		if (controlCommand.controlCmd[idxUav].Yaw_expect != 0 || controlCommand.controlCmd[idxUav].Velocity_expect != 0)
		{
			if ((!controlCommand.maneuver[idxUav]) || (controlCommand.aircraftARP[idxUav].last_Yaw_expect != controlCommand.controlCmd[idxUav].Yaw_expect))
			{
				controlCommand.aircraftARP[idxUav].ContUAV.push_back(controlCommand.controlCmd[idxUav]);
				controlCommand.Command_c[idxUav]++;
			}
			Command_count = controlCommand.aircraftARP[idxUav].ContUAV.size() - 1;

			if ((controlCommand.aircraftARP[idxUav].ContUAV[Command_count].Yaw_expect != controlCommand.aircraftARP[idxUav].ContUAV[Command_count - 1].Yaw_expect) &&
				(fabs(controlCommand.aircraftARP[idxUav].ContUAV[Command_count].Yaw_expect - controlCommand.aircraftARP[idxUav].ContUAV[Command_count - 1].Yaw_expect)) > controlCommand.yaw_err_max)
			{
				controlCommand.maneuver[idxUav] = true;
			}

			if (controlCommand.maneuver[idxUav])
			{
				controlCommand.maneuver[idxUav] = !Maximum_turning_maneuver_8(controlCommand.aircraftARP[idxUav], 60, planes[idxUav]);
			}
			if (!controlCommand.maneuver[idxUav])
			{
				Maximum_turning_maneuver_8(controlCommand.aircraftARP[idxUav], 60, planes[idxUav]);
				if ((expect(0) * heading(1) - expect(1) * heading(0)) > 0)
				{
					planes[idxUav]._yaw = controlCommand.controlCmd[idxUav].Yaw_expect;
				}
				else
				{
					if (controlCommand.controlCmd[idxUav].Yaw_expect > 180)
						planes[idxUav]._yaw = controlCommand.controlCmd[idxUav].Yaw_expect - 360;
					else
						planes[idxUav]._yaw = controlCommand.controlCmd[idxUav].Yaw_expect;
				}
				planes[idxUav]._roll = 0;
				planes[idxUav]._pitch = 0.01 * (controlCommand.controlCmd[idxUav].Height_expect - planes[idxUav]._altitude);
				PID_Height(&pitch_cmds[idxUav], controlCommand.controlCmd[idxUav].Height_expect - planes[idxUav]._altitude, controlCommand.aircraftARP[idxUav].aircraft_errHei, controlCommand.aircraftARP[idxUav].aircraft_errHeisum);
				if (pitch_cmds[idxUav] > 10)
				{
					planes[idxUav]._pitch = 10;
				}
				else
				{
					planes[idxUav]._pitch = pitch_cmds[idxUav];
				}
				controlCommand.aircraftARP[idxUav].aircraft_errHei = controlCommand.controlCmd[idxUav].Height_expect - planes[idxUav]._altitude;
				controlCommand.aircraftARP[idxUav].aircraft_errHeisum += controlCommand.aircraftARP[idxUav].aircraft_errHei;
			}
		}
	}
}

void setFormation(int Mode, Vector3d coordinate_LLA, Vector3d Formation[], double heading, Control &controlCommand, int team)
{
	double xn, yn, zn;
	earth_to_navigation(&xn, &yn, &zn, coordinate_LLA(0), coordinate_LLA(1), coordinate_LLA(2),
						118.033042, 24.077106, 10000);
	Vector3d coordinate_XYZ;
	coordinate_XYZ << xn, yn, zn;
	if (Mode == 2)
	{
		if (team == 0)
		{
			controlCommand.virtualForInfo = coordinate_XYZ; // ��������ϵ
			controlCommand.FormationInfo[0] = Formation[0]; // ������������ϵ
			controlCommand.FormationInfo[1] = Formation[1];
			controlCommand.virtualVelocity = 410;
			controlCommand.virtualHeading = heading;
		}
		else if (team == 2)
		{
			controlCommand.virtualForInfo = coordinate_XYZ; // ��������ϵ
			controlCommand.FormationInfo[2] = Formation[0]; // ������������ϵ
			controlCommand.FormationInfo[3] = Formation[1];
			controlCommand.virtualVelocity = 410;
			controlCommand.virtualHeading = heading;
		}
	}
}
