#include "driver.h"
/* Driver 1 PSX - mission scripting (DMS interpreter) and objectives.
   IDA folder: GAME/DMS.C, addresses 0x68020-0x6B4E4.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */
#include "game/draw2d.h"	/* [A] psx-pc: the PC HUD space of the texts */
#include "mission/dmscompile.h"	/* [A] psx-pc: the text scripts (.dms) */

#ifndef NULL
#define NULL 0
#endif

/* NOTE: file-local layouts from IDA (psx/types/game.h, dms_commands.h);
   propose moving the shared MISSION_PSX / CAR_DATA / DMSVariable types to a
   common header. */


/* The mission variables a script can set (by index), with their defaults; set by
   InitMissionVariables. DMSVAR_TEXT entries are text: data is set to the text.
   [A] psx-pc: the default text is the line default_val of the mission texts (MTXT_*) in place of default_str. */

DMSVariable DmsVars[NUM_DMS_VARS] =
{
	{ DMSVAR_TEXT, NULL, NULL, 0 },
	{ DMSVAR_INT, &FelonyRating, NULL, 5 },
	{ DMSVAR_INT, NULL, NULL, 0 },
	{ DMSVAR_INT, &mission.objective, NULL, 0 },
	{ DMSVAR_INT, NULL, NULL, 0 },
	{ DMSVAR_TEXT, NULL, NULL, 0 },
	{ DMSVAR_INT, &max_active_cops, NULL, 0 },
	{ DMSVAR_TEXT, NULL, NULL, 0 },
	{ DMSVAR_INT, &gUseBadGuyModel, NULL, 0 },
	{ DMSVAR_INT, &gUseCopModel, NULL, 1 },
	{ DMSVAR_INT, &MaxPlayerDamage, NULL, 22000 },
	{ DMSVAR_INT, &mission.id, NULL, 0 },
	{ DMSVAR_INT, &player_damage_factor, NULL, 4096 },
	{ DMSVAR_INT, &gNeedToLoseTail, NULL, 0 },
	{ DMSVAR_INT, NULL, NULL, 0 },
	{ DMSVAR_INT, &gCopRespawnTime, NULL, 300 },
	{ DMSVAR_INT, &scare_target, NULL, 0 },
	{ DMSVAR_TEXT, NULL, NULL, 0 },
	{ DMSVAR_INT, NULL, NULL, 0 },
	{ DMSVAR_INT, &gNeedToLoseTail, NULL, 0 },
	{ DMSVAR_TEXT, NULL, NULL, MTXT_LoseTheTailDefault },
	{ DMSVAR_TEXT, NULL, NULL, MTXT_YouveWreckedYourCar },
	{ DMSVAR_TEXT, NULL, NULL, MTXT_YouLostYourTarget },
	{ DMSVAR_TEXT, NULL, NULL, MTXT_ManHeGotAway },
	{ DMSVAR_INT, NULL, NULL, -1 },
	{ DMSVAR_INT, NULL, NULL, -1 },
	{ DMSVAR_INT, NULL, NULL, -1 },
	{ DMSVAR_INT, NULL, NULL, -1 },
	{ DMSVAR_INT, NULL, NULL, -1 },
	{ DMSVAR_INT, NULL, NULL, -1 },
	{ DMSVAR_INT, &gChaseHQMode, NULL, 0 },
	{ DMSVAR_INT, &gChaseModeHitsRequired, NULL, 100 },
	{ DMSVAR_INT, &mission.maxSpeedEnable, NULL, 0 },
	{ DMSVAR_INT, &mission.max_speed, NULL, 0 },
	{ DMSVAR_INT, &mission.field_2C8, NULL, 0 },
	{ DMSVAR_INT, &mission.show_all_targets, NULL, 0 },
	{ DMSVAR_TEXT, NULL, NULL, MTXT_SlowDown },
	{ DMSVAR_INT, &EventTrigger, NULL, 0 },
	{ DMSVAR_INT, &mission.target_timeout, NULL, 0 },
	{ DMSVAR_INT, &gDoInterview, NULL, 0 },
	{ DMSVAR_INT, &gDoTraining, NULL, 0 },
	{ DMSVAR_INT, &mission.target_mode, NULL, 0 },
	{ DMSVAR_INT, &gCopsSpeedScale, NULL, 4096 },
	{ DMSVAR_INT, &gCopsPowerScale, NULL, 4096 },
	{ DMSVAR_INT, &gBatterPlayer, NULL, 0 },
	{ DMSVAR_INT, &mission.multiple_commands, NULL, 1 },
	{ DMSVAR_INT, &gMinimumCops, NULL, 0 },
	{ DMSVAR_INT, &gCopData.autoMaxPowerScaleLimit, NULL, 819 },
	{ DMSVAR_INT, &gCopData.autoDesiredSpeedScaleLimit, NULL, 819 },
	{ DMSVAR_INT, &gCopData.autoRespawnScaleLimit, NULL, 2048 },
	{ DMSVAR_INT, &Roadblock.copRespawnTime, NULL, 0 },
	{ DMSVAR_INT, &gCopData.autoBatterPlayerTrigger, NULL, 3072 },
	{ DMSVAR_INT, &showMissionTarget, NULL, 1 },
	{ DMSVAR_INT, &gCopData.immortal, NULL, 0 },
	{ DMSVAR_INT, &felonyData.pursuitFelonyScale, NULL, 2048 },
	{ DMSVAR_INT, &mission.total, NULL, 0 },
	{ DMSVAR_INT, &DamageBar.active, NULL, 0 },
	{ DMSVAR_INT, &gCopData.roadblockTrigger, NULL, 1638 },
	{ DMSVAR_INT, &mission.count, NULL, 0 },
	{ DMSVAR_INT, &mission.speech_flags, NULL, 0 },
	{ DMSVAR_INT, &mission.speech_delay, NULL, 120 },
	{ DMSVAR_INT, &mission.speech_delay_range, NULL, 150 },
	{ DMSVAR_INT, &mission.num_laps, NULL, 0 },
	{ DMSVAR_INT, &mission.lap_count, NULL, 0 },
	{ DMSVAR_TEXT, NULL, NULL, 0 },
	{ DMSVAR_TEXT, NULL, NULL, 0 },
	{ DMSVAR_INT, &FelonyBar.active, NULL, 1 },
	{ DMSVAR_INT, &gPuppyDogCop, NULL, 0 },
	{ DMSVAR_INT, &gCopData.cutOffPowerScale, NULL, 512 },
	{ DMSVAR_INT, &gMissionSfxOn, NULL, 0 },
	{ DMSVAR_INT, &gMissionSfxPitch, NULL, 6000 },
	{ DMSVAR_INT, &mission.field_108, NULL, 0 },
	{ DMSVAR_INT, &mission.targetCarId, NULL, 23 }
};

static const signed char DmsCommandSize[115] =
{
	0, 4, -8, 8, 28, 0, 0, 4, 4, 8, 4, 4, 8, 8, 8, 8, 12, 12, 0, 12,
	-8, 4, -12, 0, 8, 16, 4, 4, 4, 4, 4, 4, 0, 40, 8, 8, 4, 4, 8, 4,
	4, 8, 0, 0, 0, 0, 0, 0, 4, 4, 4, 8, 8, 8, 28, 4, 4, 8, 4, 8,
	8, 4, 0, 4, 8, 8, 4, 8, 8, 20, -12, 24, 0, 0, 8, 0, 0, 4, 4, 0,
	32, 0, 24, 12, 8, 16, -4, 4, 4, 4, 4, 4, 12, 16, -4, 20, 12, 12,
	16, 4, 4, 4, 4, 16, -8, 8, 8, 4, 8, 16, 8, 8, 16, 12, 8
};

/* The script index in MISSION.BLK by mission number: missions up to last start at index
   end - (last - missionnum). */
MISSION_LOOKUP MissionLookup[12] =
{
	{ 44, 43 }, { 64, 55 }, { 73, 59 }, { 87, 67 }, { 97, 75 }, { 103, 79 },
	{ 117, 87 }, { 127, 95 }, { 139, 105 }, { 158, 113 }, { 174, 118 }, { 183, 122 }
};	/* 0x8C1E8 */

