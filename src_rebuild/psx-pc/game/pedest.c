#include "driver.h"
/* Driver 1 PSX - the pedestrians: pinged in on the pavements and the chairs near the player,
   walking along the pavement round the road cells, looking at the player car, knocked over
   by cars. IDA folder: GAME\PEDEST.C, addresses 0x5D974-0x61220.
   Up to MAX_PEDESTRIANS in the fixed pedestrians[] array; pedestrian_list[] holds the free
   slots from pedestrian_count on. They are drawn by DrawCiv (motion_c.c). */

#include <stdint.h>
#include <string.h>

#include "../dr_types.h"


#define PED_PING_DIST		2000		/* no new pedestrian within this of another (squared below) */
#define PED_PING_DIST_WIDE	6000		/* ... or of one with PED_FLAG_WIDE_PING */
#define PED_PING_HEIGHT		2000		/* the start height, before the first MapHeight */
#define PED_PING_RADIUS_PSX	19			/* cells: the cutout_offsets ring of BuildJunctionPingInfo */

/* the walker ping ring radius in cells. The original ring (19 cells, about 28500) lies beyond
   PED_DESTROY_DIST, so most walkers are destroyed the frame they appear. */
#if ENABLE_GAME_FIXES
#define PED_PING_RADIUS		16			/* [A] about 24000: the walkers stay */
#else
#define PED_PING_RADIUS		PED_PING_RADIUS_PSX
#endif
#define PED_DESTROY_DIST	27016		/* destroyed this far from the player car (squared below) */
#define PED_INTEREST_RANGE	6000		/* the player car is interesting nearer than this (x + z) */
#define PED_INTEREST_LOOK	3000		/* the head turns to the car from this interest on */
#define PED_INTEREST_STARE	100000		/* NOTE: the head stays on the car only at exactly this */
#define PED_LOOK_AHEAD		500			/* the pavement test ahead of a walker */
#define PED_LOOK_ANGLE		1850		/* ... a bit to the right of straight on while turning */
#define PED_TURN_STEP		128			/* the turn per frame off the pavement */
#define PED_MAX_TURNS		32			/* doing_turn: turn steps before giving up */
#define PED_TURN_SETTLE		9			/* finished_turn: frames on the pavement before squaring up */
#define PED_KERB_NEAR		350			/* the path line from the cell centre, no road beside it */
#define PED_KERB_FAR		550			/* the path line from the cell centre, a road beside it */
#define PED_CAR_CLEAR		250			/* no pavement this near the player car */
#define PED_KERB_TEST		300			/* a pavement point has a road this near */
#define PED_GRAVITY			8
#define PED_FALL_SPEED		10			/* velocity.vy on the ground */
#define PED_FOOT_HEIGHT		40
#define PED_WALK_SPEED		10
#define PED_JOG_SPEED		30
#define PED_STOOD_UP_SPEED	20			/* a sitter knocked off the chair walks on at this */
#define PED_HIT_SPEED		25
#define PED_HIT_SPEED_FAST	50			/* once the knocked animation runs */
#define PED_SEAT_OFFSET		45			/* sitters are placed this far in front of the seat */
#define PED_CAMERA_REACH	19			/* PedReachedCameraTarget: within this of the camera target */
#define PED_COLLISION_SIZE	400			/* the half size of a car collision box */
#define PED_COLLISION_SIREN	1200		/* ... of the player's with the siren on */
#define PED_FELONY_HIT		1			/* the NoteFelony type for hitting a pedestrian */
#define PED_NO_SEAT_LEVEL	7			/* no sitters on this level */
#define SEAT_NEAR_MIN		11			/* a sitter is pinged in at this squared 4096-unit distance... */
#define SEAT_NEAR_RANGE		29			/* ... up to SEAT_NEAR_MIN + SEAT_NEAR_RANGE - 1 */
#define SEAT_TRIES			3

// [A] NOTE: inlined everywhere in the original. Walks at speed along dir.vy.
static void PedSetVelocity(PEDESTRIAN *pPed, int speed)
{
	pPed->velocity.vx = FIXEDH(speed * RSIN(pPed->dir.vy + 2048));
	pPed->velocity.vz = FIXEDH(speed * RCOS(pPed->dir.vy + 2048));
}

// [A] the road map cell centre of x, z
static void PedCellCentre(int x, int z, int *cx, int *cz)
{
	*cx = MAP_CELL_SIZE * ((x + RoadMapUnitXMid) / MAP_CELL_SIZE) + MAP_HALF_CELL - RoadMapUnitXMid;
	*cz = RoadMapUnitZMid - MAP_CELL_SIZE * ((RoadMapUnitZMid + MAP_HALF_CELL - z) / MAP_CELL_SIZE);
}

/* Data in address order. */

/* the body parts: the two bones, the size (width & 0x3F, OT bias >> 5), the end shifts
   (near & 0xF, far >> 4), the model drawn instead when close, the texture and its palette */
