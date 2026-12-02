#include "driver.h"
/* IDA folder: GAME\AI.C, addresses 0x1250C-0x4C938.
   Driver 1 PSX - civilian traffic AI, roads, junctions and roadblocks.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* AI tuning constants, values from the original binary (engine limits live in dr1limits.h). */
#define CIV_MAX_SPEED			130	/* the speed traffic approaches junctions and unparks at (lane_max_speeds[0]) */
#define BRAKE_SPEED_DIVISOR		24	/* ControlSpeed: the approach speed at a stop is distAhead / 24 */
#define MIN_TRAFFIC_SPEED		5
#define TURN_REACH_MARGIN		700	/* CivilianState_TURNING: begin the turn this far before the target */
#define TURN_STEER_NEAR			128	/* direction error within which the wheels track the target angle */
#define TURN_ALIGNED			64	/* direction error within which the turn is finished */
#define TURN_MAX_STEER			512
#define SWERVE_WHEEL_ANGLE		575
#define PARK_CHANCE_MASK		0x1F	/* Random(id) & 0x1F == id: one car in 32 tries to park */
#define LANE_CHANGE_CHANCE_MASK	7	/* (Random(id) - id) & 7 == 0: one car in 8 tries to change lanes */
#define PARK_DISTAHEAD_MIN		18000	/* the road ahead must be this clear before parking */
#define PARK_ALONG_MIN			3000
#define PARK_SPOT_OFFSET_X		494	/* the parking spot inside the map cell, from the lane centre */
#define PARK_SPOT_OFFSET_Z		446
#define PARK_CELL_CLEAR			8	/* a car within this many cells keeps a parking spot busy */
#define LANE_CHANGE_CELL_CLEAR	5
#define ROADBLOCK_MIN_LENGTH	20	/* Roads[].Length minimum for a road to be blocked */
#define ROADBLOCK_DISTAHEAD_MIN	30000	/* the road ahead of the block must be this long */
#define ROADBLOCK_PLAYER_OFFSET	30000	/* the block is placed this far from the player */
#define ROADBLOCK_LIFETIME		450
#define ROADBLOCK_CELL_CLEAR	3	/* a car within this many cells vetoes the block spot */
#define ROADBLOCK_CAR_SPACING	MAP_HALF_CELL
#define ROADBLOCK_LATERAL_1		MAP_CELL_SIZE	/* lateral spread at difficulty 1 */
#define ROADBLOCK_LATERAL_2		1750	/* difficulty 2 */
#define SPAWN_CAR_Y				-250	/* the ground height AddRoadBlockCar spawns cars at */
#define ANGLE_JITTER_BASE		1536	/* the Random & 0x3FF jitter is subtracted from this */
#define ISONEWAY_SPECIAL		0x80	/* IsOneWay >= 0x80 marks special roads; the low bits pick the node pair */
#define TRAFFIC_IDLE_FRAMES		20	/* an unhit parked car sleeps after this many frames */

/* CIV_STATE.stateFlags bit roles (partly decoded: 0x40 is the headlights, set from gLightsOn) */
#define STATEFLAGS_NEW_TARGET	1	/* a lane/parking target was set (TryChangingLanes, TryParkingCar) */
#define STATEFLAGS_BUSY			9	/* bits 0+3: a special target is being followed */
#define STATEFLAGS_PARKING_IN	0x11	/* NEW_TARGET + the kerb spot bit */
#define STATEFLAGS_PARKING_OUT	0x23	/* NEW_TARGET + bits 1 and 5, leaving a parking spot */
#define STATEFLAGS_LIGHTS_ON	0x40


/* Data in address order (0x852FC..0x99B08). All are global in the IDB. */
/* NOTE: untyped int[4] tables in the IDB (unk_852FC, unk_8530C); the D2 names. The values are
   the same as REDRIVER2's lane_max_speeds / brake_distances. Rename in the IDB if you like. */
int lane_max_speeds[4] = { 130, 162, 194, 226 };		/* 0x852FC */
int brake_distances[4] = { 3500, 3600, 3700, 3800 };	/* 0x8530C */

/* NOTE: the table holds the state functions as the IDB types them; EMPTY, LEADING and LEADREC
   take no argument and the swerving/turning/blocking states return int, so they are cast. */
CIV_STATE_CALLBACK CivilianStateFunction[11] = {
	(CIV_STATE_CALLBACK)CivilianState_EMPTY,			// CIVSTATE_EMPTY
	CivilianState_PARKED,								// CIVSTATE_PARKED
	CivilianState_MOVING,								// CIVSTATE_MOVING
	(CIV_STATE_CALLBACK)CivilianState_TURNING,			// CIVSTATE_TURNING
	CopState_PURSUIT,									// CIVSTATE_PURSUIT
	(CIV_STATE_CALLBACK)CivilianState_SWERVING_LEFT,	// CIVSTATE_SWERVING_LEFT
	(CIV_STATE_CALLBACK)CivilianState_SWERVING_RIGHT,	// CIVSTATE_SWERVING_RIGHT
	(CIV_STATE_CALLBACK)CivilianState_LEADING,			// CIVSTATE_LEADING
	(CIV_STATE_CALLBACK)CivilianState_LEADREC,			// CIVSTATE_LEADREC
	(CIV_STATE_CALLBACK)CivilianState_BLOCKING,			// CIVSTATE_BLOCKING
	(CIV_STATE_CALLBACK)CivilianState_EMPTY,
};													/* 0x8539C */
CAR_DATA *LastCopCar;								/* 0x96FC0 */
unsigned char num_civilian_ai_cars;					/* 0x96FC4 */
int num_ai_cars_inactive;							/* 0x96FCC */
int lastRemovedCarFrame;							/* 0x96FD0 */
int num_road_ping_points;							/* 0x96FD4 */
int num_path_ping_points;							/* 0x96FD8 */
short PlayerLastRoad;								/* 0x96FE8 */
int num_ai_cars_active;								/* 0x96FEC */
int lastRemovedCarSlot;								/* 0x96FF0 */
int RequestCopCar;									/* 0x96FF4 */
short pre_rotated_boxes[256][4][2];					/* 0x978B0 */
unsigned char slowCarFlags[24];						/* 0x988B0 */
CIV_STATE civilian_ai_data[MAX_CIV_AI_DATA];		/* 0x98950 */
ROADBLOCK Roadblock;								/* 0x99120 */
int barrelRegionOrigins[5][2];						/* 0x99158 */
PING_POINT road_ping_points[MAX_PING_POINTS];					/* 0x99180 */
XZPAIR path_ping_points[MAX_PING_POINTS];						/* 0x99720 */
int numCarsOnRoad1;									/* 0x99AE0 */
int numCarsOnRoad2;									/* 0x99AE4 */
int numCarsOnRoad3;									/* 0x99AE8 */
int numCarsOnRoad4;									/* 0x99AEC */
unsigned char civilian_slots[24];					/* 0x99AF0 */
short cutout_offsets[MAX_PING_POINTS][2];						/* 0x99B08 */

// [0x1250C] [D]
// The corners (x, z) of a car's box (360 x 900) rotated for every fourth direction.
// NOTE: 256 entries, so the table only covers the directions 0..1020 (PC: 1024 entries).
BOOL BuildPreRotatedBoxes(void)
{
	int i, c, s;

	for (i = 0; i < 256; i++)
	{
		c = RSIN(i * 4 + 1024);
		s = RSIN(i * 4);

		pre_rotated_boxes[i][0][0] = (-180 * c - 450 * s) >> 12;
		pre_rotated_boxes[i][0][1] = (-180 * s + 450 * c) >> 12;
		pre_rotated_boxes[i][1][0] = (180 * c - 450 * s) >> 12;
		pre_rotated_boxes[i][1][1] = (180 * s + 450 * c) >> 12;
		pre_rotated_boxes[i][2][0] = (-180 * c + 450 * s) >> 12;
		pre_rotated_boxes[i][2][1] = (-180 * s - 450 * c) >> 12;
		pre_rotated_boxes[i][3][0] = (180 * c + 450 * s) >> 12;
		pre_rotated_boxes[i][3][1] = (180 * s - 450 * c) >> 12;
	}

	return 0;
}

// [0x1262C] [D]
// Caches "a slow car is in my way" in slowCarFlags[id], redone every other frame: every active
// car within reach has its pre-rotated box tested against the box built around this car - half
// 180 along the car axis for a turning car at a junction (300 otherwise), reach to the sides
// (speed + 400 turning, else 16 * speed + 1750).
// NOTE: the per-car records are read as in CarHitByPlayer (see felony.c and the
// CivRecord macro in ai.h): record i of 23 is civilian_ai_data[i - 1] for i >= 1,
// seen as its first shorts (id, ctrlState).
int SlowCarInWayCheck(CIV_STATE *ai)
{
	FELONY_DELAY *record;
	short *box;
	int corner[8];
	int cx[4], cz[4];
	int id, reach, half, built, angle, sin, cos;
	int planeA, planeFar, planeSide, planeOrigin;
	int dx, dz, ox, oz, oX, oZ, dir, otherId, i, k;

	id = ai->id;
	if (((CameraCnt ^ id) & 1) != 0)
		return slowCarFlags[id];

	if (ai->ctrlState == CIVSTATE_TURNING && ai->turnDir != 0)
	{
		half = 180;
		reach = ai->speed + 400;
	}
	else
	{
		half = 300;
		reach = 16 * ai->speed + 1750;
	}

	ox = car_data[id + 1].location.vx;
	oz = car_data[id + 1].location.vz;
	built = 0;
	sin = 0;
	cos = 0;
	planeA = 0;
	planeFar = 0;
	planeSide = 0;
	planeOrigin = 0;

	for (i = 0; i < MAX_CIV_CARS + 1; i++)
	{
		record = CivRecord(i);
		otherId = LOBYTE(record->current);

		if (i == 0 && (ReplayMode == 3 || ReplayMode == 6 || (unsigned int)(ReplayMode - 1) < 2))
			continue;

		if (i != 0 && (HIBYTE(record->current) == 0 || otherId == id))
			continue;

		if (i != 0)
		{
			oX = car_data[otherId + 1].location.vx;
			oZ = car_data[otherId + 1].location.vz;
			dx = oX - ox;
		}
		else
		{
			oX = car_data[0].location.vx;
			oZ = car_data[0].location.vz;
			dx = oX - ox;
		}

		if (dx < 0 ? ox - oX >= reach : dx >= reach)
			continue;

		dz = oZ - oz;
		if (dz < 0 ? oz - oZ >= reach : dz >= reach)
			continue;

		if (built == 0)
		{
			built = 1;
			angle = 2 * (-car_data[id + 1].direction & 0xFFF);
			cos = rcossin_tbl[angle + 1];
			sin = rcossin_tbl[angle];
			planeA = -cos * (((-half * cos) >> 12) + ox) + -sin * (((-half * sin) >> 12) + oz);
			planeFar = cos * (((half * cos) >> 12) + ox) + sin * (((half * sin) >> 12) + oz);
			planeSide = -sin * (((reach * -sin) >> 12) + ox) + cos * (((reach * cos) >> 12) + oz);
			planeOrigin = sin * ox + -cos * oz;
		}

		// the corners of the other car's box, rotated into our frame
		dir = -((i != 0) ? car_data[otherId + 1].direction : car_data[0].direction);
		box = pre_rotated_boxes[(dir & 0x3FF) / 4][0];
		switch (dir & 0xC00)
		{
		case 0x400:
			for (k = 0; k < 4; k++)
			{
				corner[2 * k] = -box[2 * k + 1];
				corner[2 * k + 1] = box[2 * k];
			}
			break;
		case 0x800:
			for (k = 0; k < 4; k++)
			{
				corner[2 * k] = -box[2 * k];
				corner[2 * k + 1] = -box[2 * k + 1];
			}
			break;
		case 0xC00:
			for (k = 0; k < 4; k++)
			{
				corner[2 * k] = box[2 * k + 1];
				corner[2 * k + 1] = -box[2 * k];
			}
			break;
		default:
			for (k = 0; k < 4; k++)
			{
				corner[2 * k] = box[2 * k];
				corner[2 * k + 1] = box[2 * k + 1];
			}
			break;
		}

		for (k = 0; k < 4; k++)
		{
			cx[k] = corner[2 * k] + oX;
			cz[k] = corner[2 * k + 1] + oZ;
		}

		// separated when a face plane is past all four corners
		if ((planeA < -cos * cx[0] + -sin * cz[0]
			&& planeA < -cos * cx[1] + -sin * cz[1]
			&& planeA < -cos * cx[2] + -sin * cz[2]
			&& planeA < -cos * cx[3] + -sin * cz[3])
			|| (planeFar < cos * cx[0] + sin * cz[0]
			&& planeFar < cos * cx[1] + sin * cz[1]
			&& planeFar < cos * cx[2] + sin * cz[2]
			&& planeFar < cos * cx[3] + sin * cz[3])
			|| (planeSide < -sin * cx[0] + cos * cz[0]
			&& planeSide < -sin * cx[1] + cos * cz[1]
			&& planeSide < -sin * cx[2] + cos * cz[2]
			&& planeSide < -sin * cx[3] + cos * cz[3]))
			continue;

		if (planeOrigin >= sin * cx[0] + -cos * cz[0]
			|| planeOrigin >= sin * cx[1] + -cos * cz[1]
			|| planeOrigin >= sin * cx[2] + -cos * cz[2]
			|| planeOrigin >= sin * cx[3] + -cos * cz[3])
		{
			slowCarFlags[id] = 1;
			return 1;
		}
	}

	slowCarFlags[id] = 0;
	return 0;
}

// [0x12E98] [D]
// 1 when the target road is not safe to enter: another turning car is already negotiating our
// junction (with checkJunction), or one takes our target road through the same node, or a slow
// car (speed < 30) is entering it close to the junction (3000, 6000 for a turning car).
int RoadNotSafeToEnter(CIV_STATE *ai, int checkJunction)
{
	CIV_STATE *o;
	int i, limit;

	if (checkJunction == 1)
	{
		for (i = 0; i < MAX_CIV_CARS; i++)
		{
			o = &civilian_ai_data[i];
			if (o->turning != 0 && o->id != ai->id && o->driving != 0
				&& o->currentJunction == ai->currentJunction)
				return 1;
		}
	}

	if (Roads[ai->targetRoad].Length < 4)
	{
		for (i = 0; i < MAX_CIV_CARS; i++)
		{
			o = &civilian_ai_data[i];
			if (o->turning == 0 || o->id == ai->id)
				continue;

			if (o->currentRoad != ai->targetRoad)
			{
				if (o->driving != 0 && o->currentJunction == ai->currentJunction
					&& o->targetRoad == ai->targetRoad)
					return 1;
				continue;
			}

			if (o->currentNode == (unsigned char)ai->targetNode)
				return 1;
		}
	}

	limit = (civilian_ai_data[ai->id].turnDir != 0) ? 6000 : 3000;
	for (i = 0; i < MAX_CIV_CARS; i++)
	{
		o = &civilian_ai_data[i];
		if (o->ctrlState >= 2 && o->id != ai->id && o->currentRoad == ai->targetRoad
			&& o->currentNode == (unsigned char)ai->targetNode
			&& o->distAlongSegment < limit)
		{
			if (o->speed < 30)
				return 1;
		}
	}

	return 0;
}

