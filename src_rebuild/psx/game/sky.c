#include "driver.h"
/* IDA folder: GAME\SKY.C, addresses 0x473F0-0x50374 (DisplaySun at 0x473F0, the rest from 0x4ED34).
   Driver 1 PSX - the sun, SKY.BIN loading, the horizon dome and sky fill.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* the sun and its flare (DisplaySun) */
#define SUN_OT					(OTSIZE - 7)
#define FLARE_OT				(OTSIZE - 8)
#define SUN_HALF_W				12
#define SUN_HALF_H				10
#define SUN_GREY				128
#define FLARE_RADIUS			35
#define TPAGE_SEMITRANS_ADD		0x20	/* tpage abr 1 */

/* SKY.BIN: per sky an index of 13 offsets (12 images + the end), each image a 4-bit BMP */
#define SKY_IMAGES				12
#define SKY_INDEX_STRIDE		48		/* the index of sky n is at 48 * n ... */
#define SKY_INDEX_SIZE			52		/* ... and 13 words long */
#define SKY_VRAM_X				512		/* the images go to VRAM 512,0, four 16-word columns */
#define SKY_VRAM_COLUMNS_END	576
#define SKY_IMAGE_VRAM_W		16		/* 64 4-bit pixels */
#define SKY_DOME_FIRST_IMAGE	8		/* sky_dome_textures index the images 8..11 */
#define BMP_WIDTH				18
#define BMP_HEIGHT				22
#define BMP_PALETTE				54		/* 16 entries B, G, R, 0; the pixels follow */
#define BMP_CLUT_COLOURS		16

/* calc_sky_brightness */
#define SKY_MAX_BRIGHTNESS		128
#define SKY_RAIN_MAX_BRIGHTNESS	96
#define SKY_MIN_BRIGHTNESS		26
#define SKY_RAIN_BRIGHTNESS		60

#define SKY_OT					(OTSIZE - 1)
#define SKY_SCREEN_W			512
#define SKY_SCREEN_H			256

/* PlotLowerSky: the five vertices of a lower-sky face on the horizon edge (19, 15, 11, 7, 3),
   5 bits each */
#define LOWER_SKY_EDGE_VERTS	0x33ADF3
#define LOWER_SKY_EDGE_COUNT	5

/* DrawSkyDome: the four faces by camera_angle.vy (0..4095, unsigned compares). Faces 0 and 3
   are drawn outside their window, faces 1 and 2 inside it. */
#define ANGLE_IN(a, start, len)	((unsigned int)((unsigned short)(a) - (start)) < (len))
#define SKY_FACE0_START			1450
#define SKY_FACE0_LEN			2251
#define SKY_FACE1_START			651
#define SKY_FACE1_LEN			1799
#define SKY_FACE2_START			1701
#define SKY_FACE2_LEN			1749
#define SKY_FACE3_START			400
#define SKY_FACE3_LEN			2301
#define SKY_DOME_MODEL			800		/* models 800..803 are the optional upper dome */
#define SKY_FACE_POLYS			12		/* HorizonTextures: 12 per lower face */

/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x8AA58: the sky fill colour (0x00BBGGRR) of each sky */
unsigned int HorizonLookup[13] =
{
	0x00AB630D, 0x00A0A0B0, 0x0019160E, 0x002D2D2F, 0x0092652A, 0x000D0A08, 0x005A707C,
	0x00BCAB93, 0x00231C23, 0x008C91A0, 0x00C8785A, 0x00240D05, 0x00506464,
};
/* 0x8AA8C */
unsigned char HorizonTextures[48] =
{
	0, 2, 6, 10, 1, 5, 9, 4, 8, 11, 7, 3, 2, 11, 7, 3, 6, 10, 8, 4, 0, 1, 5, 9, 9, 0, 4, 8, 5, 1,
	10, 6, 2, 3, 7, 11, 0, 4, 8, 3, 9, 5, 1, 7, 11, 2, 6, 10,
};
unsigned int sky_dome_textures[4][4] = { { 1, 0, 2, 3 }, { 2, 3, 1, 0 }, { 1, 0, 2, 3 }, { 1, 0, 2, 3 } };	/* 0x8AABC */
int skycolour;							/* 0x97090 */
// NOTE: guess, the unreferenced words between this file's items; the owner file is ambiguous
// (0x97094 lies before main's mallocptr, 0x974D0 after gamesnd's statics).
static int sky_unused_97094;			/* 0x97094 */
static int sky_unused_974D0[3];			/* 0x974D0 */
int skyblue;							/* 0x974DC */
RECT16 skyclutpos;						/* 0x974E0 */
int gDrawLowerSky;						/* 0x974E8 */
int skynum;								/* 0x974EC */
int skyred;								/* 0x974F0 */
int skygreen;							/* 0x974F4 */
unsigned short skytpage;				/* 0x974F8 */
// NOTE: ownership unchecked, modelpointers sits in the common bss of the globals.
MODEL *modelpointers[804];				/* 0xA0E20 */
TEXTURE_DETAILS sky_texture;			/* 0xBDCE8, only texture_page is read */
// NOTE: guess, the unreferenced bss between sky_texture and skyclut
static int sky_unused_BDCF8[10];		/* 0xBDCF8 */
unsigned short skyclut[16];				/* 0xBDD20 */
UV skytexuv[16];						/* 0xBDE40 */

