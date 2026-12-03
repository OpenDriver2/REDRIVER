#include "driver.h"
/* IDA folder: GAME\SKY.C, addresses 0x473F0-0x50380.
   Driver 1 PSX - the sun, SKY.BIN loading, the horizon dome and sky fill.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */

/* NOTE: file-local PsyQ layouts; see report.md for the shared-type proposal. */
/* GTE helpers: declared until the shared PsyQ headers are available. */

/* Extern data - owned by other files. */

/* Global state owned by GAME\SKY.C, in address order. */
int skycolour;						/* 0x97090 */
int skyblue;						/* 0x974DC */
RECT16 skyclutpos;					/* 0x974E0 */
int gDrawLowerSky;					/* 0x974E8 */
int skynum;							/* 0x974EC */
int skyred;							/* 0x974F0 */
int skygreen;						/* 0x974F4 */
unsigned short skytpage;			/* 0x974F8 */
TEXTURE_DETAILS sky_texture;		/* 0xBDCE8, NOTE: only texture_page is read */
unsigned short skyclut[16];			/* 0xBDD20 */
UV skytexuv[16];					/* 0xBDE40 */


/* Extern functions. */

/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x8AA58 */
unsigned int HorizonLookup[13] =
{
	11232013, 10526896, 1644046, 2960687, 9594154, 854536, 5927036, 12364691, 2300963, 9212320,
	13138010, 2362629, 5268580,
};
/* 0x8AA8C */
unsigned char HorizonTextures[48] =
{
	0, 2, 6, 10, 1, 5, 9, 4, 8, 11, 7, 3, 2, 11, 7, 3, 6, 10, 8, 4, 0, 1, 5, 9, 9, 0, 4, 8, 5, 1,
	10, 6, 2, 3, 7, 11, 0, 4, 8, 3, 9, 5, 1, 7, 11, 2, 6, 10,
};
unsigned int sky_dome_textures[4][4] = { { 1, 0, 2, 3 }, { 2, 3, 1 }, { 1, 0, 2, 3 }, { 1, 0, 2, 3 } };	/* 0x8AABC */
MODEL *modelpointers[804];	/* 0xA0E20 */

// [A] psx-pc: the 3D path of the sky (docs/psx_render.md, "The 3D path").
// The view space vertices of the sky models, beside scratchpad.model.verts (the same indices).
// PlotLowerSky projects num_vertices + 3 of them.
#define SKY_VIEW_COUNT	(127 + 3)
static PD_VIEW sky_view[SKY_VIEW_COUNT];

// [A]
// PD_RotTransPers3 for the sky: the three vertices into scratchpad.model.verts[i..i+2] and
// sky_view[i..i+2]; the result is the quarter of the third screen z, as RotTransPers3.
static int Sky_RotTransPers3(const SVECTOR *v, int i)
{
	int z = 0;
	int k;

	for (k = 0; k < 3; k++)
	{
		if (i + k < SKY_VIEW_COUNT)
			z = PD_RotTransPersV(&v[k], &scratchpad.model.verts[i + k], NULL, &sky_view[i + k]);
		else
			z = PD_RotTransPers(&v[k], &scratchpad.model.verts[i + k], NULL);
	}

	return z;
}

// [A]
// A screen-space corner offset (in PSX pixels) of a sprite centred on c, in view space at the
// depth of c: the offset * z / scr_z, so it projects to the same size as the PSX drew it.
static void Sky_SpriteCorner(PD_VIEW *out, const PD_VIEW *c, int dx, int dy)
{
	float k = c->z / (float)scr_z;

	out->x = c->x + (float)dx * k;
	out->y = c->y + (float)dy * k;
	out->z = c->z;
}

