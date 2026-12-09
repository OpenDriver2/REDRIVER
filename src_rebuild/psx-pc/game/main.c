#include "driver.h"
/* IDA folder: GAME\MAIN.C, addresses 0x22344-0x26040, plus nullsub_5 at 0x6C8CC.
   Driver 1 PSX - level lumps, simulation step, frame render, startup and game variables.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <stdlib.h>

#include "../dr_types.h"
#include "../hosttime.h"		/* [A] psx-pc: WaitFrame for VSync(0) in DrawGame */
#include "config.h"				/* [A] psx-pc: gDrawLensFlare */
#include "game/draw2d.h"		/* [A] psx-pc: D2_SetHud */
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */
// [A] psx-pc: #include "../utils/debugoverlay.h" - not in psx-pc (the PsyCross host build only)

#define STEPSIM_STACK_SCRATCH	1000	/* StepSim runs the simulation with the stack in the scratchpad (0x3E8) */

/* Data in address order. HitLeadCar (0x97088) is defined in mission/dms.c too. */
int gFirstFrontendLoad = 1;				/* 0x967C0 */
int gTrainingLessonPassed;				/* 0x967CC */
int gShowMap;							/* 0x967E8 */
int gPlayerCopCar;						/* 0x96840 */
int gPlayerDrove;						/* 0x96848 */
int pauseflag;							/* 0x9687C */
unsigned char gHideHud;					/* 0x96896 */
int gPlayerUpsideDown;					/* 0x96920 */
int gSirenSoundTimer = 0;				/* 0x96FE4 */
int num_active_cars;					/* 0x97030 */
static unsigned int t0_18;				/* 0x9705C, static of StepSim */
static char t1_19;						/* 0x97060, static of StepSim */
static char t2_20;						/* 0x97061, static of StepSim */
static void *oldsp_21;					/* 0x97064, static of StepSim */
int gHudEnabled;						/* 0x97074 */
int car_models_lump;					/* 0x97078 */
int gPlayerSirenOn;						/* 0x97080 */
int saved_counter;						/* 0x97084 */
int HitLeadCar;							/* 0x97088 */
char *mallocptr;						/* 0x97098 */
int game_over;							/* 0x9709C */
char gPlayerSteer;						/* 0x970A0 */
int gLoadedOverlay;						/* 0x970A4 */
int gLoadedMotionCapture;				/* 0x970D0 */
int CameraCnt;							/* 0x970D8 */
int scr_z;								/* 0x970E4 */
int gDoCrates;							/* 0x970EC */
char *palette_lump;						/* 0x970F0 */
unsigned int gPlayerPad;				/* 0x970F4 */
int gBobIndex;							/* 0x970FC */
char *map_lump;							/* 0x97114 */
int DawnCount;							/* 0x97118 */
int saved_leadcar_pos;					/* 0x9711C */
unsigned short controller_bits;			/* 0x97124 */
int SpoolLumpOffset;					/* 0x9722C */
int dword_9743C;						/* 0x9743C, only written (InitGameVariables) */
int FrameCnt;							/* 0x97534 */
char *texturename_buffer;				/* 0x97568 */
char *modelname_buffer;					/* 0x975A8 */
int *ReplayParameterPtr;				/* 0x97668 */
SEATED_PEDESTRIANS *seated_pedestrian;	/* 0x976CC */
int gDoDusk;							/* 0x977A4 */
int gDoDawn;							/* 0x977A8 */
IVECTOR leadcar_pos;						/* 0xA1AF0 */

