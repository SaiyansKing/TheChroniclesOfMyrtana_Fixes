#include "hook.h"
#include "zSTRING.h"

void __fastcall dep_ConcatStrings_G1(DWORD parser, DWORD _EDX, DWORD zString)
{
    DWORD funcAddr = *reinterpret_cast<DWORD*>(zString + 0x08);
    if(funcAddr)
    {
        DWORD dwOldProtect;
        VirtualProtect(reinterpret_cast<LPVOID>(funcAddr - 1), *reinterpret_cast<DWORD*>(zString + 0x0C), PAGE_EXECUTE_READWRITE, &dwOldProtect);
    }
    reinterpret_cast<void(__fastcall*)(DWORD, DWORD, DWORD)>(0x6F7020)(parser, _EDX, zString);
}

void* __cdecl dep_malloc_G1(size_t size)
{
    DWORD dwOldProtect;
    void* newPtr = reinterpret_cast<void*(__cdecl*)(size_t)>(*reinterpret_cast<DWORD*>(0x7D02F8))(size);
    VirtualProtect(newPtr, size, PAGE_EXECUTE_READWRITE, &dwOldProtect);
    return newPtr;
}

void* __cdecl dep_calloc_G1(size_t num, size_t size)
{
    DWORD dwOldProtect;
    void* newPtr = reinterpret_cast<void*(__cdecl*)(size_t, size_t)>(*reinterpret_cast<DWORD*>(0x7D0308))(num, size);
    VirtualProtect(newPtr, num*size, PAGE_EXECUTE_READWRITE, &dwOldProtect);
    return newPtr;
}

void __fastcall dep_ConcatStrings_G2(DWORD parser, DWORD _EDX, DWORD zString)
{
    DWORD funcAddr = *reinterpret_cast<DWORD*>(zString + 0x08);
    if(funcAddr)
    {
        DWORD dwOldProtect;
        VirtualProtect(reinterpret_cast<LPVOID>(funcAddr - 1), *reinterpret_cast<DWORD*>(zString + 0x0C), PAGE_EXECUTE_READWRITE, &dwOldProtect);
    }
    reinterpret_cast<void(__fastcall*)(DWORD, DWORD, DWORD)>(0x7A09D0)(parser, _EDX, zString);
}

void* __cdecl dep_malloc_G2(size_t size)
{
    DWORD dwOldProtect;
    void* newPtr = reinterpret_cast<void*(__cdecl*)(size_t)>(*reinterpret_cast<DWORD*>(0x82E30C))(size);
    VirtualProtect(newPtr, size, PAGE_EXECUTE_READWRITE, &dwOldProtect);
    return newPtr;
}

void* __cdecl dep_calloc_G2(size_t num, size_t size)
{
    DWORD dwOldProtect;
    void* newPtr = reinterpret_cast<void*(__cdecl*)(size_t, size_t)>(*reinterpret_cast<DWORD*>(0x82E2F0))(num, size);
    VirtualProtect(newPtr, num*size, PAGE_EXECUTE_READWRITE, &dwOldProtect);
    return newPtr;
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID)
{
    if(reason == DLL_PROCESS_ATTACH)
    {
        bool DepEnabled = true;
        if(HMODULE kernelDll = GetModuleHandleA("Kernel32.dll"))
        {
            DWORD SetProcessDEPPolicy_Addr = reinterpret_cast<DWORD>(GetProcAddress(kernelDll, "SetProcessDEPPolicy"));
            DWORD GetProcessDEPPolicy_Addr = reinterpret_cast<DWORD>(GetProcAddress(kernelDll, "GetProcessDEPPolicy"));
            DWORD GetSystemDEPPolicy_Addr = reinterpret_cast<DWORD>(GetProcAddress(kernelDll, "GetSystemDEPPolicy"));
            if(SetProcessDEPPolicy_Addr && GetProcessDEPPolicy_Addr && GetSystemDEPPolicy_Addr)
            {
                DEP_SYSTEM_POLICY_TYPE systemPolicy = reinterpret_cast<DEP_SYSTEM_POLICY_TYPE(__stdcall*)(void)>(GetSystemDEPPolicy_Addr)();
                if(systemPolicy == DEPPolicyAlwaysOff)
                    DepEnabled = false;
                else if(systemPolicy == DEPPolicyOptIn || systemPolicy == DEPPolicyOptOut)
                {
                    // Set process DEP policy
                    reinterpret_cast<BOOL(__stdcall*)(DWORD)>(SetProcessDEPPolicy_Addr)(0);

                    // Get process current DEP policy
                    DWORD flags;
                    BOOL permanent;
                    BOOL res = reinterpret_cast<BOOL(__stdcall*)(HANDLE, LPDWORD, PBOOL)>(GetProcessDEPPolicy_Addr)(GetCurrentProcess(), &flags, &permanent);
                    if(res == TRUE)
                    {
                        if(flags == 0)
                            DepEnabled = false;
                        else
                            DepEnabled = true;
                    }
                    else
                        DepEnabled = true;
                }
                else
                    DepEnabled = true;
            }
        }

        // Worst case possible:
        // hook functions that is used to allocate memory by script packets and make them execution-possible
        // might make game a little slower but at least it will work
        if(DepEnabled)
        {
            DWORD baseAddr = reinterpret_cast<DWORD>(GetModuleHandleA(nullptr));
            if(*reinterpret_cast<DWORD*>(baseAddr + 0x160) == 0x37A8D8 && *reinterpret_cast<DWORD*>(baseAddr + 0x37A960) == 0x7D01E4 && *reinterpret_cast<DWORD*>(baseAddr + 0x37A98B) == 0x7D01E8)
            {
                HookCall(0x6F7EC1, reinterpret_cast<DWORD>(&dep_malloc_G1));
                HookCall(0x6528D2, reinterpret_cast<DWORD>(&dep_ConcatStrings_G1));
                HookJMP(0x75ADF0, reinterpret_cast<DWORD>(&dep_calloc_G1));
            }
            else if(*reinterpret_cast<DWORD*>(baseAddr + 0x168) == 0x3D4318 && *reinterpret_cast<DWORD*>(baseAddr + 0x3D43A0) == 0x82E108 && *reinterpret_cast<DWORD*>(baseAddr + 0x3D43CB) == 0x82E10C)
            {
                HookCall(0x7A1822, reinterpret_cast<DWORD>(&dep_malloc_G2));
                HookCall(0x6E2B32, reinterpret_cast<DWORD>(&dep_ConcatStrings_G2));
                HookJMP(0x7B44F0, reinterpret_cast<DWORD>(&dep_calloc_G2));
            }
        }
    }
    return TRUE;
}
