#include "driver.h"
/* Driver 1 PSX - mission state, HUD and target drawing.
   IDA folder: GAME/MISSION.C, addresses 0x55CA0-0x6B77C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* NOTE: file-local layouts from IDA (psx/types/game.h); propose moving the
   shared MISSION_PSX / CAR_DATA / VECTOR / POLY_G* types to a common header. */
/* Only primptr/ot/primptr/id matter here (DRAWENV/DISPENV follow in IDA). */
extern PERCENTAGE_BAR FreakBar;			/* 0xBE774 */
extern DMSVariable DmsVars[];
extern void _break(unsigned int code, unsigned int info);

/* NOTE: the D1 mission state (0xC6F04), owned here per psx/names/data.tsv. */
MISSION_PSX mission;


/* [0x55CA0] [D] */
// NOTE: overmap (guess): target position relative to the player, scaled by
// overlaidmaps[GameLevel] and clamped with Long2DDistance.
char *DrawOverheadTarget(int *target)
{
	int dx = 2 - (*target - car_data[0].location.vx);
	int dz;
	int distance;
	OVERMAP *map;
	int scale;
	int scaled;
	unsigned int v7;
	OTTYPE *ot;
	unsigned char colour;
	int v10;
	VECTOR pos;
	VECTOR point;
	int nx, nz;
	POLY_G3 *tri;
	POLY_G4 *quad;
	DR_TPAGE *p;

	point.vx = *target - car_data[0].location.vx;
	dz = target[2];
	pos.vz = dx >> 2;
	point.vz = dz - car_data[0].location.vz;
	pos.vx = (dz - car_data[0].location.vz + 2) >> 2;
	distance = Long2DDistance(&dummy, &pos);
	map = &overlaidmaps[GameLevel];
	scale = map->scale;
	if (distance == 0x80000000 && scale == -1)
		_break(6u, 0);
	scaled = distance / scale;
	if (scaled > overheadMapScale)
	{
		if (scaled == 0)
			_break(7u, 0);
		if (scaled == -1 && pos.vx * overheadMapScale == 0x80000000)
			_break(6u, 0);
		if (scaled == -1 && pos.vz * overheadMapScale == 0x80000000)
			_break(6u, 0);
		pos.vx = pos.vx * overheadMapScale / scaled;
		pos.vz = pos.vz * overheadMapScale / scaled;
	}
	nx = -pos.vx;
	nz = -pos.vz;
	v7 = (unsigned int)map->scale;
	ot = current->ot;
	colour = (unsigned char)-76;
	v10 = Long2DDistance(&dummy, &point);
	if (gNight != 0)
		colour = 75;
	if (46 * v7 >= (unsigned int)v10)
	{
		WorldToOverheadMapPositions(&pos, &pos, 3, 1, 0);
		tri = (POLY_G3 *)current->primptr;
		setPolyG3(tri);
		tri->x0 = (short)pos.vx;
		tri->y0 = (short)pos.vz;
		tri->x1 = (short)point.vx;
		tri->y1 = (short)point.vz;
		tri->x2 = (short)nx;
		tri->r0 = 0; tri->g0 = 0; tri->b0 = 0;
		tri->r1 = colour; tri->g1 = colour; tri->b1 = colour;
		tri->r2 = 0; tri->g2 = 0; tri->b2 = 0;
		tri->y2 = (short)nz;
		setSemiTrans(tri, 1);
		addPrim(ot, tri);
		current->primptr += sizeof(POLY_G3);
	}
	else
	{
		int v11 = v10 / v7;
		int v12 = 46 * (point.vx - nx);
		int v13 = 46 * (point.vz - nz);
		int v14;
		int px, pz;

		if (v11 == -1 && v12 == 0x80000000)
			_break(6u, 0);
		if (v11 == -1 && v13 == 0x80000000)
			_break(6u, 0);
		v14 = v13 / v11;
		if (v11 == -1 && 46 * (point.vx - pos.vx) == 0x80000000)
			_break(6u, 0);
		if (v11 == -1 && 46 * (point.vz - pos.vz) == 0x80000000)
			_break(6u, 0);
		px = nx + v12 / v11;
		pz = nz + v14;
		point.vx = pos.vx + 46 * (point.vx - pos.vx) / v11;
		point.vz = pos.vz + 46 * (point.vz - pos.vz) / v11;
		WorldToOverheadMapPositions(&pos, &pos, 4, 1, 0);
		quad = (POLY_G4 *)current->primptr;
		setPolyG4(quad);
		quad->x0 = (short)pos.vx;
		quad->y0 = (short)pos.vz;
		quad->x1 = (short)point.vx;
		quad->y1 = (short)point.vz;
		quad->x2 = (short)nx;
		quad->y2 = (short)nz;
		quad->x3 = (short)px;
		quad->r0 = 0; quad->g0 = 0; quad->b0 = 0;
		quad->r1 = colour; quad->g1 = colour; quad->b1 = colour;
		quad->r2 = 0; quad->g2 = 0; quad->b2 = 0;
		quad->r3 = colour; quad->g3 = colour; quad->b3 = colour;
		quad->y3 = (short)pz;
		setSemiTrans(quad, 1);
		addPrim(ot, quad);
		current->primptr += sizeof(POLY_G4);
	}
	/* semi-transparency mode 2 (subtractive) for the marker, drawn before it */
	p = (DR_TPAGE *)current->primptr;
	setDrawTPage(p, 1, 1, 0x40);
	addPrim(ot, p);
	current->primptr += sizeof(DR_TPAGE);
	return current->primptr;
}

