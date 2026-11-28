#include "driver.h"
/* Driver 1 PSX - cop pathfinding: occupancy grid, A* heap and route expansion.
   IDA folder: GAME\PATHFIND.C, addresses 0x61B9C-0x635B0.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   COP/COP_ROUTE_ENTRY/CIV_STATE/CAR_DATA to a shared PSX type header. */


#define LOBYTE(x)	((unsigned char)((x) & 0xFF))

/* Other-file data (addresses from the IDB). */
extern unsigned char unk_C429B;			/* 0xC429B */
/* NOTE: IDA names the last of the eight neighbour offsets. */


// [0x61B9C] [D]
unsigned short *PopRouteNode(void)
{
	int parentIndex;
	unsigned short *poppedNode;
	unsigned short *resultNode;
	unsigned short nodeCost;
	int childIndex;
	unsigned short *childNode;
	int insertIndex;

	parentIndex = 1;
	poppedNode = (unsigned short *)routeHeapSlot0[0];
	resultNode = (unsigned short *)((&routeHeapSlot0)[routeHeapCount]);
	routeHeapCount--;
	(&routeHeapSlot0)[routeHeapCount + 1] = (unsigned char **)routeHeapSentinel;
	nodeCost = *resultNode;
	while (1)
	{
		childIndex = 2 * parentIndex;
		if (routeHeapSlots[2 * parentIndex] < **(unsigned short **)(&(&routeHeapSlot0)[2 * parentIndex]))
			++childIndex;
		childNode = (unsigned short *)((&routeHeapSlot0)[childIndex]);
		insertIndex = 4 * parentIndex;
		if (*childNode >= nodeCost)
			break;
		(&routeHeapSlot0)[insertIndex] = (unsigned char **)childNode;
		parentIndex = childIndex;
	}
	(&routeHeapSlot0)[insertIndex] = (unsigned char **)resultNode;
	poppedNode[2] = 0xFFFF;
	return poppedNode;
}

// [0x61C58] [D]
int CopyRun(int targetX, int targetZ)
{
	int v2, v4, v5, v6, v7, v8, v9, v10;
	int v12, v15, v17, v20, v22, v26, v28, v30, result;
	unsigned char *v3, *v18;
	int *v14, *v16, *v19, *v21, *v27, *v29;
	char regionParity;

	v2 = targetZ - 32;
	v4 = targetX - 32;
	v3 = routeSearchNodes;
	v5 = v2 / 60;
	v6 = v2 % 60;
	v7 = 60 * v6;
	v8 = v4 / 60;
	v9 = v4 % 60;
	v10 = 0;
	if (v9 + 64 < 60)
	{
		regionParity = v8 & 1;
		result = (2 * (regions_down - v5)) & 2;
		do
		{
			int region = result | regionParity;
			v27 = (int *)v3;
			v29 = RoadMapInfoRegions[region] + v7 + v9;
			for (v28 = 63; v28 != -1; --v28)
			{
				v30 = *v29++;
				*v27++ = ((((v30 >> 25) & 0x1E) | (v30 & 1)) << 24) | 0xFFFF;
			}
			v3 += 256;
			if (v10 + v6 == 59)
			{
				v7 = 0;
				regionParity ^= 2;
			}
			else
			{
				v7 += 60;
			}
			++v10;
			result = regionParity & 2;
		}
		while (v10 < 64);
	}
	else
	{
		v12 = 60 - v9;
		v26 = (2 * (regions_down - v5)) & 2;
		do
		{
			int region = v26 | (v8 & 1);
			if (v12)
			{
				v14 = RoadMapInfoRegions[region] + v7 + v9;
				v16 = (int *)v3;
				v15 = v12 - 1;
				do
				{
					v17 = *v14++;
					--v15;
					*v16++ = ((((v17 >> 25) & 0x1E) | (v17 & 1)) << 24) | 0xFFFF;
				}
				while (v15 != -1);
			}
			v18 = &v3[4 * (60 - v9)];
			if (v9 != -4)
			{
				v19 = RoadMapInfoRegions[region ^ 1] + v7;
				v21 = (int *)v18;
				for (v20 = v9 + 3; v20 != -1; --v20)
				{
					v22 = *v19++;
					*v21++ = ((((v22 >> 25) & 0x1E) | (v22 & 1)) << 24) | 0xFFFF;
				}
			}
			v3 = &v18[4 * v9 + 16];
			v7 += 60;
			if (v10 + v6 == 59)
			{
				v7 = 0;
				region ^= 2;
			}
			result = ++v10 < 64;
			v26 = region & 2;
		}
		while (v10 < 64);
	}
	return result;
}