// The texts in the scripts of MISSION.BLK (and of game/carnage.c), by the id of their translation.
static char *missionScriptTexts[MTXT_COUNT] =
{
	[MTXT_TitleTheBankJob] = "THE BANK JOB",
	[MTXT_LoseTheTail] = "Lose the tail.",
	[MTXT_TooLateMissionFailed] = "Too late. Mission failed.",
	[MTXT_GetToTheBank] = "Get to the bank.",
	[MTXT_TooEarlyComeBackLater] = "Too Early. Come back later.",
	[MTXT_GetToTheLockUp] = "Get to the lock up.",
	[MTXT_WellDone] = "Well done!",
	[MTXT_TitleHideTheEvidence] = "HIDE THE EVIDENCE",
	[MTXT_TakeItToTheBreakers] = "Take it to the breakers.",
	[MTXT_TitleTiccosRide] = "TICCO'S RIDE",
	[MTXT_PickUpTicco] = "Pick up Ticco.",
	[MTXT_TakeHimWhereHeWantsToGo] = "Take him where he wants to go.",
	[MTXT_TitleCaseForAKey] = "CASE FOR A KEY",
	[MTXT_GoMeetThem] = "Go meet them.",
	[MTXT_TitleTheCleanUp] = "THE CLEAN UP",
	[MTXT_PickUpTheCar] = "Pick up the car.",
	[MTXT_TitleTannerMeetsRufus] = "TANNER MEETS RUFUS",
	[MTXT_GoAndMeetRufus] = "Go and meet Rufus.",
	[MTXT_TitleBustOutJeanPaul] = "BUST OUT JEAN PAUL",
	[MTXT_RamTheArmouredCar] = "Ram the armoured car.",
	[MTXT_TitlePayback] = "PAYBACK",
	[MTXT_GetToTheFirstRestaurant] = "Get to the first restaurant.",
	[MTXT_TakeOutRestaurantTwo] = "Take out restaurant two.",
	[MTXT_SmashRestaurantThree] = "Smash restaurant three.",
	[MTXT_WreckTheFourthRestaurant] = "Wreck the fourth restaurant.",
	[MTXT_RamTheLastRestaurant] = "Ram the last restaurant.",
	[MTXT_TitleSuperflyDrive] = "SUPERFLY DRIVE",
	[MTXT_TheCarsTooBeatUpMissionFailed] = "The car's too beat up. Mission failed.",
	[MTXT_TakeThisPuppyHome] = "Take this puppy home.",
	[MTXT_TitleAShipmentsComingIn] = "A SHIPMENT'S COMING IN",
	[MTXT_PickUpTheHardware] = "Pick up the hardware.",
	[MTXT_GetOutOfThereAndBackToTheMotel] = "Get out of there and back to the motel.",
	[MTXT_TitleBaitForATrap] = "BAIT FOR A TRAP",
	[MTXT_WreckHisCar] = "Wreck his car.",
	[MTXT_GetOutOfHereYouveBeenDoubleCrossed] = "Get out of here, you've been double crossed!",
	[MTXT_DontLoseHim] = "Don't lose him.",
	[MTXT_TitleTakeOutDiangiosCar] = "TAKE OUT DI'ANGIO'S CAR",
	[MTXT_TooSlowMan] = "Too slow man.",
	[MTXT_RamHim] = "Ram him!",
	[MTXT_TitleTheInformant] = "THE INFORMANT",
	[MTXT_TooLateSheGotAwayMissionFailed] = "Too late. She got away. Mission failed.",
	[MTXT_CatchJesse] = "Catch Jesse.",
	[MTXT_GoodJob] = "Good Job.",
	[MTXT_TitleTheCasinoJob] = "THE CASINO JOB",
	[MTXT_GetToTheCasino] = "Get to the Casino.",
	[MTXT_GetToTheWarehouse] = "Get to the warehouse.",
	[MTXT_TitleTheBriefcase] = "THE BRIEFCASE",
	[MTXT_GetToLevys] = "Get to Levy's.",
	[MTXT_GetToSonomaLiquors] = "Get to Sonoma Liquors.",
	[MTXT_GetYourselfToRussianHill] = "Get yourself to Russian Hill.",
	[MTXT_GetYourselfToMaupins] = "Get yourself to Maupin's.",
	[MTXT_TitleGunsInTheTrunk] = "GUNS IN THE TRUNK",
	[MTXT_GetToFishermansWharf] = "Get to Fisherman's Wharf.",
	[MTXT_TitleVisitToTheMall] = "VISIT TO THE MALL",
	[MTXT_GoShopping] = "Go shopping.",
	[MTXT_GetToTheYard] = "Get to the yard.",
	[MTXT_TitleTaxi] = "TAXI!",
	[MTXT_YouDidntFreakHimEnoughMissionFailed] = "You didn't freak him enough. Mission failed.",
	[MTXT_ScareHim] = "Scare him!",
	[MTXT_MissionSuccessful] = "Mission Successful!",
	[MTXT_TitleInThePickup] = "IN THE PICKUP",
	[MTXT_YouSplitTheCrateMissionFailed] = "You split the crate. Mission failed.",
	[MTXT_GetOutOfThereWatchTheCrate] = "Get out of there. Watch the crate.",
	[MTXT_TitleCosyToTheChopper] = "COSY TO THE CHOPPER",
	[MTXT_TooLateCosysBeenCaughtMissionFailed] = "Too late. Cosy's been caught. Mission failed.",
	[MTXT_PickUpCosy] = "Pick up Cosy",
	[MTXT_GetHimToTheChopper] = "Get him to the chopper.",
	[MTXT_TooLateCosyMissedTheChopperMissionFailed] = "Too late. Cosy missed the chopper. Mission failed.",
	[MTXT_TitleTheChinatownPickUp] = "THE CHINATOWN PICK UP",
	[MTXT_PickThemUp] = "Pick them up.",
	[MTXT_ToTheCrib] = "To the Crib!",
	[MTXT_YouveHadATailSinceYouPickedThemUpLoseHim] = "You've had a tail since you picked them up.  Lose him.",
	[MTXT_TitleTheMercyMission] = "THE MERCY MISSION",
	[MTXT_TooLateTheyGotTiredOfWaiting] = "Too late. They got tired of waiting.",
	[MTXT_TitleTheSetUp] = "THE SET UP",
	[MTXT_GetToTheGarage] = "Get to the garage.",
	[MTXT_ItsASetUpGetBackToTheMotel] = "It's a set up.  Get back to the Motel",
	[MTXT_TitleTheHydeStreetPickUp] = "THE HYDE STREET PICK UP",
	[MTXT_TooLateTheCopsGotRossMissionFailed] = "Too late. The cops got Ross. Mission failed.",
	[MTXT_GoGetRoss] = "Go get Ross.",
	[MTXT_TakeHimToCastaldi] = "Take him to Castaldi.",
	[MTXT_TitleTannerAndSlater] = "TANNER AND SLATER",
	[MTXT_StopSlaterSmashIntoHim] = "Stop Slater. Smash into him.",
	[MTXT_TitleStealACopCar] = "STEAL A COP CAR",
	[MTXT_GetTheCarToTheLockup] = "Get the car to the lockup.",
	[MTXT_TitleLuckyToTheDocs] = "LUCKY TO THE DOC'S",
	[MTXT_TooLateLuckysBoughtItMissionFailed] = "Too late. Lucky's bought it. Mission failed.",
	[MTXT_GoGetLucky] = "Go get Lucky.",
	[MTXT_GetLuckyToTheDocs] = "Get Lucky to the Doc's.",
	[MTXT_TitleTheChase] = "THE CHASE",
	[MTXT_TooLateDuvalsGotClearMissionFailed] = "Too late. Duval's got clear. Mission Failed.",
	[MTXT_StopDuval] = "Stop Duval.",
	[MTXT_TitleMaya] = "MAYA",
	[MTXT_TooSlowMayasDeadMissionFailed] = "Too slow. Maya's dead. Mission failed.",
	[MTXT_QuickGetMaya] = "Quick, get Maya.",
	[MTXT_GetHerToTheHospital] = "Get her to the hospital.",
	[MTXT_TitleTheMaddoxHit] = "THE MADDOX HIT",
	[MTXT_PickUpTheHitmen] = "Pick up the hitmen.",
	[MTXT_GetToTheChineseTheatre] = "Get to the Chinese Theatre.",
	[MTXT_TitleLuckyToTheCrib] = "LUCKY TO THE CRIB",
	[MTXT_PickUpTheGangsters] = "Pick up the gangsters.",
	[MTXT_GetHimOutOfThere] = "Get him out of there.",
	[MTXT_TakeLuckyHome] = "Take Lucky home.",
	[MTXT_TitleTheBeverlyHillsGetaway] = "THE BEVERLY HILLS GETAWAY",
	[MTXT_GetToBeverlyHills] = "Get to Beverly Hills.",
	[MTXT_ShitTheCopsUseTheSafehouseInstead] = "Shit, the cops. Use the safehouse instead.",
	[MTXT_MissionCompletedWellDone] = "Mission Completed. Well Done!",
	[MTXT_TitleTheTestRun] = "THE TEST RUN",
	[MTXT_TitleGrandCentralStationSwitch] = "GRAND CENTRAL STATION SWITCH",
	[MTXT_MeetTheContact] = "Meet the contact.",
	[MTXT_TitleLuthersHeapOJunk] = "LUTHER'S HEAP O' JUNK",
	[MTXT_ManYouveTotalledTheCarItAintGoinNowhere] = "Man you've totalled the car! It ain't goin' nowhere.",
	[MTXT_TakeThisHeapOfJunkToTheYard] = "Take this heap of junk to the yard.",
	[MTXT_TitleTheAccident] = "THE ACCIDENT",
	[MTXT_CauseTheAccident] = "Cause the accident.",
	[MTXT_TitleTheRescue] = "THE RESCUE",
	[MTXT_GetThemOutOfThere] = "Get them out of there.",
	[MTXT_TitleTakeACab] = "TAKE A CAB",
	[MTXT_BringTheCabIn] = "Bring the cab in.",
	[MTXT_MissionCompleted] = "Mission Completed.",
	[MTXT_TitleTrashGrangersWheels] = "TRASH GRANGER'S WHEELS",
	[MTXT_TooSlowACarsGotThrough] = "Too Slow. A car's got through.",
	[MTXT_WreckGrangersCar] = "Wreck Granger's car.",
	[MTXT_BustedMissionFailed] = "Busted. Mission failed.",
	[MTXT_GetBackToYourMotel] = "Get back to your Motel.",
	[MTXT_TitleTakeOutGrangersBoys] = "TAKE OUT GRANGER'S BOYS",
	[MTXT_TrackDownGrangersGang] = "Track down Granger's gang.",
	[MTXT_HesWrecked] = "He's wrecked.",
	[MTXT_ThreeCarsLeft] = "Three cars left.",
	[MTXT_TwoCarsLeft] = "Two cars left.",
	[MTXT_HesHistory] = "He's history.",
	[MTXT_OneCarLeft] = "One car left.",
	[MTXT_WellDoneYouveTrashedAllTheirCars] = "Well Done! You've trashed all their cars!",
	[MTXT_TitleTheNegatives] = "THE NEGATIVES",
	[MTXT_GetThoseNegs] = "Get those negs.",
	[MTXT_GoodJobYouGotHim] = "Good Job. You got him!",
	[MTXT_TitleRiteOfPassage] = "RITE OF PASSAGE",
	[MTXT_TooSlowThatTimesEmbarrassingMissionFailed] = "Too Slow. That time's embarrassing. Mission Failed.",
	[MTXT_TitleTheAliSituation] = "THE ALI SITUATION",
	[MTXT_SaveAli] = "Save Ali.",
	[MTXT_TakeHerHome] = "Take her home.",
	[MTXT_TitleThePresidentsRun] = "THE PRESIDENT'S RUN",
	[MTXT_GetThePresidentOutOfThere] = "Get the President out of there.",
	[MTXT_GetTheHellOutOfThere] = "Get the hell out of there!",
	[MTXT_GetJeanPaulOutOfThere] = "Get Jean-Paul out of there.",
	[MTXT_MakeTheExchange] = "Make the exchange.",
	[MTXT_ChaseTheBoat] = "Chase the boat.",
	[MTXT_GoMakeTheExchange] = "Go make the exchange.",
	[MTXT_GoMakeTheDrop] = "Go make the drop.",
	[MTXT_NoTraceOfMojoMissionFailed] = "No trace of Mojo. Mission failed.",
	[MTXT_ItsTheCopsGetOutOfThere] = "It's the cops! Get out of there.",
	[MTXT_GetToGrandCentral] = "Get to Grand Central.",
	[MTXT_YoureBeingTailed] = "You're being tailed.",
	[MTXT_HitTheCheckpoints] = "Hit the checkpoints.",
	[MTXT_Checkpoint1] = "Checkpoint 1.",
	[MTXT_Checkpoint2] = "Checkpoint 2.",
	[MTXT_Checkpoint3] = "Checkpoint 3.",
	[MTXT_Checkpoint4] = "Checkpoint 4.",
	[MTXT_Finished] = "Finished!",
	[MTXT_Checkpoint5] = "Checkpoint 5.",
	[MTXT_Checkpoint6] = "Checkpoint 6.",
	[MTXT_OutOfTime] = "Out of time!",
	[MTXT_Title3] = "3",
	[MTXT_Title2] = "2",
	[MTXT_Title1] = "1",
	[MTXT_TitleGo] = "GO",
	[MTXT_Lap] = "Lap",
	[MTXT_Carnage] = "Carnage!",
};

