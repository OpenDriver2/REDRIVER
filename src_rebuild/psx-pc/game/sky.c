#include "driver.h"
/* IDA folder: GAME\SKY.C, addresses 0x473F0-0x50374 (DisplaySun at 0x473F0, the rest from 0x4ED34).
   Driver 1 PSX - the sun, SKY.BIN loading, the horizon dome and sky fill.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */

/* [A] psx-pc: the PC drawing (docs/psx_pc_render.md, wave 2 package S): the sky through Glide as
   the PC DrawHorizon (map.c 0x4f178a) draws it */
#include "pc_types.h"
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/polydraw.h"
#include "game/testmath.h"
#include "D3DGlide/glide_ptrs.h"
#include "D3DGlide/glide_gl.h"

/* NOTE: [A] psx-pc: game/asmmath.h declares the PC float math only where pc_types.h came before it */
void MatrixRotate(VECTOR4 *v);

/* [A] psx-pc: the Glide helpers of shadow.c */
extern void PcViewPoly(int n, const VECTOR4 *p, const float *s, const float *t, const float *rgb);
extern void PcSetTexturedState(int tpage, int clut);
extern void PcSetFlatState(void);
extern void PcSetTrans(int trans);
extern void PcScreenQuad(GrVertex *v);

#define PC_TRANS_NONE			0		/* the PC transparencies (polydraw SetTransparency) */
#define PC_TRANS_ADD			3
#define PC_NEAR_Z				50.0f	/* the PC near plane (polydraw NEAR_CLIP_Z, DrawLensFlare) */
#define PSX_SCREEN_HEIGHT		240.0f	/* the PSX draw area: 512 x 240, geometry offset 256, 120 */
#define PSX_TO_PC_X				(640.0f / 512.0f)	/* a PSX pixel in PC 640 x 480 pixels */
#define PSX_TO_PC_Y				(480.0f / 240.0f)
#define PSX_COLOUR_SCALE		2.0f	/* the PSX textured colour 128 = 1.0 (the Glide 255) */
#define SKY_DEPTH_BIAS			0x7FFF	/* DrawHorizon: behind everything drawn */
#define SUN_OOW					(1.0f / (32000 * 2.0415f))	/* DrawLensFlare: the sun's DisplayFlare */
#define SKY_MAX_QUADS			64		/* 4 x 4 dome quads, 4 x 12 lower sky quads */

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

// [A] psx-pc: the sky models projected for the PC drawing. The view vertices (the camera
// rotation alone: the sky is at infinity) and their screen positions in PC pixels, by the vertex
// index of the model (scratchpad.model.verts on the PSX). PlotLowerSky projects
// num_vertices + 3 of them.
#define SKY_VIEW_COUNT	(127 + 3)
static VECTOR4 sky_view[SKY_VIEW_COUNT];
static float sky_sx[SKY_VIEW_COUNT];
static float sky_sy[SKY_VIEW_COUNT];

// [A] psx-pc: the sky quads of the frame, drawn by DrawSkyDome in the order the PSX OT draws them
// (the last added first)
typedef struct SKY_QUAD
{
	VECTOR4 p[4];			// perimeter order
	float s[4];
	float t[4];
	float rgb[3];
	unsigned short clut;
} SKY_QUAD;

static SKY_QUAD sky_quads[SKY_MAX_QUADS];
static int sky_quad_count;

// [A]
// psx-pc: the PC screen y of a PSX screen row (the PSX 240 rows over clipymin .. clipymax, the
// framing of the PC projection)
static float SkyPcY(int psx_y)
{
	return clipymin + (float)psx_y * (clipymax - clipymin) / PSX_SCREEN_HEIGHT;
}