// [0x61EDC] [D]
void GenerateOccupancyGrid(int targetX, int targetZ, COP *cop)
{
	int i;
	int idx;
	unsigned char *node;

	CopyRun(targetX, targetZ);
	for (i = 0, idx = 16128, node = routeSearchNodes; i < 64; i++, idx += 4, node += 4)
	{
		node[3] = 30;
		routeSearchNodes[idx + 3] = 30;
		node[3] = 30;
	}
	unk_C429B = 30;
	AddOtherCarsToOccupancyGrid(cop);
}

// [A]
// NOTE: helper factored from the repeated node-insertion blocks of
// ExpandRouteNode; no behaviour change, the entry contents are copied verbatim.
static void InsertRouteNode(COP_ROUTE_ENTRY *entries, COP_ROUTE_ENTRY *routeEntry,
	COP_ROUTE_ENTRY *nextEntry, int insertX, int insertZ)
{
	int index = num_route_entries++;
	COP_ROUTE_ENTRY *inserted = &entries[index];
	short value = routeEntry->value;
	short direction = routeEntry->direction;

	inserted->next = routeEntry->next;
	inserted->prev = routeEntry->prev;
	inserted->x = routeEntry->x;
	inserted->z = routeEntry->z;
	inserted->offset = routeEntry->offset;
	inserted->value = value;
	inserted->direction = direction;
	routeEntry->next = inserted;
	inserted->inserted_node = 1;
	inserted->copied = 0;
	inserted->value = 0;
	inserted->next = nextEntry;
	inserted->prev = routeEntry;
	nextEntry->prev = inserted;
	inserted->x = insertX;
	inserted->z = insertZ;
}