/* module tuning */
#define DMS_INFORM_FRAMES		300		/* inform_count when a target message (TARGET_FLAG_*) first shows */
#define DMS_BONUS_FRAMES		60		/* bonus_timer: how long the added seconds show */
#define DMS_GAMEOVER_DELAY		60		/* frames from a failed objective to game_over */
#define DMS_ZONE_RADIUS			3000	/* IsCarInMissionZone */
#define DMS_WINDOW_FELONY		34		/* FelonyRating added per frame inside a target while the window is open */
#define DMS_FELONY_LEVEL_STEP	430		/* DMS_COM_FORCEFELONYRATING: FelonyRating per level above 1 */
#define DMS_TIMER_STEP			546		/* the mission timer per frame (MISSION_TIME_SECOND / 30) */
#define DMS_TIMER_MAX			(3600 * MISSION_TIME_SECOND)	/* 58982400: the count-up cap, one hour */
#define DMS_FRAMES_PER_SECOND	30		/* DMS_COM_WAIT and the chase replay timer */
#define DMS_TARGET_SWITCH_DIST	400		/* mission_target moves when the next target is more than this further */
#define DMS_NO_DISTANCE			0x7FFFFFFF	/* HandleMissionTarget: an inactive or reached target */
#define DMS_SCRIPT_SIZE			3072	/* SetupMissionMalloc: the bytes kept for the loaded script */
#define DMS_LIST_END			0x7FFFFFFF	/* ends the DMS_COM_LOADTRAIL list */
#define DMS_WEATHER_COUNT		128		/* gRainCount / gSnowCount for DMS_COM_RAINING / DMS_COM_SNOWING */
#define DMS_MUSIC_OFFSET		3		/* gMusicType = (missionnum + DMS_MUSIC_OFFSET) & DMS_MUSIC_MASK */
#define DMS_MUSIC_MASK			7
#define DMS_NO_FLYBY_MISSION	18		/* DMS_COM_FLYBY: this mission starts without the fly-by */
#define DMS_OBJ_DONE			0x8000	/* MissionHandler: an objective with this bit is complete */

/* DMS_COM_97: the target position */
#define DMS_POS_TARGET_CAR		-2		/* mission->targetCar */
#define DMS_POS_EVENT			-1		/* EventTargetPosition */

/* MISSION_SOUND_PSX.flags */
#define MSOUND_ON				0x01	/* plays once delay runs out, then clears */
#define MSOUND_TYPE				0x06
#define MSOUND_SPEECH			0x00	/* PlaySpeech(sample) */
#define MSOUND_2D				0x02	/* StartSound */
#define MSOUND_3D				0x04	/* Start3DSoundVolPitch at position */

/* MISSION_PSX.speech_flags */
#define MSPEECH_ON				0x01	/* random speech from speech_list */
#define MSPEECH_PURSUIT_ONLY	0x02	/* only while the cops know the player and are angry */

/* Data in address order (0x96FBC..0xBE9B4). All are global in the IDB. */
char gWaitForTargetCar;			/* 0x96FBC */
/* HitLeadCar (0x97088) is in main.c's data. */
int mission_target_set;			/* 0x975DC */
int showMissionTarget;			/* 0x975EC */
int zone_check_frame;			/* 0x97784 */
int zone_check_result;			/* 0x97788 */
char *MissionMallocPtr;			/* 0x9778C */
int gMusicType;					/* 0x977A0 */
MISSION_TARGET_PSX *mission_target;	/* 0x977AC */
/* NOTE: invented name; 0xBE9B4, nearest target position used by the maps and
   the target camera; propose moving it to a shared mission header. */
IVECTOR mission_target_pos;		/* 0xBE9B4 */

// [A]
// NOTE: added - resets a mission target to the defaults; inline in the original
// (InitialiseMissionDefaults, AddMissionZone, DMS_COM_SETTARGET, DMS_COM_69).
static void ResetMissionTarget(MISSION_TARGET_PSX *target)
{
	target->radius = TARGET_DEFAULT_RADIUS;
	target->outer_radius = TARGET_DEFAULT_OUTER_RADIUS;
	target->timeout = TARGET_DEFAULT_TIMEOUT;
	target->flags = 0;
	target->position = NULL;
	target->field_14 = TARGET_DEFAULT_FIELD_14;
	target->field_18 = NULL;
	target->arrow_height = TARGET_DEFAULT_ARROW_HEIGHT;
	target->offset[0] = 0;
	target->offset[1] = 0;
	target->offset[2] = 0;
}

// [A]
// NOTE: added - the ground (x, z) distance between two positions, inline in IsCarInMissionZone
// and HandleMissionTarget: the longer side over the sine or cosine of its ratan2 angle. A side
// above 0x7FFFF is divided before the scale (by 512, then times 8) so it does not overflow.
static unsigned int MissionDistance(IVECTOR *a, IVECTOR *b)
{
	int dx, dz;
	int angle;
	int side, t;

	dx = a->vx - b->vx;
	if (dx < 0)
		dx = b->vx - a->vx;

	dz = a->vz - b->vz;
	if (dz < 0)
		dz = b->vz - a->vz;

	angle = ratan2(dz, dx);

	/* 45..135 degrees (mod 180): z is the longer side */
	if ((unsigned int)((angle & 0x7FF) - 512) <= 1024)
	{
		t = RSIN(angle);
		side = dz;
	}
	else
	{
		t = RCOS(angle);
		side = dx;
	}

	if (side <= 0x7FFFF)
		return (side << 12) / t;

	return 8 * ((side << 9) / t);
}

// [A]
// NOTE: added - reads and writes a DMS variable. gChaseModeHitsRequired (DMSV_CHASE_HITS) is a
// short here (see InitMissionVariables); the original accesses every variable as an int.
static int GetDmsVar(DMSVariable *var)
{
	if (var == &DmsVars[DMSV_CHASE_HITS])
		return *(short *)var->data;

	return *(int *)var->data;
}

static void SetDmsVar(DMSVariable *var, int value)
{
	if (var == &DmsVars[DMSV_CHASE_HITS])
		*(short *)var->data = value;
	else
		*(int *)var->data = value;
}

/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x8B9E8 */
IVECTOR *mcsLookTargets[4] =
{
	(IVECTOR *)&EventTargetPosition, (IVECTOR *)((char *)&pedestrians + 1672),
	(IVECTOR *)((char *)&pedestrians + 1584), (IVECTOR *)((char *)&pedestrians + 1496),
};
char gHaveStoredData;	/* 0x967DC */
int gChaseHQMode = 1;	/* 0x9686C */
short gChaseModeHitsRequired = 20000;	/* 0x96E78 */
int scare_target;	/* 0x97790 */
int gNeedToLoseTail;	/* 0x97794 */
MCS_DATA mcsData;	/* 0xC017C */

// [0x68020] [D]
// NOTE: name invented. Adds seconds to the mission timer; unless quiet they show as bonus
// seconds for DMS_BONUS_FRAMES.
void AddMissionHitPenalty(MISSION_PSX *mission, int seconds, char quiet)
{
	mission->timer += seconds * MISSION_TIME_SECOND;

	if (quiet == 0)
	{
		mission->bonus_timer = DMS_BONUS_FRAMES;
		mission->bonus_seconds += seconds;
	}
}