// [0x130D4] [D]
// Give-way check before entering a junction: the cars turning through it are listed against
// the via roads left (node - 1) and right (node + 1) of our node - a car with distAhead
// < 16500 from the road, or already in the junction (id | 0x80) - and the lists are judged by
// our turn. Every decision ends with RoadNotSafeToEnter(ai, 1).
// NOTE: the list B check of a straight-on car has no id | 0x80 test, so it reads
// civilian_ai_data past the array for cars listed from the junction itself (as in the
// original).
BOOL SafeToEnterRoadGiveWay(CIV_STATE *ai)
{
	CIV_STATE *o;
	int distA[MAX_CIV_CARS], distB[MAX_CIV_CARS];
	unsigned char idA[MAX_CIV_CARS], idB[MAX_CIV_CARS];
	int countA, countB, i, sideA, sideB, viaA, viaB, viaStraight, turnDir;

	turnDir = ai->turnDir;
	sideA = (ai->currentNode - 1) & 3;
	sideB = (ai->currentNode + 1) & 3;
	viaA = Junctions[ai->currentJunction].JunctionEntry[sideA].ViaRoad;
	viaB = Junctions[ai->currentJunction].JunctionEntry[sideB].ViaRoad;
	viaStraight = Junctions[ai->currentJunction].JunctionEntry[ai->currentNode].ViaRoad;

	if (turnDir == 0)
	{
		countA = 0;
		if (viaA != -1)
		{
			for (i = 0; i < MAX_CIV_CARS; i++)
			{
				o = &civilian_ai_data[i];
				if (o->turning == 0 || o->id == ai->id)
					continue;

				if (o->currentRoad == viaA)
				{
					if (o->currentNode != sideB && o->targetNode != sideB)
						continue;
					distA[countA] = o->distAhead;
					idA[countA] = o->id;
					countA++;
				}
				else if (o->driving != 0 && o->currentJunction == ai->currentJunction)
				{
					distA[countA] = -1;
					idA[countA] = o->id | 0x80;
					countA++;
				}
			}

			for (i = 0; i < countA; i++)
			{
				if (distA[i] < 16500)
				{
					if ((idA[i] & 0x80) != 0)
						return 0;
					o = &civilian_ai_data[idA[i]];
					if (o->speed != 0 && o->targetRoad != ai->currentRoad)
						return 0;
				}
			}
		}

		countB = 0;
		if (viaB != -1)
		{
			for (i = 0; i < MAX_CIV_CARS; i++)
			{
				o = &civilian_ai_data[i];
				if (o->turning == 0 || o->id == ai->id)
					continue;

				if (o->currentRoad == viaB)
				{
					if (o->currentNode != sideA && o->targetNode != sideA)
						continue;
					distB[countB] = o->distAhead;
					idB[countB] = o->id;
					countB++;
				}
				else if (o->driving != 0 && o->currentJunction == ai->currentJunction)
				{
					distB[countB] = -1;
					idB[countB] = o->id | 0x80;
					countB++;
				}
			}

			for (i = 0; i < countB; i++)
			{
				if (distB[i] < 16500)
				{
					if (civilian_ai_data[idB[i]].speed != 0)
						return 0;
				}
			}
		}
		goto done;
	}

	if (turnDir > 0)
	{
		if (viaA != -1)
		{
			countA = 0;
			for (i = 0; i < MAX_CIV_CARS; i++)
			{
				o = &civilian_ai_data[i];
				if (o->turning == 0 || o->id == ai->id)
					continue;

				if (o->currentRoad == viaA)
				{
					if (o->currentNode != sideB && o->targetNode != sideB)
						continue;
					distA[countA] = o->distAhead;
					idA[countA] = o->id;
					countA++;
				}
				else if (o->driving != 0 && o->currentJunction == ai->currentJunction)
				{
					distA[countA] = -1;
					idA[countA] = o->id | 0x80;
					countA++;
				}
			}

			for (i = 0; i < countA; i++)
			{
				if (distA[i] < 16500)
				{
					if ((idA[i] & 0x80) != 0)
						return 0;
					o = &civilian_ai_data[idA[i]];
					if (o->targetRoad == viaB && o->speed != 0)
						return 0;
				}
			}
		}
		goto done;
	}

	if (turnDir >= 0)
		return 1;

	// a left turn: both cross roads, judged against our road and the straight on
	if (viaA != -1)
	{
		countA = 0;
		for (i = 0; i < MAX_CIV_CARS; i++)
		{
			o = &civilian_ai_data[i];
			if (o->turning == 0 || o->id == ai->id)
				continue;

			if (o->currentRoad == viaA)
			{
				if (o->currentNode != sideB && o->targetNode != sideB)
					continue;
				distA[countA] = o->distAhead;
				idA[countA] = o->id;
				countA++;
			}
			else if (o->driving != 0 && o->currentJunction == ai->currentJunction)
			{
				distA[countA] = -1;
				idA[countA] = o->id | 0x80;
				countA++;
			}
		}

		for (i = 0; i < countA; i++)
		{
			if (distA[i] < 16500)
			{
				if ((idA[i] & 0x80) != 0)
					return 0;
				o = &civilian_ai_data[idA[i]];
				if (o->speed != 0 && o->targetRoad != ai->currentRoad)
					return 0;
			}
		}
	}

	if (viaB != -1)
	{
		countB = 0;
		for (i = 0; i < MAX_CIV_CARS; i++)
		{
			o = &civilian_ai_data[i];
			if (o->turning == 0 || o->id == ai->id)
				continue;

			if (o->currentRoad == viaB)
			{
				if (o->currentNode != sideA && o->targetNode != sideA)
					continue;
				distB[countB] = o->distAhead;
				idB[countB] = o->id;
				countB++;
			}
			else if (o->driving != 0 && o->currentJunction == ai->currentJunction)
			{
				distB[countB] = -1;
				idB[countB] = o->id | 0x80;
				countB++;
			}
		}

		for (i = 0; i < countB; i++)
		{
			if (distB[i] < 16500)
			{
				if ((idB[i] & 0x80) != 0)
					return 0;
				o = &civilian_ai_data[idB[i]];
				if (o->targetRoad != viaStraight && o->speed != 0)
					return 0;
			}
		}
	}

done:
	return RoadNotSafeToEnter(ai, 1) == 0;
}

// [0x138A0] [D]
// 1 when this car may speed up at the junction: no JWH junction, no car on the road through
// our node heading for the opposite node within distAhead < 16500 (or already in the junction)
// with turnDir 0, or turnDir -1 within 10500 - then RoadNotSafeToEnter(ai, 1).
BOOL SafeToSpeedUp(CIV_STATE *ai)
{
	CIV_STATE *o;
	int dist[MAX_CIV_CARS];
	unsigned char id[MAX_CIV_CARS];
	int count, i, side, via, turnDir;

	if (Junctions[ai->currentJunction].JWH != 0)
		return 1;

	side = (ai->currentNode + 2) & 3;
	via = Junctions[ai->currentJunction].JunctionEntry[ai->currentNode].ViaRoad;

	if (via != -1)
	{
		count = 0;
		for (i = 0; i < MAX_CIV_CARS; i++)
		{
			o = &civilian_ai_data[i];
			if (o->turning == 0 || o->id == ai->id)
				continue;

			if (o->currentRoad == via)
			{
				if (o->currentNode != side && o->targetNode != side)
					continue;
				dist[count] = o->distAhead;
				id[count] = o->id;
				count++;
			}
			else if (o->driving != 0 && o->currentJunction == ai->currentJunction)
			{
				dist[count] = -1;
				id[count] = o->id | 0x80;
				count++;
			}
		}

		for (i = 0; i < count; i++)
		{
			if (dist[i] < 16500)
			{
				if ((id[i] & 0x80) != 0)
					return 0;
				turnDir = civilian_ai_data[id[i]].turnDir;
				if (turnDir != -1)
				{
					if (turnDir == 0)
						return 0;
					if (dist[i] < 10500)
						return 0;
				}
			}
		}
	}

	return RoadNotSafeToEnter(ai, 1) == 0;
}

// [0x13A90] [D]
// Counts the active traffic cars on each of four roads (numCarsOnRoad1..4); returns the total.
int CarsOnRoads(int road1, int road2, int road3, int road4)
{
	CIV_STATE *ai;
	int i;

	numCarsOnRoad4 = 0;
	numCarsOnRoad3 = 0;
	numCarsOnRoad2 = 0;
	numCarsOnRoad1 = 0;

	ai = civilian_ai_data;
	for (i = 0; i < MAX_CIV_CARS; i++, ai++)
	{
		if (ai->ctrlState == CIVSTATE_EMPTY)
			continue;

		if (ai->currentRoad == road1)
			numCarsOnRoad1++;
		else if (ai->currentRoad == road2)
			numCarsOnRoad2++;
		else if (ai->currentRoad == road3)
			numCarsOnRoad3++;
		else if (ai->currentRoad == road4)
			numCarsOnRoad4++;
	}

	return numCarsOnRoad1 + numCarsOnRoad2 + numCarsOnRoad3 + numCarsOnRoad4;
}

// [0x13D88] [D]
// Sets cp->thrust toward ai->maxSpeed. The junction state decides whether the car may drive
// in (and at what maxSpeed): give way on a JWH or turning approach, stop for the lights
// (pathFlags bit 2), otherwise wait for a safe moment to turn. The cached SlowCarInWayCheck
// result (redone when id matches CameraCnt) zeroes the speed; thrust is 5000/7000 of the
// clamped speed difference.
void ControlSpeed(CIV_STATE *ai, CAR_DATA *cp)
{
	CIV_ROUTE_DATA routeData;
	int thrustState, lightState, maxSpeed, speedDiff, thrust;
	int belowBrakeSpeed, braking;

	cp->thrust = 0;
	ai->field_15 = 0;

	if (ai->wrecked == 1)
		return;

	if (ai->ctrlState == CIVSTATE_PARKED || ai->ctrlState == CIVSTATE_BLOCKING)
		return;

	if (ai->driving == 0)
		ai->maxSpeed = ControlMaxSpeed(ai);

	if ((ai->stateFlags & 8) != 0 && cp->speed == 0 && ai->maxSpeed == 0)
	{
		ai->stateFlags &= ~8;
		ai->ctrlState = CIVSTATE_PARKED;
		ai->turning = 0;
		ai->parkedTimer = -1;
		return;
	}

	if (ai->distAhead < 3000 && (ai->stateFlags & 2) != 0)
	{
		if ((ai->stateFlags & 0x20) == 0)
		{
			ai->targetZ = 0x7FFFFFFF;
			ai->targetX = 0x7FFFFFFF;
		}
		ai->stateFlags &= ~2;
		ROADS_GetNextJunction(car_data[ai->id + 1].location.vx, car_data[ai->id + 1].location.vz,
			ai->currentNode, &routeData);
		SelectNextRoad(ai, &routeData);
	}

	thrustState = 0;
	if (Junctions[ai->currentJunction].JWH == 0)
	{
		thrustState = 1;
		if (ai->turnDir != 1 && (ai->pathFlags & 1) == 0)
		{
			thrustState = 0;
			if ((ai->pathFlags & 4) != 0)
			{
				lightState = (ai->currentNode & 1) ? JunctionLightsWE : JunctionLightsNS;
				thrustState = 3;
				if (lightState != 3)
				{
					thrustState = 2;
					if (ai->driving != 0)
						thrustState = 0;
				}
			}
		}
	}

	if (thrustState == 1)
	{
		if (ai->driving == 0 && ai->distAhead < 650 && SafeToEnterRoadGiveWay(ai))
		{
			ai->driving = 1;
			if (ai->turnDir != 0)
				ai->maxSpeed = 60;
			else
				ai->maxSpeed = CIV_MAX_SPEED;
		}
	}
	else if (thrustState == 2)
	{
		if (ai->ctrlState != CIVSTATE_TURNING && (ai->turnDir != 0 || ai->driving == 0))
		{
			belowBrakeSpeed = ai->maxSpeed < 91;
			ai->driving = 0;
			if (!belowBrakeSpeed)
				ai->maxSpeed = 90;

			if (ai->distAhead < 650)
			{
				ai->maxSpeed = 0;
				ai->stateFlags &= ~0x21;
			}
		}
	}
	else if (ai->driving == 0 && ai->distAhead < 650 && (CameraCnt & 3) == ai->currentNode)
	{
		if (ai->turnDir != 0)
		{
			if (ai->turnDir > 0)
			{
				if (ai->turnDir != 1)
					goto done;
				if (RoadNotSafeToEnter(ai, 0) == 0)
				{
					ai->maxSpeed = 60;
					ai->driving = 1;
					goto done;
				}
			}
			else
			{
				if (ai->turnDir != -1)
					goto done;
				if (SafeToSpeedUp(ai))
				{
					ai->maxSpeed = 60;
					ai->driving = 1;
					goto done;
				}
			}
		}
		else if (RoadNotSafeToEnter(ai, 0) == 0)
		{
			ai->maxSpeed = CIV_MAX_SPEED;
			ai->driving = 1;
			goto done;
		}

		if ((ai->pathFlags & 4) != 0 && ai->trafficLightPhaseId == JunctionLightsChanged + 1)
		{
			ROADS_GetNextJunction(car_data[ai->id + 1].location.vx, car_data[ai->id + 1].location.vz,
				ai->currentNode, &routeData);
			SelectNextRoad(ai, &routeData);
		}
	}

done:
	maxSpeed = ai->maxSpeed;
	if ((ai->id & 3) == (CameraCnt & 3))
		ai->field_16 = SlowCarInWayCheck(ai);

	if (ai->field_16 != 0)
		maxSpeed = 0;

	speedDiff = maxSpeed - ai->speed;
	if (speedDiff <= 0)
	{
		if (speedDiff >= 0)
			return;

		braking = speedDiff < -20;
		if (speedDiff < -32)
		{
			speedDiff = -32;
			braking = 1;
		}

		if (braking)
			ai->field_15 = 1;

		thrust = 7000 * speedDiff;
	}
	else
	{
		if (speedDiff >= 33)
			speedDiff = 32;

		thrust = 5000 * speedDiff;
	}

	cp->thrust = thrust / 32;
}

