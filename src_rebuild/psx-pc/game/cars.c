#include "driver.h"
/* Driver 1 PSX - car model construction, drawing, wheels, lighting and cosmetics.
   IDA folder: GAME\CARS.C (0x3A45C-0x3E540, InitCarCosmetics at 0x52620).
   Written close to REDRIVER2 cars.c. */

#include <string.h>
#include <stdint.h>

#include "../dr_types.h"

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct POLYFT4 POLYFT4;
typedef struct POLYFT3 POLYFT3;
typedef struct POLYGT3 POLYGT3;
typedef struct POLYGT4 POLYGT4;

struct POLYFT4
{
  unsigned char id;
  unsigned char texture_set;
  unsigned char texture_id;
  unsigned char spare;
  unsigned char v0;
  unsigned char v1;
  unsigned char v2;
  unsigned char v3;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO uv3;
  RGB color;
};
DR_SIZE(POLYFT4, 20);

struct POLYFT3
{
  unsigned char id;
  unsigned char texture_set;
  unsigned char texture_id;
  unsigned char spare;
  unsigned char v0;
  unsigned char v1;
  unsigned char v2;
  unsigned char pad;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO pad2;
  RGB color;
};
DR_SIZE(POLYFT3, 20);

struct POLYGT3
{
  u_char id;
  u_char texture_set;
  u_char texture_id;
  u_char spare;
  u_char v0;
  u_char v1;
  u_char v2;
  u_char pad;
  u_char n0;
  u_char n1;
  u_char n2;
  u_char pad2;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO pad3;
  RGB color;
};
DR_SIZE(POLYGT3, 24);

struct POLYGT4
{
  u_char id;
  u_char texture_set;
  u_char texture_id;
  u_char spare;
  u_char v0;
  u_char v1;
  u_char v2;
  u_char v3;
  u_char n0;
  u_char n1;
  u_char n2;
  u_char n3;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO uv3;
  RGB color;
};
DR_SIZE(POLYGT4, 24);
/* ---- end of IDB types ---- */

#define MAX_CAR_POLYS		666		/* carPolyBuffer has one entry more: an F4 adds two */

#define CAR_ARCH_OT			28		/* the OT entry of the wheel arch (F3) polygons */
#define CAR_BODY_OT			8		/* the OT offset of the body polygons */
#define WHEEL_OT			9		/* the OT offset of the wheel polygons */
#define CAR_STACK_SCRATCH	776		/* DrawCarObject runs plotNewCarModel with the stack in the scratchpad (0x308) */

#define CAR_INTENSITY_LEVEL3	0x282828	/* combointensity of the cars on GameLevel 3 */
#define CAR_FRUSTUM_RADIUS	800
#define MINICARS_LIFT		120		/* the mini cars cheat draws the car this much higher */
#define STILTS_LIFT			180		/* with the stilts cheat */
#define LOD_LEVEL2_SCALE	5		/* GameLevel 2 switches to the low detail cars 5 times farther */

#define WATER_DEPTH			220		/* a car below this height on a water cell is in the water */
#define WATER_SPLASH_HEIGHT	100
#define TIME_IN_WATER		25		/* gTimeInWater out of the water */
#define SINKING_TIME		100		/* gSinkingTimer out of the water */

#define LIGHT_DAMAGE_DIM	500		/* LeftLight / RightLight: 2 below this damage, 1 below LIGHT_DAMAGE_BROKEN, 0 broken */
#define LIGHT_DAMAGE_BROKEN	1000
#define ENGINE_HEAVY_DAMAGE	3000	/* black smoke (and exhaust smoke) above this damage */
#define ENGINE_DAMAGE		2000	/* white smoke above this damage */
#define FLAME_SPEED			59999	/* engine flames and exhaust smoke while abs(speed << 13) is within this */
#define SMOKE_SPEED			399999	/* engine smoke while abs(speed << 13) is within this */
#define INDICATOR_SPEED		199		/* PlayerCarFX: the indicators while wheel_speed is within -199..0x4B0C6 */
#define INDICATOR_SPEED_MAX	0x4B0C6
#define INDICATOR_ANGLE		200		/* the indicator shows beyond this wheel_angle */
#define REPLAY_MODE_GHOST	8		/* NOTE: guess - ReplayMode of a replay with the mission car drawn transparent */

#define WHEEL_RADIUS		101		/* the rim vertices of the wheel models */
#define WHEELSPIN_ROTATION	700		/* the back wheels turn this fast while spinning */
#define FAST_WHEEL_SPEED	500		/* the fast (blurred) wheel model beyond this rotation step */
#define WHEEL_TRACK_OFFSET	25		/* the wheels sit this much outside wheelDisp */
#define WHEEL_SUSPENSION	50		/* the wheel height below wheelDisp before susCompression */
#define PSX_RAM_SIZE		0x800000

// NOTE: [A] helper (the inline copy at the three places of DrawCar): the draw matrix of the car
// is its body matrix with rows 0 and 2 bit-inverted (~m, as REDRIVER2), the translation is not
// copied.
void SetDrawCarMatrix(int id)
{
	IMATRIX *src, *dst;

	src = &car_data[id].where;
	dst = &drawCarMat[id];

	dst->m[0][0] = ~src->m[0][0];
	dst->m[0][1] = ~src->m[0][1];
	dst->m[0][2] = ~src->m[0][2];
	dst->m[1][0] = src->m[1][0];
	dst->m[1][1] = src->m[1][1];
	dst->m[1][2] = src->m[1][2];
	dst->m[2][0] = ~src->m[2][0];
	dst->m[2][1] = ~src->m[2][1];
	dst->m[2][2] = ~src->m[2][2];
}

/* ---- [A] psx-pc: the GTE steps of the car drawing (rule 5) ----
   The PSX car drawing loads its matrices into the GTE. Here the projection goes to the PD_* API
   (Engine/psxdraw.c) and the integer steps below work on an explicit matrix, so the step's GTE
   state (asmmath.c gteRot / gteTrans) is not touched by the drawing. */

#define GTE_ZSF3			0x155	/* InitGeom: avsz3 = ZSF3 * (sz0 + sz1 + sz2) >> 12 */
#define GTE_ZSF4			0x100	/* InitGeom: avsz4 = ZSF4 * (sz0 + ... + sz3) >> 12 */

// [A]
// the GTE IR limit (lm = 0)
static short Car_LimitIR(long long v)
{
	if (v > 0x7FFF)
		return 0x7FFF;
	if (v < -0x8000)
		return -0x8000;
	return (short)v;
}

// [A]
// PsyQ MulMatrix0 (m2 = m0 * m1, each element through gte_rtv0, limited to a short), without
// loading m0 as the step's current rotation.
static void Car_MulMatrix0(IMATRIX *m0, IMATRIX *m1, IMATRIX *m2)
{
	int i, j;
	short r[3][3];

	for (j = 0; j < 3; j++)
	{
		for (i = 0; i < 3; i++)
		{
			r[i][j] = Car_LimitIR(((long long)m0->m[i][0] * m1->m[0][j] + (long long)m0->m[i][1] * m1->m[1][j] +
				(long long)m0->m[i][2] * m1->m[2][j]) >> 12);
		}
	}

	memcpy(m2->m, r, sizeof(r));
}

// [A]
// gte_SetRotMatrix(m) + gte_ldv0(v) + gte_rtv0 + gte_stsv(out): out = m * v >> 12, limited.
static void Car_RotV0(IMATRIX *m, SVECTOR *v, SVECTOR *out)
{
	short r[3];
	int i;

	for (i = 0; i < 3; i++)
		r[i] = Car_LimitIR(((long long)m->m[i][0] * v->vx + (long long)m->m[i][1] * v->vy + (long long)m->m[i][2] * v->vz) >> 12);

	out->vx = r[0];
	out->vy = r[1];
	out->vz = r[2];
}

// [A]
// gte_nclip of three screen points (the sign of the winding).
static int Car_NClip(const DVECTOR *s0, const DVECTOR *s1, const DVECTOR *s2)
{
	return s0->vx * s1->vy + s1->vx * s2->vy + s2->vx * s0->vy - s0->vx * s2->vy - s1->vx * s0->vy - s2->vx * s1->vy;
}

// [A]
// gte_avsz3 / gte_avsz4 + gte_stotz: the OTZ (0..0xFFFF) of the screen z values.
static int Car_OTZ(int zsf, int sum)
{
	int otz;

	otz = (int)(((long long)zsf * sum) >> 12);

	if (otz < 0)
		otz = 0;
	else if (otz > 0xFFFF)
		otz = 0xFFFF;

	return otz;
}

// [A]
// a vertex of a textured primitive: the screen point and the u/v of the low half of a PSX uv word
static void Car_SetVert(PD_VERT *v, const DVECTOR *s, unsigned int uvWord, unsigned int rgb)
{
	v->x = s->vx;
	v->y = s->vy;
	v->u = uvWord & 0xff;
	v->v = (uvWord >> 8) & 0xff;
	v->r = rgb & 0xff;
	v->g = (rgb >> 8) & 0xff;
	v->b = (rgb >> 16) & 0xff;
	v->pad = 0;
}

/* [A] psx-pc: the 3D path (docs/psx_render.md). The PSX draws a car with the matrix camera x car
   and the translation camera x (pos - camera) that DrawCar passes on; the float transform is made
   from the car's own matrix and world position instead (PD_SetObjectRot / PD_SetObjectPos), which
   DrawCar keeps here for DrawCarObject and DrawCarWheels. Only the drawing reads them. */
static IMATRIX *car_draw_mat;		/* [A] drawCarMat[id] of the car being drawn */
static IVECTOR car_draw_pos;		/* [A] its world position (y up negated, the cheat lifts included) */

