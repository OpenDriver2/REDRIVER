#include "driver.h"
/* Driver 1 PSX - civilian traffic AI, roads, junctions and roadblocks.
   IDA folder: GAME\AI.C (0x1250C-0x1B380, SetLastHitCar at 0x4C8F8). */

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
#define ROADBLOCK_SETUP			1	/* ROADBLOCK.status: the cars are being collected */
#define ROADBLOCK_PLACED		2	/* the block stands */
#define ROADBLOCK_SIDE_JITTER	128	/* each car is moved 128 - (Random & 0xFF) to the side */
#define ROADBLOCK_CELL_CLEAR	3	/* a car within this many cells vetoes the block spot */
#define ROADBLOCK_CAR_SPACING	MAP_HALF_CELL
#define ROADBLOCK_LATERAL_1		MAP_CELL_SIZE	/* lateral spread at difficulty 1 */
#define ROADBLOCK_LATERAL_2		1750	/* difficulty 2 */
#define SPAWN_CAR_Y				-250	/* the ground height AddRoadBlockCar spawns cars at */
#define ANGLE_JITTER_BASE		1536	/* the Random & 0x3FF jitter is subtracted from this */
#define TRAFFIC_IDLE_FRAMES		20	/* an unhit parked car sleeps after this many frames */

#define ANGLE_QUARTER			(ANGLE_CIRCLE / 4)
#define NODE_ANGLE_SHIFT		10		/* node (0-3) << 10: the direction of the node */
#define AI_NO_TARGET			0x7FFFFFFF	/* CIV_STATE.targetX / targetZ: no lane target */
#define JUNCTION_NONE			0x3FFF	/* CIV_ROUTE_DATA.junction: off the road network */
#define CAR_BOX_HALF_WIDTH		180		/* pre_rotated_boxes: the 360 x 900 car box */
#define CAR_BOX_HALF_LENGTH		450
#define PRE_ROTATED_BOXES		256		/* one box per PRE_ROTATED_STEP angle units of a quarter turn */
#define PRE_ROTATED_STEP		4
#define SLOWCAR_HALF_TURNING	180		/* SlowCarInWayCheck: the half length of the test box at a turn */
#define SLOWCAR_HALF			300
#define SLOWCAR_REACH_TURNING	400		/* the reach ahead: speed + 400 at a turn, else 16 * speed + 1750 */
#define SLOWCAR_REACH_SCALE		16
#define SLOWCAR_REACH			1750
#define SHORT_ROAD_LENGTH		4		/* Roads[].Length below this: no ping points, junction checks in RoadNotSafeToEnter */
#define SLOW_CAR_SPEED			30		/* RoadNotSafeToEnter: a slower car entering the target road blocks it */
#define ENTER_CHECK_DIST		3000	/* ... within this distAlongSegment (ENTER_CHECK_DIST_TURNING for a turning car) */
#define ENTER_CHECK_DIST_TURNING	6000
#define GIVE_WAY_DIST			16500	/* the give way lists: cars within this distAhead are waited for */
#define GIVE_WAY_TURN_DIST		10500	/* SafeToSpeedUp: a turning car within this */
#define IN_JUNCTION_FLAG		0x80	/* the give way lists: id | 0x80 for a car already in the junction */
#define JUNCTION_STOP_DIST		650		/* distAhead within which the car stops or drives into the junction */
#define NEXT_ROAD_DIST			3000	/* ControlSpeed: the road ahead is picked again within this (STATEFLAGS_NEXT_ROAD) */
#define TURN_SPEED				60		/* maxSpeed through a junction when turning */
#define AMBER_SPEED				90		/* maxSpeed cap approaching a red light */
#define JUNCTION_LIGHT_RED		1		/* JunctionLightsNS / WE phase */
#define JUNCTION_LIGHT_GREEN	3		/* NOTE: guess - ControlSpeed lets cars into the junction in this phase */
#define JFLAG_GIVE_WAY			1		/* NOTE: guess - CIV_ROUTE_DATA.flags: the cars give way at the junction ahead */
#define JENTRY_CLOSED			2		/* NOTE: guess - JENTRY.JunctionFlags: the entry is not an exit */
#define ROAD_FLAG_PARKING		1		/* ROAD.Flags: cars may park on the road */
#define ROAD_INFO_PARK_SPOT		2		/* NOTE: guess - road map info: a ping point there spawns a parked car */
#define THRUST_ACCEL			5000	/* ControlSpeed: thrust = scale * speed difference / SPEED_DIFF_MAX */
#define THRUST_BRAKE			7000
#define SPEED_DIFF_MAX			32		/* the speed difference is clamped to +-32 */
#define BRAKE_LIGHT_DIFF		20		/* field_15 (braking) when slowing by more than this */
#define STOP_DECEL				16		/* ControlMaxSpeed: maxSpeed drop per frame while stopping */
#define PING_RADIUS				19		/* cutout_offsets: the ping circle radius in cells */
#define PING_ANGLE_STEP			32
#define PING_INFO_NONE			0xFF	/* GetPingInfo: no car this frame */
#define PING_INFO_REMOVE		0xFE	/* GetPingInfo: remove the car */
#define PLAYER_START_HEIGHT		164		/* InitPlayerCarPosition: the car above the ground */
#define START_CAMERA_HEIGHT		200
#define LANE_RANDOM				0xFF	/* GetTargetLaneCoords laneOffset: a random lane */
#define LANE_LAST				0xFE	/* the last lane */
#define LANE_LAST_ALONG			300		/* the target along the road for LANE_LAST */
#define ALONG_JITTER_MASK		0x1FF	/* else Random & 0x1FF - 256 */
#define ALONG_JITTER_HALF		256
#define LEVEL_NO_ROAD_AI		2		/* GameLevel without traffic or roadblocks; the start faces direction 0 */
#define LEVEL_NO_TRAFFIC		6		/* GameLevel without traffic */
#define LEVEL_MODEL3_PALETTE5	5		/* GameLevel where civilian model 3 uses palette 5 */
#define CIV_MODEL_COP			1
#define CIV_MODEL_BADGUY		2
#define CIV_MODEL_FIRST			2		/* civilian models 2 and 3 */
#define CIV_MODELS				2
#define CIV_MODEL_PALETTE5		3
#define CIV_PALETTES			4		/* palettes 1-4 */
#define CIV_PALETTE_LEVEL5		5
#define MOVING_ON_PARKING_MASK	7		/* AllocateAndPlaceCar: on a parking road one car in 8 parks */
#define PARKED_FLAG_MASK		3		/* three parked cars in 4 get the parked flag */
#define MIN_DIST_START			1024	/* the cell distance search starts here */
#define SPAWN_NEAR_CELLS		5		/* a moving car is placed with fewer than 11 cars within 5 cells */
#define SPAWN_MAX_NEARBY		11
#define SPAWN_MIN_CELLS			6		/* ... and none closer than 6 cells */
#define PARKED_SPAWN_MIN_CELLS	2
#define KERB_OFFSET				470		/* a parked car stands this far to the road side */
#define PARK_SPAWN_BEHIND		4500	/* a parked car needs this much road behind (distAlongSegment) */
#define PARK_SPAWN_AHEAD		3000	/* ... and ahead */
#define INSTANT_CAR_Y			200		/* InstantCivilianCar: the start height */
#define REMOVED_FRAME_NONE		0x10101010	/* lastRemovedCarFrame / lastRemovedCarSlot after InitialiseAI */
#define REMOVED_SLOT_NONE		99
#define ALIGN_SNAP_DIST			33		/* SteerCarIntoAllignment: the car snaps onto the target from closer */
#define ALIGN_MIN_SPEED			11		/* ... and steers only above this speed */
#define ALIGN_STEER_DIV_FAST	8		/* the wheel angle is the distance / 8 (kerb or pull out), else / 32 */
#define ALIGN_STEER_DIV			32
#define WRECKED_COUNT_LIMIT		0x7C	/* field_0d counts up to 125 while wrecked */
#define HORN_PLAYER_SPEED		31		/* CivilianState_MOVING: the horn when the player is faster than this */
#define HORN_MIN_SPEED			11
#define HORN_INTERVAL			13
#define HORN_SOUND_FIRST		6		/* sounds 6-8 */
#define HORN_ANGLE_MIN			1692	/* PlayerCloseToCar: the direction difference 1692..2404 (facing the player) */
#define HORN_ANGLE_RANGE		0x2C9
#define HORN_BOX				9000	/* within 9000 on both axes */
#define HORN_AHEAD_MIN			3686400	/* the forward dot product at least -900 * ONE */
#define HORN_WEDGE_ANGLE		974		/* the wedge 974 to both sides */
#define HORN_WEDGE_MIN			2457600	/* at least -600 * ONE */
#define CAR_AHEAD_START_GAP		1000	/* FindCarAhead: the gap before a car is found */
#define AI_LOOKAHEAD			500		/* ControlAI: a moving car is moved this far ahead for its state function */
#define REMOVE_DIST_SQ			730		/* a car this far (cells squared) from the ping car is removed */
#define MAX_CIV_CARS_RECORDING	18		/* the traffic refill cap while a mission is recorded */
#define ANGLE_JITTER_MASK		0x3FF
#define REPLAY_PARAM_FLAGS		0x12	/* the game flags halfword in the replay parameter block */
#define GAMEFLAG_RAIN			1
#define GAMEFLAG_SNOW			2
#define GAMEFLAG_NIGHT			4
#define WEATHER_COUNT			180		/* gRainCount / gSnowCount restored from the flags */
#define INITCAR_HEIGHT			163		/* InitCar: the car above the ground */
#define INITCAR_CAMERA_Y		(-400)

