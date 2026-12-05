#include "pc_types.h"		// [A] psx-pc: the PC types (VECTOR4) of the effects drawing
#include "driver.h"
/* IDA folder: GAME\JOB_FX.C, addresses 0x661A8-0x67838.
   Driver 1 PSX - the crate in the boot (the bomb job): its sliding and damage, the crate model,
   and the fireball when it explodes.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdlib.h>

#include "../dr_types.h"

#define CRATE_EXPLODE_DAMAGE	100		/* ExBoxDamage at which the crate explodes */
#define CRATE_KNOCK_SHIFT		9		/* a wall knock: speed >> 9 */
#define CRATE_KNOCK_MIN			16		/* knocks from this add damage ... */
#define CRATE_KNOCK_FREE		8		/* ... less this */
#define CRATE_SPEED_ONE			0x2000	/* the friction falls with the speed up to this */
#define CRATE_MIN_FRICTION		224		/* (CRATE_SPEED_ONE - speed) is kept from this */
#define CRATE_SMOKE_FROM		61		/* smoke from this damage (every 16 frames) */
#define CRATE_SMOKE_MORE		80		/* every 8 frames */
#define CRATE_SMOKE_MOST		90		/* every 4 frames */
#define CRATE_SOUND				2		/* Start3DSound bank of the explosion */
#define CRATE_WRECK_DAMAGE		4095	/* car_data damage zones when it explodes */
#define CRATE_DEBRIS_FRAMES		9		/* explosion frames with debris */
#define CRATE_DEBRIS_COUNT		13		/* debris per frame */
#define CRATE_SPREAD			400		/* smoke/debris around the car: -200..199 */

#define EXPLOSION_FRAMES		32		/* DrawCrate draws the fireball this long */
#define EXPLOSION_HAZE_FRAMES	8		/* with the white haze this long */
#define EXPLOSION_HAZE_STEP		0x181818	/* the haze colour per frame left */
#define EXPLOSION_HAZE_OT		7

#define EXPLOSION_VERTS			54		/* three bands of two rings of 9 points */
#define EXPLOSION_BAND_VERTS	18
#define EXPLOSION_MIN_Z			33		/* a segment pair is drawn from this depth */

/* Data in address order. gBoxModelPtr (0x970C8) is general.c's. */
IVECTOR crateVelocity;					/* 0x8BC34 */
IVECTOR crateLocation;					/* 0x8BC44 */
int crateScale = 1200;					/* 0x8BC54 */
int littleBoxWidth = 256;				/* 0x8BC58 */
int littleBoxRange = 400;				/* 0x8BC5C */
int crateWidth = 64;					/* 0x8BC60 */
int crateLength = 32;					/* 0x8BC64 */
int crateOffsetZ = 60;					/* 0x8BC68 */
int crateOffsetY = 20;					/* 0x8BC6C */
IVECTOR Drift;							/* 0x8BC70 */
// NOTE: no xrefs; a byte-for-byte copy of cop_ai.c's octagonalDistanceTable (0x8BBF0), taken as
// this file's own copy of the shared table (the IDB has 17 untyped dwords here).
static unsigned char job_fx_unused_8BC80[68] = {	/* 0x8BC80 */
	128, 128, 128, 128, 128, 128, 128, 128, 128, 129, 129, 129, 130, 130, 131, 131,
	131, 132, 132, 133, 134, 134, 135, 136, 136, 137, 138, 138, 139, 140, 141, 142,
	143, 144, 144, 145, 146, 147, 148, 149, 150, 152, 153, 154, 155, 156, 157, 158,
	160, 161, 162, 163, 164, 166, 167, 168, 170, 171, 172, 174, 175, 176, 178, 179,
	181
};
IMATRIX explosionMatrix;					/* 0x8BCC4 */
int modelOtOffset = 14;					/* 0x96E6C */
static int job_fx_unused_96E70 = 0;		/* 0x96E70 */
int explosionInitialised;				/* 0x96E74 */
int ExBoxDamage;						/* 0x97768 */
int TriggerBomb;						/* 0x9776C */
int dword_97770;						/* 0x97770, NOTE: the car x at InitCrate; nothing reads it */
int dword_97774;						/* 0x97774, NOTE: the car z at InitCrate; nothing reads it */
int ex_time;							/* 0x97778 */
int last_vel_z;							/* 0x9777C */
int last_vel_x;							/* 0x97780 */
IVECTOR x;								/* 0xC6CD8 */
IVECTOR ex_centre;						/* 0xC6CE8 */
/* 0xC6CF8, unnamed in the IDB (unk_C6CF8, unk_C6D88, unk_C6E18: one band each) */
static SVECTOR explosion_verts[EXPLOSION_VERTS];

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