/* 0x8B70C */
PED_PART ped_parts[27] = {
	{ 10, 11, 0x52, 0x44, &gPed2HeadModelPtr, &head1_texture, 0 },
	{ 11, 8, 0x2A, 0x44, NULL, &chest1_texture, 23 },
	{ 15, 14, 0x13, 0x41, NULL, &arm1_texture, 24 },
	{ 14, 13, 0x10, 0x44, NULL, &forearm1_texture, 0 },
	{ 13, 12, 0x09, 0xF4, NULL, &forearm1_texture, 0 },
	{ 19, 18, 0x13, 0x41, NULL, &arm1_texture, 24 },
	{ 18, 17, 0x10, 0x44, NULL, &forearm1_texture, 0 },
	{ 17, 16, 0x09, 0xF4, NULL, &forearm1_texture, 0 },
	{ 7, 6, 0x1C, 0x44, NULL, &jeans_texture, 25 },
	{ 6, 5, 0x18, 0xF4, NULL, &jeans_texture, 25 },
	{ 4, 5, 0x0A, 0x3F, NULL, &arm1_texture, 0 },
	{ 3, 2, 0x1C, 0x44, NULL, &jeans_texture, 25 },
	{ 2, 1, 0x18, 0xF4, NULL, &jeans_texture, 25 },
	{ 0, 1, 0x0A, 0x3F, NULL, &arm1_texture, 0 },
	{ 11, 8, 0x28, 0x44, NULL, &chest1_texture, 23 },
	{ 11, 8, 0x28, 0x14, NULL, &chest1_texture, 23 },
	{ 11, 8, 0x23, 0x44, NULL, &chest1_texture, 23 },
	{ 19, 18, 0x12, 0x41, NULL, &arm1_texture, 24 },
	{ 18, 17, 0x12, 0x44, NULL, &arm1_texture, 24 },
	{ 15, 14, 0x12, 0x41, NULL, &arm1_texture, 24 },
	{ 14, 13, 0x12, 0x44, NULL, &arm1_texture, 24 },
	{ 15, 14, 0x0E, 0x44, NULL, &forearm1_texture, 0 },
	{ 19, 18, 0x0E, 0x44, NULL, &forearm1_texture, 0 },
	{ 6, 5, 0x12, 0xF4, NULL, &forearm1_texture, 0 },
	{ 2, 1, 0x12, 0xF4, NULL, &forearm1_texture, 0 },
	{ 3, 2, 0x92, 0x44, NULL, &forearm1_texture, 0 },
	{ 7, 6, 0x92, 0x44, NULL, &forearm1_texture, 0 },
};

/* the part lists of the looks; DrawCiv draws them in this order (the parts 0, 3, 8 and 11
   are left out far away, 6 is the head, 7 the chest) */
/* 0x8B8BC */
PED_PART *ped_part_tables_0[PED_PART_TABLE_SIZE] = {
	&ped_parts[13], &ped_parts[12], &ped_parts[11], &ped_parts[10], &ped_parts[9], &ped_parts[8], &ped_parts[0],
	&ped_parts[1], &ped_parts[4], &ped_parts[3], &ped_parts[2], &ped_parts[7], &ped_parts[6], &ped_parts[5], NULL
};

/* 0x8B8F8 */
PED_PART *ped_part_tables_1[PED_PART_TABLE_SIZE] = {
	&ped_parts[13], &ped_parts[12], &ped_parts[11], &ped_parts[10], &ped_parts[9], &ped_parts[8], &ped_parts[0],
	&ped_parts[14], &ped_parts[4], &ped_parts[20], &ped_parts[19], &ped_parts[7], &ped_parts[18], &ped_parts[17], NULL
};

/* 0x8B934 */
PED_PART *ped_part_tables_2[PED_PART_TABLE_SIZE] = {
	&ped_parts[13], &ped_parts[24], &ped_parts[11], &ped_parts[10], &ped_parts[23], &ped_parts[8], &ped_parts[0],
	&ped_parts[16], &ped_parts[4], &ped_parts[3], &ped_parts[21], &ped_parts[7], &ped_parts[6], &ped_parts[22], NULL
};

/* 0x8B970 */
PED_PART *ped_part_tables_3[PED_PART_TABLE_SIZE] = {
	&ped_parts[13], &ped_parts[24], &ped_parts[25], &ped_parts[10], &ped_parts[23], &ped_parts[26], &ped_parts[0],
	&ped_parts[15], &ped_parts[4], &ped_parts[3], &ped_parts[21], &ped_parts[7], &ped_parts[6], &ped_parts[22], NULL
};

/* 0x8B9AC */
PED_PART *ped_part_tables_4[PED_PART_TABLE_SIZE] = {
	&ped_parts[13], &ped_parts[12], &ped_parts[11], &ped_parts[10], &ped_parts[9], &ped_parts[8], &ped_parts[0],
	&ped_parts[1], &ped_parts[4], &ped_parts[3], &ped_parts[2], &ped_parts[7], &ped_parts[6], &ped_parts[5], NULL
};

/* mcsLookTargets (0x8B9E8) is in dms.c, mcsCameraParts (0x8B9F8) in minicut.c. */

// NOTE: the original table has this one entry; PedestrianRandomAction indexes it with 0..7
/* 0x8BA08 */
void (*pedRandomActionFuncs[1])(PEDESTRIAN *pPed) = {
	PedestrianActionInit_WalkToTarget
};

/* NOTE: 0x976B0 and 0x976B4 are never read; they lie between ThisMotion (motion_c.c data,
   defined in glaunch.c) and seated_count, the owner is a guess (it may be motion_c.c). */
static int pedest_unused_976B0;						/* 0x976B0 */
static int pedest_unused_976B4;						/* 0x976B4 */
int seated_count;									/* 0x976B8 */
int basic_car_interest;								/* 0x976BC */
int pedestrian_count;								/* 0x976C0 */
int num_collision_boxes;							/* 0x976C4 */
char ping_in_pedestrians;							/* 0x976C8 */
/* seated_pedestrian (0x976CC) is in main.c. */
PEDESTRIAN pedestrians[MAX_PEDESTRIANS];			/* 0xBFA7C */
CAR_DATA *collision_car_ptr[MAX_COLLISION_BOXES];	/* 0xC0250 */
CAR_COLLISION_BOX collision_box[MAX_COLLISION_BOXES];	/* 0xC0280 */
int pedestrian_list[MAX_PEDESTRIANS];				/* 0xC0340 */
PEDESTRIAN_ROADS pedestrian_roads;					/* 0xC0390 */
char gPlayerHitPedestrian;							/* 0xC6F01 */

