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
extern PERCENTAGE_BAR FreakBar;
extern void _break(unsigned int code, unsigned int info);
extern void InitialiseFlyBy(int mission);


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

/* [0x68020] [D] */
// NOTE: invented name. Adds n<<14 to the mission timer and n to the bonus counter.
void AddMissionHitPenalty(MISSION_PSX *m, int seconds, char quiet)
{
	m->timer += seconds << 14;
	if (quiet == 0)
	{
		m->bonus_timer = 60;
		m->bonus_seconds = (unsigned char)(m->bonus_seconds + seconds);
	}
}

/* [0x68054] [D] */
// NOTE: invented name. Returns 1 when the position is within 3000 (along the
// main axis) of an active mission zone/entry.
int IsCarInMissionZone(MISSION_PSX *m, VECTOR *position)
{
	MISSION_TARGET_PSX *target = m->targets;
	int i;

	for (i = 0; i < 6; i++, target++)
	{
		int dx, dz, angle, cosval, along, dist;

		if ((target->flags & 1) == 0 || target->position == 0)
			continue;
		dx = target->position->vx - position->vx;
		if (dx < 0)
			dx = position->vx - target->position->vx;
		dz = target->position->vz - position->vz;
		if (dz < 0)
			dz = position->vz - target->position->vz;
		angle = (short)ratan2(dz, dx);
		if (((unsigned short)angle & 0x7FF) - 512 < 0x401)
		{
			along = dz;
			cosval = rcossin_tbl[2 * (unsigned short)angle];
		}
		else
		{
			along = dx;
			cosval = rcossin_tbl[2 * (unsigned short)angle + 1];
		}
		if (along <= 0x7FFFFFFF)
			dist = (along << 12) / cosval;
		else
			dist = 8 * ((along << 9) / cosval);
		if (cosval == 0)
			_break(7u, 0);
		if (dist < 0xBB8)
			return 1;
	}
	return 0;
}

/* [0x6821C] [D] */
// NOTE: invented name. Once per frame, tests the player car against the zones.
void CheckMissionBuildingHit(MISSION_PSX *m)
{
	if ((m->flags & 0x10) != 0)
	{
		if (CameraCnt != zone_check_frame)
		{
			zone_check_frame = CameraCnt;
			zone_check_result = IsCarInMissionZone(m, &car_data[0].location);
		}
		if (zone_check_result != 0)
		{
			m->bonus_timer = 60;
			m->timer += 0x4000;
			m->bonus_seconds = (unsigned char)(m->bonus_seconds + 1);
		}
	}
}