// [0x473F0] [D]
void DisplaySun(DVECTOR *pos, CVECTOR *col, int size, int flare_col)
{
	POLY_FT3 *null;
	POLY_FT4 *sun;
	POLY_FT4 *flare;
	DB *db;
	int dx, dy;
	int sn, cs;

	// an off-screen POLY_FT3 that only resets the texture page
	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);
	null->x0 = -1; null->y0 = -1;
	null->x1 = -1; null->y1 = -1;
	null->x2 = -1; null->y2 = -1;
	null->tpage = 0;
	db = current;
	addPrim(&db->ot[SUN_OT], null);
	db->primptr += sizeof(POLY_FT3);

	sun = (POLY_FT4 *)db->primptr;
	setPolyFT4(sun);
	sun->r0 = SUN_GREY; sun->g0 = SUN_GREY; sun->b0 = SUN_GREY;
	sun->x0 = pos->vx - SUN_HALF_W; sun->y0 = pos->vy - SUN_HALF_H;
	sun->x1 = pos->vx + SUN_HALF_W; sun->y1 = pos->vy - SUN_HALF_H;
	sun->x2 = pos->vx - SUN_HALF_W; sun->y2 = pos->vy + SUN_HALF_H;
	sun->x3 = pos->vx + SUN_HALF_W; sun->y3 = pos->vy + SUN_HALF_H;
	sun->u0 = sun_texture.coords.u0; sun->v0 = sun_texture.coords.v0;
	sun->u1 = sun_texture.coords.u1; sun->v1 = sun_texture.coords.v1;
	sun->u2 = sun_texture.coords.u2; sun->v2 = sun_texture.coords.v2 - 1;
	sun->u3 = sun_texture.coords.u3; sun->v3 = sun_texture.coords.v3 - 1;
	sun->clut = sun_texture.clutid;
	db = current;
	sun->tpage = sun_texture.tpageid | TPAGE_SEMITRANS_ADD;
	addPrim(&db->ot[SUN_OT], sun);
	db->primptr += sizeof(POLY_FT4);

	flare = (POLY_FT4 *)db->primptr;
	setPolyFT4(flare);
	setSemiTrans(flare, 1);
	flare->r0 = flare_col >> 1;
	flare->g0 = flare_col >> 1;
	flare->b0 = flare_col >> 2;

	sn = RSIN(camera_angle.vy >> 1);
	cs = RCOS(camera_angle.vy >> 1);
	dx = (-FLARE_RADIUS * (cs - sn)) >> 12;
	dy = (-FLARE_RADIUS * (cs + sn)) >> 12;
	flare->x0 = pos->vx + ((3 * dx) >> 1); flare->y0 = pos->vy + dy;
	flare->x1 = pos->vx - ((3 * dy) >> 1); flare->y1 = pos->vy + dx;
	flare->x2 = pos->vx + ((3 * dy) >> 1); flare->y2 = pos->vy - dx;
	flare->x3 = pos->vx - ((3 * dx) >> 1); flare->y3 = pos->vy - dy;
	flare->u0 = flare_texture.coords.u0; flare->v0 = flare_texture.coords.v0;
	flare->u1 = flare_texture.coords.u1; flare->v1 = flare_texture.coords.v1;
	flare->u2 = flare_texture.coords.u2; flare->v2 = flare_texture.coords.v2 - 1;
	flare->u3 = flare_texture.coords.u3; flare->v3 = flare_texture.coords.v3 - 1;
	flare->clut = flare_texture.clutid;
	db = current;
	flare->tpage = flare_texture.tpageid | TPAGE_SEMITRANS_ADD;
	addPrim(&db->ot[FLARE_OT], flare);
	db->primptr += sizeof(POLY_FT4);

	(void)col; (void)size;
}

