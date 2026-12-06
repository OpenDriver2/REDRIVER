#include "driver.h"
/* IDA folder: GAME\OVERLAY.C, addresses 0x53C88-0x6ADFC.
   Driver 1 PSX - in-game overlays, compass, percentage bars and fullscreen map.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "game/draw2d.h"	/* [A] psx-pc: the 2D through Glide */

/* Data in address order. */
/* 0x8B180 */
COLOUR_BAND felonyColour[3] =
{
	{ { 0, 0, 255, 0 }, 0, 0 },
	{ { 255, 0, 0, 0 }, 659, 0 },
	{ { 0, 0, 255, 0 }, 4096, 2 },
};
/* 0x8B1A4: the damage bar, green at 0, red at 3686, flashing to black at 4096 (GameInit) */
COLOUR_BAND playerDamageColour[3] =
{
	{ { 0, 255, 0, 0 }, 0, 0 },
	{ { 255, 0, 0, 0 }, 3686, 0 },
	{ { 0, 0, 0, 0 }, 4096, 2 },
};
/* 0x8B1C8 */
COLOUR_BAND damageColour[2] =
{
	{ { 0, 255, 0, 0 }, 0, 0 },
	{ { 255, 0, 0, 0 }, 4096, 0 },
};
/* 0x8B1E0 */
COLOUR_BAND freakColour[4] =
{
	{ { 128, 128, 255, 0 }, 0, 0 },
	{ { 0, 255, 0, 0 }, 3072, 0 },
	{ { 255, 255, 0, 0 }, 4095, 2 },
	{ { 86, 53, 13, 0 }, 4096, 0 },
};
static int drawNBaseU = -2;				/* 0x8B210 */
static int drawNBaseV = 3;				/* 0x8B214 */
static int drawNOffsets[6] = { -2, -3, 2, 3, 2, -3 }; /* 0x8B218: the three other points of the N */
/* 0x8B230: per-city compass direction (x, z), 7 levels. */
static int compassOffsets[14] =
{
	-20, 0,
	-3, -20,
	20, 0,
	6, 19,
	20, 0,
	9, 18,
	9, 18,
};
unsigned char OverlayFlashValue;		/* 0x975E0 */
/* NOTE: never read; placed here as neighbours of OverlayFlashValue (guess, they may belong to
   mission/dms.c, which owns 0x975DC and 0x975EC). */
static int overlay_unused_975E4;		/* 0x975E4 */
static int overlay_unused_975E8;		/* 0x975E8 */
unsigned short MapClut;					/* 0x975FC */
PERCENTAGE_BAR FreakBar;				/* 0xBE774 */
PERCENTAGE_BAR FelonyBar;				/* 0xBE998 */
PERCENTAGE_BAR DamageBar;				/* 0xBE9C4 */

// [A]
// A D2_VERT at x, y with a colour (the untextured primitives of the overlays).
static void OverlayVert(D2_VERT *v, int x, int y, int r, int g, int b)
{
	v->x = (short)x;
	v->y = (short)y;
	v->u = 0;
	v->v = 0;
	v->r = (unsigned char)r;
	v->g = (unsigned char)g;
	v->b = (unsigned char)b;
	v->pad = 0;
}

// [A]
// DrawN at the position pf (x, z between the whole pixels) when not NULL.
static int DrawNAt(IVECTOR *position, const float *pf, int drawImmediate)
{
	int *offsets;
	int x;
	int z;
	int i;
	int grey;
	D2_VERT v[2];
	float xy[4];

	offsets = drawNOffsets;
	x = drawNBaseU + position->vx;
	z = drawNBaseV + position->vz;
	if ( pf )
	{
		xy[0] = drawNBaseU + pf[0] + 0.5f;
		xy[1] = drawNBaseV + pf[1] + 0.5f;
	}
	for ( i = 0; i < 3; ++i )
	{
		grey = gNight == 0 ? 96 : 75;
		OverlayVert(&v[0], x, z, grey, grey, grey);
		x = offsets[0] + position->vx;
		z = offsets[1] + position->vz;
		OverlayVert(&v[1], x, z, grey, grey, grey);
		if ( pf )
		{
			xy[2] = offsets[0] + pf[0] + 0.5f;
			xy[3] = offsets[1] + pf[1] + 0.5f;
			D2_AddLineF(drawImmediate != 0 ? D2_DRAWPRIM : 0, D2_SEMITRANS, &v[0], &v[1], xy);
			xy[0] = xy[2];
			xy[1] = xy[3];
		}
		else
		{
			D2_AddLine(drawImmediate != 0 ? D2_DRAWPRIM : 0, D2_SEMITRANS, &v[0], &v[1]);
		}
		offsets += 2;
	}
	D2_End();
	return i < 3;
}

// [0x53C88] [D] [A]
// NOTE: [A] psx-pc: each LINE_F2 is a D2_AddLine (Glide, game/draw2d.c) at OT index 0, or
// D2_DRAWPRIM with drawImmediate (DrawPrim).
int DrawN(IVECTOR *position, int drawImmediate)
{
	int *offsets;
	int x;
	int z;
	int i;
	int grey;
	D2_VERT v[2];

	/* the "N" is three lines through drawNBase and the three drawNOffsets points */
	offsets = drawNOffsets;
	x = drawNBaseU + position->vx;
	z = drawNBaseV + position->vz;
	for ( i = 0; i < 3; ++i )
	{
		grey = gNight == 0 ? 96 : 75;
		OverlayVert(&v[0], x, z, grey, grey, grey);
		x = offsets[0] + position->vx;
		z = offsets[1] + position->vz;
		OverlayVert(&v[1], x, z, grey, grey, grey);
		D2_AddLine(drawImmediate != 0 ? D2_DRAWPRIM : 0, D2_SEMITRANS, &v[0], &v[1]);	/* DrawPrim / addPrim */
		offsets += 2;
	}
	D2_End();
	return i < 3;
#if 0 // the PSX code
	int *offsets;
	int x;
	int z;
	int i;
	LINE_F2 *prim;

	/* the "N" is three lines through drawNBase and the three drawNOffsets points */
	offsets = drawNOffsets;
	x = drawNBaseU + position->vx;
	z = drawNBaseV + position->vz;
	for ( i = 0; i < 3; ++i )
	{
		prim = (LINE_F2 *)current->primptr;
		setLineF2(prim);
		prim->x0 = x;
		prim->y0 = z;
		x = offsets[0] + position->vx;
		z = offsets[1] + position->vz;
		prim->x1 = x;
		prim->y1 = z;
		if ( gNight == 0 )
		{
			prim->r0 = prim->g0 = prim->b0 = 96;
		}
		else
		{
			prim->r0 = prim->g0 = prim->b0 = 75;
		}
		setSemiTrans(prim, 1);
		if ( drawImmediate != 0 )
			DrawPrim(prim);
		else
			addPrim(current->ot, prim);
		current->primptr += sizeof(LINE_F2);
		offsets += 2;
	}
	return i < 3;
#endif
}