// [0x142CC] [D]
// The speed cap away from a junction: 0 within 650 of the junction or with a car in the way,
// the brake distance entry of the lane while approaching it, else the lane max speed.
int ControlMaxSpeed(CIV_STATE *ai)
{
	int lane;

	if ((ai->stateFlags & 8) != 0)
	{
		ai->maxSpeed -= 16;
		if (ai->maxSpeed < 0)
			ai->maxSpeed = 0;
		return ai->maxSpeed;
	}

	if (ai->distAhead < 650 || FindCarAhead(ai, 1, 0) != -1)
	{
		ai->maxSpeed = 0;
		return 0;
	}

	lane = ai->laneOffset & 3;
	if (ai->distAhead < brake_distances[lane])
	{
		ai->maxSpeed = ai->distAhead / 24;
		if (ai->maxSpeed < 5)
			ai->maxSpeed = 5;
		return ai->maxSpeed;
	}

	return lane_max_speeds[lane];
}

// [0x143CC] [D]
// Collects the road map cells around the player (car 23 while a mission is recorded or
// replayed) at cutout_offsets: road cells go to road_ping_points (where traffic may be added),
// path cells (-32768) to path_ping_points.
void GetPingPoints(void)
{
	PING_POINT *ping;
	XZPAIR *path;
	CAR_DATA *cp;
	int cellX, cellZ, x, z, region, index, info;
	short road;
	int i;

	ping = road_ping_points;
	path = path_ping_points;
	num_road_ping_points = 0;
	num_path_ping_points = 0;

	if (gMissionReplaying != 0 || gMissionRecording != 0)
		cp = &car_data[MISSION_CAR_ID];
	else
		cp = &car_data[0];

	cellX = (cp->location.vx + MAP_HALF_CELL * RoadMapWidth) / MAP_CELL_SIZE;
	cellZ = (MAP_HALF_CELL * RoadMapHeight - cp->location.vz) / MAP_CELL_SIZE;

	for (i = 0; i < MAX_PING_POINTS; i++)
	{
		x = cellX + cutout_offsets[i][0];
		z = cellZ + cutout_offsets[i][1];

		if (x < 0 || x >= RoadMapWidth || z < 0 || z >= RoadMapHeight)
			continue;

		region = ((x / 60) & 1) + ((regions_down - z / 60) & 1) * 2;
		index = (z % 60) * 60 + x % 60;
		road = RoadMapDataRegions[region][index];

		if (road == -32768)
		{
			path->x = x * MAP_CELL_SIZE + MAP_HALF_CELL - RoadMapUnitXMid;
			path->z = RoadMapUnitZMid - z * MAP_CELL_SIZE;
			path++;
			num_path_ping_points++;
			continue;
		}

		info = RoadMapInfoRegions[region][index];
		ping->field_02 = info >> 30;

		if (info & 2)
			ping->field_00 = -1;
		else if (road >= 0 && road <= NumRoads && Roads[road].Length >= 4)
			ping->field_00 = road;
		else
			continue;

		ping->x = x * MAP_CELL_SIZE + MAP_HALF_CELL - RoadMapUnitXMid;
		ping->z = RoadMapUnitZMid - z * MAP_CELL_SIZE;
		ping++;
		num_road_ping_points++;
	}
}

// [0x147C4] [D]
// The cell offsets of a circle of radius 19 cells, one entry per change (cutout_offsets).
int BuildJunctionPingInfo(void)
{
	short (*offset)[2];
	short lastX, lastZ;
	int x, z;
	int angle;

	offset = cutout_offsets;
	lastX = 0;
	lastZ = 0;

	for (angle = 0; angle < ANGLE_CIRCLE; angle += 32)
	{
		x = (RSIN(angle) * 19 + 2048) >> 12;
		z = (RCOS(angle) * 19 + 2048) >> 12;

		if ((short)z != lastZ || (short)x != lastX)
		{
			(*offset)[0] = x;
			(*offset)[1] = z;
			offset++;
			lastX = x;
			lastZ = z;
		}
	}

	return angle & 0xFFF;
}

// [0x148c4] [D] [A]
// NOTE: [A] -startpos (host only) overrides the start position.
void InitPlayerCarPosition(void)
{
	VECTOR start;

	memset(&car_data[0], 0, sizeof(CAR_DATA));
	if (mission.use_start_position == 0 || gInMotel != 0)
	{
		start = StartPositions[GameLevel];
		car_data[0].direction = (GameLevel == 2) ? 0 : 1024;
		car_data[0].location = StartPositions[GameLevel];
		car_data[0].location.vy = MapHeight(&car_data[0].location) + 164;
		start.vy = car_data[0].location.vy;
		InitCarPhysics(&car_data[0], (LONGVECTOR *)&start);
		TempBuildHandlingMatrix(&car_data[0], 0);
		car_data[0].model = 0;
	}
	else
	{
		car_data[0].model = 0;
		car_data[0].location.vx = mission.player_position[0];
		car_data[0].location.vy = mission.player_position[1];
		car_data[0].location.vz = mission.player_position[2];
		InitPingedCar(&car_data[0]);
		start = car_data[0].location;
		InitCarPhysics(&car_data[0], (LONGVECTOR *)&start);
		car_data[0].direction = mission.player_rotation;
		TempBuildHandlingMatrix(&car_data[0], 0);
	}

#ifndef PSX
	// [A] as REDRIVER2: -startpos <x> <z> overrides the start position
	if (gStartPosX != 0 || gStartPosZ != 0)
	{
		car_data[0].location.vx = gStartPosX;
		car_data[0].location.vz = gStartPosZ;
		car_data[0].location.vy = MapHeight(&car_data[0].location) + 164;
		start = car_data[0].location;
		InitCarPhysics(&car_data[0], (LONGVECTOR *)&start);
		TempBuildHandlingMatrix(&car_data[0], 0);
	}
#endif

	camera_position.vx = car_data[0].location.vx;
	camera_position.vy = -car_data[0].location.vy - 200;
	camera_position.vz = car_data[0].location.vz;
}

// [0x14F28] [D]
// The AI cars that do not steer themselves (wrecks) and cop cars collide with the scenary.
void CheckCivilianScenaryCollisions(void)
{
	CIV_STATE *ai;
	int i;

	ai = civilian_ai_data;
	for (i = 0; i < MAX_CIV_CARS; i++, ai++)
	{
		if (ai->ctrlState != 0 && (ai->wrecked == 1 || ai->IsCopCar != 0))
			CheckScenaryCollisions(ai->id + 1);
	}
}

// [0x14FC4] [D]
// The point where a car enters a lane of a road through side node (the corner of the side from
// RoadLaneInfo plus MAP_CELL_SIZE per lane). laneOffset 255 picks a random lane, 254 (or fixed) the last;
// unless fixed, the point is moved along the road by a random amount (300 for lane 254).
// NOTE: the return value is what the original leaves in $v0 (1, or 3 for nodes 2 and 3);
// the callers seen ignore it.
int GetTargetLaneCoords(int road, int node, int direction, int fixed, unsigned char laneOffset, XYPAIR *coords)
{
	ROAD_LANE_INFO *info;
	unsigned char lane;
	int lanes, last, offset, along;
	int x, z;

	info = &RoadLaneInfo[road];
	lanes = (unsigned char)info->lanes[node];
	last = lanes - 1;
	lane = laneOffset;

	if (fixed == 1 || laneOffset == 254)
	{
		offset = last * MAP_CELL_SIZE;
	}
	else if (laneOffset == 255 && last != -1)
	{
		offset = (Random(road) % lanes) * MAP_CELL_SIZE;
	}
	else
	{
		if (last < lane)
			lane = last;

		if (direction != 0)
			lane = last - lane;

		offset = lane * MAP_CELL_SIZE;
	}

	switch (node)
	{
		case 1:
			x = info->bounds[1].x * MAP_CELL_SIZE;
			z = info->bounds[1].y * MAP_CELL_SIZE - offset;
			break;
		case 2:
			x = info->bounds[2].x * MAP_CELL_SIZE - offset;
			z = info->bounds[2].y * MAP_CELL_SIZE;
			break;
		case 3:
			x = info->bounds[3].x * MAP_CELL_SIZE;
			z = info->bounds[3].y * MAP_CELL_SIZE + offset;
			break;
		default:
			x = info->bounds[0].x * MAP_CELL_SIZE + offset;
			z = info->bounds[0].y * MAP_CELL_SIZE;
			break;
	}

	if (fixed != 1)
	{
		if (lane == 254)
			along = 300;
		else if (Roads[road].Flags & 1)
			along = Random(road) & 0xFF;
		else
			along = (Random(road) & 0x1FF) - 256;

		if (node == 0)
			x -= along;
		else if (node == 1)
			z += along;
		else if (node == 2)
			x += along;
		else if (node == 3)
			z -= along;
	}

	coords->x = x;
	coords->y = z;

	if (fixed != 1 && node >= 2)
		return 3;

	return 1;
}

// [0x15338] [D]
// The lane a car is in on its current road, counted from the last lane of its side.
int GetLaneOffset(CIV_STATE *ai)
{
	ROAD_LANE_INFO *info;
	CAR_DATA *cp;
	int lanes, cell;

	cp = &car_data[ai->id + 1];

	if (ai->currentRoad & 0xC000)
		return 0;

	info = &RoadLaneInfo[ai->currentRoad];
	lanes = (unsigned char)info->lanes[ai->currentNode];

	if (lanes == 1)
		return 0;

	switch (ai->currentNode)
	{
		case 0:
			cell = (cp->location.vx + MAP_HALF_CELL) / MAP_CELL_SIZE - info->bounds[0].x;
			break;
		case 1:
			cell = info->bounds[1].y - (cp->location.vz - MAP_HALF_CELL) / MAP_CELL_SIZE;
			break;
		case 2:
			cell = info->bounds[2].x - (cp->location.vx - MAP_HALF_CELL) / MAP_CELL_SIZE;
			break;
		case 3:
			cell = (cp->location.vz + MAP_HALF_CELL) / MAP_CELL_SIZE - info->bounds[3].y;
			break;
		default:
			cell = 0;
			break;
	}

	return (lanes - cell - 1) & 0xFF;
}

// [0x1548C] [D]
void InitCopState(CAR_DATA *car, COP *cop)
{
	cop->active = 1;
	cop->routeInMemory = 0;
	cop->justPinged = 1;
	cop->totalDamage = 0;
	cop->pCarData = car;
}

// [0x154A8] [D]
// Places traffic car civ_id at a ping point: on road road_id going away from the player (or
// the way of a one-way road), or parked off the road (road_id -1, facing direction). A car on
// a road is moving unless it is on a parking road (flag 1) and wins 1 in 8; parked cars need
// 2 cells to the other cars, moving ones fewer than 11 cars and at least 6 cells (any distance
// in ReplayMode 3) within 5 cells. Removes the car again and returns 0 when it does not fit.
int AllocateAndPlaceCar(int civ_id, int road_id, unsigned char direction, int posX, int posZ)
{
	CIV_STATE *ai;
	CAR_DATA *cp;
	CAR_DATA *pingCar;
	CIV_ROUTE_DATA routeData;
	XYPAIR coords;
	XYPAIR target;
	int dir, parkType;
	int node, otherNode;
	int cellX, cellZ, dx, dz, minDist, count, maxCars;
	int i;

	dir = 0;
	parkType = 0;
	ai = &civilian_ai_data[civ_id];
	cp = &car_data[civ_id + 1];

	memset(ai, 0, sizeof(CIV_STATE));
	ai->id = civ_id;
	ai->ctrlState = CIVSTATE_EMPTY;

	if (road_id != -1)
		dir = RoadBounds[road_id].dir;

	memset(cp, 0, sizeof(CAR_DATA));
	cp->id = civ_id + 1;

	if (road_id != -1)
	{
		if (gMissionReplaying != 0 || gMissionRecording != 0)
			pingCar = &car_data[MISSION_CAR_ID];
		else
			pingCar = &car_data[0];

		if (dir == 1)
		{
			// the road runs along x: leave through side 3, or 1 when the player is east of it
			node = 3;
			if (RoadBounds[road_id].x1 * MAP_CELL_SIZE < pingCar->location.vx)
				node = 1;

			otherNode = (node == 1) ? 3 : 1;

			if ((unsigned char)Roads[road_id].IsOneWay == ISONEWAY_SPECIAL + 1)
			{
				direction = 1;
				otherNode = 1;
			}
			else if ((unsigned char)Roads[road_id].IsOneWay == ISONEWAY_SPECIAL + 3)
			{
				direction = 1;
				otherNode = 3;
			}
		}
		else
		{
			node = (RoadBounds[road_id].y1 * -MAP_CELL_SIZE < pingCar->location.vz) ? 2 : 0;
			otherNode = (node == 0) ? 2 : 0;

			if ((unsigned char)Roads[road_id].IsOneWay == ISONEWAY_SPECIAL)
			{
				direction = 1;
				otherNode = 0;
			}
			else if ((unsigned char)Roads[road_id].IsOneWay == ISONEWAY_SPECIAL + 2)
			{
				direction = 1;
				otherNode = 2;
			}
		}

		ai->currentNode = (direction == 1) ? otherNode : node;
	}

	ai->parked = 0;
	ai->turning = 0;
	ai->wrecked = 0;
	ai->currentRoad = road_id;

	if (road_id == -1)
		parkType = 1;
	else if ((Roads[road_id].Flags & 1) && (Random(civ_id) & 7) == 0)
		parkType = 2;

	if (parkType == 0)
	{
		// moving car
		ai->ctrlState = CIVSTATE_MOVING;
		ai->turning = 1;

		if (ROADS_GetNextJunction(posX, posZ, ai->currentNode, &routeData) != 0 ||
			SelectNextRoad(ai, &routeData) == 0)
		{
			RemoveCivilianCar(civ_id);
			return 0;
		}

		GetTargetLaneCoords(ai->currentRoad, ai->currentNode, ai->turnDir, 0, 0xFF, &target);

		if (ai->currentNode & 1)
			posZ = target.y;
		else
			posX = target.x;

		cellX = posX / MAP_CELL_SIZE;
		cellZ = posZ / MAP_CELL_SIZE;
		count = 0;
		minDist = 1024;

		for (i = 0; i < MAX_CIV_CARS; i++)
		{
			if (civilian_ai_data[i].ctrlState == CIVSTATE_EMPTY)
				continue;

			dx = civilian_ai_data[i].currentX - cellX;
			if (dx < 0)
				dx = cellX - civilian_ai_data[i].currentX;

			dz = civilian_ai_data[i].currentZ - cellZ;
			if (dz < 0)
				dz = cellZ - civilian_ai_data[i].currentZ;

			if (dx < 5 && dz < 5)
			{
				if (dx + dz < minDist)
					minDist = dx + dz;

				count++;
			}
		}

		if (count >= 11 || (ReplayMode != 3 && minDist < 6))
		{
			RemoveCivilianCar(civ_id);
			return 0;
		}

		ai->distAhead = routeData.distAhead;
		ai->distAlongSegment = routeData.distAlongSegment;
		ai->currentJunction = routeData.junction;
		ai->pathFlags = routeData.flags;
	}
	else
	{
		// parked car
		if (road_id != -1)
		{
			GetTargetLaneCoords(road_id, ai->currentNode, ai->turnDir, 1, 0xFF, &coords);

			if (ai->currentNode & 1)
				posZ = coords.y;
			else
				posX = coords.x;

			// to the road side
			if (ai->currentNode == 0)
				posX += 470;
			else if (ai->currentNode == 1)
				posZ -= 470;
			else if (ai->currentNode == 2)
				posX -= 470;
			else if (ai->currentNode == 3)
				posZ += 470;
		}

		cellX = posX / MAP_CELL_SIZE;
		cellZ = posZ / MAP_CELL_SIZE;

		if (gMissionReplaying != 0 || gMissionRecording != 0)
			maxCars = MAX_CIV_CARS_MISSION;
		else
			maxCars = MAX_CIV_CARS;

		minDist = 1024;

		for (i = 0; i < maxCars; i++)
		{
			if (civilian_ai_data[i].ctrlState == CIVSTATE_EMPTY)
				continue;

			dx = civilian_ai_data[i].currentX - cellX;
			if (dx < 0)
				dx = cellX - civilian_ai_data[i].currentX;

			dz = civilian_ai_data[i].currentZ - cellZ;
			if (dz < 0)
				dz = cellZ - civilian_ai_data[i].currentZ;

			if (dx + dz < minDist)
				minDist = dx + dz;
		}

		if (minDist < 2)
		{
			RemoveCivilianCar(civ_id);
			return 0;
		}

		if (road_id != -1)
		{
			ROADS_GetNextJunction(posX, posZ, ai->currentNode, &routeData);

			if (routeData.distAlongSegment < 4500 || routeData.distAhead < 3000)
			{
				RemoveCivilianCar(civ_id);
				return 0;
			}
		}

		if (Random(civ_id) & 3)
			ai->parked = 1;

		ai->ctrlState = CIVSTATE_PARKED;
		ai->pingOutTimer = 0;
		ai->parkedTimer = -1;

		// NOTE: the car is not placed yet, so this stores the cell of (0, 0); it is set again below.
		ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
		ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;
	}

	cp->location.vx = posX;
	cp->location.vz = posZ;
	InitPingedCar(&car_data[civ_id + 1]);

	if (road_id == -1)
		cp->direction = direction << 10;
	else
		cp->direction = ai->currentNode << 10;

	ai->targetZ = 0x7FFFFFFF;
	ai->targetX = 0x7FFFFFFF;
	ai->speed = 0;
	ai->maxSpeed = CIV_MAX_SPEED;

	if (parkType != 0)
		ai->model = CameraCnt % 2 + 2;
	else
		ai->model = Random(civ_id) % 2 + 2;

	if (ai->model == 3 && GameLevel == 5)
		ai->palette = 5;
	else
		ai->palette = CameraCnt % 4 + 1;

	ai->IsCopCar = 0;

	if (RequestCopCar == 1 && parkType == 0 && AllocateCopCar(ai, &car_data[civ_id + 1]) != NULL)
	{
		RequestCopCar = 0;
		LastCopCar = &car_data[civ_id + 1];
	}

	if (ai->IsCopCar != 0)
	{
		if (gUseBadGuyModel != 1 || (gUseCopModel == 1 && (Random(civ_id) & 1) != 0))
		{
			// a cop
			ai->model = 1;
			ai->palette = 1;
		}
		else
		{
			// a bad guy
			ai->model = 2;
			ai->palette = 1;
		}
	}

	cp->model = ai->model;
	CreateDentableCar(civ_id + 1, ai->model);
	TempBuildHandlingMatrix(&car_data[civ_id + 1], 1);

	ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
	ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;
	ai->laneOffset = GetLaneOffset(ai);

	ai->stateFlags = 2;
	if (gLightsOn != 0)
		ai->stateFlags = 0x42;

	return 1;
}

