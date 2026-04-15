#include "interface.h"
#include <fstream>

// #define TACVIEW_SERVER
// #define WGUA_ENABLED
// bool enableTacview = true; // 新增
#define GETLOCKTARGETYAW_NOTFIND 999
typedef struct
{
	double Azimuth;
	bool isLeft;
} RadarLocation;

int planeCount;
double missStepTime;
Battlefield_C *battlefield;
TacViewOutput *tacview_show;
TacViewFile_T *acmiFile;
PlaneState_S planeStates[Max_Plane_Count];
map<int, RadarLocation> radarDataMap;
int tempRaderCapturePlanesID[Max_Plane_Count];

void execRadarScan_1(const int index);
void setRadarHGSynergyMode(PlaneState_S *selfPlane);
void setRadarHGSynergyMode1(PlaneState_S *selfPlane);
void setRadarHGSingleMode(PlaneState_S *selfPlane);
void setRadarNormalMode(PlaneState_S *selfPlane);
void setRadarESMSynergyMode(PlaneState_S *selfPlane);
void execHGSynergyRadarScan(const int index);

double getRadarUpdateRadarInfo(int in_planeID)
{
	// #define LeftMax		RADAR_ALL_HBEAMWIDTH / 2
	// #define RightMax	360 - RADAR_ALL_HBEAMWIDTH / 2
	int AzimuthWidth = 1.0;
	int boundary = int(RADAR_ALL_HBEAMWIDTH) % int(RADAR_HBEAMWIDTH);
	if (boundary == 0)
		boundary = RADAR_ALL_HBEAMWIDTH / 2 - RADAR_HBEAMWIDTH / 2;
	else
		boundary = RADAR_ALL_HBEAMWIDTH - boundary / 2 - RADAR_HBEAMWIDTH / 2;

	if (radarDataMap[in_planeID].isLeft)
	{
		radarDataMap[in_planeID].Azimuth += AzimuthWidth;
		if (radarDataMap[in_planeID].Azimuth == 360.0)
			radarDataMap[in_planeID].Azimuth = 0.0;
		if (radarDataMap[in_planeID].Azimuth == boundary + 1)
		// if ( radarDataMap[in_planeID].Azimuth == LeftMax )
		{
			radarDataMap[in_planeID].isLeft = false;
			radarDataMap[in_planeID].Azimuth -= AzimuthWidth;
		}
	}
	else
	{
		radarDataMap[in_planeID].Azimuth -= AzimuthWidth;
		if (radarDataMap[in_planeID].Azimuth == 0.0)
			radarDataMap[in_planeID].Azimuth = 360.0;
		if (radarDataMap[in_planeID].Azimuth == 360 - boundary - 1)
		// if ( radarDataMap[in_planeID].Azimuth == RightMax )
		{
			radarDataMap[in_planeID].isLeft = true;
			radarDataMap[in_planeID].Azimuth += AzimuthWidth;
		}
	}
	return radarDataMap[in_planeID].Azimuth;
}

inline double angle(double rad)
{
	return rad * (180.0 / M_PI);
}

// �ⲿ�ӿ�
const PlaneState_S *GetPlaneState(const int in_id)
{
	for (int i = 0; i < planeCount; i++)
		if (planeStates[i]._planeID == in_id)
			return &(planeStates[i]);

	return nullptr;
}

// ͨ���ɻ�ID��÷ɻ�״̬����
inline int getPlaneStateIndex(int planeID)
{
	for (int i = 0; i < planeCount; i++)
		if (planeStates[i]._planeID == planeID)
			return i;
	return -1;
}

// ͨ���ɻ�ID����ⲿ�ɻ�״ָ̬��
inline PlaneState_S *getPlaneStateByID(const int in_TarID)
{
	for (int i = 0; i < planeCount; i++)
		if (planeStates[i]._planeID == in_TarID)
			return &(planeStates[i]);
	return nullptr;
}

// ͨ���ɻ�ID����ⲿ�ɻ�״ָ̬��
inline PlaneState_S *getExternalPlaneStateByID(const int in_TarID, PlaneState_S *objs)
{
	int objsIndex = getPlaneStateIndex(objs->_planeID);
	if (objsIndex == -1)
		return nullptr;

	PlaneState_S *beginObj = objs - objsIndex;

	for (int i = 0; i < planeCount; i++)
		if (beginObj[i]._planeID == in_TarID)
			return &(beginObj[i]);
	return nullptr;
}

// ͨ���ɻ�ID��÷ɻ�����ָ��
inline Aircraft_Object_C *getAircraftObjectByID(const int in_TarID)
{
	for (int i = 0; i < planeCount; i++)
		if (battlefield->aircraft_list[i].Sim_id == in_TarID)
			return &(battlefield->aircraft_list[i]);
	return nullptr;
}

// ����״ﲶ��Ŀ���ƫ����
static double getLockTargetYaw(int index, int planeID, RadarMode_E rmode = RadarMode_E::RM_Normal)
{
	if (rmode < RadarMode_E::ESMSynergy && planeStates[index]._raderCaptureCount == 0)
	{
		// cout << 0 << endl;
		// cout << planeStates[index]._raderState << "|" << planeStates[index]._planeID << endl;
		return GETLOCKTARGETYAW_NOTFIND;
	}

	const Aircraft_Object_C *tarPlane = getAircraftObjectByID(planeID);
	if (tarPlane == nullptr || tarPlane->base_live == 0)
		return GETLOCKTARGETYAW_NOTFIND;

	for (int i = 0; rmode != RadarMode_E::ESMSynergy && i < planeStates[index]._raderCaptureCount; i++)
	{
		if (tarPlane->Sim_id == planeStates[index]._raderCapturePlanesID[i] && tarPlane->base_live == 1)
		{
			// cout << 1111 << endl;
			break;
		}

		if (i == planeStates[index]._raderCaptureCount - 1)
		{
			// cout << 2222 << endl;
			return GETLOCKTARGETYAW_NOTFIND;
		}
	}

	double lonf = tarPlane->coordinate_longitude - planeStates[index]._longitude;
	double latf = tarPlane->coordinate_latitude - planeStates[index]._latitude;
	double altf = tarPlane->coordinate_altitude - planeStates[index]._altitude;
	double distance = sqrt(pow(fabs(lonf), 2) + pow(fabs(latf), 2));

	if (lonf == 0 && latf == 0)
		return GETLOCKTARGETYAW_NOTFIND;
	else if (GetDistance(tarPlane->coordinate_longitude, tarPlane->coordinate_latitude,
						 planeStates[index]._longitude, planeStates[index]._latitude) <= planeStates[index]._radar_range)
	{
		double yaw = planeStates[index]._yaw;
		double yaw360 = yaw;
		double objAngle360;
		double objAngle;
		double yaw180to360 = Covert180To360(planeStates[index]._yaw);

		if (yaw180to360 >= 0 && yaw180to360 <= 180)
			objAngle = -90.0 + (-180.0 - angle(atan2(latf, lonf)));
		else
			objAngle = 90.0 - angle(atan2(latf, lonf));

		objAngle360 = objAngle;

		// if ( fabs(planeStates[index]._pitch - angle(atan2(altf, distance * LatitudeToM))) <= RADAR_VBEAMWIDTH / 2 )
		//{
		//	planeStates[index]._raderCapturePlanesID[planeStates[index]._raderCaptureCount] = tarPlane->Sim_id;
		//	planeStates[index]._raderCaptureCount++;
		// }

		if (fabs(planeStates[index]._pitch - angle(atan2(altf, distance * LatitudeToM))) > planeStates[index]._radar_vBeamWidth / 2)
			return GETLOCKTARGETYAW_NOTFIND;

		if (yaw < 0)
			yaw360 = 360 - fabs(yaw);
		if (objAngle < 0)
			objAngle360 = 360 - fabs(objAngle);

		if (yaw360 < 0)
			yaw360 = Covert180To360(yaw360);
		if (objAngle360 < 0)
			objAngle360 = Covert180To360(objAngle360);

		if (objAngle360 < yaw360)
		{
			if (yaw360 - objAngle360 > 180)
				objAngle360 = (360 - yaw360 + objAngle360);
			else
				objAngle360 = 0 - (yaw360 - objAngle360);
			// cout << "3333:" << objAngle360 << endl;
			if (objAngle360 >= -(planeStates[index]._radar_all_hBeamWidth / 2))
				return objAngle360;
		}
		else if (objAngle360 >= yaw360)
		{
			if (objAngle360 - yaw360 > 180)
				objAngle360 = -(360 - objAngle360 + yaw360);
			else
				objAngle360 = objAngle360 - yaw360;

			// cout << "4444:" << objAngle360 << endl;
			if (objAngle360 <= planeStates[index]._radar_all_hBeamWidth / 2)
				return objAngle360;
		}
		return GETLOCKTARGETYAW_NOTFIND;
	}
	// cout << "over" << endl;
	return GETLOCKTARGETYAW_NOTFIND;
}

