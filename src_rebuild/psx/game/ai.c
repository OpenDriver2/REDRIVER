#include "driver.h"
/* IDA folder: GAME\AI.C, addresses 0x1250C-0x4C938.
   Driver 1 PSX - civilian traffic AI, roads, junctions and roadblocks.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: no shared game-struct header may be edited here; these are file-local
   layouts with the verified IDA offsets (CAR_DATA 0x18C, CIV_STATE 0x50).
   See psx/agents_game1/report.md. */








/* Data in address order (the list is abbreviated in the source report). */
extern short unk_978B0[1024];			/* pre-rotated boxes */
extern struct ROAD_BOUNDS { int dir; int x1; int y1; } *RoadBounds;
extern int *road_ping_points;
extern int *path_ping_points;
extern int *unk_852FC_pad;
extern unsigned char unk_9911C[];
extern ROADBLOCK RoadBlock;
extern int RoadblockTimer;

/* Other-file prototypes. */
extern void _break(unsigned code, int subcode);
extern void RemoveCopCar(int slot);
extern void RemoveRoadBlockCar(int slot);
extern void RegisterCopCar(int id, int copId);

#define GT_DIRTTRACK 22

// [0x1250c] [D]
BOOL BuildPreRotatedBoxes(void)
{
	short *out;
	int i;
	int angle;
	int sinAngle;
	int cosAngle;
	BOOL result = 0;

	out = unk_978B0;
	for (i = 0; i < 256; i++)
	{
		angle = 4 * (i + 256) & 0xFFF;
		sinAngle = rcossin_tbl[2 * angle];
		cosAngle = rcossin_tbl[(16 * i) & 0x3FF0];
		out[0] = (-180 * sinAngle - 450 * cosAngle) >> 12;
		out[1] = (-180 * cosAngle + 450 * sinAngle) >> 12;
		out[2] = (180 * sinAngle - 450 * cosAngle) >> 12;
		out[3] = (180 * cosAngle + 450 * sinAngle) >> 12;
		out[4] = (-180 * sinAngle + 450 * cosAngle) >> 12;
		out[5] = (-180 * cosAngle - 450 * sinAngle) >> 12;
		out[6] = (180 * sinAngle + 450 * cosAngle) >> 12;
		out[7] = (180 * cosAngle - 450 * sinAngle) >> 12;
		out += 8;
		result = i + 1 < 256;
	}
	return result;
}

// [0x1262c] [D]
int SlowCarInWayCheck(CIV_STATE *ai)
{
	int id;
	int limit;
	int i;
	int other;
	int vx;
	int vz;
	int dx;
	int dz;
	int setup;
	int sinDir;
	int cosDir;
	int box[8][2];
	int planes[4];
	int n;
	int result;

	id = ai->id;
	if (((CameraCnt ^ id) & 1) != 0)
		return slowCarFlags[id];
	if (ai->ctrlState == 3 && ai->turnDir != 0)
	{
		limit = 180;
		box[0][0] = ai->speed + 400;
	}
	else
	{
		limit = 300;
		box[0][0] = 16 * ai->speed + 1750;
	}
	dx = 0;
	vx = car_data[id + 1].location.vx;
	vz = car_data[id + 1].location.vz;
	setup = 0;
	for (i = 0; i < 23; i++)
	{
		if (i == 0)
			other = 0;
		else
			other = ((unsigned char *)&felonyData.reoccurrenceDelay[3 + i])[0];
		if ((i == 0 && (ReplayMode == 3 || ReplayMode == 6 || ReplayMode - 1 < 2))
			|| ((unsigned char *)&felonyData.reoccurrenceDelay[3 + i])[1] == 0 && i != 0
			|| other == id && i != 0)
			continue;
		if (i != 0)
		{
			dx = car_data[other + 1].location.vx - vx;
			dz = car_data[other + 1].location.vz - vz;
		}
		else
		{
			dx = car_data[0].location.vx - vx;
			dz = car_data[0].location.vz - vz;
		}
		if ((dx < 0 && vx - (i ? car_data[other + 1].location.vx : car_data[0].location.vx) >= box[0][0])
			|| (dx >= 0 && dx >= box[0][0]))
			continue;
		if ((dz < 0 && vz - (i ? car_data[other + 1].location.vz : car_data[0].location.vz) >= box[0][0])
			|| (dz >= 0 && dz >= box[0][0]))
			continue;
		if (setup == 0)
		{
			setup = 1;
			{
				int a = 2 * ((-car_data[id + 1].direction) & 0xFFF);
				sinDir = rcossin_tbl[a + 1];
				cosDir = rcossin_tbl[a];
			}
			planes[0] = -sinDir * vx - cosDir * vz;
			planes[1] = -sinDir * (((-limit * sinDir) >> 12) + vx) - cosDir * (((-limit * cosDir) >> 12) + vz);
			planes[2] = sinDir * (((limit * sinDir) >> 12) + vx) + cosDir * (((limit * cosDir) >> 12) + vz);
			planes[3] = cosDir * (((box[0][0] * cosDir) >> 12) + vx) - sinDir * (((box[0][0] * sinDir) >> 12) + vz);
		}
		{
			int dir = -(i ? car_data[other + 1].direction : car_data[0].direction);
			short *table = &unk_978B0[16 * ((dir & 0x3FF) / 4)];
			int ax, ay, bx, by, cx, cy, ex, ey;
			switch (dir & 0xC00)
			{
			case 0x400:
				ax = table[0]; ay = -table[1]; bx = table[2]; by = -table[3];
				cx = table[4]; cy = -table[5]; ex = table[6]; ey = -table[7];
				break;
			case 0x800:
				ax = -table[0]; ay = -table[1]; bx = -table[2]; by = -table[3];
				cx = -table[4]; cy = -table[5]; ex = table[7]; ey = -table[6];
				break;
			case 0:
			default:
				ax = table[0]; ay = table[1]; bx = table[2]; by = table[3];
				cx = table[4]; cy = table[5]; ex = table[6]; ey = table[7];
				break;
			}
			box[0][0] = ax + (i ? car_data[other + 1].location.vx : car_data[0].location.vx);
			box[0][1] = ay + (i ? car_data[other + 1].location.vz : car_data[0].location.vz);
			box[1][0] = bx + (i ? car_data[other + 1].location.vx : car_data[0].location.vx);
			box[1][1] = by + (i ? car_data[other + 1].location.vz : car_data[0].location.vz);
			box[2][0] = cx + (i ? car_data[other + 1].location.vx : car_data[0].location.vx);
			box[2][1] = cy + (i ? car_data[other + 1].location.vz : car_data[0].location.vz);
			box[3][0] = ex + (i ? car_data[other + 1].location.vx : car_data[0].location.vx);
			box[3][1] = ey + (i ? car_data[other + 1].location.vz : car_data[0].location.vz);
		}
		for (n = 0; n < 4; n++)
		{
			if (planes[1] < sinDir * box[n][0] + cosDir * box[n][1]
				&& planes[2] < -sinDir * box[n][0] - cosDir * box[n][1]
				&& planes[3] < cosDir * box[n][0] - sinDir * box[n][1])
				break;
		}
		if (n == 4)
		{
			slowCarFlags[id] = 1;
			return 1;
		}
	}
	slowCarFlags[id] = 0;
	result = 0;
	return result;
}

