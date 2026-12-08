#include "driver.h"
/* IDA folder: GAME\HANDLING.C, addresses 0x1B380-0x20AE4, plus GetLevelCarCosmeticsBase at
   0x525B8-0x52620.
   Driver 1 PSX - car physics, surface mapping, input and car effects.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

/* Data in address order. */
IVECTOR sparkVelocity = { 0, 50 };	/* 0x10034 */
IVECTOR debrisVelocity = { 0, 40 };	/* 0x10044 */
/* 0x86698 */
SVECTOR ShadowPoints[12] =
{
	{ 185, -80, -520 },
	{ -185, -80, -520 },
	{ 185, -80, 520 },
	{ -185, -80, 520 },
	{ 185, 40, -520 },
	{ -185, 40, -520 },
	{ 150, 130, -180 },
	{ -150, 130, -180 },
	{ 150, 130, 70 },
	{ -150, 130, 70 },
	{ 185, 40, 520 },
	{ -185, 40, 520 },
};
int frictionLimit[6] = { 5898240, 35389440, 5898240, 29491200, 176947200, 29491200 };	/* 0x866F8 */
int gEngineDamage;						/* 0x96788 */
unsigned char DebrisTimer;				/* 0x9678C */
int last_track_state[2] = { -1, -1 };	/* 0x96790 */
int playerghost;						/* 0x96798 */
int playerhitcopsanyway;				/* 0x9679C */
int ghost_mode;							/* 0x96880 */
int hSubShad = 0;						/* 0x96FF8 */
int localOnGrass = 0;					/* 0x96FFC */
int gCheckPlayerScenary;				/* 0x97000 */
int gTimeInWater;						/* 0x97004 */
// NOTE: 0x97008 and 0x97020 have no xrefs; taken as this file's, they lie inside its sbss run.
static int handling_unused_97008;		/* 0x97008 */
int gThrustAdjust;						/* 0x9700C */
int wasOnGround;						/* 0x97010 */
int dword_97014;						/* 0x97014 */
int gDamageThrustMax;					/* 0x97018 */
char continuous_track;					/* 0x9701C */
static int handling_unused_97020;		/* 0x97020 */
int impulse;							/* 0x97024 */
char gPlayerOnGrass;					/* 0x97028 */
char rear_only;							/* 0x9702C */
int gReverseThrustAdjust;				/* 0x97034 */
char InWater;							/* 0x970F8 */
unsigned char shake_request;			/* 0x972DC */
unsigned char byte_972E4;				/* 0x972E4 */
int wetness;							/* 0x97424 */
RigidBodyState tp[25];					/* 0x99CE8 */
RigidBodyState d0[25];					/* 0x9A208 */
RigidBodyState d1[25];					/* 0x9A728 */
CAR_DATA *active_car_list[25];			/* 0x9AC48 */
BOUND_BOX bbox[25];						/* 0x9ACAC */
CAR_COSMETICS car_cosmetics[4];			/* 0x9AF04 */
int wheelheight[4];						/* 0x9B094 */
CAR_DATA car_data[26];					/* 0x9B0A4 */

// [0x1b380] [D]
void LongQuaternion2Matrix(LONGQUATERNION *qua, IMATRIX *m)
{
	int qx;
	int qy;
	int qz;
	int qw;
	int xx;
	int xy;
	int xz;
	int yz;
	int qy2;
	int qz2;
	int qx2;
	int qwxz;
	int qwyz;

	qx = (*qua)[0];
	qy = (*qua)[1];
	qz = (*qua)[2];
	qw = (*qua)[3];
	xx = qx * qx;
	xy = qx * qy;
	xz = qx * qz;
	yz = qy * qz;
	qy2 = (qy * qy + 1024) >> 11;
	qz2 = (qz * qz + 1024) >> 11;
	qx2 = (xx + 1024) >> 11;
	qwyz = (qy * qw + 1024) >> 11;
	qwxz = (qz * qw + 1024) >> 11;
	m->m[0][0] = 4096 - (qy2 + qz2);
	m->m[0][1] = ((xy + 1024) >> 11) - qwxz;
	m->m[1][0] = ((xy + 1024) >> 11) + qwxz;
	m->m[1][1] = 4096 - (qx2 + qz2);
	m->m[2][2] = 4096 - (qx2 + qy2);
	m->m[0][2] = ((xz + 1024) >> 11) + qwyz;
	m->m[2][0] = ((xz + 1024) >> 11) - qwyz;
	m->m[1][2] = ((yz + 1024) >> 11) - ((qx * qw + 1024) >> 11);
	m->m[2][1] = ((yz + 1024) >> 11) + ((qx * qw + 1024) >> 11);
}

// [0x1b4a4] [D]
void InitCarPhysics(CAR_DATA *cp, LONGVECTOR *startpos)
{
	int dz;
	int odz;
	int norm;
	int scale;
	int i;

	dz = car_cosmetics[cp->model].wheelDisp[0].vz + car_cosmetics[cp->model].wheelDisp[1].vz;
	cp->analog_steer = 0;
	cp->autobrake = 0;
	cp->st.n.orientation[0] = 0;
	cp->st.n.orientation[1] = 0;
	cp->st.n.orientation[2] = 0;
	cp->st.n.orientation[3] = 4096;
	cp->st.n.fposition[0] = 16 * (*startpos)[0];
	cp->st.n.fposition[1] = 16 * (*startpos)[1];
	cp->st.n.fposition[2] = 16 * (*startpos)[2];
	cp->st.n.linearVelocity[0] = 0;
	cp->st.n.linearVelocity[1] = 0;
	cp->st.n.linearVelocity[2] = 0;
	cp->st.n.angularVelocity[0] = 0;
	cp->st.n.angularVelocity[1] = 0;
	cp->st.n.angularVelocity[2] = 0;
	cp->aacc[0] = 0;
	cp->aacc[1] = 0;
	cp->aacc[2] = 0;
	cp->acc[0] = 0;
	cp->acc[1] = 0;
	cp->acc[2] = 0;

	cp->where.t[0] = cp->st.n.fposition[0] >> 4;
	cp->location.vx = cp->where.t[0];
	cp->where.t[1] = cp->st.n.fposition[1] >> 4;
	cp->location.vy = cp->where.t[1];
	cp->where.t[2] = cp->st.n.fposition[2] >> 4;
	cp->location.vz = cp->where.t[2];

	norm = cp->st.n.orientation[0] * cp->st.n.orientation[0]
		+ cp->st.n.orientation[1] * cp->st.n.orientation[1]
		+ cp->st.n.orientation[2] * cp->st.n.orientation[2]
		+ cp->st.n.orientation[3] * cp->st.n.orientation[3];
	odz = dz / 32;
	if (norm >= 1024)
	{
		scale = 6144 - (norm >> 13);
		cp->st.n.orientation[0] = (scale * cp->st.n.orientation[0] + 2048) >> 12;
		cp->st.n.orientation[1] = (scale * cp->st.n.orientation[1] + 2048) >> 12;
		cp->st.n.orientation[2] = (scale * cp->st.n.orientation[2] + 2048) >> 12;
		cp->st.n.orientation[3] = (scale * cp->st.n.orientation[3] + 2048) >> 12;
	}
	else
	{
		cp->st.n.orientation[0] = 0;
		cp->st.n.orientation[1] = 0;
		cp->st.n.orientation[2] = 0;
		cp->st.n.orientation[3] = 4096;
	}
	LongQuaternion2Matrix(&cp->st.n.orientation, &cp->where);

	if (gDoTraining != 0)
	{
		/* NOTE: Hex-Rays indexes the four wheel compressions through a
		   shifted pointer; the loop sets all four to 21. */
		for (i = 0; i < 4; i++)
			cp->wheel[i].susCompression = 21;
	}
	else
	{
		cp->wheel[0].susCompression = 20 - odz;
		cp->wheel[1].susCompression = odz + 21;
		cp->wheel[2].susCompression = 20 - odz;
		cp->wheel[3].susCompression = odz + 21;
	}
	cp->thrust = 0;
	cp->wheel_angle = 0;
	cp->wheel_speed = 0;
	byte_972E4 = 0;
	shake_request = 0;
}

// [0x1b720] [D]
void TempBuildHandlingMatrix(CAR_DATA *cp, int init)
{
	CAR_COSMETICS *cos;
	int wheelBase;
	int base;
	int norm;
	int scale;
	int value;

	cos = &car_cosmetics[cp->model];
	wheelBase = cos->wheelDisp[0].vz + cos->wheelDisp[1].vz;
	if (cp == &car_data[23] && (ReplayMode == 3 || ReplayMode == 6))
	{
		base = GetLevelCarCosmeticsBase();
		wheelBase = player_car_cosmetics[base].wheelDisp[0].vz
			+ player_car_cosmetics[base].wheelDisp[1].vz;
	}
	wheelBase /= 5;
	if (init == 1)
	{
		cp->st.n.fposition[0] = 16 * cp->location.vx;
		cp->st.n.fposition[1] = 16 * cp->location.vy;
		cp->st.n.fposition[2] = 16 * cp->location.vz;
	}
	/* (2 * direction) & 0x1FFC is a byte offset: the sin/cos pair of direction / 2, the half
	   angle of the quaternion */
	value = (2 * cp->direction & 0x1FFC) >> 1;
	cp->st.n.orientation[0] = (-rcossin_tbl[value + 1] * wheelBase + 2048) >> 12;
	cp->st.n.orientation[1] = rcossin_tbl[value];
	cp->st.n.orientation[2] = (rcossin_tbl[value] * wheelBase + 2048) >> 12;
	cp->st.n.orientation[3] = rcossin_tbl[value + 1];
	if (gDoTraining != 0)
	{
		cp->st.n.orientation[0] = 0;
		cp->st.n.orientation[2] = 0;
	}
	cp->where.t[0] = cp->st.n.fposition[0] >> 4;
	cp->location.vx = cp->where.t[0];
	cp->where.t[1] = cp->st.n.fposition[1] >> 4;
	cp->location.vy = cp->where.t[1];
	cp->where.t[2] = cp->st.n.fposition[2] >> 4;
	cp->location.vz = cp->where.t[2];

	norm = cp->st.n.orientation[0] * cp->st.n.orientation[0]
		+ cp->st.n.orientation[1] * cp->st.n.orientation[1]
		+ cp->st.n.orientation[2] * cp->st.n.orientation[2]
		+ cp->st.n.orientation[3] * cp->st.n.orientation[3];
	value = 4096;
	if (norm >= 1024)
	{
		scale = 6144 - (norm >> 13);
		cp->st.n.orientation[0] = (scale * cp->st.n.orientation[0] + 2048) >> 12;
		cp->st.n.orientation[1] = (scale * cp->st.n.orientation[1] + 2048) >> 12;
		cp->st.n.orientation[2] = (scale * cp->st.n.orientation[2] + 2048) >> 12;
		value = (scale * cp->st.n.orientation[3] + 2048) >> 12;
	}
	else
	{
		cp->st.n.orientation[0] = 0;
		cp->st.n.orientation[1] = 0;
		cp->st.n.orientation[2] = 0;
	}
	cp->st.n.orientation[3] = value;
	LongQuaternion2Matrix(&cp->st.n.orientation, &cp->where);
	SetShadowPoints(cp);
}

