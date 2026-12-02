#include "driver.h"
/* Driver 1 PSX - cop AI: detection, the cop count, routing to the player and pursuit driving.
   IDA folder: GAME\COP_AI.C, addresses 0x635B0-0x660D8.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* Cop tuning, values from the original binary. */
#define COP_SIGHT_SURROUND			4000	/* copSightData before the pursuit (InitCops) */
#define COP_SIGHT_FRONT				12500
#define COP_SIGHT_ANGLE				512
#define COP_PURSUIT_SIGHT_SURROUND	8000	/* copSightData from FELONY_PURSUIT_MIN_VALUE on */
#define COP_PURSUIT_SIGHT_FRONT		25000
#define COP_PURSUIT_SIGHT_ANGLE		1024
#define OUT_OF_SIGHT_LOST			256		/* OutOfSightCount at which the player is lost */
#define COP_SPEECH_LOST_PLAYER		8		/* NOTE: guess, the speech played when the player is lost */
#define COP_HIDDEN_ROUTE_MAX		5		/* a cop with a shorter route that stays out of sight ... */
#define COP_HIDDEN_FRAMES			51		/* ... this long gives up the pursuit */
#define COP_TRIGGERS				4		/* gCopData.trigger[0..3]: the felony for 1..4 cops ... */
#define COP_TRIGGER_STEP			819		/* ... i * 819 ... */
#define COP_TRIGGER_END				0x7FFF	/* ... and trigger[4] ends the list */
#define FELONY_TYPES				11		/* FELONY_DATA arrays, initial* tables */
#define FELONY_INITIAL_TIME			31		/* FelonyIncreaseTime / FelonyDecreaseTime */
#define LAST_KNOWN_NONE				0x7FFFFFFF

#define COP_NEAR_CAR_DISTANCE		15000	/* AddCopCar: cars nearer than this are tested */
#define COP_PREDICT_MAX_STEPS		20
#define COP_PREDICT_HIT_DISTANCE	1200
#define COP_SPEEDUP_FRAMES			10
#define COP_JUNCTION_MAX_DISTANCE	40500	/* ControlCopTargetting: the junction must be nearer than this ... */
#define COP_JUNCTION_PLAYER_DISTANCE 27000	/* ... and the player farther than this */
#define COP_REROUTE_DISTANCE		3000	/* the player moved this far from the route target */
#define COP_ROUTE_RECALC_FRAMES		60
#define COP_ROUTE_KEEP_NODES		2		/* original nodes of the old route kept on a recalculation */
#define COP_FRAME_SLOTS				4		/* each cop does its route work every 4th frame */

#define COP_KILL_DAMAGE				18000	/* a cop with more damage dies (unless gCopData.immortal) */
#define COP_STUCK_SPEED				5
#define COP_STUCK_FRAMES			10
#define COP_RECOVERY_FRAMES			22
#define COP_RECOVERY_SPEED			300
#define COP_CLOSE_PURSUIT_COST		2000	/* FindCost below this: drive straight at the player */
#define COP_CLOSE_NO_ROUTE_COST		8400	/* ... or below this without a route */
#define COP_TAIL_FAR_COST			12000	/* from this cost on, CarTail is the player position */
#define COP_TAIL_MAX_FRAMES			60
#define COP_ROUTE_LOST_DISTANCE		3400	/* the route point is this far to the side of the cop */
#define COP_LOOKAHEAD				1000	/* the steering target is this far along the route ... */
#define COP_LOOKAHEAD_SPEED			10		/* ... plus 10 units per unit of speed */
#define COP_SPEED_DIVISOR			198		/* sideways speed to a distance */
#define COP_REVERSE_SPEED			(-100)
#define COP_REVERSE_STEER			284
#define COP_CORNER_SPEED			110
#define COP_MAX_STEER				512
#define COP_PUPPY_SPEED_OFFSET		10		/* gPuppyDogCop: follow at the player speed + 10 ... */
#define COP_PUPPY_COST				4000	/* ... below this cost, blending to the full speed */
#define COP_BLEND_COST				4096	/* below this cost the speed blends to the player's */
#define COP_FOLLOW_SPEED_OFFSET		20
#define COP_FOLLOW_MIN_SPEED		20
#define COP_THRUST_BAND				50		/* speed difference for the full thrust */
#define COP_SLOW_SPEED				48		/* below this the thrust is scaled down */
#define COP_SLOW_THRUST_BASE		80
#define COP_STEER_STEP				200		/* max wheel angle change per frame */

/* FindCost: (min << 6) / max, max * table / 128 is the distance. */
#define OCTAGONAL_SHIFT				6
#define OCTAGONAL_SCALE				128

