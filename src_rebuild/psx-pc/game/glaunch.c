#include "driver.h"
/* IDA folder: GAME\GLAUNCH.C, addresses 0x22818-0x25638 and 0x1C1B00/0x1CB290.
   Driver 1 PSX - level initialisation, game loop, game start and launch.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   The repeated screen-fade blocks of LaunchGame are folded into FadeOutWithDrawGame(). */

#include <stdio.h>
#include <stdlib.h>

#include "../dr_types.h"
#include "game/draw2d.h"		/* [A] psx-pc: D2_SetHud */
#include "Engine/3dfx/gfxinit.h"	/* [A] psx-pc: SetViewCentreX */
// [A] psx-pc: #include "../utils/debugoverlay.h" - not in psx-pc (the PsyCross host build only)

#include "../hosttime.h"		/* [A] psx-pc: VBlankCount for VSync(-1), WaitFrame */
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

/* [A] psx-pc: the road and ground tiles in full detail at any distance, as the PC, which has no low
   detail ones; the PSX building_near_dist was 7000, building_far_dist 9000 */
#define TILE_DETAIL_DISTANCE	0x7FFFFFFF

/* Data in address order. */
/* 0x8671C */
int CheatCodes[8][14] =
{
	{ 0, 1, 2, 3, 0, 2, 3, 1, 2, 3, 0, 1, 2, -1 },
	{ 1, 1, 3, 3, 1, 3, 1, 0, 3, 2, 1, 0, 0, -1 },
	{ 0, 1, 2, 2, 2, 2, 1, 1, 2, 2, 0, 0, 3, -1 },
	{ 2, 2, 2, 3, 1, 2, 3, 1, 0, 3, 2, 1, 0, -1 },
	{ 2, 3, 2, 3, 0, 1, 2, 3, 0, 2, 1, 1, 1, -1 },
	{ 3, 1, 2, 3, 1, 0, 3, 3, 1, 1, 0, 3, 2, -1 },
	{ 3, -1 },
	{ 3, 3, 2, 1, 0, 3, 1, 0, 3, 3, 1, 3, 0, -1 },
};
char *DentingFiles[8] = { "DTM.BIN", "DTF.BIN", "DTI.BIN", "DTL.BIN", "DTM.BIN", "DTN.BIN", "DTM.BIN", "DTC.BIN" };	/* 0x86F00 */
IMATRIX aspect = { { { 6553 }, { 0, 4096 }, { 0, 0, 4096 } } };	/* 0x8AA38 */
/* playerDamageColour (0x8B1A4) is in overlay.c. */
/* NOTE: unnamed in the IDB; GameStart clears it after the training, nothing reads it. It sits
   between ai.c's gUseBadGuyModel and gMissionRecording (owner guessed by its only user). */
int dword_96778 = 1;	/* 0x96778 */
int gTrainingMode = 1;	/* 0x96784 */
int gameinit;	/* 0x967B8 */
unsigned char NewLevel = 1;	/* 0x967BC */
unsigned char LoadedLevel = 255;	/* 0x967BD */
char IconsLoaded;	/* 0x967BE */
int gExitLadder;	/* 0x967C4 */
int gInFrontend;	/* 0x967C8 */
int demo;	/* 0x967D0 */
int gPracticeMode;	/* 0x967D4 */
int NumCheats = 8;	/* 0x967D8 */
char gReplayEnded;	/* 0x967DD */
int gNumCitiesOpen = 2;	/* 0x967E0 */
int gLoadedReplay;	/* 0x967E4 */
int gCardLoadOk;	/* 0x967F0 */
enum GAME_TYPE GameType = 32;	/* 0x967F4 */
int gRenderToPlay = -1;	/* 0x967F8 */
int gDoSkyDome = 1;	/* 0x967FC */
int gDoCredits;	/* 0x96800 */
int gInMotel;	/* 0x96804 */
int gCurrentMissionNumber = -1;	/* 0x96808 */
/* NOTE: 0x9680C, 0x96824..0x96830 and 0x96838 are never read; kept here between the globals of
   this file (guess). */
static int glaunch_unused_9680C = 0;	/* 0x9680C */
int gTrainingLesson;	/* 0x96810 */
int gMissionCompletionState;	/* 0x96818 */
int gInvincibleCar;	/* 0x9681C */
int gPlayerImmune;	/* 0x96820 */
static int glaunch_unused_96824 = -1;	/* 0x96824 */
static int glaunch_unused_96828 = 0;	/* 0x96828 */
static int glaunch_unused_9682C = 0;	/* 0x9682C */
static int glaunch_unused_96830 = 0;	/* 0x96830 */
int GameLevel;	/* 0x96834 */
static int glaunch_unused_96838 = -1;	/* 0x96838 */
int gPlayerCarModelType;	/* 0x9683C */
int AttractMode;	/* 0x96844 */
int gDoInterview;	/* 0x96854 */
int gDoTraining;	/* 0x96858 */
int gDifficulty = 1;	/* 0x96870 */
int gStopPadReads;	/* 0x96878 */
int PlayerCar;	/* 0x96888 */
char gKeepReplayCameras;	/* 0x96895 */
unsigned char NoPlayerControl;	/* 0x96899 */
int gLastChase;	/* 0x96914 */
int saved_game_over;	/* 0x96928 */
int lightning;	/* 0x96980 */
short gCameraYawOffset;	/* 0x96A68 */
int MaxPlayerDamage = 8000;	/* 0x96E7C */
unsigned int gSavedSp;	/* 0x97068 */
int gMissionCompleted;	/* 0x970A8 */
int gSinkingTimer;	/* 0x970DC */
/* NOTE: 0x9710C is never read; placed here as the word before gTrainingDemoShown (guess, it may
   belong to map.c after cell_objects). */
