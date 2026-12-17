-- AI-Powered Snake build script.
-- Generate:  premake5 gmake        (makefiles go to build/)
-- Build:     make -C build config=debug   (or config=release)
-- Binaries:  bin/Debug or bin/Release

local RAYLIB = "vendor/raylib"

workspace "SnakeAI"
    startproject "SnakeGame"
    filter "system:windows"
        architecture "x86"
        -- The bundled MSVC raylib uses the release DLL runtime in both builds.
        runtime "Release"
    filter {}
    configurations { "Debug", "Release" }
    location "build"
    language "C++"
    cppdialect "C++17"
    warnings "Extra"
    targetdir "bin/%{cfg.buildcfg}"
    objdir "build/obj/%{cfg.buildcfg}/%{prj.name}"
    includedirs { "include" }

    filter "configurations:Debug"
        defines { "DEBUG" }
        symbols "On"
        optimize "Off"

    filter "configurations:Release"
        defines { "NDEBUG" }
        optimize "Speed"

    filter {}

-- Game state and pathfinding. No raylib include path on purpose.
project "SnakeCore"
    kind "StaticLib"
    files { "include/core/**.h", "src/core/**.cpp" }

-- Window, input and rendering, plus main.cpp.
project "SnakeGame"
    kind "ConsoleApp"
    files { "include/app/**.h", "src/app/**.cpp", "src/main.cpp" }
    links { "SnakeCore" }
    filter "system:windows"
        externalincludedirs { "vendor/raylib-win32/include" }
        libdirs { "vendor/raylib-win32/lib" }
        links { "raylib", "winmm", "gdi32", "opengl32", "user32", "shell32" }
    filter "system:macosx"
        externalincludedirs { RAYLIB .. "/include" }
        -- Link the static library by full path so the dylib next to it is not picked.
        linkoptions { path.getabsolute(RAYLIB .. "/lib/libraylib.a") }
        -- macOS frameworks raylib's bundled GLFW needs (QuartzCore for CAMetalLayer).
        links { "Cocoa.framework", "IOKit.framework", "CoreVideo.framework",
                "OpenGL.framework", "QuartzCore.framework" }

    filter {}

-- Plain C++ tests for SnakeCore. Exits nonzero on any failure or if no test ran.
project "SnakeTests"
    kind "ConsoleApp"
    files { "include/testing/**.h", "tests/**.cpp" }
    links { "SnakeCore" }