// [0x12e98] [D]
int RoadNotSafeToEnter(CIV_STATE *ai, int checkJunction)
{
	int i;
	int other;
	int targetRoad;
	int j;
	int range;

	if (checkJunction == 1)
	{
		for (i = 0; i < 22; i++)
		{
			if (civilian_ai_data[i].turning != 0 && civilian_ai_data[i].id != ai->id
				&& civilian_ai_data[i].driving != 0)
			{
				if (civilian_ai_data[i].currentJunction == ai->currentJunction)
					return 1;
			}
		}
	}
	targetRoad = ai->targetRoad;
	if (Roads[targetRoad].Length >= 4)
		goto checkCars;
	for (i = 0; i < 22; i++)
	{
		other = i;
		if (civilian_ai_data[i].turning == 0 || civilian_ai_data[i].id == ai->id)
			continue;
		if (civilian_ai_data[i].currentRoad != targetRoad)
		{
			if (civilian_ai_data[i].driving != 0
				&& civilian_ai_data[i].currentJunction == ai->currentJunction
				&& civilian_ai_data[i].targetRoad == targetRoad)
				goto checkCars;
			continue;
		}
		if (civilian_ai_data[i].currentNode == (ai->targetNode & 0xFF))
			goto checkCars;
	}
	return 1;
checkCars:
	range = (civilian_ai_data[ai->id].turnDir != 0) ? 6000 : 3000;
	for (j = 0; j < 22; j++)
	{
		if (civilian_ai_data[j].ctrlState >= 2 && civilian_ai_data[j].id != ai->id
			&& civilian_ai_data[j].currentRoad == ai->targetRoad
			&& civilian_ai_data[j].currentNode == (ai->targetNode & 0xFF)
			&& civilian_ai_data[j].distAlongSegment < range)
		{
			if (civilian_ai_data[j].speed >= 30)
				continue;
			return 1;
		}
	}
	return 0;
}

// [0x130d4] [D]
BOOL SafeToEnterRoadGiveWay(CIV_STATE *ai)
{
	int currentJunction;
	int currentNode;
	JENTRY *entry;
	int before;
	int after;
	int viaBefore;
	int viaAfter;
	int turnDir;
	int i;
	int count;
	int dist;
	int id;
	int other;
	int distances[22];
	int otherIds[22];
	int d2[22];
	int ids2[22];
	BOOL result;

	currentJunction = ai->currentJunction;
	currentNode = ai->currentNode;
	entry = Junctions[currentJunction].JunctionEntry;
	before = (currentNode - 1) & 3;
	after = (currentNode + 1) & 3;
	viaBefore = entry[before].ViaRoad;
	viaAfter = entry[after].ViaRoad;
	turnDir = ai->turnDir;

	/* NOTE: the four IDA passes differ only in which road/node is tested;
	   the helper below reproduces the shared collection/check logic. */
#define CHECK_ROADS(road, nodeIndex, mode) \
	do { \
		if ((road) != -1) { \
			count = 0; \
			for (i = 0; i < 22; i++) { \
				if (civilian_ai_data[i].turning != 0 && civilian_ai_data[i].id != ai->id) { \
					if (civilian_ai_data[i].currentRoad == (road)) { \
						if (civilian_ai_data[i].currentNode == (nodeIndex) || civilian_ai_data[i].targetNode == (nodeIndex)) { \
							distances[count] = civilian_ai_data[i].distAhead; \
							otherIds[count] = civilian_ai_data[i].id; \
							count++; \
						} \
					} else if (civilian_ai_data[i].driving != 0 && civilian_ai_data[i].currentJunction == currentJunction) { \
						distances[count] = -1; \
						otherIds[count] = civilian_ai_data[i].id | 0x80; \
						count++; \
					} \
				} \
			} \
			for (i = 0; i < count; i++) { \
				if (distances[i] < 16500) { \
					other = otherIds[i]; \
					if ((other & 0x80) != 0) \
						return 0; \
					if (civilian_ai_data[other].speed != 0) { \
						if (mode == 0 && civilian_ai_data[other].targetRoad != ai->currentRoad) \
							return 0; \
						if (mode == 1 && civilian_ai_data[other].targetRoad != viaAfter) \
							return 0; \
						if (mode == 2 && civilian_ai_data[other].turnDir == 0) \
							return 0; \
						if (distances[i] < 10500) \
							return 0; \
					} \
				} \
			} \
		} \
	} while (0)

	if (turnDir == 0)
	{
		CHECK_ROADS(viaBefore, after, 0);
		CHECK_ROADS(viaAfter, before, 2);
		return RoadNotSafeToEnter(ai, 1) == 0;
	}
	if (turnDir > 0)
	{
		CHECK_ROADS(viaBefore, after, 1);
		return RoadNotSafeToEnter(ai, 1) == 0;
	}
	CHECK_ROADS(viaBefore, after, 0);
	CHECK_ROADS(viaAfter, before, 1);
	result = RoadNotSafeToEnter(ai, 1) == 0;
	return result;
#undef CHECK_ROADS
}

// [0x138a0] [D]
BOOL SafeToSpeedUp(CIV_STATE *ai)
{
	int currentJunction;
	JUNCTION *junction;
	int currentNode;
	int nextNode;
	int viaRoad;
	int i;
	int count;
	int dist;
	int other;
	int turnDir;
	int distances[22];
	int ids[22];

	currentJunction = ai->currentJunction;
	junction = &Junctions[currentJunction];
	if (junction->JWH != 0)
		return 1;
	currentNode = ai->currentNode;
	nextNode = (currentNode + 2) & 3;
	viaRoad = junction->JunctionEntry[currentNode].ViaRoad;
	count = 0;
	if (viaRoad != -1)
	{
		for (i = 0; i < 22; i++)
		{
			if (civilian_ai_data[i].turning != 0 && civilian_ai_data[i].id != ai->id)
			{
				if (civilian_ai_data[i].currentRoad == viaRoad)
				{
					if (civilian_ai_data[i].currentNode == nextNode || civilian_ai_data[i].targetNode == nextNode)
					{
						distances[count] = civilian_ai_data[i].distAhead;
						ids[count] = civilian_ai_data[i].id;
						count++;
					}
				}
				else if (civilian_ai_data[i].driving != 0
					&& civilian_ai_data[i].currentJunction == currentJunction)
				{
					distances[count] = -1;
					ids[count] = civilian_ai_data[i].id | 0x80;
					count++;
				}
			}
		}
		for (i = 0; i < count; i++)
		{
			if (distances[i] < 16500)
			{
				other = ids[i];
				if ((other & 0x80) != 0)
					return 0;
				turnDir = civilian_ai_data[other].turnDir;
				if (turnDir != -1)
				{
					if (turnDir == 0)
						return 0;
					if (distances[i] < 10500)
						return 0;
				}
			}
		}
	}
	return RoadNotSafeToEnter(ai, 1) == 0;
}

// [0x13a90] [D]
int CarsOnRoads(int road1, int road2, int road3, int road4)
{
	int i;
	int road;

	numCarsOnRoad1 = 0;
	numCarsOnRoad2 = 0;
	numCarsOnRoad3 = 0;
	numCarsOnRoad4 = 0;
	for (i = 0; i < 22; i++)
	{
		if (civilian_ai_data[i].turning != 0)
		{
			road = civilian_ai_data[i].currentRoad;
			if (road == road1)
				numCarsOnRoad1++;
			else if (road == road2)
				numCarsOnRoad2++;
			else if (road == road3)
				numCarsOnRoad3++;
			else if (road == road4)
				numCarsOnRoad4++;
		}
	}
	return numCarsOnRoad1 + numCarsOnRoad2 + numCarsOnRoad3 + numCarsOnRoad4;
}