static int glaunch_unused_9710C;	/* 0x9710C */
int gTrainingDemoShown;	/* 0x97110 */
int NightAmbient;	/* 0x97128 */
int building_far_dist;	/* 0x97144 */
int building_near_dist;	/* 0x97148 */
CELL_OBJECT **tile_overflow_buffer;	/* 0x9715C */
int quick_replay;	/* 0x9763C */
unsigned int gReplaySettings;	/* 0x97640 */
unsigned int gReplayCheats;	/* 0x97644 */
int ThisMotion;	/* 0x976AC */
CHEATS gCheatFlags;	/* 0x9D8DC */
SAVE_DATA gCardBuffer;	/* 0xA083C */
PERCENTAGE_BAR PlayerDamageBar;	/* 0xBE9E0 */

// [0x22818] [D] [A]
// NOTE: psx-pc: VBlankCount for VSync(-1) (the chase replay choice).
// NOTE: [A] psx-pc: the player's damage bar at the PC's place (HUD_BAR_*, overlay.h)
// NOTE: [A] psx-pc: InitCarnage, as in the PC GameInit
void GameInit(void)
{
	int chase;
	int bump;
	int frAng;

	gDoSkyDome = GameLevel != 0 && GameLevel != 6;
	gameinit = 1;
	InitPadRecording();
	InitSpeechQueue(&gSpeechQueue);
	if ( AttractMode != 0 && (gDoCredits == 1 || (unsigned int)(gCurrentMissionNumber - 180) < 4) )
	{
		LoadAttractReplay();
		AttractMode = 1;
		NoPlayerControl = 1;
	}
	InitGameVariables();
	gNight = 0;
	gCameraYawOffset = 0;
	if ( NewLevel != 0 )
	{
		packed_cell_pointers = (char *)scratch_buffer_4k;
		mallocptr = malloctab;
		ShowLoading();
	}
	if ( gInMotel == 0 )
	{
		ResetSound();
		for ( chase = 0; chase < 10; ++chase )
			LockChannel(chase);
		SetListenerPosition(&camera_position);
		if ( NewLevel != 0 )
			LoadLevelSFX(gCurrentMissionNumber);
		PauseSound();
	}
	if ( NewLevel != 0 )
	{
		ShowLoading();
		ROADS_InitRoadMapRegions();
		ShowLoading();
	}
	ThisMotion = 0;
	if ( gInMotel == 0 )
	{
		InitialiseMissionDefaults(&mission);
		InitMiniCutScene(&mcsData);
		if ( GameType == GT_MISSION || GameType >= GT_TRAILBLAZER || GameType == GT_TRAINING )
		{
			if ( NewLevel != 0 )
				SetupMissionMalloc();
			LoadMission(gCurrentMissionNumber);
			if ( (unsigned)(gCurrentMissionNumber - 170) < 10 )
			{
				if ( gCurrentMissionNumber != 174 )
				{
					gDoTraining = 1;
					ReplayMode = 8;
				}
				if ( GameLevel == 2 )
					gDoInterview = 1;
			}
		}
	}
	if ( NoPlayerControl == 0 )
	{
		if ( ReplayMode == 3 )
		{
			chase = VBlankCount() % 15;
			for ( bump = 0; chase == gLastChase; ++bump )
				chase = (VBlankCount() + bump) % 15;
			LoadChaseReplay(mission.id, chase);
			gLastChase = chase;
		}
		else if ( ReplayMode == 8 )
		{
			LoadChaseReplay(mission.id, 0);
		}
	}
	if ( GameLevel != 4 )
		InitMusic(gMusicType);
	if ( NewLevel != 0 )
	{
		if ( GameLevel == 2 || GameLevel == 6 )
		{
			LOAD_OVERLAY("IVIEW.BIN", iview_overlay_load_addr);
		}
		else if ( gDoCredits == 1 )
		{
			LOAD_OVERLAY("CRED.BIN", cred_overlay_load_addr);
			InitCredits();
		}
		Loadfile(DentingFiles[GameLevel], denting_overlay_load_addr);
		LoadGameLevel();
		IconsLoaded = 1;
		if ( GameLevel != 2 && gInMotel == 0 )
			LoadSky();
		LoadFont();
	}
	else
	{
		if ( IconsLoaded == 0 )
			ReloadIcons();
		IconsLoaded = 1;
		InitMap();
		if ( gLoadedOverlay != 0 && NoPlayerControl == 0 )
			InitOverheadMap();
		SetUpEvents(GameLevel, 0);
	}
	if ( ReplayMode == 3 || ReplayMode == 8 )
		InitMissionReplay();
	if ( GameLevel == 6 && GameType == GT_DIRTTRACK )
		InitTrainingCar();
	InitPlayerCarPosition();
	CalcObjectRotationMatrices();
	BuildJunctionPingInfo();
	if ( gInMotel == 0 && GameLevel != 2 && GameLevel != 6 )
		InitCops();
	InitialiseDenting();
	ROADS_InitTrafficLights();
	cameraview = 0;
	if ( gInMotel == 0 )
	{
		if ( gLoadedMotionCapture != 0 )
			InitPedestrians();
		InitialiseAI();
	}
	InitialiseCarHandling();
	InitSpooling();
	InitMap();
	if ( gLoadedOverlay != 0 && NoPlayerControl == 0 )
	{
		InitOverlays();
		IconsLoaded = 0;
	}
	if ( NewLevel != 0 )
		InitAnimatingObjects();
	InitCarnage();	/* [A] */
	int_garage_door();
	SpoolSYNC();
	InitPlayerCarPosition();
	if ( ReplayMode == 3 || ReplayMode == 8 )
	{
		if ( ReplayMode == 8 )
			_ChaseCarType = 0;
		InitCar(23, &ReplayParameterPtr[1], (short)ReplayParameterPtr[4], _ChaseCarType, 4);
	}
	gCameraDistance = 1600;
	gCameraMaxDistance = 1600;
	gCameraAngle = 2048;
	CameraPos.vx = -45;
	CameraPos.vy = -300;
	CameraPos.vz = -125;
	gSinkingTimer = 100;
	gTimeInWater = 25;
	InWater = 0;
	gBobIndex = 0;
	if ( gDoTraining != 0 )
		InitTrainingMode();
	if ( gDoInterview != 0 )
		InitInterview();
	SetupRain();
	if ( NewLevel != 0 )
	{
		tile_overflow_buffer = (CELL_OBJECT **)mallocptr;
		cell_list_buffer = (CELL_OBJECT **)mallocptr;
		transparent_buffer = (CELL_OBJECT **)(mallocptr + 2048);
		mallocptr += 2304;
	}
	if ( NoPlayerControl != 0 )
		FindNextChange(CameraCnt);
	else
		DeleteAllCameras();
	InitPercentageBar(&PlayerDamageBar, MaxPlayerDamage, playerDamageColour, gLanguageStrings[GTXT_Damage]);
	PlayerDamageBar.xpos = HUD_BAR_LEFT_X;
	PlayerDamageBar.ypos = HUD_BAR_LINE1_Y;
	PlayerDamageBar.active = 1;
	frAng = 400;
	if ( GameLevel == 4 )
		frAng = 1024;
	FrAng = frAng;
	if ( gDoCrates != 0 )
		InitCrate();
	wetness = (gRainCount != 0 || gSnowCount != 0) ? 7000 : 0;
	if ( mission.restore_player != 0 && GameLevel != 4 )
	{
		RestoreCarState(car_data, &mission.start_data);
		mission.restore_player = 0;
	}
	tracking_car = 1;
	MaxPlayerDamage = 22000;
	if ( NoPlayerControl == 0 )
		StoreGameFlags();
	SetReverbState(GameLevel == 2);
	if ( GameLevel == 6 )
		SetTrainingModels(gTrainingLesson);
	gPlayerSirenOn = 0;
	gSirenSoundTimer = 0;
	gHudEnabled = 1;

	// [A] as REDRIVER2: the host heap is its own buffer; report whether the level fits the PSX one
	if (NewLevel != 0)
	{
		printInfo("malloctab 0x%08x to 0x%08x (%d bytes) (Final: 0x%08x)\n", malloctab, mallocptr, (int)(mallocptr - malloctab), mallocptr);

		if (mallocptr < malloctab + PSX_MALLOC_SIZE)
			printInfo("COOL: Level fits on blue station by %d bytes!\n", (int)(malloctab + PSX_MALLOC_SIZE - mallocptr));
		else
			printWarning("WARNING: Level too big to fit on blue station by %d bytes!\n", (int)(mallocptr - (malloctab + PSX_MALLOC_SIZE)));
	}
}