// [0x4ED34] [D]
void LoadSky(void)
{
	RECT16 rect;
	char *skydata;
	int *offsets;
	int i, j, k, y;
	unsigned short clut[BMP_CLUT_COLOURS];
	unsigned short *pix;
	unsigned char *src;
	unsigned char *srcrow;
	unsigned int pixels;
	UV *uv;
	short tp_x, tp_y;

	rect.x = SKY_VRAM_X;
	rect.y = 0;
	skytpage = GetTPage(0, 0, SKY_VRAM_X, 0);
	skynum = 0;

	switch (GameLevel)
	{
		case 0:
			skynum = 4;
			break;
		case 1:
			skynum = 10;
			break;
		case 3:
			skynum = 2;
			if (gRainCount != 0 || gSnowCount != 0)
				skynum = 3;
			break;
		case 5:
			skynum = 7;
			break;
		case 6:
			skynum = 0;
			break;
		case 7:
			skynum = 1;
			break;
	}

	// the next sky is the night one, the one after it the rain/snow one
	if (gDoDawn == 0 && gDoDusk == 0 && (GameLevel == 0 || GameLevel == 5 || GameLevel == 1))
	{
		if (gRainCount != 0 || gSnowCount != 0)
			skynum += 2;
		else if (gNight != 0)
			skynum += 1;
	}

	skydata = font_buffer;
	offsets = (int *)mallocptr;
	skycolour = HorizonLookup[skynum];

	LoadfileSeg("DATA\\SKY.BIN", mallocptr, SKY_INDEX_STRIDE * skynum, SKY_INDEX_SIZE);
	LoadfileSeg("DATA\\SKY.BIN", font_buffer, offsets[0], offsets[SKY_IMAGES] - offsets[0]);

	// NOTE: read and kept on the stack, but not used
	tp_x = slot_tpagepos[tpageloaded[sky_texture.texture_page]].vx;
	tp_y = slot_tpagepos[tpageloaded[sky_texture.texture_page]].vy;
	(void)tp_x; (void)tp_y;

	pix = (unsigned short *)&_other_buffer[0x1000];

	for (i = 0; i < SKY_IMAGES; i++)
	{
		src = (unsigned char *)skydata + BMP_PALETTE;
		rect.w = *(unsigned short *)(skydata + BMP_WIDTH) >> 2;
		rect.h = *(unsigned short *)(skydata + BMP_HEIGHT);

		for (k = 0; k < BMP_CLUT_COLOURS; k++, src += 4)
			clut[k] = (src[2] >> 3) | ((src[0] >> 3) << 10) | ((src[1] >> 3) << 5) | 0x8000;

		LoadImage(&skyclutpos, (u_long *)clut);
		skyclut[i] = GetClut(skyclutpos.x, skyclutpos.y);
		IncrementClutNum(&skyclutpos);

		// the BMP rows are stored bottom up; swap the nibbles of each byte
		srcrow = &src[32 * rect.h - 32];

		for (y = 0; y < rect.h; y++, srcrow -= 64)
		{
			for (j = 0; j < 16; j++)
			{
				pixels = *(unsigned short *)srcrow;
				srcrow += 2;
				pix[16 * y + j] = ((pixels & 0xF) << 4) | ((pixels & 0xF0) >> 4) |
					((pixels & 0xF00) << 4) | ((pixels & 0xF000) >> 4);
			}
		}

		LoadImage(&rect, (u_long *)pix);

		uv = &skytexuv[i];
		uv->u0 = 4 * (unsigned char)rect.x;
		uv->u1 = 4 * (unsigned char)rect.x + 63;
		uv->u2 = 4 * (unsigned char)rect.x;
		uv->u3 = 4 * (unsigned char)rect.x + 63;
		uv->v0 = rect.y;
		uv->v1 = rect.y;
		uv->v2 = (unsigned char)rect.h + (unsigned char)rect.y - 1;
		uv->v3 = (unsigned char)rect.h + (unsigned char)rect.y - 1;

		skydata += offsets[1] - offsets[0];
		rect.x += SKY_IMAGE_VRAM_W;

		if (rect.x == SKY_VRAM_COLUMNS_END)
		{
			rect.x = SKY_VRAM_X;
			rect.y += rect.h;
		}

		DrawSync(0);
		offsets++;
	}
}

