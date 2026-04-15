#pragma once

typedef enum
{
    Invalid = -1,
    UI_Hide
} CtrlCmd;


// ��ƽ̨������
#ifdef _WIN32
#define EXPORT_API __declspec(dllexport)  // Windows
#else
#define EXPORT_API __attribute__((visibility("default")))  // Linux/macOS
#endif

extern "C"
{
    EXPORT_API bool InitWG_S();
    EXPORT_API bool InitWG_C();

    EXPORT_API int  SetCtrlCmd(CtrlCmd ctrlCmd);
    EXPORT_API int  GetCtrlCmd(CtrlCmd* ctrlCmd);

    EXPORT_API int  SetWGData(void* data, unsigned int count);
    EXPORT_API int  GetWGData(void* data, unsigned int count);

    EXPORT_API int  MsgPeek();

    EXPORT_API void FreeWG_S();
    EXPORT_API void FreeWG_C();

    EXPORT_API bool setHook();
    EXPORT_API void unHook();

}