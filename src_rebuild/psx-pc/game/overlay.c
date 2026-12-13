#include "driver.h"
/* IDA folder: GAME\OVERLAY.C, addresses 0x53C88-0x6ADFC.
   Driver 1 PSX - in-game overlays, compass, percentage bars and fullscreen map.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "config.h"			/* [A] psx-pc: gDrawMap */
#include "game/draw2d.h"	/* [A] psx-pc: the 2D through Glide */
#include "game/interp.h"	/* [A] psx-pc: the in-between frames (interp_frame) */

/* [A] psx-pc: HUD pixels a map unit of the compass and the "N" (the PC COMPASS_SCALE of game6.4g) */
#define COMPASS_SCALE		2.0f

/* [A] psx-pc: half the size of a map dot (DrawMapDot) in HUD pixels */
#define MAP_DOT_HALF		0.75f
/* [A] psx-pc: the PC cop indicator (CopIndicator), in HUD pixels */
#define COP_INDICATOR_HALF	22.5f
#define COP_INDICATOR_H		45.0f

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
// DrawN at the HUD position x, z, COMPASS_SCALE large, at OT index ot.
static void DrawHudN(int ot, float x, float z)
{
	int i;
	int grey;
	D2_VERT v[2];
	float xy[4];

	grey = gNight == 0 ? 96 : 75;

	for (i = 0; i < 2; i++)
		OverlayVert(&v[i], 0, 0, grey, grey, grey);

	xy[0] = drawNBaseU * COMPASS_SCALE + x;
	xy[1] = drawNBaseV * COMPASS_SCALE + z;

	for (i = 0; i < 3; i++)
	{
		xy[2] = drawNOffsets[i * 2] * COMPASS_SCALE + x;
		xy[3] = drawNOffsets[i * 2 + 1] * COMPASS_SCALE + z;

		D2_AddLineF(ot, D2_SEMITRANS, &v[0], &v[1], xy);

		xy[0] = xy[2];
		xy[1] = xy[3];
	}

	D2_End();
}

// [0x53C88] [D] [A]
// NOTE: [A] psx-pc: each LINE_F2 is a D2_AddLineF (Glide, game/draw2d.c) at OT index 0, or
// D2_DRAWPRIM with drawImmediate (DrawPrim); position is on the HUD space (DrawHudN).
int DrawN(IVECTOR *position, int drawImmediate)
{
	DrawHudN(drawImmediate != 0 ? D2_DRAWPRIM : 0, (float)position->vx, (float)position->vz);
	return 0;
}

// [0x53E54] [D] [A]
// NOTE: [A] psx-pc: the LINE_G2s are D2_AddLine, the DR_TPAGE a D2_AddDrawMode, at OT index 0
// (Glide, game/draw2d.c). Drawn on the HUD space between the whole pixels (WorldToOverheadMapPositionsF,
// D2_AddLineF, DrawHudN), as the map (overmap.c DrawOverheadMap), in the size of the PC one.
void DrawCompass(void)
{
	int *offset;
	int scale;
	/* one array on the stack: [0] the N, [1] the centre, [2] the north tip,
	   [3] and [4] the two other arms (relative to the centre) */
	IVECTOR v[5];
	int i;
	D2_VERT line[2];
	float vf[5][2];		/* [A] v on the HUD space, from the centre of the map */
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
	WorldToOverheadMapPositionsF(v, vf[0], 5, 1, 1);	/* [A] */
	for ( i = 0; i < 5; ++i )
	{
		/* a map unit is COMPASS_SCALE here, not the scale of the map */
		vf[i][0] *= COMPASS_SCALE / (scale * HUD_MAP_SCALE);
		vf[i][1] *= COMPASS_SCALE / (scale * HUD_MAP_SCALE);
	}
	for ( i = 3; i < 5; ++i )
	{
		vf[i][0] += vf[1][0];
		vf[i][1] += vf[1][1];
	}
	OverlayVert(&line[0], 0, 0, 96, 96, 96);
	OverlayVert(&line[1], 0, 0, 0, 0, 0);
	for ( i = 0; i < 3; ++i )
	{
		xy[0] = HUD_MAP_X + vf[1][0];
		xy[1] = HUD_MAP_Y + vf[1][1];
		xy[2] = HUD_MAP_X + vf[2 + i][0];
		xy[3] = HUD_MAP_Y + vf[2 + i][1];
		D2_AddLineF(0, D2_SEMITRANS | D2_GOURAUD, &line[0], &line[1], xy);
	}
	DrawHudN(0, HUD_MAP_X + vf[0][0], HUD_MAP_Y + vf[0][1]);
	D2_AddDrawMode(0, 0x20);	/* setDrawTPage(tpage, 1, 1, 0x20) */
	D2_End();
}