/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x853D8 */
CAR_COSMETICS player_car_cosmetics[48] =
{
	{
		{ 130, 40, -525 },
		{ 145, 40, -525 },
		{ 150, 40, 520 },
		{ 110, 40, 520 },
		{ 110, 40, 520 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 170, 30, -560 },
		{ 165, 30, 540 },
		{ 130, 30, 540 },
		{ 90, 30, 540 },
		{ -100, 120, 580 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 200, -165, 340 }, { 200, -165, -310 }, { -200, -165, 340 }, { -200, -165, -310 } },
		4096,
		8,
	},
	{
		{ 170, 40, -550 },
		{ 125, 40, -550 },
		{ 150, 50, 550 },
		{ 150, 50, 550 },
		{ 120, 50, 550 },
		{ -100, 90, 580 },
		{ 0, 10, -540 },
		{ -32, 30, -540 },
		{ { 200, -175, 300 }, { 200, -185, -290 }, { -200, -175, 300 }, { -200, -185, -290 } },
		4096,
		8,
	},
	{
		{ 150, 35, -520 },
		{ 170, 35, -520 },
		{ 155, -5, 520 },
		{ 155, 0, 520 },
		{ 110, -5, 520 },
		{ -100, 40, 540 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 200, -165, 310 }, { 200, -165, -290 }, { -200, -165, 310 }, { -200, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 158, 70, -570 },
		{ 150, 30, 550 },
		{ 140, 30, 550 },
		{ 110, 40, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 140, 40, -530 },
		{ 170, 40, -540 },
		{ 138, 40, 525 },
		{ 138, 40, 525 },
		{ 0, 40, 540 },
		{ -100, 100, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -520 },
		{ { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } },
		4096,
		8,
	},
	{
		{ 140, 40, -540 },
		{ 170, 40, -540 },
		{ 145, 40, 530 },
		{ 138, 40, 530 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 200, -165, 325 }, { 200, -165, -280 }, { -200, -165, 325 }, { -200, -165, -280 } },
		4096,
		8,
	},
	{
		{ 140, 40, -520 },
		{ 170, 45, -520 },
		{ 150, 0, 520 },
		{ 138, 0, 520 },
		{ 120, 40, 520 },
		{ -100, 80, 560 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 200, -165, 325 }, { 200, -165, -270 }, { -200, -165, 325 }, { -200, -165, -270 } },
		4096,
		8,
	},
	{
		{ 130, 10, -490 },
		{ 160, 50, -490 },
		{ 150, 0, 490 },
		{ 165, 0, 490 },
		{ 160, 10, 490 },
		{ -90, 80, 500 },
		{ 0, 10, -470 },
		{ -32, 30, -470 },
		{ { 180, -160, 330 }, { 180, -160, -260 }, { -180, -160, 330 }, { -180, -160, -260 } },
		4096,
		8,
	},
	{
		{ 115, 35, -550 },
		{ 150, 35, -550 },
		{ 160, 35, 550 },
		{ 150, 30, 550 },
		{ 135, 35, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 170, -165, 320 }, { 170, -165, -290 }, { -170, -165, 320 }, { -170, -165, -290 } },
		4096,
		8,
	},
	{
		{ 140, 30, -510 },
		{ 140, 50, -510 },
		{ 170, -20, 490 },
		{ 180, 0, 490 },
		{ 180, 35, 490 },
		{ -100, 110, 530 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 360 }, { 190, -165, -270 }, { -190, -165, 360 }, { -190, -165, -270 } },
		4096,
		8,
	},
	{
		{ 120, 30, -480 },
		{ 150, 30, -480 },
		{ 150, 35, 480 },
		{ 150, 35, 480 },
		{ 130, 35, 480 },
		{ -100, 80, 520 },
		{ 0, 10, -450 },
		{ -32, 30, -480 },
		{ { 190, -165, 300 }, { 190, -165, -270 }, { -190, -165, 300 }, { -190, -165, -270 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 158, 70, -570 },
		{ 150, 30, 550 },
		{ 140, 30, 550 },
		{ 110, 40, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 120, 30, -530 },
		{ 148, 30, -540 },
		{ 145, 15, 520 },
		{ 120, 15, 520 },
		{ 0, 40, 540 },
		{ -100, 100, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -520 },
		{ { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } },
		4096,
		8,
	},
	{
		{ 120, 40, -510 },
		{ 135, 40, -510 },
		{ 138, 40, 530 },
		{ 138, 40, 530 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 180, -165, 325 }, { 180, -165, -260 }, { -180, -165, 325 }, { -180, -165, -260 } },
		4096,
		8,
	},
	{
		{ 140, 40, -500 },
		{ 170, 50, -500 },
		{ 138, 40, 510 },
		{ 138, 40, 510 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 185, -180, 280 }, { 185, -180, -290 }, { -185, -180, 280 }, { -185, -180, -290 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 158, 70, -570 },
		{ 150, 30, 550 },
		{ 110, 40, 550 },
		{ 110, 40, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 20, -525 },
		{ 130, 20, -570 },
		{ 120, 10, 550 },
		{ 115, 10, 550 },
		{ 85, 10, 550 },
		{ -100, 80, 550 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 180, -165, 300 }, { 180, -165, -280 }, { -180, -165, 300 }, { -180, -165, -280 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 158, 70, -570 },
		{ 150, 30, 550 },
		{ 140, 30, 550 },
		{ 110, 40, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 170, -165, 335 }, { 170, -165, -300 }, { -170, -165, 335 }, { -170, -165, -300 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 158, 70, -570 },
		{ 150, 30, 550 },
		{ 140, 30, 550 },
		{ 110, 40, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 210, -165, 310 }, { 210, -165, -280 }, { -210, -165, 380 }, { -210, -165, -280 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 158, 70, -570 },
		{ 150, 30, 550 },
		{ 140, 30, 550 },
		{ 110, 40, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 40, -530 },
		{ 148, 80, -540 },
		{ 138, 40, 525 },
		{ 138, 40, 525 },
		{ 0, 40, 540 },
		{ -100, 100, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -520 },
		{ { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } },
		4096,
		8,
	},
	{
		{ 140, 40, -540 },
		{ 148, 80, -540 },
		{ 138, 40, 530 },
		{ 138, 40, 530 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 180, -165, 350 }, { 180, -165, -270 }, { -180, -165, 350 }, { -180, -165, -270 } },
		4096,
		8,
	},
	{
		{ 140, 40, -540 },
		{ 148, 80, -540 },
		{ 138, 40, 530 },
		{ 138, 40, 530 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 210, -165, 410 }, { 210, -165, -300 }, { -210, -165, 410 }, { -210, -165, -300 } },
		4096,
		8,
	},
	{
		{ 120, 40, -450 },
		{ 158, 70, -450 },
		{ 140, 0, 555 },
		{ 120, 0, 555 },
		{ 90, 0, 555 },
		{ -100, 50, 570 },
		{ 0, 10, -490 },
		{ -32, 30, -470 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 120, 20, -500 },
		{ 158, 20, -500 },
		{ 150, 30, 490 },
		{ 140, 30, 490 },
		{ 110, 30, 490 },
		{ -100, 80, 500 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 120, 50, -525 },
		{ 130, 50, -530 },
		{ 130, 40, 520 },
		{ 130, 40, 520 },
		{ 80, 40, 520 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 170, -165, 310 }, { 170, -165, -290 }, { -170, -165, 310 }, { -170, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 50, -525 },
		{ 158, 40, -570 },
		{ 170, 30, 550 },
		{ 170, 30, 550 },
		{ 140, 30, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 210, -165, 380 }, { 210, -165, -290 }, { -210, -165, 380 }, { -210, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 158, 70, -570 },
		{ 150, 30, 550 },
		{ 140, 30, 550 },
		{ 110, 40, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 40, -530 },
		{ 148, 80, -540 },
		{ 138, 40, 525 },
		{ 138, 40, 525 },
		{ 0, 40, 540 },
		{ -100, 100, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -520 },
		{ { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } },
		4096,
		8,
	},
	{
		{ 130, 60, -510 },
		{ 155, 60, -510 },
		{ 160, 20, 490 },
		{ 160, 40, 490 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 200, -165, 325 }, { 200, -165, -280 }, { -200, -165, 325 }, { -200, -165, -280 } },
		4096,
		8,
	},
	{
		{ 130, 40, -490 },
		{ 148, 40, -490 },
		{ 150, 30, 480 },
		{ 150, 30, 480 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 170, -165, 310 }, { 170, -165, -235 }, { -170, -165, 310 }, { -170, -165, -235 } },
		4096,
		8,
	},
	{
		{ 120, 40, -525 },
		{ 160, 40, -500 },
		{ 160, -15, 510 },
		{ 160, 0, 510 },
		{ 160, 15, 510 },
		{ -100, 100, 520 },
		{ 0, 10, -490 },
		{ -32, 30, -470 },
		{ { 180, -165, 310 }, { 185, -165, -270 }, { -180, -165, 310 }, { -185, -165, -270 } },
		4096,
		8,
	},
	{
		{ 125, 60, -550 },
		{ 158, 60, -550 },
		{ 160, 50, 550 },
		{ 160, 50, 550 },
		{ 135, 50, 550 },
		{ -100, 115, 580 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 185, -165, 325 }, { 185, -165, -305 }, { -185, -165, 325 }, { -185, -165, -305 } },
		4096,
		8,
	},
	{
		{ 130, 50, -525 },
		{ 150, 50, -530 },
		{ 120, 30, 520 },
		{ 120, 30, 540 },
		{ 80, 30, 540 },
		{ -100, 100, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 180, -165, 340 }, { 180, -165, -290 }, { -180, -165, 340 }, { -180, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 40, -450 },
		{ 150, 40, -450 },
		{ 150, 10, 450 },
		{ 150, 5, 450 },
		{ 115, 0, 450 },
		{ -100, 40, 480 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -175, 310 }, { 190, -175, -250 }, { -190, -175, 310 }, { -190, -175, -250 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 158, 40, -525 },
		{ 135, 20, 520 },
		{ 135, 20, 520 },
		{ 135, 20, 520 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 180, -165, 330 }, { 180, -180, -260 }, { -180, -165, 330 }, { -180, -180, -260 } },
		4096,
		8,
	},
	{
		{ 145, 40, -570 },
		{ 175, 40, -570 },
		{ 170, 30, 550 },
		{ 150, 30, 550 },
		{ 130, 30, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 60, -530 },
		{ 170, 60, -540 },
		{ 180, 40, 525 },
		{ 180, 40, 525 },
		{ 160, 40, 540 },
		{ -100, 100, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -520 },
		{ { 186, -175, 350 }, { 186, -175, -310 }, { -186, -175, 350 }, { -186, -175, -310 } },
		4096,
		8,
	},
	{
		{ 140, 60, -540 },
		{ 160, 60, -540 },
		{ 160, 60, 530 },
		{ 138, 60, 530 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 190, -190, 350 }, { 190, -190, -320 }, { -190, -190, 350 }, { -190, -190, -320 } },
		4096,
		8,
	},
	{
		{ 135, 60, -500 },
		{ 158, 80, -500 },
		{ 145, 40, 540 },
		{ 145, 40, 540 },
		{ 145, 50, 540 },
		{ -100, 115, 580 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 370 }, { 190, -165, -285 }, { -190, -165, 370 }, { -190, -165, -285 } },
		4096,
		8,
	},
	{
		{ 130, 50, -525 },
		{ 150, 50, -530 },
		{ 150, 55, 520 },
		{ 120, 50, 540 },
		{ 80, 50, 540 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 180, -190, 310 }, { 180, -190, -290 }, { -180, -190, 310 }, { -180, -190, -290 } },
		4096,
		8,
	},
	{
		{ 130, 40, -450 },
		{ 150, 40, -450 },
		{ 90, 10, 450 },
		{ 150, 5, 450 },
		{ 115, 0, 450 },
		{ -100, 40, 480 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -175, 310 }, { 190, -175, -250 }, { -190, -175, 310 }, { -190, -175, -250 } },
		4096,
		8,
	},
	{
		{ 130, 40, -525 },
		{ 158, 70, -570 },
		{ 150, 30, 550 },
		{ 140, 30, 550 },
		{ 110, 40, 550 },
		{ -100, 80, 560 },
		{ 0, 10, -490 },
		{ -32, 30, -500 },
		{ { 190, -165, 310 }, { 190, -165, -290 }, { -190, -165, 310 }, { -190, -165, -290 } },
		4096,
		8,
	},
	{
		{ 130, 40, -530 },
		{ 148, 80, -540 },
		{ 138, 40, 525 },
		{ 138, 40, 525 },
		{ 0, 40, 540 },
		{ -100, 100, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -520 },
		{ { 186, -165, 350 }, { 186, -165, -265 }, { -186, -165, 350 }, { -186, -165, -265 } },
		4096,
		8,
	},
	{
		{ 140, 40, -540 },
		{ 148, 80, -540 },
		{ 138, 40, 530 },
		{ 138, 40, 530 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 190, -165, 350 }, { 190, -165, -300 }, { -190, -165, 350 }, { -190, -165, -300 } },
		4096,
		8,
	},
	{
		{ 140, 30, -470 },
		{ 148, 60, -470 },
		{ 138, 30, 500 },
		{ 138, 40, 500 },
		{ 0, 40, 540 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 190, -165, 330 }, { 190, -165, -270 }, { -190, -165, 330 }, { -190, -165, -270 } },
		4096,
		8,
	},
	{
		{ 140, 40, -510 },
		{ 120, 80, -510 },
		{ 150, 10, 500 },
		{ 138, 30, 500 },
		{ 0, 40, 500 },
		{ -100, 110, 540 },
		{ 0, 10, -500 },
		{ 0, 30, -500 },
		{ { 185, -180, 315 }, { 185, -180, -280 }, { -185, -180, 315 }, { -185, -180, -280 } },
		4096,
		8,
	},
};
int transparent;	/* 0x96978 */
int trayoffset = 24;	/* 0x96A3C */
int gDoSmoke;	/* 0x96A44 */
SVECTOR carDisplayOffset = { 0, 18, -25 };	/* 0x96A4C */
int shinyCarsOption = 1;	/* 0x96A88 */
DENTUVS *gTempCarUVPtr;	/* 0x972F0 */
unsigned int savedSP;	/* 0x973AC */
int whichCP;	/* 0x973B0 */
char LeftLight;	/* 0x97458 */
char RightLight;	/* 0x97460 */
unsigned char carLightingNormals[512];	/* 0xAB454 */
int FrontWheelRotation[25];	/* 0xAB654 */
int BackWheelRotation[25];	/* 0xAB6C4 */
CAR_POLY carPolyBuffer[667];	/* 0xAB728 */
CAR_MODEL NewCarModel[4];	/* 0xAF5B0 */
DENTUVS gTempHDCarUVDump[25][150];	/* 0xAFA10 */
DENTUVS gTempLDCarUVDump[4][50];	/* 0xB6DBC */
unsigned short civ_clut[600];	/* 0xBE9FC */

