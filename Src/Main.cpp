#include <Windows.h>
#include <stdlib.h>
#include <print>
#include <array>
#include <vector>
#include <format>
#include <string>

#include "Utils.hpp"

#define LAUNCH_ARGS "-AUTH_LOGIN={} -AUTH_PASSWORD=s -AUTH_TYPE=epic -nosplash -skippatchcheck -epicportal -log -epicapp=Fortnite -epicenv=Prod -epiclocale=en-us -nobe -fromfl=eac -fltoken=596573736559596573736559 -caldera=yes.eyJhY2NvdW50X2lkIjoiMTg2OGQzNzlkM2NmNDFmZDk5ZTI3YzMwODE5YmE1NjciLCJnZW5lcmF0ZWQiOjY5NDIwLCJjYWxkZXJhR3VpZCI6IjRiODY3ZWFlLTExMWUtNDNlMS1iNDVjLTczNDdmMDk0OWMwYiIsImFjUHJvdmlkZXIiOiJCYXR0bEV5ZSIsIm5vdGVzIjoiSGVsbG8hIFx1MDAzQzMiLCJmYWxsYmFjayI6ZmFsc2V9.yes"

std::string Username = "Yesrname";
bool Headless = false;

int main(int argc, char** argv)
{
    std::vector<std::string> Argv(argv, argv + argc);

    if (argc <= 2 || Argv[1] == "--help" || Argv[1] == "-help")
    {
        std::println(
            "Usage: {} [Path/To/Folder/With/FortniteGame] (Actions)\n"
            "Actions:\n"
            "    -wNumberToWait // Wait for x milliseconds\n"
            "    -iPathToDll // Inject dll\n"
            "    -uUsername // Change the username\n"
            "    -h // Headless mode"
            , argv[0]);
        return 1;
    }

    std::string Path = Argv[1];

    if (!Path.ends_with('/') || !Path.ends_with('\\'))
        Path += '/';

    for (auto& Arg : Argv)
    {
        if (Arg.starts_with("-u"))
            Username = Arg.substr(2);
        else if (Arg == "-h")
            Headless = true;
    }

    std::string Args = std::format(LAUNCH_ARGS, Username);

    std::vector<PROCESS_INFORMATION*> ExtraProcesses;
    ExtraProcesses.push_back(Utils::LaunchProcess(Path + "FortniteGame/Binaries/Win64/FortniteClient-Win64-Shipping_EAC.exe", Args, CREATE_SUSPENDED));
    ExtraProcesses.push_back(Utils::LaunchProcess(Path + "FortniteGame/Binaries/Win64/FortniteClient-Win64-Shipping_BE.exe", Args, CREATE_SUSPENDED));
    ExtraProcesses.push_back(Utils::LaunchProcess(Path + "FortniteGame/Binaries/Win64/FortniteLauncher.exe", Args, CREATE_SUSPENDED));
    auto MainProcess = Utils::LaunchProcess(Path + "FortniteGame/Binaries/Win64/FortniteClient-Win64-Shipping.exe", Args);

    for (auto& Arg : Argv)
    {
        if (Arg.starts_with("-w"))
        {
            int WaitNum = std::stoi(Arg.substr(2));
            std::println("Sleeping for {}ms", WaitNum);
            Sleep(WaitNum);
        }
        else if (Arg.starts_with("-i"))
        {
            auto DllPath = Arg.substr(2);
            std::println("Injecting {}", DllPath);
            Utils::InjectDll(MainProcess, DllPath);
        }
    }

    Utils::WaitForProcessExit(MainProcess);

    for (auto Extra : ExtraProcesses)
        Utils::CloseProcess(Extra);

    return 0;
}