// [0x542CC] [D] [A]
// NOTE: [A] psx-pc: the bars at the PC's places on its 640 x 480 HUD (HUD_BAR_*, overlay.h)
void InitOverlays(void)
{
	if ( gInMotel != 1 && GameLevel != 2 )
	{
		InitPercentageBar(&FreakBar, 0, freakColour, gLanguageStrings[GTXT_Freak]);
		FreakBar.xpos = HUD_BAR_RIGHT_X;
		FreakBar.ypos = HUD_BAR_LINE1_Y;
		FreakBar.flags = 1;
		mission_target_set = 0;
		InitOverheadMap();
		InitPercentageBar(&FelonyBar, 4096, felonyColour, gLanguageStrings[GTXT_Felony]);
		FelonyBar.xpos = HUD_BAR_LEFT_X;
		FelonyBar.ypos = HUD_BAR_LINE2_Y;
		FelonyBar.active = 1;
		InitPercentageBar(&DamageBar, gChaseModeHitsRequired, damageColour, gLanguageStrings[GTXT_Damage]);
		DamageBar.xpos = HUD_BAR_RIGHT_X;
		DamageBar.ypos = HUD_BAR_LINE1_Y;
		DamageBar.flags = 1;
	}
}

// [0x543D8] [D] [A]
// NOTE: [A] psx-pc: no overhead map with gDrawMap off (the motel options, as the PC)
// NOTE: [A] psx-pc: in the in-between frame (interp_frame, OPENDRIVER_INTERPOLATE, game/interp.h) FastForward is
// not written: the frame of the game after it would be taken as one of Fast Forward (SetupDrawMap, no RenderGame)
// when the map was just opened. FelonyRating = 0 stays: the frame of the game writes the same before the step.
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
#ifdef OPENDRIVER_INTERPOLATE
			if ( !interp_frame )	/* [A] psx-pc: see the NOTE above */
