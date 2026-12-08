#include "pc_types.h"		// [A] psx-pc: before driver.h, so asmmath.h declares the PC float math
#include "driver.h"
/* Driver 1 PSX - car model construction, drawing, wheels, lighting and cosmetics.
   IDA folder: GAME\CARS.C (0x3A45C-0x3E540, InitCarCosmetics at 0x52620).
   Written close to REDRIVER2 cars.c. */

#include <string.h>
#include <stdint.h>

#include "../dr_types.h"

// [A] psx-pc: the PC drawing of the cars (docs/psx_pc_render.md, wave 2 package A)
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/polydraw.h"
#include "game/testmath.h"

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
   The PSX car drawing loads its matrices into the GTE. Here the cars are drawn by the PC code
   (Engine/3dfx/object.c DrawCarModel / DrawWheelModel / DrawCarLowModel, polydraw.c) in float, and
   the integer steps below work on an explicit matrix, so the step's GTE state (asmmath.c gteRot /
   gteTrans) is not touched by the drawing. */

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

/* [A] psx-pc: the PC drawing (docs/psx_pc_render.md). The PSX draws a car with the matrix camera x
   car and the translation camera x (pos - camera) that DrawCar passes on; the PC drawing takes the
   car's own matrix (drawCarMat[id], the mini cars scale included) as a float rotation into the world
   and its position relative to the camera in view space (inv_camera_matrix_f), as the PC DrawCar
   does. DrawCar keeps them here for DrawCarObject and DrawCarWheels; only the drawing reads them. */
static IMATRIX *car_draw_mat;		/* [A] drawCarMat[id] of the car being drawn */
static IVECTOR car_draw_pos;		/* [A] its world position (y up negated, the cheat lifts included) */
static char car_draw_clip = -1;		/* [A] its clip mode (Car_ClipMode), -1 not drawn */
static MATRIX wheel_draw_mat;		/* [A] the wheel DrawCarWheels passes to DrawWheelObject */
static VECTOR4 wheel_draw_pos;

// [A]
// NOTE: [A] psx-pc: a world position relative to the camera in the view space of the PC drawing
// (as draw.c MapViewPos: MatrixRotate with inv_camera_matrix_f)
static void Car_ViewPos(int wx, int wy, int wz, VECTOR4 *out)
{
	out->vx = (float)(wx - camera_position.vx);
	out->vy = (float)(wy - camera_position.vy);
	out->vz = (float)(wz - camera_position.vz);
	out->vw = 0.0f;

	CurrentRotationMatrix = &inv_camera_matrix_f;
	MatrixRotate(out);
}

// [A]
// NOTE: [A] psx-pc: the clip mode of the PC drawing for a sphere at a world position: the PC
// FrustrumCheckFar (1 inside, 2 across the near plane, 3 across the far one) as draw.c MapClipMode
// (0 none, 1 near clip, 2 far clip); -1 outside. Whether the PSX draws the car stays the PSX
// FrustrumCheck's (DrawCar); this only leaves out what the PC frustum does not see.
static char Car_ClipMode(int wx, int wy, int wz, int radius)
{
	VECTOR4 w;

	w.vx = (float)wx;
	w.vy = (float)wy;
	w.vz = (float)wz;
	w.vw = 0.0f;

	switch (FrustrumCheckFar(&w, (float)radius))
	{
		case 0:
			return -1;
		case 2:
			return 1;
		case 3:
			return 2;
	}

	return 0;
}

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
// (cast to the int * of the IDB type), not a pointer into current->ot; the PC drawing has no OT
// and does not read it. Called by object.c DrawCarModel (the PC car drawing), which sets up the
// car's transform; the plotters draw through polydraw.c DrawCarPolys.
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

// [A]
// NOTE: [A] psx-pc: the view depth from which a car is drawn with its low detail model: the PC's
// (DETAIL_DISTANCE), where the PSX one is not farther (GameLevel 2).
static int Car_DetailDistance(void)
{
	if (GameLevel == 2)
		return switch_detail_distance * LOD_LEVEL2_SCALE;

	return DETAIL_DISTANCE;
}

