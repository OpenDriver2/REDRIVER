#include "pc_types.h"		// [A] psx-pc: the PC types (VECTOR4) of the effects drawing
#include "driver.h"
/* IDA folder: GAME\EFFECTS.C, addresses 0x49538-0x4A718.
   Driver 1 PSX - rain, snow, splashes, wet road light reflections and lightning. */

#include "../dr_types.h"

/* rain and snow drops */
#define DROP_MIN_Z				151		/* drops are drawn from this depth ... */
#define DROP_Z_RANGE			850		/* ... to DROP_MIN_Z + DROP_Z_RANGE - 1; others are freed */
#define DROP_SCREEN_LEFT		(-100)	/* drops off this screen area are freed */
#define DROP_SCREEN_RIGHT		613
#define DROP_SCREEN_TOP			(-50)
#define DROP_SCREEN_BOTTOM		241
#define RAIN_FALL_SPEED			30
#define RAIN_BRIGHTNESS			70		/* minus the player's wheel speed, down to RAIN_MIN_BRIGHTNESS */
#define RAIN_MIN_BRIGHTNESS		50
#define RAIN_NIGHT_DIM			15
#define SNOW_FALL_SPEED			6
#define SNOW_FLAKE_SIZE			2		/* a flake is a 4x4 quad stretched from its last position */
#define SNOW_BRIGHTNESS			150
#define SNOW_MIN_BRIGHTNESS		30

/* splashes */
#define SPLASH_MAX_DENSITY		31		/* (gRainCount + gSnowCount) / 4 is capped ... */
#define SPLASH_MAX_RATE			90		/* ... to this rate */
#define SPLASH_SIZE				12
#define SPLASH_RAND(seed)		((seed) * 0x19660Du + 0x3C6EF35Fu)	/* LCG step, as REDRIVER2 RAND */

/* light reflections */
#define REFLECTION_MIN_WETNESS	10
#define REFLECTION_MIN_Z		150
#define REFLECTION_LENGTH		250		/* the streak runs this far (+ depth / 8) down the screen */

/* lightning */
#define LIGHTNING_WAIT			(-10)	/* below this LightningTimer restarts from rand() */
#define LIGHTNING_HAZE_OT		(OTSIZE - 2)
#define NIGHT_AMBIENT_MAX		128
#define LIGHTNING_HAZE			50		/* add_haze top colour */
#define LIGHTNING_FLASH			12		/* frames of the bright flash (lightning) */


/* [A] psx-pc: the PC effects drawing of debris.c (docs/psx_pc_render.md, package E): the integer
   projection of the PSX drawing (EfxRtps: screen xy and z for the culling and the OT index), the
   view space positions with the float camera of the PC drawing, the effects list drawn through
   Glide (EfxAddPoly; DisplayEffects at the end of HandleDebris) */
typedef struct EFX_VERT
{
	short x;
	short y;
	unsigned char u;
	unsigned char v;
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char pad;
} EFX_VERT;

#define EFX_SEMITRANS		0x01
#define EFX_SHADETEX		0x02
#define EFX_TEXTURED		0x04
#define EFX_GOURAUD			0x08
#define EFX_DECAL			0x20
#define EFX_NODEPTHTEST		0x40
#define EFX_SCREEN			0x80

extern void EfxSetRotMatrix(const IMATRIX *m);
extern void EfxSetTransVector(int x, int y, int z);
extern int EfxRtps(const SVECTOR *v, EFX_VERT *out);
extern void EfxSetQuadUV(EFX_VERT *p, const TEXTURE_DETAILS *tex);
extern void EfxAddPoly(int ot, int n, int flags, unsigned short tpage, unsigned short clut, const EFX_VERT *v, const VECTOR4 *view);
extern void EfxReadCamera(void);
extern void EfxCamView(float x, float y, float z, VECTOR4 *out);
extern void EfxCamObjView(const VECTOR4 *c, const IMATRIX *obj, const SVECTOR *v, VECTOR4 *out);
extern void EfxLocalView(const VECTOR4 *c, const IMATRIX *m, const SVECTOR *v, VECTOR4 *out);
extern void EfxScreenView(const VECTOR4 *c, float dx, float dy, VECTOR4 *out);

/* Data owned by this file: the IDB types and initial values, in address order. */
int LightningTimer = 10;	/* 0x96AAC */
int splashColour = 1644825;	/* 0x96C40 */
int splashRandomSeed = 9990948;	/* 0x96C44 */

// [0x49538] [D]
void SetupRain(void)
{
	gNextRainDrop = 0;

	do
	{
		gRainAlloc[gNextRainDrop] = gNextRainDrop;
		gRain[gNextRainDrop].oldposition.pad = gNextRainDrop;
		gNextRainDrop++;
	} while (gNextRainDrop < MAX_RAIN_DROPS);

	gNextRainDrop = 0;
}