/* [A] psx-pc: the PC effects drawing: the fireball centre in view space with the float camera
   (DrawExplosion) */
static VECTOR4 explosionView;


// [0x661A8] [D]
void InitCrate(void)
{
	ExBoxDamage = 0;
	last_vel_x = 0;
	last_vel_z = 0;
	crateVelocity.vx = 0;
	crateVelocity.vz = 0;
	ex_time = 0;
	TriggerBomb = 0;
	crateLocation.vx = (littleBoxWidth - crateWidth) / 2;
	crateLocation.vz = (littleBoxRange - crateLength) / 2;
	dword_97770 = car_data[0].location.vx;
	dword_97774 = car_data[0].location.vz;
}

// [A] a wall knock of the crate: damage from the speed into the wall
static void CrateKnock(int speed)
{
	if (speed < 0)
		speed = -speed;

	if ((speed >> CRATE_KNOCK_SHIFT) >= CRATE_KNOCK_MIN && gStopPadReads == 0)
		ExBoxDamage += (speed >> CRATE_KNOCK_SHIFT) - CRATE_KNOCK_FREE;
}

// [0x66224] [D]
// The crate in the boot: it slides with the car's change of velocity (in car space), with
// friction, inside littleBoxWidth x littleBoxRange; knocks against the walls damage it. At
// CRATE_EXPLODE_DAMAGE TriggerBomb is set for one frame, then the car is wrecked, with smoke and
// debris for CRATE_DEBRIS_FRAMES frames. Smoke as the damage rises.
void ControlCrate(void)
{
	IVECTOR pos, ipos, ispeed;
	int dvx, dvz, sn, cs;
	int ax, az, speed, friction, v;
	int i;

	if (TriggerBomb == 1)
		TriggerBomb = 0;

	if (ExBoxDamage >= CRATE_EXPLODE_DAMAGE)
	{
		if (ex_time == 0)
		{
			Start3DSound(CRATE_SOUND, 0, 0, x.vx, x.vy, x.vz);

			for (i = 0; i < 6; i++)
				car_data[0].damage[i] = CRATE_WRECK_DAMAGE;

			car_data[0].needsDenting = 1;
			car_data[0].totalDamage = MaxPlayerDamage + 2;
		}

		pos.vx = car_data[0].location.vx + rand() % CRATE_SPREAD - CRATE_SPREAD / 2;
		pos.vy = rand() % CRATE_SPREAD - car_data[0].location.vy - CRATE_SPREAD / 2;
		pos.vz = car_data[0].location.vz + rand() % CRATE_SPREAD - CRATE_SPREAD / 2;

		if (CameraCnt & 1)
			Setup_Smoke(&x, 50, 200, 4, 10, &Drift, 0);
		else
			Setup_Smoke(&pos, 100, 500, 1, car_data[0].speed, &Drift, 0);

		if (ex_time < CRATE_DEBRIS_FRAMES)
		{
			for (i = 0; i < CRATE_DEBRIS_COUNT; i++)
			{
				ipos.vx = pos.vx;
				ipos.vy = -pos.vy;
				ipos.vz = pos.vz;
				ispeed.vx = (rand() & 0x1FF) - 256;
				ispeed.vy = ((-66000 - (rand() & 0x7FFF)) >> 10) - 600;
				ispeed.vz = (rand() & 0x1FF) - 256;
				Setup_Debris(&ipos, &ispeed, 5, 0);
			}
		}

		ex_time++;
		return;
	}

	/* the change of the car's velocity, turned into car space */
	dvx = (last_vel_x - car_data[0].st.n.linearVelocity[0]) >> 4;
	dvz = (last_vel_z - car_data[0].st.n.linearVelocity[2]) >> 4;
	sn = RSIN(-car_data[0].direction);
	cs = RCOS(-car_data[0].direction);
	last_vel_x = car_data[0].st.n.linearVelocity[0];
	last_vel_z = car_data[0].st.n.linearVelocity[2];

	crateVelocity.vx += FIXED_ROUND(dvx * cs + dvz * sn);
	crateVelocity.vz += FIXED_ROUND(dvx * sn - dvz * cs);

	/* friction: less at speed */
	ax = ABS(crateVelocity.vx);
	az = ABS(crateVelocity.vz);
	speed = az >= ax ? az + (ax >> 1) : ax + (az >> 1);

	if (CRATE_SPEED_ONE - speed < CRATE_MIN_FRICTION)
		friction = CRATE_MIN_FRICTION * 32;
	else
		friction = (CRATE_SPEED_ONE - speed) * 32;

	friction >>= 8;

	if (ABS(crateVelocity.vx) < friction)
		crateVelocity.vx = 0;

	if (ABS(crateVelocity.vz) < friction)
		crateVelocity.vz = 0;

	if (crateVelocity.vx != 0)
		crateVelocity.vx += crateVelocity.vx >= 0 ? -friction : friction;

	if (crateVelocity.vz != 0)
		crateVelocity.vz += crateVelocity.vz >= 0 ? -friction : friction;

	crateLocation.vx += crateVelocity.vx / 256;
	crateLocation.vz += crateVelocity.vz / 256;

	/* the walls of the boot */
	if (crateLocation.vx < 0)
	{
		CrateKnock(crateVelocity.vx);
		crateLocation.vx = 0;
		crateVelocity.vx = 0;
		crateVelocity.vz /= 4;
	}

	if (crateLocation.vz < 0)
	{
		CrateKnock(crateVelocity.vz);
		crateLocation.vz = 0;
		crateVelocity.vx /= 4;
		crateVelocity.vz = 0;
	}

	if (crateLocation.vx > littleBoxWidth - crateWidth)
	{
		CrateKnock(crateVelocity.vx);
		crateVelocity.vx = 0;
		crateLocation.vx = littleBoxWidth - crateWidth;
		crateVelocity.vz /= 4;
	}

	if (crateLocation.vz > littleBoxRange - crateLength)
	{
		CrateKnock(crateVelocity.vz);
		crateLocation.vz = littleBoxRange - crateLength;
		crateVelocity.vx /= 4;
		crateVelocity.vz = 0;
	}

	if (ExBoxDamage >= CRATE_EXPLODE_DAMAGE)
	{
		ExBoxDamage = CRATE_EXPLODE_DAMAGE;
		TriggerBomb = 1;
	}

	/* smoke, more often as the damage rises (the original's unsigned range checks) */
	if ((unsigned int)(ExBoxDamage - CRATE_SMOKE_FROM) < CRATE_SMOKE_MORE - CRATE_SMOKE_FROM)
		v = CameraCnt & 0xF;
	else if ((unsigned int)(ExBoxDamage - CRATE_SMOKE_MORE) < CRATE_SMOKE_MOST - CRATE_SMOKE_MORE)
		v = CameraCnt & 7;
	else if (ExBoxDamage >= CRATE_SMOKE_MOST)
		v = CameraCnt & 3;
	else
		return;

	if (v == 0)
		Setup_Smoke(&x, 100, 500, 1, car_data[0].speed, &Drift, 0);
}