// [0x473f0] [D] [A]
// NOTE: [A] psx-pc: the null POLY_FT3 (tpage 0) is a PD_AddDrawMode, the sun and its flare
// PD_AddPoly calls at the same OT indices, in the same order (Engine/psxdraw.c).
// NOTE: [A] psx-pc: on the 3D path: the sun and the flare are view space quads
// (PD_AddPoly3, PD_NODEPTHTEST, so they stay behind everything as the OT order puts them). The
// centre is the sun (moon at night) by the camera rotation alone (it is at infinity), the corners
// the PSX screen offsets turned into view x / y at that depth. pos (the integer projection of
// DrawLensFlare) is no longer used for the placement; DrawLensFlare still reads the pixels around
// it for the occlusion test.
void DisplaySun(DVECTOR *pos, CVECTOR *col, int size, int flare_col)
{
	PD_VERT p[4];
	PD_VIEW c;
	PD_VIEW q[4];
	int dx, dy;
	int sn, cs;

	// NOTE: guess: DrawLensFlare calls this by day only (sun_position); the moon is taken at night
	// for completeness. The transform is the camera rotation without translation, as DrawLensFlare
	// sets it (inv_camera_matrix, dummy).
	PD_SetObjectRot(NULL);
	PD_SetTransVector(0, 0, 0);
	PD_TransformV(gNight ? &moon_position : &sun_position, &c);

	PD_AddDrawMode(4217, 0);

	p[0].r = 0x80; p[0].g = 0x80; p[0].b = 0x80;
	Sky_SpriteCorner(&q[0], &c, -12, -10);
	Sky_SpriteCorner(&q[1], &c, 12, -10);
	Sky_SpriteCorner(&q[2], &c, -12, 10);
	Sky_SpriteCorner(&q[3], &c, 12, 10);
	p[0].u = sun_texture.coords.u0; p[0].v = sun_texture.coords.v0;
	p[1].u = sun_texture.coords.u1; p[1].v = sun_texture.coords.v1;
	p[2].u = sun_texture.coords.u2; p[2].v = sun_texture.coords.v2 - 1;
	p[3].u = sun_texture.coords.u3; p[3].v = sun_texture.coords.v3 - 1;
	PD_AddPoly3(4217, 4, PD_TEXTURED | PD_NODEPTHTEST, sun_texture.tpageid | 0x20, sun_texture.clutid, p, q);

	p[0].r = flare_col >> 1;
	p[0].g = flare_col >> 1;
	p[0].b = flare_col >> 2;

	/* rcossin_tbl[camera_angle.vy & 0x1ffe] and the next entry */
	sn = RSIN(camera_angle.vy >> 1);
	cs = RCOS(camera_angle.vy >> 1);
	dx = (-35 * (cs - sn)) >> 12;
	dy = (-35 * (cs + sn)) >> 12;
	Sky_SpriteCorner(&q[0], &c, (3 * dx) >> 1, dy);
	Sky_SpriteCorner(&q[1], &c, -((3 * dy) >> 1), dx);
	Sky_SpriteCorner(&q[2], &c, (3 * dy) >> 1, -dx);
	Sky_SpriteCorner(&q[3], &c, -((3 * dx) >> 1), -dy);
	p[0].u = flare_texture.coords.u0; p[0].v = flare_texture.coords.v0;
	p[1].u = flare_texture.coords.u1; p[1].v = flare_texture.coords.v1;
	p[2].u = flare_texture.coords.u2; p[2].v = flare_texture.coords.v2 - 1;
	p[3].u = flare_texture.coords.u3; p[3].v = flare_texture.coords.v3 - 1;
	PD_AddPoly3(4216, 4, PD_TEXTURED | PD_SEMITRANS | PD_NODEPTHTEST, flare_texture.tpageid | 0x20, flare_texture.clutid, p, q);
	(void)pos; (void)col; (void)size;
#if 0 // the PSX primitives
	POLY_FT3 *poly;
	POLY_FT4 *sun;
	POLY_FT4 *flare;
	DB *db;
	int dx, dy;
	int sn, cs;

	poly = (POLY_FT3 *)current->primptr;
	setPolyFT3(poly);
	poly->x0 = -1; poly->y0 = -1;
	poly->x1 = -1; poly->y1 = -1;
	poly->x2 = -1; poly->y2 = -1;
	poly->tpage = 0;
	db = current;
	addPrim(&db->ot[4217], poly);
	db->primptr = (char *)(sun = (POLY_FT4 *)(db->primptr + sizeof(POLY_FT3)));

	setPolyFT4(sun);
	sun->r0 = 0x80; sun->g0 = 0x80; sun->b0 = 0x80;
	sun->x0 = pos->vx - 12; sun->y0 = pos->vy - 10;
	sun->x1 = pos->vx + 12; sun->y1 = pos->vy - 10;
	sun->x2 = pos->vx - 12; sun->y2 = pos->vy + 10;
	sun->x3 = pos->vx + 12; sun->y3 = pos->vy + 10;
	sun->u0 = sun_texture.coords.u0; sun->v0 = sun_texture.coords.v0;
	sun->u1 = sun_texture.coords.u1; sun->v1 = sun_texture.coords.v1;
	sun->u2 = sun_texture.coords.u2; sun->v2 = sun_texture.coords.v2 - 1;
	sun->u3 = sun_texture.coords.u3; sun->v3 = sun_texture.coords.v3 - 1;
	sun->clut = sun_texture.clutid;
	sun->tpage = sun_texture.tpageid | 0x20;
	db = current;
	addPrim(&db->ot[4217], sun);
	db->primptr += sizeof(POLY_FT4);
	flare = (POLY_FT4 *)db->primptr;

	setPolyFT4(flare);
	setSemiTrans(flare, 1);
	flare->r0 = flare_col >> 1;
	flare->g0 = flare_col >> 1;
	flare->b0 = flare_col >> 2;

	/* rcossin_tbl[camera_angle.vy & 0x1ffe] and the next entry */
	sn = RSIN(camera_angle.vy >> 1);
	cs = RCOS(camera_angle.vy >> 1);
	dx = (-35 * (cs - sn)) >> 12;
	dy = (-35 * (cs + sn)) >> 12;
	flare->x0 = pos->vx + ((3 * dx) >> 1); flare->y0 = pos->vy + dy;
	flare->x1 = pos->vx - ((3 * dy) >> 1); flare->y1 = pos->vy + dx;
	flare->x2 = pos->vx + ((3 * dy) >> 1); flare->y2 = pos->vy - dx;
	flare->x3 = pos->vx - ((3 * dx) >> 1); flare->y3 = pos->vy - dy;
	flare->u0 = flare_texture.coords.u0; flare->v0 = flare_texture.coords.v0;
	flare->u1 = flare_texture.coords.u1; flare->v1 = flare_texture.coords.v1;
	flare->u2 = flare_texture.coords.u2; flare->v2 = flare_texture.coords.v2 - 1;
	flare->u3 = flare_texture.coords.u3; flare->v3 = flare_texture.coords.v3 - 1;
	flare->clut = flare_texture.clutid;
	flare->tpage = flare_texture.tpageid | 0x20;
	db = current;
	addPrim(&db->ot[4216], flare);
	db->primptr += sizeof(POLY_FT4);
	(void)col; (void)size;
#endif
}