// [0x61F5C] [D]
int ExpandRouteNode(COP *cop, int dx, int dz)
{
	int targetPosX, targetPosZ;
	int roundedTargetX, roundedTargetZ;
	int bestCost, bestScore;
	int neighborIndex, neighborOffsetValue;
	int *neighborOffset;
	unsigned char *currentNode, *goalNode, *nextNode, *neighborNode;
	unsigned char *pathNodes[64];
	int nodeIndex;
	int targetWorldX, targetWorldZ;
	int i, entryIndex, insertX, insertZ;
	COP_ROUTE_ENTRY *writeEntry, *routeEntries;
	COP_ROUTE_ENTRY *copyEntry, *scratchEntry;
	COP_ROUTE_ENTRY *routeEntry, *nextEntry, *insertedEntry;
	COP_ROUTE_ENTRY *currentEntry, *prev, *next, *afterNext;
	COP_ROUTE_ENTRY *adjustEntry, *adjustNext, *adjustPrev;
	COP_ROUTE_ENTRY *dedupeNext, *dedupeAfter;
	COP_ROUTE_ENTRY *directionEntry, *directionNext, *nextDirectionEntry;
	int result, directionCode, copiedCount, totalCount;
	int direction, angleDiff;
	int withinAngle;
	int nodeX_, nodeZ_, neighborScore_, pathOffset_;
	int copyIndex_, segmentDx_, segmentDz_, wasCopied_;
	int oldRouteCount1, oldRouteCount2, directionParity_;
	unsigned char *pathNode_;

	targetPosX = cop->targetPosX;
	routeEntries = cop->route_entries;
	roundedTargetX = (targetPosX < 0) ? targetPosX - 750 : targetPosX + 750;
	targetPosZ = cop->targetPosZ;
	roundedTargetZ = (targetPosZ < 0) ? targetPosZ - 750 : targetPosZ + 750;
	bestCost = *(int *)routeGridCenter;
	currentNode = routeGridCenter;
	num_route_entries = 1;
	targetWorldX = 1500 * (roundedTargetX / 1500);
	targetWorldZ = 1500 * (roundedTargetZ / 1500);
	goalNode = &routeGridCenter[256 * dz + 4 * dx];
	pathNodes[4] = routeGridCenter;
	if (goalNode == routeGridCenter)
		goto build_route;
	do
	{
		nextNode = currentNode;
		if (num_route_entries >= 64)
			break;
		bestScore = bestCost;
		neighborIndex = 7;
		neighborOffset = &routeNeighborLastOffset;
		do
		{
			neighborNode = &currentNode[4 * *neighborOffset];
			nodeIndex = ((neighborNode - routeSearchNodes) >> 2);
			nodeX_ = (nodeIndex & 0x3F) - 32;
			nodeZ_ = (nodeIndex >> 6) - 32;
			if (nodeX_ < 0) nodeX_ = 32 - (nodeIndex & 0x3F);
			if (nodeZ_ < 0) nodeZ_ = 32 - (nodeIndex >> 6);
			neighborScore_ = *(int *)neighborNode - 2 * (nodeX_ + nodeZ_);
			if (neighborScore_ < bestScore)
			{
				nextNode = neighborNode;
				bestScore = neighborScore_;
			}
			--neighborIndex;
			--neighborOffset;
		}
		while (neighborIndex >= 0);
		currentNode = nextNode;
		pathNodes[num_route_entries + 4] = nextNode;
		++num_route_entries;
		bestCost = bestScore;
	}
	while (nextNode != goalNode);
	result = 0;
	if (currentNode != goalNode)
		return result;

build_route:
	if (num_route_entries >= 65)
		return 0;
	writeEntry = &routeEntries[num_route_entries - 1];
	if (cop->routeInMemory == 1)
		writeEntry += num_nodes_to_copy;
	result = 0;
	if (num_route_entries + num_nodes_to_copy >= 65)
		return result;
	entryIndex = 0;
	if (num_route_entries > 0)
	{
		do
		{
			pathNode_ = pathNodes[entryIndex + 4];
			pathOffset_ = (unsigned int)((pathNode_ - routeSearchNodes) >> 2);
			writeEntry->x = (pathOffset_ & 0x3F) - 32;
			writeEntry->z = 32 - (pathOffset_ >> 6);
			writeEntry->offset = (ROUTE_SEARCH_NODE_PSX *)pathNode_;
			writeEntry->value = roadCostValues[pathNode_[3]];
			pathNode_[2] = 0xAB;
			writeEntry->next = (entryIndex != 0) ? writeEntry + 1 : 0;
			writeEntry->prev = (entryIndex == num_route_entries - 1) ? 0 : writeEntry - 1;
			writeEntry->copied = 0;
			writeEntry->inserted_node = 0;
			++entryIndex;
			--writeEntry;
		}
		while (entryIndex < num_route_entries);
	}
	copyEntry = routeEntries;
	if (cop->routeInMemory == 1)
	{
		scratchEntry = &routeNodeScratch;
		for (copyIndex_ = 0; copyIndex_ < num_nodes_to_copy; copyIndex_++, scratchEntry++)
		{
			short value = scratchEntry->value;
			short direction = scratchEntry->direction;
			copyEntry->next = scratchEntry->next;
			copyEntry->prev = scratchEntry->prev;
			copyEntry->x = scratchEntry->x;
			copyEntry->z = scratchEntry->z;
			copyEntry->offset = scratchEntry->offset;
			copyEntry->value = value;
			copyEntry->direction = direction;
			copyEntry->prev = (copyIndex_ != 0) ? copyEntry - 1 : 0;
			copyEntry->copied = 1;
			copyEntry->next = copyEntry + 1;
			++copyEntry;
		}
		copyEntry->prev = copyEntry - 1;
		num_route_entries += num_nodes_to_copy;
	}
	routeEntry = (cop->routeInMemory == 1) ? &routeEntries[num_nodes_to_copy] : routeEntries;
	while (routeEntry)
	{
		nextEntry = routeEntry->next;
		if (routeEntry->inserted_node)
			goto advance;
		if (!nextEntry)
		{
			routeEntry->x = 1500 * routeEntry->x + targetWorldX;
			routeEntry->z = 1500 * routeEntry->z + targetWorldZ;
			goto advance;
		}
		segmentDx_ = nextEntry->z - routeEntry->z;
		segmentDz_ = routeEntry->x - nextEntry->x;
		if (segmentDx_ >= 0)
		{
			if (segmentDx_ <= 0)
			{
				directionCode = 2;
				if (segmentDz_ < 0) directionCode = 6;
			}
			else
			{
				directionCode = 5;
				if (segmentDz_ >= 0)
				{
					directionCode = 4;
					if (segmentDz_ > 0) directionCode = 3;
				}
			}
		}
		else
		{
			directionCode = 7;
			if (segmentDz_ >= 0)
				directionCode = segmentDz_ > 0;
		}
		wasCopied_ = routeEntry->copied;
		routeEntry->flags = (char)directionCode;
		if (!wasCopied_)
		{
			routeEntry->x = 1500 * routeEntry->x + targetWorldX;
			routeEntry->z = 1500 * routeEntry->z + targetWorldZ;
		}
		if (routeEntry->value == 9)
			goto advance;
		switch (directionCode)
		{
		case 3:
			if ((routeEntry->offset[-16].roadInfo & 0x1E))
			{
				InsertRouteNode(routeEntries, routeEntry, nextEntry,
					routeEntry->x - 1125, routeEntry->z + 375);
				if (num_route_entries >= 65) return 0;
				goto advance;
			}
			if ((routeEntry->offset[-1].roadInfo & 0x1E))
			{
				InsertRouteNode(routeEntries, routeEntry, nextEntry,
					routeEntry->x - 375, routeEntry->z + 1125);
				if (num_route_entries >= 65) return 0;
			}
			break;
		case 5:
			if ((routeEntry->offset[-16].roadInfo & 0x1E))
			{
				InsertRouteNode(routeEntries, routeEntry, nextEntry,
					routeEntry->x + 1125, routeEntry->z + 375);
				if (num_route_entries >= 65) return 0;
				goto advance;
			}
			if ((routeEntry->offset[1].roadInfo & 0x1E))
			{
				InsertRouteNode(routeEntries, routeEntry, nextEntry,
					routeEntry->x + 375, routeEntry->z + 1125);
				if (num_route_entries >= 65) return 0;
			}
			break;
		case 7:
			if ((routeEntry->offset[16].roadInfo & 0x1E))
			{
				InsertRouteNode(routeEntries, routeEntry, nextEntry,
					routeEntry->x + 1125, routeEntry->z - 375);
				if (num_route_entries >= 65) return 0;
				goto advance;
			}
			if ((routeEntry->offset[1].roadInfo & 0x1E))
			{
				InsertRouteNode(routeEntries, routeEntry, nextEntry,
					routeEntry->x + 375, routeEntry->z - 1125);
				if (num_route_entries >= 65) return 0;
			}
			break;
		case 1:
			if ((routeEntry->offset[16].roadInfo & 0x1E))
			{
				InsertRouteNode(routeEntries, routeEntry, nextEntry,
					routeEntry->x - 1125, routeEntry->z - 375);
				if (num_route_entries >= 65) return 0;
				goto advance;
			}
			if ((routeEntry->offset[-1].roadInfo & 0x1E))
			{
				InsertRouteNode(routeEntries, routeEntry, nextEntry,
					routeEntry->x - 375, routeEntry->z - 1125);
				if (num_route_entries >= 65) return 0;
			}
			break;
		default:
			break;
		}
	advance:
		routeEntry = nextEntry;
	}
	currentEntry = (cop->routeInMemory == 1) ? &routeEntries[num_nodes_to_copy] : routeEntries;
	if (currentEntry)
	{
		while (1)
		{
			prev = currentEntry->prev;
			next = currentEntry->next;
			if (!prev || prev->inserted_node || !next)
				goto link_next;
			if (next->inserted_node)
				break;
			afterNext = next->next;
			if (!afterNext)
				goto link_next;
			if (currentEntry->inserted_node)
			{
				if (!afterNext->inserted_node || currentEntry->flags == afterNext->flags)
				{
				old_route:
					oldRouteCount1 = num_route_entries;
					next = next->next;
					currentEntry->next = afterNext;
					afterNext->prev = currentEntry;
					num_route_entries = oldRouteCount1 - 1;
					goto set_count;
				}
				currentEntry = currentEntry->next;
			}
			else
			{
				directionParity_ = next->flags & 1;
				if (currentEntry->flags & 1)
				{
					if (next->flags & 1)
						goto link_next;
				check_straight:
					if (currentEntry->flags == afterNext->flags && !afterNext->inserted_node)
					{
						next = afterNext->next;
						currentEntry->next = afterNext->next;
						if (next)
							next->prev = currentEntry;
						num_route_entries -= 2;
						goto set_count;
					}
					goto old_route;
				}
				if (next->flags & 1)
					goto check_straight;
				currentEntry = currentEntry->next;
			}
		link_next:
			currentEntry = next;
		set_count:
			if (!currentEntry)
				goto adjust_phase;
		}
		oldRouteCount2 = num_route_entries;
		prev->next = next;
		next->prev = prev;
		num_route_entries = oldRouteCount2 - 1;
	}
adjust_phase:
	adjustEntry = routeEntries;
	if (adjustEntry)
	{
		do
		{
			adjustNext = adjustEntry->next;
			if (adjustEntry->value == 9)
			{
				adjustPrev = adjustEntry->prev;
				if (adjustPrev)
				{
					switch (adjustPrev->flags)
					{
					case 0:
					case 4:
						adjustEntry->x += (adjustEntry->offset->roadInfo & 0xA) ? 375 : -375;
						break;
					case 2:
					case 6:
						adjustEntry->z += (adjustEntry->offset->roadInfo & 6) ? -375 : 375;
						break;
					default:
						break;
					}
				}
			}
			adjustEntry = adjustNext;
		}
		while (adjustNext);
		adjustEntry = routeEntries;
	}
	if (adjustEntry)
	{
		do
		{
			dedupeNext = adjustEntry->next;
			if (dedupeNext && adjustEntry->x == dedupeNext->x && adjustEntry->z == dedupeNext->z)
			{
				dedupeAfter = dedupeNext->next;
				adjustEntry->next = dedupeAfter;
				if (dedupeAfter)
					dedupeAfter->prev = adjustEntry;
				dedupeNext = adjustEntry;
				--num_route_entries;
			}
			adjustEntry = dedupeNext;
		}
		while (dedupeNext);
	}
	directionEntry = routeEntries;
	if (num_route_entries <= 0)
		return 0;
	if (directionEntry)
	{
		do
		{
			directionNext = directionEntry->next;
			directionEntry->direction = directionNext
				? (short)(ratan2(directionNext->x - directionEntry->x,
					directionNext->z - directionEntry->z) & 0xFFF) : -1;
			directionEntry = directionNext;
		}
		while (directionNext);
		directionEntry = routeEntries;
	}
	if (!directionEntry)
		return num_route_entries < 65;
	while (1)
	{
		nextDirectionEntry = directionEntry->next;
		if (nextDirectionEntry)
		{
			direction = nextDirectionEntry->direction;
			if (direction != -1)
			{
				angleDiff = (directionEntry->direction - direction + 2048) & 0xFFF;
				withinAngle = angleDiff - 2048 < 1024;
				if (angleDiff < 0x800)
					withinAngle = 2048 - angleDiff < 1024;
				if (!withinAngle)
					return 0;
			}
		}
		directionEntry = directionEntry->next;
		if (!nextDirectionEntry)
			return num_route_entries < 65;
	}
}