// [A]
// psx-pc: RotTransPers3 of the sky: the three vertices v[0..2] rotated by the camera
// (CurrentRotationMatrix = &inv_camera_matrix_f, no translation) into sky_view[i..i+2] and
// projected as the PC does (DIST, ooz_table) into sky_sx / sky_sy. As the GTE, the division is
// capped where z < scr_z / 2 (behind or near the eye), so those points stay on their side of the
// screen for the PSX tests. Returns the quarter of the third z, as RotTransPers3.
static int Sky_RotTransPers3(const SVECTOR *v, int i)
{
	VECTOR4 w;
	float z;
	float scale;
	int iz;
	int sz = 0;
	int k;

	for (k = 0; k < 3; k++)
	{
		w.vx = (float)v[k].vx;
		w.vy = (float)v[k].vy;
		w.vz = (float)v[k].vz;
		w.vw = 0.0f;

		MatrixRotate(&w);

		sz = (int)w.vz;

		if (sz < 0)
			sz = 0;
		else if (sz > 0xFFFF)
			sz = 0xFFFF;

		if (i + k >= SKY_VIEW_COUNT)
			continue;

		z = w.vz;

		if (z < (float)(scr_z / 2))
			z = (float)(scr_z / 2);

		iz = (int)z;

		if (iz < 1)
			iz = 1;
		else if (iz >= OOZ_TABLE_SIZE)
			iz = OOZ_TABLE_SIZE - 1;

		scale = ooz_table[iz] * DIST;

		sky_view[i + k] = w;
		sky_sx[i + k] = w.vx * scale + screen_xmid - VERTEX_SNAPPER;
		sky_sy[i + k] = w.vy * scale + screen_ymid - VERTEX_SNAPPER;
	}

	return sz >> 2;
}

// [A]
// psx-pc: a sky quad (the PSX vertex indices a, b, c, d in perimeter order, their texel u, v)
// for DrawSkyDome
static void Sky_AddQuad(const int *idx, const float *s, const float *t, int r, int g, int b, unsigned short clut)
{
	SKY_QUAD *q;
	float c;
	float smin, smax, tmin, tmax;
	int filtered;
	int k;

	if (sky_quad_count >= SKY_MAX_QUADS)
		return;

	q = &sky_quads[sky_quad_count++];

	smin = smax = s[0];
	tmin = tmax = t[0];

	for (k = 1; k < 4; k++)
	{
		if (s[k] < smin) smin = s[k];
		if (s[k] > smax) smax = s[k];
		if (t[k] < tmin) tmin = t[k];
		if (t[k] > tmax) tmax = t[k];
	}

	// NOTE: [A] psx-pc: with the bilinear filter the texture coordinates go half a texel in from
	// the edges of the quad's texels, so the filter does not take the next picture of the sky page
	// (the PSX samples single texels; the PC sky textures were pictures of their own)
	filtered = gBilinearFiltering;

	for (k = 0; k < 4; k++)
	{
		q->p[k] = sky_view[idx[k] < SKY_VIEW_COUNT ? idx[k] : 0];
		q->s[k] = s[k];
		q->t[k] = t[k];

		if (filtered)
		{
			if (smax > smin)
				q->s[k] += s[k] == smin ? 0.5f : (s[k] == smax ? -0.5f : 0.0f);

			if (tmax > tmin)
				q->t[k] += t[k] == tmin ? 0.5f : (t[k] == tmax ? -0.5f : 0.0f);
		}
	}

	c = (float)r * PSX_COLOUR_SCALE;
	q->rgb[0] = c > 255.0f ? 255.0f : c;
	c = (float)g * PSX_COLOUR_SCALE;
	q->rgb[1] = c > 255.0f ? 255.0f : c;
	c = (float)b * PSX_COLOUR_SCALE;
	q->rgb[2] = c > 255.0f ? 255.0f : c;
	q->clut = clut;
}

