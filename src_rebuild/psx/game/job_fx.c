#include "driver.h"
/* IDA folder: GAME\JOB_FX.C, addresses 0x661A8-0x67C60.
   Driver 1 PSX - the exploding crate, debris and the fireball effect.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdlib.h>

#include "../dr_types.h"

/* NOTE: file-local PsyQ layouts; see report.md for the shared-type proposal. */
/* NOTE: partial CAR_DATA with only the fields read here; offsets from IDA. */
/* GTE helpers: declared until the shared PsyQ headers are available. */

/* Extern data - owned by other files. */

/* Global state owned by GAME\JOB_FX.C, in address order. */
MODEL *gBoxModelPtr;					/* 0x970C8 */
int TriggerBomb;					/* 0x9776C */
int dword_97770;					/* 0x97770 */
int dword_97774;					/* 0x97774 */
int ExBoxDamage;					/* 0x97768 */
int ex_time;						/* 0x97778 */
int last_vel_z;						/* 0x9777C */
int last_vel_x;						/* 0x97780 */
VECTOR x;							/* 0xC6CD8 */
VECTOR ex_centre;					/* 0xC6CE8 */
short unk_C6CF8[108];				/* 0xC6CF8, NOTE: extent from the geometry writes */
short unk_C6D88[36];
short unk_C6E18[36];

/* Extern functions. */
extern void Setup_Smoke(VECTOR *ipos, int start_w, int end_w, int SmokeType, int WheelSpeed, VECTOR *Drift, int Exhaust);
extern void Setup_Debris(VECTOR *ipos, VECTOR *ispeed, int num_debris, int type);
extern void add_haze(int top_col, int bot_col, short ot_pos);

// [0x661a8] [D]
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

// [0x66224] [D]
void ControlCrate(void)
{
	int dvx, dvz, absVx, absVz, speed;
	int sn, cs, rotatedX, rotatedZ;
	int friction, vx, vz, v;
	int i;
	VECTOR ipos, ispeed, pos;

	if (TriggerBomb == 1)
		TriggerBomb = 0;

	if (ExBoxDamage >= 100)
	{
		if (ex_time == 0)
		{
			Start3DSound(2, 0, 0, x.vx, x.vy, x.vz);
			for (i = 0; i < 6; ++i)
				car_data[0].damage[i] = 4095;
			car_data[0].needsDenting = 1;
			car_data[0].totalDamage = MaxPlayerDamage + 2;
		}
		pos.vx = car_data[0].location.vx + rand() % 400 - 200;
		pos.vy = rand() % 400 - car_data[0].location.vy - 200;
		pos.vz = car_data[0].location.vz + rand() % 400 - 200;
		pos.pad = 0;
		if (CameraCnt & 1)
			Setup_Smoke(&x, 50, 200, 4, 10, &Drift, 0);
		else
			Setup_Smoke(&pos, 100, 500, 1, car_data[0].speed, &Drift, 0);
		if (ex_time < 9)
		{
			for (i = 0; i < 13; ++i)
			{
				ipos.vx = pos.vx;
				ipos.vz = pos.vz;
				ipos.vy = -pos.vy;
				ipos.pad = 0;
				ispeed.vx = (rand() & 0x1FF) - 256;
				ispeed.vy = ((-66000 - (rand() & 0x7FFF)) >> 10) - 600;
				ispeed.vz = (rand() & 0x1FF) - 256;
				ispeed.pad = 0;
				Setup_Debris(&ipos, &ispeed, 5, 0);
			}
		}
		++ex_time;
		return;
	}

	dvx = (last_vel_x - car_data[0].st7) >> 4;
	dvz = (last_vel_z - car_data[0].st9) >> 4;
	sn = rcossin_tbl[2 * (-car_data[0].direction & 0xFFF)];
	cs = rcossin_tbl[2 * (-car_data[0].direction & 0xFFF) + 1];
	rotatedX = dvx * cs;
	rotatedZ = dvx * sn;
	last_vel_x = car_data[0].st7;
	last_vel_z = car_data[0].st9;

	absVx = crateVelocity.vx + ((rotatedX + dvz * sn + 2048) >> 12);
	crateVelocity.vx = absVx;
	if (absVx < 0)
		absVx = -absVx;
	absVz = crateVelocity.vz + ((rotatedZ - dvx * cs + 2048) >> 12);
	crateVelocity.vz = absVz;
	if (absVz < 0)
		absVz = -absVz;

	speed = (absVz >= absVx) ? absVz + (absVx >> 1) : absVx + (absVz >> 1);
	friction = (0x2000 - speed) * 32;
	if (0x2000 - speed < 224)
		friction = 7168;
	friction >>= 8;

	vx = (crateVelocity.vx < 0) ? -crateVelocity.vx : crateVelocity.vx;
	if (vx < friction)
		crateVelocity.vx = 0;
	vz = (crateVelocity.vz < 0) ? -crateVelocity.vz : crateVelocity.vz;
	if (vz < friction)
		crateVelocity.vz = 0;
	if (crateVelocity.vx != 0)
		crateVelocity.vx += (crateVelocity.vx >= 0) ? -friction : friction;
	if (crateVelocity.vz != 0)
		crateVelocity.vz += (crateVelocity.vz >= 0) ? -friction : friction;

	crateLocation.vx += crateVelocity.vx / 256;
	crateLocation.vz += crateVelocity.vz / 256;

	if (crateLocation.vx < 0)
	{
		v = (crateVelocity.vx < 0) ? -crateVelocity.vx : crateVelocity.vx;
		if ((v >> 9) >= 16 && gStopPadReads == 0)
			ExBoxDamage += (v >> 9) - 8;
		crateLocation.vx = 0;
		crateVelocity.vx = 0;
		crateVelocity.vz /= 4;
	}
	if (crateLocation.vz < 0)
	{
		v = (crateVelocity.vz < 0) ? -crateVelocity.vz : crateVelocity.vz;
		if ((v >> 9) >= 16 && gStopPadReads == 0)
			ExBoxDamage += (v >> 9) - 8;
		crateLocation.vz = 0;
		crateVelocity.vx /= 4;
		crateVelocity.vz = 0;
	}
	if (littleBoxWidth - crateWidth < crateLocation.vx)
	{
		v = (crateVelocity.vx < 0) ? -crateVelocity.vx : crateVelocity.vx;
		if ((v >> 9) >= 16 && gStopPadReads == 0)
			ExBoxDamage += (v >> 9) - 8;
		crateVelocity.vx = 0;
		crateLocation.vx = littleBoxWidth - crateWidth;
		crateVelocity.vz /= 4;
	}
	if (littleBoxRange - crateLength < crateLocation.vz)
	{
		v = (crateVelocity.vz < 0) ? -crateVelocity.vz : crateVelocity.vz;
		if ((v >> 9) >= 16 && gStopPadReads == 0)
			ExBoxDamage += (v >> 9) - 8;
		crateLocation.vz = littleBoxRange - crateLength;
		crateVelocity.vx /= 4;
		crateVelocity.vz = 0;
	}

	if (ExBoxDamage >= 100)
	{
		ExBoxDamage = 100;
		TriggerBomb = 1;
	}

	/* Smoke Frequency: more often as the damage rises. */
	v = (ExBoxDamage - 61 >= 0x13)
		? ((ExBoxDamage - 80 >= 0xA)
			? ((ExBoxDamage < 90) ? -1 : CameraCnt & 3)
			: CameraCnt & 7)
		: CameraCnt & 0xF;
	if (v == 0)
		Setup_Smoke(&x, 100, 500, 1, car_data[0].speed, &Drift, 0);
}