// [0x16B24] [D] [A]
// Adds a traffic car at a random road ping point (none on levels 2 and 6). While a mission is
// replayed, the point and the car slot come from the replay (255: none, 254: remove the car).
// NOTE: index is not set before Random(index) while replaying (stack garbage in the original);
// it starts at 0 here.
void AddCarRelativeToPlayer(void)
{
	PING_POINT *ping;
	int index;
	int point;
	int placed;

	if (num_road_ping_points == 0)
		return;

	index = 0;

	if (gMissionReplaying == 0)
	{
		SetupRoadBlock(&Roadblock);
		index = AddCivilianCar();

		if (index == -1)
			return;
	}

	point = Random(index) % num_road_ping_points;

	if (gMissionReplaying != 0)
	{
		point = GetPingInfo(point & 0xFF, &index) & 0xFF;

		if (point == 0xFF)
			return;

		if (point == 0xFE)
		{
			civilian_ai_data[index].ctrlState = CIVSTATE_EMPTY;
			civilian_ai_data[index].turning = 0;
			return;
		}
	}

	ping = &road_ping_points[point & 0xFF];
	placed = 0;

	if (GameLevel != 2 && GameLevel != 6)
	{
		if (ping->field_00 == -1)
			placed = AllocateAndPlaceCar(index, -1, ping->field_02 & 3, ping->x, ping->z);
		else
			placed = AllocateAndPlaceCar(index, ping->field_00, Random(index) & 1, ping->x, ping->z);
	}

	if (gMissionRecording != 0 && placed != 0)
		StorePingInfo(point, index);
}

// [0x16094] [D]
// Places a parked traffic car straight into the world (mission setups). The id is a free
// traffic slot; the car state and the AI record are zeroed first.
CAR_DATA *InstantCivilianCar(char model, char palette, int direction, int x, int z)
{
	int startPos[8];
	CAR_DATA *cp;
	CIV_STATE *ai;
	int carId;

	cp = 0;
	carId = AddCivilianCar();
	if (carId == -1)
		return cp;

	cp = &car_data[carId + 1];
	ai = &civilian_ai_data[carId];
	memset(cp, 0, sizeof(CAR_DATA));
	memset(ai, 0, sizeof(CIV_STATE));
	ai->id = carId;
	cp->id = carId + 1;
	ai->ctrlState = CIVSTATE_PARKED;
	ai->parked = 1;
	ai->currentRoad = -1;
	ai->turning = 0;
	ai->wrecked = 0;
	cp->location.vx = x;
	cp->location.vy = 200;
	cp->location.vz = z;
	InitPingedCar(cp);
	memset(&startPos[4], 0, 16);
	startPos[4] = cp->location.vx;
	startPos[5] = cp->location.vy;
	startPos[6] = cp->location.vz;
	startPos[0] = startPos[4];
	startPos[1] = startPos[5];
	startPos[2] = startPos[6];
	startPos[3] = startPos[7];
	InitCarPhysics(cp, (LONGVECTOR *)startPos);
	cp->direction = direction;
	cp->model = model;
	ai->model = model;
	ai->targetZ = 0x7FFFFFFF;
	ai->targetX = 0x7FFFFFFF;
	ai->maxSpeed = 0;
	ai->speed = 0;
	ai->palette = palette + 1;
	ai->IsCopCar = 0;
	CreateDentableCar(carId + 1, ai->model);
	TempBuildHandlingMatrix(cp, 1);
	ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
	ai->stateFlags = 0;
	ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;
	return cp;
}

// [0x1638C] [D]
// Spawns a pursuing cop car straight into the world: takes a traffic slot and a cop slot,
// builds the route from (x, z) and enters CIVSTATE_PURSUIT.
CAR_DATA *InstantCopCar(int dir, int x, int z)
{
	CIV_ROUTE_DATA routeData;
	CAR_DATA *cp;
	CIV_STATE *ai;
	COP *cop;
	int carId, slot, rand;
	char travel;

	if (!RoomForMoreCars())
		return 0;
	if (!RoomForMoreCops())
		return 0;

	carId = AddCivilianCar();
	cp = &car_data[carId + 1];
	ai = &civilian_ai_data[carId];
	memset(cp, 0, sizeof(CAR_DATA));
	memset(ai, 0, sizeof(CIV_STATE));
	ai->id = carId;
	cp->id = carId + 1;
	ai->parked = 0;
	ai->turning = 0;
	ai->wrecked = 0;
	ai->currentRoad = -1;
	ai->turning = 1;
	travel = GetCarDirectionOfTravel(dir);
	ROADS_GetNextJunction(x, z, travel, &routeData);
	SelectNextRoad(ai, &routeData);
	cp->location.vx = x;
	cp->location.vz = z;
	InitPingedCar(cp);
	cp->direction = dir;
	ai->targetZ = 0x7FFFFFFF;
	ai->targetX = 0x7FFFFFFF;
	ai->speed = 0;
	ai->maxSpeed = CIV_MAX_SPEED;
	if (gUseBadGuyModel == 0 || (gUseCopModel & Random(x)) != 0)
	{
		ai->model = 1;
	}
	else
	{
		rand = Random(carId);
		ai->model = rand % 2 + 2;
		ai->palette = rand % 4 + 1;
	}
	slot = GetCopCarSlot();
	ai->IsCopCar = slot + 1;
	cop = &cop_data[slot];
	cop->active = 1;
	cop->routeInMemory = 0;
	cop->justPinged = 1;
	cop->totalDamage = 0;
	cop->pCarData = cp;
	cop->justPinged = 0;
	num_active_cops++;
	cp->model = ai->model;
	ai->ctrlState = CIVSTATE_PURSUIT;
	CreateDentableCar(carId + 1, ai->model);
	TempBuildHandlingMatrix(cp, 1);
	ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
	ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;
	ai->laneOffset = GetLaneOffset(ai);
	ai->stateFlags = 2;
	if (gLightsOn != 0)
		ai->stateFlags = STATEFLAGS_LIGHTS_ON | 2;
	return cp;
}

// [0x16760] [D]
// NOTE: type 1 makes a wrecked/static roadblock car, 0 a normal civilian (from
// AddRoadBlockCar and InitInterview).
int InstantCivCar(int x, int y, int z, int direction, int type)
{
	LONGVECTOR startPos;
	CAR_DATA *cp;
	CIV_STATE *ai;
	int carId, rand;

	memset(&startPos, 0, sizeof(startPos));
	startPos[0] = x;
	startPos[1] = y;
	startPos[2] = z;
	carId = AddCivilianCar();
	if (carId == -1)
		return -1;

	ai = &civilian_ai_data[carId];
	cp = &car_data[carId + 1];
	memset(ai, 0, sizeof(CIV_STATE));
	memset(cp, 0, sizeof(CAR_DATA));
	cp->id = carId + 1;
	ai->id = carId;
	ai->parked = 0;
	ai->turning = 0;
	ai->wrecked = 0;
	ai->currentRoad = -1;
	rand = Random(carId);
	if ((rand & 1) != 0 && type == 0)
		ai->parked = 1;
	ai->pingOutTimer = 0;
	ai->parkedTimer = -1;
	cp->location.vx = x;
	cp->location.vy = y;
	cp->location.vz = z;
	cp->direction = direction;
	InitPingedCar(cp);
	startPos[1] = cp->location.vy;
	ai->targetZ = 0x7FFFFFFF;
	ai->targetX = 0x7FFFFFFF;
	ai->speed = 0;
	if (type != 0)
	{
		if (gUseCopModel != 0)
		{
			ai->model = 1;
			ai->palette = 1;
		}
		else
		{
			rand = Random(carId);
			ai->model = rand % 2 + 2;
			ai->palette = rand % 4 + 1;
		}
		ai->ctrlState = CIVSTATE_BLOCKING;
		ai->wrecked = 1;
		ai->maxSpeed = 0;
		cp->handbrake = 1;
	}
	else
	{
		rand = Random(carId);
		ai->model = rand % 2 + 2;
		ai->palette = rand % 4 + 1;
		ai->maxSpeed = CIV_MAX_SPEED;
		ai->ctrlState = CIVSTATE_PARKED;
	}
	cp->model = ai->model;
	ai->IsCopCar = 0;
	CreateDentableCar(carId + 1, ai->model);
	InitCarPhysics(cp, startPos);
	TempBuildHandlingMatrix(cp, 0);
	ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
	ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;
	return carId;
}

// [0x16CE4] [D]
BOOL InitialiseAI(void)
{
	int i;

	memset(civilian_ai_data, 0, sizeof(civilian_ai_data));
	memset(cop_data, 0, sizeof(cop_data));
	ClearMem(barrelRegionOrigins, sizeof(barrelRegionOrigins));

	if (GameLevel != 2)
	{
		memset(&Roadblock, 0, sizeof(Roadblock));
		Roadblock.RoadblockTimer = 450;
		Roadblock.RoadToBlock = -1;
		Roadblock.AdjacentRoad = -1;

		PlayerLastRoad = -1;
		RequestCopCar = 0;

		ROADS_InitOneWayRoads();
		ROADS_InitLaneLookup();
		ROADS_CalculateBends();
	}

	BuildPreRotatedBoxes();

	lastRemovedCarFrame = 0x10101010;
	lastRemovedCarSlot = 99;
	num_civilian_ai_cars = 0;

	for (i = 0; i < MAX_CIV_CARS; i++)
	{
		civilian_slots[i] = i;
		civilian_ai_data[i].turning = 0;
		civilian_ai_data[i].id = i;
		civilian_ai_data[i].ctrlState = CIVSTATE_EMPTY;
		civilian_ai_data[i].IsCopCar = 0;
	}

	gWaitForTargetCar = 0;
	return 0;
}

