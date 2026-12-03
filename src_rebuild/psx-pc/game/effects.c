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


/* [A] psx-pc: the 3D path helpers of debris.c (docs/psx_render.md, "The 3D path") */
extern void FxReadCamera(void);
extern void FxCamView(float x, float y, float z, PD_VIEW *out);
extern void FxCamObjView(const PD_VIEW *c, const IMATRIX *obj, const SVECTOR *v, PD_VIEW *out);
extern void FxLocalView(const PD_VIEW *c, const IMATRIX *m, const SVECTOR *v, PD_VIEW *out);
extern void FxScreenView(const PD_VIEW *c, float dx, float dy, PD_VIEW *out);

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
// NOTE: [A] psx-pc: the PD projection (FxRtps), the POLY_GT3 a PD_AddPoly at the same OT index.
// NOTE: [A] psx-pc: the 3D path: the drop is a PD_AddPoly3 at its depth: the new end its position
// in view space with the float camera, the other corners their PSX screen offsets from it scaled
// by z / scr_z (FxScreenView; the last position is a screen point). The integer projection stays
// for the culling, the OT index and the drop allocation.
void DrawRainDrops(void)
{
	RAIN_TYPE *RainPtr;
	PD_VERT p[3];
	PD_VIEW c;
	PD_VIEW view[3];
	int count;
	int bright;
	unsigned char col;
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

	col = bright >> 1;

	if (NoRainIndoors == 0)
		DisplaySplashes();

	FxReadCamera();
	PD_SetRotMatrix(&inv_camera_matrix);
	PD_SetTransVector(dummy.vx, dummy.vy, dummy.vz);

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

		z = FxRtps(&pos, &p[2]);
		FxCamView(pos.vx, pos.vy, pos.vz, &c);

		p[0].r = 0;
		p[0].g = 0;
		p[0].b = 0;
		p[1].r = col;
		p[1].g = col;
		p[1].b = col;
		p[2].r = col;
		p[2].g = col;
		p[2].b = col;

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

				FxScreenView(&c, (float)(p[0].x - p[2].x), (float)(p[0].y - p[2].y), &view[0]);
				FxScreenView(&c, (float)(p[1].x - p[2].x), (float)(p[1].y - p[2].y), &view[1]);
				view[2] = c;

				PD_AddPoly3(z >> 3, 3, PD_TEXTURED | PD_GOURAUD | PD_SEMITRANS, TPAGE_SEMITRANS_ADD, light_texture.clutid, p, view);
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
	unsigned char col;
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

	col = bright >> 1;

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
		poly->g1 = col;
		poly->b1 = col;
		poly->p1 = col;
		poly->r2 = col;
		poly->g2 = col;
		poly->b2 = col;
		poly->p2 = col;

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
// the PD projection, the POLY_FT4 a PD_AddPoly at the same OT index.
// NOTE: [A] psx-pc: the 3D path: the flake is a view-space quad (PD_AddPoly3), its top edge around
// the last position and the bottom one around the new one, in view space with the float camera;
// the integer projection stays for the culling, the OT index and the drop allocation.
void DrawSnow(void)
{
	RAIN_TYPE *RainPtr;
	PD_VERT p[4];
	PD_VIEW c0;
	PD_VIEW c1;
	PD_VIEW view[4];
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

	FxReadCamera();
	PD_SetRotMatrix(&norot);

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

		FxCamView((short)v.vx, (short)v.vy, (short)v.vz, &c0);
		FxCamView((short)newpos.vx, (short)newpos.vy, (short)newpos.vz, &c1);

		FxApplyInvCamera(&v);
		FxApplyInvCamera(&newpos);

		PD_SetTransVector(v.vx, v.vy, v.vz);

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

		z = FxRtps(&v0, &p[0]);

		if ((unsigned int)(z - DROP_MIN_Z) >= DROP_Z_RANGE ||
			p[0].x < DROP_SCREEN_LEFT || p[0].x >= DROP_SCREEN_RIGHT ||
			p[0].y < DROP_SCREEN_TOP || p[0].y >= DROP_SCREEN_BOTTOM)
		{
			gRainAlloc[--gNextRainDrop] = RainPtr->oldposition.pad;
			continue;
		}

		FxRtps(&v1, &p[1]);

		PD_SetTransVector(newpos.vx, newpos.vy, newpos.vz);

		FxRtps(&v2, &p[2]);
		FxRtps(&v3, &p[3]);

		FxSetQuadUV(p, &light_texture);

		p[0].r = col;
		p[0].g = col;
		p[0].b = col;

		FxLocalView(&c0, NULL, &v0, &view[0]);
		FxLocalView(&c0, NULL, &v1, &view[1]);
		FxLocalView(&c1, NULL, &v2, &view[2]);
		FxLocalView(&c1, NULL, &v3, &view[3]);

		PD_AddPoly3((unsigned int)z >> 3, 4, PD_TEXTURED | PD_SEMITRANS, light_texture.tpageid | TPAGE_SEMITRANS_ADD, light_texture.clutid, p, view);
	}
#if 0 // the PSX primitives
	RAIN_TYPE *RainPtr;
	POLY_FT4 *poly;
	DB *db;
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
		addPrim(&db->ot[(unsigned int)z >> 3], poly);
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
// NOTE: [A] psx-pc: the GTE rotation is the PD one (PD_SetRotMatrix); ShowLight draws.
void DisplaySplashes(void)
{
	int rate;
	int count;
	int angle;
	int a, b;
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

	PD_SetRotMatrix(&norot);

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
		a = (int)(26125u * (unsigned int)splashRandomSeed - 3233u) >> 4;
		splashRandomSeed = 1664525u * (1664525u * (unsigned int)splashRandomSeed + 1013904223u) + 1013904223u;
		b = (splashRandomSeed >> 14) & 0xFFF;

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
		a = (int)(26125u * (unsigned int)splashRandomSeed - 3233u) >> 4;
		splashRandomSeed = 1664525u * (1664525u * (unsigned int)splashRandomSeed + 1013904223u) + 1013904223u;
		b = (splashRandomSeed >> 14) & 0xFFF;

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
// the PD projection, the POLY_FT4 a PD_AddPoly at the same OT index; returns NULL when drawn.
// NOTE: [A] psx-pc: the 3D path: the streak is a PD_AddPoly3 in view space: around the position
// in view space with the float camera, the corners turned by camera x face_camera_work (the
// float face_camera). It hangs below the road it reflects in, so it does not test the depth
// (PD_NODEPTHTEST) and sorts by its OT index only, as on the PSX.
char *DisplayLightReflections(IVECTOR *position, CVECTOR *colour, short size, unsigned short *uvCoords)
{
	PD_VERT p[4];
	PD_VIEW c;
	PD_VIEW view[4];
	int i;
	int z;
	SVECTOR v[4];

	if (wetness < REFLECTION_MIN_WETNESS)
		return (char *)1;

	FxReadCamera();
	FxCamView((short)position->vx, (short)position->vy, (short)position->vz, &c);

	FxApplyInvCamera(position);

	PD_SetTransVector(position->vx, position->vy, position->vz);
	PD_SetRotMatrix(&face_camera);

	v[0].vx = -size;
	v[1].vx = size;
	v[2].vx = -size;
	v[3].vx = size;
	v[0].vy = 0;
	v[0].vz = 0;

	z = FxRtps(&v[0], &p[0]);

	v[1].vy = 0;
	v[1].vz = 0;
	v[2].vz = 0;
	v[3].vz = 0;

	if (z < REFLECTION_MIN_Z)
		return (char *)1;

	v[2].vy = (z >> 3) + REFLECTION_LENGTH;
	v[3].vy = (z >> 3) + REFLECTION_LENGTH;

	FxRtps(&v[1], &p[1]);
	FxRtps(&v[2], &p[2]);
	FxRtps(&v[3], &p[3]);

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
		FxCamObjView(&c, &face_camera_work, &v[i], &view[i]);

	PD_AddPoly3((unsigned int)z >> 4, 4, PD_TEXTURED | PD_SEMITRANS | PD_NODEPTHTEST, uvCoords[4] | TPAGE_SEMITRANS_ADD, uvCoords[5], p, view);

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
	addPrim(&db->ot[(unsigned int)z >> 4], poly);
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