// [0x49590] [D] [A]
// A rain drop is a POLY_GT3 line from its last screen position (oldposition x/y, dark) to the
// new one (lit). A drop seen for the first time (no last position) only records it.
// NOTE: as in the original, the tpage word is (tpageid | 0x200000) OR u1/v1, so the tpage is
// 0x20 and tpageid lands in u1/v1. Kept.
// NOTE: [A] psx-pc: the PC effects drawing (debris.c): the integer projection (EfxRtps); the
// POLY_GT3 is a triangle of the effects list (EfxAddPoly) at the same OT index, at its depth: the
// new end its position
// in view space with the float camera, the other corners their PSX screen offsets from it scaled
// by z / scr_z (EfxScreenView; the last position is a screen point). The integer projection stays
// for the culling, the OT index and the drop allocation.
// NOTE: [A] psx-pc: the drop is drawn untextured (additive, dark to lit): its tpage 0x20 is VRAM
// page 0, the PSX frame buffer, which psx-pc has no texels of (every texel would be cut); on the
// PSX it blended whatever the frame buffer held there.
void DrawRainDrops(void)
{
	RAIN_TYPE *RainPtr;
	EFX_VERT p[3];
	VECTOR4 c;
	VECTOR4 view[3];
	int count;
	int bright;
	unsigned int col;
	int oldxy;
	int z;
	SVECTOR pos;
	IVECTOR Wind;

	if (gNextRainDrop == 0)
		return;

	GetSmokeDrift(&Wind);

	if (cameraview == 1)
		bright = RAIN_BRIGHTNESS;
	else
		bright = RAIN_BRIGHTNESS - (short)(car_data[0].wheel_speed >> 16);

	if (bright < RAIN_MIN_BRIGHTNESS)
		bright = RAIN_MIN_BRIGHTNESS;

	if (gNight != 0)
		bright -= RAIN_NIGHT_DIM;

	/* the original builds one colour word; a level above 255 spills into the next bytes */
	col = (bright >> 1) | ((bright >> 1) << 8);
	col |= col << 16;

	if (NoRainIndoors == 0)
		DisplaySplashes();

	EfxReadCamera();
	EfxSetRotMatrix(&inv_camera_matrix);
	EfxSetTransVector(dummy.vx, dummy.vy, dummy.vz);

	RainPtr = gRain;

	for (count = gNextRainDrop - 1; count != -1; count--)
	{
		if (pauseflag == 0)
		{
			RainPtr->position.vy += RAIN_FALL_SPEED;
			RainPtr->position.vx -= 2 * Wind.vx;
			RainPtr->position.vz -= 2 * Wind.vz;
		}

		pos.vx = RainPtr->position.vx - camera_position.vx;
		pos.vy = RainPtr->position.vy - camera_position.vy;
		pos.vz = RainPtr->position.vz - camera_position.vz;

		oldxy = RainPtr->oldposition.vx | RainPtr->oldposition.vy;

		z = EfxRtps(&pos, &p[2]);
		EfxCamView(pos.vx, pos.vy, pos.vz, &c);

		p[0].r = 0;
		p[0].g = 0;
		p[0].b = 0;
		p[1].r = col;
		p[1].g = col >> 8;
		p[1].b = col >> 16;
		p[2].r = col;
		p[2].g = col >> 8;
		p[2].b = col >> 16;

		p[0].x = RainPtr->oldposition.vx;
		p[0].y = RainPtr->oldposition.vy;

		if ((unsigned int)(z - DROP_MIN_Z) < DROP_Z_RANGE &&
			p[2].x >= DROP_SCREEN_LEFT && p[2].x < DROP_SCREEN_RIGHT &&
			p[2].y >= DROP_SCREEN_TOP && p[2].y < DROP_SCREEN_BOTTOM)
		{
			RainPtr->oldposition.vx = p[2].x;
			RainPtr->oldposition.vy = p[2].y;

			if (oldxy != 0)
			{
				p[0].u = light_texture.coords.u0;
				p[0].v = light_texture.coords.v0;

				p[1].u = light_texture.coords.u1 | (light_texture.tpageid & 0xFF);
				p[1].v = light_texture.coords.v1 | (light_texture.tpageid >> 8);

				p[2].u = light_texture.coords.u2;
				p[2].v = light_texture.coords.v2;

				p[1].y = p[2].y;
				p[1].x = p[2].x - ((z >> 10) - 2);

				EfxScreenView(&c, (float)(p[0].x - p[2].x), (float)(p[0].y - p[2].y), &view[0]);
				EfxScreenView(&c, (float)(p[1].x - p[2].x), (float)(p[1].y - p[2].y), &view[1]);
				view[2] = c;

				/* [A] psx-pc: untextured (see the NOTE above) */
				EfxAddPoly(z >> 3, 3, EFX_GOURAUD | EFX_SEMITRANS, TPAGE_SEMITRANS_ADD, light_texture.clutid, p, view);
			}
		}
		else
		{
			gRainAlloc[--gNextRainDrop] = RainPtr->oldposition.pad;
		}

		RainPtr++;
	}
#if 0 // the PSX primitives
	RAIN_TYPE *RainPtr;
	POLY_GT3 *poly;
	DB *db;
	int count;
	int bright;
	unsigned int col;
	int oldxy;
	int z;
	SVECTOR pos;
	VECTOR Wind;

	if (gNextRainDrop == 0)
		return;

	GetSmokeDrift(&Wind);

	if (cameraview == 1)
		bright = RAIN_BRIGHTNESS;
	else
		bright = RAIN_BRIGHTNESS - (short)(car_data[0].wheel_speed >> 16);

	if (bright < RAIN_MIN_BRIGHTNESS)
		bright = RAIN_MIN_BRIGHTNESS;

	if (gNight != 0)
		bright -= RAIN_NIGHT_DIM;

	/* the original builds one colour word; a level above 255 spills into the next bytes */
	col = (bright >> 1) | ((bright >> 1) << 8);
	col |= col << 16;

	if (NoRainIndoors == 0)
		DisplaySplashes();

	gte_SetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	RainPtr = gRain;

	for (count = gNextRainDrop - 1; count != -1; count--)
	{
		if (pauseflag == 0)
		{
			RainPtr->position.vy += RAIN_FALL_SPEED;
			RainPtr->position.vx -= 2 * Wind.vx;
			RainPtr->position.vz -= 2 * Wind.vz;
		}

		pos.vx = RainPtr->position.vx - camera_position.vx;
		pos.vy = RainPtr->position.vy - camera_position.vy;
		pos.vz = RainPtr->position.vz - camera_position.vz;

		oldxy = RainPtr->oldposition.vx | RainPtr->oldposition.vy;
		poly = (POLY_GT3 *)current->primptr;

		gte_ldv0(&pos);
		gte_rtps();

		setPolyGT3(poly);
		setSemiTrans(poly, 1);

		poly->r0 = 0;
		poly->g0 = 0;
		poly->b0 = 0;
		poly->r1 = col;
		poly->g1 = col >> 8;
		poly->b1 = col >> 16;
		poly->p1 = col >> 24;
		poly->r2 = col;
		poly->g2 = col >> 8;
		poly->b2 = col >> 16;
		poly->p2 = col >> 24;

		poly->x0 = RainPtr->oldposition.vx;
		poly->y0 = RainPtr->oldposition.vy;

		gte_stsz(&z);
		gte_stsxy(&poly->x2);

		if ((unsigned int)(z - DROP_MIN_Z) < DROP_Z_RANGE &&
			poly->x2 >= DROP_SCREEN_LEFT && poly->x2 < DROP_SCREEN_RIGHT &&
			poly->y2 >= DROP_SCREEN_TOP && poly->y2 < DROP_SCREEN_BOTTOM)
		{
			RainPtr->oldposition.vx = poly->x2;
			RainPtr->oldposition.vy = poly->y2;

			if (oldxy != 0)
			{
				poly->u0 = light_texture.coords.u0;
				poly->v0 = light_texture.coords.v0;
				poly->clut = light_texture.clutid;

				poly->u1 = light_texture.coords.u1 | (light_texture.tpageid & 0xFF);
				poly->v1 = light_texture.coords.v1 | (light_texture.tpageid >> 8);
				poly->tpage = TPAGE_SEMITRANS_ADD;

				poly->u2 = light_texture.coords.u2;
				poly->v2 = light_texture.coords.v2;
				poly->pad2 = 0;

				poly->y1 = poly->y2;
				poly->x1 = poly->x2 - ((z >> 10) - 2);

				db = current;
				addPrim(&db->ot[z >> 3], poly);
				db->primptr += sizeof(POLY_GT3);
			}
		}
		else
		{
			gRainAlloc[--gNextRainDrop] = RainPtr->oldposition.pad;
		}

		RainPtr++;
	}
#endif
}