//
void execRadarScan(const int index)
{
	const Aircraft_Object_C *tarPlane = nullptr;

	// planeStates[index]._raderCaptureCount = 0;

	/*if ( int(battlefield->time * 10) % 20 == 0 )
	{
		for ( int ii = 0 ; ii < Max_Plane_Count ; ii++ )
			planeStates[index]._raderCapturePlanesID[ii] = 0;
		planeStates[index]._raderCaptureCount = 0;
	}*/

	for (int i = 0; i < planeCount; i++)
	{
		if (index == i || battlefield->aircraft_list[i].base_team == planeStates[index]._team)
			continue;

		tarPlane = &(battlefield->aircraft_list[i]);

		if (planeStates[index]._radarMode == RadarMode_E::HGSingle && tarPlane->radar_state == RadarState_E::Close)
			continue;

		double lonf = tarPlane->coordinate_longitude - planeStates[index]._longitude;
		double latf = tarPlane->coordinate_latitude - planeStates[index]._latitude;
		double altf = tarPlane->coordinate_altitude - planeStates[index]._altitude;
		double distance = sqrt(pow(fabs(lonf), 2) + pow(fabs(latf), 2));

		// if ( lonf == 0 && latf == 0 )
		//{
		//	planeStates[index]._raderCapturePlanesID[planeStates[index]._raderCaptureCount] = tarPlane->Sim_id;
		//	planeStates[index]._raderCaptureCount++;
		// }
		// else
		if (GetDistance(tarPlane->coordinate_longitude, tarPlane->coordinate_latitude,
						planeStates[index]._longitude, planeStates[index]._latitude) <= planeStates[index]._radar_range)
		{
			double yaw = planeStates[index]._yaw;
			double yaw360 = yaw;
			double objAngle360;
			double objAngle;
			double yaw180to360 = Covert180To360(planeStates[index]._yaw);

			if (yaw180to360 >= 0 && yaw180to360 <= 180)
				objAngle = -90.0 + (-180.0 - angle(atan2(latf, lonf)));
			else
				objAngle = 90.0 - angle(atan2(latf, lonf));

			objAngle360 = objAngle;

			if (yaw < 0)
				yaw360 = 360 - fabs(yaw);
			if (objAngle < 0)
				objAngle360 = 360 - fabs(objAngle);

			if (planeStates[index]._radar_azimuth > 270)
				yaw360 -= 360.0 - planeStates[index]._radar_azimuth;
			else
				yaw360 += planeStates[index]._radar_azimuth;

			// double rightAngle = yaw360 + RADAR_HBEAMWIDTH / 2;
			// double leftAngle = yaw360 - RADAR_HBEAMWIDTH / 2;
			double rightAngle = yaw360 + planeStates[index]._radar_hBeamWidth / 2;
			double leftAngle = yaw360 - planeStates[index]._radar_hBeamWidth / 2;

			// cout << "objAngle360 = " << objAngle360 << "| yaw360 = " << yaw360 << "| yaw = " << yaw << "|" << rightAngle << "|" << leftAngle << endl;
			if (rightAngle >= objAngle360 && leftAngle <= objAngle360)
			{
				// cout << srcPlane->coordinate_altitude << "|" << tarPlane->coordinate_altitude << "|" << fabs(srcPlane->coordinate_pitch - angle(atan2(altf, distance * LatitudeToM))) << endl;
				// if ( fabs(planeStates[index]._pitch - angle(atan2(altf, distance * LatitudeToM))) <= RADAR_VBEAMWIDTH / 2 )
				if (fabs(planeStates[index]._pitch - angle(atan2(altf, distance * LatitudeToM))) <= planeStates[index]._radar_vBeamWidth / 2)
				{
					// planeStates[index]._raderCapturePlanesID[planeStates[index]._raderCaptureCount] = tarPlane->Sim_id;
					// planeStates[index]._raderCaptureCount++;

					bool isExist = false;
					for (int ii = 0; ii < Max_Plane_Count; ii++)
					{
						if (planeStates[index]._raderCapturePlanesID[ii] == tarPlane->Sim_id)
						{
							isExist = true;
							break;
						}
					}
					if (!isExist)
					{
						if (planeStates[index]._raderCaptureCount + 1 < Max_Plane_Count)
						{
							planeStates[index]._raderCapturePlanesID[planeStates[index]._raderCaptureCount] = tarPlane->Sim_id;
							planeStates[index]._raderCaptureCount++;
						}
					}

					PlaneState_S *pTemp = getPlaneStateByID(tarPlane->Sim_id);
					if (pTemp == nullptr)
						return;

					int rwsindex = -1, zeroIndex = -1;
					for (int rwsi = 0; rwsi < Max_Warn_Count; rwsi++)
					{
						if (pTemp->_recvRadarWarnState[rwsi]._targetID == planeStates[index]._planeID)
						{
							rwsindex = rwsi;
						}
						else if (zeroIndex == -1 && pTemp->_recvRadarWarnState[rwsi]._targetID == 0)
						{
							zeroIndex = rwsi;
						}
					}

					if (zeroIndex == -1)
						break;

					if (rwsindex == -1)
					{
						rwsindex = zeroIndex;
						pTemp->_recvRadarWarnCount++;
					}

					pTemp->_recvRadarWarnState[rwsindex]._targetID = planeStates[index]._planeID;
					pTemp->_recvRadarWarnState[rwsindex]._tarLongitude = planeStates[index]._longitude;
					pTemp->_recvRadarWarnState[rwsindex]._tarLatitude = planeStates[index]._latitude;
					pTemp->_recvRadarWarnState[rwsindex]._tarAltitude = planeStates[index]._altitude;
					pTemp->_recvRadarWarnState[rwsindex]._time = battlefield->time;
				}
			}
		}
	}
}

void execRadarScan_1(const int index)
{
	bool isExist = true;
	const Aircraft_Object_C *tarPlane = nullptr;

	for (int i = 0; i < planeStates[index]._raderCaptureCount; i++)
	{
		tarPlane = getAircraftObjectByID(planeStates[index]._raderCapturePlanesID[i]);

		double lonf = tarPlane->coordinate_longitude - planeStates[index]._longitude;
		double latf = tarPlane->coordinate_latitude - planeStates[index]._latitude;
		double altf = tarPlane->coordinate_altitude - planeStates[index]._altitude;
		double distance = sqrt(pow(fabs(lonf), 2) + pow(fabs(latf), 2));

		if (GetDistance(tarPlane->coordinate_longitude, tarPlane->coordinate_latitude,
						planeStates[index]._longitude, planeStates[index]._latitude) <= planeStates[index]._radar_range)
		{
			double yaw = planeStates[index]._yaw;
			double yaw360 = yaw;
			double objAngle360;
			double objAngle;
			double yaw180to360 = Covert180To360(planeStates[index]._yaw);

			if (yaw180to360 >= 0 && yaw180to360 <= 180)
				objAngle = -90.0 + (-180.0 - angle(atan2(latf, lonf)));
			else
				objAngle = 90.0 - angle(atan2(latf, lonf));

			objAngle360 = objAngle;

			if (yaw < 0)
				yaw360 = 360 - fabs(yaw);
			if (objAngle < 0)
				objAngle360 = 360 - fabs(objAngle);

			/*if ( planeStates[index]._radar_azimuth > 270 )
				yaw360 -= 360.0 - planeStates[index]._radar_azimuth;
			else
				yaw360 += planeStates[index]._radar_azimuth;*/

			double rightAngle = yaw360 + planeStates[index]._radar_all_hBeamWidth / 2;
			double leftAngle = yaw360 - planeStates[index]._radar_all_hBeamWidth / 2;

			if (rightAngle >= objAngle360 && leftAngle <= objAngle360)
			{
				if (!(fabs(planeStates[index]._pitch - angle(atan2(altf, distance * LatitudeToM))) <= planeStates[index]._radar_vBeamWidth / 2))
					isExist = false;
			}
			else
				isExist = false;
		}
		else
			isExist = false;

		if (!isExist)
		{
			planeStates[index]._raderCapturePlanesID[i] = 0;
			planeStates[index]._raderCaptureCount--;

			PlaneState_S *pTemp = getPlaneStateByID(tarPlane->Sim_id);
			if (pTemp == nullptr)
				return;

			for (int rwsi = 0; rwsi < Max_Warn_Count; rwsi++)
			{
				if (pTemp->_recvRadarWarnState[rwsi]._targetID == planeStates[index]._planeID)
				{
					pTemp->_recvRadarWarnState[rwsi]._targetID = 0;
					pTemp->_recvRadarWarnCount--;
				}
			}

			memcpy(tempRaderCapturePlanesID, planeStates[index]._raderCapturePlanesID, Max_Plane_Count * sizeof(int));
			memset(planeStates[index]._raderCapturePlanesID, 0, Max_Plane_Count * sizeof(int));

			for (int ii = 0, jj = 0; ii < Max_Plane_Count; ii++)
				if (tempRaderCapturePlanesID[ii] != 0)
					planeStates[index]._raderCapturePlanesID[jj++] = tempRaderCapturePlanesID[ii];
		}
	}
}

// �ж�ĳ�ܷɻ��״��Ƿ�ɨ�赽�л�
bool isRaderCapture(const int in_SrcID, const int in_TarID)
{
	const PlaneState_S *srcPlane = getPlaneStateByID(in_SrcID);
	const PlaneState_S *tarPlane = getPlaneStateByID(in_TarID);

	if (srcPlane == nullptr || tarPlane == nullptr)
		return false;

	double lonf = tarPlane->_longitude - srcPlane->_longitude;
	double latf = tarPlane->_latitude - srcPlane->_latitude;
	double altf = tarPlane->_altitude - srcPlane->_altitude;
	double distance = sqrt(pow(fabs(lonf), 2) + pow(fabs(latf), 2));

	if (lonf == 0 && latf == 0)
	{
		return true;
	}
	else if (GetDistance(tarPlane->_longitude, tarPlane->_latitude,
						 srcPlane->_longitude, srcPlane->_latitude) <= srcPlane->_radar_range)
	{
		double yaw = srcPlane->_yaw;
		double yaw360 = yaw;
		double objAngle360;
		double objAngle;
		double yaw180to360 = Covert180To360(srcPlane->_yaw);

		if (yaw180to360 >= 0 && yaw180to360 <= 180)
			objAngle = -90.0 + (-180.0 - angle(atan2(latf, lonf)));
		else
			objAngle = 90.0 - angle(atan2(latf, lonf));

		objAngle360 = objAngle;

		if (yaw < 0)
			yaw360 = 360 - fabs(yaw);
		if (objAngle < 0)
			objAngle360 = 360 - fabs(objAngle);

		/*if ( srcPlane->_radar_azimuth > 270 )
			yaw360 -= 360.0 - srcPlane->_radar_azimuth;
		else
			yaw360 += srcPlane->_radar_azimuth;*/

		/*double rightAngle = yaw360 + srcPlane->_radar_hBeamWidth / 2;
		double leftAngle = yaw360 - srcPlane->_radar_hBeamWidth / 2;*/
		double rightAngle = yaw360 + 10;
		double leftAngle = yaw360 - 10;

		if (rightAngle >= objAngle360 && leftAngle <= objAngle360)
		{
			if (fabs(srcPlane->_pitch - angle(atan2(altf, distance * LatitudeToM))) <= srcPlane->_radar_vBeamWidth / 2)
			{
				return true;
			}
		}
	}
	return false;
}

