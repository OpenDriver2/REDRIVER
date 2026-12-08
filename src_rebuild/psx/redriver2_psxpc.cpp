// redriver2_psxpc.cpp - glue between Driver 1 PSX and PsyCross.
// [A] Added by us; modelled on REDRIVER2's src_rebuild/redriver2_psxpc.cpp.
// The original PlayStation build has no host-side main().

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "utils/ini.h"

#ifndef PSX
#include <libcd.h>

#include "PsyX/PsyX_public.h"
#include "PsyX/PsyX_globals.h"

#include <libgte.h>
#include <SDL_scancode.h>
#endif

extern "C" int driver_main(void);
extern "C" void InitMemoryMap(void);
extern "C" int gStartInMotel;
extern "C" int gStartMission;
extern "C" int gStartGameType;
extern "C" int gStartLevel;
extern "C" int gStartReplay;
extern "C" int gStartPosX;
extern "C" int gStartPosZ;
extern "C" int gUnlockAll;
extern "C" int gNoFMV;
extern "C" char gStepDumpFile[260];	// [A] the step check (utils/stepdump.c)
extern "C" int gStepDumpMax;
extern "C" int gFastLoadingScreens;

extern "C" char gDataFolder[64];
extern "C" void StubLog(const char *name)
{
#ifndef PSX
	PsyX_Log_Info("UNIMPLEMENTED: %s\n", name);
#else
	(void)name;
#endif
}

void ParseKeyboardMappings(ini_t* config, char* section, PsyXKeyboardMapping& outMapping)
{
	// since it is configured by default
	const PsyXKeyboardMapping& defaultMapping = g_cfg_keyboardMapping;

	const char* str;

	str = ini_get(config, section, "square");
	outMapping.kc_square = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_square);

	str = ini_get(config, section, "circle");
	outMapping.kc_circle = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_circle);

	str = ini_get(config, section, "triangle");
	outMapping.kc_triangle = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_triangle);

	str = ini_get(config, section, "cross");
	outMapping.kc_cross = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_cross);

	str = ini_get(config, section, "l1");
	outMapping.kc_l1 = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_l1);

	str = ini_get(config, section, "l2");
	outMapping.kc_l2 = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_l2);

	str = ini_get(config, section, "l3");
	outMapping.kc_l3 = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_l3);

	str = ini_get(config, section, "r1");
	outMapping.kc_r1 = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_r1);

	str = ini_get(config, section, "r2");
	outMapping.kc_r2 = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_r2);

	str = ini_get(config, section, "r3");
	outMapping.kc_r3 = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_r3);

	str = ini_get(config, section, "up");
	outMapping.kc_dpad_up = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_dpad_up);

	str = ini_get(config, section, "down");
	outMapping.kc_dpad_down = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_dpad_down);

	str = ini_get(config, section, "left");
	outMapping.kc_dpad_left = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_dpad_left);

	str = ini_get(config, section, "right");
	outMapping.kc_dpad_right = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_dpad_right);

	str = ini_get(config, section, "select");
	outMapping.kc_select = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_select);

	str = ini_get(config, section, "start");
	outMapping.kc_start = PsyX_LookupKeyboardMapping(str, defaultMapping.kc_start);
}

void ParseControllerMappings(ini_t* config, char* section, PsyXControllerMapping& outMapping)
{
	const PsyXControllerMapping& defaultMapping = g_cfg_controllerMapping;

	const char* str;

	str = ini_get(config, section, "square");
	outMapping.gc_square = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_square);

	str = ini_get(config, section, "circle");
	outMapping.gc_circle = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_circle);

	str = ini_get(config, section, "triangle");
	outMapping.gc_triangle = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_triangle);

	str = ini_get(config, section, "cross");
	outMapping.gc_cross = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_cross);

	str = ini_get(config, section, "l1");
	outMapping.gc_l1 = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_l1);

	str = ini_get(config, section, "l2");
	outMapping.gc_l2 = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_l2);

	str = ini_get(config, section, "l3");
	outMapping.gc_l3 = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_l3);

	str = ini_get(config, section, "r1");
	outMapping.gc_r1 = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_r1);

	str = ini_get(config, section, "r2");
	outMapping.gc_r2 = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_r2);

	str = ini_get(config, section, "r3");
	outMapping.gc_r3 = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_r3);

	str = ini_get(config, section, "up");
	outMapping.gc_dpad_up = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_dpad_up);

	str = ini_get(config, section, "down");
	outMapping.gc_dpad_down = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_dpad_down);

	str = ini_get(config, section, "left");
	outMapping.gc_dpad_left = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_dpad_left);

	str = ini_get(config, section, "right");
	outMapping.gc_dpad_right = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_dpad_right);

	str = ini_get(config, section, "select");
	outMapping.gc_select = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_select);

	str = ini_get(config, section, "start");
	outMapping.gc_start = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_start);

	str = ini_get(config, section, "axis_left_x");
	outMapping.gc_axis_left_x = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_axis_left_x);

	str = ini_get(config, section, "axis_left_y");
	outMapping.gc_axis_left_y = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_axis_left_y);

	str = ini_get(config, section, "axis_right_x");
	outMapping.gc_axis_right_x = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_axis_right_x);

	str = ini_get(config, section, "axis_right_y");
	outMapping.gc_axis_right_y = PsyX_LookupGameControllerMapping(str, defaultMapping.gc_axis_right_y);
}