// [A]
// psx-pc: a screen quad of the sun (PSX order: top left, top right, bottom left, bottom right),
// centred on cx, cy, its corners the PSX screen offsets (dx[k], dy[k] PSX pixels) in PC pixels
static void Sky_SunQuad(float cx, float cy, const int *dx, const int *dy, const UV *uv, float r, float g, float b)
{
	GrVertex v[4];
	float kx;
	float ky;
	int k;

	// a PSX pixel in PC pixels: the PC projection's scale (ooz_table[1] = the screen scale)
	kx = PSX_TO_PC_X * ooz_table[1];
	ky = PSX_TO_PC_Y * ooz_table[1];

	memset(v, 0, sizeof(v));

	for (k = 0; k < 4; k++)
	{
		v[k].x = cx + (float)dx[k] * kx;
		v[k].y = cy + (float)dy[k] * ky;
		v[k].oow = SUN_OOW;
		v[k].r = r;
		v[k].g = g;
		v[k].b = b;
	}

	v[0].tmuvtx[0].sow = (float)uv->u0 * SUN_OOW;
	v[0].tmuvtx[0].tow = (float)uv->v0 * SUN_OOW;
	v[1].tmuvtx[0].sow = (float)uv->u1 * SUN_OOW;
	v[1].tmuvtx[0].tow = (float)uv->v1 * SUN_OOW;
	v[2].tmuvtx[0].sow = (float)uv->u2 * SUN_OOW;
	v[2].tmuvtx[0].tow = (float)(uv->v2 - 1) * SUN_OOW;
	v[3].tmuvtx[0].sow = (float)uv->u3 * SUN_OOW;
	v[3].tmuvtx[0].tow = (float)(uv->v3 - 1) * SUN_OOW;

	PcScreenQuad(v);
}

// [0x473F0] [D] [A]
// NOTE: [A] psx-pc: drawn through Glide as the PC sun (DrawLensFlare 0x4b594d, DisplayFlare): the
// sun (moon at night) by the float camera rotation alone (it is at infinity), projected as the PC
// does (DIST, ooz_table; none nearer than 50), the sun and the flare screen quads of the PSX sizes
// (PSX pixels in PC pixels) at the PC sun's depth (oow 1 / (32000 * 2.0415), depth tested: behind
// what is drawn, over the sky, which writes no depth). The sun opaque (its texel 0 cut by the
// alpha test), the flare additive (ABR 1 of tpage | 0x20); the textures by SetPsxTexture, the
// PSX colours x 2 (textured 128 = 1.0), the far fade off (as the PC sun). The null POLY_FT3 that
// set the draw mode is left out.
// pos (the integer projection of DrawLensFlare) is not used for the placement.
// NOTE: guess: DrawLensFlare calls this by day only (sun_position); the moon is taken at night
// for completeness.
void DisplaySun(DVECTOR *pos, CVECTOR *col, int size, int flare_col)
{
	static const int sun_dx[4] = { -12, 12, -12, 12 };
	static const int sun_dy[4] = { -10, -10, 10, 10 };
	VECTOR4 c;
	SVECTOR *src;
	float scale;
	float cx, cy;
	float fr, fb;
	int fdx[4], fdy[4];
	int dx, dy;
	int sn, cs;
	int iz;

	(void)pos; (void)col; (void)size;

	src = gNight ? &moon_position : &sun_position;

	CurrentRotationMatrix = &inv_camera_matrix_f;

	c.vx = (float)src->vx;
	c.vy = (float)src->vy;
	c.vz = (float)src->vz;
	c.vw = 0.0f;

	MatrixRotate(&c);

	if (c.vz < PC_NEAR_Z)
		return;

	iz = (int)c.vz;

	if (iz >= OOZ_TABLE_SIZE)
		iz = OOZ_TABLE_SIZE - 1;

	scale = DIST * ooz_table[iz];
	cx = screen_xmid - VERTEX_SNAPPER + c.vx * scale;
	cy = screen_ymid - VERTEX_SNAPPER + c.vy * scale;

	/* the sun is past far_clip on purpose: no far fade, as the PC (glaunch.c SetFarFade(0) before
	   the sun) */
	SetFarFade(0);

	PcSetTexturedState(sun_texture.tpageid | 0x20, sun_texture.clutid);
	PcSetTrans(PC_TRANS_NONE);
	Sky_SunQuad(cx, cy, sun_dx, sun_dy, &sun_texture.coords, 255.0f, 255.0f, 255.0f);	/* 0x80 x 2 */

	/* rcossin_tbl[camera_angle.vy & 0x1ffe] and the next entry */
	sn = RSIN(camera_angle.vy >> 1);
	cs = RCOS(camera_angle.vy >> 1);
	dx = (-35 * (cs - sn)) >> 12;
	dy = (-35 * (cs + sn)) >> 12;

	fdx[0] = (3 * dx) >> 1;		fdy[0] = dy;
	fdx[1] = -((3 * dy) >> 1);	fdy[1] = dx;
	fdx[2] = (3 * dy) >> 1;		fdy[2] = -dx;
	fdx[3] = -((3 * dx) >> 1);	fdy[3] = -dy;

	fr = (float)(flare_col >> 1) * PSX_COLOUR_SCALE;
	fb = (float)(flare_col >> 2) * PSX_COLOUR_SCALE;

	if (fr > 255.0f)
		fr = 255.0f;

	if (fb > 255.0f)
		fb = 255.0f;

	PcSetTexturedState(flare_texture.tpageid | 0x20, flare_texture.clutid);
	PcSetTrans(PC_TRANS_ADD);
	Sky_SunQuad(cx, cy, fdx, fdy, &flare_texture.coords, fr, fr, fb);

	SetFarFade(1);
#if 0 // the PSX primitives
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
#endif
}