// [0x49914] [D] [A]
// A snow flake is a POLY_FT4 whose top edge sits at its last camera-relative position
// (kept in oldposition) and the bottom edge at the new one. A flake seen for the first time
// (no last position) only records it.
// NOTE: [A] psx-pc: Apply_Inv_CameraMatrix is FxApplyInvCamera, the GTE matrix and translations
// the integer projection of the PC effects drawing (EfxRtps, debris.c), the POLY_FT4 a quad of
// the effects list (EfxAddPoly) at the same OT index: its top edge around
// the last position and the bottom one around the new one, in view space with the float camera;
// the integer projection stays for the culling, the OT index and the drop allocation.
void DrawSnow(void)
{
	RAIN_TYPE *RainPtr;
	EFX_VERT p[4];
	VECTOR4 c0;
	VECTOR4 c1;
	VECTOR4 view[4];
	int count;
	int col;
	int z;
	SVECTOR v0, v1, v2, v3;
	IVECTOR v;
	IVECTOR newpos;
	IVECTOR Wind;

	GetSmokeDrift(&Wind);

	if (gNextRainDrop == 0)
		return;

	RainPtr = gRain;

	EfxReadCamera();
	EfxSetRotMatrix(&norot);

	if (cameraview == 1)
		col = SNOW_BRIGHTNESS;
	else
		col = SNOW_BRIGHTNESS - (car_data[0].wheel_speed >> 12);

	if (col < SNOW_MIN_BRIGHTNESS)
		col = SNOW_MIN_BRIGHTNESS;

	if (gNight != 0)
		col >>= 1;

	for (count = gNextRainDrop - 1; count != -1; count--, RainPtr++)
	{
		if (pauseflag == 0)
		{
			RainPtr->position.vy += SNOW_FALL_SPEED;
			RainPtr->position.vx -= Wind.vx;
			RainPtr->position.vz -= Wind.vz;
		}

		v.vx = RainPtr->oldposition.vx;
		v.vy = RainPtr->oldposition.vy;
		v.vz = RainPtr->oldposition.vz;

		newpos.vx = RainPtr->position.vx - camera_position.vx;
		RainPtr->oldposition.vx = newpos.vx;
		newpos.vy = RainPtr->position.vy - camera_position.vy;
		RainPtr->oldposition.vy = newpos.vy;
		newpos.vz = RainPtr->position.vz - camera_position.vz;
		RainPtr->oldposition.vz = newpos.vz;

		if (v.vx == 0)
			continue;

		EfxCamView((short)v.vx, (short)v.vy, (short)v.vz, &c0);
		EfxCamView((short)newpos.vx, (short)newpos.vy, (short)newpos.vz, &c1);

		FxApplyInvCamera(&v);
		FxApplyInvCamera(&newpos);

		EfxSetTransVector(v.vx, v.vy, v.vz);

		v0.vx = -SNOW_FLAKE_SIZE;
		v0.vy = -SNOW_FLAKE_SIZE;
		v0.vz = 0;
		v1.vx = SNOW_FLAKE_SIZE;
		v1.vy = -SNOW_FLAKE_SIZE;
		v1.vz = 0;
		v2.vx = -SNOW_FLAKE_SIZE;
		v2.vy = SNOW_FLAKE_SIZE;
		v2.vz = 0;
		v3.vx = SNOW_FLAKE_SIZE;
		v3.vy = SNOW_FLAKE_SIZE;
		v3.vz = 0;

		z = EfxRtps(&v0, &p[0]);

		if ((unsigned int)(z - DROP_MIN_Z) >= DROP_Z_RANGE ||
			p[0].x < DROP_SCREEN_LEFT || p[0].x >= DROP_SCREEN_RIGHT ||
			p[0].y < DROP_SCREEN_TOP || p[0].y >= DROP_SCREEN_BOTTOM)
		{
			gRainAlloc[--gNextRainDrop] = RainPtr->oldposition.pad;
			continue;
		}

		EfxRtps(&v1, &p[1]);

		EfxSetTransVector(newpos.vx, newpos.vy, newpos.vz);

		EfxRtps(&v2, &p[2]);
		EfxRtps(&v3, &p[3]);

		EfxSetQuadUV(p, &light_texture);

		p[0].r = col;
		p[0].g = col;
		p[0].b = col;

		EfxLocalView(&c0, NULL, &v0, &view[0]);
		EfxLocalView(&c0, NULL, &v1, &view[1]);
		EfxLocalView(&c1, NULL, &v2, &view[2]);
		EfxLocalView(&c1, NULL, &v3, &view[3]);

		EfxAddPoly(z >> 3, 4, EFX_TEXTURED | EFX_SEMITRANS, light_texture.tpageid | TPAGE_SEMITRANS_ADD, light_texture.clutid, p, view);
	}
#if 0 // the PSX primitives
	RAIN_TYPE *RainPtr;
	POLY_FT4 *poly;
	DB *db;
	int count;
	int col;
	int z;
	SVECTOR v0, v1, v2, v3;
	VECTOR v;
	VECTOR newpos;
	VECTOR Wind;

	GetSmokeDrift(&Wind);

	if (gNextRainDrop == 0)
		return;

	RainPtr = gRain;

	gte_SetRotMatrix(&norot);

	if (cameraview == 1)
		col = SNOW_BRIGHTNESS;
	else
		col = SNOW_BRIGHTNESS - (car_data[0].wheel_speed >> 12);

	if (col < SNOW_MIN_BRIGHTNESS)
		col = SNOW_MIN_BRIGHTNESS;

	if (gNight != 0)
		col >>= 1;

	for (count = gNextRainDrop - 1; count != -1; count--, RainPtr++)
	{
		if (pauseflag == 0)
		{
			RainPtr->position.vy += SNOW_FALL_SPEED;
			RainPtr->position.vx -= Wind.vx;
			RainPtr->position.vz -= Wind.vz;
		}

		poly = (POLY_FT4 *)current->primptr;

		setPolyFT4(poly);
		setSemiTrans(poly, 1);

		v.vx = RainPtr->oldposition.vx;
		v.vy = RainPtr->oldposition.vy;
		v.vz = RainPtr->oldposition.vz;

		newpos.vx = RainPtr->position.vx - camera_position.vx;
		RainPtr->oldposition.vx = newpos.vx;
		newpos.vy = RainPtr->position.vy - camera_position.vy;
		RainPtr->oldposition.vy = newpos.vy;
		newpos.vz = RainPtr->position.vz - camera_position.vz;
		RainPtr->oldposition.vz = newpos.vz;

		if (v.vx == 0)
			continue;

		Apply_Inv_CameraMatrix(&v);
		Apply_Inv_CameraMatrix(&newpos);

		gte_ldtr(v.vx, v.vy, v.vz);

		v0.vx = -SNOW_FLAKE_SIZE;
		v0.vy = -SNOW_FLAKE_SIZE;
		v0.vz = 0;
		v1.vx = SNOW_FLAKE_SIZE;
		v1.vy = -SNOW_FLAKE_SIZE;
		v1.vz = 0;
		v2.vx = -SNOW_FLAKE_SIZE;
		v2.vy = SNOW_FLAKE_SIZE;
		v2.vz = 0;
		v3.vx = SNOW_FLAKE_SIZE;
		v3.vy = SNOW_FLAKE_SIZE;
		v3.vz = 0;

		gte_ldv0(&v0);
		gte_rtps();
		gte_stsz(&z);
		gte_stsxy(&poly->x0);

		if ((unsigned int)(z - DROP_MIN_Z) >= DROP_Z_RANGE ||
			poly->x0 < DROP_SCREEN_LEFT || poly->x0 >= DROP_SCREEN_RIGHT ||
			poly->y0 < DROP_SCREEN_TOP || poly->y0 >= DROP_SCREEN_BOTTOM)
		{
			gRainAlloc[--gNextRainDrop] = RainPtr->oldposition.pad;
			continue;
		}

		gte_ldv0(&v1);
		gte_rtps();

		poly->tpage = light_texture.tpageid | TPAGE_SEMITRANS_ADD;
		poly->clut = light_texture.clutid;

		gte_stsxy(&poly->x1);

		gte_ldtr(newpos.vx, newpos.vy, newpos.vz);

		gte_ldv0(&v2);
		gte_rtps();

		poly->u0 = light_texture.coords.u0;
		poly->v0 = light_texture.coords.v0;
		poly->u1 = light_texture.coords.u1;
		poly->v1 = light_texture.coords.v1;
		poly->u2 = light_texture.coords.u2;
		poly->v2 = light_texture.coords.v2;
		poly->u3 = light_texture.coords.u3;
		poly->v3 = light_texture.coords.v3;

		gte_stsxy(&poly->x2);

		gte_ldv0(&v3);
		gte_rtps();

		db = current;
		addPrim(&db->ot[z >> 3], poly);
		db->primptr += sizeof(POLY_FT4);

		poly->r0 = col;
		poly->g0 = col;
		poly->b0 = col;

		gte_stsxy(&poly->x3);
	}
#endif
}