// [0x62DB0] [D]
void AddOtherCarsToOccupancyGrid(COP *cop)
{
	int slotIndex, slot;
	CIV_STATE *ai;
	CAR_DATA *cp;
	int side, directionIndex, carLength, sinDir, negCosDir;
	int sideStepX, originX, leftX, originZ, along, gridX, gridZ;
	int nodeIndex, quadrant, sampleX, sampleZ;
	char mask;

	slotIndex = 0;
	do
	{
		slot = slotIndex;
		ai = &civilian_ai_data[slot];
		cp = &car_data[slot + 1];
		if (ai->ctrlState && ai->IsCopCar != cop->id + 1)
		{
			side = 0;
			directionIndex = 2 * (cp->direction & 0xFFF);
			carLength = 20 * cp->speed + 450;
			sinDir = rcossin_tbl[directionIndex + 1];
			negCosDir = -rcossin_tbl[directionIndex];
			sideStepX = (-750 * rcossin_tbl[directionIndex] + 2048) >> 12;
			originX = cp->location.vx + RoadMapUnitXMid;
			leftX = originX + ((180 * sinDir + 900 * rcossin_tbl[directionIndex] + 2048) >> 12);
			sampleX = originX + ((900 * rcossin_tbl[directionIndex] - 180 * sinDir + 2048) >> 12);
			originZ = RoadMapUnitZMid + 750 - cp->location.vz;
			sampleZ = originZ + ((-900 * sinDir + 180 * rcossin_tbl[directionIndex] + 2048) >> 12);
			while (1)
			{
				if (side)
				{
					sampleX = leftX;
					sampleZ = originZ + ((4 * (45 * negCosDir - 225 * sinDir) + 2048) >> 12);
				}
				along = -900;
				if (carLength > -900)
					break;
				if (++side >= 2)
					break;
			}
			if (side < 2)
			{
				while (1)
				{
					gridX = (sampleX + 7500000) / 750 - 2 * cop->targetX - 9936;
					gridZ = (sampleZ + 7500000) / 750 - 2 * cop->targetZ - 9936;
					if (gridX < 0x80 && gridZ < 0x80)
					{
						nodeIndex = (gridX >> 1) + ((gridZ >> 1) << 6);
						quadrant = (2 * ((((sampleZ + 7500000) / 750) - 2 * LOBYTE(cop->targetZ) + 48) & 1))
							| (((sampleX + 7500000) / 750) - 2 * LOBYTE(cop->targetX) + 48) & 1;
						if (quadrant == 1)
							mask = 36;
						else if (quadrant < 2)
							mask = 34;
						else if (quadrant == 2)
							mask = 40;
						else if (quadrant == 3)
							mask = 48;
						else
							mask = 34;
						routeSearchNodes[4 * nodeIndex + 3] |= (unsigned char)mask;
					}
					along += 750;
					sampleX += sideStepX;
					sampleZ += (750 * sinDir + 2048) >> 12;
					if (along >= carLength)
						break;
				}
			}
		}
		slotIndex++;
	}
	while (slotIndex < 22);
}

