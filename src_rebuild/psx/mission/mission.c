#include "driver.h"
/* IDA folder: GAME\MISSION.C, addresses 0x55CA0-0x6B97C.
   Driver 1 PSX - the mission state, the mission target markers (overhead map arrow, world
   arrow, map blips) and the mission HUD.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. Names follow REDRIVER2 mission.c
   where D2 has the function (DrawMission, DrawWorldTarget, DrawOverheadTarget).
   InitialiseMissionDefaults (0x68384, in this IDA folder) lives in dms.c. */

#include <stdio.h>

#include "../dr_types.h"

/* DrawOverheadTarget: the arrow is TARGET_ARROW_LENGTH map units long at most */
#define TARGET_ARROW_LENGTH		46

/* the mission HUD colours */
#define HUD_TEXT_R				255
#define HUD_TEXT_G				255
#define HUD_TEXT_B				64
#define HUD_VALUE_GREY			128

/* the world arrow bobs up by this much every 16 frames */
#define TARGET_BOB_STEP			64

MISSION_PSX mission;					/* 0xC6F04 */

// [0x55CA0] [D]
// The overhead map arrow from the player to a target: a triangle, or a quad cut at the map
// edge when the target is off the map.
char *DrawOverheadTarget(VECTOR *target)
{
	// [0], [1]: the arrow base across the player, [2]: the tip, [3]: the second tip of the quad
	VECTOR pts[4];
	OVERMAP *map;
	OTTYPE *ot;
	DR_TPAGE *tp;
	unsigned char colour;
	int dist, scaled;

	// the base half-width: a quarter of the target offset turned by 90 degrees
	pts[2].vx = target->vx - car_data[0].location.vx;
	pts[2].vz = target->vz - car_data[0].location.vz;

	pts[0].vz = (2 - pts[2].vx) >> 2;
	pts[0].vx = (pts[2].vz + 2) >> 2;

	map = &overlaidmaps[GameLevel];

	scaled = Long2DDistance(&dummy, &pts[0]) / map->scale;

	if (scaled > overheadMapScale)
	{
		pts[0].vx = pts[0].vx * overheadMapScale / scaled;
		pts[0].vz = pts[0].vz * overheadMapScale / scaled;
	}

	pts[1].vx = -pts[0].vx;
	pts[1].vz = -pts[0].vz;

	ot = current->ot;

	colour = gNight ? 75 : 180;

	dist = Long2DDistance(&dummy, &pts[2]);

	if ((unsigned int)dist <= TARGET_ARROW_LENGTH * (unsigned int)map->scale)
	{
		POLY_G3 *poly;

		WorldToOverheadMapPositions(pts, pts, 3, 1, 0);

		poly = (POLY_G3 *)current->primptr;
		setPolyG3(poly);

		poly->x0 = pts[0].vx;
		poly->y0 = pts[0].vz;
		poly->x1 = pts[2].vx;
		poly->y1 = pts[2].vz;
		poly->x2 = pts[1].vx;
		poly->y2 = pts[1].vz;

		poly->r0 = poly->g0 = poly->b0 = 0;
		poly->r1 = poly->g1 = poly->b1 = colour;
		poly->r2 = poly->g2 = poly->b2 = 0;

		setSemiTrans(poly, 1);
		addPrim(ot, poly);

		current->primptr += sizeof(POLY_G3);
	}
	else
	{
		POLY_G4 *poly;

		// cut the arrow TARGET_ARROW_LENGTH map units from the player
		dist /= (int)map->scale;

		pts[3].vx = pts[1].vx + TARGET_ARROW_LENGTH * (pts[2].vx - pts[1].vx) / dist;
		pts[3].vz = pts[1].vz + TARGET_ARROW_LENGTH * (pts[2].vz - pts[1].vz) / dist;

		pts[2].vx = pts[0].vx + TARGET_ARROW_LENGTH * (pts[2].vx - pts[0].vx) / dist;
		pts[2].vz = pts[0].vz + TARGET_ARROW_LENGTH * (pts[2].vz - pts[0].vz) / dist;

		WorldToOverheadMapPositions(pts, pts, 4, 1, 0);

		poly = (POLY_G4 *)current->primptr;
		setPolyG4(poly);

		poly->x0 = pts[0].vx;
		poly->y0 = pts[0].vz;
		poly->x1 = pts[2].vx;
		poly->y1 = pts[2].vz;
		poly->x2 = pts[1].vx;
		poly->y2 = pts[1].vz;
		poly->x3 = pts[3].vx;
		poly->y3 = pts[3].vz;

		poly->r0 = poly->g0 = poly->b0 = 0;
		poly->r1 = poly->g1 = poly->b1 = colour;
		poly->r2 = poly->g2 = poly->b2 = 0;
		poly->r3 = poly->g3 = poly->b3 = colour;

		setSemiTrans(poly, 1);
		addPrim(ot, poly);

		current->primptr += sizeof(POLY_G4);
	}

	// subtractive semi-transparency for the arrow (drawn before it)
	tp = (DR_TPAGE *)current->primptr;
	setDrawTPage(tp, 1, 1, 0x40);
	addPrim(ot, tp);

	current->primptr += sizeof(DR_TPAGE);

	return current->primptr;
}