// [0x669B8] [D] [A]
// The crate: its position in the boot, through the car matrix, is kept in x (its centre). Before
// it explodes it is drawn (the box model, else the hubcap) scaled by crateScale, unless in
// the in-car view of the player car; after it, the fireball between x and ex_centre for
// EXPLOSION_FRAMES frames, with a white haze at first.
// NOTE: [A] psx-pc: SetRotMatrix + MatrixRotate and MulMatrix0 are FxMatrixRotate /
// FxMulMatrix0 (no step GTE state), the model's matrix and translation the PD projection that
// PlotMDL_less_than_128 (draw.c) projects with.
// NOTE: psx-pc: the original moves the OT pointer by modelOtOffset (14) around
// PlotMDL_less_than_128 so the crate sorts behind the car; the PD drawing has no OT pointer, so
// the shift is lost until draw.c's model drawing takes an OT offset (open).
// NOTE: [A] psx-pc: the crate is drawn through Glide: SetModelDrawObject (draw.c) with the car
// matrix scaled by crateScale at the crate's world position, then PlotMDL_less_than_128 with the
// float camera; the GTE matrix and translation of the PSX are not loaded.
void DrawCrate(void)
{
	IVECTOR pos;
	IVECTOR world;
	IMATRIX m2;
	IMATRIX obj;
	int i;

	pos.vx = (littleBoxWidth - crateWidth) / 2 - crateLocation.vx;
	pos.vy = crateOffsetY;
	pos.vz = crateOffsetZ + crateLocation.vz;
	FxMatrixRotate(&drawCarMat[0], &pos);
	pos.vx += car_data[0].location.vx;
	pos.vy -= car_data[0].location.vy;
	pos.vz += car_data[0].location.vz;

	x.vx = pos.vx;
	x.vz = pos.vz;
	x.pad = pos.pad;
	x.vy = pos.vy - crateWidth / 2;

	if (ExBoxDamage >= CRATE_EXPLODE_DAMAGE)
	{
		if (ex_time < EXPLOSION_FRAMES)
		{
			if (ex_time == 0)
				ex_centre = x;

			DrawExplosion((ex_time << 7) & 0xFFF);

			if (ex_time < EXPLOSION_HAZE_FRAMES)
				add_haze(EXPLOSION_HAZE_STEP * (9 - ex_time), EXPLOSION_HAZE_STEP * (9 - ex_time), EXPLOSION_HAZE_OT);
		}
	}
	else if (cameraview != 2 || CameraCar != 0)
	{
		world = pos;

		pos.vx -= camera_position.vx;
		pos.vy -= camera_position.vy;
		pos.vz -= camera_position.vz;
		FxMatrixRotate(&inv_camera_matrix, &pos);

		FxMulMatrix0(&inv_camera_matrix, &drawCarMat[0], &m2);

		/* scaled by crateScale (the original walks the 9 shorts back from m[2][2]) */
		for (i = 8; i >= 0; i--)
			(&m2.m[0][0])[i] = FIXED_ROUND(crateScale * (&m2.m[0][0])[i]);

		/* [A] psx-pc: the Glide drawing: the same transform in float from the world (draw.c
		   SetModelDrawObject: the car matrix scaled by crateScale at the crate's world position);
		   m2 and pos above were the GTE's */
		obj = drawCarMat[0];

		for (i = 8; i >= 0; i--)
			(&obj.m[0][0])[i] = FIXED_ROUND(crateScale * (&obj.m[0][0])[i]);

		SetModelDrawObject(&obj, world.vx, world.vy, world.vz);

		if (gBoxModelPtr != NULL || (gBoxModelPtr = gHubcapModelPtr) != NULL)
			PlotMDL_less_than_128(gBoxModelPtr);
	}
#if 0 // the PSX primitives
	IVECTOR pos;
	IMATRIX m2;
	int i;

	pos.vx = (littleBoxWidth - crateWidth) / 2 - crateLocation.vx;
	pos.vy = crateOffsetY;
	pos.vz = crateOffsetZ + crateLocation.vz;
	ISetRotMatrix(&drawCarMat[0]);
	IMatrixRotate(&pos);
	pos.vx += car_data[0].location.vx;
	pos.vy -= car_data[0].location.vy;
	pos.vz += car_data[0].location.vz;

	x.vx = pos.vx;
	x.vz = pos.vz;
	x.pad = pos.pad;
	x.vy = pos.vy - crateWidth / 2;

	if (ExBoxDamage >= CRATE_EXPLODE_DAMAGE)
	{
		if (ex_time < EXPLOSION_FRAMES)
		{
			if (ex_time == 0)
				ex_centre = x;

			DrawExplosion((ex_time << 7) & 0xFFF);

			if (ex_time < EXPLOSION_HAZE_FRAMES)
				add_haze(EXPLOSION_HAZE_STEP * (9 - ex_time), EXPLOSION_HAZE_STEP * (9 - ex_time), EXPLOSION_HAZE_OT);
		}
	}
	else if (cameraview != 2 || CameraCar != 0)
	{
		pos.vx -= camera_position.vx;
		pos.vy -= camera_position.vy;
		pos.vz -= camera_position.vz;
		ISetRotMatrix(&inv_camera_matrix);
		IMatrixRotate(&pos);

		MulMatrix0(&inv_camera_matrix, &drawCarMat[0], &m2);

		/* scaled by crateScale (the original walks the 9 shorts back from m[2][2]) */
		for (i = 8; i >= 0; i--)
			(&m2.m[0][0])[i] = FIXED_ROUND(crateScale * (&m2.m[0][0])[i]);

		ISetRotMatrix(&m2);
		gte_ldtr(pos.vx, pos.vy, pos.vz);

		current->ot += modelOtOffset;

		if (gBoxModelPtr != NULL || (gBoxModelPtr = gHubcapModelPtr) != NULL)
			PlotMDL_less_than_128(gBoxModelPtr);

		current->ot -= modelOtOffset;
	}
#endif
}