// [0x22344] [D]
void ProcessLumps(char *lump_ptr)
{
	int num_lumps = *(int *)lump_ptr;
	char *lump = lump_ptr + 4;
	int i;

	for (i = 0; i < num_lumps; ++i)
	{
		int type = *(int *)lump;
		int size = *(int *)(lump + 4);
		SEATED_PEDESTRIANS *data;

		lump += 8;							/* the data follows the type and the size */
		data = (SEATED_PEDESTRIANS *)lump;

		switch (type)
		{
		case 1:
			ProcessMDSLump(&data->x);
			if (gInMotel == 0)
				ProcessCarModelLump(car_models_lump);
			InitModelNames();
			SetUpEvents(GameLevel, 1);
			break;
		case 2:
			map_lump = (char *)data;
			break;
		case 5:
			texturename_buffer = (char *)data;
			break;
		case 7:
			NewProcessRoadMapLump(&RoadMapWidth, (char *)data);
			break;
		case 8:
			ProcessRoadsLump((char *)data);
			break;
		case 9:
			ProcessJunctionsLump((char *)data);
			break;
		case 10:
			ProcessSurfaceLump((char *)data);
			break;
		case 12:
			modelname_buffer = (char *)data;
			break;
		case 16:
			ProcessRoadBoundsLump((char *)data);
			break;
		case 17:
			ProcessJuncBoundsLump((char *)data);
			break;
		case 20:
			ProcessSubDivisionLump((char *)data);
			break;
		case 21:
			ProcessLowDetailTable((unsigned short *)data);
			break;
		case 22:
			ProcessMotionLump((char *)data, size);
			gLoadedMotionCapture = 1;
			break;
		case 24:
			ProcessOverlayLump((char *)data, size);
			gLoadedOverlay = 1;
			break;
		case 25:
			palette_lump = (char *)data;
			break;
		case 26:
			ProcessSpoolInfoLump((SXYPAIR *)data);
			ProcessMapLump(map_lump);
			break;
		case 28:
			car_models_lump = (int)data;
			break;
		case 33:
			ProcessChairLump(data);
			break;
		case 34:
			ProcessTextureInfo((TP *)data);
			break;
		default:
			break;
		}

		lump += (size + 3) & 0xFFFFFFFC;
	}
}

// [0x2258c] [D] [A]
// NOTE: [A] with USE_PC_FILESYSTEM the level file name is set first for loadsectorsPC, as
// REDRIVER2 does.
void LoadGameLevel(void)
{
	int sector;
	int nsectors;
	char *lump_ptr;

	seated_pedestrian = 0;
	ReportMode(0);

#if USE_PC_FILESYSTEM
	// [A] REDRIVER2: loadsectorsPC reads the sectors from this file
	{
		FILE *levFp;

		sprintf(g_CurrentLevelFileName, "%s%s", gDataFolder, LevelFiles[GameLevel]);
		FS_FixPathSlashes(g_CurrentLevelFileName);

		levFp = fopen(g_CurrentLevelFileName, "rb");
		if ( levFp )
			fclose(levFp);
		else
			g_CurrentLevelFileName[0] = 0;
	}
#endif

	sector = citylumps[GameLevel][0].x / CDSECTOR_SIZE;
	nsectors = citylumps[GameLevel][0].y / CDSECTOR_SIZE;
	loadsectors(_primTab1, sector, nsectors);
	sector += nsectors;					/* LoadPermanentTPages receives the advanced sector */
	ProcessLumps(&_primTab1[8]);
	LoadPermanentTPages(&sector);

	lump_ptr = mallocptr;
	sector = citylumps[GameLevel][2].x / CDSECTOR_SIZE;
	nsectors = citylumps[GameLevel][2].y / CDSECTOR_SIZE;
	mallocptr += CDSECTOR_SIZE * nsectors;
	loadsectors(lump_ptr, sector, nsectors);
	ProcessLumps(lump_ptr + 8);

	SpoolLumpOffset = citylumps[GameLevel][3].x;
	if (gInMotel == 0)
	{
		Init_Reflection_Mapping();
		InitDebrisNames();
		InitShadow();
		InitTextureNames();
	}
	ReportMode(1);
}

