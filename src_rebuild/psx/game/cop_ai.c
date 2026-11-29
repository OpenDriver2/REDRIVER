#include "driver.h"
/* Driver 1 PSX - cop AI: detection, allocation, pursuit driving and routing.
   IDA folder: GAME\COP_AI.C, addresses 0x635B0-0x662E4.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   COP/CIV_STATE/CAR_DATA/COP_ROUTE_ENTRY to a shared PSX type header. */






#define HIBYTE(x)	((unsigned char)(((unsigned short)(x)) >> 8))

/* Other-file data (addresses from the IDB). */
/* NOTE: IDA names these _speed1.10069 / _speed2.10070 (3 ints each). */
extern int speed1_10069[3];				/* 0x8BBD8 */
extern int speed2_10070[3];				/* 0x8BBE4 */
/* NOTE: IDA types this int array at 0xC4690, exactly one COP before cop_data;
   unk_C4690[490 * n] is therefore cop_data[n-1]. */
extern int unk_C4690[];					/* 0xC4690 */

extern void _break(unsigned int code, unsigned int info);

// [0x635B0] [D]
unsigned char GetCarDirectionOfTravel(short direction)
{
	return (unsigned char)(((direction + 512) & 0xFFF) >> 10);
}

// [0x635C0] [D]
void ControlCopDetection(void)
{
	int spotted;
	int knownState;
	int copIndex;
	int *copDirections;
	int copX, copZ, adx, adz, distance;
	int dx, dz;
	CAR_DATA *candidateCar;
	int frontViewAngle;
	int visible;
	int *hiddenTimers;
	COP *scanCop;
	CAR_DATA *hiddenCar;
	int hiddenTime;
	FELONY_DELAY *felonyDelay;
	VECTOR pos;
	int ccx, ccz;
	int difference;
	int segLength;

	pos.vx = car_data[0].location.vx;
	pos.vz = car_data[0].location.vz;
	GetVisSetAtPosition(&pos, CopWorkMem, &ccx, &ccz);
	spotted = 0;
	if (gWaitForTargetCar)
		mission.targetCar = FindOncomingCivilianCar(CopWorkMem, ccx, ccz);
	if (FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
	{
		copSightData.surroundViewDistance = 8000;
		copSightData.frontViewDistance = 25000;
		copSightData.frontViewAngle = 1024;
	}
	knownState = (player_position_known <= 0) ? 1 : 2;
	player_position_known = knownState;
	CopsCanSeePlayer = 0;
	if (Roadblock.status == 2 && newPositionVisible(&Roadblock.position, CopWorkMem, ccx, ccz))
	{
		spotted = 1;
		CopsCanSeePlayer = 1;
	}
	if (!spotted)
	{
		copIndex = 0;
		copDirections = &cop_data[0].direction;
		while (1)
		{
			if (copDirections[480] && !copDirections[483])
			{
				civilian_ai_data[((CAR_DATA *)copDirections[486])->id - 1].wrecked = 0;
				copX = copDirections[468];
				adx = copX - car_data[0].location.vx;
				if (adx < 0)
					adx = -adx;
				copZ = copDirections[470];
				adz = copZ - car_data[0].location.vz;
				if (adz < 0)
					adz = -adz;
				distance = (adz >= adx) ? adz + adx / 2 : adx + adz / 2;
				copDirections[1] = distance;
				pos.vx = copDirections[468];
				pos.vz = copDirections[470];
				if (copDirections[485])
					goto spotted_cop;
				if (newPositionVisible(&pos, CopWorkMem, ccx, ccz))
					break;
			}
			++copIndex;
			copDirections += 490;
			if (copIndex >= MAX_COPS)
				goto done_detection;
		}
		visible = 1;
		if (copDirections[1] >= copSightData.surroundViewDistance)
		{
			candidateCar = (CAR_DATA *)copDirections[486];
			dx = car_data[0].where.t[0] - candidateCar->where.t[0];
			dz = car_data[0].where.t[2] - candidateCar->where.t[2];
			frontViewAngle = copSightData.frontViewAngle;
			difference = ratan2(dx, dz) - *copDirections;
			visible = 0;
			if (difference <= -frontViewAngle || difference >= frontViewAngle)
				goto visibility_done;
			segLength = SquareRoot0(dx * dx + dz * dz);
			if (segLength >= copSightData.frontViewDistance)
				goto visibility_done;
			visible = 1;
		}
	visibility_done:
		if (visible)
		{
		spotted_cop:
			spotted = 1;
			CopsCanSeePlayer = 1;
		}
	}
done_detection:
	if (spotted == 1)
	{
		OutOfSightCount = 0;
	}
	else if (OutOfSightCount < 256)
	{
		++OutOfSightCount;
	}
	else if (OutOfSightCount == 256)
	{
		player_position_known = -1;
		OutOfSightCount = 257;
		if (FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
			PlaySpeech(&gSpeechQueue, 8);
	}
	else
	{
		player_position_known = 0;
	}
	if (player_position_known <= 0 && (void *)cop_data < (void *)&x)
	{
		scanCop = cop_data;
		do
		{
			hiddenTimers = (int *)((unsigned char *)scanCop + 0x44);
			if (hiddenTimers[466])
			{
				hiddenCar = (CAR_DATA *)hiddenTimers[472];
				pos.vx = hiddenCar->location.vx;
				pos.vz = hiddenCar->location.vz;
				if (hiddenTimers[-10] < 5 && hiddenTimers[469] == 0
					&& !newPositionVisible(&pos, CopWorkMem, ccx, ccz))
				{
					hiddenTime = *hiddenTimers + 1;
					*hiddenTimers = hiddenTime;
					if (hiddenTime >= 51)
					{
						*hiddenTimers = 0;
						felonyDelay = CivRecord(hiddenCar->id);
						if (HIBYTE(felonyDelay->current) == 4)
							felonyDelay->current = (short)((felonyDelay->current & 0xFF) | (2 << 8));
					}
				}
			}
			++scanCop;
		}
		while (scanCop < (COP *)&x);
	}
}

// [0x63AA8] [D]
int RoomForMoreCops(void)
{
	return num_active_cops < MAX_COPS;
}

// [0x63AB4] [D]
void RemoveCop(COP *cop)
{
	int oldCopCount = num_active_cops;

	civilian_ai_data[cop->pCarData->id - 1].IsCopCar = 0;
	cop->active = 0;
	num_active_cops = oldCopCount - 1;
	if (oldCopCount == 1 && OutOfSightCount < 256)
		OutOfSightCount = 256;
}

// [0x63B14] [D]
int GetCopCarSlot(void)
{
	COP *cop;
	int i;

	cop = cop_data;
	for (i = 0; i < MAX_COPS; i++)
	{
		if (!cop->active)
		{
			ClearMem(cop, 1960);
			return i;
		}
		++cop;
	}
	return -1;
}

// [0x63B74] [D]
COP *AllocateCopCar(CIV_STATE *ai, CAR_DATA *car)
{
	COP *cop;
	COP *scanCop;
	int i;
	short copIndex;

	cop = 0;
	scanCop = cop_data;
	for (i = 0; i < MAX_COPS; i++)
	{
		if (!scanCop->active)
		{
			ClearMem(scanCop, 0x7A8);
			copIndex = (short)i;
			goto found_slot;
		}
		++scanCop;
	}
	copIndex = -1;
found_slot:
	if (copIndex != -1)
	{
		cop = &cop_data[copIndex];
		ai->IsCopCar = (char)(copIndex + 1);
		InitCopState(car, cop);
		cop_respawn_timer = 0;
		++num_active_cops;
	}
	return cop;
}

// [0x63C60] [D]
void InitCops(void)
{
	COP *cop;
	int n;
	int *p_routeInMemory;
	short *trigger;
	int i;
	int j;
	FELONY_DELAY *delay;
	FELONY_VALUE *value;

	cop = cop_data;
	FelonyIncreaseTime = 31;
	FelonyDecreaseTime = 31;
	LastHeading = -1;
	num_active_cops = 0;
	FelonyRating = 0;
	FelonyIncreaseTimer = 0;
	FelonyDecreaseTimer = 0;
	cop_respawn_timer = 0;
	CopsCanSeePlayer = 0;
	CopsAllowed = ReplayMode != 3 && ReplayMode != 6;
	n = 0;
	p_routeInMemory = &cop_data[0].routeInMemory;
	CarTail.vx = 0;
	CarTail.vy = 0;
	CarTail.vz = 0;
	player_position_known = 0;
	OutOfSightCount = 257;
	last_known_x = 0x7FFFFFFF;
	last_known_z = 0x7FFFFFFF;
	last_carx = 0;
	last_carz = 0;
	OverlayOccupancyGrid[0] = 0;
	do
	{
		cop->id = n++;
		*(p_routeInMemory - 1) = 0;
		*p_routeInMemory = 0;
		p_routeInMemory += 0x1EA;
		++cop;
	}
	while (n < MAX_COPS);
	valid_target_position = 0;
	trigger = gCopData.trigger;
	for (i = 0; i < MAX_COPS; i++)
		*trigger++ = (short)(i * 819);
	*trigger = 0x7FFF;
	max_active_cops = 1;
	copSightData.surroundViewDistance = 4000;
	copSightData.frontViewDistance = 12500;
	copSightData.frontViewAngle = 512;
	for (j = 0; j < 11; j++)
	{
		felonyData.occurrenceDelay[j].current = 0;
		felonyData.occurrenceDelay[j].maximum = initialOccurrenceDelay[j];
	}
	delay = felonyData.reoccurrenceDelay;
	for (j = 0; j < 11; j++)
	{
		delay[j].current = 0;
		delay[j].maximum = initialReccurrenceDelay[j];
	}
	value = initialFelonyValue;
	for (j = 0; j < 11; j++)
		felonyData.value[j] = *value++;
}

// [0x63E54] [D]
int AddCopCar(COP *cop, CIV_STATE *ai)
{
	int copX, copZ, carX, carZ;
	int dz, adx, adz, distance;
	CAR_DATA *cp;
	int result;
	unsigned int angleDiff;
	int copSpeed, carSpeed, steps;
	int copDirectionIndex, carDirectionIndex;
	int carStepXFull, carStepZFull, copStepX, copStepZ, carStepX, carStepZ;
	int predictedCopX, separationX, separationZ, predictedDistance;

	copX = cop->location.vx;
	copZ = cop->location.vz;
	cp = &car_data[ai->id + 1];
	carX = cp->location.vx;
	carZ = cp->location.vz;
	dz = carZ - copZ;
	adx = carX - copX;
	if (adx < 0)
		adx = -adx;
	adz = dz;
	if (adz < 0)
		adz = -adz;
	distance = (adz >= adx) ? adz + adx / 2 : adx + adz / 2;
	result = 0;
	if (distance < 15000)
	{
		if (!ai->IsCopCar)
			return 1;
		result = 1;
		// NOTE: the IDA expression (&unk_C4690)[490*n] + 486 is COP.dying.
		if (unk_C4690[490 * ai->IsCopCar + 486] == 1)
			return result;
		angleDiff = ((ratan2(carX - copX, dz) & 0xFFF) - cop->direction + 2048) & 0xFFF;
		if (angleDiff < 0x800)
		{
			result = 0;
			if ((2048 - (int)angleDiff) >= 1024)
				return result;
		}
		else
		{
			result = 0;
			if ((int)angleDiff - 2048 >= 1024)
				return result;
		}
		copSpeed = cop->speed;
		carSpeed = cp->speed;
		steps = 0;
		if (copSpeed)
		{
			if (copSpeed == -1 && distance == 0x80000000)
				_break(6, 0);
			steps = distance / copSpeed;
		}
		copDirectionIndex = 2 * (cop->direction & 0xFFF);
		carDirectionIndex = 2 * (cp->direction & 0xFFF);
		carStepXFull = carSpeed * rcossin_tbl[carDirectionIndex];
		carStepZFull = carSpeed * rcossin_tbl[carDirectionIndex + 1];
		if (steps >= 4)
		{
			steps /= 4;
			copStepZ = (copSpeed * rcossin_tbl[copDirectionIndex + 1]) >> 10;
			copStepX = (copSpeed * rcossin_tbl[copDirectionIndex]) >> 10;
			carStepX = carStepXFull >> 10;
			carStepZ = carStepZFull >> 10;
		}
		else
		{
			copStepZ = (copSpeed * rcossin_tbl[copDirectionIndex + 1]) >> 12;
			copStepX = (copSpeed * rcossin_tbl[copDirectionIndex]) >> 12;
			carStepX = carStepXFull >> 12;
			carStepZ = carStepZFull >> 12;
		}
		if (steps >= 21)
			steps = 20;
		result = 0;
		if (steps)
		{
			predictedCopX = copX + copStepX;
			while (1)
			{
				copZ += copStepZ;
				carX += carStepX;
				separationX = predictedCopX - carX;
				carZ += carStepZ;
				if (separationX < 0)
					separationX = -separationX;
				separationZ = copZ - carZ;
				if (separationZ < 0)
					separationZ = -separationZ;
				predictedDistance = (separationZ < separationX)
					? separationX + separationZ / 2 : separationZ + separationX / 2;
				--steps;
				if (predictedDistance < 1200)
					break;
				predictedCopX += copStepX;
				if (!steps)
					return 0;
			}
			cop->speedUpTimer = 10;
			return 1;
		}
	}
	return result;
}

// [0x641C0] [D]
int ControlCopTargetting(COP *cop)
{
	XYPAIR *junction;
	int junctionX, junctionZ, copX, copZ;
	int adx, adz, junctionDistance;
	int playerDx, playerDz, playerDistance;
	COP *otherCop;
	int activeCount, targetingCount, copIndex;
	int *junctionTargetFlags;
	int result;

	if (player_next_junction == -1)
		goto disable;
	junction = &((XYPAIR *)JunctionPositions)[player_next_junction];
	junctionX = junction->x;
	junctionZ = -junction->y;
	copX = cop->location.vx;
	adx = junctionX - copX;
	if (adx < 0)
		adx = -adx;
	copZ = cop->location.vz;
	adz = junctionZ - copZ;
	if (adz < 0)
		adz = -adz;
	junctionDistance = (adz >= adx) ? adz + adx / 2 : adx + adz / 2;
	if (junctionDistance > 40499)
		goto disable;
	copX = cop->location.vx;
	playerDx = car_data[0].location.vx - copX;
	if (playerDx < 0)
		playerDx = -playerDx;
	copZ = cop->location.vz;
	playerDz = car_data[0].location.vz - copZ;
	if (playerDz < 0)
		playerDz = -playerDz;
	playerDistance = (playerDz >= playerDx) ? playerDz + playerDx / 2 : playerDx + playerDz / 2;
	if (playerDistance < 27001)
		goto disable;
	otherCop = cop_data;
	activeCount = 0;
	targetingCount = 0;
	copIndex = 0;
	junctionTargetFlags = &cop_data[0].field_79c;
	do
	{
		if (junctionTargetFlags[-1])
		{
			++activeCount;
			if (otherCop->id != cop->id && *junctionTargetFlags)
				++targetingCount;
		}
		++copIndex;
		junctionTargetFlags += 490;
		++otherCop;
	}
	while (copIndex < MAX_COPS);
	result = 1;
	if (targetingCount >= activeCount >> 1)
	{
	disable:
		cop->field_79c = 0;
		return 0;
	}
	cop->targetPosX = junctionX;
	cop->targetPosZ = junctionZ;
	cop->field_79c = 1;
	return result;
}

// [0x64360] [D]
void ControlGridGeneration(COP *cop, int *dvx, int *dvz, int targetPlayer)
{
	int *roadInfo;
	int playerCellCost;
	int targetCellX, targetCellZ;
	int copMapX, copMapZ;
	int cellX, cellZ;

	cellX = (car_data[0].location.vx + RoadMapUnitXMid) / 1500 / 60;
	cellZ = (RoadMapUnitZMid + 750 - car_data[0].location.vz) / 1500 / 60;
	roadInfo = RoadMapInfoRegions[(2 * (regions_down - cellZ) & 2) | (cellX & 1)]
		+ 60 * ((RoadMapUnitZMid + 750 - car_data[0].location.vz) / 1500 % 60)
		+ (car_data[0].location.vx + RoadMapUnitXMid) / 1500 % 60;
	playerCellCost = roadCostValues[((roadInfo[1] & 0x3C00) >> 9) | roadInfo[1] & 1];
	cop->targetPosX = last_known_x;
	cop->targetPosZ = last_known_z;
	if (targetPlayer)
	{
		cop->targetPosX = car_data[0].location.vx;
		cop->targetPosZ = car_data[0].location.vz;
	}
	else
	{
		if (player_position_known > 0 && (!valid_target_position || playerCellCost != 4096))
		{
			last_known_x = car_data[0].location.vx;
			last_known_z = car_data[0].location.vz;
			cop->targetPosX = last_known_x;
			cop->targetPosZ = last_known_z;
			valid_target_position = 1;
		}
		ControlCopTargetting(cop);
	}
	targetCellZ = RoadMapUnitZMid + 750 - cop->targetPosZ;
	targetCellX = (cop->targetPosX + RoadMapUnitXMid) / 1500;
	cop->targetX = targetCellX;
	targetCellZ /= 1500;
	cop->targetZ = targetCellZ;
	copMapX = cop->location.vx + RoadMapUnitXMid;
	copMapZ = RoadMapUnitZMid + 750 - cop->location.vz;
	last_carx = targetCellX;
	last_carz = targetCellZ;
	GenerateOccupancyGrid(targetCellX, targetCellZ, cop);
	*dvx = targetCellX - copMapX / 1500;
	*dvz = targetCellZ - copMapZ / 1500;
}

// [0x6466C] [D]
void CalculateRoadRouteToPlayer(COP *cop)
{
	CIV_STATE *ai;
	int slot;
	unsigned char *copFlag;
	unsigned char *closeSlot;
	int recalc;
	int currentNode, targetPosX, targetPosZ, adx, adz, targetDistance;
	int oldRouteCount, oldCurrentNode, originalNodes, currentNode2, skipCount;
	COP_ROUTE_ENTRY *routeEntry, *nextEntry, *lastKeptEntry;
	int keepCopy, remainingSteps, nodeOffset, dx, dz, offset;
	int newRouteCount, dvx, dvz;

	ai = civilian_ai_data;
	slot = 0;
	copFlag = &civilian_ai_data[0].IsCopCar;
	closeCopCarCount = 0;
	do
	{
		if (copFlag[-4] && copFlag[0] != cop->id + 1 && AddCopCar(cop, ai))
		{
			closeSlot = &closeCopCarSlots[closeCopCarCount++];
			*closeSlot = (unsigned char)slot;
		}
		++slot;
		copFlag += 80;
		++ai;
	}
	while (slot < 22);
	recalc = 0;
	if (!cop->routeInMemory)
		goto do_recalc;
	currentNode = cop->current_node;
	if (currentNode != cop->first_node && (currentNode >= 2 || closeCopCarCount))
		goto do_recalc;
	if (!cop->field_79c)
	{
		targetPosX = cop->targetPosX;
		adx = targetPosX - car_data[0].location.vx;
		if (adx < 0)
			adx = -adx;
		targetPosZ = cop->targetPosZ;
		adz = targetPosZ - car_data[0].location.vz;
		if (adz < 0)
			adz = -adz;
		targetDistance = (adz >= adx) ? adz + adx / 2 : adx + adz / 2;
		if (targetDistance >= 3001)
		{
		do_recalc:
			recalc = 1;
		}
	}
	if (!recalc)
		return;
	ControlGridGeneration(cop, &dvx, &dvz, 0);
	oldRouteCount = cop->num_route_entries;
	oldCurrentNode = cop->current_node;
	num_route_entries = 0;
	if (oldRouteCount - 2 < oldCurrentNode)
		cop->routeInMemory = 0;
	originalNodes = 0;
	if (cop->routeInMemory)
	{
		currentNode2 = cop->current_node;
		num_nodes_to_copy = 0;
		skipCount = currentNode2 - 2;
		cop->current_node = currentNode2 - 1;
		routeEntry = cop->route_entries;
		if (currentNode2 != 1)
		{
			do
			{
				routeEntry = routeEntry->next;
				--skipCount;
			}
			while (skipCount != -1);
		}
		if (routeEntry)
		{
			do
			{
				++num_nodes_to_copy;
				nextEntry = routeEntry->next;
				keepCopy = originalNodes < 2;
				if (!routeEntry->inserted_node)
					keepCopy = ++originalNodes < 2;
				routeEntry = routeEntry->next;
			}
			while ((keepCopy || (nextEntry && nextEntry->inserted_node)) && nextEntry);
		}
		if (num_nodes_to_copy >= cop->num_route_entries - cop->current_node)
			cop->routeInMemory = 0;
		if (cop->routeInMemory)
		{
			remainingSteps = cop->current_node + num_nodes_to_copy - 1;
			lastKeptEntry = cop->route_entries;
			if (cop->current_node + num_nodes_to_copy == 0)
				goto from_last_kept;
			while (1)
			{
				--remainingSteps;
				if (!lastKeptEntry->next)
					break;
				lastKeptEntry = lastKeptEntry->next;
				if (remainingSteps == -1)
					goto from_last_kept;
			}
		}
	}
	offset = ((32 - dvz) << 6) + 32 - dvx;
	goto search;
from_last_kept:
	nodeOffset = ((unsigned char *)lastKeptEntry->offset - routeSearchNodes) >> 2;
	dx = nodeOffset % 64 - (last_carx - cop->last_carx + 32);
	dz = nodeOffset / 64 - (last_carz - cop->last_carz + 32);
	offset = nodeOffset % 64 - (last_carx - cop->last_carx)
		+ ((nodeOffset / 64 - (last_carz - cop->last_carz)) << 6);
search:
	if (GetRouteAStar(cop, dx, dz, offset) && (newRouteCount = num_route_entries, num_route_entries >= 2))
	{
		cop->recalcTimer = 60;
		cop->current_node = 1;
		cop->first_node = 1;
		cop->num_route_entries = newRouteCount;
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
void ControlCops(void)
{
	int numCops;
	short *pTrigger;
	int v3;
	int copRespawnTime;
	int maxDist, furthest;
	COP *cop;
	int count, dist;

	if (!CopsAllowed)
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
	pTrigger = &gCopData.trigger[1];
	if (FelonyRating >= gCopData.trigger[0])
	{
		do
			++numCops;
		while (FelonyRating >= *pTrigger++);
	}
	v3 = gMinimumCops;
	if (numCops < gMinimumCops || (v3 = max_active_cops, max_active_cops < numCops))
		numCops = v3;
	if (num_active_cops >= numCops)
	{
		cop_respawn_timer = 0;
		if (numCops >= num_active_cops)
		{
			gCopData.cutOffDistance = 0x7FFFFFFF;
		}
		else
		{
			maxDist = 0x7FFFFFFF;
			do
			{
				furthest = 0;
				cop = cop_data;
				count = 0;
				if ((void *)cop_data < (void *)&x)
				{
					do
					{
						dist = cop->DistanceToPlayer;
						if (dist < maxDist)
						{
							++count;
							if (furthest < dist)
								furthest = cop->DistanceToPlayer;
						}
						++cop;
					}
					while ((void *)cop < (void *)&x);
				}
				maxDist = furthest;
			}
			while (numCops < count);
			gCopData.cutOffDistance = furthest;
		}
	}
	else
	{
		++cop_respawn_timer;
		copRespawnTime = (Roadblock.status == 2) ? Roadblock.copRespawnTime : gCopRespawnTime;
		if (((copRespawnTime * (4096 - ((FelonyRating * gCopData.autoRespawnScaleLimit) >> 12))) >> 12) < cop_respawn_timer)
			RequestCopCar = 1;
	}
	if (OverlayOccupancyGrid[0])
		DisplayOccupancyGrid();
}

// [0x64C90] [D]
int GetDistanceAlongRoute(COP *cop)
{
	int copX, copZ;
	int skipCount;
	COP_ROUTE_ENTRY *routeEntry, *nextEntry;
	int startX, startZ, dx, endZ, adx, dz, adz, swap;
	int segmentLength, nodeIndex;

	copX = cop->location.vx;
	copZ = cop->location.vz;
	if (!cop->routeInMemory)
		return 0;
	skipCount = cop->current_node - 1;
	routeEntry = cop->route_entries;
	if (cop->current_node)
	{
		do
		{
			routeEntry = routeEntry->next;
			--skipCount;
		}
		while (skipCount != -1);
	}
	nextEntry = routeEntry->next;
	if (!nextEntry)
	{
		cop->routeInMemory = 0;
		return 0;
	}
	while (1)
	{
		startX = routeEntry->x;
		startZ = routeEntry->z;
		dx = nextEntry->x - startX;
		endZ = nextEntry->z;
		adx = dx;
		dz = endZ - startZ;
		if (dx < 0)
			adx = -dx;
		adz = dz;
		if (dz < 0)
			adz = -dz;
		swap = adx;
		if (adx < adz)
		{
			adx = adz;
			adz = swap;
		}
		segmentLength = adx + ((13 * adz) >> 5);
		if (segmentLength > 0
			&& ((copX - startX) * dx + (copZ - startZ) * dz) / segmentLength < segmentLength)
			break;
		nodeIndex = cop->current_node;
		if (cop->num_route_entries - 3 >= nodeIndex)
		{
			routeEntry = nextEntry;
			cop->current_node = nodeIndex + 1;
			nextEntry = nextEntry->next;
			if (nextEntry)
				continue;
		}
		cop->routeInMemory = 0;
		return 0;
	}
	cop->route = routeEntry;
	return ((copX - startX) * dx + (copZ - startZ) * dz) / segmentLength;
}

// [0x64DEC] [D]
void FindPointOnPath(COP *cop, int distance, VECTOR *target)
{
	COP_ROUTE_ENTRY *routeEntry, *nextEntry;
	int startX, startZ, dx, endZ, adx, dz, adz, swap;
	int segmentLength, absTailX, absTailZ, swapTail;
	int offsetProduct, product, xOffset, interpolatedX, zOffset;
	int straight, routeDirection;

	routeEntry = cop->route;
	if (!routeEntry)
	{
		cop->routeInMemory = 0;
		return;
	}
	nextEntry = routeEntry->next;
	if (nextEntry)
	{
		while (1)
		{
			startX = routeEntry->x;
			startZ = routeEntry->z;
			dx = nextEntry->x - startX;
			endZ = nextEntry->z;
			adx = dx;
			dz = endZ - startZ;
			if (dx < 0)
				adx = -dx;
			adz = dz;
			if (dz < 0)
				adz = -dz;
			swap = adx;
			if (adx < adz)
			{
				adx = adz;
				adz = swap;
			}
			segmentLength = adx + ((13 * adz) >> 5);
			if (distance < segmentLength)
				break;
			routeEntry = nextEntry;
			nextEntry = nextEntry->next;
			distance -= segmentLength;
			if (!nextEntry)
				goto last_segment;
		}
	}
	else
	{
	last_segment:
		startX = routeEntry->x;
		startZ = routeEntry->z;
		dx = CarTail.vx - startX;
		absTailX = dx;
		dz = CarTail.vz - startZ;
		if (dx < 0)
			absTailX = -dx;
		absTailZ = dz;
		if (dz < 0)
			absTailZ = -dz;
		swapTail = absTailX;
		if (absTailX < absTailZ)
		{
			absTailX = absTailZ;
			absTailZ = swapTail;
		}
		segmentLength = absTailX + ((13 * absTailZ) >> 5);
	}
	offsetProduct = dx * distance;
	if (distance < 0)
	{
		distance = 0;
		offsetProduct = 0;
	}
	product = offsetProduct;
	xOffset = offsetProduct / segmentLength;
	if (segmentLength == -1 && product == 0x80000000)
		_break(6, 0);
	interpolatedX = xOffset;
	zOffset = dz * distance / segmentLength;
	if (segmentLength == -1 && dz * distance == 0x80000000)
		_break(6, 0);
	straight = 0;
	target->vx = startX + interpolatedX;
	target->vz = startZ + zOffset;
	if (routeEntry && nextEntry)
	{
		routeDirection = routeEntry->direction;
		if (routeDirection == nextEntry->direction && nextEntry->next)
			straight = routeDirection == nextEntry->next->direction;
	}
	pathStraight = straight;
}

// [0x64FE0] [D]
void ControlCopDetectModes(CIV_STATE *ai)
{
	COP *cop;
	CAR_DATA *cp;
	int direction;
	int dvx, dvz;

	if (FelonyRating >= FELONY_PURSUIT_MIN_VALUE && player_position_known > 0)
		ai->ctrlState = CIVSTATE_PURSUIT;
	if (ai->ctrlState != CIVSTATE_PURSUIT)
	{
		cop = &cop_data[ai->IsCopCar - 1];
		cp = &car_data[ai->id + 1];
		cop->location.vx = cp->location.vx;
		cop->location.vz = cp->location.vz;
		cop->speed = cp->speed;
		direction = cp->direction;
		cop->justPinged = 0;
		cop->direction = direction;
		if (CameraCnt % 4 == ai->IsCopCar - 1)
			ControlGridGeneration(cop, &dvx, &dvz, 1);
	}
}

// [0x65424] [D]
// NOTE: long routine; the many dead register temporaries of the IDA dump were
// removed while keeping the state machine, thresholds and table lookups.
void CopState_PURSUIT(CIV_STATE *ai)
{
	COP *cop;
	CAR_DATA *copCar;
	int damage, oldCopCount, wheelSpeed, copX, copZ;
	int copVelX, copVelZ, carForwardX, carForwardY, carForwardZ;
	int targetValid, relVelX, relVelZ;
	int costX, costZ, recoverSpeed, lastStrategy, previousDesiredSpeed;
	int recoveryStrategy, cost, closePursuit, recoveryTime;
	int relDirX, relDirZ, dirXSquared, projectionNumerator, projectionDenominator;
	int projection, tailDistance, predictFrames, tailX, tailZ;
	int playerX, playerZ, playerMapZ, distanceAlongRoute, targetForwardDistance;
	int historyY, historyZ, historyPad, timeInWater;
	int forwardSpeed, lateralOffset, longitudinalOffset, maneuver;
	int turnForClosePursuit = 0;			// NOTE: unassigned on some paths in the original
	int driveFlag, cornerSpeed;
	int *speedTable, speedScale, puppySpeed, steerAngle, speedUpTime;
	int nextSpeedUpTime, blendDesiredSpeed, playerMinSpeed;
	int maxPowerBase, speedDiff, maxPower, thrust;
	int currentSpeed, steerDiff, steerStep, newWheelAngle, frame, recalcTime;
	VECTOR target;
	int adjustedLongitudinal, steeringLateral, travelDirection;

	cop = &cop_data[ai->IsCopCar - 1];
	copCar = cop->pCarData;
	if (!CopsAllowed)
	{
		copCar->thrust = 0;
		return;
	}
	damage = copCar->totalDamage;
	cop->totalDamage = damage;
	if (damage >= 18001 && !gCopData.immortal)
	{
		cop->dying = 1;
		copCar->thrust = 0;
		if (!ai->field_0d)
			ai->field_0d = 1;
		civilian_ai_data[copCar->id - 1].IsCopCar = 0;
		oldCopCount = num_active_cops;
		cop->active = 0;
		num_active_cops = oldCopCount - 1;
		if (oldCopCount == 1 && OutOfSightCount < 256)
			OutOfSightCount = 256;
		ai->ctrlState = 2;
		ai->wrecked = 1;
		return;
	}
	cop->dying = 0;
	cop->location.vx = copCar->location.vx;
	cop->location.vz = copCar->location.vz;
	cop->speed = copCar->speed;
	cop->direction = copCar->direction;
	wheelSpeed = copCar->wheel_speed;
	copX = copCar->location.vx;
	copZ = copCar->location.vz;
	copVelX = copCar->st[7];
	copVelZ = copCar->st[9];
	carForwardX = copCar->where.m[0][0];
	carForwardY = copCar->where.m[1][0];
	carForwardZ = copCar->where.m[2][0];
	targetValid = 0;
	pathStraight = 0;
	travelDirection = (wheelSpeed + 2048) >> 12;
	relVelX = car_data[0].st[7] - copVelX;
	relVelZ = car_data[0].st[9] - copVelZ;
	if (copCar->speed < 5 && cop->desiredSpeed)
		++cop->stuckTimer;
	else
		cop->stuckTimer = 0;
	costX = copX;
	costZ = copZ;
	if (cop->stuckTimer >= 11)
	{
		if (!cop->recoveryTimer)
		{
			recoverSpeed = -300;
			lastStrategy = cop->lastRecoverStrategy;
			cop->recoveryTimer = 22;
			previousDesiredSpeed = cop->desiredSpeed;
			cop->lastRecoverStrategy = lastStrategy + 1;
			if (previousDesiredSpeed < 0)
				recoverSpeed = 300;
			recoveryStrategy = cop->lastRecoverStrategy;
			cop->desiredSpeed = recoverSpeed;
			cop->stuckTimer = 0;
			cop->desiredSteerAngle = (((5 * recoveryStrategy) & 6) - 3) << 7;
			costX = copX;
			costZ = copZ;
		}
	}
	cost = FindCost(costX, costZ, relVelX, relVelZ);
	closePursuit = (cost < 2000 || (!cop->routeInMemory && cost < 8400));
	recoveryTime = cop->recoveryTimer;
	cop->close_pursuit = closePursuit;
	if (recoveryTime <= 0)
	{
		if (cost >= 12000)
		{
			CarTail.vx = car_data[0].location.vx;
			CarTail.vz = car_data[0].location.vz;
		}
		else
		{
			relDirX = (relVelX + 2048) >> 12;
			relDirZ = (relVelZ + 2048) >> 12;
			dirXSquared = relDirX * relDirX;
			projectionNumerator = (copX - car_data[0].location.vx) * relDirX
				- (car_data[0].location.vz - copZ) * relDirZ;
			projectionDenominator = dirXSquared + relDirZ * relDirZ + 1;
			projection = projectionNumerator / projectionDenominator;
			if (projectionDenominator == -1 && projectionNumerator == 0x80000000)
				_break(6, 0);
			tailDistance = projectionNumerator / projectionDenominator;
			if (!gBatterPlayer)
			{
				tailDistance = (3 * projection) >> 2;
				if (3 * projection < 0)
					tailDistance = (3 * projection + 3) >> 2;
			}
			if (tailDistance < 0)
				predictFrames = 0;
			else
			{
				predictFrames = 60;
				if (tailDistance < 61)
					predictFrames = tailDistance;
			}
			tailX = car_data[0].location.vx + ((car_data[0].st[7] * predictFrames + 2048) >> 12);
			CarTail.vx = tailX;
			tailZ = car_data[0].location.vz + ((car_data[0].st[9] * predictFrames + 2048) >> 12);
			CarTail.vz = tailZ;
			if (gBatterPlayer)
			{
				CarTail.vx = tailX + car_data[0].where.m[0][0] / 32;
				CarTail.vz = tailZ + car_data[0].where.m[2][0] / 32;
			}
			else
			{
				CarTail.vx = tailX - car_data[0].where.m[0][2] / 16;
				CarTail.vz = tailZ - car_data[0].where.m[2][2] / 16;
			}
		}
		if (cop->close_pursuit)
		{
			target.vx = CarTail.vx;
			target.vz = CarTail.vz;
			cop->routeInMemory = 0;
			playerX = car_data[0].location.vx;
			playerZ = car_data[0].location.vz;
			cop->targetPosX = playerX;
			cop->targetPosZ = playerZ;
			playerMapZ = RoadMapUnitZMid + 750 - playerZ;
			targetValid = 1;
			cop->targetX = (playerX + RoadMapUnitXMid) / 1500;
			cop->targetZ = playerMapZ / 1500;
		}
		else if (cop->routeInMemory)
		{
			distanceAlongRoute = GetDistanceAlongRoute(cop);
			FindPointOnPath(cop, distanceAlongRoute, &target);
			targetForwardDistance = ((target.vx - copX) * carForwardX + (target.vz - copZ) * carForwardZ) >> 12;
			if (targetForwardDistance < 0)
				targetForwardDistance = -targetForwardDistance;
			if (targetForwardDistance < 3401)
			{
				if (cop->routeInMemory)
				{
					targetValid = 1;
					FindPointOnPath(cop, distanceAlongRoute + 10 * copCar->speed + 1000, &target);
				}
			}
			else
			{
				cop->routeInMemory = 0;
			}
		}
	}
	else
	{
		cop->recoveryTimer = recoveryTime - 1;
	}
	if (!targetValid)
		target = CarTail;
	target.vx = (2 * cop->targetHistory[0].vx - cop->targetHistory[1].vx + target.vx) >> 1;
	target.vz = (2 * cop->targetHistory[0].vz - cop->targetHistory[1].vz + target.vz) >> 1;
	historyY = cop->targetHistory[0].vy;
	historyZ = cop->targetHistory[0].vz;
	historyPad = cop->targetHistory[0].pad;
	cop->targetHistory[1].vx = cop->targetHistory[0].vx;
	cop->targetHistory[1].vy = historyY;
	cop->targetHistory[1].vz = historyZ;
	cop->targetHistory[1].pad = historyPad;
	timeInWater = gTimeInWater;
	cop->targetHistory[0] = target;
	if (!timeInWater)
		targetValid = 0;
	if (targetValid)
	{
		forwardSpeed = (carForwardX * copCar->st[7] + carForwardZ * copCar->st[9] + 2048) >> 12;
		lateralOffset = ((copX - target.vx) * carForwardZ + (target.vz - copZ) * carForwardX) >> 12;
		steeringLateral = lateralOffset;
		longitudinalOffset = (((target.vx - copX) * carForwardX + (target.vz - copZ) * carForwardZ) >> 12)
			- forwardSpeed / 198;
		adjustedLongitudinal = longitudinalOffset;
		if (longitudinalOffset <= 0)
		{
			maneuver = 0;
			if (-2 * longitudinalOffset >= lateralOffset)
			{
				maneuver = 2;
				turnForClosePursuit = forwardSpeed / 198
					- (((target.vx - copX) * carForwardX + (target.vz - copZ) * carForwardZ) >> 12)
					< 4 * lateralOffset;
			}
		}
		else
		{
			maneuver = 0;
			if (2 * longitudinalOffset >= lateralOffset)
			{
				maneuver = 3;
				turnForClosePursuit = longitudinalOffset < 4 * lateralOffset;
			}
		}
		if (turnForClosePursuit && cop->close_pursuit)
			maneuver = 1;
		adjustedLongitudinal += forwardSpeed / 198;
		driveFlag = cop->desiredSpeed;
		if (travelDirection > 0)
			driveFlag ^= 1;
		copCar->fourWheelDrive = driveFlag != 0;
		if (maneuver == 1)
		{
			cop->desiredSpeed = -100;
			steerAngle = 284;
			if ((adjustedLongitudinal ^ travelDirection) < 0)
				steerAngle = -284;
		}
		else if (maneuver == 0)
		{
			speedTable = pathStraight ? speed2_10070 : speed1_10069;
			cop->desiredSpeed = speedTable[gDifficulty];
			speedScale = (gCopData.cutOffDistance < cop->DistanceToPlayer)
				? gCopData.cutOffPowerScale : gCopsSpeedScale;
			cop->desiredSpeed = (cop->desiredSpeed
				* (speedScale + ((FelonyRating * gCopData.autoDesiredSpeedScaleLimit) >> 12))) >> 12;
			if (gPuppyDogCop && cop->close_pursuit)
			{
				puppySpeed = car_data[0].speed + 10;
				if (cost < 4001)
					cop->desiredSpeed = puppySpeed;
				else
					cop->desiredSpeed = puppySpeed + (cop->desiredSpeed - puppySpeed) * (cost - 4000) / 4000;
			}
			if (!steeringLateral)
				_break(7, 0);
			if (steeringLateral == -1 && (adjustedLongitudinal << 9) == 0x80000000)
				_break(6, 0);
			cop->desiredSteerAngle = (adjustedLongitudinal << 9) / steeringLateral;
			copCar->fourWheelDrive = 1;
			goto after_steer;
		}
		else
		{
			cornerSpeed = 110;
			if (gBatterPlayer && cop->close_pursuit && cop->desiredSpeed < 0)
				cornerSpeed = -110;
			cop->desiredSpeed = cornerSpeed;
			steerAngle = 512;
			if ((adjustedLongitudinal ^ travelDirection) < 0)
				steerAngle = -512;
		}
		cop->desiredSteerAngle = steerAngle;
		copCar->fourWheelDrive = 1;
	}
	else
	{
		if (cop->recoveryTimer <= 0)
		{
			cop->desiredSpeed = 0;
			cop->desiredSteerAngle = 0;
		}
	}
after_steer:
	speedUpTime = cop->speedUpTimer;
	nextSpeedUpTime = speedUpTime - 1;
	if (speedUpTime)
		cop->speedUpTimer = nextSpeedUpTime;
	if (cost < 4096)
	{
		blendDesiredSpeed = cop->desiredSpeed;
		if (blendDesiredSpeed > 0 && !gBatterPlayer)
		{
			playerMinSpeed = car_data[0].speed - 20;
			if (playerMinSpeed < 20)
				playerMinSpeed = 20;
			cop->desiredSpeed = (cost * blendDesiredSpeed + (4096 - cost) * playerMinSpeed + 2048) >> 12;
		}
	}
	maxPowerBase = (gDifficulty + 8) << 10;
	speedDiff = cop->desiredSpeed - travelDirection;
	if (pathStraight)
		maxPowerBase += (gDifficulty + 4) << 10;
	maxPower = (maxPowerBase * (gCopsPowerScale + ((FelonyRating * gCopData.autoMaxPowerScaleLimit) >> 12))) >> 12;
	if (speedDiff < -50)
	{
		copCar->thrust = -maxPower;
	}
	else if (speedDiff < 51)
	{
		copCar->thrust = speedDiff * maxPower / 50;
	}
	else
	{
		copCar->thrust = maxPower;
	}
	currentSpeed = copCar->speed;
	if (currentSpeed < 48)
		copCar->thrust = (copCar->thrust * (currentSpeed + 80)) >> 7;
	if (copCar->fourWheelDrive == 1)
		copCar->thrust >>= 1;
	steerDiff = cop->desiredSteerAngle - copCar->wheel_angle;
	steerStep = -200;
	if (steerDiff >= -200)
	{
		steerStep = 200;
		if (steerDiff < 201)
			steerStep = cop->desiredSteerAngle - copCar->wheel_angle;
	}
	newWheelAngle = copCar->wheel_angle + steerStep;
	frame = CameraCnt;
	copCar->wheel_angle = newWheelAngle;
	recalcTime = cop->recalcTimer - 1;
	cop->recalcTimer = recalcTime;
	if (frame % 4 == ai->IsCopCar - 1)
	{
		if (recalcTime < 0)
			cop->routeInMemory = 0;
		CalculateRoadRouteToPlayer(cop);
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
int FindCost(int targetX, int targetZ, int relVelX, int relVelZ)
{
	int roundedRelVz;
	int adx, adz;
	int xSmaller;
	int noSwap, swap, ratio;

	roundedRelVz = relVelZ + (relVelZ < 0 ? -1 : 0);
	adx = targetX - (car_data[0].location.vx + relVelX / 256);
	adz = targetZ - (car_data[0].location.vz + relVelZ / 256);
	if (adx < 0)
		adx = -adx;
	xSmaller = adx < adz;
	if (adz < 0)
	{
		adz = car_data[0].location.vz + (roundedRelVz >> 8) - targetZ;
		xSmaller = adx < adz;
	}
	noSwap = !xSmaller;
	swap = adx;
	if (!noSwap)
	{
		adx = adz;
		adz = swap;
	}
	ratio = adz << 6;
	if (!adx)
		return 0;
	if (adx == -1 && ratio == 0x80000000)
		_break(6, 0);
	return adx * octagonalDistanceTable[ratio / adx] / 128;
}