// [0x53E54] [D] [A]
// NOTE: [A] psx-pc: the LINE_G2s are D2_AddLine, the DR_TPAGE a D2_AddDrawMode, at OT index 0
// (Glide, game/draw2d.c). Drawn between the whole pixels (WorldToOverheadMapPositionsF, D2_AddLineF,
// DrawNAt), as the map (overmap.c DrawOverheadMap).
void DrawCompass(void)
{
	int *offset;
	int scale;
	/* one array on the stack: [0] the N, [1] the centre, [2] the north tip,
	   [3] and [4] the two other arms (relative to the centre) */
	IVECTOR v[5];
	int i;
	D2_VERT line[2];
	float vf[5][2];		/* [A] v between the whole pixels */
	float xy[4];

	offset = &compassOffsets[2 * GameLevel];
	scale = overlaidmaps[GameLevel].scale;
	v[1].vx = offset[0] * scale;
	v[1].vz = offset[1] * scale;
	v[0].vx = (20 * v[1].vx + 8) >> 4;
	v[0].vz = (20 * v[1].vz + 8) >> 4;
	v[2].vx = (v[1].vx + 2) >> 2;
	v[2].vz = (v[1].vz + 2) >> 2;
	v[3].vx = (171 * (v[1].vz - v[1].vx)) >> 10;
	v[3].vz = (171 * (-v[1].vz - v[1].vx)) >> 10;
	v[4].vx = v[3].vz;
	v[4].vz = -v[3].vx;
	WorldToOverheadMapPositionsF(&v[0], vf[0], 3, 1, 0);	/* [A] */
	WorldToOverheadMapPositionsF(&v[3], vf[3], 2, 1, 1);
	WorldToOverheadMapPositions(&v[0], &v[0], 3, 1, 0);
	WorldToOverheadMapPositions(&v[3], &v[3], 2, 1, 1);
	v[3].vx += v[1].vx;
	v[4].vx += v[1].vx;
	v[3].vz += v[1].vz;
	v[4].vz += v[1].vz;
	for ( i = 3; i < 5; ++i )
	{
		vf[i][0] += vf[1][0];
		vf[i][1] += vf[1][1];
	}
	for ( i = 0; i < 3; ++i )
	{
		OverlayVert(&line[0], v[1].vx, v[1].vz, 96, 96, 96);
		OverlayVert(&line[1], v[2 + i].vx, v[2 + i].vz, 0, 0, 0);
		xy[0] = vf[1][0] + 0.5f;
		xy[1] = vf[1][1] + 0.5f;
		xy[2] = vf[2 + i][0] + 0.5f;
		xy[3] = vf[2 + i][1] + 0.5f;
		D2_AddLineF(0, D2_SEMITRANS | D2_GOURAUD, &line[0], &line[1], xy);
	}
	DrawNAt(&v[0], vf[0], 0);
	D2_AddDrawMode(0, 0x20);	/* setDrawTPage(tpage, 1, 1, 0x20) */
	D2_End();
#if 0 // the PSX code
	int *offset;
	int scale;
	/* one array on the stack: [0] the N, [1] the centre, [2] the north tip,
	   [3] and [4] the two other arms (relative to the centre) */
	IVECTOR v[5];
	int i;
	LINE_G2 *prim;
	DR_TPAGE *tpage;
	OTTYPE *ot;

	offset = &compassOffsets[2 * GameLevel];
	scale = overlaidmaps[GameLevel].scale;
	v[1].vx = offset[0] * scale;
	v[1].vz = offset[1] * scale;
	v[0].vx = (20 * v[1].vx + 8) >> 4;
	v[0].vz = (20 * v[1].vz + 8) >> 4;
	v[2].vx = (v[1].vx + 2) >> 2;
	v[2].vz = (v[1].vz + 2) >> 2;
	v[3].vx = (171 * (v[1].vz - v[1].vx)) >> 10;
	v[3].vz = (171 * (-v[1].vz - v[1].vx)) >> 10;
	v[4].vx = v[3].vz;
	v[4].vz = -v[3].vx;
	WorldToOverheadMapPositions(&v[0], &v[0], 3, 1, 0);
	WorldToOverheadMapPositions(&v[3], &v[3], 2, 1, 1);
	v[3].vx += v[1].vx;
	v[4].vx += v[1].vx;
	v[3].vz += v[1].vz;
	v[4].vz += v[1].vz;
	ot = current->ot;
	for ( i = 0; i < 3; ++i )
	{
		prim = (LINE_G2 *)current->primptr;
		setLineG2(prim);
		prim->x0 = v[1].vx;
		prim->y0 = v[1].vz;
		prim->x1 = v[2 + i].vx;
		prim->r0 = prim->g0 = prim->b0 = 96;
		prim->r1 = prim->g1 = prim->b1 = 0;
		setSemiTrans(prim, 1);
		prim->y1 = v[2 + i].vz;
		addPrim(ot, prim);
		current->primptr += sizeof(LINE_G2);
	}
	DrawN(&v[0], 0);
	tpage = (DR_TPAGE *)current->primptr;
	setDrawTPage(tpage, 1, 1, 0x20);
	addPrim(ot, tpage);
	current->primptr += sizeof(DR_TPAGE);
#endif
}

