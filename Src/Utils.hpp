#pragma once
#include <filesystem>

#define LAUNCH_ARGS "-AUTH_LOGIN={} -AUTH_PASSWORD=s -AUTH_TYPE=epic -nosplash -skippatchcheck -epicportal -log -epicapp=Fortnite -epicenv=Prod -epiclocale=en-us -nobe -fromfl=eac -fltoken=596573736559596573736559 -caldera=yes.eyJhY2NvdW50X2lkIjoiMTg2OGQzNzlkM2NmNDFmZDk5ZTI3YzMwODE5YmE1NjciLCJnZW5lcmF0ZWQiOjY5NDIwLCJjYWxkZXJhR3VpZCI6IjRiODY3ZWFlLTExMWUtNDNlMS1iNDVjLTczNDdmMDk0OWMwYiIsImFjUHJvdmlkZXIiOiJCYXR0bEV5ZSIsIm5vdGVzIjoiSGVsbG8hIFx1MDAzQzMiLCJmYWxsYmFjayI6ZmFsc2V9.yes"

namespace Utils
{
    PROCESS_INFORMATION* LaunchProcess(const std::string& Path, const std::string& Args, DWORD CreationFlags = NULL)
    {
        if (!std::filesystem::exists(Path))
            return nullptr;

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
        if (!pi)
            return;

        WaitForSingleObject(pi->hProcess, INFINITE);
    }

    void CloseProcess(PROCESS_INFORMATION* pi)
    {
        if (!pi)
            return;

        std::println("Terminating process. PID: {}", pi->dwProcessId);
        TerminateProcess(pi->hProcess, 1);
    }

    void InjectDll(PROCESS_INFORMATION* pi, const std::string& DllPath)
    {
        if (!pi || DllPath.empty())
            return;

        auto a1 = GetModuleHandleA("kernel32.dll");
        auto a2 = GetProcAddress(a1, "LoadLibraryA");
        auto a3 = VirtualAllocEx(pi->hProcess, NULL, DllPath.length() + 1, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
        auto a4 = WriteProcessMemory(pi->hProcess, a3, DllPath.data(), DllPath.length() + 1, NULL);
        auto a5 = CreateRemoteThread(pi->hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)a2, a3, 0, NULL);
        CloseHandle(a5);
    }

    std::vector<std::filesystem::path> ExePaths = {
        "FortniteGame/Binaries/Win64/FortniteClient-Win64-Shipping.exe",
        "FortniteGame/Binaries/Win64/FortniteLauncher.exe",
        "FortniteGame/Binaries/Win64/FortniteClient-Win64-Shipping_EAC.exe",
        "FortniteGame/Binaries/Win64/FortniteClient-Win64-Shipping_EAC_EOS.exe",
        "FortniteGame/Binaries/Win64/FortniteClient-Win64-Shipping_BE.exe",
    };

    std::vector<PROCESS_INFORMATION*> LaunchGame(const std::filesystem::path& Path, const std::string& Username, bool Headless)
    {
        std::vector<PROCESS_INFORMATION*> Ret;

        std::string Args = std::format(LAUNCH_ARGS, Username);
        if (Headless)
            Args += " -nullrhi -nosound";

        for (int i = 0; i < ExePaths.size(); i++)
            Ret.push_back(Utils::LaunchProcess((Path/ExePaths[i]).string(), Args, i == 0 ? NULL : CREATE_SUSPENDED));

        return Ret;
    }
}