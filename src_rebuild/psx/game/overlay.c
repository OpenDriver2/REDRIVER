#include "driver.h"
/* IDA folder: GAME\OVERLAY.C, addresses 0x53C88-0x6B1B8.
   Driver 1 PSX - in-game overlays, compass, percentage bars and fullscreen map.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   NOTE: primitive packets are written at the byte offsets the decompiler gives;
   the compiler's overlaid stack objects are represented as char pointers. */

#include "../dr_types.h"



/* 0x8B180: IDA name _felonyColour. */
static COLOUR_BAND felonyColour[3] =
{
	{ 0, 0, 255, 0, 0, 0 },
	{ 0, 255, 0, 0, 659, 0 },
	{ 0, 0, 255, 0, 16, 2 },
};
/* 0x8B1C8: IDA name _damageColour. */
static COLOUR_BAND damageColour[2] =
{
	{ 0, 255, 0, 0, 0, 0 },
	{ 255, 0, 0, 0, 4096, 0 },
};
/* 0x8B1E0: IDA name _freakColour. */
static COLOUR_BAND freakColour[4] =
{
	{ 0x80, 0x80, 0xFF, 0, 0, 0 },
	{ 0, 0xFF, 0, 0, 12, 0 },
	{ 0xFF, 0xFF, 0, 0, 4095, 2 },
	{ 0x56, 0x35, 0x0D, 0, 16, 0 },
};
/* 0x8B210: drawNBaseU/V plus the three N offsets used by DrawN. */
static int drawNBaseU = -2;				/* 0x8B210 */
static int drawNBaseV = 3;				/* 0x8B214 */
static int drawNOffsets[6] = { -2, -3, 2, 3, 2, -3 }; /* 0x8B218 */
/* 0x8B230: per-city compass offsets, two dwords per level. */
static int compassOffsets[16] =
{
	-20, 0, -3, 20, 2, 3, 2, -3,
	-20, 0, 20, 6, 0, 19, 20, 0,
};
static PERCENTAGE_BAR FreakBar;			/* 0xBE774 */
static PERCENTAGE_BAR FelonyBar;			/* 0xBE998 */
unsigned char OverlayFlashValue;	/* 0x975E0 */
unsigned short MapClut;			/* 0x975FC */

// [0x53C88] [D]
int DrawN(VECTOR *position, int drawImmediate)
{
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
}

// [0x53E54] [D]
void DrawCompass(void)
{
	int *offset;
	int scale;
	/* one array on the stack: [0] the N, [1] the centre, [2] the north tip,
	   [3] and [4] the two other arms (relative to the centre) */
	VECTOR v[5];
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
}

// [0x542CC] [D]
void InitOverlays(void)
{
	if ( gInMotel != 1 && GameLevel != 2 )
	{
		InitPercentageBar(&FreakBar, 0, freakColour, "Freak");
		FreakBar.xpos = 332;
		FreakBar.ypos = 24;
		FreakBar.flags = 1;
		mission_target_set = 0;
		InitOverheadMap();
		InitPercentageBar(&FelonyBar, 4096, felonyColour, "Felony");
		FelonyBar.xpos = 16;
		FelonyBar.ypos = 46;
		FelonyBar.active = 1;
		InitPercentageBar(&DamageBar, gChaseModeHitsRequired, damageColour, "Damage");
		DamageBar.xpos = 332;
		DamageBar.ypos = 24;
		DamageBar.flags = 1;
	}
}