// [0x542CC] [D] [A]
// NOTE: [A] psx-pc: the bars at the PC's places (HUD_BAR_LEFT_X / HUD_BAR_RIGHT_X, overlay.h) in
// place of x 16 / 332
void InitOverlays(void)
{
	if ( gInMotel != 1 && GameLevel != 2 )
	{
		InitPercentageBar(&FreakBar, 0, freakColour, "Freak");
		FreakBar.xpos = HUD_BAR_RIGHT_X;
		FreakBar.ypos = 24;
		FreakBar.flags = 1;
		mission_target_set = 0;
		InitOverheadMap();
		InitPercentageBar(&FelonyBar, 4096, felonyColour, "Felony");
		FelonyBar.xpos = HUD_BAR_LEFT_X;
		FelonyBar.ypos = 46;
		FelonyBar.active = 1;
		InitPercentageBar(&DamageBar, gChaseModeHitsRequired, damageColour, "Damage");
		DamageBar.xpos = HUD_BAR_RIGHT_X;
		DamageBar.ypos = 24;
		DamageBar.flags = 1;
	}
}

// [0x543D8] [D]
void DisplayOverlays(void)
{
	MISSION_TARGET_PSX *targets;
	int blink;
	IVECTOR pos;

	if ( mission.show_all_targets != 0 )
	{
		targets = mission.targets;
		while ( targets < (MISSION_TARGET_PSX *)mission.target_positions )
		{
			if ( (targets->flags & 1) != 0 )
			{
				if ( mission.target_mode != 2 )
					DrawWorldTarget(targets);
				else
				{
					GetTargetPosition(targets, &pos);
					Draw3DTarget(&pos);
				}
			}
			++targets;
		}
	}
	if ( NoPlayerControl != 0 )
	{
		if ( gPlayerImmune != 0 )
			FelonyRating = 0;
	}
	else
	{
		blink = CameraCnt % 16;
		if ( (unsigned char)blink >= 8 )	/* andi 0xFF, sltiu */
			blink = 16 - blink;
		OverlayFlashValue = blink;
		if ( gShowMap != 0 )
		{
			FastForward = 1;
			DrawFullscreenMap();
		}
		else
		{
			FastForward = 0;
			if ( (unsigned int)(GameLevel - 6) >= 2 )	/* not the 6/7 levels (sltiu) */
				DrawOverheadMap();
			if ( CopsCanSeePlayer != 0 && FelonyRating >= 659 )
				DrawCopIndicators();
			DrawPercentageBar(&FreakBar);
			if ( gPlayerImmune != 0 )
				FelonyRating = 0;
			else
			{
				FelonyBar.position = FelonyRating;
				DrawPercentageBar(&FelonyBar);
			}
			if ( mission_target_set != 0 && mission.show_all_targets == 0 )
				DrawWorldTarget(mission_target);
		}
	}
}

// [0x54618] [D] [A]
// NOTE: [A] psx-pc: the TILE is a D2_AddTile, the off-screen POLY_FT3 a D2_AddDrawMode, at OT index 0
// (Glide, game/draw2d.c).
void FlashOverheadMap(int r, int g, int b)
{
	D2_AddTile(0, D2_SEMITRANS, 400, 160, 96, 60, D2_RGB(r, g, b));

	/* an off-screen POLY_FT3 that only resets the texture page (0x20) */
	D2_AddDrawMode(0, 0x20);
	D2_End();
#if 0 // the PSX code
	TILE *tile;
	POLY_FT3 *null;
	DB *db;

	tile = (TILE *)current->primptr;
	setTile(tile);
	tile->x0 = 400;
	tile->y0 = 160;
	tile->w = 96;
	tile->r0 = r;
	tile->g0 = g;
	tile->b0 = b;
	setSemiTrans(tile, 1);
	tile->h = 60;
	db = current;
	addPrim(db->ot, tile);
	db->primptr += sizeof(TILE);

	/* an off-screen POLY_FT3 that only resets the texture page (0x20) */
	null = (POLY_FT3 *)db->primptr;
	setPolyFT3(null);
	null->x0 = -1; null->y0 = -1;
	null->x1 = -1; null->y1 = -1;
	null->x2 = -1; null->y2 = -1;
	null->tpage = 0x20;
	db = current;
	addPrim(db->ot, null);
	db->primptr += sizeof(POLY_FT3);
#endif
}

// [0x55530] [D] [A]
// NOTE: [A] psx-pc: the TILE_1 is drawn as an opaque flat square of a pixel at OT index 0 (Glide,
// game/draw2d.c) between the whole pixels (WorldToOverheadMapPositionsF, D2_AddPolyF), as the map.
void DrawMapDot(IVECTOR *pos, unsigned int colour)
{
	IVECTOR mapPos;
	D2_VERT v[4];
	float pf[2];
	float xy[8];
	int i;

	WorldToOverheadMapPositions(pos, &mapPos, 1, 0, 0);
	WorldToOverheadMapPositionsF(pos, pf, 1, 0, 0);	/* [A] */
	/* the colour word, then the code 0x68 (TILE_1, opaque) over its top byte */
	for ( i = 0; i < 4; i++ )
	{
		OverlayVert(&v[i], mapPos.vx + (i & 1), mapPos.vz + ((i & 2) >> 1), colour & 0xFF, (colour >> 8) & 0xFF, (colour >> 16) & 0xFF);
		xy[i * 2] = pf[0] + (i & 1);
		xy[i * 2 + 1] = pf[1] + ((i & 2) >> 1);
	}
	D2_AddPolyF(0, 4, 0, 0, 0, v, xy);
	D2_End();
#if 0 // the PSX code
	TILE_1 *prim;
	IVECTOR mapPos;
	DB *db;

	WorldToOverheadMapPositions(pos, &mapPos, 1, 0, 0);
	prim = (TILE_1 *)current->primptr;
	setlen(prim, 2);
	*(unsigned int *)&prim->r0 = colour;	/* the colour word, then the code */
	setcode(prim, 0x68);
	prim->x0 = mapPos.vx;
	prim->y0 = mapPos.vz;
	db = current;
	addPrim(db->ot, prim);
	db->primptr += sizeof(TILE_1);
#endif
}