// [0x4ed34] [D] [A]
// NOTE: [A] psx-pc: the CLUTs and the pixels go to the texture store (LoadClutImage,
// LoadTPageImage, Engine/3dfx/tset.c) instead of LoadImage; no DrawSync.
void LoadSky(void)
{
	RECT16 rect;
	char *skydata;
	int *offsets;
	int i, j, k, y;
	unsigned short clut[16];
	unsigned short *clutptr;
	unsigned char *src, *v8, *srcrow;
	UV *uv;
	int tpageX, tpageY;
	/* word_D1200: 0x1000 bytes into _other_buffer */
	unsigned short *pix = (unsigned short *)((char *)_other_buffer + 0x1000);

	rect.x = 512;
	rect.y = 0;
	skytpage = GetTPage(0, 0, 512, 0);
	skynum = 0;
	switch (GameLevel)
	{
	case 0: skynum = 4; break;
	case 1: skynum = 10; break;
	case 3:
		skynum = 2;
		if (gRainCount || gSnowCount)
			skynum = 3;
		break;
	case 5: skynum = 7; break;
	case 6: skynum = 0; break;
	case 7: skynum = 1; break;
	default: break;
	}
	skydata = font_buffer;
	if (gDoDawn || gDoDusk)
		skydata = font_buffer;
	else if (GameLevel == 0 || GameLevel == 5 || GameLevel == 1)
	{
		if (gRainCount || gSnowCount)
			skynum += 2;
		else if (!gNight)
			skydata = font_buffer;
		else
			skynum += 1;
	}

	offsets = (int *)mallocptr;
	skycolour = HorizonLookup[skynum];
	LoadfileSeg("DATA\\SKY.BIN", mallocptr, 48 * skynum, 52);
	LoadfileSeg("DATA\\SKY.BIN", font_buffer, *offsets, offsets[12] - *offsets);

	i = 0;
	tpageX = slot_tpagepos[tpageloaded[sky_texture.texture_page]].vx;
	tpageY = slot_tpagepos[tpageloaded[sky_texture.texture_page]].vy;
	(void)tpageX; (void)tpageY;
	do
	{
		/* a 4-bit BMP: width, height at 18, 22, the palette (B, G, R, 0) at 54 */
		src = (unsigned char *)skydata + 54;
		clutptr = clut;
		rect.w = *(unsigned short *)(skydata + 18) >> 2;
		rect.h = *(unsigned short *)(skydata + 22);
		v8 = (unsigned char *)skydata + 56;
		for (k = 0; k < 16; ++k)
		{
			int g = *(v8 - 1);
			int r = *v8;
			int b = *src;
			*clutptr = (r >> 3) | ((b >> 3) << 10) | (32 * (g >> 3)) | 0x8000;
			v8 += 4;
			src += 4;
			clutptr++;
		}
		LoadClutImage(&skyclutpos, clut);
		skyclut[i] = GetClut(skyclutpos.x, skyclutpos.y);
		IncrementClutNum(&skyclutpos);

		for (y = 0, srcrow = &src[32 * rect.h - 32]; y < rect.h; ++y, srcrow -= 64)
		{
			for (j = 0; j < 16; ++j)
			{
				int pixels = *(short *)srcrow;
				srcrow += 2;
				pix[16 * y + j] =(16 * (pixels & 0xF))
					| ((pixels & 0xF0) >> 4)
					| (16 * (pixels & 0xF00))
					| ((pixels & 0xF000) >> 4);
			}
		}
		LoadTPageImage(&rect, pix);
		uv = &skytexuv[i];
		uv->u0 = 4 * (unsigned char)rect.x;
		uv->u1 = 4 * (unsigned char)rect.x + 63;
		uv->u2 = uv->u0;
		uv->u3 = uv->u1;
		uv->v0 = rect.y;
		uv->v1 = rect.y;
		uv->v2 = (unsigned char)rect.h + (unsigned char)rect.y - 1;
		uv->v3 = uv->v2;
		skydata += offsets[1] - *offsets;
		rect.x += 16;
		if (rect.x == 576)
		{
			rect.x = 512;
			rect.y += rect.h;
		}
		// [A] psx-pc: DrawSync(0) left out
		++i;
		++offsets;
	}
	while (i < 12);
}