// ˢ�·ɻ�״̬
inline void setPlaneState(const int i, const PlaneState_S *planePtr)
{
	planeStates[i]._battleTime = battlefield->time;
	planeStates[i]._planeID = battlefield->aircraft_list[i].Sim_id;
	planeStates[i]._team = battlefield->aircraft_list[i].base_team;
	planeStates[i]._longitude = battlefield->aircraft_list[i].coordinate_longitude;
	planeStates[i]._latitude = battlefield->aircraft_list[i].coordinate_latitude;
	planeStates[i]._altitude = battlefield->aircraft_list[i].coordinate_altitude;
	planeStates[i]._roll = battlefield->aircraft_list[i].coordinate_roll;
	planeStates[i]._pitch = battlefield->aircraft_list[i].coordinate_pitch;
	planeStates[i]._yaw = battlefield->aircraft_list[i].coordinate_yaw;
	planeStates[i]._velocity_north = battlefield->aircraft_list[i].velocity_north;
	planeStates[i]._velocity_east = battlefield->aircraft_list[i].velocity_east;
	planeStates[i]._velocity_downward = battlefield->aircraft_list[i].velocity_downward;
	planeStates[i].TAS = sqrt(pow(battlefield->aircraft_list[i].velocity_east, 2) +
							  pow(battlefield->aircraft_list[i].velocity_north, 2) +
							  pow(battlefield->aircraft_list[i].velocity_downward, 2));
	planeStates[i]._raderState = battlefield->aircraft_list[i].radar_state;
	planeStates[i]._radar_azimuth = battlefield->aircraft_list[i]._radar_azimuth;
	// planeStates[i]._radar_elevation		= battlefield->aircraft_list[i]._radar_elevation;
	planeStates[i]._radar_range = planePtr->_radar_range;
	planeStates[i]._radar_hBeamWidth = planePtr->_radar_hBeamWidth;
	planeStates[i]._radar_vBeamWidth = planePtr->_radar_vBeamWidth;
	planeStates[i]._radar_all_hBeamWidth = planePtr->_radar_all_hBeamWidth;
	planeStates[i]._radar_all_vBeamWidth = planePtr->_radar_all_vBeamWidth;
	planeStates[i]._radarMode = planePtr->_radarMode;

	planeStates[i]._HGSynergy = planePtr->_HGSynergy;
	planeStates[i]._ESMSynergy = planePtr->_ESMSynergy;
	planeStates[i]._relayGuidance = planePtr->_relayGuidance;

	planeStates[i]._roll_ctrl = planePtr->_roll_ctrl;
	planeStates[i]._pitch_ctrl = planePtr->_pitch_ctrl;
	planeStates[i]._yaw_ctrl = planePtr->_yaw_ctrl;
	planeStates[i]._throttle = planePtr->_throttle;

	planeStates[i]._targetID = planePtr->_targetID;
	planeStates[i]._isAlive = battlefield->aircraft_list[i].base_live;
	planeStates[i]._missileCount = planePtr->_missileCount;
	planeStates[i]._isShoot = planePtr->_isShoot;

	memcpy(planeStates[i]._missileState, planePtr->_missileState, sizeof(MissileState_S) * Max_Missile_Count);

	////���������״ﲨ����
	// for ( int pIndex = 0; pIndex < planeCount; ++pIndex )
	//{
	//	for ( int j = 0 ; j < Max_Warn_Count ; ++j )
	//	{
	//		if ( (battlefield->time - planeStates[pIndex]._recvRadarWarnState[j]._time) > 0.2 )
	//		{
	//			memset(planeStates[pIndex]._recvRadarWarnState + j, 0, sizeof(WarnState_S));
	//		}
	//	}
	// }

	if (planeStates[i]._raderState == RadarState_E::Scan)
	{
		if (planeStates[i]._radarMode == RadarMode_E::HGSynergy)
			execHGSynergyRadarScan(i);
		else
		{
			execRadarScan(i);
			execRadarScan_1(i);
		}
	}
	// #ifdef WGUA_ENABLED
	// 	if ( int(battlefield->time * 10) % 1 == 0 )
	// 		SetWGData(planeStates + i, 1);
	// #endif
}

// ���÷ɻ�������Ϣ
void setPlaneTeam()
{
	for (int i = 0; i < planeCount; i++)
	{
		for (int j = 0; j < planeCount; j++)
		{
			if (planeStates[i]._friendCount < Max_Plane_Count &&
				planeStates[i]._planeID != planeStates[j]._planeID &&
				planeStates[i]._team == planeStates[j]._team)
			{
				planeStates[i]._friendList[planeStates[i]._friendCount++] = planeStates[j]._planeID;
			}
		}
	}
}

// ��ʼ������
bool InitEnv(const char *acmiPath, PlaneState_S *planes, uint32_t size)
{
	if (size == 0)
		return false;

	srand((unsigned int)time(NULL));
	radarDataMap.clear();

	if (battlefield != nullptr)
	{
		delete battlefield;
		battlefield = nullptr;
	}
	if (battlefield == nullptr)
	{
		battlefield = new Battlefield_C;
		battlefield->aircraft_count = planeCount = size;
		battlefield->time = 0;
		memset(planeStates, 0, sizeof(PlaneState_S) * Max_Plane_Count);
		missStepTime = 0;
	}

	if (tacview_show != nullptr)
	{
		// if ( tacview_show->server != nullptr && tacview_show->server->isOpen() )
		//	tacview_show->server->Close();
		delete tacview_show;
		tacview_show = nullptr;
	}
	if (tacview_show == nullptr)
	{
		tacview_show = new TacViewOutput;
		tacview_show->state->time = 0;
		// #ifdef TACVIEW_SERVER
		//		tacview_show->InitServer();
		// #endif
		//  #ifdef WGUA_ENABLED
		//  		if ( !InitWG_S() )
		//  			cout << "InitWG_S init error";
		//  #endif
	}

	if (acmiFile != nullptr)
	{
		acmiFile->Close();
		delete acmiFile;
		acmiFile = nullptr;
	}
	if (acmiFile == nullptr)
	{
		acmiFile = new TacViewFile_T;
		Header_T header;
		memset(&header, 0, sizeof(header));
		safe_strncpy(header.reference_time, "2024-01-01T00:00:00Z", max_str);
		safe_strncpy(header.recording_time, "2024-01-01T00:00:00Z", max_str);
		if (acmiPath != nullptr)
			acmiFile->Open(acmiPath, header);
	}

	battlefield->InitCoordinate(planes[0]._longitude, planes[0]._latitude, planes[0]._altitude);
	// battlefield->InitCoordinate(0, 0, 0);

	for (uint32_t i = 0; i < size; i++)
	{
		planes[i]._isAlive = true;
		planes[i]._isShoot = false;
		planes[i]._missileCount = Max_Missile_Count;
		planes[i]._recvRadarWarnCount = 0;

		battlefield->aircraft_list[i].Init(planes[i]._planeID, "F35", planes[i]._team,
										   planes[i]._longitude, planes[i]._latitude, planes[i]._altitude,
										   planes[i]._roll, planes[i]._pitch, planes[i]._yaw, 0, 0, 0);

		battlefield->aircraft_list[i].craft_handle << planes[i]._roll_ctrl, planes[i]._pitch_ctrl, planes[i]._yaw_ctrl, planes[i]._throttle;

		string color, pilot;
		if (planes[i]._team == 1)
		{
			color = "Red";
			// pilot = "Human";
		}
		else if (planes[i]._team == 2)
		{
			color = "Blue";
			// pilot = "AI";
		}
		else if (planes[i]._team == 3)
		{
			color = "Yellow";
		}
		pilot = std::to_string(planes[i]._planeID);
		if (acmiFile->isOpen())
		{
			tacview_show->state->object[i].radar_valid = 0;
			tacview_show->state->object[i].radar_mode = 0;
			tacview_show->state->object[i].locked_target_valid = 0;
			tacview_show->InitOneObject(i, battlefield->aircraft_list[i].Sim_id, battlefield->aircraft_list[i].base_name,
										battlefield->aircraft_list[i].base_type, pilot, color, 15.5, 9.7, 4.8,
										battlefield->aircraft_list[i].coordinate_longitude, battlefield->aircraft_list[i].coordinate_latitude, battlefield->aircraft_list[i].coordinate_altitude,
										battlefield->aircraft_list[i].coordinate_roll, battlefield->aircraft_list[i].coordinate_pitch, battlefield->aircraft_list[i].coordinate_yaw);
		}

		radarDataMap[planes[i]._planeID].isLeft = true;
		radarDataMap[planes[i]._planeID].Azimuth = 0;

		setPlaneState(i, &(planes[i]));
	}
	setPlaneTeam();
	// 测试

	if (acmiFile->isOpen())
	{
		if (acmiFile->isOpen())
			acmiFile->Step(*(tacview_show->state));
	}

	// #ifdef TACVIEW_SERVER
	//	tacview_show->SendOneFrame(battlefield->time);
	// #endif

	return true;
}

void AddBoundary(int num, double baseLongitude, double baseLatitude, double baseAltitude, double xLen, double yLen, double zLen, Color_E color)
{
	if (acmiFile->isOpen())
	{
		tacview_show->OneFrameBoundaryState(num, baseLongitude, baseLatitude, baseAltitude, xLen, yLen, zLen, (int)color);
		if (acmiFile->isOpen())
			acmiFile->AddBoundary(*(tacview_show->state));
	}
	// #ifdef TACVIEW_SERVER
	//	tacview_show->SendBoundaryFrame(battlefield->time);
	// #endif
}

// void SetPathPlan(const PathTomonitor_S& pathTomonitor)
//{
//	tacview_show->OneFramePathPlanState(pathTomonitor);
//	if ( acmiFile->isOpen() )
//		acmiFile->AddPathPlan(*(tacview_show->state));
// #ifdef TACVIEW_SERVER
//	tacview_show->SendPathPlanFrame(battlefield->time);
// #endif
// }