// [A] a point of an explosion ring
static void ExplosionRingPoint(SVECTOR *v, int radius, int y, int angle)
{
	v->vx = FIXED_ROUND(radius * RCOS(angle));
	v->vy = y;
	v->vz = FIXED_ROUND(radius * RSIN(angle));
}

// [0x66CCC] [D]
// The fireball dome: three bands, each two rings of 9 points stored interleaved (inner, outer),
// the outer ring turned by a quarter step: radius 512 at y 100 / 490 at -160, 490 / 330 at -400,
// 330 / 100 at -512. Returns 0 (what the original leaves in $v0).
BOOL initExplosion(void)
{
	SVECTOR *v;
	int k;

	v = explosion_verts;

	for (k = 0; k < EXPLOSION_BAND_VERTS / 2; k++)
	{
		ExplosionRingPoint(&v[2 * k], 512, 100, 512 * k);
		ExplosionRingPoint(&v[2 * k + 1], 490, -160, 128 + 512 * k);
	}

	v += EXPLOSION_BAND_VERTS;

	for (k = 0; k < EXPLOSION_BAND_VERTS / 2; k++)
	{
		ExplosionRingPoint(&v[2 * k], 490, -160, 640 + 512 * k);
		ExplosionRingPoint(&v[2 * k + 1], 330, -400, 768 + 512 * k);
	}

	v += EXPLOSION_BAND_VERTS;

	for (k = 0; k < EXPLOSION_BAND_VERTS / 2; k++)
	{
		ExplosionRingPoint(&v[2 * k], 330, -400, 1280 + 512 * k);
		ExplosionRingPoint(&v[2 * k + 1], 100, -512, 1408 + 512 * k);
	}

	return 0;
}