// [0x5D974] [D]
void InitPedestrianMotion(PEDESTRIAN *pPed)
{
	int a, b;

	pPed->head_rot = 2048;
	pPed->dir.vx = 0;
	pPed->dir.vz = 0;

	a = Random(1);
	b = Random(1);

	pPed->frame1 = 0;
	pPed->velocity.vy = PED_FALL_SPEED;
	pPed->speed = PED_WALK_SPEED;
	pPed->pallet = a % 5 + 16 * (b % 5);

	if (pPed->type == PED_TYPE_JOGGER)
	{
		pPed->parts = ped_part_tables_2;
		pPed->speed = PED_JOG_SPEED;
		pPed->motion = (unsigned char *)MotionCaptureData[PED_MOTION_JOG];
	}
	else if (pPed->type == PED_TYPE_SEATED)
	{
		pPed->motion = (unsigned char *)MotionCaptureData[PED_MOTION_SIT];
	}
	else
	{
		pPed->motion = (unsigned char *)MotionCaptureData[PED_MOTION_WALK];
	}

	if (pPed->type == PED_TYPE_CUTSCENE)
	{
		pPed->parts = ped_part_tables_4;
		return;
	}

	if (pPed->type == PED_TYPE_JOGGER)
		return;

	// NOTE: Random(1) % 2 is never 2: ped_part_tables_3 is not used
	switch (Random(1) % 2)
	{
		case 0:
			pPed->parts = ped_part_tables_0;
			break;
		case 1:
			pPed->parts = ped_part_tables_1;
			break;
		case 2:
			pPed->parts = ped_part_tables_3;
			break;
	}
}

// [0x5DB30] [D]
void DrawAllPedestrians(void)
{
	PEDESTRIAN *pPed;
	int i;

	SetFrustrumMatrix();

	for (i = 0, pPed = pedestrians; i < MAX_PEDESTRIANS; i++, pPed++)
	{
		// NOTE: the position is passed as the CELL_OBJECT, as in the original
		if ((pPed->flags & PED_FLAG_ACTIVE) &&
			PositionVisible(&pPed->position) &&
			FrustrumCheck((CELL_OBJECT *)pPed, 300) != -1)
		{
			DrawCiv(pPed, i);
		}
	}
}

// [0x5EF08] [D]
int InitPedestrians(void)
{
	SEATED_PEDESTRIANS *seat;
	int i;

	memset(pedestrians, 0, sizeof(pedestrians));
	DestroyPedestrians();

	pedestrian_count = 0;

	for (i = 0; i < MAX_PEDESTRIANS; i++)
	{
		pedestrian_list[i] = i;
		pedestrians[i].index = i;
	}

	// free all the seats
	seated_count = 0;
	seat = seated_pedestrian;

	if (seat != NULL)
	{
		while (seat->rotation != SEAT_LIST_END)
		{
			seat->index = 0;
			seat++;
			seated_count++;
		}
	}

	seated_count = 0;
	ping_in_pedestrians = 1;

	return 1;
}

// [0x5EFD0] [D]
BOOL DestroyPedestrians(void)
{
	int i;

	// NOTE: the original destroys pedestrian_list[i] for an active pedestrians[i]
	for (i = 0; i < MAX_PEDESTRIANS; i++)
	{
		if (pedestrians[i].flags & PED_FLAG_ACTIVE)
			DestroyPedestrian(&pedestrians[pedestrian_list[i]]);
	}

	return 0;
}

// [0x5F06C] [D]
void DestroyPedestrian(PEDESTRIAN *pPed)
{
	SEATED_PEDESTRIANS *seat;

	pPed->flags = 0;
	pPed->dir.vz = 0;
	pPed->dir.vy = 0;
	pPed->dir.vx = 0;

	pedestrian_list[--pedestrian_count] = pPed->index;

	if (pPed->type == PED_TYPE_SEATED)
	{
		seat = &seated_pedestrian[pPed->seat_index];

		if (seat->index != 0)
			seat->index = 0;
	}
}

#if PED_PING_RADIUS != PED_PING_RADIUS_PSX
// [A] the path cells (no road) on a ring of PED_PING_RADIUS cells round the player car,
// as GetPingPoints does with cutout_offsets (BuildJunctionPingInfo) for path_ping_points.
// NOTE: always round car_data[0]; GetPingPoints uses the mission car while a mission is
// recorded or replayed.
static int PedGetPingPoints(XZPAIR *points)
{
	int angle, ox, oz, lastX, lastZ, cellX, cellZ, x, z, count;

	cellX = (car_data[0].location.vx + RoadMapUnitXMid) / MAP_CELL_SIZE;
	cellZ = (RoadMapUnitZMid + MAP_HALF_CELL - car_data[0].location.vz) / MAP_CELL_SIZE;

	count = 0;
	lastX = lastZ = 0;

	for (angle = 0; angle < ANGLE_CIRCLE && count < MAX_PING_POINTS; angle += 32)
	{
		ox = (RSIN(angle) * PED_PING_RADIUS + 2048) >> 12;
		oz = (RCOS(angle) * PED_PING_RADIUS + 2048) >> 12;

		if (ox == lastX && oz == lastZ)
			continue;

		lastX = ox;
		lastZ = oz;

		x = (cellX + ox) * MAP_CELL_SIZE + MAP_HALF_CELL - RoadMapUnitXMid;
		z = RoadMapUnitZMid - (cellZ + oz) * MAP_CELL_SIZE;

		if (ROADS_GetRoadOrJunction(x, z) != ROAD_NONE)
			continue;

		points[count].x = x;
		points[count].z = z;
		count++;
	}

	return count;
}
#endif