// [0x3A45C] [D] [A]
// NOTE: D1 plots seven CAR_POLY lists. ghost (the transparent flag) picks VeryShinyTable and
// leaves the normal polygons unlinked; the shine polygons are still linked.
// NOTE: [A] psx-pc: no primitive buffer; plotCarGlobals.ot carries the OT index of the list
// (cast to the int * of the IDB type), not a pointer into current->ot. The plotters add PD_AddPoly
// at that index + otz / 2.
void plotNewCarModel(CAR_MODEL *car, int ghost)
{
	plotCarGlobals _pg;

	_pg.primptr = NULL;
	_pg.pciv_clut = civ_clut;
	_pg.intensity = 0;
	_pg.ShineyTPageASL16 = (texture_pages[ShinyTexturePage] | TPAGE_SEMITRANS_ADD) << 16;
	_pg.ShineyClutASL16 = texture_cluts[ShinyTexturePage][0] << 16;
	_pg.ghost = ghost;
	_pg.damageLevel = (unsigned char *)gTempCarUVPtr;
	_pg.shineyTable = Car0_ShinyTable;

	if (ghost != 0)
		_pg.shineyTable = VeryShinyTable;

	// draw wheel arches
	_pg.ot = (int *)(intptr_t)CAR_ARCH_OT;
	plotCarPolyFT3(car->numF3, car->pF3, car->vlist, &_pg, 0, 0);

	// draw car body
	_pg.intensity = combointensity & 0xffffff;
	_pg.ot = (int *)(intptr_t)CAR_BODY_OT;

	if (gDoCrates != 0 && car == NewCarModel)
		_pg.ot = (int *)(intptr_t)trayoffset;

	plotCarPolyFT3(car->numFT3, car->pFT3, car->vlist, &_pg, 0, 0);
	plotCarPolyFT4(car->numFT4, car->pFT4, car->vlist, &_pg, 0, 0);

	_pg.ot = (int *)(intptr_t)CAR_BODY_OT;

	// paletted (civilian) polygons
	plotCarPolyFT3(car->numGT3, car->pGT3, car->vlist, &_pg, gCarPalette, 0);
	plotCarPolyFT4(car->numGT4, car->pGT4, car->vlist, &_pg, gCarPalette, 0);

	// shiny polygons
	plotCarPolyFT3(car->numGT3ref, car->pGT3ref, car->vlist, &_pg, 0, 1);
	plotCarPolyFT4(car->numGT4ref, car->pGT4ref, car->vlist, &_pg, 0, 1);
#if 0 // the PSX primitives
	plotCarGlobals _pg;

	_pg.primptr = (unsigned char *)current->primptr;
	_pg.pciv_clut = civ_clut;
	_pg.intensity = 0;
	_pg.ShineyTPageASL16 = (texture_pages[ShinyTexturePage] | TPAGE_SEMITRANS_ADD) << 16;
	_pg.ShineyClutASL16 = texture_cluts[ShinyTexturePage][0] << 16;
	_pg.ghost = ghost;
	_pg.damageLevel = (unsigned char *)gTempCarUVPtr;
	_pg.shineyTable = Car0_ShinyTable;

	if (ghost != 0)
		_pg.shineyTable = VeryShinyTable;

	// NOTE: [A] plotCarGlobals.ot is an int * in the IDB; it carries an OTTYPE * here (wider on
	// the PC) and the plotters cast it back.

	// draw wheel arches
	_pg.ot = (int *)(current->ot + CAR_ARCH_OT);
	plotCarPolyFT3(car->numF3, car->pF3, car->vlist, &_pg, 0, 0);

	// draw car body
	_pg.intensity = combointensity & 0xffffff;
	_pg.ot = (int *)(current->ot + CAR_BODY_OT);

	if (gDoCrates != 0 && car == NewCarModel)
		_pg.ot = (int *)(current->ot + trayoffset);

	plotCarPolyFT3(car->numFT3, car->pFT3, car->vlist, &_pg, 0, 0);
	plotCarPolyFT4(car->numFT4, car->pFT4, car->vlist, &_pg, 0, 0);

	_pg.ot = (int *)(current->ot + CAR_BODY_OT);

	// paletted (civilian) polygons
	plotCarPolyFT3(car->numGT3, car->pGT3, car->vlist, &_pg, gCarPalette, 0);
	plotCarPolyFT4(car->numGT4, car->pGT4, car->vlist, &_pg, gCarPalette, 0);

	// shiny polygons
	plotCarPolyFT3(car->numGT3ref, car->pGT3ref, car->vlist, &_pg, 0, 1);
	plotCarPolyFT4(car->numGT4ref, car->pGT4ref, car->vlist, &_pg, 0, 1);

	current->primptr = (char *)_pg.primptr;
#endif
}

// [0x3A698] [D] [A]
// NOTE: D1 takes the car id and the model slot (civilian_ai_data model; 0 for the player).
// slot != 0 uses the HD damage dump and no lighting, slot 0 (the player model) places the
// water/shadow and computes the shine UVs.
// NOTE: [A] psx-pc: the 3D path: also keeps the car's world position and drawCarMat[id] (after
// the mini cars scale) in car_draw_pos / car_draw_mat for the float transform of DrawCarObject and
// DrawCarWheels. The game-state writes (drawCarMat, the water, the lights) and MulMatrix0 are
// unchanged.
void DrawCar(int id, int slot)
{
	int modelSlot;
	int cosmeticsIndex;
	int visibility;
	int WheelSpeed;
	int detailDistance;
	int i;
	CAR_DATA *cp;
	CIV_STATE *ai;
	MODEL *lowModel;
	CVECTOR col;
	ROUTE_DATA route;
	IVECTOR pos;
	IMATRIX workmatrix;

	modelSlot = slot & 3;

	if (GameLevel == 3)
		combointensity = CAR_INTENSITY_LEVEL3;

	// in-car camera: only the lights
	if (cameraview == 2 && id == CameraCar)
	{
		if (modelSlot == 0 && ROADS_GetRouteData(car_data[0].location.vx, car_data[0].location.vz, &route))
		{
			if ((modelpointers[route.type]->shape_flags & SHAPE_FLAG_WATER) && car_data[0].location.vy < WATER_DEPTH)
			{
				if (pauseflag == 0)
				{
					if (gTimeInWater != 0)
						gTimeInWater--;

					car_data[id].st.n.linearVelocity[0] -= car_data[id].st.n.linearVelocity[0] >> 4;
					car_data[id].st.n.linearVelocity[2] -= car_data[id].st.n.linearVelocity[2] >> 4;
				}
			}
			else
			{
				gTimeInWater = TIME_IN_WATER;
				gSinkingTimer = SINKING_TIME;
			}
		}

		SetDrawCarMatrix(id);

		if (car_data[id].damage[0] < LIGHT_DAMAGE_DIM)
			LeftLight = 2;
		else
			LeftLight = car_data[id].damage[0] < LIGHT_DAMAGE_BROKEN;

		if (car_data[id].damage[1] < LIGHT_DAMAGE_DIM)
			RightLight = 2;
		else
			RightLight = car_data[id].damage[1] < LIGHT_DAMAGE_BROKEN;

		// NOTE: col is passed unset, as the original.
		if (gLightsOn != 0)
			PlacePoolForCar(id, &col, 1);

		return;
	}

	((unsigned char *)&model_draw_flag)[0] = 0;

	cosmeticsIndex = slot & 3;
	cp = &car_data[id];

	if (id == 0)
		cosmeticsIndex = 0;

	pos.vx = cp->location.vx;
	pos.vy = -cp->location.vy;
	pos.vz = cp->location.vz;

	if (gCheatFlags.MiniCars != 0)
	{
		pos.vy = -cp->location.vy + MINICARS_LIFT;

		if (gCheatFlags.Stilts != 0)
			pos.vy = -cp->location.vy + STILTS_LIFT;
	}

	SetFrustrumMatrix();
	visibility = FrustrumCheck((CELL_OBJECT *)&pos, CAR_FRUSTUM_RADIUS);

	/* [A] psx-pc: the 3D path: the world position of the car for its float transform */
	car_draw_pos = pos;

	pos.vx -= camera_position.vx;
	pos.vy -= camera_position.vy;
	pos.vz -= camera_position.vz;

	Apply_Inv_CameraMatrix(&pos);

	if (visibility == -1)
	{
		((unsigned char *)&model_draw_flag)[0] = 1;
		return;
	}

	num_cars_drawn++;

	SetDrawCarMatrix(id);

	if (gCheatFlags.MiniCars != 0)
	{
		for (i = 0; i < 9; i++)
			(&drawCarMat[id].m[0][0])[i] >>= 2;
	}

	if (id == 0)
	{
		PlayerCarFX(car_data, 0);
	}
	else if (id != MISSION_CAR_ID)
	{
		// LOD switching
		detailDistance = GameLevel == 2 ? switch_detail_distance * LOD_LEVEL2_SCALE : switch_detail_distance;

		if (pos.vz > detailDistance || gForceLowDetailCars != 0)
		{
			lowModel = gCarLowModelPtr[cosmeticsIndex];
			gTempCarUVPtr = gTempLDCarUVDump[cosmeticsIndex];

			if (lowModel != NULL)
				RenderModel(lowModel, &drawCarMat[id], &pos, 0);

			goto lights;
		}
	}

	WheelSpeed = cp->speed << 13;

	if (cp->totalDamage >= MaxPlayerDamage)
	{
		if (WheelSpeed + FLAME_SPEED < 2U * FLAME_SPEED + 1)
			AddFlamingEngine(id);

		if (WheelSpeed + SMOKE_SPEED < 2U * SMOKE_SPEED + 1)
			AddSmokingEngine(id, 1, WheelSpeed);
	}
	else if (cp->damage[0] > ENGINE_HEAVY_DAMAGE || cp->damage[1] > ENGINE_HEAVY_DAMAGE)
	{
		if (WheelSpeed + SMOKE_SPEED < 2U * SMOKE_SPEED + 1)
			AddSmokingEngine(id, 1, WheelSpeed);
	}
	else if (cp->damage[0] > ENGINE_DAMAGE || cp->damage[1] > ENGINE_DAMAGE)
	{
		if (WheelSpeed + SMOKE_SPEED < 2U * SMOKE_SPEED + 1)
			AddSmokingEngine(id, 0, WheelSpeed);
	}

	if (WheelSpeed + FLAME_SPEED < 2U * FLAME_SPEED + 1)
	{
		if (id == 0 ? gTrainingDemo == 0 : civilian_ai_data[id - 1].ctrlState != 1 && gDoSmoke != 0)
			AddExhaustSmoke(id, WheelSpeed, cp->damage[0] > ENGINE_HEAVY_DAMAGE || cp->damage[1] > ENGINE_HEAVY_DAMAGE);
	}

	if (modelSlot != 0)
	{
		// NOTE: the HD dump has rows for the civilian cars 1-24 only.
		gTempCarUVPtr = gTempHDCarUVDump[id - 1];
		PlaceShadowForCar(id);
	}
	else
	{
		if (ROADS_GetRouteData(cp->location.vx, cp->location.vz, &route))
		{
			if (GameLevel != 1 && (modelpointers[route.type]->shape_flags & SHAPE_FLAG_WATER) && cp->location.vy < WATER_DEPTH)
			{
				// in the water: splash, slow down, no shadow
				if (pauseflag == 0)
				{
					if (gTimeInWater != 0)
						gTimeInWater--;

					AddWater(id, route.height + WATER_SPLASH_HEIGHT, gTimeInWater == 0);

					car_data[id].st.n.linearVelocity[0] -= car_data[id].st.n.linearVelocity[0] >> 4;
					car_data[id].st.n.linearVelocity[2] -= car_data[id].st.n.linearVelocity[2] >> 4;
				}
			}
			else
			{
				gTimeInWater = TIME_IN_WATER;
				gSinkingTimer = SINKING_TIME;
				PlaceShadowForCar(id);
			}
		}

		ComputeCarLightingLevels(id, carLightingNormals);
		gTempCarUVPtr = gTempPlayerCarUVDump;
	}

	NewCarModel[cosmeticsIndex & 3].vlist = gTempCarVertDump[id];

	MulMatrix0(&inv_camera_matrix, &drawCarMat[id], &workmatrix);

	/* [A] psx-pc: the 3D path: the car's own matrix (the mini cars scale included) */
	car_draw_mat = &drawCarMat[id];

	if (ReplayMode == REPLAY_MODE_GHOST && id == MISSION_CAR_ID && gTrainingDemo == 0)
		transparent = 1;

	if (id != 0 || gTrainingDemo != 1)
	{
		DrawCarObject(&NewCarModel[cosmeticsIndex & 3], &workmatrix, &pos);
		DrawCarWheels(id, &workmatrix, &pos, 0, cosmeticsIndex);
		transparent = 0;
	}

lights:
	FindCarLightFade(id);

	if (id != 0)
	{
		ai = &civilian_ai_data[id - 1];

		if (ai->ctrlState != 1 && (unsigned char)Random(id) == 0)
		{
			if (gLightsOn != 0)
				ai->stateFlags |= STATEFLAGS_LIGHTS_ON;
			else
				ai->stateFlags &= ~STATEFLAGS_LIGHTS_ON;
		}

		if (civilian_ai_data[id - 1].stateFlags & STATEFLAGS_LIGHTS_ON)
			AddNightLights(id);
	}
	else if (gLightsOn != 0)
	{
		AddNightLights(id);
	}

	// mini cars: restore the full size matrix
	if (gCheatFlags.MiniCars != 0)
		SetDrawCarMatrix(id);

	((unsigned char *)&model_draw_flag)[0] = 1;
}