// [0x4F200] [D]
void calc_sky_brightness(void)
{
	int max_brightness;

	max_brightness = SKY_MAX_BRIGHTNESS;

	if (gRainCount == 1)
		max_brightness = SKY_RAIN_MAX_BRIGHTNESS;

	if (gDoDawn != 0 || gDoDusk != 0)
	{
		if (gDoDawn != 0)
		{
			skyred = (DawnCount >> 5) + 41;
			skygreen = (DawnCount >> 5) + 28;
			skyblue = (DawnCount >> 5) + 28;
		}
		else
		{
			skyred = max_brightness - ((DawnCount >> 5) - 15);
			skygreen = max_brightness - (DawnCount >> 5);
			skyblue = max_brightness - (DawnCount >> 5);
		}

		if (skyred < SKY_MIN_BRIGHTNESS)
			skyred = SKY_MIN_BRIGHTNESS;
		else if (skyred > max_brightness)
			skyred = max_brightness;

		if (skygreen < SKY_MIN_BRIGHTNESS)
			skygreen = SKY_MIN_BRIGHTNESS;
		else if (skygreen > max_brightness)
			skygreen = max_brightness;

		if (skyblue < SKY_MIN_BRIGHTNESS)
			skyblue = SKY_MIN_BRIGHTNESS;
		else if (skyblue > max_brightness)
			skyblue = max_brightness;
	}
	else
	{
		skyred = skygreen = skyblue = gRainCount == 0 ? SKY_MAX_BRIGHTNESS : SKY_RAIN_BRIGHTNESS;
	}
}

// [0x4F34C] [D]
// One lower-sky polygon (scratchpad.model.poly) from the screen vertices in scratchpad.model.verts.
void PlotSkyPoly(int skytexnum)
{
	unsigned char *poly;
	DVECTOR *verts;
	POLY_FT4 *prim;
	UV *uv;
	DB *db;

	poly = scratchpad.model.poly;
	verts = scratchpad.model.verts;
	prim = (POLY_FT4 *)current->primptr;

	if ((verts[poly[4]].vy >= 0 || verts[poly[5]].vy >= 0 || verts[poly[6]].vy >= 0 || verts[poly[7]].vy >= 0) &&
		(verts[poly[4]].vx >= 0 || verts[poly[5]].vx >= 0 || verts[poly[6]].vx >= 0 || verts[poly[7]].vx >= 0) &&
		(verts[poly[4]].vx <= SKY_SCREEN_W || verts[poly[5]].vx <= SKY_SCREEN_W ||
		 verts[poly[6]].vx <= SKY_SCREEN_W || verts[poly[7]].vx <= SKY_SCREEN_W))
	{
		setPolyFT4(prim);
		prim->r0 = skyred;
		prim->g0 = skygreen;
		prim->b0 = skyblue;

		*(DVECTOR *)&prim->x0 = verts[poly[4]];
		*(DVECTOR *)&prim->x1 = verts[poly[5]];
		*(DVECTOR *)&prim->x2 = verts[poly[7]];
		*(DVECTOR *)&prim->x3 = verts[poly[6]];

		// the image is mapped upside down
		uv = &skytexuv[skytexnum];
		prim->u0 = uv->u2; prim->v0 = uv->v2;
		prim->u1 = uv->u3; prim->v1 = uv->v3;
		prim->u2 = uv->u0; prim->v2 = uv->v0;
		prim->u3 = uv->u1; prim->v3 = uv->v1;

		db = current;
		prim->clut = skyclut[skytexnum];
		prim->tpage = skytpage;
		addPrim(&db->ot[SKY_OT], prim);
		db->primptr += sizeof(POLY_FT4);
	}
}

