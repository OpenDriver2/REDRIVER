-- premake5_psxpc.lua - psx-pc: the PC engine with the PSX content and the PSX game step
-- Invoke explicitly: premake5.exe vs2022 --file=premake5_psxpc.lua
-- See docs/psx_platform_update.md and docs/psx_inventory.md.

GAME_REGION = os.getenv("GAME_REGION") or "NTSC_VERSION"

workspace "OpenDriver1PSXPC"
	location "build_psxpc"
	configurations { "Debug", "Release" }
	platforms { "x86" }
	startproject "DriverPSXPC"

	language "C"
	characterset "MBCS"
	architecture "x86"
	symbols "On"
	staticruntime "On"

	defines { "WIN32", "_WINDOWS", "_CRT_SECURE_NO_WARNINGS", "SDL_MAIN_HANDLED", GAME_REGION }

	filter "configurations:Debug"
		defines { "_DEBUG" }
		optimize "Off"

	filter "configurations:Release"
		defines { "NDEBUG" }
		optimize "Speed"

	filter {}

project "DriverPSXPC"
	kind "WindowedApp"
	targetdir "bin_psxpc/%{cfg.buildcfg}"
	targetname "Driver"

	files {
		"psx-pc/**.c",
		"psx-pc/**.cpp",					-- eax/alstream.cpp, the music stream (stage 5)
		"psx-pc/**.h",
		"psx-pc/driver.rc",				-- the icon of Driver.exe
		"psx-pc/LANG/*",					-- the texts, copied next to the exe (game/pres.c)
		"dependency/glad/src/glad.c",		-- the OpenGL loader of D3DGlide/glide_gl.c (stage 4)
		"dependency/stb/stb_vorbis.c",		-- the Ogg files of eax/alstream.cpp (stage 5)
	}

	includedirs {
		"psx-pc",
		"dependency",
		"dependency/glideSDK/glide2x/include",	-- the Glide types of the PC engine (D3DGlide, Engine/3dfx)
		"dependency/SDL2/include",
		"dependency/openal-soft/include",
		"dependency/glad/include",
	}

	libdirs {
		"dependency/SDL2/lib/x86",
		"dependency/openal-soft/lib/x86",	-- the sound of the PC engine (eax/, stage 5)
	}

	links {
		"SDL2",
		"OpenAL32",
		"dwmapi",		-- the refreshes of the display (hosttime.c)
	}

	-- main() with no console, without SDL2main (as premake5.lua); the log is debug.log
	entrypoint "mainCRTStartup"

	linkoptions { "/SAFESEH:NO" }

	for _, dll in ipairs({ "dependency/SDL2/lib/x86/SDL2.dll", "dependency/openal-soft/lib/x86/OpenAL32.dll" }) do
		postbuildcommands {
			'{COPYFILE} "' .. path.translate(path.getabsolute(dll)) .. '" "%{cfg.buildtarget.directory}"',
		}
	end

	filter "files:psx-pc/LANG/*"
		buildmessage "%{file.name}"
		buildcommands {
			'{MKDIR} "%{cfg.buildtarget.directory}/LANG"',
			'{COPYFILE} "%{file.abspath}" "%{cfg.buildtarget.directory}/LANG/%{file.name}"',
		}
		buildoutputs { "%{cfg.buildtarget.directory}/LANG/%{file.name}" }

	filter {}