// [0x13d88] [D]
void ControlSpeed(CIV_STATE *ai, CAR_DATA *cp)
{
	CIV_ROUTE_DATA route;
	int thrustState;
	int lightState;
	int maxSpeed;
	int speedDiff;
	int thrust;
	int turnDir;

	cp->thrust = 0;
	ai->field_15 = 0;
	if (ai->wrecked == 1 || ai->ctrlState == 1 || ai->ctrlState == 9)
		return;
	if (ai->driving == 0)
		ai->maxSpeed = ControlMaxSpeed(ai);
	if ((ai->stateFlags & 8) != 0 && cp->speed == 0 && ai->maxSpeed == 0)
	{
		ai->stateFlags &= ~8;
		ai->ctrlState = 1;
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
		ROADS_GetNextJunction(car_data[ai->id + 1].location.vx, car_data[ai->id + 1].location.vz, ai->currentNode, &route);
		SelectNextRoad(ai, &route);
	}

	thrustState = 0;
	if (Junctions[ai->currentJunction].JWH == 0)
	{
		thrustState = 1;
		if (ai->turnDir != 1)
		{
			if ((ai->pathFlags & 1) == 0)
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
	}
	if (thrustState == 1)
	{
		if (ai->driving == 0 && ai->distAhead < 650 && SafeToEnterRoadGiveWay(ai))
		{
			ai->driving = 1;
			ai->maxSpeed = (ai->turnDir != 0) ? 60 : 130;
		}
	}
	else if (thrustState == 2)
	{
		if (ai->ctrlState != 3 && (ai->turnDir != 0 || ai->driving == 0))
		{
			int below = ai->maxSpeed < 91;
			ai->driving = 0;
			if (!below)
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
		turnDir = ai->turnDir;
		if (turnDir > 0)
		{
			if (turnDir == 1 && RoadNotSafeToEnter(ai, 0) == 0)
			{
				ai->maxSpeed = 60;
				ai->driving = 1;
			}
		}
		else if (turnDir < 0)
		{
			if (turnDir == -1 && SafeToSpeedUp(ai))
			{
				ai->maxSpeed = 60;
				ai->driving = 1;
			}
		}
		else if (RoadNotSafeToEnter(ai, 0) == 0)
		{
			ai->maxSpeed = 130;
			ai->driving = 1;
		}
		if ((ai->pathFlags & 4) != 0 && ai->trafficLightPhaseId == JunctionLightsChanged + 1)
		{
			ROADS_GetNextJunction(car_data[ai->id + 1].location.vx, car_data[ai->id + 1].location.vz, ai->currentNode, &route);
			SelectNextRoad(ai, &route);
		}
	}

	maxSpeed = ai->maxSpeed;
	if ((ai->id & 3) == (CameraCnt & 3))
		ai->field_16 = SlowCarInWayCheck(ai);
	if (ai->field_16 != 0)
		maxSpeed = 0;
	speedDiff = maxSpeed - ai->speed;
	if (speedDiff == 0)
		return;
	if (speedDiff < 0)
	{
		int braking = speedDiff < -20;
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

// [0x142cc] [D]
int ControlMaxSpeed(CIV_STATE *ai)
{
	int v;
	int lane;

	if ((ai->stateFlags & 8) != 0)
	{
		v = ai->maxSpeed - 16;
		ai->maxSpeed = (v < 0) ? 0 : v;
		return ai->maxSpeed;
	}
	if (ai->distAhead < 650 || FindCarAhead(ai, 1, 0) != -1)
	{
		ai->maxSpeed = 0;
		return 0;
	}
	lane = 4 * (ai->laneOffset & 3);
	if (ai->distAhead < *(int *)((char *)unk_852FC_pad + lane - 4))
	{
		ai->maxSpeed = ai->distAhead / 24;
		if (ai->maxSpeed < 5)
			ai->maxSpeed = 5;
		return ai->maxSpeed;
	}
	return *(int *)((char *)unk_852FC_pad + lane - 4);
}

// [0x143cc] [D]
void GetPingPoints(void)
{
	int i;
	int centerX;
	int centerZ;
	short cellData;
	int cellX;
	int cellZ;
	int region;
	int index;
	int value;

	num_road_ping_points = 0;
	num_path_ping_points = 0;
	if (gMissionReplaying != 0 || gMissionRecording != 0)
	{
		centerX = car_data[23].location.vx + 750 * RoadMapWidth;
		centerZ = car_data[23].location.vz;
	}
	else
	{
		centerX = car_data[0].location.vx + 750 * RoadMapWidth;
		centerZ = car_data[0].location.vz;
	}
	centerX /= 1500;
	centerZ = (2 * (375 * RoadMapHeight) - centerZ) / 1500;
	for (i = 0; i < 120; i++)
	{
		cellX = centerX + cutout_offsets[2 * i];
		cellZ = centerZ + cutout_offsets[2 * i + 1];
		if (cellX < 0 || cellX >= RoadMapWidth || cellZ < 0 || cellZ >= RoadMapHeight)
			continue;
		region = (cellX / 60 & 1) + 2 * ((regions_down - cellZ / 60) & 1);
		index = 60 * (cellZ % 60) + cellX % 60;
		cellData = RoadMapDataRegions[region][index];
		value = RoadMapInfoRegions[region][index];
		if (cellData == -32768)
		{
			path_ping_points[2 * num_path_ping_points] = 1500 * cellX + 750 - RoadMapUnitXMid;
			path_ping_points[2 * num_path_ping_points + 1] = RoadMapUnitZMid - 1500 * cellZ;
			num_path_ping_points++;
			continue;
		}
		if ((value & 2) != 0)
		{
			road_ping_points[6 * num_road_ping_points] = -1;
			road_ping_points[6 * num_road_ping_points + 2] = 1500 * cellX + 750 - RoadMapUnitXMid;
			road_ping_points[6 * num_road_ping_points + 4] = RoadMapUnitZMid - 1500 * cellZ;
			num_road_ping_points++;
			continue;
		}
		if (cellData >= 0 && cellData < NumRoads && Roads[cellData].Length >= 4)
		{
			road_ping_points[6 * num_road_ping_points] = value >> 30;
			road_ping_points[6 * num_road_ping_points + 2] = 1500 * cellX + 750 - RoadMapUnitXMid;
			road_ping_points[6 * num_road_ping_points + 4] = RoadMapUnitZMid - 1500 * cellZ;
			num_road_ping_points++;
		}
	}
}

// [0x147c4] [D]
int BuildJunctionPingInfo(void)
{
	short *out;
	int i;
	int angle;
	int x;
	int y;
	short lastX;
	short lastY;

	out = cutout_offsets;
	lastX = 0;
	lastY = 0;
	i = 0;
	do
	{
		int packed = rcossin_tbl[2 * i];
		x = (19 * packed + 2048) >> 12;
		y = (19 * (short)(packed >> 16) + 2048) >> 12;
		if (lastY != y || lastX != x)
		{
			*out = x;
			out[1] = y;
			out += 2;
			lastX = x;
			lastY = y;
		}
		i += 32;
	}
	while (i < 4096);
	return i & 0xFFF;
}

// [0x148c4] [D]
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
		InitCarPhysics(&car_data[0], &start.vx);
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
		InitCarPhysics(&car_data[0], &start.vx);
		car_data[0].direction = mission.player_rotation;
		TempBuildHandlingMatrix(&car_data[0], 0);
	}
	camera_position.vx = car_data[0].location.vx;
	camera_position.vy = -car_data[0].location.vy - 200;
	camera_position.vz = car_data[0].location.vz;
}

// [0x14f28] [D]
void CheckCivilianScenaryCollisions(void)
{
	int i;

	for (i = 0; i < 22; i++)
	{
		if (civilian_ai_data[i].turning != 0
			&& (civilian_ai_data[i].driving == 1 || civilian_ai_data[i].IsCopCar != 0))
			CheckScenaryCollisions(civilian_ai_data[i].id + 1);
	}
}

// [0x14fc4] [D]
int GetTargetLaneCoords(int road, int node, int direction, int fixed, unsigned char laneOffset, XYPAIR *coords)
{
	int lanes;
	int laneIndex;
	int offset;
	int jitter;
	int x;
	int y;
	int result;

	lanes = RoadLaneInfo.lanes[20 * road + node];
	laneIndex = lanes - 1;
	if (fixed != 1 && laneOffset != 254)
	{
		if (laneOffset != 255 || (laneOffset == 255 && lanes == 0))
		{
			if (laneIndex < laneOffset)
				laneOffset = lanes - 1;
			if (direction != 0)
				laneOffset = laneIndex - laneOffset;
			laneIndex = laneOffset;
		}
		else
		{
			int r = Random(road);
			if (lanes == 0)
				_break(7, 0);
			laneIndex = r % lanes;
		}
	}
	offset = 4 * (8 * (16 * (2 * laneIndex + laneIndex) - laneIndex) - laneIndex);
	x = 0;
	y = 0;
	if (node == 0)
	{
		x = 1500 * RoadLaneInfo.bounds[0].x + offset;
		y = 1500 * RoadLaneInfo.bounds[0].y;
	}
	else if (node == 1)
	{
		x = 1500 * RoadLaneInfo.bounds[1].x;
		y = 1500 * RoadLaneInfo.bounds[1].y - offset;
	}
	else if (node == 2)
	{
		x = 1500 * RoadLaneInfo.bounds[2].x - offset;
		y = 1500 * RoadLaneInfo.bounds[2].y;
	}
	else if (node == 3)
	{
		x = 1500 * RoadLaneInfo.bounds[3].x;
		y = 1500 * RoadLaneInfo.bounds[3].y + offset;
	}

	result = (node < 2) ? 1 : 3;
	if (fixed != 1)
	{
		if (laneOffset == 254)
			jitter = 300;
		else if ((Roads[road].Flags & 1) != 0)
			jitter = Random(road);
		else
			jitter = (Random(road) & 0x1FF) - 256;
		if (node == 0)
			x -= jitter;
		else if (node == 1)
			y += jitter;
		else if (node == 2)
			x += jitter;
		else if (node == 3)
			y -= jitter;
	}
	coords->x = x;
	coords->y = y;
	return result;
}

// [0x15338] [D]
int GetLaneOffset(CIV_STATE *ai)
{
	int road;
	CAR_DATA *cp;
	int node;
	int lanes;
	int value;
	int delta;

	road = ai->currentRoad;
	cp = &car_data[ai->id + 1];
	if ((road & 0xC000) != 0)
		return 0;
	node = ai->currentNode;
	lanes = RoadLaneInfo.lanes[20 * road + node];
	if (lanes == 1)
		return 0;
	if (node == 1)
		delta = RoadLaneInfo.lanes[20 * road + 5] - ((cp->location.vz - 750) / 1500);
	else if (node == 0)
		delta = ((cp->location.vx + 750) / 1500) - RoadLaneInfo.lanes[20 * road + 2];
	else if (node == 2)
		delta = RoadLaneInfo.lanes[20 * road + 6] - ((cp->location.vx - 750) / 1500);
	else if (node == 3)
		delta = ((cp->location.vz + 750) / 1500) - RoadLaneInfo.lanes[20 * road + 9];
	else
		return lanes - 1;
	value = lanes - delta;
	return (unsigned char)(value - 1);
}

// [0x1548c] [D]
void InitCopState(CAR_DATA *car, COP *cop)
{
	cop->active = 1;
	cop->routeInMemory = 0;
	cop->justPinged = 1;
	cop->totalDamage = 0;
	cop->pCarData = car;
}

// [0x154a8] [D]
int AllocateAndPlaceCar(int civ_id, int road_id, unsigned char direction, int posX, int posZ)
{
	CIV_STATE *ai;
	CAR_DATA *cp;
	int dir;
	int nearJunction;
	int i;
	int j;
	int x;
	int z;
	int node;
	CIV_ROUTE_DATA route;
	XYPAIR coords;
	XYPAIR target;
	int best;
	int count;
	int limit;
	int model;
	char palette;

	ai = &civilian_ai_data[civ_id];
	cp = &car_data[civ_id + 1];
	dir = 0;
	if (road_id != -1)
		dir = Roads[road_id].IsOneWay;
	memset(ai, 0, sizeof(CIV_STATE));
	memset(cp, 0, sizeof(CAR_DATA));
	ai->id = civ_id;
	cp->id = civ_id + 1;

	if (road_id != -1)
	{
		if (dir == 1)
		{
			if (gMissionReplaying != 0 || gMissionRecording != 0)
			{
				if (4 * (375 * 1) < car_data[23].location.vx)
					node = 1;
				else
					node = 3;
			}
			else
			{
				if (4 * (375 * 1) < car_data[0].location.vx)
					node = 1;
				else
					node = 3;
			}
			if (Roads[road_id].IsOneWay == 129)
			{
				direction = 1;
				node = 1;
			}
			else if (Roads[road_id].IsOneWay == 131)
			{
				direction = 1;
				node = 3;
			}
			else if (direction != 1)
			{
				ai->currentNode = node;
				goto placed;
			}
			ai->currentNode = node;
		}
		else
		{
			if (gMissionReplaying != 0 || gMissionRecording != 0)
				nearJunction = -1500 * 0;
			else
				nearJunction = -1500 * 0;
			if (Roads[road_id].IsOneWay == 128)
			{
				direction = 1;
				node = 0;
			}
			else if (Roads[road_id].IsOneWay == 130)
			{
				direction = 1;
				node = 2;
			}
			else if (direction != 1)
			{
				ai->currentNode = 2 * (nearJunction < (gMissionReplaying | gMissionRecording ? car_data[23].location.vz : car_data[0].location.vz));
				goto placed;
			}
			ai->currentNode = 2 * (nearJunction >= (gMissionReplaying | gMissionRecording ? car_data[23].location.vz : car_data[0].location.vz));
		}
	}
placed:
	ai->parked = 0;
	ai->turning = 0;
	ai->wrecked = 0;
	ai->currentRoad = road_id;
	if (road_id == -1)
		dir = 1;
	else if ((Roads[road_id].Flags & 1) != 0 && (Random(civ_id) & 7) == 0)
		dir = 2;

	if (dir == 0)
	{
		node = ai->currentNode;
		ai->ctrlState = 2;
		ai->turning = 1;
		if (ROADS_GetNextJunction(posX, posZ, node, &route) == 0 && SelectNextRoad(ai, &route) != 0)
		{
			GetTargetLaneCoords(ai->currentRoad, ai->currentNode, ai->turnDir, 0, 0xFF, &target);
			if ((ai->currentNode & 1) != 0)
				posZ = target.y;
			else
				posX = target.x;
			best = 1024;
			count = 0;
			for (i = 0; i < 22; i++)
			{
				if (civilian_ai_data[i].turning != 0)
				{
					int ddx = civilian_ai_data[i].currentX - posX / 1500;
					int ddz = civilian_ai_data[i].currentZ - posZ / 1500;
					if (ddx < 0) ddx = -ddx;
					if (ddz < 0) ddz = -ddz;
					if (ddx < 5 && ddz < 5 && ddx + ddz < best)
						best = ddx + ddz;
					count++;
				}
			}
			if (count < 11 && (ReplayMode == 3 || best >= 6))
			{
				ai->distAhead = route.distAhead;
				ai->distAlongSegment = route.distAlongSegment;
				ai->currentJunction = route.junction;
				ai->pathFlags = route.flags;
				goto spawn;
			}
		}
		RemoveCivilianCar(civ_id);
		return 0;
	}

	if (road_id == -1)
	{
		best = 1024;
		limit = (gMissionReplaying != 0 || gMissionRecording != 0) ? 24 : 22;
		for (i = 0; i < limit; i++)
		{
			if (civilian_ai_data[i].turning != 0)
			{
				int ddx = civilian_ai_data[i].currentX - posX / 1500;
				int ddz = civilian_ai_data[i].currentZ - posZ / 1500;
				if (ddx < 0) ddx = -ddx;
				if (ddz < 0) ddz = -ddz;
				if (ddx + ddz < best)
					best = ddx + ddz;
			}
		}
		if (best < 2)
		{
			RemoveCivilianCar(civ_id);
			return 0;
		}
	}
	else
	{
		GetTargetLaneCoords(road_id, ai->currentNode, ai->turnDir, 1, 0xFF, &coords);
		if ((ai->currentNode & 1) != 0)
			posZ = coords.y;
		else
			posX = coords.x;
		node = ai->currentNode;
		if (node == 0) posX += 470;
		else if (node == 1) posZ -= 470;
		else if (node == 2) posX -= 470;
		else if (node == 3) posZ += 470;

		best = 1024;
		limit = (gMissionReplaying != 0 || gMissionRecording != 0) ? 24 : 22;
		for (i = 0; i < limit; i++)
		{
			if (civilian_ai_data[i].turning != 0)
			{
				int ddx = civilian_ai_data[i].currentX - posX / 1500;
				int ddz = civilian_ai_data[i].currentZ - posZ / 1500;
				if (ddx < 0) ddx = -ddx;
				if (ddz < 0) ddz = -ddz;
				if (ddx + ddz < best)
					best = ddx + ddz;
			}
		}
		if (best < 2)
		{
			RemoveCivilianCar(civ_id);
			return 0;
		}
		ROADS_GetNextJunction(posX, posZ, ai->currentNode, &route);
		if (route.distAlongSegment < 4500 || route.distAhead < 3000)
		{
			RemoveCivilianCar(civ_id);
			return 0;
		}
	}

	if ((Random(civ_id) & 3) != 0)
		ai->parked = 1;
	ai->ctrlState = 1;
	ai->pingOutTimer = 0;
	ai->parkedTimer = -1;
	ai->currentX = cp->location.vx / 1500;
	ai->currentZ = cp->location.vz / 1500;
spawn:
	cp->location.vx = posX;
	cp->location.vz = posZ;
	InitPingedCar(cp);
	cp->direction = (road_id == -1) ? direction << 10 : ai->currentNode << 10;
	ai->targetZ = 0x7FFFFFFF;
	ai->targetX = 0x7FFFFFFF;
	ai->speed = 0;
	ai->maxSpeed = 130;
	ai->model = (dir != 0) ? (CameraCnt % 2) + 2 : (Random(civ_id) % 2) + 2;
	ai->palette = (ai->model == 3 && GameLevel == 5) ? 5 : (CameraCnt % 4) + 1;
	ai->IsCopCar = 0;
	if (RequestCopCar == 1 && dir == 0 && AllocateCopCar(ai, cp) != 0)
	{
		RequestCopCar = 0;
		LastCopCar = cp;
	}
	if (ai->IsCopCar != 0)
	{
		if (gUseBadGuyModel != 1 || (gUseCopModel == 1 && (Random(civ_id) & 1) != 0))
		{
			ai->model = 1;
			ai->palette = 1;
		}
		else
		{
			ai->model = 2;
			ai->palette = 1;
		}
	}
	cp->model = ai->model;
	CreateDentableCar(civ_id + 1, ai->model);
	TempBuildHandlingMatrix(cp, 1);
	ai->currentX = cp->location.vx / 1500;
	ai->currentZ = cp->location.vz / 1500;
	ai->laneOffset = GetLaneOffset(ai);
	ai->stateFlags = (gLightsOn != 0) ? 0x42 : 2;
	return 1;
}

// [0x16094] [D]
CAR_DATA *InstantCivilianCar(char model, char palette, int direction, int x, int z)
{
	int carId;
	CIV_STATE *ai;
	CAR_DATA *cp;
	int startPos[4];
	int id;

	carId = AddCivilianCar();
	if (carId == -1)
		return 0;
	ai = &civilian_ai_data[carId];
	cp = &car_data[carId + 1];
	memset(ai, 0, sizeof(CIV_STATE));
	memset(cp, 0, sizeof(CAR_DATA));
	ai->id = carId;
	cp->id = carId + 1;
	ai->ctrlState = 1;
	ai->parked = 1;
	ai->currentRoad = -1;
	ai->turning = 0;
	ai->wrecked = 0;
	cp->location.vx = x;
	cp->location.vy = 200;
	cp->location.vz = z;
	InitPingedCar(cp);
	memset(startPos, 0, sizeof(startPos));
	startPos[0] = cp->location.vx;
	startPos[1] = cp->location.vy;
	startPos[2] = cp->location.vz;
	InitCarPhysics(cp, startPos);
	cp->direction = direction;
	cp->model = model;
	ai->model = model;
	ai->targetZ = 0x7FFFFFFF;
	ai->targetX = 0x7FFFFFFF;
	ai->maxSpeed = 0;
	ai->speed = 0;
	ai->palette = palette + 1;
	ai->IsCopCar = 0;
	CreateDentableCar(carId + 1, model);
	TempBuildHandlingMatrix(cp, 1);
	id = ai->id;
	ai->currentX = car_data[id + 1].location.vx / 1500;
	ai->currentZ = car_data[id + 1].location.vz / 1500;
	ai->stateFlags = 0;
	return cp;
}

// [0x1638c] [D]
CAR_DATA *InstantCopCar(int dir, int x, int z)
{
	int carId;
	CAR_DATA *cp;
	CIV_STATE *ai;
	CIV_ROUTE_DATA route;
	int slot;
	int palette;
	int id;

	if (!RoomForMoreCars() || !RoomForMoreCops())
		return 0;
	carId = AddCivilianCar();
	cp = &car_data[carId + 1];
	ai = &civilian_ai_data[carId];
	memset(ai, 0, sizeof(CIV_STATE));
	memset(cp, 0, sizeof(CAR_DATA));
	ai->id = carId;
	cp->id = carId + 1;
	ai->parked = 0;
	ai->turning = 1;
	ai->wrecked = 0;
	ai->currentRoad = -1;
	ROADS_GetNextJunction(x, z, GetCarDirectionOfTravel(dir), &route);
	SelectNextRoad(ai, &route);
	cp->location.vx = x;
	cp->location.vz = z;
	InitPingedCar(cp);
	cp->direction = dir;
	ai->targetZ = 0x7FFFFFFF;
	ai->targetX = 0x7FFFFFFF;
	ai->speed = 0;
	ai->maxSpeed = 130;
	if (gUseBadGuyModel == 0 || (gUseCopModel & Random(x)) != 0)
	{
		ai->model = 1;
	}
	else
	{
		palette = Random(carId);
		ai->model = palette % 2 + 2;
		ai->palette = palette % 4 + 1;
	}
	slot = GetCopCarSlot();
	ai->IsCopCar = slot + 1;
	InitCopState(cp, &cop_data[slot]);
	cop_data[slot].justPinged = 0;
	num_active_cops++;
	ai->ctrlState = 4;
	cp->model = ai->model;
	CreateDentableCar(carId + 1, ai->model);
	TempBuildHandlingMatrix(cp, 1);
	id = ai->id;
	ai->currentX = car_data[id + 1].location.vx / 1500;
	ai->currentZ = car_data[id + 1].location.vz / 1500;
	ai->laneOffset = GetLaneOffset(ai);
	ai->stateFlags = (gLightsOn != 0) ? 66 : 2;
	return cp;
}

// [0x16760] [D]
int InstantCivCar(int x, int y, int z, int direction, int type)
{
	int carId;
	CIV_STATE *ai;
	CAR_DATA *cp;
	int startPos[4];
	int r;
	int model;
	int palette;
	int id;

	memset(startPos, 0, sizeof(startPos));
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
	r = Random(carId);
	if ((r & 1) != 0 && type == 0)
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
			model = 1;
			palette = 1;
		}
		else
		{
			r = Random(carId);
			model = r % 2 + 2;
			palette = r % 4 + 1;
		}
		ai->ctrlState = 9;
		ai->wrecked = 1;
		ai->maxSpeed = 0;
		cp->handbrake = 1;
	}
	else
	{
		r = Random(carId);
		model = r % 2 + 2;
		palette = r % 4 + 1;
		ai->maxSpeed = 130;
		ai->ctrlState = 1;
	}
	ai->model = model;
	ai->palette = palette;
	ai->IsCopCar = 0;
	cp->model = model;
	CreateDentableCar(carId + 1, model);
	InitCarPhysics(cp, startPos);
	TempBuildHandlingMatrix(cp, 0);
	id = ai->id;
	ai->currentX = car_data[id + 1].location.vx / 1500;
	ai->currentZ = car_data[id + 1].location.vz / 1500;
	return carId;
}