// [A] one layer of the fireball: the explosionMatrix (size, turned by rot about y, y scaled by
// 1/yscale) and quads of the first count * 2 band segments, two POLY_FT4 per step
// NOTE: psx-pc: MulMatrix0 is FxMulMatrix0 (no step GTE state), the rotation the integer
// projection of the PC effects drawing (EfxRtps, debris.c: the culling and the OT
// index); each POLY_FT4 pair two quads of the effects list (EfxAddPoly) at the same OT index, in
// the same order, in view space: the points turned by
// camera x explosionMatrix (float) around explosionView; the integer projection stays for the
// culling and the OT index.
static void FxExplosionVert(EFX_VERT *p, unsigned int colour, unsigned short uv)
{
	p->r = colour;
	p->g = colour >> 8;
	p->b = colour >> 16;
	p->u = uv;
	p->v = uv >> 8;
}

static void DrawExplosionLayer(int size, int ydiv, int rot, int count, unsigned int colour,
	unsigned short uv0, unsigned short clut, unsigned short uv1, unsigned short tpage,
	unsigned short uv2, unsigned short uv3)
{
	IMATRIX m;
	SVECTOR *v;
	EFX_VERT a[4], b[4];
	VECTOR4 va[4], vb[4];
	int i, z;

	explosionMatrix.m[1][1] = size / ydiv;
	explosionMatrix.m[0][0] = explosionMatrix.m[2][2] = FIXED_ROUND(size * RCOS(rot));
	explosionMatrix.m[2][0] = FIXED_ROUND(size * RSIN(rot));
	explosionMatrix.m[0][2] = -explosionMatrix.m[2][0];

	FxMulMatrix0(&inv_camera_matrix, &explosionMatrix, &m);
	EfxSetRotMatrix(&m);

	v = explosion_verts;

	for (i = 0; i < count; i++)
	{
		/* points 0-2 -> a x0-x2, b x0 */
		EfxRtps(&v[0], &a[0]);
		EfxRtps(&v[1], &a[1]);
		z = EfxRtps(&v[2], &a[2]);
		b[0].x = a[2].x;
		b[0].y = a[2].y;

		/* points 3-5 -> a x3, b x1-x3 */
		EfxRtps(&v[3], &b[1]);
		EfxRtps(&v[4], &b[2]);
		EfxRtps(&v[5], &b[3]);
		a[3].x = b[1].x;
		a[3].y = b[1].y;

		EfxCamObjView(&explosionView, &explosionMatrix, &v[0], &va[0]);
		EfxCamObjView(&explosionView, &explosionMatrix, &v[1], &va[1]);
		EfxCamObjView(&explosionView, &explosionMatrix, &v[2], &va[2]);
		EfxCamObjView(&explosionView, &explosionMatrix, &v[3], &va[3]);
		vb[0] = va[2];
		vb[1] = va[3];
		EfxCamObjView(&explosionView, &explosionMatrix, &v[4], &vb[2]);
		EfxCamObjView(&explosionView, &explosionMatrix, &v[5], &vb[3]);

		v += 4;

		/* the last step of a band: the next band */
		if ((i & 3) == 3)
			v += 2;

		if (z < EXPLOSION_MIN_Z)
			continue;

		FxExplosionVert(&a[0], colour, uv0);
		FxExplosionVert(&a[1], colour, uv1);
		FxExplosionVert(&a[2], colour, uv2);
		FxExplosionVert(&a[3], colour, uv3);
		FxExplosionVert(&b[0], colour, uv0);
		FxExplosionVert(&b[1], colour, uv1);
		FxExplosionVert(&b[2], colour, uv2);
		FxExplosionVert(&b[3], colour, uv3);

		EfxAddPoly(z >> 3, 4, EFX_TEXTURED | EFX_SEMITRANS, tpage, clut, a, va);
		EfxAddPoly(z >> 3, 4, EFX_TEXTURED | EFX_SEMITRANS, tpage, clut, b, vb);
	}
#if 0 // the PSX primitives
	/* the original takes (..., unsigned int colour, unsigned int uvClut, unsigned int uvTpage,
	   unsigned int uv2, unsigned int uv3): the uv words with the clut and tpage halves */
	IMATRIX m;
	SVECTOR *v;
	POLY_FT4 *a, *b;
	int i, z;

	explosionMatrix.m[1][1] = size / ydiv;
	explosionMatrix.m[0][0] = explosionMatrix.m[2][2] = FIXED_ROUND(size * RCOS(rot));
	explosionMatrix.m[2][0] = FIXED_ROUND(size * RSIN(rot));
	explosionMatrix.m[0][2] = -explosionMatrix.m[2][0];

	MulMatrix0(&inv_camera_matrix, &explosionMatrix, &m);
	gte_SetRotMatrix(&m);

	v = explosion_verts;

	for (i = 0; i < count; i++)
	{
		a = (POLY_FT4 *)current->primptr;
		b = a + 1;

		/* points 0-2 -> a x0-x2, b x0 */
		gte_ldv3(&v[0], &v[1], &v[2]);
		gte_rtpt();

		*(unsigned int *)&a->r0 = colour;
		*(unsigned int *)&b->r0 = colour;
		gte_stsxy3(&a->x0, &a->x1, &a->x2);
		gte_stsxy(&b->x0);
		gte_stsz(&z);

		/* points 3-5 -> a x3, b x1-x3 */
		gte_ldv3(&v[3], &v[4], &v[5]);
		gte_rtpt();

		v += 4;

		/* the last step of a band: the next band */
		if ((i & 3) == 3)
			v += 2;

		if (z < EXPLOSION_MIN_Z)
			continue;

		setlen(a, 9);
		setlen(b, 9);
		*(unsigned int *)&a->u0 = uvClut;
		*(unsigned int *)&a->u1 = uvTpage;
		*(unsigned int *)&a->u2 = uv2;
		*(unsigned int *)&a->u3 = uv3;
		*(unsigned int *)&b->u0 = uvClut;
		*(unsigned int *)&b->u1 = uvTpage;
		*(unsigned int *)&b->u2 = uv2;
		*(unsigned int *)&b->u3 = uv3;

		addPrim(current->ot + (z >> 3), a);
		addPrim(current->ot + (z >> 3), b);

		gte_stsxy3(&b->x1, &b->x2, &b->x3);
		gte_stsxy0(&a->x3);

		current->primptr += 2 * sizeof(POLY_FT4);
	}
#endif
}