/* Data in address order. */
short initialOccurrenceDelay[12] = { 24, 0, 0, 0, 0, 0, 0, 0, 24, 0, 24 };	/* 0x8BB6C */
short initialReccurrenceDelay[12] = { 128, 0, 128, 64, 64, 32, 32, 0, 128, 256, 64 };	/* 0x8BB84 */
/* 0x8BB9C */
FELONY_VALUE initialFelonyValue[11] =
{
	{ 659 },
	{ 659, 75 },
	{ 659 },
	{ 659 },
	{ 659, 659 },
	{ 1318, 659 },
	{ 659, 659 },
	{ 659, 25 },
	{ 659 },
	{ 659 },
	{ 659 },
};
/* slu (0x8BBC8) is in felony.c; speed1/speed2 (0x8BBD8, 0x8BBE4) are statics of CopState_PURSUIT. */
/* 128 * sqrt(1 + (i / 64)^2), i = 0..64; the last 3 bytes are padding. */
unsigned char octagonalDistanceTable[68] = {	/* 0x8BBF0 */
	128, 128, 128, 128, 128, 128, 128, 128, 128, 129, 129, 129, 130, 130, 131, 131,
	131, 132, 132, 133, 134, 134, 135, 136, 136, 137, 138, 138, 139, 140, 141, 142,
	143, 144, 144, 145, 146, 147, 148, 149, 150, 152, 153, 154, 155, 156, 157, 158,
	160, 161, 162, 163, 164, 166, 167, 168, 170, 171, 172, 174, 175, 176, 178, 179,
	181
};
char OverlayOccupancyGrid[4];			/* 0x96E5C */
int gPuppyDogCop;						/* 0x96E60 */
int gCopRespawnTime = 60;				/* 0x96E64 */
int gBatterPlayer;						/* 0x96E68 */
int cop_respawn_timer;					/* 0x96FC8 */
int CopsAllowed;						/* 0x976F8 */
int player_next_junction;				/* 0x976FC */
int gCopsPowerScale;					/* 0x97700 */
int CopsCanSeePlayer;					/* 0x97704 */
int player_position_known;				/* 0x9770C */
int pathStraight;						/* 0x97710 */
int gMinimumCops;						/* 0x97714 */
static int cop_ai_unused_97718;			/* 0x97718 */
static int cop_ai_unused_9771C;			/* 0x9771C */
static int cop_ai_unused_97720;			/* 0x97720 */
int valid_target_position;				/* 0x97724 */
int LastHeading;						/* 0x97728 */
/* NOTE: 0x9772C is never read; placed after LastHeading (guess, it may belong to felony.c). */
static int cop_ai_unused_9772C;			/* 0x9772C */
int last_known_x;						/* 0x97738 */
int last_known_z;						/* 0x9773C */
int gCopsSpeedScale;					/* 0x97740 */
int OutOfSightCount;					/* 0x97744 */
int last_carx;							/* 0x97748 */
int last_carz;							/* 0x9774C */
COP_SIGHT_DATA copSightData;			/* 0x97758 */
int max_active_cops;					/* 0x97760 */
int num_active_cops;					/* 0x97764 */
IVECTOR CarTail;							/* 0xC4C6C */
COP_DATA gCopData;						/* 0xC4C7C */
char CopWorkMem[400];					/* 0xC4CA8 */
COP cop_data[MAX_COPS];					/* 0xC4E38 */

// [A]
// The octagonal distance approximation the original writes inline: max + min / 2.
static int ApproxDistance(int dx, int dz)
{
	if (dx < 0)
		dx = -dx;
	if (dz < 0)
		dz = -dz;

	if (dz >= dx)
		return dz + dx / 2;

	return dx + dz / 2;
}

// [A]
// The route segment length the original writes inline: max + 13 * min / 32.
static int SegmentLength(int dx, int dz)
{
	int t;

	if (dx < 0)
		dx = -dx;
	if (dz < 0)
		dz = -dz;

	if (dx < dz)
	{
		t = dx;
		dx = dz;
		dz = t;
	}

	return dx + ((13 * dz) >> 5);
}

// [A]
// TRUE when the angle difference (0..4095) is below 90 degrees either way.
static int WithinQuarterTurn(unsigned int angleDiff)
{
	angleDiff = (angleDiff + ANGLE_CIRCLE / 2) & (ANGLE_CIRCLE - 1);

	if (angleDiff < ANGLE_CIRCLE / 2)
		return ANGLE_CIRCLE / 2 - angleDiff < ANGLE_CIRCLE / 4;

	return angleDiff - ANGLE_CIRCLE / 2 < ANGLE_CIRCLE / 4;
}

// [0x635B0] [D]
// The quarter of the compass a direction points to.
unsigned char GetCarDirectionOfTravel(short direction)
{
	return ((direction + ANGLE_CIRCLE / 8) & (ANGLE_CIRCLE - 1)) >> 10;
}

