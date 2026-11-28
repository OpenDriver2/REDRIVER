#include "driver.h"
/* IDA folder: GAME\HANDLING.C, addresses 0x1B380-0x5283C.
   Driver 1 PSX - car physics, surface mapping, input and car effects.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: no shared game-struct header may be edited here; these are file-local
   layouts with the verified IDA sizes/offsets (CAR_DATA 0x18C,
   RigidBodyState 52, CAR_COSMETICS 100, CAR_LOCALS 80).
   See psx/agents_game1/report.md. */







#define GT_DIRTTRACK 22


/* NOTE: only the mission id (0x100) is used here. */
/* Data in address order. Globals owned by the handling subsystem are defined
   here; the rest are extern with the IDA address in the comment. */
int hSubShad = 0;						/* 0x96ff8 */
int localOnGrass = 0;					/* 0x96ffc */
int gCheckPlayerScenary;				/* 0x97000 */
int gThrustAdjust;						/* 0x9700c */
int wasOnGround;						/* 0x97010 */
int dword_97014;						/* 0x97014 */
int gDamageThrustMax;					/* 0x97018 */
int impulse;							/* 0x97024 */
char rear_only;							/* 0x9702c */
int gReverseThrustAdjust;				/* 0x97034 */
char InWater;							/* 0x970f8 */
unsigned char shake_request;			/* 0x972dc */
unsigned char byte_972E4;				/* 0x972e4 */
RigidBodyState tp[25];					/* 0x99ce8 */
RigidBodyState d0[25];					/* 0x9a208 */
RigidBodyState d1[25];					/* 0x9a728 */
extern int wheelheight[4];

/* NOTE: MODEL is opaque here; only shape_flags/flags2 are read. */
/* Called externals. */
extern void Setup_Sparks(VECTOR *ipos, VECTOR *ispeed, int num_sparks, char type);
extern void Setup_Debris(VECTOR *ipos, VECTOR *ispeed, int num_debris, int type);
extern void _break(unsigned code, int subcode);

// [0x1b380] [D]
void LongQuaternion2Matrix(RigidBodyState *qua, MATRIX *m)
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

	qx = qua->v[0];
	qy = qua->v[1];
	qz = qua->v[2];
	qw = qua->v[3];
	xx = qx * qx;
	xy = qx * qy;
	xz = qx * qz;
	yz = qy * qz;
	qy2 = (qy * qy + 1024) >> 11;
	qz2 = (qz * qz + 1024) >> 11;
	qx2 = (xx + 1024) >> 11;
	qwyz = (qy * qw + 1024) >> 11;
	qwxz = (qz * qw + 1024) >> 11;
	qwyz = (qy * qw + 1024) >> 11;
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
void InitCarPhysics(CAR_DATA *cp, int *startpos)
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
	cp->st.n.fposition[0] = 16 * startpos[0];
	cp->st.n.fposition[1] = 16 * startpos[1];
	cp->st.n.fposition[2] = 16 * startpos[2];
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
	LongQuaternion2Matrix((RigidBodyState *)&cp->st.n.orientation, &cp->where);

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
	value = 2 * cp->direction & 0x1FFC;
	cp->st.n.orientation[0] = (-rcossin_tbl[value + 1] * wheelBase + 2048) >> 12;
	cp->st.n.orientation[1] = rcossin_tbl[value];
	cp->st.n.orientation[2] = (rcossin_tbl[value] * wheelBase + 2048) >> 12;
	cp->st.n.orientation[3] = rcossin_tbl[value + 1];
	if (gDoTraining == 0)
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
	LongQuaternion2Matrix((RigidBodyState *)&cp->st.n.orientation, &cp->where);
	SetShadowPoints(cp);
}

