#include "driver.h"
/* Driver 1 PSX - overhead/fullscreen map: tile streaming, blips and compass.
   IDA folder: GAME\OVERMAP.C, addresses 0x539C8-0x68020 (shared with GAME\OVERLAY.C: the
   functions and the data of the two folders interleave).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */
#include "game/draw2d.h"		/* [A] psx-pc: the 2D through Glide */

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct MAPTEX MAPTEX;

struct MAPTEX
{
  short u;
  short w;
  short v;
  short h;
};
DR_SIZE(MAPTEX, 8);
/* ---- end of IDB types ---- */

#define MAP_FLASH_FRAMES		48		/* flashtimer: the map flashes white when the cops lose the player */
#define MAP_ALARM_SHAKE			12		/* alarmShakeCounter when the cops find the player */
#define MAP_TILE_SIZE			32		/* a map tile in map pixels */
#define MAP_TILE_BYTES			512		/* an unpacked 32x32 4-bit tile in MapBuffer */
#define PTAB2_SIZE				12

/* Data in address order. */
IVECTOR map_translate = { 448, 190 };	/* 0x10C84 */
/* 0x8ABAC */
int carTpages[8][8] =
{
	{ 30, 62, 27, 3, -1, -1, -1, -1 },
	{ 27, 6, 27, 67, -1, -1, -1, -1 },
	{ -1, 3, 4, 3, -1, -1, -1, -1 },
	{ 2, 3, 4, 5, -1, -1, -1, -1 },
	{ -1, -1, -1, -1, -1, -1, -1, -1 },
	{ 24, 62, 27, 4, -1, -1, -1, -1 },
	{ 11, 3, 4, 3, -1, -1, -1, -1 },
	{ 5, 2, 3, 2, -1, -1, -1, -1 },
};
/* 0x8B080 */
OVERMAP overlaidmaps[8] =
{
	{ 141, 80, 384, 256, 96, 0, 2812 },
	{ 83, 162, 384, 416, 156, 0, 2812 },
	{ 0, 0, 448, 352 },
	{ 324, 175, 192, 416, 78, 0, 2812 },
	{ 0 },
	{ 126, 93, 384, 224, 84, 0, 2812 },
	{ 141, 80, 384, 256, 96, 0, 2812 },
	{ 141, 80, 384, 256, 96, 0, 2812 },
};
/* 0x8B140 */
SXYPAIR MapSegmentPos[16] =
{
	{ 32, 0 }, { 40, 0 }, { 48, 0 }, { 56, 0 },
	{ 32, 32 }, { 40, 32 }, { 48, 32 }, { 56, 32 },
	{ 32, 64 }, { 40, 64 }, { 48, 64 }, { 56, 64 },
	{ 32, 96 }, { 40, 96 }, { 48, 96 }, { 56, 96 },
};
/* 0x8B180-0x8B264: the bar colours, drawNBaseU/V and the compass tables are in overlay.c. */
short fullscreen_map_angles[8] = { 2048, 1900, 2048, 1900, 0, 700 };	/* 0x8B268 */
int ptab[16] = { 255, 240, 170, 120, 80, 55, 38, 23, 13, 10 };	/* 0x8B278 */
int ptab2[PTAB2_SIZE] = { 255, 255, 240, 170, 120, 80, 55, 38, 23, 13, 10 };	/* 0x8B2B8 */
/* Never referenced; DrawOverheadMap reads the first word as ptab2[12]. */
static int overmap_unused_8B2E8[16] = { 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 7, 10, 12, 14 };	/* 0x8B2E8 */
/* Never read (load_civ_palettes is empty); the strings are at 0x96D64-0x96D9C. */
/* 0x8B328 */
static char *overmap_unused_8B328[8] =
{
	"MIAMI", "FRISCO", "IVIEW", "LA", "FLAT", "NEWYORK", "TRAIN", "CREDITS"
};
unsigned char map_blip_grey[4] = { 64, 64, 64 };	/* 0x96D1C */
static int overmap_unused_96D20 = 0x00FFFFFF;	/* 0x96D20 */
int x_map;	/* 0x96D24 */
int y_map;	/* 0x96D28 */
int w_map = 448;	/* 0x96D2C */
int h_map = 352;	/* 0x96D30 */
unsigned char tile_size = MAP_TILE_SIZE;	/* 0x96D34 */
/* NOTE: 0x96D50 is never read; it lies between the InitOverlays strings (overlay.c) and
   flashtimer, the owner is a guess (it may belong to overlay.c). */
static int overmap_unused_96D50 = 0x00B6003C;	/* 0x96D50 */
int flashtimer;	/* 0x96D54 */
/* overheadMapScale (0x96D58) is in mission/mission.c. */
int mapTileSize;	/* 0x96D5C */
static int overmap_unused_96D60;	/* 0x96D60 */
int map_dot_flash;	/* 0x975B0 */
/* NOTE: 0x975B4-0x975C8 are never read; they lie between map_dot_flash and
   first_paletised_page (draw.c), the owner is a guess. */
static int overmap_unused_975B4[6];	/* 0x975B4 */
int old_x_mod;	/* 0x975D0 */
int old_y_mod;	/* 0x975D4 */
int tilehnum;	/* 0x975D8 */
char *MapBitMaps;	/* 0x975F8 */
char MapBuffer[520];	/* 0xBE790 */
unsigned char maptile[4][4];	/* 0xBEEAC */

// [A]
// NOTE: DrawOverheadMap reads ptab2[12] on the first frame of the flash, one past the end
// of the table; the original gets the word that follows it.
static int FlashValue(int i)
{
	if (i < PTAB2_SIZE)
		return ptab2[i];

	return overmap_unused_8B2E8[i - PTAB2_SIZE];
}

// [A]
// The RotTrans of the map drawing: m * v >> 12 + m->t, the GTE MAC1-3 result (sf 1) that RotTrans
// stores. Integer as the GTE, but on a matrix of its own: the drawing does not load the step's
// GTE (docs/psx_render.md).
static void MapRotTrans(IMATRIX *m, SVECTOR *v, IVECTOR *out)
{
	long long mac[3];
	int i;

	for (i = 0; i < 3; i++)
		mac[i] = ((long long)m->t[i] << 12) + (long long)m->m[i][0] * v->vx + (long long)m->m[i][1] * v->vy + (long long)m->m[i][2] * v->vz;

	out->vx = (int)(mac[0] >> 12);
	out->vy = (int)(mac[1] >> 12);
	out->vz = (int)(mac[2] >> 12);
}

// [A]
// MapRotTrans of the point x, y (z 0) without the truncation to whole pixels: the x, y of the result
// between them.
static void MapRotTransF(IMATRIX *m, float x, float y, float *out)
{
	int i;

	for (i = 0; i < 2; i++)
		out[i] = (float)m->t[i] + ((float)m->m[i][0] * x + (float)m->m[i][1] * y) / 4096.0f;
}

// [A]
// A D2_VERT at x, y with a colour and u, v.
static void MapVert(D2_VERT *v, int x, int y, int r, int g, int b, int u, int tv)
{
	v->x = (short)x;
	v->y = (short)y;
	v->u = (unsigned char)u;
	v->v = (unsigned char)tv;
	v->r = (unsigned char)r;
	v->g = (unsigned char)g;
	v->b = (unsigned char)b;
	v->pad = 0;
}

// [A]
// The 4 corners of light_texture (a blip) on the rectangle x0, y0 .. x1, y1.
static void MapBlipQuad(D2_VERT *v, int x0, int y0, int x1, int y1, char *colour)
{
	MapVert(&v[0], x0, y0, (unsigned char)colour[0], (unsigned char)colour[1], (unsigned char)colour[2], light_texture.coords.u0, light_texture.coords.v0);
	MapVert(&v[1], x1, y0, 0, 0, 0, light_texture.coords.u1, light_texture.coords.v1);
	MapVert(&v[2], x0, y1, 0, 0, 0, light_texture.coords.u2, light_texture.coords.v2);
	MapVert(&v[3], x1, y1, 0, 0, 0, light_texture.coords.u3, light_texture.coords.v3);
}