// [0x555F4] [D] [A]
// NOTE: [A] psx-pc: the POLY_F3s are D2_AddPoly, the DR_TPAGEs D2_AddDrawMode, at OT index 1 (Glide,
// game/draw2d.c). The result (the primitive pointer, unused by the caller) is NULL.
char *CopIndicator(short xpos, int strength)
{
	int small;
	D2_VERT v[3];

	/* two semi-transparent triangles, each added before its draw-mode packet; addPrim
	   prepends, so each packet is drawn first: the first triangle in semi-transparency
	   mode 1 (additive), the second in mode 2 (subtractive) */
	if ( strength >= 256 )
		strength = 255;
	small = (strength * (strength + 256)) >> 9;

	OverlayVert(&v[0], xpos - 20, 240, strength, strength / 4, strength / 4);
	OverlayVert(&v[1], xpos, 210, 0, 0, 0);
	OverlayVert(&v[2], xpos + 20, 240, 0, 0, 0);
	D2_AddPoly(1, 3, D2_SEMITRANS, 0, 0, v);
	D2_AddDrawMode(1, 0x20);	/* setDrawTPage(tpage, 1, 1, 0x20) */

	OverlayVert(&v[0], xpos - 20, 240, small, small, small);
	D2_AddPoly(1, 3, D2_SEMITRANS, 0, 0, v);
	D2_AddDrawMode(1, 0x40);	/* setDrawTPage(tpage, 1, 1, 0x40) */
	D2_End();
	return NULL;
#if 0 // the PSX code
	OTTYPE *ot;
	POLY_F3 *poly;
	DR_TPAGE *tpage;
	int small;

	/* two semi-transparent triangles, each added before its draw-mode packet; addPrim
	   prepends, so each packet is drawn first: the first triangle in semi-transparency
	   mode 1 (additive), the second in mode 2 (subtractive) */
	ot = current->ot;
	if ( strength >= 256 )
		strength = 255;
	small = (strength * (strength + 256)) >> 9;

	poly = (POLY_F3 *)current->primptr;
	setPolyF3(poly);
	poly->r0 = strength;
	poly->g0 = strength / 4;
	poly->b0 = strength / 4;
	poly->x0 = xpos - 20; poly->y0 = 240;
	poly->x1 = xpos;      poly->y1 = 210;
	poly->x2 = xpos + 20; poly->y2 = 240;
	setSemiTrans(poly, 1);
	addPrim(ot + 1, poly);
	current->primptr += sizeof(POLY_F3);

	tpage = (DR_TPAGE *)current->primptr;
	setDrawTPage(tpage, 1, 1, 0x20);
	addPrim(ot + 1, tpage);
	current->primptr += sizeof(DR_TPAGE);

	poly = (POLY_F3 *)current->primptr;
	setPolyF3(poly);
	poly->r0 = poly->g0 = poly->b0 = small;
	poly->x0 = xpos - 20; poly->y0 = 240;
	poly->x1 = xpos;      poly->y1 = 210;
	poly->x2 = xpos + 20; poly->y2 = 240;
	setSemiTrans(poly, 1);
	addPrim(ot + 1, poly);
	current->primptr += sizeof(POLY_F3);

	tpage = (DR_TPAGE *)current->primptr;
	setDrawTPage(tpage, 1, 1, 0x40);
	addPrim(ot + 1, tpage);
	current->primptr += sizeof(DR_TPAGE);
	return current->primptr;
#endif
}

// [0x56B5C] [D] [A]
// NOTE: [A] psx-pc: the PC bar width (HUD_BAR_WIDTH, overlay.h) in place of 164
void InitPercentageBar(PERCENTAGE_BAR *bar, short size, COLOUR_BAND *pColourBand, char *tag)
{
	ClearMem(bar, sizeof(PERCENTAGE_BAR));
	bar->xpos = 150;
	bar->ypos = 10;
	bar->width = HUD_BAR_WIDTH;
	bar->height = 10;
	bar->position = 0;
	bar->max = size;
	bar->pColourBand = pColourBand;
	bar->flags = 0;
	bar->tag = tag;
}

