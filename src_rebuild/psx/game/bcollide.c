#include "driver.h"
/* IDA folder: GAME\BCOLLIDE.C, addresses 0x3F2E0-0x402D4.
   Driver 1 PSX - 2D car/building collision, collision time and point, car damage.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdlib.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: no shared game-struct header may be edited here; these are file-local
   layouts with the verified IDA sizes/offsets (CDATA2D 96, CRET2D 40,
   BUILDING_BOX 32, CAR_DATA 0x18C). See psx/agents_game1/report.md. */








/* Data in address order. */
CDATA2D cd[2];							/* 0xb70c4 */
CRET2D collisionResult;					/* 0xb7184 */
char gPlayerCarDamaged;					/* 0xc6f00 */

/* Other globals used by the collision response. */
extern void *unk_8AE8C[];
extern void *unk_8AEB4[];

/* Called externals. */
extern void Setup_Debris(VECTOR *ipos, VECTOR *ispeed, int num_debris, int type);
extern void Setup_Sparks(VECTOR *ipos, VECTOR *ispeed, int num_sparks, char sparkType);
extern int AddLeaf(VECTOR *position, int numLeaves, int type);
extern int CreateBirds(VECTOR *position, int count);
extern void _break(unsigned code, int subcode);

// [0x3f2e0] [D]
int bcollided2d(CDATA2D *body)
{
	int dtheta;
	int ac;
	int as;
	int deltaX;
	int deltaZ;
	int i;
	int j;
	int k;
	int restoreLength;
	int overlap1;
	int overlap2;
	int diff;
	int dot;
	int result;

	dtheta = body[1].theta - body[0].theta;
	ac = rcossin_tbl[2 * ((dtheta + 1024) & 0x7FF)];
	as = rcossin_tbl[2 * (dtheta & 0x7FF)];

	restoreLength = 0;
	if (body[0].length[1] < 0)
	{
		restoreLength = 1;
		body[0].length[1] = 5;
	}

	for (i = 1; i >= 0; i--)
	{
		body[i].axis[0].vx = rcossin_tbl[2 * (body[i].theta & 0xFFF)];
		body[i].axis[0].vz = rcossin_tbl[2 * (body[i].theta & 0xFFF) + 1];
		body[i].axis[1].vx = body[i].axis[0].vz;
		body[i].axis[1].vz = -body[i].axis[0].vx;
	}

	deltaX = body[0].x.vx - body[1].x.vx;
	deltaZ = body[0].x.vz - body[1].x.vz;

	for (i = 1; i >= 0; i--)
	{
		j = i & 1;
		for (k = 1; k >= 0; k--)
		{
			body[i].dist[k] = (deltaX * body[i].axis[k].vx + deltaZ * body[i].axis[k].vz + 2048) >> 12;
			body[i].limit[k] = ((ac * body[j].length[k] + as * body[j].length[1 - k] + 2048) >> 12) + body[i].length[k];
			if (body[i].dist[k] > body[i].limit[k] || body[i].dist[k] < -body[i].limit[k])
				return 0;
		}
	}

	result = 1;
	if (restoreLength)
	{
		int a = body[1].dist[0] < 0 ? -body[1].dist[0] : body[1].dist[0];
		int b = body[1].limit[0] < 0 ? -body[1].limit[0] : body[1].limit[0];
		diff = a - b;
		if (diff < 0)
			diff = b - a;
		diff <<= 12;

		dot = (body[0].axis[0].vx * body[1].axis[0].vx
			+ body[0].axis[0].vz * body[1].axis[0].vz + 2048) >> 12;
		if (dot < 0)
			dot = -dot;
		overlap1 = -1;
		if (dot >= 11)
			overlap1 = diff / dot;

		a = body[1].dist[1] < 0 ? -body[1].dist[1] : body[1].dist[1];
		b = body[1].limit[1] < 0 ? -body[1].limit[1] : body[1].limit[1];
		diff = a - b;
		if (diff < 0)
			diff = b - a;
		dot = (body[0].axis[0].vx * body[1].axis[1].vx
			+ body[0].axis[0].vz * body[1].axis[1].vz + 2048) >> 12;
		if (dot < 0)
			dot = -dot;
		diff <<= 12;
		if (dot < 11)
			overlap2 = overlap1;
		else
			overlap2 = diff / dot;

		if (overlap1 < 0)
		{
			gCameraBoxOverlap = overlap2;
			return 1;
		}
		gCameraBoxOverlap = overlap1;
	}
	return result;
}

