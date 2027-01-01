#include "hook.h"

FARPROC fakeQueryPerformance;

BOOL WINAPI FakeQueryPerformanceCounter(LARGE_INTEGER* lpPerformanceCount)
{
    int res = reinterpret_cast<int(WINAPI*)(LARGE_INTEGER*, LARGE_INTEGER*)>(fakeQueryPerformance)(lpPerformanceCount, nullptr);
    return (res == 0 ? TRUE : FALSE);
}

BOOL WINAPI DllMain(HINSTANCE hInst, DWORD reason, LPVOID)
{
    if(reason == DLL_PROCESS_ATTACH)
    {
        if(HMODULE kernel32 = GetModuleHandleA("kernel32.dll"))
        {
            if(FARPROC queryPerformance = GetProcAddress(kernel32, "QueryPerformanceCounter"))
            {
                if(HMODULE ntdll = GetModuleHandleA("ntdll.dll"))
                {
                    if(FARPROC realQueryPerformance = GetProcAddress(ntdll, "RtlQueryPerformanceCounter"))
                        HookJMP(reinterpret_cast<DWORD>(queryPerformance), reinterpret_cast<DWORD>(realQueryPerformance));
                    else if(fakeQueryPerformance = GetProcAddress(ntdll, "NtQueryPerformanceCounter"))
                        HookJMP(reinterpret_cast<DWORD>(queryPerformance), reinterpret_cast<DWORD>(&FakeQueryPerformanceCounter));
                }
            }
        }
    }
    return TRUE;
}