// [0x5F0EC] [D] [A]
// NOTE: with ENABLE_GAME_FIXES the walkers are pinged in on a nearer ring (PED_PING_RADIUS)
void PingInPedestrians(void)
{
	XZPAIR *point;
	PEDESTRIAN *pPed;
	int i, j, dx, dz, dist, slot, numPoints;
	ROUTE_DATA route;
#if PED_PING_RADIUS != PED_PING_RADIUS_PSX
	XZPAIR pedPingPoints[MAX_PING_POINTS];

	point = pedPingPoints;
	numPoints = PedGetPingPoints(pedPingPoints);
#else
	point = path_ping_points;
	numPoints = num_path_ping_points;
#endif

	FindSeated();

	for (i = numPoints; i > 0; i--, point++)
	{
		if (pedestrian_count >= MAX_PEDESTRIANS)
			return;

		// skip the points near another pedestrian
		for (j = 0; j < MAX_PEDESTRIANS; j++)
		{
			if ((pedestrians[j].flags & PED_FLAG_ACTIVE) == 0)
				continue;

			dx = pedestrians[j].position.vx - point->x;
			dz = pedestrians[j].position.vz - point->z;
			dist = dx * dx + dz * dz;

			if (pedestrians[j].flags & PED_FLAG_WIDE_PING)
			{
				if (dist < PED_PING_DIST_WIDE * PED_PING_DIST_WIDE)
					break;
			}
			else if (dist < PED_PING_DIST * PED_PING_DIST)
			{
				break;
			}
		}

		if (j < MAX_PEDESTRIANS)
			continue;

		slot = pedestrian_list[pedestrian_count++];
		pedestrians[slot].flags = PED_FLAG_ACTIVE;

		// NOTE: the original checks for slot -1 here, which pedestrian_list never holds
		pPed = &pedestrians[slot];
		pPed->doing_turn = 0;
		pPed->position.vx = point->x;
		pPed->position.vz = point->z;
		pPed->position.vy = PED_PING_HEIGHT;

		pedestrian_roads.pos = ROADS_GetRoadOrJunction(pPed->position.vx, pPed->position.vz);
		pedestrian_roads.north = ROADS_GetRoadOrJunction(pPed->position.vx, pPed->position.vz - MAP_CELL_SIZE);
		pedestrian_roads.south = ROADS_GetRoadOrJunction(pPed->position.vx, pPed->position.vz + MAP_CELL_SIZE);
		pedestrian_roads.east = ROADS_GetRoadOrJunction(pPed->position.vx + MAP_CELL_SIZE, pPed->position.vz);
		pedestrian_roads.west = ROADS_GetRoadOrJunction(pPed->position.vx - MAP_CELL_SIZE, pPed->position.vz);

		// joggers on the grass
		ROADS_GetRouteData(pPed->position.vx, pPed->position.vz, &route);

		if ((Random(1) & 1) == 0 && (modelpointers[route.type]->flags2 & MODEL_FLAG_GRASS))
		{
			pPed->type = PED_TYPE_JOGGER;
			pPed->speed = PED_JOG_SPEED;
		}
		else
		{
			pPed->type = PED_TYPE_WALKER;
			pPed->speed = PED_WALK_SPEED;
		}

		if ((slot & 3) == 0)
			pPed->flags |= PED_FLAG_BIG;

		PedestrianActionInit_WalkToTarget(&pedestrians[slot]);

		pPed->dir.vy &= 0x3FF;
	}
}

// [0x5F3F8] [D]
void HandlePedestrians(void)
{
	PEDESTRIAN *pPed;
	CAR_DATA *cp;
	int i, speed, dir, turnCheck, finished, turn;
	int hitSpeed, vx, vz, angle, dx, dz;

	basic_car_interest = (car_data[0].wheel_speed >> 10) + car_data[0].totalDamage;

	BuildCarCollisionBox();

	if (ping_in_pedestrians)
		PingInPedestrians();

	for (i = 0, pPed = pedestrians; i < MAX_PEDESTRIANS; i++, pPed++)
	{
		if ((pPed->flags & PED_FLAG_ACTIVE) == 0)
			continue;

		CalculatePedestrianInterest(pPed);

		if (pPed->flags & PED_FLAG_CAMERA_TARGET)
		{
			PedReachedCameraTarget(pPed, &mcsData);
		}
		else
		{
			if ((pPed->flags & PED_FLAG_KNOCKED) == 0)
			{
				// NOTE: the original calls it twice
				CalculatePedestrianInterest(pPed);

				if (pPed->type != PED_TYPE_SEATED)
				{
					// keep on the pavement: look ahead, turn while it runs out
					speed = pPed->speed;
					turnCheck = pPed->doing_turn == 0 && pPed->finished_turn == PED_TURN_SETTLE;

					dir = pPed->dir.vy + (turnCheck ? 2048 : PED_LOOK_ANGLE);

					if (IsPavement(pPed->position.vx + FIXEDH(PED_LOOK_AHEAD * RSIN(dir)),
								   pPed->position.vz + FIXEDH(PED_LOOK_AHEAD * RCOS(dir))))
					{
						finished = pPed->finished_turn;
						pPed->doing_turn = 0;
						pPed->finished_turn = finished + 1;

						// back on the pavement for a while: square up to the road grid
						if (finished >= PED_TURN_SETTLE)
						{
							pPed->dir.vy = (pPed->dir.vy + 512) & 0xFC00;
							PedSetVelocity(pPed, speed);
							pPed->finished_turn = PED_TURN_SETTLE;
						}
					}
					else
					{
						// choose the side to turn to once
						if (turnCheck)
						{
							dir = pPed->dir.vy + 2560;

							if (IsPavement(pPed->position.vx + FIXEDH(PED_LOOK_AHEAD * RSIN(dir)),
										   pPed->position.vz + FIXEDH(PED_LOOK_AHEAD * RCOS(dir))))
								pPed->flags |= PED_FLAG_TURN_RIGHT;
							else
								pPed->flags &= ~PED_FLAG_TURN_RIGHT;
						}

						turn = (pPed->flags & PED_FLAG_TURN_RIGHT) ? PED_TURN_STEP : -PED_TURN_STEP;

						if (pPed->doing_turn >= PED_MAX_TURNS)
						{
							PedSetVelocity(pPed, speed);
						}
						else
						{
							SetPedestrianTurn(pPed, turn);
							pPed->doing_turn++;
						}

						pPed->finished_turn = 0;
					}
				}
			}

			cp = FindCarHittingPedestrian(pPed);

			if (cp != NULL)
			{
				hitSpeed = PED_HIT_SPEED;

				if (cp == &car_data[0] && (pPed->flags & PED_FLAG_KNOCKED) == 0)
				{
					NoteFelony(&felonyData, PED_FELONY_HIT, gPlayerSirenOn ? FELONY_SCALE / 2 : FELONY_SCALE);
					gPlayerHitPedestrian = 1;
				}

				// thrown along the car, to the side the pedestrian is on
				vx = cp->st.n.linearVelocity[0];
				vz = cp->st.n.linearVelocity[2];

				dx = cp->location.vx - pPed->position.vx;
				dz = cp->location.vz - pPed->position.vz;

				angle = FIXEDH(vz * dx - vx * dz + 2048) >= 0 ? 2048 : 0;
				angle -= ratan2(vz, vx);

				pPed->dir.vy = angle & 0xFFF;
				pPed->velocity.vy = 0;

				if (pPed->flags & PED_FLAG_KNOCKED)
					hitSpeed = pPed->frame1 < 3 ? PED_HIT_SPEED : PED_HIT_SPEED_FAST;

				PedSetVelocity(pPed, hitSpeed);

				if ((pPed->flags & PED_FLAG_KNOCKED) == 0)
				{
					pPed->frame1 = 0;
					pPed->motion = (unsigned char *)MotionCaptureData[PED_MOTION_KNOCKED];
				}

				pPed->flags |= PED_FLAG_KNOCKED;

				if (pPed->type == PED_TYPE_SEATED)
				{
					seated_pedestrian[pPed->seat_index].index = -1;
					pPed->type = PED_TYPE_WALKER;
					pPed->speed = PED_STOOD_UP_SPEED;
				}
			}
		}

		switch (pPed->type)
		{
			case PED_TYPE_WALKER:
			case PED_TYPE_JOGGER:
			case PED_TYPE_CUTSCENE:
				j__PedestrianAction_WalkToTarget(pPed);
				break;
			case PED_TYPE_SEATED:
				j__StepPedestrianAnimation(pPed);
				break;
		}

		if (pPed->flags & PED_FLAG_ACTIVE)
		{
			dx = pPed->position.vx - car_data[0].location.vx;
			dz = pPed->position.vz - car_data[0].location.vz;

			// NOTE: DestroyPedestrian is inlined here in the original
			if (dx * dx + dz * dz > PED_DESTROY_DIST * PED_DESTROY_DIST)
				DestroyPedestrian(pPed);
		}
	}
}

