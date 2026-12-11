#include "pc_types.h"		// [A] psx-pc: the PC types (VECTOR4) of the effects drawing
#include "driver.h"
/* IDA folder: GAME\EFFECTS.C, addresses 0x49538-0x4A718.
   Driver 1 PSX - rain, snow, splashes, wet road light reflections and lightning. */

#include "../dr_types.h"
#include <math.h>

#include "game/interp.h"	/* [A] psx-pc: the in-between frames (interp_frame) */

/* rain and snow drops */
#define DROP_MIN_Z				1		/* drops are drawn from this depth ([A] psx-pc: the original 151) ... */
#define DROP_MAX_Z				1000	/* ... to this one; others are freed */
#define DROP_SCREEN_LEFT		(-100)	/* drops off this screen area are freed */
#define DROP_SCREEN_RIGHT		613
#define DROP_SCREEN_TOP			(-50)
#define DROP_SCREEN_BOTTOM		241
#define RAIN_FALL_SPEED			30
#define RAIN_DROP_WIDTH			1.0f	/* [A] psx-pc: PSX pixels across the streak (the PC: HUD_WIDTH >> 8) */
#define RAIN_WIND_DRIFT			2		/* [A] psx-pc: halves of the smoke drift a frame (the PSX: 4) */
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
#define REFLECTION_LENGTH		250		/* the streak runs this far (+ depth / 8) down the screen */
#define REFLECTION_LIFT			20		/* [A] psx-pc: the streak lies this far above the road plane */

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
// NOTE: [A] psx-pc: the drop is drawn as the PC draws it (game6.4g effects.c DrawRainDrops): a
// quad of the light reflection texture (the PC's RFLECT, here lightref_texture), additive, the new
// end at a level of 40 - 71 and the last position at half of it, the level random each frame; a
// quad of the effects list (EfxAddPoly) at the same OT index, all corners at the depth of the new
// end (depth tested, not written, as the PC). The PSX POLY_GT3 took its texels from VRAM page 0,
// the PSX frame buffer (tpage 0x20 with tpageid OR-ed into u1 / v1), and its level from the
// player's speed. The PSX movement, culling, OT index and drop allocation stay.
// NOTE: [A] psx-pc: the drops are kept and drawn from DROP_MIN_Z 1 (in front of the eye), not from
// 151: the PC drawing clips at its near plane (EfxClipNear, 50 as the PC rain).
// NOTE: [A] psx-pc: the level's random numbers are not the game's (rand is the step's PSX
// generator): a generator of the drawing only.
// NOTE: [A] psx-pc: the width (2 PSX pixels, the PC's HUD_WIDTH >> 8 screen pixels along x) is laid
// across the streak: at speed the drops sweep sideways, a streak along x made the quad a line and
// the drop was not seen (the PC too).
// NOTE: [A] psx-pc: the wind carries the drops half as far as the PSX (2 x the smoke drift there,
// RAIN_WIND_DRIFT): blown sideways they were hard to see at speed. The PC rain has no wind.
// NOTE: [A] psx-pc: in the in-between frame (interp_frame, OPENDRIVER_INTERPOLATE, game/interp.h, drawn paused)
// the drops move interp_t of the next frame's move (the wind is that frame's: GetSmokeDrift goes by CameraCnt),
// and the streak back to the last frame's position is stretched to a frame's length (1 / interp_t). What it
// writes (the drops, oldposition, the drops it frees) interp_fx.c puts back after it; level_seed goes on (the
// drawing's own numbers).
void DrawRainDrops(void)
{
	static unsigned int level_seed = 1;

	RAIN_TYPE *RainPtr;
	EFX_VERT p[4];
	VECTOR4 c;
	VECTOR4 view[4];
	EFX_VERT screen;
	int count;
	int level;
	int oldxy;
	int z;
	int i;
	SVECTOR pos;
	IVECTOR Wind;
	float dx, dy, len, wx, wy;

	if (gNextRainDrop == 0)
		return;

	GetSmokeDrift(&Wind);

	if (NoRainIndoors == 0)
		DisplaySplashes();

	EfxReadCamera();
	EfxSetRotMatrix(&inv_camera_matrix);
	EfxSetTransVector(dummy.vx, dummy.vy, dummy.vz);

	RainPtr = gRain;

	for (count = gNextRainDrop - 1; count != -1; count--)
	{
#ifdef OPENDRIVER_INTERPOLATE
		if (interp_frame)
		{
			/* [A] psx-pc: interp_t of the move of the next frame (see the NOTE above) */
			RainPtr->position.vy += InterpInt(0, RAIN_FALL_SPEED);
			RainPtr->position.vx -= InterpInt(0, RAIN_WIND_DRIFT * Wind.vx / 2);
			RainPtr->position.vz -= InterpInt(0, RAIN_WIND_DRIFT * Wind.vz / 2);
		}
		else
#endif
		if (pauseflag == 0)
		{
			RainPtr->position.vy += RAIN_FALL_SPEED;
			RainPtr->position.vx -= RAIN_WIND_DRIFT * Wind.vx / 2;	/* [A] psx-pc: see the NOTE above */
			RainPtr->position.vz -= RAIN_WIND_DRIFT * Wind.vz / 2;
		}

		pos.vx = RainPtr->position.vx - camera_position.vx;
		pos.vy = RainPtr->position.vy - camera_position.vy;
		pos.vz = RainPtr->position.vz - camera_position.vz;

		oldxy = RainPtr->oldposition.vx | RainPtr->oldposition.vy;

		z = EfxRtps(&pos, &screen);
		EfxCamView(pos.vx, pos.vy, pos.vz, &c);

		if (z >= DROP_MIN_Z && z <= DROP_MAX_Z &&
			screen.x >= DROP_SCREEN_LEFT && screen.x < DROP_SCREEN_RIGHT &&
			screen.y >= DROP_SCREEN_TOP && screen.y < DROP_SCREEN_BOTTOM)
		{
			if (oldxy != 0)
			{
				/* the streak from the new end to the last position, the width across it */
				dx = (float)(RainPtr->oldposition.vx - screen.x);
				dy = (float)(RainPtr->oldposition.vy - screen.y);

#ifdef OPENDRIVER_INTERPOLATE
				/* [A] psx-pc: the last position is interp_t of a frame back: the streak as long as a frame's */
				if (interp_frame && interp_t > 0.0f)
				{
					dx /= interp_t;
					dy /= interp_t;
				}
#endif

				len = sqrtf(dx * dx + dy * dy);

				if (len > 0.0f)
				{
					wx = -dy / len * RAIN_DROP_WIDTH;
					wy = dx / len * RAIN_DROP_WIDTH;
				}
				else
				{
					wx = RAIN_DROP_WIDTH;
					wy = 0.0f;
				}

				view[0] = c;
				EfxScreenView(&c, wx, wy, &view[1]);
				EfxScreenView(&c, dx, dy, &view[2]);
				EfxScreenView(&c, dx + wx, dy + wy, &view[3]);

				/* the PC: rand() & 0x1F + 40; the textured colours are doubled (128 = 1.0) */
				level_seed = level_seed * 1103515245u + 12345u;
				level = ((level_seed >> 16) & 0x1F) + 40;

				for (i = 0; i < 4; i++)
				{
					p[i].r = p[i].g = p[i].b = (unsigned char)(i < 2 ? level / 2 : level / 4);
				}

				EfxSetQuadUV(p, &lightref_texture);

				EfxAddPoly(z >> 3, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_GOURAUD, lightref_texture.tpageid | TPAGE_SEMITRANS_ADD, lightref_texture.clutid, p, view);
			}

			RainPtr->oldposition.vx = screen.x;
			RainPtr->oldposition.vy = screen.y;
		}
		else
		{
			gRainAlloc[--gNextRainDrop] = RainPtr->oldposition.pad;
		}

		RainPtr++;
	}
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
// NOTE: [A] psx-pc: the flakes are kept and drawn from DROP_MIN_Z 1 (in front of the eye), not from
// 151: the PC drawing clips at its near plane (EfxClipNear).
// NOTE: [A] psx-pc: in the in-between frame (interp_frame, OPENDRIVER_INTERPOLATE, game/interp.h, drawn paused)
// the flakes move interp_t of the next frame's move and the flake is stretched back to a frame's length
// (1 / interp_t); what it writes interp_fx.c puts back after it.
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
#ifdef OPENDRIVER_INTERPOLATE
		if (interp_frame)
		{
			/* [A] psx-pc: interp_t of the move of the next frame (see the NOTE above) */
			RainPtr->position.vy += InterpInt(0, SNOW_FALL_SPEED);
			RainPtr->position.vx -= InterpInt(0, Wind.vx);
			RainPtr->position.vz -= InterpInt(0, Wind.vz);
		}
		else
#endif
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

#ifdef OPENDRIVER_INTERPOLATE
		/* [A] psx-pc: the last position is interp_t of a frame back: the flake as long as a frame's */
		if (interp_frame && interp_t > 0.0f)
		{
			v.vx = newpos.vx + (int)((float)(v.vx - newpos.vx) / interp_t);
			v.vy = newpos.vy + (int)((float)(v.vy - newpos.vy) / interp_t);
			v.vz = newpos.vz + (int)((float)(v.vz - newpos.vz) / interp_t);
		}
#endif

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

		if (z < DROP_MIN_Z || z > DROP_MAX_Z ||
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
}

// [0x4a064] [D] [A]
// Rain splashes: drops of light scattered on the ground of the view triangle in front of
// the camera (the camera and two points 4096 away at +-FrAng).
// NOTE: splashColour is an int in the IDB; it holds a CVECTOR (r, g, b, cd in byte order).
// NOTE: [A] psx-pc: the GTE rotation is the integer projection of the PC effects drawing
// (EfxSetRotMatrix, debris.c); ShowLight draws.
// NOTE: [A] psx-pc: drawn in the in-between frame too (interp_frame, OPENDRIVER_INTERPOLATE, game/interp.h,
// paused), else the splashes would come and go at 30 Hz; interp_fx.c puts splashRandomSeed back after it.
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

#ifdef OPENDRIVER_INTERPOLATE
	if (pauseflag != 0 && !interp_frame)	/* [A] psx-pc: see the NOTE above */
#else
	if (pauseflag != 0)
#endif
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
// float face_camera). It sorts by its OT index among the effects, as on the PSX.
// NOTE: [A] psx-pc: the streak hangs below the road it reflects in; each corner is moved along its
// ray from the eye onto the road plane through the position (the same screen point, the depth of
// the road there), and the streak is a decal (EFX_DECAL: depth tested, biased towards the eye):
// the road does not cover it, the cars and buildings in front do (it was not depth tested and was
// drawn over everything; the PSX sorted it behind what the OT put nearer).
// NOTE: [A] psx-pc: the plane is REFLECTION_LIFT above the road: the decal bias moves a primitive's
// nearer points less (glide_gl SetBiasOow), and the end of the streak towards the camera fought
// with the road in the rain (z-fighting).
// NOTE: [A] psx-pc: no nearest distance (the original: not drawn nearer than 150): the
// PC drawing clips at its near plane (EfxClipNear); a depth behind the eye counts as 0 for the
// streak's length and the OT index.
char *DisplayLightReflections(IVECTOR *position, CVECTOR *colour, short size, unsigned short *uvCoords)
{
	EFX_VERT p[4];
	VECTOR4 c;
	VECTOR4 view[4];
	VECTOR4 up;
	float plane;
	float dot;
	float t;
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

	/* [A] psx-pc: no nearest distance (the original: from 150), see the NOTE above */
	if (z < 0)
		z = 0;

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

	/* the way down of the world in view space, for the road plane through c */
	EfxCamView(0.0f, 1.0f, 0.0f, &up);
	plane = up.vx * c.vx + up.vy * c.vy + up.vz * c.vz - REFLECTION_LIFT;

	for (i = 0; i < 4; i++)
	{
		EfxCamObjView(&c, &face_camera_work, &v[i], &view[i]);

		/* [A] psx-pc: the corner moved along its ray onto the road (see the NOTE above) */
		dot = up.vx * view[i].vx + up.vy * view[i].vy + up.vz * view[i].vz;

		if (dot != 0.0f)
		{
			t = plane / dot;

			if (t > 0.0f)
			{
				view[i].vx *= t;
				view[i].vy *= t;
				view[i].vz *= t;
			}
		}
	}

	EfxAddPoly(z >> 4, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_DECAL, uvCoords[4] | TPAGE_SEMITRANS_ADD, uvCoords[5], p, view);

	return NULL;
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
/* NOTE: psx-pc: guess: the reach of the lamps as the PC's lamp sectors around the player (13 x 13,
   Ultra 21 x 21, of the 3000 cells): 6.5 and 10.5 cells */
#define LAMP_REACH			19500.0f
#define LAMP_REACH_ULTRA	31500.0f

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
// NOTE: [A] psx-pc: and no farther than the PC's lamps reach: LAMP_REACH, with Ultra
// (gUltraLamps) LAMP_REACH_ULTRA.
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

	fade_end = gUltraLamps ? LAMP_REACH_ULTRA : LAMP_REACH;	/* [A] psx-pc: see the NOTE above */

	if (fade_end > far_clip)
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
// - the headlight of car 0 by its front corner damage (damage[0], damage[1]) with the detail option
//   gDoPlayerHeadlight (the PC's flag of the same name, on but in the mission recordings): without it
//   the PSX light pool of the car shows the headlights (debris.c PlacePoolForCar), with it the lamp
//   does and the pool is not drawn;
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

	if (gDoPlayerHeadlight && (left < LAMP_HEADLIGHT_DAMAGE || right < LAMP_HEADLIGHT_DAMAGE))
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