// [0x3B168] [D] [A]
// NOTE: D1 sets the GTE matrix and translation itself and plots with the transparent flag.
// NOTE: [A] psx-pc: the matrix and translation go to the PD projection (PD_SetRotMatrix,
// PD_SetTransVector), not to the step's GTE (ISetRotMatrix); the scratchpad stack (SetSp) is
// not needed.
// NOTE: [A] psx-pc: the 3D path: the transform in use is the float one from the car's own matrix
// and world position (PD_SetObjectRot(car_draw_mat) / PD_SetObjectPos(car_draw_pos), set by
// DrawCar, the only caller), camera x car as matrix / pos are.
void DrawCarObject(CAR_MODEL *car, IMATRIX *matrix, IVECTOR *pos)
{
	PD_SetTransVector(pos->vx, pos->vy, pos->vz);
	PD_SetRotMatrix(matrix);

	/* [A] psx-pc: the 3D path: the same transform in float from the world */
	PD_SetObjectRot(car_draw_mat);
	PD_SetObjectPos(car_draw_pos.vx, car_draw_pos.vy, car_draw_pos.vz);

	plotNewCarModel(car, transparent);
#if 0 // the PSX code
	gte_SetTransVector(pos);
	ISetRotMatrix(matrix);

	if (GameLevel != 3)
		savedSP = SetSp((unsigned int)&scratchpad.raw[CAR_STACK_SCRATCH]);

	plotNewCarModel(car, transparent);

	if (GameLevel != 3)
		SetSp(savedSP);
#endif
}

// [0x3B208] [D] [A]
// NOTE: zclip is unused; cosmeticsIndex selects car_cosmetics. The player's wheels with a lost
// hubcap use the damaged model.
// NOTE: [A] psx-pc: MulMatrix0 is Car_MulMatrix0 and gte_rtv0 Car_RotV0 (the same integer results,
// without loading the step's GTE); the wheel matrix and position go to PD_SetRotMatrix /
// PD_SetTransVector for DrawWheelObject.
// NOTE: [A] psx-pc: the 3D path: the float transform of a wheel is the car's own matrix (the front
// wheels times SteerMatrix) and the wheel's world position, the car's position plus the car matrix
// times the wheel offset (PD_SetObjectRot / PD_SetObjectPos from car_draw_mat / car_draw_pos).
void DrawCarWheels(int id, IMATRIX *matrix, IVECTOR *pos, int zclip, int cosmeticsIndex)
{
	int FW1z, FW2z;
	int BW1z, BW2z;
	int FrontWheelIncrement, BackWheelIncrement;
	int wheelnum;
	SVECTOR *VertPtr;
	CAR_DATA *cp;
	CAR_COSMETICS *carCos;
	MODEL *WheelModelFront;
	MODEL *WheelModelBack;
	MODEL *model;
	IMATRIX FrontMatrix;
	IMATRIX SteerMatrix;
	IVECTOR WheelPos;
	SVECTOR sWheelPos;
	IMATRIX FrontObjMatrix;		/* [A] psx-pc: the 3D path: car x steer */
	SVECTOR wheelOfs;			/* [A] psx-pc: the 3D path: the wheel offset in world axes */

	cp = &car_data[id];

	BackWheelIncrement = FrontWheelIncrement = cp->wheel_speed / 256;

	if (id != 0)
		carCos = &car_cosmetics[cosmeticsIndex];
	else
		carCos = &car_cosmetics[0];

	if (cp->wheelspin != 0)
		BackWheelIncrement = -WHEELSPIN_ROTATION;

	if (cp->wheel[0].locked != 0)
		FrontWheelIncrement = 0;

	if (cp->wheel[3].locked != 0)
		BackWheelIncrement = 0;

	if (pauseflag == 0)
	{
		FrontWheelRotation[id] = (FrontWheelRotation[id] + FrontWheelIncrement) & 0xfff;
		BackWheelRotation[id] = (BackWheelRotation[id] + BackWheelIncrement) & 0xfff;
	}

	if (FrontWheelIncrement + FAST_WHEEL_SPEED < 2U * FAST_WHEEL_SPEED + 1)
		WheelModelFront = gCleanWheelModelPtr;
	else
		WheelModelFront = gFastWheelModelPtr;

	if (BackWheelIncrement + FAST_WHEEL_SPEED < 2U * FAST_WHEEL_SPEED + 1)
		WheelModelBack = gCleanWheelModelPtr;
	else
		WheelModelBack = gFastWheelModelPtr;

	// rotate wheel verts
	FW1z = (RCOS(FrontWheelRotation[id]) * WHEEL_RADIUS) >> 12;
	FW2z = (RSIN(FrontWheelRotation[id]) * WHEEL_RADIUS) >> 12;

	VertPtr = (SVECTOR *)WheelModelFront->vertices;

	VertPtr[8].vy = FW1z;
	VertPtr[15].vy = FW1z;
	VertPtr[8].vz = FW2z;
	VertPtr[15].vz = FW2z;

	VertPtr[9].vy = -FW2z;
	VertPtr[14].vy = -FW2z;
	VertPtr[9].vz = FW1z;
	VertPtr[14].vz = FW1z;

	VertPtr[10].vy = -FW1z;
	VertPtr[13].vy = -FW1z;
	VertPtr[10].vz = -FW2z;
	VertPtr[13].vz = -FW2z;

	VertPtr[11].vy = FW2z;
	VertPtr[12].vy = FW2z;
	VertPtr[11].vz = -FW1z;
	VertPtr[12].vz = -FW1z;

	BW1z = (RCOS(BackWheelRotation[id]) * WHEEL_RADIUS) >> 12;
	BW2z = (RSIN(BackWheelRotation[id]) * WHEEL_RADIUS) >> 12;

	VertPtr = (SVECTOR *)WheelModelBack->vertices;

	VertPtr[8].vy = BW1z;
	VertPtr[15].vy = BW1z;
	VertPtr[8].vz = BW2z;
	VertPtr[15].vz = BW2z;

	VertPtr[9].vy = -BW2z;
	VertPtr[14].vy = -BW2z;
	VertPtr[9].vz = BW1z;
	VertPtr[14].vz = BW1z;

	VertPtr[10].vy = -BW1z;
	VertPtr[13].vy = -BW1z;
	VertPtr[10].vz = -BW2z;
	VertPtr[13].vz = -BW2z;

	VertPtr[11].vy = BW2z;
	VertPtr[12].vy = BW2z;
	VertPtr[11].vz = -BW1z;
	VertPtr[12].vz = -BW1z;

	SteerMatrix.m[0][0] = RCOS(cp->wheel_angle);
	SteerMatrix.m[0][2] = RSIN(cp->wheel_angle);
	SteerMatrix.m[1][1] = ONE;
	SteerMatrix.m[2][1] = 0;
	SteerMatrix.m[1][2] = 0;
	SteerMatrix.m[1][0] = 0;
	SteerMatrix.m[0][1] = 0;
	SteerMatrix.m[2][0] = -SteerMatrix.m[0][2];
	SteerMatrix.m[2][2] = SteerMatrix.m[0][0];

	Car_MulMatrix0(matrix, &SteerMatrix, &FrontMatrix);

	/* [A] psx-pc: the 3D path: the front wheels' own matrix */
	Car_MulMatrix0(car_draw_mat, &SteerMatrix, &FrontObjMatrix);

	wheelnum = 0;

	do {
		if ((wheelnum & 1) != 0)
			model = WheelModelBack;
		else
			model = WheelModelFront;

		VertPtr = (SVECTOR *)model->vertices;

		if (id == 0 && gHubcap.Present[3 - wheelnum] == 0)
			model = gDamWheelModelPtr;

		if ((wheelnum & 2) == 0)
			sWheelPos.vx = WHEEL_TRACK_OFFSET - carCos->wheelDisp[wheelnum].vx;
		else
			sWheelPos.vx = -WHEEL_TRACK_OFFSET - carCos->wheelDisp[wheelnum].vx;

		sWheelPos.vy = -carCos->wheelDisp[wheelnum].vy - ((unsigned char)cp->wheel[wheelnum].susCompression + WHEEL_SUSPENSION);
		sWheelPos.vz = -carCos->wheelDisp[wheelnum].vz;

		/* [A] psx-pc: the 3D path: the wheel offset turned by the car's own matrix */
		Car_RotV0(car_draw_mat, &sWheelPos, &wheelOfs);

		// NOTE: the original stores IR1-IR3 as shorts before adding the position.
		Car_RotV0(matrix, &sWheelPos, &sWheelPos);

		WheelPos.vx = sWheelPos.vx + pos->vx;
		WheelPos.vy = sWheelPos.vy + pos->vy;
		WheelPos.vz = sWheelPos.vz + pos->vz;

		PD_SetTransVector(WheelPos.vx, WheelPos.vy, WheelPos.vz);

		// the back wheels keep the car matrix (gte_SetRotMatrix(matrix) above)
		if ((wheelnum & 1) == 0)
			PD_SetRotMatrix(&FrontMatrix);
		else
			PD_SetRotMatrix(matrix);

		/* [A] psx-pc: the 3D path: the same transform in float from the world */
		PD_SetObjectRot((wheelnum & 1) == 0 ? &FrontObjMatrix : car_draw_mat);
		PD_SetObjectPos(car_draw_pos.vx + wheelOfs.vx, car_draw_pos.vy + wheelOfs.vy, car_draw_pos.vz + wheelOfs.vz);

		DrawWheelObject(model, VertPtr, transparent);

		wheelnum++;
	} while (wheelnum < 4);
#if 0 // the PSX code
	int FW1z, FW2z;
	int BW1z, BW2z;
	int FrontWheelIncrement, BackWheelIncrement;
	int wheelnum;
	SVECTOR *VertPtr;
	CAR_DATA *cp;
	CAR_COSMETICS *carCos;
	MODEL *WheelModelFront;
	MODEL *WheelModelBack;
	MODEL *model;
	IMATRIX FrontMatrix;
	IMATRIX SteerMatrix;
	IVECTOR WheelPos;
	SVECTOR sWheelPos;

	cp = &car_data[id];

	BackWheelIncrement = FrontWheelIncrement = cp->wheel_speed / 256;

	if (id != 0)
		carCos = &car_cosmetics[cosmeticsIndex];
	else
		carCos = &car_cosmetics[0];

	if (cp->wheelspin != 0)
		BackWheelIncrement = -WHEELSPIN_ROTATION;

	if (cp->wheel[0].locked != 0)
		FrontWheelIncrement = 0;

	if (cp->wheel[3].locked != 0)
		BackWheelIncrement = 0;

	if (pauseflag == 0)
	{
		FrontWheelRotation[id] = (FrontWheelRotation[id] + FrontWheelIncrement) & 0xfff;
		BackWheelRotation[id] = (BackWheelRotation[id] + BackWheelIncrement) & 0xfff;
	}

	if (FrontWheelIncrement + FAST_WHEEL_SPEED < 2U * FAST_WHEEL_SPEED + 1)
		WheelModelFront = gCleanWheelModelPtr;
	else
		WheelModelFront = gFastWheelModelPtr;

	if (BackWheelIncrement + FAST_WHEEL_SPEED < 2U * FAST_WHEEL_SPEED + 1)
		WheelModelBack = gCleanWheelModelPtr;
	else
		WheelModelBack = gFastWheelModelPtr;

	// rotate wheel verts
	FW1z = (RCOS(FrontWheelRotation[id]) * WHEEL_RADIUS) >> 12;
	FW2z = (RSIN(FrontWheelRotation[id]) * WHEEL_RADIUS) >> 12;

	VertPtr = (SVECTOR *)WheelModelFront->vertices;

	VertPtr[8].vy = FW1z;
	VertPtr[15].vy = FW1z;
	VertPtr[8].vz = FW2z;
	VertPtr[15].vz = FW2z;

	VertPtr[9].vy = -FW2z;
	VertPtr[14].vy = -FW2z;
	VertPtr[9].vz = FW1z;
	VertPtr[14].vz = FW1z;

	VertPtr[10].vy = -FW1z;
	VertPtr[13].vy = -FW1z;
	VertPtr[10].vz = -FW2z;
	VertPtr[13].vz = -FW2z;

	VertPtr[11].vy = FW2z;
	VertPtr[12].vy = FW2z;
	VertPtr[11].vz = -FW1z;
	VertPtr[12].vz = -FW1z;

	BW1z = (RCOS(BackWheelRotation[id]) * WHEEL_RADIUS) >> 12;
	BW2z = (RSIN(BackWheelRotation[id]) * WHEEL_RADIUS) >> 12;

	VertPtr = (SVECTOR *)WheelModelBack->vertices;

	VertPtr[8].vy = BW1z;
	VertPtr[15].vy = BW1z;
	VertPtr[8].vz = BW2z;
	VertPtr[15].vz = BW2z;

	VertPtr[9].vy = -BW2z;
	VertPtr[14].vy = -BW2z;
	VertPtr[9].vz = BW1z;
	VertPtr[14].vz = BW1z;

	VertPtr[10].vy = -BW1z;
	VertPtr[13].vy = -BW1z;
	VertPtr[10].vz = -BW2z;
	VertPtr[13].vz = -BW2z;

	VertPtr[11].vy = BW2z;
	VertPtr[12].vy = BW2z;
	VertPtr[11].vz = -BW1z;
	VertPtr[12].vz = -BW1z;

	SteerMatrix.m[0][0] = RCOS(cp->wheel_angle);
	SteerMatrix.m[0][2] = RSIN(cp->wheel_angle);
	SteerMatrix.m[1][1] = ONE;
	SteerMatrix.m[2][1] = 0;
	SteerMatrix.m[1][2] = 0;
	SteerMatrix.m[1][0] = 0;
	SteerMatrix.m[0][1] = 0;
	SteerMatrix.m[2][0] = -SteerMatrix.m[0][2];
	SteerMatrix.m[2][2] = SteerMatrix.m[0][0];

	MulMatrix0(matrix, &SteerMatrix, &FrontMatrix);

	wheelnum = 0;

	do {
		if ((wheelnum & 1) != 0)
			model = WheelModelBack;
		else
			model = WheelModelFront;

		VertPtr = (SVECTOR *)model->vertices;

		if (id == 0 && gHubcap.Present[3 - wheelnum] == 0)
			model = gDamWheelModelPtr;

		if ((wheelnum & 2) == 0)
			sWheelPos.vx = WHEEL_TRACK_OFFSET - carCos->wheelDisp[wheelnum].vx;
		else
			sWheelPos.vx = -WHEEL_TRACK_OFFSET - carCos->wheelDisp[wheelnum].vx;

		sWheelPos.vy = -carCos->wheelDisp[wheelnum].vy - ((unsigned char)cp->wheel[wheelnum].susCompression + WHEEL_SUSPENSION);
		sWheelPos.vz = -carCos->wheelDisp[wheelnum].vz;

		gte_SetRotMatrix(matrix);
		gte_ldv0(&sWheelPos);

		gte_rtv0();

		// NOTE: the original stores IR1-IR3 as shorts before adding the position.
		gte_stsv(&sWheelPos);

		WheelPos.vx = sWheelPos.vx + pos->vx;
		WheelPos.vy = sWheelPos.vy + pos->vy;
		WheelPos.vz = sWheelPos.vz + pos->vz;

		gte_SetTransVector(&WheelPos);

		if ((wheelnum & 1) == 0)
			ISetRotMatrix(&FrontMatrix);

		DrawWheelObject(model, VertPtr, transparent);

		wheelnum++;
	} while (wheelnum < 4);
#endif
}