// [0x230b0] [D] [A]
// NOTE: psx-pc: the PSX stack calls (SetSp / GetSp) are left out.
// NOTE: [A] the host build calls StepDump at the end (-stepdump).
void StepSim(void)
{
	CAR_DATA *cp;

	if (gDoDawn || gDoDusk)
		++DawnCount;
	MoveSmashable_object();
	animate_garage_door();
	StepEvents(GameLevel);
	num_active_cars = 0;
	if (NoPlayerControl && *ReplayParameterPtr - 2 < CameraCnt)
		pauseflag = 1;

	// [A] psx-pc: oldsp = SetSp(&scratchpad.raw[1000]) left out - the PSX moves the stack into the scratchpad

	if (NoPlayerControl)
	{
		cjpPlay(PlayerCar, &t0_18, &t1_19, &t2_20);
		gPlayerPad = t0_18;
		ProcessCarPad(PlayerCar, t0_18, t1_19, t2_20);
		StepCarPhysics(&car_data[PlayerCar], 1);
	}
	else if (!gTrainingDemo)
	{
		gPlayerDrove = 1;
		/* NOTE: Hex-Rays writes + 0x80; the assembly subtracts 0x80 and stores a
		   signed byte, which is the same 8-bit value. */
		t1_19 = (char)(Pads[0].analog - 0x80);
		t0_18 = controller_bits;
		gPlayerPad = controller_bits;
		t2_20 = Pads[0].type & 2;
		if (gStopPadReads)
		{
			t0_18 = CAR_PAD_BRAKE;
			if (car_data[0].wheel_speed <= 0x9000)
				t0_18 = CAR_PAD_HANDBRAKE;
			t1_19 = 0;
			t2_20 = 1;
		}
		cjpRecord(PlayerCar != 0, &t0_18, &t1_19, &t2_20);
		ProcessCarPad(PlayerCar, t0_18, t1_19, t2_20);
		StepCarPhysics(&car_data[PlayerCar], 1);
	}

	if (ReplayMode == 3 || ReplayMode == 8)
	{
		CAR_PAD chasePad;
		char chaseSteer;
		char chaseType;

		cjpPlay(1, &t0_18, &t1_19, &t2_20);
		gPlayerPad = t0_18;
		gPlayerSteer = t1_19;
		if ((!gTrainingDemo && gStopPadReads && CameraCnt >= 101)
			|| HitLeadCar
			|| *ReplayParameterPtr < CameraCnt)
		{
			chasePad = CAR_PAD_HANDBRAKE;
			chaseSteer = 0;
			chaseType = 1;
		}
		else
		{
			chasePad = t0_18;
			chaseSteer = t1_19;
			chaseType = t2_20;
		}
		ProcessCarPad(23, chasePad, chaseSteer, chaseType);
		StepCarPhysics(&car_data[23], 1);
	}

	if (GameLevel == 6 || GameLevel == 2)
	{
		ControlCars();
		CopsAllowed = 0;
		ControlCops();
	}
	else if (game_over == 0)
	{
		ControlAI();
		ControlCops();
		if (gLoadedMotionCapture)
			HandlePedestrians();
	}

	GlobalTimeStep();
	if (gDoCrates)
		ControlCrate();
	DoScenaryCollisions();
	if (GameLevel != 6 && GameLevel != 2)
		CheckPlayerMiscFelonies();
	ROADS_ControlTrafficLights();
	// [A] psx-pc: SetSp(oldsp) left out
	++CameraCnt;

	if (car_data[0].where.m[1][1] >= 100)
		gPlayerUpsideDown = 0;
	else if (++gPlayerUpsideDown >= 181)
		car_data[0].totalDamage = MaxPlayerDamage + 100;

	gBobIndex = (gBobIndex + 60) & 0xFFF;
	if (gPlayerSirenOn && gSirenSoundTimer == 0)
	{
		if (!gPlayerCopCar)
			Start3DTrackingSound(4, 0, 8, &car_data[0].location, &car_data[0].velocity.vx);
		gSirenSoundTimer = 11;
	}

	HandlePadVibration();
	SoundTasks();
	CheckCarEffects(0);
	SwirlLeaves(0);
	if (ReplayMode == 6 || ReplayMode == 3 || (unsigned int)(ReplayMode - 7) < 2)
	{
		CheckOtherCarEffects(23);
		SwirlLeaves(23);
	}

	if (gStopPadReads == 1 && TheRecordingCar != 0 && !gTrainingDemo
		&& CurrentGameMode == 5 && ++saved_counter >= 21 && saved_leadcar_pos == 0)
	{
		saved_leadcar_pos = gStopPadReads;
		cp = &car_data[TheRecordingCar];
		leadcar_pos.vx = cp->location.vx;
		leadcar_pos.vy = cp->location.vy;
		leadcar_pos.vz = cp->location.vz;
		leadcar_pos.pad = cp->location.pad;
	}

	StepDump();		// [A] the step check (stepdump.c)
}