// [0x4F7C8] [D]
// Returns the screen y of the horizon edge (the smallest y when the lower sky is drawn, else the
// largest), which DrawSkyDome fills up to.
int PlotLowerSky(MODEL *model, int horizontaboffset)
{
	SVECTOR *vertices;
	short *depth;
	unsigned char *polyBlock;
	unsigned int packedIndices;
	int i, z, y;
	int boundary;
	int polyIndex;
	long zOut;
	long clipFlag;

	depth = scratchpad.model.depth;
	vertices = (SVECTOR *)model->vertices;

	for (i = 0; i < model->num_vertices + 3; i += 3)
	{
		z = RotTransPers3(&vertices[i], &vertices[i + 1], &vertices[i + 2],
			(long *)&scratchpad.model.verts[i], (long *)&scratchpad.model.verts[i + 1],
			(long *)&scratchpad.model.verts[i + 2], &zOut, &clipFlag);

		depth[i + 2] = OTSIZE - z;
		depth[i + 1] = OTSIZE - z;
		depth[i] = OTSIZE - z;
	}

	packedIndices = LOWER_SKY_EDGE_VERTS;

	if (scratchpad.model.verts[11].vy < scratchpad.model.verts[10].vy || depth[10] < 0)
	{
		gDrawLowerSky = 0;
		boundary = -1;
	}
	else
	{
		gDrawLowerSky = 1;
		boundary = SKY_SCREEN_H;
	}

	if (depth[10] < 0)
		return boundary;

	for (i = 0; i < LOWER_SKY_EDGE_COUNT; i++, packedIndices >>= 5)
	{
		y = scratchpad.model.verts[packedIndices & 0x1F].vy;

		if (gDrawLowerSky != 0)
		{
			if (y < boundary)
				boundary = y;
		}
		else if (boundary < y)
		{
			boundary = y;
		}
	}

	polyBlock = (unsigned char *)model->poly_block;
	scratchpad.model.model = model;
	scratchpad.model.depth_ptr = depth;

	for (polyIndex = 0; polyIndex < model->num_polys; polyIndex++)
	{
		scratchpad.model.poly = polyBlock;
		PlotSkyPoly(HorizonTextures[horizontaboffset + polyIndex]);
		polyBlock += PolySizes[*polyBlock];
	}

	return boundary;
}

// [0x4FBA0] [D]
void PlotHorizonMDL(MODEL *model, int texture_offset)
{
	unsigned int *texture_indices;
	SVECTOR *vertices;
	DVECTOR *verts;
	int red, green, blue;
	int i;
	unsigned char *polyIdx;
	unsigned int textureId;
	POLY_FT4 *prim;
	UV *uv;
	DB *db;

	texture_indices = sky_dome_textures[texture_offset];
	vertices = (SVECTOR *)model->vertices;
	verts = scratchpad.model.verts;

	for (i = 0; i < model->num_vertices; i += 3, verts += 3)
	{
		gte_ldv3(&vertices[i], &vertices[i + 1], &vertices[i + 2]);
		gte_rtpt();
		gte_stsxy3(&verts[0], &verts[1], &verts[2]);
	}

	red = skyred - 20;
	green = skygreen - 20;
	blue = skyblue - 10;

	prim = (POLY_FT4 *)current->primptr;

	if (red < 0)
		red = 0;

	if (green < 0)
		green = 0;

	if (blue < 0)
		blue = 0;

	// the polygon records are 20 bytes long, their vertex indices at 4..7
	polyIdx = (unsigned char *)model->poly_block + 4;
	verts = scratchpad.model.verts;

	for (i = 0; i < model->num_polys; i++, polyIdx += 20, texture_indices++)
	{
		if ((verts[polyIdx[0]].vx < 0x200u || verts[polyIdx[1]].vx < 0x200u ||
			 verts[polyIdx[2]].vx < 0x200u || verts[polyIdx[3]].vx < 0x200u) &&
			(verts[polyIdx[0]].vy < 0x100u || verts[polyIdx[1]].vy < 0x100u ||
			 verts[polyIdx[2]].vy < 0x100u || verts[polyIdx[3]].vy < 0x100u))
		{
			textureId = *texture_indices + SKY_DOME_FIRST_IMAGE;
			uv = &skytexuv[textureId];

			setPolyFT4(prim);
			prim->r0 = red;
			prim->g0 = green;
			prim->b0 = blue;

			*(DVECTOR *)&prim->x0 = verts[polyIdx[3]];
			*(DVECTOR *)&prim->x1 = verts[polyIdx[0]];
			*(DVECTOR *)&prim->x2 = verts[polyIdx[2]];
			*(DVECTOR *)&prim->x3 = verts[polyIdx[1]];

			// the image is mapped mirrored
			prim->u0 = uv->u3; prim->v0 = uv->v3;
			prim->clut = skyclut[textureId];
			prim->u1 = uv->u2; prim->v1 = uv->v2;
			prim->tpage = skytpage;
			prim->u2 = uv->u1; prim->v2 = uv->v1;
			prim->u3 = uv->u0; prim->v3 = uv->v0;

			db = current;
			addPrim(&db->ot[SKY_OT], prim);
			prim++;
		}
	}

	current->primptr = (char *)prim;
}