/* [0x56A18] [D] */
// NOTE: overlays (guess): draws the arrow model above the mission target,
// selected by target flags and bobbing with CameraCnt.
void DrawWorldTarget(MISSION_TARGET_PSX *target)
{
	TARGET_ARROW_MODEL *model = targetArrowModel;
	VECTOR pos;
	int flags = 0;

	if (target == 0)
	{
		pos = mission_target_pos;
	}
	else
	{
		flags = target->flags;
		if ((flags & 0x20) == 0 && target->position != 0)
		{
			GetTargetPosition(target, &pos);
			pos.vx += target->offset[0];
			pos.vy += target->offset[1];
			pos.vz += target->offset[2];
			if ((flags & 4) != 0)
				model = &targetArrowModel[1];
			else if ((flags & 2) != 0)
				model = &targetArrowModel[2];
			else if ((flags & 8) != 0)
				model = &targetArrowModel[3];
		}
		else
		{
			return;
		}
	}
	pos.vy -= (CameraCnt % 16) << 6;
	DrawTargetArrowModel(model, &pos, flags & 0x80);
}

/* [0x57458] [D] */
// NOTE: overmap (guess): blips for active mission targets (flag & 0x11 == 1).
void DrawOverheadTargets(MISSION_PSX *mission)
{
	VECTOR positions[6];
	VECTOR *out = positions;
	MISSION_TARGET_PSX *target = mission->targets;
	int count = 0;
	int i;

	for (i = 0; i < 6; i++, target++)
	{
		if ((target->flags & 0x11) == 1)
		{
			*out = *target->position;
			++out;
			++count;
		}
	}
	if (count != 0)
		DrawTargetBlip(positions, count, map_blip_grey, 4, 1, 0x20);
}

/* [0x67E58] [D] */
// NOTE: overlays (guess): target world position; y from data or MapHeight
// when 0x7FFFFFFF; negated when flag 0x40 is set.
void GetTargetPosition(MISSION_TARGET_PSX *target, VECTOR *pos)
{
	VECTOR *position = target->position;
	int y;

	pos->vx = position->vx;
	pos->vz = position->vz;
	if ((target->flags & 0x40) != 0)
		y = -position->vy;
	else if (position->vy == 0x7FFFFFFF)
		y = -MapHeight(pos);
	else
		y = position->vy;
	pos->vy = y;
}

