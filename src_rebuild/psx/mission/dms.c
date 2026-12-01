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


/* The mission variables a script can set (by index), with their defaults; set by
   InitMissionVariables. Type 1 entries are text: data is set to default_str. */

DMSVariable DmsVars[73] =
{
	{ 1, NULL, NULL, 0 },
	{ 3, &FelonyRating, NULL, 5 },
	{ 3, NULL, NULL, 0 },
	{ 3, &mission.objective, NULL, 0 },
	{ 3, NULL, NULL, 0 },
	{ 1, NULL, NULL, 0 },
	{ 3, &max_active_cops, NULL, 0 },
	{ 1, NULL, NULL, 0 },
	{ 3, &gUseBadGuyModel, NULL, 0 },
	{ 3, &gUseCopModel, NULL, 1 },
	{ 3, &MaxPlayerDamage, NULL, 22000 },
	{ 3, &mission.id, NULL, 0 },
	{ 3, &player_damage_factor, NULL, 4096 },
	{ 3, &gNeedToLoseTail, NULL, 0 },
	{ 3, NULL, NULL, 0 },
	{ 3, &gCopRespawnTime, NULL, 300 },
	{ 3, &scare_target, NULL, 0 },
	{ 1, NULL, NULL, 0 },
	{ 3, NULL, NULL, 0 },
	{ 3, &gNeedToLoseTail, NULL, 0 },
	{ 1, NULL, "Lose the tail!", 0 },
	{ 1, NULL, "You`ve wrecked your car!", 0 },
	{ 1, NULL, "You lost your target!", 0 },
	{ 1, NULL, "Man, he got away.", 0 },
	{ 3, NULL, NULL, -1 },
	{ 3, NULL, NULL, -1 },
	{ 3, NULL, NULL, -1 },
	{ 3, NULL, NULL, -1 },
	{ 3, NULL, NULL, -1 },
	{ 3, NULL, NULL, -1 },
	{ 3, &gChaseHQMode, NULL, 0 },
	{ 3, &gChaseModeHitsRequired, NULL, 100 },
	{ 3, &mission.maxSpeedEnable, NULL, 0 },
	{ 3, &mission.max_speed, NULL, 0 },
	{ 3, &mission.field_2C8, NULL, 0 },
	{ 3, &mission.show_all_targets, NULL, 0 },
	{ 1, NULL, "Slow down", 0 },
	{ 3, &EventTrigger, NULL, 0 },
	{ 3, &mission.target_timeout, NULL, 0 },
	{ 3, &gDoInterview, NULL, 0 },
	{ 3, &gDoTraining, NULL, 0 },
	{ 3, &mission.target_mode, NULL, 0 },
	{ 3, &gCopsSpeedScale, NULL, 4096 },
	{ 3, &gCopsPowerScale, NULL, 4096 },
	{ 3, &gBatterPlayer, NULL, 0 },
	{ 3, &mission.multiple_commands, NULL, 1 },
	{ 3, &gMinimumCops, NULL, 0 },
	{ 3, &gCopData.autoMaxPowerScaleLimit, NULL, 819 },
	{ 3, &gCopData.autoDesiredSpeedScaleLimit, NULL, 819 },
	{ 3, &gCopData.autoRespawnScaleLimit, NULL, 2048 },
	{ 3, &Roadblock.copRespawnTime, NULL, 0 },
	{ 3, &gCopData.autoBatterPlayerTrigger, NULL, 3072 },
	{ 3, &showMissionTarget, NULL, 1 },
	{ 3, &gCopData.immortal, NULL, 0 },
	{ 3, &felonyData.pursuitFelonyScale, NULL, 2048 },
	{ 3, &mission.total, NULL, 0 },
	{ 3, &DamageBar.active, NULL, 0 },
	{ 3, &gCopData.roadblockTrigger, NULL, 1638 },
	{ 3, &mission.count, NULL, 0 },
	{ 3, &mission.speech_flags, NULL, 0 },
	{ 3, &mission.speech_delay, NULL, 120 },
	{ 3, &mission.speech_delay_range, NULL, 150 },
	{ 3, &mission.num_laps, NULL, 0 },
	{ 3, &mission.lap_count, NULL, 0 },
	{ 1, NULL, NULL, 0 },
	{ 1, NULL, NULL, 0 },
	{ 3, &FelonyBar.active, NULL, 1 },
	{ 3, &gPuppyDogCop, NULL, 0 },
	{ 3, &gCopData.cutOffPowerScale, NULL, 512 },
	{ 3, &gMissionSfxOn, NULL, 0 },
	{ 3, &gMissionSfxPitch, NULL, 6000 },
	{ 3, &mission.field_108, NULL, 0 },
	{ 3, &mission.targetCarId, NULL, 23 }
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

/* [0x68384] [D] */
/* Clears the mission state, keeping end_data, start_data, saved_car and the record
   times; resets the targets and every mission variable to its default. */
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

	for ( i = 0; i < 6; i++, target++ )
	{
		target->radius = 750;
		target->outer_radius = 24000;
		target->timeout = 450;
		target->flags = 0;
		target->position = NULL;
		target->field_14 = 10;
		target->field_18 = NULL;
		target->arrow_height = 1000;
		target->offset[0] = 0;
		target->offset[1] = 0;
		target->offset[2] = 0;
	}

	InitMissionVariables();
	InitTaxiSounds((short *)taxiScareFlags);
	FreakBar.active = 0;

	mission->last_lap = 0x7FFFFFFF;
	mission->best_lap = 0x7FFFFFFF;
	mission->active = 1;
	mission->flags |= 4;
}