// [0x3f658] [D]
int bFindCollisionPoint(CDATA2D *body, CRET2D *collisionResult)
{
	int smallest;
	int besti;
	int bestk;
	int sign;
	int sign0;
	int sign1;
	int i;
	int k;
	int j;
	VECTOR *axis;

	/* NOTE: besti, bestk and sign are not initialised by the original. */
	besti = 0;
	bestk = 0;
	sign = 0;

	smallest = body[0].limit[0] + 1;
	for (i = 1; i >= 0; i--)
	{
		for (k = 1; k >= 0; k--)
		{
			int lower = body[i].limit[k] - body[i].dist[k];
			int upper = body[i].limit[k] + body[i].dist[k];
			if (lower < smallest)
			{
				smallest = lower;
				besti = i;
				bestk = k;
				sign = (i == 1) ? 1 : -1;
			}
			if (upper < smallest)
			{
				smallest = upper;
				besti = i;
				bestk = k;
				sign = (i == 1) ? -1 : 1;
			}
		}
	}

	j = besti ^ 1;
	axis = &body[besti].axis[bestk];

	sign0 = sign;
	if ((axis->vx * body[j].axis[0].vx + axis->vz * body[j].axis[0].vz + 2048) >= 0)
		sign0 = -sign;
	sign1 = sign;
	if ((axis->vx * body[j].axis[1].vx + axis->vz * body[j].axis[1].vz + 2048) >= 0)
		sign1 = -sign;

	collisionResult->hit.vx = body[j].x.vx
		+ ((sign0 * body[j].length[0] * body[j].axis[0].vx
			+ sign1 * body[j].length[1] * body[j].axis[1].vx + 2048) >> 12);
	collisionResult->penetration = smallest;
	collisionResult->hit.vz = body[j].x.vz
		+ ((body[j].axis[0].vz * sign0 * body[j].length[0]
			+ body[j].axis[1].vz * sign1 * body[j].length[1] + 2048) >> 12);

	if (besti != 0)
		sign = -sign;
	collisionResult->surfNormal.vy = 0;
	collisionResult->surfNormal.vx = sign * axis->vx;
	collisionResult->surfNormal.vz = sign * axis->vz;

	/* NOTE: Hex-Rays returns axis->vx here; callers ignore the return value. */
	return axis->vx;
}