// [0x16F0C] [D]
// Picks the road a car takes at the junction ahead (pRouteData->junction): straight on, or a
// turn the car's lane allows (any turn at a JWH junction or off the road network); falls back
// to any road out. Sets targetNode, targetRoad and turnDir; returns 0 when there is none.
int SelectNextRoad(CIV_STATE *ai, CIV_ROUTE_DATA *pRouteData)
{
	static const unsigned char exitOrder[4] = { 0, 2, 1, 3 };

	JUNCTION *junction;
	JENTRY *entry;
	short viaRoad[4];
	char exits[8];
	char allowed[4];
	unsigned char laneOffset, lastLane;
	unsigned char count;
	int node, side, choice;
	int i;

	count = 0;
	laneOffset = 0;

	if (pRouteData->junction == -1 || pRouteData->junction == 0x3FFF)
		return 0;

	junction = &Junctions[pRouteData->junction];
	allowed[0] = allowed[1] = allowed[2] = allowed[3] = (junction->JWH != 0);

	if ((unsigned int)ai->currentRoad >= 0x4000)
	{
		allowed[0] = allowed[1] = allowed[2] = allowed[3] = 1;
	}
	else
	{
		node = ai->currentNode;
		laneOffset = ai->laneOffset;

		if (node >= 0 && node < 4)
		{
			lastLane = RoadLaneInfo[ai->currentRoad].lanes[node] - 1;

			// straight on, a turn to one side from the first lane, to the other from the last
			allowed[node] = 1;

			if (lastLane == 0 || laneOffset == 0)
				allowed[(node + 1) & 3] = 1;

			if (lastLane == 0 || (laneOffset != 0 && laneOffset == lastLane))
				allowed[(node + 3) & 3] = 1;
		}
	}

	ai->maxSpeed = CIV_MAX_SPEED;
	ai->driving = 0;
	ai->trafficLightPhaseId = JunctionLightsChanged + 1;

	entry = junction->JunctionEntry;
	viaRoad[0] = entry[0].ViaRoad;
	viaRoad[1] = entry[1].ViaRoad;
	viaRoad[2] = entry[2].ViaRoad;
	viaRoad[3] = entry[3].ViaRoad;

	// exits the lane allows, in the order 0, 2, 1, 3; a one-way road coming in (128 + side
	// opposite) is not one, and a car in a lane the road out does not have may not take it
	for (i = 0; i < 4; i++)
	{
		side = exitOrder[i];

		if ((entry[side].JunctionFlags & 2) || viaRoad[side] == -1 || viaRoad[side] == ai->currentRoad)
			continue;

		if ((unsigned char)Roads[viaRoad[side]].IsOneWay == ((side + 2) & 3) + ISONEWAY_SPECIAL || allowed[side] == 0)
			continue;

		exits[count++] = side;

		lastLane = RoadLaneInfo[viaRoad[side]].lanes[side] - 1;

		if (ai->currentNode == side && lastLane < (unsigned char)ai->laneOffset)
			count--;
	}

	if (count == 0)
	{
		// any road out
		for (side = 0; side < 4; side++)
		{
			if ((entry[side].JunctionFlags & 2) || viaRoad[side] == -1 || viaRoad[side] == ai->currentRoad)
				continue;

			if ((unsigned char)Roads[viaRoad[side]].IsOneWay != ((side + 2) & 3) + ISONEWAY_SPECIAL)
				exits[count++] = side;
		}

		if (count == 0)
			return 0;
	}

	if (count == 1)
		ai->stateFlags |= 4;

	CarsOnRoads(junction->JunctionEntry[0].ViaRoad, junction->JunctionEntry[1].ViaRoad,
		junction->JunctionEntry[2].ViaRoad, junction->JunctionEntry[3].ViaRoad);

	choice = Random(laneOffset) % count;

	ai->targetNode = exits[choice & 0xFF];
	ai->targetRoad = viaRoad[ai->targetNode];

	if (ai->targetNode == ai->currentNode)
		ai->turnDir = 0;
	else
		ai->turnDir = ((((ai->targetNode - ai->currentNode) << 10) + 2048) & 0xFFF) < 2048 ? -1 : 1;

	// at a junction with three exits a turn to the left onto sides 2, 3 (odd junctions) or
	// 0, 1 (even ones) takes the next exit instead
	if (count == 3 && ai->turnDir < 0)
	{
		if ((pRouteData->junction & 1) ? (unsigned int)(ai->targetNode - 2) < 2 : (unsigned int)ai->targetNode < 2)
		{
			choice++;
			if ((choice & 0xFF) >= 3)
				choice -= count;

			ai->targetNode = exits[choice & 0xFF];
			ai->targetRoad = viaRoad[ai->targetNode];

			if (ai->targetNode == ai->currentNode)
				ai->turnDir = 0;
			else
				ai->turnDir = ((((ai->targetNode - ai->currentNode) << 10) + 2048) & 0xFFF) < 2048 ? -1 : 1;
		}
	}

	return 1;
}

// [0x17780] [D]
// Steers the car onto its lane target (ai->targetX for nodes 0 and 2, ai->targetZ for 1 and
// 3): full wheel angle from 33 out (with speed 11+ and stateFlags bit 0), a snap onto the
// target when closer, clearing the target and stateFlags bit 0 (bit 5 becomes bit 3). Returns
// 0 while steering, 1 when both targets are done.
int SteerCarIntoAllignment(CIV_STATE *ai, VECTOR *pos, int *pos_z, char lane)
{
	CAR_DATA *cp;
	int dx, adx, dz, adz, result;

	cp = &car_data[ai->id + 1];
	result = 1;

	if (ai->targetX != 0x7FFFFFFF && ai->speed != 0 && (lane == 0 || lane == 2))
	{
		dx = ai->targetX - cp->where.t[0];
		adx = (dx < 0) ? cp->where.t[0] - ai->targetX : dx;

		if (adx >= 33)
		{
			if (ai->speed >= 11)
			{
				if ((ai->stateFlags & 1) != 0)
				{
					if (ai->currentNode == 2)
						cp->wheel_angle = ((ai->stateFlags & 0x30) != 0) ? dx / -8 : dx / -32;
					else
						cp->wheel_angle = ((ai->stateFlags & 0x30) != 0) ? dx / 8 : dx / 32;
				}
				result = 0;
			}
		}
		else if ((ai->stateFlags & 1) != 0)
		{
			cp->where.t[0] = ai->targetX;
			ai->targetX = 0x7FFFFFFF;
			ai->stateFlags &= 0xDE;
			cp->wheel_angle = 0;
			cp->rotation.vy = 0;
			if ((ai->stateFlags & 0x10) != 0)
				ai->stateFlags = (ai->stateFlags & 0xE7) | 8;
		}
	}

	if (ai->targetZ != 0x7FFFFFFF && ai->speed != 0 && (lane == 1 || lane == 3))
	{
		dz = ai->targetZ - cp->where.t[2];
		adz = (dz < 0) ? cp->where.t[2] - ai->targetZ : dz;

		if (adz >= 33)
		{
			if (ai->speed >= 11)
			{
				if ((ai->stateFlags & 1) != 0)
				{
					if (ai->currentNode == 1)
						cp->wheel_angle = ((ai->stateFlags & 0x30) != 0) ? dz / -8 : dz / -32;
					else
						cp->wheel_angle = ((ai->stateFlags & 0x30) != 0) ? dz / 8 : dz / 32;
				}
				result = 0;
			}
		}
		else if ((ai->stateFlags & 1) != 0)
		{
			cp->where.t[2] = ai->targetZ;
			ai->targetZ = 0x7FFFFFFF;
			ai->stateFlags &= 0xDE;
			cp->wheel_angle = 0;
			cp->rotation.vy = 0;
			if ((ai->stateFlags & 0x10) != 0)
				ai->stateFlags = (ai->stateFlags & 0xE7) | 8;
		}
	}

	if (result != 0)
	{
		ai->targetX = 0x7FFFFFFF;
		ai->targetZ = 0x7FFFFFFF;
	}

	return result;
}

// [0x17A50] [D]
BOOL RoomForMoreCars(void)
{
	return num_civilian_ai_cars != MAX_CIV_CARS;
}

// [0x17A64] [D]
// Takes a free traffic slot; -1 when all MAX_CIV_CARS are used.
int AddCivilianCar(void)
{
	if (num_civilian_ai_cars == MAX_CIV_CARS)
		return -1;

	return civilian_slots[num_civilian_ai_cars++];
}

// [0x17AA0] [D]
// Makes room for a car of type (0: any, 1: cops, 2: other cars): returns 1 at once when such a
// slot is empty (and not kept for the roadblock), else removes the one farthest from
// TheRecordingCar; 0 when there is none.
int EnsureFreeCarSlot(unsigned char type)
{
	CIV_STATE *ai;
	CAR_DATA *cp;
	CAR_DATA *recordingCar;
	int farthest, farthestId, dist;
	int match;
	int i;

	farthest = -1;
	farthestId = -1;
	recordingCar = &car_data[TheRecordingCar];

	ai = civilian_ai_data;
	cp = &car_data[1];
	for (i = 0; cp < &car_data[MAX_CIV_CARS + 1]; i++, ai++, cp++)
	{
		if (type == 0)
			match = 1;
		else if (type == 1)
			match = (ai->IsCopCar != 0);
		else if (type == 2)
			match = (ai->IsCopCar == 0);
		else
			match = 0;

		if (match == 0)
			continue;

		if (ai->ctrlState != CIVSTATE_EMPTY)
		{
			dist = Distance3D(&cp->location, &recordingCar->location);
			if (farthest < dist)
			{
				farthest = dist;
				farthestId = i;
			}
		}
		else if ((unsigned char)IsRoadblockCar(&Roadblock, ai->id) == 0)
		{
			return 1;
		}
	}

	if (farthestId == -1)
		return 0;

	RemoveCivilianCar(farthestId);
	return 1;
}

// [0x17C50] [D]
// Frees traffic slot id: removes its cop or roadblock and gives the slot back.
void RemoveCivilianCar(int id)
{
	CIV_STATE *ai;

	ai = &civilian_ai_data[id];

	if (ai->ctrlState != CIVSTATE_EMPTY && gMissionRecording != 0 &&
		(CameraCnt != lastRemovedCarFrame || id != lastRemovedCarSlot))
	{
		lastRemovedCarSlot = id;
		lastRemovedCarFrame = CameraCnt;
	}

	if (ai->IsCopCar != 0)
		RemoveCop(&cop_data[ai->IsCopCar - 1]);

	if (ai->ctrlState == CIVSTATE_BLOCKING)
		ResetRoadBlock(&Roadblock);

	ai->ctrlState = CIVSTATE_EMPTY;
	ai->turning = 0;
	civilian_slots[--num_civilian_ai_cars] = id;
}

// [0x17D6C] [D]
void CivilianState_EMPTY(void)
{
}

// [0x17D74] [D]
// A parked car waits out parkedTimer, then (on a road) sometimes tries to pull out.
void CivilianState_PARKED(CIV_STATE *ai)
{
	ai->turning = 0;

	if (ai->parkedTimer != 0)
		ai->parkedTimer--;
	else if (ai->currentRoad != -1 && (Random(ai->id) & 0x1F) == ai->id)
		TryUnparkingCar(ai);
}

// [0x17DE8] [D]
// A moving car: steers toward the node direction and into the lane alignment, checks the
// junction ahead - turns when the route says so (ctrlState 3), else refreshes the route data,
// the lane offset and (near the fast player car) the horn. A wrecked car only refreshes the
// route data and counts field_0d up to 125.
void CivilianState_MOVING(CIV_STATE *ai)
{
	CIV_ROUTE_DATA routeData, junctionData;
	XYPAIR coords;
	VECTOR *pos;
	int aligned, nextJunction, laneOffset, hornTimer, sample, id;

	if (ai->speed == 0)
		return;

	if (ai->wrecked == 1)
	{
		if (ROADS_GetNextJunction(car_data[ai->id + 1].location.vx, car_data[ai->id + 1].location.vz,
			ai->currentNode, &routeData) == 0)
		{
			ai->distAhead = routeData.distAhead;
			ai->distAlongSegment = routeData.distAlongSegment;
			ai->currentJunction = routeData.junction;
			ai->pathFlags = routeData.flags;
		}

		if ((unsigned int)((unsigned char)ai->field_0d - 1) < 0x7C)
			ai->field_0d++;
		return;
	}

	pos = &car_data[ai->id + 1].location;

	if (SetWheelAngle(ai, ai->currentNode << 10) >= TURN_ALIGNED)
		aligned = 0;
	else
		aligned = SteerCarIntoAllignment(ai, pos, &pos->vz, ai->currentNode);

	nextJunction = ROADS_GetNextJunction(pos->vx, pos->vz, ai->currentNode, &junctionData);

	if ((aligned != 0 && junctionData.junction == -1) || junctionData.junction == 0x3FFF)
	{
		ai->wrecked = 1;
	}
	else if (nextJunction == 1 && ai->driving != 0)
	{
		GetTargetLaneCoords(ai->targetRoad, ai->targetNode, ai->turnDir, 2, ai->laneOffset, &coords);
		ai->stateFlags &= ~4;
		ai->targetX = coords.x;
		ai->ctrlState = CIVSTATE_TURNING;
		ai->field_14 = 0;
		ai->targetZ = coords.y;
	}
	else if (nextJunction == 0)
	{
		ai->distAhead = junctionData.distAhead;
		ai->distAlongSegment = junctionData.distAlongSegment;
		ai->currentJunction = junctionData.junction;
		ai->pathFlags = junctionData.flags;

		laneOffset = GetLaneOffset(ai);
		hornTimer = ai->hornTimer;
		ai->laneOffset = laneOffset;
		if (hornTimer != 0)
			ai->hornTimer = hornTimer - 1;

		if (car_data[0].speed >= 31 && ai->speed >= 11 && PlayerCloseToCar(&car_data[ai->id + 1])
			&& ai->hornTimer == 0)
		{
			sample = ai->id & 3;
			if (sample == 3)
				sample = 2;
			id = ai->id;
			ai->hornTimer = 13;
			Start3DTrackingSound(-1, 0, sample + 6, &car_data[id + 1].location,
				&car_data[id + 1].velocity.vx);
		}
	}
}

// [0x18100] [D]
// The wheel angle to steer the car's direction to the node direction (node << 10): full lock
// (512) from 128 out, else half the difference. Returns the absolute difference.
int SetWheelAngle(CIV_STATE *ai, int direction)
{
	int current, wrapped, diff, wheel;

	current = car_data[ai->id + 1].direction & 0xFFF;
	wrapped = (direction - current + 2048) & 0xFFF;
	diff = wrapped - 2048;
	wheel = 0;

	if (current != direction)
	{
		if (diff < 0 ? -diff >= TURN_STEER_NEAR : diff >= TURN_STEER_NEAR)
			wheel = (diff >= 0) ? TURN_MAX_STEER : -TURN_MAX_STEER;
		else
			wheel = diff / 2;
	}

	car_data[ai->id + 1].wheel_angle = wheel;
	return (diff < 0) ? -diff : diff;
}