// [0x3B748] [D] [A]
// NOTE: no wheelnum argument as D2: the last two polygons and the back facing ones are black,
// the others use combointensity.
// NOTE: [A] psx-pc: gte_rtpt + gte_rtps are PD_RotTransPersV per vertex (the matrix and
// translation DrawCarWheels sets with PD_SetRotMatrix / PD_SetTransVector), gte_nclip / gte_avsz4
// Car_NClip / Car_OTZ; the POLY_FT4 is a PD_AddPoly at (otZ >> 1) + WHEEL_OT.
// NOTE: [A] psx-pc: the 3D path: the vertices are also kept in view space (PD_RotTransPersV, the
// float transform DrawCarWheels sets) and the quad is a PD_AddPoly3 (PD_SEMITRANS when transparent:
// no depth write); the integer screen points still give the winding and the OT index.
void DrawWheelObject(MODEL *model, SVECTOR *verts, int transparent)
{
	u_int clut;
	u_int tpage;
	u_int rgb;
	int i;
	int Z;
	int otZ;
	POLYFT4 *src;
	DVECTOR sxy[4];
	int sz[4];
	PD_VERT pv[4];
	PD_VIEW view[4];
	PD_VIEW pp[4];

	src = (POLYFT4 *)model->poly_block;

	i = model->num_polys - 1;

	tpage = (texture_pages[src->texture_set] | TPAGE_SEMITRANS_ADD) << 16;
	clut = texture_cluts[src->texture_set][*(u_short *)&src->texture_id] << 16;

	while (i != -1)
	{
		PD_RotTransPersV(&verts[src->v0], &sxy[0], &sz[0], &view[0]);
		PD_RotTransPersV(&verts[src->v1], &sxy[1], &sz[1], &view[1]);
		PD_RotTransPersV(&verts[src->v2], &sxy[2], &sz[2], &view[2]);

		Z = Car_NClip(&sxy[0], &sxy[1], &sxy[2]);

		PD_RotTransPersV(&verts[src->v3], &sxy[3], &sz[3], &view[3]);

		otZ = Car_OTZ(GTE_ZSF4, sz[0] + sz[1] + sz[2] + sz[3]);

		if (otZ > 2)
		{
			if (i < 2 || Z < 0)
				rgb = 0;
			else
				rgb = combointensity & 0xffffff;

			// the screen points: x0 = v0, x1 = v1, x2 = v3, x3 = v2 (gte_stsxy3(x1, x3, x2) after rtps)
			Car_SetVert(&pv[0], &sxy[0], *(u_short *)&src->uv0, rgb);
			Car_SetVert(&pv[1], &sxy[1], *(u_short *)&src->uv1, rgb);
			Car_SetVert(&pv[2], &sxy[3], *(u_short *)&src->uv3, rgb);
			Car_SetVert(&pv[3], &sxy[2], *(u_short *)&src->uv2, rgb);

			pp[0] = view[0];
			pp[1] = view[1];
			pp[2] = view[3];
			pp[3] = view[2];

			PD_AddPoly3((otZ >> 1) + WHEEL_OT, 4, PD_TEXTURED | (transparent ? PD_SEMITRANS : 0), tpage >> 16, clut >> 16, pv, pp);
		}

		i--;
		src++;
	}
#if 0 // the PSX primitives
	u_int clut;
	u_int tpage;
	int i;
	int Z;
	int otZ;
	POLY_FT4 *poly;
	POLYFT4 *src;

	src = (POLYFT4 *)model->poly_block;
	poly = (POLY_FT4 *)current->primptr;

	i = model->num_polys - 1;

	tpage = (texture_pages[src->texture_set] | TPAGE_SEMITRANS_ADD) << 16;
	clut = texture_cluts[src->texture_set][*(u_short *)&src->texture_id] << 16;

	while (i != -1)
	{
		gte_ldv3(&verts[src->v0], &verts[src->v1], &verts[src->v2]);

		gte_rtpt();
		gte_nclip();

		gte_stopz(&Z);
		gte_stsxy0(&poly->x0);

		gte_ldv0(&verts[src->v3]);

		gte_rtps();
		gte_avsz4();

		gte_stotz(&otZ);

		if (otZ > 2)
		{
			if (i < 2 || Z < 0)
				*(u_int *)&poly->r0 = 0x2c000000;
			else
				*(u_int *)&poly->r0 = combointensity & 0xffffff | 0x2c000000;

			setPolyFT4(poly);
			setSemiTrans(poly, transparent);
			addPrim(current->ot + (otZ >> 1) + WHEEL_OT, poly);

			gte_stsxy3(&poly->x1, &poly->x3, &poly->x2);

			*(u_int *)&poly->u0 = *(u_short *)&src->uv0 | clut;
			*(u_int *)&poly->u1 = *(u_short *)&src->uv1 | tpage;
			*(u_int *)&poly->u2 = *(u_short *)&src->uv3;
			*(u_int *)&poly->u3 = *(u_short *)&src->uv2;

			poly++;
		}

		i--;
		src++;
	}

	current->primptr = (char *)poly;
#endif
}

