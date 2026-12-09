#include "driver.h"
/* Driver 1 PSX - car to building collisions and car damage.
   IDA folder: GAME\BCOLLIDE.C, addresses 0x3F2E0-0x40BAC.

   A building box (BUILDING_BOX, from objcoll.c) and the car are tested as two rectangles on the
   ground (CDATA2D, separating axes). On a hit the car is moved back to the time of the hit
   (bFindCollisionTime, binary search over the frame's movement), pushed out along the normal of
   the face it hit and given an impulse; smashable objects are knocked over instead.
   Damage goes to one of six zones of the car (by the hit position against the car's axes).
   The camera (car 25) is a box of the camera distance; bcollided2d gives its overlap. */

#include <stdlib.h>
#include <string.h>

#include "../dr_types.h"
// [A] psx-pc: #include "../utils/debugoverlay.h" - not in psx-pc (the PsyCross host build only)

#define CAR_DAMAGE_MAX			4095	/* CAR_DATA.damage[] cap per region */
#define CAR_BOX_HALF_LENGTH		520		/* the car's half length (cd[0].length[0]) */
#define CAR_BOX_HALF_WIDTH		169
#define PURSUER_BOX_HALF_WIDTH	138		/* a pursuer (fourWheelDrive 1) is narrower */
#define DAMAGE_REGION_NOSE		(CAR_BOX_HALF_LENGTH / 2)	/* front / back regions beyond +-260 along the car */
#define DAMAGE_MIN_STRIKE		4096	/* DamageCar3D: no damage below this strike velocity */
#define PLAYER_DAMAGE_MAX		1143	/* DamageCar3D: the player's damage per hit */
#define BUILDING_HIT_HEIGHT		60		/* the hit point above the car's origin */
#define BUILDING_DAMAGE_MAX		2048	/* the damage of one building hit (strikeVel / 300) */
#define BUILDING_SMASH_STRIKE	0x5000	/* sparks, leaves and the sound above this strike velocity */
#define BUILDING_DEBRIS_STRIKE	0x28000	/* debris above this */
#define BUILDING_DAMAGE_SPEED	10		/* the car is damaged from this speed on */

/* Data in address order. */
int player_damage_factor;				/* 0x977B0 */
CDATA2D cd[2];							/* 0xB70C4 */
CRET2D collisionResult;					/* 0xB7184 */
char gPlayerCarDamaged;					/* 0xC6F00 */

// [0x3f2e0] [D]
int bcollided2d(CDATA2D *body)
{
	int ac, as;
	int dtheta;
	int isCamera;
	int xover, zover;
	int FE, tmp;
	IVECTOR delta;
	int i, j, k;

	dtheta = (short)(body[1].theta - body[0].theta);

	ac = RSIN((dtheta + 1024) & 0x7FF);
	as = RSIN(dtheta & 0x7FF);

	// the camera box has a negative width: give it a thin one and work out the overlap
	isCamera = 0;

	if (body[0].length[1] < 0)
	{
		isCamera = 1;
		body[0].length[1] = 5;
	}

	i = 2;
	while (i--)
	{
		body[i].axis[0].vx = RSIN(body[i].theta);
		body[i].axis[0].vz = RCOS(body[i].theta);
		body[i].axis[1].vx = body[i].axis[0].vz;
		body[i].axis[1].vz = -body[i].axis[0].vx;
	}

	delta.vx = body[0].x.vx - body[1].x.vx;
	delta.vz = body[0].x.vz - body[1].x.vz;

	// separating axes of each body, against the extent of the other one (j)
	i = 2;
	for (;;)
	{
		j = i & 1;

		if (!i--)
			break;

		k = 2;
		while (k--)
		{
			body[i].dist[k] = (delta.vx * body[i].axis[k].vx + delta.vz * body[i].axis[k].vz + 2048) >> 12;
			body[i].limit[k] = ((ac * body[j].length[k] + as * body[j].length[1 - k] + 2048) >> 12) + body[i].length[k];

			if (body[i].dist[k] > body[i].limit[k] || body[i].dist[k] < -body[i].limit[k])
				return 0;
		}
	}

	if (isCamera)
	{
		FE = ABS(ABS(body[1].dist[0]) - ABS(body[1].limit[0])) << 12;

		tmp = (body[0].axis[0].vx * body[1].axis[0].vx + body[0].axis[0].vz * body[1].axis[0].vz + 2048) >> 12;
		tmp = ABS(tmp);

		if (tmp > 10)
			xover = FE / tmp;
		else
			xover = -1;

		FE = ABS(ABS(body[1].dist[1]) - ABS(body[1].limit[1])) << 12;

		tmp = (body[0].axis[0].vx * body[1].axis[1].vx + body[0].axis[0].vz * body[1].axis[1].vz + 2048) >> 12;
		tmp = ABS(tmp);

		if (tmp > 10)
			zover = FE / tmp;
		else
			zover = xover;

		if (xover < 0 || zover < xover)
			gCameraBoxOverlap = zover;
		else
			gCameraBoxOverlap = xover;
	}

	return 1;
}