// [0x181B4] [D]
// A car crossing a junction: drives at the target until it is within speed + 700 (field_14
// set), then steers the wheels to the target node direction; when aligned (64) and off the
// junction cells (bit 14) it enters the target road as MOVING with fresh route data and lane
// targets, on the junction cells it steers into the lane alignment.
int CivilianState_TURNING(CIV_STATE *ai)
{
	CIV_ROUTE_DATA routeData;
	XYPAIR coords;
	VECTOR *pos;
	int road, diff, wheel, target, reach;

	if (ai->wrecked == 1)
		return 1;
	if (ai->speed == 0)
		return 0;

	pos = &car_data[ai->id + 1].location;
	road = ROADS_GetRoadOrJunction(pos->vx, pos->vz);
	ai->currentRoad = road;

	if (ai->field_14 == 0)
	{
		// the approach: nodes 0 and 2 wait for the target z, 1 and 3 for the target x
		target = (ai->currentNode & 1) ? ai->targetX : ai->targetZ;
		reach = ai->speed + 700;

		if ((ai->currentNode & 1) != 0)
		{
			diff = pos->vx - target;
			if (diff < 0 ? target - pos->vx >= reach : diff >= reach)
				return 1;
		}
		else
		{
			diff = pos->vz - target;
			if (diff < 0 ? target - pos->vz >= reach : diff >= reach)
				return 1;
		}

		ai->field_14 = 1;
	}

	// the steering phase: the wheel angle toward the target node direction (SetWheelAngle)
	wheel = 0;
	diff = (ai->targetNode << 10) - (car_data[ai->id + 1].direction & 0xFFF);
	target = (diff + 2048) & 0xFFF;
	reach = target - 2048;

	if ((car_data[ai->id + 1].direction & 0xFFF) != (ai->targetNode << 10))
	{
		diff = (reach < 0) ? -reach : reach;
		if (diff >= TURN_STEER_NEAR)
			wheel = (reach >= 0) ? TURN_MAX_STEER : -TURN_MAX_STEER;
		else
			wheel = reach / 2;
	}
	car_data[ai->id + 1].wheel_angle = wheel;

	if ((reach < 0 ? -reach : reach) >= TURN_ALIGNED)
		return 1;

	if ((road & 0x4000) != 0)
		return SteerCarIntoAllignment(ai, pos, &pos->vz, ai->targetNode);

	// off the junction and aligned: the turn is done
	ai->ctrlState = CIVSTATE_MOVING;
	ai->currentNode = ai->targetNode;
	ai->currentRoad = ai->targetRoad;

	ROADS_GetNextJunction(pos->vx, pos->vz, ai->currentNode, &routeData);
	ai->distAhead = routeData.distAhead;
	ai->distAlongSegment = routeData.distAlongSegment;
	ai->currentJunction = routeData.junction;
	ai->pathFlags = routeData.flags;

	if (SelectNextRoad(ai, &routeData) != 0)
	{
		GetTargetLaneCoords(ai->currentRoad, ai->currentNode, ai->turnDir, 2, ai->laneOffset, &coords);
		ai->targetZ = coords.y;
		ai->targetX = coords.x;
	}

	return 1;
}

// [0x18478] [D]
// Swerves the wheels left for parkedTimer frames (SetWheelAngle keeps the speed), then
// gives up: the car is parked in for good (wrecked, no more AI).
int CivilianState_SWERVING_LEFT(CIV_STATE *ai)
{
	if (ai->parkedTimer == 0)
	{
		ai->ctrlState = CIVSTATE_MOVING;
		ai->wrecked = 1;
		return 1;
	}
	car_data[ai->id + 1].wheel_angle = -SWERVE_WHEEL_ANGLE;
	ai->parkedTimer--;
	return ai->parkedTimer;
}

// [0x184DC] [D]
int CivilianState_SWERVING_RIGHT(CIV_STATE *ai)
{
	if (ai->parkedTimer == 0)
	{
		ai->ctrlState = CIVSTATE_MOVING;
		ai->wrecked = 1;
		return 1;
	}
	car_data[ai->id + 1].wheel_angle = SWERVE_WHEEL_ANGLE;
	ai->parkedTimer--;
	return ai->parkedTimer;
}

// [0x18540] [D]
void CivilianState_LEADING(void)
{
}

// [0x18548] [D]
void CivilianState_LEADREC(void)
{
}

// [0x18550] [D]
// A roadblock car: stands still (maxSpeed/speed 0, field_15/16 set) until it is damaged;
// then the cop AI takes the car over (AllocateCopCar) and the roadblock counter runs down.
int CivilianState_BLOCKING(CIV_STATE *ai)
{
	CAR_DATA *cp;
	COP *cop;

	cp = &car_data[ai->id + 1];
	if (cp->totalDamage == 0)
	{
		ai->maxSpeed = 0;
		ai->speed = 0;
		ai->field_15 = 1;
		ai->field_16 = 1;
		return 1;
	}

	cop = AllocateCopCar(ai, cp);
	if (cop == 0)
		return 2;
	ai->ctrlState = CIVSTATE_MOVING;
	cp->handbrake = 0;
	cop->justPinged = 0;
	if (--Roadblock.NumCarsSavedForBlock == 0)
		return ResetRoadBlock(&Roadblock);
	return Roadblock.NumCarsSavedForBlock;
}

// [0x18618] [D]
// Rolls for a parking spot: on a road with parking (Roads[].Flags != 0), kerb lane only
// (laneOffset 0), clear road ahead and along the segment, one car in 32 aims at the kerb
// spot (GetTargetLaneCoords fixed 1) when no other active AI car sits in its cell
// (within PARK_CELL_CLEAR cells), setting stateFlags to STATEFLAGS_PARKING_IN.
void TryParkingCar(CIV_STATE *ai)
{
	CIV_STATE *o;
	XYPAIR coords;
	int i, spotX, spotZ;

	if ((ai->stateFlags & STATEFLAGS_BUSY) != 0)
		return;
	if ((Random(ai->id) & PARK_CHANCE_MASK) != ai->id)
		return;
	if (Roads[ai->currentRoad].Flags == 0)
		return;
	if (ai->laneOffset != 0)
		return;
	if (ai->distAhead < PARK_DISTAHEAD_MIN)
		return;
	if (ai->distAlongSegment < PARK_ALONG_MIN)
		return;

	GetTargetLaneCoords(ai->currentRoad, ai->currentNode, 0, 1, 0, &coords);
	spotX = coords.x / MAP_CELL_SIZE;
	spotZ = coords.y / MAP_CELL_SIZE;

	// the spot is taken when another active AI car sits in its cell
	o = civilian_ai_data;
	for (i = 0; i < MAX_CIV_CARS; i++, o++)
	{
		if (o->ctrlState == CIVSTATE_EMPTY || ai->id == o->id)
			continue;

		if ((ai->currentNode & 1) != 0)
		{
			if (o->currentZ != spotZ)
				continue;
			if (ABS(ai->currentX - o->currentX) < PARK_CELL_CLEAR)
				return;
		}
		else
		{
			if (o->currentX != spotX)
				continue;
			if (ABS(ai->currentZ - o->currentZ) < PARK_CELL_CLEAR)
				return;
		}
	}

	// aim at the kerb spot inside the cell
	if (ai->currentNode == 1)
		ai->targetZ = coords.y - PARK_SPOT_OFFSET_Z;
	else if (ai->currentNode == 3)
		ai->targetZ = coords.y + PARK_SPOT_OFFSET_Z;
	else if (ai->currentNode == 0)
		ai->targetX = coords.x + PARK_SPOT_OFFSET_X;
	else if (ai->currentNode == 2)
		ai->targetX = coords.x - PARK_SPOT_OFFSET_X;

	ai->stateFlags |= STATEFLAGS_PARKING_IN;
}

// [0x18900] [D]
// The inverse of TryParkingCar (CivilianState_PARKED calls it after parkedTimer): targets
// the lane one over (GetTargetLaneCoords fixed 2, laneOffset 0xFE) and leaves only when
// no other car of this road stands within LANE_CHANGE_CELL_CLEAR cells in the way; the
// checks are one-sided, along the pull-out direction of the node.
int TryUnparkingCar(CIV_STATE *ai)
{
	CIV_ROUTE_DATA routeData;
	XYPAIR coords;
	CIV_STATE *o;
	int i, spotX;

	GetTargetLaneCoords(ai->currentRoad, ai->currentNode, 0, 2, 0xFE, &coords);
	ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
	ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;
	spotX = coords.x / MAP_CELL_SIZE;

	o = civilian_ai_data;
	for (i = 0; i < MAX_CIV_CARS; i++, o++)
	{
		if (ai->id == o->id || o->ctrlState == CIVSTATE_EMPTY)
			continue;
		if (o->currentRoad != ai->currentRoad)
			continue;

		if ((ai->currentNode & 1) != 0)
		{
			if (o->currentZ != ai->currentZ)
				continue;
			if (ai->currentNode == 1)
			{
				if (o->currentX >= ai->currentX && o->currentX - ai->currentX < LANE_CHANGE_CELL_CLEAR)
					return 1;
			}
			else
			{
				if (ai->currentX >= o->currentX && ai->currentX - o->currentX < LANE_CHANGE_CELL_CLEAR)
					return 1;
			}
		}
		else
		{
			if (o->currentX != spotX)
				continue;
			if (ai->currentNode == 0)
			{
				if (o->currentZ >= ai->currentZ && o->currentZ - ai->currentZ < LANE_CHANGE_CELL_CLEAR)
					return 1;
			}
			else
			{
				if (ai->currentZ >= o->currentZ && ai->currentZ - o->currentZ < LANE_CHANGE_CELL_CLEAR)
					return 1;
			}
		}
	}

	// the way out is clear: drive off as if the car had just spawned
	if ((ai->currentNode & 1) != 0)
	{
		ai->targetZ = 0x7FFFFFFF;
		ai->targetX = coords.x;
	}
	else
	{
		ai->targetX = 0x7FFFFFFF;
		ai->targetZ = coords.y;
	}
	ai->stateFlags = STATEFLAGS_PARKING_OUT;
	ai->ctrlState = CIVSTATE_MOVING;
	ai->turning = 1;
	ai->maxSpeed = CIV_MAX_SPEED;
	ROADS_GetNextJunction(car_data[ai->id + 1].location.vx, car_data[ai->id + 1].location.vz, ai->currentNode, &routeData);
	ai->distAhead = routeData.distAhead;
	return SelectNextRoad(ai, &routeData);
}

// [0x18C74] [D]
// Rolls for a lane change: one car in 8, kerb-lane cars only (stateFlags bit set or
// parking gate blocks), the car exactly one cell from the target column/row, and no other
// car of the road in the target cell (within LANE_CHANGE_CELL_CLEAR). Sets the new target
// and STATEFLAGS_NEW_TARGET; the lane change itself happens through the MOVING steering.
void TryChangingLanes(CIV_STATE *ai)
{
	CIV_STATE *o;
	XYPAIR coords;
	int i, spotX, spotZ, diff;

	if ((ai->stateFlags & STATEFLAGS_BUSY) != 0)
		return;
	if (((Random(ai->id) - ai->id) & LANE_CHANGE_CHANCE_MASK) != 0)
		return;

	GetTargetLaneCoords(ai->currentRoad, ai->currentNode, 0, 2, 0xFF, &coords);
	ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
	ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;
	spotX = coords.x / MAP_CELL_SIZE;
	spotZ = coords.y / MAP_CELL_SIZE;

	if ((ai->currentNode & 1) != 0)
	{
		// the car must be exactly one cell from the target row
		diff = ai->currentZ - spotZ;
		if (diff < 0 ? diff != -1 : diff != 1)
			return;

		o = civilian_ai_data;
		for (i = 0; i < MAX_CIV_CARS; i++, o++)
		{
			if (ai->id != o->id && o->currentRoad == ai->currentRoad && o->currentZ == spotZ
				&& ABS(ai->currentX - o->currentX) < LANE_CHANGE_CELL_CLEAR)
				return;
		}
		ai->stateFlags |= STATEFLAGS_NEW_TARGET;
		ai->targetZ = coords.y;
	}
	else
	{
		diff = ai->currentX - spotX;
		if (diff < 0 ? diff != -1 : diff != 1)
			return;

		o = civilian_ai_data;
		for (i = 0; i < MAX_CIV_CARS; i++, o++)
		{
			if (ai->id != o->id && o->currentRoad == ai->currentRoad && o->currentX == spotX
				&& ABS(ai->currentZ - o->currentZ) < LANE_CHANGE_CELL_CLEAR)
				return;
		}
		ai->stateFlags |= STATEFLAGS_NEW_TARGET;
		ai->targetX = coords.x;
	}
}

// [0x18F44] [D]
// The first car on the same road, node and lane ahead of this one (grid MAP_CELL_SIZE, the gap is the
// cell difference along the node axis; start distance 1000). Type 0 skips parked cars and
// refreshes the others' cells from their positions first, type 1 counts them. Returns the
// slot, -1 when none within minDist (or when ai->field_14 is set).
// Type 1 measures nodes 0 and 2 the other way round along z than type 0 (as in the original).
int FindCarAhead(CIV_STATE *ai, int minDist, int type)
{
	CIV_STATE *o;
	int i, gap;

	gap = 1000;
	if (ai->field_14 != 0)
		return -1;

	ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
	ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;

	for (i = 0; i < MAX_CIV_CARS; i++)
	{
		o = &civilian_ai_data[i];

		if (o->id == ai->id || o->ctrlState == CIVSTATE_EMPTY
			|| (type == 0 && o->ctrlState == CIVSTATE_PARKED)
			|| ai->currentRoad != o->currentRoad || ai->currentNode != o->currentNode
			|| ai->laneOffset != o->laneOffset)
			continue;

		if (type == 0)
		{
			o->currentX = car_data[o->id + 1].location.vx / MAP_CELL_SIZE;
			o->currentZ = car_data[o->id + 1].location.vz / MAP_CELL_SIZE;
		}

		switch (ai->currentNode)
		{
		case 1:
			if (ai->currentX < o->currentX)
				gap = o->currentX - ai->currentX;
			break;
		case 2:
			if (type == 0)
			{
				if (o->currentZ < ai->currentZ)
					gap = ai->currentZ - o->currentZ;
			}
			else if (ai->currentZ < o->currentZ)
				gap = o->currentZ - ai->currentZ;
			break;
		case 3:
			if (o->currentX < ai->currentX)
				gap = ai->currentX - o->currentX;
			break;
		case 0:
			if (type == 0)
			{
				if (ai->currentZ < o->currentZ)
					gap = o->currentZ - ai->currentZ;
			}
			else if (o->currentZ < ai->currentZ)
				gap = ai->currentZ - o->currentZ;
			break;
		}

		if (gap >= 0 && minDist >= gap)
			return i;
	}

	return -1;
}

// [0x192D0] [D]
// NOTE: invented name - car id is in the roadblock car list.
int IsRoadblockCar(ROADBLOCK *rb, int carId)
{
	char *slotPtr, *slotEnd;

	slotPtr = rb->AI_Slot;
	slotEnd = &rb->AI_Slot[rb->NumCarsSavedForBlock];
	while (slotPtr < slotEnd)
	{
		if (*slotPtr++ == carId)
			return 1;
	}
	return 0;
}