// [0x3f88c] [D]
int bFindCollisionTime(CDATA2D *cd, CRET2D *collisionResult)
{
	CDATA2D original[2];
	int hit;
	int neverfree;
	int time;
	int step;
	int q;
	int i;

	hit = 1;
	neverfree = 1;
	time = 4096;
	step = 2048;

	i = 1;
	do
	{
		original[i].x.vx = cd[i].x.vx;
		original[i].x.vz = cd[i].x.vz;
		original[i].theta = cd[i].theta;
		original[i].limit[1] = cd[i].limit[1];
		original[i].dist[1] = cd[i].dist[1];
		original[i].limit[0] = cd[i].limit[0];
		original[i].dist[0] = cd[i].dist[0];
	}
	while (--i != -1);

	for (q = 7; q >= 0; q--)
	{
		for (i = 1; i >= 0; i--)
		{
			int avel = cd[i].avel;
			int vz = cd[i].vel.vz;
			cd[i].vel.vx >>= 1;
			cd[i].avel = avel >> 1;
			cd[i].vel.vz = vz >> 1;
			if (hit)
			{
				cd[i].x.vx -= cd[i].vel.vx;
				cd[i].x.vz -= cd[i].vel.vz;
				cd[i].theta -= cd[i].avel;
			}
			else
			{
				cd[i].x.vx += cd[i].vel.vx;
				cd[i].x.vz += cd[i].vel.vz;
				cd[i].theta += cd[i].avel;
			}
		}

		if (hit)
			time -= step;
		else
		{
			time += step;
			neverfree = 0;
		}

		hit = bcollided2d(cd);
		if (q != 0)
			step >>= 1;
	}

	if (hit)
	{
		if (neverfree)
		{
			for (i = 1; i >= 0; i--)
			{
				cd[i].x.vx = original[i].x.vx;
				cd[i].x.vz = original[i].x.vz;
				cd[i].theta = original[i].theta;
				bcollided2d(cd);
			}
			time = 4096;
		}
	}
	else
	{
		for (i = 1; i >= 0; i--)
		{
			int vz = cd[i].vel.vz;
			int avel = cd[i].avel;
			cd[i].x.vx += cd[i].vel.vx;
			cd[i].x.vz += vz;
			cd[i].theta += avel;
		}
		time += step;
		bcollided2d(cd);
	}

	collisionResult->neverfree = neverfree;
	return time;
}

// [0x3fae8] [D]
void ApplyDamage(CAR_DATA *cp, char region, int value, char fakeDamage)
{
	int *pDamage = &cp->damage[(int)region];
	int scaled;
	int symRegion;
	int half;

	if (cp == car_data)
	{
		gPlayerCarDamaged = 1;
		value = (value * player_damage_factor + 2048) >> 12;
	}

	if (cp->fourWheelDrive == 1)
	{
		if (gDifficulty == 1)
			scaled = 12 * value;
		else if (gDifficulty == 2)
			scaled = 7 * value;
		else
			scaled = 0;
		if (gDifficulty == 1 || gDifficulty == 2)
		{
			value = scaled >> 4;
			if (scaled < 0)
				value = (scaled + 15) >> 4;
		}
	}

	if (fakeDamage == 0)
		cp->totalDamage += value;

	*pDamage += value;
	if (*pDamage >= 4096)
		*pDamage = 4095;

	/* NOTE: Hex-Rays sign-extends the char region through <<24 >>24; the
	   region values used by the game are 0..5, so the plain value is enough. */
	if ((int)region == 1)
		symRegion = 0;
	else if ((int)region < 2)
		symRegion = ((int)region != 0) ? -1 : 1;
	else if ((int)region == 3)
		symRegion = 4;
	else if ((int)region == 4)
		symRegion = 3;
	else
		symRegion = -1;

	if (symRegion != -1)
	{
		int *pSymDamage = &cp->damage[symRegion];
		half = value >> 1;
		if (*pSymDamage < half)
		{
			if (fakeDamage == 0)
				cp->totalDamage += half - *pSymDamage;
			*pSymDamage = half;
		}
	}

	if (cp->totalDamage < 0)
		cp->totalDamage = 0x7FFF;
}