// [0x4f200] [D]
void calc_sky_brightness(void)
{
	int max_brightness = 128;
	int rain_brightness;

	if (gRainCount == 1)
		max_brightness = 96;
	if (gDoDawn || gDoDusk)
	{
		if (gDoDawn)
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
		skyred = skyred < 26 ? 26 : (skyred > max_brightness ? max_brightness : skyred);
		skygreen = skygreen < 26 ? 26 : (skygreen > max_brightness ? max_brightness : skygreen);
		skyblue = skyblue < 26 ? 26 : (skyblue > max_brightness ? max_brightness : skyblue);
	}
	else
	{
		rain_brightness = gRainCount == 0 ? 128 : 60;
		skyred = skygreen = skyblue = rain_brightness;
	}
}

// [0x4f34c] [D] [A]
// NOTE: [A] psx-pc: the POLY_FT4 is a PD_AddPoly at the same OT index (Engine/psxdraw.c).
// NOTE: [A] psx-pc: on the 3D path: a PD_AddPoly3 of the view space vertices (sky_view, the camera
// rotation without translation), PD_NODEPTHTEST: the sky stays behind everything as the OT puts it.
// The PSX screen tests of the projected vertices are kept.
void PlotSkyPoly(int skytexnum)
{
	unsigned char *poly = scratchpad.model.poly;
	PD_VERT v[4];
	PD_VIEW p[4];
	UV *uv;

	/* NOTE: scratchpad.mesh.pad00[4*i+70] aliases model.verts[i].vy. */
	if (((scratchpad.model.verts[poly[4]].vy & 0x8000) == 0
		|| (scratchpad.model.verts[poly[5]].vy & 0x8000) == 0
		|| (scratchpad.model.verts[poly[6]].vy & 0x8000) == 0
		|| (scratchpad.model.verts[poly[7]].vy & 0x8000) == 0)
		&& (scratchpad.model.verts[poly[4]].vx >= 0
			|| scratchpad.model.verts[poly[5]].vx >= 0
			|| scratchpad.model.verts[poly[6]].vx >= 0
			|| scratchpad.model.verts[poly[7]].vx >= 0)
		&& (scratchpad.model.verts[poly[4]].vx < 513
			|| scratchpad.model.verts[poly[5]].vx < 513
			|| scratchpad.model.verts[poly[6]].vx < 513
			|| scratchpad.model.verts[poly[7]].vx < 513))
	{
		v[0].x = scratchpad.model.verts[poly[4]].vx;
		v[0].y = scratchpad.model.verts[poly[4]].vy;
		v[1].x = scratchpad.model.verts[poly[5]].vx;
		v[1].y = scratchpad.model.verts[poly[5]].vy;
		v[2].x = scratchpad.model.verts[poly[7]].vx;
		v[2].y = scratchpad.model.verts[poly[7]].vy;
		v[3].x = scratchpad.model.verts[poly[6]].vx;
		v[3].y = scratchpad.model.verts[poly[6]].vy;
		v[0].r = skyred;
		v[0].g = skygreen;
		v[0].b = skyblue;

		uv = &skytexuv[skytexnum];
		v[0].u = uv->u2; v[0].v = uv->v2;
		v[1].u = uv->u3; v[1].v = uv->v3;
		v[2].u = uv->u0; v[2].v = uv->v0;
		v[3].u = uv->u1; v[3].v = uv->v1;
		p[0] = sky_view[poly[4]];
		p[1] = sky_view[poly[5]];
		p[2] = sky_view[poly[7]];
		p[3] = sky_view[poly[6]];
		PD_AddPoly3(4223, 4, PD_TEXTURED | PD_NODEPTHTEST, skytpage, skyclut[skytexnum], v, p);
	}
#if 0 // the PSX primitive
	unsigned char *poly = scratchpad.model.poly;
	POLY_FT4 *primptr = (POLY_FT4 *)current->primptr;
	UV *uv;
	DB *db;
	short y3;

	/* NOTE: scratchpad.mesh.pad00[4*i+70] aliases model.verts[i].vy. */
	if (((scratchpad.model.verts[poly[4]].vy & 0x8000) == 0
		|| (scratchpad.model.verts[poly[5]].vy & 0x8000) == 0
		|| (scratchpad.model.verts[poly[6]].vy & 0x8000) == 0
		|| (scratchpad.model.verts[poly[7]].vy & 0x8000) == 0)
		&& (scratchpad.model.verts[poly[4]].vx >= 0
			|| scratchpad.model.verts[poly[5]].vx >= 0
			|| scratchpad.model.verts[poly[6]].vx >= 0
			|| scratchpad.model.verts[poly[7]].vx >= 0)
		&& (scratchpad.model.verts[poly[4]].vx < 513
			|| scratchpad.model.verts[poly[5]].vx < 513
			|| scratchpad.model.verts[poly[6]].vx < 513
			|| scratchpad.model.verts[poly[7]].vx < 513))
	{
		primptr->x0 = scratchpad.model.verts[poly[4]].vx;
		primptr->y0 = scratchpad.model.verts[poly[4]].vy;
		primptr->x1 = scratchpad.model.verts[poly[5]].vx;
		primptr->y1 = scratchpad.model.verts[poly[5]].vy;
		primptr->x2 = scratchpad.model.verts[poly[7]].vx;
		primptr->y2 = scratchpad.model.verts[poly[7]].vy;
		primptr->x3 = scratchpad.model.verts[poly[6]].vx;
		y3 = scratchpad.model.verts[poly[6]].vy;
		primptr->r0 = skyred;
		primptr->g0 = skygreen;
		primptr->b0 = skyblue;
		setPolyFT4(primptr);
		primptr->y3 = y3;

		uv = &skytexuv[skytexnum];
		primptr->u0 = uv->u2; primptr->v0 = uv->v2;
		primptr->u1 = uv->u3; primptr->v1 = uv->v3;
		primptr->u2 = uv->u0; primptr->v2 = uv->v0;
		primptr->u3 = uv->u1; primptr->v3 = uv->v1;
		primptr->clut = skyclut[skytexnum];
		primptr->tpage = skytpage;
		db = current;
		addPrim(&db->ot[4223], primptr);
		db->primptr += sizeof(POLY_FT4);
	}
#endif
}

