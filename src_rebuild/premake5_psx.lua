-- premake5_psx.lua - Windows x86 build of the Driver 1 PSX reconstruction.
-- Invoke explicitly: premake5.exe vs2022 --file=premake5_psx.lua
-- PsyQ build for the original PlayStation uses the same psx/ sources with the
-- PSXToolchain headers/libs instead of PsyCross (see psx/PSYQ_BUILD.md).

SDL2_DIR = os.getenv("SDL2_DIR") or "dependency/SDL2"
OPENAL_DIR = os.getenv("OPENAL_DIR") or "dependency/OpenAL"
GAME_REGION = os.getenv("GAME_REGION") or "NTSC_VERSION"

-- All PsyCross graphical improvements are disabled: original PSX behaviour only.
PSYCROSS_PLAIN = {
	"USE_EXTENDED_PRIM_POINTERS=1",
	"USE_PGXP=0",
}

workspace "OpenDriver1PSX"
	location "build_psx"
	configurations { "Debug", "Release" }
	platforms { "x86" }
	startproject "DriverPSX"

	language "C++"
	characterset "MBCS"
	architecture "x86"
	symbols "On"

	defines { "WIN32", "_WINDOWS", "_CRT_SECURE_NO_WARNINGS", GAME_REGION,
		"USE_PC_FILESYSTEM=1" }
	defines(PSYCROSS_PLAIN)

	staticruntime "On"

	filter "configurations:Debug"
		defines { "_DEBUG", "COLLISION_DEBUG" }	-- [A] REDRIVER2 collision boxes (key 2)
		optimize "Off"

	filter "configurations:Release"
		defines { "NDEBUG" }
		optimize "Speed"

	filter {}

project "PsyCross"
	kind "StaticLib"
	language "C++"
	targetdir "bin_psx/%{cfg.buildcfg}"

	defines(PSYCROSS_PLAIN)

	files {
		"dependency/PsyCross/**.h",
		"dependency/PsyCross/**.c",
		"dependency/PsyCross/**.cpp",
	}

	includedirs {
		"dependency/PsyCross/include",
		"dependency/PsyCross/include/psx",
		SDL2_DIR .. "/include",
		OPENAL_DIR .. "/include",
	}

	filter "system:Windows"
		defines { "_WINDOWS" }
		links { "opengl32", "SDL2", "OpenAL32" }
		libdirs {
			SDL2_DIR .. "/lib/x86",
			OPENAL_DIR .. "/libs/Win32",
		}

project "DriverPSX"
	kind "WindowedApp"
	language "C++"
	targetdir "bin_psx/%{cfg.buildcfg}"
	targetname "Driver"

	defines(PSYCROSS_PLAIN)

	files {
		"psx/**.c",
		"psx/**.cpp",
		"psx/**.h",
		"psx/driver.rc",		-- the icon
		-- REDRIVER2-style shared headers (kept explicit so they are visible
		-- in the IDE even if the glob above is narrowed later).
		"psx/driver.h",
		"psx/platform.h",
		"psx/psyx_compat.h",
		"psx/reversing.h",
		"psx/fs.h",
		"psx/fs.c",
		-- REDRIVER2's INI reader (rxi/ini), used by the host glue.
		"psx/utils/ini.h",
		"psx/utils/ini.c",
		-- Driver 2 file names for the XM/XA players.
		"psx/sound/xaplay.c",
		"psx/sound/xmplay.c",
		"psx/sound/xmplay.h",
		"psx/sound/xmcalls.h",
		"psx/sound/xmcompat.c",
	}

	-- files left out until reviewed; their functions are stubs in psx/stubs.c (psx/excluded.txt)
	for line in io.lines("psx/excluded.txt") do
		if line ~= "" and line:sub(1, 1) ~= "#" then
			removefiles { "psx/" .. line }
		end
	end

	-- host-side main() lives in redriver2_psxpc.cpp
	entrypoint "mainCRTStartup"

	includedirs {
		"psx",
		"dependency/PsyCross/include",
		"dependency/PsyCross/include/psx",
		SDL2_DIR .. "/include",
		OPENAL_DIR .. "/include",
	}

	links { "PsyCross", "opengl32", "SDL2", "OpenAL32" }

	-- OpenAL objects are not SAFESEH-clean (GCC-built); keep the x86 link going
	linkoptions { "/SAFESEH:NO", "/MAP:DriverPSX.map" }

	filter "system:Windows"
		libdirs {
			SDL2_DIR .. "/lib/x86",
			OPENAL_DIR .. "/libs/Win32",
		}

	-- copy the runtime DLLs next to the exe post-build
	postbuildcommands {
		'{COPYFILE} "' .. path.translate(path.getabsolute(SDL2_DIR .. "/lib/x86/SDL2.dll")) .. '" "%{cfg.buildtarget.directory}"',
		'cmd /c copy /Y "' .. path.translate(path.getabsolute(OPENAL_DIR .. "/bin/Win32/soft_oal.dll")) .. '" "%{cfg.buildtarget.directory}\\OpenAL32.dll"',
	}