// [0x5FA9C] [D]
void CalculatePedestrianInterest(PEDESTRIAN *pPed)
{
	int x, z, dist, interest;

	x = pPed->position.vx - car_data[0].location.vx;
	z = pPed->position.vz - car_data[0].location.vz;

	dist = (x < 0 ? -x : x) + (z < 0 ? -z : z);
	interest = (dist <= PED_INTEREST_RANGE ? PED_INTEREST_RANGE - dist : 0) + basic_car_interest;

	if (pPed->flags & PED_FLAG_KNOCKED)
	{
		pPed->head_rot = -ratan2(z, x) - 1024;
		return;
	}

	if (interest < PED_INTEREST_LOOK && (pPed->flags & PED_FLAG_CAMERA_TARGET) == 0)
	{
		pPed->head_rot = pPed->dir.vy + 2048;
		return;
	}

	pPed->interest = interest;
	pPed->head_rot = -ratan2(z, x) - 1024;

	// NOTE: as in the original the head turns back to the front unless the interest is
	// exactly PED_INTEREST_STARE and the car is not behind
	if (interest != PED_INTEREST_STARE || (unsigned int)(((pPed->dir.vy - pPed->head_rot + 2048) & 0xFFF) - 1201) < 0x69F)
		pPed->head_rot = pPed->dir.vy + 2048;
}

// [0x5FBE0] [D]
int CalcPedestrianDirection(int last_dir, int wx, int wz, IVECTOR *target)
{
	int dirs, count, n, bit, cx, cz;

	// the sides of the cell without a road
	dirs = 0;
	count = 0;

	if (pedestrian_roads.west == ROAD_NONE)
	{
		dirs = PED_DIR_WEST;
		count = 1;
	}

	if (pedestrian_roads.east == ROAD_NONE)
	{
		dirs |= PED_DIR_EAST;
		count++;
	}

	if (pedestrian_roads.north == ROAD_NONE)
	{
		dirs |= PED_DIR_NORTH;
		count++;
	}

	if (pedestrian_roads.south == ROAD_NONE)
	{
		dirs |= PED_DIR_SOUTH;
		count++;
	}

	// keep going the same way, else a random one of them
	if (dirs & last_dir)
	{
		dirs &= last_dir;
	}
	else if (count >= 2)
	{
		n = Random(0) % count + 1;
		bit = 16;

		if (n != 0)
		{
			do
			{
				bit >>= 1;

				if (dirs & bit)
					n--;
			} while (n != 0);
		}

		dirs &= bit;
	}

	cx = (wx + RoadMapUnitXMid) / MAP_CELL_SIZE;
	cz = (RoadMapUnitZMid + MAP_HALF_CELL - wz) / MAP_CELL_SIZE;

	switch (dirs)
	{
		case PED_DIR_EAST:
			target->vx = MAP_CELL_SIZE * (cx + 1) + MAP_HALF_CELL - RoadMapUnitXMid;
			target->vz = RoadMapUnitZMid - MAP_CELL_SIZE * cz;
			break;
		case PED_DIR_NORTH:
			target->vx = MAP_CELL_SIZE * cx + MAP_HALF_CELL - RoadMapUnitXMid;
			target->vz = RoadMapUnitZMid - MAP_CELL_SIZE * (cz + 1);
			break;
		case PED_DIR_SOUTH:
			target->vx = MAP_CELL_SIZE * cx + MAP_HALF_CELL - RoadMapUnitXMid;
			target->vz = RoadMapUnitZMid - MAP_CELL_SIZE * (cz - 1);
			break;
		case PED_DIR_WEST:
			// NOTE: the original moves the target by half a cell more on z only here
			target->vx = MAP_CELL_SIZE * (cx - 1) + MAP_HALF_CELL - RoadMapUnitXMid;
			target->vz = RoadMapUnitZMid - (MAP_CELL_SIZE * cz + MAP_HALF_CELL);
			break;
	}

	target->vy = 0;

	return dirs;
}