// [0x543D8] [D]
void DisplayOverlays(void)
{
	MISSION_TARGET_PSX *targets;
	int blink;
	VECTOR pos;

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
		if ( blink >= 8 )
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
			if ( (GameLevel - 6) >= 2 )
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

// [0x54618] [D]
void FlashOverheadMap(int r, int g, int b)
{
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
}

// [0x55530] [D]
void DrawMapDot(VECTOR *pos, unsigned int colour)
{
	TILE_1 *prim;
	VECTOR mapPos;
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
}

// [0x555F4] [D]
char *CopIndicator(short xpos, int strength)
{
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
}

// [0x56B5C] [D]
void InitPercentageBar(PERCENTAGE_BAR *bar, short size, COLOUR_BAND *pColourBand, char *tag)
{
	ClearMem(bar, sizeof(PERCENTAGE_BAR));
	bar->xpos = 150;
	bar->ypos = 10;
	bar->width = 164;
	bar->height = 10;
	bar->position = 0;
	bar->max = size;
	bar->pColourBand = pColourBand;
	bar->flags = 0;
	bar->tag = tag;
}

// [0x56BDC] [D]
void DrawPercentageBar(PERCENTAGE_BAR *bar)
{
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
}

// [0x57AE4] [D]
void DrawFullscreenMap(void)
{
	char *prim;
	OVERMAP *map;
	int width, height;
	int position, playerMapZ;
	int offsetX, offsetY;
	int stepX, stepY;
	int x, rowY, tileY;
	int v41, v43;
	short x0, x1, y0, y1;
	char *bgPrim;
	char *iconPrim;
	unsigned short clut;
	unsigned short tpage;
	int u, v;
	int swap;
	int target, targetZ;
	unsigned char colour;
	VECTOR playerPos;
	char *fontPrim;

	FastForward = 1;
	prim = current->primptr;
	prim[3] = 3;
	prim[7] = 96;
	*(short *)(prim + 12) = 512;
	prim[4] = prim[5] = prim[6] = 0;
	*(short *)(prim + 8) = 0;
	*(short *)(prim + 10) = 0;
	*(short *)(prim + 14) = 240;
	DrawPrim(prim);
	map = &overlaidmaps[GameLevel];
	width = map->width;
	height = map->height;
	position = *(int *)(car_data[0] + 0xC8);
	offsetX = (512 - width) >> 1;
	offsetY = (240 - height) >> 1;
	playerMapZ = *(int *)(car_data[0] + 0xD0);
	{
		VECTOR p;
		p.vx = position;
		p.vy = 0;
		p.vz = playerMapZ;
		p.pad = 0;
		WorldToFullscreenMap(&p);
		position = p.vx;
		playerMapZ = p.vz;
	}
	stepX = 32;
	stepY = 32;
	if ( GameLevel == 1 )
	{
		if ( playerMapZ < 121 )
			offsetX = 0;
		else if ( playerMapZ >= 260 )
			offsetX = -140;
		else
			offsetX = 120 - playerMapZ;
		offsetY = (512 - height) >> 1;
	}
	else if ( GameLevel == 3 )
	{
		offsetX = (240 - width) >> 1;
		offsetY = (512 - height) >> 1;
	}
	x = 0;
	if ( width >> 5 > 0 )
	{
		v43 = 0;
		v41 = offsetX;
		for ( ;; )
		{
			tileY = 0;
			if ( height >> 5 > 0 )
				break;
			v41 += stepX;
			v43 += stepX;
			if ( ++x >= width >> 5 )
				goto tilesDone;
		}
		rowY = 0;
		for ( ;; )
		{
			if ( GameLevel != 0 && GameLevel != 5 )
			{
				y0 = rowY + offsetY;
				if ( GameLevel == 1 )
				{
					x0 = v43 + offsetX;
					x1 = v43 + offsetX + stepX;
					y0 = width - rowY + offsetY;
					y1 = y0 + stepY;
				}
				else
				{
					y1 = y0 + stepY;
					x0 = width - v41;
					x1 = width - v41 + stepX;
				}
			}
			else
			{
				x0 = rowY + offsetY;
				x1 = rowY + offsetY + stepY;
				y0 = v43 + offsetX;
				y1 = v43 + offsetX + stepX;
			}
			u = 31;
			v = 159;
			bgPrim = current->primptr;
			bgPrim[3] = 12;
			bgPrim[7] = 60;
			bgPrim[16] = bgPrim[17] = bgPrim[18] = 15;
			bgPrim[28] = bgPrim[29] = bgPrim[30] = 13;
			bgPrim[12] = (char)(x0 & 0x40);
			bgPrim[24] = (char)(x0 & 0x40);
			bgPrim[4] = bgPrim[5] = bgPrim[6] = 14;
			bgPrim[40] = bgPrim[41] = bgPrim[42] = 14;
			bgPrim[25] = (char)((y0 & 0x40) + 63);
			bgPrim[36] = (char)(y0 & 0x40);
			bgPrim[37] = (char)((x0 & 0x40) + 63);
			bgPrim[48] = (char)((y0 & 0x40) + 63);
			bgPrim[49] = (char)((x0 & 0x40) + 63);
			*(short *)(bgPrim + 8) = y0;
			*(short *)(bgPrim + 10) = x0;
			*(short *)(bgPrim + 20) = y1;
			*(short *)(bgPrim + 22) = x0;
			*(short *)(bgPrim + 32) = y0;
			*(short *)(bgPrim + 34) = x1;
			*(short *)(bgPrim + 44) = y1;
			*(short *)(bgPrim + 46) = x1;
			*(unsigned short *)(bgPrim + 14) = texture_cluts[ShinyTexturePage][0];
			*(unsigned short *)(bgPrim + 26) = texture_pages[ShinyTexturePage] | 0x20;
			DrawPrim(bgPrim);
			LoadMapTile(0, x, tileY);
			iconPrim = current->primptr;
			iconPrim[7] = 44;
			iconPrim[3] = 9;
			iconPrim[4] = iconPrim[5] = iconPrim[6] = 0x80;
			iconPrim[7] = 46;
			clut = MapClut;
			tpage = icon_tpage;
			*(short *)(iconPrim + 8) = y0;
			*(short *)(iconPrim + 10) = x0;
			*(short *)(iconPrim + 16) = y1;
			*(short *)(iconPrim + 18) = x0;
			*(short *)(iconPrim + 24) = y0;
			*(short *)(iconPrim + 26) = x1;
			*(short *)(iconPrim + 32) = y1;
			*(short *)(iconPrim + 34) = x1;
			*(unsigned short *)(iconPrim + 14) = clut;
			*(unsigned short *)(iconPrim + 26 + 20) = texture_pages[tpage];
			if ( GameLevel == 0 || GameLevel == 5 )
			{
				iconPrim[12] = 128;
				iconPrim[20] = 128;
				iconPrim[26] = 0;
				iconPrim[28] = 128;
				iconPrim[34] = 128;
			}
			else if ( GameLevel == 1 )
			{
				iconPrim[12] = 128;
				iconPrim[13] = u;
				iconPrim[20] = 128;
				iconPrim[28] = v;
				iconPrim[29] = u;
				iconPrim[36] = v;
				iconPrim[37] = 0;
			}
			else
			{
				iconPrim[12] = u;
				iconPrim[13] = v;
				iconPrim[20] = v;
				iconPrim[26] = 128;
				iconPrim[28] = 128;
				iconPrim[34] = v;
				iconPrim[35] = u;
			}
			DrawPrim(iconPrim);
			++tileY;
			stepY = v;
			stepX = u;
			rowY += stepY;
			if ( tileY >= height >> 5 )
				break;
		}
		v41 += stepX;
		v43 += stepX;
	}
tilesDone:
	colour = 0x80;
	if ( GameLevel == 1 )
	{
		swap = offsetX;
		offsetX = offsetY;
		offsetY = swap;
	}
	position += offsetX;
	playerMapZ += offsetY;
	playerPos.vx = position;
	playerPos.vy = 0;
	playerPos.vz = playerMapZ;
	playerPos.pad = 0;
	DrawFullscreenBlip((char *)&colour, &playerPos);
	DrawBigCompass(&playerPos);
	if ( showMissionTarget != 0 && mission_target_set != 0 )
	{
		colour = 255;
		{
			char zero = 0;
			(void)zero;
		}
		target = mission_target_pos.vx;
		targetZ = mission_target_pos.vz;
		{
			VECTOR t;
			t.vx = target;
			t.vy = 0;
			t.vz = targetZ;
			t.pad = 0;
			WorldToFullscreenMap(&t);
			target = t.vx;
			targetZ = t.vz;
		}
		target += offsetX;
		targetZ += offsetY;
		{
			VECTOR t;
			t.vx = target;
			t.vy = 0;
			t.vz = targetZ;
			t.pad = 0;
			DrawFullscreenBlip((char *)&colour, &t);
			DrawFullscreenPlayerArrow(&playerPos, &t);
		}
	}
	InitOverheadMap();
	fontPrim = current->primptr;
	fontPrim[3] = 7;
	fontPrim[7] = 36;
	*(short *)(fontPrim + 8) = -1;
	*(short *)(fontPrim + 10) = -1;
	*(short *)(fontPrim + 16) = -1;
	*(short *)(fontPrim + 18) = -1;
	*(short *)(fontPrim + 24) = -1;
	*(short *)(fontPrim + 26) = -1;
	*(unsigned short *)(fontPrim + 22) = fonttpage;
	DrawPrim(fontPrim);
	PrintStringCentred("Press Any Button To Return To The Pause Menu", 210);
}

// [0x6ADFC] [D]
void SetColourByValue(COLOUR_BAND *pColourBand, int value, CVECTOR *pOut)
{
	COLOUR_BAND *band;
	int adjusted;
	COLOUR_BAND *previous;
	int flags;
	int low;
	int span;
	int scaled;

	band = pColourBand;
	adjusted = value;
	if ( pColourBand->value < value )
	{
		band = pColourBand + 1;
		do
			flags = band[1].value < value, ++band;
		while ( flags );
		--band;
	}
	flags = band->flags;
	previous = band - 1;
	if ( flags != 0 && flags == 2 )
		adjusted = previous->value + OverlayFlashValue * (band->value - previous->value) / 8;
	low = previous->value;
	span = band->value - low;
	scaled = ((adjusted - low) << 12) / span;
	pOut->r = ((4096 - scaled) * previous->r + scaled * band->r) >> 12;
	pOut->g = ((4096 - scaled) * previous->g + scaled * band->g) >> 12;
	pOut->b = ((4096 - scaled) * previous->b + scaled * band->b) >> 12;
}