// [0x244B0] [D]
// NOTE: empty; StartOfMotelFrame calls it after DrawMap. IDB name kept. It lies in the main
// executable, so not in FLAT.C; GAME/MAIN.C is a guess.
void nullsub_12(void)
{
}

#define SPLASH_FRAMES		250		/* VSyncs each splash screen (CPRIGHT, GT, REF) stays */

// [A]
// NOTE: [A] waits SPLASH_FRAMES VSyncs as the original does, but a new press of cross ends
// the wait, as REDRIVER2's ShowHiresScreens does.
static void WaitSplashScreen(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int i;
	unsigned short held;

	ReadControllers();
	held = Pads[0].mapped;

	for (i = 0; i < SPLASH_FRAMES; i++)
	{
		VSync(0);
		ReadControllers();

		if ((Pads[0].mapped & ~held) & MPAD_CROSS)
			break;

		held = Pads[0].mapped;
	}
#endif
}

// [A] set by "-motel" on the command line (host_main.c): start straight in the motel room
int gStartInMotel = 0;

// [A] set by "-mission", "-gametype", "-level" on the command line (host_main.c):
// start straight in that mission, as REDRIVER2 -mission does
int gStartMission = -1;
int gStartGameType = -1;
int gStartLevel = -1;

// [A] set by "-replay [n]" (host_main.c): play attract replay n, as REDRIVER2 -replay
// plays a replay file (0: not set)
int gStartReplay = 0;

// [A] temporary: 1 skips the splash screens (CPRIGHT, GT, REF) for the step check runs
// NOTE: temporary, for testing; set back to 0 or remove.
#define TEMP_SKIP_SPLASH	1

#define NUM_ATTRACT_REPLAYS	4	/* REPLAYS\ATTRACT1..4.R: the demo replays of the frontend (GT_DEMO 1..4) */

// [A] set by "-startpos <x> <z>" (host_main.c): the player start position, as REDRIVER2
int gStartPosX = 0;
int gStartPosZ = 0;
int gDisplayPosition = 0;	/* [A] pause.c Debug Options */

// [A] set by "-unlockall" (host_main.c): all cities and cheats open, as REDRIVER2 unlockAll
int gUnlockAll = 0;

#define CHEAT_OPEN			-2		/* CheatCodes[i][0] of an open cheat */

// [A] the level of each Take a Ride mission (120..127), as the city menu sets it (takearide.c); 127 is
// Newcastle (cheats.c)
static int takearide_levels[8] = { 0, 0, 1, 1, 3, 5, 5, 7 };