/* CIV_STATE.stateFlags bit roles (partly decoded: 0x40 is the headlights, set from gLightsOn) */
#define STATEFLAGS_NEW_TARGET	1	/* a lane/parking target was set (TryChangingLanes, TryParkingCar) */
#define STATEFLAGS_NEXT_ROAD	2	/* ControlSpeed picks the road ahead again within NEXT_ROAD_DIST */
#define STATEFLAGS_ONE_EXIT		4	/* SelectNextRoad found a single exit */
#define STATEFLAGS_STOPPING		8	/* the car stops and becomes CIVSTATE_PARKED */
#define STATEFLAGS_KERB			0x10	/* the target is the kerb spot (becomes STATEFLAGS_STOPPING there) */
#define STATEFLAGS_PULL_OUT		0x20	/* leaving a parking spot */
#define STATEFLAGS_BUSY			9	/* bits 0+3: a special target is being followed */
#define STATEFLAGS_PARKING_IN	0x11	/* NEW_TARGET + the kerb spot bit */
#define STATEFLAGS_PARKING_OUT	0x23	/* NEW_TARGET + bits 1 and 5, leaving a parking spot */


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

/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x8531C */
IVECTOR StartPositions[8] =
{
	{ 134000, 3000, 420740 },
	{ -101503, 999, 132631 },
	{ -10500, 3000, -22144 },
	{ -511645, 0, -200225 },
	{ 148808, 6163, -112000 },
	{ -170000, 6163, 361000 },
	{ -10500, -6163, -22144 },
	{ -8995, -6163, 63655 },
};
int gUseCopModel;	/* 0x96770 */
int gUseBadGuyModel;	/* 0x96774 */
int gMissionRecording;	/* 0x9677C */
int gMissionReplaying;	/* 0x96780 */
int debugRotation = -1;	/* 0x96C5C */
ROAD_LANE_INFO RoadLaneInfo[422];	/* 0x9E744 */