// [0x5FECC] [D]
void PedestrianRandomAction(PEDESTRIAN *pPed)
{
	int action;

	// NOTE: no callers; actions 1..7 read past the one entry of pedRandomActionFuncs
	action = Random(0) % 8;

	switch (pPed->type)
	{
		case 1:
		case PED_TYPE_WALKER:
		case PED_TYPE_JOGGER:
		case PED_TYPE_CUTSCENE:
		case 5:
			pedRandomActionFuncs[action](pPed);
			break;
	}
}

// [0x5FF70] [D]
void j__PedestrianAction_WalkToTarget(PEDESTRIAN *pPed)
{
	PedestrianAction_WalkToTarget(pPed);
}

// [0x5FF90] [D]
void j__StepPedestrianAnimation(PEDESTRIAN *pPed)
{
	StepPedestrianAnimation(pPed);
}

// [0x5FFB0] [D]
void PedestrianActionInit_WalkToTarget(PEDESTRIAN *pPed)
{
	int dir;

	dir = CalcPedestrianDirection(0, pPed->position.vx, pPed->position.vz, &pPed->target);

	if (dir != 0)
	{
		pPed->last_dir = dir;

		CorrectPathPosition(pPed, &pPed->position);
		CorrectTargetPosition(pPed, &pPed->target);
		CorrectPedDirection(pPed);

		InitPedestrianMotion(pPed);
	}
	else
	{
		// NOTE: DestroyPedestrian is inlined here in the original
		DestroyPedestrian(pPed);
	}
}

// [0x6009C] [D]
void CorrectPathPosition(PEDESTRIAN *pPed, IVECTOR *position)
{
	int cx, cz;
	int north, south, west, east;

	PedCellCentre(position->vx, position->vz, &cx, &cz);

	north = ROADS_GetRoadOrJunction(cx, cz - MAP_CELL_SIZE);
	south = ROADS_GetRoadOrJunction(cx, cz + MAP_CELL_SIZE);
	west = ROADS_GetRoadOrJunction(cx - MAP_CELL_SIZE, cz);
	east = ROADS_GetRoadOrJunction(cx + MAP_CELL_SIZE, cz);

	// walk along the side of the cell, further out when there is a road beside it
	switch (pPed->last_dir)
	{
		case PED_DIR_EAST:
			if ((unsigned int)south > 0x7FFF)
			{
				pPed->flags &= ~PED_FLAG_ROAD_SIDE;
				position->vz = cz - PED_KERB_NEAR;
			}
			else
			{
				pPed->flags |= PED_FLAG_ROAD_SIDE;
				position->vz = cz + PED_KERB_FAR;
			}
			break;
		case PED_DIR_NORTH:
			if ((unsigned int)east > 0x7FFF)
			{
				pPed->flags &= ~PED_FLAG_ROAD_SIDE;
				position->vx = cx - PED_KERB_NEAR;
			}
			else
			{
				pPed->flags |= PED_FLAG_ROAD_SIDE;
				position->vx = cx + PED_KERB_FAR;
			}
			break;
		case PED_DIR_SOUTH:
			if ((unsigned int)west > 0x7FFF)
			{
				pPed->flags &= ~PED_FLAG_ROAD_SIDE;
				position->vx = cx + PED_KERB_NEAR;
			}
			else
			{
				pPed->flags |= PED_FLAG_ROAD_SIDE;
				position->vx = cx - PED_KERB_FAR;
			}
			break;
		case PED_DIR_WEST:
			if ((unsigned int)north > 0x7FFF)
			{
				pPed->flags &= ~PED_FLAG_ROAD_SIDE;
				position->vz = cz + PED_KERB_NEAR;
			}
			else
			{
				pPed->flags |= PED_FLAG_ROAD_SIDE;
				position->vz = cz - PED_KERB_FAR;
			}
			break;
	}
}

// [0x60328] [D]
void CorrectTargetPosition(PEDESTRIAN *pPed, IVECTOR *target)
{
	int cx, cz;

	PedCellCentre(target->vx, target->vz, &cx, &cz);

	// the original looks up the four roads around the cell and does not use them
	ROADS_GetRoadOrJunction(cx, cz - MAP_CELL_SIZE);
	ROADS_GetRoadOrJunction(cx, cz + MAP_CELL_SIZE);
	ROADS_GetRoadOrJunction(cx - MAP_CELL_SIZE, cz);
	ROADS_GetRoadOrJunction(cx + MAP_CELL_SIZE, cz);

	switch (pPed->last_dir)
	{
		case PED_DIR_WEST:
			target->vx = cx - PED_KERB_FAR;
			target->vz = cz - PED_KERB_FAR;
			// NOTE: falls through to PED_DIR_EAST in the original
		case PED_DIR_EAST:
			target->vx = cx + PED_KERB_FAR;
			target->vz = cz + PED_KERB_FAR;
			break;
		case PED_DIR_NORTH:
			target->vx = cx - PED_KERB_NEAR;
			target->vz = cz - PED_KERB_NEAR;
			break;
		case PED_DIR_SOUTH:
			target->vx = cx + PED_KERB_NEAR;
			target->vz = cz + PED_KERB_NEAR;
			break;
	}
}

// [0x604B0] [D]
// NOTE: no callers; 1 for the types PedestrianRandomAction acts on, else -1
int sub_604B0(PEDESTRIAN *pPed)
{
	switch (pPed->type)
	{
		case 1:
		case PED_TYPE_WALKER:
		case PED_TYPE_JOGGER:
		case PED_TYPE_CUTSCENE:
		case 5:
			return 1;
	}

	return -1;
}