// [A]
// The 4 bit texels of the map tile x, y as LoadMapTile unpacks it (MapBuffer: 32 rows of 16
// bytes), the dummy tile outside the map.
static void UnpackMapTile(int x, int y)
{
	int idx, i;

	idx = x + y * tilehnum;

	if (MapBitMaps != NULL && idx < overlaidmaps[GameLevel].toptile && idx >= 0 &&
		(GameLevel == 3 || x * 32 < overlaidmaps[GameLevel].width) && x * 32 >= 0)
	{
		UnpackRNC(MapBitMaps + ((short *)MapBitMaps)[idx], MapBuffer);
	}
	else
	{
		for (i = 0; i < MAP_TILE_BYTES; i++)
			MapBuffer[i] = overlaidmaps[GameLevel].dummy;
	}
}

// [A]
// NOTE: [A] psx-pc: the full screen map as the PC draws it (the PC DrawFullscreenMap: the map
// bitmap in 256 x 256 texture pages) in place of the PSX one (every tile unpacked and loaded into
// map tile 0 before its polygon, each frame): the tiles of the map unpacked once, in the colours of
// MapClut, into the image slots of tset.c (GetPsxImage), slot (x * 32 / 256) + (y * 32 / 256) * 2 at
// u, v (x * 32) & 255, (y * 32) & 255. Made again when the level, its map data or the colours change.
void MakeFullscreenMapImage(void)
{
	static int made_level = -1;
	static char *made_bitmaps;
	static int made_tilehnum;
	static unsigned short made_colours[16];
	unsigned short colours[16];
	unsigned short *image;
	unsigned char *src;
	OVERMAP *map;
	int tiles_x, tiles_y;
	int x, y;
	int tx, ty;
	int slot;
	int u, v;

	memcpy(colours, GetClutData(MapClut), sizeof(colours));

	if (made_level == GameLevel && made_bitmaps == MapBitMaps && made_tilehnum == tilehnum &&
		memcmp(made_colours, colours, sizeof(colours)) == 0)
		return;

	made_level = GameLevel;
	made_bitmaps = MapBitMaps;
	made_tilehnum = tilehnum;
	memcpy(made_colours, colours, sizeof(colours));

	map = &overlaidmaps[GameLevel];
	tiles_x = map->width >> 5;
	tiles_y = map->height >> 5;

	for (slot = 0; slot < PSX_IMAGE_COUNT; slot++)
		memset(GetPsxImage(slot), 0, PSX_IMAGE_SIZE * PSX_IMAGE_SIZE * sizeof(unsigned short));

	for (x = 0; x < tiles_x; x++)
	{
		for (y = 0; y < tiles_y; y++)
		{
			slot = ((x * 32) >> 8) + ((y * 32) >> 8) * 2;

			if (slot >= PSX_IMAGE_COUNT)
				continue;

			UnpackMapTile(x, y);

			image = GetPsxImage(slot);
			src = (unsigned char *)MapBuffer;
			u = (x * 32) & 255;
			v = (y * 32) & 255;

			for (ty = 0; ty < 32; ty++)
			{
				for (tx = 0; tx < 32; tx++)
					image[(v + ty) * PSX_IMAGE_SIZE + u + tx] = colours[(src[ty * 16 + (tx >> 1)] >> ((tx & 1) * 4)) & 15];
			}
		}
	}

	for (slot = 0; slot < PSX_IMAGE_COUNT; slot++)
		PsxImageChanged(slot);
}

// [A]
// WorldToOverheadMapPositions between the whole pixels: xy gets the x, z of each map position (two
// floats a position), the world offsets divided by the scale without truncation, by the same
// matrix. The map marks drawn with them move and turn smoothly with the map (DrawOverheadMap).
void WorldToOverheadMapPositionsF(IVECTOR *pGlobalPosition, float *xy, int count, char inputRelative, int outputRelative)
{
	float scale;
	float m00, m02, m20, m22;
	float tx, tz;
	float vx, vz;
	int cs, sn;

	cs = RCOS(car_data[PlayerCar].direction);
	sn = RSIN(car_data[PlayerCar].direction);

	m00 = (float)((cs << 9) / 320);
	m02 = (float)((sn << 9) / 320);
	m20 = (float)-sn;
	m22 = (float)cs;

	tx = outputRelative ? 0.0f : 448.0f;
	tz = outputRelative ? 0.0f : 190.0f;

	scale = (float)overlaidmaps[GameLevel].scale;

	while (count-- != 0)
	{
		if (inputRelative)
		{
			vx = (float)pGlobalPosition->vx / scale;
			vz = (float)-pGlobalPosition->vz / scale;
		}
		else
		{
			vx = (float)(pGlobalPosition->vx - car_data[0].location.vx) / scale;
			vz = (float)(car_data[0].location.vz - pGlobalPosition->vz) / scale;
		}

		xy[0] = tx + (m00 * vx + m02 * vz) / 4096.0f;
		xy[1] = tz + (m20 * vx + m22 * vz) / 4096.0f;

		xy += 2;
		pGlobalPosition++;
	}
}

// [0x539C8] [D] [A]
// NOTE: [A] psx-pc: gte_SetRotMatrix / gte_SetTransMatrix and RotTrans are MapRotTrans on the
// matrix, the same integer result without loading the step's GTE.
void WorldToOverheadMapPositions(IVECTOR *pGlobalPosition, IVECTOR *pOverheadMapPosition,
	int count, char inputRelative, int outputRelative)
{
	int scale, cs, sn;
	IMATRIX tempMatrix;
	SVECTOR tempVector;

	cs = RCOS(car_data[PlayerCar].direction);
	sn = RSIN(car_data[PlayerCar].direction);

	tempMatrix.m[0][0] = (cs << 9) / 320;
	tempMatrix.m[0][1] = 0;
	tempMatrix.m[0][2] = (sn << 9) / 320;
	tempMatrix.m[1][0] = 0;
	tempMatrix.m[1][1] = ONE;
	tempMatrix.m[1][2] = 0;
	tempMatrix.m[2][0] = -sn;
	tempMatrix.m[2][1] = 0;
	tempMatrix.m[2][2] = cs;
	tempMatrix.t[1] = 0;

	if (outputRelative)
	{
		tempMatrix.t[0] = 0;
		tempMatrix.t[2] = 0;
	}
	else
	{
		tempMatrix.t[0] = 448;
		tempMatrix.t[2] = 190;
	}

	scale = overlaidmaps[GameLevel].scale;

	while (count-- != 0)
	{
		tempVector.vy = 0;

		if (inputRelative)
		{
			tempVector.vx = pGlobalPosition->vx / scale;
			tempVector.vz = -pGlobalPosition->vz / scale;
		}
		else
		{
			tempVector.vx = (pGlobalPosition->vx - car_data[0].location.vx) / scale;
			tempVector.vz = (car_data[0].location.vz - pGlobalPosition->vz) / scale;
		}

		MapRotTrans(&tempMatrix, &tempVector, pOverheadMapPosition++);
		pGlobalPosition++;
	}
#if 0 // the PSX code
	int scale, cs, sn;
	MATRIX tempMatrix;
	SVECTOR tempVector;
	long flag;

	cs = RCOS(car_data[PlayerCar].direction);
	sn = RSIN(car_data[PlayerCar].direction);

	tempMatrix.m[0][0] = (cs << 9) / 320;
	tempMatrix.m[0][1] = 0;
	tempMatrix.m[0][2] = (sn << 9) / 320;
	tempMatrix.m[1][0] = 0;
	tempMatrix.m[1][1] = ONE;
	tempMatrix.m[1][2] = 0;
	tempMatrix.m[2][0] = -sn;
	tempMatrix.m[2][1] = 0;
	tempMatrix.m[2][2] = cs;
	tempMatrix.t[1] = 0;

	if (outputRelative)
	{
		tempMatrix.t[0] = 0;
		tempMatrix.t[2] = 0;
	}
	else
	{
		tempMatrix.t[0] = 448;
		tempMatrix.t[2] = 190;
	}

	gte_SetRotMatrix(&tempMatrix);
	gte_SetTransMatrix(&tempMatrix);

	scale = overlaidmaps[GameLevel].scale;

	while (count-- != 0)
	{
		tempVector.vy = 0;

		if (inputRelative)
		{
			tempVector.vx = pGlobalPosition->vx / scale;
			tempVector.vz = -pGlobalPosition->vz / scale;
		}
		else
		{
			tempVector.vx = (pGlobalPosition->vx - car_data[0].location.vx) / scale;
			tempVector.vz = (car_data[0].location.vz - pGlobalPosition->vz) / scale;
		}

		RotTrans(&tempVector, pOverheadMapPosition++, &flag);
		pGlobalPosition++;
	}
#endif
}