// [0x3B994] [D]
// NOTE: cp gives the wheel state, id the car for the light effects.
void PlayerCarFX(CAR_DATA *cp, int id)
{
	int WheelSpeed;

	WheelSpeed = cp->wheel_speed;

	FindCarLightFade(0);

	if (WheelSpeed > 0 && cp->thrust < 0 ||
		WheelSpeed < 0 && cp->thrust > 0)
	{
		AddBrakeLight(id);
	}

	if (WheelSpeed < 0 && cp->thrust < 0)
		AddReverseLight(id);

	if (WheelSpeed + INDICATOR_SPEED < INDICATOR_SPEED + INDICATOR_SPEED_MAX + 1U)
	{
		if (cp->wheel_angle > INDICATOR_ANGLE)
			AddIndicatorLight(id, 1);
		else if (cp->wheel_angle < -INDICATOR_ANGLE)
			AddIndicatorLight(id, 0);
	}
}

// [0x3BA7C] [D] [A]
// NOTE: D1 does not light the car: it turns the player model's point normals by the inverse car
// matrix into two shine UV bytes each (the environment map position from the car location).
// NOTE: [A] psx-pc: ISetRotMatrix + gte_rtv0 are Car_RotV0 on the light matrix (the same integer
// result, the step's GTE rotation is not loaded).
void ComputeCarLightingLevels(int id, unsigned char *normal_out)
{
	int i;
	int orX, orZ;
	CAR_DATA *cp;
	MODEL *model;
	SVECTOR *norms;
	SVECTOR lightNorm;
	unsigned char *out;

	cp = &car_data[id];

	orX = (cp->location.vx >> 8) & 0x3f;
	orZ = -(cp->location.vz >> 8) & 0x3f;

	model = gCarCleanModelPtr[0];
	norms = (SVECTOR *)model->point_normals;

	IInvertMatrix(&car_data[id].where, &scratchpad.model.light_matrix);

	out = normal_out;

	for (i = 0; i < gCarCleanModelPtr[0]->num_point_normals; i++)
	{
		Car_RotV0(&scratchpad.model.light_matrix, norms, &lightNorm);

		out[0] = (ONE - lightNorm.vx) / 128 + orX;
		out[1] = (ONE - lightNorm.vz) / 128 + orZ;

		out += 2;
		norms++;
	}

	scratchpad.model.lighting = normal_out;
#if 0 // the PSX code
	int i;
	int orX, orZ;
	CAR_DATA *cp;
	MODEL *model;
	SVECTOR *norms;
	SVECTOR lightNorm;
	unsigned char *out;

	cp = &car_data[id];

	orX = (cp->location.vx >> 8) & 0x3f;
	orZ = -(cp->location.vz >> 8) & 0x3f;

	model = gCarCleanModelPtr[0];
	norms = (SVECTOR *)model->point_normals;

	IInvertMatrix(&car_data[id].where, &scratchpad.model.light_matrix);
	ISetRotMatrix(&scratchpad.model.light_matrix);

	out = normal_out;

	for (i = 0; i < gCarCleanModelPtr[0]->num_point_normals; i++)
	{
		gte_ldv0(norms);
		gte_rtv0();
		gte_stsv(&lightNorm);

		out[0] = (ONE - lightNorm.vx) / 128 + orX;
		out[1] = (ONE - lightNorm.vz) / 128 + orZ;

		out += 2;
		norms++;
	}

	scratchpad.model.lighting = normal_out;
#endif
}

// [0x3BBF8] [D]
// NOTE: model 0 (the player) gets the shiny lists, models 2 and 3 are paletted. The F3 polygons
// all take the clut and tpage of the player's first FT3. In Chicago (GameLevel 1) model 1 and
// its damaged model are moved by carDisplayOffset.
void buildNewCars(void)
{
	int i, j;
	u_int clut;
	u_int tpage;
	CAR_POLY *cp;
	SVECTOR *vert;
	SVECTOR *damVert;

	buildNewCarFromModel(&NewCarModel[0], gCarCleanModelPtr[0], 1, 0, 1);
	buildNewCarFromModel(&NewCarModel[1], gCarCleanModelPtr[1], 0, 0, 0);
	buildNewCarFromModel(&NewCarModel[2], gCarCleanModelPtr[2], 0, 1, 0);
	buildNewCarFromModel(&NewCarModel[3], gCarCleanModelPtr[3], 0, 1, 0);

	clut = NewCarModel[0].pFT3->clut_uv0 & 0xffff0000;
	tpage = NewCarModel[0].pFT3->tpage_uv1 & 0xffff0000;

	for (i = 0; i < 4; i++)
	{
		cp = NewCarModel[i].pF3;

		for (j = 0; j < NewCarModel[i].numF3; j++)
		{
			cp->clut_uv0 = clut;
			cp->tpage_uv1 = tpage;
			cp++;
		}
	}

	if (GameLevel == 1)
	{
		vert = NewCarModel[1].vlist;
		damVert = (SVECTOR *)gCarDamModelPtr[1]->vertices;

		for (i = gCarCleanModelPtr[1]->num_vertices; i > 0; i--)
		{
			vert->vx += carDisplayOffset.vx;
			vert->vy += carDisplayOffset.vy;
			vert->vz += carDisplayOffset.vz;

			damVert->vx += carDisplayOffset.vx;
			damVert->vy += carDisplayOffset.vy;
			damVert->vz += carDisplayOffset.vz;

			vert++;
			damVert++;
		}
	}
}

// [0x3BDC8] [D] [A]
// NOTE: seven passes: GT3, GT4, FT3, FT4, F3 (F3 and F4), GT3ref, GT4ref. A paletted model keeps
// its gouraud polygons in the GT lists and records the base clut in civ_clut; otherwise they go
// to the FT lists, or to the ref (shiny) lists for the shiny model. Quads are not split: the
// vertex word is v0 v1 v3 v2, uv3_uv2 is uv2 << 16 | uv3 (prim order of POLY_FT4).
// NOTE: [A] the original also refuses a model pointer outside the 8 MB of PSX RAM
// ((model & 0xfffffff) > 0x800000); only the NULL check is kept on the PC.
void buildNewCarFromModel(CAR_MODEL *car, MODEL *model, int first, int paletted, int shiny)
{
	int i, pass;
	int newNumPolys;
	int palIndex;
	u_char ptype;
	u_char *polyList;
	CAR_POLY *cp;

	if (first != 0)
		whichCP = 0;

#ifdef PSX
	if (model == NULL || ((u_int)model & 0xfffffff) > PSX_RAM_SIZE)
#else
	if (model == NULL)
#endif
	{
		car->numGT3 = 0;
		car->numGT4 = 0;
		car->numFT3 = 0;
		car->numFT4 = 0;
		car->numF3 = 0;
		car->numGT3ref = 0;
		car->numGT4ref = 0;
		return;
	}

	car->vlist = (SVECTOR *)model->vertices;

	for (pass = 0; pass < 7; pass++)
	{
		polyList = (u_char *)model->poly_block;

		switch (pass)
		{
			case 0: car->pGT3 = carPolyBuffer + whichCP; break;
			case 1: car->pGT4 = carPolyBuffer + whichCP; break;
			case 2: car->pFT3 = carPolyBuffer + whichCP; break;
			case 3: car->pFT4 = carPolyBuffer + whichCP; break;
			case 4: car->pF3 = carPolyBuffer + whichCP; break;
			case 5: car->pGT3ref = carPolyBuffer + whichCP; break;
			case 6: car->pGT4ref = carPolyBuffer + whichCP; break;
		}

		newNumPolys = whichCP;

		for (i = 0; newNumPolys < MAX_CAR_POLYS && i < model->num_polys; i++)
		{
			ptype = *polyList;

			cp = carPolyBuffer + newNumPolys;

			switch (ptype & 0x1f)
			{
				case 0:
					if (pass == 4)	// F3
					{
						cp->vindices = polyList[1] | polyList[2] << 8 | polyList[3] << 16;
						cp->nindices = 0;
						cp->clut_uv0 = 0;
						cp->tpage_uv1 = 0;
						cp->uv3_uv2 = 0;
						cp->originalindex = i;

						newNumPolys++;
					}
					break;
				case 1:
					if (pass == 4)	// F4
					{
						cp->vindices = polyList[4] | polyList[5] << 8 | polyList[6] << 16;
						cp->nindices = 0;
						cp->clut_uv0 = 0;
						cp->tpage_uv1 = 0;
						cp->uv3_uv2 = 0;
						cp->originalindex = i;

						cp++;

						cp->vindices = polyList[4] | polyList[6] << 8 | polyList[7] << 16;
						cp->nindices = 0;
						cp->clut_uv0 = 0;
						cp->tpage_uv1 = 0;
						cp->uv3_uv2 = 0;
						cp->originalindex = i;

						newNumPolys += 2;
					}
					break;
				case 20:
					if (pass == 2)	// FT3
					{
						POLYFT3 *pft3 = (POLYFT3 *)polyList;

						cp->nindices = 0;
						cp->vindices = pft3->v0 | pft3->v1 << 8 | pft3->v2 << 16;
						cp->clut_uv0 = texture_cluts[pft3->texture_set][*(u_short *)&pft3->texture_id] << 16 | *(u_short *)&pft3->uv0;
						cp->tpage_uv1 = texture_pages[pft3->texture_set] << 16 | *(u_short *)&pft3->uv1;
						cp->uv3_uv2 = *(u_short *)&pft3->uv2;
						cp->originalindex = i;

						newNumPolys++;
					}
					break;
				case 21:
					if (pass == 3)	// FT4
					{
						POLYFT4 *pft4 = (POLYFT4 *)polyList;

						cp->nindices = 0;
						cp->vindices = pft4->v0 | pft4->v1 << 8 | pft4->v3 << 16 | pft4->v2 << 24;
						cp->clut_uv0 = texture_cluts[pft4->texture_set][*(u_short *)&pft4->texture_id] << 16 | *(u_short *)&pft4->uv0;
						cp->tpage_uv1 = texture_pages[pft4->texture_set] << 16 | *(u_short *)&pft4->uv1;
						cp->uv3_uv2 = *(u_short *)&pft4->uv2 << 16 | *(u_short *)&pft4->uv3;
						cp->originalindex = i;

						newNumPolys++;
					}
					break;
				case 22:
				{
					POLYGT3 *pgt3 = (POLYGT3 *)polyList;

					if (pass == 0 && paletted != 0)	// GT3, paletted
					{
						palIndex = (pgt3->texture_set - first_paletised_page) * 300 + *(u_short *)&pgt3->texture_id * 10;

						civ_clut[palIndex + 8] = texture_cluts[pgt3->texture_set][*(u_short *)&pgt3->texture_id];

						cp->vindices = pgt3->v0 | pgt3->v1 << 8 | pgt3->v2 << 16;
						cp->nindices = pgt3->n0 | pgt3->n1 << 8 | pgt3->n2 << 16;
						cp->clut_uv0 = (palIndex * 2) << 14 | *(u_short *)&pgt3->uv0;
						cp->tpage_uv1 = texture_pages[pgt3->texture_set] << 16 | *(u_short *)&pgt3->uv1;
						cp->uv3_uv2 = *(u_short *)&pgt3->uv2;
						cp->originalindex = i;

						newNumPolys++;
					}
					else if ((shiny != 0 ? pass == 5 : pass == 2) && paletted == 0)	// GT3 as FT3
					{
						cp->vindices = pgt3->v0 | pgt3->v1 << 8 | pgt3->v2 << 16;
						cp->nindices = pgt3->n0 | pgt3->n1 << 8 | pgt3->n2 << 16;
						cp->clut_uv0 = texture_cluts[pgt3->texture_set][*(u_short *)&pgt3->texture_id] << 16 | *(u_short *)&pgt3->uv0;
						cp->tpage_uv1 = texture_pages[pgt3->texture_set] << 16 | *(u_short *)&pgt3->uv1;
						cp->uv3_uv2 = *(u_short *)&pgt3->uv2;
						cp->originalindex = i;

						newNumPolys++;
					}
					break;
				}
				case 23:
				{
					POLYGT4 *pgt4 = (POLYGT4 *)polyList;

					if (pass == 1 && paletted != 0)	// GT4, paletted
					{
						palIndex = (pgt4->texture_set - first_paletised_page) * 300 + *(u_short *)&pgt4->texture_id * 10;

						civ_clut[palIndex + 8] = texture_cluts[pgt4->texture_set][*(u_short *)&pgt4->texture_id];

						cp->vindices = pgt4->v0 | pgt4->v1 << 8 | pgt4->v3 << 16 | pgt4->v2 << 24;
						cp->nindices = pgt4->n0 | pgt4->n1 << 8 | pgt4->n3 << 16 | pgt4->n2 << 24;
						cp->clut_uv0 = (palIndex * 2) << 14 | *(u_short *)&pgt4->uv0;
						cp->tpage_uv1 = texture_pages[pgt4->texture_set] << 16 | *(u_short *)&pgt4->uv1;
						cp->uv3_uv2 = *(u_short *)&pgt4->uv2 << 16 | *(u_short *)&pgt4->uv3;
						cp->originalindex = i;

						newNumPolys++;
					}
					else if ((shiny != 0 ? pass == 6 : pass == 3) && paletted == 0)	// GT4 as FT4
					{
						cp->vindices = pgt4->v0 | pgt4->v1 << 8 | pgt4->v3 << 16 | pgt4->v2 << 24;
						cp->nindices = pgt4->n0 | pgt4->n1 << 8 | pgt4->n3 << 16 | pgt4->n2 << 24;
						cp->clut_uv0 = texture_cluts[pgt4->texture_set][*(u_short *)&pgt4->texture_id] << 16 | *(u_short *)&pgt4->uv0;
						cp->tpage_uv1 = texture_pages[pgt4->texture_set] << 16 | *(u_short *)&pgt4->uv1;
						cp->uv3_uv2 = *(u_short *)&pgt4->uv2 << 16 | *(u_short *)&pgt4->uv3;
						cp->originalindex = i;

						newNumPolys++;
					}
					break;
				}
			}

			polyList += PolySizes[ptype & 0x1f];
		}

		switch (pass)
		{
			case 0: car->numGT3 = newNumPolys - whichCP; break;
			case 1: car->numGT4 = newNumPolys - whichCP; break;
			case 2: car->numFT3 = newNumPolys - whichCP; break;
			case 3: car->numFT4 = newNumPolys - whichCP; break;
			case 4: car->numF3 = newNumPolys - whichCP; break;
			case 5: car->numGT3ref = newNumPolys - whichCP; break;
			case 6: car->numGT4ref = newNumPolys - whichCP; break;
		}

		whichCP = newNumPolys;
	}
}

