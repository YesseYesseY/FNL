workspace "FNL"
    configurations { "Release" }

project "FNL"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++23"
    files {
        "Src/**.cpp",
        "Src/**.hpp",
        "imgui/*.cpp",
        "imgui/*.h",
        "imgui/misc/cpp/*.cpp",
        "imgui/misc/cpp/*.h",
        "imgui/backends/imgui_impl_dx9.cpp",
        "imgui/backends/imgui_impl_win32.cpp",
    }
    includedirs {
        "imgui",
        "imgui/misc/cpp",
        "json/single_include",
    }
    architecture "x64"