// [0x2452c] [D] [A]
// NOTE: the original calls _main (0x738F0) first; in this IDB that symbol is an
// 8-byte nullsub, so the call has no effect and is omitted. The decompiler's
// "result" return value is uninitialized; main's result is unused.
// NOTE: [A] the splash screens can be skipped with cross (WaitSplashScreen); the CPRIGHT wait
// comes after the init calls instead of before them, so the controllers are read already.
// NOTE: [A] psx-pc: the PSX system, GPU, GTE, CD, SPU and memory card set-up calls are left out
// (the PC platform, stages 3-6); the host main() is in host_main.c.
// NOTE: psx-pc: the PSX stack calls (SetSp / GetSp) are left out.
int driver_main(void)
{
	int i;

	__stacksize = 0x4000;
	__ramsize = 0x200000;

	// [A] psx-pc: SetDispMask(0); left out
	gFirstFrontendLoad = 1;
	// [A] psx-pc: StopCallback(); left out
	// [A] psx-pc: ResetCallback(); left out
	// [A] psx-pc: ResetGraph(0); left out
	// [A] psx-pc: SsSetSerialVol(0, 0, 0); left out
	// [A] psx-pc: SetDispMask(0); left out
	// [A] psx-pc: SetGraphDebug(0); left out

	// [A] psx-pc: SetVideoMode(0); left out

	// [A] psx-pc: CdInit(); left out
	// [A] psx-pc: SsSetSerialVol(0, 0, 0); left out
	// [A] psx-pc: SpuInit(); left out

#if !TEMP_SKIP_SPLASH
	ShowLoadingScreen("GFX\\CPRIGHT.TIM", 1);
#endif

	// [A] psx-pc: InitGeom(); left out
	// [A] psx-pc: SetGeomOffset(256, 120); left out
	scr_z = 256;
	// [A] psx-pc: SetGeomScreen(256); left out
	// [A] psx-pc: MemCardInit(1); left out
	InitControllers();
	Init_FileSystem();
	InitSound();

#if !TEMP_SKIP_SPLASH
	WaitSplashScreen();
	ShowLoadingScreen("GFX\\CPRIGHT.TIM", 2);
	// [A] psx-pc: SetDispMask(0); left out
	ShowLoadingScreen("GFX\\GT.TIM", 1);
	WaitSplashScreen();
	ShowLoadingScreen("GFX\\GT.TIM", 2);
	// [A] psx-pc: SetDispMask(0); left out
	ShowLoadingScreen("GFX\\REF.TIM", 1);
	WaitSplashScreen();
	ShowLoadingScreen("GFX\\REF.TIM", 2);
	// [A] psx-pc: SetDispMask(0); left out
#endif

	LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
	CheckMemoryCards();

	// NOTE: [A] -unlockall: all cities open (Take a Ride, the driving games) and all cheats open,
	// as the end of the game does (GT_RENDER 70..73 in GameStart), like REDRIVER2's unlockAll;
	// for testing
	if (gUnlockAll)
	{
		gNumCitiesOpen = NUM_CITIES;
		gSaveData.numCitiesOpen = NUM_CITIES;

		for (i = 0; i < NumCheats; i++)
			CheatCodes[i][0] = CHEAT_OPEN;
	}

	// NOTE: [A] -motel: the motel room without the mission ladder, as RunLadderRoom calls it,
	// with an empty room (no answerphone messages); for testing
	if (gStartInMotel)
	{
		MLADDER_ROOM_PSX room;

		memset(&room, 0, sizeof(room));
		ReInitSystem();
		GameLevel = 0;
		LOAD_OVERLAY("FRONTEND.BIN", frontend_overlay_load_addr);
		LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
		DoFlat(&room);
	}

	// NOTE: [A] -mission: start the mission straight from the command line, without the frontend,
	// as REDRIVER2 -mission does; for testing. Missions 120..127 are Take a Ride (their level is
	// the city the menu would set), anything else is GT_MISSION unless -gametype says otherwise.
	// The level of other missions comes from -level (or the mission script LOADMAP). Missions
	// 104..107 are Carnage, started as its menu does, with the record and the name entry.
	if (gStartMission >= 0)
	{
		int takearide = gStartMission >= 120 && gStartMission <= 127;

		ReInitSystem();
		gCurrentMissionNumber = gStartMission;
		GameType = gStartGameType >= 0 ? gStartGameType : (takearide ? GT_TAKEARIDE : GT_MISSION);
		if (gStartLevel >= 0)
			GameLevel = gStartLevel;
		else if (takearide)
			GameLevel = takearide_levels[gStartMission - 120];
		else if (IS_CARNAGE_MISSION(gStartMission))
			GameLevel = GetCarnageLevel(gStartMission);
		LOAD_OVERLAY("FRONTEND.BIN", frontend_overlay_load_addr);
		if (IS_CARNAGE_MISSION(gStartMission))
		{
			GameType = GT_CARNAGE;
			StartGameFromFrontend(gStartMission - CARNAGE_MISSION);
		}
		else
			GameStart();
	}

	// NOTE: [A] -replay: play an attract replay straight from the command line, as the frontend
	// demo (StartDemoGame) and the Play Chase menu do: GT_DEMO with the replay number, which
	// GameStart maps to missions 180..183 and GameInit loads as REPLAYS\ATTRACTn.R. Like REDRIVER2
	// -replay (which takes a replay file); the frontend follows when it ends; for testing.
	if (gStartReplay >= 1 && gStartReplay <= NUM_ATTRACT_REPLAYS)
	{
		ReInitSystem();
		GameType = GT_DEMO;
		GameLevel = 0;
		gCurrentMissionNumber = gStartReplay;
		LOAD_OVERLAY("FRONTEND.BIN", frontend_overlay_load_addr);
		GameStart();
	}

	// [A] psx-pc: sp = GetSp(); left out
	gRenderToPlay = 0;
	PlayRender(0);
	// [A] psx-pc: SetSp(sp); left out

	ReInitSystem();
	LOAD_OVERLAY("FRONTEND.BIN", frontend_overlay_load_addr);
	DoFrontEnd();

	return 0;
}