// [0x1ba14] [D]
void UpdateWheelPoints(void)
{
	short rearVz;
	short frontVz;
	short wheelY;

	if (gCheatFlags.RearWheelSteer != 0)
		goto swap;
	if (car_cosmetics[0].wheelDisp[0].vz >= 0)
	{
		if (gCheatFlags.RearWheelSteer == 0)
			return;
swap:
		if (car_cosmetics[0].wheelDisp[0].vz <= 0)
			return;
	}
	rearVz = car_cosmetics[0].wheelDisp[1].vz;
	frontVz = car_cosmetics[0].wheelDisp[0].vz;
	car_cosmetics[0].wheelDisp[0].vz = rearVz;
	car_cosmetics[0].wheelDisp[1].vz = frontVz;
	car_cosmetics[0].wheelDisp[2].vz = rearVz;
	car_cosmetics[0].wheelDisp[3].vz = frontVz;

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

// [0x1bac0] [D]
void GlobalTimeStep(void)
{
	int inZone;
	int i;
	CAR_DATA *cp;
	int speed;
	int j;
	int m;
	int k;
	int n;
	int RKstep;
	int subframe;
	int offs_i;
	int depth;
	int direction;
	int howHard;
	int strikeVel;
	int c0NotInfiniteMass;
	int c1NotInfiniteMass;
	int norm;
	int scale;
	VECTOR normal;
	VECTOR collisionpoint;
	int lever0[3];
	int lever1[3];
	int torque[3];
	int pointVel0[3];
	int pointVel1[3];
	VECTOR velocity;
	RigidBodyState *thisStateI;
	RigidBodyState *thisStateJ;
	RigidBodyState *deltaI;
	RigidBodyState *deltaJ;
	RigidBodyState *delta;
	CAR_DATA *c0;
	CAR_DATA *c1;
	int slot;
	short vz;
	short wheelY;

	inZone = 0;
	if (GameLevel == 5 && car_data[0].where.t[2] < -445000)
		inZone = car_data[0].where.t[0] > -123000;
	gCheckPlayerScenary = inZone;
	if (mission.id != 127 && (mission.id - 170) >= 20
		&& (car_data[0].st.n.angularVelocity[1] + 5999) < 11999)
		car_data[0].st.n.angularVelocity[1] = 0;
	if (GameType == GT_DIRTTRACK && (car_data[23].st.n.angularVelocity[1] + 5999) < 11999)
		car_data[23].st.v[11] = 0;

	StepCars();
	if (GameType != GT_DIRTTRACK)
		CheckCarToCarCollisions();
	if (playerghost != 0 && playerhitcopsanyway == 0)
		car_data[0].mayBeColliding = 0;

	if (gCheatFlags.RearWheelSteer != 0)
	{
		if (car_cosmetics[0].wheelDisp[0].vz <= 0)
			goto label21;
		goto swapWheels;
	}
	if (car_cosmetics[0].wheelDisp[0].vz < 0)
	{
swapWheels:
		vz = car_cosmetics[0].wheelDisp[1].vz;
		wheelY = car_cosmetics[0].wheelDisp[0].vz;
		car_cosmetics[0].wheelDisp[0].vz = vz;
		car_cosmetics[0].wheelDisp[1].vz = wheelY;
		car_cosmetics[0].wheelDisp[2].vz = vz;
		car_cosmetics[0].wheelDisp[3].vz = wheelY;
	}
label21:
	if (gCheatFlags.Stilts != 0)
	{
		wheelY = -245;
		goto setWheelY;
	}
	wheelY = -165;
	if (car_cosmetics[0].wheelDisp[0].vy >= -200)
		goto afterWheelY;
setWheelY:
	car_cosmetics[0].wheelDisp[0].vy = wheelY;
	car_cosmetics[0].wheelDisp[1].vy = wheelY;
	car_cosmetics[0].wheelDisp[2].vy = wheelY;
	car_cosmetics[0].wheelDisp[3].vy = wheelY;
afterWheelY:

	for (i = 0; i < num_active_cars; i++)
	{
		cp = active_car_list[i];
		/* NOTE: Hex-Rays shuffles the additions; the effect is:
		   st[7..9] += acc[0..2], then st[10..12] += aacc[0..2]. */
		cp->st.v[7] += cp->acc[0];
		cp->st.v[8] += cp->acc[1];
		cp->st.v[9] += cp->acc[2];
		cp->st.v[10] += cp->aacc[0];
		cp->st.v[11] += cp->aacc[1];
		cp->st.v[12] += cp->aacc[2];
		cp->aacc[0] = 0;
		cp->aacc[1] = 0;
		cp->aacc[2] = 0;
		cp->acc[0] = 0;
		cp->acc[1] = 0;
		cp->acc[2] = 0;

		speed = cp->speed;
		{
			int vx = cp->st.v[7] < 0 ? -cp->st.v[7] : cp->st.v[7];
			int vy = cp->st.v[8] < 0 ? -cp->st.v[8] : cp->st.v[8];
			int vz2 = cp->st.v[9] < 0 ? -cp->st.v[9] : cp->st.v[9];
			if (speed == 0)
			{
				if (vx + vy + vz2 >= 1000)
					cp->speed = 1;
				else
				{
					cp->st.v[7] = 0;
					cp->st.v[8] = 0;
					cp->st.v[9] = 0;
				}
			}
		}
		for (j = 10; j < 13; j++)
		{
			if (cp->st.v[j] > 0x800000)
				cp->st.v[j] = 0x800000;
			else if (cp->st.v[j] < -8388608)
				cp->st.v[j] = -8388608;
		}
		if (cp->mayBeColliding == 0)
		{
			int wx = (cp->st.v[10] + 4096) >> 13;
			int wy = (cp->st.v[11] + 4096) >> 13;
			int wz = (cp->st.v[12] + 4096) >> 13;
			int q[4];
			cp->st.v[0] += cp->st.v[7] >> 8;
			cp->st.v[1] += cp->st.v[8] >> 8;
			cp->st.v[2] += cp->st.v[9] >> 8;
			q[0] = (-cp->st.v[4] * wz + cp->st.v[5] * wy + cp->st.v[6] * wx + 2048) >> 12;
			q[1] = (cp->st.v[3] * wz - cp->st.v[5] * wx + cp->st.v[6] * wy + 2048) >> 12;
			q[2] = (-cp->st.v[3] * wy + cp->st.v[4] * wx + cp->st.v[6] * wz + 2048) >> 12;
			q[3] = (-cp->st.v[3] * wx - cp->st.v[4] * wy - cp->st.v[5] * wz + 2048) >> 12;
			cp->st.v[3] += q[0];
			cp->st.v[4] += q[1];
			cp->st.v[5] += q[2];
			cp->st.v[6] += q[3];
			cp->where.t[0] = cp->st.v[0] >> 4;
			cp->location.vx = cp->where.t[0];
			cp->where.t[1] = cp->st.v[1] >> 4;
			cp->location.vy = cp->where.t[1];
			cp->where.t[2] = cp->st.v[2] >> 4;
			cp->location.vz = cp->where.t[2];
			norm = cp->st.v[3] * cp->st.v[3] + cp->st.v[4] * cp->st.v[4]
				+ cp->st.v[5] * cp->st.v[5] + cp->st.v[6] * cp->st.v[6];
			scale = 4096;
			if (norm >= 1024)
			{
				scale = 6144 - (norm >> 13);
				cp->st.v[3] = (scale * cp->st.v[3] + 2048) >> 12;
				cp->st.v[4] = (scale * cp->st.v[4] + 2048) >> 12;
				cp->st.v[5] = (scale * cp->st.v[5] + 2048) >> 12;
				scale = (scale * cp->st.v[6] + 2048) >> 12;
			}
			else
			{
				cp->st.v[3] = 0;
				cp->st.v[4] = 0;
				cp->st.v[5] = 0;
			}
			cp->st.v[6] = scale;
			LongQuaternion2Matrix((RigidBodyState *)&cp->st.n.orientation, &cp->where);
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
				offs_i = 52 * m;
				slot = offs_i / 0x34;
				thisStateI = (RKstep != 0) ? &tp[slot] : &c0->st;
				delta = (RKstep != 0) ? d1 : d0;
				deltaI = &delta[slot];
				{
					RigidBodyState *s = thisStateI;
					int wx = (s->v[10] + 4096) >> 13;
					int wy = (s->v[11] + 4096) >> 13;
					int wz = (s->v[12] + 4096) >> 13;
					deltaI->v[0] = s->v[7] >> 8;
					deltaI->v[1] = s->v[8] >> 8;
					deltaI->v[2] = s->v[9] >> 8;
					deltaI->v[3] = (-s->v[4] * wz + s->v[5] * wy + s->v[6] * wx + 2048) >> 12;
					deltaI->v[4] = (s->v[3] * wz - s->v[5] * wx + s->v[6] * wy + 2048) >> 12;
					deltaI->v[5] = (-s->v[3] * wy + s->v[4] * wx + s->v[6] * wz + 2048) >> 12;
					deltaI->v[6] = (-s->v[3] * wx - s->v[4] * wy - s->v[5] * wz + 2048) >> 12;
					for (k = 7; k < 13; k++)
						deltaI->v[k] = 0;
				}
				for (k = m + 1; k < num_active_cars; k++)
				{
					c1 = active_car_list[k];
					thisStateJ = (RKstep > 0) ? &tp[k] : &c1->st;
					deltaJ = &delta[k];
					if ((playerghost == 0 || k != 0 || c0->fourWheelDrive == 1)
						&& c1->mayBeColliding != 0
						&& (c1->speed != 0 || c0->speed != 0))
					{
						int dx = c1->where.t[0] - c0->where.t[0];
						int dy = c1->where.t[1] - c0->where.t[1];
						int dz = c1->where.t[2] - c0->where.t[2];
						if ((unsigned)(dx + 1200) < 0x961 && (unsigned)(dy + 1200) < 0x961
							&& (unsigned)(dz + 1200) < 0x961)
						{
							int lever0x;
							int lever0y;
							int lever0z;
							int lever1x;
							int lever1y;
							int lever1z;
							int i;
							if (CarCarCollision3(c0, c1, &depth, &collisionpoint, &normal) != 0)
							{
								collisionpoint.vy += 70;
								lever0x = collisionpoint.vx - c0->where.t[0];
								lever0y = collisionpoint.vy - c0->where.t[1];
								lever0z = collisionpoint.vz - c0->where.t[2];
								lever1x = collisionpoint.vx - c1->where.t[0];
								lever1y = collisionpoint.vy - c1->where.t[1];
								lever1z = collisionpoint.vz - c1->where.t[2];
								pointVel0[0] = ((thisStateI->v[11] * lever0z - thisStateI->v[12] * lever0y + 2048) >> 12) + thisStateI->v[7];
								pointVel0[1] = ((thisStateI->v[12] * lever0x - thisStateI->v[10] * lever0z + 2048) >> 12) + thisStateI->v[8];
								pointVel0[2] = ((thisStateI->v[10] * lever0y - thisStateI->v[11] * lever0x + 2048) >> 12) + thisStateI->v[9];
								pointVel1[0] = ((thisStateJ->v[11] * lever1z - thisStateJ->v[12] * lever1y + 2048) >> 12) + thisStateJ->v[7];
								pointVel1[1] = ((thisStateJ->v[12] * lever1x - thisStateJ->v[10] * lever1z + 2048) >> 12) + thisStateJ->v[8];
								pointVel1[2] = ((thisStateJ->v[10] * lever1y - thisStateJ->v[11] * lever1x + 2048) >> 12) + thisStateJ->v[9];
								pointVel0[0] -= pointVel1[0];
								pointVel0[1] -= pointVel1[1];
								pointVel0[2] -= pointVel1[2];
								howHard = pointVel0[0] / 256 * (normal.vx / 32)
									+ pointVel0[1] / 256 * (normal.vy / 32)
									+ pointVel0[2] / 256 * (normal.vz / 32);
								if (howHard > 0)
								{
									int hard2 = 8 * howHard + howHard;
									int light;
									CarHitByPlayer(c0->id, c1->id, howHard);
									if (c0->id != 23 || c1->id != 23)
									{
										if (DamageCar3D(c0, lever0, howHard >> 1, c1) != 0)
											c0->needsDenting = 1;
										if (DamageCar3D(c1, lever1, howHard >> 1, c0) != 0)
											c1->needsDenting = 1;
									}
									if (howHard >= 10241)
									{
										velocity.vx = c0->st.v[7] >> 12;
										velocity.vy = -17;
										velocity.vz = c0->st.v[9] >> 12;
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
											Start3DSoundVolPitch(2, 0, 0, collisionpoint.vx,
												-collisionpoint.vy, collisionpoint.vz, 9000, 4096);
										}
									}
									light = hard2 + howHard;
									strikeVel = 49152 * depth + light / 4;
									if (strikeVel > 614400)
										strikeVel = 614400;
									normal.vx = ((normal.vx >> 3) * (strikeVel >> 3)) >> 6;
									normal.vy = ((normal.vy >> 3) * (strikeVel >> 3)) >> 6;
									normal.vz = ((normal.vz >> 3) * (strikeVel >> 3)) >> 6;
									c0NotInfiniteMass = 1;
									c1NotInfiniteMass = 1;
									if (ReplayMode == 3 || ReplayMode == 6)
									{
										if (c1->id >= 0x17)
											c0NotInfiniteMass = 0;
										if (c0->id >= 0x17)
											c1NotInfiniteMass = 0;
									}
									if (c1NotInfiniteMass != 0)
									{
										int dvx;
										int dvy;
										int dvz;
										if (c0->fourWheelDrive == 1 && c1->fourWheelDrive != 1 && c1->id != 0)
										{
											dvx = normal.vx * (7 - gDifficulty) / 8;
											dvy = normal.vy * (7 - gDifficulty) / 8;
											dvz = normal.vz * (7 - gDifficulty) / 8;
										}
										else
										{
											dvx = normal.vx;
											dvy = normal.vy;
											dvz = normal.vz;
										}
										deltaI->v[7] -= dvx;
										deltaI->v[8] -= dvy;
										deltaI->v[9] -= dvz;
										torque[2] = (dvx * lever0y - dvy * lever0x + 2048) >> 12;
										torque[0] = 55 * ((dvy * lever0z - dvz * lever0y + 2048) >> 12);
										torque[1] = 55 * ((dvz * lever0x - dvx * lever0z + 2048) >> 12);
										deltaI->v[10] += torque[0];
										deltaI->v[11] += torque[1];
										deltaI->v[12] += 55 * torque[2];
									}
									if (c0NotInfiniteMass != 0)
									{
										int dvx;
										int dvy;
										int dvz;
										if (c0->fourWheelDrive != 1 && c1->fourWheelDrive == 1 && c0->id != 0)
										{
											dvx = normal.vx * (7 - gDifficulty) / 8;
											dvy = normal.vy * (7 - gDifficulty) / 8;
											dvz = normal.vz * (7 - gDifficulty) / 8;
										}
										else
										{
											dvx = normal.vx;
											dvy = normal.vy;
											dvz = normal.vz;
										}
										deltaJ->v[7] += dvx;
										deltaJ->v[8] += dvy;
										deltaJ->v[9] += dvz;
										torque[2] = (lever1x * dvy - lever1y * dvx + 2048) >> 12;
										torque[0] = 55 * ((lever1y * dvz - lever1z * dvy + 2048) >> 12);
										torque[1] = 55 * ((lever1z * dvx - lever1x * dvz + 2048) >> 12);
										deltaJ->v[10] += torque[0];
										deltaJ->v[11] += torque[1];
										deltaJ->v[12] += 55 * torque[2];
									}
									(void)i;
								}
							}
						}
					}
				}
			}

			for (n = 0; n < num_active_cars; n++)
			{
				CAR_DATA *car = active_car_list[n];
				RigidBodyState *tpCar = &tp[n];
				RigidBodyState *d0Car = &d0[n];
				int q;
				if (car->mayBeColliding == 0)
					continue;
				if (RKstep == 0)
				{
					int v;
					for (q = 12; q >= 0; q--)
						tpCar->v[q] = car->st.v[q] + (d0Car->v[q] >> 2);
					car->where.t[0] = tpCar->v[0] >> 4;
					car->location.vx = car->where.t[0];
					car->where.t[1] = tpCar->v[1] >> 4;
					car->location.vy = car->where.t[1];
					car->where.t[2] = tpCar->v[2] >> 4;
					car->location.vz = car->where.t[2];
					norm = tpCar->v[3] * tpCar->v[3] + tpCar->v[4] * tpCar->v[4]
						+ tpCar->v[5] * tpCar->v[5] + tpCar->v[6] * tpCar->v[6];
					scale = 4096;
					if (norm >= 1024)
					{
						scale = 6144 - (norm >> 13);
						tpCar->v[3] = (scale * tpCar->v[3] + 2048) >> 12;
						tpCar->v[4] = (scale * tpCar->v[4] + 2048) >> 12;
						tpCar->v[5] = (scale * tpCar->v[5] + 2048) >> 12;
						scale = (scale * tpCar->v[6] + 2048) >> 12;
					}
					else
					{
						tpCar->v[3] = 0;
						tpCar->v[4] = 0;
						tpCar->v[5] = 0;
					}
					tpCar->v[6] = scale;
					LongQuaternion2Matrix((RigidBodyState *)&tpCar->v[3], &car->where);
				}
				else
				{
					int v;
					for (q = 12; q >= 0; q--)
						car->st.v[q] += (d1[n].v[q] + d0Car->v[q]) >> 3;
					car->where.t[0] = car->st.v[0] >> 4;
					car->location.vx = car->where.t[0];
					car->where.t[1] = car->st.v[1] >> 4;
					car->location.vy = car->where.t[1];
					car->where.t[2] = car->st.v[2] >> 4;
					car->location.vz = car->where.t[2];
					norm = car->st.v[3] * car->st.v[3] + car->st.v[4] * car->st.v[4]
						+ car->st.v[5] * car->st.v[5] + car->st.v[6] * car->st.v[6];
					scale = 4096;
					if (norm >= 1024)
					{
						scale = 6144 - (norm >> 13);
						car->st.v[3] = (scale * car->st.v[3] + 2048) >> 12;
						car->st.v[4] = (scale * car->st.v[4] + 2048) >> 12;
						car->st.v[5] = (scale * car->st.v[5] + 2048) >> 12;
						scale = (scale * car->st.v[6] + 2048) >> 12;
					}
					else
					{
						car->st.v[3] = 0;
						car->st.v[4] = 0;
						car->st.v[5] = 0;
					}
					car->st.v[6] = scale;
					LongQuaternion2Matrix((RigidBodyState *)&car->st.v[3], &car->where);
					(void)v;
				}
			}
		}
	}

	for (j = 0; j < num_active_cars; j++)
	{
		CAR_DATA *c = active_car_list[j];
		if (c->needsDenting != 0 && ((CameraCnt + j) & 3) == 0)
		{
			DentCar(c->id);
			c->needsDenting = 0;
		}
		direction = ratan2(c->where.m[0][2], c->where.m[2][2]);
		c->direction = direction;
		c->location.vx = c->where.t[0];
		c->location.vy = c->where.t[1];
		c->location.vz = c->where.t[2];
		c->velocity.vx = (c->st.v[7] + 2048) >> 12;
		c->velocity.vy = (c->st.v[8] + 2048) >> 12;
		c->velocity.vz = (c->st.v[9] + 2048) >> 12;
		SetShadowPoints(c);
	}
}