// [0x1250C] [D]
// The corners (x, z) of a car's box (360 x 900) rotated for every fourth direction.
// NOTE: 256 entries, so the table only covers the directions 0..1020 (PC: 1024 entries).
BOOL BuildPreRotatedBoxes(void)
{
	int i, c, s;

	for (i = 0; i < PRE_ROTATED_BOXES; i++)
	{
		c = RSIN(i * PRE_ROTATED_STEP + ANGLE_QUARTER);
		s = RSIN(i * PRE_ROTATED_STEP);

		pre_rotated_boxes[i][0][0] = (-CAR_BOX_HALF_WIDTH * c - CAR_BOX_HALF_LENGTH * s) >> 12;
		pre_rotated_boxes[i][0][1] = (-CAR_BOX_HALF_WIDTH * s + CAR_BOX_HALF_LENGTH * c) >> 12;
		pre_rotated_boxes[i][1][0] = (CAR_BOX_HALF_WIDTH * c - CAR_BOX_HALF_LENGTH * s) >> 12;
		pre_rotated_boxes[i][1][1] = (CAR_BOX_HALF_WIDTH * s + CAR_BOX_HALF_LENGTH * c) >> 12;
		pre_rotated_boxes[i][2][0] = (-CAR_BOX_HALF_WIDTH * c + CAR_BOX_HALF_LENGTH * s) >> 12;
		pre_rotated_boxes[i][2][1] = (-CAR_BOX_HALF_WIDTH * s - CAR_BOX_HALF_LENGTH * c) >> 12;
		pre_rotated_boxes[i][3][0] = (CAR_BOX_HALF_WIDTH * c + CAR_BOX_HALF_LENGTH * s) >> 12;
		pre_rotated_boxes[i][3][1] = (CAR_BOX_HALF_WIDTH * s - CAR_BOX_HALF_LENGTH * c) >> 12;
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
		half = SLOWCAR_HALF_TURNING;
		reach = ai->speed + SLOWCAR_REACH_TURNING;
	}
	else
	{
		half = SLOWCAR_HALF;
		reach = SLOWCAR_REACH_SCALE * ai->speed + SLOWCAR_REACH;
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
		box = pre_rotated_boxes[(dir & (ANGLE_QUARTER - 1)) / PRE_ROTATED_STEP][0];
		switch (dir & (3 * ANGLE_QUARTER))
		{
		case ANGLE_QUARTER:
			for (k = 0; k < 4; k++)
			{
				corner[2 * k] = -box[2 * k + 1];
				corner[2 * k + 1] = box[2 * k];
			}
			break;
		case 2 * ANGLE_QUARTER:
			for (k = 0; k < 4; k++)
			{
				corner[2 * k] = -box[2 * k];
				corner[2 * k + 1] = -box[2 * k + 1];
			}
			break;
		case 3 * ANGLE_QUARTER:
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

	if (Roads[ai->targetRoad].Length < SHORT_ROAD_LENGTH)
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

	limit = (civilian_ai_data[ai->id].turnDir != 0) ? ENTER_CHECK_DIST_TURNING : ENTER_CHECK_DIST;
	for (i = 0; i < MAX_CIV_CARS; i++)
	{
		o = &civilian_ai_data[i];
		if (o->ctrlState >= CIVSTATE_MOVING && o->id != ai->id && o->currentRoad == ai->targetRoad
			&& o->currentNode == (unsigned char)ai->targetNode
			&& o->distAlongSegment < limit)
		{
			if (o->speed < SLOW_CAR_SPEED)
				return 1;
		}
	}

	return 0;
}

// [0x130D4] [D]
// Give-way check before entering a junction: the cars turning through it are listed against
// the via roads left (node - 1) and right (node + 1) of our node - a car with distAhead
// < GIVE_WAY_DIST from the road, or already in the junction (id | 0x80) - and the lists are judged by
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
					idA[countA] = o->id | IN_JUNCTION_FLAG;
					countA++;
				}
			}

			for (i = 0; i < countA; i++)
			{
				if (distA[i] < GIVE_WAY_DIST)
				{
					if ((idA[i] & IN_JUNCTION_FLAG) != 0)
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
					idB[countB] = o->id | IN_JUNCTION_FLAG;
					countB++;
				}
			}

			for (i = 0; i < countB; i++)
			{
				if (distB[i] < GIVE_WAY_DIST)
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
					idA[countA] = o->id | IN_JUNCTION_FLAG;
					countA++;
				}
			}

			for (i = 0; i < countA; i++)
			{
				if (distA[i] < GIVE_WAY_DIST)
				{
					if ((idA[i] & IN_JUNCTION_FLAG) != 0)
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
				idA[countA] = o->id | IN_JUNCTION_FLAG;
				countA++;
			}
		}

		for (i = 0; i < countA; i++)
		{
			if (distA[i] < GIVE_WAY_DIST)
			{
				if ((idA[i] & IN_JUNCTION_FLAG) != 0)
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
				idB[countB] = o->id | IN_JUNCTION_FLAG;
				countB++;
			}
		}

		for (i = 0; i < countB; i++)
		{
			if (distB[i] < GIVE_WAY_DIST)
			{
				if ((idB[i] & IN_JUNCTION_FLAG) != 0)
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
// our node heading for the opposite node within distAhead < GIVE_WAY_DIST (or already in the junction)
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
				id[count] = o->id | IN_JUNCTION_FLAG;
				count++;
			}
		}

		for (i = 0; i < count; i++)
		{
			if (dist[i] < GIVE_WAY_DIST)
			{
				if ((id[i] & IN_JUNCTION_FLAG) != 0)
					return 0;
				turnDir = civilian_ai_data[id[i]].turnDir;
				if (turnDir != -1)
				{
					if (turnDir == 0)
						return 0;
					if (dist[i] < GIVE_WAY_TURN_DIST)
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

	if ((ai->stateFlags & STATEFLAGS_STOPPING) != 0 && cp->speed == 0 && ai->maxSpeed == 0)
	{
		ai->stateFlags &= ~STATEFLAGS_STOPPING;
		ai->ctrlState = CIVSTATE_PARKED;
		ai->turning = 0;
		ai->parkedTimer = -1;
		return;
	}

	if (ai->distAhead < NEXT_ROAD_DIST && (ai->stateFlags & STATEFLAGS_NEXT_ROAD) != 0)
	{
		if ((ai->stateFlags & STATEFLAGS_PULL_OUT) == 0)
		{
			ai->targetZ = AI_NO_TARGET;
			ai->targetX = AI_NO_TARGET;
		}
		ai->stateFlags &= ~STATEFLAGS_NEXT_ROAD;
		ROADS_GetNextJunction(car_data[ai->id + 1].location.vx, car_data[ai->id + 1].location.vz,
			ai->currentNode, &routeData);
		SelectNextRoad(ai, &routeData);
	}

	thrustState = 0;
	if (Junctions[ai->currentJunction].JWH == 0)
	{
		thrustState = 1;
		if (ai->turnDir != 1 && (ai->pathFlags & JFLAG_GIVE_WAY) == 0)
		{
			thrustState = 0;
			if ((ai->pathFlags & JFLAG_TRAFFIC_LIGHTS) != 0)
			{
				lightState = (ai->currentNode & 1) ? JunctionLightsWE : JunctionLightsNS;
				thrustState = 3;
				if (lightState != JUNCTION_LIGHT_GREEN)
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
		if (ai->driving == 0 && ai->distAhead < JUNCTION_STOP_DIST && SafeToEnterRoadGiveWay(ai))
		{
			ai->driving = 1;
			if (ai->turnDir != 0)
				ai->maxSpeed = TURN_SPEED;
			else
				ai->maxSpeed = CIV_MAX_SPEED;
		}
	}
	else if (thrustState == 2)
	{
		if (ai->ctrlState != CIVSTATE_TURNING && (ai->turnDir != 0 || ai->driving == 0))
		{
			belowBrakeSpeed = ai->maxSpeed < AMBER_SPEED + 1;
			ai->driving = 0;
			if (!belowBrakeSpeed)
				ai->maxSpeed = AMBER_SPEED;

			if (ai->distAhead < JUNCTION_STOP_DIST)
			{
				ai->maxSpeed = 0;
				ai->stateFlags &= ~(STATEFLAGS_NEW_TARGET | STATEFLAGS_PULL_OUT);
			}
		}
	}
	else if (ai->driving == 0 && ai->distAhead < JUNCTION_STOP_DIST && (CameraCnt & 3) == ai->currentNode)
	{
		if (ai->turnDir != 0)
		{
			if (ai->turnDir > 0)
			{
				if (ai->turnDir != 1)
					goto done;
				if (RoadNotSafeToEnter(ai, 0) == 0)
				{
					ai->maxSpeed = TURN_SPEED;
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
					ai->maxSpeed = TURN_SPEED;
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

		if ((ai->pathFlags & JFLAG_TRAFFIC_LIGHTS) != 0 && ai->trafficLightPhaseId == JunctionLightsChanged + 1)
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

		braking = speedDiff < -BRAKE_LIGHT_DIFF;
		if (speedDiff < -SPEED_DIFF_MAX)
		{
			speedDiff = -SPEED_DIFF_MAX;
			braking = 1;
		}

		if (braking)
			ai->field_15 = 1;

		thrust = THRUST_BRAKE * speedDiff;
	}
	else
	{
		if (speedDiff > SPEED_DIFF_MAX)
			speedDiff = SPEED_DIFF_MAX;

		thrust = THRUST_ACCEL * speedDiff;
	}

	cp->thrust = thrust / SPEED_DIFF_MAX;
}

// [0x142CC] [D]
// The speed cap away from a junction: 0 within 650 of the junction or with a car in the way,
// the brake distance entry of the lane while approaching it, else the lane max speed.
int ControlMaxSpeed(CIV_STATE *ai)
{
	int lane;

	if ((ai->stateFlags & STATEFLAGS_STOPPING) != 0)
	{
		ai->maxSpeed -= STOP_DECEL;
		if (ai->maxSpeed < 0)
			ai->maxSpeed = 0;
		return ai->maxSpeed;
	}

	if (ai->distAhead < JUNCTION_STOP_DIST || FindCarAhead(ai, 1, 0) != -1)
	{
		ai->maxSpeed = 0;
		return 0;
	}

	lane = ai->laneOffset & 3;
	if (ai->distAhead < brake_distances[lane])
	{
		ai->maxSpeed = ai->distAhead / BRAKE_SPEED_DIVISOR;
		if (ai->maxSpeed < MIN_TRAFFIC_SPEED)
			ai->maxSpeed = MIN_TRAFFIC_SPEED;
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

		region = ((x / MAP_REGION_CELLS) & 1) + ((regions_down - z / MAP_REGION_CELLS) & 1) * 2;
		index = (z % MAP_REGION_CELLS) * MAP_REGION_CELLS + x % MAP_REGION_CELLS;
		road = RoadMapDataRegions[region][index];

		if (road == ROAD_NONE)
		{
			path->x = x * MAP_CELL_SIZE + MAP_HALF_CELL - RoadMapUnitXMid;
			path->z = RoadMapUnitZMid - z * MAP_CELL_SIZE;
			path++;
			num_path_ping_points++;
			continue;
		}

		info = RoadMapInfoRegions[region][index];
		ping->field_02 = info >> ROAD_INFO_HEADING_SHIFT;

		if (info & ROAD_INFO_PARK_SPOT)
			ping->field_00 = -1;
		else if (road >= 0 && road <= NumRoads && Roads[road].Length >= SHORT_ROAD_LENGTH)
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

	for (angle = 0; angle < ANGLE_CIRCLE; angle += PING_ANGLE_STEP)
	{
		x = (RSIN(angle) * PING_RADIUS + 2048) >> 12;
		z = (RCOS(angle) * PING_RADIUS + 2048) >> 12;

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
	IVECTOR start;

	memset(&car_data[0], 0, sizeof(CAR_DATA));
	if (mission.use_start_position == 0 || gInMotel != 0)
	{
		start = StartPositions[GameLevel];
		car_data[0].direction = (GameLevel == LEVEL_NO_ROAD_AI) ? 0 : ANGLE_QUARTER;
		car_data[0].location = StartPositions[GameLevel];
		car_data[0].location.vy = MapHeight(&car_data[0].location) + PLAYER_START_HEIGHT;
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
		car_data[0].location.vy = MapHeight(&car_data[0].location) + PLAYER_START_HEIGHT;
		start = car_data[0].location;
		InitCarPhysics(&car_data[0], (LONGVECTOR *)&start);
		TempBuildHandlingMatrix(&car_data[0], 0);
	}
#endif

	camera_position.vx = car_data[0].location.vx;
	camera_position.vy = -car_data[0].location.vy - START_CAMERA_HEIGHT;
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

	if (fixed == 1 || laneOffset == LANE_LAST)
	{
		offset = last * MAP_CELL_SIZE;
	}
	else if (laneOffset == LANE_RANDOM && last != -1)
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
		if (lane == LANE_LAST)
			along = LANE_LAST_ALONG;
		else if (Roads[road].Flags & ROAD_FLAG_PARKING)
			along = Random(road) & 0xFF;
		else
			along = (Random(road) & ALONG_JITTER_MASK) - ALONG_JITTER_HALF;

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

	if (ai->currentRoad & ROAD_NOT_ROAD)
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
	else if ((Roads[road_id].Flags & ROAD_FLAG_PARKING) && (Random(civ_id) & MOVING_ON_PARKING_MASK) == 0)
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

		GetTargetLaneCoords(ai->currentRoad, ai->currentNode, ai->turnDir, 0, LANE_RANDOM, &target);

		if (ai->currentNode & 1)
			posZ = target.y;
		else
			posX = target.x;

		cellX = posX / MAP_CELL_SIZE;
		cellZ = posZ / MAP_CELL_SIZE;
		count = 0;
		minDist = MIN_DIST_START;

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

			if (dx < SPAWN_NEAR_CELLS && dz < SPAWN_NEAR_CELLS)
			{
				if (dx + dz < minDist)
					minDist = dx + dz;

				count++;
			}
		}

		if (count >= SPAWN_MAX_NEARBY || (ReplayMode != 3 && minDist < SPAWN_MIN_CELLS))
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
			GetTargetLaneCoords(road_id, ai->currentNode, ai->turnDir, 1, LANE_RANDOM, &coords);

			if (ai->currentNode & 1)
				posZ = coords.y;
			else
				posX = coords.x;

			// to the road side
			if (ai->currentNode == 0)
				posX += KERB_OFFSET;
			else if (ai->currentNode == 1)
				posZ -= KERB_OFFSET;
			else if (ai->currentNode == 2)
				posX -= KERB_OFFSET;
			else if (ai->currentNode == 3)
				posZ += KERB_OFFSET;
		}

		cellX = posX / MAP_CELL_SIZE;
		cellZ = posZ / MAP_CELL_SIZE;

		if (gMissionReplaying != 0 || gMissionRecording != 0)
			maxCars = MAX_CIV_CARS_MISSION;
		else
			maxCars = MAX_CIV_CARS;

		minDist = MIN_DIST_START;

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

		if (minDist < PARKED_SPAWN_MIN_CELLS)
		{
			RemoveCivilianCar(civ_id);
			return 0;
		}

		if (road_id != -1)
		{
			ROADS_GetNextJunction(posX, posZ, ai->currentNode, &routeData);

			if (routeData.distAlongSegment < PARK_SPAWN_BEHIND || routeData.distAhead < PARK_SPAWN_AHEAD)
			{
				RemoveCivilianCar(civ_id);
				return 0;
			}
		}

		if (Random(civ_id) & PARKED_FLAG_MASK)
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
		cp->direction = direction << NODE_ANGLE_SHIFT;
	else
		cp->direction = ai->currentNode << NODE_ANGLE_SHIFT;

	ai->targetZ = AI_NO_TARGET;
	ai->targetX = AI_NO_TARGET;
	ai->speed = 0;
	ai->maxSpeed = CIV_MAX_SPEED;

	if (parkType != 0)
		ai->model = CameraCnt % CIV_MODELS + CIV_MODEL_FIRST;
	else
		ai->model = Random(civ_id) % CIV_MODELS + CIV_MODEL_FIRST;

	if (ai->model == CIV_MODEL_PALETTE5 && GameLevel == LEVEL_MODEL3_PALETTE5)
		ai->palette = CIV_PALETTE_LEVEL5;
	else
		ai->palette = CameraCnt % CIV_PALETTES + 1;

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
			ai->model = CIV_MODEL_COP;
			ai->palette = 1;
		}
		else
		{
			// a bad guy
			ai->model = CIV_MODEL_BADGUY;
			ai->palette = 1;
		}
	}

	cp->model = ai->model;
	CreateDentableCar(civ_id + 1, ai->model);
	TempBuildHandlingMatrix(&car_data[civ_id + 1], 1);

	ai->currentX = car_data[ai->id + 1].location.vx / MAP_CELL_SIZE;
	ai->currentZ = car_data[ai->id + 1].location.vz / MAP_CELL_SIZE;
	ai->laneOffset = GetLaneOffset(ai);

	ai->stateFlags = STATEFLAGS_NEXT_ROAD;
	if (gLightsOn != 0)
		ai->stateFlags = STATEFLAGS_LIGHTS_ON | STATEFLAGS_NEXT_ROAD;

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

		if (point == PING_INFO_NONE)
			return;

		if (point == PING_INFO_REMOVE)
		{
			civilian_ai_data[index].ctrlState = CIVSTATE_EMPTY;
			civilian_ai_data[index].turning = 0;
			return;
		}
	}

	ping = &road_ping_points[point & 0xFF];
	placed = 0;

	if (GameLevel != LEVEL_NO_ROAD_AI && GameLevel != LEVEL_NO_TRAFFIC)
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
	cp->location.vy = INSTANT_CAR_Y;
	cp->location.vz = z;
	InitPingedCar(cp);
	memset(&startPos[4], 0, 4 * sizeof(int));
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
	ai->targetZ = AI_NO_TARGET;
	ai->targetX = AI_NO_TARGET;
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
	ai->targetZ = AI_NO_TARGET;
	ai->targetX = AI_NO_TARGET;
	ai->speed = 0;
	ai->maxSpeed = CIV_MAX_SPEED;
	if (gUseBadGuyModel == 0 || (gUseCopModel & Random(x)) != 0)
	{
		ai->model = CIV_MODEL_COP;
	}
	else
	{
		rand = Random(carId);
		ai->model = rand % CIV_MODELS + CIV_MODEL_FIRST;
		ai->palette = rand % CIV_PALETTES + 1;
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
	ai->stateFlags = STATEFLAGS_NEXT_ROAD;
	if (gLightsOn != 0)
		ai->stateFlags = STATEFLAGS_LIGHTS_ON | STATEFLAGS_NEXT_ROAD;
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
	ai->targetZ = AI_NO_TARGET;
	ai->targetX = AI_NO_TARGET;
	ai->speed = 0;
	if (type != 0)
	{
		if (gUseCopModel != 0)
		{
			ai->model = CIV_MODEL_COP;
			ai->palette = 1;
		}
		else
		{
			rand = Random(carId);
			ai->model = rand % CIV_MODELS + CIV_MODEL_FIRST;
			ai->palette = rand % CIV_PALETTES + 1;
		}
		ai->ctrlState = CIVSTATE_BLOCKING;
		ai->wrecked = 1;
		ai->maxSpeed = 0;
		cp->handbrake = 1;
	}
	else
	{
		rand = Random(carId);
		ai->model = rand % CIV_MODELS + CIV_MODEL_FIRST;
		ai->palette = rand % CIV_PALETTES + 1;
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

	if (GameLevel != LEVEL_NO_ROAD_AI)
	{
		memset(&Roadblock, 0, sizeof(Roadblock));
		Roadblock.RoadblockTimer = ROADBLOCK_LIFETIME;
		Roadblock.RoadToBlock = -1;
		Roadblock.AdjacentRoad = -1;

		PlayerLastRoad = -1;
		RequestCopCar = 0;

		ROADS_InitOneWayRoads();
		ROADS_InitLaneLookup();
		ROADS_CalculateBends();
	}

	BuildPreRotatedBoxes();

	lastRemovedCarFrame = REMOVED_FRAME_NONE;
	lastRemovedCarSlot = REMOVED_SLOT_NONE;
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

	if (pRouteData->junction == -1 || pRouteData->junction == JUNCTION_NONE)
		return 0;

	junction = &Junctions[pRouteData->junction];
	allowed[0] = allowed[1] = allowed[2] = allowed[3] = (junction->JWH != 0);

	if ((unsigned int)ai->currentRoad >= ROAD_JUNCTION)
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

		if ((entry[side].JunctionFlags & JENTRY_CLOSED) || viaRoad[side] == -1 || viaRoad[side] == ai->currentRoad)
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
			if ((entry[side].JunctionFlags & JENTRY_CLOSED) || viaRoad[side] == -1 || viaRoad[side] == ai->currentRoad)
				continue;

			if ((unsigned char)Roads[viaRoad[side]].IsOneWay != ((side + 2) & 3) + ISONEWAY_SPECIAL)
				exits[count++] = side;
		}

		if (count == 0)
			return 0;
	}

	if (count == 1)
		ai->stateFlags |= STATEFLAGS_ONE_EXIT;

	CarsOnRoads(junction->JunctionEntry[0].ViaRoad, junction->JunctionEntry[1].ViaRoad,
		junction->JunctionEntry[2].ViaRoad, junction->JunctionEntry[3].ViaRoad);

	choice = Random(laneOffset) % count;

	ai->targetNode = exits[choice & 0xFF];
	ai->targetRoad = viaRoad[ai->targetNode];

	if (ai->targetNode == ai->currentNode)
		ai->turnDir = 0;
	else
		ai->turnDir = ((((ai->targetNode - ai->currentNode) << NODE_ANGLE_SHIFT) + 2048) & 0xFFF) < 2048 ? -1 : 1;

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
				ai->turnDir = ((((ai->targetNode - ai->currentNode) << NODE_ANGLE_SHIFT) + 2048) & 0xFFF) < 2048 ? -1 : 1;
		}
	}

	return 1;
}

// [0x17780] [D]
// Steers the car onto its lane target (ai->targetX for nodes 0 and 2, ai->targetZ for 1 and
// 3): full wheel angle from 33 out (with speed 11+ and stateFlags bit 0), a snap onto the
// target when closer, clearing the target and stateFlags bit 0 (bit 5 becomes bit 3). Returns
// 0 while steering, 1 when both targets are done.
int SteerCarIntoAllignment(CIV_STATE *ai, IVECTOR *pos, int *pos_z, char lane)
{
	CAR_DATA *cp;
	int dx, adx, dz, adz, result;

	cp = &car_data[ai->id + 1];
	result = 1;

	if (ai->targetX != AI_NO_TARGET && ai->speed != 0 && (lane == 0 || lane == 2))
	{
		dx = ai->targetX - cp->where.t[0];
		adx = (dx < 0) ? cp->where.t[0] - ai->targetX : dx;

		if (adx >= ALIGN_SNAP_DIST)
		{
			if (ai->speed >= ALIGN_MIN_SPEED)
			{
				if ((ai->stateFlags & STATEFLAGS_NEW_TARGET) != 0)
				{
					if (ai->currentNode == 2)
						cp->wheel_angle = ((ai->stateFlags & (STATEFLAGS_KERB | STATEFLAGS_PULL_OUT)) != 0) ? dx / -ALIGN_STEER_DIV_FAST : dx / -ALIGN_STEER_DIV;
					else
						cp->wheel_angle = ((ai->stateFlags & (STATEFLAGS_KERB | STATEFLAGS_PULL_OUT)) != 0) ? dx / ALIGN_STEER_DIV_FAST : dx / ALIGN_STEER_DIV;
				}
				result = 0;
			}
		}
		else if ((ai->stateFlags & STATEFLAGS_NEW_TARGET) != 0)
		{
			cp->where.t[0] = ai->targetX;
			ai->targetX = AI_NO_TARGET;
			ai->stateFlags &= ~(STATEFLAGS_NEW_TARGET | STATEFLAGS_PULL_OUT);
			cp->wheel_angle = 0;
			cp->rotation.vy = 0;
			if ((ai->stateFlags & STATEFLAGS_KERB) != 0)
				ai->stateFlags = (ai->stateFlags & ~(STATEFLAGS_STOPPING | STATEFLAGS_KERB)) | STATEFLAGS_STOPPING;
		}
	}

	if (ai->targetZ != AI_NO_TARGET && ai->speed != 0 && (lane == 1 || lane == 3))
	{
		dz = ai->targetZ - cp->where.t[2];
		adz = (dz < 0) ? cp->where.t[2] - ai->targetZ : dz;

		if (adz >= ALIGN_SNAP_DIST)
		{
			if (ai->speed >= ALIGN_MIN_SPEED)
			{
				if ((ai->stateFlags & STATEFLAGS_NEW_TARGET) != 0)
				{
					if (ai->currentNode == 1)
						cp->wheel_angle = ((ai->stateFlags & (STATEFLAGS_KERB | STATEFLAGS_PULL_OUT)) != 0) ? dz / -ALIGN_STEER_DIV_FAST : dz / -ALIGN_STEER_DIV;
					else
						cp->wheel_angle = ((ai->stateFlags & (STATEFLAGS_KERB | STATEFLAGS_PULL_OUT)) != 0) ? dz / ALIGN_STEER_DIV_FAST : dz / ALIGN_STEER_DIV;
				}
				result = 0;
			}
		}
		else if ((ai->stateFlags & STATEFLAGS_NEW_TARGET) != 0)
		{
			cp->where.t[2] = ai->targetZ;
			ai->targetZ = AI_NO_TARGET;
			ai->stateFlags &= ~(STATEFLAGS_NEW_TARGET | STATEFLAGS_PULL_OUT);
			cp->wheel_angle = 0;
			cp->rotation.vy = 0;
			if ((ai->stateFlags & STATEFLAGS_KERB) != 0)
				ai->stateFlags = (ai->stateFlags & ~(STATEFLAGS_STOPPING | STATEFLAGS_KERB)) | STATEFLAGS_STOPPING;
		}
	}

	if (result != 0)
	{
		ai->targetX = AI_NO_TARGET;
		ai->targetZ = AI_NO_TARGET;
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
	else if (ai->currentRoad != -1 && (Random(ai->id) & PARK_CHANCE_MASK) == ai->id)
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
	IVECTOR *pos;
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

		if ((unsigned int)((unsigned char)ai->field_0d - 1) < WRECKED_COUNT_LIMIT)
			ai->field_0d++;
		return;
	}

	pos = &car_data[ai->id + 1].location;

	if (SetWheelAngle(ai, ai->currentNode << NODE_ANGLE_SHIFT) >= TURN_ALIGNED)
		aligned = 0;
	else
		aligned = SteerCarIntoAllignment(ai, pos, &pos->vz, ai->currentNode);

	nextJunction = ROADS_GetNextJunction(pos->vx, pos->vz, ai->currentNode, &junctionData);

	if ((aligned != 0 && junctionData.junction == -1) || junctionData.junction == JUNCTION_NONE)
	{
		ai->wrecked = 1;
	}
	else if (nextJunction == 1 && ai->driving != 0)
	{
		GetTargetLaneCoords(ai->targetRoad, ai->targetNode, ai->turnDir, 2, ai->laneOffset, &coords);
		ai->stateFlags &= ~STATEFLAGS_ONE_EXIT;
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

		if (car_data[0].speed >= HORN_PLAYER_SPEED && ai->speed >= HORN_MIN_SPEED && PlayerCloseToCar(&car_data[ai->id + 1])
			&& ai->hornTimer == 0)
		{
			sample = ai->id & 3;
			if (sample == 3)
				sample = 2;
			id = ai->id;
			ai->hornTimer = HORN_INTERVAL;
			Start3DTrackingSound(-1, 0, sample + HORN_SOUND_FIRST, &car_data[id + 1].location,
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
	IVECTOR *pos;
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
		reach = ai->speed + TURN_REACH_MARGIN;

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
	diff = (ai->targetNode << NODE_ANGLE_SHIFT) - (car_data[ai->id + 1].direction & 0xFFF);
	target = (diff + 2048) & 0xFFF;
	reach = target - 2048;

	if ((car_data[ai->id + 1].direction & 0xFFF) != (ai->targetNode << NODE_ANGLE_SHIFT))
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

	if ((road & ROAD_JUNCTION) != 0)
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

	GetTargetLaneCoords(ai->currentRoad, ai->currentNode, 0, 2, LANE_LAST, &coords);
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
		ai->targetZ = AI_NO_TARGET;
		ai->targetX = coords.x;
	}
	else
	{
		ai->targetX = AI_NO_TARGET;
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

	GetTargetLaneCoords(ai->currentRoad, ai->currentNode, 0, 2, LANE_RANDOM, &coords);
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

	gap = CAR_AHEAD_START_GAP;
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
	if ((roadOrJunction & ROAD_NOT_ROAD) != 0)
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
	rb->status = ROADBLOCK_SETUP;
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

	if (rb->status != ROADBLOCK_SETUP)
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

	// what the original leaves in $v0 when there are no cars
	result = (unsigned int)(direction - 2) < 2;
	i = 0;
	if (numCars > 0)
	{
		sideAngle = ((((direction - 1) & 3) + 2) & 3) << NODE_ANGLE_SHIFT;
		angle = ((direction + 2) & 3) << NODE_ANGLE_SHIFT;
		do
		{
			// NOTE: InstantCivCar can fail (no free slot) and the IDB then indexes
			// civilian_ai_data[-1] - junk the original writes into felonyData; skipped here.
			carId = InstantCivCar(x, SPAWN_CAR_Y, z, angle - ((Random(i) & ANGLE_JITTER_MASK) - ANGLE_JITTER_BASE), 1);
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
				carId = InstantCivCar(x, SPAWN_CAR_Y, z, (gDifficulty == 1 ? sideAngle : angle) - ((Random(i) & ANGLE_JITTER_MASK) - ANGLE_JITTER_BASE), 1);
				x = prevX;
				z = prevZ;
				if (carId >= 0)
					civilian_ai_data[carId].currentRoad = road;
			}

step:
			*alongPtr += MAP_CELL_SIZE;
			rand = Random(i++);
			*sidePtr += ROADBLOCK_SIDE_JITTER - (rand & 0xFF);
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
	rb->status = ROADBLOCK_PLACED;
	rb->RoadblockTimer = ROADBLOCK_LIFETIME;
	if (adjacent != -1)
	{
		bounds = &RoadBounds[adjacent];
		if (direction == 1 || direction == 3)
			vz = -MAP_CELL_SIZE * bounds->y2;
		else if (direction <= 2)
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
	IVECTOR position;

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
			cp->location.vx += (RSIN(cp->direction) * AI_LOOKAHEAD + 2048) >> 12;
			cp->location.vz += (RCOS(cp->direction) * AI_LOOKAHEAD + 2048) >> 12;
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

			if ((dx / MAP_CELL_SIZE) * (dx / MAP_CELL_SIZE) + (dz / MAP_CELL_SIZE) * (dz / MAP_CELL_SIZE) >= REMOVE_DIST_SQ)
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
				if ((unsigned char)ai->pingOutTimer >= TRAFFIC_IDLE_FRAMES)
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
					if (ai->distAhead > PARK_DISTAHEAD_MIN && ai->targetX == AI_NO_TARGET && ai->targetZ == AI_NO_TARGET)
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
		maxActive = MAX_CIV_CARS_RECORDING;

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

	if ((unsigned int)(((car_data[0].direction & 0xFFFF) - cp->direction) & 0xFFF) - HORN_ANGLE_MIN < HORN_ANGLE_RANGE)
	{
		dx = cp->location.vx - car_data[0].location.vx;
		dz = cp->location.vz - car_data[0].location.vz;

		if ((unsigned int)(dx + HORN_BOX) >= 2 * HORN_BOX + 1)
			return 0;
		if (dz < -HORN_BOX)
			return 0;
		if (dz > HORN_BOX)
			return 0;

		if (dx * rcossin_tbl[2 * (car_data[0].direction & 0xFFF)]
			+ dz * rcossin_tbl[2 * (car_data[0].direction & 0xFFF) + 1] < -HORN_AHEAD_MIN)
			return 0;

		return dx * rcossin_tbl[2 * ((car_data[0].direction & 0xFFFF) + HORN_WEDGE_ANGLE & 0xFFF)]
			+ dz * rcossin_tbl[2 * ((car_data[0].direction & 0xFFFF) + HORN_WEDGE_ANGLE & 0xFFF) + 1] >= -HORN_WEDGE_MIN
			&& dx * rcossin_tbl[2 * ((car_data[0].direction & 0xFFFF) - HORN_WEDGE_ANGLE & 0xFFF)]
			+ dz * rcossin_tbl[2 * ((car_data[0].direction & 0xFFFF) - HORN_WEDGE_ANGLE & 0xFFF) + 1] >= -HORN_WEDGE_MIN;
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

	flags = (gRainCount != 0) ? GAMEFLAG_RAIN : 0;
	if (gSnowCount != 0)
		flags = ((gRainCount != 0) ? GAMEFLAG_RAIN : 0) | GAMEFLAG_SNOW;
	if (gNight == 1)
		flags |= GAMEFLAG_NIGHT;
	*(unsigned short *)((unsigned char *)ReplayParameterPtr + REPLAY_PARAM_FLAGS) = flags;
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

	flags = *(unsigned short *)((unsigned char *)ReplayParameterPtr + REPLAY_PARAM_FLAGS);
	rain = (flags & GAMEFLAG_RAIN) != 0;
	snow = (flags & GAMEFLAG_SNOW) != 0;
	gRainCount = WEATHER_COUNT * rain;
	gSnowCount = WEATHER_COUNT * snow;
	return WEATHER_COUNT * snow;
}

// [0x1AF2C] [D]
// Places car carId at pos on the ground facing direction; a car other than the player's is a
// lead car (CIVSTATE_LEADING) with model and palette. The camera goes over the car.
int InitCar(int carId, int *pos, int direction, char model, char palette)
{
	CIV_STATE *ai;
	CAR_DATA *cp;
	IVECTOR startPos;

	cp = &car_data[carId];
	memset(cp, 0, sizeof(CAR_DATA));

	startPos.vx = pos[0];
	startPos.vz = pos[2];
	startPos.vy = MapHeight(&startPos) + INITCAR_HEIGHT;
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

		if (ai->model == CIV_MODEL_PALETTE5 && GameLevel == LEVEL_MODEL3_PALETTE5)
			ai->palette = CIV_PALETTE_LEVEL5;
	}
	else
	{
		CreateDentableCar(0, 0);
	}

	cp = &car_data[carId];
	cp->id = carId;
	cp->model = model;

	camera_position.vy = INITCAR_CAMERA_Y;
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