// [0x635C0] [D]
// Updates whether the cops (or an active roadblock) see the player, player_position_known
// and OutOfSightCount, and lets cops that stay hidden too long give up the pursuit.
void ControlCopDetection(void)
{
	COP *cop;
	CAR_DATA *cp;
	CIV_STATE *ai;
	IVECTOR pos;
	int ccx, ccz;
	int spotted;
	int visible;
	int dx, dz;
	int angle;

	pos.vx = car_data[0].location.vx;
	pos.vz = car_data[0].location.vz;
	GetVisSetAtPosition(&pos, CopWorkMem, &ccx, &ccz);

	spotted = 0;

	if (gWaitForTargetCar)
		mission.targetCar = FindOncomingCivilianCar(CopWorkMem, ccx, ccz);

	if (FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
	{
		copSightData.surroundViewDistance = COP_PURSUIT_SIGHT_SURROUND;
		copSightData.frontViewDistance = COP_PURSUIT_SIGHT_FRONT;
		copSightData.frontViewAngle = COP_PURSUIT_SIGHT_ANGLE;
	}

	player_position_known = player_position_known > 0 ? 2 : 1;
	CopsCanSeePlayer = 0;

	if (Roadblock.status == 2 && newPositionVisible(&Roadblock.position, CopWorkMem, ccx, ccz))
	{
		spotted = 1;
		CopsCanSeePlayer = 1;
	}

	// the first cop that sees the player ends the scan
	for (cop = cop_data; spotted == 0 && cop < &cop_data[MAX_COPS]; cop++)
	{
		if (cop->active == 0 || cop->dying != 0)
			continue;

		civilian_ai_data[cop->pCarData->id - 1].wrecked = 0;

		cop->DistanceToPlayer = ApproxDistance(cop->location.vx - car_data[0].location.vx,
			cop->location.vz - car_data[0].location.vz);

		pos.vx = cop->location.vx;
		pos.vz = cop->location.vz;

		if (cop->close_pursuit == 0)
		{
			if (newPositionVisible(&pos, CopWorkMem, ccx, ccz) == 0)
				continue;

			visible = 1;
			if (cop->DistanceToPlayer >= copSightData.surroundViewDistance)
			{
				// in front of the cop and near enough
				dx = car_data[0].where.t[0] - cop->pCarData->where.t[0];
				dz = car_data[0].where.t[2] - cop->pCarData->where.t[2];
				angle = ratan2(dx, dz) - cop->direction;

				visible = 0;
				if (angle < 0 ? -angle < copSightData.frontViewAngle : angle < copSightData.frontViewAngle)
					visible = ISquareRoot0(dx * dx + dz * dz) < copSightData.frontViewDistance;
			}

			if (visible == 0)
				continue;
		}

		spotted = 1;
		CopsCanSeePlayer = 1;
	}

	if (spotted == 1)
	{
		OutOfSightCount = 0;
	}
	else if (OutOfSightCount < OUT_OF_SIGHT_LOST)
	{
		OutOfSightCount++;
	}
	else if (OutOfSightCount == OUT_OF_SIGHT_LOST)
	{
		player_position_known = -1;
		OutOfSightCount = OUT_OF_SIGHT_LOST + 1;

		if (FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
			PlaySpeech(&gSpeechQueue, COP_SPEECH_LOST_PLAYER);
	}
	else
	{
		player_position_known = 0;
	}

	if (player_position_known > 0)
		return;

	for (cop = cop_data; cop < &cop_data[MAX_COPS]; cop++)
	{
		if (cop->active == 0)
			continue;

		cp = cop->pCarData;
		pos.vx = cp->location.vx;
		pos.vz = cp->location.vz;

		if (cop->num_route_entries < COP_HIDDEN_ROUTE_MAX && cop->dying == 0 &&
			newPositionVisible(&pos, CopWorkMem, ccx, ccz) == 0 &&
			++cop->hiddenTimer >= COP_HIDDEN_FRAMES)
		{
			cop->hiddenTimer = 0;

			// NOTE: the IDB walks &felonyData.reoccurrenceDelay[20 * id + 3] and tests the high
			// byte of .current; that is civilian_ai_data[id - 1].ctrlState (see CivRecord).
			ai = &civilian_ai_data[cp->id - 1];
			if (ai->ctrlState == CIVSTATE_PURSUIT)
				ai->ctrlState = CIVSTATE_MOVING;
		}
	}
}

// [0x63AA8] [D]
BOOL RoomForMoreCops(void)
{
	return num_active_cops < MAX_COPS;
}

// [0x63AB4] [D]
// Takes the cop off its car; losing the last cop starts the lost-player count.
void RemoveCop(COP *cop)
{
	civilian_ai_data[cop->pCarData->id - 1].IsCopCar = 0;
	cop->active = 0;

	if (num_active_cops-- == 1 && OutOfSightCount < OUT_OF_SIGHT_LOST)
		OutOfSightCount = OUT_OF_SIGHT_LOST;
}

// [0x63B14] [D]
// Clears and returns the first free cop slot, -1 when all are in use.
int GetCopCarSlot(void)
{
	int i;

	for (i = 0; i < MAX_COPS; i++)
	{
		if (cop_data[i].active == 0)
		{
			ClearMem(&cop_data[i], sizeof(COP));
			return i;
		}
	}

	return -1;
}

// [0x63B74] [D]
// Makes the car a cop: takes a free cop slot and sets it up for the car.
COP *AllocateCopCar(CIV_STATE *ai, CAR_DATA *car)
{
	COP *cop;
	int slot;

	cop = NULL;
	slot = GetCopCarSlot();

	if (slot != -1)
	{
		cop = &cop_data[slot];
		ai->IsCopCar = slot + 1;
		InitCopState(car, cop);
		cop_respawn_timer = 0;
		num_active_cops++;
	}

	return cop;
}

// [0x63C60] [D]
// Resets the cops, the felony state and the cop tuning for a new game.
void InitCops(void)
{
	int i;

	FelonyIncreaseTime = FELONY_INITIAL_TIME;
	FelonyDecreaseTime = FELONY_INITIAL_TIME;
	LastHeading = -1;
	num_active_cops = 0;
	FelonyRating = 0;
	FelonyIncreaseTimer = 0;
	FelonyDecreaseTimer = 0;
	cop_respawn_timer = 0;
	CopsCanSeePlayer = 0;
	CopsAllowed = ReplayMode != 3 && ReplayMode != 6;

	CarTail.vx = 0;
	CarTail.vy = 0;
	CarTail.vz = 0;
	player_position_known = 0;
	OutOfSightCount = OUT_OF_SIGHT_LOST + 1;
	last_known_x = LAST_KNOWN_NONE;
	last_known_z = LAST_KNOWN_NONE;
	last_carx = 0;
	last_carz = 0;
	OverlayOccupancyGrid[0] = 0;

	for (i = 0; i < MAX_COPS; i++)
	{
		cop_data[i].id = i;
		cop_data[i].active = 0;
		cop_data[i].routeInMemory = 0;
	}

	valid_target_position = 0;

	for (i = 0; i < COP_TRIGGERS; i++)
		gCopData.trigger[i] = i * COP_TRIGGER_STEP;
	gCopData.trigger[COP_TRIGGERS] = COP_TRIGGER_END;

	max_active_cops = 1;
	copSightData.surroundViewDistance = COP_SIGHT_SURROUND;
	copSightData.frontViewDistance = COP_SIGHT_FRONT;
	copSightData.frontViewAngle = COP_SIGHT_ANGLE;

	for (i = 0; i < FELONY_TYPES; i++)
	{
		felonyData.occurrenceDelay[i].current = 0;
		felonyData.occurrenceDelay[i].maximum = initialOccurrenceDelay[i];
	}

	for (i = 0; i < FELONY_TYPES; i++)
	{
		felonyData.reoccurrenceDelay[i].current = 0;
		felonyData.reoccurrenceDelay[i].maximum = initialReccurrenceDelay[i];
	}

	for (i = 0; i < FELONY_TYPES; i++)
		felonyData.value[i] = initialFelonyValue[i];
}

// [0x63E54] [D]
// TRUE when the traffic car ai is a cop's obstacle: a civilian car nearby, a dying cop
// nearby, or a cop nearby ahead that this cop would run into within 20 steps (which also
// speeds this cop up for a while).
BOOL AddCopCar(COP *cop, CIV_STATE *ai)
{
	CAR_DATA *cp;
	int copX, copZ;
	int carX, carZ;
	int distance;
	int steps;
	int copStepX, copStepZ;
	int carStepX, carStepZ;

	copX = cop->location.vx;
	copZ = cop->location.vz;
	cp = &car_data[ai->id + 1];
	carX = cp->location.vx;
	carZ = cp->location.vz;

	distance = ApproxDistance(carX - copX, carZ - copZ);
	if (distance >= COP_NEAR_CAR_DISTANCE)
		return 0;

	if (ai->IsCopCar == 0)
		return 1;

	if (cop_data[ai->IsCopCar - 1].dying == 1)
		return 1;

	if (!WithinQuarterTurn((ratan2(carX - copX, carZ - copZ) & (ANGLE_CIRCLE - 1)) - cop->direction))
		return 0;

	steps = 0;
	if (cop->speed != 0)
		steps = distance / cop->speed;

	if (steps >= 4)
	{
		steps /= 4;
		copStepX = (cop->speed * RSIN(cop->direction)) >> 10;
		copStepZ = (cop->speed * RCOS(cop->direction)) >> 10;
		carStepX = (cp->speed * RSIN(cp->direction)) >> 10;
		carStepZ = (cp->speed * RCOS(cp->direction)) >> 10;
	}
	else
	{
		copStepX = (cop->speed * RSIN(cop->direction)) >> 12;
		copStepZ = (cop->speed * RCOS(cop->direction)) >> 12;
		carStepX = (cp->speed * RSIN(cp->direction)) >> 12;
		carStepZ = (cp->speed * RCOS(cp->direction)) >> 12;
	}

	if (steps > COP_PREDICT_MAX_STEPS)
		steps = COP_PREDICT_MAX_STEPS;

	while (steps-- > 0)
	{
		copX += copStepX;
		copZ += copStepZ;
		carX += carStepX;
		carZ += carStepZ;

		if (ApproxDistance(copX - carX, copZ - carZ) < COP_PREDICT_HIT_DISTANCE)
		{
			cop->speedUpTimer = COP_SPEEDUP_FRAMES;
			return 1;
		}
	}

	return 0;
}

// [0x641C0] [D]
// Sends the cop to the player's next junction instead of the player when the junction is
// near the cop, the player is not, and fewer than half of the active cops do so already.
int ControlCopTargetting(COP *cop)
{
	XYPAIR *junction;
	COP *other;
	int junctionX, junctionZ;
	int active, targeting;

	if (player_next_junction != -1)
	{
		junction = &JunctionPositions[player_next_junction];
		junctionX = junction->x;
		junctionZ = -junction->y;

		if (ApproxDistance(junctionX - cop->location.vx, junctionZ - cop->location.vz) < COP_JUNCTION_MAX_DISTANCE &&
			ApproxDistance(car_data[0].location.vx - cop->location.vx, car_data[0].location.vz - cop->location.vz) > COP_JUNCTION_PLAYER_DISTANCE)
		{
			active = 0;
			targeting = 0;

			for (other = cop_data; other < &cop_data[MAX_COPS]; other++)
			{
				if (other->active == 0)
					continue;

				active++;
				if (other->id != cop->id && other->field_79c != 0)
					targeting++;
			}

			if (targeting < active >> 1)
			{
				cop->targetPosX = junctionX;
				cop->targetPosZ = junctionZ;
				cop->field_79c = 1;
				return 1;
			}
		}
	}

	cop->field_79c = 0;
	return 0;
}

// [0x64360] [D]
// Picks the cop's target (the player, his last known position or a junction ahead of him),
// builds the occupancy grid around it and returns the cell offset from the cop to it.
void ControlGridGeneration(COP *cop, int *dvx, int *dvz, int targetPlayer)
{
	int *cell;
	int cellX, cellZ;
	int playerCellCost;

	cellX = (car_data[0].location.vx + RoadMapUnitXMid) / MAP_CELL_SIZE;
	cellZ = (RoadMapUnitZMid + MAP_HALF_CELL - car_data[0].location.vz) / MAP_CELL_SIZE;
	cell = &RoadMapInfoRegions[(((regions_down - cellZ / MAP_REGION_CELLS) * 2) & 2) | ((cellX / MAP_REGION_CELLS) & 1)]
		[MAP_REGION_CELLS * (cellZ % MAP_REGION_CELLS) + cellX % MAP_REGION_CELLS];

	// NOTE: the original takes bit 0 of the next cell (cell[1]), not of this one, unlike
	// ROUTE_ROAD_INFO; kept as it is.
	playerCellCost = roadCostValues[((cell[0] >> 25) & ROADINFO_ROAD_MASK) | (cell[1] & 1)];

	cop->targetPosX = last_known_x;
	cop->targetPosZ = last_known_z;

	if (targetPlayer)
	{
		cop->targetPosX = car_data[0].location.vx;
		cop->targetPosZ = car_data[0].location.vz;
	}
	else
	{
		if (player_position_known > 0 && (valid_target_position == 0 || playerCellCost != ROAD_COST_BLOCKED))
		{
			cop->targetPosX = car_data[0].location.vx;
			cop->targetPosZ = car_data[0].location.vz;
			valid_target_position = 1;
			last_known_x = car_data[0].location.vx;
			last_known_z = car_data[0].location.vz;
		}

		ControlCopTargetting(cop);
	}

	cop->targetX = (cop->targetPosX + RoadMapUnitXMid) / MAP_CELL_SIZE;
	cop->targetZ = (RoadMapUnitZMid + MAP_HALF_CELL - cop->targetPosZ) / MAP_CELL_SIZE;
	last_carx = cop->targetX;
	last_carz = cop->targetZ;

	GenerateOccupancyGrid(cop->targetX, cop->targetZ, cop);

	*dvx = cop->targetX - (cop->location.vx + RoadMapUnitXMid) / MAP_CELL_SIZE;
	*dvz = cop->targetZ - (RoadMapUnitZMid + MAP_HALF_CELL - cop->location.vz) / MAP_CELL_SIZE;
}

// [0x6466C] [D]
// Recalculates the cop's route when it has none, has left its first segments or met other
// cars, or the player moved away from the route target. The start of the old route is kept
// and the search starts from the node after it.
void CalculateRoadRouteToPlayer(COP *cop)
{
	CIV_STATE *ai;
	COP_ROUTE_ENTRY *entry;
	COP_ROUTE_ENTRY *next;
	int slot;
	int recalc;
	int originalNodes;
	int keep;
	int nodeIndex;
	int dvx, dvz;
	int dx, dz;
	int offset;
	int i;

	closeCopCarCount = 0;
	for (slot = 0; slot < MAX_CIV_CARS; slot++)
	{
		ai = &civilian_ai_data[slot];
		if (ai->ctrlState != CIVSTATE_EMPTY && ai->IsCopCar != cop->id + 1 && AddCopCar(cop, ai))
			closeCopCarSlots[closeCopCarCount++] = slot;
	}

	recalc = 0;
	if (cop->routeInMemory == 0)
	{
		recalc = 1;
	}
	else if (cop->current_node != cop->first_node && (cop->current_node >= 2 || closeCopCarCount != 0))
	{
		recalc = 1;
	}
	else if (cop->field_79c == 0 &&
		ApproxDistance(cop->targetPosX - car_data[0].location.vx, cop->targetPosZ - car_data[0].location.vz) > COP_REROUTE_DISTANCE)
	{
		recalc = 1;
	}

	if (recalc != 1)
		return;

	ControlGridGeneration(cop, &dvx, &dvz, 0);

	num_route_entries = 0;
	if (cop->num_route_entries - 2 < cop->current_node)
		cop->routeInMemory = 0;

	// the cop's own cell, from the grid offset to the target
	offset = ((ROUTE_GRID_HALF - dvz) << ROUTE_GRID_SHIFT) + ROUTE_GRID_HALF - dvx;
	dx = offset % ROUTE_GRID_SIZE - ROUTE_GRID_HALF;
	dz = offset / ROUTE_GRID_SIZE - ROUTE_GRID_HALF;

	if (cop->routeInMemory == 1)
	{
		// keep the route from the node before the current one up to its second original
		// node, with the corner nodes after it
		num_nodes_to_copy = 0;
		cop->current_node--;

		entry = cop->route_entries;
		for (i = cop->current_node; i != 0; i--)
			entry = entry->next;

		originalNodes = 0;
		while (entry != NULL)
		{
			num_nodes_to_copy++;
			next = entry->next;

			keep = originalNodes < COP_ROUTE_KEEP_NODES;
			if (entry->inserted_node == 0)
				keep = ++originalNodes < COP_ROUTE_KEEP_NODES;

			entry = next;

			if (!keep && (next == NULL || next->inserted_node == 0))
				break;
		}

		if (num_nodes_to_copy >= cop->num_route_entries - cop->current_node)
			cop->routeInMemory = 0;

		if (cop->routeInMemory == 1)
		{
			// the search starts at the node after the kept ones, moved to the new grid
			entry = cop->route_entries;
			for (i = cop->current_node + num_nodes_to_copy; i != 0; i--)
			{
				if (entry->next == NULL)
					break;
				entry = entry->next;
			}

			if (i == 0)
			{
				nodeIndex = entry->offset - routeSearchNodes;
				dx = nodeIndex % ROUTE_GRID_SIZE - (last_carx - cop->last_carx + ROUTE_GRID_HALF);
				dz = nodeIndex / ROUTE_GRID_SIZE - (last_carz - cop->last_carz + ROUTE_GRID_HALF);
				offset = nodeIndex % ROUTE_GRID_SIZE - (last_carx - cop->last_carx) +
					((nodeIndex / ROUTE_GRID_SIZE - (last_carz - cop->last_carz)) << ROUTE_GRID_SHIFT);
			}
		}
	}

	if (GetRouteAStar(cop, dx, dz, offset) && num_route_entries >= 2)
	{
		cop->recalcTimer = COP_ROUTE_RECALC_FRAMES;
		cop->current_node = 1;
		cop->first_node = 1;
		cop->num_route_entries = num_route_entries;
		cop->routeInMemory = 1;
	}
	else
	{
		cop->routeInMemory = 0;
	}

	cop->last_carx = last_carx;
	cop->last_carz = last_carz;
}

// [0x64A64] [D]
// Per-frame cop control: detection, felony, roadblocks and the number of cops wanted (more
// with the felony): requests a cop car after the respawn time when too few are out, sets the
// cut-off distance beyond which surplus cops slow down when too many are.
void ControlCops(void)
{
	COP *cop;
	int numCops;
	int respawnTime;
	int maxDist;
	int furthest;
	int count;

	if (CopsAllowed == 0)
	{
		player_position_known = 0;
		CopsCanSeePlayer = 0;
		return;
	}

	if (FelonyRating >= gCopData.autoBatterPlayerTrigger)
		gBatterPlayer = 1;

	ControlCopDetection();
	AdjustFelony(&felonyData);
	ControlRoadBlock(&Roadblock);

	numCops = 0;
	while (FelonyRating >= gCopData.trigger[numCops])
		numCops++;

	if (numCops < gMinimumCops)
		numCops = gMinimumCops;
	else if (max_active_cops < numCops)
		numCops = max_active_cops;

	if (num_active_cops < numCops)
	{
		cop_respawn_timer++;

		if (Roadblock.status == 2)
			respawnTime = Roadblock.copRespawnTime;
		else
			respawnTime = gCopRespawnTime;

		if ((respawnTime * (FELONY_SCALE - ((FelonyRating * gCopData.autoRespawnScaleLimit) >> 12))) >> 12 < cop_respawn_timer)
			RequestCopCar = 1;
	}
	else
	{
		cop_respawn_timer = 0;

		if (numCops >= num_active_cops)
		{
			gCopData.cutOffDistance = LAST_KNOWN_NONE;
		}
		else
		{
			// the distance of the numCops-th nearest cop
			// NOTE: inactive slots count with their last DistanceToPlayer, as in the original.
			maxDist = LAST_KNOWN_NONE;
			do
			{
				furthest = 0;
				count = 0;
				for (cop = cop_data; cop < &cop_data[MAX_COPS]; cop++)
				{
					if (cop->DistanceToPlayer < maxDist)
					{
						count++;
						if (furthest < cop->DistanceToPlayer)
							furthest = cop->DistanceToPlayer;
					}
				}
				maxDist = furthest;
			} while (numCops < count);

			gCopData.cutOffDistance = furthest;
		}
	}

	if (OverlayOccupancyGrid[0])
		DisplayOccupancyGrid();
}

// [0x64C90] [D]
// Moves cop->current_node to the route segment the cop is on and returns the distance along
// it. Drops the route (and returns 0) past the last but one segment.
int GetDistanceAlongRoute(COP *cop)
{
	COP_ROUTE_ENTRY *entry;
	COP_ROUTE_ENTRY *next;
	int copX, copZ;
	int dx, dz;
	int length;
	int i;

	copX = cop->location.vx;
	copZ = cop->location.vz;

	if (cop->routeInMemory == 0)
		return 0;

	entry = cop->route_entries;
	for (i = cop->current_node; i != 0; i--)
		entry = entry->next;

	for (next = entry->next; next != NULL; next = next->next)
	{
		dx = next->x - entry->x;
		dz = next->z - entry->z;
		length = SegmentLength(dx, dz);

		if (length > 0 && ((copX - entry->x) * dx + (copZ - entry->z) * dz) / length < length)
		{
			cop->route = entry;
			return ((copX - entry->x) * dx + (copZ - entry->z) * dz) / length;
		}

		if (cop->current_node > cop->num_route_entries - 3)
			break;

		entry = next;
		cop->current_node++;
	}

	cop->routeInMemory = 0;
	return 0;
}

// [0x64DEC] [D]
// The point distance along cop->route (past its end: towards CarTail). Sets pathStraight when
// the route runs straight for three entries.
void FindPointOnPath(COP *cop, int distance, IVECTOR *target)
{
	COP_ROUTE_ENTRY *entry;
	COP_ROUTE_ENTRY *next;
	int dx, dz;
	int length;
	int straight;

	entry = cop->route;
	if (entry == NULL)
	{
		cop->routeInMemory = 0;
		return;
	}

	for (next = entry->next; next != NULL; next = next->next)
	{
		dx = next->x - entry->x;
		dz = next->z - entry->z;
		length = SegmentLength(dx, dz);

		if (distance < length)
			break;

		distance -= length;
		entry = next;
	}

	if (next == NULL)
	{
		dx = CarTail.vx - entry->x;
		dz = CarTail.vz - entry->z;
		length = SegmentLength(dx, dz);
	}

	if (distance < 0)
		distance = 0;

	target->vx = entry->x + dx * distance / length;
	target->vz = entry->z + dz * distance / length;

	straight = 0;
	if (next != NULL && entry->direction == next->direction && next->next != NULL)
		straight = entry->direction == next->next->direction;

	pathStraight = straight;
}

// [0x64FE0] [D]
// A cop not chasing yet: starts the pursuit once the felony is high and the player's
// position known, otherwise follows its car and rebuilds the grid every fourth frame.
void ControlCopDetectModes(CIV_STATE *ai)
{
	COP *cop;
	CAR_DATA *cp;
	int dvx, dvz;

	if (FelonyRating >= FELONY_PURSUIT_MIN_VALUE && player_position_known > 0)
		ai->ctrlState = CIVSTATE_PURSUIT;

	if (ai->ctrlState == CIVSTATE_PURSUIT)
		return;

	cop = &cop_data[ai->IsCopCar - 1];
	cp = &car_data[ai->id + 1];

	cop->location.vx = cp->location.vx;
	cop->location.vz = cp->location.vz;
	cop->speed = cp->speed;
	cop->justPinged = 0;
	cop->direction = cp->direction;

	if (CameraCnt % COP_FRAME_SLOTS == ai->IsCopCar - 1)
		ControlGridGeneration(cop, &dvx, &dvz, 1);
}

// [0x65424] [D]
// Drives a chasing cop: dies when wrecked, backs off when stuck, aims at the predicted
// player position (CarTail) when close or along its route otherwise, and sets the speed,
// thrust and steering. Every fourth frame it recalculates the route.
void CopState_PURSUIT(CIV_STATE *ai)
{
	static int speed1[3] = { 290, 300, 310 };	/* _speed1.10069: desired speed per difficulty */
	static int speed2[3] = { 340, 380, 420 };	/* _speed2.10070: on a straight route */

	COP *cop;
	CAR_DATA *copCar;
	IVECTOR target;
	int copX, copZ;
	int sideX, sideZ;			/* the car's x axis (where column 0) */
	int currentSpeed;
	int relVelX, relVelZ;
	int targetValid;
	int cost;
	int relDirX, relDirZ;
	int tailDistance;
	int predictFrames;
	int distanceAlongRoute;
	int sideSpeed;
	int ahead;
	int side;
	int maneuver;
	int turn;
	int scale;
	int puppySpeed;
	int minSpeed;
	int maxPower;
	int speedDiff;
	int steerDiff;
	int offset;

	cop = &cop_data[ai->IsCopCar - 1];
	copCar = cop->pCarData;

	if (CopsAllowed == 0)
	{
		copCar->thrust = 0;
		return;
	}

	cop->totalDamage = copCar->totalDamage;
	if (cop->totalDamage > COP_KILL_DAMAGE && gCopData.immortal == 0)
	{
		cop->dying = 1;
		copCar->thrust = 0;

		if (ai->field_0d == 0)
			ai->field_0d = 1;

		RemoveCop(cop);
		ai->ctrlState = CIVSTATE_MOVING;
		ai->wrecked = 1;
		return;
	}

	cop->dying = 0;
	cop->location.vx = copCar->location.vx;
	cop->location.vz = copCar->location.vz;
	cop->speed = copCar->speed;
	cop->direction = copCar->direction;

	copX = copCar->location.vx;
	copZ = copCar->location.vz;
	sideX = copCar->where.m[0][0];
	sideZ = copCar->where.m[2][0];
	targetValid = 0;
	pathStraight = 0;
	currentSpeed = (copCar->wheel_speed + 2048) >> 12;
	relVelX = car_data[0].st.n.linearVelocity[0] - copCar->st.n.linearVelocity[0];
	relVelZ = car_data[0].st.n.linearVelocity[2] - copCar->st.n.linearVelocity[2];

	// stuck: back off with a steering that changes with every try
	if (copCar->speed < COP_STUCK_SPEED && cop->desiredSpeed != 0)
		cop->stuckTimer++;
	else
		cop->stuckTimer = 0;

	if (cop->stuckTimer > COP_STUCK_FRAMES && cop->recoveryTimer == 0)
	{
		cop->recoveryTimer = COP_RECOVERY_FRAMES;
		cop->lastRecoverStrategy++;
		cop->desiredSpeed = cop->desiredSpeed < 0 ? COP_RECOVERY_SPEED : -COP_RECOVERY_SPEED;
		cop->stuckTimer = 0;
		cop->desiredSteerAngle = (((5 * cop->lastRecoverStrategy) & 6) - 3) << 7;
	}

	cost = FindCost(copX, copZ, relVelX, relVelZ);
	cop->close_pursuit = cost < COP_CLOSE_PURSUIT_COST || (cop->routeInMemory == 0 && cost < COP_CLOSE_NO_ROUTE_COST);

	if (cop->recoveryTimer > 0)
	{
		cop->recoveryTimer--;
	}
	else
	{
		// CarTail: where the player will be when the cop gets there
		if (cost >= COP_TAIL_FAR_COST)
		{
			CarTail.vx = car_data[0].location.vx;
			CarTail.vz = car_data[0].location.vz;
		}
		else
		{
			relDirX = (relVelX + 2048) >> 12;
			relDirZ = (relVelZ + 2048) >> 12;
			tailDistance = ((copX - car_data[0].location.vx) * relDirX + (copZ - car_data[0].location.vz) * relDirZ) /
				(relDirX * relDirX + relDirZ * relDirZ + 1);

			if (gBatterPlayer == 0)
				tailDistance = 3 * tailDistance / 4;

			if (tailDistance < 0)
				predictFrames = 0;
			else if (tailDistance > COP_TAIL_MAX_FRAMES)
				predictFrames = COP_TAIL_MAX_FRAMES;
			else
				predictFrames = tailDistance;

			CarTail.vx = car_data[0].location.vx + ((car_data[0].st.n.linearVelocity[0] * predictFrames + 2048) >> 12);
			CarTail.vz = car_data[0].location.vz + ((car_data[0].st.n.linearVelocity[2] * predictFrames + 2048) >> 12);

			if (gBatterPlayer)
			{
				CarTail.vx += car_data[0].where.m[0][0] / 32;
				CarTail.vz += car_data[0].where.m[2][0] / 32;
			}
			else
			{
				CarTail.vx -= car_data[0].where.m[0][2] / 16;
				CarTail.vz -= car_data[0].where.m[2][2] / 16;
			}
		}

		if (cop->close_pursuit)
		{
			target.vx = CarTail.vx;
			target.vz = CarTail.vz;
			cop->routeInMemory = 0;
			cop->targetPosX = car_data[0].location.vx;
			cop->targetPosZ = car_data[0].location.vz;
			targetValid = 1;
			cop->targetX = (car_data[0].location.vx + RoadMapUnitXMid) / MAP_CELL_SIZE;
			cop->targetZ = (RoadMapUnitZMid + MAP_HALF_CELL - car_data[0].location.vz) / MAP_CELL_SIZE;
		}
		else if (cop->routeInMemory)
		{
			distanceAlongRoute = GetDistanceAlongRoute(cop);
			FindPointOnPath(cop, distanceAlongRoute, &target);

			offset = ((target.vx - copX) * sideX + (target.vz - copZ) * sideZ) >> 12;
			if (offset < 0)
				offset = -offset;

			if (offset > COP_ROUTE_LOST_DISTANCE)
			{
				cop->routeInMemory = 0;
			}
			else if (cop->routeInMemory)
			{
				targetValid = 1;
				FindPointOnPath(cop, distanceAlongRoute + COP_LOOKAHEAD_SPEED * copCar->speed + COP_LOOKAHEAD, &target);
			}
		}
	}

	if (targetValid == 0)
		target = CarTail;

	// smooth the target over the last two frames
	target.vx = (2 * cop->targetHistory[0].vx - cop->targetHistory[1].vx + target.vx) >> 1;
	target.vz = (2 * cop->targetHistory[0].vz - cop->targetHistory[1].vz + target.vz) >> 1;
	cop->targetHistory[1] = cop->targetHistory[0];
	cop->targetHistory[0] = target;

	if (gTimeInWater == 0)
		targetValid = 0;

	if (targetValid)
	{
		sideSpeed = (sideX * copCar->st.n.linearVelocity[0] + sideZ * copCar->st.n.linearVelocity[2] + 2048) >> 12;
		ahead = ((copX - target.vx) * sideZ + (target.vz - copZ) * sideX) >> 12;
		side = (((target.vx - copX) * sideX + (target.vz - copZ) * sideZ) >> 12) - sideSpeed / COP_SPEED_DIVISOR;

		// side: the target's offset along the car's x axis, ahead: along its z axis
		// 0: steer at it, 1: back round, 2/3: full lock (target behind / beside)
		maneuver = 0;
		if (side <= 0)
		{
			if (-2 * side >= ahead)
			{
				maneuver = 2;
				turn = -side < 4 * ahead;
				if (turn && cop->close_pursuit)
					maneuver = 1;
			}
		}
		else
		{
			if (2 * side >= ahead)
			{
				maneuver = 3;
				turn = side < 4 * ahead;
				if (turn && cop->close_pursuit)
					maneuver = 1;
			}
		}

		side += sideSpeed / COP_SPEED_DIVISOR;

		// NOTE: always overwritten with 1 below, as in the original.
		copCar->fourWheelDrive = (currentSpeed > 0 ? cop->desiredSpeed ^ 1 : cop->desiredSpeed) != 0;

		if (maneuver == 1)
		{
			cop->desiredSpeed = COP_REVERSE_SPEED;
			cop->desiredSteerAngle = (side ^ currentSpeed) < 0 ? -COP_REVERSE_STEER : COP_REVERSE_STEER;
		}
		else if (maneuver == 0)
		{
			cop->desiredSpeed = pathStraight ? speed2[gDifficulty] : speed1[gDifficulty];

			if (gCopData.cutOffDistance < cop->DistanceToPlayer)
				scale = gCopData.cutOffPowerScale;
			else
				scale = gCopsSpeedScale;

			cop->desiredSpeed = (cop->desiredSpeed * (scale + ((FelonyRating * gCopData.autoDesiredSpeedScaleLimit) >> 12))) >> 12;

			if (gPuppyDogCop && cop->close_pursuit)
			{
				puppySpeed = car_data[0].speed + COP_PUPPY_SPEED_OFFSET;
				if (cost <= COP_PUPPY_COST)
					cop->desiredSpeed = puppySpeed;
				else
					cop->desiredSpeed = puppySpeed + (cop->desiredSpeed - puppySpeed) * (cost - COP_PUPPY_COST) / COP_PUPPY_COST;
			}

			cop->desiredSteerAngle = (side << 9) / ahead;
		}
		else
		{
			if (gBatterPlayer && cop->close_pursuit && cop->desiredSpeed < 0)
				cop->desiredSpeed = -COP_CORNER_SPEED;
			else
				cop->desiredSpeed = COP_CORNER_SPEED;

			cop->desiredSteerAngle = (side ^ currentSpeed) < 0 ? -COP_MAX_STEER : COP_MAX_STEER;
		}

		copCar->fourWheelDrive = 1;
	}
	else if (cop->recoveryTimer <= 0)
	{
		cop->desiredSpeed = 0;
		cop->desiredSteerAngle = 0;
	}

	if (cop->speedUpTimer != 0)
		cop->speedUpTimer--;

	// near the player, go at about his speed
	if (cost < COP_BLEND_COST && cop->desiredSpeed > 0 && gBatterPlayer == 0)
	{
		minSpeed = car_data[0].speed - COP_FOLLOW_SPEED_OFFSET;
		if (minSpeed < COP_FOLLOW_MIN_SPEED)
			minSpeed = COP_FOLLOW_MIN_SPEED;

		cop->desiredSpeed = (cost * cop->desiredSpeed + (COP_BLEND_COST - cost) * minSpeed + 2048) >> 12;
	}

	maxPower = (gDifficulty + 8) << 10;
	if (pathStraight)
		maxPower += (gDifficulty + 4) << 10;
	maxPower = (maxPower * (gCopsPowerScale + ((FelonyRating * gCopData.autoMaxPowerScaleLimit) >> 12))) >> 12;

	speedDiff = cop->desiredSpeed - currentSpeed;
	if (speedDiff < -COP_THRUST_BAND)
		copCar->thrust = -maxPower;
	else if (speedDiff <= COP_THRUST_BAND)
		copCar->thrust = speedDiff * maxPower / COP_THRUST_BAND;
	else
		copCar->thrust = maxPower;

	if (copCar->speed < COP_SLOW_SPEED)
		copCar->thrust = (copCar->thrust * (copCar->speed + COP_SLOW_THRUST_BASE)) >> 7;

	if (copCar->fourWheelDrive == 1)
		copCar->thrust >>= 1;

	steerDiff = cop->desiredSteerAngle - copCar->wheel_angle;
	if (steerDiff < -COP_STEER_STEP)
		steerDiff = -COP_STEER_STEP;
	else if (steerDiff > COP_STEER_STEP)
		steerDiff = COP_STEER_STEP;
	copCar->wheel_angle += steerDiff;

	cop->recalcTimer--;

	if (CameraCnt % COP_FRAME_SLOTS == ai->IsCopCar - 1)
	{
		if (cop->recalcTimer < 0)
			cop->routeInMemory = 0;

		CalculateRoadRouteToPlayer(cop);

		// a new cop car starts facing along its route
		if (cop->routeInMemory && cop->justPinged == 1)
		{
			copCar->direction = cop->route_entries[0].direction;
			TempBuildHandlingMatrix(copCar, 0);
			cop->justPinged = 0;
			cop->speedUpTimer = 0;
		}
	}
}

// [0x660D8] [D]
// Octagonal distance from (targetX, targetZ) to where the player will be, relVel ahead.
int FindCost(int targetX, int targetZ, int relVelX, int relVelZ)
{
	int dx, dz;
	int t;

	dx = targetX - (car_data[0].location.vx + relVelX / 256);
	dz = targetZ - (car_data[0].location.vz + relVelZ / 256);

	if (dx < 0)
		dx = -dx;
	if (dz < 0)
		dz = -dz;

	if (dx < dz)
	{
		t = dx;
		dx = dz;
		dz = t;
	}

	if (dx == 0)
		return 0;

	return dx * octagonalDistanceTable[(dz << OCTAGONAL_SHIFT) / dx] / OCTAGONAL_SCALE;
}