// [0x4f7c8] [D] [A]
// NOTE: [A] psx-pc: RotTransPers3 is PD_RotTransPers3, the float projection of the PC drawing
// (Engine/psxdraw.c) with the matrix ScaleCamera set.
// NOTE: [A] psx-pc: on the 3D path: Sky_RotTransPers3 also keeps the view space vertices
// (sky_view) for PlotSkyPoly; the transform is DrawSkyDome's (the camera rotation alone).
int PlotLowerSky(MODEL *model, int horizontaboffset)
{
	int transformed = 0;
	short *depth = scratchpad.model.depth;
	SVECTOR *verts = (SVECTOR *)model->vertices;
	int i;
	unsigned int packedIndices = 3386867;
	int boundary, earlyBoundary = 256;
	int remaining;
	unsigned char *polyBlock;
	int polyIndex;

	if (model->num_vertices != -3)
	{
		for (i = 0; transformed < model->num_vertices + 3; i += 3, transformed += 3)
		{
			int z = Sky_RotTransPers3(&verts[i], i);
			depth[i + 2] = 4224 - z;
			depth[i + 1] = 4224 - z;
			depth[i] = 4224 - z;
		}
	}

	if (scratchpad.model.verts[11].vy < scratchpad.model.verts[10].vy || depth[10] < 0)
	{
		gDrawLowerSky = 0;
		boundary = -1;
	}
	else
	{
		gDrawLowerSky = 1;
		boundary = 256;
	}
	earlyBoundary = boundary;
	if ((depth[10] & 0x8000) == 0)
	{
		remaining = 4;
		do
		{
			int y = scratchpad.model.verts[packedIndices & 0x1F].vy;
			if (gDrawLowerSky)
			{
				if (y < boundary) boundary = y;
			}
			else if (boundary < y)
			{
				boundary = y;
			}
			--remaining;
			packedIndices >>= 5;
		}
		while (remaining >= 0);

		polyBlock = (unsigned char *)model->poly_block;
		scratchpad.model.model = model;
		scratchpad.model.depth_ptr = depth;
		for (polyIndex = 0; polyIndex < model->num_polys; ++polyIndex)
		{
			int textureId = HorizonTextures[horizontaboffset + polyIndex];
			scratchpad.model.poly = polyBlock;
			PlotSkyPoly(textureId);
			polyBlock += PolySizes[*polyBlock];
		}
		return boundary;
	}
	return earlyBoundary;
}