// [0x3fc98] [D]
int DamageCar3D(CAR_DATA *cp, int *delta, int strikeVel, CAR_DATA *pOtherCar)
{
	int nose;
	char region;
	int value;
	int v;
	char fakeDamage;

	if (strikeVel < 4096)
		return 0;

	nose = (cp->where.m[0][2] * delta[0] + cp->where.m[1][2] * delta[1]
		+ cp->where.m[2][2] * delta[2] + 2048) >> 12;

	if ((cp->where.m[0][0] * delta[0] + cp->where.m[1][0] * delta[1]
		+ cp->where.m[2][0] * delta[2] + 2048) >> 12 <= 0)
	{
		if (nose >= 261)
			region = 0;
		else
			region = (nose >= -259) ? 5 : 4;
	}
	else
	{
		if (nose >= 261)
			region = 1;
		else
			region = (nose >= -259) ? 2 : 3;
	}

	if (cp->id != 0)
	{
		v = 7 * (strikeVel / 400 + 1024);
		value = v >> 3;
		if (v < 0)
			value = (v + 7) >> 3;
	}
	else
	{
		v = 3 * (strikeVel / 350 + 512);
		value = v >> 3;
		if (v < 0)
			value = (v + 7) >> 3;
		if (value >= 1144)
			value = 1143;
	}

	fakeDamage = 1;
	if (cp->id == 23)
	{
		fakeDamage = pOtherCar->id != 0;
	}
	else if (cp->id == 0
		|| pOtherCar->id == 0
		|| civilian_ai_data[cp->id - 1].IsCopCar == 0
		|| civilian_ai_data[pOtherCar->id - 1].IsCopCar == 0)
	{
		fakeDamage = 0;
	}

	ApplyDamage(cp, region, value, fakeDamage);
	return 1;
}