// [0x1d3ec] [D]
void SetShadowPoints(CAR_DATA *c0)
{
	int i;
	SVECTOR local;
	VECTOR pos;
	VECTOR normal;
	VECTOR out;
	char *base;

	SetRotMatrix(&c0->where);
	gte_ldtr(c0->where.t[0], c0->where.t[1], c0->where.t[2]);
	i = 0;
	base = (char *)&c0->id;
	while (i < 4)
	{
		local.vx = ShadowPoints[i].vx;
		local.vy = ShadowPoints[i].vy;
		local.vz = ShadowPoints[i].vz;
		local.pad = ShadowPoints[i].pad;
		if (gCheatFlags.MiniCars != 0)
		{
			local.vx >>= 2;
			local.vy >>= 2;
			local.vz >>= 2;
		}
		gte_ldv0(&local);
		gte_rt();
		gte_stlvnl(&out);
		hSubShad = 0;
		FindSurface(&pos, &normal, &out, c0->id);
		((VECTOR *)(base + 4))->vx = out.vx;
		((VECTOR *)(base + 4))->vy = out.vy;
		((VECTOR *)(base + 4))->vz = out.vz;
		((VECTOR *)(base + 4))->vy &= 0xFFFFFFFE;
		if (hSubShad != 0)
			((VECTOR *)(base + 4))->vy |= 1;
		base += 16;
		i++;
	}
}