// [0x669b8] [D]
void DrawCrate(void)
{
	VECTOR pos;
	MATRIX m2;
	MATRIX *p;
	int i;

	pos.vx = (littleBoxWidth - crateWidth) / 2 - crateLocation.vx;
	pos.vy = crateOffsetY;
	pos.vz = crateOffsetZ + crateLocation.vz;
	pos.pad = 0;
	SetRotMatrix(drawCarMat);
	MatrixRotate(&pos);
	pos.vx += car_data[0].location.vx;
	pos.vy -= car_data[0].location.vy;
	pos.vz += car_data[0].location.vz;
	x.vx = pos.vx;
	x.vz = pos.vz;
	x.pad = pos.pad;
	x.vy = pos.vy - crateWidth / 2;

	if (ExBoxDamage >= 100)
	{
		if (ex_time < 32)
		{
			if (ex_time == 0)
				ex_centre = x;
			DrawExplosion((ex_time << 7) & 0xFFF);
			if (ex_time < 8)
				add_haze(1579032 * (9 - ex_time), 1579032 * (9 - ex_time), 7);
		}
	}
	else if (cameraview != 2 || CameraCar != 0)
	{
		pos.vx -= camera_position.vx;
		pos.vy -= camera_position.vy;
		pos.vz -= camera_position.vz;
		SetRotMatrix(&inv_camera_matrix);
		MatrixRotate(&pos);
		MulMatrix0(&inv_camera_matrix, drawCarMat, &m2);
		p = &m2;
		for (i = 8; i >= 0; --i)
		{
			p->m[2][2] = (short)((crateScale * p->m[2][2] + 2048) >> 12);
			--p;
		}
		SetRotMatrix(&m2);
		gte_ldtr(pos.vx, pos.vy, pos.vz);

		current->ot += modelOtOffset;
		if (gBoxModelPtr != 0 || (gBoxModelPtr = gHubcapModelPtr) != 0)
			PlotMDL_less_than_128(gBoxModelPtr);
		current->ot -= modelOtOffset;
	}
}

