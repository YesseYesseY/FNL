#pragma once

namespace Utils
{

    PROCESS_INFORMATION* LaunchProcess(const std::string& Path, const std::string& Args, DWORD CreationFlags = NULL)
    {
        STARTUPINFOA si;
        auto pi = new PROCESS_INFORMATION();

        ZeroMemory(&si, sizeof(si));
        si.cb = sizeof(si);
        ZeroMemory(pi, sizeof(pi));

        if (!CreateProcessA(
            NULL, // lpApplicationName
            const_cast<char*>((Path + ' ' + Args).c_str()), // lpCommandLine
            NULL, // lpProcessAttributes
            NULL, // lpThreadAttributes
            FALSE, // bInheritHandles
            CreationFlags, // dwCreationFlags
            NULL, // lpEnvironment
            NULL, // lpCurrentDirectory
            &si, // lpStartupInfo
            pi // lpProcessInformation
        ))
        {
            return nullptr;
        }

        std::println("Launched process. PID: {}", pi->dwProcessId);

        return pi;
    }

    void WaitForProcessExit(PROCESS_INFORMATION* pi)
    {
        WaitForSingleObject(pi->hProcess, INFINITE);
    }

    void CloseProcess(PROCESS_INFORMATION* pi)
    {
        std::println("Terminating process. PID: {}", pi->dwProcessId);
        TerminateProcess(pi->hProcess, 1);
    }

    void InjectDll(PROCESS_INFORMATION* pi, const std::string& DllPath)
    {
        if (DllPath.empty())
            return;
        auto a1 = GetModuleHandleA("kernel32.dll");
        auto a2 = GetProcAddress(a1, "LoadLibraryA");
        auto a3 = VirtualAllocEx(pi->hProcess, NULL, DllPath.length() + 1, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        auto a4 = WriteProcessMemory(pi->hProcess, a3, DllPath.data(), DllPath.length() + 1, NULL);
        auto a5 = CreateRemoteThread(pi->hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)a2, a3, 0, NULL);
        CloseHandle(a5);
    }
}