/* [0x686BC] [D] */
// NOTE: D2/PC name. Loads mission from MISSIONS\MISSION.BLK and pre-scans it.
void LoadMission(int missionnum)
{
	MISSION_LOOKUP *lookup = MissionLookup;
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

/* [0x68B88] [D] [A] */
/* Sets every mission variable to its default: text variables point at their default
   string, the others get default_val; the damage bar maxima follow their variables.
   NOTE: gChaseModeHitsRequired (DmsVars[31]) is __int16 in the IDB, so it is a short
   here, but the original stores (and reads) it as a 32-bit word; it is stored as a short
   here so the store stays inside the variable. The values fit in 16 bits. */
void InitMissionVariables(void)
{
	DMSVariable *var;

	for ( var = DmsVars; var < DmsVars + 73; var++ )
	{
		if ( var->type == 1 )
		{
			var->data = var->default_str;
		}
		else if ( var->data != NULL )
		{
			if ( var == &DmsVars[31] )
				*(short *)var->data = var->default_val;
			else
				*(int *)var->data = var->default_val;

			if ( var == &DmsVars[31] )
				DamageBar.max = var->default_val;
			else if ( var == &DmsVars[10] )
				PlayerDamageBar.max = var->default_val;
		}
	}
}

/* The rest of the folder, not checked against the IDB yet: these come from stubs.c. The
   marks keep their IDB prototypes in the header. */
// [0x68020] AddMissionHitPenalty
// [0x68054] IsCarInMissionZone
// [0x6821C] CheckMissionBuildingHit
// [0x682C0] RestoreCarState
// [0x68C6C] ExecuteMissionScript
// [0x69D08] HandleMissionTarget
// [0x6A178] HandleChaseHQTarget
// [0x6A318] HandleMissionObjective
// [0x6A60C] AddMissionZone
// [0x6A6C8] UpdateMissionSounds
// [0x6A934] MissionHandler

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
int DrawMissionTextItem(MISSION_TEXT_PSX *text)
{
	char string[16];
	char buffer[128];
	int value;
	int y;
	short textX;

	switch (text->type)
	{
		case MISSION_TEXT_LEFT:
			return PrintString(text->text, text->x, text->y);
		case MISSION_TEXT_RIGHT:
			PrintStringRightAligned(text->text, text->x, text->y);
			break;
		case MISSION_TEXT_CENTRED:
			PrintStringCentred(text->text, text->y);
			break;
		case MISSION_TEXT_TIME:
			y = text->y;
			value = *text->value;
			textX = PrintString(text->text, text->x, y);
			FormatTimeString(string, value, 1);
			return PrintString(string, textX, y);
		case MISSION_TEXT_FORMAT:
			sprintf(buffer, text->text, *text->value);
			PrintString(buffer, text->x, text->y);
			break;
	}

	return 0;
}

// [0x6B450] [D]
// NOTE: name guessed. Prints count mission HUD text items; returns the last item's result.
int DrawMissionTexts(MISSION_TEXT_PSX *texts, int count)
{
	int result;

	result = 0;

	while (count-- != 0)
		result = DrawMissionTextItem(texts++);

	return result;
}