// [0x56BDC] [D] [A]
// NOTE: [A] psx-pc: the POLY_G4s are D2_AddPoly, the LINE_F4 / LINE_F2 D2_AddLine, the DR_TPAGE a
// D2_AddDrawMode, all at OT index 1 (Glide, game/draw2d.c).
void DrawPercentageBar(PERCENTAGE_BAR *bar)
{
	int maxValue;
	int x0, x1;
	short ypos, height;
	int y1;
	CVECTOR colour;
	char *text;
	int textX, textY;
	int barX, barRight;
	int fill;
	COLOUR_BAND *band;
	D2_VERT v[4];

	if ( bar->active == 0 )
		return;
	if ( bar->max < bar->position )
		bar->position = bar->max;
	maxValue = bar->max;
	if ( maxValue != 0 )
	{
		fill = bar->width * bar->position;
		if ( (bar->flags & 1) != 0 )
		{
			x1 = bar->xpos + bar->width;
			x0 = x1 - fill / maxValue;
		}
		else
		{
			x0 = bar->xpos;
			x1 = x0 + fill / maxValue;
		}
	}
	else
	{
		x0 = x1 = bar->xpos;
	}
	ypos = bar->ypos;
	height = bar->height;
	y1 = ypos + height;
	band = (COLOUR_BAND *)bar->pColourBand;
	/* NOTE: [A] the PSX divides by maxValue also when it is 0 (a MIPS div by zero, no trap
	   without the break check); the PC takes 0 there instead of crashing */
	SetColourByValue(band, maxValue != 0 ? (bar->position << 12) / maxValue : 0, &colour);

	/* the bar: full colour at the top, a quarter of it at the bottom */
	OverlayVert(&v[0], x0, ypos, colour.r, colour.g, colour.b);
	OverlayVert(&v[1], x1, ypos, colour.r, colour.g, colour.b);
	colour.r >>= 2;
	colour.g >>= 2;
	colour.b >>= 2;
	OverlayVert(&v[2], x0, y1, colour.r, colour.g, colour.b);
	OverlayVert(&v[3], x1, y1, colour.r, colour.g, colour.b);
	D2_AddPoly(1, 4, D2_GOURAUD, 0, 0, v);

	/* the semi-transparent background over the whole width */
	barX = bar->xpos;
	barRight = barX + bar->width;
	OverlayVert(&v[0], barX, ypos, 0, 0, 0);
	OverlayVert(&v[1], barRight, ypos, 0, 0, 0);
	OverlayVert(&v[2], barX, y1, 100, 100, 100);
	OverlayVert(&v[3], barRight, y1, 100, 100, 100);
	D2_AddPoly(1, 4, D2_GOURAUD | D2_SEMITRANS, 0, 0, v);

	/* the frame: a LINE_F4 round the top, right and bottom, a LINE_F2 on the left; the segments
	   of the LINE_F4 are added last first, so they are drawn in its order */
	--barX;
	--ypos;
	OverlayVert(&v[0], barX, ypos, 80, 80, 80);
	OverlayVert(&v[1], barRight, ypos, 80, 80, 80);
	OverlayVert(&v[2], barRight, y1, 80, 80, 80);
	OverlayVert(&v[3], barX, y1, 80, 80, 80);
	D2_AddLine(1, 0, &v[2], &v[3]);
	D2_AddLine(1, 0, &v[1], &v[2]);
	D2_AddLine(1, 0, &v[0], &v[1]);
	OverlayVert(&v[1], barX, y1, 80, 80, 80);
	D2_AddLine(1, 0, &v[0], &v[1]);

	D2_AddDrawMode(1, 0x20);	/* setDrawTPage(tpage, 1, 1, 0x20) */
	D2_End();
	text = bar->tag;
	if ( text != 0 )
	{
		textX = bar->xpos;
		textY = bar->ypos - 11;
		SetTextColour(255, 255, 64);
		if ( (bar->flags & 1) != 0 )
			PrintStringRightAligned(text, textX + bar->width - 8, textY);
		else
			PrintString(text, textX + 8, textY);
	}
#if 0 // the PSX code
	int maxValue;
	int x0, x1;
	short ypos, height;
	POLY_G4 *poly;
	int y1;
	CVECTOR colour;
	LINE_F4 *lineF4;
	LINE_F2 *lineF2;
	DR_TPAGE *tpage;
	DB *db;
	char *text;
	int textX, textY;
	int barX, barRight;
	int fill;
	COLOUR_BAND *band;

	if ( bar->active == 0 )
		return;
	if ( bar->max < bar->position )
		bar->position = bar->max;
	maxValue = bar->max;
	if ( maxValue != 0 )
	{
		fill = bar->width * bar->position;
		if ( (bar->flags & 1) != 0 )
		{
			x1 = bar->xpos + bar->width;
			x0 = x1 - fill / maxValue;
		}
		else
		{
			x0 = bar->xpos;
			x1 = x0 + fill / maxValue;
		}
	}
	else
	{
		x0 = x1 = bar->xpos;
	}
	ypos = bar->ypos;
	height = bar->height;
	y1 = ypos + height;
	band = (COLOUR_BAND *)bar->pColourBand;
	SetColourByValue(band, (bar->position << 12) / maxValue, &colour);

	/* the bar: full colour at the top, a quarter of it at the bottom */
	poly = (POLY_G4 *)current->primptr;
	setPolyG4(poly);
	poly->r0 = colour.r; poly->g0 = colour.g; poly->b0 = colour.b;
	poly->r1 = colour.r; poly->g1 = colour.g; poly->b1 = colour.b;
	colour.r >>= 2;
	colour.g >>= 2;
	colour.b >>= 2;
	poly->r2 = colour.r; poly->g2 = colour.g; poly->b2 = colour.b;
	poly->r3 = colour.r; poly->g3 = colour.g; poly->b3 = colour.b;
	poly->x0 = x0; poly->y0 = ypos;
	poly->x1 = x1; poly->y1 = ypos;
	poly->x2 = x0; poly->y2 = y1;
	poly->x3 = x1; poly->y3 = y1;
	db = current;
	addPrim(db->ot + 1, poly);
	db->primptr += sizeof(POLY_G4);

	/* the semi-transparent background over the whole width */
	barX = bar->xpos;
	barRight = barX + bar->width;
	poly = (POLY_G4 *)db->primptr;
	setPolyG4(poly);
	setSemiTrans(poly, 1);
	poly->r0 = poly->g0 = poly->b0 = 0;
	poly->r1 = poly->g1 = poly->b1 = 0;
	poly->r2 = poly->g2 = poly->b2 = 100;
	poly->r3 = poly->g3 = poly->b3 = 100;
	poly->x0 = barX; poly->y0 = ypos;
	poly->x1 = barRight; poly->y1 = ypos;
	poly->x2 = barX; poly->y2 = y1;
	poly->x3 = barRight; poly->y3 = y1;
	db = current;
	addPrim(db->ot + 1, poly);
	db->primptr += sizeof(POLY_G4);

	/* the frame: a LINE_F4 round the top, right and bottom, a LINE_F2 on the left */
	lineF4 = (LINE_F4 *)db->primptr;
	setLineF4(lineF4);
	--barX;
	--ypos;
	lineF4->x0 = barX; lineF4->y0 = ypos;
	lineF4->x1 = barRight; lineF4->y1 = ypos;
	lineF4->x2 = barRight; lineF4->y2 = y1;
	lineF4->x3 = barX; lineF4->y3 = y1;
	lineF4->r0 = lineF4->g0 = lineF4->b0 = 80;
	lineF2 = (LINE_F2 *)(lineF4 + 1);
	lineF2->r0 = lineF2->g0 = lineF2->b0 = 80;
	db = current;
	addPrim(db->ot + 1, lineF4);
	setLineF2(lineF2);
	db = current;
	lineF2->x0 = barX; lineF2->y0 = ypos;
	lineF2->x1 = barX; lineF2->y1 = y1;
	addPrim(db->ot + 1, lineF2);

	db->primptr += sizeof(LINE_F4) + sizeof(LINE_F2);
	tpage = (DR_TPAGE *)db->primptr;
	setDrawTPage(tpage, 1, 1, 0x20);
	addPrim(db->ot + 1, tpage);
	db->primptr += sizeof(DR_TPAGE);
	text = bar->tag;
	if ( text != 0 )
	{
		textX = bar->xpos;
		textY = bar->ypos - 11;
		SetTextColour(255, 255, 64);
		if ( (bar->flags & 1) != 0 )
			PrintStringRightAligned(text, textX + bar->width - 8, textY);
		else
			PrintString(text, textX + 8, textY);
	}
#endif
}