// [0x56A18] [D]
// The arrow model above a mission target (or above mission_target_pos when target is NULL).
void DrawWorldTarget(MISSION_TARGET_PSX *target)
{
	TARGET_ARROW_MODEL *model;
	VECTOR pos;
	int flags;

	model = &targetArrowModel[0];

	if (target == NULL)
	{
		flags = 0;
		pos.vx = mission_target_pos.vx;
		pos.vy = mission_target_pos.vy;
		pos.vz = mission_target_pos.vz;
	}
	else
	{
		flags = target->flags;

		if ((flags & TARGET_FLAG_HIDDEN) || target->position == NULL)
			return;

		GetTargetPosition(target, &pos);

		pos.vx += target->offset[0];
		pos.vy += target->offset[1];
		pos.vz += target->offset[2];

		if (flags & TARGET_FLAG_LOSE_TAIL)
			model = &targetArrowModel[1];
		else if (flags & TARGET_FLAG_WINDOW)
			model = &targetArrowModel[2];
		else if (flags & TARGET_FLAG_MAX_SPEED)
			model = &targetArrowModel[3];
	}

	pos.vy -= (CameraCnt % 16) * TARGET_BOB_STEP;

	DrawTargetArrowModel(model, &pos, flags & TARGET_FLAG_NO_STOP_ZONE);
}

// [0x57458] [D]
// The map blips of the active mission targets.
void DrawOverheadTargets(MISSION_PSX *mission)
{
	VECTOR positions[MAX_MISSION_TARGETS];
	MISSION_TARGET_PSX *target;
	int count;

	count = 0;

	for (target = mission->targets; target < &mission->targets[MAX_MISSION_TARGETS]; target++)
	{
		if ((target->flags & (TARGET_FLAG_ACTIVE | TARGET_FLAG_DONE)) == TARGET_FLAG_ACTIVE)
			positions[count++] = *target->position;
	}

	if (count != 0)
		DrawTargetBlip(positions, count, map_blip_grey, 4, 1, 0x20);
}

// [0x67E58] [D]
// The target position; the height is negated with TARGET_FLAG_NEGATE_Y, or taken from the
// ground when it is TARGET_Y_GROUND.
void GetTargetPosition(MISSION_TARGET_PSX *target, VECTOR *pos)
{
	VECTOR *position;

	position = target->position;

	pos->vx = position->vx;
	pos->vz = position->vz;

	if (target->flags & TARGET_FLAG_NEGATE_Y)
		pos->vy = -position->vy;
	else if (position->vy == TARGET_Y_GROUND)
		pos->vy = -MapHeight(pos);
	else
		pos->vy = position->vy;
}

// [A]
// NOTE: added - the font colour for value in the flagsColour bands (blending into the band above, flashing
// with OverlayFlashValue); inline twice in DrawTimer.
static void SetFlagsColour(COLOUR_BAND *band, int value)
{
	COLOUR_BAND *prev;
	int t;

	prev = band - 1;

	if (band->flags == 2)
		value = prev->value + OverlayFlashValue * (band->value - prev->value) / 8;

	t = ((value - prev->value) << 12) / (band->value - prev->value);

	gFontColour.r = ((4096 - t) * prev->colour.r + t * band->colour.r) >> 12;
	gFontColour.g = ((4096 - t) * prev->colour.g + t * band->colour.g) >> 12;
	gFontColour.b = ((4096 - t) * prev->colour.b + t * band->colour.b) >> 12;
}

// [0x6AF48] [D]
// The Trailblazer HUD: the flag count and the total, coloured by flagsColour. counts is
// &mission->count (counts[1] is mission->total, counts[9] mission->record_count).
int DrawTimer(int *counts, short x, short y)
{
	COLOUR_BAND *band;
	char buffer[8], string[8];
	short textX;
	int len;

	textX = DrawMissionTexts(TrailblazerTexts, 4);

	// the record
	// NOTE: when counts[9] is in the first band, the original reads flagsColour[-1] as the band
	// below (as here)
	for (band = flagsColour; band->value < counts[9]; band++)
		;

	SetFlagsColour(band, counts[9]);

	sprintf(buffer, "%d", counts[9]);
	PrintString(buffer, textX, TrailblazerTexts[3].y);

	// the count
	for (band = flagsColour; band->value < counts[0]; band++)
		;

	SetFlagsColour(band, counts[0]);

	len = sprintf(string, "%d", counts[0]) & 0xFF;
	textX = PrintDigit(x + 25 + 26 * (2 - len), y, string);

	SetTextColour(HUD_VALUE_GREY, HUD_VALUE_GREY, HUD_VALUE_GREY);

	if (counts[1] == MISSION_NO_LIMIT)
		sprintf(string, "/~");
	else
		sprintf(string, "/%d", counts[1]);

	return PrintString(string, textX, y + 13);
}