// [0x4a064] [D] [A]
// Rain splashes: drops of light scattered on the ground of the view triangle in front of
// the camera (the camera and two points 4096 away at +-FrAng).
// NOTE: splashColour is an int in the IDB; it holds a CVECTOR (r, g, b, cd in byte order).
// NOTE: [A] psx-pc: the GTE rotation is the integer projection of the PC effects drawing
// (EfxSetRotMatrix, debris.c); ShowLight draws.
void DisplaySplashes(void)
{
	int rate;
	int count;
	int angle;
	int a, b;
	unsigned int seed;
	IVECTOR pos;
	IVECTOR v1;
	IVECTOR v2;
	IVECTOR position;
	CVECTOR colour;

	colour.r = splashColour;
	colour.g = splashColour >> 8;
	colour.b = splashColour >> 16;
	colour.cd = splashColour >> 24;

	if (pauseflag != 0)
		return;

	rate = ((gRainCount + gSnowCount) >> 2) * 3 * FrAng;

	if (((gRainCount + gSnowCount) >> 2) >= SPLASH_MAX_DENSITY)
		rate = SPLASH_MAX_RATE * FrAng;

	EfxSetRotMatrix(&norot);

	pos.vx = camera_position.vx;
	pos.vz = camera_position.vz;
	pos.vy = -MapHeight(&pos) - camera_position.vy;

	angle = (FrAng - camera_angle.vy) & 0xFFF;
	v1.vx = RSIN(angle) + camera_position.vx;
	v1.vz = RCOS(angle) + camera_position.vz;
	v1.vy = -MapHeight(&v1) - camera_position.vy - pos.vy;
	v1.vx -= pos.vx;
	v1.vz -= pos.vz;

	angle = (-camera_angle.vy - FrAng) & 0xFFF;
	v2.vx = RSIN(angle) + camera_position.vx;
	v2.vz = RCOS(angle) + camera_position.vz;
	v2.vy = -MapHeight(&v2) - camera_position.vy - pos.vy;
	v2.vx -= pos.vx;
	v2.vz -= pos.vz;

	for (count = FIXEDH(rate); count != 0; count--)
	{
		seed = SPLASH_RAND((unsigned int)splashRandomSeed);
		a = (seed >> 4) & 0xFFF;
		splashRandomSeed = SPLASH_RAND(seed);
		b = ((unsigned int)splashRandomSeed >> 14) & 0xFFF;

		position.vx = FIXED_ROUND(v1.vx * a + v2.vx * b);
		position.vy = FIXED_ROUND(v1.vy * a + v2.vy * b) + pos.vy;
		position.vz = FIXED_ROUND(v1.vz * a + v2.vz * b);

		ShowLight(&position, &colour, SPLASH_SIZE, &drop_texture);
	}
#if 0 // the PSX primitives
	int rate;
	int count;
	int angle;
	int a, b;
	unsigned int seed;
	VECTOR pos;
	VECTOR v1;
	VECTOR v2;
	VECTOR position;
	CVECTOR colour;

	colour.r = splashColour;
	colour.g = splashColour >> 8;
	colour.b = splashColour >> 16;
	colour.cd = splashColour >> 24;

	if (pauseflag != 0)
		return;

	rate = ((gRainCount + gSnowCount) >> 2) * 3 * FrAng;

	if (((gRainCount + gSnowCount) >> 2) >= SPLASH_MAX_DENSITY)
		rate = SPLASH_MAX_RATE * FrAng;

	gte_SetRotMatrix(&norot);

	pos.vx = camera_position.vx;
	pos.vz = camera_position.vz;
	pos.vy = -MapHeight(&pos) - camera_position.vy;

	angle = (FrAng - camera_angle.vy) & 0xFFF;
	v1.vx = RSIN(angle) + camera_position.vx;
	v1.vz = RCOS(angle) + camera_position.vz;
	v1.vy = -MapHeight(&v1) - camera_position.vy - pos.vy;
	v1.vx -= pos.vx;
	v1.vz -= pos.vz;

	angle = (-camera_angle.vy - FrAng) & 0xFFF;
	v2.vx = RSIN(angle) + camera_position.vx;
	v2.vz = RCOS(angle) + camera_position.vz;
	v2.vy = -MapHeight(&v2) - camera_position.vy - pos.vy;
	v2.vx -= pos.vx;
	v2.vz -= pos.vz;

	for (count = FIXEDH(rate); count != 0; count--)
	{
		seed = SPLASH_RAND((unsigned int)splashRandomSeed);
		a = (seed >> 4) & 0xFFF;
		splashRandomSeed = SPLASH_RAND(seed);
		b = ((unsigned int)splashRandomSeed >> 14) & 0xFFF;

		position.vx = FIXED_ROUND(v1.vx * a + v2.vx * b);
		position.vy = FIXED_ROUND(v1.vy * a + v2.vy * b) + pos.vy;
		position.vz = FIXED_ROUND(v1.vz * a + v2.vz * b);

		ShowLight(&position, &colour, SPLASH_SIZE, &drop_texture);
	}
#endif
}

