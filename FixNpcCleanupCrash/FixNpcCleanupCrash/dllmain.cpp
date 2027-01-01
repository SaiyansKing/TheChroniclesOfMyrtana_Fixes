#include "hook.h"
#include "zSTRING.h"

DWORD __fastcall Hook_GetModelNpc(DWORD oNpc)
{
    DWORD model = reinterpret_cast<DWORD(__thiscall*)(DWORD)>(0x738720)(oNpc);
    if(!model)
    {
        zSTRING_G2 defaultModel("Meatbug.mds");
        reinterpret_cast<void(__thiscall*)(DWORD, zSTRING_G2&)>(0x602680)(oNpc, defaultModel);
        model = reinterpret_cast<DWORD(__thiscall*)(DWORD)>(0x738720)(oNpc);
    }
    return model;
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID)
{
    if(reason == DLL_PROCESS_ATTACH)
    {
        DWORD baseAddr = reinterpret_cast<DWORD>(GetModuleHandleA(nullptr));
        if(*reinterpret_cast<DWORD*>(baseAddr + 0x168) == 0x3D4318 && *reinterpret_cast<DWORD*>(baseAddr + 0x3D43A0) == 0x82E108 && *reinterpret_cast<DWORD*>(baseAddr + 0x3D43CB) == 0x82E10C)
            HookCall(0x72E4D2, reinterpret_cast<DWORD>(&Hook_GetModelNpc));
    }
    return TRUE;
}