// [0x16b24] [D]
void AddCarRelativeToPlayer(void)
{
	char index[4] = { 0 };
	int ping;
	CIV_STATE *ai;

	if (num_road_ping_points == 0)
		return;
	if (gMissionReplaying == 0)
	{
		SetupRoadBlock(&RoadBlock);
		index[0] = AddCivilianCar();
		if (index[0] == -1)
			return;
	}
	ping = Random(index[0]) % num_road_ping_points;
	if (gMissionReplaying != 0)
	{
		ping = GetPingInfo(ping, index);
		if (ping == 255)
			return;
		if (ping == 254)
		{
			ai = &civilian_ai_data[index[0]];
			ai->ctrlState = 0;
			ai->turning = 0;
			return;
		}
	}
	if (GameLevel != 2 && GameLevel != 6)
	{
		int *entry = (int *)((char *)road_ping_points + 12 * ping);
		int ok;
		if (entry[0] == -1)
			ok = AllocateAndPlaceCar(index[0], -1, entry[1] & 3, entry[2], entry[4]);
		else
			ok = AllocateAndPlaceCar(index[0], entry[0], Random(index[0]) & 1, entry[2], entry[4]);
		if (gMissionRecording != 0 && ok != 0)
			StorePingInfo(ping, index[0]);
	}
}