// [A]
// The repeated "fade out through DrawGame" block of LaunchGame (inlined in the original).
// NOTE: psx-pc: SetDispMask(0) left out, as in the other fades of LaunchGame.
static void FadeOutWithDrawGame(int *oldPause)
{
	*oldPause = pauseflag;
	pauseflag = 1;
	SetupScreenFade(0, 255, 8);
	FadingScreen = 1;
	do
		DrawGame();
	while ( FadingScreen == 1 );
	// [A] psx-pc: SetDispMask(0); left out
	pauseflag = *oldPause;
	FrameCnt = 0;
#if 0 // the PSX code
	*oldPause = pauseflag;
	pauseflag = 1;
	SetupScreenFade(0, 255, 8);
	FadingScreen = 1;
	do
		DrawGame();
	while ( FadingScreen == 1 );
	SetDispMask(0);
	pauseflag = *oldPause;
	FrameCnt = 0;
#endif
}

// [0x2360C] [D] [A]
// NOTE: psx-pc: the PSX code, Fast Forward included (it draws no game and does not wait); the
// frame wait (two VSync(-1) counts since the last frame) is WaitFrame (hosttime.c). The PSX
// display calls (SetDispMask, DrawSync, the clear colour) wait for the PC drawing (stage 4).
// NOTE: [A] psx-pc: VsyncProc (the vertical blank callback of the PSX sound) twice a game frame,
// after the frame wait, Fast Forward too: the channel times are the same in every run
// (docs/psx_pc_sound.md).
// NOTE: [A] psx-pc: no low detail tiles (TILE_DETAIL_DISTANCE).
void GameLoop(void)
{
	int copCar;
	int v1;
	int result;
	char *msg;
	int blink;

	copCar = 0;
	if ( gPlayerCarModelType == 2 && (GameLevel == 5 || GameLevel == 3) )
		copCar = 1;
	gPlayerCopCar = copCar;
	/* [A] psx-pc: speed 16, as the non-PSX build: the PSX drew the shutters without waiting for
	   the vertical blank, here each step is a frame (128 frames at speed 2) */
	CloseShutters(16, 320, 512);
	FEInitCdIcon();
	DentCar(23);
	DisableDisplay();
	SetupDrawBuffer();
	EnableDisplay();
	srand(0x1234u);
	cameraview = 0;
	FrameCnt = 0;
	NoTextureMemory = 0;
	SpoolSYNC();
	UnPauseSound();
	StartGameSounds();
	if ( CurrentGameMode != 5 && quick_replay == 0 )
		PauseSFX();
	SetMasterVolume(gMasterVolume);
	SetXMVolume(gMusicVolume);
	if ( game_over != 0 )
		goto loopDone;
	for ( ;; )
	{
		if ( CameraCnt == 3 && GameLevel != 2 )
			StartXM(1);
		CheckValidSpoolData();
		if ( gDoCredits == 1 && DrawCredits() != 0 )
			game_over = 7;
		if ( gNight != 0 || GameLevel == 3 )
			PreLampStreak();
		SwapDrawBuffers();
		ReadInput();
#if 0 // TODO: psx-pc stage 4 - the PC display
		if ( FrameCnt == 3 )
			SetDispMask(1);
#endif
		if ( (padd & 0x2000) != 0 && padd < 0 )
			padd &= 0x5FFF;
		controller_bits = padd;
		if ( gSirenSoundTimer > 0 && gPlayerSirenOn != 0 )
			--gSirenSoundTimer;
		else
			gSirenSoundTimer = 0;
		if ( gTrainingDemo == 0 && CurrentGameMode == 5 )
			ModifyCamera();
		switch ( cameraview )
		{
			case 0:
				if ( NoPlayerControl != 0 )
					PlaceCameraFollowCar(0);
				else
					PlaceCameraFollowCar(PlayerCar);
				goto frameSetup;
			case 1:
				if ( NoPlayerControl == 0 && CurrentGameMode == 5 )
					tracking_car = 1;
				PlaceCameraAtLocation(TargetCar, 1);
				goto frameSetup;
			case 2:
			case 4:
				CalcCarRotation(&car_data[CameraCar]);
				PlaceCameraInCar(CameraCar, 0);
				goto frameSetup;
			case 3:
				CalcCarRotation(&car_data[CameraCar]);
				PlaceCameraInCar(CameraCar, 1);
				goto frameSetup;
			case 5:
				/* the fly-by (CurrentGameMode 3) also goes through PlaceCameraAtLocation, which
				   builds the camera matrix from the fly-by angles (tracking_car is 0) */
				if ( CurrentGameMode == 3 )
					RunFlyBy();
				else if ( NoPlayerControl == 0 && CurrentGameMode == 5 )
					tracking_car = 1;
				if ( NoPlayerControl == 0 )
					TargetCar = 0;
				PlaceCameraAtLocation(TargetCar, 0);
				goto frameSetup;
			case 6:
				PlaceCameraMiniCutScene(&mcsData);
				goto frameSetup;
			case 7:
				PlaceCameraFollowCar(0);
				goto frameSetup;
			case 8:
				PlaceCameraBumper();
				goto frameSetup;
			default:
				goto frameSetup;
		}
frameSetup:
		lis_pos = camera_position;
		building_near_dist = TILE_DETAIL_DISTANCE;
		building_far_dist = TILE_DETAIL_DISTANCE;
		FrAng = 500 - ((5 * (scr_z - 256)) >> 4);
		if ( gTimeInWater == 0 || gSinkingTimer < 100 )
		{
			gStopPadReads = 1;
			TargetCar = 0;
			cameraview = 0;
			v1 = gSinkingTimer - 1;
			gCameraAngle = (gCameraAngle - 22) & 0xFFF;
			--gSinkingTimer;
			if ( gCameraDistance < 1000 )
			{
				gCameraDistance += 8;
				gCameraMaxDistance += 8;
			}
			if ( CameraPos.vy >= -999 )
				CameraPos.vy -= 8;
			if ( v1 < 0 )
				game_over = 1;
		}
		gLightsOn = 0;
		if ( gDoInterview != 0 )
		{
			NightAmbient = 60;
		}
		else if ( gDoDawn != 0 )
		{
			NightAmbient = (DawnCount >> 7) + 26;
			if ( NightAmbient >= 97 )
				NightAmbient = 96;
			if ( gDoDawn != 0 && NightAmbient < 50 )
				gLightsOn = 1;
			if ( gDoDusk != 0 && NightAmbient < 80 )
				gLightsOn = 1;
			gNight = 1;
		}
		else if ( gDoDusk != 0 )
		{
			v1 = gRainCount != 0 ? 78 : 128;
			result = gRainCount != 0 ? (DawnCount >> 7) : (DawnCount >> 5);
			NightAmbient = v1 - result;
			if ( NightAmbient < 26 )
				NightAmbient = 26;
			if ( gDoDawn != 0 && NightAmbient < 50 )
				gLightsOn = 1;
			if ( gDoDusk != 0 && NightAmbient < 80 )
				gLightsOn = 1;
			gNight = 1;
		}
		else if ( gNight != 0 )
		{
			gLightsOn = 1;
			NightAmbient = 26;
			if ( gRainCount != 0 && gSnowCount == 0 )
				DoLightning();
		}
		else
		{
			if ( gRainCount == 0 )
				NightAmbient = 128;
			else
			{
				NightAmbient = 78;
				if ( gSnowCount == 0 )
					DoLightning();
			}
		}
		if ( GameLevel == 3 )
			gLightsOn = 1;
#if 0 // TODO: psx-pc stage 4 - the PC clear colour
		clear_tile.r0 = NightAmbient;
		clear_tile.g0 = NightAmbient;
		clear_tile.b0 = NightAmbient;
#endif
		combointensity = NightAmbient | (NightAmbient << 8) | (NightAmbient << 16);
		if ( FastForward != 0 )
			SetupDrawMap();
		else
		{
			RenderGame();
			lightning = 0;
		}
		if ( NoPlayerControl != 0 && AttractMode == 0 )
			ShowReplayOptions();
		if ( FastForward != 0 )
		{
			if ( CameraCnt < *ReplayParameterPtr - 1 )
			{
				blink = CameraCnt & 0x1F;
				if ( blink >= 0x10 )
					blink = 32 - blink;
				SetTextColour(8 * blink, 0, 0);
				D2_SetHud(D2_HUD_CENTRE);	/* [A] the 640 x 480 of the PC HUD, as the director menu */
				PrintStringFeature(gLanguageStrings[GTXT_FastForward], DIRECTOR_STATUS_X, DIRECTOR_STATUS_Y, 4096, 4096, 0);
				D2_SetHud(D2_HUD_OFF);
			}
			CopyFrameBuffer();
		}
		else
		{
			HandleDebris();
			DrawRearViewMirror();		/* [A] psx-pc: the PC mirror over the frame (game/mirror.c) */
		}
		if ( AttractMode == 0 && paddp == 2048 && pauseflag == 0 )
		{
			if ( NoPlayerControl == 0 )
			{
				if ( gDoCredits == 1 )
					game_over = 7;
				else if ( CurrentGameMode == 5 && FrameCnt >= 3 )
				{
					pauseflag = 1;
					PauseSound();
					result = ShowPauseMenu(PM_PAUSE);
					if ( result == 1 )
						game_over = 3;
					else if ( result == 3 )
						game_over = 4;
					else if ( result == 4 )
						game_over = 5;
					else if ( game_over == 0 )
						UnPauseSound();
				}
			}
		}
		if ( NoPlayerControl == 0 )
		{
			if ( pad_connected == 0 )
			{
				pauseflag = 1;
				PauseSound();
			}
			if ( NoPlayerControl == 0 && NoTextureMemory != 0 )
				--NoTextureMemory;
		}
		CameraChanged = 0;
		if ( pauseflag == 0 )
		{
			if ( NoPlayerControl != 0 )
				CheckCameraChange(CameraCnt);
			if ( pauseflag == 0 )
			{
				if ( CurrentGameMode == 5 || CurrentGameMode == 1 )
					StepSim();
				if ( GameType == GT_DIRTTRACK && GameLevel == 6 )
					ControlTrainingReplay();
				if ( gRunDebugCommand != 0 )
				{
					gKeepReplayCameras = 1;
					if ( NoPlayerControl == 0 && AttractMode == 0 )
						DoDebugCommand();
					gRunDebugCommand = 0;
				}
simulation:
				if ( GameLevel != 2 && gDoTraining != 0 && (ReplayMode == 3 || ReplayMode == 8) )
					TrainingHandler();
				if ( gDoInterview != 0 )
					HandleInterviewTasks();
				if ( GameType == GT_MISSION || GameType >= GT_TRAILBLAZER || GameType == GT_TRAINING )
					MissionHandler(&mission);
				if ( CurrentGameMode != 5 )
				{
					if ( NoPlayerControl == 0 )
						DrawFlyByBars();
				}
				if ( NoPlayerControl != 0 && AttractMode == 0 )
					ControlReplay();
				if ( FastForward == 0 )
					WaitFrame(2);
				// [A] psx-pc: the two vertical blanks of the frame (VsyncProc, sound.c)
				VsyncProc();
				VsyncProc();
				++FrameCnt;
				// [A] psx-pc: DrawSync(0) left out - stage 4
				if ( AttractMode != 0 && (paddp != 0 || CameraCnt >= *ReplayParameterPtr) )
				{
					pauseflag = 1;
					game_over = 1;
				}
				if ( game_over != 0 )
					goto loopDone;
				continue;
			}
		}
		StopPadVibration();
		nullsub_5();
		if ( NoPlayerControl == 0 && AttractMode == 0 )
		{
			if ( pad_connected == 0 )
			{
				SetTextColour(255, 255, 255);
				msg = gLanguageStrings[GTXT_NoControllerConnected];
				D2_SetHud(D2_HUD_CENTRE);	/* [A] */
				PrintStringCentred(msg, 240);
				D2_SetHud(D2_HUD_OFF);
			}
			else if ( pad_connected == -1 )
			{
				SetTextColour(255, 255, 255);
				D2_SetHud(D2_HUD_CENTRE);	/* [A] */
				PrintStringCentred(gLanguageStrings[GTXT_UnsupportedControllerConnected], 240);
				D2_SetHud(D2_HUD_OFF);
			}
			else if ( game_over == 0 )
			{
				pauseflag = 1;
				PauseSound();
				result = ShowPauseMenu(PM_PAUSE);
				if ( result == 1 )
					game_over = 3;
				else if ( result == 3 )
					game_over = 4;
				else if ( result == 4 )
					game_over = 5;
				else if ( game_over == 0 )
					UnPauseSound();
			}
		}
		gRunDebugCommand = 1;
		goto simulation;
	}
loopDone:
	if ( (ReplayMode == 3 || GameType == GT_DIRTTRACK) && NoPlayerControl == 0 )
		*ReplayParameterPtr = CameraCnt;
	StopPadVibration();
	StopAllChannels();
}

