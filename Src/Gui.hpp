#pragma once

// Template taken from imgui examples

#pragma comment(lib, "d3d9.lib")

#include <d3d9.h>
#include <tchar.h>
#include <filesystem>
#include <fstream>
#include <imgui.h>
#include <imgui_stdlib.h>
#include <backends/imgui_impl_dx9.h>
#include <backends/imgui_impl_win32.h>
#include <nlohmann/json.hpp>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace Gui
{
    struct LaunchConfig
    {
        std::string Name;

        double WaitTime;
        std::string ClientDll;
        std::string ServerDll;

        LaunchConfig()
            : Name("Unnamed Config")
            , WaitTime(30.0)
            , ClientDll("")
            , ServerDll("")
        {
        }

        LaunchConfig(const std::string& name)
            : Name(name)
            , WaitTime(30.0)
            , ClientDll("")
            , ServerDll("")
        {
        }

        LaunchConfig(const std::string& name, double waitTime, const std::string& clientDll, const std::string& serverDll)
            : Name(name)
            , WaitTime(waitTime)
            , ClientDll(clientDll)
            , ServerDll(serverDll)
        {
        }
    };

    struct FortniteBuild
    {
        std::string DisplayName;
        std::filesystem::path Path;
    };

    struct AppSettings
    {
        std::string BuildsPath;

        std::string RedirectPath;
        bool RedirectEnabled;

        std::string Username;

        std::vector<LaunchConfig> LaunchConfigs;
        int SelectedConfigIndex = 0;

        AppSettings()
            : BuildsPath("")
            , RedirectPath("")
            , RedirectEnabled(false)
            , Username("Yesrname")
            , LaunchConfigs({})
            , SelectedConfigIndex(-1)
        {
        }
    };

    struct RunningProcess
    {
        std::vector<PROCESS_INFORMATION*> Processes;
        bool ShouldInject;
        double TimeStarted;
        double TimeToInject;
        std::string PathToInject;
    };

    ImVec4 clear_color = ImVec4(0.45f, 0.55f, 0.60f, 0.00f);
    int WinSize[2] = {
        // 854, 480
        1280, 720
    };

    std::vector<FortniteBuild> FortniteBuilds = {
    };
    int SelectedBuildIndex = 0;
    int SelectedEditConfigIndex = -1;

    // The vector with PI* is the one holding processes for each launch, so the first index will always be the main exe
    std::vector<RunningProcess> RunningProcesses;

    AppSettings Settings;
    std::filesystem::path SettingsPath;

    void SaveSettings()
    {
        nlohmann::json SaveJson;
        SaveJson["BuildsPath"] = Settings.BuildsPath;
        SaveJson["RedirectPath"] = Settings.RedirectPath;
        SaveJson["RedirectEnabled"] = Settings.RedirectEnabled;
        SaveJson["Username"] = Settings.Username;
        SaveJson["SelectedConfigIndex"] = Settings.SelectedConfigIndex;
        for (int i = 0; i < Settings.LaunchConfigs.size(); i++)
        {
            auto& Config = Settings.LaunchConfigs[i];
            SaveJson["LaunchConfigs"][i]["Name"] = Config.Name;
            SaveJson["LaunchConfigs"][i]["WaitTime"] = Config.WaitTime;
            SaveJson["LaunchConfigs"][i]["ClientDll"] = Config.ClientDll;
            SaveJson["LaunchConfigs"][i]["ServerDll"] = Config.ServerDll;
        }

        std::ofstream SaveFile(SettingsPath);
        SaveFile << SaveJson.dump();
        SaveFile.close();
    }

    void LoadSettings()
    {
        if (!std::filesystem::exists(SettingsPath))
            return;

        std::ifstream SaveFile(SettingsPath);
        std::string SaveJsonString;
        SaveFile >> SaveJsonString;
        SaveFile.close();

        auto SaveJson = nlohmann::json::parse(SaveJsonString);
        Settings.BuildsPath = SaveJson["BuildsPath"];
        Settings.RedirectPath = SaveJson["RedirectPath"];
        Settings.RedirectEnabled = SaveJson["RedirectEnabled"];
        Settings.Username = SaveJson["Username"];
        Settings.SelectedConfigIndex = SaveJson["SelectedConfigIndex"];

        for (auto& Config : SaveJson["LaunchConfigs"])
        {
            Settings.LaunchConfigs.emplace_back(Config["Name"], Config["WaitTime"], Config["ClientDll"], Config["ServerDll"]);
        }
    }

    void LaunchGame(bool IsServer)
    {
        auto Processes = Utils::LaunchGame(FortniteBuilds[SelectedBuildIndex].Path, Settings.Username, IsServer);

        auto& MainProcess = Processes[0];
        if (Settings.RedirectEnabled)
            Utils::InjectDll(MainProcess, Settings.RedirectPath);

        bool UsingConfig = Settings.SelectedConfigIndex != -1;
        std::string DllToInject = "";
        if (UsingConfig)
            DllToInject = IsServer ? Settings.LaunchConfigs[Settings.SelectedConfigIndex].ServerDll : Settings.LaunchConfigs[Settings.SelectedConfigIndex].ClientDll;

        auto Time = ImGui::GetTime();
        RunningProcesses.emplace_back(
            Processes, 
            UsingConfig, 
            Time, 
            Time + (UsingConfig ? Settings.LaunchConfigs[Settings.SelectedConfigIndex].WaitTime : 0.0), 
            !UsingConfig ? "" : DllToInject);
    }

    void KillAllRunningProcesses()
    {
        for (int i = 0; i < RunningProcesses.size(); i++)
        {
            auto& Process = RunningProcesses[i];
            for (int j = 0; j < Process.Processes.size(); j++)
                Utils::CloseProcess(Process.Processes[j]);
        }

        RunningProcesses.clear();
    }

    void ReloadBuildsList()
    {
        FortniteBuilds.clear();
        if (Settings.BuildsPath.empty())
            return;

        for (auto const& Dir : std::filesystem::directory_iterator(Settings.BuildsPath))
            FortniteBuilds.emplace_back(Dir.path().filename().string(), Dir.path());
    }

    void RenderConfigSelection()
    {
        ImGui::Text("Running Instances: %d", RunningProcesses.size());

        bool NoProcesses = RunningProcesses.size() == 0;

        if (NoProcesses) ImGui::BeginDisabled();
        if (ImGui::Button("Kill All Instances")) KillAllRunningProcesses();
        if (NoProcesses) ImGui::EndDisabled();

        bool UsingConfig = Settings.SelectedConfigIndex != -1;
        bool ClientEmpty = UsingConfig ? Settings.LaunchConfigs[Settings.SelectedConfigIndex].ClientDll.empty() : false;
        bool ServerEmpty = UsingConfig ? Settings.LaunchConfigs[Settings.SelectedConfigIndex].ServerDll.empty() : false;

        if (ClientEmpty) ImGui::BeginDisabled();
        if (ImGui::Button("Launch Client")) LaunchGame(false);
        if (ClientEmpty) ImGui::EndDisabled();

        ImGui::SameLine();

        if (ServerEmpty) ImGui::BeginDisabled();
        if (ImGui::Button("Launch Server")) LaunchGame(true);
        if (ServerEmpty) ImGui::EndDisabled();

        ImGui::SeparatorText("Launch Configs");
        for (int i = 0; i < Settings.LaunchConfigs.size(); i++)
        {
            auto& Config = Settings.LaunchConfigs[i];

            ImGui::SetNextItemAllowOverlap();
            if (ImGui::Selectable(Config.Name.c_str(), Settings.SelectedConfigIndex == i))
                Settings.SelectedConfigIndex = Settings.SelectedConfigIndex == i ? -1 : i;

            ImGui::PushID(i);
            ImGui::SameLine(); if (ImGui::SmallButton("Edit")) SelectedEditConfigIndex = i;
            ImGui::PopID();
        }

        if (ImGui::Button("New Config"))
        {
            SelectedEditConfigIndex = Settings.LaunchConfigs.size();
            Settings.LaunchConfigs.emplace_back();
        }
    }

    void RenderEditConfig()
    {
        ImGui::SeparatorText("Editing Config");

        auto& Config = Settings.LaunchConfigs[SelectedEditConfigIndex];

        ImGui::Text("Name:");
        ImGui::SameLine(); ImGui::InputText("##ConfigName", &Config.Name);
        ImGui::Text("Wait Time (s):");
        ImGui::SameLine(); ImGui::InputDouble("##WaitTime", &Config.WaitTime);
        ImGui::Text("Client Dll:");
        ImGui::SameLine(); ImGui::InputText("##ClientDll", &Config.ClientDll);
        ImGui::Text("Server Dll:");
        ImGui::SameLine(); ImGui::InputText("##ServerDll", &Config.ServerDll);
        if (ImGui::Button("Save Config"))
            SelectedEditConfigIndex = -1;
    }

    void RenderBuilds()
    {
        ImGui::SeparatorText("Settings");

        ImGui::Text("Redirect Path:");
        ImGui::SameLine(); ImGui::InputTextWithHint("##RedirectPath", "C:/Path/To/Redirect.dll", &Settings.RedirectPath);
        ImGui::SameLine(); ImGui::Checkbox("Enabled##Redirect", &Settings.RedirectEnabled);

        ImGui::Text("Builds Path:");
        ImGui::SameLine(); ImGui::InputTextWithHint("##BuildPath", "C:/Path/To/Fortnite/Builds/", &Settings.BuildsPath);
        ImGui::SameLine();
        if (ImGui::Button("Reload Build List"))
            ReloadBuildsList();

        ImGui::Text("Username:");
        ImGui::SameLine(); ImGui::InputText("##Username", &Settings.Username);

        if (ImGui::Button("Save Settings"))
            SaveSettings();

        ImGui::SeparatorText("Builds");

        for (int i = 0; i < FortniteBuilds.size(); i++)
        {
            auto& Build = FortniteBuilds[i];

            if (ImGui::Selectable(Build.DisplayName.c_str(), SelectedBuildIndex == i))
                SelectedBuildIndex = i;
        }
    }

    void Render()
    {
        static ImGuiIO& io = ImGui::GetIO();

        for (int i = 0; i < RunningProcesses.size(); i++)
        {
            auto& Process = RunningProcesses[i];
            if (WaitForSingleObject(Process.Processes[0]->hProcess, 0) != WAIT_TIMEOUT)
            {
                for (int j = 1; j < Process.Processes.size(); j++)
                {
                    Utils::CloseProcess(Process.Processes[j]);
                }
                RunningProcesses.erase(RunningProcesses.begin() + i);
                break;
            }
            else if (Process.ShouldInject && ImGui::GetTime() >= Process.TimeToInject)
            {
                Process.ShouldInject = false;

                Utils::InjectDll(Process.Processes[0], Process.PathToInject);
            }
        }

        if (ImGui::Begin("FNL Window", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoMove))
        {
            ImGui::SetWindowSize(io.DisplaySize);
            ImGui::SetWindowPos({ 0, 0 });

            if (SelectedEditConfigIndex != -1)
            {
                RenderEditConfig();
            }
            else
            {
                ImGui::BeginChild("Configs", { ImGui::GetContentRegionAvail().x / 4, 0 }, ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);
                RenderConfigSelection();
                
                ImGui::EndChild();

                ImGui::SameLine();

                ImGui::BeginChild("Builds", { 0, 0 }, ImGuiChildFlags_Borders);
                RenderBuilds();
                ImGui::EndChild();
            }

            ImGui::End();
        }

        // ImGui::ShowDemoWindow();
    }

    static LPDIRECT3D9              g_pD3D = nullptr;
    static LPDIRECT3DDEVICE9        g_pd3dDevice = nullptr;
    static bool                     g_DeviceLost = false;
    static UINT                     g_ResizeWidth = 0, g_ResizeHeight = 0;
    static D3DPRESENT_PARAMETERS    g_d3dpp = {};

    bool CreateDeviceD3D(HWND hWnd);
    void CleanupDeviceD3D();
    void ResetDevice();
    LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

    void Setup()
    {
        char path[MAX_PATH];
        GetModuleFileNameA(NULL, path, MAX_PATH);
        SettingsPath = std::filesystem::path(path).remove_filename().concat("Settings.json");

        // FreeConsole();

        LoadSettings();
        ReloadBuildsList();

        ImGui_ImplWin32_EnableDpiAwareness();
        float main_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(::MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY));

        WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, L"FNL Gui", nullptr };
        ::RegisterClassExW(&wc);
        HWND hwnd = ::CreateWindowW(wc.lpszClassName, L"FNL Gui", WS_POPUPWINDOW | WS_CAPTION | WS_MINIMIZEBOX, 100, 100, (int)(WinSize[0] * main_scale), (int)(WinSize[1] * main_scale), nullptr, nullptr, wc.hInstance, nullptr);
        
        if (!CreateDeviceD3D(hwnd))
        {
            CleanupDeviceD3D();
            ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
            return;
        }

        ::ShowWindow(hwnd, SW_SHOWDEFAULT);
        ::UpdateWindow(hwnd);

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO(); (void)io;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

        ImGuiStyle& style = ImGui::GetStyle();
        ImGui::StyleColorsDark();
        style.FontSizeBase = 16.0f;
        style.FrameRounding = 3.0f;
        style.GrabRounding = 3.0f;

        style.ScaleAllSizes(main_scale);
        style.FontScaleDpi = main_scale;

        ImGui_ImplWin32_Init(hwnd);
        ImGui_ImplDX9_Init(g_pd3dDevice);

        bool done = false;
        while (!done)
        {
            MSG msg;
            while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
            {
                ::TranslateMessage(&msg);
                ::DispatchMessage(&msg);
                if (msg.message == WM_QUIT)
                    done = true;
            }
            if (done)
                break;

            if (g_DeviceLost)
            {
                HRESULT hr = g_pd3dDevice->TestCooperativeLevel();
                if (hr == D3DERR_DEVICELOST)
                {
                    ::Sleep(10);
                    continue;
                }
                if (hr == D3DERR_DEVICENOTRESET)
                    ResetDevice();
                g_DeviceLost = false;
            }

            if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
            {
                g_d3dpp.BackBufferWidth = g_ResizeWidth;
                g_d3dpp.BackBufferHeight = g_ResizeHeight;
                g_ResizeWidth = g_ResizeHeight = 0;
                ResetDevice();
            }

            ImGui_ImplDX9_NewFrame();
            ImGui_ImplWin32_NewFrame();
            ImGui::NewFrame();

            Render();

            ImGui::EndFrame();
            g_pd3dDevice->SetRenderState(D3DRS_ZENABLE, FALSE);
            g_pd3dDevice->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
            g_pd3dDevice->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
            D3DCOLOR clear_col_dx = D3DCOLOR_RGBA((int)(clear_color.x * clear_color.w * 255.0f), (int)(clear_color.y * clear_color.w * 255.0f), (int)(clear_color.z * clear_color.w * 255.0f), (int)(clear_color.w * 255.0f));
            g_pd3dDevice->Clear(0, nullptr, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER, clear_col_dx, 1.0f, 0);
            if (g_pd3dDevice->BeginScene() >= 0)
            {
                ImGui::Render();
                ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
                g_pd3dDevice->EndScene();
            }
            HRESULT result = g_pd3dDevice->Present(nullptr, nullptr, nullptr, nullptr);
            if (result == D3DERR_DEVICELOST)
                g_DeviceLost = true;
        }

        ImGui_ImplDX9_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();

        CleanupDeviceD3D();
        ::DestroyWindow(hwnd);
        ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

        return;
    }

    bool CreateDeviceD3D(HWND hWnd)
    {
        if ((g_pD3D = Direct3DCreate9(D3D_SDK_VERSION)) == nullptr)
            return false;

        ZeroMemory(&g_d3dpp, sizeof(g_d3dpp));
        g_d3dpp.Windowed = TRUE;
        g_d3dpp.SwapEffect = D3DSWAPEFFECT_DISCARD;
        g_d3dpp.BackBufferFormat = D3DFMT_UNKNOWN;
        g_d3dpp.EnableAutoDepthStencil = TRUE;
        g_d3dpp.AutoDepthStencilFormat = D3DFMT_D16;
        g_d3dpp.PresentationInterval = D3DPRESENT_INTERVAL_ONE;
        if (g_pD3D->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hWnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &g_d3dpp, &g_pd3dDevice) < 0)
            return false;

        return true;
    }

    void CleanupDeviceD3D()
    {
        if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
        if (g_pD3D) { g_pD3D->Release(); g_pD3D = nullptr; }
    }

    void ResetDevice()
    {
        ImGui_ImplDX9_InvalidateDeviceObjects();
        HRESULT hr = g_pd3dDevice->Reset(&g_d3dpp);
        if (hr == D3DERR_INVALIDCALL)
            IM_ASSERT(0);
        ImGui_ImplDX9_CreateDeviceObjects();
    }

    LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
            return true;

        switch (msg)
        {
        case WM_SIZE:
            if (wParam == SIZE_MINIMIZED)
                return 0;
            g_ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
            g_ResizeHeight = (UINT)HIWORD(lParam);
            return 0;
        case WM_SYSCOMMAND:
            if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
                return 0;
            break;
        case WM_DESTROY:
            ::PostQuitMessage(0);
            return 0;
        }
        return ::DefWindowProcW(hWnd, msg, wParam, lParam);
    }

}