// [0x16ce4] [D]
BOOL InitialiseAI(void)
{
	BOOL result = 0;
	int i;

	memset(civilian_ai_data, 0, sizeof(civilian_ai_data));
	memset(cop_data, 0, sizeof(cop_data));
	ClearMem(barrelRegionOrigins, 40);
	if (GameLevel != 2)
	{
		memset(&RoadBlock, 0, sizeof(RoadBlock));
		RoadBlock.RoadblockTimer = 450;
		RoadBlock.RoadToBlock = -1;
		RoadBlock.AdjacentRoad = -1;
		PlayerLastRoad = -1;
		RequestCopCar = 0;
		ROADS_InitOneWayRoads();
		ROADS_InitLaneLookup();
		ROADS_CalculateBends();
	}
	BuildPreRotatedBoxes();
	lastRemovedCarFrame = 269488144;
	lastRemovedCarSlot = 99;
	num_civilian_ai_cars = 0;
	for (i = 0; i < 22; i++)
	{
		civilian_slots[i] = i;
		civilian_ai_data[i].id = i;
		civilian_ai_data[i].ctrlState = 0;
		civilian_ai_data[i].IsCopCar = 0;
		civilian_ai_data[i].turning = 0;
		result = i + 1 < 22;
	}
	gWaitForTargetCar = 0;
	return result;
}

