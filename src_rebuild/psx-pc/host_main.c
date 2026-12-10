// [A]
/*
 * host_main.c - [A] psx-pc: the host main(): the command line, config.ini, then driver_main
 *
 * Not an original file. The command line and the [fs] dataFolder of config.ini as the psx-port
 * host main (psx/redriver2_psxpc.cpp), without PsyCross.
 * The log header of the PC version goes to debug.log first (debuglog.c).
 * TODO: psx-pc stages 3-6 - the PC window, input, sound and the rest of config.ini.
 */

#include "driver.h"
#include "utils/ini.h"
#include "shell.h"
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/tset.h"
#include "config.h"
#include "input.h"
#include "hosttime.h"
#include "saves.h"

extern int gDoRearViewMirror;		// game/mirror.c (Engine/3dfx/object.h needs pc_types.h before driver.h)

// [A]
// NOTE: the options of psx/redriver2_psxpc.cpp: -ini <file>, -motel, -mission <n>,
// -gametype <n>, -level <n>, -replay [n], -startpos <x> <z>, -unlockall; -stepdump <file> [steps]
// (stepdump.c); -nofmv: no videos (game/fmv.c); -screenshot <file> <frame> (game/system.c SwapDrawBuffers).
int main(int argc, char **argv)
{
	ini_t *config;
	const char *dataFolderStr;
	int len;
	int filter;
	int fullscreen = 0;		/* [A] [render] fullscreen */
	float farClip;
	int i;

	setvbuf(stdout, NULL, _IONBF, 0);		// for a redirected stdout, there is no console

	for (i = 1; i < argc; i++)
	{
		if (!strcmp(argv[i], "-ini") && i + 1 < argc)
		{
			strncpy(gConfigFile, argv[++i], sizeof(gConfigFile) - 1);
			gConfigFile[sizeof(gConfigFile) - 1] = '\0';
		}
		else if (!strcmp(argv[i], "-motel"))
			gStartInMotel = 1;
		else if (!strcmp(argv[i], "-nofmv"))
			gNoFMV = 1;
		else if (!strcmp(argv[i], "-mission") && i + 1 < argc)
			gStartMission = atoi(argv[++i]);
		else if (!strcmp(argv[i], "-gametype") && i + 1 < argc)
			gStartGameType = atoi(argv[++i]);
		else if (!strcmp(argv[i], "-level") && i + 1 < argc)
			gStartLevel = atoi(argv[++i]);
		else if (!strcmp(argv[i], "-replay"))
		{
			gStartReplay = 1;
			if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9')
				gStartReplay = atoi(argv[++i]);
		}
		else if (!strcmp(argv[i], "-startpos") && i + 2 < argc)
		{
			gStartPosX = atoi(argv[++i]);
			gStartPosZ = atoi(argv[++i]);
		}
		else if (!strcmp(argv[i], "-unlockall"))
			gUnlockAll = 1;
		else if (!strcmp(argv[i], "-stepdump") && i + 1 < argc)
		{
			// [A] the step check: a line per step into <file>, quit after [steps]
			strncpy(gStepDumpFile, argv[++i], sizeof(gStepDumpFile) - 1);
			if (i + 1 < argc && argv[i + 1][0] >= '0' && argv[i + 1][0] <= '9')
				gStepDumpMax = atoi(argv[++i]);
		}
		else if (!strcmp(argv[i], "-screenshot") && i + 2 < argc)
		{
			// [A] the frame shown as number <frame> into the BMP <file>
			strncpy(gScreenshotFile, argv[++i], sizeof(gScreenshotFile) - 1);
			gScreenshotFrame = atoi(argv[++i]);
		}
	}

	LogHeader();		// the PC WinMain writes it first (debuglog.c)

	// [A] the window size: 1280 x 960 (the PSX 4:3 picture at four times 320 x 240) unless the
	// config has [render] windowWidth / windowHeight (the psx-port names)
	display_width = 1280;
	display_height = 960;

	// [A] [render] bilinearFiltering (the psx-port name): the textures of the 3D primitives are
	// filtered; on by default as in the psx-port config
	filter = 1;

	// [A] [render] drawDistance: the PC's far_clip, 15000 - 45000 (F1 / F2 in the game)
	farClip = FAR_CLIP_DEFAULT;

	// [A] [render] rearViewMirror (on by default) and mirrorDrawDistance: the far clip of the
	// mirror (game/mirror.c), 15000 - 42000 (F3 / F4 in the game); the default the PC detail level
	// 2 one
	mirror_far_clip = MIRROR_FAR_CLIP_DEFAULT;

	// [A] [render] vsync (on by default): the frames follow the refreshes of the display (hosttime.c)

	// [A] the game binds of the keyboard and the game controller ([kbcontrols_game],
	// [controls_game]; the defaults without a config)
	config = ini_load(gConfigFile);
	Input_LoadConfig(config);
	Saves_LoadScores();		// [A] the high scores of SAVES\SCORES.HI (saves.c), as the PC
	if (config)
	{
		ini_sget(config, "render", "windowWidth", "%d", &display_width);
		ini_sget(config, "render", "windowHeight", "%d", &display_height);
		ini_sget(config, "render", "fullscreen", "%d", &fullscreen);	/* [A] saved with the window */
		ini_sget(config, "render", "bilinearFiltering", "%d", &filter);
		ini_sget(config, "render", "drawDistance", "%f", &farClip);
		ini_sget(config, "render", "rearViewMirror", "%d", &gDoRearViewMirror);
		ini_sget(config, "render", "mirrorDrawDistance", "%f", &mirror_far_clip);
		ini_sget(config, "render", "realTimeLights", "%d", &gRealTimeLights);
		ini_sget(config, "render", "ultraLamps", "%d", &gUltraLamps);
		ini_sget(config, "render", "playerHeadlight", "%d", &gDoPlayerHeadlight);
		ini_sget(config, "render", "vsync", "%d", &gVSync);
		LoadConfigSwitches(config);

		dataFolderStr = ini_get(config, "fs", "dataFolder");
		if (dataFolderStr && strlen(dataFolderStr) + 2 <= sizeof(gDataFolder))
		{
			strcpy(gDataFolder, dataFolderStr);
			len = (int)strlen(gDataFolder);
			if (len > 0 && gDataFolder[len - 1] != '\\')
			{
				gDataFolder[len] = '\\';
				gDataFolder[len + 1] = '\0';
			}
		}
		ini_free(config);
	}

	gBilinearFiltering = filter != 0;
	gVSync = gVSync != 0;

	// [A] far_clip within the range of the PC keys; InitEngineGlobals keeps it
	if (farClip < FAR_CLIP_MIN)
		farClip = FAR_CLIP_MIN;
	if (farClip > FAR_CLIP_MAX)
		farClip = FAR_CLIP_MAX;
	far_clip = farClip;

	if (mirror_far_clip < MIRROR_FAR_CLIP_MIN)
		mirror_far_clip = MIRROR_FAR_CLIP_MIN;
	if (mirror_far_clip > MIRROR_FAR_CLIP_MAX)
		mirror_far_clip = MIRROR_FAR_CLIP_MAX;

	// [A] the texts of the player (game/pres.c), as the PC WinMain
	gUserLanguage = DetectGameLanguage();
	InitStringMng();

	InitMemoryMap();

	// [A] psx-pc stage 4: the PC window and the OpenGL device (shell.c, gfxinit.c), the first frame
	// cleared. Without them the game runs as before, without a picture.
	// NOTE: [A] the window size is set above (the PC default is 640 x 480); the PSX screen is
	// scaled to it
	if (display_width < 320 || display_height < 240)
	{
		display_width = 1280;
		display_height = 960;
	}

	// [A] the framed window has this size (shell.c InitWindow, kept in the config on exit); the game
	// display follows the window (FollowWindowSize), wider than 4:3 the view widens and the HUD goes
	// to the sides
	gWindowWidth = display_width;
	gWindowHeight = display_height;
	gWindowed = fullscreen == 0;
	InitTextureStore();

	if (InitWindow() && InitDisplay(2))
		StartOfFrame();
	else
		printWarning("no OpenGL display: the game runs without a picture\n");

	driver_main();

	return 0;
}