// [A]
// NOTE: added - the "count/total" HUD value right aligned at 407 (Checkpoint and Dirt Track); inline twice
// in DrawMission.
static void DrawCountOfTotal(char *buffer, int count, int total)
{
	short textX;
	int len;

	SetTextColour(HUD_VALUE_GREY, HUD_VALUE_GREY, HUD_VALUE_GREY);

	len = sprintf(buffer, "%d", count) & 0xFF;
	textX = PrintDigit(26 * (1 - len) + 407, 24, buffer);

	SetTextColour(HUD_VALUE_GREY, HUD_VALUE_GREY, HUD_VALUE_GREY);

	if (total == MISSION_NO_LIMIT)
		sprintf(buffer, "/~");
	else
		sprintf(buffer, "/%d", total);

	PrintString(buffer, textX, 37);
}

// [0x6B4AC] [D] [A]
// NOTE: [A] the text buffers are 16 bytes, the original's 8 byte buffers overrun into the spare
// stack ("+255 sec" and the MM:SS:hh time take 9 bytes).
void DrawMission(MISSION_PSX *pMission)
{
	DMSVariable *var;
	char buffer[16], string[16];
	char *message;
	int message_var;
	int timer;
	short textX;

	message_var = -1;

	SetTextColour(HUD_TEXT_R, HUD_TEXT_G, HUD_TEXT_B);

	switch (GameType)
	{
		case GT_TRAILBLAZER:
			DrawTimer(&pMission->count, 369, 24);
			break;
		case GT_CHECKPOINT:
			DrawMissionTexts(CheckpointTexts, 2);
			DrawCountOfTotal(buffer, pMission->count, pMission->total);
			break;
		case GT_DIRTTRACK:
			DrawMissionTexts(DirtTrackTexts, 6);
			DrawCountOfTotal(string, pMission->lap_count, pMission->num_laps);
			break;
		case GT_SURVIVAL:
			textX = PrintString("Best: ", 369, 13);
			FormatTimeString(buffer, pMission->record_time, 1);
			PrintString(buffer, textX, 13);
			break;
	}

	if (pMission->status_text != NULL)
		PrintString(pMission->status_text, 16, 200);

	if (pMission->bonus_timer != 0)
	{
		sprintf(buffer, "+%d sec", pMission->bonus_seconds);
		PrintStringCentred(buffer, 50);
	}

	// NOTE: from here the original reads the global mission for some fields (as here); the
	// argument is always &mission
	if ((mission.timer_flags & MISSION_TIMER_SHOW) && CurrentGameMode == 5)
	{
		SetTextColour(HUD_VALUE_GREY, HUD_VALUE_GREY, HUD_VALUE_GREY);

		timer = FormatTimeString(buffer, mission.timer, 0) & 0xFF;
		textX = PrintDigit(187, 24, buffer);

		sprintf(buffer, ":%02d", timer);
		PrintString(buffer, textX, 37);

		SetTextColour(HUD_TEXT_R, HUD_TEXT_G, HUD_TEXT_B);
	}

	if (pMission->objective == MISSION_OBJ_FAILED || pMission->objective == MISSION_OBJ_COMPLETE)
	{
		pMission->inform_count = 1;

		switch (pMission->failed_reason)
		{
			case MISSION_FAIL_TIME_UP:
				message_var = DMSV_TIME_UP_MESSAGE;
				break;
			case MISSION_FAIL_WRECKED:
				message_var = DMSV_WRECKED_MESSAGE;
				break;
			case MISSION_FAIL_LOST_TARGET:
				message_var = DMSV_LOST_TARGET_MESSAGE;
				break;
			case MISSION_CHASE_HIT_DELAYED:
				message_var = DMSV_CHASE_HIT_DELAYED_MESSAGE;
				break;
			case MISSION_CHASE_HIT:
				message_var = DMSV_CHASE_HIT_MESSAGE;
				break;
		}
	}
	else if (mission.targets[0].flags & TARGET_FLAG_ACTIVE)
	{
		if (mission.targets[0].flags & TARGET_FLAG_WINDOW)
			message_var = DMSV_WINDOW_MESSAGE;
		else if (mission.targets[0].flags & TARGET_FLAG_LOSE_TAIL)
			message_var = DMSV_LOSE_TAIL_MESSAGE;
		else if (mission.targets[0].flags & TARGET_FLAG_MAX_SPEED)
			message_var = DMSV_SLOW_DOWN_MESSAGE;
	}

	if (mission.inform_count == 0)
	{
		if (CurrentGameMode == 2)
			CurrentGameMode = 3;

		mission.message = NULL;
		return;
	}

	if (message_var >= 0)
	{
		var = &DmsVars[message_var];

		message = (char *)var->data;

		if (message == NULL)
			message = var->default_str;

		if (message != NULL && pauseflag == 0)
			PrintStringCentred(message, 84);
	}
	else if (mission.message != NULL && pauseflag != 1)
	{
		PrintStringCentred(mission.message, 84);
	}
}