// [0x68054] [D]
// NOTE: name invented. Returns 1 if position is within DMS_ZONE_RADIUS of an active target
// (the zones of AddMissionZone).
int IsCarInMissionZone(MISSION_PSX *mission, IVECTOR *position)
{
	MISSION_TARGET_PSX *target;

	for (target = mission->targets; target < mission->targets + MAX_MISSION_TARGETS; target++)
	{
		if ((target->flags & TARGET_FLAG_ACTIVE) == 0)
			continue;

		if (MissionDistance(target->position, position) < DMS_ZONE_RADIUS)
			return 1;
	}

	return 0;
}

// [0x6821C] [D]
// NOTE: name invented. With MISSION_FLAG_NO_TARGET_PULSE set, adds a second to the timer
// (shown as a bonus) every frame the player car is in a mission zone; the zone test runs once
// per frame (CameraCnt).
void CheckMissionBuildingHit(MISSION_PSX *mission)
{
	if ((mission->flags & MISSION_FLAG_NO_TARGET_PULSE) == 0)
		return;

	if (CameraCnt != zone_check_frame)
	{
		zone_check_frame = CameraCnt;
		zone_check_result = IsCarInMissionZone(mission, &car_data[0].location);
	}

	if (zone_check_result != 0)
	{
		mission->bonus_timer = DMS_BONUS_FRAMES;
		mission->bonus_seconds++;
		mission->timer += MISSION_TIME_SECOND;
	}
}

// [0x682C0] [D]
// NOTE: name invented. Puts a car back to a saved position, direction and damage (the player
// car also gets its felony back); DawnCount and the mission timer come from
// mission.start_data, whatever data is.
void RestoreCarState(CAR_DATA *cp, SAVED_PLAYER_POS_PSX *data)
{
	int i;

	cp->location.vx = data->vx;
	cp->location.vy = data->vy;
	cp->location.vz = data->vz;
	cp->direction = data->direction;

	for (i = 0; i < 6; i++)
		cp->damage[i] = data->damage[i];

	cp->needsDenting = 1;
	cp->totalDamage = data->totaldamage;

	if (cp == car_data)
		FelonyRating = data->felony;

	DawnCount = mission.start_data.dawn_count;
	mission.timer = mission.start_data.timer;
}

// [0x68360] [D]
// NOTE: invented name. Keeps DMS_SCRIPT_SIZE bytes at mallocptr for the mission script.
void SetupMissionMalloc(void)
{
	MissionMallocPtr = mallocptr;
	mallocptr += DMS_SCRIPT_SIZE;
}

// [0x68384] [D]
// Clears the mission state, keeping end_data, start_data, saved_car and the record
// times; resets the targets and every mission variable to its default.
void InitialiseMissionDefaults(MISSION_PSX *mission)
{
	SAVED_PLAYER_POS_PSX start_data;
	SAVED_PLAYER_POS_PSX end_data;
	SAVED_CAR_POS_PSX saved_car;
	int record_time, best_lap, record_lap, record_count;
	MISSION_TARGET_PSX *target;
	int i;

	start_data = mission->start_data;
	end_data = mission->end_data;
	record_time = mission->record_time;
	best_lap = mission->best_lap;
	record_lap = mission->record_lap;
	record_count = mission->record_count;
	saved_car = mission->saved_car;

	memset(mission, 0, sizeof(MISSION_PSX));

	mission->saved_car = saved_car;
	mission->end_data = end_data;
	mission->start_data = start_data;
	mission->record_time = record_time;
	mission->best_lap = best_lap;
	mission->record_lap = record_lap;
	mission->record_count = record_count;

	gPlayerCarModelType = 0;
	gDoCrates = 0;

	/* NOTE: the original resets the targets of the global mission, not of the argument
	   (the only callers pass &mission). */
	target = mission->targets;

	for ( i = 0; i < MAX_MISSION_TARGETS; i++, target++ )
		ResetMissionTarget(target);

	InitMissionVariables();
	InitTaxiSounds((short *)taxiScareFlags);
	FreakBar.active = 0;

	mission->last_lap = MISSION_NO_LIMIT;
	mission->best_lap = MISSION_NO_LIMIT;
	mission->active = 1;
	mission->flags |= MISSION_FLAG_PLAYER_DAMAGE;
}

// [0x686BC] [D] [A]
// NOTE: D2/PC name. Loads mission from MISSIONS\MISSION.BLK and pre-scans it.
// NOTE: [A] psx-pc: the Carnage missions are not in the file, BuildCarnageMission writes them
// NOTE: [A] psx-pc: a text script MISSIONS\mission<n>.dms in the data folder, when there is one,
// is compiled in place of the script of MISSION.BLK (dmscompile.c), to read and change the missions
// as text; one that does not compile is logged and MISSION.BLK is read.
void LoadMission(int missionnum)
{
	MISSION_LOOKUP *lookup = MissionLookup;
	int offset[2];
	int *end;
	int textSize;

	mission.id = missionnum;
	mission.script = (int *)MissionMallocPtr;
	if (IS_CARNAGE_MISSION(missionnum))	/* [A] */
	{
		end = (int *)(MissionMallocPtr + BuildCarnageMission(missionnum, (int *)MissionMallocPtr));
	}
	else if ((textSize = LoadMissionText(missionnum, MissionMallocPtr, DMS_SCRIPT_SIZE)) >= 0)	/* [A] */
	{
		end = (int *)(MissionMallocPtr + textSize);
	}
	else
	{
		while (lookup->last < missionnum)
		{
			if (lookup->last == MISSION_LOOKUP_END)
				break;
			++lookup;
		}
		LoadfileSeg("MISSIONS\\MISSION.BLK", (char *)offset,
			((lookup->end - (lookup->last - missionnum)) << 16) >> 14, 8);
		end = (int *)(MissionMallocPtr + LoadfileSeg("MISSIONS\\MISSION.BLK",
			MissionMallocPtr, offset[0], offset[1] - offset[0]));
	}
	mission.script_end = end;
	if (NoPlayerControl == 0)
		gHaveStoredData = 0;
	CompileMissionCommand((int *)MissionMallocPtr, end);
	gMusicType = (missionnum + DMS_MUSIC_OFFSET) & DMS_MUSIC_MASK;
}

// [0x687D4] [D]
// NOTE: name invented - returns the next mission script command. DmsCommandSize and the
// variable sizes are in bytes.
int *GetNextMissionCommand(int *cmd)
{
	int type = *cmd;
	int size = DmsCommandSize[type];

	if (size > 0)
		return (int *)((char *)cmd + size);

	switch (type)
	{
	case DMS_COM_SET:
		/* variable, value; a text variable: length, text */
		if (DmsVars[cmd[1]].type != DMSVAR_TEXT)
			return cmd + 3;
		return (int *)((char *)(cmd + 3) + cmd[2]);
	case DMS_COM_SPAWNCOPS:
		/* count, then (direction, x, z) per cop */
		return cmd + 2 + 3 * cmd[1];
	case DMS_COM_INFORMPLAYER:
		/* frames, length, text */
		return (int *)((char *)(cmd + 3) + cmd[2]);
	case DMS_COM_70:
		/* target, field_14, length, data */
		return (int *)((char *)(cmd + 4) + cmd[3]);
	case DMS_COM_LOADTRAIL:
		cmd++;
		while (*cmd++ != DMS_LIST_END)
			;
		return cmd;
	case DMS_COM_94:
		/* length, text */
		return (int *)((char *)(cmd + 2) + cmd[1]);
	case DMS_COM_104:
		/* count, then the samples */
		return cmd + 2 + cmd[1];
	default:
		return cmd;
	}
}

// [0x68928] [D]
// NOTE: pre-scans the loaded script once (start position, weather, map, car
// model, labels, restore from end_data).
void CompileMissionCommand(int *script, int *end)
{
	int *i;

	for (i = script; i < end; i = GetNextMissionCommand(i))
	{
		switch (*i)
		{
		case DMS_COM_SETPLAYERPOSITION:
			mission.use_start_position = 1;
			mission.player_position[0] = i[1];
			mission.player_position[2] = i[2];
			break;
		case DMS_COM_RAINING:
			gRainCount = DMS_WEATHER_COUNT;
			break;
		case DMS_COM_NIGHT:
			gNight = 1;
			break;
		case DMS_COM_LOADMAP:
			GameLevel = i[1];
			break;
		case DMS_COM_DUSK:
			gDoDusk = 1;
			break;
		case DMS_COM_DAWN:
			gDoDawn = 1;
			gNight = 1;
			break;
		case DMS_COM_SETPLAYERYROTATION:
			mission.player_rotation = i[1];
			break;
		case DMS_COM_RANDOMCHASE:
			ReplayMode = 3;
			break;
		case DMS_COM_CRATES:
			gDoCrates = 1;
			break;
		case DMS_COM_PLAYERCARTYPE:
			gPlayerCarModelType = i[1];
			break;
		case DMS_COM_SNOWING:
			gSnowCount = DMS_WEATHER_COUNT;
			break;
		case DMS_COM_SETLEADCARMODEL:
			_ChaseCarType = *((unsigned char *)i + 4);
			break;
		case DMS_COM_FOGGY:
			mission.do_fogging = *((unsigned char *)i + 4);
			break;
		case DMS_COM_RESTOREPLAYER:
			if (NoPlayerControl == 0)
				mission.start_data = mission.end_data;
			mission.use_start_position = 1;
			mission.restore_player = 1;
			mission.player_position[0] = mission.start_data.vx;
			mission.player_position[1] = mission.start_data.vy;
			mission.player_position[2] = mission.start_data.vz;
			mission.player_rotation = mission.start_data.direction;
			break;
		case DMS_COM_LABEL:
		{
			int v11 = i[1];
			if (v11 < 0)
				v11 = ~v11;
			mission.labels[v11] = i + 2;
			break;
		}
		case DMS_COM_FLYBY:
			CurrentGameMode = 1;
			break;
		case DMS_COM_SETTRAININGLESSON:
			gTrainingLesson = i[1];
			break;
		default:
			break;
		}
	}
}