// [0x4a398] [D] [A]
// A light's reflection on a wet road: a POLY_FT4 streak from the light down the screen.
// The streak top is the light's width (-size..size); the depth of its left end sorts it.
// NOTE: the result is what v0 holds at the end: 1 when nothing is drawn, else &poly->x2.
// The callers do not use it.
// NOTE: [A] psx-pc: Apply_Inv_CameraMatrix is FxApplyInvCamera, the GTE matrix and translation
// the integer projection of the PC effects drawing (EfxRtps, debris.c), the POLY_FT4 a quad of the
// effects list (EfxAddPoly) at the same OT index; returns NULL when drawn. In view space: around
// the position
// in view space with the float camera, the corners turned by camera x face_camera_work (the
// float face_camera). It hangs below the road it reflects in, so it does not test the depth
// (EFX_NODEPTHTEST) and sorts by its OT index only among the effects, as on the PSX.
// NOTE: psx-pc: so it is drawn over what is in front of it in the world too (the PSX sorted it
// behind what the OT put nearer).
char *DisplayLightReflections(IVECTOR *position, CVECTOR *colour, short size, unsigned short *uvCoords)
{
	EFX_VERT p[4];
	VECTOR4 c;
	VECTOR4 view[4];
	int i;
	int z;
	SVECTOR v[4];

	if (wetness < REFLECTION_MIN_WETNESS)
		return (char *)1;

	EfxReadCamera();
	EfxCamView((short)position->vx, (short)position->vy, (short)position->vz, &c);

	FxApplyInvCamera(position);

	EfxSetTransVector(position->vx, position->vy, position->vz);
	EfxSetRotMatrix(&face_camera);

	v[0].vx = -size;
	v[1].vx = size;
	v[2].vx = -size;
	v[3].vx = size;
	v[0].vy = 0;
	v[0].vz = 0;

	z = EfxRtps(&v[0], &p[0]);

	v[1].vy = 0;
	v[1].vz = 0;
	v[2].vz = 0;
	v[3].vz = 0;

	if (z < REFLECTION_MIN_Z)
		return (char *)1;

	v[2].vy = (z >> 3) + REFLECTION_LENGTH;
	v[3].vy = (z >> 3) + REFLECTION_LENGTH;

	EfxRtps(&v[1], &p[1]);
	EfxRtps(&v[2], &p[2]);
	EfxRtps(&v[3], &p[3]);

	// uvCoords: the u/v pairs of the 4 corners, then tpage and clut (TEXTURE_DETAILS)
	p[0].u = uvCoords[0];
	p[0].v = uvCoords[0] >> 8;
	p[1].u = uvCoords[1];
	p[1].v = uvCoords[1] >> 8;
	p[2].u = uvCoords[2];
	p[2].v = uvCoords[2] >> 8;
	p[3].u = uvCoords[3];
	p[3].v = uvCoords[3] >> 8;

	p[0].r = colour->r >> 3;
	p[0].g = colour->g >> 3;
	p[0].b = colour->b >> 3;

	for (i = 0; i < 4; i++)
		EfxCamObjView(&c, &face_camera_work, &v[i], &view[i]);

	EfxAddPoly(z >> 4, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_NODEPTHTEST, uvCoords[4] | TPAGE_SEMITRANS_ADD, uvCoords[5], p, view);

	return NULL;
#if 0 // the PSX primitives
	POLY_FT4 *poly;
	DB *db;
	int z;
	SVECTOR v[4];

	if (wetness < REFLECTION_MIN_WETNESS)
		return (char *)1;

	gte_ldtr(position->vx, position->vy, position->vz);

	Apply_Inv_CameraMatrix(position);

	gte_ldtr(position->vx, position->vy, position->vz);
	gte_SetRotMatrix(&face_camera);

	v[0].vx = -size;
	v[1].vx = size;
	v[2].vx = -size;
	v[3].vx = size;
	v[0].vy = 0;
	v[0].vz = 0;

	gte_ldv0(&v[0]);
	gte_rtps();

	v[1].vy = 0;
	v[1].vz = 0;
	v[2].vz = 0;
	v[3].vz = 0;

	gte_stsz(&z);

	if (z < REFLECTION_MIN_Z)
		return (char *)1;

	poly = (POLY_FT4 *)current->primptr;

	gte_stsxy(&poly->x0);

	v[2].vy = (z >> 3) + REFLECTION_LENGTH;
	v[3].vy = (z >> 3) + REFLECTION_LENGTH;

	gte_ldv3(&v[1], &v[2], &v[3]);
	gte_rtpt();

	// uvCoords: the u/v pairs of the 4 corners, then tpage and clut (TEXTURE_DETAILS)
	poly->u0 = uvCoords[0];
	poly->v0 = uvCoords[0] >> 8;
	poly->clut = uvCoords[5];
	poly->u1 = uvCoords[1];
	poly->v1 = uvCoords[1] >> 8;
	poly->tpage = uvCoords[4] | TPAGE_SEMITRANS_ADD;
	poly->u2 = uvCoords[2];
	poly->v2 = uvCoords[2] >> 8;
	poly->pad1 = 0;
	poly->u3 = uvCoords[3];
	poly->v3 = uvCoords[3] >> 8;
	poly->pad2 = 0;

	setPolyFT4(poly);
	setSemiTrans(poly, 1);

	poly->r0 = colour->r >> 3;
	poly->g0 = colour->g >> 3;
	poly->b0 = colour->b >> 3;

	db = current;
	addPrim(&db->ot[z >> 4], poly);
	db->primptr += sizeof(POLY_FT4);

	gte_stsxy3(&poly->x1, &poly->x2, &poly->x3);

	return (char *)&poly->x2;
#endif
	return 0;
}