// [0x16f0c] [D]
int SelectNextRoad(CIV_STATE *ai, CIV_ROUTE_DATA *route)
{
	int junction;
	int currentNode;
	int currentRoad;
	int turnDir;
	int viaRoad;
	int i;
	int bestRoad;
	int bestScore;
	int candidates[4];
	int n;

	junction = route->junction;
	currentNode = ai->currentNode;
	currentRoad = ai->currentRoad;
	turnDir = ai->turnDir;
	viaRoad = Junctions[junction].JunctionEntry[currentNode].ViaRoad;
	n = 0;
	for (i = 0; i < 4; i++)
	{
		if (Junctions[junction].JunctionEntry[i].ViaRoad != -1
			&& Junctions[junction].JunctionEntry[i].ViaRoad != currentRoad)
			candidates[n++] = Junctions[junction].JunctionEntry[i].ViaRoad;
	}
	if (n == 0)
		return 0;
	bestRoad = candidates[Random(ai->id) % n];
	bestScore = 0;
	for (i = 0; i < n; i++)
	{
		CarsOnRoads(candidates[i], -1, -1, -1);
		if (numCarsOnRoad1 > bestScore)
		{
			bestScore = numCarsOnRoad1;
			bestRoad = candidates[i];
		}
	}
	if (viaRoad != -1)
	{
		if (turnDir == 0)
			bestRoad = viaRoad;
		else if (turnDir > 0)
			bestRoad = Junctions[junction].JunctionEntry[(currentNode + 1) & 3].ViaRoad;
		else
			bestRoad = Junctions[junction].JunctionEntry[(currentNode - 1) & 3].ViaRoad;
	}
	ai->targetRoad = bestRoad;
	ai->targetNode = (unsigned char)currentNode;
	return 1;
}

// [0x17780] [D]
void SteerCarIntoAllignment(CAR_DATA *cp, CIV_STATE *ai)
{
	int targetAngle;
	int diff;
	int steer;

	targetAngle = ratan2(ai->targetX - cp->location.vx, ai->targetZ - cp->location.vz);
	diff = ((targetAngle - cp->direction + 2048) & 0xFFF) - 2048;
	steer = diff / 8;
	if (steer > 352)
		steer = 352;
	else if (steer < -352)
		steer = -352;
	cp->wheel_angle = steer;
}

// [0x17a50] [D]
int RoomForMoreCars(void)
{
	return num_civilian_ai_cars != 22;
}

// [0x17a64] [D]
int AddCivilianCar()
{
	int i;
	int j;
	int slot = -1;

	for (i = 0; i < 22; i++)
	{
		int used = 0;
		for (j = 0; j < num_civilian_ai_cars; j++)
		{
			if (civilian_slots[j] == i)
				used = 1;
		}
		if (used == 0)
		{
			slot = i;
			break;
		}
	}
	if (slot >= 0 && num_civilian_ai_cars < 22)
		civilian_slots[num_civilian_ai_cars++] = slot;
	return slot;
}

// [0x17aa0] [D]
int EnsureFreeCarSlot(void)
{
	int i;
	int worst;
	int bestDist;
	CAR_DATA *cp;

	if (num_civilian_ai_cars < 22)
		return 1;
	worst = -1;
	bestDist = -1;
	for (i = 0; i < num_civilian_ai_cars; i++)
	{
		int id = civilian_slots[i];
		if (IsRoadblockCar(id + 1))
			continue;
		cp = &car_data[id + 1];
		{
			int dx = cp->location.vx - car_data[23].location.vx;
			int dz = cp->location.vz - car_data[23].location.vz;
			int dist = dx * dx + dz * dz;
			if (dist > bestDist)
			{
				bestDist = dist;
				worst = i;
			}
		}
	}
	if (worst == -1)
		return 0;
	RemoveCivilianCar(worst);
	return 1;
}

// [0x17c50] [D]
void RemoveCivilianCar(int slot)
{
	CIV_STATE *ai = &civilian_ai_data[slot];
	if (ai->IsCopCar != 0)
	{
		RemoveCopCar(slot);
		ai->IsCopCar = 0;
	}
	if (ai->currentRoad != -1 && ai->wrecked == 0)
		RemoveRoadBlockCar(slot);
	ai->ctrlState = 0;
	ai->turning = 0;
	if (num_civilian_ai_cars > 0)
		num_civilian_ai_cars--;
	lastRemovedCarFrame = CameraCnt;
	lastRemovedCarSlot = slot;
}

// [0x17d6c] [D]
void CivilianState_EMPTY(CAR_DATA *cp, CIV_STATE *ai)
{
	(void)cp;
	(void)ai;
}

// [0x17d74] [D]
void CivilianState_PARKED(CAR_DATA *cp, CIV_STATE *ai)
{
	cp->thrust = 0;
	if (ai->parkedTimer != -1)
	{
		ai->parkedTimer++;
		if (ai->parkedTimer >= 0)
		{
			if (TryUnparkingCar(ai, cp) != 0)
				return;
			ai->parkedTimer = -1;
		}
	}
	if (PlayerCloseToCar(cp) != 0)
	{
		if (TryUnparkingCar(ai, cp) != 0)
			return;
	}
}