// [0x19314] [D]
// NOTE: PC RequestRoadBlock has only the dir argument; the PSX version fills this ROADBLOCK.
// The player must be on a plain road (not a junction), long enough, travelling along its
// axis; the block needs the lane count of both directions of that road.
int RequestRoadBlock(ROADBLOCK *rb, unsigned char dir)
{
	unsigned short roadOrJunction;
	int road;
	char lanes;

	if (rb->RoadblockTimer != 0 || rb->RoadToBlock != -1)
		return 0;

	roadOrJunction = (unsigned short)ROADS_GetRoadOrJunction(car_data[0].location.vx, car_data[0].location.vz);
	if ((roadOrJunction & 0xC000) != 0)
		return 0;
	if (Roads[roadOrJunction].Length < ROADBLOCK_MIN_LENGTH)
		return 0;

	road = roadOrJunction;
	if ((dir & 1) != RoadBounds[road].dir)
		return 0;

	lanes = RoadLaneInfo[road].lanes[dir] + RoadLaneInfo[road].lanes[(dir + 2) & 3];
	rb->NumCarsNeededForRoad = lanes;
	if (lanes == 0)
		return 0;

	rb->NumCarsSavedForBlock = 0;
	rb->RoadToBlock = roadOrJunction;
	rb->DirectionToRoadblock = dir;
	rb->status = 1;
	return 1;
}

// [0x1943C] [D]
// Grows the block while its status is 1: places the block position on the far side of the
// road from the player, finds the adjacent road for the second wave (and the gap in it),
// counts the cars needed (at difficulty 1/2 the count roughly doubles, so the block
// assembles later), frees surplus cars, requests new ones, and calls CreateRoadblock once
// the saved count matches.
int SetupRoadBlock(ROADBLOCK *rb)
{
	ROADBOUNDS *bounds;
	CIV_STATE *ai;
	COP *cop;
	int adjacent, needed, adjust, dir, slot;

	if (rb->status != 1)
		return 1;

	dir = rb->DirectionToRoadblock;
	bounds = &RoadBounds[rb->RoadToBlock];

	if ((dir & 1) != 0)
	{
		rb->position.vz = -MAP_CELL_SIZE * bounds->y2;
		rb->position.vx = car_data[0].location.vx + ((dir == 1) ? ROADBLOCK_PLAYER_OFFSET : -ROADBLOCK_PLAYER_OFFSET);
	}
	else
	{
		rb->position.vx = MAP_CELL_SIZE * bounds->x1;
		rb->position.vz = car_data[0].location.vz + ((dir == 0) ? ROADBLOCK_PLAYER_OFFSET : -ROADBLOCK_PLAYER_OFFSET);
	}

	adjacent = ROADS_FindAdjacentRoad(rb->position.vx, rb->position.vz, dir, &rb->adjacentRoadInfo);
	rb->AdjacentRoad = adjacent;
	if (adjacent == -1)
	{
		rb->NumCarsNeededForAdjacentRoad = 0;
		rb->adjacentRoadInfo.gap.clear = 0;
	}
	else
	{
		rb->NumCarsNeededForAdjacentRoad = RoadLaneInfo[adjacent].lanes[dir]
			+ RoadLaneInfo[adjacent].lanes[(dir + 2) & 3];
	}

	needed = rb->NumCarsNeededForRoad + rb->NumCarsNeededForAdjacentRoad + rb->adjacentRoadInfo.gap.clear;
	if (gDifficulty > 0 && gDifficulty < 3)
	{
		adjust = needed - 1;
		if (rb->adjacentRoadInfo.gap.clear == 0)
		{
			adjust = needed - 2;
			if (adjacent == -1)
				adjust = needed - 1;
		}
		needed += adjust;
	}

	// free surplus cars
	while (needed < rb->NumCarsSavedForBlock)
	{
		slot = rb->AI_Slot[--rb->NumCarsSavedForBlock];
		ai = &civilian_ai_data[slot];
		if (ai->ctrlState != CIVSTATE_EMPTY && gMissionRecording != 0
			&& (CameraCnt != lastRemovedCarFrame || slot != lastRemovedCarSlot))
		{
			lastRemovedCarSlot = slot;
			lastRemovedCarFrame = CameraCnt;
		}
		if (ai->IsCopCar != 0)
			RemoveCop(&cop_data[ai->IsCopCar - 1]);
		if (ai->ctrlState == CIVSTATE_BLOCKING)
			ResetRoadBlock(&Roadblock);
		ai->ctrlState = CIVSTATE_EMPTY;
		ai->turning = 0;
		civilian_slots[--num_civilian_ai_cars] = slot;
	}

	// request one more car while the block is short
	if (rb->NumCarsSavedForBlock < needed)
	{
		slot = -1;
		if (num_civilian_ai_cars != MAX_CIV_CARS)
		{
			slot = civilian_slots[num_civilian_ai_cars];
			num_civilian_ai_cars++;
		}
		if (slot != -1)
		{
			rb->AI_Slot[rb->NumCarsSavedForBlock] = slot;
			rb->NumCarsSavedForBlock++;
		}
	}

	if (rb->NumCarsSavedForBlock != needed)
		return rb->NumCarsSavedForBlock;
	if (CreateRoadblock(rb) == 0)
		return RemoveRoadBlock(rb);
	return 1;
}

// [0x197E0] [D] [A]
// NOTE: [A] - a failed InstantCivCar (-1) no longer writes civilian_ai_data[-1] (see below).
// NOTE: D1 roadblock helper. Places numCars civilian cars as a road block at world (vx,vz)
// on road `road`, stepping one cell per car along `direction` with a lateral spread by
// difficulty; `flag` skips the second car of a pair when zero and this is the last car.
// Called by CreateRoadblock. Param names from the call site, types from the decompiled
// arguments.
BOOL AddRoadBlockCar(int vx, int vz, int road, int direction, int numCars, char flag)
{
	int *alongPtr, *sidePtr;
	BOOL result;
	int lateralStep, sideAngle, angle, i, carId, rand;
	int x, z, prevX, prevZ;
	char extraCarFlag;

	x = vx;
	z = vz;
	extraCarFlag = flag;
	if ((direction & 1) != 0)
	{
		alongPtr = &z;
		sidePtr = &x;
	}
	else
	{
		alongPtr = &x;
		sidePtr = &z;
	}

	lateralStep = 0;
	if (gDifficulty == 1)
		lateralStep = ROADBLOCK_LATERAL_1;
	else if (gDifficulty == 2)
		lateralStep = ROADBLOCK_LATERAL_2;
	if ((unsigned int)(direction - 2) < 2)
		lateralStep = -lateralStep;

	result = 1;
	i = 0;
	if (numCars > 0)
	{
		sideAngle = ((((direction - 1) & 3) + 2) & 3) << 10;
		angle = ((direction + 2) & 3) << 10;
		do
		{
			// NOTE: InstantCivCar can fail (no free slot) and the IDB then indexes
			// civilian_ai_data[-1] - junk the original writes into felonyData; skipped here.
			carId = InstantCivCar(x, SPAWN_CAR_Y, z, angle - ((Random(i) & 0x3FF) - ANGLE_JITTER_BASE), 1);
			if (carId >= 0)
				civilian_ai_data[carId].currentRoad = road;

			// the second car of the pair is skipped when flag is clear and this is the last
			if (extraCarFlag == 0 && i >= numCars - 1)
				goto step;

			if (gDifficulty == 1 || gDifficulty == 2)
			{
				prevX = x;
				prevZ = z;
				*alongPtr += ROADBLOCK_CAR_SPACING;
				*sidePtr += lateralStep;
				carId = InstantCivCar(x, SPAWN_CAR_Y, z, (gDifficulty == 1 ? sideAngle : angle) - ((Random(i) & 0x3FF) - ANGLE_JITTER_BASE), 1);
				x = prevX;
				z = prevZ;
				if (carId >= 0)
					civilian_ai_data[carId].currentRoad = road;
			}

step:
			*alongPtr += MAP_CELL_SIZE;
			rand = Random(i++);
			*sidePtr += 128 - (rand & 0xFF);
			result = i < numCars;
		}
		while (i < numCars);
	}
	return result;
}

// [0x19AF4] [D]
// The block is complete: frees the cars saved for it (AddRoadBlockCar re-spawns them as
// wrecks), spawns the main wave and the adjacent-road wave, and starts the timer.
int CreateRoadblock(ROADBLOCK *rb)
{
	ROADBOUNDS *bounds;
	CIV_STATE *ai;
	char *slotPtr, *slotEnd;
	int vx, vz, adjacent, direction, slot;

	vx = rb->position.vx;
	vz = rb->position.vz;
	adjacent = rb->AdjacentRoad;
	direction = rb->DirectionToRoadblock;

	if (!CanPlaceRoadblock(rb, vx, vz))
		return 0;

	slotPtr = rb->AI_Slot;
	slotEnd = &rb->AI_Slot[rb->NumCarsSavedForBlock];
	while (slotPtr < slotEnd)
	{
		slot = *slotPtr++;
		ai = &civilian_ai_data[slot];
		if (ai->ctrlState != CIVSTATE_EMPTY && gMissionRecording != 0
			&& (CameraCnt != lastRemovedCarFrame || slot != lastRemovedCarSlot))
		{
			lastRemovedCarSlot = slot;
			lastRemovedCarFrame = CameraCnt;
		}
		if (ai->IsCopCar != 0)
			RemoveCop(&cop_data[ai->IsCopCar - 1]);
		if (ai->ctrlState == CIVSTATE_BLOCKING)
			ResetRoadBlock(&Roadblock);
		ai->ctrlState = CIVSTATE_EMPTY;
		ai->turning = 0;
		civilian_slots[--num_civilian_ai_cars] = slot;
	}

	AddRoadBlockCar(vx, vz, rb->RoadToBlock, direction, rb->NumCarsNeededForRoad, 0);
	rb->status = 2;
	rb->RoadblockTimer = ROADBLOCK_LIFETIME;
	if (adjacent != -1)
	{
		bounds = &RoadBounds[adjacent];
		if (direction == 1 || direction == 3)
			vz = -MAP_CELL_SIZE * bounds->y2;
		else
			vx = MAP_CELL_SIZE * bounds->x1;
		AddRoadBlockCar(vx, vz, adjacent, direction, rb->NumCarsNeededForAdjacentRoad + rb->adjacentRoadInfo.gap.clear,
			rb->adjacentRoadInfo.gap.clear);
	}
	return 1;
}

// [0x19DAC] [D]
// NOTE: invented name - IsRoadBlockPossible for RoadToBlock and AdjacentRoad (CellEmpty
// for the gap); inlined in PC CreateRoadblock.
BOOL CanPlaceRoadblock(ROADBLOCK *rb, int x, int z)
{
	VECTOR position;

	if (rb->RoadToBlock == -1 || IsRoadBlockPossible(rb, x, z, rb->RoadToBlock) == 0)
		return 0;
	if (rb->AdjacentRoad == -1)
		return 1;
	if (rb->adjacentRoadInfo.gap.clear == 0)
		return IsRoadBlockPossible(rb, x + rb->adjacentRoadInfo.offset.vx, z + rb->adjacentRoadInfo.offset.vy, rb->AdjacentRoad);
	position.vx = x + rb->adjacentRoadInfo.gap.offset.vx;
	position.vz = z + rb->adjacentRoadInfo.gap.offset.vy;
	if (CellEmpty(&position) == 0)
		return 0;
	return IsRoadBlockPossible(rb, x + rb->adjacentRoadInfo.offset.vx, z + rb->adjacentRoadInfo.offset.vy, rb->AdjacentRoad);
}

// [0x19E88] [D]
// The block spot (x, z) works when it maps to `road`, the road ahead of it is long enough,
// and no other AI car of that road stands within ROADBLOCK_CELL_CLEAR cells of the spot.
int IsRoadBlockPossible(ROADBLOCK *rb, int x, int z, int road)
{
	CIV_ROUTE_DATA routeData;
	CIV_STATE *o;
	int i, cellX, cellZ;

	if (ROADS_GetNextJunction(x, z, rb->DirectionToRoadblock, &routeData) != 0)
		return 0;
	if (routeData.road != road)
		return 0;
	if (routeData.distAhead < ROADBLOCK_DISTAHEAD_MIN)
		return 0;

	cellX = x / MAP_CELL_SIZE;
	cellZ = z / MAP_CELL_SIZE;
	o = civilian_ai_data;
	for (i = 0; i < MAX_CIV_CARS; i++, o++)
	{
		if (o->currentRoad != road)
			continue;
		if ((rb->DirectionToRoadblock & 1) != 0)
		{
			if (ABS(cellX - o->currentX) < ROADBLOCK_CELL_CLEAR)
				return 0;
		}
		else
		{
			if (ABS(cellZ - o->currentZ) < ROADBLOCK_CELL_CLEAR)
				return 0;
		}
	}
	return 1;
}

// [0x19FEC] [D]
// NOTE: PC ControlRoadBlock role: D1 only counts RoadblockTimer down; placement/removal
// live in RequestRoadBlock/CreateRoadblock/RemoveRoadBlock.
void ControlRoadBlock(ROADBLOCK *rb)
{
	if (rb->RoadblockTimer != 0)
		rb->RoadblockTimer--;
}

// [0x1A008] [D]
int ResetRoadBlock(ROADBLOCK *rb)
{
	rb->status = 0;
	rb->RoadToBlock = -1;
	rb->NumCarsNeededForRoad = 0;
	rb->NumCarsNeededForAdjacentRoad = 0;
	rb->NumCarsSavedForBlock = 0;
	return -1;
}

// [0x1A024] [D]
// Frees every car saved for the block and zeroes it.
int RemoveRoadBlock(ROADBLOCK *rb)
{
	CIV_STATE *ai;
	char *slotPtr, *slotEnd;
	int slot;

	slotPtr = rb->AI_Slot;
	slotEnd = &rb->AI_Slot[rb->NumCarsSavedForBlock];
	while (slotPtr < slotEnd)
	{
		slot = *slotPtr++;
		ai = &civilian_ai_data[slot];
		if (ai->ctrlState != CIVSTATE_EMPTY && gMissionRecording != 0
			&& (CameraCnt != lastRemovedCarFrame || slot != lastRemovedCarSlot))
		{
			lastRemovedCarSlot = slot;
			lastRemovedCarFrame = CameraCnt;
		}
		if (ai->IsCopCar != 0)
			RemoveCop(&cop_data[ai->IsCopCar - 1]);
		if (ai->ctrlState == CIVSTATE_BLOCKING)
			ResetRoadBlock(&Roadblock);
		ai->ctrlState = CIVSTATE_EMPTY;
		ai->turning = 0;
		civilian_slots[--num_civilian_ai_cars] = slot;
	}
	rb->RoadblockTimer = 0;
	return ResetRoadBlock(rb);
}