// [0x1ba14] [D]
void UpdateWheelPoints(void)
{
	short rearVz;
	short frontVz;
	short wheelY;

	/* swap front and rear when rear-wheel steering does not match the wheel order */
	if ((gCheatFlags.RearWheelSteer == 0 && car_cosmetics[0].wheelDisp[0].vz < 0)
		|| (gCheatFlags.RearWheelSteer != 0 && car_cosmetics[0].wheelDisp[0].vz > 0))
	{
		rearVz = car_cosmetics[0].wheelDisp[1].vz;
		frontVz = car_cosmetics[0].wheelDisp[0].vz;
		car_cosmetics[0].wheelDisp[0].vz = rearVz;
		car_cosmetics[0].wheelDisp[1].vz = frontVz;
		car_cosmetics[0].wheelDisp[2].vz = rearVz;
		car_cosmetics[0].wheelDisp[3].vz = frontVz;
	}

	if (gCheatFlags.Stilts != 0)
	{
		wheelY = -245;
	}
	else
	{
		wheelY = -165;
		if (car_cosmetics[0].wheelDisp[0].vy >= -200)
			return;
	}
	car_cosmetics[0].wheelDisp[0].vy = wheelY;
	car_cosmetics[0].wheelDisp[1].vy = wheelY;
	car_cosmetics[0].wheelDisp[2].vy = wheelY;
	car_cosmetics[0].wheelDisp[3].vy = wheelY;
}

// [A]
// NOTE: the step that GlobalTimeStep repeats inline. delta != 0: d = the time derivative of s
// (position += velocity / 256, orientation += the quaternion product with angularVelocity / 2,
// no velocity change). delta == 0: the same applied to s in place (d == s).
static void IntegrateState(RigidBodyState *d, RigidBodyState *s, int delta)
{
	int wx;
	int wy;
	int wz;
	int q0;
	int q1;
	int q2;
	int q3;

	wx = (s->n.angularVelocity[0] + 4096) >> 13;
	wy = (s->n.angularVelocity[1] + 4096) >> 13;
	wz = (s->n.angularVelocity[2] + 4096) >> 13;
	q0 = (-s->v[4] * wz + s->v[5] * wy + s->v[6] * wx + 2048) >> 12;
	q1 = (s->v[3] * wz - s->v[5] * wx + s->v[6] * wy + 2048) >> 12;
	q2 = (-s->v[3] * wy + s->v[4] * wx + s->v[6] * wz + 2048) >> 12;
	q3 = (-s->v[3] * wx - s->v[4] * wy - s->v[5] * wz + 2048) >> 12;

	if (delta != 0)
	{
		d->v[0] = s->n.linearVelocity[0] >> 8;
		d->v[1] = s->n.linearVelocity[1] >> 8;
		d->v[2] = s->n.linearVelocity[2] >> 8;
		d->v[3] = q0;
		d->v[4] = q1;
		d->v[5] = q2;
		d->v[6] = q3;
		d->v[7] = 0;
		d->v[8] = 0;
		d->v[9] = 0;
		d->v[10] = 0;
		d->v[11] = 0;
		d->v[12] = 0;
	}
	else
	{
		d->v[0] += s->n.linearVelocity[0] >> 8;
		d->v[1] += s->n.linearVelocity[1] >> 8;
		d->v[2] += s->n.linearVelocity[2] >> 8;
		d->v[3] += q0;
		d->v[4] += q1;
		d->v[5] += q2;
		d->v[6] += q3;
	}
}

// [A]
// NOTE: also inline in GlobalTimeStep: where.t and location from the position, the quaternion
// renormalised (6144 - |q|^2 / 8192 approximates 1 / |q|, a tiny one becomes identity) and the
// matrix rebuilt from it.
static void UpdateCarFromState(CAR_DATA *cp, RigidBodyState *st)
{
	int norm;
	int scale;

	cp->where.t[0] = st->v[0] >> 4;
	cp->location.vx = cp->where.t[0];
	cp->where.t[1] = st->v[1] >> 4;
	cp->location.vy = cp->where.t[1];
	cp->where.t[2] = st->v[2] >> 4;
	cp->location.vz = cp->where.t[2];

	norm = st->v[3] * st->v[3] + st->v[4] * st->v[4] + st->v[5] * st->v[5] + st->v[6] * st->v[6];
	scale = 4096;
	if (norm >= 1024)
	{
		scale = 6144 - (norm >> 13);
		st->v[3] = (scale * st->v[3] + 2048) >> 12;
		st->v[4] = (scale * st->v[4] + 2048) >> 12;
		st->v[5] = (scale * st->v[5] + 2048) >> 12;
		scale = (scale * st->v[6] + 2048) >> 12;
	}
	else
	{
		st->v[3] = 0;
		st->v[4] = 0;
		st->v[5] = 0;
	}
	st->v[6] = scale;
	LongQuaternion2Matrix((LONGQUATERNION *)&st->v[3], &cp->where);
}