// [0x68B88] [D] [A]
/* Sets every mission variable to its default: text variables point at their default
   string, the others get default_val; the damage bar maxima follow their variables.
   NOTE: gChaseModeHitsRequired (DmsVars[31]) is __int16 in the IDB, so it is a short
   here, but the original stores (and reads) it as a 32-bit word; it is stored as a short
   here so the store stays inside the variable. The values fit in 16 bits. */
void InitMissionVariables(void)
{
	DMSVariable *var;

	for ( var = DmsVars; var < DmsVars + NUM_DMS_VARS; var++ )
	{
		if ( var->type == DMSVAR_TEXT )
		{
			var->data = var->default_val != MTXT_None ? gMissionStrings[var->default_val] : NULL;	/* [A] */
		}
		else if ( var->data != NULL )
		{
			if ( var == &DmsVars[DMSV_CHASE_HITS] )
				*(short *)var->data = var->default_val;
			else
				*(int *)var->data = var->default_val;

			if ( var == &DmsVars[DMSV_CHASE_HITS] )
				DamageBar.max = var->default_val;
			else if ( var == &DmsVars[DMSV_MAX_PLAYER_DAMAGE] )
				PlayerDamageBar.max = var->default_val;
		}
	}
}

// [A]
// The text of the language for a text of a mission script; a text which is not in the table stays.
static char *GetMissionScriptText(char *text)
{
	int i;

	for (i = 0; i < MTXT_COUNT; i++)
	{
		if (missionScriptTexts[i] != NULL && strcmp(missionScriptTexts[i], text) == 0)
			return gMissionStrings[i];
	}

	return text;
}