// [0x4ED34] [D] [A]
// NOTE: [A] psx-pc: the CLUTs and the pixels go to the texture store (LoadClutImage,
// LoadTPageImage, Engine/3dfx/tset.c) instead of LoadImage; no DrawSync.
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

		LoadClutImage(&skyclutpos, clut);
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

		LoadTPageImage(&rect, pix);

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

		// [A] psx-pc: DrawSync(0) left out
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

// [A]
// psx-pc: whether any of the 4 sky vertices idx[] passes a screen test (PC pixels)
#define SKY_ANY4(idx, cond_x) \
	((cond_x)(idx[0]) || (cond_x)(idx[1]) || (cond_x)(idx[2]) || (cond_x)(idx[3]))

static int Sky_OnTop(int i)		{ return sky_sy[i] >= clipymin; }
static int Sky_OnLeft(int i)	{ return sky_sx[i] >= clipxmin; }
static int Sky_OnRight(int i)	{ return sky_sx[i] <= clipxmax; }
static int Sky_InX(int i)		{ return sky_sx[i] >= clipxmin && sky_sx[i] < clipxmax; }
static int Sky_InY256(int i)	{ return sky_sy[i] >= clipymin && sky_sy[i] < SkyPcY(256); }

// [0x4F34C] [D] [A]
// NOTE: [A] psx-pc: the quad goes to the sky quads of the frame (Sky_AddQuad), which DrawSkyDome
// draws through Glide as the PC DrawHorizon does; the view vertices of the PC projection
// (Sky_RotTransPers3). The PSX screen tests are kept in PC pixels: y not above the top
// (clipymin), x not all left of clipxmin or right of clipxmax (the PSX 0 and 512, so a wider
// PC screen still gets its sides).
void PlotSkyPoly(int skytexnum)
{
	unsigned char *poly = scratchpad.model.poly;
	int idx[4];
	float s[4], t[4];
	UV *uv;
	int k;

	// the PSX quad poly[4] (u2 v2), poly[5] (u3 v3), poly[7] (u0 v0), poly[6] (u1 v1) in
	// perimeter order from its vertex 1, so the fan splits it as the PSX does (1-2)
	idx[0] = poly[5];
	idx[1] = poly[6];
	idx[2] = poly[7];
	idx[3] = poly[4];

	for (k = 0; k < 4; k++)
	{
		if (idx[k] >= SKY_VIEW_COUNT)
			return;
	}

	if (SKY_ANY4(idx, Sky_OnTop) && SKY_ANY4(idx, Sky_OnLeft) && SKY_ANY4(idx, Sky_OnRight))
	{
		uv = &skytexuv[skytexnum];
		s[0] = uv->u3; t[0] = uv->v3;
		s[1] = uv->u1; t[1] = uv->v1;
		s[2] = uv->u0; t[2] = uv->v0;
		s[3] = uv->u2; t[3] = uv->v2;
		Sky_AddQuad(idx, s, t, skyred, skygreen, skyblue, skyclut[skytexnum]);
	}
#if 0 // the PSX primitive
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
#endif
}