// [0x604F8] [D]
void CorrectPedDirection(PEDESTRIAN *pPed)
{
	int dz;

	// NOTE: the original keeps the distance to the target in position.pad, field_10 and field_14
	pPed->position.pad = pPed->target.vx - pPed->position.vx;
	dz = pPed->target.vz - pPed->position.vz;

	pPed->dir.vx = 0;
	pPed->dir.vz = 0;

	pPed->field_14 = dz;
	pPed->field_10 = pPed->target.vy - pPed->position.vy;

	pPed->dir.vy = (-ratan2(dz, pPed->position.pad) - 1024) & 0xFFF;

	PedSetVelocity(pPed, pPed->speed);
}

// [0x605D8] [D] [A]
// NOTE: the traffic car boxes use car_data[i - 1] for civilian_ai_data[i] (car i + 1) as in
// the original; for i 0 the original reads before car_data, the host skips that box.
void BuildCarCollisionBox(void)
{
	CAR_DATA *cp;
	int i, size, count, x, z;

	size = gPlayerSirenOn ? PED_COLLISION_SIREN : PED_COLLISION_SIZE;

	// two boxes for the player car, ahead along the velocity
	x = car_data[0].location.vx + (car_data[0].st.n.linearVelocity[0] >> 8);
	z = car_data[0].location.vz + (car_data[0].st.n.linearVelocity[2] >> 8);

	collision_box[0].min_x = x - size;
	collision_box[0].min_z = z - size;
	collision_box[0].max_x = x + size;
	collision_box[0].max_z = z + size;

	x = car_data[0].location.vx + (car_data[0].st.n.linearVelocity[0] >> 9);
	z = car_data[0].location.vz + (car_data[0].st.n.linearVelocity[2] >> 9);

	collision_box[1].min_x = x - size;
	collision_box[1].min_z = z - size;
	collision_box[1].max_x = x + size;
	collision_box[1].max_z = z + size;

	collision_car_ptr[0] = &car_data[0];
	collision_car_ptr[1] = &car_data[0];

	count = 2;

	// a quarter of the traffic each frame
	for (i = CameraCnt & 3; i < MAX_CIV_AI_DATA; i += 4)
	{
		if (civilian_ai_data[i].ctrlState == 0)
			continue;

#ifndef PSX
		if (i == 0)
			continue;
#endif

		cp = &car_data[i - 1];

		size = gPlayerSirenOn ? PED_COLLISION_SIREN : PED_COLLISION_SIZE;

		x = cp->location.vx + (cp->st.n.linearVelocity[0] >> 8);
		z = cp->location.vz + (cp->st.n.linearVelocity[2] >> 8);

		collision_box[count].min_x = x - size;
		collision_box[count].min_z = z - size;
		collision_box[count].max_x = x + size;
		collision_box[count].max_z = z + size;

		collision_car_ptr[count] = cp;
		count++;
	}

	num_collision_boxes = count;
}

// [0x607AC] [D]
CAR_DATA *FindCarHittingPedestrian(PEDESTRIAN *pPed)
{
	int i;

	for (i = 0; i < num_collision_boxes; i++)
	{
		if (PointInCollisionBox(&pPed->position, &collision_box[i]))
			return collision_car_ptr[i];
	}

	return NULL;
}

// [0x60840] [D]
int PointInCollisionBox(IVECTOR *pos, CAR_COLLISION_BOX *box)
{
	return pos->vx >= box->min_x && pos->vx <= box->max_x &&
		   pos->vz >= box->min_z && pos->vz <= box->max_z;
}

// [0x608A4] [D]
void StepPedestrianAnimation(PEDESTRIAN *pPed)
{
	unsigned char *motion;

	if (pPed->wait != 0)
	{
		pPed->wait--;
		return;
	}

	motion = pPed->motion;
	pPed->frame1 += motion[1];

	// a random pause at the end of the loop
	if (pPed->frame1 >= 2 * (motion[0] - 1))
	{
		pPed->frame1 = 0;
		pPed->wait = Random(1);
	}
}

// [0x60920] [D]
void PedestrianAction_WalkToTarget(PEDESTRIAN *pPed)
{
	unsigned char *motion;
	int ground;

	if (pauseflag)
		return;

	pPed->position.vx += pPed->velocity.vx;
	pPed->position.vz += pPed->velocity.vz;

	ground = PED_FOOT_HEIGHT - MapHeight(&pPed->position);

	// fall to the ground (y is down)
	if (pPed->position.vy < ground || (pPed->flags & PED_FLAG_KNOCKED))
	{
		pPed->position.vy += pPed->velocity.vy;
		pPed->velocity.vy += PED_GRAVITY;
	}

	if (ground < pPed->position.vy)
	{
		pPed->position.vy = ground;
		pPed->velocity.vy = PED_FALL_SPEED;
	}

	if (pPed->flags & PED_FLAG_KNOCKED)
	{
		// flung off fast, then slowing down
		if (pPed->frame1 == 2)
		{
			pPed->velocity.vx *= 2;
			pPed->velocity.vz *= 2;
		}
		else if (pPed->frame1 == 14)
		{
			pPed->velocity.vx >>= 1;
			pPed->velocity.vz >>= 1;
		}

		// back on the feet
		if (pPed->frame1 >= 2 * (pPed->motion[0] - 2))
		{
			NewTarget(pPed);

			if (pPed->type == PED_TYPE_WALKER)
				pPed->motion = (unsigned char *)MotionCaptureData[PED_MOTION_WALK];
			else
				pPed->motion = (unsigned char *)MotionCaptureData[PED_MOTION_JOG];

			pPed->flags &= ~PED_FLAG_KNOCKED;
		}
	}

	motion = pPed->motion;
	pPed->frame1 += motion[1];

	if (2 * (motion[0] - 1) < pPed->frame1)
		pPed->frame1 = 0;
}