// [0x66ccc] [D]
int initExplosion(void)
{
	int i, j;
	int angle;
	int step;
	short *dst;

	/* Three rings of vertices, 18 / 18 / 18 entries. */
	for (i = 0; i < 54; ++i)
	{
		angle = (i * 512) & 0xFFF;
		step = (angle * 4) & 0xFFF;
		dst = &unk_C6CF8[i * 3];
		dst[1] = (i < 18) ? 100 : (i < 36 ? -160 : -400);
		dst[0] = (i < 18)
			? ((short)(rcossin_tbl[(angle * 1 + 1) & 0xFFF] << 9) + 2048) >> 12
			: (i < 36)
				? (490 * rcossin_tbl[step + 1] + 2048) >> 12
				: (330 * rcossin_tbl[step + 1] + 2048) >> 12;
		dst[2] = (i < 18)
			? ((short)(rcossin_tbl[angle & 0xFFF] << 9) + 2048) >> 12
			: (i < 36)
				? (490 * rcossin_tbl[step] + 2048) >> 12
				: (330 * rcossin_tbl[step] + 2048) >> 12;
	}
	(void)j;
	return 1;
}

// [0x66ff0] [D]
// NOTE: the two nested passes emit 12 + 8 semi-transparent textured triangles of
// the expanding fireball. The packed colour/UV words are kept as in IDA.
int DrawExplosion(int angle)
{
	int a, b, c;
	int frame;
	unsigned int colour1, colour2;
	VECTOR v;
	MATRIX m;
	int pass, i;
	int rot;
	int scale, scaleY;
	int result = 0;

	if (explosionInitialised == 0)
	{
		initExplosion();
		explosionInitialised = 1;
	}

	a = *(int *)&smoke_texture.coords.u0;
	b = *(int *)&smoke_texture.coords.u1;
	c = *(int *)&smoke_texture.coords.u2 - 2048;
	{
		int tail = *(int *)&smoke_texture.coords.u3 - 2048;
		(void)tail;
	}

	v.vx = (x.vx + ex_centre.vx) / 2 - camera_position.vx;
	v.vy = (x.vy + ex_centre.vy) / 2 - camera_position.vy;
	v.vz = (x.vz + ex_centre.vz) / 2 - camera_position.vz;
	v.pad = 0;
	Apply_Inv_CameraMatrix(&v);
	gte_ldtr(v.vx, v.vy, v.vz);

	colour1 = smoke_texture.clutid << 16 | (a + 512);
	colour2 = (smoke_texture.tpageid | 0x20) << 16 | (b + 512);
	{
		int fade = 255 - (angle >> 4);
		unsigned int packed = (((fade * fade) >> 10 << 8)
			| (((angle >> 4) * (fade >> 2) + fade * (fade >> 1)) >> 8)) << 8;
		packed |= (fade >> 1) | 0x2E000000;
		(void)packed;
	}

	for (pass = 0; pass < 2; ++pass)
	{
		int ring = 0;
		int baseAngle = pass ? 90 : 0;
		int count = pass ? 8 : 12;

		rot = 2 * ((CameraCnt * (64 - baseAngle)) & 0xFFF);
		scale = ((angle * (14240 - angle) + 2048) >> 12) + 12;
		scaleY = scale;
		explosionMatrix.m[1][1] = scaleY;
		explosionMatrix.m[2][2] = (scale * rcossin_tbl[rot] + 2048) >> 12;
		explosionMatrix.m[0][0] = (scale * rcossin_tbl[rot + 1] + 2048) >> 12;
		explosionMatrix.m[2][0] = (scale * rcossin_tbl[rot + 1] + 2048) >> 12;
		explosionMatrix.m[0][2] = -explosionMatrix.m[2][0];

		MulMatrix0(&inv_camera_matrix, &explosionMatrix, &m);
		SetRotMatrix(&m);

		for (i = 0; i < count; ++i)
		{
			int depth = 33;
			/* NOTE: the original interleaves two GTE transforms and emits one
			   textured triangle pair per vertex; the full packet is two POLY_FT4. */
			if (depth >= 33)
			{
				POLY_FT4 *poly = (POLY_FT4 *)current->primptr;
				setPolyFT4(poly);
				poly->clut = colour1;
				poly->tpage = colour2;
				poly->r0 = 0x80; poly->g0 = 0x80; poly->b0 = 0x80;
				{
					unsigned int otIndex = depth >> 3;
					DB *db = current;
					addPrim(&db->ot[otIndex], poly);
					db->primptr += sizeof(POLY_FT4) * 2;
				}
			}
			++ring;
		}
		result = ++ring < 2;
	}
	return result;
}