// [0x24754] [D] [A]
// NOTE: psx-pc: the PSX display, stack (GetSp / SetSp) and SPU calls left out until stages 4-5.
void GameStart(void)
{
	int lesson_loop;
	int trainingMode;
	int difficulty;
	int chase;
	int type;
	int numCheats;
	int i;
	int *code;

	// [A] psx-pc: DrawSync(0); left out
	// [A] psx-pc: VSync(0); left out
	gInFrontend = 0;
	AttractMode = 0;
	StopAllChannels();
	FreeXM();
	FadeOutXA();
	// [A] psx-pc: SsSetSerialVol(0, 0, 0); left out
	UnprepareXA();
	NewLevel = 1;
	CurrentGameMode = 5;
	switch ( GameType )
	{
		case GT_NEWGAME:
			gMissionCompleted = 0;
			gExitLadder = 0;
			if ( gCardLoadOk != 0 )
			{
				gMissionCompleted = 1;
			}
			else
			{
				LoadMissionLadder();
				// [A] psx-pc: gSavedSp = GetSp(); left out
				PlayRender(2);
				// [A] psx-pc: SetSp(gSavedSp); left out
				ReInitSystem();
				gDoInterview = 1;
				gCurrentMissionNumber = 174;
				GameType = GT_MISSION;
				NoPlayerControl = 0;
				ReplayMode = 0;
				GameLevel = 2;
				LaunchGame();
				GameType = GT_NEWGAME;
				LOAD_OVERLAY("FRONTEND.BIN", frontend_overlay_load_addr);
				gDoInterview = 0;
				game_over = 0;
			}
			if ( gMissionCompleted == 1 )
			{
				NewLevel = 1;
				LoadMissionLadder();
				if ( gCardLoadOk != 0 )
				{
					if ( gNumCitiesOpen < gCardBuffer.numCitiesOpen )
					{
						gSaveData.numCitiesOpen = gCardBuffer.numCitiesOpen;
						gNumCitiesOpen = gCardBuffer.numCitiesOpen;
					}
					mission.objective = 0;
					gCardLoadOk = 0;
					gSaveData.mladder_index = gCardBuffer.mladder_index;
					gSaveData.mladder_level = gCardBuffer.mladder_level;
					gSaveData.mladder_flags = gCardBuffer.mladder_flags;
				}
				RunMissionLadder();
				gLadderState = 1;
			}
			goto frontendAndReturn;
		case GT_UNK1:
		case GT_TRAILBLAZER:
		case GT_CHECKPOINT:
		case GT_SURVIVAL:
		case GT_PURSUIT:
		case GT_GETAWAY:
		case GT_DIRTTRACK:
		case GT_CARNAGE:		/* [A] */
			NoPlayerControl = 0;
			ReplayMode = 0;
			if ( GameType == GT_SURVIVAL || GameType == GT_CARNAGE )	/* [A] Carnage */
			{
				gPlayerImmune = 0;
				gInvincibleCar = 0;
			}
			if ( GameType == GT_GETAWAY )
				gPlayerImmune = 0;
			LaunchGame();
			gCurrentMissionNumber = -1;
			ReplayMode = 0;
			goto returnFromStart;
		case GT_CHEATS:
			NoPlayerControl = 0;
			ReplayMode = 0;
			GameType = GT_MISSION;
			LaunchGame();
			InitFrontend();
			ReplayMode = 0;
			InitMissionLadder();
			// [A] psx-pc: SetDispMask(1); left out
			return;
		case GT_TRAINING:
			lesson_loop = 1;
			gDoTraining = 1;
			gMissionReplaying = 1;
			TheRecordingCar = 23;
			ReplayMode = 8;
			gTrainingDemoShown = 0;
			PlayerCar = 0;
			NoPlayerControl = 0;
			gMissionRecording = 0;
			if ( GameLevel == 6 )
			{
				gDoInterview = 0;
				gCurrentMissionNumber = 170;
				do
				{
					gTrainingDemoShown = 0;
					gTrainingDemo = 1;
					do
					{
						ReplayMode = 8;
						game_over = 0;
						LaunchGame();
						gTrainingDemoShown = 1;
					}
					while ( game_over == 3 );
					gTrainingDemo = 0;
					if ( game_over != 2 )
					{
						do
						{
							ReplayMode = 8;
							game_over = 0;
							LaunchGame();
						}
						while ( game_over == 3 );
					}
					if ( gTrainingLessonPassed != 0 )
					{
						++gCurrentMissionNumber;
						FreeXM();
						NewLevel = 1;
					}
					else
					{
						gTrainingLessonPassed = 0;
					}
					if ( gCurrentMissionNumber >= 173 )
						gCurrentMissionNumber = 170;
					if ( game_over == 2 )
						lesson_loop = 0;
				}
				while ( lesson_loop != 0 );
			}
			else
			{
				gDoInterview = 1;
				gTrainingLesson = 0;
				gCurrentMissionNumber = 173;
				do
				{
					gTrainingDemo = 1;
					do
					{
						ReplayMode = 8;
						game_over = 0;
						LaunchGame();
						gTrainingDemoShown = 1;
					}
					while ( game_over == 3 );
					gTrainingDemo = 0;
					if ( game_over != 2 )
					{
						do
						{
							ReplayMode = 8;
							game_over = 0;
							LaunchGame();
						}
						while ( game_over == 3 );
						if ( game_over != 2 )
							continue;
					}
					lesson_loop = 0;
				}
				while ( lesson_loop != 0 );
			}
			gDoInterview = 0;
			gDoTraining = 0;
			ReplayMode = 0;
			dword_96778 = 0;
			AttractMode = 0;
			NoPlayerControl = 0;
			goto returnFromStart;
		case GT_UNK4:
			NoPlayerControl = 0;
			ReplayMode = 0;
			LaunchGame();
			goto returnFromStart;
		case GT_MISSION:
			NoPlayerControl = 0;
			ReplayMode = 0;
			LaunchGame();
			LOAD_OVERLAY("FRONTEND.BIN", frontend_overlay_load_addr);
			ReplayMode = 0;
			InitMissionLadder();
			// [A] psx-pc: SetDispMask(1); left out
			NewLevel = 1;
			return;
		case GT_DEMO:
			trainingMode = gTrainingMode;
			difficulty = gDifficulty;
			chase = gCurrentMissionNumber;
			gCheatFlags.RearWheelSteer = 0;
			AttractMode = 1;
			gKeepReplayCameras = 1;
			NoPlayerControl = 1;
			gDifficulty = 1;
			gTrainingMode = 1;
			gPlayerImmune = 0;
			gInvincibleCar = 0;
			gCheatFlags.MiniCars = 0;
			gCheatFlags.Stilts = 0;
			gCheatFlags.Australia = 0;
			gAttractReplay = gCurrentMissionNumber;
			if ( gCurrentMissionNumber == 1 )
				gCurrentMissionNumber = 180;
			if ( chase == 2 )
				gCurrentMissionNumber = 181;
			if ( chase == 3 )
				gCurrentMissionNumber = 182;
			if ( chase == 4 )
				gCurrentMissionNumber = 183;
			if ( chase == 5 )
			{
				gCurrentMissionNumber = 127;
				type = GT_TAKEARIDE;
			}
			else
			{
				type = GT_GETAWAY;
				if ( chase == 3 )
					type = GT_SURVIVAL;
			}
			GameType = type;
			gDoInterview = 0;
			gDoTraining = 0;
			// [A] psx-pc: SetVideoMode(0); left out
			// [A] psx-pc: SetDispMask(0); left out
			ShowLoadingScreen("GFX\\GLOAD.TIM", 1);
			GameInit();
			GameLoop();
			if ( gDoCredits != 0 )
			{
				// [A] psx-pc: SetDispMask(0); left out
				SetViewCentreX(0.5f);	// [A] psx-pc: SetGeomOffset(256, 120)
				aspect.m[0][0] = 6553;
				gDoCredits = 0;
			}
			InitFrontend();
			AttractMode = 0;
			gDifficulty = difficulty;
			gTrainingMode = trainingMode;
			return;
		case GT_RENDER:
			// [A] psx-pc: sp = GetSp(); left out
			PlayRender(gRenderToPlay);
			// [A] psx-pc: SetSp(sp); left out
			// [A] psx-pc: SetDispMask(0); left out
			ReInitSystem();
			if ( (unsigned)(gRenderToPlay - 70) < 4 )
			{
				numCheats = NumCheats;
				for ( i = 0, code = CheatCodes[0]; i < numCheats; ++i, code += 14 )
					*code = -2;
				gExitLadder = 1;
			}
			SetMasterVolume(gMasterVolume);
			SetXMVolume(gMusicVolume);
			return;
		case GT_LOADEDREPLAY:
			NoPlayerControl = 1;
			gLoadedReplay = 1;
			gDoInterview = (gReplaySettings & 0x1000000) != 0;
			gDoTraining = (gReplaySettings & 0x2000000) != 0;
			gDifficulty = (gReplaySettings >> 28) & 3;
			gTrainingMode = (gReplaySettings >> 26) & 3;
			gInvincibleCar = (gReplaySettings & 0x40000000) != 0;
			GameLevel = gReplaySettings & 0xFF;
			GameType = (gReplaySettings >> 8) & 0xFF;
			gCurrentMissionNumber = (gReplaySettings >> 16) & 0xFF;
			gPlayerImmune = gReplaySettings >> 31;
			gCheatFlags.RearWheelSteer = gReplayCheats & 1;
			gCheatFlags.MiniCars = (gReplayCheats & 2) != 0;
			gCheatFlags.Stilts = (gReplayCheats & 4) != 0;
			gCheatFlags.Australia = (gReplayCheats & 8) != 0;
			if ( GameType == GT_SURVIVAL )
				gDifficulty = 2;
			LaunchGame();
frontendAndReturn:
			InitFrontend();
			gCardLoadOk = 0;
			return;
		case GT_TAKEARIDE:
			NoPlayerControl = 0;
			ReplayMode = 0;
			LaunchGame();
			if ( gLadderState != 3 )
				goto returnFromStart;
			gExitLadder = 0;
			break;
		default:
returnFromStart:
			InitFrontend();
			break;
	}
}