// [0x50024] [D]
void DrawSkyDome(void)
{
	int faceCount;
	int minY, maxY;
	int boundaries[4];
	int i;
	TILE *prim;
	unsigned char *lookup;
	unsigned char *colour;
	DB *db;

	faceCount = 0;
	calc_sky_brightness();

	if (gDoSkyDome == 1 && modelpointers[SKY_DOME_MODEL] != NULL)
	{
		if (!ANGLE_IN(camera_angle.vy, SKY_FACE0_START, SKY_FACE0_LEN))
			PlotHorizonMDL(modelpointers[SKY_DOME_MODEL + 1], 0);

		if (ANGLE_IN(camera_angle.vy, SKY_FACE1_START, SKY_FACE1_LEN))
			PlotHorizonMDL(modelpointers[SKY_DOME_MODEL + 2], 1);

		if (ANGLE_IN(camera_angle.vy, SKY_FACE2_START, SKY_FACE2_LEN))
			PlotHorizonMDL(modelpointers[SKY_DOME_MODEL + 3], 2);

		if (!ANGLE_IN(camera_angle.vy, SKY_FACE3_START, SKY_FACE3_LEN))
			PlotHorizonMDL(modelpointers[SKY_DOME_MODEL], 3);
	}

	if (!ANGLE_IN(camera_angle.vy, SKY_FACE0_START, SKY_FACE0_LEN))
		boundaries[faceCount++] = PlotLowerSky(modelpointers[0], 0);

	if (ANGLE_IN(camera_angle.vy, SKY_FACE1_START, SKY_FACE1_LEN))
		boundaries[faceCount++] = PlotLowerSky(modelpointers[1], SKY_FACE_POLYS);

	if (ANGLE_IN(camera_angle.vy, SKY_FACE2_START, SKY_FACE2_LEN))
		boundaries[faceCount++] = PlotLowerSky(modelpointers[2], 2 * SKY_FACE_POLYS);

	if (!ANGLE_IN(camera_angle.vy, SKY_FACE3_START, SKY_FACE3_LEN))
		boundaries[faceCount++] = PlotLowerSky(modelpointers[3], 3 * SKY_FACE_POLYS);

	minY = SKY_SCREEN_H;

	if (gDrawLowerSky != 0)
	{
		maxY = SKY_SCREEN_H;

		for (i = 0; i < faceCount; i++)
		{
			if (boundaries[i] < minY)
				minY = boundaries[i];
		}
	}
	else
	{
		minY = 0;
		maxY = 0;

		for (i = 0; i < faceCount; i++)
		{
			if (maxY < boundaries[i])
				maxY = boundaries[i];
		}
	}

	if (minY != maxY)
	{
		prim = (TILE *)current->primptr;
		setTile(prim);

		// the bytes of skycolour are r, g, b
		colour = (unsigned char *)&skycolour;

		if (gDoDawn != 0 || gDoDusk != 0 || gRainCount != 0)
		{
			lookup = (unsigned char *)&HorizonLookup[skynum];
			colour[0] = (skyred * lookup[0]) >> 7;
			colour[1] = (skygreen * lookup[1]) >> 7;
			colour[2] = (skyblue * lookup[2]) >> 7;
		}

		prim->r0 = colour[0];
		prim->g0 = colour[1];
		prim->h = maxY;
		prim->b0 = colour[2];

		db = current;
		prim->x0 = 0;
		prim->y0 = minY;
		prim->w = SKY_SCREEN_W;
		addPrim(&db->ot[SKY_OT], prim);
		db->primptr += sizeof(TILE);
	}
}