// ��������������
bool EnvStep(double dt, PlaneState_S *planes)
{
	// DebugLogInterface("EnvStep Start", true);

	// Reset counts for the new frame
	if (tacview_show && tacview_show->state)
	{
		tacview_show->state->object_count = 0;
		tacview_show->state->event_count = 0;
	}

	battlefield->time += dt; // ÿһ����0.1s

	for (int i = 0; i < battlefield->aircraft_count; i++)
	{
		// DebugLogInterface("EnvStep Aircraft Loop " + std::to_string(i));
		if (planes[i]._roll > battlefield->aircraft_list[i].coordinate_roll)
			battlefield->aircraft_list[i].craft_handle(0) = planes[i]._roll_ctrl;
		else if (planes[i]._roll < battlefield->aircraft_list[i].coordinate_roll)
			battlefield->aircraft_list[i].craft_handle(0) = -planes[i]._roll_ctrl;
		else
			battlefield->aircraft_list[i].craft_handle(0) = 0;

		if (planes[i]._pitch > battlefield->aircraft_list[i].coordinate_pitch)
			battlefield->aircraft_list[i].craft_handle(1) = planes[i]._pitch_ctrl;
		else if (planes[i]._pitch < battlefield->aircraft_list[i].coordinate_pitch)
			battlefield->aircraft_list[i].craft_handle(1) = -planes[i]._pitch_ctrl;
		else
			battlefield->aircraft_list[i].craft_handle(1) = 0;

		if (planes[i]._yaw == battlefield->aircraft_list[i].coordinate_yaw ||
			(fabs(planes[i]._yaw) == 180 && fabs(battlefield->aircraft_list[i].coordinate_yaw) == 180))
			battlefield->aircraft_list[i].craft_handle(2) = 0;
		else
		{
			if (getYawPoint(battlefield->aircraft_list[i].coordinate_yaw, planes[i]._yaw) > 0)
				battlefield->aircraft_list[i].craft_handle(2) = planes[i]._yaw_ctrl;
			else
				battlefield->aircraft_list[i].craft_handle(2) = -planes[i]._yaw_ctrl;
		}

		battlefield->aircraft_list[i].craft_handle(3) = planes[i]._throttle;
		battlefield->aircraft_list[i].radar_state = planes[i]._raderState;
		battlefield->aircraft_list[i]._radar_azimuth = planes[i]._radar_azimuth;

		if (planes[i]._radarMode == RadarMode_E::RM_Normal ||
			planes[i]._radarMode == RadarMode_E::HGSingle ||
			planes[i]._radarMode == RadarMode_E::HGSynergy ||
			planes[i]._radarMode == RadarMode_E::ESMSynergy ||
			planes[i]._radarMode == RadarMode_E::RelayGuidance)
		{
			if (battlefield->aircraft_list[i].radar_state == RadarState_E::Track)
			{
				int targetID = planes[i]._targetID;
				if (planes[i]._ESMSynergy._isOpen && !planes[i]._ESMSynergy._isMaster)
					targetID = planes[i]._ESMSynergy._enemyId;

				double tarYaw = getLockTargetYaw(i, targetID, planes[i]._radarMode);
				if (tarYaw != GETLOCKTARGETYAW_NOTFIND)
				{
					battlefield->aircraft_list[i]._radar_azimuth = tarYaw;
					if (planes[i]._isShoot && planes[i]._missileCount > 0)
					{
						Aircraft_Object_C *objPtr = getAircraftObjectByID(planes[i]._targetID);
						if (objPtr != nullptr)
						{
							battlefield->MissileFire(battlefield->aircraft_list[i], *objPtr);
							planes[i]._missileState[Max_Missile_Count - planes[i]._missileCount]._missileID = battlefield->missile_list[battlefield->missile_count - 1].Sim_id;
							planes[i]._missileState[Max_Missile_Count - planes[i]._missileCount]._missile_live = battlefield->missile_list[battlefield->missile_count - 1].missile_live;
							planes[i]._missileState[Max_Missile_Count - planes[i]._missileCount]._radar_state = battlefield->missile_list[battlefield->missile_count - 1].radar_state;
							planes[i]._missileState[Max_Missile_Count - planes[i]._missileCount]._targetID = objPtr->Sim_id;
							planes[i]._missileState[Max_Missile_Count - planes[i]._missileCount]._ruidanceMode = GuidanceMode_E::GM_Normal;
							planes[i]._missileCount--;
						}
					}

					if (planes[i]._radarMode == RadarMode_E::ESMSynergy)
					{
						if (acmiFile->isOpen())
						{
							tacview_show->state->object[i].focused_target_valid = 1;
							tacview_show->state->object[i].focusedTarget = planes[i]._ESMSynergy._friendId;
						}
					}
					else if (planes[i]._radarMode == RadarMode_E::RelayGuidance)
					{
						if (acmiFile->isOpen())
						{
							tacview_show->state->object[i].focused_target_valid = 1;
							tacview_show->state->object[i].focusedTarget = planes[i]._relayGuidance._missileID;
						}
					}
				}
				else
				{
					battlefield->aircraft_list[i]._radar_azimuth = getRadarUpdateRadarInfo(battlefield->aircraft_list[i].Sim_id);
					battlefield->aircraft_list[i].radar_state = planes[i]._raderState = RadarState_E::Scan;
					planes[i]._radarMode = RadarMode_E::RM_Normal;
					// planes[i]._targetID							 = 0;
					if (acmiFile->isOpen())
						tacview_show->state->object[i].focusedTarget = -1;
				}
			}
			else if (planes[i]._radarMode == RadarMode_E::RM_Normal && battlefield->aircraft_list[i].radar_state == RadarState_E::Scan)
			{
				battlefield->aircraft_list[i]._radar_azimuth = getRadarUpdateRadarInfo(battlefield->aircraft_list[i].Sim_id);
				if (acmiFile->isOpen())
					tacview_show->state->object[i].focusedTarget = -1;
			}
		}
		else if (planes[i]._radarMode == RadarMode_E::HGSynergy)
		{
			// setRadarHGSynergyMode(&planes[i]);
			if (!IsHGSynergy(&(planes[i])))
				setRadarNormalMode(&(planes[i]));
			if (acmiFile->isOpen())
				tacview_show->state->object[i].focusedTarget = -1;
		}

		planes[i]._isShoot = false;
		// DebugLogInterface("EnvStep Aircraft Run " + std::to_string(i));
		battlefield->aircraft_list[i].Run(dt);
		// DebugLogInterface("EnvStep Aircraft Run End " + std::to_string(i));

		if (acmiFile->isOpen())
		{
			// DebugLogInterface("EnvStep TacView Start " + std::to_string(i));
			tacview_show->OneFrameFlightState(i, battlefield->aircraft_list[i].Sim_id, battlefield->aircraft_list[i].base_live,
											  battlefield->aircraft_list[i].coordinate_longitude, battlefield->aircraft_list[i].coordinate_latitude, battlefield->aircraft_list[i].coordinate_altitude,
											  battlefield->aircraft_list[i].coordinate_roll, battlefield->aircraft_list[i].coordinate_pitch, battlefield->aircraft_list[i].coordinate_yaw,
											  battlefield->aircraft_list[i].radar_state, -1, battlefield->aircraft_list[i]._radar_azimuth, 0, planes[i]._radar_range, planes[i]._radar_hBeamWidth, planes[i]._radar_vBeamWidth);
		}

		// DebugLogInterface("EnvStep Missile Loop Start " + std::to_string(i));
		for (int mindex = 0, planesMissileIndex = 0; mindex < battlefield->missile_count && planesMissileIndex < Max_Missile_Count; mindex++)
		{
			// 测试接力制导
			battlefield->missile_list[mindex].lead_state = 0;
			// 10010引导导弹
			for (int rcindex = 0; rcindex < planes[0]._raderCaptureCount; ++rcindex)
			{
				// cout << planes[0]._raderCapturePlanesID[rcindex] << "<- " << endl;
				//  若雷达捕获的目标是导弹目标
				if (planes[0]._raderCapturePlanesID[rcindex] == battlefield->missile_list[mindex].p_target_air->Sim_id)
				{
					// 10010正在引导
					battlefield->missile_list[mindex].lead_state = 1;
					// cout << "10010正在引导" << endl;
					break;
				}
			}
			// 10011引导导弹
			for (int rcindex = 0; rcindex < planes[1]._raderCaptureCount; ++rcindex)
			{
				if (planes[1]._raderCapturePlanesID[rcindex] == battlefield->missile_list[mindex].p_target_air->Sim_id)
				{
					// 10011正在引导
					battlefield->missile_list[mindex].lead_state = 1;
					// cout << "10011正在引导" << endl;
					break;
				}
			}

			// if ( battlefield->missile_list[mindex].missile_live != 1 )
			//	continue;
			if (battlefield->missile_list[mindex].father_id != battlefield->aircraft_list[i].Sim_id)
				continue;

			if (battlefield->missile_list[mindex].p_target_air->base_live == 0)
			{
				if (battlefield->missile_list[mindex].missile_live != -3)
					battlefield->missile_list[mindex].missile_live = -2;
				battlefield->missile_list[mindex].lead_state = 0;
			}
			else
			{
				// battlefield->missile_list[mindex].lead_state = 0;
				for (int rcindex = 0; rcindex < planes[i]._raderCaptureCount; ++rcindex)
				{
					if (planes[i]._raderCapturePlanesID[rcindex] == battlefield->missile_list[mindex].p_target_air->Sim_id)
					{
						battlefield->missile_list[mindex].lead_state = 1;
						break;
					}
				}
				battlefield->missile_list[mindex].Run(dt);

				planes[i]._missileState[planesMissileIndex]._longitude = battlefield->missile_list[mindex].coordinate_longitude;
				planes[i]._missileState[planesMissileIndex]._latitude = battlefield->missile_list[mindex].coordinate_latitude;
				planes[i]._missileState[planesMissileIndex]._altitude = battlefield->missile_list[mindex].coordinate_altitude;
			}

			planes[i]._missileState[planesMissileIndex]._missile_live = battlefield->missile_list[mindex].missile_live;
			planes[i]._missileState[planesMissileIndex]._radar_state = battlefield->missile_list[mindex].radar_state;
			planesMissileIndex++;

			string color;
			if (battlefield->missile_list[mindex].base_team == 1)
			{
				color = "Red";
			}
			else if (battlefield->missile_list[mindex].base_team == 2)
			{
				color = "Blue";
			}

			// ������ʾ
			if (acmiFile->isOpen())
			{
				tacview_show->OneFrameMissileState(battlefield->aircraft_count + mindex, battlefield->missile_list[mindex].Sim_id, color,
												   battlefield->missile_list[mindex].missile_live, battlefield->missile_list[mindex].coordinate_longitude,
												   battlefield->missile_list[mindex].coordinate_latitude, battlefield->missile_list[mindex].coordinate_altitude,
												   battlefield->missile_list[mindex].coordinate_roll, battlefield->missile_list[mindex].coordinate_pitch,
												   battlefield->missile_list[mindex].coordinate_yaw, battlefield->missile_list[mindex].p_target_air->Sim_id);
			}

			// �����Ŷ�
			missStepTime += dt;
			if (missStepTime >= 1)
			{
				battlefield->missile_list[mindex].missile_position_last2 = battlefield->missile_list[mindex].missile_position_last1;
				battlefield->missile_list[mindex].missile_position_last1 = battlefield->missile_list[mindex].missile_position_last;
				battlefield->missile_list[mindex].getEnergyCostMultiple();
				missStepTime = 0;
			}
		}

		setPlaneState(i, &(planes[i]));
		if (acmiFile->isOpen())
			tacview_show->state->object[i].locked_target_valid = 0;
		/*tacview_show->state->object[i].radar_mode	= battlefield->aircraft_list[i].radar_state > 0 ? 1 : 0;
		tacview_show->state->object[i].radar_valid	= battlefield->aircraft_list[i].radar_state > 0 ? 1 : 0;*/
	}

	if (acmiFile->isOpen())
	{
		tacview_show->state->time = battlefield->time;
		if (acmiFile->isOpen())
			acmiFile->Step(*(tacview_show->state));
	}

	// DebugLogInterface("EnvStep End After ACMI");

	// #ifdef TACVIEW_SERVER
	//	tacview_show->SendOneFrame(battlefield->time);
	// #endif

	return true;
}