// [0x66FF0] [D] [A]
// The fireball at angle (0..4095 over its life) between x and ex_centre: an outer layer of the
// three bands growing to ((angle * (14240 - angle)) >> 12) + 12, and an inner flatter one (y / 16)
// of the first two bands growing faster; each drawn twice, turning with CameraCnt in opposite
// ways. The smoke texture, its v pulled up by 8 at the far edge; fading from yellow to red.
// Returns 0 (what the original leaves in $v0).
// NOTE: the colour words keep the semitransparent FT4 code (0x2E) in their top byte, as the
// original; the pads of the uv words get the low half only (the original stores whole words).
// NOTE: [A] psx-pc: Apply_Inv_CameraMatrix is FxApplyInvCamera, the translation the integer
// projection's of the PC effects drawing (EfxSetTransVector, debris.c); the centre also in view
// space with the float camera (explosionView) for the layers.
BOOL DrawExplosion(int angle)
{
	IVECTOR v;
	unsigned short uv0, uv1, uv2, uv3;
	unsigned short clut, tpage;
	unsigned int colour;
	int age, fade, size;
	int pass, rot;

	uv0 = *(unsigned short *)&smoke_texture.coords.u0;
	uv1 = *(unsigned short *)&smoke_texture.coords.u1;
	uv2 = *(unsigned short *)&smoke_texture.coords.u2 - 0x800;
	uv3 = *(unsigned short *)&smoke_texture.coords.u3 - 0x800;

	if (explosionInitialised == 0)
	{
		initExplosion();
		explosionInitialised = 1;
	}

	uv0 += 0x200;
	uv1 += 0x200;
	clut = smoke_texture.clutid;
	tpage = smoke_texture.tpageid | TPAGE_SEMITRANS_ADD;

	age = angle >> 4;
	fade = 255 - age;

	v.vx = (x.vx + ex_centre.vx) / 2 - camera_position.vx;
	v.vy = (x.vy + ex_centre.vy) / 2 - camera_position.vy;
	v.vz = (x.vz + ex_centre.vz) / 2 - camera_position.vz;

	/* the outer layer */
	colour = 0x2E000000 | ((fade * fade) >> 10) << 16 |
		((age * (fade >> 2) + fade * (fade >> 1)) >> 8) << 8 | (fade >> 1);

	EfxReadCamera();
	EfxCamView((short)v.vx, (short)v.vy, (short)v.vz, &explosionView);

	FxApplyInvCamera(&v);
	EfxSetTransVector(v.vx, v.vy, v.vz);

	for (pass = 0; pass < 2; pass++)
	{
		rot = CameraCnt * (64 - pass * 90);
		size = FIXED_ROUND(angle * (14240 - angle)) + 12;
		DrawExplosionLayer(size, 1, rot, 12, colour, uv0, clut, uv1, tpage, uv2, uv3);
	}

	/* the inner layer: halfway to white */
	colour = 0x2E000000 | (((fade >> 1) + ((fade * fade) >> 10)) >> 1) << 16 |
		(((fade >> 1) + ((age * (fade >> 2) + fade * (fade >> 1)) >> 8)) >> 1) << 8 | (fade >> 1);

	for (pass = 0; pass < 2; pass++)
	{
		rot = CameraCnt * (64 - pass * 90);
		size = FIXED_ROUND(angle * (26240 - angle)) + 12;
		DrawExplosionLayer(size, 16, rot, 8, colour, uv0, clut, uv1, tpage, uv2, uv3);
	}

	return 0;
#if 0 // the PSX primitives
	IVECTOR v;
	unsigned short uv0, uv1, uv2, uv3;
	unsigned int uvClut, uvTpage;
	unsigned int colour;
	int age, fade, size;
	int pass, rot;

	uv0 = *(unsigned short *)&smoke_texture.coords.u0;
	uv1 = *(unsigned short *)&smoke_texture.coords.u1;
	uv2 = *(unsigned short *)&smoke_texture.coords.u2 - 0x800;
	uv3 = *(unsigned short *)&smoke_texture.coords.u3 - 0x800;

	if (explosionInitialised == 0)
	{
		initExplosion();
		explosionInitialised = 1;
	}

	uvClut = (uv0 + 0x200) | ((unsigned int)smoke_texture.clutid << 16);
	uvTpage = (uv1 + 0x200) | ((unsigned int)(smoke_texture.tpageid | TPAGE_SEMITRANS_ADD) << 16);

	age = angle >> 4;
	fade = 255 - age;

	v.vx = (x.vx + ex_centre.vx) / 2 - camera_position.vx;
	v.vy = (x.vy + ex_centre.vy) / 2 - camera_position.vy;
	v.vz = (x.vz + ex_centre.vz) / 2 - camera_position.vz;

	/* the outer layer */
	colour = 0x2E000000 | ((fade * fade) >> 10) << 16 |
		((age * (fade >> 2) + fade * (fade >> 1)) >> 8) << 8 | (fade >> 1);

	Apply_Inv_CameraMatrix(&v);
	gte_ldtr(v.vx, v.vy, v.vz);

	for (pass = 0; pass < 2; pass++)
	{
		rot = CameraCnt * (64 - pass * 90);
		size = FIXED_ROUND(angle * (14240 - angle)) + 12;
		DrawExplosionLayer(size, 1, rot, 12, colour, uvClut, uvTpage, uv2, uv3);
	}

	/* the inner layer: halfway to white */
	colour = 0x2E000000 | (((fade >> 1) + ((fade * fade) >> 10)) >> 1) << 16 |
		(((fade >> 1) + ((age * (fade >> 2) + fade * (fade >> 1)) >> 8)) >> 1) << 8 | (fade >> 1);

	for (pass = 0; pass < 2; pass++)
	{
		rot = CameraCnt * (64 - pass * 90);
		size = FIXED_ROUND(angle * (26240 - angle)) + 12;
		DrawExplosionLayer(size, 16, rot, 8, colour, uvClut, uvTpage, uv2, uv3);
	}

	return 0;
#endif
	return 0;
}