// [0x1bac0] [D] [A]
// NOTE: st.v is fposition[0..2], orientation[3..6], linearVelocity[7..9], angularVelocity[10..12].
// Cars that may collide step in 4 sub frames x 2 Runge-Kutta steps through tp/d0/d1; car m is
// tested against the cars before it (k < m), whose deltas are already reset for this step.
// NOTE: [A] psx-pc: in the Carnage game (carnage_flags) the player's car is not damaged or pushed by
// the other cars and turns them by half: the PC plays it with its Freight Train cheat; the hits
// score, once a sub frame as on the PC (ReportCarnageCarHit)
void GlobalTimeStep(void)
{
	int i;
	int m;
	int k;
	int n;
	int subframe;
	int RKstep;
	int depth;
	int howHard;
	int strikeVel;
	int c0NotInfiniteMass;
	int c1NotInfiniteMass;
	int twist;		/* [A] */
	short rearVz;
	short frontVz;
	short wheelY;
	CAR_DATA *cp;
	CAR_DATA *c0;
	CAR_DATA *c1;
	RigidBodyState *st;
	RigidBodyState *thisState_i;
	RigidBodyState *thisState_j;
	RigidBodyState *delta;
	RigidBodyState *thisDelta;
	RigidBodyState *delta_j;
	IVECTOR normal;
	IVECTOR collisionpoint;
	IVECTOR velocity;
	LONGVECTOR lever0;
	LONGVECTOR lever1;
	LONGVECTOR torque;
	LONGVECTOR pointVel0;
	LONGVECTOR pointVel1;
	IVECTOR impulse;

	gCheckPlayerScenary = GameLevel == 5 && car_data[0].where.t[2] < -445000 && car_data[0].where.t[0] > -123000;

	/* a slow yaw of the player car is dropped, except in missions 127 and 170..189 */
	if (mission.id != 127 && (unsigned int)(mission.id - 170) >= 20
		&& (unsigned int)(car_data[0].st.n.angularVelocity[1] + 5999) < 11999)
		car_data[0].st.n.angularVelocity[1] = 0;
	if (GameType == GT_DIRTTRACK && (unsigned int)(car_data[23].st.n.angularVelocity[1] + 5999) < 11999)
		car_data[23].st.n.angularVelocity[1] = 0;

	StepCars();
	if (GameType != GT_DIRTTRACK)
		CheckCarToCarCollisions();
	if (playerghost != 0 && playerhitcopsanyway == 0)
		car_data[0].mayBeColliding = 0;

	/* as UpdateWheelPoints */
	if ((gCheatFlags.RearWheelSteer == 0 && car_cosmetics[0].wheelDisp[0].vz < 0)
		|| (gCheatFlags.RearWheelSteer != 0 && car_cosmetics[0].wheelDisp[0].vz > 0))
	{
		rearVz = car_cosmetics[0].wheelDisp[1].vz;
		frontVz = car_cosmetics[0].wheelDisp[0].vz;
		car_cosmetics[0].wheelDisp[0].vz = rearVz;
		car_cosmetics[0].wheelDisp[1].vz = frontVz;
		car_cosmetics[0].wheelDisp[2].vz = rearVz;
		car_cosmetics[0].wheelDisp[3].vz = frontVz;
	}
	wheelY = gCheatFlags.Stilts != 0 ? -245 : -165;
	if (gCheatFlags.Stilts != 0 || car_cosmetics[0].wheelDisp[0].vy < -200)
	{
		car_cosmetics[0].wheelDisp[0].vy = wheelY;
		car_cosmetics[0].wheelDisp[1].vy = wheelY;
		car_cosmetics[0].wheelDisp[2].vy = wheelY;
		car_cosmetics[0].wheelDisp[3].vy = wheelY;
	}

	/* apply this frame's accelerations; cars that cannot collide take one whole step */
	for (i = 0; i < num_active_cars; i++)
	{
		cp = active_car_list[i];
		st = &cp->st;

		st->n.linearVelocity[0] += cp->acc[0];
		st->n.linearVelocity[1] += cp->acc[1];
		st->n.linearVelocity[2] += cp->acc[2];
		st->n.angularVelocity[0] += cp->aacc[0];
		st->n.angularVelocity[1] += cp->aacc[1];
		st->n.angularVelocity[2] += cp->aacc[2];
		cp->aacc[0] = 0;
		cp->aacc[1] = 0;
		cp->aacc[2] = 0;

		if (cp->speed == 0)
		{
			if (ABS(st->n.linearVelocity[0]) + ABS(st->n.linearVelocity[1]) + ABS(st->n.linearVelocity[2]) >= 1000)
			{
				cp->speed = 1;
			}
			else
			{
				st->n.linearVelocity[0] = 0;
				st->n.linearVelocity[1] = 0;
				st->n.linearVelocity[2] = 0;
			}
		}

		for (k = 0; k < 3; k++)
		{
			if (st->n.angularVelocity[k] > 0x800000)
				st->n.angularVelocity[k] = 0x800000;
			else if (st->n.angularVelocity[k] < -0x800000)
				st->n.angularVelocity[k] = -0x800000;
		}

		if (cp->mayBeColliding == 0)
		{
			IntegrateState(st, st, 0);
			UpdateCarFromState(cp, st);
		}
	}

	for (subframe = 0; subframe < 4; subframe++)
	{
		for (RKstep = 0; RKstep < 2; RKstep++)
		{
			if (RKstep != 0 && (subframe & 1) != 0
				&& ((mission.id & 0xFFFFFFFC) == 0x64 || gCheckPlayerScenary != 0))
				CheckScenaryCollisions(0);

			for (m = 0; m < num_active_cars; m++)
			{
				c0 = active_car_list[m];
				if (c0->mayBeColliding == 0)
					continue;

				if (RKstep != 0)
				{
					thisState_i = &tp[m];
					delta = d1;
				}
				else
				{
					thisState_i = &c0->st;
					delta = d0;
				}
				thisDelta = &delta[m];
				IntegrateState(thisDelta, thisState_i, 1);

				for (k = 0; k < m; k++)
				{
					c1 = active_car_list[k];
					delta_j = &delta[k];
					thisState_j = RKstep > 0 ? &tp[k] : &c1->st;

					if ((playerghost != 0 && k == 0 && c0->fourWheelDrive != 1)
						|| c1->mayBeColliding == 0
						|| (c1->speed == 0 && c0->speed == 0))
						continue;

					if ((unsigned int)(c1->where.t[0] - c0->where.t[0] + 1200) >= 2401
						|| (unsigned int)(c1->where.t[1] - c0->where.t[1] + 1200) >= 2401
						|| (unsigned int)(c1->where.t[2] - c0->where.t[2] + 1200) >= 2401)
						continue;

					if (CarCarCollision3(c0, c1, &depth, &collisionpoint, &normal) == 0)
						continue;

					collisionpoint.vy += 70;
					lever0[0] = collisionpoint.vx - c0->where.t[0];
					lever0[1] = collisionpoint.vy - c0->where.t[1];
					lever0[2] = collisionpoint.vz - c0->where.t[2];
					lever1[0] = collisionpoint.vx - c1->where.t[0];
					lever1[1] = collisionpoint.vy - c1->where.t[1];
					lever1[2] = collisionpoint.vz - c1->where.t[2];

					pointVel0[0] = ((thisState_i->n.angularVelocity[1] * lever0[2] - thisState_i->n.angularVelocity[2] * lever0[1] + 2048) >> 12) + thisState_i->n.linearVelocity[0];
					pointVel0[1] = ((thisState_i->n.angularVelocity[2] * lever0[0] - thisState_i->n.angularVelocity[0] * lever0[2] + 2048) >> 12) + thisState_i->n.linearVelocity[1];
					pointVel0[2] = ((thisState_i->n.angularVelocity[0] * lever0[1] - thisState_i->n.angularVelocity[1] * lever0[0] + 2048) >> 12) + thisState_i->n.linearVelocity[2];
					pointVel1[0] = ((thisState_j->n.angularVelocity[1] * lever1[2] - thisState_j->n.angularVelocity[2] * lever1[1] + 2048) >> 12) + thisState_j->n.linearVelocity[0];
					pointVel1[1] = ((thisState_j->n.angularVelocity[2] * lever1[0] - thisState_j->n.angularVelocity[0] * lever1[2] + 2048) >> 12) + thisState_j->n.linearVelocity[1];
					pointVel1[2] = ((thisState_j->n.angularVelocity[0] * lever1[1] - thisState_j->n.angularVelocity[1] * lever1[0] + 2048) >> 12) + thisState_j->n.linearVelocity[2];
					pointVel0[0] -= pointVel1[0];
					pointVel0[1] -= pointVel1[1];
					pointVel0[2] -= pointVel1[2];

					howHard = pointVel0[0] / 256 * (normal.vx / 32)
						+ pointVel0[1] / 256 * (normal.vy / 32)
						+ pointVel0[2] / 256 * (normal.vz / 32);

					if (howHard > 0)
					{
						CarHitByPlayer(c0->id, c1->id, howHard);
						if (RKstep == 0)	/* [A] */
						{
							ReportCarnageCarHit(c0, &lever0, howHard);
							ReportCarnageCarHit(c1, &lever1, howHard);
						}
						if (c0->id != 23 || c1->id != 23)
						{
							if ((carnage_flags == 0 || c0->id != 0)	/* [A] */
								&& DamageCar3D(c0, &lever0, howHard >> 1, c1) != 0)
								c0->needsDenting = 1;
							if ((carnage_flags == 0 || c1->id != 0)	/* [A] */
								&& DamageCar3D(c1, &lever1, howHard >> 1, c0) != 0)
								c1->needsDenting = 1;
						}
						if (howHard >= 10241)
						{
							velocity.vx = c0->st.n.linearVelocity[0] >> 12;
							velocity.vy = -17;
							velocity.vz = c0->st.n.linearVelocity[2] >> 12;
							collisionpoint.vy = -collisionpoint.vy;
							if (c0->id == 0 || c1->id == 0)
							{
								if (gDoInterview != 0)
									gCarCarCollision = 1;
								Setup_Sparks(&collisionpoint, &velocity, 6, 0);
								SetPadVibration(1);
							}
							if (howHard >= 13654)
							{
								Setup_Debris(&collisionpoint, &velocity, 3, 4);
								Setup_Debris(&collisionpoint, &velocity, 6, (c0->id + 1) << 16);
								Setup_Debris(&collisionpoint, &velocity, 2, 0x10000);
								Start3DSoundVolPitch(2, 0, 0, collisionpoint.vx, -collisionpoint.vy, collisionpoint.vz, 9000, 4096);
							}
						}
					}

					/* the impulse is applied even when the cars move apart */
					strikeVel = 49152 * depth + 9 * howHard / 4;
					if (strikeVel > 614400)
						strikeVel = 614400;
					normal.vx = ((normal.vx >> 3) * (strikeVel >> 3)) >> 6;
					normal.vy = ((normal.vy >> 3) * (strikeVel >> 3)) >> 6;
					normal.vz = ((normal.vz >> 3) * (strikeVel >> 3)) >> 6;

					/* in a chase replay cars 23 and 24 do not get pushed by the others */
					c0NotInfiniteMass = 1;
					c1NotInfiniteMass = 1;
					if (ReplayMode == 3 || ReplayMode == 6)
					{
						if ((unsigned char)c1->id >= 23)
							c1NotInfiniteMass = 0;
						if ((unsigned char)c0->id >= 23)
							c0NotInfiniteMass = 0;
					}

					/* [A] psx-pc: the Freight Train of the Carnage game */
					twist = 55;
					if (carnage_flags != 0 && (c0->id == 0 || c1->id == 0))
					{
						twist >>= 1;
						if (c0->id == 0)
							c0NotInfiniteMass = 0;
						else
							c1NotInfiniteMass = 0;
					}

					if (c0NotInfiniteMass != 0)
					{
						/* a 4WD car hitting a normal one takes less of the push */
						if (c0->fourWheelDrive == 1 && c1->fourWheelDrive != 1 && c1->id != 0)
						{
							impulse.vx = normal.vx * (7 - gDifficulty) / 8;
							impulse.vy = normal.vy * (7 - gDifficulty) / 8;
							impulse.vz = normal.vz * (7 - gDifficulty) / 8;
						}
						else
						{
							impulse.vx = normal.vx;
							impulse.vy = normal.vy;
							impulse.vz = normal.vz;
						}
						thisDelta->n.linearVelocity[0] -= impulse.vx;
						thisDelta->n.linearVelocity[1] -= impulse.vy;
						thisDelta->n.linearVelocity[2] -= impulse.vz;
						torque[0] = twist * ((impulse.vy * lever0[2] - impulse.vz * lever0[1] + 2048) >> 12);
						torque[1] = twist * ((impulse.vz * lever0[0] - impulse.vx * lever0[2] + 2048) >> 12);
						torque[2] = twist * ((impulse.vx * lever0[1] - impulse.vy * lever0[0] + 2048) >> 12);
						thisDelta->n.angularVelocity[0] += torque[0];
						thisDelta->n.angularVelocity[1] += torque[1];
						thisDelta->n.angularVelocity[2] += torque[2];
					}

					if (c1NotInfiniteMass != 0)
					{
						if (c0->fourWheelDrive != 1 && c1->fourWheelDrive == 1 && c0->id != 0)
						{
							impulse.vx = normal.vx * (7 - gDifficulty) / 8;
							impulse.vy = normal.vy * (7 - gDifficulty) / 8;
							impulse.vz = normal.vz * (7 - gDifficulty) / 8;
						}
						else
						{
							impulse.vx = normal.vx;
							impulse.vy = normal.vy;
							impulse.vz = normal.vz;
						}
						delta_j->n.linearVelocity[0] += impulse.vx;
						delta_j->n.linearVelocity[1] += impulse.vy;
						delta_j->n.linearVelocity[2] += impulse.vz;
						torque[0] = twist * ((lever1[1] * impulse.vz - lever1[2] * impulse.vy + 2048) >> 12);
						torque[1] = twist * ((lever1[2] * impulse.vx - lever1[0] * impulse.vz + 2048) >> 12);
						torque[2] = twist * ((lever1[0] * impulse.vy - lever1[1] * impulse.vx + 2048) >> 12);
						delta_j->n.angularVelocity[0] += torque[0];
						delta_j->n.angularVelocity[1] += torque[1];
						delta_j->n.angularVelocity[2] += torque[2];
					}
				}
			}

			for (n = 0; n < num_active_cars; n++)
			{
				cp = active_car_list[n];
				if (cp->mayBeColliding == 0)
					continue;

				if (RKstep == 0)
				{
					for (k = 12; k >= 0; k--)
						tp[n].v[k] = cp->st.v[k] + (d0[n].v[k] >> 2);
					UpdateCarFromState(cp, &tp[n]);
				}
				else
				{
					for (k = 12; k >= 0; k--)
						cp->st.v[k] += (d0[n].v[k] + d1[n].v[k]) >> 3;
					UpdateCarFromState(cp, &cp->st);
				}
			}
		}
	}

	for (i = 0; i < num_active_cars; i++)
	{
		cp = active_car_list[i];
		if (cp->needsDenting != 0 && ((CameraCnt + i) & 3) == 0)
		{
			DentCar(cp->id);
			cp->needsDenting = 0;
		}
		cp->direction = ratan2(cp->where.m[0][2], cp->where.m[2][2]);
		cp->location.vx = cp->where.t[0];
		cp->location.vy = cp->where.t[1];
		cp->location.vz = cp->where.t[2];
		cp->velocity.vx = (cp->st.n.linearVelocity[0] + 2048) >> 12;
		cp->velocity.vy = (cp->st.n.linearVelocity[1] + 2048) >> 12;
		cp->velocity.vz = (cp->st.n.linearVelocity[2] + 2048) >> 12;
		SetShadowPoints(cp);
	}
}

