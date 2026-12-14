#include <Windows.h>
#include <stdlib.h>
#include <print>
#include <array>
#include <vector>
#include <format>
#include <string>

#include "Utils.hpp"
#include "Gui.hpp"

std::string Username = "Yesrname";
bool Headless = false;

int main(int argc, char** argv)
{
    std::vector<std::string> Argv(argv, argv + argc);

    if (argc <= 2)
    {
        Gui::Setup();
        return 1;
    }

    if (Argv[1] == "--help" || Argv[1] == "-help")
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

    auto Processes = Utils::LaunchGame(Path, Username, Headless);
    auto& MainProcess = Processes[0];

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

    for (auto Process : Processes)
        Utils::CloseProcess(Process);

    return 0;
}