// [0x4a654] [D]
void DoLightning(void)
{
	if (LightningTimer >= LIGHTNING_WAIT)
		LightningTimer--;
	else
		LightningTimer = rand();

	if (LightningTimer < 0 && (rand() & 1) == 0)
	{
		if ((rand() & 1) != 0)
		{
			add_haze(LIGHTNING_HAZE, 0, LIGHTNING_HAZE_OT);
		}
		else
		{
			NightAmbient *= 2;

			if (NightAmbient > NIGHT_AMBIENT_MAX)
				NightAmbient = NIGHT_AMBIENT_MAX;

			lightning = LIGHTNING_FLASH;
		}
	}
}

/* ---- [A] psx-pc: the lamps of the PC (Engine/3dfx/object.c AddLamp) ---- */

#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "shell.h"
#include <math.h>

#define LAMP_HEADLIGHT_AHEAD	3500	/* the player's headlight lamp: this far ahead of the car ... */
#define LAMP_HEADLIGHT_RANGE	3000	/* ... and its range */
#define LAMP_HEADLIGHT_DAMAGE	1000	/* a front corner this damaged has no headlight */
#define LAMP_SIREN_RED_RANGE	2000
#define LAMP_SIREN_BLUE_RANGE	1500
#define LAMP_COP_UPRIGHT		100		/* where.m[1][1]: a cop car on its side has no siren light */

// [A] game6.4g effects.c: the lamp colour scale, 256 = 1 (SetupLightning: 255 dawn, 0 dusk, 128 night)
int gLampDawnScale;

// [A] game6.4g effects.c: the siren phase, 0 - 127 (red below 64, blue above)
static int gLightFrame;