// �״������������
void RadarStep(int speed)
{
	double _battleTime = battlefield->time;
	for (int j = 0; j < speed; j++)
	{
		if (acmiFile->isOpen())
			acmiFile->addFrame(_battleTime);

		for (int i = 0; i < planeCount; i++)
		{
			if (planeStates[i]._isAlive && planeStates[i]._radarMode == RadarMode_E::RM_Normal && planeStates[i]._raderState == RadarState_E::Scan)
			{
				_battleTime += 0.002;
				if (acmiFile->isOpen())
					tacview_show->state->time = _battleTime;

				planeStates[i]._radar_azimuth = battlefield->aircraft_list[i]._radar_azimuth = getRadarUpdateRadarInfo(battlefield->aircraft_list[i].Sim_id);
				if (acmiFile->isOpen())
				{
					tacview_show->OneFrameRadarState(
						i,
						planeStates[i]._planeID,
						planeStates[i]._isAlive,
						planeStates[i]._raderState,
						-1,
						battlefield->aircraft_list[i]._radar_azimuth,
						0);
				}
				execRadarScan(i);
				execRadarScan_1(i);
			}
			if (planeStates[i]._isAlive == 1 && planeStates[i]._radarMode == RadarMode_E::HGSynergy && planeStates[i]._raderState == RadarState_E::Scan)
			{
				setRadarHGSynergyMode1(planeStates + i);
			}
		}
		if (acmiFile->isOpen())
		{
			if (acmiFile->isOpen())
				acmiFile->StepRadar(*(tacview_show->state));
		}
		// #ifdef TACVIEW_SERVER
		//		tacview_show->SendRadarFrame(_battleTime);
		// #endif
	}
}

void SetRadarMode(PlaneState_S *selfPlane, RadarMode_E radarMode)
{
	setRadarNormalMode(selfPlane);
	switch (radarMode)
	{
	case RadarMode_E::HGSynergy:
		setRadarHGSynergyMode(selfPlane);
		break;
	case RadarMode_E::HGSingle:
		setRadarHGSingleMode(selfPlane);
		break;
	case RadarMode_E::ESMSynergy:
		setRadarESMSynergyMode(selfPlane);
		break;
	}
}

void setRadarNormalMode(PlaneState_S *selfPlane)
{
	if (selfPlane == nullptr || !selfPlane->_isAlive)
		return;

	if (selfPlane->_radarMode != RadarMode_E::RM_Normal)
	{
		for (int i = 0; i < selfPlane->_friendCount; i++)
		{
			PlaneState_S *friendPlane = getExternalPlaneStateByID(selfPlane->_friendList[i], selfPlane);
			if (friendPlane == nullptr || !friendPlane->_isAlive)
				continue;
			friendPlane->_HGSynergy._isOpen = false;
			friendPlane->_ESMSynergy._isOpen = false;
			friendPlane->_ESMSynergy._isUsable = false;
			friendPlane->_radarMode = RadarMode_E::RM_Normal;
			friendPlane->_raderState = RadarState_E::Scan;
			friendPlane->_radar_range = RADAR_RANGE;
			friendPlane->_radar_hBeamWidth = RADAR_HBEAMWIDTH;
			friendPlane->_radar_vBeamWidth = RADAR_VBEAMWIDTH;
		}
	}

	selfPlane->_HGSynergy._isOpen = false;
	selfPlane->_radarMode = RadarMode_E::RM_Normal;
	selfPlane->_raderState = RadarState_E::Scan;
	selfPlane->_radar_range = RADAR_RANGE;
	selfPlane->_radar_hBeamWidth = RADAR_HBEAMWIDTH;
	selfPlane->_radar_vBeamWidth = RADAR_VBEAMWIDTH;
}

void setRadarHGSynergyMode(PlaneState_S *selfPlane)
{
	if (selfPlane == nullptr || !selfPlane->_isAlive || selfPlane->_friendCount != 1)
		return;

	PlaneState_S *friendPlane = getExternalPlaneStateByID(selfPlane->_friendList[0], selfPlane);
	if (friendPlane == nullptr || !friendPlane->_isAlive)
		return;

	double newLength = RADAR_RANGE * 1.5;
	std::pair<double, double> a_rp, a_cp, a_lp;
	std::pair<double, double> b_rp, b_cp, b_lp;

	a_rp = LongLatOffset(selfPlane->_longitude, selfPlane->_latitude, selfPlane->_yaw + selfPlane->_radar_hBeamWidth / 2, newLength);
	a_cp = LongLatOffset(selfPlane->_longitude, selfPlane->_latitude, selfPlane->_yaw, newLength);
	a_lp = LongLatOffset(selfPlane->_longitude, selfPlane->_latitude, selfPlane->_yaw - selfPlane->_radar_hBeamWidth / 2, newLength);

	b_rp = LongLatOffset(friendPlane->_longitude, friendPlane->_latitude, friendPlane->_yaw + friendPlane->_radar_hBeamWidth / 2, newLength);
	b_cp = LongLatOffset(friendPlane->_longitude, friendPlane->_latitude, friendPlane->_yaw, newLength);
	b_lp = LongLatOffset(friendPlane->_longitude, friendPlane->_latitude, friendPlane->_yaw - friendPlane->_radar_hBeamWidth / 2, newLength);

	std::pair<double, double> p, p1, p2, p3;
	double self_x = 0, friend_x = 0, cz = 0, selfzj = 0, friendzj = 0;
	Eigen::Vector2d a, b, c, d, p2p;

	// int quadrant = GetQuadrant(selfPlane->_yaw);
	a = Eigen::Vector2d(selfPlane->_longitude, selfPlane->_latitude);
	c = Eigen::Vector2d(friendPlane->_longitude, friendPlane->_latitude);

	if (CrossProduct(selfPlane->_longitude, selfPlane->_altitude, friendPlane->_longitude, friendPlane->_altitude) > 0)
	{
		self_x = GetDistance(selfPlane->_longitude, selfPlane->_latitude, b_lp.first, b_lp.second);
		friend_x = GetDistance(friendPlane->_longitude, friendPlane->_latitude, a_rp.first, a_rp.second);
		// if ( quadrant == 1 || quadrant == 2 )
		b = Eigen::Vector2d(a_lp.first, a_lp.second);
		d = Eigen::Vector2d(b_rp.first, b_rp.second);

		if (!intersection(a, b, c, d))
		{
			// else if ( quadrant == 3 || quadrant == 4 )
			b = Eigen::Vector2d(a_rp.first, a_rp.second);
			d = Eigen::Vector2d(b_lp.first, b_lp.second);
			if (!intersection(a, b, c, d))
			{
				return;
			}
		}
	}
	else
	{
		self_x = GetDistance(selfPlane->_longitude, selfPlane->_latitude, b_rp.first, b_rp.second);
		friend_x = GetDistance(friendPlane->_longitude, friendPlane->_latitude, a_lp.first, a_lp.second);
		// if ( quadrant == 1 || quadrant == 2 )
		b = Eigen::Vector2d(a_rp.first, a_rp.second);
		d = Eigen::Vector2d(b_lp.first, b_lp.second);

		if (!intersection(a, b, c, d))
		{
			// else if ( quadrant == 3 || quadrant == 4 )
			b = Eigen::Vector2d(a_lp.first, a_lp.second);
			d = Eigen::Vector2d(b_rp.first, b_rp.second);
			if (!intersection(a, b, c, d))
			{
				return;
			}
		}
	}

	if (self_x > friend_x)
	{
		p.first = selfPlane->_longitude;
		p.second = selfPlane->_latitude;
		p1.first = friendPlane->_longitude;
		p1.second = friendPlane->_latitude;
		p2.first = b_cp.first;
		p2.second = b_cp.second;

		p3 = PerpendicularFoot(p, p1, p2);
		cz = GetDistance(p3.first, p3.second, friendPlane->_longitude, friendPlane->_latitude);
	}
	else
	{
		p.first = friendPlane->_longitude;
		p.second = friendPlane->_latitude;
		p1.first = selfPlane->_longitude;
		p1.second = selfPlane->_latitude;
		p2.first = a_cp.first;
		p2.second = a_cp.second;

		p3 = PerpendicularFoot(p, p1, p2);
		cz = GetDistance(p3.first, p3.second, selfPlane->_longitude, selfPlane->_latitude);
	}

	if (fabs(self_x - friend_x) < 1000)
		selfzj = friendzj = 0;
	else if (self_x > friend_x)
		selfzj = cz;
	else if (friend_x > self_x)
		friendzj = cz;

	p2p = GetIntersection2(a, b, c, d);

	std::pair<double, double> p4 = PerpendicularFoot(Vector2dToPair(b), Vector2dToPair(p2p), Vector2dToPair(d));

	double p2pSelfLen = GetDistance(p2p.x(), p2p.y(), b.x(), b.y());
	double p2pFriendLen = GetDistance(p2p.x(), p2p.y(), d.x(), d.y());

	selfPlane->_HGSynergy._isOpen = true;
	selfPlane->_HGSynergy._overlapLength = p2pSelfLen >= p2pFriendLen ? p2pSelfLen : p2pFriendLen;
	selfPlane->_HGSynergy._overlapHAngle = angle(atan(GetDistance(b.x(), b.y(), p4.first, p4.second) / GetDistance(p2p.x(), p2p.y(), b.x(), b.y())));
	selfPlane->_HGSynergy._overlapVAngle = selfPlane->_radar_vBeamWidth;
	selfPlane->_HGSynergy._originX = p2p.x();
	selfPlane->_HGSynergy._originY = p2p.y();
	selfPlane->_HGSynergy._originZ = selfPlane->_altitude > friendPlane->_altitude ? friendPlane->_altitude : selfPlane->_altitude;

	friendPlane->_HGSynergy._isOpen = true;
	friendPlane->_HGSynergy._overlapLength = selfPlane->_HGSynergy._overlapLength;
	friendPlane->_HGSynergy._overlapHAngle = selfPlane->_HGSynergy._overlapHAngle;
	friendPlane->_HGSynergy._overlapVAngle = selfPlane->_radar_vBeamWidth;
	friendPlane->_HGSynergy._originX = p2p.x();
	friendPlane->_HGSynergy._originY = p2p.y();
	friendPlane->_HGSynergy._originZ = selfPlane->_HGSynergy._originZ;

	selfPlane->_HGSynergy._radarLength = newLength + selfzj;
	selfPlane->_radarMode = RadarMode_E::HGSynergy;
	// 这里有问题
	selfPlane->_raderState = RadarState_E::Scan;
	selfPlane->_radar_range = selfPlane->_HGSynergy._radarLength;
	selfPlane->_radar_azimuth = 0;

	friendPlane->_HGSynergy._radarLength = newLength + friendzj;
	friendPlane->_radarMode = RadarMode_E::HGSynergy;
	friendPlane->_raderState = RadarState_E::Scan;
	friendPlane->_radar_range = friendPlane->_HGSynergy._radarLength;
	friendPlane->_radar_azimuth = 0;
}