// [0x24F1C] [D] [A]
// NOTE: psx-pc: the PSX display calls (ResetGraph, SetVideoMode, SetDispMask, ClearImage,
// DrawSync, SetGeomOffset) left out until the PC display (stage 4).
// NOTE: the first pass (and every restart) runs GameInit before GameLoop; only a shown
// training demo goes back to GameLoop through InitTrainingReplay without GameInit.
// Every game_over case ends in the same tail: NewLevel = 0, then go round again or fade
// out and return.
void LaunchGame(void)
{
	int again;
	int mode;
	int over;
	int oldPause;

	again = 1;
	// [A] psx-pc: ResetGraph(1); left out
	// [A] psx-pc: SetVideoMode(0); left out
	// [A] psx-pc: SetDispMask(0); left out
	gMissionCompletionState = 0;
	for ( ;; )
	{
		gReplayEnded = 0;
		if ( gTrainingDemoShown != 0 && gDoTraining != 0 )
		{
			InitTrainingReplay();
		}
		else
		{
			if ( gTrainingDemoShown == 0 && gDoTraining != 0 )
				LoadedLevel = -1;
			if ( NewLevel == 1 )
				ShowLoadingScreen("GFX\\GLOAD.TIM", 1);
			// [A] psx-pc: SetDispMask(1); left out
			GameInit();
			if ( gDoTraining == 1 )
				InitInterviewTasks();
		}

		GameLoop();
		if ( NoPlayerControl == 1 )
		{
			if ( game_over == 5 )
				game_over = 4;
			else if ( game_over == 4 )
			{
				if ( gLoadedReplay != 0 )
				{
					gLoadedReplay = 0;
					game_over = 0;
					again = 0;
				}
				else if ( gMissionCompletionState == 1 )
				{
					gMissionCompleted = 1;
					if ( quick_replay == 1 )
					{
						game_over = 1;
						gReplayEnded = 1;
						quick_replay = 0;
					}
					else
						game_over = 6;
				}
				else if ( quick_replay == 1 )
				{
					gReplayEnded = 1;
					quick_replay = 0;
					game_over = 1;
				}
				else
					game_over = 3;
			}
		}

		switch ( game_over )
		{
			case 1:
				if ( gDoInterview == 1 )
				{
					mode = PM_GAMEOVER;
					if ( gMissionCompleted == 0 )
						gMissionCompletionState = 0;
					else
					{
						gMissionCompletionState = 1;
						mode = PM_COMPLETE;
					}
				}
				else if ( gReplayEnded == 0 )
				{
					mode = PM_GAMEOVER;
					if ( mission.objective == 4080 )
						gMissionCompletionState = 0;
					else
					{
						gMissionCompletionState = 1;
						mode = PM_COMPLETE;
					}
				}
				else
				{
					mode = PM_COMPLETE;
					if ( gMissionCompletionState == 0 )
						mode = PM_GAMEOVER;
				}
				again = ShowPauseMenu(mode);
				switch ( again )
				{
					case 2:
						gMissionCompleted = 0;
						quick_replay = 0;
						again = 0;
						if ( GameType == GT_MISSION )
							mission.objective = 4080;
						break;
					case 3:
						over = game_over;
						again = 1;
						NoPlayerControl = 1;
						game_over = 0;
						saved_game_over = over;
						break;
					case 1:
						if ( GameType >= GT_TRAILBLAZER || GameType == GT_MISSION )
						{
							if ( gDoInterview != 0 )
							{
								NoPlayerControl = 0;
								FadeOutWithDrawGame(&oldPause);
								if ( gMissionCompleted != 0 )
								{
									game_over = 1;
									again = 0;
								}
								else
									game_over = 0;
							}
							ReplayMode = 0;
							NoPlayerControl = 0;
							FadeOutWithDrawGame(&oldPause);
							game_over = 0;
						}
						// NOTE: Hex-Rays prints a long gDoTraining/gDoInterview/gTrainingDemo
						// condition that reduces to this.
						else if ( gDoTraining != 0 && gTrainingDemo != 0 )
						{
							game_over = 3;
							again = 0;
						}
						else
						{
							game_over = 1;
							again = 0;
						}
						break;
					default:
						break;
				}
				break;
			case 2:
				quick_replay = 0;
				again = 0;
				if ( GameType == GT_MISSION || GameType >= GT_TRAILBLAZER )
				{
					gExitLadder = -1;
					mission.objective = 4080;
				}
				break;
			case 3:
				if ( GameType == GT_DIRTTRACK )
					ReplayMode = 0;
				game_over = 0;
				FadeOutWithDrawGame(&oldPause);
				NoPlayerControl = 0;
				game_over = 0;
				CameraCnt = 0;
				break;
			case 4:
				// NOTE: as FadeOutWithDrawGame, but FrameCnt is not reset here
				oldPause = pauseflag;
				pauseflag = 1;
				SetupScreenFade(0, 255, 8);
				FadingScreen = 1;
				do
					DrawGame();
				while ( FadingScreen == 1 );
				// [A] psx-pc: SetDispMask(0); left out
				pauseflag = oldPause;
				over = game_over;
				again = 1;
				NoPlayerControl = 1;
				game_over = 0;
				saved_game_over = over;
				break;
			case 6:
				quick_replay = 0;
				again = 0;
				break;
			case 7:
				SetViewCentreX(0.5f);	// [A] psx-pc: SetGeomOffset(256, 120)
				again = 0;
				gDoCredits = 0;
				aspect.m[0][0] = 6553;
				break;
			default:
				again = 0;
				break;
		}

		NewLevel = 0;
		if ( again == 1 )
			continue;
		if ( game_over != 7 )
		{
			oldPause = pauseflag;
			pauseflag = 1;
			SetupScreenFade(0, 255, 8);
			FadingScreen = 1;
			do
				DrawGame();
			while ( FadingScreen == 1 );
			// [A] psx-pc: SetDispMask(0); left out
			pauseflag = oldPause;
		}
		gMissionReplaying = 0;
		gMissionRecording = 0;
		TheRecordingCar = 0;
		NoPlayerControl = 0;
		// [A] psx-pc: SetDispMask(0); left out
		EnableDisplay();
		// [A] psx-pc: ClearImage of the 512x512 VRAM area left out (stage 4)
		// [A] psx-pc: DrawSync(0); left out
		// [A] psx-pc: SetDispMask(1); left out
		return;
	}
}