// [0x17de8] [D]
void CivilianState_MOVING(CAR_DATA *cp, CIV_STATE *ai)
{
	int dx;
	int dz;
	int dist;

	ControlSpeed(ai, cp);
	dx = ai->targetX - cp->location.vx;
	dz = ai->targetZ - cp->location.vz;
	dist = dx * dx + dz * dz;
	if (dist < 1500 * 1500)
	{
		ai->targetX = 0x7FFFFFFF;
		ai->targetZ = 0x7FFFFFFF;
	}
	if (ai->distAhead < 3000)
	{
		if (TryChangingLanes(ai, cp) != 0)
			return;
		if (TryParkingCar(ai, cp) != 0)
			return;
	}
	SetWheelAngle(cp, ai);
	SteerCarIntoAllignment(cp, ai);
}

// [0x18100] [D]
void SetWheelAngle(CAR_DATA *cp, CIV_STATE *ai)
{
	int target;
	int diff;

	target = ratan2(ai->targetX - cp->location.vx, ai->targetZ - cp->location.vz);
	diff = ((target - cp->direction + 2048) & 0xFFF) - 2048;
	cp->wheel_angle = diff / 6;
	if (cp->wheel_angle > 352)
		cp->wheel_angle = 352;
	else if (cp->wheel_angle < -352)
		cp->wheel_angle = -352;
}

// [0x181b4] [D]
void CivilianState_TURNING(CAR_DATA *cp, CIV_STATE *ai)
{
	int targetX;
	int targetZ;

	ControlSpeed(ai, cp);
	if (ai->currentNode == 0)
	{
		targetX = ai->currentX * 1500 + 750;
		targetZ = ai->currentZ * 1500;
	}
	else if (ai->currentNode == 1)
	{
		targetX = ai->currentX * 1500;
		targetZ = ai->currentZ * 1500 + 750;
	}
	else if (ai->currentNode == 2)
	{
		targetX = ai->currentX * 1500 - 750;
		targetZ = ai->currentZ * 1500;
	}
	else
	{
		targetX = ai->currentX * 1500;
		targetZ = ai->currentZ * 1500 - 750;
	}
	ai->targetX = targetX;
	ai->targetZ = targetZ;
	SteerCarIntoAllignment(cp, ai);
	if (ai->distAhead > 3000)
	{
		ai->turning = 0;
		ai->ctrlState = 2;
	}
}

// [0x18478] [D]
void CivilianState_SWERVING_LEFT(CAR_DATA *cp, CIV_STATE *ai)
{
	ControlSpeed(ai, cp);
	cp->wheel_angle = 352;
}

// [0x184dc] [D]
void CivilianState_SWERVING_RIGHT(CAR_DATA *cp, CIV_STATE *ai)
{
	ControlSpeed(ai, cp);
	cp->wheel_angle = -352;
}

// [0x18540] [D]
void CivilianState_LEADING(CAR_DATA *cp, CIV_STATE *ai)
{
	(void)cp;
	(void)ai;
}

// [0x18548] [D]
void CivilianState_LEADREC(CAR_DATA *cp, CIV_STATE *ai)
{
	(void)cp;
	(void)ai;
}

// [0x18550] [D]
void CivilianState_BLOCKING(CAR_DATA *cp, CIV_STATE *ai)
{
	cp->thrust = 0;
	SetWheelAngle(cp, ai);
}

// [0x18618] [D]
int TryParkingCar(CIV_STATE *ai, CAR_DATA *cp)
{
	int i;
	int side;
	int x;
	int z;
	XYPAIR coords;

	if ((Random(ai->id) & 15) != 0 || ai->distAhead < 6000)
		return 0;
	side = (Random(ai->id) & 1) ? 1 : -1;
	x = cp->location.vx + side * 470;
	z = cp->location.vz;
	if (CellEmpty(&(VECTOR){ x, 0, z, 0 }) == 0)
		return 0;
	for (i = 0; i < 22; i++)
	{
		coords.x = civilian_ai_data[i].currentX * 1500;
		coords.y = civilian_ai_data[i].currentZ * 1500;
		if (civilian_ai_data[i].turning != 0 && (coords.x - x) * (coords.x - x) + (coords.y - z) * (coords.y - z) < 2250000)
			return 0;
	}
	ai->parked = 1;
	ai->parkedTimer = 0;
	ai->ctrlState = 1;
	return 1;
}

// [0x18900] [D]
int TryUnparkingCar(CIV_STATE *ai, CAR_DATA *cp)
{
	int i;
	int dist;

	if (ai->parked == 0)
		return 0;
	dist = 1024;
	for (i = 0; i < 22; i++)
	{
		if (civilian_ai_data[i].turning != 0 && civilian_ai_data[i].id != ai->id)
		{
			int dx = civilian_ai_data[i].currentX - cp->location.vx / 1500;
			int dz = civilian_ai_data[i].currentZ - cp->location.vz / 1500;
			if (dx < 0) dx = -dx;
			if (dz < 0) dz = -dz;
			if (dx + dz < dist)
				dist = dx + dz;
		}
	}
	if (dist < 2)
		return 0;
	if (ai->currentRoad == -1)
		return 0;
	ai->parked = 0;
	ai->ctrlState = 2;
	ai->turning = 1;
	return 1;
}

// [0x18c74] [D]
int TryChangingLanes(CIV_STATE *ai, CAR_DATA *cp)
{
	int lane;
	int target;
	int i;
	int count;

	if ((Random(ai->id) & 31) != 0)
		return 0;
	lane = ai->laneOffset;
	target = (Random(ai->id) & 1) ? lane + 1 : lane - 1;
	if (target < 0 || target > 3)
		return 0;
	count = 0;
	for (i = 0; i < 22; i++)
	{
		if (civilian_ai_data[i].turning != 0 && civilian_ai_data[i].id != ai->id
			&& civilian_ai_data[i].currentRoad == ai->currentRoad
			&& civilian_ai_data[i].laneOffset == target)
			count++;
	}
	if (count != 0)
		return 0;
	ai->laneOffset = target;
	ai->field_14 = 1;
	return 1;
}

// [0x18f44] [D]
int FindCarAhead(CIV_STATE *ai, int road, int node)
{
	int i;
	int nearest;
	int dx;
	int dz;
	CAR_DATA *cp;

	nearest = -1;
	cp = &car_data[ai->id + 1];
	for (i = 0; i < 22; i++)
	{
		if (civilian_ai_data[i].turning == 0 || civilian_ai_data[i].id == ai->id)
			continue;
		if (road != -1 && civilian_ai_data[i].currentRoad != road)
			continue;
		dx = car_data[i + 1].location.vx - cp->location.vx;
		dz = car_data[i + 1].location.vz - cp->location.vz;
		if (dx * dx + dz * dz < 1000 * 1000)
		{
			nearest = i;
			break;
		}
	}
	return nearest;
}

// [0x192d0] [D]
int IsRoadblockCar(int id)
{
	int i;
	for (i = 0; i < RoadBlock.numCars; i++)
	{
		if (RoadBlock.AI_Slot[i] == id - 1)
			return 1;
	}
	return 0;
}

// [0x19314] [D]
void RequestRoadBlock(int dir)
{
	if (RoadBlock.RoadToBlock != -1)
		return;
	RoadBlock.direction = dir;
	RoadBlock.RoadToBlock = PlayerLastRoad;
	RoadBlock.AdjacentRoad = ROADS_FindAdjacentRoad(PlayerLastRoad, dir);
	if (RoadBlock.AdjacentRoad == -1)
	{
		RoadBlock.RoadToBlock = -1;
		return;
	}
	RoadBlock.RoadblockTimer = 450;
	CreateRoadblock();
}

// [0x1943c] [D]
void SetupRoadBlock(ROADBLOCK *block)
{
	int i;
	for (i = 0; i < 8; i++)
		block->AI_Slot[i] = -1;
	block->numCars = 0;
	block->RoadblockTimer = 450;
}

// [0x197e0] [D]
void AddRoadBlockCar(int x, int z, int road, int direction, int numCars, int flag)
{
	int i;
	int id;
	int spread;
	int posX;
	int posZ;

	for (i = 0; i < numCars; i++)
	{
		if (flag != 0 && i == 1)
			continue;
		id = AddCivilianCar();
		if (id == -1)
			break;
		spread = (gDifficulty == 2) ? 470 : 235;
		posX = x + (direction ? spread : 0) * i * 750 / 1000;
		posZ = z + (direction ? 0 : spread) * i * 750 / 1000;
		InstantCivCar(posX, 200, posZ, direction << 10, 1);
		RoadBlock.AI_Slot[RoadBlock.numCars++] = id;
	}
}