// [0x1d590] [D]
void CalcCarRotation(CAR_DATA *car)
{
	int length;

	length = SquareRoot0(car->where.m[1][0] * car->where.m[1][0]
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
void StepOneCar(CAR_DATA *cp, int phys)
{
	CAR_LOCALS cl;
	VECTOR pointPos;
	VECTOR wheelSurfacePoint;
	VECTOR surfacePoint;
	VECTOR surfaceNormal;
	VECTOR deepestLever;
	VECTOR reaction;
	VECTOR ispeed;
	VECTOR debrisSpeed;
	CAR_COSMETICS *carCos;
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
	int count;
	int k;
	int lift;
	int gravity;
	int speed;
	int ax;
	int az;
	int norm;
	int scale;
	int v31;
	int strikeVel;
	int factor;
	int frontFS;
	int rearFS;
	int v63;
	int oldCompression;
	int newCompression;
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
	int angleScale;
	int wheelSpeed;
	int surfaceHeight;
	int *wheelHeight;
	SVECTOR transformed;

	cl.extraangulardamping = 0;
	reaction.vx = 0;
	reaction.vy = 0;
	reaction.vz = 0;
	carCos = (cp == car_data) ? &car_cosmetics[0] : &car_cosmetics[cp->model];

	/* NOTE: Hex-Rays builds CAR_LOCALS through shifted pointers; the effect is
	   copying position, velocity, angular velocity and acceleration of the car. */
	for (k = 0; k < 3; k++)
	{
		cl.where[k] = cp->where.t[k];
		cl.vel[k] = cp->st.n.linearVelocity[k];
		cl.acc[k] = cp->acc[k];
		cl.avel[k] = cp->st.n.angularVelocity[k];
		cl.aacc[k] = cp->aacc[k];
	}

	gravity = (gCheatFlags.LowGravity != 0) ? -2730 : -10922;
	cl.acc[0] = 0;
	cl.acc[1] = gravity;
	cl.acc[2] = 0;
	ax = (cl.vel[0] + 2048) >> 12;
	az = (cl.vel[2] + 2048) >> 12;
	if (ax < 0)
		ax = -ax;
	if (az < 0)
		az = -az;
	speed = (ax < az) ? az + ax / 2 : ax + az / 2;
	cp->speed = speed;

	SetRotMatrix(&cp->where);
	gte_ldtr(cl.where[0], cl.where[1], cl.where[2]);
	lift = 0;
	count = (cp->where.m[1][1] >= 2049) ? 4 : 12;
	for (k = count - 1; k >= 0; k--)
	{
		gte_ldv0((SVECTOR *)&ShadowPoints[k]);
		gte_rt();
		gte_stlvnl(&pointPos);
		deepestLever.vx = pointPos.vx - cl.where[0];
		deepestLever.vy = pointPos.vy - cl.where[1];
		deepestLever.vz = pointPos.vz - cl.where[2];
		FindSurface(&pointPos, &surfaceNormal, &surfacePoint, cp->id);
		if (k < 4)
		{
			((int *)&cp->wheel[k])[8] = surfacePoint.vx;
			((int *)&cp->wheel[k])[9] = surfacePoint.vy;
			((int *)&cp->wheel[k])[10] = surfacePoint.vz;
		}
		dampX = -12 * cl.vel[0];
		dampY = -12 * cl.vel[1];
		dampZ = -12 * cl.vel[2];
		surfaceHeight = surfacePoint.vy - pointPos.vy;
		if (surfaceHeight > 0)
		{
			if (lift < surfaceHeight)
				lift = surfaceHeight;
			wheelSurfacePoint.vx = (cl.avel[1] * deepestLever.vz - cl.avel[2] * deepestLever.vy + 2048) >> 12;
			wheelSurfacePoint.vy = (cl.avel[2] * deepestLever.vx - cl.avel[0] * deepestLever.vz + 2048) >> 12;
			wheelSurfacePoint.vz = (cl.avel[0] * deepestLever.vy - cl.avel[1] * deepestLever.vx + 2048) >> 12;
			wheelSurfacePoint.vx += cl.vel[0];
			wheelSurfacePoint.vy += cl.vel[1];
			wheelSurfacePoint.vz += cl.vel[2];
			{
				int leverDotN = (deepestLever.vx * surfaceNormal.vx + deepestLever.vy * surfaceNormal.vy
					+ deepestLever.vz * surfaceNormal.vz + 2048) >> 12;
				int relativeV = (wheelSurfacePoint.vx * surfaceNormal.vx + wheelSurfacePoint.vy * surfaceNormal.vy
					+ wheelSurfacePoint.vz * surfaceNormal.vz + 2048) >> 12;
				int squared = deepestLever.vx * deepestLever.vx + deepestLever.vy * deepestLever.vy
					+ deepestLever.vz * deepestLever.vz - leverDotN * leverDotN;
				int denom = (110 * squared + 2048) >> 12;
				int component;
				if (denom == -4096)
					_break(7, 0);
				if (denom == -4097 && relativeV == (int)0x80000000)
					_break(6, 0);
				v31 = relativeV / (denom + 4096);
				strikeVel = -2048 * v31;
				/* NOTE: Hex-Rays indexes CAR_LOCALS with shifted pointers; this loop
				   applies the friction loss to the three velocity components. */
				for (component = 2; component >= 0; component--)
				{
					int limit = frictionLimit[component];
					int loss = 96 * cl.aacc[component + 2];
					if (limit < loss || -limit > loss)
						loss = limit;
					cl.aacc[component + 10] = (strikeVel * cl.aacc[component + 6] - loss + 2048) >> 12;
				}
			}
			if (strikeVel >= 20001)
			{
				impulse = -2048 * v31;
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
			cl.aacc[2] -= (deepestLever.vy * reaction.vx + 2048) >> 12;
			cl.aacc[1] += (deepestLever.vz * reaction.vx + 2048) >> 12;
			cl.acc[0] += reaction.vx;
			cl.aacc[0] -= (deepestLever.vz * reaction.vy + 2048) >> 12;
			cl.aacc[2] += (deepestLever.vx * reaction.vy + 2048) >> 12;
			cl.acc[1] += reaction.vy;
			cl.aacc[1] -= (deepestLever.vx * reaction.vz + 2048) >> 12;
			cl.aacc[0] += (deepestLever.vy * reaction.vz + 2048) >> 12;
			cl.acc[2] += reaction.vz;
		}
	}
	if (lift != 0)
	{
		cl.where[1] += lift;
		cp->location.vy = cp->location.vy + lift;
		cp->st.v[1] += 16 * lift;
		gte_ldtr(cl.where[0], cl.where[1], cl.where[2]);
		cl.extraangulardamping = 1;
		if (lift >= 121)
			cp->st.n.linearVelocity[1] = 0;
	}

	if (GameLevel == 5 && cl.where[2] < -445050 && cl.where[0] > -96450 && cl.where[0] <= 178949)
	{
		if (cl.where[1] >= -299)
		{
			cl.where[1] = -300;
			cp->st.v[1] = -4800;
			cp->location.vy = -300;
			gte_ldtr(cl.where[0], cl.where[1], cl.where[2]);
			cl.extraangulardamping = 1;
			if (cp->st.v[8] > 0)
				cp->st.v[8] = -cp->st.v[8];
		}
	}

	if (speed < 32)
		frictionScale = 3696 - 72 * speed;
	else
		frictionScale = 1424 - speed;
	cdx = rcossin_tbl[2 * (cp->direction & 0xFFF)];
	cdz = rcossin_tbl[2 * (cp->direction & 0xFFF) + 1];
	k = 4 * ((cp->direction + cp->wheel_angle) & 0xFFF);
	sdx = rcossin_tbl[k];
	sdz = rcossin_tbl[k + 1];
	if (frictionScale >= 3301)
		frictionScale = 3300;

	frontFS = 1453;
	if (cp->thrust >= 0)
		frontFS = (cp->thrust > 0) ? 820 : 937;
	if ((GameType != GT_DIRTTRACK && cp->id == 23 || gDoTraining != 0)
		&& cp->wheelspin == 0 && (cp->id == 0 || cp->id == 23) && cp->autobrake > 0)
	{
		int autobrake = cp->autobrake;
		if (cp->wheel_speed > 0)
		{
			if (gTrainingMode == 2)
				frontFS += 600;
			else
			{
				int doubled;
				if (autobrake >= 14)
					autobrake = 13;
				doubled = 2 * autobrake;
				frontFS += 15 * (doubled + autobrake);
			}
		}
	}
	if (cp->thrust < 0 && cp->wheel_speed > 61440 && phys != 0)
	{
		for (i = 0; i < 4; i++)
			cp->wheel[i].locked = 1;
	}
	else
	{
		for (i = 0; i < 4; i++)
			cp->wheel[i].locked = 0;
	}
	if (cp->handbrake != 0)
	{
		if (cp->thrust >= 0)
			cp->thrust = 0;
		frontFS += (cp->wheel_speed <= 0) ? -375 : 656;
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
		int v = 10 * frontFS;
		frontFS = (v >> 3) + ((v < 0) ? 7 : 0);
		v = 10 * rearFS;
		rearFS = (v >> 3) + ((v < 0) ? 7 : 0);
	}
	else if (gTrainingMode >= 2)
	{
		if (phys != 0 && cp->wheel[0].onGrass != 0)
		{
			int v = 36 * frontFS;
			frontFS = (v >> 5) + (((9 * frontFS) < 0) ? 1 : 0);
			if (cp->analog_steer != 0)
			{
				v = 34 * rearFS;
				rearFS = (v >> 5) + ((v < 0) ? 1 : 0);
			}
		}
	}
	else
	{
		int v = (cp->wheel[0].onGrass != 0) ? 40 * frontFS : 36 * frontFS;
		v -= frontFS;
		frontFS = (v >> 5) + ((v < 0) ? 1 : 0);
	}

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
	else
	{
		factor = 0;
	}
	if (factor != 0)
	{
		int v = factor * frontFS;
		frontFS = (v >> 5) + ((v < 0) ? 1 : 0);
		v63 = factor * rearFS;
		rearFS = (v63 >> 5) + ((v63 < 0) ? 1 : 0);
	}

	frontvel = 0;
	rearvel = 0;
	cp->analog_steer = 0;
	wheelHeight = wheelheight;
	for (i = 3; i >= 0; i--)
	{
		cp->wheel_angle = cp->wheel_angle; /* NOTE: Hex-Rays clears analog_steer each loop */
		cp->analog_steer = 0;
		gte_ldv0(&carCos->wheelDisp[i]);
		gte_rt();
		gte_stlvnl(&surfaceNormal);
		friction_coef = (FindSurface(&pointPos, &surfacePoint, &wheelSurfacePoint, cp->id) * (32400 - wetness)) >> 15;
		if (cp == car_data)
		{
			int vy = wheelSurfacePoint.vy;
			if (wheelSurfacePoint.vy - *wheelHeight >= 13)
			{
				Start3DSoundVolPitch(-1, 0, 11, wheelSurfacePoint.vx, wheelSurfacePoint.vy,
					wheelSurfacePoint.vz, (cameraview != 2) ? -7000 : 0, 400);
			}
			*wheelHeight = vy;
		}
		cp->wheel[i].onGrass = localOnGrass;
		oldCompression = cp->wheel[i].susCompression;
		newCompression = wheelSurfacePoint.vy - (pointPos.vy - 20);
		if (newCompression < 0)
			newCompression = 0;
		if (cp->id == 0)
		{
			unsigned char vibration;
			if (newCompression >= 121)
				vibration = 2;
			else if (newCompression >= 49)
				vibration = 3;
			else
				goto noVibration;
			SetPadVibration(vibration);
		}
noVibration:
		if (newCompression >= 61)
			newCompression = 60;
		if (newCompression == 0 && oldCompression == 0)
		{
			cp->wheel[i].susCompression = 0;
			wheelHeight--;
			continue;
		}
		pointPos.vx -= cl.where[0];
		pointPos.vy -= cl.where[1];
		pointPos.vz -= cl.where[2];
		surfaceNormal.vx = (cl.avel[1] * pointPos.vz - cl.avel[2] * pointPos.vy + 2048) >> 12;
		surfaceNormal.vy = (cl.avel[2] * pointPos.vx - cl.avel[0] * pointPos.vz + 2048) >> 12;
		surfaceNormal.vz = (cl.avel[0] * pointPos.vy - cl.avel[1] * pointPos.vx + 2048) >> 12;
		thrustX = 0;
		thrustZ = 0;
		surfaceNormal.vx += cl.vel[0];
		surfaceNormal.vy += cl.vel[1];
		surfaceNormal.vz += cl.vel[2];
		{
			int susForce = 230 * newCompression - 100 * oldCompression;
			int contactX;
			int contactZ;
			if (cp->wheel[i].locked != 0)
			{
				int angle = ratan2(surfaceNormal.vx / 64, surfaceNormal.vz / 64) & 0xFFF;
				lfz = rcossin_tbl[2 * angle + 1];
				lfx = rcossin_tbl[2 * angle];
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
			contactX = surfaceNormal.vx / 64 * (lfx / 64) + surfaceNormal.vz / 64 * (lfz / 64);
			slidevel = frictionScale / 64 * (contactX / 64);
			if (slidevel < 0)
				slidevel = -slidevel;
			sidevel = (frictionScale * contactX + 2048) >> 12;
			if (sidevel > 18000)
				sidevel = 18000;
			else if (sidevel < -18000)
				sidevel = -18000;
			if ((i & 1) != 0)
			{
				if (cp->wheel[i].locked != 0)
					sideForce = (frontFS * sidevel + 0x2000) >> 14;
				else
				{
					sideForce = (rearFS * sidevel + 2048) >> 12;
					if ((cp->id == 0 || cp->id == 23) && sideForce * cp->wheel_angle > 0)
						cp->autobrake = 255;
					thrustX = (-lfz * cp->thrust + 2048) >> 12;
					thrustZ = (lfx * cp->thrust + 2048) >> 12;
				}
				if (rearvel < slidevel)
					rearvel = slidevel;
			}
			else
			{
				sideForce = (frontFS * sidevel + 2048) >> 12;
				if (cp->wheel[i].locked != 0)
				{
					sideForce = ((((frontFS * sidevel + 2048) >> 13) + sideForce)) >> 1;
					steer = ((((-sideForce * lfx + 2048) >> 12) * sdz
						- ((-sideForce * lfz + 2048) >> 12) * sdx + 1024)) >> 11;
					thrustX = (steer * sdz + 2048) >> 12;
					thrustZ = (-steer * sdz + 2048) >> 12;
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
			if (cp->where.m[1][1] < 2048)
			{
				int tilt = 4096 - cp->where.m[1][1];
				angleScale = (tilt >= 4097) ? 0 : 4096 - ((tilt * tilt + 2048) >> 12);
				forceX = (forceX * angleScale + 2048) >> 12;
				forceZ = (forceZ * angleScale + 2048) >> 12;
			}
			if (cp->fourWheelDrive == 1)
				pointPos.vy = (gDifficulty == 2) ? 7 * pointPos.vy / 32 : pointPos.vy / 4;
			else
				pointPos.vy = 5 * pointPos.vy / 16;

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
				int height = (i & 1) != 0 ? 0xB000 : 0x23000;
				cl.aacc[0] -= (height * pointPos.vz) >> 12;
				cl.acc[1] += height;
				cl.aacc[2] += (((i & 1) != 0 ? 6 : 18) * pointPos.vx) >> 12;
			}
		}
		cp->wheel[i].susCompression = newCompression;
		wheelHeight--;
	}

	if (cp->wheel[1].susCompression == 0 && cp->wheel[3].susCompression == 0)
	{
		if (cp->thrust <= 0)
			wheelSpeed = (cp->thrust < 0) ? (unsigned)-0x130000 | 0x4000 : 0x1A4000;
		else
			wheelSpeed = 0x1A4000;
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
	(void)surfacePoint;
	(void)debrisSpeed;
}

// [0x1eeb4] [D]
int FindSurface(VECTOR *pos, VECTOR *normal, VECTOR *out, int id)
{
	int vx;
	int vz;
	int cellX;
	int cellZ;
	int region;
	unsigned int cellData;
	short roadHeight;
	SURFACEINFO *surface;
	int localX;
	int localZ;
	int x;
	int z;
	int i;
	int result;
	struct SIPOLY *poly;
	int nx;
	int ny;
	int nz;
	int height;

	vx = pos->vx;
	vz = pos->vz;
	out->vx = vx;
	out->vz = vz;
	cellX = RoadMapUnitXMid + vx;
	cellZ = RoadMapUnitZMid - (vz - 750);
	if (cellX / 1500 >= RoadMapWidth || cellZ / 1500 >= RoadMapHeight)
	{
		normal->vx = 0;
		normal->vy = 4096;
		normal->vz = 0;
		out->vy = 0;
		return 4096;
	}
	{
		int a = cellX / 1500;
		int b = cellZ / 1500;
		a = ((a & 0x7F) + ((a & 0xFFFFFF80) >> 4));
		if (a >= 120)
			a -= 120;
		b = ((b & 0x7F) + ((b & 0xFFFFFF80) >> 4));
		if (b >= 120)
			b -= 120;
		region = 0;
		if (a >= 60)
		{
			a -= 60;
			region = 1;
		}
		if (b < 60)
		{
			if ((regions_down & 1) != 0)
				region += 2;
		}
		else
		{
			b -= 60;
			if ((regions_down & 1) == 0)
				region += 2;
		}
		cellData = ((unsigned int *)RoadMapInfoRegions[region])[60 * b + a];
	}
	roadHeight = cellData;
	if (gDoTraining == 0)
		roadHeight = cellData & 0xFFF8;
	if ((cellData & 4) != 0)
		hSubShad = 1;
	localX = (cellX % 1500) - 750;
	localZ = (cellZ % 1500) - 750;
	surface = (((cellData >> 16) & 0x3FF) >= 0x384) ? 0 : SurfacePtrs[(cellData >> 16) & 0x3FF];
	if (surface == 0)
		goto noSurface;
	if ((cellData & 0x40000000) != 0)
	{
		x = cellZ % 1500 - 750;
		z = localX;
	}
	else
	{
		x = localX;
		z = 750 - cellZ % 1500;
	}
	if ((cellData & 0x80000000) != 0)
	{
		x = -x;
		z = -z;
	}
	for (i = 0; i < surface->numpolys; i++)
	{
		poly = &surface->polys[i];
		if (poly->num_vertices == 4 ? PointInQuad2d(x, z, poly->xz) : PointInTri2d(x, z, poly->xz))
		{
			nx = poly->normals.a;
			nz = poly->normals.c;
			ny = poly->normals.b;
			height = (x * nx + z * nz) / 4096 - poly->normals.d - roadHeight;
			if ((cellData & 0x40000000) != 0)
			{
				int t = nx;
				nx = nz;
				nz = -t;
			}
			if ((cellData & 0x80000000) == 0)
			{
				nx = -nx;
				nz = -nz;
			}
			normal->vx = nx;
			normal->vy = ny;
			normal->vz = nz;
			out->vy = height;
			if (localOnGrass != 0)
			{
				out->vy = height + (rcossin_tbl[(8 * (x + z)) & 0x3FF8] >> 9);
				return 2048;
			}
			return 4096;
		}
	}
noSurface:
	if (GameLevel == 1 && out->vx > -345000 && out->vx < -328500
		&& out->vz > -1500 && out->vz < 0)
	{
		out->vy = -1500;
	}
	else
	{
		out->vy = -roadHeight;
	}
	normal->vx = 0;
	normal->vy = 4096;
	normal->vz = 0;
	result = 4096;
	if (localOnGrass != 0)
	{
		out->vy += rcossin_tbl[(8 * (x + z)) & 0x3FF8] >> 9;
		return 2048;
	}
	return result;
}

// [0x1f490] [D]
void ConvertTorqueToAngularAcceleration(CAR_DATA *cp, CAR_LOCALS *cl)
{
	int i;
	int torqueZ;
	short *m;
	int q;
	int a;
	int b;
	int c;

	torqueZ = 440 * ((cp->where.m[0][2] * cl->aacc[0]
		+ cp->where.m[1][2] * cl->aacc[1]
		+ cp->where.m[2][2] * cl->aacc[2] + 2048) >> 12);
	m = (short *)&cp->where.m[0][2];
	for (i = 2; i >= 0; i--)
	{
		a = 110 * cl->aacc[i] + ((m[8] * torqueZ - (cl->avel[i] << 7) + 2048) >> 12);
		cl->aacc[i] = a;
		if (cl->extraangulardamping == 1)
			cl->aacc[i] = a - cl->avel[i] / 8;
		m -= 3;
		*((int *)&cp->st.v[10] + i) = cl->aacc[i];
		*((int *)&cp->st.v[7] + i) = cl->acc[i];
	}
	(void)q;
	(void)b;
	(void)c;
}

// [0x1f5b0] [D]
int MapHeight(VECTOR *pos)
{
	int mapX;
	int mapZ;
	int cellX;
	int cellZ;
	int region;
	unsigned int cellData;
	short roadHeight;
	SURFACEINFO *surface;
	int x;
	int z;
	int i;
	int height;
	int a;

	mapX = RoadMapUnitXMid + pos->vx;
	mapZ = RoadMapUnitZMid - (pos->vz - 750);
	if (GameLevel == 2)
		return 0;
	if (mapX / 1500 >= RoadMapWidth || mapZ / 1500 >= RoadMapHeight)
		return 0;
	a = mapX / 1500;
	cellX = ((a & 0x7F) + ((a & 0xFFFFFF80) >> 4));
	if (cellX >= 120)
		cellX -= 120;
	a = mapZ / 1500;
	cellZ = ((a & 0x7F) + ((a & 0xFFFFFF80) >> 4));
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
	if (surface == 0)
		goto noSurface;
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
	for (i = 0; i < surface->numpolys; i++)
	{
		struct SIPOLY *poly = &surface->polys[i];
		if (poly->num_vertices == 4 ? PointInQuad2d(x, z, poly->xz) : PointInTri2d(x, z, poly->xz))
		{
			height = (x * poly->normals.a + z * poly->normals.c) / 4096 - poly->normals.d - roadHeight;
			if ((modelpointers[(cellData >> 14) & 0xFFC]->flags2 & 0x4000) != 0)
				height += rcossin_tbl[(8 * (x + z)) & 0x3FF8] >> 9;
			return height;
		}
	}
noSurface:
	if (GameLevel == 1 && pos->vx > -345000 && pos->vx < -328500
		&& pos->vz > -1500 && pos->vz < 0)
		return -1500;
	return -roadHeight;
}

// [0x1fa1c] [D]
BOOL InitialiseCarHandling(void)
{
	int i;
	int startPos[4];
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
			InitCarPhysics(&car_data[i], startPos);
		}
		result = i + 1 < 25;
	}
	return result;
}

// [0x1fafc] [D]
void CheckCarToCarCollisions(void)
{
	int i;
	int j;
	int k;
	int halfX;
	int halfZ;
	int dx;
	int dz;
	int padIndex;

	if (ReplayMode == 3 || ReplayMode == 6)
		car_data[23].mayBeColliding = 1;
	if (ghost_mode != 0)
		return;

	for (i = 0; i < 25; i++)
	{
		CAR_DATA *car = &car_data[i];
		int vx = car->st.v[7];
		int vz = car->st.v[9];
		halfZ = ((585 * vz < 0) ? -585 * vz : 585 * vz);
		halfX = ((209 * vx < 0) ? -209 * vx : 209 * vx);
		halfZ = ((halfZ + halfX + 2048) >> 12) + 90;
		bbox[i].x0 = (car->where.t[0] - halfZ) / 16;
		bbox[i].y0 = (car->where.t[1] - halfZ) / 16;
		bbox[i].x1 = (car->where.t[0] + halfZ) / 16;
		bbox[i].y1 = (car->where.t[1] + halfZ) / 16;
		{
			int velZ = car->st.v[11];
			int velX = car->st.v[10];
			int zExtent = ((585 * velZ < 0) ? -585 * velZ : 585 * velZ);
			int xExtent = ((209 * velX < 0) ? -209 * velX : 209 * velX);
			int zHalf = ((zExtent + xExtent + 2048) >> 12) + 90;
			bbox[i].y0 = car->where.t[1] - zHalf;
			bbox[i].y1 = car->where.t[1] + zHalf;
		}
		{
			int y = car->location.vy - 2400;
			bbox[i].z0 = (y >= 0) ? (y >> 4) : ((car->location.vy - 2385) >> 4);
			y = car->location.vy + 2400;
			bbox[i].z1 = (y >= 0) ? (y >> 4) : ((car->location.vy + 2415) >> 4);
		}
	}

	for (i = 0; i < 23; i++)
	{
		for (j = i + 1; j < 25; j++)
		{
			if (bbox[i].x0 < bbox[j].x1 && bbox[i].y0 < bbox[j].y1
				&& bbox[i].x1 < bbox[j].x0 && bbox[i].y1 < bbox[j].y0
				&& bbox[i].z0 < bbox[j].z1 && bbox[i].z1 < bbox[j].z0)
			{
				padIndex = 80 * (j - 1);
				if (i == 0 || civilian_ai_data[padIndex / 80 - 1].ctrlState != 0)
				{
					/* NOTE: Hex-Rays uses a byte at ctrlState+1 of the other car. */
					if (*((char *)&civilian_ai_data[j - 1].ctrlState + 1) != 0)
					{
						car_data[i].mayBeColliding = 1;
						car_data[j].mayBeColliding = 1;
					}
				}
			}
		}
	}
	if (ReplayMode - 7 < 2)
		car_data[23].mayBeColliding = 0;
	(void)k;
}

// [0x1ff24] [D]
void ProcessCarPad(int id, CAR_PAD pad, char PadSteer, char use_analogue)
{
	CAR_PAD newpad;
	CAR_DATA *cp;
	int siren;
	int damage;
	int steer;
	int dist;
	int angle;
	int chaseThrust;
	int thrust;
	int wheelAngle;
	int i;

	newpad = pad;
	cp = &car_data[id];
	if (id == 0)
	{
		if (gPlayerCopCar == 0)
		{
			siren = (pad & CAR_PAD_HORN) != 0;
			gPlayerSirenOn = siren;
		}
		else if ((cp->last_pad & CAR_PAD_HORN) == 0 && (pad & CAR_PAD_HORN) != 0)
		{
			gPlayerSirenOn ^= 8;
		}
	}
	if (GameType == 22 || id != 0 || gEngineDamage < 10001)
	{
		gThrustAdjust = 0;
		gReverseThrustAdjust = 0;
	}
	else
	{
		damage = gEngineDamage;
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
		if (cp->wheelspin != 0)
		{
			if (cp->wheel_speed > 0xA2000)
			{
				cp->wheelspin = 0;
				newpad = pad | CAR_PAD_ACCEL;
			}
		}
	}

	if (use_analogue != 0)
	{
		int cube = PadSteer * PadSteer;
		int value = PadSteer * (cube / ((newpad & CAR_PAD_FASTSTEER) != 0 ? 60 : 80));
		/* NOTE: the 64-bit magic multiplications are signed division by 64. */
		steer = (value >> 5);
		cp->wheel_angle = steer & 0xFFFFFFFC;
		if (steer + 270 < 0x21D)
			cp->autobrake = 0;
		else
			cp->autobrake++;
		goto centerSteering;
	}

	if ((newpad & CAR_PAD_FASTSTEER) != 0)
	{
		int step = 64;
		int limit = 511;
		if ((newpad & CAR_PAD_RIGHT) != 0)
		{
			cp->wheel_angle += step;
			if (cp->wheel_angle >= limit)
				cp->wheel_angle = limit;
		}
		if ((newpad & CAR_PAD_LEFT) != 0)
		{
			cp->wheel_angle -= step;
			if (cp->wheel_angle < -limit)
				cp->wheel_angle = -limit;
		}
	}
	else
	{
		int step = 32;
		int limit = 352;
		if ((newpad & CAR_PAD_RIGHT) != 0)
		{
			cp->wheel_angle += step;
			if (cp->wheel_angle >= 353)
				cp->wheel_angle = 352;
		}
		if ((newpad & CAR_PAD_LEFT) != 0)
		{
			cp->wheel_angle -= step;
			if (cp->wheel_angle < -352)
				cp->wheel_angle = -352;
		}
	}
	if ((newpad & (CAR_PAD_RIGHT | CAR_PAD_LEFT)) != 0)
		cp->autobrake++;
	else
		cp->autobrake = 0;

centerSteering:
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

	if (gTimeInWater == 0)
		goto noThrust;
	if ((newpad & CAR_PAD_BRAKE) == 0)
	{
		if ((newpad & CAR_PAD_ACCEL) == 0)
		{
			cp->thrust = 0;
			goto applyPlayerAdjust;
		}
		thrust = 7200;
		if (id == 23 && (ReplayMode == 3 || ReplayMode == 6))
			thrust = 7000;
		cp->thrust = thrust;
		if (gMissionReplaying != 0)
		{
			if (id == 0)
			{
				int dx = (car_data[0].location.vx - car_data[23].location.vx) >> 10;
				int dz = (car_data[0].location.vz - car_data[23].location.vz) >> 10;
				dist = dx * dx + dz * dz;
				angle = ((car_data[0].direction
					- ratan2(car_data[0].location.vx - car_data[23].location.vx,
						car_data[0].location.vz - car_data[23].location.vz) + 2048) & 0xFFF) - 2048;
				chaseThrust = (dist >= 31) ? 8000 : ((dist >= 10) ? 7400 : 6700);
				cp->thrust = chaseThrust;
				if (angle + 799 < 0x63F)
					cp->thrust = 6000;
			}
			else if (id != 23)
			{
				goto applyPlayerAdjust;
			}
		}
		if (id == 0)
		{
			if (cp->changingGear != 0)
			{
				int gearThrust = 0;
				if ((cp->id != 23 || GameType == GT_DIRTTRACK) && mission.id != 127
					&& (mission.id - 170) >= 0xA && gDoTraining == 0)
					gearThrust = 1;
				cp->thrust = gearThrust;
			}
		}
	}
	else
	{
		int speed = (cp->wheel_speed + 2048) >> 12;
		if (-speed < 23)
			cp->thrust = -7000;
		else
			cp->thrust = (-7000 * (speed + 278)) >> 8;
		if (id == 0)
		{
			cp->thrust += gReverseThrustAdjust;
			goto applyModelAdjust;
		}
	}
	goto finish;

noThrust:
	cp->thrust = 0;
applyPlayerAdjust:
	if (id != 0)
		goto finish;
	cp->thrust += gThrustAdjust;
applyModelAdjust:
	if (id == 0 && gPlayerCarModelType == 3 && GameLevel == 0)
		cp->thrust = (19 * cp->thrust + 8) >> 4;
finish:
	cp->last_pad = newpad;
	(void)i;
}

// [0x2054c] [D]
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
	int trackState;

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
}

// [0x20780] [D]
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
}

// [0x20844] [D]
void jump_debris(CAR_DATA *cp)
{
	int count;
	CAR_DATA *wcp;
	VECTOR position;
	VECTOR velocity;

	count = 0;
	wcp = cp;
	do
	{
		count++;
		if (wcp->wheel[0].susCompression != 0)
		{
			DebrisTimer = 0;
			wasOnGround = 1;
			return;
		}
		wcp = (CAR_DATA *)((char *)wcp + 4);
	}
	while (count < 4);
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