// [0x1d3ec] [D]
void SetShadowPoints(CAR_DATA *c0)
{
	int i;
	SVECTOR local;
	IVECTOR pos;
	IVECTOR normal;
	IVECTOR out;

	ISetRotMatrix(&c0->where);
	ISetTransVector(c0->where.t[0], c0->where.t[1], c0->where.t[2]);
	for (i = 0; i < 4; i++)
	{
		local = ShadowPoints[i];
		if (gCheatFlags.MiniCars != 0)
		{
			local.vx >>= 2;
			local.vy >>= 2;
			local.vz >>= 2;
		}
		IRotTrans(&local, &pos);
		hSubShad = 0;
		FindSurface(&pos, &normal, &out, c0->id);
		c0->shadowPoints[i].vx = out.vx;
		c0->shadowPoints[i].vy = out.vy;
		c0->shadowPoints[i].vz = out.vz;
		c0->shadowPoints[i].vy &= 0xFFFFFFFE;
		if (hSubShad != 0)
			c0->shadowPoints[i].vy |= 1;
	}
}

// [0x1d590] [D]
void CalcCarRotation(CAR_DATA *car)
{
	int length;

	length = ISquareRoot0(car->where.m[1][0] * car->where.m[1][0]
		+ car->where.m[1][1] * car->where.m[1][1]);
	car->rotation.vx = ratan2(-car->where.m[1][2], length);
	car->rotation.vy = car->direction;
	car->rotation.vz = ratan2(car->where.m[1][0], car->where.m[1][1]);
}

// [0x1d608] [D]
void StepCarPhysics(CAR_DATA *cp, int phys)
{
	cp->phys = phys != 0;
	active_car_list[num_active_cars] = cp;
	num_active_cars++;
}

// [0x1d648] [D]
void StepCars(void)
{
	int i;

	for (i = 0; i < num_active_cars; i++)
		StepOneCar(active_car_list[i], active_car_list[i]->phys == 1);
	for (i = 0; i < num_active_cars; i++)
		ControlCarRevs(active_car_list[i]);
}

