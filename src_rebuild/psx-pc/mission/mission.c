#include "driver.h"
/* IDA folder: GAME\MISSION.C, addresses 0x55CA0-0x6B97C.
   Driver 1 PSX - the mission state, the mission target markers (overhead map arrow, world
   arrow, map blips) and the mission HUD.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. Names follow REDRIVER2 mission.c
   where D2 has the function (DrawMission, DrawWorldTarget, DrawOverheadTarget).
   InitialiseMissionDefaults (0x68384, in this IDA folder) lives in dms.c. */

#include <stdio.h>

#include "../dr_types.h"
#include "game/draw2d.h"	/* [A] psx-pc: the 2D through Glide */
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

/* DrawOverheadTarget: the arrow is TARGET_ARROW_LENGTH map units long at most */
#define TARGET_ARROW_LENGTH		46

/* the mission HUD colours */
#define HUD_TEXT_R				255
#define HUD_TEXT_G				255
#define HUD_TEXT_B				64
#define HUD_VALUE_GREY			128
#define HUD_TOTAL_Y				20		/* [A] psx-pc: the "/total" ends on the line of the count (the PC: 25, larger digits) */

/* the world arrow bobs up by this much every 16 frames */
#define TARGET_BOB_STEP			64

MISSION_PSX mission;					/* 0xC6F04 */

/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x8B348 */
SVECTOR targetArrowVerts[43] =
{
	{ -230, -768 },
	{ 230, -768 },
	{ 230, -307 },
	{ 460, -307 },
	{ 0 },
	{ -460, -307 },
	{ -230, -307 },
	{ -153, -768 },
	{ 153, -768 },
	{ 153, -216 },
	{ -153, -216 },
	{ 140, -60 },
	{ 57, -8 },
	{ -57, -8 },
	{ -140, -60 },
	{ -140, -132 },
	{ -57, -184 },
	{ 57, -184 },
	{ 140, -132 },
	{ 283, -119 },
	{ 116, -15 },
	{ -116, -15 },
	{ -283, -119 },
	{ -283, -265 },
	{ -116, -369 },
	{ 116, -369 },
	{ 283, -265 },
	{ -76, -384 },
	{ -76, -432 },
	{ -153, -432 },
	{ -153, -480 },
	{ 153, -480 },
	{ 153, -432 },
	{ 76, -432 },
	{ 76, -384 },
	{ 353, -149 },
	{ 145, -19 },
	{ -145, -19 },
	{ -353, -149 },
	{ -353, -331 },
	{ -145, -461 },
	{ 145, -461 },
	{ 353, -331 },
};
char normalTargetArrowTris[9] = { 0, 1, 2, 0, 2, 6, 5, 3, 4 };	/* 0x8B4A0 */
char loseTailTargetArrowTris[24] = { 7, 8, 9, 7, 9, 10, 11, 12, 13, 11, 13, 14, 18, 11, 14, 18, 14, 15, 17, 18, 15, 17, 15, 16 };	/* 0x8B4AC */
/* 0x8B4C4 */
char windowTargetArrowTris[30] =
{
	19, 20, 21, 19, 21, 22, 26, 19, 22, 26, 22, 23, 25, 26, 23, 25, 23, 24, 27, 28, 34, 28, 33, 34,
	29, 30, 31, 29, 31, 32,
};
/* 0x8B4F8 */
TARGET_ARROW_MODEL targetArrowModel[4] =
{
	{ (SVECTOR *)&targetArrowVerts, (char *)&normalTargetArrowTris, 3 },
	{ (SVECTOR *)&targetArrowVerts, (char *)&loseTailTargetArrowTris, 8 },
	{ (SVECTOR *)&targetArrowVerts, (char *)&windowTargetArrowTris, 10 },
	{ (SVECTOR *)&targetArrowVerts, "#$%#%&*#&*&')*')'(", 6 },
};
/* NOTE: [A] psx-pc: the positions of the three tables are those of the PC (DrawGameSpecificOverlays)
   on its 640 x 480 HUD; the Checkpoint ones are centred at x (DrawCheckpointTexts) */