// [A] psx-pc: the lamps of the lamp posts the map walks met (AddStreetLampCandidate), lit the next
// frame nearest first (AddStreetLamps)
#define MAX_STREET_LAMPS	96
#define LAMP_FADE_PART		0.3f	/* the far part of the lamps' distance they fade out over */

typedef struct STREET_LAMP
{
	VECTOR4 pos;
	int range;
	CVECTOR colour;
	float dist;
} STREET_LAMP;

static STREET_LAMP street_lamps[MAX_STREET_LAMPS];
static int num_street_lamps;

// [A]
// NOTE: [A] psx-pc: a lamp post's lamp for the next frame (debris.c AddCellStreetLamp); when the
// list is full the farthest one goes
void AddStreetLampCandidate(float x, float y, float z, int range, CVECTOR *colour)
{
	STREET_LAMP *sl;
	float dx;
	float dy;
	float dz;
	float dist;
	int far;
	int i;

	dx = x - (float)camera_position.vx;
	dy = y - (float)camera_position.vy;
	dz = z - (float)camera_position.vz;
	dist = dx * dx + dy * dy + dz * dz;

	if (num_street_lamps < MAX_STREET_LAMPS)
	{
		sl = &street_lamps[num_street_lamps++];
	}
	else
	{
		far = 0;

		for (i = 1; i < MAX_STREET_LAMPS; i++)
		{
			if (street_lamps[i].dist > street_lamps[far].dist)
				far = i;
		}

		if (street_lamps[far].dist <= dist)
			return;

		sl = &street_lamps[far];
	}

	sl->pos.vx = x;
	sl->pos.vy = y;
	sl->pos.vz = z;
	sl->pos.vw = 0.0f;
	sl->range = range;
	sl->colour = *colour;
	sl->dist = dist;
}

// [A]
// NOTE: [A] psx-pc: the lamp posts' lamps of the last frame, nearest to the camera first, as many as
// AddLamp takes (MAX_LAMPS; it leaves out those out of the PVS and the view). They fade out over
// the far LAMP_FADE_PART of the distance they reach: far_clip, or the distance of the first lamp
// there was no room for, so a lamp comes and goes gradually.
static void AddStreetLamps(void)
{
	STREET_LAMP tmp;
	float added_dist[MAX_LAMPS];
	float fade_end;
	float fade_start;
	float f;
	float dx;
	float dy;
	float dz;
	int first;
	int before;
	int i;
	int j;

	for (i = 0; i < num_street_lamps; i++)
	{
		dx = street_lamps[i].pos.vx - (float)camera_position.vx;
		dy = street_lamps[i].pos.vy - (float)camera_position.vy;
		dz = street_lamps[i].pos.vz - (float)camera_position.vz;
		street_lamps[i].dist = (float)sqrt(dx * dx + dy * dy + dz * dz);
	}

	for (i = 1; i < num_street_lamps; i++)
	{
		tmp = street_lamps[i];

		for (j = i; j > 0 && street_lamps[j - 1].dist > tmp.dist; j--)
			street_lamps[j] = street_lamps[j - 1];

		street_lamps[j] = tmp;
	}

	fade_end = far_clip;
	first = num_lamps;

	for (i = 0; i < num_street_lamps; i++)
	{
		if (num_lamps == MAX_LAMPS)
		{
			if (street_lamps[i].dist < fade_end)
				fade_end = street_lamps[i].dist;
			break;
		}

		before = num_lamps;
		AddLamp(&street_lamps[i].pos, street_lamps[i].range, street_lamps[i].colour.r, street_lamps[i].colour.g, street_lamps[i].colour.b);

		if (num_lamps != before)
			added_dist[before] = street_lamps[i].dist;
	}

	fade_start = fade_end * (1.0f - LAMP_FADE_PART);

	for (i = first; i < num_lamps; i++)
	{
		if (added_dist[i] <= fade_start)
			continue;

		f = (fade_end - added_dist[i]) / (fade_end - fade_start);

		if (f < 0.0f)
			f = 0.0f;

		lamps[i].color.vx *= f;
		lamps[i].color.vy *= f;
		lamps[i].color.vz *= f;
	}

	num_street_lamps = 0;
}

// [A]
// NOTE: [A] psx-pc: the lamps light the world at night, and always in LA: it is a night level (the PC sets
// gNight for it), but the PSX has the night in its textures and gNight 0
int LampsOn(void)
{
	return gNight != 0 || GameLevel == 3;
}

// [A]
// NOTE: [A] psx-pc: gLampDawnScale every frame from the PSX flags; by day it keeps its value, as on the PC
// (0 at first). At dawn and dusk the PC fades it by a timer of its own (DoDawn, DoDusk); here it goes with
// the PSX light: LAMP_NIGHT_SCALE when it is as dark as at night, 0 where the PSX puts the lights off or on
// (glaunch.c gLightsOn).
// NOTE: [A] the PC goes up to 255 there, twice its own night (128); the PSX light is the same at night, at the
// start of a dawn and at the end of a dusk, so the lamps are too
#define LAMP_NIGHT_SCALE	128
#define LAMP_NIGHT_AMBIENT	26		/* NightAmbient at night */
#define LAMP_DAWN_AMBIENT	50		/* NightAmbient the lights go off at (dawn), come on at (dusk) */
#define LAMP_DUSK_AMBIENT	80

void SetLampDawnScale(void)
{
	int off;

	if (gDoDawn || gDoDusk)
	{
		off = gDoDawn ? LAMP_DAWN_AMBIENT : LAMP_DUSK_AMBIENT;
		gLampDawnScale = LAMP_NIGHT_SCALE * (off - NightAmbient) / (off - LAMP_NIGHT_AMBIENT);

		if (gLampDawnScale < 0)
			gLampDawnScale = 0;
		else if (gLampDawnScale > LAMP_NIGHT_SCALE)
			gLampDawnScale = LAMP_NIGHT_SCALE;
	}
	else if (LampsOn())
	{
		gLampDawnScale = LAMP_NIGHT_SCALE;
	}
}