PsyXKeyboardMapping g_kbGameMappings = { 0x123 };
PsyXKeyboardMapping g_kbMenuMappings = { 0x456 };

PsyXControllerMapping g_gcGameMappings = { 0x321 };
PsyXControllerMapping g_gcMenuMappings = { 0x654 };

// called by ReadInput (game/pad.c) every frame: menu mapping in the frontend, the flat and the pause menu
extern "C" void SwitchMappings(int menu)
{
	if(menu)
	{
		g_cfg_keyboardMapping = g_kbMenuMappings;
		g_cfg_controllerMapping = g_gcMenuMappings;
	}
	else
	{
		g_cfg_keyboardMapping = g_kbGameMappings;
		g_cfg_controllerMapping = g_gcGameMappings;
	}
}

#ifndef PSX
// [A] REDRIVER2 debug keys and free camera (utils/debugoverlay.c)
extern "C" int g_FreeCameraEnabled;
extern "C" int g_FreeCameraControls;
extern "C" SVECTOR g_FreeCameraRotation;
extern "C" int gShowCollisionDebug;
extern "C" int FastForward;
extern "C" int CameraCar;
extern "C" void Debug_PrintPosition(void);

// [A]
void FreeCameraMouseHandler(int x, int y, int dx, int dy)
{
	PsyX_SetCursorRelative(g_FreeCameraEnabled);
	if (g_FreeCameraEnabled)
	{
		int width, height;
		PsyX_GetScreenSize(&width, &height);

		PsyX_SetCursorPosition(width / 2, height / 2);

		g_FreeCameraRotation.vy -= dx;
		g_FreeCameraRotation.vx += dy;
	}
}

// [A]
// W/S/A/D fly the free camera, F7 switches it
void FreeCameraKeyboardHandler(int nKey, char down)
{
	if (g_FreeCameraEnabled)
	{
		int bit = 0;

		if (nKey == SDL_SCANCODE_W)
			bit = 0x1;
		else if (nKey == SDL_SCANCODE_S)
			bit = 0x2;
		else if (nKey == SDL_SCANCODE_A)
			bit = 0x4;
		else if (nKey == SDL_SCANCODE_D)
			bit = 0x8;

		if (down)
			g_FreeCameraControls |= bit;
		else
			g_FreeCameraControls &= ~bit;
	}

	if (!down)
		return;

	if (nKey == SDL_SCANCODE_F7)
	{
		g_FreeCameraEnabled ^= 1;
		g_FreeCameraControls = 0;
		PsyX_Log_Info("Free camera: %s\n", g_FreeCameraEnabled ? "ON" : "OFF");
	}
}

#ifdef _DEBUG
// [A]
// 1 - positions to the log, 2 - collision boxes, Backspace - replay fast forward,
// PageUp/PageDown - the car of the in-car cameras
void GameDebugKeys(int nKey, char down)
{
	FreeCameraKeyboardHandler(nKey, down);

	if (!down)
		return;

	if (nKey == SDL_SCANCODE_1)
	{
		Debug_PrintPosition();
	}
	else if (nKey == SDL_SCANCODE_2)
	{
		// NOTE: REDRIVER2 has modes 1..4; only 1 (car vs building boxes) exists here
		gShowCollisionDebug ^= 1;
		PsyX_Log_Info("Collision debug: %d\n", gShowCollisionDebug);
	}
	else if (nKey == SDL_SCANCODE_BACKSPACE)
	{
		FastForward = 1;
	}
	else if (nKey == SDL_SCANCODE_PAGEUP)
	{
		if (CameraCar < 25)
			CameraCar++;
		PsyX_Log_Info("Car on camera: %d\n", CameraCar);
	}
	else if (nKey == SDL_SCANCODE_PAGEDOWN)
	{
		if (CameraCar > 0)
			CameraCar--;
		PsyX_Log_Info("Car on camera: %d\n", CameraCar);
	}
}
#endif
#endif