MISSION_TEXT_PSX CheckpointTexts[2] = { { 550, 10, GTXT_Checkpoint }, { 550, 80, GTXT_HudBest, 3, (int *)((char *)&mission + 232) } };	/* 0x8C228 */
/* 0x8C248 */
MISSION_TEXT_PSX TrailblazerTexts[4] =
{
	{ 470, 10, GTXT_Flags },
	{ 470, 80, GTXT_HudBestRecord },
	{ 470, 130, GTXT_HudTime, 3, (int *)((char *)&mission + 232) },
	{ 470, 105, GTXT_HudFlags, 0, (int *)((char *)&mission + 244) },
};
/* 0x8C288 */
MISSION_TEXT_PSX DirtTrackTexts[6] =
{
	{ 470, 10, GTXT_Lap },
	{ 470, 80, GTXT_HudLast, 3, (int *)((char *)&mission + 220) },
	{ 470, 105, GTXT_HudBest, 3, (int *)((char *)&mission + 236) },
	{ 16, 55, GTXT_Records },
	{ 16, 80, GTXT_HudLap, 3, (int *)((char *)&mission + 240) },
	{ 16, 105, GTXT_HudRace, 3, (int *)((char *)&mission + 232) },
};
/* 0x8C2E8 */
COLOUR_BAND flagsColour[5] =
{
	{ { 80, 80, 80 } },
	{ { 130, 83, 35 }, 50 },
	{ { 110, 110, 118 }, 75 },
	{ { 150, 128, 50 }, 99 },
	{ { 150, 128, 110 }, 4096, 2 },
};
int overheadMapScale = 15;	/* 0x96D58 */
int CurrentGameMode = 5;	/* 0x96F80 */

// [0x55CA0] [D] [A]
// The overhead map arrow from the player to a target: a triangle, or a quad cut at the map
// edge when the target is off the map.
// NOTE: [A] psx-pc: the POLY_G3 / POLY_G4 is a D2_AddPoly, the DR_TPAGE a D2_AddDrawMode, at OT index 0
// (Glide, game/draw2d.c); drawn between the whole pixels (WorldToOverheadMapPositionsF, D2_AddPolyF),
// as the map. The base is as wide as the PC one, overheadMapScale map units of the PC (HUD_MAP_UNIT).
// The result (the primitive pointer, unused by the callers) is NULL.
char *DrawOverheadTarget(IVECTOR *target)
{
	// [0], [1]: the arrow base across the player, [2]: the tip, [3]: the second tip of the quad
	IVECTOR pts[4];
	OVERMAP *map;
	unsigned char colour;
	int dist, scaled;
	D2_VERT v[4];
	int i;
	float pf[4][2];		/* [A] pts on the HUD space */
	float xy[8];

	// the base half-width: a quarter of the target offset turned by 90 degrees
	pts[2].vx = target->vx - car_data[0].location.vx;
	pts[2].vz = target->vz - car_data[0].location.vz;

	pts[0].vz = (2 - pts[2].vx) >> 2;
	pts[0].vx = (pts[2].vz + 2) >> 2;

	map = &overlaidmaps[GameLevel];

	scaled = Long2DDistance(&dummy, &pts[0]) / HUD_MAP_UNIT;	/* [A] not map->scale */

	if (scaled > overheadMapScale)
	{
		pts[0].vx = pts[0].vx * overheadMapScale / scaled;
		pts[0].vz = pts[0].vz * overheadMapScale / scaled;
	}

	pts[1].vx = -pts[0].vx;
	pts[1].vz = -pts[0].vz;

	colour = gNight ? 75 : 180;

	dist = Long2DDistance(&dummy, &pts[2]);

	for (i = 0; i < 4; i++)
	{
		v[i].x = 0;
		v[i].y = 0;
		v[i].u = 0;
		v[i].v = 0;
		v[i].pad = 0;
	}

	if ((unsigned int)dist <= TARGET_ARROW_LENGTH * (unsigned int)map->scale)
	{
		WorldToOverheadMapPositionsF(pts, pf[0], 3, 1, 0);	/* [A] */

		v[0].r = v[0].g = v[0].b = 0;
		v[1].r = v[1].g = v[1].b = colour;
		v[2].r = v[2].g = v[2].b = 0;

		xy[0] = pf[0][0]; xy[1] = pf[0][1];
		xy[2] = pf[2][0]; xy[3] = pf[2][1];
		xy[4] = pf[1][0]; xy[5] = pf[1][1];

		D2_AddPolyF(0, 3, D2_GOURAUD | D2_SEMITRANS, 0, 0, v, xy);
	}
	else
	{
		// cut the arrow TARGET_ARROW_LENGTH map units from the player
		dist = (unsigned int)dist / (unsigned int)map->scale;	/* divu */

		pts[3].vx = pts[1].vx + TARGET_ARROW_LENGTH * (pts[2].vx - pts[1].vx) / dist;
		pts[3].vz = pts[1].vz + TARGET_ARROW_LENGTH * (pts[2].vz - pts[1].vz) / dist;

		pts[2].vx = pts[0].vx + TARGET_ARROW_LENGTH * (pts[2].vx - pts[0].vx) / dist;
		pts[2].vz = pts[0].vz + TARGET_ARROW_LENGTH * (pts[2].vz - pts[0].vz) / dist;

		WorldToOverheadMapPositionsF(pts, pf[0], 4, 1, 0);	/* [A] */

		v[0].r = v[0].g = v[0].b = 0;
		v[1].r = v[1].g = v[1].b = colour;
		v[2].r = v[2].g = v[2].b = 0;
		v[3].r = v[3].g = v[3].b = colour;

		xy[0] = pf[0][0]; xy[1] = pf[0][1];
		xy[2] = pf[2][0]; xy[3] = pf[2][1];
		xy[4] = pf[1][0]; xy[5] = pf[1][1];
		xy[6] = pf[3][0]; xy[7] = pf[3][1];

		D2_AddPolyF(0, 4, D2_GOURAUD | D2_SEMITRANS, 0, 0, v, xy);
	}

	// subtractive semi-transparency for the arrow (drawn before it)
	D2_AddDrawMode(0, 0x40);	/* setDrawTPage(tp, 1, 1, 0x40) */
	D2_End();

	return NULL;
#if 0 // the PSX code
	// [0], [1]: the arrow base across the player, [2]: the tip, [3]: the second tip of the quad
	IVECTOR pts[4];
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
		dist = (unsigned int)dist / (unsigned int)map->scale;	/* divu */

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
#endif
}