// [0x54140] [D] [A]
// NOTE: [A] psx-pc: the CLUT goes to the texture store (LoadClutImage) instead of LoadImage.
void ProcessOverlayLump(char *lump_ptr, int lump_size)
{
	MapBitMaps = mallocptr;
	memcpy(mallocptr, lump_ptr, lump_size);
	mallocptr += lump_size;

	LoadClutImage(&mapclutpos, MapBitMaps + 0x148);
	MapClut = GetClut(mapclutpos.x, mapclutpos.y);
#if 0 // the PSX code
	MapBitMaps = mallocptr;
	memcpy(mallocptr, lump_ptr, lump_size);
	mallocptr += lump_size;

	LoadImage(&mapclutpos, (u_long *)(MapBitMaps + 0x148));
	MapClut = GetClut(mapclutpos.x, mapclutpos.y);
#endif
}

// [0x541C8] [D]
void InitOverheadMap(void)
{
	int i, j;
	int tpage;

	SetMapPos();

	w_map = overlaidmaps[GameLevel].width;
	h_map = overlaidmaps[GameLevel].height;
	tilehnum = w_map / MAP_TILE_SIZE;

	tpage = 0;

	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 4; j++)
		{
			maptile[j][i] = tpage;
			LoadMapTile(tpage++, (x_map >> 5) + j, (y_map >> 5) + i);
		}
	}

	old_x_mod = x_map & 0x1F;
	old_y_mod = y_map & 0x1F;
}