// [0x1d6e4] [D]
// NOTE: two passes. The body: the 12 ShadowPoints (4 when upright) pushed out of the ground with
// a friction-limited reaction. The wheels: suspension, side friction (front/rear FS from thrust,
// handbrake, wheelspin, grass, training and 4WD) and thrust. The result goes to cp->acc/aacc
// through ConvertTorqueToAngularAcceleration.
void StepOneCar(CAR_DATA *cp, int phys)
{
	CAR_LOCALS cl;
	IVECTOR pointPos;
	IVECTOR wheelSurfacePoint;
	IVECTOR surfacePoint;
	IVECTOR surfaceNormal;
	LONGVECTOR deepestLever;
	LONGVECTOR reaction;
	IVECTOR ispeed;
	IVECTOR debrisSpeed;
	CAR_COSMETICS *car_cos;
	WHEEL *wh;
	int friction_coef;
	int frontvel;
	int rearvel;
	int frictionScale;
	int cdx;
	int cdz;
	int sdx;
	int sdz;
	int dampX;
	int dampY;
	int dampZ;
	int i;
	int k;
	int count;
	int lift;
	int a;
	int b;
	int speed;
	int lever_dot_n;
	int pointVel;
	int displacementsquared;
	int denom;
	int strikeVel;
	int limit;
	int loss;
	int frontFS;
	int rearFS;
	int autobrake;
	int factor;
	int oldCompression;
	int newCompression;
	int susForce;
	int lfx;
	int lfz;
	int rawSidevel;
	int slidevel;
	int sidevel;
	int sideForce;
	int steer;
	int thrustX;
	int thrustZ;
	int forceX;
	int forceY;
	int forceZ;
	int tilt;
	int angle_scale;
	int lift_force;
	int wheelSpeed;

	cl.extraangulardamping = 0;
	if (cp == car_data)
		car_cos = &car_cosmetics[0];
	else
		car_cos = &car_cosmetics[cp->model];

	/* the position keeps its 4 fraction bits but follows where.t */
	for (i = 2; i >= 0; i--)
	{
		cp->st.n.fposition[i] = (cp->st.n.fposition[i] & 0xF) + cp->where.t[i] * 16;
		cl.vel[i] = cp->st.n.linearVelocity[i];
		cl.where[i] = cp->where.t[i];
		cl.avel[i] = cp->st.n.angularVelocity[i];
		cl.aacc[i] = cp->aacc[i];
	}

	cl.acc[0] = 0;
	cl.acc[1] = gCheatFlags.LowGravity != 0 ? -2730 : -10922;
	cl.acc[2] = 0;

	a = ABS((cl.vel[0] + 2048) >> 12);
	b = ABS((cl.vel[2] + 2048) >> 12);
	if (a < b)
		speed = b + a / 2;
	else
		speed = a + b / 2;
	cp->speed = speed;

	ISetRotMatrix(&cp->where);
	ISetTransVector(cl.where[0], cl.where[1], cl.where[2]);

	/* the body: push the shadow points out of the ground */
	lift = 0;
	count = cp->where.m[1][1] >= 2049 ? 4 : 12;
	for (k = count - 1; k >= 0; k--)
	{
		IRotTrans(&ShadowPoints[k], &pointPos);
		deepestLever[0] = pointPos.vx - cl.where[0];
		deepestLever[1] = pointPos.vy - cl.where[1];
		deepestLever[2] = pointPos.vz - cl.where[2];
		FindSurface(&pointPos, &surfaceNormal, &surfacePoint, cp->id);
		if (k < 4)
		{
			cp->shadowPoints[k].vx = surfacePoint.vx;
			cp->shadowPoints[k].vy = surfacePoint.vy;
			cp->shadowPoints[k].vz = surfacePoint.vz;
		}

		if (surfacePoint.vy - pointPos.vy <= 0)
			continue;

		if (lift < surfacePoint.vy - pointPos.vy)
			lift = surfacePoint.vy - pointPos.vy;

		/* the velocity of the point */
		wheelSurfacePoint.vx = ((cl.avel[1] * deepestLever[2] - cl.avel[2] * deepestLever[1] + 2048) >> 12) + cl.vel[0];
		wheelSurfacePoint.vy = ((cl.avel[2] * deepestLever[0] - cl.avel[0] * deepestLever[2] + 2048) >> 12) + cl.vel[1];
		wheelSurfacePoint.vz = ((cl.avel[0] * deepestLever[1] - cl.avel[1] * deepestLever[0] + 2048) >> 12) + cl.vel[2];

		lever_dot_n = (deepestLever[0] * surfaceNormal.vx + deepestLever[1] * surfaceNormal.vy
			+ deepestLever[2] * surfaceNormal.vz + 2048) >> 12;
		pointVel = (wheelSurfacePoint.vx * surfaceNormal.vx + wheelSurfacePoint.vy * surfaceNormal.vy
			+ wheelSurfacePoint.vz * surfaceNormal.vz + 2048) >> 12;
		displacementsquared = deepestLever[0] * deepestLever[0] + deepestLever[1] * deepestLever[1]
			+ deepestLever[2] * deepestLever[2] - lever_dot_n * lever_dot_n;
		denom = ((110 * displacementsquared + 2048) >> 12) + 4096;
		strikeVel = -2048 * (pointVel / denom);

		/* along the normal by strikeVel, minus the point velocity limited by frictionLimit */
		for (i = 2; i >= 0; i--)
		{
			limit = frictionLimit[i];
			loss = 96 * (&wheelSurfacePoint.vx)[i];
			if (loss > limit)
				loss = limit;
			else if (loss < -limit)
				loss = -limit;
			reaction[i] = (strikeVel * (&surfaceNormal.vx)[i] - loss + 2048) >> 12;
		}

		if (strikeVel >= 20001)
		{
			impulse = strikeVel;
			if (gNight == 1)
			{
				ispeed = sparkVelocity;
				Setup_Sparks(&surfacePoint, &ispeed, 15, 1);
			}
			else
			{
				debrisSpeed = debrisVelocity;
				Setup_Debris(&surfacePoint, &debrisSpeed, 10, 0);
			}
			if (cp == car_data && strikeVel >= 30001)
				Start3DSoundVolPitch(2, 0, 0, surfacePoint.vx, -surfacePoint.vy, surfacePoint.vz, 9000, 4096);
		}

		cl.aacc[2] -= (deepestLever[1] * reaction[0] + 2048) >> 12;
		cl.aacc[1] += (deepestLever[2] * reaction[0] + 2048) >> 12;
		cl.acc[0] += reaction[0];
		cl.aacc[0] -= (deepestLever[2] * reaction[1] + 2048) >> 12;
		cl.aacc[2] += (deepestLever[0] * reaction[1] + 2048) >> 12;
		cl.acc[1] += reaction[1];
		cl.aacc[1] -= (deepestLever[0] * reaction[2] + 2048) >> 12;
		cl.aacc[0] += (deepestLever[1] * reaction[2] + 2048) >> 12;
		cl.acc[2] += reaction[2];
	}

	if (lift != 0)
	{
		cl.where[1] += lift;
		cp->location.vy += lift;
		cp->st.n.fposition[1] += 16 * lift;
		ISetTransVector(cl.where[0], cl.where[1], cl.where[2]);
		cl.extraangulardamping = 1;
		if (lift >= 121)
			cp->st.n.linearVelocity[1] = 0;
	}

	/* GameLevel 5: a floor at y -300 in one area */
	if (GameLevel == 5 && cl.where[2] < -445050 && cl.where[0] > -96450 && cl.where[0] <= 178949
		&& cl.where[1] >= -299)
	{
		cl.where[1] = -300;
		cp->st.n.fposition[1] = -4800;
		cp->location.vy = -300;
		ISetTransVector(cl.where[0], cl.where[1], cl.where[2]);
		cl.extraangulardamping = 1;
		if (cp->st.n.linearVelocity[1] > 0)
			cp->st.n.linearVelocity[1] = -cp->st.n.linearVelocity[1];
	}

	if (speed < 32)
		frictionScale = 3696 - 72 * speed;
	else
		frictionScale = 1424 - speed;

	cdx = RSIN(cp->direction);
	cdz = RCOS(cp->direction);
	sdx = RSIN(cp->direction + cp->wheel_angle);
	sdz = RCOS(cp->direction + cp->wheel_angle);
	dampX = -12 * cl.vel[0];
	dampY = -12 * cl.vel[1];
	dampZ = -12 * cl.vel[2];
	if (frictionScale >= 3301)
		frictionScale = 3300;

	/* the front share of the side friction; the rear gets 1920 minus it */
	if (cp->thrust < 0)
		frontFS = 1453;
	else if (cp->thrust > 0)
		frontFS = 820;
	else
		frontFS = 937;

	if ((GameType != GT_DIRTTRACK && cp->id == 23 || gTrainingMode != 0)
		&& cp->wheelspin == 0 && (cp->id == 0 || cp->id == 23) && cp->autobrake > 0
		&& cp->wheel_speed > 0)
	{
		if (gTrainingMode == 2)
		{
			frontFS += 600;
		}
		else
		{
			autobrake = cp->autobrake;
			if (autobrake >= 14)
				autobrake = 13;
			frontFS += 45 * autobrake;
		}
	}

	if (cp->thrust < 0 && cp->wheel_speed > 61440 && phys != 0)
	{
		cp->wheel[3].locked = 1;
		cp->wheel[2].locked = 1;
		cp->wheel[1].locked = 1;
		cp->wheel[0].locked = 1;
	}
	else
	{
		cp->wheel[3].locked = 0;
		cp->wheel[2].locked = 0;
		cp->wheel[1].locked = 0;
		cp->wheel[0].locked = 0;
	}

	if (cp->handbrake != 0)
	{
		if (cp->thrust >= 0)
			cp->thrust = 0;
		if (cp->wheel_speed <= 0)
			frontFS -= 375;
		else
			frontFS += 656;
		cp->wheel[1].locked = 1;
		cp->wheel[3].locked = 1;
		cp->wheelspin = 0;
	}
	else if (cp->wheelspin != 0)
	{
		frontFS += 600;
	}
	if (cp->wheel_speed < 0 && cp->thrust >= 0 && cp->handbrake == 0)
		frontFS -= 400;
	rearFS = 1920 - frontFS;
	if (cp->wheelspin != 0)
		cp->thrust = 7000;

	if (cp->thrust < 0 && cp->wheel_speed > 61440 && phys != 0)
	{
		frontFS = 10 * frontFS / 8;
		rearFS = 10 * rearFS / 8;
	}
	else if (gTrainingMode >= 2)
	{
		if (phys != 0 && cp->wheel[0].onGrass != 0)
		{
			frontFS = 36 * frontFS / 32;
			if (cp->analog_steer != 0)
				rearFS = 34 * rearFS / 32;
		}
	}
	else
	{
		frontFS = (cp->wheel[0].onGrass != 0 ? 39 : 35) * frontFS / 32;
	}

	factor = 0;
	if (cp->fourWheelDrive == 1)
	{
		if (gDifficulty == 1)
			factor = 55;
		else if (gDifficulty != 0)
			factor = 68;
		else
			factor = 45;
	}
	else if (cp->id != 0 && cp->id != 23)
	{
		factor = 29;
	}
	if (factor != 0)
	{
		frontFS = factor * frontFS / 32;
		rearFS = factor * rearFS / 32;
	}

	/* the wheels: 0 front left, 1 rear left, 2 front right, 3 rear right */
	frontvel = 0;
	rearvel = 0;
	cp->analog_steer = 0;
	for (i = 3; i >= 0; i--)
	{
		wh = &cp->wheel[i];
		IRotTrans(&car_cos->wheelDisp[i], &pointPos);
		/* surfacePoint takes the normal here, wheelSurfacePoint the ground point */
		friction_coef = (FindSurface(&pointPos, (IVECTOR *)&surfacePoint, &wheelSurfacePoint, cp->id) * (32400 - wetness)) >> 15;

		if (cp == car_data)
		{
			if (wheelSurfacePoint.vy - wheelheight[i] >= 13)
				Start3DSoundVolPitch(-1, 0, 11, wheelSurfacePoint.vx, wheelSurfacePoint.vy, wheelSurfacePoint.vz,
					cameraview != 2 ? -7000 : 0, 400);
			wheelheight[i] = wheelSurfacePoint.vy;
		}

		wh->onGrass = localOnGrass;
		oldCompression = wh->susCompression;
		newCompression = wheelSurfacePoint.vy - (pointPos.vy - 20);
		if (newCompression < 0)
			newCompression = 0;
		if (cp->id == 0)
		{
			if (newCompression >= 121)
				SetPadVibration(2);
			else if (newCompression >= 49)
				SetPadVibration(3);
		}
		if (newCompression >= 61)
			newCompression = 60;
		if (newCompression == 0 && oldCompression == 0)
		{
			wh->susCompression = 0;
			continue;
		}

		/* pointPos becomes the lever, surfaceNormal the velocity of the wheel */
		pointPos.vx -= cl.where[0];
		pointPos.vy -= cl.where[1];
		pointPos.vz -= cl.where[2];
		surfaceNormal.vx = ((cl.avel[1] * pointPos.vz - cl.avel[2] * pointPos.vy + 2048) >> 12) + cl.vel[0];
		surfaceNormal.vy = ((cl.avel[2] * pointPos.vx - cl.avel[0] * pointPos.vz + 2048) >> 12) + cl.vel[1];
		surfaceNormal.vz = ((cl.avel[0] * pointPos.vy - cl.avel[1] * pointPos.vx + 2048) >> 12) + cl.vel[2];
		thrustX = 0;
		thrustZ = 0;
		susForce = 230 * newCompression - 100 * oldCompression;

		/* the direction the wheel rolls in: the car (rear), the steering (front) or the
		   motion itself when locked */
		if (wh->locked != 0)
		{
			k = ratan2(surfaceNormal.vx / 64, surfaceNormal.vz / 64);
			lfx = RSIN(k);
			lfz = RCOS(k);
		}
		else if ((i & 1) != 0)
		{
			lfx = cdz;
			lfz = -cdx;
		}
		else
		{
			lfx = sdz;
			lfz = -sdx;
		}

		rawSidevel = surfaceNormal.vx / 64 * (lfx / 64) + surfaceNormal.vz / 64 * (lfz / 64);
		slidevel = ABS(frictionScale / 64 * (rawSidevel / 64));
		if (rawSidevel > 72000)
			sidevel = 18000;
		else if (rawSidevel < -72000)
			sidevel = -18000;
		else
		{
			sidevel = (frictionScale * rawSidevel + 2048) >> 12;
			if (sidevel >= 18001)
				sidevel = 18000;
			else if (sidevel < -18000)
				sidevel = -18000;
		}

		if ((i & 1) != 0)
		{
			if (wh->locked != 0)
			{
				sideForce = (frontFS * sidevel + 0x2000) >> 14;
			}
			else
			{
				sideForce = (rearFS * sidevel + 2048) >> 12;
				if ((cp->id == 0 || cp->id == 23) && sideForce * cp->wheel_angle > 0)
				{
					cp->autobrake = -1;
					cp->analog_steer = 0;
				}
				thrustX = (-lfz * cp->thrust + 2048) >> 12;
				thrustZ = (lfx * cp->thrust + 2048) >> 12;
			}
			if (rearvel < slidevel)
				rearvel = slidevel;
		}
		else
		{
			sideForce = (frontFS * sidevel + 2048) >> 12;
			if (wh->locked != 0)
			{
				sideForce = (((frontFS * sidevel + 2048) >> 13) + sideForce) >> 1;
				steer = (((-sideForce * lfx + 2048) >> 12) * sdz - ((-sideForce * lfz + 2048) >> 12) * sdx + 1024) >> 11;
				thrustX = (steer * sdz + 2048) >> 12;
				thrustZ = (-steer * sdx + 2048) >> 12;
			}
			else if (cp->fourWheelDrive == 1)
			{
				thrustX = (sdx * cp->thrust + 2048) >> 12;
				thrustZ = (sdz * cp->thrust + 2048) >> 12;
			}
			if (frontvel < slidevel)
				frontvel = slidevel;
		}

		forceZ = ((thrustZ + ((susForce * surfacePoint.vz - sideForce * lfz + dampZ + 2048) >> 12)) * (friction_coef + 500)) >> 12;
		forceY = (susForce * surfacePoint.vy + dampY + 2048) >> 12;
		forceX = ((thrustX + ((susForce * surfacePoint.vx - sideForce * lfx + dampX + 2048) >> 12)) * (friction_coef + 500)) >> 12;

		/* less grip when tilted over 60 degrees */
		if (cp->where.m[1][1] < 2048)
		{
			tilt = 4096 - cp->where.m[1][1];
			if (tilt >= 4097)
				angle_scale = 0;
			else
				angle_scale = 4096 - ((tilt * tilt + 2048) >> 12);
			forceX = (forceX * angle_scale + 2048) >> 12;
			forceZ = (forceZ * angle_scale + 2048) >> 12;
		}

		if (cp->fourWheelDrive == 1)
		{
			if (gDifficulty == 2)
				pointPos.vy = 7 * pointPos.vy / 32;
			else
				pointPos.vy = pointPos.vy / 4;
		}
		else
		{
			pointPos.vy = 5 * pointPos.vy / 16;
		}

		if (TriggerBomb == 0 || cp->id != 0)
		{
			cl.aacc[2] -= (pointPos.vy * forceX + 2048) >> 12;
			cl.acc[0] += forceX;
			cl.aacc[1] += (pointPos.vz * forceX + 2048) >> 12;
			cl.aacc[0] -= (pointPos.vz * forceY + 2048) >> 12;
			cl.acc[1] += forceY;
			cl.aacc[2] += (pointPos.vx * forceY + 2048) >> 12;
			cl.aacc[1] -= (pointPos.vx * forceZ + 2048) >> 12;
			cl.acc[2] += forceZ;
			cl.aacc[0] += (pointPos.vy * forceZ + 2048) >> 12;
		}
		else
		{
			/* the bomb lifts the player car by its wheels, the front ones harder */
			lift_force = (i & 1) != 0 ? 0xB000 : 0x23000;
			cl.aacc[0] -= (lift_force * pointPos.vz) >> 12;
			cl.acc[1] += lift_force;
			cl.aacc[2] += (lift_force * pointPos.vx) >> 12;
		}
		wh->susCompression = newCompression;
	}

	if (cp->wheel[1].susCompression == 0 && cp->wheel[3].susCompression == 0)
	{
		/* the rear wheels in the air spin free */
		if (cp->thrust > 0)
			wheelSpeed = 0x1A4000;
		else if (cp->thrust < 0)
			wheelSpeed = -0x130000 | 0x4000;
		else
			wheelSpeed = 0;
	}
	else
	{
		wheelSpeed = cl.vel[0] / 64 * (cdx / 64) + cl.vel[2] / 64 * (cdz / 64);
	}
	cp->wheel_speed = wheelSpeed;
	cp->front_vel = frontvel;
	cp->rear_vel = rearvel;
	ConvertTorqueToAngularAcceleration(cp, &cl);
	cp->mayBeColliding = 0;
}