// [0x4F7C8] [D] [A]
// NOTE: [A] psx-pc: RotTransPers3 is Sky_RotTransPers3, the PC projection with the float camera
// rotation (DrawSkyDome); the screen positions are PC pixels (sky_sx / sky_sy), not written to
// scratchpad.model.verts. The boundary (the screen y of the top of the lower sky) is in PC pixels
// too: the PSX 256 and -1 are the PC y of those PSX rows (SkyPcY).
// NOTE: psx-pc: guess: scratchpad.model.verts is scratch memory the step does not read after the
// drawing, so leaving the PSX screen positions out of it does not change the step.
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

	if (sky_sy[11] < sky_sy[10] || depth[10] < 0)
	{
		gDrawLowerSky = 0;
		boundary = (int)SkyPcY(-1);
	}
	else
	{
		gDrawLowerSky = 1;
		boundary = (int)SkyPcY(256);
	}
	earlyBoundary = boundary;
	if ((depth[10] & 0x8000) == 0)
	{
		remaining = 4;
		do
		{
			int y = (int)sky_sy[packedIndices & 0x1F];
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

// [0x4FBA0] [D] [A]
// NOTE: [A] psx-pc: gte_rtpt is Sky_RotTransPers3 (the PC projection with the float camera
// rotation), the POLY_FT4 a quad of the frame (Sky_AddQuad) that DrawSkyDome draws through Glide.
// The PSX screen tests are kept in PC pixels: x within clipxmin .. clipxmax (the PSX 0 .. 512),
// y from clipymin to the PC y of the PSX row 256 (SkyPcY).
void PlotHorizonMDL(MODEL *model, int texture_offset)
{
	unsigned int *texture_indices = (unsigned int *)sky_dome_textures[texture_offset];
	int transformed = 0;
	int red, green, blue;
	int polyIndex;
	unsigned char *polyIdx;
	unsigned int textureId;
	int idx[4];
	float s[4], t[4];
	int k;

	if (model->num_vertices != 0)
	{
		while (transformed < model->num_vertices)
		{
			Sky_RotTransPers3((SVECTOR *)((char *)model->vertices + transformed * 8), transformed);
			transformed += 3;
		}
	}

	red = skyred - 20; green = skygreen - 20; blue = skyblue - 10;
	if (red < 0) red = 0;
	if (green < 0) green = 0;
	if (blue < 0) blue = 0;

	polyIdx = (unsigned char *)model->poly_block + 5;
	for (polyIndex = 0; polyIndex < model->num_polys; ++polyIndex)
	{
		// the PSX quad idx[2] (u3 v3), idx[-1] (u2 v2), idx[1] (u1 v1), idx[0] (u0 v0) in
		// perimeter order from its vertex 1, so the fan splits it as the PSX does (1-2)
		idx[0] = polyIdx[-1];
		idx[1] = polyIdx[0];
		idx[2] = polyIdx[1];
		idx[3] = polyIdx[2];

		for (k = 0; k < 4 && idx[k] < SKY_VIEW_COUNT; k++)
			;

		if (k == 4 && SKY_ANY4(idx, Sky_InX) && SKY_ANY4(idx, Sky_InY256))
		{
			UV *uv;

			textureId = *texture_indices + 8;
			uv = &skytexuv[textureId];
			/* the texture is mapped mirrored: u3/v3 first */
			s[0] = uv->u2; t[0] = uv->v2;
			s[1] = uv->u0; t[1] = uv->v0;
			s[2] = uv->u1; t[2] = uv->v1;
			s[3] = uv->u3; t[3] = uv->v3;
			Sky_AddQuad(idx, s, t, red, green, blue, skyclut[textureId]);
		}
		polyIdx += 20;
		++texture_indices;
	}
#if 0 // the PSX primitives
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
#endif
}

// [A]
// psx-pc: the TILE of DrawSkyDome: a flat screen rectangle (PC pixels) at the far depth
static void Sky_FillRect(float x0, float y0, float x1, float y1, int r, int g, int b)
{
	GrVertex v[4];
	float oow;
	int k;

	oow = ooz_table[OOZ_TABLE_SIZE - 1];

	memset(v, 0, sizeof(v));

	for (k = 0; k < 4; k++)
	{
		v[k].x = (k & 1) ? x1 : x0;
		v[k].y = (k & 2) ? y1 : y0;
		v[k].oow = oow;
		v[k].r = (float)r;
		v[k].g = (float)g;
		v[k].b = (float)b;
	}

	PcSetFlatState();
	PcSetTrans(PC_TRANS_NONE);
	PcScreenQuad(v);
}

// [0x50024] [D] [A]
// NOTE: [A] psx-pc: drawn through Glide as the PC DrawHorizon (map.c 0x4f178a) draws the sky:
// after the world (main.c calls it there, as the PC frame), the camera rotation alone
// (CurrentRotationMatrix = &inv_camera_matrix_f, the PSX ScaleCamera matrix), no depth write
// (EnableDepthMask(0)), grDepthBiasLevel(0x7FFF) (the sky's depth past the world: it shows only
// where nothing was drawn), gl_SetFullFog around it. The PSX models and textures as they are: the
// quads PlotHorizonMDL / PlotSkyPoly collected (the sky texture pages and CLUTs of LoadSky by
// SetPsxTexture, opaque, the PSX colour x 2), the TILE a flat rectangle at the far depth (its
// colour as it is: untextured). They are drawn in the order the PSX OT draws them (all at 4223:
// the last added first), so the TILE under the lower sky quads. The boundaries are PC pixels
// (PlotLowerSky); the TILE spans clipxmin .. clipxmax (the PSX 0 .. 512) and, as the PSX, from minY
// down by maxY less the top of the screen, cut at clipymax.
void DrawSkyDome(void)
{
	int faceCount = 0;
	int minY, maxY;
	int boundaries[4];
	int i;
	int k;
	int depth_mask;
	float bottom;
	float rgb[12];
	SKY_QUAD *q;
	unsigned char *colourBytes = (unsigned char *)&skycolour;

	minY = maxY = (int)SkyPcY(256);
	sky_quad_count = 0;

	CurrentRotationMatrix = &inv_camera_matrix_f;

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
		minY = (int)SkyPcY(0);
		maxY = minY;
		for (i = 0; i < faceCount; ++i)
			if (maxY < boundaries[i]) maxY = boundaries[i];
	}

	depth_mask = EnableDepthMask(0);
	grDepthBiasLevel(SKY_DEPTH_BIAS);
	gl_SetFullFog(1);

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
		bottom = (float)minY + ((float)maxY - SkyPcY(0));

		if (bottom > clipymax)
			bottom = clipymax;

		if (bottom > (float)minY)
			Sky_FillRect(clipxmin, (float)minY, clipxmax, bottom, colourBytes[0], colourBytes[1], colourBytes[2]);
	}

	PcSetTrans(PC_TRANS_NONE);

	for (i = sky_quad_count - 1; i >= 0; i--)
	{
		q = &sky_quads[i];

		for (k = 0; k < 4; k++)
		{
			rgb[k * 3 + 0] = q->rgb[0];
			rgb[k * 3 + 1] = q->rgb[1];
			rgb[k * 3 + 2] = q->rgb[2];
		}

		PcSetTexturedState(skytpage, q->clut);
		PcViewPoly(4, q->p, q->s, q->t, rgb);
	}

	gl_SetFullFog(0);
	grDepthBiasLevel(0);
	EnableDepthMask(depth_mask);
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