// [0x5474C] [D] [A]
// NOTE: [A] psx-pc: drawn through Glide (game/draw2d.c), point sampled as the PC draws its overhead map
// (DisplayOverlays sets grTexFilterMode around DisplayOverheadMap): the POLY_FT4s are D2_AddPoly, the
// POLY_F4 a D2_AddTile of the same rectangle, the off-screen POLY_FT3 a D2_AddDrawMode and the DR_AREAs
// D2_AddDrawArea (the screen rectangle, without
// the VRAM buffer offset), all at OT index 0. RotMatrixXYZ (only z is not 0) is the matrix of the
// rotation about z built here, gte_SetRotMatrix / gte_ldtr / RotTrans are MapRotTrans: the same
// integers without the step's GTE.
// NOTE: the flash table is read through FlashValue: the original reads ptab2[12].
// NOTE: [A] psx-pc: the map polygons are drawn at the mesh positions between the whole PSX pixels
// (MapRotTransF, D2_AddPolyF), so the map turns smoothly as the PC one (its overhead map is a quad
// rotated in floats); the PSX snaps each corner to a whole pixel and the map wobbles as it turns.
// The mesh is moved by the part of a map texel the player is past x_map, y_map, so the map scrolls
// smoothly too and keeps with the marks (WorldToOverheadMapPositionsF).
void DrawOverheadMap(void)
{
	int i, j;
	int x_mod, y_mod;
	int MeshWidth, MeshHeight;
	int tw, th;
	int intens;
	int tile;
	u_int colour;
	COP *cop;
	CIV_STATE *civ;
	IVECTOR translate;
	SVECTOR MapMesh[5][5];
	IVECTOR MapMeshO[5][5];
	MAPTEX MapTex[4];
	IMATRIX matrix;
	int angle;
	D2_VERT v[4];
	float MapMeshF[5][5][2];	/* [A] MapMeshO between the whole pixels */
	float xy[8];
	float frac_x, frac_y;		/* [A] the player past x_map, y_map, in map texels */

	translate = map_translate;

	SetMapPos();

	/* [A] as SetMapPos, without the truncation */
	frac_x = overlaidmaps[GameLevel].x_offset + (float)car_data[PlayerCar].location.vz / overlaidmaps[GameLevel].scale - x_map;
	frac_y = overlaidmaps[GameLevel].y_offset + (float)car_data[PlayerCar].location.vx / overlaidmaps[GameLevel].scale - y_map;

	x_mod = x_map & 0x1F;
	y_mod = y_map & 0x1F;

	D2_SetPointSampled(1);	/* [A] psx-pc: as the PC overhead map */

	draw_box();

	if (player_position_known > 0 && FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
	{
		FlashOverheadMap(ptab[CameraCnt & 0xF], 0, ptab[(CameraCnt + 8) & 0xF]);

		if (player_position_known == 1)
			alarmShakeCounter = MAP_ALARM_SHAKE;
	}
	else
	{
		if (player_position_known == -1 && flashtimer == 0 && FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
			flashtimer = MAP_FLASH_FRAMES;

		if (flashtimer != 0)
		{
			flashtimer--;
			i = MAP_FLASH_FRAMES - 1 - flashtimer;

			intens = (FlashValue(i / 4) + FlashValue((i + 1) / 4) + FlashValue((i + 2) / 4) + FlashValue((i + 3) / 4)) / 4;

			FlashOverheadMap(intens, intens, intens);
		}
	}

	/* DR_AREA: the whole screen (0, 0 or 256 of the VRAM buffer, 512 x 240) */
	D2_AddDrawArea(0, 0, 0, 512, 240);
	D2_End();

	map_dot_flash = (map_dot_flash + 1) & 0xFF;

	// cop blips; a cop chasing the player flashes
	for (cop = cop_data; cop < &cop_data[MAX_COPS]; cop++)
	{
		if (cop->active == 0)
			continue;

		// NOTE: IDA shows this as felonyData.reoccurrenceDelay[20 * id + 3]; the address is civilian_ai_data[id - 1].
		civ = &civilian_ai_data[cop->pCarData->id - 1];
		colour = 0xFFFFFF;

		if (civ->ctrlState == 4 && ((map_dot_flash + 3 * civ->IsCopCar) & 4) == 0)
			colour = 0;

		DrawMapDot((IVECTOR *)cop->pCarData->where.t, colour);
	}

	DrawMapDot((IVECTOR *)car_data[0].where.t, 0xFFFFFF);
	DrawTargetBlip((IVECTOR *)car_data[0].where.t, 1, (char *)map_blip_grey, 2, 0, 0x40);

	for (cop = cop_data; cop < &cop_data[MAX_COPS]; cop++)
	{
		if (cop->active != 0 && cop->dying == 0)
			DrawSightCone(&copSightData, (IVECTOR *)cop->pCarData->where.t, cop->pCarData->direction);
	}

	DrawCompass();

	if (mission_target_set != 0 && mission.target_mode != 2)
	{
		if (showMissionTarget == 1)
			DrawOverheadTarget(&mission_target_pos);

		DrawOverheadTargets(&mission);
	}

	// stream the 4x4 tile window
	if (x_mod < 16 && old_x_mod > 16)
	{
		for (i = 0; i < 4; i++)
		{
			tile = maptile[0][i];
			maptile[0][i] = maptile[1][i];
			maptile[1][i] = maptile[2][i];
			maptile[2][i] = maptile[3][i];
			maptile[3][i] = tile;

			LoadMapTile(tile, (x_map >> 5) + 3, (y_map >> 5) + i);
		}
	}

	if (x_mod > 16 && old_x_mod < 16)
	{
		for (i = 0; i < 4; i++)
		{
			tile = maptile[3][i];
			maptile[3][i] = maptile[2][i];
			maptile[2][i] = maptile[1][i];
			maptile[1][i] = maptile[0][i];
			maptile[0][i] = tile;

			LoadMapTile(tile, x_map >> 5, (y_map >> 5) + i);
		}
	}

	if (y_mod < 16 && old_y_mod > 16)
	{
		for (i = 0; i < 4; i++)
		{
			tile = maptile[i][0];
			maptile[i][0] = maptile[i][1];
			maptile[i][1] = maptile[i][2];
			maptile[i][2] = maptile[i][3];
			maptile[i][3] = tile;

			LoadMapTile(tile, (x_map >> 5) + i, (y_map >> 5) + 3);
		}
	}

	if (y_mod > 16 && old_y_mod < 16)
	{
		for (i = 0; i < 4; i++)
		{
			tile = maptile[i][3];
			maptile[i][3] = maptile[i][2];
			maptile[i][2] = maptile[i][1];
			maptile[i][1] = maptile[i][0];
			maptile[i][0] = tile;

			LoadMapTile(tile, (x_map >> 5) + i, y_map >> 5);
		}
	}

	old_x_mod = x_mod;
	old_y_mod = y_mod;

	MeshWidth = x_mod ? 4 : 3;
	MeshHeight = y_mod ? 4 : 3;

	for (i = 0; i < 5; i++)
	{
		MapMesh[0][i].vx = -48;
		MapMesh[1][i].vx = -x_mod - 16;
		MapMesh[2][i].vx = 16 - x_mod;
		MapMesh[3][i].vx = 48 - x_mod;
		MapMesh[4][i].vx = 48;

		MapMesh[i][0].vy = -48;
		MapMesh[i][1].vy = -y_mod - 16;
		MapMesh[i][2].vy = 16 - y_mod;
		MapMesh[i][3].vy = 48 - y_mod;
		MapMesh[i][4].vy = 48;
	}

	/* NOTE: [A] vz is not set by the PSX (the stack as it is); its result (vz) is not used, it is 0 here */
	for (i = 0; i < 5; i++)
		for (j = 0; j < 5; j++)
			MapMesh[i][j].vz = 0;

	MapTex[0].u = x_mod;
	MapTex[0].w = tile_size - x_mod;
	MapTex[0].v = y_mod;
	MapTex[0].h = tile_size - y_mod;

	MapTex[1].u = 0;
	MapTex[1].w = tile_size;
	MapTex[1].v = 0;
	MapTex[1].h = tile_size;

	MapTex[2].u = 0;
	MapTex[2].w = tile_size;
	MapTex[2].v = 0;
	MapTex[2].h = tile_size;

	MapTex[3].u = 0;
	MapTex[3].w = x_mod;
	MapTex[3].v = 0;
	MapTex[3].h = y_mod;

	/* RotMatrixXYZ of the rotation (0, 0, (3072 - direction) & 0xFFF): the rotation about z */
	angle = (3072 - car_data[PlayerCar].direction) & 0xFFF;
	matrix.m[0][0] = rcossin_tbl[angle * 2 + 1];
	matrix.m[0][1] = -rcossin_tbl[angle * 2];
	matrix.m[0][2] = 0;
	matrix.m[1][0] = rcossin_tbl[angle * 2];
	matrix.m[1][1] = rcossin_tbl[angle * 2 + 1];
	matrix.m[1][2] = 0;
	matrix.m[2][0] = 0;
	matrix.m[2][1] = 0;
	matrix.m[2][2] = 4096;

	matrix.m[0][0] = (matrix.m[0][0] * 3) >> 1;
	matrix.m[0][1] = (matrix.m[0][1] * 3) >> 1;
	matrix.m[0][2] = (matrix.m[0][2] * 3) >> 1;

	/* gte_SetRotMatrix(&matrix), gte_ldtr(translate) */
	matrix.t[0] = translate.vx;
	matrix.t[1] = translate.vy;
	matrix.t[2] = translate.vz;

	for (i = 0; i <= MeshWidth; i++)
	{
		for (j = 0; j <= MeshHeight; j++)
		{
			MapRotTrans(&matrix, &MapMesh[i][j], &MapMeshO[i][j]);
			MapRotTransF(&matrix, MapMesh[i][j].vx - frac_x, MapMesh[i][j].vy - frac_y, MapMeshF[i][j]);
		}
	}

	for (i = 0; i < MeshHeight; i++)
	{
		for (j = 0; j < MeshWidth; j++)
		{
			tile = maptile[j][i];

			if (MapSegmentPos[tile].x == 56)
				tw = MapTex[j].w - 1;
			else
				tw = MapTex[j].w;

			if (MapSegmentPos[tile].y == 96)
				th = MapTex[i].h - 1;
			else
				th = MapTex[i].h;

			intens = gNight ? 50 : 100;

			MapVert(&v[0], MapMeshO[j][i].vx, MapMeshO[j][i].vy, intens, intens, intens,
				MapTex[j].u + MapSegmentPos[tile].x * 4, MapTex[i].v + MapSegmentPos[tile].y);
			MapVert(&v[1], MapMeshO[j + 1][i].vx, MapMeshO[j + 1][i].vy, intens, intens, intens,
				MapTex[j].u + MapSegmentPos[tile].x * 4 + tw, MapTex[i].v + MapSegmentPos[tile].y);
			MapVert(&v[2], MapMeshO[j][i + 1].vx, MapMeshO[j][i + 1].vy, intens, intens, intens,
				MapTex[j].u + MapSegmentPos[tile].x * 4, MapTex[i].v + MapSegmentPos[tile].y + th);
			MapVert(&v[3], MapMeshO[j + 1][i + 1].vx, MapMeshO[j + 1][i + 1].vy, intens, intens, intens,
				MapTex[j].u + MapSegmentPos[tile].x * 4 + tw, MapTex[i].v + MapSegmentPos[tile].y + th);

			xy[0] = MapMeshF[j][i][0];
			xy[1] = MapMeshF[j][i][1];
			xy[2] = MapMeshF[j + 1][i][0];
			xy[3] = MapMeshF[j + 1][i][1];
			xy[4] = MapMeshF[j][i + 1][0];
			xy[5] = MapMeshF[j][i + 1][1];
			xy[6] = MapMeshF[j + 1][i + 1][0];
			xy[7] = MapMeshF[j + 1][i + 1][1];

			D2_AddPolyF(0, 4, D2_TEXTURED | D2_SEMITRANS, texture_pages[icon_tpage], MapClut, v, xy);
		}
	}

	D2_AddTile(0, D2_SEMITRANS, 400, 160, 96, 60, D2_RGB(60, 60, 60));	/* the POLY_F4 400,160 .. 496,220 */

	D2_AddDrawMode(0, 0);	/* the off-screen POLY_FT3, tpage 0 */

	/* DR_AREA: the map box (400, 160 or 416 of the VRAM buffer, 96 x 60) */
	D2_AddDrawArea(0, 400, 160, 96, 60);
	D2_End();

	D2_SetPointSampled(0);
#if 0 // the PSX code
	int i, j;
	int x_mod, y_mod;
	int MeshWidth, MeshHeight;
	int tw, th;
	int intens;
	int tile;
	u_int colour;
	long flag;
	COP *cop;
	CIV_STATE *civ;
	POLY_FT4 *spt;
	POLY_F4 *sptb;
	POLY_FT3 *null;
	DR_AREA *drarea;
	RECT16 r;
	VECTOR translate;
	SVECTOR MapMesh[5][5];
	VECTOR MapMeshO[5][5];
	MAPTEX MapTex[4];
	MATRIX matrix;
	SVECTOR rotation;

	translate = map_translate;

	SetMapPos();

	x_mod = x_map & 0x1F;
	y_mod = y_map & 0x1F;

	draw_box();

	if (player_position_known > 0 && FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
	{
		FlashOverheadMap(ptab[CameraCnt & 0xF], 0, ptab[(CameraCnt + 8) & 0xF]);

		if (player_position_known == 1)
			alarmShakeCounter = MAP_ALARM_SHAKE;
	}
	else
	{
		if (player_position_known == -1 && flashtimer == 0 && FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
			flashtimer = MAP_FLASH_FRAMES;

		if (flashtimer != 0)
		{
			flashtimer--;
			i = MAP_FLASH_FRAMES - 1 - flashtimer;

			intens = (FlashValue(i / 4) + FlashValue((i + 1) / 4) + FlashValue((i + 2) / 4) + FlashValue((i + 3) / 4)) / 4;

			FlashOverheadMap(intens, intens, intens);
		}
	}

	r.x = 0;
	r.y = (FrameCnt & 1) ? 256 : 0;
	r.w = 512;
	r.h = 240;

	drarea = (DR_AREA *)current->primptr;
	SetDrawArea(drarea, &r);
	addPrim(current->ot, drarea);
	current->primptr += sizeof(DR_AREA);

	map_dot_flash = (map_dot_flash + 1) & 0xFF;

	// cop blips; a cop chasing the player flashes
	for (cop = cop_data; cop < &cop_data[MAX_COPS]; cop++)
	{
		if (cop->active == 0)
			continue;

		// NOTE: IDA shows this as felonyData.reoccurrenceDelay[20 * id + 3]; the address is civilian_ai_data[id - 1].
		civ = &civilian_ai_data[cop->pCarData->id - 1];
		colour = 0xFFFFFF;

		if (civ->ctrlState == 4 && ((map_dot_flash + 3 * civ->IsCopCar) & 4) == 0)
			colour = 0;

		DrawMapDot((VECTOR *)cop->pCarData->where.t, colour);
	}

	DrawMapDot((VECTOR *)car_data[0].where.t, 0xFFFFFF);
	DrawTargetBlip((VECTOR *)car_data[0].where.t, 1, (char *)map_blip_grey, 2, 0, 0x40);

	for (cop = cop_data; cop < &cop_data[MAX_COPS]; cop++)
	{
		if (cop->active != 0 && cop->dying == 0)
			DrawSightCone(&copSightData, (VECTOR *)cop->pCarData->where.t, cop->pCarData->direction);
	}

	DrawCompass();

	if (mission_target_set != 0 && mission.target_mode != 2)
	{
		if (showMissionTarget == 1)
			DrawOverheadTarget(&mission_target_pos);

		DrawOverheadTargets(&mission);
	}

	// stream the 4x4 tile window
	if (x_mod < 16 && old_x_mod > 16)
	{
		for (i = 0; i < 4; i++)
		{
			tile = maptile[0][i];
			maptile[0][i] = maptile[1][i];
			maptile[1][i] = maptile[2][i];
			maptile[2][i] = maptile[3][i];
			maptile[3][i] = tile;

			LoadMapTile(tile, (x_map >> 5) + 3, (y_map >> 5) + i);
		}
	}

	if (x_mod > 16 && old_x_mod < 16)
	{
		for (i = 0; i < 4; i++)
		{
			tile = maptile[3][i];
			maptile[3][i] = maptile[2][i];
			maptile[2][i] = maptile[1][i];
			maptile[1][i] = maptile[0][i];
			maptile[0][i] = tile;

			LoadMapTile(tile, x_map >> 5, (y_map >> 5) + i);
		}
	}

	if (y_mod < 16 && old_y_mod > 16)
	{
		for (i = 0; i < 4; i++)
		{
			tile = maptile[i][0];
			maptile[i][0] = maptile[i][1];
			maptile[i][1] = maptile[i][2];
			maptile[i][2] = maptile[i][3];
			maptile[i][3] = tile;

			LoadMapTile(tile, (x_map >> 5) + i, (y_map >> 5) + 3);
		}
	}

	if (y_mod > 16 && old_y_mod < 16)
	{
		for (i = 0; i < 4; i++)
		{
			tile = maptile[i][3];
			maptile[i][3] = maptile[i][2];
			maptile[i][2] = maptile[i][1];
			maptile[i][1] = maptile[i][0];
			maptile[i][0] = tile;

			LoadMapTile(tile, (x_map >> 5) + i, y_map >> 5);
		}
	}

	old_x_mod = x_mod;
	old_y_mod = y_mod;

	MeshWidth = x_mod ? 4 : 3;
	MeshHeight = y_mod ? 4 : 3;

	for (i = 0; i < 5; i++)
	{
		MapMesh[0][i].vx = -48;
		MapMesh[1][i].vx = -x_mod - 16;
		MapMesh[2][i].vx = 16 - x_mod;
		MapMesh[3][i].vx = 48 - x_mod;
		MapMesh[4][i].vx = 48;

		MapMesh[i][0].vy = -48;
		MapMesh[i][1].vy = -y_mod - 16;
		MapMesh[i][2].vy = 16 - y_mod;
		MapMesh[i][3].vy = 48 - y_mod;
		MapMesh[i][4].vy = 48;
	}

	MapTex[0].u = x_mod;
	MapTex[0].w = tile_size - x_mod;
	MapTex[0].v = y_mod;
	MapTex[0].h = tile_size - y_mod;

	MapTex[1].u = 0;
	MapTex[1].w = tile_size;
	MapTex[1].v = 0;
	MapTex[1].h = tile_size;

	MapTex[2].u = 0;
	MapTex[2].w = tile_size;
	MapTex[2].v = 0;
	MapTex[2].h = tile_size;

	MapTex[3].u = 0;
	MapTex[3].w = x_mod;
	MapTex[3].v = 0;
	MapTex[3].h = y_mod;

	rotation.vx = 0;
	rotation.vy = 0;
	rotation.vz = (3072 - car_data[PlayerCar].direction) & 0xFFF;

	RotMatrixXYZ(&matrix, &rotation);

	matrix.m[0][0] = (matrix.m[0][0] * 3) >> 1;
	matrix.m[0][1] = (matrix.m[0][1] * 3) >> 1;
	matrix.m[0][2] = (matrix.m[0][2] * 3) >> 1;

	gte_SetRotMatrix(&matrix);
	gte_ldtr(translate.vx, translate.vy, translate.vz);

	for (i = 0; i <= MeshWidth; i++)
	{
		for (j = 0; j <= MeshHeight; j++)
			RotTrans(&MapMesh[i][j], &MapMeshO[i][j], &flag);
	}

	for (i = 0; i < MeshHeight; i++)
	{
		for (j = 0; j < MeshWidth; j++)
		{
			tile = maptile[j][i];

			if (MapSegmentPos[tile].x == 56)
				tw = MapTex[j].w - 1;
			else
				tw = MapTex[j].w;

			if (MapSegmentPos[tile].y == 96)
				th = MapTex[i].h - 1;
			else
				th = MapTex[i].h;

			spt = (POLY_FT4 *)current->primptr;

			setPolyFT4(spt);
			setSemiTrans(spt, 1);

			intens = gNight ? 50 : 100;
			spt->r0 = intens;
			spt->g0 = intens;
			spt->b0 = intens;

			spt->x0 = MapMeshO[j][i].vx;
			spt->y0 = MapMeshO[j][i].vy;
			spt->x1 = MapMeshO[j + 1][i].vx;
			spt->y1 = MapMeshO[j + 1][i].vy;
			spt->x2 = MapMeshO[j][i + 1].vx;
			spt->y2 = MapMeshO[j][i + 1].vy;
			spt->x3 = MapMeshO[j + 1][i + 1].vx;
			spt->y3 = MapMeshO[j + 1][i + 1].vy;

			spt->clut = MapClut;
			spt->tpage = texture_pages[icon_tpage];

			spt->u0 = MapTex[j].u + MapSegmentPos[tile].x * 4;
			spt->v0 = MapTex[i].v + MapSegmentPos[tile].y;
			spt->u1 = MapTex[j].u + MapSegmentPos[tile].x * 4 + tw;
			spt->v1 = MapTex[i].v + MapSegmentPos[tile].y;
			spt->u2 = MapTex[j].u + MapSegmentPos[tile].x * 4;
			spt->v2 = MapTex[i].v + MapSegmentPos[tile].y + th;
			spt->u3 = MapTex[j].u + MapSegmentPos[tile].x * 4 + tw;
			spt->v3 = MapTex[i].v + MapSegmentPos[tile].y + th;

			addPrim(current->ot, spt);
			current->primptr += sizeof(POLY_FT4);
		}
	}

	sptb = (POLY_F4 *)current->primptr;

	setPolyF4(sptb);
	setSemiTrans(sptb, 1);

	sptb->r0 = 60;
	sptb->g0 = 60;
	sptb->b0 = 60;

	setXY4(sptb, 400, 160, 496, 160, 400, 220, 496, 220);

	addPrim(current->ot, sptb);

	// NOTE: the original reserves 40 bytes (a POLY_FT4) for this POLY_F4.
	current->primptr += sizeof(POLY_FT4);

	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);

	null->x0 = -1;
	null->y0 = -1;
	null->x1 = -1;
	null->y1 = -1;
	null->x2 = -1;
	null->y2 = -1;
	null->tpage = 0;

	addPrim(current->ot, null);
	current->primptr += sizeof(POLY_FT3);

	r.x = 400;
	r.y = (FrameCnt & 1) ? 416 : 160;
	r.w = 96;
	r.h = 60;

	drarea = (DR_AREA *)current->primptr;
	SetDrawArea(drarea, &r);
	addPrim(current->ot, drarea);
	current->primptr += sizeof(DR_AREA);
#endif
}

// [0x55820] [D]
void DrawCopIndicators(void)
{
	int i;
	int dx, dz;
	int cs, sn;
	int p, q;
	CIV_STATE *civ;
	CAR_DATA *cp;

	cs = RCOS(car_data[0].direction);
	sn = RSIN(car_data[0].direction);

	for (i = 0; i < 22; i++)
	{
		civ = &civilian_ai_data[i];

		if (civ->ctrlState == 0)
			continue;

		cp = &car_data[i + 1];

		if (civ->IsCopCar == 0)
			continue;

		dx = cp->where.t[0] - car_data[0].where.t[0];
		dz = cp->where.t[2] - car_data[0].where.t[2];

		p = (((dx * cs - dz * sn + 2048) >> 12) * 3) / 4;
		q = -((dx * sn + dz * cs + 2048) >> 12);

		if (ABS(p) < q && civ->ctrlState == 4)
			CopIndicator((p * 266) / q + 256, 0x3FFF0 / (q / 8 + 600));
	}
}

// [0x55A20] [D] [A]
// NOTE: [A] psx-pc: the POLY_G3s are D2_AddPoly, the DR_TPAGE a D2_AddDrawMode, at OT index 0 (Glide,
// game/draw2d.c); drawn between the whole pixels (WorldToOverheadMapPositionsF, D2_AddPolyF), as the
// map.
void DrawSightCone(COP_SIGHT_DATA *pCopSightData, IVECTOR *pPosition, int direction)
{
	int angle;
	int dir;
	int temp;
	int frontViewAngle;
	int frontViewDistance;
	int surroundViewDistance;
	IVECTOR *pVertex;
	IVECTOR *pNextVertex;
	IVECTOR vertex[9];
	D2_VERT v[3];
	float vf[9][2];		/* [A] */
	float xy[6];
	int i;

	frontViewAngle = pCopSightData->frontViewAngle;
	frontViewDistance = pCopSightData->frontViewDistance;
	surroundViewDistance = pCopSightData->surroundViewDistance;

	vertex[0].vx = pPosition->vx;
	vertex[0].vz = pPosition->vz;

	pVertex = vertex + 1;
	angle = 0;

	do
	{
		if (angle <= frontViewAngle || angle >= 4096 - frontViewAngle)
			temp = frontViewDistance;
		else
			temp = surroundViewDistance;

		dir = angle + direction;

		pVertex->vx = vertex[0].vx + FIXEDH(RSIN(dir) * temp + 2048);
		pVertex->vz = vertex[0].vz + FIXEDH(RCOS(dir) * temp + 2048);
		pVertex++;

		angle += 512;
	} while (angle < 4096);

	WorldToOverheadMapPositionsF(vertex, vf[0], 9, 0, 0);	/* [A] before the integer result replaces vertex */
	WorldToOverheadMapPositions(vertex, vertex, 9, 0, 0);

	for (pVertex = vertex + 1; pVertex < &vertex[9]; pVertex++)
	{
		pNextVertex = pVertex + 1;

		if (pNextVertex > &vertex[8])
			pNextVertex = vertex + 1;

		MapVert(&v[0], vertex[0].vx, vertex[0].vz, 96, 96, 96, 0, 0);
		MapVert(&v[1], pVertex->vx, pVertex->vz, 0, 0, 0, 0, 0);
		MapVert(&v[2], pNextVertex->vx, pNextVertex->vz, 0, 0, 0, 0, 0);

		i = (int)(pVertex - vertex);
		xy[0] = vf[0][0];
		xy[1] = vf[0][1];
		xy[2] = vf[i][0];
		xy[3] = vf[i][1];
		xy[4] = vf[pNextVertex - vertex][0];
		xy[5] = vf[pNextVertex - vertex][1];
		D2_AddPolyF(0, 3, D2_GOURAUD | D2_SEMITRANS, 0, 0, v, xy);
	}

	D2_AddDrawMode(0, 0x20);	/* setDrawTPage(tpage, 1, 1, 0x20) */
	D2_End();
#if 0 // the PSX code
	int angle;
	int dir;
	int temp;
	int frontViewAngle;
	int frontViewDistance;
	int surroundViewDistance;
	OTTYPE *ot;
	VECTOR *pVertex;
	VECTOR *pNextVertex;
	POLY_G3 *poly;
	DR_TPAGE *tpage;
	VECTOR vertex[9];

	frontViewAngle = pCopSightData->frontViewAngle;
	frontViewDistance = pCopSightData->frontViewDistance;
	surroundViewDistance = pCopSightData->surroundViewDistance;

	vertex[0].vx = pPosition->vx;
	vertex[0].vz = pPosition->vz;

	pVertex = vertex + 1;
	angle = 0;

	do
	{
		if (angle <= frontViewAngle || angle >= 4096 - frontViewAngle)
			temp = frontViewDistance;
		else
			temp = surroundViewDistance;

		dir = angle + direction;

		pVertex->vx = vertex[0].vx + FIXEDH(RSIN(dir) * temp + 2048);
		pVertex->vz = vertex[0].vz + FIXEDH(RCOS(dir) * temp + 2048);
		pVertex++;

		angle += 512;
	} while (angle < 4096);

	WorldToOverheadMapPositions(vertex, vertex, 9, 0, 0);

	ot = current->ot;

	for (pVertex = vertex + 1; pVertex < &vertex[9]; pVertex++)
	{
		pNextVertex = pVertex + 1;

		if (pNextVertex > &vertex[8])
			pNextVertex = vertex + 1;

		poly = (POLY_G3 *)current->primptr;

		setPolyG3(poly);
		setSemiTrans(poly, 1);

		poly->x0 = vertex[0].vx;
		poly->y0 = vertex[0].vz;
		poly->x1 = pVertex->vx;
		poly->y1 = pVertex->vz;
		poly->x2 = pNextVertex->vx;
		poly->y2 = pNextVertex->vz;

		poly->r0 = 96;
		poly->g0 = 96;
		poly->b0 = 96;
		poly->r1 = 0;
		poly->g1 = 0;
		poly->b1 = 0;
		poly->r2 = 0;
		poly->g2 = 0;
		poly->b2 = 0;

		addPrim(ot, poly);
		current->primptr += sizeof(POLY_G3);
	}

	tpage = (DR_TPAGE *)current->primptr;
	setDrawTPage(tpage, 1, 1, 0x20);
	addPrim(ot, tpage);
	current->primptr += sizeof(DR_TPAGE);
#endif
}

// [0x56278] [D] [A]
// NOTE: [A] psx-pc: the tile goes to the texture store (LoadTPageImage) instead of LoadImage; DrawSync
// left out.
void LoadMapTile(int tpage, int x, int y)
{
	int idx, i;
	RECT16 rect;

	rect.x = MapRect.x + MapSegmentPos[tpage].x;
	rect.y = MapRect.y + MapSegmentPos[tpage].y;
	rect.w = 8;
	rect.h = 32;

	idx = x + y * tilehnum;

	/* NOTE: [A] without an overlay lump (MapBitMaps NULL) the PSX unpacks from low RAM; the PC
	   takes the dummy tile instead of crashing */
	if (MapBitMaps != NULL && idx < overlaidmaps[GameLevel].toptile && idx >= 0 &&
		(GameLevel == 3 || x * 32 < overlaidmaps[GameLevel].width) && x * 32 >= 0)
	{
		mapTileSize = UnpackRNC(MapBitMaps + ((short *)MapBitMaps)[idx], MapBuffer);
	}
	else
	{
		for (i = 0; i < MAP_TILE_BYTES; i++)
			MapBuffer[i] = overlaidmaps[GameLevel].dummy;
	}

	LoadTPageImage(&rect, MapBuffer);
#if 0 // the PSX code
	int idx, i;
	RECT16 rect;

	rect.x = MapRect.x + MapSegmentPos[tpage].x;
	rect.y = MapRect.y + MapSegmentPos[tpage].y;
	rect.w = 8;
	rect.h = 32;

	idx = x + y * tilehnum;

	if (idx < overlaidmaps[GameLevel].toptile && idx >= 0 &&
		(GameLevel == 3 || x * 32 < overlaidmaps[GameLevel].width) && x * 32 >= 0)
	{
		mapTileSize = UnpackRNC((unsigned char *)(MapBitMaps + ((short *)MapBitMaps)[idx]), (unsigned char *)MapBuffer);
	}
	else
	{
		for (i = 0; i < MAP_TILE_BYTES; i++)
			MapBuffer[i] = overlaidmaps[GameLevel].dummy;
	}

	LoadImage(&rect, (u_long *)MapBuffer);
	DrawSync(0);
#endif
}

// [0x563CC] [D]
void SetMapPos(void)
{
	OVERMAP *map;

	map = &overlaidmaps[GameLevel];

	x_map = map->x_offset + car_data[PlayerCar].location.vz / map->scale;
	y_map = map->y_offset + car_data[PlayerCar].location.vx / map->scale;
}

// [0x564A4] [D] [A]
// NOTE: [A] psx-pc: the LINE_F4 and LINE_F2 are D2_AddLine at OT index 1 (Glide, game/draw2d.c).
void draw_box(void)
{
	D2_VERT v[4];

	MapVert(&v[0], 399, 159, 0, 0, 128, 0, 0);
	MapVert(&v[1], 496, 159, 0, 0, 128, 0, 0);
	MapVert(&v[2], 496, 220, 0, 0, 128, 0, 0);
	MapVert(&v[3], 399, 220, 0, 0, 128, 0, 0);

	/* the LINE_F4, its segments added last first so they are drawn in its order */
	D2_AddLine(1, 0, &v[2], &v[3]);
	D2_AddLine(1, 0, &v[1], &v[2]);
	D2_AddLine(1, 0, &v[0], &v[1]);

	/* the LINE_F2 399,159 .. 399,220 */
	D2_AddLine(1, 0, &v[0], &v[3]);
	D2_End();
#if 0 // the PSX code
	LINE_F4 *linef4;
	LINE_F2 *linef2;

	linef4 = (LINE_F4 *)current->primptr;
	setLineF4(linef4);

	linef4->r0 = 0;
	linef4->g0 = 0;
	linef4->b0 = 128;

	setXY4(linef4, 399, 159, 496, 159, 496, 220, 399, 220);

	addPrim(current->ot + 1, linef4);

	linef2 = (LINE_F2 *)(linef4 + 1);
	setLineF2(linef2);

	linef2->r0 = 0;
	linef2->g0 = 0;
	linef2->b0 = 128;

	setXY2(linef2, 399, 159, 399, 220);

	addPrim(current->ot + 1, linef2);

	current->primptr += sizeof(LINE_F4) + sizeof(LINE_F2);
#endif
}

// [0x56610] [D] [A]
// NOTE: [A] psx-pc: the CLUTs go to the texture store (LoadClutImage, Engine/3dfx/tset.c) instead
// of LoadImage.
void ProcessPalletLump(char *lump_ptr, int lump_size)
{
	int i;
	int total_cluts;
	int clut_index;
	int palette;
	int texnum;
	int clut_number;
	int *buffPtr;

	first_paletised_page = carTpages[GameLevel][3];

	total_cluts = *(int *)lump_ptr;
	buffPtr = (int *)(lump_ptr + 4);

	for (i = 0; i < total_cluts; i++)
	{
		clut_index = buffPtr[0];
		palette = buffPtr[1];
		texnum = buffPtr[2];
		buffPtr += 3;

		clut_number = texnum - first_paletised_page;

		LoadClutImage(&clutpos, buffPtr);

		if (palette >= 30)
			palette = 30;

		buffPtr += 8;

		// NOTE: the original stores 32 bits here (the CLUT id and a zero halfword).
		*(u_int *)&civ_clut[clut_number * 300 + palette * 10 + clut_index * 2] = GetClut(clutpos.x, clutpos.y);

		IncrementClutNum(&clutpos);
	}
}

// [0x5674C] [D]
void load_civ_palettes(RECT16 *clutRect)
{
}

// [A]
// DrawBlip, the blips at the positions pf (x, z a position, between the whole pixels) when not NULL.
static void DrawBlipAt(IVECTOR *position, const float *pf, int count, char *colour, unsigned char size, char flash, short tpageFlags)
{
	int xsize, ysize;
	D2_VERT v[4];
	float x, z;
	float xy[8];
	int i;

	while (count-- != 0)
	{
		if ((u_int)(position->vx - 388) < 121 && position->vz >= 152 && position->vz < 229)
		{
			if (flash)
				ysize = (OverlayFlashValue * size) >> 3;
			else
				ysize = size;

			xsize = (ysize << 9) / 320;

			MapBlipQuad(v, position->vx - xsize, position->vz - ysize, position->vx + xsize, position->vz + ysize, colour);

			if (pf)
			{
				x = pf[0];
				z = pf[1];

				for (i = 0; i < 4; i++)
				{
					xy[i * 2] = (i & 1) ? x + xsize : x - xsize;
					xy[i * 2 + 1] = (i & 2) ? z + ysize : z - ysize;
				}

				D2_AddPolyF(0, 4, D2_TEXTURED | D2_SEMITRANS, light_texture.tpageid | tpageFlags, light_texture.clutid, v, xy);
			}
			else
			{
				D2_AddPoly(0, 4, D2_TEXTURED | D2_SEMITRANS, light_texture.tpageid | tpageFlags, light_texture.clutid, v);
			}
		}

		position++;

		if (pf)
			pf += 2;
	}

	D2_End();
}

// [0x5717C] [D] [A]
// NOTE: [A] psx-pc: the POLY_FT4 is a D2_AddPoly at OT index 0 (Glide, game/draw2d.c).
void DrawBlip(IVECTOR *position, int count, char *colour, unsigned char size, char flash, short tpageFlags)
{
	DrawBlipAt(position, NULL, count, colour, size, flash, tpageFlags);
#if 0 // the PSX code
	int xsize, ysize;
	POLY_FT4 *poly;

	while (count-- != 0)
	{
		if ((u_int)(position->vx - 388) < 121 && position->vz >= 152 && position->vz < 229)
		{
			poly = (POLY_FT4 *)current->primptr;

			if (flash)
				ysize = (OverlayFlashValue * size) >> 3;
			else
				ysize = size;

			xsize = (ysize << 9) / 320;

			setPolyFT4(poly);
			setSemiTrans(poly, 1);

			poly->x0 = position->vx - xsize;
			poly->y0 = position->vz - ysize;
			poly->x1 = position->vx + xsize;
			poly->y1 = position->vz - ysize;
			poly->x2 = position->vx - xsize;
			poly->y2 = position->vz + ysize;
			poly->x3 = position->vx + xsize;
			poly->y3 = position->vz + ysize;

			poly->r0 = colour[0];
			poly->g0 = colour[1];
			poly->b0 = colour[2];

			poly->u0 = light_texture.coords.u0;
			poly->v0 = light_texture.coords.v0;
			poly->u1 = light_texture.coords.u1;
			poly->v1 = light_texture.coords.v1;
			poly->u2 = light_texture.coords.u2;
			poly->v2 = light_texture.coords.v2;
			poly->u3 = light_texture.coords.u3;
			poly->v3 = light_texture.coords.v3;

			poly->tpage = light_texture.tpageid | tpageFlags;
			poly->clut = light_texture.clutid;

			addPrim(current->ot, poly);
			current->primptr += sizeof(POLY_FT4);
		}

		position++;
	}
#endif
}

// [0x573AC] [D] [A]
// NOTE: [A] psx-pc: the blips are drawn between the whole pixels (WorldToOverheadMapPositionsF), as
// the map.
void DrawTargetBlip(IVECTOR *positions, int count, char *colour, unsigned char size, char flash, unsigned short tpageFlags)
{
	// NOTE: the original allocates count VECTORs on the stack; the callers pass at most 6.
	IVECTOR pOverheadMapPosition[6];
	float pf[6][2];

	WorldToOverheadMapPositions(positions, pOverheadMapPosition, count, 0, 0);
	WorldToOverheadMapPositionsF(positions, pf[0], count, 0, 0);
	DrawBlipAt(pOverheadMapPosition, pf[0], count, colour, size, flash, tpageFlags);
}

// [0x5813C] [D] [A]
// NOTE: [A] psx-pc: the POLY_FT4 is a D2_AddPoly at D2_DRAWPRIM (DrawPrim; Glide, game/draw2d.c).
void DrawFullscreenBlip(char *colour, IVECTOR *position)
{
	int size;
	D2_VERT v[4];

	size = (RSIN((FrameCnt << 8) & 0xF00) + 5000) >> 11;

	MapBlipQuad(v, position->vx - size, position->vy - size, position->vx + size, position->vy + size, colour);
	D2_AddPoly(D2_DRAWPRIM, 4, D2_TEXTURED | D2_SEMITRANS, light_texture.tpageid | 0x20, light_texture.clutid, v);
	D2_End();
#if 0 // the PSX code
	int size;
	POLY_FT4 *poly;

	size = (RSIN((FrameCnt << 8) & 0xF00) + 5000) >> 11;

	poly = (POLY_FT4 *)current->primptr;

	setPolyFT4(poly);
	setSemiTrans(poly, 1);

	poly->r0 = colour[0];
	poly->g0 = colour[1];
	poly->b0 = colour[2];

	poly->x0 = position->vx - size;
	poly->y0 = position->vy - size;
	poly->x1 = position->vx + size;
	poly->y1 = position->vy - size;
	poly->x2 = position->vx - size;
	poly->y2 = position->vy + size;
	poly->x3 = position->vx + size;
	poly->y3 = position->vy + size;

	poly->u0 = light_texture.coords.u0;
	poly->v0 = light_texture.coords.v0;
	poly->u1 = light_texture.coords.u1;
	poly->v1 = light_texture.coords.v1;
	poly->u2 = light_texture.coords.u2;
	poly->v2 = light_texture.coords.v2;
	poly->u3 = light_texture.coords.u3;
	poly->v3 = light_texture.coords.v3;

	poly->tpage = light_texture.tpageid | 0x20;
	poly->clut = light_texture.clutid;

	DrawPrim(poly);
#endif
}

// [0x58278] [D]
void WorldToFullscreenMap(IVECTOR *position)
{
	int x;
	OVERMAP *map;

	map = &overlaidmaps[GameLevel];

	if (GameLevel == 0 || GameLevel == 5)
	{
		x = position->vx;
		position->vx = map->x_offset + position->vy / map->scale + 49;
		position->vy = map->y_offset + x / map->scale + 49;
	}
	else if (GameLevel == 1)
	{
		position->vy = position->vy / map->scale + 131;
		position->vx = 204 - position->vx / map->scale;
	}
	else
	{
		position->vy = -28 - position->vy / map->scale;
		position->vx = position->vx / map->scale + 280;
	}
}

// [0x5847C] [D] [A]
// NOTE: [A] psx-pc: the null POLY_FT3 is a D2_AddDrawMode, the POLY_G3 a D2_AddPoly, both at
// D2_DRAWPRIM (DrawPrim; Glide, game/draw2d.c).
void DrawFullscreenPlayerArrow(IVECTOR *player, IVECTOR *target)
{
	int dx, dy;
	D2_VERT v[3];

	dy = player->vy - target->vy;
	dx = player->vx - target->vx;

	ratan2(dy, dx);

	D2_AddDrawMode(D2_DRAWPRIM, 64);	/* the off-screen POLY_FT3, tpage 64 */

	MapVert(&v[0], player->vx + ((dy * 3) >> 4), player->vy - (dx >> 3), 0, 0, 0, 0, 0);
	MapVert(&v[1], player->vx - ((dy * 3) >> 4), player->vy + (dx >> 3), 0, 0, 0, 0, 0);
	MapVert(&v[2], target->vx, target->vy, 64, 64, 64, 0, 0);
	D2_AddPoly(D2_DRAWPRIM, 3, D2_GOURAUD | D2_SEMITRANS, 0, 0, v);
	D2_End();
#if 0 // the PSX code
	int dx, dy;
	POLY_FT3 *null;
	POLY_G3 *poly;

	dy = player->vy - target->vy;
	dx = player->vx - target->vx;

	ratan2(dy, dx);

	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);

	null->x0 = -1;
	null->y0 = -1;
	null->x1 = -1;
	null->y1 = -1;
	null->x2 = -1;
	null->y2 = -1;
	null->tpage = 64;

	DrawPrim(null);

	poly = (POLY_G3 *)current->primptr;

	setPolyG3(poly);
	setSemiTrans(poly, 1);

	poly->r0 = 0;
	poly->g0 = 0;
	poly->b0 = 0;
	poly->r1 = 0;
	poly->g1 = 0;
	poly->b1 = 0;
	poly->r2 = 64;
	poly->g2 = 64;
	poly->b2 = 64;

	poly->x0 = player->vx + ((dy * 3) >> 4);
	poly->y0 = player->vy - (dx >> 3);
	poly->x1 = player->vx - ((dy * 3) >> 4);
	poly->y1 = player->vy + (dx >> 3);
	poly->x2 = target->vx;
	poly->y2 = target->vy;

	DrawPrim(poly);
#endif
}

// [0x585D8] [D] [A]
// NOTE: [A] psx-pc: the LINE_G2s are D2_AddLine at D2_DRAWPRIM (DrawPrim; Glide, game/draw2d.c).
BOOL DrawBigCompass(IVECTOR *root)
{
	int i;
	int ang, sn, cs;
	int tipX, tipY;
	IVECTOR position;
	IVECTOR vertex[3];
	D2_VERT v[2];

	ang = fullscreen_map_angles[GameLevel];

	vertex[0].vx = root->vx;
	vertex[0].vy = root->vy;

	sn = RSIN(ang);
	cs = RCOS(ang);

	tipX = vertex[0].vx + ((sn * 25) >> 12);
	tipY = vertex[0].vy + ((cs * 25) >> 12);

	position.vx = vertex[0].vx + ((sn * 15) >> 11);
	position.vz = vertex[0].vy + ((cs * 15) >> 11);

	vertex[1].vx = vertex[0].vx + ((RSIN(ang - 200) * 5) >> 10);
	vertex[1].vy = vertex[0].vy + ((RCOS(ang - 200) * 5) >> 10);
	vertex[2].vx = vertex[0].vx + ((RSIN(ang + 200) * 5) >> 10);
	vertex[2].vy = vertex[0].vy + ((RCOS(ang + 200) * 5) >> 10);

	for (i = 0; i < 3; i++)
	{
		MapVert(&v[0], tipX, tipY, 255, 255, 255, 0, 0);
		MapVert(&v[1], vertex[i].vx, vertex[i].vy, 64, 64, 64, 0, 0);
		D2_AddLine(D2_DRAWPRIM, D2_GOURAUD | D2_SEMITRANS, &v[0], &v[1]);
	}

	return DrawN(&position, 1);
#if 0 // the PSX code
	int i;
	int ang, sn, cs;
	int tipX, tipY;
	LINE_G2 *lineg2;
	VECTOR position;
	VECTOR vertex[3];

	ang = fullscreen_map_angles[GameLevel];

	vertex[0].vx = root->vx;
	vertex[0].vy = root->vy;

	sn = RSIN(ang);
	cs = RCOS(ang);

	tipX = vertex[0].vx + ((sn * 25) >> 12);
	tipY = vertex[0].vy + ((cs * 25) >> 12);

	position.vx = vertex[0].vx + ((sn * 15) >> 11);
	position.vz = vertex[0].vy + ((cs * 15) >> 11);

	vertex[1].vx = vertex[0].vx + ((RSIN(ang - 200) * 5) >> 10);
	vertex[1].vy = vertex[0].vy + ((RCOS(ang - 200) * 5) >> 10);
	vertex[2].vx = vertex[0].vx + ((RSIN(ang + 200) * 5) >> 10);
	vertex[2].vy = vertex[0].vy + ((RCOS(ang + 200) * 5) >> 10);

	for (i = 0; i < 3; i++)
	{
		lineg2 = (LINE_G2 *)current->primptr;

		setLineG2(lineg2);
		setSemiTrans(lineg2, 1);

		lineg2->x0 = tipX;
		lineg2->y0 = tipY;
		lineg2->x1 = vertex[i].vx;
		lineg2->y1 = vertex[i].vy;

		lineg2->r0 = 255;
		lineg2->g0 = 255;
		lineg2->b0 = 255;
		lineg2->r1 = 64;
		lineg2->g1 = 64;
		lineg2->b1 = 64;

		DrawPrim(lineg2);
		current->primptr += sizeof(LINE_G2);
	}

	return DrawN(&position, 1);
#endif
}

// [0x67EE0] [D]
int Long2DDistance(IVECTOR *pPoint1, IVECTOR *pPoint2)
{
	int theta, tempTheta;
	int result;
	IVECTOR delta;

	delta.vx = ABS(pPoint1->vx - pPoint2->vx);
	delta.vz = ABS(pPoint1->vz - pPoint2->vz);

	theta = ratan2(delta.vz, delta.vx);

	if ((u_int)((theta & 0x7FF) - 512) <= 1024)
	{
		tempTheta = RSIN(theta);
		result = delta.vz;
	}
	else
	{
		tempTheta = RCOS(theta);
		result = delta.vx;
	}

	if (result < 512 * 1024)
		return (result << 12) / tempTheta;

	return ((result << 9) / tempTheta) * 8;
}