// [A]
// NOTE: as REDRIVER2 (mdraw.c); x and z are those of -startpos.
static void DisplayPlayerPosition(void)
{
	char string[48];

	sprintf(string, "X: %d, Y: %d, Z: %d", car_data[0].where.t[0], car_data[0].where.t[1], car_data[0].where.t[2]);
	SetTextColour(128, 128, 128);
	D2_SetHud(D2_HUD_LEFT);
	PrintString(string, 16, 455);
	D2_SetHud(D2_HUD_OFF);
}

// [0x25748] [D] [A]
// NOTE: [A] psx-pc: the world is the PC's (DrawMap, game/draw.c) and its lists are drawn in the
// PC frame order (glaunch.c Game_Draw): DrawWater after the cars, events and pedestrians are
// asked for, DrawTransparentObjects after the effects, before the lens flare. Neither calls rand()
// or writes game state, so the PSX calls keep their order. The world, the cars, the sky and the
// shiny objects go to the Glide device at once; the effects list after it (DisplayEffects, DrawGame)
// and the 2D at the end of the frame (D2_DrawFrame, SwapDrawBuffers), on the same depth buffer.
void RenderGame(void)
{
	int i;
	int damage;
	int col;

	InitFrustrumMatrix();
	SetFrustrumMatrix();
	Set_Inv_CameraMatrix();
	SetCameraVector();
	DrawMap();
	if (GameLevel == 5 && camera_position.vz < -445000 && camera_position.vx > -123000)
		DrawLevel5FixedMesh();
	DrawSmashable_sprites();
	draw_garage_door();

	if (AttractMode)
	{
		col = CameraCnt & 0x1F;
		if (col >= 0x10)
			col = 32 - col;
		SetTextColour((unsigned char)(8 * col), 0, 0);
		if (!gDoCredits)
		{
			/* [A] psx-pc: the place of the PC's "demonstration" text (DisplayDemonstration) */
			D2_SetHud(D2_HUD_LEFT);
			PrintString(gLanguageStrings[GTXT_Demo], 16, 16);
			D2_SetHud(D2_HUD_OFF);
		}
	}

	if (GameLevel == 0)
		draw_guitar();

	/* NOTE: the assembly uses an unsigned compare (sltiu) for ReplayMode - 6,
	   which Hex-Rays prints without a cast. */
	if (PlayerCar == 0 || (unsigned int)(ReplayMode - 6) >= 2)
	{
		if (gPlayerCopCar && gPlayerSirenOn)
			AddCopCarLight(0);
		DrawCar(0, 0);
	}

	if (gDoCrates)
		DrawCrate();
	AddGroundDebris();
	DrawEvents(GameLevel);
	DrawWater();			/* [A] psx-pc: the PC frame order */
	if (gRainCount)
	{
		DoWeather();
		DrawRainDrops();
	}
	if (gSnowCount)
	{
		DoWeather();
		DrawSnow();
	}
	ScaleCamera();
	if (!gDoInterview && FastForward == 0)
		DrawSkyDome();
	if (gLoadedMotionCapture)
		DrawAllPedestrians();
	DrawTyreTracks();
	DrawTransparentObjects();	/* [A] psx-pc: the PC frame order */
	if (!gNight && FastForward == 0 && GameLevel != 2 && gDrawLensFlare)	/* [A] psx-pc: the motel options */
		DrawLensFlare();

	if (!gDoCredits)
	{
		if (gLoadedOverlay && GameLevel != 6 && CurrentGameMode == 5 && !gReplayEnded)
			DisplayOverlays();

		if (!gDoInterview && !gHideHud && !NoPlayerControl && !AttractMode
			&& !gReplayEnded && gHudEnabled && CurrentGameMode == 5)
		{
			if (!gShowMap && !gTrainingDemo)
			{
				if (gInvincibleCar == 1)
				{
					/* NOTE: Hex-Rays uses a shifted pointer and ADJ() here; the
					   assembly clears car_data[0].damage[5..0]. */
					for (i = 5; i >= 0; --i)
						car_data[0].damage[i] = 0;
					car_data[0].totalDamage = 0;
				}
				else
				{
					PlayerDamageBar.position = car_data[0].totalDamage;
					DrawPercentageBar(&PlayerDamageBar);
				}
			}

			/* NOTE: the decompiler's damage_s = damage << 16 / >> 16 pair is a
			   dead round-trip; the test is simply damage != -1. */
			damage = -1;
			if (mission.targetCarId >= 0)
				damage = car_data[mission.targetCarId].totalDamage;
			else if (mission.targetCarId == -1 && mission.targetCar != 0)
				damage = mission.targetCar->totalDamage;

			if (damage != -1 && !gShowMap && !gDoTraining)
			{
				DamageBar.position = damage;
				DrawPercentageBar(&DamageBar);
			}
		}
	}

	if ((GameType == GT_MISSION || GameType >= GT_TRAILBLAZER || GameType == GT_TRAINING)
		&& !NoPlayerControl && !gShowMap && !gReplayEnded)
	{
		DrawMission(&mission);
	}
	if (gDisplayPosition && !NoPlayerControl && !gShowMap)
		DisplayPlayerPosition();	/* [A] psx-pc */
	DrawAllTheCars();
}