// [0x1A30C] [D]
// Runs the traffic: MAX_CIV_CARS cars (24 while a mission is recorded or replayed, around car 23). A
// moving car looks 500 ahead for its state function; cars 27 cells or more away are removed,
// a parked car that is not hit sleeps after 20 frames. Then refills the traffic up to MAX_CIV_CARS cars
// (18 while recording).
void ControlAI(void)
{
	CIV_STATE *ai;
	CAR_DATA *cp;
	int pingX, pingZ;
	int maxTraffic, maxActive, carsToAdd;
	int dx, dz;
	int slot;

	if (gMissionRecording != 0 || gMissionReplaying != 0)
	{
		pingX = car_data[MISSION_CAR_ID].location.vx;
		pingZ = car_data[MISSION_CAR_ID].location.vz;
	}
	else
	{
		pingX = car_data[0].location.vx;
		pingZ = car_data[0].location.vz;
	}

	GetPingPoints();

	maxTraffic = MAX_CIV_CARS_MISSION;
	if (gMissionReplaying == 0 && gMissionRecording == 0)
		maxTraffic = MAX_CIV_CARS;

	ai = civilian_ai_data;
	cp = &car_data[1];
	for (slot = 0; slot < maxTraffic; slot++, ai++, cp++)
	{
		if (ai->ctrlState != CIVSTATE_PARKED)
		{
			cp->location.vx += (RSIN(cp->direction) * 500 + 2048) >> 12;
			cp->location.vz += (RCOS(cp->direction) * 500 + 2048) >> 12;
		}

		CivilianStateFunction[ai->ctrlState](ai);

		if (ai->ctrlState != CIVSTATE_EMPTY)
		{
			dx = cp->location.vx - pingX;
			if (dx < 0)
				dx = pingX - cp->location.vx;

			dz = cp->location.vz - pingZ;
			if (dz < 0)
				dz = pingZ - cp->location.vz;

			if ((dx / MAP_CELL_SIZE) * (dx / MAP_CELL_SIZE) + (dz / MAP_CELL_SIZE) * (dz / MAP_CELL_SIZE) >= 730)
			{
				// too far away (RemoveCivilianCar inlined)
				if (slot < MAX_CIV_CARS)
				{
					if (ai->ctrlState != CIVSTATE_EMPTY && gMissionRecording != 0 &&
						(CameraCnt != lastRemovedCarFrame || slot != lastRemovedCarSlot))
					{
						lastRemovedCarSlot = slot;
						lastRemovedCarFrame = CameraCnt;
					}

					if (ai->IsCopCar != 0)
						RemoveCop(&cop_data[ai->IsCopCar - 1]);

					if (ai->ctrlState == CIVSTATE_BLOCKING)
						ResetRoadBlock(&Roadblock);

					ai->ctrlState = CIVSTATE_EMPTY;
					ai->turning = 0;
					civilian_slots[--num_civilian_ai_cars] = slot;
				}

				continue;
			}

			ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
			ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;

			if (ai->ctrlState == CIVSTATE_PARKED && ai->wrecked == 0 && cp->mayBeColliding == 0)
			{
				if ((unsigned char)ai->pingOutTimer >= 20)
					continue;

				ai->pingOutTimer++;
			}

			if (ai->ctrlState == CIVSTATE_PURSUIT)
			{
				StepCarPhysics(cp, 0);
			}
			else
			{
				if (cp->wheel_speed > 0)
					ai->speed = cp->speed;
				else
					ai->speed = -cp->speed;

				if (slot < MAX_CIV_CARS)
				{
					ControlSpeed(ai, cp);
					StepCarPhysics(cp, 0);
				}

				if (ai->ctrlState == CIVSTATE_MOVING && (CameraCnt & 1) != 0)
				{
					if (ai->distAhead >= 18001 && ai->targetX == 0x7FFFFFFF && ai->targetZ == 0x7FFFFFFF)
						TryChangingLanes(ai);
					else
						TryParkingCar(ai);
				}
			}
		}

		if (ai->IsCopCar != 0)
			ControlCopDetectModes(ai);
	}

	num_ai_cars_inactive = 0;
	ai = civilian_ai_data;
	for (slot = 0; slot < MAX_CIV_CARS; slot++, ai++)
	{
		if (ai->ctrlState == CIVSTATE_EMPTY)
			num_ai_cars_inactive++;
	}

	num_ai_cars_active = MAX_CIV_CARS - num_ai_cars_inactive;

	if (gMissionReplaying != 0)
		num_civilian_ai_cars = num_ai_cars_active;

	maxActive = MAX_CIV_CARS;
	if (gMissionRecording != 0)
		maxActive = 18;

	if (num_ai_cars_active < maxActive)
	{
		carsToAdd = num_ai_cars_inactive;
		if (maxActive < num_ai_cars_inactive)
			carsToAdd = maxActive;

		while (carsToAdd-- != 0)
			AddCarRelativeToPlayer();
	}
}

// [0x1A1BC] [D]
// 1 when cp is just behind the player's car: the direction difference within 1692..2404, the
// player's box (9000 back, 9000 to the sides), at least 3686400 along the player's forward
// axis and inside the half-angle wedge 974 to both sides.
BOOL PlayerCloseToCar(CAR_DATA *cp)
{
	int dx, dz;

	if ((unsigned int)(((car_data[0].direction & 0xFFFF) - cp->direction) & 0xFFF) - 1692 < 0x2C9)
	{
		dx = cp->location.vx - car_data[0].location.vx;
		dz = cp->location.vz - car_data[0].location.vz;

		if ((unsigned int)(dx + 9000) >= 0x4651)
			return 0;
		if (dz < -9000)
			return 0;
		if (dz >= 9001)
			return 0;

		if (dx * rcossin_tbl[2 * (car_data[0].direction & 0xFFF)]
			+ dz * rcossin_tbl[2 * (car_data[0].direction & 0xFFF) + 1] < -3686400)
			return 0;

		return dx * rcossin_tbl[2 * ((car_data[0].direction & 0xFFFF) + 974 & 0xFFF)]
			+ dz * rcossin_tbl[2 * ((car_data[0].direction & 0xFFFF) + 974 & 0xFFF) + 1] >= -2457600
			&& dx * rcossin_tbl[2 * ((car_data[0].direction & 0xFFFF) - 974 & 0xFFF)]
			+ dz * rcossin_tbl[2 * ((car_data[0].direction & 0xFFFF) - 974 & 0xFFF) + 1] >= -2457600;
	}

	return 0;
}

// [0x1AC18] [D]
// NOTE: PC CheckRedLights role: finds the shared junction between PlayerLastRoad and
// roadId, compares their entry indices and returns whether the player entered against the
// active light: the entry axis light must be red (phase 1) and past the grace window.
int CheckRedLights(int roadId)
{
	JENTRY *entry;
	ROAD *road;
	int entryIndex, newEntryIndex, junctionId, lightAxis;

	if (PlayerLastRoad == -1)
		return 0;
	if (PlayerLastRoad == roadId)
		return 0;

	road = &Roads[roadId];

	// the junction entry the player came in through: search roadId's two junctions
	entryIndex = 0;
	junctionId = -1;
	for (entryIndex = 0, entry = &Junctions[road->JunctionA].JunctionEntry[0]; entryIndex < MAX_JUNCTION_ENTRIES; entryIndex++, entry++)
	{
		if (entry->ViaRoad == PlayerLastRoad)
		{
			junctionId = road->JunctionA;
			break;
		}
	}
	if (junctionId == -1)
	{
		if (road->JunctionB == -1)
			return 0;
		for (entryIndex = 0, entry = &Junctions[road->JunctionB].JunctionEntry[0]; entryIndex < MAX_JUNCTION_ENTRIES; entryIndex++, entry++)
		{
			if (entry->ViaRoad == PlayerLastRoad)
			{
				junctionId = road->JunctionB;
				break;
			}
		}
		if (junctionId == -1)
			return 0;
	}

	if (Junctions[junctionId].Type != 1)
		return 0;

	// the entry the road takes out of that junction (4 when roadId is not an entry)
	for (newEntryIndex = 0; newEntryIndex < MAX_JUNCTION_ENTRIES; newEntryIndex++)
	{
		if (Junctions[junctionId].JunctionEntry[newEntryIndex].ViaRoad == roadId)
			break;
	}

	// the light axis of the entry the player came in through; the exit one entry on is
	// forgiven (a turn right after the entry)
	if (entryIndex == 1)
	{
		lightAxis = 1;
		if (newEntryIndex == 0)
			return 0;
	}
	else if (entryIndex >= 2)
	{
		if (entryIndex == 2)
		{
			lightAxis = 0;
			if (newEntryIndex == 1)
				return 0;
		}
		else
		{
			lightAxis = entryIndex & 1;
			if (entryIndex == 3)
			{
				if (newEntryIndex == 2)
					return 0;
				lightAxis = 1;
			}
		}
	}
	else
	{
		lightAxis = entryIndex & 1;
		if (entryIndex == 0)
		{
			lightAxis = 0;
			if (newEntryIndex == 3)
				return 0;
		}
	}

	if (lightAxis == 0)
	{
		if (JunctionLightsNS != 1 || JunctionLightsTimer >= RED_LIGHT_GRACE_TIMER)
			return 0;
		return 1;
	}
	if (JunctionLightsWE != 1 || JunctionLightsTimer >= RED_LIGHT_GRACE_TIMER)
		return 0;
	return 1;
}

// [0x1AE7C] [D]
// NOTE: stores rain/snow/night flags into the replay parameter block; D2 StoreGameFlags
// role. The IDB types ReplayParameterPtr as int *, but the access is a halfword store at
// byte 0x12 (+9 shorts), between the int fields.
int StoreGameFlags(void)
{
	unsigned short flags;

	flags = gRainCount != 0;
	if (gSnowCount != 0)
		flags = (gRainCount != 0) | 2;
	if (gNight == 1)
		flags |= 4;
	*(unsigned short *)((unsigned char *)ReplayParameterPtr + 0x12) = flags;
	return 1;
}

// [0x1AECC] [D]
// NOTE: name invented - reads the weather flags back from the replay parameter block
// (+0x12) into gRainCount/gSnowCount; counterpart of StoreGameFlags. The night flag is
// not restored. Returns the snow flag scaled as the original leaves it in the register.
int RestoreGameFlags(void)
{
	unsigned short flags;
	unsigned char rain, snow;

	flags = *(unsigned short *)((unsigned char *)ReplayParameterPtr + 0x12);
	rain = (flags & 1) != 0;
	snow = (flags & 2) != 0;
	gRainCount = 180 * rain;
	gSnowCount = 180 * snow;
	return 180 * snow;
}

// [0x1AF2C] [D]
// Places car carId at pos on the ground facing direction; a car other than the player's is a
// lead car (CIVSTATE_LEADING) with model and palette. The camera goes over the car.
int InitCar(int carId, int *pos, int direction, char model, char palette)
{
	CIV_STATE *ai;
	CAR_DATA *cp;
	VECTOR startPos;

	cp = &car_data[carId];
	memset(cp, 0, sizeof(CAR_DATA));

	startPos.vx = pos[0];
	startPos.vz = pos[2];
	startPos.vy = MapHeight(&startPos) + 163;
	InitCarPhysics(&car_data[carId], (LONGVECTOR *)&startPos);
	car_data[carId].direction = direction;
	TempBuildHandlingMatrix(&car_data[carId], 1);

	if (carId != 0)
	{
		ai = &civilian_ai_data[carId - 1];
		memset(ai, 0, sizeof(CIV_STATE));

		ai->model = model;
		ai->IsCopCar = 0;
		ai->palette = palette;
		ai->ctrlState = CIVSTATE_LEADING;
		ai->wrecked = 1;
		ai->id = carId - 1;

		CreateDentableCar(carId, (unsigned char)ai->model);

		if (ai->model == 3 && GameLevel == 5)
			ai->palette = 5;
	}
	else
	{
		CreateDentableCar(0, 0);
	}

	cp = &car_data[carId];
	cp->id = carId;
	cp->model = model;

	camera_position.vy = -400;
	camera_position.vx = cp->location.vx;
	camera_position.vz = cp->location.vz;

	return cp->location.vz;
}

// [0x1B198] [D]
// NOTE: corrected invented name; NOT PC CopCanSeePlayer. Returns an active non-cop car
// outside the player's PVS set when the car is ahead of the player and the player is
// ahead of the car (both facing dot products positive). Only ControlCopDetection calls
// it, to choose mission.targetCar while gWaitForTargetCar is set.
CAR_DATA *FindOncomingCivilianCar(char *pvs, int ccx, int ccz)
{
	CIV_STATE *ai;
	CAR_DATA *cp;
	char *copFlag;
	int playerDirection, carDirection;

	cp = &car_data[1];
	ai = civilian_ai_data;
	copFlag = (char *)&civilian_ai_data[0].IsCopCar;

	while (ai < &civilian_ai_data[MAX_CIV_CARS])
	{
		// copFlag[-4] is the record's ctrlState: the car must be active and not a cop
		if (copFlag[-4] != 0 && *copFlag == 0 && newPositionVisible(&cp->location, pvs, ccx, ccz) == 0)
		{
			playerDirection = car_data[0].direction & 0xFFF;
			if (car_data[0].wheel_speed < 0)
				playerDirection = -car_data[0].direction & 0xFFF;
			// the car is ahead of the player
			if ((cp->location.vx - car_data[0].location.vx) * rcossin_tbl[2 * playerDirection]
				+ (cp->location.vz - car_data[0].location.vz) * rcossin_tbl[2 * playerDirection + 1] > 0)
			{
				carDirection = cp->direction;
				if (cp->wheel_speed < 0)
					carDirection = -carDirection;
				// and the player is ahead of the car
				if ((car_data[0].location.vx - cp->location.vx) * rcossin_tbl[2 * (carDirection & 0xFFF)]
					+ (car_data[0].location.vz - cp->location.vz) * rcossin_tbl[2 * (carDirection & 0xFFF) + 1] > 0)
					return cp;
			}
		}
		copFlag += sizeof(CIV_STATE);
		ai++;
		cp++;
	}
	return 0;
}

// [0x4C8F8] [D]
// NOTE: invented name. Remembers the id of the last parked AI car the player hit in
// debugRotation (the IDB name; the IDB has no reader for it).
int SetLastHitCar(int carId)
{
	if (civilian_ai_data[carId - 1].wrecked != 1)
		debugRotation = carId;
	return 1;
}
