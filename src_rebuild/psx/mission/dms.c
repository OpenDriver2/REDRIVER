#include "driver.h"
/* Driver 1 PSX - mission scripting (DMS interpreter) and objectives.
   IDA folder: GAME/DMS.C, addresses 0x68020-0x6B4E4.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

#ifndef NULL
#define NULL 0
#endif

/* NOTE: file-local layouts from IDA (psx/types/game.h, dms_commands.h);
   propose moving the shared MISSION_PSX / CAR_DATA / DMSVariable types to a
   common header. */
extern void _break(unsigned int code, unsigned int info);


/* NOTE: read-only data of this folder, dumped from the IDB. The data pointers
   are original PSX absolute addresses; convert them to symbols if the global
   they point at is translated. */

static DMSVariable DmsVars[73] =
{
	{ 1, (void *)0x00000000, NULL, 0 },
	{ 3, (void *)0x00097708, NULL, 5 },
	{ 3, (void *)0x00000000, NULL, 0 },
	{ 3, (void *)0x000C7008, NULL, 0 },
	{ 3, (void *)0x00000000, NULL, 0 },
	{ 1, (void *)0x00000000, NULL, 0 },
	{ 3, (void *)0x00097760, NULL, 0 },
	{ 1, (void *)0x00000000, NULL, 0 },
	{ 3, (void *)0x00096774, NULL, 0 },
	{ 3, (void *)0x00096770, NULL, 1 },
	{ 3, (void *)0x00096E7C, NULL, 22000 },
	{ 3, (void *)0x000C7004, NULL, 0 },
	{ 3, (void *)0x000977B0, NULL, 4096 },
	{ 3, (void *)0x00097794, NULL, 0 },
	{ 3, (void *)0x00000000, NULL, 0 },
	{ 3, (void *)0x00096E64, NULL, 300 },
	{ 3, (void *)0x00097790, NULL, 0 },
	{ 1, (void *)0x00000000, NULL, 0 },
	{ 3, (void *)0x00000000, NULL, 0 },
	{ 3, (void *)0x00097794, NULL, 0 },
	{ 1, (void *)0x00000000, "Lose the tail!", 0 },
	{ 1, (void *)0x00000000, "You`ve wrecked your car!", 0 },
	{ 1, (void *)0x00000000, "You lost your target!", 0 },
	{ 1, (void *)0x00000000, "Man, he got away.", 0 },
	{ 3, (void *)0x00000000, NULL, -1 },
	{ 3, (void *)0x00000000, NULL, -1 },
	{ 3, (void *)0x00000000, NULL, -1 },
	{ 3, (void *)0x00000000, NULL, -1 },
	{ 3, (void *)0x00000000, NULL, -1 },
	{ 3, (void *)0x00000000, NULL, -1 },
	{ 3, (void *)0x0009686C, NULL, 0 },
	{ 3, (void *)0x00096E78, NULL, 100 },
	{ 3, (void *)0x000C71C4, NULL, 0 },
	{ 3, (void *)0x000C71C8, NULL, 0 },
	{ 3, (void *)0x000C71CC, NULL, 0 },
	{ 3, (void *)0x000C71C0, NULL, 0 },
	{ 1, (void *)0x00000000, "Slow down", 0 },
	{ 3, (void *)0x000971DC, NULL, 0 },
	{ 3, (void *)0x000C71D0, NULL, 0 },
	{ 3, (void *)0x00096854, NULL, 0 },
	{ 3, (void *)0x00096858, NULL, 0 },
	{ 3, (void *)0x000C71D4, NULL, 0 },
	{ 3, (void *)0x00097740, NULL, 4096 },
	{ 3, (void *)0x00097700, NULL, 4096 },
	{ 3, (void *)0x00096E68, NULL, 0 },
	{ 3, (void *)0x000C71D8, NULL, 1 },
	{ 3, (void *)0x00097714, NULL, 0 },
	{ 3, (void *)0x000C4C7C, NULL, 819 },
	{ 3, (void *)0x000C4C80, NULL, 819 },
	{ 3, (void *)0x000C4C84, NULL, 2048 },
	{ 3, (void *)0x00099140, NULL, 0 },
	{ 3, (void *)0x000C4C88, NULL, 3072 },
	{ 3, (void *)0x000975EC, NULL, 1 },
	{ 3, (void *)0x000C4C8C, NULL, 0 },
	{ 3, (void *)0x0009894C, NULL, 2048 },
	{ 3, (void *)0x000C6FD8, NULL, 0 },
	{ 3, (void *)0x000BE9DC, NULL, 0 },
	{ 3, (void *)0x000C4C90, NULL, 1638 },
	{ 3, (void *)0x000C6FD4, NULL, 0 },
	{ 3, (void *)0x000C6F58, NULL, 0 },
	{ 3, (void *)0x000C6F4C, NULL, 120 },
	{ 3, (void *)0x000C6F50, NULL, 150 },
	{ 3, (void *)0x000C6FE4, NULL, 0 },
	{ 3, (void *)0x000C6FE8, NULL, 0 },
	{ 1, (void *)0x00000000, NULL, 0 },
	{ 1, (void *)0x00000000, NULL, 0 },
	{ 3, (void *)0x000BE9B0, NULL, 1 },
	{ 3, (void *)0x00096E60, NULL, 0 },
	{ 3, (void *)0x000C4C94, NULL, 512 },
	{ 3, (void *)0x0009779C, NULL, 0 },
	{ 3, (void *)0x00097798, NULL, 6000 },
	{ 3, (void *)0x000C700C, NULL, 0 },
	{ 3, (void *)0x000C71DC, NULL, 23 }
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

static const MISSION_LOOKUP MissionLookup[] =
{
	{ 44, 43 }, { 64, 55 }, { 73, 59 }, { (short)0x7FFF, 0 }
};

/* Data in address order (0x96FBC..0xBE9B4). All are global in the IDB. */
char gWaitForTargetCar;			/* 0x96FBC */
int HitLeadCar;					/* 0x97088 */
int mission_target_set;			/* 0x975DC */
int showMissionTarget;			/* 0x975EC */
int zone_check_frame;			/* 0x97784 */
int zone_check_result;			/* 0x97788 */
char *MissionMallocPtr;			/* 0x9778C */
int gMusicType;					/* 0x977A0 */
MISSION_TARGET_PSX *mission_target;	/* 0x977AC */
/* NOTE: invented name; 0xBE9B4, nearest target position used by the maps and
   the target camera; propose moving it to a shared mission header. */
VECTOR mission_target_pos;		/* 0xBE9B4 */

/* [0x68360] [D] */
// NOTE: invented name - MissionMallocPtr = mallocptr; mallocptr += 3072.
void SetupMissionMalloc(void)
{
	MissionMallocPtr = mallocptr;
	mallocptr += 3072;
}

/* [0x686BC] [D] */
// NOTE: D2/PC name. Loads mission from MISSIONS\MISSION.BLK and pre-scans it.
void LoadMission(int missionnum)
{
	MISSION_LOOKUP *lookup = (MISSION_LOOKUP *)MissionLookup;
	int offset[2];
	int *end;

	mission.id = missionnum;
	mission.script = (int *)MissionMallocPtr;
	while (lookup->last < missionnum)
	{
		if (lookup->last == (short)0x7FFF)
			break;
		++lookup;
	}
	LoadfileSeg("MISSIONS\\MISSION.BLK", (char *)offset,
		((lookup->end - (lookup->last - missionnum)) << 16) >> 14, 8);
	end = (int *)(MissionMallocPtr + LoadfileSeg("MISSIONS\\MISSION.BLK",
		MissionMallocPtr, offset[0], offset[1] - offset[0]));
	mission.script_end = end;
	if (NoPlayerControl == 0)
		gHaveStoredData = 0;
	CompileMissionCommand((int *)MissionMallocPtr, end);
	gMusicType = (missionnum + 3) & 7;
}

/* [0x687D4] [D] */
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
	case 2:
		if (DmsVars[cmd[1]].type != 1)
			return (int *)((char *)cmd + 12);
		return (int *)((char *)cmd + cmd[2] + 12);
	case 20:
		return (int *)((char *)cmd + 12 * cmd[1] + 8);
	case 22:
		return (int *)((char *)cmd + cmd[2] + 12);
	case 70:
		return (int *)((char *)cmd + cmd[3] + 16);
	case 86:
		cmd++;
		while (*cmd++ != 0x7FFFFFFF)
			;
		return cmd;
	case 94:
		return (int *)((char *)cmd + cmd[1] + 8);
	case 104:
		return (int *)((char *)cmd + 4 * cmd[1] + 8);
	default:
		return cmd;
	}
}