// [0x3C6CC] [D]
// NOTE: D1 order fast, clean, damaged (D2: clean, fast, damaged); the hub uv is (a >> 1) +
// (b >> 1). In Rio (GameLevel 3) the fast wheel is the clean one. The return value is a
// leftover register (the loop count), nothing reads it.
int MangleWheelModels(void)
{
	u_char tmpUV;
	UV_INFO tmpUV2;
	u_int v0, v1, v2;
	POLYFT4 *src;
	MODEL *m;
	int i, j;

	for (i = 0; i < 3; i++)
	{
		if (i == 1)
			m = gCleanWheelModelPtr;
		else if (i >= 2)
			m = gDamWheelModelPtr;
		else
			m = gFastWheelModelPtr;

		// do some fuckery swaps
		src = (POLYFT4 *)m->poly_block;

		v0 = *(u_int *)&src[2].v0;
		v1 = *(u_int *)&src[2].uv0;
		v2 = *(u_int *)&src[2].uv2;
		*(u_int *)src = *(u_int *)(src + 2);
		*(u_int *)&src->v0 = v0;
		*(u_int *)&src->uv0 = v1;
		*(u_int *)&src->uv2 = v2;
		src->color = src[2].color;

		v0 = *(u_int *)&src[3].v0;
		v1 = *(u_int *)&src[3].uv0;
		v2 = *(u_int *)&src[3].uv2;
		*(u_int *)(src + 1) = *(u_int *)(src + 3);
		*(u_int *)&src[1].v0 = v0;
		*(u_int *)&src[1].uv0 = v1;
		*(u_int *)&src[1].uv2 = v2;
		src[1].color = src[3].color;

		v0 = *(u_int *)&src[4].v0;
		v1 = *(u_int *)&src[4].uv0;
		v2 = *(u_int *)&src[4].uv2;
		*(u_int *)(src + 2) = *(u_int *)(src + 4);
		*(u_int *)&src[2].v0 = v0;
		*(u_int *)&src[2].uv0 = v1;
		*(u_int *)&src[2].uv2 = v2;
		src[2].color = src[4].color;

		v0 = *(u_int *)&src[6].v0;
		v1 = *(u_int *)&src[6].uv0;
		v2 = *(u_int *)&src[6].uv2;
		*(u_int *)(src + 3) = *(u_int *)(src + 6);
		*(u_int *)&src[3].v0 = v0;
		*(u_int *)&src[3].uv0 = v1;
		*(u_int *)&src[3].uv2 = v2;
		src[3].color = src[6].color;

		src[2].v0 = 16;
		src[2].v1 = 17;
		src[2].v2 = 23;
		src[2].v3 = 22;
		src[3].v0 = 21;
		src[3].v1 = 20;
		src[3].v2 = 19;
		src[3].v3 = 18;

		tmpUV = (src->uv0.u >> 1) + (src->uv2.u >> 1);
		src[3].uv3.u = tmpUV;
		src[3].uv2.u = tmpUV;
		src[3].uv1.u = tmpUV;
		src[3].uv0.u = tmpUV;
		src[2].uv3.u = tmpUV;
		src[2].uv2.u = tmpUV;
		src[2].uv1.u = tmpUV;
		src[2].uv0.u = tmpUV;

		tmpUV = (src->uv0.v >> 1) + (src->uv2.v >> 1);
		src[3].uv3.v = tmpUV;
		src[3].uv2.v = tmpUV;
		src[3].uv1.v = tmpUV;
		src[3].uv0.v = tmpUV;
		src[2].uv3.v = tmpUV;
		src[2].uv2.v = tmpUV;
		src[2].uv1.v = tmpUV;
		src[2].uv0.v = tmpUV;

		m->num_polys = 4;

		for (j = 0; j < 2; j++)
		{
			tmpUV2 = src->uv0;

			src->uv0 = src->uv1;
			src->uv1 = src->uv2;
			src->uv2 = src->uv3;
			src->uv3 = tmpUV2;

			src++;
		}
	}

	if (GameLevel == 3)
		gFastWheelModelPtr = gCleanWheelModelPtr;

	return i;
}

// [0x3DF94] [D] [A]
// NOTE: D1 textured triangle plotter for all the triangle lists. palette != 0 takes the clut from
// the civilian palette bank; shiny adds a semi-transparent shine triangle (UVs from the
// ComputeCarLightingLevels bytes) linked before the polygon.
// NOTE: [A] psx-pc: gte_rtpt is PD_RotTransPersV per vertex, gte_nclip / gte_avsz3 Car_NClip / Car_OTZ; the
// POLY_FT3s are PD_AddPoly at the OT index pg->ot + otz / 2 (the shine one added first, as
// addPrim linked it first).
// NOTE: [A] psx-pc: the 3D path: the vertices are also kept in view space (PD_RotTransPersV, the
// float car transform of DrawCarObject) and the triangles are PD_AddPoly3; the shine one is
// PD_SEMITRANS (no depth write) on the same vertices, drawn after the body as before. The integer
// screen points still give the back-face test and the OT index.
void plotCarPolyFT3(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny)
{
	int Z;
	int otz;
	int indices;
	int ofse;
	u_int FT3rgb;
	u_int clut_uv0, tpage_uv1, uv3_uv2;
	u_int shine;
	u_short *palClut;
	u_char *normalUVs;
	SVECTOR *v2;
	SVECTOR *v1;
	SVECTOR *v0;
	int ot;
	int otEntry;
	DVECTOR sxy[3];
	int sz[3];
	PD_VERT pv[3];
	PD_VIEW view[3];

	ot = (int)(intptr_t)pg->ot;
	FT3rgb = pg->intensity;

	if (palette == 1)
		palClut = pg->pciv_clut + 8;
	else
		palClut = pg->pciv_clut + (palette - 2) * 2;

	normalUVs = scratchpad.model.lighting;

	while (numTris > 0)
	{
		indices = src->vindices;
		v0 = vlist + (indices & 0xff);
		v1 = vlist + (indices >> 8 & 0xff);
		v2 = vlist + (indices >> 16 & 0xff);

		PD_RotTransPersV(v0, &sxy[0], &sz[0], &view[0]);
		PD_RotTransPersV(v1, &sxy[1], &sz[1], &view[1]);
		PD_RotTransPersV(v2, &sxy[2], &sz[2], &view[2]);

		clut_uv0 = src->clut_uv0;
		tpage_uv1 = src->tpage_uv1;
		uv3_uv2 = src->uv3_uv2;

		if (palette != 0)
			clut_uv0 = palClut[(clut_uv0 >> 16) * 2] << 16 | (clut_uv0 & 0xffff);

		Z = Car_NClip(&sxy[0], &sxy[1], &sxy[2]);

		ofse = pg->damageLevel[src->originalindex];
		clut_uv0 += ofse;
		tpage_uv1 += ofse;
		uv3_uv2 += ofse;

		if (Z > -1)
		{
			otz = Car_OTZ(GTE_ZSF3, sz[0] + sz[1] + sz[2]);
			otEntry = ot + (otz >> 1);

			if (shiny != 0)
			{
				shine = pg->shineyTable[src->originalindex];
				indices = src->nindices;

				shine = shine << 16 | shine << 8 | shine;
				Car_SetVert(&pv[0], &sxy[0], *(u_short *)&normalUVs[(indices & 0xff) * 2], shine);
				Car_SetVert(&pv[1], &sxy[1], *(u_short *)&normalUVs[(indices >> 8 & 0xff) * 2], shine);
				Car_SetVert(&pv[2], &sxy[2], *(u_short *)&normalUVs[(indices >> 16 & 0xff) * 2], shine);

				PD_AddPoly3(otEntry, 3, PD_TEXTURED | PD_SEMITRANS, pg->ShineyTPageASL16 >> 16, pg->ShineyClutASL16 >> 16, pv, view);
			}

			if (pg->ghost == 0)
			{
				Car_SetVert(&pv[0], &sxy[0], clut_uv0, FT3rgb);
				Car_SetVert(&pv[1], &sxy[1], tpage_uv1, FT3rgb);
				Car_SetVert(&pv[2], &sxy[2], uv3_uv2, FT3rgb);

				PD_AddPoly3(otEntry, 3, PD_TEXTURED, tpage_uv1 >> 16, clut_uv0 >> 16, pv, view);
			}
		}

		numTris--;
		src++;
	}
#if 0 // the PSX primitives
	int Z;
	int otz;
	int indices;
	int ofse;
	u_int FT3rgb;
	u_int clut_uv0, tpage_uv1, uv3_uv2;
	u_int shine;
	u_short *palClut;
	u_char *normalUVs;
	SVECTOR *v2;
	SVECTOR *v1;
	SVECTOR *v0;
	POLY_FT3 *prim;
	OTTYPE *ot;
	OTTYPE *otEntry;

	prim = (POLY_FT3 *)pg->primptr;
	ot = (OTTYPE *)pg->ot;
	FT3rgb = pg->intensity | 0x24000000;

	if (palette == 1)
		palClut = pg->pciv_clut + 8;
	else
		palClut = pg->pciv_clut + (palette - 2) * 2;

	normalUVs = scratchpad.model.lighting;

	while (numTris > 0)
	{
		indices = src->vindices;
		v0 = vlist + (indices & 0xff);
		v1 = vlist + (indices >> 8 & 0xff);
		v2 = vlist + (indices >> 16 & 0xff);

		gte_ldv3(v0, v1, v2);

		gte_rtpt();

		clut_uv0 = src->clut_uv0;
		tpage_uv1 = src->tpage_uv1;
		uv3_uv2 = src->uv3_uv2;

		if (palette != 0)
			clut_uv0 = palClut[(clut_uv0 >> 16) * 2] << 16 | (clut_uv0 & 0xffff);

		gte_nclip();

		ofse = pg->damageLevel[src->originalindex];
		clut_uv0 += ofse;
		tpage_uv1 += ofse;
		uv3_uv2 += ofse;

		gte_stopz(&Z);
		gte_avsz3();

		if (Z > -1)
		{
			gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);

			gte_stotz(&otz);
			otEntry = ot + (otz >> 1);

			if (shiny != 0)
			{
				gte_stsxy3(&prim[1].x0, &prim[1].x1, &prim[1].x2);

				shine = pg->shineyTable[src->originalindex];
				indices = src->nindices;

				*(u_int *)&prim->r0 = shine << 16 | shine << 8 | shine;
				*(u_int *)&prim->u0 = *(u_short *)&normalUVs[(indices & 0xff) * 2] | pg->ShineyClutASL16;
				*(u_int *)&prim->u1 = *(u_short *)&normalUVs[(indices >> 8 & 0xff) * 2] | pg->ShineyTPageASL16;
				*(u_int *)&prim->u2 = *(u_short *)&normalUVs[(indices >> 16 & 0xff) * 2];

				setPolyFT3(prim);
				setSemiTrans(prim, 1);
				addPrim(otEntry, prim);

				prim++;
			}

			*(u_int *)&prim->r0 = FT3rgb;
			*(u_int *)&prim->u0 = clut_uv0;
			*(u_int *)&prim->u1 = tpage_uv1;
			*(u_int *)&prim->u2 = uv3_uv2;

			setPolyFT3(prim);

			if (pg->ghost == 0)
				addPrim(otEntry, prim);

			prim++;
		}

		numTris--;
		src++;
	}

	pg->primptr = (unsigned char *)prim;