/* [0x68384] [D] */
// NOTE: clears the MISSION_PSX but keeps end_data, start_data, saved_car,
// record_time..record_count; resets the targets and player damage state.
void InitialiseMissionDefaults(MISSION_PSX *mission)
{
	int start_data[11];
	int end_data[11];
	int saved_car[8];
	int records[4];
	int i;
	unsigned int flags;

	for (i = 0; i < 11; i++)
	{
		start_data[i] = ((int *)&mission->start_data)[i];
		end_data[i] = ((int *)&mission->end_data)[i];
	}
	for (i = 0; i < 8; i++)
		saved_car[i] = ((int *)&mission->saved_car)[i];
	records[0] = mission->record_time;
	records[1] = mission->best_lap;
	records[2] = mission->record_lap;
	records[3] = mission->record_count;
	memset(mission, 0, sizeof(MISSION_PSX));
	for (i = 0; i < 8; i++)
		((int *)&mission->saved_car)[i] = saved_car[i];
	for (i = 0; i < 11; i++)
		((int *)&mission->end_data)[i] = end_data[i];
	for (i = 0; i < 11; i++)
		((int *)&mission->start_data)[i] = start_data[i];
	mission->record_time = records[0];
	mission->best_lap = records[1];
	mission->record_lap = records[2];
	mission->record_count = records[3];
	gPlayerCarModelType = 0;
	gDoCrates = 0;
	for (i = 0; i < 6; i++)
	{
		mission->targets[i].radius = 750;
		mission->targets[i].outer_radius = 24000;
		mission->targets[i].timeout = 450;
		mission->targets[i].field_14 = 10;
		mission->targets[i].field_18 = 0;
		mission->targets[i].arrow_height = 1000;
		mission->targets[i].flags = 0;
		mission->targets[i].position = 0;
		mission->targets[i].offset[0] = 0;
		mission->targets[i].offset[1] = 0;
		mission->targets[i].offset[2] = 0;
	}
	InitMissionVariables();
	InitTaxiSounds((short *)taxiScareFlags);
	FreakBar.active = 0;
	flags = (unsigned int)mission->flags;
	mission->last_lap = 0x7FFFFFFF;
	mission->best_lap = 0x7FFFFFFF;
	mission->active = 1;
	mission->flags = (int)(flags | 4);
}

/* [0x6AF48] [D] */
// NOTE: D1 DrawTimer is larger than D2 (extra lap/split output); draws the
// Trailblazer HUD coloured by flagsColour rather than a plain timer.
int DrawTimer(int *missionCounts, short x, short y)
{
	COLOUR_BAND *band;
	COLOUR_BAND *prev;
	int value;
	int v15, v16, v17;
	int v22, v23, v24;
	unsigned char len;
	char buffer[8], string[8];
	short textY;

	short ret = DrawMissionTexts(TrailblazerTexts, 4);
	band = flagsColour;
	while (band->value < missionCounts[9])
		++band;
	prev = band - 1;
	value = missionCounts[9];
	if (band->flags == 2)
		value = prev->value + OverlayFlashValue * (band->value - prev->value) / 8;
	v15 = (value - prev->value) << 12;
	v16 = band->value - prev->value;
	if (v16 == 0)
		_break(7u, 0);
	if (v16 == -1 && v15 == 0x80000000)
		_break(6u, 0);
	v17 = v15 / v16;
	gFontColour.r = (unsigned char)(((4096 - v17) * prev->colour.r + v17 * band->colour.r) >> 12);
	gFontColour.g = (unsigned char)(((4096 - v17) * prev->colour.g + v17 * band->colour.g) >> 12);
	gFontColour.b = (unsigned char)(((4096 - v17) * prev->colour.b + v17 * band->colour.b) >> 12);
	sprintf(buffer, "%d", missionCounts[9]);
	PrintString(buffer, ret, TrailblazerTexts[3].y);
	value = *missionCounts;
	band = flagsColour;
	while (band->value < value)
		++band;
	prev = band - 1;
	if (prev->flags == 2)
		value = prev[-1].value + OverlayFlashValue * (prev->value - prev[-1].value) / 8;
	v22 = (value - prev[-1].value) << 12;
	v23 = prev->value - prev[-1].value;
	if (v23 == 0)
		_break(7u, 0);
	if (v23 == -1 && v22 == 0x80000000)
		_break(6u, 0);
	v24 = v22 / v23;
	gFontColour.r = (unsigned char)(((4096 - v24) * prev[-1].colour.r + v24 * prev->colour.r) >> 12);
	gFontColour.g = (unsigned char)(((4096 - v24) * prev[-1].colour.g + v24 * prev->colour.g) >> 12);
	gFontColour.b = (unsigned char)(((4096 - v24) * prev[-1].colour.b + v24 * prev->colour.b) >> 12);
	len = (unsigned char)sprintf(string, "%d", *missionCounts);
	textY = (short)PrintDigit((short)(x + 25 + 26 * (2 - len)), y, string);
	SetTextColour(0x80, 0x80, 0x80);
	if (missionCounts[1] == 0x7FFFFFFF)
		sprintf(string, "/~");
	else
		sprintf(string, "/%d", missionCounts[1]);
	PrintString(string, textY, (short)(y + 13));
	return ret;
}