#endif
			FastForward = 1;
			DrawFullscreenMap();
		}
		else
		{
#ifdef OPENDRIVER_INTERPOLATE
			if ( !interp_frame )	/* [A] psx-pc: see the NOTE above */
#endif
			FastForward = 0;
			if ( (unsigned int)(GameLevel - 6) >= 2	/* not the 6/7 levels (sltiu) */
				&& gDrawMap )	/* [A] psx-pc: the motel options */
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
// (Glide, game/draw2d.c); the PC map box (HUD_MAP_*, overmap.h) on the HUD space.
void FlashOverheadMap(int r, int g, int b)
{
	D2_AddTile(0, D2_SEMITRANS, HUD_MAP_X - HUD_MAP_HALF, HUD_MAP_Y - HUD_MAP_HALF, HUD_MAP_HALF * 2, HUD_MAP_HALF * 2, D2_RGB(r, g, b));

	/* an off-screen POLY_FT3 that only resets the texture page (0x20) */
	D2_AddDrawMode(0, 0x20);
	D2_End();
}

// [0x55530] [D] [A]
// NOTE: [A] psx-pc: the TILE_1 is drawn as an opaque flat square at OT index 0 (Glide, game/draw2d.c),
// MAP_DOT_HALF * 2 HUD pixels large, well inside the grey shadow of the player (HUD_MAP_SHADOW), between
// the whole pixels (WorldToOverheadMapPositionsF, D2_AddPolyF), as the map.
void DrawMapDot(IVECTOR *pos, unsigned int colour)
{
	D2_VERT v[4];
	float pf[2];
	float xy[8];
	int i;

	WorldToOverheadMapPositionsF(pos, pf, 1, 0, 0);	/* [A] */
	/* the colour word, then the code 0x68 (TILE_1, opaque) over its top byte */
	for ( i = 0; i < 4; i++ )
	{
		OverlayVert(&v[i], 0, 0, colour & 0xFF, (colour >> 8) & 0xFF, (colour >> 16) & 0xFF);
		xy[i * 2] = pf[0] + ((i & 1) ? MAP_DOT_HALF : -MAP_DOT_HALF);
		xy[i * 2 + 1] = pf[1] + ((i & 2) ? MAP_DOT_HALF : -MAP_DOT_HALF);
	}
	D2_AddPolyF(0, 4, 0, 0, 0, v, xy);
	D2_End();
}

// [0x555F4] [D] [A]
// NOTE: [A] psx-pc: the POLY_F3s are D2_AddPoly, the DR_TPAGEs D2_AddDrawMode, at OT index 1 (Glide,
// game/draw2d.c). The result (the primitive pointer, unused by the caller) is NULL.
// NOTE: [A] psx-pc: the triangle of the PC on the HUD space (D2_SetHud); xpos (0 .. 512) is over the
// whole width of the view, as on the PC
char *CopIndicator(short xpos, int strength)
{
	int small;
	D2_VERT v[3];
	float x;
	float xy[6];

	/* two semi-transparent triangles, each added before its draw-mode packet; addPrim
	   prepends, so each packet is drawn first: the first triangle in semi-transparency
	   mode 1 (additive), the second in mode 2 (subtractive) */
	if ( strength >= 256 )
		strength = 255;
	small = (strength * (strength + 256)) >> 9;

	x = 320.0f + (xpos - 256) * D2_HudViewWidth() / 512.0f;
	xy[0] = x - COP_INDICATOR_HALF;
	xy[1] = 480.0f;
	xy[2] = x;
	xy[3] = 480.0f - COP_INDICATOR_H;
	xy[4] = x + COP_INDICATOR_HALF;
	xy[5] = 480.0f;

	D2_SetHud(D2_HUD_CENTRE);

	OverlayVert(&v[0], 0, 0, strength, strength / 4, strength / 4);
	OverlayVert(&v[1], 0, 0, 0, 0, 0);
	OverlayVert(&v[2], 0, 0, 0, 0, 0);
	D2_AddPolyF(1, 3, D2_SEMITRANS, 0, 0, v, xy);
	D2_AddDrawMode(1, 0x20);	/* setDrawTPage(tpage, 1, 1, 0x20) */

	OverlayVert(&v[0], 0, 0, small, small, small);
	D2_AddPolyF(1, 3, D2_SEMITRANS, 0, 0, v, xy);
	D2_AddDrawMode(1, 0x40);	/* setDrawTPage(tpage, 1, 1, 0x40) */
	D2_End();

	D2_SetHud(D2_HUD_OFF);
	return NULL;
}

// [0x56B5C] [D] [A]
// NOTE: [A] psx-pc: the PC bar size (HUD_BAR_WIDTH x HUD_BAR_HEIGHT, overlay.h) in place of 164 x 10
void InitPercentageBar(PERCENTAGE_BAR *bar, short size, COLOUR_BAND *pColourBand, char *tag)
{
	ClearMem(bar, sizeof(PERCENTAGE_BAR));
	bar->xpos = 150;
	bar->ypos = 10;
	bar->width = HUD_BAR_WIDTH;
	bar->height = HUD_BAR_HEIGHT;
	bar->position = 0;
	bar->max = size;
	bar->pColourBand = pColourBand;
	bar->flags = 0;
	bar->tag = tag;
}

// [0x56BDC] [D] [A]
// NOTE: [A] psx-pc: the POLY_G4s are D2_AddPoly, the LINE_F4 / LINE_F2 a D2_AddFrame, the DR_TPAGE a
// D2_AddDrawMode, all at OT index 1 (Glide, game/draw2d.c), on the HUD space (D2_SetHud). The text is
// over the left end of the bar as on the PC (DrawPercentageBar there), a right bar's too
void DrawPercentageBar(PERCENTAGE_BAR *bar)
{
	int maxValue;
	float x0, x1;
	int xpos, ypos, width, height;
	CVECTOR colour;
	float fill;
	COLOUR_BAND *band;
	D2_VERT v[4];
	float xy[8];

	if ( bar->active == 0 )
		return;
	if ( bar->max < bar->position )
		bar->position = bar->max;

	xpos = bar->xpos;
	ypos = bar->ypos;
	width = bar->width;
	height = bar->height;
	maxValue = bar->max;

	fill = maxValue != 0 ? (float)width * bar->position / maxValue : 0.0f;
	x0 = (float)xpos;

	if ( maxValue != 0 && (bar->flags & 1) != 0 )
		x0 = xpos + width - fill;

	x1 = x0 + fill;

	band = (COLOUR_BAND *)bar->pColourBand;
	/* NOTE: [A] the PSX divides by maxValue also when it is 0 (a MIPS div by zero, no trap
	   without the break check); the PC takes 0 there instead of crashing */
	SetColourByValue(band, maxValue != 0 ? (bar->position << 12) / maxValue : 0, &colour);

	D2_SetHud((bar->flags & 1) != 0 ? D2_HUD_RIGHT : D2_HUD_LEFT);

	/* the bar: full colour at the top, a quarter of it at the bottom */
	OverlayVert(&v[0], 0, 0, colour.r, colour.g, colour.b);
	OverlayVert(&v[1], 0, 0, colour.r, colour.g, colour.b);
	colour.r >>= 2;
	colour.g >>= 2;
	colour.b >>= 2;
	OverlayVert(&v[2], 0, 0, colour.r, colour.g, colour.b);
	OverlayVert(&v[3], 0, 0, colour.r, colour.g, colour.b);
	xy[0] = xy[4] = x0;
	xy[2] = xy[6] = x1;
	xy[1] = xy[3] = (float)ypos;
	xy[5] = xy[7] = (float)(ypos + height);
	D2_AddPolyF(1, 4, D2_GOURAUD, 0, 0, v, xy);

	/* the semi-transparent background over the whole width */
	OverlayVert(&v[0], xpos, ypos, 0, 0, 0);
	OverlayVert(&v[1], xpos + width, ypos, 0, 0, 0);
	OverlayVert(&v[2], xpos, ypos + height, 100, 100, 100);
	OverlayVert(&v[3], xpos + width, ypos + height, 100, 100, 100);
	D2_AddPoly(1, 4, D2_GOURAUD | D2_SEMITRANS, 0, 0, v);

	/* the frame: the LINE_F4 and the LINE_F2 */
	D2_AddFrame(1, xpos, ypos, width, height, D2_RGB(80, 80, 80));

	D2_AddDrawMode(1, 0x20);	/* setDrawTPage(tpage, 1, 1, 0x20) */
	D2_End();

	if ( bar->tag != 0 )
	{
		SetTextColour(255, 255, 64);
		PrintString(bar->tag, xpos, ypos - height);
	}

	D2_SetHud(D2_HUD_OFF);
}

// [A]
// The PSX map on the HUD space (SetFullscreenMapTransform)
static float fullscreen_map_scale;
static float fullscreen_map_x;
static float fullscreen_map_y;

// [A]
// The full screen map as the PC shows it: square texels (the PSX draws a texel to a pixel of its
// 512 x 240 screen, which a 4:3 picture shows 1.6 times as high as wide) and the whole map in the
// 640 x 480 of the HUD, centred (the PSX scrolls the San Francisco map, too high for it, with the
// player): the positions of the rectangle x0, y0 .. x1, y1 the PSX code draws the map in are scaled
// into it.
static void SetFullscreenMapTransform(int x0, int y0, int x1, int y1)
{
	float sx, sy;

	sx = 640.0f / (float)(x1 - x0);
	sy = 480.0f / (float)(y1 - y0);

	fullscreen_map_scale = sx < sy ? sx : sy;
	fullscreen_map_x = 320.0f - (x0 + x1) * 0.5f * fullscreen_map_scale;
	fullscreen_map_y = 240.0f - (y0 + y1) * 0.5f * fullscreen_map_scale;

	D2_SetTransform(fullscreen_map_scale, fullscreen_map_scale, fullscreen_map_x, fullscreen_map_y);
}

// [A]
// A position (vx, vy) of the PSX map to the HUD space, as the PC MapToFullscreen: the marks on the map
// have the same size in every city.
static void FullscreenMapToHud(IVECTOR *position)
{
	position->vx = (int)(position->vx * fullscreen_map_scale + fullscreen_map_x + 0.5f);
	position->vy = (int)(position->vy * fullscreen_map_scale + fullscreen_map_y + 0.5f);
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
// NOTE: [A] psx-pc: on the 640 x 480 of the PC HUD (D2_SetHud): the map with square texels, the whole
// map in the screen (SetFullscreenMapTransform), as the PC shows it, its blips, compass and arrow in
// HUD pixels, and the text.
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
	D2_AddTile(D2_DRAWPRIM, 0, 0, 0, 512, 240, D2_RGB(0, 0, 0));	/* the whole view, not the HUD space */
	D2_SetHud(D2_HUD_CENTRE);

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
	D2_ResetTransform();	/* [A] the marks are in HUD pixels */
	FullscreenMapToHud(&player);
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
		FullscreenMapToHud(&target);	/* [A] */
		DrawFullscreenBlip(colour, &target);
		DrawFullscreenPlayerArrow(&player, &target);
	}

	InitOverheadMap();

	/* an off-screen POLY_FT3 that sets the font texture page */
	D2_AddDrawMode(D2_DRAWPRIM, fonttpage);
	D2_End();

	PrintStringCentred(gLanguageStrings[GTXT_ReturnToPauseMenu], 446);	/* [A] 210 of 240 on the PSX */
	D2_SetHud(D2_HUD_OFF);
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