void setRadarHGSynergyMode1(PlaneState_S *selfPlane)
{
	if (selfPlane == nullptr || selfPlane->_isAlive != 1 || selfPlane->_friendCount != 1)
		return;

	PlaneState_S *friendPlane = getExternalPlaneStateByID(selfPlane->_friendList[0], selfPlane);
	if (friendPlane == nullptr || friendPlane->_isAlive != 1)
		return;

	double newLength = selfPlane->_radar_range * 1.5;
	std::pair<double, double> a_rp, a_cp, a_lp;
	std::pair<double, double> b_rp, b_cp, b_lp;

	a_rp = LongLatOffset(selfPlane->_longitude, selfPlane->_latitude, selfPlane->_yaw + selfPlane->_radar_hBeamWidth / 2, newLength);
	a_cp = LongLatOffset(selfPlane->_longitude, selfPlane->_latitude, selfPlane->_yaw, newLength);
	a_lp = LongLatOffset(selfPlane->_longitude, selfPlane->_latitude, selfPlane->_yaw - selfPlane->_radar_hBeamWidth / 2, newLength);

	b_rp = LongLatOffset(friendPlane->_longitude, friendPlane->_latitude, friendPlane->_yaw + friendPlane->_radar_hBeamWidth / 2, newLength);
	b_cp = LongLatOffset(friendPlane->_longitude, friendPlane->_latitude, friendPlane->_yaw, newLength);
	b_lp = LongLatOffset(friendPlane->_longitude, friendPlane->_latitude, friendPlane->_yaw - friendPlane->_radar_hBeamWidth / 2, newLength);

	std::pair<double, double> p, p1, p2, p3;
	double self_x = 0, friend_x = 0, cz = 0, selfzj = 0, friendzj = 0;
	Eigen::Vector2d a, b, c, d, p2p;

	// int quadrant = GetQuadrant(selfPlane->_yaw);
	a = Eigen::Vector2d(selfPlane->_longitude, selfPlane->_latitude);
	c = Eigen::Vector2d(friendPlane->_longitude, friendPlane->_latitude);

	if (CrossProduct(selfPlane->_longitude, selfPlane->_altitude, friendPlane->_longitude, friendPlane->_altitude) > 0)
	{
		self_x = GetDistance(selfPlane->_longitude, selfPlane->_latitude, b_lp.first, b_lp.second);
		friend_x = GetDistance(friendPlane->_longitude, friendPlane->_latitude, a_rp.first, a_rp.second);
		// if ( quadrant == 1 || quadrant == 2 )
		b = Eigen::Vector2d(a_lp.first, a_lp.second);
		d = Eigen::Vector2d(b_rp.first, b_rp.second);

		if (!intersection(a, b, c, d))
		{
			// else if ( quadrant == 3 || quadrant == 4 )
			b = Eigen::Vector2d(a_rp.first, a_rp.second);
			d = Eigen::Vector2d(b_lp.first, b_lp.second);
			if (!intersection(a, b, c, d))
			{
				return;
			}
		}
	}
	else
	{
		self_x = GetDistance(selfPlane->_longitude, selfPlane->_latitude, b_rp.first, b_rp.second);
		friend_x = GetDistance(friendPlane->_longitude, friendPlane->_latitude, a_lp.first, a_lp.second);
		// if ( quadrant == 1 || quadrant == 2 )
		b = Eigen::Vector2d(a_rp.first, a_rp.second);
		d = Eigen::Vector2d(b_lp.first, b_lp.second);

		if (!intersection(a, b, c, d))
		{
			// else if ( quadrant == 3 || quadrant == 4 )
			b = Eigen::Vector2d(a_lp.first, a_lp.second);
			d = Eigen::Vector2d(b_rp.first, b_rp.second);
			if (!intersection(a, b, c, d))
			{
				return;
			}
		}
	}

	if (self_x > friend_x)
	{
		p.first = selfPlane->_longitude;
		p.second = selfPlane->_latitude;
		p1.first = friendPlane->_longitude;
		p1.second = friendPlane->_latitude;
		p2.first = b_cp.first;
		p2.second = b_cp.second;

		p3 = PerpendicularFoot(p, p1, p2);
		cz = GetDistance(p3.first, p3.second, friendPlane->_longitude, friendPlane->_latitude);
	}
	else
	{
		p.first = friendPlane->_longitude;
		p.second = friendPlane->_latitude;
		p1.first = selfPlane->_longitude;
		p1.second = selfPlane->_latitude;
		p2.first = a_cp.first;
		p2.second = a_cp.second;

		p3 = PerpendicularFoot(p, p1, p2);
		cz = GetDistance(p3.first, p3.second, selfPlane->_longitude, selfPlane->_latitude);
	}

	if (fabs(self_x - friend_x) < 1000)
		selfzj = friendzj = 0;
	else if (self_x > friend_x)
		selfzj = cz;
	else if (friend_x > self_x)
		friendzj = cz;

	p2p = GetIntersection2(a, b, c, d);

	std::pair<double, double> p4 = PerpendicularFoot(Vector2dToPair(b), Vector2dToPair(p2p), Vector2dToPair(d));

	double p2pSelfLen = GetDistance(p2p.x(), p2p.y(), b.x(), b.y());
	double p2pFriendLen = GetDistance(p2p.x(), p2p.y(), d.x(), d.y());

	selfPlane->_HGSynergy._isOpen = true;
	selfPlane->_HGSynergy._overlapLength = p2pSelfLen >= p2pFriendLen ? p2pSelfLen : p2pFriendLen;
	selfPlane->_HGSynergy._overlapHAngle = angle(atan(GetDistance(b.x(), b.y(), p4.first, p4.second) / GetDistance(p2p.x(), p2p.y(), b.x(), b.y())));
	selfPlane->_HGSynergy._overlapVAngle = selfPlane->_radar_vBeamWidth;
	selfPlane->_HGSynergy._originX = p2p.x();
	selfPlane->_HGSynergy._originY = p2p.y();
	selfPlane->_HGSynergy._originZ = selfPlane->_altitude > friendPlane->_altitude ? friendPlane->_altitude : selfPlane->_altitude;

	friendPlane->_HGSynergy._isOpen = true;
	friendPlane->_HGSynergy._overlapLength = selfPlane->_HGSynergy._overlapLength;
	friendPlane->_HGSynergy._overlapHAngle = selfPlane->_HGSynergy._overlapHAngle;
	friendPlane->_HGSynergy._overlapVAngle = selfPlane->_radar_vBeamWidth;
	friendPlane->_HGSynergy._originX = p2p.x();
	friendPlane->_HGSynergy._originY = p2p.y();
	friendPlane->_HGSynergy._originZ = selfPlane->_HGSynergy._originZ;

	selfPlane->_HGSynergy._radarLength = newLength + selfzj;
	selfPlane->_radarMode = RadarMode_E::HGSynergy;
	selfPlane->_raderState = RadarState_E::Scan;
	selfPlane->_radar_range = selfPlane->_HGSynergy._radarLength;
	selfPlane->_radar_view_range = selfPlane->_HGSynergy._radarLength;
	selfPlane->_radar_azimuth = 0;
	selfPlane->_radar_elevation = 0;

	friendPlane->_HGSynergy._radarLength = newLength + friendzj;
	friendPlane->_radarMode = RadarMode_E::HGSynergy;
	friendPlane->_raderState = RadarState_E::Scan;
	friendPlane->_radar_range = friendPlane->_HGSynergy._radarLength;
	friendPlane->_radar_view_range = friendPlane->_HGSynergy._radarLength;
	friendPlane->_radar_azimuth = 0;
	friendPlane->_radar_elevation = 0;
}

void setRadarHGSingleMode(PlaneState_S *selfPlane)
{
	if (selfPlane == nullptr || !selfPlane->_isAlive)
		return;

	if (selfPlane->_radarMode != RadarMode_E::HGSingle)
	{
		for (int i = 0; i < selfPlane->_friendCount; i++)
		{
			PlaneState_S *friendPlane = getExternalPlaneStateByID(selfPlane->_friendList[i], selfPlane);
			if (friendPlane == nullptr || !friendPlane->_isAlive)
				continue;
			if (friendPlane->_radarMode != RadarMode_E::HGSingle)
			{
				friendPlane->_radarMode = RadarMode_E::RM_Normal;
				friendPlane->_raderState = RadarState_E::Scan;
				friendPlane->_HGSynergy._isOpen = false;
			}
		}
	}

	selfPlane->_HGSynergy._isOpen = false;
	selfPlane->_radarMode = RadarMode_E::HGSingle;
	selfPlane->_raderState = RadarState_E::Scan;
	selfPlane->_radar_range = 200000;
	selfPlane->_radar_hBeamWidth = 60;
	selfPlane->_radar_vBeamWidth = 60;
	selfPlane->_radar_azimuth = 0;
}

