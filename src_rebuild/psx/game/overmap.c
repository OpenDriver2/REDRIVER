#include "driver.h"
/* Driver 1 PSX - overhead/fullscreen map: tile streaming, blips and compass.
   IDA folder: GAME\OVERMAP.C, addresses 0x539C8-0x68020 (shared with GAME\OVERLAY.C: the
   functions and the data of the two folders interleave).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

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
VECTOR map_translate = { 448, 190 };	/* 0x10C84 */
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

// [0x539C8] [D]
void WorldToOverheadMapPositions(VECTOR *pGlobalPosition, VECTOR *pOverheadMapPosition,
	int count, char inputRelative, int outputRelative)
{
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
}

// [0x54140] [D]
void ProcessOverlayLump(char *lump_ptr, int lump_size)
{
	MapBitMaps = mallocptr;
	memcpy(mallocptr, lump_ptr, lump_size);
	mallocptr += lump_size;

	LoadImage(&mapclutpos, (u_long *)(MapBitMaps + 0x148));
	MapClut = GetClut(mapclutpos.x, mapclutpos.y);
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
// NOTE: the flash table is read through FlashValue: the original reads ptab2[12].
void DrawOverheadMap(void)
{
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

// [0x55A20] [D]
void DrawSightCone(COP_SIGHT_DATA *pCopSightData, VECTOR *pPosition, int direction)
{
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
}

// [0x56278] [D]
void LoadMapTile(int tpage, int x, int y)
{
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
}

// [0x563CC] [D]
void SetMapPos(void)
{
	OVERMAP *map;

	map = &overlaidmaps[GameLevel];

	x_map = map->x_offset + car_data[PlayerCar].location.vz / map->scale;
	y_map = map->y_offset + car_data[PlayerCar].location.vx / map->scale;
}

// [0x564A4] [D]
void draw_box(void)
{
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
}

// [0x56610] [D]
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

		LoadImage(&clutpos, (u_long *)buffPtr);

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

// [0x5717C] [D]
void DrawBlip(VECTOR *position, int count, char *colour, unsigned char size, char flash, short tpageFlags)
{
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
}

// [0x573AC] [D]
void DrawTargetBlip(VECTOR *positions, int count, char *colour, unsigned char size, char flash, unsigned short tpageFlags)
{
	// NOTE: the original allocates count VECTORs on the stack; the callers pass at most 6.
	VECTOR pOverheadMapPosition[6];

	WorldToOverheadMapPositions(positions, pOverheadMapPosition, count, 0, 0);
	DrawBlip(pOverheadMapPosition, count, colour, size, flash, tpageFlags);
}

// [0x5813C] [D]
void DrawFullscreenBlip(char *colour, VECTOR *position)
{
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
}

// [0x58278] [D]
void WorldToFullscreenMap(VECTOR *position)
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

// [0x5847C] [D]
void DrawFullscreenPlayerArrow(VECTOR *player, VECTOR *target)
{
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
}

// [0x585D8] [D]
BOOL DrawBigCompass(VECTOR *root)
{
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
}

// [0x67EE0] [D]
int Long2DDistance(VECTOR *pPoint1, VECTOR *pPoint2)
{
	int theta, tempTheta;
	int result;
	VECTOR delta;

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