// [0x60AD4] [D]
BOOL IsPavement(int x, int z)
{
	if (car_data[0].location.vx - PED_CAR_CLEAR < x && x < car_data[0].location.vx + PED_CAR_CLEAR &&
		car_data[0].location.vz - PED_CAR_CLEAR < z && z < car_data[0].location.vz + PED_CAR_CLEAR)
		return 0;

	// off the road, with a road near
	if (ROADS_GetRoadOrJunction(x, z) != ROAD_NONE)
		return 0;

	// NOTE: the original tests (x - 300, z + 300) twice and never (x + 300, z + 300)
	return (short)ROADS_GetRoadOrJunction(x - PED_KERB_TEST, z - PED_KERB_TEST) > 0 ||
		   (short)ROADS_GetRoadOrJunction(x + PED_KERB_TEST, z - PED_KERB_TEST) > 0 ||
		   (short)ROADS_GetRoadOrJunction(x - PED_KERB_TEST, z + PED_KERB_TEST) > 0 ||
		   (short)ROADS_GetRoadOrJunction(x - PED_KERB_TEST, z + PED_KERB_TEST) > 0;
}

// [0x60C18] [D]
void SetPedestrianTurn(PEDESTRIAN *pPed, int turn)
{
	pPed->dir.vy = (pPed->dir.vy + turn) & 0xFFF;

	// step back and walk on the new way
	pPed->position.vz -= pPed->velocity.vz;
	pPed->position.vx -= pPed->velocity.vx;

	PedSetVelocity(pPed, pPed->speed);
}

// [0x60C9C] [D]
void PedReachedCameraTarget(PEDESTRIAN *pPed, MCS_DATA *mcs)
{
	int speed, dx, dz;

	speed = pPed->speed;

	dz = mcs->cameras[0].end.position.vz - pPed->position.vz;
	dx = mcs->cameras[0].end.position.vx - pPed->position.vx;

	if (mcs->look_target == &pPed->position && (mcs->cameras[0].flags & MCS_CAMERA_FOLLOW_MASK) == MCS_CAMERA_FOLLOW_TARGET)
		SetMCSCameraProgress(mcs->cameras, &pPed->position);

	if (dx >= -PED_CAMERA_REACH && dx <= PED_CAMERA_REACH && dz >= -PED_CAMERA_REACH && dz <= PED_CAMERA_REACH)
	{
		// NOTE: DestroyPedestrian is inlined here in the original
		DestroyPedestrian(pPed);
		mcs->num_actors--;
	}

	// walk on to the camera target
	pPed->dir.vy = (-ratan2(dz, dx) - 1024) & 0xFFF;
	PedSetVelocity(pPed, speed);
}

// [0x60E4C] [D]
SEATED_PEDESTRIANS *FindSeated(void)
{
	SEATED_PEDESTRIANS *seat;
	int tries, dx, dz;

	if (GameLevel == PED_NO_SEAT_LEVEL)
		return NULL;

	if (seated_pedestrian == NULL)
		return NULL;

	// NOTE: the original passes the low byte of the seated_pedestrian pointer; it differs on the host
	if ((Random((char)(intptr_t)seated_pedestrian) & 1) == 0)
		return NULL;

	tries = SEAT_TRIES;

	while (1)
	{
		seat = &seated_pedestrian[++seated_count];

		if (seat->rotation == SEAT_LIST_END)
		{
			seated_count = 0;
			seat = seated_pedestrian;
		}

		// a free seat not too near and not too far
		if (seat->index == 0)
		{
			tries--;

			dx = (seat->x - car_data[0].location.vx) >> 12;
			dz = (seat->z - car_data[0].location.vz) >> 12;

			if ((unsigned int)(dx * dx + dz * dz - SEAT_NEAR_MIN) < SEAT_NEAR_RANGE)
				break;
		}

		if (tries == 0)
			return NULL;
	}

	add_seated(seat, seated_count);

	return seat;
}

// [0x60F54] [D]
void add_seated(SEATED_PEDESTRIANS *seat, unsigned char seatIndex)
{
	PEDESTRIAN *pPed;
	int slot;

	if (pedestrian_count >= MAX_PEDESTRIANS)
		return;

	slot = pedestrian_list[pedestrian_count++];

	pPed = &pedestrians[slot];
	pPed->flags = PED_FLAG_ACTIVE;

	// NOTE: the original checks for slot -1 here, which pedestrian_list never holds
	seat->index = slot + 1;

	pPed->type = PED_TYPE_SEATED;
	pPed->speed = 0;
	pPed->velocity.vx = 0;
	pPed->velocity.vy = 0;
	pPed->velocity.vz = 0;
	pPed->dir.vy = seat->rotation;

	pPed->position.vx = seat->x - ((PED_SEAT_OFFSET * RSIN(seat->rotation)) >> 11);
	pPed->position.vz = seat->z - ((PED_SEAT_OFFSET * RCOS(seat->rotation)) >> 11);
	pPed->position.vy = -MapHeight(&pedestrians[slot].position);

	pPed->index = slot;
	pPed->seat_index = seatIndex;

	InitPedestrianMotion(&pedestrians[slot]);
}

// [0x610A4] [D]
void NewTarget(PEDESTRIAN *pPed)
{
	int speed, dir;

	speed = pPed->speed + 7;

	// turn until there is pavement ahead
	while (1)
	{
		dir = pPed->dir.vy + 2048;

		if (IsPavement(pPed->position.vx + ((125 * RSIN(dir)) >> 9),
					   pPed->position.vz + ((125 * RCOS(dir)) >> 9)))
			break;

		pPed->dir.vy += PED_TURN_STEP;

		if (++pPed->doing_turn >= PED_MAX_TURNS)
			return;
	}

	pPed->position.vx -= pPed->velocity.vx;
	pPed->position.vz -= pPed->velocity.vz;

	PedSetVelocity(pPed, speed);

	pPed->doing_turn = PED_MAX_TURNS;
}

// [0x61214] [D]
void ProcessChairLump(SEATED_PEDESTRIANS *chairLump)
{
	seated_pedestrian = chairLump;
}