// [0x68C6C] [D] [A]
// NOTE: PC name. Runs the mission script from mission->script: one command, or while
// mission->multiple_commands is set every command up to one that waits (it leaves the script
// pointer on itself) or jumps. Nothing advances in CurrentGameMode 3.
// NOTE: [A] DMS_COM_83 with a camera other than 0 or 1 is skipped; the original writes its bytes
// at NULL + 0x34. DMS_COM_RECREATECAR skips the damage when InstantCivilianCar fails (the
// original writes through NULL). DMS variables go through GetDmsVar / SetDmsVar.
void ExecuteMissionScript(MISSION_PSX *mission)
{
	int advance;
	int *p;
	DMSVariable *var;
	MISSION_SOUND_PSX *sound;
	MISSION_TARGET_PSX *target;
	IVECTOR *position;
	CAR_DATA *cp;
	SAVED_CAR_POS_PSX *saved;
	CIV_STATE *civ;
	MCS_CAMERA *cam;
	MCS_ACTOR *actor;
	MCS_POINT *point;
	int *script_end;
	int i, n, id, label, value;

	advance = CurrentGameMode != 3;

	do
	{
		p = mission->script + 1;

		switch (mission->script[0])
		{
			case DMS_COM_MISSIONEND:
				advance = 0;
				game_over = 1;
				mission->active = 0;
				break;

			case DMS_COM_SET:
				var = &DmsVars[p[0]];

				if (var->type == DMSVAR_TEXT)
				{
					var->data = GetMissionScriptText((char *)(p + 2));	/* [A] */
				}
				else if (var->data != NULL)
				{
					SetDmsVar(var, p[1]);

					if (var == &DmsVars[DMSV_CHASE_HITS])
						DamageBar.max = p[1];
					else if (var == &DmsVars[DMSV_MAX_PLAYER_DAMAGE])
						PlayerDamageBar.max = p[1];
				}
				break;

			case DMS_COM_PLAYSOUND:
			case DMS_COM_PLAY3DSOUND:
				/* sound, bank, sample, volume, pitch, delay (, x, y, z) */
				sound = &mission->sounds[p[0]];
				sound->bank = p[1];
				sound->sample = p[2];
				sound->volume = p[3];
				sound->pitch = p[4];
				sound->delay = p[5];
				sound->flags = MSOUND_ON | (mission->script[0] == DMS_COM_PLAY3DSOUND ? MSOUND_3D : MSOUND_2D);
				sound->position = p + 6;
				break;

			case DMS_COM_WAITFOROBJECTIVECOMPLETE:
				if (mission->objective == MISSION_OBJ_COMPLETE)
					mission->objective = 0;
				else if (mission->objective != 0)
					advance = 0;
				break;

			case DMS_COM_TIMEPLAYER:
				mission->timer = 0;
				mission->timer_flags = MISSION_TIMER_COUNT_UP | MISSION_TIMER_RUNNING | MISSION_TIMER_SHOW;
				break;

			case DMS_COM_COUNTDOWN:
				mission->timer_flags = MISSION_TIMER_RUNNING | MISSION_TIMER_SHOW;
				mission->timer = p[0];
				break;

			case DMS_COM_STOPPLAYER:
				gStopPadReads = 1;
				break;

			case DMS_COM_RELEASEPLAYER:
				gStopPadReads = 0;
				break;

			case DMS_COM_INCREASE:
				var = &DmsVars[p[0]];
				SetDmsVar(var, GetDmsVar(var) + 1);
				break;

			case DMS_COM_DECREASE:
				var = &DmsVars[p[0]];

				/* NOTE: the original passes no argument for the %d */
				if (var->data != NULL)
					SetDmsVar(var, GetDmsVar(var) - 1);
				else
					printf("DMS_COM_DECREASE: DMS variable %d not yet working\n", p[0]);
				break;

			case DMS_COM_ADD:
				var = &DmsVars[p[0]];

				if (var->data != NULL)
					SetDmsVar(var, GetDmsVar(var) + p[1]);
				else
					printf("DMS_COM_ADD: DMS variable %d not yet working\n", p[1]);
				break;

			case DMS_COM_SUB:
				var = &DmsVars[p[0]];

				if (var->data != NULL)
					SetDmsVar(var, GetDmsVar(var) - p[1]);
				else
					printf("DMS_COM_SUB: DMS variable %d not yet working\n", p[1]);
				break;

			case DMS_COM_SPAWNCOPS:
				/* count, then (direction, x, z) per cop; stops at the first that fails */
				n = p[0];
				p++;
				cp = NULL;

				for (i = 0; i < n; i++, p += 3)
				{
					EnsureFreeCarSlot(CARSLOT_ANY);
					cp = InstantCopCar(p[0], p[1], p[2]);

					if (cp == NULL)
						break;
				}

				mission->targetCar = cp;
				break;

			case DMS_COM_INFORMPLAYER:
				/* frames, length, text */
				mission->message = GetMissionScriptText((char *)(p + 2));	/* [A] */
				mission->inform_count = p[0];
				break;

			case DMS_COM_WAIT:
				if (mission->wait_count != 0)
				{
					mission->wait_count--;

					if (mission->wait_count != 0)
						advance = 0;
				}
				else
				{
					advance = 0;
					mission->wait_count = DMS_FRAMES_PER_SECOND * p[0];
				}
				break;

			case DMS_COM_SETTARGET:
				/* radius, x, z of target 0 */
				/* NOTE: the original resets the targets of the global mission (the callers pass &mission) */
				for (target = mission->targets; target < mission->targets + MAX_MISSION_TARGETS; target++)
					ResetMissionTarget(target);

				target = &mission->targets[0];
				target->radius = p[0];

				if ((unsigned int)target->outer_radius < (unsigned int)p[0])
					target->outer_radius = p[0];

				target->position = &mission->target_positions[0];
				mission->target_positions[0].vy = TARGET_Y_GROUND;
				mission->target_positions[0].vx = p[1];
				mission->target_positions[0].vz = p[2];
				break;

			case DMS_COM_ENABLETARGET:
				mission->targets[0].flags |= TARGET_FLAG_ACTIVE;
				mission->num_targets++;
				break;

			case DMS_COM_DISABLETARGET:
				mission->targets[0].flags &= ~TARGET_FLAG_ACTIVE;
				mission->num_targets--;
				break;

			case DMS_COM_STOPTIMER:
				mission->timer_flags &= ~MISSION_TIMER_RUNNING;
				break;

			case DMS_COM_CONTINUETIMER:
				mission->timer_flags |= MISSION_TIMER_RUNNING;
				break;

			case DMS_COM_MISSIONWINDOW:
				mission->window = p[0];
				break;

			case DMS_COM_ENABLEWINDOW:
				mission->flags |= MISSION_FLAG_WINDOW;
				break;

			case DMS_COM_DISABLEWINDOW:
				mission->flags &= ~MISSION_FLAG_WINDOW;
				break;

			case DMS_COM_SETMAXIMUMCOPS:
				if (p[0] <= MAX_COPS)
					max_active_cops = p[0];
				break;

			case DMS_COM_COPS_OFF:
				CopsAllowed = 0;
				cop_respawn_timer = 0;
				break;

			case DMS_COM_COPS_ON:
				CopsAllowed = 1;
				cop_respawn_timer = 0;
				break;

			case DMS_COM_FORCEFELONYRATING:
				/* the felony level, 1 is the pursuit minimum */
				value = DMS_FELONY_LEVEL_STEP * (p[0] - 1) + FELONY_PURSUIT_MIN_VALUE;

				if (FelonyRating < value)
					FelonyRating = value;

				last_known_x = car_data[0].location.vx;
				last_known_z = car_data[0].location.vz;
				break;

			case DMS_COM_ADDCIVCAR:
				/* p[0] unused, then model, palette, direction, x, z */
				EnsureFreeCarSlot(CARSLOT_CIVILIAN);
				mission->targetCar = InstantCivilianCar(p[1], p[2], p[3], p[4], p[5]);
				break;

			case DMS_COM_ENABLEPLAYERDAMAGE:
				mission->flags |= MISSION_FLAG_PLAYER_DAMAGE;
				break;

			case DMS_COM_DISABLEPLAYERDAMAGE:
				mission->flags &= ~MISSION_FLAG_PLAYER_DAMAGE;
				break;

			case DMS_COM_KILLTIMER:
				mission->timer_flags = 0;
				break;

			case DMS_COM_ADDTOTIMER:
				mission->timer += p[0];
				break;

			case DMS_COM_SUBFROMTIMER:
				mission->timer -= p[0];
				break;

			case DMS_COM_PLAYERCARDAMAGE:
				cp = &car_data[PlayerCar];

				for (i = 0; i < NUM_DAMAGE_ZONES; i++)
					cp->damage[i] = p[0];

				cp->totalDamage = NUM_DAMAGE_ZONES * p[0];
				cp->needsDenting = 1;
				break;

			case DMS_COM_69:
				/* target, radius, x, z: an active target on the ground */
				target = &mission->targets[p[0]];
				position = &mission->target_positions[p[0]];
				ResetMissionTarget(target);
				target->radius = p[1];

				if ((unsigned int)target->outer_radius < (unsigned int)p[1])
					target->outer_radius = p[1];

				target->position = position;
				position->vy = TARGET_Y_GROUND;
				position->vx = p[2];
				position->vz = p[3];
				target->flags |= TARGET_FLAG_ACTIVE;
				mission->num_targets++;
				break;

			case DMS_COM_70:
				/* target, field_14, length, data */
				target = &mission->targets[p[0]];
				target->field_14 = p[1];
				target->field_18 = p + 2;
				break;

			case DMS_COM_71:
				/* target, arrow height, offset x, y, z */
				target = &mission->targets[p[0]];
				target->arrow_height = p[1];
				target->offset[0] = p[2];
				target->offset[1] = p[3];
				target->offset[2] = p[4];
				break;

			case DMS_COM_74:
				mcsData.num_actors = p[0];
				break;

			case DMS_COM_77:
				StartMiniCutScene(&mcsData);
				break;

			case DMS_COM_78:
				if (ControlMiniCutScene(&mcsData) != 0)
					advance = 0;
				break;

			case DMS_COM_80:
				/* mini cut scene actor: index, x, z, speed, type, pallet, flags */
				actor = &mcsData.actors[p[0]];
				actor->x = p[1];
				actor->y = 0;
				actor->z = p[2];
				actor->speed = p[3];
				actor->type = p[4];
				actor->pallet = p[5];
				actor->flags = p[6];
				break;

			case DMS_COM_82:
				/* mini cut scene path point: index, x, y, z (pointed at), mode */
				point = mcsCameraParts[p[0]];
				point->path = p + 1;
				point->mode = p[4];
				break;

			case DMS_COM_83:
				if (p[0] == 0)
					cam = &mcsData.cameras[0];
				else if (p[0] == 1)
					cam = &mcsData.cameras[1];
				else
					cam = NULL;

				if (cam != NULL)
				{
					cam->flags = p[1];
					cam->progress = 0;		/* two byte stores in the original */
					cam->pad = 0;
				}
				break;

			case DMS_COM_85:
				/* NOTE: the original adds the zone to the global mission (the callers pass &mission) */
				AddMissionZone(mission, p[0], p[1], p[2]);
				break;

			case DMS_COM_LOADTRAIL:
				advance = 0;
				break;

			case DMS_COM_87:
				if (EventFinished == 0)
					advance = 0;
				break;

			case DMS_COM_STOREPLAYER:
				mission->end_data.vx = car_data[0].location.vx;
				mission->end_data.vy = car_data[0].location.vy;
				mission->end_data.vz = car_data[0].location.vz;
				mission->end_data.felony = FelonyRating;
				mission->end_data.direction = car_data[0].direction;
				mission->end_data.totaldamage = car_data[0].totalDamage;

				for (i = 0; i < NUM_DAMAGE_ZONES; i++)
					mission->end_data.damage[i] = car_data[0].damage[i];

				mission->end_data.dawn_count = DawnCount;
				gHaveStoredData = 1;
				mission->end_data.timer = mission->timer;
				break;

			case DMS_COM_DISABLETARGETPULSE:
				mission->flags |= MISSION_FLAG_NO_TARGET_PULSE;
				break;

			case DMS_COM_ENABLETARGETPULSE:
				mission->flags &= ~MISSION_FLAG_NO_TARGET_PULSE;
				break;

			case DMS_COM_92:
				mission->targets[p[0]].outer_radius = p[1];
				break;

			case DMS_COM_93:
				mcsData.look_offset.vx = p[0];
				mcsData.look_offset.vy = p[1];
				mcsData.look_offset.vz = p[2];
				break;

			case DMS_COM_94:
				/* length, text */
				mission->status_text = GetMissionScriptText((char *)(p + 1));	/* [A] */
				break;

			case DMS_COM_95:
				for (i = 0; i < 4; i++)
					gCopData.trigger[i] = p[i];
				break;

			case DMS_COM_96:
				mission->targets[p[0]].flags = p[1];
				break;

			case DMS_COM_97:
				/* target, then a car_data index, DMS_POS_TARGET_CAR or DMS_POS_EVENT */
				target = &mission->targets[p[0]];

				if (p[1] >= 0)
					target->position = &car_data[p[1]].location;
				else if (p[1] == DMS_POS_TARGET_CAR)
					target->position = &mission->targetCar->location;
				else if (p[1] == DMS_POS_EVENT)
					target->position = &EventTargetPosition;
				break;

			case DMS_COM_SETGARAGEDOOR:
				garageDoorPos.vx = p[0];
				garageDoorPos.vy = p[1];
				garageDoorPos.vz = p[2];
				break;

			case DMS_COM_99:
				/* restart the script from the start */
				id = mission->id;
				script_end = mission->script_end;
				InitialiseMissionDefaults(mission);
				advance = 0;
				mission->script_end = script_end;
				mission->id = id;
				mission->script = (int *)MissionMallocPtr;
				CompileMissionCommand((int *)MissionMallocPtr, script_end);
				break;

			case DMS_COM_100:
				advance = 0;
				mission->script = (int *)MissionMallocPtr;
				break;

			case DMS_COM_RECORDUPDATE:
			{
				int better;

				/* NOTE: the original reads record_count as a short */
				if (mission->target_mode == MISSION_TARGETS_LIST)
				{
					better = (short)mission->record_count < mission->count
						|| (mission->count == (short)mission->record_count && mission->record_time < mission->timer);
				}
				else if (mission->timer_flags & MISSION_TIMER_COUNT_UP)
				{
					better = mission->timer < mission->record_time;
				}
				else
				{
					better = mission->record_time < mission->timer;
				}

				if (better)
				{
					mission->record_count = mission->count;
					mission->record_time = mission->timer;
				}
				break;
			}

			case DMS_COM_102:
				if (mission->targetCar != NULL)
				{
					gWaitForTargetCar = 0;
				}
				else
				{
					gWaitForTargetCar = 1;
					advance = 0;
				}
				break;

			case DMS_COM_SPEECH:
				/* sound, delay, sample */
				sound = &mission->sounds[p[0]];
				sound->delay = p[1];
				sound->flags = MSOUND_ON | MSOUND_SPEECH;
				sound->sample = p[2];
				break;

			case DMS_COM_104:
				/* count, then the speech samples */
				mission->speech_list = p;
				break;

			case DMS_COM_GOTO:
				label = p[0];

				if (label < 0)
					label = ~label;

				mission->script = mission->labels[label];
				advance = 0;
				break;

			case DMS_COM_IFEQUAL:
				/* variable, variable, label */
				if (GetDmsVar(&DmsVars[p[0]]) == GetDmsVar(&DmsVars[p[1]]))
				{
					label = p[2];

					if (label < 0)
						label = ~label;

					mission->script = mission->labels[label];
					advance = 0;
				}
				break;

			case DMS_COM_LAPTIME:
				if (mission->num_laps == MISSION_NO_LIMIT)
					value = mission->timer;
				else
					value = mission->timer - mission->lap_start;

				mission->last_lap = value;
				mission->lap_start = mission->timer;

				if (value < mission->record_lap)
					mission->record_lap = value;

				if (value < mission->best_lap)
					mission->best_lap = value;
				break;

			case DMS_COM_FLYBY:
				/* CurrentGameMode 1 starts the fly-by, 5 is the game; it waits until the game runs */
				if (NoPlayerControl == 0 && CurrentGameMode == 1)
				{
					if (gCurrentMissionNumber == DMS_NO_FLYBY_MISSION)
						CurrentGameMode = 5;
					else
						InitialiseFlyBy(gCurrentMissionNumber);
				}

				if (CurrentGameMode != 5)
					advance = 0;

				if (NoPlayerControl != 0)
					CurrentGameMode = 5;
				break;

			case DMS_COM_111:
				mcsData.look_target = mcsLookTargets[p[0]];
				break;

			case DMS_COM_DOPPLERPOSITION:
				mission->sfx_position = p;
				break;

			case DMS_COM_STORECAR:
				/* slot, car_data index */
				/* NOTE: saved_car is a single SAVED_CAR_POS_PSX in the IDB; the original indexes it by slot */
				saved = &(&mission->saved_car)[p[0]];
				cp = &car_data[p[1]];
				saved->vx = cp->location.vx;
				saved->vy = cp->location.vy;
				saved->vz = cp->location.vz;
				saved->direction = cp->direction;

				for (i = 0; i < NUM_DAMAGE_ZONES; i++)
					saved->damage[i] = cp->damage[i];

				saved->totaldamage = cp->totalDamage;
				civ = CivState(cp->id);
				saved->model = civ->model;
				saved->palette = civ->palette;
				break;

			case DMS_COM_RECREATECAR:
				saved = &(&mission->saved_car)[p[0]];
				EnsureFreeCarSlot(CARSLOT_CIVILIAN);
				EnsureFreeCarSlot(CARSLOT_CIVILIAN);
				cp = InstantCivilianCar(saved->model, saved->palette, saved->direction, saved->vx, saved->vz);

				if (cp != NULL)
				{
					for (i = 0; i < NUM_DAMAGE_ZONES; i++)
						cp->damage[i] = saved->damage[i];

					cp->needsDenting = 1;
					cp->totalDamage = saved->totaldamage;
				}
				break;

			default:
				break;
		}

		if (advance)
			mission->script = GetNextMissionCommand(mission->script);

	} while (mission->multiple_commands != 0 && advance && mission->script < mission->script_end);
}