/* [0x68928] [D] */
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
			gRainCount = 128;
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
			gSnowCount = 0x80;
			break;
		case DMS_COM_SETLEADCARMODEL:
			_ChaseCarType = *((unsigned char *)i + 4);
			break;
		case DMS_COM_FOGGY:
			mission.do_fogging = *((unsigned char *)i + 4);
			break;
		case DMS_COM_RESTOREPLAYER:
			if (NoPlayerControl == 0)
			{
				int j;
				for (j = 0; j < 11; j++)
					((int *)&mission.start_data)[j] = ((int *)&mission.end_data)[j];
			}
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

/* The rest of the folder, not checked against the IDB yet: these come from stubs.c. The
   marks keep their IDB prototypes in the header. */
// [0x68020] AddMissionHitPenalty
// [0x68054] IsCarInMissionZone
// [0x6821C] CheckMissionBuildingHit
// [0x682C0] RestoreCarState
// [0x68B88] InitMissionVariables
// [0x68C6C] ExecuteMissionScript
// [0x69D08] HandleMissionTarget
// [0x6A178] HandleChaseHQTarget
// [0x6A318] HandleMissionObjective
// [0x6A60C] AddMissionZone
// [0x6A6C8] UpdateMissionSounds
// [0x6A934] MissionHandler
// [0x6ACC8] FormatTimeString
// [0x6B320] DrawMissionTextItem
// [0x6B450] DrawMissionTexts