// [0x25c04] [D] [A]
// NOTE: [A] psx-pc: VSync(0) is WaitFrame (hosttime.c); DrawSync(0) left out (the PC drawing has
// no queue). Used by the pause menu loop (ShowPauseMenu).
// NOTE: [A] psx-pc: the effects RenderGame adds go to the PC effects list (debris.c), which the
// game loop draws at the end of HandleDebris. The PSX did not call HandleDebris here, so the smoke, the
// debris, the leaves and the birds were gone in the pause menu and the fades; here it is called paused:
// it draws them where they are (pauseflag is 0 already in the last frame of the menu).
int DrawGame(void)
{
	int oldPause;

	SwapDrawBuffers();
	ReadInput();
	RenderGame();

	oldPause = pauseflag;
	pauseflag = 1;
	HandleDebris();
	pauseflag = oldPause;

	DrawRearViewMirror();		/* [A] psx-pc: the PC mirror over the frame (game/mirror.c) */
	FadeGameScreen(0, 8);

	WaitFrame(1);	/* VSync(0) */

	return ++FrameCnt;
#if 0 // the PSX code
	SwapDrawBuffers();
	ReadInput();
	RenderGame();
	FadeGameScreen(0, 8);
	VSync(0);
	DrawSync(0);
	return ++FrameCnt;
#endif
}

// [0x26040] [D]
void InitGameVariables(void)
{
	InitDebris();
	InitTyreTracks();
	civilian_ai_data[22].ctrlState = 0;
	TargetCar = 0;
	FastForward = 0;
	if (NewLevel)
	{
		gLoadedOverlay = 0;
		gLoadedMotionCapture = 0;
	}
	gDoDawn = 0;
	gDoDusk = 0;
	gSnowCount = 0;
	gRainCount = 0;
	pauseflag = NoPlayerControl && !AttractMode;
	HitLeadCar = 0;
	FastForward = 0;
	game_over = 0;
	saved_counter = 0;
	saved_leadcar_pos = 0;
	gStopPadReads = 0;
	DawnCount = 0;
	variable_weather = 0;
	dword_9743C = 0;
	srand(0x1234u);
	RandomInit(54321, 217265);
	FrameCnt = 0;
	CameraCnt = 0;
	cameraAngle = 2048;
}

// [0x6c8cc] [D]
void nullsub_5(void)
{
}