// [A]
// The full screen map as the PC shows it: square texels (the PSX draws a texel to a pixel of its
// 512 x 240 screen, which a 4:3 picture shows 1.6 times as high as wide) and the whole map in the
// screen, centred (the PSX scrolls the San Francisco map, too high for it, with the player): the
// D2 positions of the rectangle x0, y0 .. x1, y1 the PSX code draws the map in are scaled into it.
static void SetFullscreenMapTransform(int x0, int y0, int x1, int y1)
{
	float aspect;
	float scale;
	float sx, sy;

	aspect = (240.0f / 3.0f) / (512.0f / 4.0f);		/* a PSX pixel's width / height on a 4:3 picture */

	sx = 512.0f * aspect / (float)(x1 - x0);
	sy = 240.0f / (float)(y1 - y0);
	scale = sx < sy ? sx : sy;

	sx = scale / aspect;
	sy = scale;

	D2_SetTransform(sx, sy, 256.0f - (x0 + x1) * 0.5f * sx, 120.0f - (y0 + y1) * 0.5f * sy);
}

// [0x57AE4] [D] [A]
// NOTE: [A] psx-pc: every DrawPrim is a D2_Add* at D2_DRAWPRIM (Glide, game/draw2d.c), the off-screen
// POLY_FT3 a D2_AddDrawMode; filtered as the 3D, as the PC full screen map (only its overhead map
// is point sampled). The PSX unpacks each map tile and loads it into the same place (map tile 0)
// right before the DrawPrim that draws it, every frame; here the map is drawn as the PC draws it,
// from a bitmap of the whole map in texture pages of its own: MakeFullscreenMapImage (overmap.c)
// unpacks the tiles once into the image slots of tset.c, each tile polygon is textured from its
// place there (D2_AddPolyImage) with the PSX tpage (ABR) and the PSX u, v order. LoadMapTile is
// left out (the tile 0 of the small map is not loaded over; InitOverheadMap loads it again anyway).
// NOTE: [A] psx-pc: the map, its blips, compass and arrow are drawn with square texels, the whole
// map in the screen (SetFullscreenMapTransform), as the PC shows it.
void DrawFullscreenMap(void)
{
	OVERMAP *map;
	int width, height;
	int offsetX, offsetY;
	int swap;
	int x, y;
	int tx, ty;
	short x0, x1, y0, y1;
	char colour[3];
	IVECTOR player;
	IVECTOR target;
	D2_VERT v[4];
	int i;
	int slot, mu, mv;

	FastForward = 1;

	MakeFullscreenMapImage();

	/* clear the screen */
	D2_AddTile(D2_DRAWPRIM, 0, 0, 0, 512, 240, D2_RGB(0, 0, 0));

	map = &overlaidmaps[GameLevel];
	width = map->width;
	height = map->height;

	/* WorldToFullscreenMap takes the world x in vx and the world z in vy */
	player.vx = car_data[0].location.vx;
	player.vy = car_data[0].location.vz;
	offsetX = (512 - width) >> 1;
	offsetY = (240 - height) >> 1;
	WorldToFullscreenMap(&player);

	if ( GameLevel == 1 )
	{
		if ( player.vy < 121 )
			offsetX = 0;
		else if ( player.vy >= 260 )
			offsetX = -140;
		else
			offsetX = 120 - player.vy;
		offsetY = (512 - height) >> 1;
	}
	else if ( GameLevel == 3 )
	{
		offsetX = (240 - width) >> 1;
		offsetY = (512 - height) >> 1;
	}

	/* [A] the rectangle of the tiles below */
	if ( GameLevel == 0 || GameLevel == 5 )
		SetFullscreenMapTransform(offsetX, offsetY, offsetX + (width >> 5) * 32, offsetY + (height >> 5) * 32);
	else if ( GameLevel == 1 )
		SetFullscreenMapTransform(width - ((height >> 5) - 1) * 32 + offsetY, offsetX, width + 32 + offsetY, offsetX + (width >> 5) * 32);
	else
		SetFullscreenMapTransform(offsetY, width - offsetX - ((width >> 5) - 1) * 32, offsetY + (height >> 5) * 32, width - offsetX + 32);

	/* 32x32 map tiles; every city but Miami (0) and its night version (5) is rotated or mirrored */
	tx = 0;
	for ( x = 0; x < width >> 5; x++ )
	{
		ty = 0;
		for ( y = 0; y < height >> 5; y++ )
		{
			if ( GameLevel == 0 || GameLevel == 5 )
			{
				x0 = tx + offsetX;
				x1 = x0 + 32;
				y0 = ty + offsetY;
				y1 = y0 + 32;
			}
			else if ( GameLevel == 1 )
			{
				x0 = width - ty + offsetY;
				x1 = x0 + 32;
				y0 = tx + offsetX;
				y1 = y0 + 32;
			}
			else
			{
				x0 = ty + offsetY;
				x1 = x0 + 32;
				y0 = width - (tx + offsetX);
				y1 = y0 + 32;
			}

			/* the background under the tile, from the shiny texture page */
			OverlayVert(&v[0], x0, y0, 14, 14, 14);
			OverlayVert(&v[1], x1, y0, 15, 15, 15);
			OverlayVert(&v[2], x0, y1, 13, 13, 13);
			OverlayVert(&v[3], x1, y1, 14, 14, 14);
			v[0].u = x0 & 0x40;
			v[0].v = y0 & 0x40;
			v[1].u = (x0 & 0x40) + 63;
			v[1].v = y0 & 0x40;
			v[2].u = x0 & 0x40;
			v[2].v = (y0 & 0x40) + 63;
			v[3].u = (x0 & 0x40) + 63;
			v[3].v = (y0 & 0x40) + 63;
			D2_AddPoly(D2_DRAWPRIM, 4, D2_TEXTURED | D2_GOURAUD, texture_pages[ShinyTexturePage] | 0x20, texture_cluts[ShinyTexturePage][0], v);

			/* the map tile (the PSX: loaded to (128, 0) of the icon page; here its place in the map
			   image, u 128 and v 0 of the PSX are mu and mv) */
			slot = ((x * 32) >> 8) + ((y * 32) >> 8) * 2;
			mu = (x * 32) & 255;
			mv = (y * 32) & 255;
			for ( i = 0; i < 4; i++ )
				OverlayVert(&v[i], (i & 1) ? x1 : x0, (i & 2) ? y1 : y0, 128, 128, 128);

			if ( GameLevel == 0 || GameLevel == 5 )
			{
				v[0].u = mu; v[0].v = mv; v[1].u = mu + 31; v[1].v = mv;
				v[2].u = mu; v[2].v = mv + 31; v[3].u = mu + 31; v[3].v = mv + 31;
			}
			else if ( GameLevel == 1 )
			{
				v[0].u = mu; v[0].v = mv + 31; v[1].u = mu; v[1].v = mv;
				v[2].u = mu + 31; v[2].v = mv + 31; v[3].u = mu + 31; v[3].v = mv;
			}
			else
			{
				v[0].u = mu + 31; v[0].v = mv; v[1].u = mu + 31; v[1].v = mv + 31;
				v[2].u = mu; v[2].v = mv; v[3].u = mu; v[3].v = mv + 31;
			}
			D2_AddPolyImage(D2_DRAWPRIM, 4, D2_TEXTURED | D2_SEMITRANS, texture_pages[icon_tpage], slot, v);

			ty += 32;
		}
		tx += 32;
	}

	colour[0] = 128;
	colour[1] = 128;
	colour[2] = 128;
	if ( GameLevel == 1 )
	{
		swap = offsetX;
		offsetX = offsetY;
		offsetY = swap;
	}
	player.vx += offsetX;
	player.vy += offsetY;
	DrawFullscreenBlip(colour, &player);
	DrawBigCompass(&player);

	if ( showMissionTarget != 0 && mission_target_set != 0 )
	{
		colour[0] = 255;
		colour[1] = 0;
		colour[2] = 0;
		target.vx = mission_target_pos.vx;
		target.vy = mission_target_pos.vz;
		WorldToFullscreenMap(&target);
		target.vx += offsetX;
		target.vy += offsetY;
		DrawFullscreenBlip(colour, &target);
		DrawFullscreenPlayerArrow(&player, &target);
	}

	D2_ResetTransform();	/* [A] */

	InitOverheadMap();

	/* an off-screen POLY_FT3 that sets the font texture page */
	D2_AddDrawMode(D2_DRAWPRIM, fonttpage);
	D2_End();

	PrintStringCentred("Press Any Button To Return To The Pause Menu", 210);
#if 0 // the PSX code
	TILE *polys;
	POLY_GT4 *back;
	POLY_FT4 *poly;
	POLY_FT3 *null;
	OVERMAP *map;
	int width, height;
	int offsetX, offsetY;
	int swap;
	int x, y;
	int tx, ty;
	short x0, x1, y0, y1;
	char colour[3];
	IVECTOR player;
	IVECTOR target;

	FastForward = 1;

	/* clear the screen */
	polys = (TILE *)current->primptr;
	setTile(polys);
	polys->w = 512;
	polys->r0 = 0;
	polys->g0 = 0;
	polys->b0 = 0;
	polys->x0 = 0;
	polys->y0 = 0;
	polys->h = 240;
	DrawPrim(polys);

	map = &overlaidmaps[GameLevel];
	width = map->width;
	height = map->height;

	/* WorldToFullscreenMap takes the world x in vx and the world z in vy */
	player.vx = car_data[0].location.vx;
	player.vy = car_data[0].location.vz;
	offsetX = (512 - width) >> 1;
	offsetY = (240 - height) >> 1;
	WorldToFullscreenMap(&player);

	if ( GameLevel == 1 )
	{
		if ( player.vy < 121 )
			offsetX = 0;
		else if ( player.vy >= 260 )
			offsetX = -140;
		else
			offsetX = 120 - player.vy;
		offsetY = (512 - height) >> 1;
	}
	else if ( GameLevel == 3 )
	{
		offsetX = (240 - width) >> 1;
		offsetY = (512 - height) >> 1;
	}

	/* 32x32 map tiles; every city but Miami (0) and its night version (5) is rotated or mirrored */
	tx = 0;
	for ( x = 0; x < width >> 5; x++ )
	{
		ty = 0;
		for ( y = 0; y < height >> 5; y++ )
		{
			if ( GameLevel == 0 || GameLevel == 5 )
			{
				x0 = tx + offsetX;
				x1 = x0 + 32;
				y0 = ty + offsetY;
				y1 = y0 + 32;
			}
			else if ( GameLevel == 1 )
			{
				x0 = width - ty + offsetY;
				x1 = x0 + 32;
				y0 = tx + offsetX;
				y1 = y0 + 32;
			}
			else
			{
				x0 = ty + offsetY;
				x1 = x0 + 32;
				y0 = width - (tx + offsetX);
				y1 = y0 + 32;
			}

			/* the background under the tile, from the shiny texture page */
			back = (POLY_GT4 *)current->primptr;
			setPolyGT4(back);
			setRGB0(back, 14, 14, 14);
			setRGB1(back, 15, 15, 15);
			setRGB2(back, 13, 13, 13);
			setRGB3(back, 14, 14, 14);
			back->u0 = x0 & 0x40;
			back->v0 = y0 & 0x40;
			back->u1 = (x0 & 0x40) + 63;
			back->v1 = y0 & 0x40;
			back->u2 = x0 & 0x40;
			back->v2 = (y0 & 0x40) + 63;
			back->u3 = (x0 & 0x40) + 63;
			back->v3 = (y0 & 0x40) + 63;
			back->x0 = x0; back->y0 = y0;
			back->x1 = x1; back->y1 = y0;
			back->x2 = x0; back->y2 = y1;
			back->x3 = x1; back->y3 = y1;
			back->clut = texture_cluts[ShinyTexturePage][0];
			back->tpage = texture_pages[ShinyTexturePage] | 0x20;
			DrawPrim(back);

			/* the map tile, loaded to (128, 0) of the icon page */
			LoadMapTile(0, x, y);
			poly = (POLY_FT4 *)current->primptr;
			setPolyFT4(poly);
			setRGB0(poly, 128, 128, 128);
			setSemiTrans(poly, 1);
			poly->x0 = x0; poly->y0 = y0;
			poly->x1 = x1; poly->y1 = y0;
			poly->x2 = x0; poly->y2 = y1;
			poly->x3 = x1; poly->y3 = y1;
			poly->clut = MapClut;
			poly->tpage = texture_pages[icon_tpage];

			if ( GameLevel == 0 || GameLevel == 5 )
			{
				setUV4(poly, 128, 0, 159, 0, 128, 31, 159, 31);
			}
			else if ( GameLevel == 1 )
			{
				setUV4(poly, 128, 31, 128, 0, 159, 31, 159, 0);
			}
			else
			{
				setUV4(poly, 159, 0, 159, 31, 128, 0, 128, 31);
			}
			DrawPrim(poly);

			ty += 32;
		}
		tx += 32;
	}

	colour[0] = 128;
	colour[1] = 128;
	colour[2] = 128;
	if ( GameLevel == 1 )
	{
		swap = offsetX;
		offsetX = offsetY;
		offsetY = swap;
	}
	player.vx += offsetX;
	player.vy += offsetY;
	DrawFullscreenBlip(colour, &player);
	DrawBigCompass(&player);

	if ( showMissionTarget != 0 && mission_target_set != 0 )
	{
		colour[0] = 255;
		colour[1] = 0;
		colour[2] = 0;
		target.vx = mission_target_pos.vx;
		target.vy = mission_target_pos.vz;
		WorldToFullscreenMap(&target);
		target.vx += offsetX;
		target.vy += offsetY;
		DrawFullscreenBlip(colour, &target);
		DrawFullscreenPlayerArrow(&player, &target);
	}

	InitOverheadMap();

	/* an off-screen POLY_FT3 that sets the font texture page */
	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);
	null->x0 = -1; null->y0 = -1;
	null->x1 = -1; null->y1 = -1;
	null->x2 = -1; null->y2 = -1;
	null->tpage = fonttpage;
	DrawPrim(null);

	PrintStringCentred("Press Any Button To Return To The Pause Menu", 210);