/* [0x682C0] [D] */
// NOTE: invented name. Restores location, direction, damage, FelonyRating
// (car 0) from a saved block.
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
// NOTE: name invented - returns the next mission script command.
int *GetNextMissionCommand(int *cmd)
{
	int v1 = *cmd;
	int v2 = DmsCommandSize[v1];
	int *result = cmd + v2;

	if (v2 > 0)
		return result;
	if (v1 == 70)
		return cmd + cmd[3] + 16;
	if (v1 < 71)
	{
		if (v1 == 20)
			return cmd + 12 * cmd[1] + 8;
		if (v1 == 22 || (v1 >= 21 && v1 != 22))
			return cmd + cmd[2] + 12;
		if (v1 != 2)
			return cmd;
		if (DmsVars[cmd[1]].type != 1)
			return cmd + 3;
		return cmd + cmd[2] + 12;
	}
	if (v1 == 94)
		return cmd + cmd[1] + 8;
	if (v1 >= 95)
	{
		if (v1 == 104)
			return cmd + 4 * cmd[1] + 8;
		return cmd;
	}
	if (v1 == 86)
	{
		int *p = cmd + 1;
		while (*p++ != 0x7FFFFFFF) { }
		return p;
	}
	return cmd;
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
			mission.targetCarId = *(i + 4);
			break;
		case DMS_COM_FOGGY:
			mission.do_fogging = *(i + 4);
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

/* [0x68B88] [D] */
// NOTE: PC name. Sets every DMS variable to its default value.
void InitMissionVariables(void)
{
	DMSVariable *var;
	int i;

	for (i = 0; i < 73; i++)
	{
		var = &DmsVars[i];
		if (var->type == 1)
		{
			if (var->data == 0)
				var->data = &DmsVars[i + 1];
		}
		else if (var->data != 0)
		{
			*(int *)var->data = var->default_val;
			if (i == 31)
				DamageBar.max = (short)var->default_val;
			else if (i == 10)
				PlayerDamageBar.max = (short)var->default_val;
		}
	}
}

/* [0x68C6C] [D] */
// NOTE: PC name. Runs compiled mission commands; a command that waits leaves
// the script pointer unchanged. Labels live in mission.labels.
void ExecuteMissionScript(MISSION_PSX *m)
{
	int advance = CurrentGameMode != 3;
	int *script;
	int *params;
	DMSCommandType command;
	DMSVariable *var;
	int *data;
	int value;
	MISSION_SOUND_PSX *sound;
	short delay;
	unsigned char flags;
	int objective;
	int i;
	int j;
	int carIndex;
	CAR_DATA *car;
	int dir, x, z;
	int targetIndex;
	MISSION_TARGET_PSX *target;
	int count;
	int wait_count;
	int v11;
	int v13;
	int v14;
	int v20;
	int v21;
	int v22;
	int v24;
	int v25;
	int v26;
	int v27;
	int v28;
	int v30;
	int v31;
	int v32;
	int v33;
	int v34;
	int id;
	int *script_end;
	int record_time;
	int record_count;
	int record_lap;
	int timer;
	int v39;
	int v40;
	int v41;
	int v42;
	int v43;
	int dz;
	int mcsValue;
	int *mcsPtr;
	int *mcsPtr2;
	int spuIndex;
	int best;
	int isBest;
	int failed;
	int *labels;
	SAVED_CAR_POS_PSX *saved;
	int result;

	while (1)
	{
		script = m->script;
		command = (DMSCommandType)*script;
		params = script + 1;
		switch (command)
		{
		case DMS_COM_MISSIONEND:
			advance = 0;
			game_over = 1;
			m->active = 0;
			goto advance_script;
		case DMS_COM_SET:
			var = &DmsVars[*params];
			if (var->type == 1)
				var->data = params + 2;
			else if (var->data != 0)
			{
				*(int *)var->data = params[1];
				if (var == &DmsVars[31])
					DamageBar.max = (short)params[1];
				else if (var == &DmsVars[10])
					PlayerDamageBar.max = (short)params[1];
			}
			goto advance_script;
		case DMS_COM_PLAYSOUND:
			sound = &m->sounds[*params];
			sound->bank = (unsigned char)*(params + 4);
			sound->sample = (unsigned char)*(params + 8);
			sound->volume = (short)*(params + 6);
			sound->pitch = (short)*(params + 8);
			delay = (short)*(params + 10);
			flags = 3;
			goto setup_sound;
		case DMS_COM_PLAY3DSOUND:
			sound = &m->sounds[*params];
			sound->bank = (unsigned char)*(params + 4);
			sound->sample = (unsigned char)*(params + 8);
			sound->volume = (short)*(params + 6);
			sound->pitch = (short)*(params + 8);
			delay = (short)*(params + 10);
			flags = 5;
setup_sound:
			sound->flags = flags;
			sound->position = params + 6;
			sound->delay = delay;
			goto advance_script;
		case DMS_COM_WAITFOROBJECTIVECOMPLETE:
			objective = m->objective;
			if (objective == 0)
				goto advance_script;
			if (objective != 0x7FFF)
			{
				advance = 0;
				goto advance_script;
			}
			m->objective = 0;
			goto advance_script;
		case DMS_COM_TIMEPLAYER:
			m->timer = 0;
			m->timer_flags = 140;
			goto advance_script;
		case DMS_COM_COUNTDOWN:
			m->timer_flags = 12;
			m->timer = *params;
			goto advance_script;
		case DMS_COM_STOPPLAYER:
			gStopPadReads = 1;
			goto advance_script;
		case DMS_COM_RELEASEPLAYER:
			gStopPadReads = 0;
			goto advance_script;
		case DMS_COM_INCREASE:
			data = (int *)DmsVars[*params].data;
			++*data;
			goto advance_script;
		case DMS_COM_DECREASE:
			data = (int *)DmsVars[*params].data;
			if (data != 0)
				--*data;
			else
				printf("DMS_COM_DECREASE: DMS variable %d not yet working\n", *params);
			goto advance_script;
		case DMS_COM_ADD:
			data = (int *)DmsVars[*params].data;
			v11 = params[1];
			if (data != 0)
				*data += v11;
			else
				printf("DMS_COM_ADD: DMS variable %d not yet working\n", v11);
			goto advance_script;
		case DMS_COM_SUB:
			data = (int *)DmsVars[*params].data;
			v11 = params[1];
			if (data != 0)
				*data -= v11;
			else
				printf("DMS_COM_SUB: DMS variable %d not yet working\n", v11);
			goto advance_script;
		case DMS_COM_SPAWNCOPS:
			v20 = *params - 1;
			v21 = 0;
			for (i = 0; i <= v20; i++)
			{
				v24 = params[1 + 3 * i];
				v26 = params[2 + 3 * i];
				v27 = params[3 + 3 * i];
				EnsureFreeCarSlot(0);
				v21 = (int)InstantCopCar(v24, v26, v27);
				if (v21 == 0)
					break;
			}
			m->targetCar = (CAR_DATA *)v21;
			goto advance_script;
		case DMS_COM_INFORMPLAYER:
			m->message = (char *)(params + 2);
			m->inform_count = *params;
			goto advance_script;
		case DMS_COM_WAIT:
			wait_count = m->wait_count;
			if (wait_count == 0)
			{
				advance = 0;
				m->wait_count = 30 * *params;
				goto advance_script;
			}
			m->wait_count = wait_count - 1;
			if (wait_count - 1 != 0)
				advance = 0;
			goto advance_script;
		case DMS_COM_SETTARGET:
			for (i = 0; i < 6; i++)
			{
				m->targets[i].radius = 750;
				m->targets[i].outer_radius = 24000;
				m->targets[i].timeout = 450;
				m->targets[i].field_14 = 10;
				m->targets[i].field_18 = 0;
				m->targets[i].arrow_height = 1000;
				m->targets[i].flags = 0;
				m->targets[i].position = 0;
				m->targets[i].offset[0] = 0;
				m->targets[i].offset[1] = 0;
				m->targets[i].offset[2] = 0;
			}
			count = *params;
			if (m->targets[0].outer_radius >= count)
				count = m->targets[0].outer_radius;
			m->targets[0].radius = *params;
			m->targets[0].outer_radius = count;
			m->targets[0].position = m->target_positions;
			m->target_positions[0].vx = params[1];
			m->target_positions[0].vy = 0x7FFFFFFF;
			m->target_positions[0].vz = params[2];
			goto advance_script;
		case DMS_COM_ENABLETARGET:
			m->targets[0].flags |= 1;
			++m->num_targets;
			goto advance_script;
		case DMS_COM_DISABLETARGET:
			m->targets[0].flags &= ~1;
			--m->num_targets;
			goto advance_script;
		case DMS_COM_STOPTIMER:
			m->timer_flags &= ~8;
			goto advance_script;
		case DMS_COM_CONTINUETIMER:
			m->timer_flags |= 8;
			goto advance_script;
		case DMS_COM_MISSIONWINDOW:
			m->window = *params;
			goto advance_script;
		case DMS_COM_ENABLEWINDOW:
			m->flags |= 1;
			goto advance_script;
		case DMS_COM_DISABLEWINDOW:
			m->flags &= ~2;
			goto advance_script;
		case DMS_COM_SETMAXIMUMCOPS:
			if (*params < 5)
				max_active_cops = *params;
			goto advance_script;
		case DMS_COM_COPS_OFF:
			CopsAllowed = 0;
			cop_respawn_timer = 0;
			goto advance_script;
		case DMS_COM_COPS_ON:
			CopsAllowed = 1;
			cop_respawn_timer = 0;
			goto advance_script;
		case DMS_COM_FORCEFELONYRATING:
			if (FelonyRating < 430 * (*params - 1) + 659)
				FelonyRating = 430 * (*params - 1) + 659;
			last_known_x = car_data[0].location.vx;
			last_known_z = car_data[0].location.vz;
			goto advance_script;
		case DMS_COM_ADDCIVCAR:
			EnsureFreeCarSlot(2);
			m->targetCar = InstantCivilianCar((char)params[1], (char)params[2], params[3], params[4], params[5]);
			goto advance_script;
		case DMS_COM_ENABLEPLAYERDAMAGE:
			m->flags |= 4;
			goto advance_script;
		case DMS_COM_DISABLEPLAYERDAMAGE:
			m->flags &= ~4;
			goto advance_script;
		case DMS_COM_KILLTIMER:
			m->timer_flags = 0;
			goto advance_script;
		case DMS_COM_ADDTOTIMER:
			m->timer += *params;
			goto advance_script;
		case DMS_COM_SUBFROMTIMER:
			m->timer -= *params;
			goto advance_script;
		case DMS_COM_PLAYERCARDAMAGE:
			car = &car_data[PlayerCar];
			for (i = 0; i < 6; i++)
				car->damage[i] = (short)*params;
			car->totalDamage = (short)(6 * *params);
			car->needsDenting = 1;
			goto advance_script;
		case DMS_COM_69:
			targetIndex = *params;
			target = &m->targets[targetIndex];
			target->radius = 750;
			target->outer_radius = 24000;
			target->timeout = 450;
			target->field_14 = 10;
			target->arrow_height = 1000;
			target->flags = 0;
			target->position = 0;
			target->field_18 = 0;
			target->offset[0] = 0;
			target->offset[1] = 0;
			target->offset[2] = 0;
			count = params[1];
			if (target->outer_radius < count)
				target->outer_radius = count;
			target->radius = count;
			target->position = &m->target_positions[targetIndex];
			target->position->vx = params[2];
			target->position->vy = 0x7FFFFFFF;
			target->position->vz = params[3];
			target->flags |= 1;
			++m->num_targets;
			goto advance_script;
		case DMS_COM_70:
			target = &m->targets[*params];
			target->field_14 = (short)params[1];
			target->field_18 = params + 3;
			goto advance_script;
		case DMS_COM_71:
			target = &m->targets[*params];
			target->arrow_height = params[1];
			target->offset[0] = params[2];
			target->offset[1] = params[3];
			target->offset[2] = params[4];
			goto advance_script;
		case DMS_COM_74:
			mcsData.field_D0 = (char)*params;
			goto advance_script;
		case DMS_COM_77:
			StartMiniCutScene(&mcsData);
			goto advance_script;
		case DMS_COM_78:
			if (ControlMiniCutScene(&mcsData) != 0)
				advance = 0;
			goto advance_script;
		case DMS_COM_80:
			mcsPtr = &mcsData.field_94 + 5 * *params;
			*mcsPtr = params[1];
			mcsPtr[1] = 0;
			mcsPtr[2] = params[2];
			mcsPtr[18] = (char)params[3];
			mcsPtr[16] = (char)params[4];
			mcsPtr[17] = params[5];
			mcsPtr[3] = params[6];
			goto advance_script;
		case DMS_COM_82:
			mcsPtr = ((int **)mcsCameraParts)[*params];
			mcsPtr[4] = (int)(params + 1);
			mcsPtr[20] = params[4];
			goto advance_script;
		case DMS_COM_83:
			/* NOTE: original writes through MEMORY[0x36] for case != 0/1. */
			if (*params == 0)
				*(int *)((char *)&mcsData + 0x36) = params[1];
			else if (*params == 1)
				*(int *)((char *)&mcsData.cameras[1] + 0x36) = params[1];
			else
				*(int *)0x36 = params[1];
			((char *)&mcsData)[0x34] = 0;
			((char *)&mcsData)[0x37] = 0;
			goto advance_script;
		case DMS_COM_85:
			AddMissionZone(&mission, *params, params[1], params[2]);
			goto advance_script;
		case DMS_COM_LOADTRAIL:
			advance = 0;
			goto advance_script;
		case DMS_COM_87:
			if (EventFinished == 0)
				advance = 0;
			goto advance_script;
		case DMS_COM_STOREPLAYER:
			m->end_data.vx = car_data[0].location.vx;
			m->end_data.vy = car_data[0].location.vy;
			m->end_data.vz = car_data[0].location.vz;
			m->end_data.direction = car_data[0].direction;
			m->end_data.felony = FelonyRating;
			m->end_data.totaldamage = car_data[0].totalDamage;
			for (i = 0; i < 6; i++)
				m->end_data.damage[i] = car_data[0].damage[i];
			m->end_data.dawn_count = DawnCount;
			m->end_data.timer = m->timer;
			gHaveStoredData = 1;
			goto advance_script;
		case DMS_COM_DISABLETARGETPULSE:
			m->flags |= 0x10;
			goto advance_script;
		case DMS_COM_ENABLETARGETPULSE:
			m->flags &= ~0x10;
			goto advance_script;
		case DMS_COM_92:
			m->targets[*params].outer_radius = params[1];
			goto advance_script;
		case DMS_COM_93:
			mcsData.field_74.vx = *params;
			mcsData.field_74.vy = params[1];
			mcsData.field_74.vz = params[2];
			goto advance_script;
		case DMS_COM_94:
			m->status_text = (char *)(params + 1);
			goto advance_script;
		case DMS_COM_95:
			for (i = 0; i < 4; i++)
				gCopData.trigger[i] = (short)params[i];
			goto advance_script;
		case DMS_COM_96:
			m->targets[*params].flags = params[1];
			goto advance_script;
		case DMS_COM_97:
			target = &m->targets[*params];
			v25 = params[1];
			if (v25 < 0)
			{
				if (v25 == -2)
					target->position = &m->targetCar->location;
				else if (v25 == -1)
					target->position = &EventTargetPosition;
			}
			else
				target->position = &car_data[v25].location;
			goto advance_script;
		case DMS_COM_SETGARAGEDOOR:
			garageDoorPos.vx = *params;
			garageDoorPos.vy = params[1];
			garageDoorPos.vz = params[2];
			goto advance_script;
		case DMS_COM_99:
			id = m->id;
			script_end = m->script_end;
			InitialiseMissionDefaults(m);
			m->script_end = script_end;
			m->id = id;
			m->script = (int *)MissionMallocPtr;
			advance = 0;
			CompileMissionCommand((int *)MissionMallocPtr, script_end);
			goto advance_script;
		case DMS_COM_100:
			m->script = (int *)MissionMallocPtr;
			advance = 0;
			goto advance_script;
		case DMS_COM_RECORDUPDATE:
			timer = m->timer;
			record_time = m->record_time;
			count = m->count;
			if (m->target_mode == 2)
			{
				record_count = (short)m->record_count;
				if (record_count <= count)
					isBest = 1;
				else
				{
					isBest = 0;
					if (count != record_count)
						isBest = 0;
					else if (record_time < timer)
						isBest = 0;
					else
						isBest = 1;
				}
			}
			else
			{
				best = timer < record_time;
				if ((m->timer_flags & 0x80) == 0)
					best = record_time < timer;
				isBest = best;
			}
			if (isBest != 0)
			{
				m->record_count = count;
				m->record_time = timer;
			}
			goto advance_script;
		case DMS_COM_102:
			if (m->targetCar != 0)
				gWaitForTargetCar = 0;
			else
			{
				gWaitForTargetCar = 1;
				advance = 0;
			}
			goto advance_script;
		case DMS_COM_SPEECH:
			sound = &m->sounds[*params];
			sound->delay = (short)params[2];
			sound->flags = 1;
			sound->sample = (unsigned char)params[8];
			goto advance_script;
		case DMS_COM_104:
			m->speech_list = params;
			goto advance_script;
		case DMS_COM_GOTO:
			v11 = *params;
			goto do_goto;
		case DMS_COM_LAPTIME:
			if (m->num_laps == 0x7FFFFFFF)
				v32 = m->timer;
			else
				v32 = m->timer - m->lap_start;
			timer = m->timer;
			record_lap = m->record_lap;
			m->last_lap = v32;
			m->lap_start = timer;
			if (v32 < record_lap)
				m->record_lap = v32;
			if (v32 < m->best_lap)
				m->best_lap = v32;
			goto advance_script;
		case DMS_COM_FLYBY:
			if (NoPlayerControl != 0)
				m->script = m->script + 1;	/* NOTE: LABEL_138 fallthrough */
			else
			{
				v39 = CurrentGameMode;
				if (CurrentGameMode == 1)
				{
					if (gCurrentMissionNumber == 18)
						CurrentGameMode = 5;
					else
						InitialiseFlyBy(gCurrentMissionNumber);
					v39 = CurrentGameMode;
				}
				if (v39 != 5)
					advance = 0;
			}
			if (NoPlayerControl != 0)
				CurrentGameMode = 5;
			goto advance_script;
		case DMS_COM_IFEQUAL:
			if (*(int *)DmsVars[*params].data == *(int *)DmsVars[params[1]].data)
			{
				v11 = params[2];
do_goto:
				if (v11 < 0)
					v11 = ~v11;
				m->script = m->labels[v11];
				advance = 0;
			}
			goto advance_script;
		case DMS_COM_111:
			mcsData.field_70 = mcsLookTargets[*params];
			goto advance_script;
		case DMS_COM_DOPPLERPOSITION:
			m->sfx_position = params;
			goto advance_script;
		case DMS_COM_STORECAR:
			car = &car_data[params[1]];
			saved = &(&m->saved_car)[*params];
			saved->vx = car->location.vx;
			saved->vy = car->location.vy;
			saved->vz = car->location.vz;
			saved->direction = car->direction;
			for (i = 0; i < 6; i++)
				saved->damage[i] = car->damage[i];
			saved->totaldamage = car->totalDamage;
			*(short *)&saved->model = felonyData.reoccurrenceDelay[20 * car->id + 7].current;
			goto advance_script;
		case DMS_COM_RECREATECAR:
			saved = &(&m->saved_car)[*params];
			EnsureFreeCarSlot(2);
			car = InstantCivilianCar((char)saved->model, (char)saved->palette,
				saved->direction, saved->vx, saved->vz);
			for (i = 0; i < 6; i++)
				car->damage[i] = saved->damage[i];
			car->totalDamage = saved->totaldamage;
			car->needsDenting = 1;
			goto advance_script;
		default:
			goto advance_script;
		}
advance_script:
		if (advance)
			m->script = GetNextMissionCommand(m->script);
		if (m->multiple_commands != 0 && advance && m->script < m->script_end)
			continue;
		return;
	}
}

/* [0x69D08] [D] */
// NOTE: guessed from PC HandleMissionObjective call order; target/tail logic.
int HandleMissionTarget(MISSION_PSX *m, MISSION_TARGET_PSX *target)
{
	int dist = 0x7FFFFFFF;
	int timeout;
	VECTOR *position;
	int dx, dz, angle, cosval, along;
	unsigned int distance;
	int result;
	int flags;
	int target_mode;

	if ((target->flags & 1) == 0)
		return dist;
	if (m->target_timeout != 0)
	{
		timeout = target->timeout;
		if (timeout != 0)
			target->timeout = timeout - 1;
		else
		{
			m->objective = 7;
			--m->num_targets;
			target->flags = 0;
		}
	}
	position = target->position;
	dx = car_data[0].location.vx - position->vx;
	if (dx < 0)
		dx = position->vx - car_data[0].location.vx;
	dz = car_data[0].location.vz - position->vz;
	if (dz < 0)
		dz = position->vz - car_data[0].location.vz;
	angle = (short)ratan2(dz, dx);
	if (((unsigned short)angle & 0x7FF) - 512 < 0x401)
	{
		along = dz;
		cosval = rcossin_tbl[2 * (unsigned short)angle];
	}
	else
	{
		along = dx;
		cosval = rcossin_tbl[2 * (unsigned short)angle + 1];
	}
	if (along <= 0x7FFFFFFF)
		distance = (unsigned int)((along << 12) / cosval);
	else
		distance = (unsigned int)(8 * ((along << 9) / cosval));
	dist = (int)distance;
	result = dist;
	if (m->objective != 2)
		return result;
	if (distance >= (unsigned int)target->outer_radius)
	{
		if (gNeedToLoseTail == 0 || player_position_known <= 0)
			target->flags &= ~4;
		if ((m->flags & 1) == 0 || m->window >= m->timer)
			target->flags &= ~2;
		if (mission.maxSpeedEnable == 0 || mission.max_speed >= car_data[0].speed)
		{
			target->flags &= ~8;
			return dist;
		}
		if ((target->flags & 8) == 0)
			m->inform_count = 300;
		target->flags |= 8;
		return dist;
	}
	if (gNeedToLoseTail != 0 && player_position_known > 0 && FelonyRating >= 659)
	{
		if ((target->flags & 4) == 0)
			m->inform_count = 300;
		target->flags |= 4;
		return dist;
	}
	flags = target->flags;
	target->flags = flags & ~4;
	if ((m->flags & 1) == 0 || m->window >= m->timer)
	{
		target->flags &= ~2;
		if (mission.maxSpeedEnable == 0 || mission.max_speed >= car_data[0].speed)
		{
			int outside = distance >= (unsigned int)target->radius;

			target->flags &= ~8;
			if (!outside)
			{
				target_mode = m->target_mode;
				--m->num_targets;
				if (target_mode == 2)
				{
					++m->count;
					m->timer += 0x4000;
				}
				m->objective = 0x7FFF;
				target->flags = 0;
				mission_target_set = 0;
				return 0x7FFFFFFF;
			}
			return dist;
		}
		if ((target->flags & 8) == 0)
			m->inform_count = 300;
		target->flags |= 8;
		return dist;
	}
	if ((flags & 2) == 0)
		m->inform_count = 300;
	target->flags |= 2;
	if (distance >= (unsigned int)target->radius)
		return dist;
	FelonyRating += 34;
	last_known_x = car_data[0].location.vx;
	last_known_z = car_data[0].location.vz;
	if (FelonyRating >= 4097)
		FelonyRating = 4096;
	return (int)distance;
}

/* [0x6A178] [D] */
// NOTE: guessed name - Chase HQ mode target handling.
void HandleChaseHQTarget(MISSION_PSX *m, MISSION_TARGET_PSX *target)
{
	unsigned int dist2;
	int dx = car_data[0].location.vx - target->position->vx;
	int dz = car_data[0].location.vz - target->position->vz;
	int chaseDelay;
	int v7;
	int reason;

	dist2 = (unsigned int)(dx * dx + dz * dz);
	if (gChaseHQMode == 0)
		goto check_radius;
	FreakBar.active = 1;
	chaseDelay = m->ChaseHitDelay;
	if (chaseDelay != 0)
		--m->ChaseHitDelay;
	if (ReplayMode == 3)
	{
		v7 = ((*ReplayParameterPtr - (int)CameraCnt) << 14) / 30;
		if (v7 < 0)
			v7 = 0;
		m->timer = v7;
		m->timer_flags = 4;
	}
	if (car_data[23].totalDamage >= gChaseModeHitsRequired)
	{
		HitLeadCar = 1;
		m->objective = 0x7FFF;
		reason = m->ChaseHitDelay != 0 ? 5 : 6;
		m->failed_reason = reason;
	}
	else if (*ReplayParameterPtr >= (int)CameraCnt)
	{
		/* nothing */
	}
	else if (dist2 < (unsigned int)target->radius)
	{
		m->objective = 0x7FFF;
	}
	else
	{
		m->objective = 4080;
		m->failed_reason = 3;
	}
check_radius:
	if ((unsigned int)target->outer_radius < dist2)
	{
		m->objective = 4080;
		m->failed_reason = 3;
	}
}

/* [0x6A318] [D] */
// NOTE: name from Driver PC (HandleMissionObjective).
void HandleMissionObjective(MISSION_PSX *m)
{
	int nearest_dist = 0x7FFFFFFF;
	int next_dist = 0x7FFFFFFF;
	MISSION_TARGET_PSX *nearest = 0;
	MISSION_TARGET_PSX *target = m->targets;
	int i;
	int dist;
	int objective;
	int targetCarIndex;
	int v15;

	for (i = 0; i < 6; i++, target++)
	{
		dist = HandleMissionTarget(m, target);
		if (dist < nearest_dist)
		{
			next_dist = nearest_dist;
			nearest_dist = dist;
			nearest = target;
		}
		else if (dist < next_dist)
			next_dist = dist;
	}
	if (next_dist - nearest_dist >= 401 || (mission_target_set == 0 && nearest_dist != 0x7FFFFFFF))
	{
		mission_target_set = 1;
		mission_target = nearest;
		mission_target_pos = *nearest->position;
	}
	objective = m->objective;
	if (objective == 4)
	{
		int scare = scare_target;

		FreakBar.active = 1;
		FreakBar.max = (short)scare;
		v15 = HandleTaxiSounds(taxiScareFlags, car_data, m->scare_meter);
		m->scare_meter = (short)v15;
		FreakBar.position = (short)v15;
		v15 = 0x7FFF;
		if (m->scare_meter >= scare)
			m->objective = v15;
		return;
	}
	if (objective < 5)
	{
		if (objective == 2 && m->field_108 != 0)
			HandleChaseHQTarget(m, m->targets);
		return;
	}
	if (objective > 6)
		return;
	if (objective == 5)
	{
		HandleChaseHQTarget(m, m->targets);
		return;
	}
	if (m->targetCar != 0)
	{
		targetCarIndex = m->targetCar->id;
		if ((((unsigned short)felonyData.reoccurrenceDelay[20 * targetCarIndex + 3].current) >> 8) != 0)
		{
			if (m->targetCar->totalDamage >= gChaseModeHitsRequired)
			{
				m->objective = 0x7FFF;
				if ((((unsigned short)felonyData.reoccurrenceDelay[20 * targetCarIndex + 4].current) >> 8) == 0 || gCopData.immortal == 0)
					m->targetCar = 0;
			}
			return;
		}
		for (i = 0; i < 6; i++)
		{
			if (m->targets[i].position == &m->targetCar->location)
				m->targets[i].flags &= ~1;
		}
		m->failed_reason = 3;
		m->objective = 4080;
		m->targetCar = 0;
	}
}

/* [0x6A60C] [D] */
// NOTE: invented name. DMS_COM_85: takes a free 44-byte entry, stores its type
// and x/z position with the standard target defaults.
int AddMissionZone(MISSION_PSX *m, int radius, int x, int z)
{
	int i;

	for (i = 0; i < 6; i++)
	{
		if ((m->targets[i].flags & 1) == 0)
		{
			m->target_positions[i].vx = x;
			m->target_positions[i].vz = z;
			m->targets[i].radius = 750;
			m->targets[i].outer_radius = 24000;
			m->targets[i].timeout = 450;
			m->targets[i].field_14 = 10;
			m->targets[i].field_18 = 0;
			m->targets[i].arrow_height = 1000;
			m->targets[i].offset[0] = 0;
			m->targets[i].offset[1] = 0;
			m->targets[i].offset[2] = 0;
			m->targets[i].radius = radius;
			m->targets[i].position = &m->target_positions[i];
			m->targets[i].flags = 1;
			++m->num_targets;
			return 1;
		}
	}
	return 0;
}

/* [0x6A6C8] [D] */
// NOTE: invented name. Per frame: random speech from speech_list by timer,
// then counts down the three mission sounds and plays them.
void UpdateMissionSounds(MISSION_PSX *m)
{
	int speech_flags = m->speech_flags;
	MISSION_SOUND_PSX *sound = m->sounds;
	int speech_timer;
	int canSpeak;
	int rnd;
	int range;
	int i;

	if ((speech_flags & 1) != 0)
	{
		speech_timer = m->speech_timer;
		if (speech_timer > 0)
		{
			m->speech_timer = speech_timer - 1;
			goto sounds;
		}
		canSpeak = 0;
		if ((speech_flags & 2) == 0 || (player_position_known > 0 && FelonyRating >= 659))
			canSpeak = 1;
		if (canSpeak != 0)
		{
			rnd = Random((char)speech_flags);
			if (*m->speech_list == 0)
				_break(7u, 0);
			PlaySpeech(&gSpeechQueue, m->speech_list[rnd % *m->speech_list + 1]);
			range = m->speech_delay_range;
			if (range == 0)
				_break(7u, 0);
			m->speech_timer = m->speech_delay + rnd % range;
		}
	}
sounds:
	for (i = 0; i < 3; i++)
	{
		sound = &m->sounds[i];
		if ((sound->flags & 1) != 0)
		{
			if (sound->delay <= 0)
			{
				if ((sound->flags & 6) == 2)
					StartSound(-1, sound->bank, sound->sample, sound->volume, sound->pitch);
				else if ((sound->flags & 6) >= 3)
				{
					if ((sound->flags & 6) == 4)
						Start3DSoundVolPitch(-1, sound->bank, sound->sample,
							sound->position[0], sound->position[1], sound->position[2],
							sound->volume, sound->pitch);
				}
				else if ((sound->flags & 6) == 0)
					PlaySpeech(&gSpeechQueue, sound->sample);
				sound->flags &= ~1;
			}
			else
				--sound->delay;
		}
	}
}

/* [0x6A934] [D] */
// NOTE: name from Driver PC (MissionHandler); runs the script and objectives.
void MissionHandler(MISSION_PSX *m)
{
	int bonus_timer;
	int script_advance;
	int target_mode;
	int *list;
	int i;
	int target_positions;
	int list_value;
	int timer_flags;
	int v15;
	int timer;
	int inform_count;

	if (mission.script == 0 || mission.script_end == 0 || pauseflag != 0)
		return;
	UpdateMissionSounds(m);
	bonus_timer = m->bonus_timer;
	if (bonus_timer == 0)
		m->bonus_seconds = 0;
	else
		m->bonus_timer = (unsigned char)(bonus_timer - 1);
	if (m->script < m->script_end)
	{
		if (m->objective == 4080)
			goto game_over;
		target_mode = m->target_mode;
		if (target_mode == 1)
		{
			m->script += 1;
			m->target_mode = 2;
		}
		else if (target_mode >= 2)
		{
			if (target_mode == 2)
			{
				list = m->script;
				if (m->num_targets < 6)
				{
					m->objective = 2;
					list_value = *list;
					if (list_value == 0x7FFFFFFF)
						goto no_target;
					for (i = 0; i < 6; i++)
					{
						if ((m->targets[i].flags & 1) == 0)
							break;
					}
					if (i == 6)
						goto no_target;
					m->target_positions[i].vx = list_value;
					m->target_positions[i].vz = list[1];
					m->targets[i].radius = 750;
					m->targets[i].outer_radius = 24000;
					m->targets[i].timeout = 450;
					m->targets[i].field_14 = 10;
					m->targets[i].arrow_height = 1000;
					m->targets[i].flags = 0;
					m->targets[i].position = 0;
					m->targets[i].field_18 = 0;
					m->targets[i].offset[0] = 0;
					m->targets[i].offset[1] = 0;
					m->targets[i].offset[2] = 0;
					m->targets[i].position = &m->target_positions[i];
					m->targets[i].flags = 1;
					++m->num_targets;
					list += 2;
				}
no_target:
				if (m->num_targets == 0)
				{
					m->target_mode = 0;
					++list;
				}
				m->script = list;
			}
		}
		else if (target_mode == 0)
			ExecuteMissionScript(m);
	}
	if (m->objective == 4080)
		goto game_over;
	if (CurrentGameMode == 5)
	{
		timer_flags = m->timer_flags;
		if ((timer_flags & 8) != 0)
		{
			if ((timer_flags & 0x80) != 0)
			{
				v15 = m->timer + 546;
				m->timer = v15;
				if (v15 > 58982400)
					m->timer = 58982400;
			}
			else
			{
				timer = m->timer;
				v15 = timer - 546;
				if (timer != 0)
				{
					m->timer = v15;
					if (v15 < 0)
						m->timer = 0;
				}
				else
				{
					mission.objective = 4080;
					mission.failed_reason = 1;
					m->timer_flags &= ~8;
				}
			}
		}
	}
	HandleMissionObjective(m);
	if ((m->objective & 0x8000) != 0)
	{
		CopsAllowed = 0;
		m->objective = 0x7FFF;
	}
	inform_count = m->inform_count;
	if (inform_count != 0)
		m->inform_count = inform_count - 1;
	if ((m->flags & 4) != 0 && car_data[0].totalDamage >= MaxPlayerDamage)
	{
		m->objective = 4080;
		m->failed_reason = 2;
	}
	if (m->objective == 4080)
	{
game_over:
		{
			int delay = m->gameover_delay;

			CopsAllowed = 0;
			showMissionTarget = 0;
			if (delay != 0)
			{
				m->gameover_delay = delay - 1;
				if (delay - 1 == 0)
				{
					game_over = 1;
					m->active = 0;
				}
			}
			else
				m->gameover_delay = 60;
			gStopPadReads = 1;
		}
	}
}

/* [0x6ACC8] [D] */
// NOTE: guessed name - formats MM:SS[:hh] into a buffer, returns hundredths.
int FormatTimeString(char *buffer, int time, char hundredths)
{
	unsigned int v4 = 0;
	int v8;

	if (time == 0x7FFFFFFF)
	{
		v8 = sprintf(buffer, "--:--");
		if (hundredths != 0)
		{
			sprintf(&buffer[v8], ":--");
			return 0;
		}
	}
	else
	{
		v4 = (unsigned int)((100 * (time % 0x4000)) >> 14);
		if (100 * (time % 0x4000) < 0)
			v4 = (unsigned int)((100 * (time % 0x4000) + 0x3FFF) >> 14);
		v8 = sprintf(buffer, "%02d:%02d", (time / 0x4000) / 60, (time / 0x4000) % 60);
		if (hundredths != 0)
			sprintf(&buffer[v8], ":%02d", v4);
	}
	return (int)v4;
}

/* [0x6B320] [D] */
// NOTE: guessed name - prints one mission text item.
int DrawMissionTextItem(MISSION_TEXT_PSX *text)
{
	int result = 0;
	char buffer[128];
	char string[16];
	int value;

	switch (text->type)
	{
	case 0:
		result = PrintString(text->text, text->x, text->y);
		break;
	case 1:
		PrintStringRightAligned(text->text, text->x, text->y);
		break;
	case 2:
		PrintStringCentred(text->text, text->y);
		break;
	case 3:
		value = *text->value;
		result = PrintString(text->text, text->x, text->y);
		FormatTimeString(string, value, 1);
		result = PrintString(string, result, text->y);
		break;
	case 4:
		sprintf(buffer, text->text, *text->value);
		PrintString(buffer, text->x, text->y);
		break;
	default:
		break;
	}
	return result;
}

/* [0x6B450] [D] */
// NOTE: guessed name - draws a list of mission text items.
int DrawMissionTexts(MISSION_TEXT_PSX *texts, int count)
{
	int i;
	int result = 0;

	for (i = 0; i < count; i++)
		result = DrawMissionTextItem(&texts[i]);
	return result;
}