#include "Engine/3dfx/object.h"	/* [A] psx-pc: AddLamp */

// [0x4eb03e] [D] [A]
// The light of the explosion at ex_centre: white, then yellow, then dark red as it burns out.
// NOTE: [A] psx-pc: the PC function (game6.4g job_fx.c, after TriggerBomb) on the PSX crate
// explosion (DrawCrate: ExBoxDamage, EXPLOSION_FRAMES frames of ex_time): ex_time scaled to the
// PC's 0 .. 192 (EXPLOSION_TIME); not on the frame ex_centre is set (ex_time 0, DrawCrate sets it
// after the lamps)
#define EXPLOSION_LAMP_TIME		192		/* the PC EXPLOSION_TIME */
#define EXPLOSION_LAMP_RANGE	6000

void DoExplosionLamps(void)
{
	VECTOR4 pos;
	int t;
	int red;
	int green;
	int blue;

	if (ExBoxDamage < CRATE_EXPLODE_DAMAGE || ex_time == 0 || ex_time >= EXPLOSION_FRAMES)
		return;

	t = ex_time * EXPLOSION_LAMP_TIME / EXPLOSION_FRAMES;

	if (t < 64)
	{
		red = 255 - t;
		green = 255 - t;
		blue = 255 - 4 * t;
	}
	else if (t < 128)
	{
		red = 255 - t;
		green = 63 - 2 * t;
		blue = 0;
	}
	else
	{
		red = 127 - 2 * t;
		green = 192 - t;
		blue = 0;
	}

	pos.vx = (float)ex_centre.vx;
	pos.vy = (float)ex_centre.vy;
	pos.vz = (float)ex_centre.vz;
	pos.vw = 0.0f;

	AddLamp(&pos, EXPLOSION_LAMP_RANGE, (unsigned char)red, (unsigned char)green, (unsigned char)blue);
}