// [A]
// NOTE: [A] psx-pc: the colour of a headlight pool at dawn and dusk, dimmed with the lamps as the PC
// DrawCarPools does; as it is at other times
int DimCarPool(int col)
{
	if (gDoDawn || gDoDusk)
		return col * gLampDawnScale / LAMP_NIGHT_SCALE;

	return col;
}

// [A]
// NOTE: [A] psx-pc: the PC test of a siren against far_clip: the octagonal distance to the camera
static int LampWithinFarClip(VECTOR4 *pos)
{
	int dx;
	int dz;
	int dist;

	dx = camera_position.vx - (int)pos->vx;
	dz = camera_position.vz - (int)pos->vz;

	if (dx < 0)
		dx = -dx;

	if (dz < 0)
		dz = -dz;

	if (dx >= dz)
		dist = dz / 2 + dx;
	else
		dist = dx / 2 + dz;

	return (float)dist < far_clip;
}

// [A]
// NOTE: [A] psx-pc: the siren lamp of the PC, red then blue by gLightFrame
static void AddSirenLamp(VECTOR4 *pos)
{
	if (!LampWithinFarClip(pos))
		return;

	if (gLightFrame >= 64)
		AddLamp(pos, LAMP_SIREN_BLUE_RANGE, 0, 0, 4 * gLightFrame);
	else
		AddLamp(pos, LAMP_SIREN_RED_RANGE, 4 * gLightFrame, 0, 0);
}

// [0x4cbd15] [D] [A]
// Lamps of the night: the player's headlights, siren lights, the interview car park lamps and
// the pending lamps (AddPendingLamp).
// NOTE: [A] psx-pc: the PC function (game6.4g effects.c) on the PSX game:
// - the lamp positions in the PSX world (y down: the car at -location.vy, as the PC);
// - the headlight of car 0 by its front corner damage (damage[0], damage[1]), always on (the PC
//   gDoPlayerHeadlight, set at the start of a level; no mission recording here);
// - the siren of the player's car: the PSX cop car of the player (gPlayerCopCar; the PC
//   gPlayerCarModelType 10) with its siren on, upright;
// - the cop cars whose roof lights the PSX draws (draw.c DrawAllTheCars: AddCopCarLight for a cop
//   model in pursuit, ctrlState 4, or ctrlState 9); the PC's cop health test has no PSX data;
// - no interview car park lamps: they light the PC interview level, and their flicker takes
//   rand(), which the PSX step owns;
// - gLightFrame steps while the game is not paused (pauseflag);
// - the street lamps: those of the lamp posts the map walks met (AddStreetLamps), nearest first,
//   faded out with the distance, after the pending lamps (the PC: ProcessLamps of its lamps lump).
void DoNightSpecificStuff(void)
{
	CIV_STATE *civ;
	CAR_DATA *cp;
	VECTOR4 pos;
	int left;
	int right;
	int level;
	int i;

	if (pauseflag == 0)
		gLightFrame = (gLightFrame + 16) & 0x7F;

	// a headlight per undamaged front corner
	left = car_data[0].damage[0];
	right = car_data[0].damage[1];

	if (left < LAMP_HEADLIGHT_DAMAGE || right < LAMP_HEADLIGHT_DAMAGE)
	{
		cp = &car_data[0];
		level = (((right < LAMP_HEADLIGHT_DAMAGE) + (left < LAMP_HEADLIGHT_DAMAGE)) << 7) - 1;

		pos.vx = (float)cp->location.vx;
		pos.vy = (float)-cp->location.vy;
		pos.vz = (float)cp->location.vz;
		pos.vw = 0.0f;
		pos.vx = pos.vx + (float)(LAMP_HEADLIGHT_AHEAD * RSIN(cp->direction) / 4096);
		pos.vz = pos.vz + (float)(LAMP_HEADLIGHT_AHEAD * RCOS(cp->direction) / 4096);

		AddLamp(&pos, LAMP_HEADLIGHT_RANGE, level, level, level);
	}

	// the player's police car siren
	if (gPlayerCopCar && gPlayerSirenOn == 1 && car_data[0].where.m[1][1] > LAMP_COP_UPRIGHT)
	{
		pos.vx = (float)car_data[0].location.vx;
		pos.vy = (float)-car_data[0].location.vy;
		pos.vz = (float)car_data[0].location.vz;
		pos.vw = 0.0f;

		AddSirenLamp(&pos);
	}

	if (gRealTimeLights)
	{
		// cop cars in pursuit
		civ = civilian_ai_data;

		for (i = 0; i < MAX_CIV_AI_DATA; i++, civ++)
		{
			cp = &car_data[i + 1];

			if (civ->model != 1 || !(civ->IsCopCar != 0 && civ->ctrlState == 4 || civ->ctrlState == 9))
				continue;

			if (cp->where.m[1][1] < LAMP_COP_UPRIGHT)
				continue;

			pos.vx = (float)cp->location.vx;
			pos.vy = (float)-cp->location.vy;
			pos.vz = (float)cp->location.vz;
			pos.vw = 0.0f;

			AddSirenLamp(&pos);
		}

		for (i = 0; i < num_pending_lamps; i++)
		{
			pos.vx = plamps[i].position.vx;
			pos.vy = plamps[i].position.vy;
			pos.vz = plamps[i].position.vz;
			pos.vw = 0.0f;

			AddLamp(&pos, plamps[i].range, (int)plamps[i].colour.red, (int)plamps[i].colour.green, (int)plamps[i].colour.blue);
		}

		num_pending_lamps = 0;

		AddStreetLamps();
	}
	else
	{
		num_street_lamps = 0;
	}
}