/* [0x6B4AC] [D] */
// NOTE: D1 counterpart of D2 DrawMission (mission HUD: timer, Best, +sec bonus).
void DrawMission(MISSION_PSX *mission)
{
	int message_var = -1;
	char *data;
	char buffer[8], string[8];
	unsigned char len;
	short x;
	int timer;
	unsigned char th;
	int objective;
	int failed_reason;
	DMSVariable *var;
	int value;

	SetTextColour(0xFF, 0xFF, 0x40);
	switch (GameType)
	{
	case GT_TRAILBLAZER:
		DrawTimer(&mission->count, 369, 24);
		break;
	case GT_CHECKPOINT:
		DrawMissionTexts(CheckpointTexts, 2);
		SetTextColour(0x80, 0x80, 0x80);
		len = (unsigned char)sprintf(buffer, "%d", mission->count);
		x = (short)PrintDigit((short)(26 * (1 - len) + 407), 24, buffer);
		SetTextColour(0x80, 0x80, 0x80);
		value = mission->total;
		if (value == 0x7FFFFFFF)
			sprintf(buffer, "/~");
		else
			sprintf(buffer, "/%d", value);
		PrintString(buffer, x, 37);
		break;
	case GT_DIRTTRACK:
		DrawMissionTexts(DirtTrackTexts, 6);
		SetTextColour(0x80, 0x80, 0x80);
		len = (unsigned char)sprintf(string, "%d", mission->lap_count);
		x = (short)PrintDigit((short)(26 * (1 - len) + 407), 24, string);
		SetTextColour(0x80, 0x80, 0x80);
		if (mission->num_laps == 0x7FFFFFFF)
			sprintf(string, "/~");
		else
			sprintf(string, "/%d", mission->num_laps);
		PrintString(string, x, 37);
		break;
	case GT_SURVIVAL:
		x = (short)PrintString("Best: ", 369, 13);
		FormatTimeString(buffer, mission->record_time, 1);
		PrintString(buffer, x, 13);
		break;
	default:
		break;
	}
	if (mission->status_text != 0)
		PrintString(mission->status_text, 16, 200);
	if (mission->bonus_timer != 0)
	{
		sprintf(buffer, "+%d sec", mission->bonus_seconds);
		PrintStringCentred(buffer, 50);
	}
	if ((mission->timer_flags & 4) != 0 && CurrentGameMode == 5)
	{
		timer = mission->timer;
		SetTextColour(0x80, 0x80, 0x80);
		th = (unsigned char)FormatTimeString(buffer, timer, 0);
		x = (short)PrintDigit(187, 24, buffer);
		sprintf(buffer, ":%02d", timer);
		PrintString(buffer, x, 37);
		SetTextColour(0xFF, 0xFF, 0x40);
	}
	objective = mission->objective;
	if (objective == 4080 || objective == 0x7FFF)
	{
		failed_reason = mission->failed_reason;
		mission->inform_count = 1;
		switch (failed_reason)
		{
		case 1: message_var = 5; break;
		case 2: message_var = 21; break;
		case 3: message_var = 22; break;
		case 5: message_var = 64; break;
		case 6: message_var = 65; break;
		}
	}
	else if ((mission->targets[0].flags & 1) != 0)
	{
		if ((mission->targets[0].flags & 2) != 0)
			message_var = 7;
		else if ((mission->targets[0].flags & 4) != 0)
			message_var = 20;
		else if ((mission->targets[0].flags & 8) != 0)
			message_var = 36;
	}
	if (mission->inform_count != 0)
	{
		if (message_var >= 0)
		{
			var = &DmsVars[message_var];
			data = (char *)var->data;
			if (data == 0)
			{
				data = var->default_str;
				if (data == 0)
					return;
			}
			if (pauseflag != 0)
				return;
			PrintStringCentred(data, 84);
			return;
		}
		data = mission->message;
		if (data != 0 && pauseflag != 1)
			PrintStringCentred(data, 84);
	}
	else
	{
		if (CurrentGameMode == 2)
			CurrentGameMode = 3;
		mission->message = 0;
	}
}
