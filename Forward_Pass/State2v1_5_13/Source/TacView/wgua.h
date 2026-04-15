#pragma once

typedef enum
{
    Invalid = -1,
    UI_Hide
} CtrlCmd;

extern "C"
{
    __declspec(dllimport) bool InitWG_S();
    __declspec(dllimport) bool InitWG_C();

    __declspec(dllimport) int  SetCtrlCmd(CtrlCmd ctrlCmd);
    __declspec(dllimport) int  GetCtrlCmd(CtrlCmd* ctrlCmd);

    __declspec(dllimport) int  SetWGData(void* data, unsigned int count);
    __declspec(dllimport) int  GetWGData(void* data, unsigned int count);

    __declspec(dllimport) int  MsgPeek();

    __declspec(dllimport) void FreeWG_S();
    __declspec(dllimport) void FreeWG_C();

    __declspec(dllimport) bool setHook();
    __declspec(dllimport) void unHook();

}