// [0x3f658] [D]
int bFindCollisionPoint(CDATA2D *body, CRET2D *collisionResult)
{
	int smallest;
	int besti, bestk;
	int sign, sign0, sign1;
	int i, j, k;

	besti = 0;
	bestk = 0;
	sign = 0;

	smallest = body[0].limit[0] + 1;

	i = 2;
	while (i--)
	{
		k = 2;
		while (k--)
		{
			if (body[i].limit[k] - body[i].dist[k] < smallest)
			{
				smallest = body[i].limit[k] - body[i].dist[k];
				besti = i;
				bestk = k;
				sign = (i == 1) ? 1 : -1;
			}

			if (body[i].limit[k] + body[i].dist[k] < smallest)
			{
				smallest = body[i].limit[k] + body[i].dist[k];
				besti = i;
				bestk = k;
				sign = (i != 1) ? 1 : -1;
			}
		}
	}

	j = besti ^ 1;

	// NOTE: the sign tests have no >> 12 in the binary, unlike PC
	if (body[besti].axis[bestk].vx * body[j].axis[0].vx + body[besti].axis[bestk].vz * body[j].axis[0].vz + 2048 >= 0)
		sign0 = -sign;
	else
		sign0 = sign;

	if (body[besti].axis[bestk].vx * body[j].axis[1].vx + body[besti].axis[bestk].vz * body[j].axis[1].vz + 2048 >= 0)
		sign1 = -sign;
	else
		sign1 = sign;

	collisionResult->hit.vx = ((sign0 * body[j].length[0] * body[j].axis[0].vx
		+ sign1 * body[j].length[1] * body[j].axis[1].vx
		+ 2048) >> 12)
		+ body[j].x.vx;

	collisionResult->hit.vz = ((sign0 * body[j].length[0] * body[j].axis[0].vz
		+ sign1 * body[j].length[1] * body[j].axis[1].vz
		+ 2048) >> 12)
		+ body[j].x.vz;

	collisionResult->penetration = smallest;

	if (besti != 0)
		sign = -sign;

	collisionResult->surfNormal.vx = sign * body[besti].axis[bestk].vx;
	collisionResult->surfNormal.vy = 0;
	collisionResult->surfNormal.vz = sign * body[besti].axis[bestk].vz;

	// NOTE: the binary leaves the normal's axis vz in v0; the callers don't use it
	return body[besti].axis[bestk].vz;
}

