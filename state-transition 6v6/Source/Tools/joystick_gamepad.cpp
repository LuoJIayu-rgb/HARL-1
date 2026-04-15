#include "joystick_gamepad.h"
#include"interface.h"

#ifdef _WIN32

#define range_joystic 65535
#define Fire 2
#define Lock 18000
#define Open_the_radar 128

static JOYINFO_OUTPUT joyOutput;

static int lastButt_state = 0;
static int lastPOV_state = range_joystic;
/**
*   @brief          ��ʼ��ҡ�˷�����������
*   @param[in]      dwSize            ҡ����Ϣ��С
*   @param[in]      dwFlags           ҡ�˿���������
*   @retval         void
*/
void JoystickInit(JOYINFOEX* joy)
{
	if (joy->dwSize == 0)
	{
		joy->dwSize = sizeof(JOYINFOEX);
		joy->dwFlags = JOY_RETURNALL;
	}
}
/**
*   @brief          ��ȡҡ����Ϣ
*   @param[in]      pji            ҡ����ָ��
*   @retval         void
*/
bool getJoystick(JOYINFOEX* pji)
{
	UINT joyNums;
	joyNums = joyGetNumDevs();
	if (joyNums >= 1)
	{
		if (JOYERR_NOERROR == joyGetPosEx(JOYSTICKID1, pji))
		{
			return true;
		}
	}

	return false;
}
/**
*   @brief          ҡ������������ת��
*   @param[in]      type            ҡ�˿�������ת��
*   @param[in]      range_begin     ҡ����ת������
*   @param[in]      range_end       ҡ����ת������
*   @retval         void
*/
void trans(JOYINFOEX *pji, int type, double range_begin = 0, double range_end = 0)
{
     	double Xpos = pji->dwXpos;
	    double Ypos = pji->dwYpos;
		double x = range_begin + (Xpos * (range_end - range_begin) / range_joystic );
		joyOutput.dwXpos = x;
	//	cout << joyOutput.dwXpos << endl;
		double y = range_begin + (Ypos * (range_end - range_begin) / range_joystic );
		joyOutput.dwYpos = y;
	//	cout << joyOutput.dwYpos << endl;
		joyOutput.dwButtons = pji->dwButtons;
		joyOutput.dwPOV = pji->dwPOV;
		joyOutput.dwZpos = (int(pji->dwZpos)*-100/ range_joystic)+100;
		//cout << joyOutput.dwZpos << endl;
//		cout << joyOutput.dwPOV << endl;
}

int Joystick_OutPut(JOYINFOEX *pji, void* data,double dt)
{
	if (!getJoystick(pji))
		return -1;

	PlaneState_S* planes = (PlaneState_S*)data;
	trans(pji, 1, -2.5, 2.5);
	//cout << planes[0]._roll_ctrl << endl;
	if (fabs(joyOutput.dwXpos) > 0.5)
	{
		planes[0]._roll_ctrl = fabs(pow(joyOutput.dwXpos, 2)) / 8;
		planes[0]._roll += joyOutput.dwXpos;
	}
	if (fabs(joyOutput.dwYpos) > 0.5)
	{
		planes[0]._pitch_ctrl = fabs(pow(joyOutput.dwYpos, 2)) / 20;
		planes[0]._pitch += joyOutput.dwYpos;
	}
	if (lastButt_state == 0&& joyOutput.dwButtons == Open_the_radar)
	{
		planes[0]._radarState = !bool(planes[0]._radarState);
	}
	if (joyOutput.dwPOV == Lock)
	{
		planes[0]._targetID = 20010;
		planes[0]._radarState = 2;
		//cout << planes[0]._raderState << endl;
	}
	if (lastButt_state == 0 && joyOutput.dwButtons == Fire)
	{
		planes[0]._isShoot = true;
	}
	planes[0]._throttle = joyOutput.dwZpos;
	lastPOV_state = joyOutput.dwPOV;
	lastButt_state = joyOutput.dwButtons;

	return joyOutput.dwButtons;
}

		#else

		void JoystickInit(JOYINFOEX* joy)
		{
			(void)joy;
		}

		bool getJoystick(JOYINFOEX* pji)
		{
			(void)pji;
			return false;
		}

		void trans(JOYINFOEX* pji, int type, double range_begin, double range_end)
		{
			(void)pji;
			(void)type;
			(void)range_begin;
			(void)range_end;
		}

		int Joystick_OutPut(JOYINFOEX *pji, void* data, double dt)
		{
			(void)pji;
			(void)data;
			(void)dt;
			return 0;
		}

		#endif