// [0x69D08] [D]
// NOTE: name guessed. Counts down the target timeout (mission->target_timeout), returns the
// player's distance to an active target (DMS_NO_DISTANCE for an inactive or reached one). While
// the objective is MISSION_OBJ_TARGET it sets the message flags (lose the tail, window, slow
// down) and, inside radius with none of them, completes the target.
// NOTE: maxSpeedEnable and max_speed are read from the global mission (the callers pass &mission).
int HandleMissionTarget(MISSION_PSX *mission, MISSION_TARGET_PSX *target)
{
	unsigned int dist;
	int window;

	if ((target->flags & TARGET_FLAG_ACTIVE) == 0)
		return DMS_NO_DISTANCE;

	if (mission->target_timeout != 0)
	{
		if (target->timeout != 0)
		{
			target->timeout--;
		}
		else
		{
			mission->objective = MISSION_OBJ_TIMED_OUT;
			mission->num_targets--;
			target->flags = 0;
		}
	}

	dist = MissionDistance(&car_data[0].location, target->position);

	if (mission->objective != MISSION_OBJ_TARGET)
		return dist;

	window = (mission->flags & MISSION_FLAG_WINDOW) && mission->window < mission->timer;

	if (dist >= (unsigned int)target->outer_radius)
	{
		if (gNeedToLoseTail == 0 || player_position_known <= 0)
			target->flags &= ~TARGET_FLAG_LOSE_TAIL;

		if (!window)
			target->flags &= ~TARGET_FLAG_WINDOW;

		if (mission->maxSpeedEnable == 0 || mission->max_speed >= car_data[0].speed)
			target->flags &= ~TARGET_FLAG_MAX_SPEED;

		return dist;
	}

	if (gNeedToLoseTail != 0 && player_position_known > 0 && FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
	{
		if ((target->flags & TARGET_FLAG_LOSE_TAIL) == 0)
			mission->inform_count = DMS_INFORM_FRAMES;

		target->flags |= TARGET_FLAG_LOSE_TAIL;
		return dist;
	}

	target->flags &= ~TARGET_FLAG_LOSE_TAIL;

	if (window)
	{
		if ((target->flags & TARGET_FLAG_WINDOW) == 0)
			mission->inform_count = DMS_INFORM_FRAMES;

		target->flags |= TARGET_FLAG_WINDOW;

		/* in the target while the window is open: the cops notice */
		if (dist < (unsigned int)target->radius)
		{
			FelonyRating += DMS_WINDOW_FELONY;
			last_known_x = car_data[0].location.vx;
			last_known_z = car_data[0].location.vz;

			if (FelonyRating > FELONY_MAX_VALUE)
				FelonyRating = FELONY_MAX_VALUE;
		}

		return dist;
	}

	target->flags &= ~TARGET_FLAG_WINDOW;

	if (mission->maxSpeedEnable != 0 && mission->max_speed < car_data[0].speed)
	{
		if ((target->flags & TARGET_FLAG_MAX_SPEED) == 0)
			mission->inform_count = DMS_INFORM_FRAMES;

		target->flags |= TARGET_FLAG_MAX_SPEED;
		return dist;
	}

	target->flags &= ~TARGET_FLAG_MAX_SPEED;

	if (dist < (unsigned int)target->radius)
	{
		mission->num_targets--;

		if (mission->target_mode == MISSION_TARGETS_LIST)
		{
			mission->count++;
			mission->timer += MISSION_TIME_SECOND;
		}

		mission->objective = MISSION_OBJ_COMPLETE;
		target->flags = 0;
		mission_target_set = 0;
		return DMS_NO_DISTANCE;
	}

	return dist;
}

// [0x6A178] [D]
// NOTE: name guessed. The chase objective (gChaseHQMode): wreck the lead car (car_data
// MISSION_CAR_ID) by gChaseModeHitsRequired before the replay time (ReplayParameterPtr) runs out,
// else be within the target radius by then; lost beyond the outer radius.
// NOTE: the radii are compared with the squared distance, as in the original.
// NOTE: the original reads gChaseModeHitsRequired as an int (it is a short here, see
// InitMissionVariables).
void HandleChaseHQTarget(MISSION_PSX *mission, MISSION_TARGET_PSX *target)
{
	int dx, dz;
	unsigned int dist2;
	int time;

	dx = car_data[0].location.vx - target->position->vx;
	dz = car_data[0].location.vz - target->position->vz;
	dist2 = (unsigned int)dx * dx + (unsigned int)dz * dz;

	if (gChaseHQMode != 0)
	{
		DamageBar.active = 1;

		if (mission->ChaseHitDelay != 0)
			mission->ChaseHitDelay--;

		/* the chase replay: the timer shows the replay time left */
		if (ReplayMode == 3)
		{
			time = ((*ReplayParameterPtr - CameraCnt) * MISSION_TIME_SECOND) / DMS_FRAMES_PER_SECOND;

			if (time < 0)
				time = 0;

			mission->timer = time;
			mission->timer_flags = MISSION_TIMER_SHOW;
		}

		if (car_data[MISSION_CAR_ID].totalDamage < gChaseModeHitsRequired)
		{
			if (*ReplayParameterPtr < CameraCnt)
			{
				if (dist2 < (unsigned int)target->radius)
				{
					mission->objective = MISSION_OBJ_COMPLETE;
				}
				else
				{
					mission->objective = MISSION_OBJ_FAILED;
					mission->failed_reason = MISSION_FAIL_LOST_TARGET;
				}
			}
		}
		else
		{
			HitLeadCar = 1;
			mission->objective = MISSION_OBJ_COMPLETE;
			mission->failed_reason = mission->ChaseHitDelay != 0 ? MISSION_CHASE_HIT_DELAYED : MISSION_CHASE_HIT;
		}
	}

	if ((unsigned int)target->outer_radius < dist2)
	{
		mission->objective = MISSION_OBJ_FAILED;
		mission->failed_reason = MISSION_FAIL_LOST_TARGET;
	}
}

// [0x6A318] [D]
// NOTE: PC name. Handles every target, moves mission_target to the nearest one when it is clearly
// nearer (or none is set), then runs the objective: the taxi scare meter, the chase, or the
// target car (complete when wrecked, failed when its AI is gone).
// NOTE: the original reads gChaseModeHitsRequired as an int (it is a short here).
void HandleMissionObjective(MISSION_PSX *mission)
{
	MISSION_TARGET_PSX *target;
	MISSION_TARGET_PSX *nearest;
	CAR_DATA *cp;
	CIV_STATE *civ;
	int dist, nearest_dist, next_dist;

	nearest = NULL;
	nearest_dist = DMS_NO_DISTANCE;
	next_dist = DMS_NO_DISTANCE;

	for (target = mission->targets; target < mission->targets + MAX_MISSION_TARGETS; target++)
	{
		dist = HandleMissionTarget(mission, target);

		if (dist < nearest_dist)
		{
			next_dist = nearest_dist;
			nearest_dist = dist;
			nearest = target;
		}
		else if (dist < next_dist)
		{
			next_dist = dist;
		}
	}

	if (next_dist - nearest_dist > DMS_TARGET_SWITCH_DIST || (mission_target_set == 0 && nearest_dist != DMS_NO_DISTANCE))
	{
		mission_target_set = 1;
		mission_target = nearest;
		mission_target_pos = *nearest->position;
	}

	switch (mission->objective)
	{
		case MISSION_OBJ_SCARE:
			FreakBar.active = 1;
			FreakBar.max = scare_target;
			mission->scare_meter = (unsigned short)HandleTaxiSounds(taxiScareFlags, car_data, mission->scare_meter);
			FreakBar.position = mission->scare_meter;

			if (mission->scare_meter >= scare_target)
				mission->objective = MISSION_OBJ_COMPLETE;
			break;

		case MISSION_OBJ_TARGET:
			if (mission->field_108 != 0)
				HandleChaseHQTarget(mission, mission->targets);
			break;

		case MISSION_OBJ_CHASE:
			HandleChaseHQTarget(mission, mission->targets);
			break;

		case MISSION_OBJ_TARGET_CAR:
			cp = mission->targetCar;

			if (cp == NULL)
				break;

			civ = CivState(cp->id);

			if (civ->ctrlState != CIVSTATE_EMPTY)
			{
				if (cp->totalDamage >= gChaseModeHitsRequired)
				{
					mission->objective = MISSION_OBJ_COMPLETE;

					/* an immortal cop car stays the target */
					if (civ->IsCopCar == 0 || gCopData.immortal == 0)
						mission->targetCar = NULL;
				}
				break;
			}

			/* the target car is gone: the targets on it go too */
			for (target = mission->targets; target < mission->targets + MAX_MISSION_TARGETS; target++)
			{
				if (target->position == &cp->location)
					target->flags &= ~TARGET_FLAG_ACTIVE;
			}

			mission->failed_reason = MISSION_FAIL_LOST_TARGET;
			mission->targetCar = NULL;
			mission->objective = MISSION_OBJ_FAILED;
			break;
	}
}

// [0x6A60C] [D]
// NOTE: name invented. Puts an active target (zone) with radius at x, z into the first free
// target slot; returns 0 when all are in use. The height of the position is left as it is.
int AddMissionZone(MISSION_PSX *mission, int radius, int x, int z)
{
	MISSION_TARGET_PSX *target;
	IVECTOR *position;

	position = mission->target_positions;

	for (target = mission->targets; target < mission->targets + MAX_MISSION_TARGETS; target++, position++)
	{
		if (target->flags & TARGET_FLAG_ACTIVE)
			continue;

		position->vx = x;
		position->vz = z;
		ResetMissionTarget(target);
		target->radius = radius;
		target->position = position;
		target->flags = TARGET_FLAG_ACTIVE;
		mission->num_targets++;
		return 1;
	}

	return 0;
}

// [0x6A6C8] [D]
// NOTE: name invented. Plays random speech from speech_list every speech_delay plus up to
// speech_delay_range frames (with MSPEECH_PURSUIT_ONLY only while the cops chase the player),
// then counts down the script sounds and plays each once.
void UpdateMissionSounds(MISSION_PSX *mission)
{
	MISSION_SOUND_PSX *sound;
	int rnd;

	if (mission->speech_flags & MSPEECH_ON)
	{
		if (mission->speech_timer > 0)
		{
			mission->speech_timer--;
		}
		else if ((mission->speech_flags & MSPEECH_PURSUIT_ONLY) == 0
			|| (player_position_known > 0 && FelonyRating >= FELONY_PURSUIT_MIN_VALUE))
		{
			rnd = Random(mission->speech_flags);
			PlaySpeech(&gSpeechQueue, mission->speech_list[rnd % mission->speech_list[0] + 1]);
			mission->speech_timer = mission->speech_delay + rnd % mission->speech_delay_range;
		}
	}

	for (sound = mission->sounds; sound < mission->sounds + MAX_MISSION_SOUNDS; sound++)
	{
		if ((sound->flags & MSOUND_ON) == 0)
			continue;

		if (sound->delay > 0)
		{
			sound->delay--;
			continue;
		}

		switch (sound->flags & MSOUND_TYPE)
		{
			case MSOUND_SPEECH:
				PlaySpeech(&gSpeechQueue, sound->sample);
				break;
			case MSOUND_2D:
				StartSound(-1, sound->bank, sound->sample, sound->volume, sound->pitch);
				break;
			case MSOUND_3D:
				Start3DSoundVolPitch(-1, sound->bank, sound->sample,
					sound->position[0], sound->position[1], sound->position[2], sound->volume, sound->pitch);
				break;
		}

		sound->flags &= ~MSOUND_ON;
	}
}

// [A]
// NOTE: added - the failed objective: no cops or target, game over DMS_GAMEOVER_DELAY frames later;
// inline (shared tail) in MissionHandler.
static void MissionFailed(MISSION_PSX *mission)
{
	CopsAllowed = 0;
	showMissionTarget = 0;

	if (mission->gameover_delay != 0)
	{
		mission->gameover_delay--;

		if (mission->gameover_delay == 0)
		{
			game_over = 1;
			mission->active = 0;
		}
	}
	else
	{
		mission->gameover_delay = DMS_GAMEOVER_DELAY;
	}

	gStopPadReads = 1;
}

// [0x6A934] [D]
// NOTE: PC name. Per frame while a script is loaded and the game is not paused: sounds, the
// bonus display, the script (or the target list of MISSION_TARGETS_LIST), the timer, the
// objective and the player damage; a failed objective ends the game.
// NOTE: the script check and the time up objective use the global mission (the callers pass
// &mission).
void MissionHandler(MISSION_PSX *mission)
{
	int *list;

	if (mission->script == NULL || mission->script_end == NULL || pauseflag != 0)
		return;

	UpdateMissionSounds(mission);

	if (mission->bonus_timer != 0)
		mission->bonus_timer--;
	else
		mission->bonus_seconds = 0;

	if (mission->script < mission->script_end)
	{
		if (mission->objective == MISSION_OBJ_FAILED)
		{
			MissionFailed(mission);
			return;
		}

		switch (mission->target_mode)
		{
			case MISSION_TARGETS_SCRIPT:
				ExecuteMissionScript(mission);
				break;

			case MISSION_TARGETS_LIST_START:
				mission->script++;
				mission->target_mode = MISSION_TARGETS_LIST;
				break;

			case MISSION_TARGETS_LIST:
				/* x, z pairs, MISSION_NO_LIMIT ends the list */
				list = mission->script;

				if (mission->num_targets < MAX_MISSION_TARGETS)
				{
					mission->objective = MISSION_OBJ_TARGET;

					/* NOTE: inline in the original, the same as AddMissionZone with the default radius */
					if (*list != MISSION_NO_LIMIT && AddMissionZone(mission, TARGET_DEFAULT_RADIUS, list[0], list[1]))
						list += 2;
				}

				/* all reached: back to the script after the end mark */
				if (mission->num_targets == 0)
				{
					mission->target_mode = MISSION_TARGETS_SCRIPT;
					list++;
				}

				mission->script = list;
				break;
		}
	}

	if (mission->objective == MISSION_OBJ_FAILED)
	{
		MissionFailed(mission);
		return;
	}

	/* CurrentGameMode 5: the game is running */
	if (CurrentGameMode == 5 && (mission->timer_flags & MISSION_TIMER_RUNNING))
	{
		if (mission->timer_flags & MISSION_TIMER_COUNT_UP)
		{
			mission->timer += DMS_TIMER_STEP;

			if (mission->timer > DMS_TIMER_MAX)
				mission->timer = DMS_TIMER_MAX;
		}
		else if (mission->timer != 0)
		{
			mission->timer -= DMS_TIMER_STEP;

			if (mission->timer < 0)
				mission->timer = 0;
		}
		else
		{
			mission->objective = MISSION_OBJ_FAILED;
			mission->failed_reason = MISSION_FAIL_TIME_UP;
			mission->timer_flags &= ~MISSION_TIMER_RUNNING;
		}
	}

	HandleMissionObjective(mission);

	if (mission->objective & DMS_OBJ_DONE)
	{
		CopsAllowed = 0;
		mission->objective = MISSION_OBJ_COMPLETE;
	}

	if (mission->inform_count != 0)
		mission->inform_count--;

	if ((mission->flags & MISSION_FLAG_PLAYER_DAMAGE) && car_data[0].totalDamage >= MaxPlayerDamage)
	{
		mission->objective = MISSION_OBJ_FAILED;
		mission->failed_reason = MISSION_FAIL_WRECKED;
	}

	if (mission->objective == MISSION_OBJ_FAILED)
		MissionFailed(mission);
}

// [0x6ACC8] [D]
// NOTE: name guessed (no D2 equivalent). Formats a mission time (MISSION_TIME_SECOND units per
// second) as MM:SS, plus :hh when hundredths is set; returns the hundredths. MISSION_NO_LIMIT
// prints "--:--" (and ":--").
int FormatTimeString(char *buffer, int time, char hundredths)
{
	int seconds;
	int hund;
	int len;

	if (time == MISSION_NO_LIMIT)
	{
		len = sprintf(buffer, "--:--");

		if (hundredths != 0)
			sprintf(buffer + len, ":--");

		return 0;
	}

	hund = 100 * (time % MISSION_TIME_SECOND) / MISSION_TIME_SECOND;
	seconds = time / MISSION_TIME_SECOND;

	len = sprintf(buffer, "%02d:%02d", seconds / 60, seconds % 60);

	if (hundredths != 0)
		sprintf(buffer + len, ":%02d", hund);

	return hund;
}

// [0x6B320] [D] [A]
// NOTE: name guessed. Prints one mission HUD text item by its type (MISSION_TEXT_*); returns
// the x after the text for MISSION_TEXT_LEFT and MISSION_TEXT_TIME.
// NOTE: [A] the right aligned and centred items return 0; the original returns whatever the
// void print call left in v0 (no caller uses it there).
// NOTE: [A] psx-pc: on the PC HUD space (D2_SetHud, 640 x 480) at the side of x, the value in the
// column of the PC (HUD_VALUE_COLUMN)
int DrawMissionTextItem(MISSION_TEXT_PSX *text)
{
	char string[16];
	char buffer[128];
	char *caption;
	int value;
	int y;

	caption = gLanguageStrings[text->text];	/* [A] */
	D2_SetHud(D2_HudSide(text->x));		/* [A] */

	switch (text->type)
	{
		case MISSION_TEXT_LEFT:
			return PrintString(caption, text->x, text->y);
		case MISSION_TEXT_RIGHT:
			PrintStringRightAligned(caption, text->x, text->y);
			break;
		case MISSION_TEXT_CENTRED:
			PrintStringCentred(caption, text->y);
			break;
		case MISSION_TEXT_TIME:
			y = text->y;
			value = *text->value;
			PrintString(caption, text->x, y);
			FormatTimeString(string, value, 1);
			return PrintString(string, text->x + HUD_VALUE_COLUMN, y);
		case MISSION_TEXT_FORMAT:
			sprintf(buffer, caption, *text->value);
			PrintString(buffer, text->x, text->y);
			break;
	}

	return 0;
}

// [0x6B450] [D] [A]
// NOTE: name guessed. Prints count mission HUD text items; returns the last item's result.
// NOTE: [A] psx-pc: leaves the HUD space at the right side (the counts of DrawMission follow)
int DrawMissionTexts(MISSION_TEXT_PSX *texts, int count)
{
	int result;

	result = 0;

	while (count-- != 0)
		result = DrawMissionTextItem(texts++);

	D2_SetHud(D2_HUD_RIGHT);

	return result;
}