#endif
}

// [0x6ADFC] [D] [A]
// NOTE: [A] when value <= pColourBand[0].value the original takes the band before the
// array (the table in front of it in memory) as the lower band; the factor is then 4096
// and the result is pColourBand[0].colour. That case returns it directly, so it does not
// depend on the data layout (and cannot divide by zero).
void SetColourByValue(COLOUR_BAND *pColourBand, int value, CVECTOR *pOut)
{
	COLOUR_BAND *pPrevColourBand;
	int scale;
	int temp;
	int inv;

	if ( value <= pColourBand->value )
	{
		pOut->r = pColourBand->colour.r;
		pOut->g = pColourBand->colour.g;
		pOut->b = pColourBand->colour.b;
		return;
	}

	/* the first band at or above value, and the one before it */
	pColourBand++;
	while ( pColourBand->value < value )
		pColourBand++;
	pPrevColourBand = pColourBand - 1;

	if ( pColourBand->flags == 2 )
		scale = pPrevColourBand->value + OverlayFlashValue * (pColourBand->value - pPrevColourBand->value) / 8;
	else
		scale = value;

	temp = ((scale - pPrevColourBand->value) << 12) / (pColourBand->value - pPrevColourBand->value);
	inv = 4096 - temp;

	pOut->r = (inv * pPrevColourBand->colour.r + temp * pColourBand->colour.r) >> 12;
	pOut->g = (inv * pPrevColourBand->colour.g + temp * pColourBand->colour.g) >> 12;
	pOut->b = (inv * pPrevColourBand->colour.b + temp * pColourBand->colour.b) >> 12;
}