// [0x1eeb4] [D] [A]
// NOTE: cell data: bits 0-15 the road height (bit 2 shadow under, bits 0-2 kept only in
// training), 16-25 the surface and model of the cell, bit 30 x/z swapped, bit 31 mirrored.
// The model's flags2 bit 14 is grass (a wavy surface), shape_flags bit 7 water.
// NOTE: [A] psx-pc: a cell whose model the level does not have (modelpointers NULL) has no surface,
// as outside the map. The motel (FLAT.LEV, 119 models) has road map cells of model 564 under its
// start position, where the car is placed (InitPlayerCarPosition); the PSX read the pointer left
// there by the city loaded before (none with -motel).
int FindSurface(IVECTOR *pos, IVECTOR *normal, IVECTOR *out, int id)
{
	int mapX;
	int mapZ;
	int a;
	int cellX;
	int cellZ;
	int region;
	unsigned int cellData;
	short roadHeight;
	MODEL *model;
	SURFACEINFO *surface;
	int x;
	int z;
	int localX;
	int numpolys;
	struct SIPOLY *poly;
	int nx;
	int nz;
	int height;

	out->vx = pos->vx;
	mapX = RoadMapUnitXMid + pos->vx;
	out->vz = pos->vz;
	mapZ = RoadMapUnitZMid - (pos->vz - 750);
	if ((unsigned int)(mapX / 1500) >= (unsigned int)RoadMapWidth || (unsigned int)(mapZ / 1500) >= (unsigned int)RoadMapHeight)
	{
		normal->vx = 0;
		normal->vy = 4096;
		normal->vz = 0;
		out->vy = 0;
		return 4096;
	}

	a = mapX / 1500;
	cellX = (a & 0x7F) + ((a & 0xFFFFFF80) >> 4);
	if (cellX >= 120)
		cellX -= 120;
	a = mapZ / 1500;
	cellZ = (a & 0x7F) + ((a & 0xFFFFFF80) >> 4);
	if (cellZ >= 120)
		cellZ -= 120;
	region = 0;
	if (cellX >= 60)
	{
		cellX -= 60;
		region = 1;
	}
	if (cellZ < 60)
	{
		if ((regions_down & 1) != 0)
			region += 2;
	}
	else
	{
		cellZ -= 60;
		if ((regions_down & 1) == 0)
			region += 2;
	}

	cellData = ((unsigned int *)RoadMapInfoRegions[region])[60 * cellZ + cellX];
	roadHeight = cellData;
	if (gDoTraining == 0)
		roadHeight = cellData & 0xFFF8;
	if ((cellData & 4) != 0)
		hSubShad = 1;

	model = modelpointers[(cellData >> 16) & 0x3FF];
	/* [A] a model the level does not have (see the NOTE above): no surface, as outside the map */
	if (model == NULL)
	{
		normal->vx = 0;
		normal->vy = 4096;
		normal->vz = 0;
		out->vy = 0;
		return 4096;
	}
	localOnGrass = (model->flags2 & MODEL_FLAG_GRASS) != 0;
	if (localOnGrass == 0 || id == 0)
	{
		if (localOnGrass != 0)
			gPlayerOnGrass = 1;

		if (id == 0 && (model->shape_flags & SHAPE_FLAG_WATER) != 0 && pos->vy < 220)
		{
			/* the player in water: bob, then sink */
			out->vy = RSIN(gBobIndex) >> 7;
			if (gTimeInWater == 0)
				out->vy -= (100 - gSinkingTimer) / 2;
			normal->vy = 4096;
			normal->vx = 0;
			normal->vz = 0;
			InWater = 1;
			return 4096;
		}
	}
	InWater = 0;

	/* x and z stay the map coordinates when there is no surface */
	x = mapX;
	z = mapZ;
	if (((cellData >> 16) & 0x3FF) >= 0x384)
		surface = 0;
	else
		surface = SurfacePtrs[(cellData >> 16) & 0x3FF];

	if (surface != 0)
	{
		localX = mapX % 1500 - 750;
		if ((cellData & 0x40000000) != 0)
		{
			x = mapZ % 1500 - 750;
			z = localX;
		}
		else
		{
			x = localX;
			z = 750 - mapZ % 1500;
		}
		if ((cellData & 0x80000000) != 0)
		{
			x = -x;
			z = -z;
		}

		poly = (SIPOLY *)(surface + 1);	/* polys[] follows the header */
		for (numpolys = surface->numpolys; numpolys > 0; numpolys--, poly++)
		{
			if (poly->num_vertices == 4 ? IPointInQuad2d(x, z, poly->xz) : IPointInTri2d(x, z, poly->xz))
			{
				nx = poly->normals.a;
				nz = poly->normals.c;
				height = (x * nx + z * nz) / 4096 - poly->normals.d - roadHeight;
				if ((cellData & 0x40000000) != 0)
				{
					nx = poly->normals.c;
					nz = -poly->normals.a;
				}
				if ((cellData & 0x80000000) == 0)
				{
					nx = -nx;
					nz = -nz;
				}
				normal->vx = nx;
				normal->vy = poly->normals.b;
				normal->vz = nz;
				out->vy = height;
				if (localOnGrass != 0)
				{
					/* rcossin_tbl + byte offset */
					out->vy = height + (rcossin_tbl[((8 * (x + z)) & 0x3FF8) >> 1] >> 9);
					return 2048;
				}
				return 4096;
			}
		}
	}

	if (GameLevel == 1 && out->vx > -345000 && out->vx < -328500
		&& out->vz <= 266999 && out->vz > 250500)
		out->vy = -1500;
	else
		out->vy = -roadHeight;
	normal->vx = 0;
	normal->vy = 4096;
	normal->vz = 0;
	if (localOnGrass != 0)
	{
		out->vy += rcossin_tbl[((8 * (x + z)) & 0x3FF8) >> 1] >> 9;
		return 2048;
	}
	return 4096;
}