void setRadarESMSynergyMode(PlaneState_S *selfPlane)
{
	if (selfPlane == nullptr || !selfPlane->_isAlive || !selfPlane->_ESMSynergy._isUsable)
		return;

	PlaneState_S *friendPlane = getExternalPlaneStateByID(selfPlane->_ESMSynergy._friendId, selfPlane);
	if (friendPlane == nullptr || !friendPlane->_isAlive)
		return;

	selfPlane->_ESMSynergy._isOpen = true;
	selfPlane->_radarMode = RadarMode_E::RM_Normal;
	selfPlane->_raderState = RadarState_E::Scan;

	friendPlane->_radarMode = RadarMode_E::ESMSynergy;
	friendPlane->_raderState = RadarState_E::Track;
	friendPlane->_ESMSynergy._isOpen = true;
	friendPlane->_ESMSynergy._isUsable = true;
	friendPlane->_ESMSynergy._isMaster = false;
	friendPlane->_ESMSynergy._enemyId = selfPlane->_ESMSynergy._enemyId;
	friendPlane->_ESMSynergy._friendId = selfPlane->_planeID;
}

bool IsHGSynergy(PlaneState_S *selfPlane)
{
	if (selfPlane == nullptr || !selfPlane->_isAlive)
		return false;

	for (int i = 0; i < selfPlane->_friendCount; i++)
	{
		PlaneState_S *friendPlane = getExternalPlaneStateByID(selfPlane->_friendList[i], selfPlane);
		if (friendPlane == nullptr || !friendPlane->_isAlive)
			continue;

		double yaw360_1 = Covert180To360(selfPlane->_yaw);
		double yaw360_2 = Covert180To360(friendPlane->_yaw);

		if (friendPlane->_altitude < 4000 || selfPlane->_altitude < 4000)
			continue;

		if (fabs(yaw360_1 - yaw360_2) > 60) // 从10修改到30
		{
			// cout << "双机HG检查：友机" << selfPlane->_friendList[i]
			// 	 << "航向差过大（差值:" << fabs(yaw360_1 - yaw360_2)
			// 	 << "度），跳过检查" << endl;
			continue;
		}

		if (fabs(selfPlane->_pitch) > 30 || fabs(friendPlane->_pitch) > 30)
		{
			// cout << "双机HG检查：友机" << selfPlane->_friendList[i]
			// 	 << "高度不足（自身:" << selfPlane->_altitude
			// 	 << "m, 友机:" << friendPlane->_altitude << "m），跳过检查" << endl;
			continue;
		}

		if (selfPlane->_pitch != friendPlane->_pitch)
		{
			if (selfPlane->_pitch < 0 && friendPlane->_pitch < 0)
			{
				if (fabs(fabs(selfPlane->_pitch) - fabs(friendPlane->_pitch)) > 10)
				{
					// cout << "双机HG检查：友机" << selfPlane->_friendList[i]
					// 	 << "负俯仰角差过大（自身:" << selfPlane->_pitch
					// 	 << "度, 友机:" << friendPlane->_pitch << "度），跳过检查" << endl;
					continue;
				}
			}
			else
			{
				if (fabs(selfPlane->_pitch - friendPlane->_pitch) > 10)
				{
					// cout << "双机HG检查：友机" << selfPlane->_friendList[i]
					// 	 << "俯仰角差过大（自身:" << selfPlane->_pitch
					// 	 << "度, 友机:" << friendPlane->_pitch << "度），跳过检查" << endl;
					continue;
				}
			}
		}

		if (GetDistance(selfPlane->_longitude, selfPlane->_latitude,
						friendPlane->_longitude, friendPlane->_latitude) > 50000)
		{
			// cout << "双机HG检查：友机距离过远，跳过检查" << endl;
			continue;
		}

		// 没看懂,临时注释
		// if ( isRaderCapture(selfPlane->_planeID, friendPlane->_planeID) )
		//	continue;

		// if ( isRaderCapture(friendPlane->_planeID, selfPlane->_planeID) )
		//	continue;

		double radarHeight11 = selfPlane->_radar_range * tan(rad(selfPlane->_radar_vBeamWidth / 2));
		double radarHeight12 = sin(rad((selfPlane->_radar_vBeamWidth / 2) + fabs(selfPlane->_pitch))) * (sqrt(pow(selfPlane->_radar_range, 2) + pow(radarHeight11, 2)));
		radarHeight12 = selfPlane->_pitch < 0 ? -radarHeight12 : radarHeight12;
		double radarHeight13 = selfPlane->_altitude + radarHeight12;

		double radarHeight21 = friendPlane->_radar_range * tan(rad(friendPlane->_radar_vBeamWidth / 2));
		double radarHeight22 = sin(rad((friendPlane->_radar_vBeamWidth / 2) + fabs(friendPlane->_pitch))) * (sqrt(pow(friendPlane->_radar_range, 2) + pow(radarHeight21, 2)));
		radarHeight22 = friendPlane->_pitch < 0 ? -radarHeight22 : radarHeight22;
		double radarHeight23 = friendPlane->_altitude + radarHeight22;

		// // 两机的雷达覆盖高度重叠计算（差值不超过雷达高度的 30%）
		// if ((radarHeight11 * 2 * 0.3) < fabs(radarHeight13 - radarHeight23) &&
		// 	(radarHeight21 * 2 * 0.3) < fabs(radarHeight13 - radarHeight23))
		// {
		// 	// cout << "双机HG检查：雷达高度重叠少于 30%，跳过检查" << endl;

		// 	// continue;
		// }

		return true;
	}
	return false;
}

bool IsESMSynergy(PlaneState_S *selfPlane, int enemyPlaneID)
{
	if (selfPlane == nullptr || !selfPlane->_isAlive)
		return false;

	PlaneState_S *enemyPlane = getExternalPlaneStateByID(enemyPlaneID, selfPlane);
	if (enemyPlane == nullptr || !enemyPlane->_isAlive)
		return false;

	if (selfPlane->_ESMSynergy._friendId != 0)
	{
		PlaneState_S *friendPlane = getExternalPlaneStateByID(enemyPlaneID, selfPlane);
		if (friendPlane != nullptr)
			memset(&(friendPlane->_ESMSynergy), 0, sizeof(ESMSynergy_S));
	}
	memset(&(selfPlane->_ESMSynergy), 0, sizeof(ESMSynergy_S));

	double self2Enemy = GetDistance(selfPlane->_longitude, selfPlane->_latitude, enemyPlane->_longitude, enemyPlane->_latitude);
	double rSquare = pow(selfPlane->_radar_range, 2);

	for (int i = 0; i < selfPlane->_friendCount; i++)
	{
		PlaneState_S *friendPlane = getPlaneStateByID(selfPlane->_friendList[i]);
		if (friendPlane == nullptr || !friendPlane->_isAlive)
			continue;

		double friend2Enemy = GetDistance(friendPlane->_longitude, friendPlane->_latitude, enemyPlane->_longitude, enemyPlane->_latitude);
		/*if ( self2Enemy > friend2Enemy )
			continue;*/

		double r1xr2 = self2Enemy * friend2Enemy;
		/*if ( r1xr2 > rSquare * 0.8 && r1xr2 < rSquare * 1.2 )
		{*/
		selfPlane->_ESMSynergy._isOpen = false;
		selfPlane->_ESMSynergy._isUsable = true;
		selfPlane->_ESMSynergy._isMaster = true;
		selfPlane->_ESMSynergy._enemyId = enemyPlaneID;
		selfPlane->_ESMSynergy._friendId = selfPlane->_friendList[i];
		return true;
		//}
	}
	return false;
}