#endif
}

// [0x3E244] [D] [A]
// NOTE: D1 textured quad plotter, as plotCarPolyFT3. The vertex word is v0 v1 v3 v2 in prim order;
// the shine quad takes the fourth UV byte pair from the top byte of nindices.
// NOTE: [A] psx-pc: gte_rtpt + gte_rtps are PD_RotTransPersV per vertex, gte_nclip /
// gte_avsz4 Car_NClip / Car_OTZ; the POLY_FT4s are PD_AddPoly as in plotCarPolyFT3.
// NOTE: [A] psx-pc: the 3D path as plotCarPolyFT3: view space vertices (PD_RotTransPersV),
// PD_AddPoly3, the shine quad PD_SEMITRANS.
void plotCarPolyFT4(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny)
{
	PD_VIEW view[4];
	int Z;
	int otz;
	int indices;
	int ofse;
	u_int FT4rgb;
	u_int clut_uv0, tpage_uv1, uv3_uv2;
	u_int shine;
	u_short *palClut;
	u_char *normalUVs;
	SVECTOR *v3;
	SVECTOR *v2;
	SVECTOR *v1;
	SVECTOR *v0;
	int ot;
	int otEntry;
	DVECTOR sxy[4];
	int sz[4];
	PD_VERT pv[4];

	ot = (int)(intptr_t)pg->ot;
	FT4rgb = pg->intensity;

	if (palette == 1)
		palClut = pg->pciv_clut + 8;
	else
		palClut = pg->pciv_clut + (palette - 2) * 2;

	if (palette == 0)
		palClut = NULL;

	normalUVs = scratchpad.model.lighting;

	while (numTris > 0)
	{
		indices = src->vindices;
		v0 = vlist + (indices & 0xff);
		v1 = vlist + (indices >> 8 & 0xff);
		v2 = vlist + (indices >> 16 & 0xff);
		v3 = vlist + (indices >> 24 & 0xff);

		PD_RotTransPersV(v0, &sxy[0], &sz[0], &view[0]);
		PD_RotTransPersV(v1, &sxy[1], &sz[1], &view[1]);
		PD_RotTransPersV(v2, &sxy[2], &sz[2], &view[2]);

		clut_uv0 = src->clut_uv0;
		tpage_uv1 = src->tpage_uv1;
		uv3_uv2 = src->uv3_uv2;

		Z = Car_NClip(&sxy[0], &sxy[1], &sxy[2]);

		if (Z > -1)
		{
			PD_RotTransPersV(v3, &sxy[3], &sz[3], &view[3]);

			if (palClut != NULL)
				clut_uv0 = palClut[(clut_uv0 >> 16) * 2] << 16 | (clut_uv0 & 0xffff);

			ofse = pg->damageLevel[src->originalindex];
			clut_uv0 += ofse;
			tpage_uv1 += ofse;
			uv3_uv2 += ofse | ofse << 16;

			otz = Car_OTZ(GTE_ZSF4, sz[0] + sz[1] + sz[2] + sz[3]);
			otEntry = ot + (otz >> 1);

			if (shiny != 0)
			{
				shine = pg->shineyTable[src->originalindex];
				indices = src->nindices;

				shine = shine << 16 | shine << 8 | shine;
				Car_SetVert(&pv[0], &sxy[0], *(u_short *)&normalUVs[(indices & 0xff) * 2], shine);
				Car_SetVert(&pv[1], &sxy[1], *(u_short *)&normalUVs[(indices >> 8 & 0xff) * 2], shine);
				Car_SetVert(&pv[2], &sxy[2], *(u_short *)&normalUVs[(indices >> 16 & 0xff) * 2], shine);
				Car_SetVert(&pv[3], &sxy[3], *(u_short *)&normalUVs[((u_int)indices >> 24) * 2], shine);

				PD_AddPoly3(otEntry, 4, PD_TEXTURED | PD_SEMITRANS, pg->ShineyTPageASL16 >> 16, pg->ShineyClutASL16 >> 16, pv, view);
			}

			if (pg->ghost == 0)
			{
				Car_SetVert(&pv[0], &sxy[0], clut_uv0, FT4rgb);
				Car_SetVert(&pv[1], &sxy[1], tpage_uv1, FT4rgb);
				Car_SetVert(&pv[2], &sxy[2], uv3_uv2, FT4rgb);
				Car_SetVert(&pv[3], &sxy[3], uv3_uv2 >> 16, FT4rgb);

				PD_AddPoly3(otEntry, 4, PD_TEXTURED, tpage_uv1 >> 16, clut_uv0 >> 16, pv, view);
			}
		}

		numTris--;
		src++;
	}
#if 0 // the PSX primitives
	int Z;
	int otz;
	int indices;
	int ofse;
	u_int FT4rgb;
	u_int clut_uv0, tpage_uv1, uv3_uv2;
	u_int shine;
	u_short *palClut;
	u_char *normalUVs;
	SVECTOR *v3;
	SVECTOR *v2;
	SVECTOR *v1;
	SVECTOR *v0;
	POLY_FT4 *prim;
	OTTYPE *ot;
	OTTYPE *otEntry;

	prim = (POLY_FT4 *)pg->primptr;
	ot = (OTTYPE *)pg->ot;
	FT4rgb = pg->intensity | 0x2c000000;

	if (palette == 1)
		palClut = pg->pciv_clut + 8;
	else
		palClut = pg->pciv_clut + (palette - 2) * 2;

	if (palette == 0)
		palClut = NULL;

	normalUVs = scratchpad.model.lighting;

	while (numTris > 0)
	{
		indices = src->vindices;
		v0 = vlist + (indices & 0xff);
		v1 = vlist + (indices >> 8 & 0xff);
		v2 = vlist + (indices >> 16 & 0xff);
		v3 = vlist + (indices >> 24 & 0xff);

		gte_ldv3(v0, v1, v2);

		gte_rtpt();

		clut_uv0 = src->clut_uv0;
		tpage_uv1 = src->tpage_uv1;
		uv3_uv2 = src->uv3_uv2;

		gte_nclip();

		gte_stsxy3(&prim->x0, &prim->x1, &prim->x2);
		gte_stopz(&Z);

		if (shiny != 0)
			gte_stsxy3(&prim[1].x0, &prim[1].x1, &prim[1].x2);

		if (Z > -1)
		{
			gte_ldv0(v3);

			gte_rtps();

			if (palClut != NULL)
				clut_uv0 = palClut[(clut_uv0 >> 16) * 2] << 16 | (clut_uv0 & 0xffff);

			ofse = pg->damageLevel[src->originalindex];
			clut_uv0 += ofse;
			tpage_uv1 += ofse;
			uv3_uv2 += ofse | ofse << 16;

			gte_avsz4();

			gte_stsxy2(&prim->x3);
			gte_stotz(&otz);
			otEntry = ot + (otz >> 1);

			if (shiny != 0)
			{
				gte_stsxy2(&prim[1].x3);

				shine = pg->shineyTable[src->originalindex];
				indices = src->nindices;

				*(u_int *)&prim->r0 = shine << 16 | shine << 8 | shine;
				*(u_int *)&prim->u0 = *(u_short *)&normalUVs[(indices & 0xff) * 2] | pg->ShineyClutASL16;
				*(u_int *)&prim->u1 = *(u_short *)&normalUVs[(indices >> 8 & 0xff) * 2] | pg->ShineyTPageASL16;
				*(u_int *)&prim->u2 = *(u_short *)&normalUVs[(indices >> 16 & 0xff) * 2];
				*(u_int *)&prim->u3 = *(u_short *)&normalUVs[((u_int)indices >> 24) * 2];

				setPolyFT4(prim);
				setSemiTrans(prim, 1);
				addPrim(otEntry, prim);

				prim++;
			}

			*(u_int *)&prim->r0 = FT4rgb;
			*(u_int *)&prim->u0 = clut_uv0;
			*(u_int *)&prim->u1 = tpage_uv1;
			*(u_int *)&prim->u2 = uv3_uv2;
			*(u_int *)&prim->u3 = uv3_uv2 >> 16;

			setPolyFT4(prim);

			if (pg->ghost == 0)
				addPrim(otEntry, prim);

			prim++;
		}

		numTris--;
		src++;
	}

	pg->primptr = (unsigned char *)prim;
#endif
}

// [0x52620] [D]
// NOTE: car_cosmetics[0] is the player's car (gPlayerCarModelType), 1-3 the level's other models
// (entries 5-7 of the level's block of 8).
void InitCarCosmetics(void)
{
	int base;

	switch (GameLevel)
	{
	case 1: base = 8; break;
	case 2: base = 16; break;
	case 3: base = 24; break;
	case 5: base = 32; break;
	case 7: base = 40; break;
	default: base = 0; break;
	}

	car_cosmetics[0] = player_car_cosmetics[gPlayerCarModelType + base];
	car_cosmetics[1] = player_car_cosmetics[base + 5];
	car_cosmetics[2] = player_car_cosmetics[base + 6];
	car_cosmetics[3] = player_car_cosmetics[base + 7];
	UpdateWheelPoints();
}