// [0x1f490] [D]
void ConvertTorqueToAngularAcceleration(CAR_DATA *cp, CAR_LOCALS *cl)
{
	int i;
	int torqueZ;
	int a;

	torqueZ = 440 * ((cp->where.m[0][2] * cl->aacc[0]
		+ cp->where.m[1][2] * cl->aacc[1]
		+ cp->where.m[2][2] * cl->aacc[2] + 2048) >> 12);
	for (i = 2; i >= 0; i--)
	{
		a = 110 * cl->aacc[i] + ((cp->where.m[i][2] * torqueZ - (cl->avel[i] << 7) + 2048) >> 12);
		cl->aacc[i] = a;
		if (cl->extraangulardamping == 1)
			cl->aacc[i] = a - cl->avel[i] / 8;
		cp->aacc[i] = cl->aacc[i];
		cp->acc[i] = cl->acc[i];
	}
}

// [0x1f5b0] [D]
// NOTE: as FindSurface without the normal, water and shadow; GameLevel 2 has no road map.
int MapHeight(IVECTOR *pos)
{
	int mapX;
	int mapZ;
	int a;
	int cellX;
	int cellZ;
	int region;
	unsigned int cellData;
	short roadHeight;
	SURFACEINFO *surface;
	int x;
	int z;
	int numpolys;
	struct SIPOLY *poly;
	int height;

	mapX = RoadMapUnitXMid + pos->vx;
	mapZ = RoadMapUnitZMid - (pos->vz - 750);
	if (GameLevel == 2)
		return 0;
	if ((unsigned int)(mapX / 1500) >= (unsigned int)RoadMapWidth || (unsigned int)(mapZ / 1500) >= (unsigned int)RoadMapHeight)
		return 0;

	a = mapX / 1500;
	cellX = (a & 0x7F) + ((a & 0xFFFFFF80) >> 4);
	if (cellX >= 120)
		cellX -= 120;
	a = mapZ / 1500;
	cellZ = (a & 0x7F) + ((a & 0xFFFFFF80) >> 4);
	if (cellZ >= 120)
		cellZ -= 120;
	region = 0;
	if (cellX >= 60)
	{
		cellX -= 60;
		region = 1;
	}
	if (cellZ < 60)
	{
		if ((regions_down & 1) != 0)
			region += 2;
	}
	else
	{
		cellZ -= 60;
		if ((regions_down & 1) == 0)
			region += 2;
	}

	cellData = ((unsigned int *)RoadMapInfoRegions[region])[60 * cellZ + cellX];
	savemapinfo = &((int *)RoadMapInfoRegions[region])[60 * cellZ + cellX];
	roadHeight = cellData;
	if (gDoTraining == 0)
		roadHeight = cellData & 0xFFF8;

	if (((cellData >> 16) & 0x3FF) >= 0x384)
		surface = 0;
	else
		surface = SurfacePtrs[(cellData >> 16) & 0x3FF];

	if (surface != 0)
	{
		if ((cellData & 0x40000000) != 0)
		{
			x = mapZ % 1500 - 750;
			z = mapX % 1500 - 750;
		}
		else
		{
			x = mapX % 1500 - 750;
			z = 750 - mapZ % 1500;
		}
		if ((cellData & 0x80000000) != 0)
		{
			x = -x;
			z = -z;
		}

		poly = (SIPOLY *)(surface + 1);	/* polys[] follows the header */
		for (numpolys = surface->numpolys; numpolys > 0; numpolys--, poly++)
		{
			if (poly->num_vertices == 4 ? IPointInQuad2d(x, z, poly->xz) : IPointInTri2d(x, z, poly->xz))
			{
				height = (x * poly->normals.a + z * poly->normals.c) / 4096 - poly->normals.d - roadHeight;
				if ((modelpointers[(cellData >> 16) & 0x3FF]->flags2 & MODEL_FLAG_GRASS) != 0)
					height += rcossin_tbl[((8 * (x + z)) & 0x3FF8) >> 1] >> 9;
				return height;
			}
		}
	}

	if (GameLevel == 1 && pos->vx > -345000 && pos->vx < -328500
		&& pos->vz <= 266999 && pos->vz > 250500)
		return -1500;
	return -roadHeight;
}

// [0x1fa1c] [D]
BOOL InitialiseCarHandling(void)
{
	int i;
	LONGVECTOR startPos;
	BOOL result = 0;

	memset(startPos, 0, sizeof(startPos));
	wasOnGround = 1;
	if (ReplayMode != 0)
	{
		gDamageThrustMax = 0;
		dword_97014 = 0;
	}
	else
	{
		gDamageThrustMax = -((rand() & 0x3FF) + 750);
		dword_97014 = (rand() & 0x7FF) + 1500;
	}
	gThrustAdjust = 0;
	gReverseThrustAdjust = 0;
	for (i = 0; i < 25; i++)
	{
		car_data[i].id = i;
		if (i > 0 && i != 23)
		{
			car_data[i].model = 1;
			InitCarPhysics(&car_data[i], &startPos);
		}
		result = i + 1 < 25;
	}
	return result;
}

// [0x1fafc] [D]
// NOTE: bbox is x0 y0 z0 x1 y1 z1 in world units / 16: the car's x/z extent rotated by where
// (half sizes 209 across and 585 along, plus 90), grown by the velocity, and +-2400 in y.
// A pair is tested only when the car with the lower index is the player or an active civilian.
void CheckCarToCarCollisions(void)
{
	int i;
	int j;
	int halfX;
	int halfZ;
	int ax;
	int az;
	int vel;
	CAR_DATA *cp;
	BOUND_BOX *bb;

	if (ReplayMode == 3 || ReplayMode == 6)
		car_data[23].mayBeColliding = 1;
	if (ghost_mode != 0)
		return;

	for (i = 0; i < 25; i++)
	{
		cp = &car_data[i];
		bb = &bbox[i];

		az = 585 * cp->where.m[0][2];
		if (az < 0)
			az = -az;
		ax = 209 * cp->where.m[0][0];
		if (ax < 0)
			ax = -ax;
		halfX = ((az + ax + 2048) >> 12) + 90;

		az = 585 * cp->where.m[2][2];
		if (az < 0)
			az = -az;
		ax = 209 * cp->where.m[2][0];
		if (ax < 0)
			ax = -ax;
		halfZ = ((az + ax + 2048) >> 12) + 90;

		bb->x0 = (cp->where.t[0] - halfX) / 16;
		bb->z0 = (cp->where.t[2] - halfZ) / 16;
		bb->x1 = (cp->where.t[0] + halfX) / 16;
		bb->z1 = (cp->where.t[2] + halfZ) / 16;

		vel = cp->st.n.linearVelocity[0];
		if (vel >= 0)
			bb->x1 += ((vel + 2048) >> 12) / 8;
		else
			bb->x0 += ((vel + 2048) >> 12) / 8;
		vel = cp->st.n.linearVelocity[2];
		if (vel >= 0)
			bb->z1 += ((vel + 2048) >> 12) / 8;
		else
			bb->z0 += ((vel + 2048) >> 12) / 8;

		bb->y0 = (cp->location.vy - 2400) / 16;
		bb->y1 = (cp->location.vy + 2400) / 16;
	}

	for (i = 0; i < 23; i++)
	{
		for (j = i + 1; j < 25; j++)
		{
			if (bbox[j].x0 < bbox[i].x1 && bbox[j].z0 < bbox[i].z1
				&& bbox[i].x0 < bbox[j].x1 && bbox[i].z0 < bbox[j].z1
				&& bbox[j].y0 < bbox[i].y1 && bbox[i].y0 < bbox[j].y1)
			{
				if ((i == 0 || civilian_ai_data[i - 1].ctrlState != 0)
					&& civilian_ai_data[j - 1].ctrlState != 0)
				{
					car_data[i].mayBeColliding = 1;
					car_data[j].mayBeColliding = 1;
				}
			}
		}
	}
	if ((unsigned int)(ReplayMode - 7) < 2)
		car_data[23].mayBeColliding = 0;
}