// [0x56A18] [D]
// The arrow model above a mission target (or above mission_target_pos when target is NULL).
void DrawWorldTarget(MISSION_TARGET_PSX *target)
{
	TARGET_ARROW_MODEL *model;
	IVECTOR pos;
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
	IVECTOR positions[MAX_MISSION_TARGETS];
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
void GetTargetPosition(MISSION_TARGET_PSX *target, IVECTOR *pos)
{
	IVECTOR *position;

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

// [A]
// NOTE: added - the "count/total" HUD value, count right aligned at x in the colour set (Trailblazer,
// Checkpoint and Dirt Track); inline in DrawTimer and twice in DrawMission. x, y are those of the PC.
static int DrawCountOfTotal(int count, int total, int x, int y)
{
	char buffer[16];

	sprintf(buffer, "%d", count);
	PrintDigit(x - DigitWidth(buffer), y, buffer);

	SetTextColour(HUD_VALUE_GREY, HUD_VALUE_GREY, HUD_VALUE_GREY);

	if (total == MISSION_NO_LIMIT)
		sprintf(buffer, "/~");
	else
		sprintf(buffer, "/%d", total);

	return PrintString(buffer, x, y + HUD_TOTAL_Y);
}

// [A]
// CheckpointTexts, centred at their x as on the PC.
static void DrawCheckpointTexts(void)
{
	MISSION_TEXT_PSX *text;
	char time[16];
	char buffer[64];
	char *string;

	text = &CheckpointTexts[0];
	string = gLanguageStrings[text->text];
	PrintString(string, text->x - StringWidth((unsigned char *)string) / 2, text->y);

	text = &CheckpointTexts[1];
	FormatTimeString(time, *text->value, 1);
	snprintf(buffer, sizeof(buffer), "%s %s", gLanguageStrings[text->text], time);
	PrintString(buffer, text->x - StringWidth((unsigned char *)buffer) / 2, text->y);
}

// [0x6AF48] [D] [A]
// The Trailblazer HUD: the flag count and the total, coloured by flagsColour. counts is
// &mission->count (counts[1] is mission->total, counts[9] mission->record_count).
// NOTE: [A] psx-pc: on the HUD space (D2_SetHud): the count ends at x, the record is in the column of
// the PC values (HUD_VALUE_COLUMN)
int DrawTimer(int *counts, short x, short y)
{
	COLOUR_BAND *band;
	char buffer[16];

	DrawMissionTexts(TrailblazerTexts, 4);

	// the record
	// NOTE: when counts[9] is in the first band, the original reads flagsColour[-1] as the band
	// below (as here)
	for (band = flagsColour; band->value < counts[9]; band++)
		;

	SetFlagsColour(band, counts[9]);

	sprintf(buffer, "%d", counts[9]);
	PrintString(buffer, TrailblazerTexts[3].x + HUD_VALUE_COLUMN, TrailblazerTexts[3].y);

	// the count
	for (band = flagsColour; band->value < counts[0]; band++)
		;

	SetFlagsColour(band, counts[0]);

	return DrawCountOfTotal(counts[0], counts[1], x, y);
}

// [0x6B4AC] [D] [A]
// NOTE: [A] the text buffers are 16 bytes, the original's 8 byte buffers overrun into the spare
// stack ("+255 sec" and the MM:SS:hh time take 9 bytes).
// NOTE: [A] psx-pc: with the rear view mirror on the screen (game/mirror.c) the timer goes to the
// bottom left (MIRROR_TIMER_X / Y), as the PC DisplayTimer moves it there from the top middle
// NOTE: [A] psx-pc: all of it at the PC's places on its 640 x 480 HUD (D2_SetHud): the texts of the
// driving games (DrawGameSpecificOverlays), the timer (DisplayTimer), the bonus (DisplayTimeBonus) and
// the messages (DrawMissionText). NOTE: guess: status_text, which the PC does not have
// NOTE: [A] psx-pc: Carnage: the damage done and the record, as the PC (without its "$", which the
// PSX font does not have)
void DrawMission(MISSION_PSX *pMission)
{
	DMSVariable *var;
	char buffer[32];
	char *message;
	int message_var;
	int timer;
	short textX;

	message_var = -1;

	SetTextColour(HUD_TEXT_R, HUD_TEXT_G, HUD_TEXT_B);
	D2_SetHud(D2_HUD_RIGHT);

	switch (GameType)
	{
		case GT_TRAILBLAZER:
			DrawTimer(&pMission->count, 570, 25);
			break;
		case GT_CHECKPOINT:
			DrawCheckpointTexts();
			SetTextColour(HUD_VALUE_GREY, HUD_VALUE_GREY, HUD_VALUE_GREY);
			DrawCountOfTotal(pMission->count, pMission->total, 550, 30);
			break;
		case GT_DIRTTRACK:
			DrawMissionTexts(DirtTrackTexts, 6);
			SetTextColour(HUD_VALUE_GREY, HUD_VALUE_GREY, HUD_VALUE_GREY);
			DrawCountOfTotal(pMission->lap_count, pMission->num_laps, 550, 30);
			break;
		case GT_SURVIVAL:
			textX = PrintString(gLanguageStrings[GTXT_HudSurvivalBest], 470, 10);
			textX = PrintString(" ", textX, 10);
			FormatTimeString(buffer, pMission->record_time, 1);
			PrintString(buffer, textX, 10);
			break;
		case GT_CARNAGE:	/* [A] */
			PrintStringRightAligned(gLanguageStrings[GTXT_HudDamage], 535, 80);
			D2_SetHud(D2_HUD_LEFT);
			PrintString(gLanguageStrings[GTXT_Records], 16, 55);
			PrintString(gLanguageStrings[GTXT_HudDamage], 16, 80);
			if (pMission->record_time != 0)
				sprintf(buffer, "%d", pMission->record_time);
			else
				strcpy(buffer, "-");
			PrintString(buffer, 120, 80);
			D2_SetHud(D2_HUD_RIGHT);
			SetTextColour(HUD_VALUE_GREY, HUD_VALUE_GREY, HUD_VALUE_GREY);
			sprintf(buffer, "%d", carnage_score);
			PrintString(buffer, 545, 80);
			SetTextColour(HUD_TEXT_R, HUD_TEXT_G, HUD_TEXT_B);
			break;
	}

	if (pMission->status_text != NULL)
	{
		D2_SetHud(D2_HUD_LEFT);
		PrintString(pMission->status_text, 16, 400);
	}

	D2_SetHud(D2_HUD_CENTRE);

	if (pMission->bonus_timer != 0)
	{
		snprintf(buffer, sizeof(buffer), "+%d %s", pMission->bonus_seconds, gLanguageStrings[GTXT_HudSec]);
		PrintStringCentred(buffer, 80);
	}

	// NOTE: from here the original reads the global mission for some fields (as here); the
	// argument is always &mission
	if ((mission.timer_flags & MISSION_TIMER_SHOW) && CurrentGameMode == 5)
	{
		SetTextColour(HUD_VALUE_GREY, HUD_VALUE_GREY, HUD_VALUE_GREY);

		timer = FormatTimeString(buffer, mission.timer, 0) & 0xFF;

		if (RearViewMirrorShown())
		{
			D2_SetHud(D2_HUD_LEFT);
			textX = PrintDigit(MIRROR_TIMER_X, MIRROR_TIMER_Y, buffer);

			sprintf(buffer, ":%02d", timer);
			PrintString(buffer, textX, MIRROR_TIMER_Y + 2);
			D2_SetHud(D2_HUD_CENTRE);
		}
		else
		{
			textX = PrintDigit(320 - DigitWidth(buffer) / 2, 2, buffer);

			sprintf(buffer, ":%02d", timer);
			PrintString(buffer, textX, 4);
		}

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
		D2_SetHud(D2_HUD_OFF);
		return;
	}

	if (message_var >= 0)
	{
		var = &DmsVars[message_var];

		message = (char *)var->data;

		if (message == NULL && var->default_val != MTXT_None)
			message = gMissionStrings[var->default_val];

		if (message != NULL && pauseflag == 0)
			PrintStringCentred(message, 240);
	}
	else if (mission.message != NULL && pauseflag != 1)
	{
		PrintStringCentred(mission.message, 240);
	}

	D2_SetHud(D2_HUD_OFF);
}
