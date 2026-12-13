workspace "FNL"
    configurations { "Release" }

project "FNL"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++23"
    files {
        "Src/**.cpp",
        "Src/**.hpp",
    } 
    architecture "x64"