// [0x63114] [D]
int GetRouteAStar(COP *cop, int dx, int dz, int offset)
{
	int adx, adz;
	int i, heapIndex, nodeIndex;
	int baseCost, moveCost, newBaseCost, newCost;
	int nodeX, nodeZ, neighborX, neighborZ;
	int neighborIndex;
	int *neighborOffset;
	unsigned short *neighborNode, *parentNode, *heapParent, *node;
	unsigned char *startNode, *currentNode;
	unsigned int heapCount, heapOffset, heapOffset2, cost16;
	unsigned short heuristic, newCost16;
	unsigned int blockedDirs, nodeIndexU, neighborNodeIndex, neighborBytes;
	unsigned char heapPosition;
	int inHeap;
	int result;

	adx = (dx < 0) ? -dx : dx;
	if (adx >= 28) return 0;
	adz = (dz < 0) ? -dz : dz;
	if (adz >= 28) return 0;
	if (offset != dx + (dz << 6) + 2080) return 0;
	if (dx + 32 >= 0x40 || dz + 32 >= 0x40) return 0;
	if (cop->routeInMemory == 1)
	{
		COP_ROUTE_ENTRY *scratchEntry = &routeNodeScratch;
		COP_ROUTE_ENTRY *routeEntry = cop->route_entries;
		int skipCount = cop->current_node - 1;
		int copyIndex;
		if (cop->current_node)
		{
			do
			{
				routeEntry = routeEntry->next;
				--skipCount;
			}
			while (skipCount != -1);
		}
		for (copyIndex = 0; copyIndex < num_nodes_to_copy; copyIndex++, scratchEntry++)
		{
			short value = routeEntry->value;
			short direction = routeEntry->direction;
			scratchEntry->next = routeEntry->next;
			scratchEntry->prev = routeEntry->prev;
			scratchEntry->x = routeEntry->x;
			scratchEntry->z = routeEntry->z;
			scratchEntry->offset = routeEntry->offset;
			scratchEntry->value = value;
			scratchEntry->direction = direction;
			routeEntry = routeEntry->next;
		}
	}
	if (roadCostValues[routeGridCenter[3]] == 4096)
		return 0;
	routeHeapSlot0 = (unsigned char **)routeHeapRootNode;
	routeHeapCount = 0;
	*routeHeapRootNode = 0;
	*routeHeapSentinel = 0xFF;
	for (i = 1; i < 502; i++)
		(&routeHeapSlot0)[i] = (unsigned char **)routeHeapSentinel;
	{
		int absX = (dx < 0) ? -dx : dx;
		int absZ = (dz < 0) ? -dz : dz;
		heuristic = (unsigned short)(2 * (absX + absZ));
	}
	startNode = &routeSearchNodes[4 * offset];
	*(unsigned short *)startNode = heuristic;
	heapCount = (unsigned int)routeHeapCount + 1;
	routeHeapCount = (int)heapCount;
	while (1)
	{
		parentNode = (unsigned short *)((&routeHeapSlot0)[heapCount >> 1]);
		heapOffset = 4 * heapCount;
		if (heuristic >= *parentNode)
			break;
		(&routeHeapSlot0)[heapOffset] = (unsigned char **)parentNode;
		heapCount >>= 1;
	}
	(&routeHeapSlot0)[heapOffset] = startNode;
	startNode[2] = (unsigned char)heapCount;
	*(unsigned short *)startNode = heuristic;
	if (!routeHeapCount)
		return 0;

heap_loop:
	node = (unsigned short *)PopRouteNode();
	currentNode = (unsigned char *)node;
	blockedDirs = 0;
	if (node != (unsigned short *)routeGridCenter)
	{
		nodeIndexU = (unsigned int)((currentNode - routeSearchNodes) >> 2);
		nodeX = (nodeIndexU & 0x3F) - 32;
		nodeZ = (nodeIndexU >> 6) - 32;
		if (nodeX < 0) nodeX = -nodeX;
		if (nodeZ < 0) nodeZ = -nodeZ;
		baseCost = *(int *)currentNode - 2 * (nodeX + nodeZ);
		if ((currentNode[-1] & 0x1E)) blockedDirs = 257;
		if ((currentNode[-253] & 0x1E)) blockedDirs |= 4;
		if ((currentNode[7] & 0x1E)) blockedDirs |= 0x10;
		neighborIndex = 7;
		if ((currentNode[259] & 0x1E)) blockedDirs |= 0x40;
		neighborOffset = &routeNeighborLastOffset;
		while (1)
		{
			neighborNode = (unsigned short *)&currentNode[4 * *neighborOffset];
			moveCost = roadCostValues[neighborNode[3]];
			if (moveCost < 4096)
			{
				neighborBytes = (unsigned int)((unsigned char *)neighborNode - routeSearchNodes);
				if (neighborIndex & 1)
					goto check_cost;
				moveCost += 2;
				if (((blockedDirs >> neighborIndex) & 1) == 0)
				{
					neighborBytes = (unsigned int)((unsigned char *)neighborNode - routeSearchNodes);
				check_cost:
					neighborNodeIndex = neighborBytes >> 2;
					neighborX = (neighborNodeIndex & 0x3F) - 32;
					neighborZ = (neighborNodeIndex >> 6) - 32;
					newBaseCost = baseCost + moveCost;
					if (neighborX < 0) neighborX = -neighborX;
					if (neighborZ < 0) neighborZ = -neighborZ;
					newCost = newBaseCost + 2 * (neighborX + neighborZ);
					heapPosition = ((unsigned char *)neighborNode)[2];
					inHeap = heapPosition != 0xFF && heapPosition != 0;
					if (heapPosition == 0 || *(int *)neighborNode >= newCost)
					{
						*(int *)neighborNode = newCost;
						if (!inHeap)
						{
							newCost16 = (unsigned short)newCost;
							cost16 = (unsigned int)newCost;
							heapIndex = ++routeHeapCount;
							while (1)
							{
								heapParent = (unsigned short *)((&routeHeapSlot0)[heapIndex >> 1]);
								heapOffset2 = 4 * heapIndex;
								if (cost16 >= *heapParent)
									break;
								(&routeHeapSlot0)[heapOffset2] = (unsigned char **)heapParent;
								heapIndex >>= 1;
							}
							(&routeHeapSlot0)[heapOffset2] = (unsigned char **)neighborNode;
							((unsigned char *)neighborNode)[2] = (unsigned char)heapIndex;
							*(int *)neighborNode = newCost16;
						}
					}
				}
			}
			--neighborIndex;
			--neighborOffset;
			if (neighborIndex == -1)
			{
				if (!routeHeapCount)
					return 0;
				goto heap_loop;
			}
		}
	}
	return ExpandRouteNode(cop, dx, dz);
}

// [0x635A8] [D]
void DisplayOccupancyGrid(void)
{
}