int main(int argc, char** argv)
{
	ini_t* config;

	const char* configFilename = "config.ini";
	const char* cdImageFileName = NULL;

	for (int i = 1; i < argc; i++)
	{
		if (!strcmp(argv[i], "-ini"))
		{
			i++;
			configFilename = argv[i];
		}
		else if(!strcmp(argv[i], "-cdimage"))
		{
			i++;
			cdImageFileName = argv[i];
		}
		else if (!strcmp(argv[i], "-motel"))
		{
			// [A] start straight in the motel room (DoFlat), for testing
			gStartInMotel = 1;
		}
		else if (!strcmp(argv[i], "-mission") && i + 1 < argc)
		{
			// [A] REDRIVER2: start straight in this mission (Take a Ride is 120..126)
			gStartMission = atoi(argv[++i]);
		}
		else if (!strcmp(argv[i], "-gametype") && i + 1 < argc)
		{
			// [A] REDRIVER2: the game type for -mission
			gStartGameType = atoi(argv[++i]);
		}
		else if (!strcmp(argv[i], "-level") && i + 1 < argc)
		{
			// [A] the level for -mission
			gStartLevel = atoi(argv[++i]);
		}
		else if (!strcmp(argv[i], "-replay"))
		{
			// [A] REDRIVER2 -replay: play attract replay [n] (1..4, REPLAYS\ATTRACTn.R), 1 by default
			gStartReplay = 1;
			if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9')
				gStartReplay = atoi(argv[++i]);
		}
		else if (!strcmp(argv[i], "-startpos") && i + 2 < argc)
		{
			// [A] REDRIVER2: the player start position <x> <z>
			gStartPosX = atoi(argv[++i]);
			gStartPosZ = atoi(argv[++i]);
		}
		else if (!strcmp(argv[i], "-unlockall"))
		{
			// [A] REDRIVER2 unlockAll: all cities and cheats open
			gUnlockAll = 1;
		}
		else if (!strcmp(argv[i], "-nofmv"))
		{
			// [A] no videos
			gNoFMV = 1;
		}
		else if (!strcmp(argv[i], "-stepdump") && i + 1 < argc)
		{
			// [A] the step check against psx-pc: a line per step into <file>, quit after [steps]
			strncpy(gStepDumpFile, argv[++i], sizeof(gStepDumpFile) - 1);
			if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9')
				gStepDumpMax = atoi(argv[++i]);
		}
	}

	config = ini_load(configFilename);

	int windowWidth = 800;
	int windowHeight = 600;
	int screenWidth = -1;
	int screenHeight = -1;
	int fullScreen = 0;

	if (config)
	{
		const char* dataFolderStr = ini_get(config, "fs", "dataFolder");

		if(!cdImageFileName)
			cdImageFileName = ini_get(config, "cdfs", "image");

		// configure Psy-X pads
		ini_sget(config, "pad", "pad1device", "%d", &g_cfg_controllerToSlotMapping[0]);
		ini_sget(config, "pad", "pad2device", "%d", &g_cfg_controllerToSlotMapping[1]);

		// configure Psy-X renderer
		ini_sget(config, "render", "windowWidth", "%d", &windowWidth);
		ini_sget(config, "render", "windowHeight", "%d", &windowHeight);

		ini_sget(config, "render", "screenWidth", "%d", &screenWidth);
		ini_sget(config, "render", "screenHeight", "%d", &screenHeight);

		ini_sget(config, "render", "fullscreen", "%d", &fullScreen);
		ini_sget(config, "render", "vsync", "%d", &g_cfg_swapInterval);
		ini_sget(config, "render", "pgxpTextureMapping", "%d", &g_cfg_pgxpTextureCorrection);
		ini_sget(config, "render", "pgxpZbuffer", "%d", &g_cfg_pgxpZBuffer);
		ini_sget(config, "render", "bilinearFiltering", "%d", &g_cfg_bilinearFiltering);

		// [A] REDRIVER2: fast loading screens and fades
		ini_sget(config, "game", "fastLoadingScreens", "%d", &gFastLoadingScreens);

		if (dataFolderStr)
		{
			strcpy(gDataFolder, dataFolderStr);

			int len = strlen(gDataFolder);
			if (gDataFolder[len - 1] != '\\')
			{
				gDataFolder[len] = '\\';
				gDataFolder[len + 1] = '\0';
			}
		}
	}

#ifndef PSX
	// [A] REDRIVER2 debug keys; the release build has only the free camera
#ifdef _DEBUG
	g_dbg_gameDebugKeys = GameDebugKeys;
#else
	g_dbg_gameDebugKeys = FreeCameraKeyboardHandler;
#endif
	g_dbg_gameDebugMouse = FreeCameraMouseHandler;
#endif

	PsyX_Initialise("DRIVER", fullScreen ? screenWidth : windowWidth, fullScreen ? screenHeight : windowHeight, fullScreen);

	// configure Psy-X CD image reader
	if (cdImageFileName)
		PsyX_CDFS_Init(cdImageFileName, 0, 0);
	else
		PsyX_CDFS_Init_Folder("\\DRIVER\\", gDataFolder);	// the XA and STR files

	if (config)
	{
		ParseKeyboardMappings(config, "kbcontrols_game", g_kbGameMappings);
		ParseKeyboardMappings(config, "kbcontrols_menu", g_kbMenuMappings);

		ParseControllerMappings(config, "controls_game", g_gcGameMappings);
		ParseControllerMappings(config, "controls_menu", g_gcMenuMappings);

		ini_free(config);
	}

	// start with menu mapping
	SwitchMappings(1);

	InitMemoryMap();
	driver_main();

	PsyX_Shutdown();

	return 0;
}