void execHGSynergyRadarScan(const int index)
{
	if (planeStates[index]._friendCount < 1)
		return;

#define HWGL 80
	int radarScanCount = 0;
	int radarLength = 0;
	int vAngle = 0;
	int rnum = 0;
	const Aircraft_Object_C *tarPlane = nullptr;
	planeStates[index]._raderCaptureCount = 0;

	while (radarScanCount < 2)
	{
		for (int i = 0; i < planeCount; i++)
		{
			tarPlane = &(battlefield->aircraft_list[i]);

			if (index == i || tarPlane->base_team == planeStates[index]._team || tarPlane->radar_state == RadarState_E::Close)
				continue;

			double lonf;
			double latf;
			double altf;
			double clongitude;
			double clatitude;

			if (radarScanCount == 0)
			{
				lonf = tarPlane->coordinate_longitude - planeStates[index]._longitude;
				latf = tarPlane->coordinate_latitude - planeStates[index]._latitude;
				altf = tarPlane->coordinate_altitude - planeStates[index]._altitude;
				clongitude = planeStates[index]._longitude;
				clatitude = planeStates[index]._latitude;
				radarLength = planeStates[index]._radar_range;
				vAngle = planeStates[index]._radar_vBeamWidth;
				rnum = rand() % 100 + 1;
			}
			else
			{
				lonf = tarPlane->coordinate_longitude - planeStates[index]._HGSynergy._originX;
				latf = tarPlane->coordinate_latitude - planeStates[index]._HGSynergy._originY;
				altf = tarPlane->coordinate_altitude - planeStates[index]._HGSynergy._originZ;
				clongitude = planeStates[index]._HGSynergy._originX;
				clatitude = planeStates[index]._HGSynergy._originY;
				radarLength = planeStates[index]._HGSynergy._overlapLength;
				vAngle = planeStates[index]._HGSynergy._overlapVAngle;
				rnum = -1;
			}

			double distance = sqrt(pow(fabs(lonf), 2) + pow(fabs(latf), 2));

			if (lonf == 0 && latf == 0)
			{
				if (radarScanCount == 1 || (radarScanCount == 0 && (rnum >= 0 && rnum <= HWGL)))
				{
					bool isExist = false;
					for (int rci = 0; rci < planeStates[index]._raderCaptureCount; rci++)
					{
						if (planeStates[index]._raderCapturePlanesID[planeStates[index]._raderCaptureCount] == tarPlane->Sim_id)
						{
							isExist = true;
							break;
						}
					}
					if (!isExist)
					{
						planeStates[index]._raderCapturePlanesID[planeStates[index]._raderCaptureCount] = tarPlane->Sim_id;
						planeStates[index]._raderCaptureCount++;
					}
				}
			}
			else if (GetDistance(tarPlane->coordinate_longitude, tarPlane->coordinate_latitude, clongitude, clatitude) <= radarLength)
			{
				double yaw = planeStates[index]._yaw;
				double yaw360 = yaw;
				double objAngle360;
				double objAngle;
				double yaw180to360 = Covert180To360(planeStates[index]._yaw);

				if (yaw180to360 >= 0 && yaw180to360 <= 180)
					objAngle = -90.0 + (-180.0 - angle(atan2(latf, lonf)));
				else
					objAngle = 90.0 - angle(atan2(latf, lonf));

				objAngle360 = objAngle;

				if (yaw < 0)
					yaw360 = 360 - fabs(yaw);
				if (objAngle < 0)
					objAngle360 = 360 - fabs(objAngle);

				if (planeStates[index]._radar_azimuth > 270)
					yaw360 -= 360.0 - planeStates[index]._radar_azimuth;
				else
					yaw360 += planeStates[index]._radar_azimuth;

				double rightAngle;
				double leftAngle;
				// double rightAngle = yaw360 + RADAR_HBEAMWIDTH / 2;
				// double leftAngle = yaw360 - RADAR_HBEAMWIDTH / 2;
				if (radarScanCount == 0)
				{
					rightAngle = yaw360 + planeStates[index]._radar_hBeamWidth / 2;
					leftAngle = yaw360 - planeStates[index]._radar_hBeamWidth / 2;
				}
				else
				{
					rightAngle = yaw360 + planeStates[index]._HGSynergy._overlapHAngle / 2;
					leftAngle = yaw360 - planeStates[index]._HGSynergy._overlapHAngle / 2;
				}

				if (rightAngle >= objAngle360 && leftAngle <= objAngle360)
				{
					// if ( fabs(planeStates[index]._pitch - angle(atan2(altf, distance * LatitudeToM))) <= RADAR_VBEAMWIDTH / 2 )
					if (fabs(planeStates[index]._pitch - angle(atan2(altf, distance * LatitudeToM))) <= vAngle / 2)
					{
						if (radarScanCount == 1 || (radarScanCount == 0 && (rnum >= 0 && rnum <= HWGL)))
						{
							bool isExist = false;
							for (int rci = 0; rci < planeStates[index]._raderCaptureCount; rci++)
							{
								if (planeStates[index]._raderCapturePlanesID[planeStates[index]._raderCaptureCount] == tarPlane->Sim_id)
								{
									isExist = true;
									break;
								}
							}
							if (!isExist)
							{
								planeStates[index]._raderCapturePlanesID[planeStates[index]._raderCaptureCount] = tarPlane->Sim_id;
								planeStates[index]._raderCaptureCount++;

								PlaneState_S *pTemp = getPlaneStateByID(tarPlane->Sim_id);
								if (pTemp == nullptr)
									return;
								if (pTemp->_recvRadarWarnCount == Max_Warn_Count)
									pTemp->_recvRadarWarnCount = 0;

								pTemp->_recvRadarWarnState[pTemp->_recvRadarWarnCount]._targetID = planeStates[index]._planeID;
								pTemp->_recvRadarWarnState[pTemp->_recvRadarWarnCount]._tarLongitude = planeStates[index]._longitude;
								pTemp->_recvRadarWarnState[pTemp->_recvRadarWarnCount]._tarLatitude = planeStates[index]._latitude;
								pTemp->_recvRadarWarnState[pTemp->_recvRadarWarnCount]._tarAltitude = planeStates[index]._altitude;
								pTemp->_recvRadarWarnState[pTemp->_recvRadarWarnCount]._time = battlefield->time;
								pTemp->_recvRadarWarnCount++;
							}
						}
					}
				}
			}
		}
		radarScanCount++;
	}
}

vector<TargetInfo> GetTargetInfo(PlaneState_S *selfPlane, RadarMode_E inRadarMode)
{
#define RANDVAL(ENDVAL) (rand() % (ENDVAL * 2 + 1) - ENDVAL)
	vector<TargetInfo> vct(2);
	vct.clear();

	if (RadarMode_E::HGSynergy == inRadarMode || RadarMode_E::ESMSynergy == inRadarMode)
	{
		for (int i = 0; i < selfPlane->_raderCaptureCount; i++)
		{
			TargetInfo outTargetInfo;
			memset(&outTargetInfo, 0, sizeof(TargetInfo));

			PlaneState_S *tarPlane = getPlaneStateByID(selfPlane->_raderCapturePlanesID[i]);
			if (tarPlane == nullptr)
				continue;

			outTargetInfo.tID = tarPlane->_planeID;
			outTargetInfo.infoType = 1;
			outTargetInfo.tVE = tarPlane->_velocity_east + RANDVAL(50);
			outTargetInfo.tVN = tarPlane->_velocity_north + RANDVAL(50);
			outTargetInfo.tVS = tarPlane->_velocity_downward + RANDVAL(50);
			outTargetInfo.tYaw = tarPlane->_yaw + RANDVAL(10);
			outTargetInfo.tPitch = tarPlane->_pitch + RANDVAL(10);
			outTargetInfo.tRoll = tarPlane->_roll + RANDVAL(10);
			outTargetInfo.tLongitude = tarPlane->_longitude + RANDVAL(100) / 1000.0;
			outTargetInfo.tLatitude = tarPlane->_latitude + RANDVAL(100) / 1000.0;
			outTargetInfo.tAltitutde = tarPlane->_altitude + RANDVAL(100) / 1000.0;

			outTargetInfo.tmDict = GetDistance(selfPlane->_longitude, selfPlane->_latitude, tarPlane->_longitude, tarPlane->_latitude) + RANDVAL(1000);
			outTargetInfo.tmAzi = angle(atan((tarPlane->_latitude - selfPlane->_latitude) / (tarPlane->_longitude - selfPlane->_longitude))) + RANDVAL(10);
			outTargetInfo.tmPitch = angle(atan2((tarPlane->_altitude - selfPlane->_altitude), sqrt(pow(fabs(tarPlane->_longitude - selfPlane->_longitude), 2) + pow(fabs(tarPlane->_latitude - selfPlane->_latitude), 2)) * LatitudeToM)) + RANDVAL(10);

			vct.push_back(outTargetInfo);
		}
	}
	else /*if ( RadarMode_E::HGSingle == inRadarMode  )*/
	{
		for (int i = 0; i < selfPlane->_raderCaptureCount; i++)
		{
			TargetInfo outTargetInfo;
			memset(&outTargetInfo, 0, sizeof(TargetInfo));

			PlaneState_S *tarPlane = getPlaneStateByID(selfPlane->_raderCapturePlanesID[i]);
			if (tarPlane == nullptr)
				continue;

			outTargetInfo.tID = tarPlane->_planeID;
			outTargetInfo.infoType = 2;
			outTargetInfo.tVE = tarPlane->_velocity_east;
			outTargetInfo.tVN = tarPlane->_velocity_north;
			outTargetInfo.tVS = tarPlane->_velocity_downward;
			outTargetInfo.tYaw = tarPlane->_yaw;
			outTargetInfo.tPitch = tarPlane->_pitch;
			outTargetInfo.tRoll = tarPlane->_roll;
			outTargetInfo.tLongitude = tarPlane->_longitude;
			outTargetInfo.tLatitude = tarPlane->_latitude;
			outTargetInfo.tAltitutde = tarPlane->_altitude;

			outTargetInfo.tmDict = GetDistance(selfPlane->_longitude, selfPlane->_latitude, tarPlane->_longitude, tarPlane->_latitude);
			outTargetInfo.tmAzi = angle(atan((tarPlane->_latitude - selfPlane->_latitude) / (tarPlane->_longitude - selfPlane->_longitude)));
			outTargetInfo.tmPitch = angle(atan2((tarPlane->_altitude - selfPlane->_altitude), sqrt(pow(fabs(tarPlane->_longitude - selfPlane->_longitude), 2) + pow(fabs(tarPlane->_latitude - selfPlane->_latitude), 2)) * LatitudeToM));

			vct.push_back(outTargetInfo);
		}
	}
	return vct;
}

int GetRelayGuidancePlaneID(PlaneState_S *selfPlane, int missileID)
{
	MissileState_S *msTemp = nullptr;
	for (int i = 0; i < Max_Missile_Count; i++)
	{
		if (selfPlane->_missileState[i]._missileID == missileID)
		{
			if (selfPlane->_missileState[i]._missile_live == 1)
			{
				msTemp = &(selfPlane->_missileState[i]);
				break;
			}
		}
	}

	if (msTemp == nullptr)
		return -1;

	for (int i = 0; selfPlane->_friendCount; i++)
	{
		PlaneState_S *friendPlane = getExternalPlaneStateByID(selfPlane->_friendList[i], selfPlane);
		if (friendPlane == nullptr || !friendPlane->_isAlive)
			continue;

		if (friendPlane->_radarMode != RadarMode_E::RM_Normal)
			continue;

		int planeIndex = getPlaneStateIndex(friendPlane->_planeID);
		if (planeIndex == -1)
			continue;

		double tarYaw = getLockTargetYaw(planeIndex, msTemp->_targetID, friendPlane->_radarMode);
		if (tarYaw != GETLOCKTARGETYAW_NOTFIND)
			continue;
		else
			return friendPlane->_planeID;
	}
	return -1;
}

void SetRelayGuidanceMode(PlaneState_S *selfPlane, int missileID, int friendID)
{
	PlaneState_S *friendPlane = getExternalPlaneStateByID(friendID, selfPlane);
	if (friendPlane == nullptr || !friendPlane->_isAlive)
		return;

	MissileState_S *msTemp = nullptr;
	for (int i = 0; selfPlane->_missileCount; i++)
	{
		if (selfPlane->_missileState[i]._missileID == missileID)
		{
			if (selfPlane->_missileState[i]._missile_live == 1)
			{
				msTemp = &(selfPlane->_missileState[i]);
				break;
			}
		}
	}

	if (msTemp == nullptr)
		return;

	msTemp->_ruidanceMode = GuidanceMode_E::Relay;

	setRadarNormalMode(selfPlane);

	friendPlane->_relayGuidance._missileID = missileID;
	friendPlane->_relayGuidance._planeID = selfPlane->_planeID;
	friendPlane->_relayGuidance._targetID = msTemp->_targetID;
	friendPlane->_raderState = RadarState_E::Track;
	friendPlane->_radarMode = RadarMode_E::RelayGuidance;
	friendPlane->_targetID = msTemp->_targetID;
}