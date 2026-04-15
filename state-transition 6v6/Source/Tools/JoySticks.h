#pragma once

#include <iostream>

using namespace std;

enum
{
	ERROR_INITIALIZE = 100,
	ERROR_NO_DEVICE = 101,
	ERROR_SET_JOYSTICK = 102,
	ERROR_CANT_GET_CAPABILITIES = 103,
	ERROR_ENUM_OBJECTS = 104
};

#ifdef _WIN32

#pragma comment(lib, "dinput8.lib")
#pragma comment(lib, "dxguid.lib")
#include <dinput.h>

class UJoysticks
{
public:
	~UJoysticks(void);
public:
	void displayDeviceName();
	int Init(int joyNumIn = 0, LONG nMin = -1000, LONG nMax = 1000);
	HRESULT getState(DIJOYSTATE* js);
	static BOOL CALLBACK enumCallback(const DIDEVICEINSTANCE* instance, VOID* context);
	static BOOL CALLBACK enumAxesCallback(const DIDEVICEOBJECTINSTANCE* instance, VOID* context);

private:
	LPDIRECTINPUT8 DirectInput;
	LPDIRECTINPUTDEVICE8 GamePad;
	DIDEVCAPS device_capabilities;
	LONG Min;
	LONG Max;
	int JoyNum;
};

#else

class UJoysticks
{
public:
	~UJoysticks(void) {}
	void displayDeviceName() {}
	int Init(int joyNumIn = 0, long nMin = -1000, long nMax = 1000)
	{
		(void)joyNumIn;
		(void)nMin;
		(void)nMax;
		return 0;
	}
	int getState(void* js)
	{
		(void)js;
		return 0;
	}
};

#endif