// [0x4fba0] [D] [A]
// NOTE: [A] psx-pc: gte_rtpt is PD_RotTransPers3 (Engine/psxdraw.c), the POLY_FT4 a PD_AddPoly at
// the same OT index.
// NOTE: [A] psx-pc: on the 3D path: Sky_RotTransPers3 keeps the view space vertices (sky_view), the
// quads are PD_AddPoly3 with PD_NODEPTHTEST (behind everything, as the OT puts them); the PSX
// screen tests are kept.
void PlotHorizonMDL(MODEL *model, int texture_offset)
{
	unsigned int *texture_indices = (unsigned int *)sky_dome_textures[texture_offset];
	int transformed = 0;
	DVECTOR *verts = scratchpad.model.verts;
	int red, green, blue;
	unsigned int tpageWord;
	int polyIndex;
	unsigned char *polyIdx;
	unsigned int textureId;

	if (model->num_vertices != 0)
	{
		while (transformed < model->num_vertices)
		{
			Sky_RotTransPers3((SVECTOR *)((char *)model->vertices + transformed * 8), transformed);
			transformed += 3;
			verts += 3;
		}
	}

	red = skyred - 20; green = skygreen - 20; blue = skyblue - 10;
	if (red < 0) red = 0;
	if (green < 0) green = 0;
	if (blue < 0) blue = 0;
	tpageWord = skytpage << 16;

	polyIdx = (unsigned char *)model->poly_block + 5;
	for (polyIndex = 0; polyIndex < model->num_polys; ++polyIndex)
	{
		if ((scratchpad.model.verts[polyIdx[-1]].vx < 0x200u
			|| scratchpad.model.verts[polyIdx[0]].vx < 0x200u
			|| scratchpad.model.verts[polyIdx[1]].vx < 0x200u
			|| scratchpad.model.verts[polyIdx[2]].vx < 0x200u)
			&& (scratchpad.model.verts[polyIdx[-1]].vy < 0x100u
				|| scratchpad.model.verts[polyIdx[0]].vy < 0x100u
				|| scratchpad.model.verts[polyIdx[1]].vy < 0x100u
				|| scratchpad.model.verts[polyIdx[2]].vy < 0x100u))
		{
			PD_VERT v[4];
			PD_VIEW p[4];
			UV *uv;

			textureId = *texture_indices + 8;
			uv = &skytexuv[textureId];
			v[0].r = red;
			v[0].g = green;
			v[0].b = blue;
			v[0].x = scratchpad.model.verts[polyIdx[2]].vx;
			v[0].y = scratchpad.model.verts[polyIdx[2]].vy;
			v[1].x = scratchpad.model.verts[polyIdx[-1]].vx;
			v[1].y = scratchpad.model.verts[polyIdx[-1]].vy;
			v[2].x = scratchpad.model.verts[polyIdx[1]].vx;
			v[2].y = scratchpad.model.verts[polyIdx[1]].vy;
			v[3].x = scratchpad.model.verts[polyIdx[0]].vx;
			v[3].y = scratchpad.model.verts[polyIdx[0]].vy;
			/* the texture is mapped mirrored: u3/v3 first */
			v[0].u = uv->u3; v[0].v = uv->v3;
			v[1].u = uv->u2; v[1].v = uv->v2;
			v[2].u = uv->u1; v[2].v = uv->v1;
			v[3].u = uv->u0; v[3].v = uv->v0;
			p[0] = sky_view[polyIdx[2]];
			p[1] = sky_view[polyIdx[-1]];
			p[2] = sky_view[polyIdx[1]];
			p[3] = sky_view[polyIdx[0]];
			PD_AddPoly3(4223, 4, PD_TEXTURED | PD_NODEPTHTEST, (unsigned short)(tpageWord >> 16), skyclut[textureId], v, p);
		}
		polyIdx += 20;
		++texture_indices;
	}
#if 0 // the PSX primitives
	unsigned int *texture_indices = (unsigned int *)sky_dome_textures[texture_offset];
	int transformed = 0;
	DVECTOR *verts = scratchpad.model.verts;
	int red, green, blue;
	unsigned int tpageWord;
	char *primptr = current->primptr;
	int polyIndex;
	unsigned char *polyIdx;
	unsigned int textureId;
	DB *db;

	if (model->num_vertices != 0)
	{
		while (transformed < model->num_vertices)
		{
			gte_ldv3((SVECTOR *)((char *)model->vertices + transformed * 8),
				(SVECTOR *)((char *)model->vertices + transformed * 8 + 8),
				(SVECTOR *)((char *)model->vertices + transformed * 8 + 16));
			gte_rtpt();
			gte_stsxy3(&verts[0], &verts[1], &verts[2]);
			transformed += 3;
			verts += 3;
		}
	}

	red = skyred - 20; green = skygreen - 20; blue = skyblue - 10;
	if (red < 0) red = 0;
	if (green < 0) green = 0;
	if (blue < 0) blue = 0;
	tpageWord = skytpage << 16;

	polyIdx = (unsigned char *)model->poly_block + 5;
	for (polyIndex = 0; polyIndex < model->num_polys; ++polyIndex)
	{
		if ((scratchpad.model.verts[polyIdx[-1]].vx < 0x200u
			|| scratchpad.model.verts[polyIdx[0]].vx < 0x200u
			|| scratchpad.model.verts[polyIdx[1]].vx < 0x200u
			|| scratchpad.model.verts[polyIdx[2]].vx < 0x200u)
			&& (scratchpad.model.verts[polyIdx[-1]].vy < 0x100u
				|| scratchpad.model.verts[polyIdx[0]].vy < 0x100u
				|| scratchpad.model.verts[polyIdx[1]].vy < 0x100u
				|| scratchpad.model.verts[polyIdx[2]].vy < 0x100u))
		{
			POLY_FT4 *poly = (POLY_FT4 *)primptr;
			UV *uv;

			textureId = *texture_indices + 8;
			uv = &skytexuv[textureId];
			setPolyFT4(poly);
			poly->r0 = red;
			poly->g0 = green;
			poly->b0 = blue;
			*(DVECTOR *)&poly->x0 = scratchpad.model.verts[polyIdx[2]];
			*(DVECTOR *)&poly->x1 = scratchpad.model.verts[polyIdx[-1]];
			*(DVECTOR *)&poly->x2 = scratchpad.model.verts[polyIdx[1]];
			*(DVECTOR *)&poly->x3 = scratchpad.model.verts[polyIdx[0]];
			/* the texture is mapped mirrored: u3/v3 first */
			poly->u0 = uv->u3; poly->v0 = uv->v3;
			poly->clut = skyclut[textureId];
			poly->u1 = uv->u2; poly->v1 = uv->v2;
			poly->tpage = tpageWord >> 16;
			poly->u2 = uv->u1; poly->v2 = uv->v1;
			poly->u3 = uv->u0; poly->v3 = uv->v0;
			db = current;
			addPrim(&db->ot[4223], poly);
			primptr += sizeof(POLY_FT4);
		}
		polyIdx += 20;
		++texture_indices;
	}
	current->primptr = primptr;
#endif
}