// [0x3f88c] [D]
int bFindCollisionTime(CDATA2D *cd, CRET2D *collisionResult)
{
	CDATA2D original[2];
	int hit;
	int neverfree;
	int time, step;
	int i, q;

	hit = 1;
	neverfree = 1;
	time = ONE;
	step = 2048;

	i = 2;
	while (i--)
	{
		original[i].x.vx = cd[i].x.vx;
		original[i].x.vz = cd[i].x.vz;
		original[i].theta = cd[i].theta;

		q = 2;
		while (q--)
		{
			original[i].limit[q] = cd[i].limit[q];
			original[i].dist[q] = cd[i].dist[q];
		}
	}

	// binary search for the time of the hit: halve the frame's movement each step, back while
	// they overlap, forward while they don't
	q = 8;
	while (q--)
	{
		i = 2;
		while (i--)
		{
			cd[i].vel.vx >>= 1;
			cd[i].vel.vz >>= 1;
			cd[i].avel >>= 1;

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
		{
			time -= step;
		}
		else
		{
			time += step;
			neverfree = 0;
		}

		hit = bcollided2d(cd);

		if (q)
			step >>= 1;
	}

	if (hit)
	{
		if (neverfree)
		{
			i = 2;
			while (i--)
			{
				cd[i].x.vx = original[i].x.vx;
				cd[i].x.vz = original[i].x.vz;
				cd[i].theta = original[i].theta;

				bcollided2d(cd);
			}

			time = ONE;
		}
	}
	else
	{
		i = 2;
		while (i--)
		{
			cd[i].x.vx += cd[i].vel.vx;
			cd[i].x.vz += cd[i].vel.vz;
			cd[i].theta += cd[i].avel;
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
	int *pRegion;
	int symRegion;
	int half;

	pRegion = &cp->damage[region];

	if (cp == &car_data[0])
	{
		gPlayerCarDamaged = 1;
		value = (value * player_damage_factor + 2048) >> 12;
	}

	// NOTE: fourWheelDrive 1 is a cop car (D2 tests CONTROL_TYPE_PURSUER_AI)
	if (cp->fourWheelDrive == 1)
	{
		if (gDifficulty == 1)
			value = value * 12 / 16;
		else if (gDifficulty == 2)
			value = value * 7 / 16;
	}

	if (!fakeDamage)
		cp->totalDamage += value;

	*pRegion += value;

	if (*pRegion > CAR_DAMAGE_MAX)
		*pRegion = CAR_DAMAGE_MAX;

	// the region on the other side of the car gets at least half
	switch (region)
	{
		case 0:
			symRegion = 1;
			break;
		case 1:
			symRegion = 0;
			break;
		case 3:
			symRegion = 4;
			break;
		case 4:
			symRegion = 3;
			break;
		default:
			symRegion = -1;
			break;
	}

	if (symRegion != -1)
	{
		pRegion = &cp->damage[symRegion];
		half = value >> 1;

		if (*pRegion < half)
		{
			if (!fakeDamage)
				cp->totalDamage += half - *pRegion;

			*pRegion = half;
		}
	}

	if (cp->totalDamage < 0)
		cp->totalDamage = 0x7FFF;
}

// [0x3fc98] [D]
int DamageCar3D(CAR_DATA *cp, LONGVECTOR *delta, int strikeVel, CAR_DATA *pOtherCar)
{
	int nose, door;
	int region;
	int value;
	char fakeDamage;

	if (strikeVel < DAMAGE_MIN_STRIKE)
		return 0;

	nose = ((*delta)[0] * cp->where.m[0][2] + (*delta)[1] * cp->where.m[1][2] + (*delta)[2] * cp->where.m[2][2] + 2048) >> 12;
	door = ((*delta)[0] * cp->where.m[0][0] + (*delta)[1] * cp->where.m[1][0] + (*delta)[2] * cp->where.m[2][0] + 2048) >> 12;

	// the car box is 2 * 520 long: front / back regions beyond +-260
	if (door <= 0)
	{
		if (nose > DAMAGE_REGION_NOSE)
			region = 0;
		else
			region = (nose > -DAMAGE_REGION_NOSE) ? 5 : 4;
	}
	else
	{
		if (nose > DAMAGE_REGION_NOSE)
			region = 1;
		else
			region = (nose > -DAMAGE_REGION_NOSE) ? 2 : 3;
	}

	if (cp->id == 0)
	{
		value = (strikeVel / 350 + 512) * 3 / 8;

		if (value > PLAYER_DAMAGE_MAX)
			value = PLAYER_DAMAGE_MAX;
	}
	else
	{
		value = (strikeVel / 400 + 1024) * 7 / 8;
	}

	// two cop cars hitting each other don't count; the recording car only for the player
	fakeDamage = 1;

	if (cp->id == MISSION_CAR_ID)
	{
		fakeDamage = (pOtherCar->id != 0);
	}
	else if (cp->id == 0 || pOtherCar->id == 0
		|| !civilian_ai_data[cp->id - 1].IsCopCar
		|| !civilian_ai_data[pOtherCar->id - 1].IsCopCar)
	{
		fakeDamage = 0;
	}

	ApplyDamage(cp, region, value, fakeDamage);

	return 1;
}

// [0x3ff0c] [D] [A]
BOOL CarBuildingCollision(CAR_DATA *cp, BUILDING_BOX *building, CELL_OBJECT *cop)
{
	MODEL *model;
	int hit;
	int oldx, oldz;
	int lever[3], reaction[3], pointVel[3];
	int dot, denom;
	int strikeVel;
	int nose, door;
	int region;
	int damage;
	int rnd;
	IVECTOR velocity;
	IVECTOR LeafPosition;
	IVECTOR lamp_velocity;
	SMASHABLE_OBJECT *sip, *match;

	model = modelpointers[cop->type];

	if (ABS(cp->where.t[1] + building->pos.vy) > building->height / 2)
		return 0;

	if (cop->pos.vx == OBJECT_SMASHED_MARK)
		return 0;

	if (model->shape_flags & SHAPE_FLAG_NOCOLLIDE)
		return 0;

	oldx = cp->where.t[0];
	oldz = cp->where.t[2];

	// NOTE: the body starts where the car is, the car is moved to the end of the frame (PC
	// starts the body at the end of the frame)
	cd[0].x.vx = oldx;
	cd[0].x.vz = oldz;
	cd[0].theta = cp->direction;

	if (cp->id == CAMERA_CAR_ID)
	{
		// the camera: a box from the camera to the car, the negative width asks for the overlap
		cd[0].vel.vx = 0;
		cd[0].vel.vz = 0;
		cd[0].length[1] = -1;
		cd[0].length[0] = gCameraDistance / 2;
	}
	else
	{
		cd[0].vel.vx = (cp->st.n.linearVelocity[0] + 2048) >> 12;
		cd[0].vel.vz = (cp->st.n.linearVelocity[2] + 2048) >> 12;

		cp->where.t[0] += cd[0].vel.vx;
		cp->where.t[2] += cd[0].vel.vz;

		cd[0].length[0] = CAR_BOX_HALF_LENGTH;

		if (cp->fourWheelDrive == 1)
			cd[0].length[1] = PURSUER_BOX_HALF_WIDTH;
		else
			cd[0].length[1] = CAR_BOX_HALF_WIDTH;
	}

	cd[0].avel = (5 * ((cp->st.n.angularVelocity[1] + 2048) >> 12)) >> 5;

	cd[1].x.vx = building->pos.vx;
	cd[1].x.vz = building->pos.vz;

	cd[1].theta = building->theta;
	cd[1].length[0] = building->xsize;
	cd[1].length[1] = building->zsize;

	cd[1].vel.vx = 0;
	cd[1].vel.vz = 0;

	cd[1].avel = 0;

	hit = bcollided2d(cd);

#if defined(COLLISION_DEBUG) && !defined(PSX)
	// [A] REDRIVER2: the car (blue) and the building box (red on a hit, else yellow)
	if (gShowCollisionDebug == 1)
	{
		static CVECTOR bbcv = { 0, 0, 250 };
		static CVECTOR rrcv = { 250, 0, 0 };
		static CVECTOR yycv = { 250, 250, 0 };

		Debug_AddBox2D(&cd[0], cp->where.t[1], &bbcv);
		Debug_AddBox2D(&cd[1], cp->where.t[1], hit ? &rrcv : &yycv);
	}
#endif

	if (cp->id == CAMERA_CAR_ID)
		return hit != 0;

	if (!hit)
	{
		cp->where.t[0] -= (cp->st.n.linearVelocity[0] + 2048) >> 12;
		cp->where.t[2] -= (cp->st.n.linearVelocity[2] + 2048) >> 12;
		return 0;
	}

	bFindCollisionTime(cd, &collisionResult);
	bFindCollisionPoint(cd, &collisionResult);

	collisionResult.surfNormal.vx = -collisionResult.surfNormal.vx;
	collisionResult.surfNormal.vy = 0;
	collisionResult.surfNormal.vz = -collisionResult.surfNormal.vz;

	collisionResult.hit.vy = cp->where.t[1] + BUILDING_HIT_HEIGHT;

	// out of the building
	cp->where.t[0] += (collisionResult.surfNormal.vx * collisionResult.penetration + 2048) >> 12;
	cp->where.t[2] += (collisionResult.surfNormal.vz * collisionResult.penetration + 2048) >> 12;

	lever[0] = collisionResult.hit.vx - cp->where.t[0];
	lever[1] = collisionResult.hit.vy - cp->where.t[1];
	lever[2] = collisionResult.hit.vz - cp->where.t[2];

	reaction[0] = (lever[2] * cp->st.n.angularVelocity[1] - lever[1] * cp->st.n.angularVelocity[2] + 2048) >> 12;
	reaction[1] = (lever[0] * cp->st.n.angularVelocity[2] - lever[2] * cp->st.n.angularVelocity[0] + 2048) >> 12;
	reaction[2] = (lever[1] * cp->st.n.angularVelocity[0] - lever[0] * cp->st.n.angularVelocity[1] + 2048) >> 12;

	reaction[0] += cp->st.n.linearVelocity[0];
	reaction[1] += cp->st.n.linearVelocity[1];
	reaction[2] += cp->st.n.linearVelocity[2];

	strikeVel = -(reaction[0] / 256 * (collisionResult.surfNormal.vx / 16)
		+ reaction[1] / 256 * (collisionResult.surfNormal.vy / 16)
		+ reaction[2] / 256 * (collisionResult.surfNormal.vz / 16));

	if (strikeVel > 0)
	{
		if (cp->id == 0)
		{
			NoteFelony(&felonyData,
				(model->flags2 & MODEL_FLAG_SMASHABLE) ? FELONY_TYPE_DAMAGE_PROPERTY : FELONY_TYPE_HIT_BUILDING,
				(strikeVel >= 32) ? FELONY_SCALE : strikeVel * 128);
		}

		collisionResult.hit.vy = -collisionResult.hit.vy;

		velocity.vx = cp->st.n.linearVelocity[0] / ONE;
		velocity.vy = -17;
		velocity.vz = cp->st.n.linearVelocity[2] / ONE;

		if (model->flags2 & MODEL_FLAG_SMASHABLE)
		{
			damage_object(cop, &velocity);
			CheckMissionBuildingHit(&mission);

			if (model->shape_flags & SHAPE_FLAG_TRANS)
			{
				Start3DSound(2, 0, 0, collisionResult.hit.vx, -collisionResult.hit.vy, collisionResult.hit.vz);
			}
			else
			{
				match = NULL;

				for (sip = smashable; sip->name; sip++)
				{
					// NOTE: modelIdx holds the MODEL pointer in D1
					if ((MODEL *)sip->modelIdx == model)
					{
						match = sip;
						break;
					}
				}

				// NOTE: the default is smashable[2] (CONE1_TASTIC) in the binary
				if (!match)
					match = &smashable[2];

				Start3DSoundVolPitch(-1, 0, match->sound,
					collisionResult.hit.vx, -collisionResult.hit.vy, collisionResult.hit.vz,
					match->volume, match->pitch);
			}

			// the car goes on through it
			cp->where.t[0] = oldx;
			cp->where.t[2] = oldz;

			collisionResult.hit.vy += 30;

			Setup_Sparks(&collisionResult.hit, &velocity, 10, 0);
			Setup_Debris(&collisionResult.hit, &velocity, 5, 0);
			Setup_Debris(&collisionResult.hit, &velocity, 5, 0x10000);

			if (cp->id == 0)
				SetPadVibration(3);

			return 0;
		}

		if (strikeVel > BUILDING_SMASH_STRIKE && (unsigned int)(cp->wheel_speed + 16000) > 32000)
		{
			if (model->flags2 & MODEL_FLAG_TREE)
			{
				rnd = rand();

				LeafPosition.vx = collisionResult.hit.vx;
				// NOTE: [A] psx-pc: hit.vy is turned to the drawing's y (down) above; the original turns it
				// again, so on a hill the leaves and the birds came out under the ground
				LeafPosition.vy = collisionResult.hit.vy - ((rnd & 0xFE) + 600);
				LeafPosition.vz = collisionResult.hit.vz;

				AddLeaf(&LeafPosition, 3, 1);

				// NOTE: [A] psx-pc: as in REDRIVER2 every second hit (the PSX: 1 of 16), up to 8 birds. The PSX
				// height is kept (below the leaves): the tops of the trees are above the picture
				if ((rnd & 1) == 0)
				{
					LeafPosition.vy += 100;
					CreateBirds(&LeafPosition, (rnd >> 8) & 7);
				}
			}
			else
			{
				// NOTE: damage_lamp gets the CELL_OBJECT pointer as the lamp id; the sparks
				// leave hit.vy at 730, as in the binary
				if (gNight
					&& (modelpointers[gLastModelCollisionCheck]->flags2 & MODEL_FLAG_LAMP)
					&& damage_lamp((int)cop))
				{
					memset(&lamp_velocity, 0, sizeof(lamp_velocity));

					collisionResult.hit.vy = -730;
					Setup_Sparks(&collisionResult.hit, &lamp_velocity, 20, 0);
					collisionResult.hit.vy = 730;
				}

				velocity.vy -= 20;
				collisionResult.hit.vy += 30;

				Setup_Sparks(&collisionResult.hit, &velocity, 4, 0);

				collisionResult.hit.vy -= 30;
				velocity.vy += 20;
			}

			if (strikeVel > BUILDING_DEBRIS_STRIKE)
			{
				Setup_Debris(&collisionResult.hit, &velocity, 6, (cp->id + 1) << 16);

				if (cp->id == 0)
					SetPadVibration(1);
			}

			Start3DSound(2, 0, 0, collisionResult.hit.vx, -collisionResult.hit.vy, collisionResult.hit.vz);
		}

		// DamageCar, inlined
		if (cp->id != MISSION_CAR_ID && cp->speed >= BUILDING_DAMAGE_SPEED)
		{
			nose = (cd[0].axis[0].vx * (collisionResult.hit.vx - cd[0].x.vx) + cd[0].axis[0].vz * (collisionResult.hit.vz - cd[0].x.vz) + 2048) >> 12;
			door = (cd[0].axis[1].vx * (collisionResult.hit.vx - cd[0].x.vx) + cd[0].axis[1].vz * (collisionResult.hit.vz - cd[0].x.vz) + 2048) >> 12;

			if (door <= 0)
			{
				if (nose > DAMAGE_REGION_NOSE)
					region = 0;
				else
					region = (nose > -DAMAGE_REGION_NOSE) ? 5 : 4;
			}
			else
			{
				if (nose > DAMAGE_REGION_NOSE)
					region = 1;
				else
					region = (nose > -DAMAGE_REGION_NOSE) ? 2 : 3;
			}

			damage = strikeVel / 300;

			if (damage > BUILDING_DAMAGE_MAX)
				damage = BUILDING_DAMAGE_MAX;

			ApplyDamage(cp, region, damage - ((damage * cp->damage[region]) >> 13), cp->id == MISSION_CAR_ID);
		}

		// the impulse along the normal
		dot = (collisionResult.surfNormal.vx * lever[0]
			+ collisionResult.surfNormal.vy * lever[1]
			+ collisionResult.surfNormal.vz * lever[2]
			+ 2048) >> 12;

		denom = ((110 * (lever[0] * lever[0] + lever[2] * lever[2] - dot * dot) + 2048) >> 12) + ONE;

		if (strikeVel > 0x7F000)
			strikeVel = (strikeVel / denom) << 12;
		else
			strikeVel = (strikeVel << 12) / denom;

		pointVel[0] = strikeVel / 64 * (collisionResult.surfNormal.vx / 64);
		pointVel[1] = strikeVel / 64 * (collisionResult.surfNormal.vy / 64);
		pointVel[2] = strikeVel / 64 * (collisionResult.surfNormal.vz / 64);

		cp->aacc[0] += (lever[1] * pointVel[2] + 2048) >> 12;
		cp->aacc[0] -= (lever[2] * pointVel[1] + 2048) >> 12;

		cp->aacc[1] += (lever[2] * pointVel[0] + 2048) >> 12;
		cp->aacc[1] -= (lever[0] * pointVel[2] + 2048) >> 12;

		cp->aacc[2] += (lever[0] * pointVel[1] + 2048) >> 12;
		cp->aacc[2] -= (lever[1] * pointVel[0] + 2048) >> 12;

		cp->st.n.linearVelocity[0] += pointVel[0];
		cp->st.n.linearVelocity[1] += pointVel[1];
		cp->st.n.linearVelocity[2] += pointVel[2];
	}

	// back to the start of the frame: the time step moves the car
	cp->where.t[0] -= (cp->st.n.linearVelocity[0] + 2048) >> 12;
	cp->where.t[2] -= (cp->st.n.linearVelocity[2] + 2048) >> 12;

	return 1;
}