// [0x19af4] [D]
void CreateRoadblock(void)
{
	VECTOR pos;

	if (RoadBlock.RoadToBlock == -1 || RoadBlock.AdjacentRoad == -1)
		return;
	pos.vx = RoadBlock.x;
	pos.vy = 0;
	pos.vz = RoadBlock.z;
	if (CanPlaceRoadblock(&pos) == 0)
	{
		RemoveRoadBlock();
		return;
	}
	AddRoadBlockCar(RoadBlock.x, RoadBlock.z, RoadBlock.RoadToBlock,
		RoadBlock.direction, RoadBlock.numCars, RoadBlock.flag);
	RoadBlock.RoadblockTimer = 450;
}

// [0x19dac] [D]
int CanPlaceRoadblock(VECTOR *position)
{
	VECTOR gap;

	gap = *position;
	if (CellEmpty(&gap) == 0)
		return 0;
	gap.vx += 750;
	if (CellEmpty(&gap) == 0)
		return 0;
	return IsRoadBlockPossible(RoadBlock.RoadToBlock, RoadBlock.AdjacentRoad);
}

// [0x19e88] [D]
int IsRoadBlockPossible(int road1, int road2)
{
	int i;
	for (i = 0; i < 22; i++)
	{
		if (civilian_ai_data[i].turning != 0
			&& (civilian_ai_data[i].currentRoad == road1 || civilian_ai_data[i].currentRoad == road2))
			return 0;
	}
	return 1;
}

// [0x19fec] [D]
void ControlRoadBlock(void)
{
	if (RoadBlock.RoadblockTimer > 0)
		RoadBlock.RoadblockTimer--;
}

// [0x1a008] [D]
void ResetRoadBlock(void)
{
	RoadBlock.RoadblockTimer = 0;
	RoadBlock.numCars = 0;
	RoadBlock.RoadToBlock = -1;
}

// [0x1a024] [D]
void RemoveRoadBlock(void)
{
	int i;
	for (i = 0; i < RoadBlock.numCars; i++)
	{
		if (RoadBlock.AI_Slot[i] != -1)
			RemoveCivilianCar(RoadBlock.AI_Slot[i]);
		RoadBlock.AI_Slot[i] = -1;
	}
	RoadBlock.numCars = 0;
	RoadBlock.RoadToBlock = -1;
	RoadBlock.RoadblockTimer = 0;
}

// [0x1a1bc] [D]
int PlayerCloseToCar(CAR_DATA *cp)
{
	int dx;
	int dz;
	int dist;
	int dot;
	int dirX;
	int dirZ;

	dx = cp->location.vx - car_data[0].location.vx;
	dz = cp->location.vz - car_data[0].location.vz;
	if (dx * dx + dz * dz > 9000 * 9000)
		return 0;
	dirX = rcossin_tbl[2 * (car_data[0].direction & 0xFFF)];
	dirZ = rcossin_tbl[2 * (car_data[0].direction & 0xFFF) + 1];
	dot = (dx >> 8) * (dirX >> 8) + (dz >> 8) * (dirZ >> 8);
	return dot > 0;
}

// [0x1a30c] [D]
void ControlAI(void)
{
	int i;
	CIV_STATE *ai;
	CAR_DATA *cp;
	void (*state)(CAR_DATA *, CIV_STATE *);

	for (i = 0; i < 22; i++)
	{
		ai = &civilian_ai_data[i];
		if (ai->ctrlState == 0)
			continue;
		cp = &car_data[ai->id + 1];
		ai->distAhead += cp->speed;
		{
			int dx = cp->location.vx - car_data[0].location.vx;
			int dz = cp->location.vz - car_data[0].location.vz;
			if (dx * dx + dz * dz > (27 * 1500) * (27 * 1500) && ai->IsCopCar == 0)
			{
				RemoveCivilianCar(i);
				continue;
			}
		}
		switch (ai->ctrlState)
		{
		case 1: state = CivilianState_PARKED; break;
		case 2: state = CivilianState_MOVING; break;
		case 3: state = CivilianState_TURNING; break;
		case 4: state = CivilianState_LEADING; break;
		case 5: state = CivilianState_BLOCKING; break;
		case 6: state = CivilianState_SWERVING_LEFT; break;
		case 7: state = CivilianState_SWERVING_RIGHT; break;
		case 8: state = CivilianState_LEADREC; break;
		case 9: state = CivilianState_BLOCKING; break;
		default: state = CivilianState_EMPTY; break;
		}
		state(cp, ai);
	}
	while (num_civilian_ai_cars < (gMissionRecording != 0 || gMissionReplaying != 0 ? 18 : 22))
	{
		AddCarRelativeToPlayer();
		break;
	}
}

// [0x1ac18] [D]
int CheckRedLights(void)
{
	int i;
	int j;
	JUNCTION *junction;

	for (i = 0; i < NumJunctions; i++)
	{
		junction = &Junctions[i];
		for (j = 0; j < 4; j++)
		{
			if (junction->JunctionEntry[j].ViaRoad == PlayerLastRoad
				&& junction->JunctionEntry[(j + 2) & 3].ViaRoad == Roads[i].Flags)
				return (JunctionLightsNS != 3);
		}
	}
	return 0;
}

// [0x1ae7c] [D]
void StoreGameFlags(void)
{
	ReplayParameterPtr[0x12] = (gRainCount != 0) | ((gSnowCount != 0) << 1) | ((gNight != 0) << 2);
}

// [0x1aecc] [D]
void RestoreGameFlags(void)
{
	unsigned char flags = ReplayParameterPtr[0x12];
	gRainCount = (flags & 1) != 0;
	gSnowCount = (flags & 2) != 0;
	gNight = (flags & 4) ? 1 : 0;
}

// [0x1af2c] [D]
void InitCar(int id, int *pos, int direction, int model, int palette)
{
	int startPos[4];
	CAR_DATA *cp;
	CIV_STATE *ai;

	cp = &car_data[id];
	ai = &civilian_ai_data[id - 1];
	memset(cp, 0, sizeof(CAR_DATA));
	memset(ai, 0, sizeof(CIV_STATE));
	cp->id = id;
	cp->location.vx = pos[0];
	cp->location.vy = pos[1];
	cp->location.vz = pos[2];
	cp->location.vy = MapHeight(&cp->location) + 164;
	startPos[0] = cp->location.vx;
	startPos[1] = cp->location.vy;
	startPos[2] = cp->location.vz;
	startPos[3] = 0;
	InitCarPhysics(cp, startPos);
	cp->direction = direction;
	cp->model = model;
	ai->model = model;
	ai->palette = palette;
	ai->id = id - 1;
	CreateDentableCar(id, model);
	TempBuildHandlingMatrix(cp, 0);
}

// [0x1b198] [D]
int FindOncomingCivilianCar(void)
{
	int i;
	int dx;
	int dz;
	int dot;

	for (i = 0; i < 22; i++)
	{
		CIV_STATE *ai = &civilian_ai_data[i];
		CAR_DATA *cp = &car_data[i + 1];
		if (ai->ctrlState == 0 || ai->IsCopCar != 0)
			continue;
		dx = cp->location.vx - car_data[0].location.vx;
		dz = cp->location.vz - car_data[0].location.vz;
		dot = cp->where.m[0][2] * car_data[0].where.m[0][2]
			+ cp->where.m[2][2] * car_data[0].where.m[2][2];
		if (dot > 0 && dx * dx + dz * dz > 1000000)
			return i;
	}
	return -1;
}

// [0x4c8f8] [D]
void SetLastHitCar(int car)
{
	if (civilian_ai_data[car - 1].wrecked != 1)
		debugRotation = car;
}