// [0x3ff0c] [D]
BOOL CarBuildingCollision(CAR_DATA *car, BUILDING_BOX *building, CELL_OBJECT *cop)
{
	int v6;
	MODEL *model;
	BOOL result = 0;
	int zsize;
	int hit;
	int savedX;
	int savedZ;
	VECTOR ispeed;
	VECTOR position;
	VECTOR zero;
	int dx;
	int dy;
	int dz;
	int strikeVel;
	int denom;
	int impulse;
	int vx;
	int vy;
	int vz;
	int normalX;
	int damage;
	VECTOR *soundEntry;
	int i;

	v6 = car->where.t[1] + building->pos.vy;
	if (v6 < 0)
		v6 = -v6;
	model = modelpointers[cop->type];
	if (building->height / 2 < v6)
		return 0;
	if (cop->pos.vx == 0xFD46FEC0)
		return 0;
	if ((model->shape_flags & SHAPE_FLAG_NOCOLLIDE) != 0)
		return 0;

	savedX = car->where.t[0];
	savedZ = car->where.t[2];
	cd[0].x.vx = savedX;
	cd[0].x.vz = savedZ;
	cd[0].theta = car->direction;

	if (car->id == 25)
	{
		cd[0].vel.vx = 0;
		cd[0].vel.vz = 0;
		cd[0].length[1] = -1;
		cd[0].length[0] = gCameraDistance / 2;
	}
	else
	{
		cd[0].vel.vx = (car->st.v[7] + 2048) >> 12;
		cd[0].vel.vz = (car->st.v[9] + 2048) >> 12;
		car->where.t[0] += cd[0].vel.vx;
		car->where.t[2] += cd[0].vel.vz;
		cd[0].length[0] = 520;
		cd[0].length[1] = (car->fourWheelDrive == 1) ? 138 : 169;
	}
	cd[0].avel = (5 * ((car->st.v[11] + 2048) >> 12)) >> 5;

	cd[1].x.vx = building->pos.vx;
	cd[1].x.vz = building->pos.vz;
	cd[1].theta = building->theta;
	cd[1].length[0] = building->xsize;
	zsize = building->zsize;
	cd[1].vel.vx = 0;
	cd[1].vel.vz = 0;
	cd[1].avel = 0;
	cd[1].length[1] = zsize;

	hit = bcollided2d(cd);
	result = hit != 0;
	if (car->id == 25)
		return result;
	if (hit == 0)
		goto noHit;

	bFindCollisionTime(cd, &collisionResult);
	bFindCollisionPoint(cd, &collisionResult);

	/* NOTE: Hex-Rays negates the surface normal here and restores it below;
	   keep the exact sequence as it also feeds the penetration push-out. */
	normalX = -collisionResult.surfNormal.vx;
	collisionResult.surfNormal.vy = 0;
	collisionResult.hit.vy = car->where.t[1] + 60;
	collisionResult.surfNormal.vz = -collisionResult.surfNormal.vz;
	car->where.t[0] += (collisionResult.penetration * -collisionResult.surfNormal.vx + 2048) >> 12;
	dx = collisionResult.hit.vx - car->where.t[0];
	car->where.t[2] += (collisionResult.penetration * collisionResult.surfNormal.vz + 2048) >> 12;
	dy = collisionResult.hit.vy - car->where.t[1];
	dz = collisionResult.hit.vz - car->where.t[2];

	vy = (car->st.v[11] * dz - car->st.v[12] * dy + 2048) >> 12;
	vz = (car->st.v[12] * dx - car->st.v[10] * dz + 2048) >> 12;
	vx = (car->st.v[10] * dy - car->st.v[11] * dx + 2048) >> 12;
	vx += car->st.v[7];
	vy += car->st.v[8];
	vz += car->st.v[9];
	collisionResult.surfNormal.vx = normalX;

	i = vx / 256 * (collisionResult.surfNormal.vx / 16)
		+ vy / 256 * (collisionResult.surfNormal.vy / 16)
		+ vz / 256 * (collisionResult.surfNormal.vz / 16);
	strikeVel = -i;
	result = 1;
	if (i >= 0)
		goto noHit;

	if (car->id == 0)
	{
		short scale = -128 * i;
		if (strikeVel >= 32)
			scale = 4096;
		NoteFelony(felonyData, (model->flags2 & MODEL_FLAG_SMASHABLE) ? 7 : 6, scale);
	}

	collisionResult.hit.vy = -collisionResult.hit.vy;
	ispeed.vx = car->st.v[7] / 4096;
	ispeed.vy = -17;
	ispeed.vz = car->st.v[9] / 4096;

	if ((model->flags2 & MODEL_FLAG_SMASHABLE) == 0)
	{
		if (strikeVel >= 20481 && car->wheel_speed + 16000 >= 0x7D01)
		{
			if ((model->flags2 & MODEL_FLAG_TREE) != 0)
			{
				int r = rand();
				position.vx = collisionResult.hit.vx;
				position.vy = -collisionResult.hit.vy - ((r & 0xFE) + 600);
				position.vz = collisionResult.hit.vz;
				AddLeaf(&position, 3, 1);
				if ((r & 0xF) == 0)
				{
					position.vy += 100;
					CreateBirds(&position, (r >> 8) & 3);
				}
			}
			else
			{
				if (gNight != 0
					&& (modelpointers[gLastModelCollisionCheck]->flags2 & MODEL_FLAG_LAMP) != 0
					&& damage_lamp((int)cop))
				{
					memset(&zero, 0, sizeof(zero));
					collisionResult.hit.vy = -730;
					Setup_Sparks(&collisionResult.hit, &zero, 20, 0);
					collisionResult.hit.vy = 730;
				}
				ispeed.vy -= 20;
				collisionResult.hit.vy += 30;
				Setup_Sparks(&collisionResult.hit, &ispeed, 4, 0);
				collisionResult.hit.vy -= 30;
				ispeed.vy += 20;
			}
			if (strikeVel > 0x28000)
			{
				Setup_Debris(&collisionResult.hit, &ispeed, 6, (car->id + 1) << 16);
				if (car->id == 0)
					SetPadVibration(1);
			}
			Start3DSound(2, 0, 0, collisionResult.hit.vx, -collisionResult.hit.vy, collisionResult.hit.vz);
		}

		if (strikeVel >= 0 && car->id != 23 && car->speed >= 10)
		{
			int region;
			int nose;
			zero.vx = collisionResult.hit.vx - cd[0].x.vx;
			zero.vz = collisionResult.hit.vz - cd[0].x.vz;
			nose = (cd[0].axis[0].vx * (collisionResult.hit.vx - cd[0].x.vx)
				+ cd[0].axis[0].vz * (collisionResult.hit.vz - cd[0].x.vz) + 2048) >> 12;
			if ((cd[0].axis[1].vx * (collisionResult.hit.vx - cd[0].x.vx)
				+ cd[0].axis[1].vz * (collisionResult.hit.vz - cd[0].x.vz) + 2048) >> 12 <= 0)
			{
				if (nose >= 261)
					region = 0;
				else
					region = (nose >= -259) ? 5 : 4;
			}
			else
			{
				if (nose >= 261)
					region = 1;
				else
					region = (nose >= -259) ? 2 : 3;
			}
			damage = strikeVel / 300;
			if (damage >= 2049)
				damage = 2048;
			ApplyDamage(car, region, damage - ((damage * car->damage[region]) >> 13), car->id == 0x17);
		}

		denom = (dx * collisionResult.surfNormal.vx
			+ dy * collisionResult.surfNormal.vy
			+ dz * collisionResult.surfNormal.vz + 2048) >> 12;
		denom = (110 * (dx * dx + dz * dz - denom * denom) + 2048) >> 12;
		denom += 4096;
		if (strikeVel <= 0x7F000)
		{
			if (denom == -4096)
				_break(7, 0);
			if (denom == -4097 && (strikeVel << 12) == (int)0x80000000)
				_break(6, 0);
			impulse = (strikeVel << 12) / denom;
		}
		else
		{
			if (denom == -4096)
				_break(7, 0);
			if (denom == -4097 && strikeVel == (int)0x80000000)
				_break(6, 0);
			impulse = (strikeVel / denom) << 12;
		}
		vx = impulse / 64 * (collisionResult.surfNormal.vx / 64);
		vy = impulse / 64 * (collisionResult.surfNormal.vy / 64);
		vz = impulse / 64 * (collisionResult.surfNormal.vz / 64);
		car->aacc[0] += (dy * vz + 2048) >> 12;
		car->aacc[0] -= (dz * vy + 2048) >> 12;
		car->aacc[1] += (dz * vx + 2048) >> 12;
		car->aacc[1] -= (dx * vz + 2048) >> 12;
		car->aacc[2] += (dx * vy + 2048) >> 12;
		car->aacc[2] -= (dy * vx + 2048) >> 12;
		car->st.v[7] += vx;
		car->st.v[8] += vy;
		car->st.v[9] += vz;
		goto noHit;
	}

	damage_object(cop, &ispeed);
	CheckMissionBuildingHit(&mission);
	if ((model->shape_flags & SHAPE_FLAG_TRANS) != 0)
	{
		Start3DSound(2, 0, 0, collisionResult.hit.vx, -collisionResult.hit.vy, collisionResult.hit.vz);
	}
	else
	{
		soundEntry = (VECTOR *)&unk_8AE8C;
		VECTOR *found = 0;
		if (animObjectNameTable != 0)
		{
			while (*((MODEL **)soundEntry) != model)
			{
				soundEntry = (VECTOR *)((char *)soundEntry + 5 * sizeof(void *));
				if (((MODEL **)soundEntry)[1] == 0)
					break;
			}
			if (*((MODEL **)soundEntry) == model)
				found = soundEntry;
		}
		if (found == 0)
			found = (VECTOR *)&unk_8AEB4;
		Start3DSoundVolPitch(-1, 0, ((int *)found)[2],
			collisionResult.hit.vx, -collisionResult.hit.vy, collisionResult.hit.vz,
			((int *)found)[3], ((int *)found)[4]);
	}

	car->where.t[0] = savedX;
	car->where.t[2] = savedZ;
	collisionResult.hit.vy += 30;
	Setup_Sparks(&collisionResult.hit, &ispeed, 10, 0);
	Setup_Debris(&collisionResult.hit, &ispeed, 5, 0);
	Setup_Debris(&collisionResult.hit, &ispeed, 5, 0x10000);
	result = 0;
	if (car->id == 0)
	{
		SetPadVibration(3);
		return 0;
	}
	return result;

noHit:
	car->where.t[0] -= (car->st.v[7] + 2048) >> 12;
	car->where.t[2] -= (car->st.v[9] + 2048) >> 12;
	return result;
}