// [0x1C1B00] [D] [A]
// NOTE: psx-pc: SetDispMask left out until the PC display (stage 4).
int ReInitFrontend(void)
{
	// [A] psx-pc: SetDispMask(0); left out
	SetFEDrawMode();
	LoadFrontendScreens();
	InitFrontendSound();
	fe_offset_x = 0;
	fe_offset_y = 0;
	EnableDisplay();
	return 1;
}

// [0x1CB290] [D] [A]
// NOTE: psx-pc: the PSX display and OT calls left out until the PC drawing (stage 4).
void FlatInit(void)
{
	int saved_level;

	// [A] psx-pc: SetDispMask(0); left out
	// [A] psx-pc: ClearOTagR(current->ot, 4224); left out
	// [A] psx-pc: ClearOTagR(last->ot, 4224); left out
	// [A] psx-pc: ResetGraph(1); left out
	// [A] psx-pc: SetVideoMode(0); left out
	ShowLoadingScreen("GFX\\GLOAD.TIM", 1);
	LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
	saved_level = GameLevel;
	GameLevel = 4;
	GameInit();
	GameLevel = saved_level;
	LoadMotelAnswerphoneIcons();
	DisableDisplay();
	SetupDrawBuffer();
	EnableDisplay();
	srand(0x1234u);
	cameraview = 0;
	FrameCnt = 0;
	// [A] psx-pc: SetDispMask(1); left out
}