// [0x3A698] [D] [A]
// NOTE: D1 takes the car id and the model slot (civilian_ai_data model; 0 for the player).
// slot != 0 uses the HD damage dump and no lighting, slot 0 (the player model) places the
// water/shadow and computes the shine UVs.
// NOTE: [A] psx-pc: the PC drawing: also keeps the car's world position and drawCarMat[id] (after
// the mini cars scale) in car_draw_pos / car_draw_mat for the float transform of DrawCarObject and
// DrawCarWheels. The low detail car is drawn by the PC code (object.c DrawCarLowModel, as the PC
// DrawCar draws it with DrawCarModel) in place of RenderModel; the writes RenderModel does to the
// game globals are kept (gTempCarUVPtr steps once per polygon, transparent = 0). The game-state
// writes (drawCarMat, the water, the lights) and MulMatrix0 are unchanged.
// NOTE: [A] psx-pc: the low detail car from the PC distance (Car_DetailDistance). Between the PSX
// distance and it the car is only drawn: the smoke, the fire (rand) and the water are the game's
// and stay within the PSX distance.
void DrawCar(int id, int slot)
{
	int modelSlot;
	int cosmeticsIndex;
	int visibility;
	int WheelSpeed;
	int detailDistance;
	int drawOnly;			/* [A] psx-pc: past the PSX detail distance */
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

	drawOnly = 0;

	if (id == 0)
	{
		PlayerCarFX(car_data, 0);
	}
	else if (id != MISSION_CAR_ID)
	{
		// LOD switching
		detailDistance = GameLevel == 2 ? switch_detail_distance * LOD_LEVEL2_SCALE : switch_detail_distance;

		drawOnly = pos.vz > detailDistance;

		if (pos.vz > Car_DetailDistance() || gForceLowDetailCars != 0)
		{
			lowModel = gCarLowModelPtr[cosmeticsIndex];
			gTempCarUVPtr = gTempLDCarUVDump[cosmeticsIndex];

			if (lowModel != NULL)
			{
				/* [A] psx-pc: the PC drawing in place of RenderModel(lowModel, &drawCarMat[id], &pos, 0) */
				MATRIX lowMat;
				VECTOR4 lowPos;
				char lowClip;

				lowClip = Car_ClipMode(car_draw_pos.vx, car_draw_pos.vy, car_draw_pos.vz, lowModel->bounding_sphere);

				if (lowClip >= 0)
				{
					PsxToFloatMatrix(&drawCarMat[id], &lowMat);
					Car_ViewPos(car_draw_pos.vx, car_draw_pos.vy, car_draw_pos.vz, &lowPos);
					DrawCarLowModel(lowModel, &lowMat, &lowPos, lowClip, gCarPalette);
				}
				else
				{
					gTempCarUVPtr += lowModel->num_polys;	/* RenderModel's step per polygon */
				}

				transparent = 0;	/* RenderModel's */
			}

			goto lights;
		}
	}

	if (drawOnly)
		goto model;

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

model:
	if (modelSlot != 0)
	{
		// NOTE: the HD dump has rows for the civilian cars 1-24 only.
		gTempCarUVPtr = gTempHDCarUVDump[id - 1];
		PlaceShadowForCar(id);
	}
	else
	{
		if (drawOnly)
		{
			PlaceShadowForCar(id);
		}
		else if (ROADS_GetRouteData(cp->location.vx, cp->location.vz, &route))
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
// NOTE: [A] psx-pc: the PC drawing: the car is drawn by object.c DrawCarModel (the PC car drawing,
// which runs plotNewCarModel with the car's transform set up) with the float rotation of the car's
// own matrix (car_draw_mat) and its position relative to the camera in view space (car_draw_pos),
// set by DrawCar, the only caller (camera x car as matrix / pos are); the clip mode from the PC
// frustum (Car_ClipMode, radius CAR_FRUSTUM_RADIUS), kept in car_draw_clip for the wheels. Nothing
// goes to the step's GTE (ISetRotMatrix); the scratchpad stack (SetSp) is not needed.
void DrawCarObject(CAR_MODEL *car, IMATRIX *matrix, IVECTOR *pos)
{
	MATRIX carMat;
	VECTOR4 carPos;

	car_draw_clip = Car_ClipMode(car_draw_pos.vx, car_draw_pos.vy, car_draw_pos.vz, CAR_FRUSTUM_RADIUS);

	if (car_draw_clip < 0)
		return;

	PsxToFloatMatrix(car_draw_mat, &carMat);
	Car_ViewPos(car_draw_pos.vx, car_draw_pos.vy, car_draw_pos.vz, &carPos);

	DrawCarModel(car, &carMat, &carPos, car_draw_clip, transparent);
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

// [A]
// NOTE: [A] psx-pc: the part of DrawCarWheels after the wheel rotation step: the spun rims of the
// wheel models (from FrontWheelRotation / BackWheelRotation), the four wheels drawn. Also used by
// the rear view mirror (DrawMirrorCar), which does not step the rotation.
static void Car_DrawWheels(int id, CAR_DATA *cp, CAR_COSMETICS *carCos, int FrontWheelIncrement, int BackWheelIncrement)
{
	int FW1z, FW2z;
	int BW1z, BW2z;
	int wheelnum;
	SVECTOR *VertPtr;
	MODEL *WheelModelFront;
	MODEL *WheelModelBack;
	MODEL *model;
	IMATRIX SteerMatrix;
	SVECTOR sWheelPos;
	IMATRIX FrontObjMatrix;		/* [A] psx-pc: the PC drawing: car x steer */
	SVECTOR wheelOfs;			/* [A] psx-pc: the PC drawing: the wheel offset in world axes */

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

	/* [A] psx-pc: the PC drawing: the front wheels' own matrix (the PSX: camera x car x steer) */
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

		/* [A] psx-pc: the PC drawing: the wheel offset turned by the car's own matrix (the PSX:
		   by camera x car, stored as shorts before the position is added) */
		Car_RotV0(car_draw_mat, &sWheelPos, &wheelOfs);

		/* [A] psx-pc: the back wheels keep the car matrix, the front ones are steered */
		PsxToFloatMatrix((wheelnum & 1) == 0 ? &FrontObjMatrix : car_draw_mat, &wheel_draw_mat);
		Car_ViewPos(car_draw_pos.vx + wheelOfs.vx, car_draw_pos.vy + wheelOfs.vy, car_draw_pos.vz + wheelOfs.vz, &wheel_draw_pos);

		DrawWheelObject(model, VertPtr, transparent);

		wheelnum++;
	} while (wheelnum < 4);
}

// [0x3B208] [D] [A]
// NOTE: zclip is unused; cosmeticsIndex selects car_cosmetics. The player's wheels with a lost
// hubcap use the damaged model.
// NOTE: [A] psx-pc: the PC drawing (as the PC DrawCarWheels draws each wheel with DrawObject): the
// transform of a wheel is the car's own matrix (car_draw_mat; the front wheels times SteerMatrix,
// Car_MulMatrix0) as a float rotation and the wheel's position, the car's world position plus the
// car matrix times the wheel offset (Car_RotV0), relative to the camera in view space; they go to
// DrawWheelObject in wheel_draw_mat / wheel_draw_pos (its PSX arguments kept). The integer wheel
// matrix and translation of the PSX (camera x car, MulMatrix0 / gte_rtv0 of matrix and pos) were
// only for the GTE projection and are not made. The game-state writes (FrontWheelRotation,
// BackWheelRotation, the spun rim vertices of the wheel models) are unchanged. The part after the
// rotation step is Car_DrawWheels (also drawn by the rear view mirror).
void DrawCarWheels(int id, IMATRIX *matrix, IVECTOR *pos, int zclip, int cosmeticsIndex)
{
	int FrontWheelIncrement, BackWheelIncrement;
	CAR_DATA *cp;
	CAR_COSMETICS *carCos;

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

	Car_DrawWheels(id, cp, carCos, FrontWheelIncrement, BackWheelIncrement);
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
// NOTE: [A] psx-pc: the PC drawing: the wheel is drawn by object.c DrawWheelModel (as the PC
// DrawCarWheels draws a wheel with DrawObject) with the transform DrawCarWheels left in
// wheel_draw_mat / wheel_draw_pos and the car's clip mode (car_draw_clip; not drawn when the car
// is not); the polygons as the PSX colours them (polydraw.c DrawWheelPolys: the gte_avsz4 depth
// test, black hubs and back faces, ABR 1 when transparent). verts are the spun rim the PSX passes.
void DrawWheelObject(MODEL *model, SVECTOR *verts, int transparent)
{
	if (car_draw_clip < 0)
		return;

	DrawWheelModel(model, verts, &wheel_draw_mat, &wheel_draw_pos, car_draw_clip, transparent);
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
// NOTE: [A] the car models of the training level (Dirt Track) have polygons without a texture
// (texture_set 255): the original writes their clut far behind civ_clut, into the level memory.
// On the PC that write crashes, so it is skipped and the polygon gets civ_clut entry 0.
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

#ifndef PSX
						if (pgt3->texture_set >= MAX_TPAGES)
							palIndex = 0;
						else
#endif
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

#ifndef PSX
						if (pgt4->texture_set >= MAX_TPAGES)
							palIndex = 0;
						else
#endif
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
// NOTE: [A] psx-pc: the PC drawing: the triangles are drawn by polydraw.c DrawCarPolys (the PC car
// body draw functions on these words: the vertices through the car transform object.c
// DrawCarModel set up, the PSX back-face test, palette, damage uvs, colour and shine as here; the
// shine queued for DrawCarShine, drawn after the body as the OT order drew it). No OT index.
void plotCarPolyFT3(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny)
{
	DrawCarPolys(numTris, src, vlist, pg, palette, shiny, 0);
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
// NOTE: [A] psx-pc: the PC drawing as plotCarPolyFT3 (polydraw.c DrawCarPolys, the quads: the
// palette only when palette != 0, the damage offset on both uvs of uv3_uv2).
void plotCarPolyFT4(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny)
{
	DrawCarPolys(numTris, src, vlist, pg, palette, shiny, 1);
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

// [A]
// NOTE: [A] psx-pc: a car in the rear view mirror (game/mirror.c), drawn as DrawCar draws it but
// without the game: no drawCarMat / car_draw_* left behind, no smoke, water, shadow, lights,
// lighting levels or wheel rotation step; the globals the drawing sets (gTempCarUVPtr,
// gCarPalette, transparent, the car model's vlist, the spun wheel rims) put back. The matrix is
// SetDrawCarMatrix's (the mini cars scale included), the detail switch DrawCar's on the view z of
// the mirror's camera; the PSX FrustrumCheck is the PC frustum (Car_ClipMode).
static void DrawMirrorCar(int id, int slot, int palette)
{
	int cosmeticsIndex;
	int FrontWheelIncrement, BackWheelIncrement;
	int i;
	CAR_DATA *cp;
	MODEL *lowModel;
	IMATRIX mat;
	IVECTOR pos;
	MATRIX lowMat;
	VECTOR4 view;
	char clip;
	DENTUVS *save_uvs;
	SVECTOR *save_vlist;
	IMATRIX *save_mat;
	IVECTOR save_pos;
	char save_clip;
	int save_palette;
	int save_transparent;
	SVECTOR save_front[8];
	SVECTOR save_back[8];

	cp = &car_data[id];
	cosmeticsIndex = slot & 3;

	pos.vx = cp->location.vx;
	pos.vy = -cp->location.vy;
	pos.vz = cp->location.vz;

	if (gCheatFlags.MiniCars != 0)
	{
		pos.vy = -cp->location.vy + MINICARS_LIFT;

		if (gCheatFlags.Stilts != 0)
			pos.vy = -cp->location.vy + STILTS_LIFT;
	}

	clip = Car_ClipMode(pos.vx, pos.vy, pos.vz, CAR_FRUSTUM_RADIUS);

	if (clip < 0)
		return;

	// SetDrawCarMatrix
	mat.m[0][0] = ~cp->where.m[0][0];
	mat.m[0][1] = ~cp->where.m[0][1];
	mat.m[0][2] = ~cp->where.m[0][2];
	mat.m[1][0] = cp->where.m[1][0];
	mat.m[1][1] = cp->where.m[1][1];
	mat.m[1][2] = cp->where.m[1][2];
	mat.m[2][0] = ~cp->where.m[2][0];
	mat.m[2][1] = ~cp->where.m[2][1];
	mat.m[2][2] = ~cp->where.m[2][2];

	if (gCheatFlags.MiniCars != 0)
	{
		for (i = 0; i < 9; i++)
			(&mat.m[0][0])[i] >>= 2;
	}

	save_uvs = gTempCarUVPtr;
	save_palette = gCarPalette;
	save_transparent = transparent;
	save_vlist = NewCarModel[cosmeticsIndex].vlist;
	save_mat = car_draw_mat;
	save_pos = car_draw_pos;
	save_clip = car_draw_clip;

	gCarPalette = palette;

	Car_ViewPos(pos.vx, pos.vy, pos.vz, &view);

	if (id != MISSION_CAR_ID && (view.vz > (float)Car_DetailDistance() || gForceLowDetailCars != 0))
	{
		lowModel = gCarLowModelPtr[cosmeticsIndex];
		gTempCarUVPtr = gTempLDCarUVDump[cosmeticsIndex];

		if (lowModel != NULL)
		{
			clip = Car_ClipMode(pos.vx, pos.vy, pos.vz, lowModel->bounding_sphere);

			if (clip >= 0)
			{
				PsxToFloatMatrix(&mat, &lowMat);
				DrawCarLowModel(lowModel, &lowMat, &view, clip, gCarPalette);
			}
		}
	}
	else if (id != 0 || gTrainingDemo != 1)
	{
		// NOTE: [A] psx-pc: a car of the player's model slot (slot 0) keeps the lighting levels
		// its DrawCar made (ComputeCarLightingLevels is not run again)
		if ((slot & 3) != 0 && id >= 1)
			gTempCarUVPtr = gTempHDCarUVDump[id - 1];
		else
			gTempCarUVPtr = gTempPlayerCarUVDump;

		NewCarModel[cosmeticsIndex].vlist = gTempCarVertDump[id];

		car_draw_mat = &mat;
		car_draw_pos = pos;

		transparent = ReplayMode == REPLAY_MODE_GHOST && id == MISSION_CAR_ID && gTrainingDemo == 0;

		DrawCarObject(&NewCarModel[cosmeticsIndex], &mat, &pos);

		// the wheels: DrawCarWheels's increments, no rotation step; the rims put back
		FrontWheelIncrement = BackWheelIncrement = cp->wheel_speed / 256;

		if (cp->wheelspin != 0)
			BackWheelIncrement = -WHEELSPIN_ROTATION;

		if (cp->wheel[0].locked != 0)
			FrontWheelIncrement = 0;

		if (cp->wheel[3].locked != 0)
			BackWheelIncrement = 0;

		memcpy(save_front, (SVECTOR *)gCleanWheelModelPtr->vertices + 8, sizeof(save_front));
		memcpy(save_back, (SVECTOR *)gFastWheelModelPtr->vertices + 8, sizeof(save_back));

		Car_DrawWheels(id, cp, id != 0 ? &car_cosmetics[cosmeticsIndex] : &car_cosmetics[0], FrontWheelIncrement, BackWheelIncrement);

		memcpy((SVECTOR *)gCleanWheelModelPtr->vertices + 8, save_front, sizeof(save_front));
		memcpy((SVECTOR *)gFastWheelModelPtr->vertices + 8, save_back, sizeof(save_back));
	}

	gTempCarUVPtr = save_uvs;
	gCarPalette = save_palette;
	transparent = save_transparent;
	NewCarModel[cosmeticsIndex].vlist = save_vlist;
	car_draw_mat = save_mat;
	car_draw_pos = save_pos;
	car_draw_clip = save_clip;
}

// [A]
// NOTE: [A] psx-pc: the cars of the rear view mirror (game/mirror.c; the PC mirror called
// DrawCivilianCars): the cars draw.c DrawAllTheCars picks (a civilian slot in use, in the PSX PVS,
// within 27000 of the camera, here the mirror's), drawn by DrawMirrorCar with their model slot and
// palette; not the player's car, which the mirror looks out of.
void DrawMirrorCars(void)
{
	int i;
	int dx;
	int dz;
	CIV_STATE *civ;
	CAR_DATA *cp;

	for (i = 0; i < MAX_CIV_AI_DATA; i++)
	{
		civ = &civilian_ai_data[i];
		cp = &car_data[i + 1];

		if (civ->ctrlState == 0 || PositionVisible(&cp->location) != 1)
			continue;

		dx = ABS(camera_position.vx - cp->location.vx);
		dz = ABS(camera_position.vz - cp->location.vz);

		if (dx + dz >= 27000)
			continue;

		DrawMirrorCar(i + 1, civ->model, civ->palette);
	}

	CurrentRotationMatrix = &inv_camera_matrix_f;
}