// [0x50024] [D] [A]
// NOTE: [A] psx-pc: the TILE is a PD_AddTile at the same OT index (Engine/psxdraw.c).
// NOTE: [A] psx-pc: on the 3D path the dome is projected with the float camera rotation and no
// translation (PD_SetObjectRot(NULL), the sky at infinity) in place of the integer inv_camera_matrix
// ScaleCamera set. The TILE that fills the screen below (or above) the horizon stays 2D, at the
// same OT index; it is added after the lower sky quads, so it is drawn under them, and its top is
// the floor of the projected boundary, so it overlaps them rather than leaving a gap.
void DrawSkyDome(void)
{
	int faceCount = 0;
	int minY = 256, maxY = 256;
	int boundaries[4];
	int i;
	unsigned char *colourBytes = (unsigned char *)&skycolour;

	PD_SetObjectRot(NULL);
	PD_SetTransVector(0, 0, 0);

	calc_sky_brightness();
	/* the faces are picked by unsigned compares (lhu, sltiu): camera_angle.vy is 0..4095 */
	if (gDoSkyDome == 1 && modelpointers[800] != 0)
	{
		if ((unsigned)((unsigned short)camera_angle.vy - 1450) >= 2251)
			PlotHorizonMDL(modelpointers[801], 0);
		if ((unsigned)((unsigned short)camera_angle.vy - 651) < 1799)
			PlotHorizonMDL(modelpointers[802], 1);
		if ((unsigned)((unsigned short)camera_angle.vy - 1701) < 1749)
			PlotHorizonMDL(modelpointers[803], 2);
		if ((unsigned)((unsigned short)camera_angle.vy - 400) >= 2301)
			PlotHorizonMDL(modelpointers[800], 3);
	}

	if ((unsigned)((unsigned short)camera_angle.vy - 1450) >= 2251)
		boundaries[0] = PlotLowerSky(modelpointers[0], 0), ++faceCount;
	if ((unsigned)((unsigned short)camera_angle.vy - 651) < 1799)
		boundaries[faceCount++] = PlotLowerSky(modelpointers[1], 12);
	if ((unsigned)((unsigned short)camera_angle.vy - 1701) < 1749)
		boundaries[faceCount++] = PlotLowerSky(modelpointers[2], 24);
	if ((unsigned)((unsigned short)camera_angle.vy - 400) >= 2301)
		boundaries[faceCount++] = PlotLowerSky(modelpointers[3], 36);

	if (gDrawLowerSky)
	{
		for (i = 0; i < faceCount; ++i)
			if (boundaries[i] < minY) minY = boundaries[i];
	}
	else
	{
		minY = 0;
		maxY = 0;
		for (i = 0; i < faceCount; ++i)
			if (maxY < boundaries[i]) maxY = boundaries[i];
	}

	if (minY != maxY)
	{
		if (gDoDawn || gDoDusk || gRainCount)
		{
			unsigned char *lookup = (unsigned char *)&HorizonLookup[skynum];
			colourBytes[0] = (skyred * lookup[0]) >> 7;
			colourBytes[1] = (skygreen * lookup[1]) >> 7;
			colourBytes[2] = (skyblue * lookup[2]) >> 7;
		}
		/* x 0, y minY, w 512, h maxY, as the original sets them */
		PD_AddTile(4223, 0, 0, minY, 512, maxY, PD_RGB(colourBytes[0], colourBytes[1], colourBytes[2]));
	}
#if 0 // the PSX primitive
	if (minY != maxY)
	{
		prim = (TILE *)current->primptr;
		setTile(prim);
		if (gDoDawn || gDoDusk || gRainCount)
		{
			unsigned char *lookup = (unsigned char *)&HorizonLookup[skynum];
			colourBytes[0] = (skyred * lookup[0]) >> 7;
			colourBytes[1] = (skygreen * lookup[1]) >> 7;
			colourBytes[2] = (skyblue * lookup[2]) >> 7;
		}
		/* only r, g, b: the code byte stays */
		prim->r0 = colourBytes[0];
		prim->g0 = colourBytes[1];
		prim->b0 = colourBytes[2];
		prim->h = maxY;
		db = current;
		prim->x0 = 0; prim->y0 = minY; prim->w = 512;
		addPrim(&db->ot[4223], prim);
		db->primptr += sizeof(TILE);
	}
#endif
}