// [0x1ff24] [D]
void ProcessCarPad(int id, CAR_PAD pad, char PadSteer, char use_analogue)
{
	CAR_PAD newpad;
	CAR_DATA *cp;
	int damage;
	int steer;
	int dx;
	int dz;
	int dist;
	int angle;
	int thrust;
	int speed;
	int wheelAngle;

	newpad = pad;
	cp = &car_data[id];
	if (id == 0)
	{
		if (gPlayerCopCar == 0)
			gPlayerSirenOn = (pad & CAR_PAD_HORN) != 0;
		else if ((cp->last_pad & CAR_PAD_HORN) == 0 && (pad & CAR_PAD_HORN) != 0)
			gPlayerSirenOn ^= 8;
	}

	/* engine damage above 10000 takes up to gDamageThrustMax off the thrust */
	if (GameType == 22 || id != 0 || gEngineDamage < 10001)
	{
		gThrustAdjust = 0;
		gReverseThrustAdjust = 0;
	}
	else
	{
		damage = gEngineDamage - 10000;
		if (damage >= 10001)
			damage = 10000;
		gThrustAdjust = gDamageThrustMax * damage / 10000;
		gReverseThrustAdjust = gDamageThrustMax * damage / 10000;
	}

	if (cp->autobrake >= 91)
		cp->autobrake = 90;
	if ((pad & CAR_PAD_HANDBRAKE) != 0)
	{
		cp->handbrake = 1;
	}
	else
	{
		cp->handbrake = 0;
		cp->wheelspin = (pad & CAR_PAD_WHEELSPIN) != 0;
		if (cp->wheelspin != 0 && cp->wheel_speed > 0xA2000)
		{
			cp->wheelspin = 0;
			newpad = pad | CAR_PAD_ACCEL;
		}
	}

	if (use_analogue != 0)
	{
		/* PadSteer^3 / 3600 (fast) or / 6400 */
		if ((newpad & CAR_PAD_FASTSTEER) != 0)
			steer = PadSteer * (PadSteer * PadSteer / 60) / 60;
		else
			steer = PadSteer * (PadSteer * PadSteer / 80) / 80;
		cp->wheel_angle = steer & 0xFFFFFFFC;
		if ((unsigned int)(steer + 270) < 0x21D)
			cp->autobrake = 0;
		else
			cp->autobrake++;
	}
	else
	{
		if ((newpad & CAR_PAD_FASTSTEER) != 0)
		{
			if ((newpad & CAR_PAD_RIGHT) != 0)
			{
				cp->wheel_angle += 64;
				if (cp->wheel_angle >= 512)
					cp->wheel_angle = 511;
			}
			if ((newpad & CAR_PAD_LEFT) != 0)
			{
				cp->wheel_angle -= 64;
				if (cp->wheel_angle < -511)
					cp->wheel_angle = -511;
			}
		}
		else
		{
			if ((newpad & CAR_PAD_RIGHT) != 0)
			{
				cp->wheel_angle += 32;
				if (cp->wheel_angle >= 353)
					cp->wheel_angle = 352;
			}
			if ((newpad & CAR_PAD_LEFT) != 0)
			{
				cp->wheel_angle -= 32;
				if (cp->wheel_angle < -352)
					cp->wheel_angle = -352;
			}
		}
		if ((newpad & (CAR_PAD_RIGHT | CAR_PAD_LEFT)) != 0)
			cp->autobrake++;
		else
			cp->autobrake = 0;
	}

	/* centre the wheels when no direction is held */
	if ((newpad & (CAR_PAD_RIGHT | CAR_PAD_LEFT)) == 0)
	{
		wheelAngle = cp->wheel_angle;
		if (wheelAngle < -64)
			cp->wheel_angle = wheelAngle + 64;
		else if (wheelAngle < 65)
			cp->wheel_angle = 0;
		else
			cp->wheel_angle = wheelAngle - 64;
	}

	if (gTimeInWater == 0 || (newpad & (CAR_PAD_BRAKE | CAR_PAD_ACCEL)) == 0)
	{
		cp->thrust = 0;
	}
	else if ((newpad & CAR_PAD_BRAKE) != 0)
	{
		speed = (cp->wheel_speed + 2048) >> 12;
		if (-speed < 23)
			cp->thrust = -7000;
		else
			cp->thrust = (-7000 * (speed + 278)) >> 8;
		if (id == 0)
			cp->thrust += gReverseThrustAdjust;
	}
	else
	{
		thrust = 7200;
		if (id == 23 && (ReplayMode == 3 || ReplayMode == 6))
			thrust = 7000;
		cp->thrust = thrust;

		/* a mission replay: the player car keeps up with car 23 */
		if (gMissionReplaying != 0 && id == 0)
		{
			dx = car_data[0].location.vx - car_data[23].location.vx;
			dz = car_data[0].location.vz - car_data[23].location.vz;
			dist = (dx >> 10) * (dx >> 10) + (dz >> 10) * (dz >> 10);
			angle = (((unsigned short)car_data[0].direction - ratan2(dx, dz) + 2048) & 0xFFF) - 2048;
			if (dist >= 31)
				cp->thrust = 8000;
			else if (dist >= 10)
				cp->thrust = 7400;
			else
				cp->thrust = 6700;
			if ((unsigned int)(angle + 799) < 0x63F)
				cp->thrust = 6000;
		}

		if (id == 0 || id == 23)
		{
			/* changing gear: thrust 1, or 0 for car 23 off the dirt track, in missions 127 and
			   170..179 and in training */
			if (cp->changingGear != 0)
			{
				thrust = 0;
				if ((cp->id != 23 || GameType == GT_DIRTTRACK) && mission.id != 127
					&& (unsigned int)(mission.id - 170) >= 0xA && gDoTraining == 0)
					thrust = 1;
				cp->thrust = thrust;
			}
			cp->thrust += gThrustAdjust;
		}
	}

	if (id == 0 && gPlayerCarModelType == 3 && GameLevel == 0)
		cp->thrust = (19 * cp->thrust + 8) >> 4;
	cp->last_pad = newpad;
}

// [0x2054c] [D] [A]
// NOTE: [A] psx-pc: also lays the PC tyre tracks of all 4 wheels (PcTyreTracks_Update, drawing
// data only, the step is unchanged).
void CheckCarEffects(int id)
{
	int onGround;
	char skid;
	CAR_DATA *cp;
	int frontVel;
	int count;
	int sample;
	int rearVel;
	int absVel;
	int state;

	onGround = 0;
	skid = 0;
	cp = &car_data[id];
	frontVel = cp->front_vel;
	jump_debris(cp);
	count = 0;
	if (id != 0)
		return;
	for (count = 0; count < 4; count++)
	{
		if (cp->wheel[count].susCompression != 0)
			onGround = 1;
	}
	sample = 0;
	if (onGround != 0)
	{
		rearVel = cp->rear_vel;
		if (rearVel < 0)
			rearVel = -rearVel;
		if (cp->wheelspin != 0 || rearVel >= 16001)
		{
			skid = 1;
			rear_only = 1;
			sample = 13000;
			if (cp->wheelspin == 0)
			{
				absVel = cp->rear_vel < 0 ? -cp->rear_vel : cp->rear_vel;
				sample = (absVel - 16000) / 2 + 1;
			}
		}
	}
	absVel = frontVel < 0 ? -frontVel : frontVel;
	if (absVel >= 16001)
	{
		rear_only = 0;
		skid = 1;
	}
	if (sample == 0 || (cp->wheel[1].onGrass != 0 && cp->wheel[3].onGrass != 0)
		|| gRainCount != 0 || gSnowCount != 0)
	{
		SetChannelVolume(3, -10000);
	}
	else
	{
		if (sample >= 13001)
			sample = 13000;
		SetChannelPosition3(3, &car_data[0].location, &car_data[0].velocity.vx, sample - 10000, 4096);
	}
	gPlayerOnGrass = 0;
	GetTyreTrackPositions(0);
	state = -1;
	if (skid != 0)
	{
		continuous_track = last_track_state[0] == rear_only;
		AddTyreTrack(0);
		AddTyreTrack(1);
		state = rear_only;
	}
	last_track_state[0] = state;
	SetTyreTrackOldPositions(0);
	PcTyreTracks_Update(0, 0);
}

// [0x20780] [D] [A]
// NOTE: [A] psx-pc: also lays the PC tyre tracks of all 4 wheels (PcTyreTracks_Update, drawing
// data only, the step is unchanged).
void CheckOtherCarEffects(int id)
{
	CAR_DATA *cp;
	int frontVel;
	int absVel;
	int trackState;

	cp = &car_data[id];
	frontVel = cp->front_vel;
	GetTyreTrackPositions(id);
	absVel = frontVel < 0 ? -frontVel : frontVel;
	trackState = -1;
	if (cp->wheelspin != 0 || absVel >= 16001)
	{
		continuous_track = last_track_state[1] == rear_only;
		AddTyreTrack(2);
		AddTyreTrack(3);
		trackState = rear_only;
	}
	last_track_state[1] = trackState;
	SetTyreTrackOldPositions(2);
	PcTyreTracks_Update(1, id);
}

// [0x20844] [D]
void jump_debris(CAR_DATA *cp)
{
	int count;
	IVECTOR position;
	IVECTOR velocity;

	for (count = 0; count < 4; count++)
	{
		if (cp->wheel[count].susCompression != 0)
		{
			DebrisTimer = 0;
			wasOnGround = 1;
			return;
		}
	}
	if (wasOnGround != 0)
	{
		DebrisTimer = 80;
		wasOnGround = 0;
		if (GameLevel != 6)
			nose_down(cp);
	}
	if (DebrisTimer != 0)
	{
		DebrisTimer--;
		if (DebrisTimer < 0x4B)
		{
			memset(&velocity, 0, sizeof(velocity));
			velocity.vx = cp->location.vx + (rand() & 0x1FF) - 256;
			velocity.vy = 200 - cp->location.vy;
			velocity.vz = cp->location.vz + (rand() & 0x1FF) - 256;
			position = velocity;
			memset(&velocity, 0, sizeof(velocity));
			Setup_Debris(&position, &velocity, 5, 11);
		}
	}
}

// [0x20998] [D]
void nose_down(CAR_DATA *cp)
{
	int nx;
	int ny;
	int nz;

	nx = cp->where.m[0][0];
	ny = cp->where.m[1][0];
	nz = cp->where.m[2][0];
	cp->st.v[10] += 50 * nx;
	cp->st.v[11] += 50 * ny;
	cp->st.v[12] += 50 * nz;
}

// [0x20a64] [D]
void InitPingedCar(CAR_DATA *car)
{
	int height;

	if (gDoTraining != 0)
		height = MapHeight(&car->location) + 163;
	else
		height = MapHeight(&car->location) - car_cosmetics[car->model].wheelDisp[0].vy - (car->model == 0);
	car->location.vy = height;
}

// [0x525b8] [D]
int GetLevelCarCosmeticsBase(void)
{
	switch (GameLevel)
	{
	case 1: return 8;
	case 2: return 16;
	case 3: return 24;
	case 5: return 32;
	case 7: return 40;
	default: return 0;
	}
}
