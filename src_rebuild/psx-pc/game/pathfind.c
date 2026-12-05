#include "driver.h"
/* Driver 1 PSX - cop pathfinding: the occupancy grid, the A* open list and the route build.
   IDA folder: GAME\PATHFIND.C, addresses 0x61B9C-0x635A8.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.

   The search runs on a 64x64 grid of 4-byte ROUTE_SEARCH_NODE_PSX (routeSearchNodes) laid over
   the road map around the cop's target cell, which is the grid centre. A node holds the A*
   cost (heuristic included), its open-list heap index and the road info of its cell: the road
   bits of RoadMapInfoRegions plus the quarter-cell occupancy of the other cars. */

#include "../dr_types.h"

/* Search tuning, values from the original binary. */
#define ROUTE_DIAGONAL_EXTRA_COST	2		/* added to the road cost of a diagonal step */
#define ROUTE_HEURISTIC_SCALE		2		/* the heuristic is 2 * (|dx| + |dz|) cells */
#define ROUTE_CORNER_NEAR			(MAP_CELL_SIZE / 4)		/* 375: corner node offsets of a diagonal step */
#define ROUTE_CORNER_FAR			(MAP_CELL_SIZE * 3 / 4)	/* 1125 */
#define ROUTE_LANE_OFFSET			(MAP_CELL_SIZE / 4)		/* 375: sidestep around a car in the cell */
#define ROUTE_MAX_TURN				(ANGLE_CIRCLE / 4)		/* a route may not turn by 90 degrees or more */
#define OCCUPANCY_CAR_HALF_LENGTH	900		/* the car outline AddOtherCarsToOccupancyGrid marks */
#define OCCUPANCY_CAR_HALF_WIDTH	180
#define OCCUPANCY_SPEED_LENGTH		20		/* the marked length grows by 20 units per unit of speed */
#define OCCUPANCY_FRONT_LENGTH		450
#define OCCUPANCY_BIAS_CELLS		10000	/* keeps the half-cell division positive (rounds down) */

/* Data in address order. */

/* The cost of stepping into a cell, by roadInfo: plain road 7 or 3 (bit 0), other road bits 8,
   30/31 blocked; 9 with a car in the cell. */
int roadCostValues[64] = {	/* 0x8BA0C */
	7, 3, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
	8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, ROAD_COST_BLOCKED, ROAD_COST_BLOCKED,
	7, 3, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9,
	9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, 9, ROAD_COST_BLOCKED, ROAD_COST_BLOCKED
};

/* NOTE: never read; the (dx, dz) grid steps of routeNeighborTable, in the same order. */
static int pathfind_unused_8BB0C[16] = {	/* 0x8BB0C */
	-1, -1, 0, -1, 1, -1, 1, 0, 1, 1, 0, 1, -1, 1, -1, 0
};

/* The eight neighbour steps of a grid node, visited from index 7 down to 0. Even indices are
   diagonals; a blocked orthogonal neighbour forbids the diagonal next to it. */
int routeNeighborTable[8] = {	/* 0x8BB4C */
	-ROUTE_GRID_SIZE - 1, -ROUTE_GRID_SIZE, -ROUTE_GRID_SIZE + 1, 1,
	ROUTE_GRID_SIZE + 1, ROUTE_GRID_SIZE, ROUTE_GRID_SIZE - 1, -1
};

unsigned char closeCopCarCount;							/* 0x976DC */
ROUTE_SEARCH_NODE_PSX routeHeapSentinel;				/* 0x976E0 */
ROUTE_SEARCH_NODE_PSX routeHeapRootNode;				/* 0x976E4 */
int num_route_entries;									/* 0x976E8 */
int num_nodes_to_copy;									/* 0x976EC */
static int pathfind_unused_976F0;						/* 0x976F0 */
int routeHeapCount;										/* 0x976F4 */
ROUTE_SEARCH_NODE_PSX routeSearchNodes[ROUTE_GRID_NODES];	/* 0xC039C */
unsigned char closeCopCarSlots[MAX_CIV_CARS];			/* 0xC439C */
ROUTE_SEARCH_NODE_PSX *routeHeap[ROUTE_HEAP_SIZE];		/* 0xC43B4 */
COP_ROUTE_ENTRY routeNodeScratch[ROUTE_SCRATCH_ENTRIES];	/* 0xC4B8C */

#define ROUTE_GRID_CENTRE	(&routeSearchNodes[ROUTE_GRID_CENTER])

/* Grid x/z of a node relative to the grid centre. */
#define NODE_INDEX(n)		((int)((n) - routeSearchNodes))
#define NODE_DX(n)			((NODE_INDEX(n) & (ROUTE_GRID_SIZE - 1)) - ROUTE_GRID_HALF)
#define NODE_DZ(n)			((NODE_INDEX(n) >> ROUTE_GRID_SHIFT) - ROUTE_GRID_HALF)

// [A]
// The A* heuristic of a node: 2 * (|dx| + |dz|) to the grid centre.
static int NodeHeuristic(ROUTE_SEARCH_NODE_PSX *node)
{
	int dx;
	int dz;

	dx = NODE_DX(node);
	dz = NODE_DZ(node);
	if (dx < 0)
		dx = -dx;
	if (dz < 0)
		dz = -dz;
	return ROUTE_HEURISTIC_SCALE * (dx + dz);
}

// [A]
// Puts node on the open-list heap with the given cost (the original repeats this inline).
static void PushRouteNode(ROUTE_SEARCH_NODE_PSX *node, unsigned short cost)
{
	unsigned int i;

	i = ++routeHeapCount;
	while (cost < routeHeap[i >> 1]->cost)
	{
		routeHeap[i] = routeHeap[i >> 1];
		i >>= 1;
	}
	routeHeap[i] = node;
	node->heapIndex = i;
	node->cost = cost;
}

// [0x61B9C] [D]
// Takes the cheapest node off the open-list heap and marks it closed.
ROUTE_SEARCH_NODE_PSX *PopRouteNode(void)
{
	ROUTE_SEARCH_NODE_PSX *popped;
	ROUTE_SEARCH_NODE_PSX *last;
	unsigned short cost;
	int parent;
	int child;

	popped = routeHeap[1];
	last = routeHeap[routeHeapCount];
	routeHeap[routeHeapCount] = &routeHeapSentinel;
	routeHeapCount--;
	cost = last->cost;

	parent = 1;
	while (1)
	{
		child = parent * 2;
		if (routeHeap[child + 1]->cost < routeHeap[child]->cost)
			child++;
		if (routeHeap[child]->cost >= cost)
			break;
		routeHeap[parent] = routeHeap[child];
		parent = child;
	}
	routeHeap[parent] = last;
	popped->heapIndex = ROUTE_NODE_CLOSED;
	return popped;
}

// [A]
// Copies count road-map cells into fresh grid nodes: not reached, not queued, the road bits.
static void CopyRunCells(ROUTE_SEARCH_NODE_PSX *dst, int *src, int count)
{
	int v;

	while (count-- > 0)
	{
		v = *src++;
		dst->cost = ROUTE_NODE_UNREACHED;
		dst->heapIndex = 0;
		dst->roadInfo = ROUTE_ROAD_INFO(v);
		dst++;
	}
}

// [0x61C58] [D]
// Fills the grid with the road-map cells around (targetX, targetZ), crossing into the next
// region where the grid runs over a region border in x or z.
void CopyRun(int targetX, int targetZ)
{
	ROUTE_SEARCH_NODE_PSX *row;
	int cellX, cellZ;
	int regionX, regionZ;
	int rowOffset;
	int region;
	int z;

	regionZ = (targetZ - ROUTE_GRID_HALF) / MAP_REGION_CELLS;
	cellZ = (targetZ - ROUTE_GRID_HALF) % MAP_REGION_CELLS;
	regionX = (targetX - ROUTE_GRID_HALF) / MAP_REGION_CELLS;
	cellX = (targetX - ROUTE_GRID_HALF) % MAP_REGION_CELLS;

	row = routeSearchNodes;
	rowOffset = MAP_REGION_CELLS * cellZ;
	region = ((regions_down - regionZ) * 2) & 2;

	for (z = 0; z < ROUTE_GRID_SIZE; z++)
	{
		region |= regionX & 1;

		if (cellX + ROUTE_GRID_SIZE < MAP_REGION_CELLS)
		{
			// only reached with a negative cellX (targetX < 32)
			CopyRunCells(row, &RoadMapInfoRegions[region][rowOffset + cellX], ROUTE_GRID_SIZE);
		}
		else
		{
			CopyRunCells(row, &RoadMapInfoRegions[region][rowOffset + cellX], MAP_REGION_CELLS - cellX);
			CopyRunCells(row + MAP_REGION_CELLS - cellX, &RoadMapInfoRegions[region ^ 1][rowOffset],
				cellX + ROUTE_GRID_SIZE - MAP_REGION_CELLS);
		}
		row += ROUTE_GRID_SIZE;

		if (z + cellZ == MAP_REGION_CELLS - 1)
		{
			rowOffset = 0;
			region ^= 2;
		}
		else
		{
			rowOffset += MAP_REGION_CELLS;
		}
		region &= 2;
	}
}

// [0x61EDC] [D]
// Builds the cop's occupancy grid: the road map around the target, a blocked border and the
// other cars.
void GenerateOccupancyGrid(int targetX, int targetZ, COP *cop)
{
	int i;

	CopyRun(targetX, targetZ);

	for (i = 0; i < ROUTE_GRID_SIZE; i++)
	{
		routeSearchNodes[i].roadInfo = ROADINFO_BLOCKED;
		routeSearchNodes[(ROUTE_GRID_SIZE - 1) * ROUTE_GRID_SIZE + i].roadInfo = ROADINFO_BLOCKED;
		routeSearchNodes[i * ROUTE_GRID_SIZE].roadInfo = ROADINFO_BLOCKED;
	}

	// NOTE: the original blocks only this node of the right-hand column (row 62, column 63),
	// not the whole column; kept as it is.
	routeSearchNodes[(ROUTE_GRID_SIZE - 2) * ROUTE_GRID_SIZE + ROUTE_GRID_SIZE - 1].roadInfo = ROADINFO_BLOCKED;

	AddOtherCarsToOccupancyGrid(cop);
}

// [A]
// Inserts a corner node after entry, offset from it (the original repeats this inline eight
// times). Returns NULL when the route is full.
static COP_ROUTE_ENTRY *InsertCornerNode(COP_ROUTE_ENTRY *routeEntries, COP_ROUTE_ENTRY *entry,
	COP_ROUTE_ENTRY *next, int offsetX, int offsetZ)
{
	COP_ROUTE_ENTRY *inserted;

	inserted = &routeEntries[num_route_entries++];
	if (num_route_entries > MAX_COP_ROUTE_ENTRIES)
		return NULL;

	*inserted = *entry;
	entry->next = inserted;
	inserted->inserted_node = 1;
	inserted->copied = 0;
	inserted->value = 0;
	inserted->next = next;
	inserted->prev = entry;
	next->prev = inserted;
	inserted->x += offsetX;
	inserted->z += offsetZ;
	return inserted;
}

// [0x61F5C] [D]
// Builds cop->route_entries from the finished search: walks back from the grid centre (the
// target) to the cop's node (dx, dz) along the falling cost, puts it after the kept part of the
// old route, converts it to world positions, adds corner nodes on diagonal steps, drops
// zig-zags, moves nodes in occupied cells to the free half and sets the directions. Fails when
// the route gets too long or turns by 90 degrees or more.
BOOL ExpandRouteNode(COP *cop, int dx, int dz)
{
	COP_ROUTE_ENTRY *routeEntries;
	ROUTE_SEARCH_NODE_PSX *pathNodes[MAX_COP_ROUTE_ENTRIES];
	ROUTE_SEARCH_NODE_PSX *node;
	ROUTE_SEARCH_NODE_PSX *nextNode;
	ROUTE_SEARCH_NODE_PSX *neighbour;
	ROUTE_SEARCH_NODE_PSX *goal;
	COP_ROUTE_ENTRY *entry;
	COP_ROUTE_ENTRY *next;
	COP_ROUTE_ENTRY *after;
	COP_ROUTE_ENTRY *prev;
	int targetWorldX, targetWorldZ;
	int bestScore, score;
	int segDx, segDz;
	int dir;
	int i;
	unsigned int angleDiff;

	routeEntries = cop->route_entries;

	if (cop->targetPosX < 0)
		targetWorldX = cop->targetPosX - MAP_HALF_CELL;
	else
		targetWorldX = cop->targetPosX + MAP_HALF_CELL;

	if (cop->targetPosZ < 0)
		targetWorldZ = cop->targetPosZ - MAP_HALF_CELL;
	else
		targetWorldZ = cop->targetPosZ + MAP_HALF_CELL;

	targetWorldX = MAP_CELL_SIZE * (targetWorldX / MAP_CELL_SIZE);
	targetWorldZ = MAP_CELL_SIZE * (targetWorldZ / MAP_CELL_SIZE);

	// from the centre to the cop's node, always to the neighbour with the lowest cost without
	// its heuristic
	node = ROUTE_GRID_CENTRE;
	bestScore = node->cost;
	goal = &ROUTE_GRID_CENTRE[ROUTE_GRID_SIZE * dz + dx];
	num_route_entries = 1;
	pathNodes[0] = node;

	while (node != goal)
	{
		if (num_route_entries >= MAX_COP_ROUTE_ENTRIES)
			return 0;

		nextNode = node;
		score = bestScore;
		for (i = 7; i >= 0; i--)
		{
			neighbour = &node[routeNeighborTable[i]];
			if (neighbour->cost - NodeHeuristic(neighbour) < score)
			{
				nextNode = neighbour;
				score = neighbour->cost - NodeHeuristic(neighbour);
			}
		}

		node = nextNode;
		pathNodes[num_route_entries++] = node;
		bestScore = score;
	}

	if (num_route_entries > MAX_COP_ROUTE_ENTRIES)
		return 0;

	if (num_route_entries + num_nodes_to_copy > MAX_COP_ROUTE_ENTRIES)
		return 0;

	// the path runs from the target to the cop: store it reversed, after the kept old nodes
	entry = &routeEntries[num_route_entries - 1];
	if (cop->routeInMemory == 1)
		entry += num_nodes_to_copy;

	for (i = 0; i < num_route_entries; i++, entry--)
	{
		node = pathNodes[i];
		entry->x = NODE_DX(node);
		entry->z = -NODE_DZ(node);
		entry->offset = node;
		entry->value = roadCostValues[node->roadInfo];
		node->heapIndex = ROUTE_NODE_ON_PATH;

		if (i != 0)
			entry->next = entry + 1;
		else
			entry->next = NULL;

		if (i == num_route_entries - 1)
			entry->prev = NULL;
		else
			entry->prev = entry - 1;

		entry->copied = 0;
		entry->inserted_node = 0;
	}

	// the kept nodes of the old route go in front
	if (cop->routeInMemory == 1)
	{
		entry = routeEntries;
		for (i = 0; i < num_nodes_to_copy; i++, entry++)
		{
			*entry = routeNodeScratch[i];

			if (i != 0)
				entry->prev = entry - 1;
			else
				entry->prev = NULL;

			entry->copied = 1;
			entry->next = entry + 1;
		}

		entry->prev = entry - 1;
		num_route_entries += num_nodes_to_copy;
	}

	// world positions, step directions and corner nodes
	entry = routeEntries;
	if (cop->routeInMemory == 1)
		entry = &routeEntries[num_nodes_to_copy];

	for (; entry != NULL; entry = next)
	{
		next = entry->next;

		if (entry->inserted_node)
			continue;

		if (next == NULL)
		{
			entry->x = MAP_CELL_SIZE * entry->x + targetWorldX;
			entry->z = MAP_CELL_SIZE * entry->z + targetWorldZ;
			continue;
		}

		// the step direction in eighths, counted the way of ratan2; odd ones are diagonal
		segDx = next->z - entry->z;
		segDz = entry->x - next->x;

		if (segDx < 0)
		{
			if (segDz < 0)
				dir = 7;
			else
				dir = segDz > 0;
		}
		else if (segDx == 0)
		{
			if (segDz < 0)
				dir = 6;
			else
				dir = 2;
		}
		else
		{
			if (segDz < 0)
				dir = 5;
			else if (segDz == 0)
				dir = 4;
			else
				dir = 3;
		}

		entry->flags = dir;

		if (entry->copied == 0)
		{
			entry->x = MAP_CELL_SIZE * entry->x + targetWorldX;
			entry->z = MAP_CELL_SIZE * entry->z + targetWorldZ;
		}

		if (entry->value == ROUTE_VALUE_OCCUPIED)
			continue;

		// a diagonal step past a cell that is not plain road goes round its corner
		node = entry->offset;
		after = entry;

		switch (dir)
		{
			case 1:
				if (node[ROUTE_GRID_SIZE].roadInfo & ROADINFO_ROAD_MASK)
					after = InsertCornerNode(routeEntries, entry, next, -ROUTE_CORNER_FAR, -ROUTE_CORNER_NEAR);
				else if (node[-1].roadInfo & ROADINFO_ROAD_MASK)
					after = InsertCornerNode(routeEntries, entry, next, -ROUTE_CORNER_NEAR, -ROUTE_CORNER_FAR);
				break;
			case 3:
				if (node[-ROUTE_GRID_SIZE].roadInfo & ROADINFO_ROAD_MASK)
					after = InsertCornerNode(routeEntries, entry, next, -ROUTE_CORNER_FAR, ROUTE_CORNER_NEAR);
				else if (node[-1].roadInfo & ROADINFO_ROAD_MASK)
					after = InsertCornerNode(routeEntries, entry, next, -ROUTE_CORNER_NEAR, ROUTE_CORNER_FAR);
				break;
			case 5:
				if (node[-ROUTE_GRID_SIZE].roadInfo & ROADINFO_ROAD_MASK)
					after = InsertCornerNode(routeEntries, entry, next, ROUTE_CORNER_FAR, ROUTE_CORNER_NEAR);
				else if (node[1].roadInfo & ROADINFO_ROAD_MASK)
					after = InsertCornerNode(routeEntries, entry, next, ROUTE_CORNER_NEAR, ROUTE_CORNER_FAR);
				break;
			case 7:
				if (node[ROUTE_GRID_SIZE].roadInfo & ROADINFO_ROAD_MASK)
					after = InsertCornerNode(routeEntries, entry, next, ROUTE_CORNER_FAR, -ROUTE_CORNER_NEAR);
				else if (node[1].roadInfo & ROADINFO_ROAD_MASK)
					after = InsertCornerNode(routeEntries, entry, next, ROUTE_CORNER_NEAR, -ROUTE_CORNER_FAR);
				break;
		}

		if (after == NULL)
			return 0;
	}

	// drop zig-zags: a node before a corner node, a diagonal step between straight steps in
	// the same direction
	entry = routeEntries;
	if (cop->routeInMemory == 1)
		entry = &routeEntries[num_nodes_to_copy];

	while (entry != NULL)
	{
		prev = entry->prev;
		next = entry->next;

		if (prev == NULL || prev->inserted_node || next == NULL)
		{
			entry = next;
			continue;
		}

		if (next->inserted_node)
		{
			prev->next = next;
			next->prev = prev;
			num_route_entries--;
			entry = next;
			continue;
		}

		after = next->next;
		if (after == NULL)
		{
			entry = next;
			continue;
		}

		if (entry->inserted_node)
		{
			if (after->inserted_node && entry->flags != after->flags)
			{
				entry = next;
				continue;
			}
		}
		else
		{
			if ((entry->flags & 1) == (next->flags & 1))
			{
				entry = next;
				continue;
			}

			if (entry->flags == after->flags && after->inserted_node == 0)
			{
				// drop next and after
				next = after->next;
				entry->next = next;
				if (next != NULL)
					next->prev = entry;
				num_route_entries -= 2;
				entry = next;
				continue;
			}
		}

		// drop next
		entry->next = after;
		after->prev = entry;
		num_route_entries--;
		entry = after;
	}

	// a node in a cell with a car moves to the free half of the cell
	for (entry = routeEntries; entry != NULL; entry = entry->next)
	{
		if (entry->value != ROUTE_VALUE_OCCUPIED || entry->prev == NULL)
			continue;

		switch (entry->prev->flags)
		{
			case 0:
			case 4:
				if (entry->offset->roadInfo & (QUARTER_BIT(0) | QUARTER_BIT(2)))
					entry->x += ROUTE_LANE_OFFSET;
				else
					entry->x -= ROUTE_LANE_OFFSET;
				break;
			case 2:
			case 6:
				if (entry->offset->roadInfo & (QUARTER_BIT(0) | QUARTER_BIT(1)))
					entry->z -= ROUTE_LANE_OFFSET;
				else
					entry->z += ROUTE_LANE_OFFSET;
				break;
		}
	}

	// drop repeated positions
	for (entry = routeEntries; entry != NULL; entry = next)
	{
		next = entry->next;
		if (next != NULL && entry->x == next->x && entry->z == next->z)
		{
			after = next->next;
			entry->next = after;
			if (after != NULL)
				after->prev = entry;
			next = entry;
			num_route_entries--;
		}
	}

	if (num_route_entries <= 0)
		return 0;

	for (entry = routeEntries; entry != NULL; entry = entry->next)
	{
		next = entry->next;
		if (next != NULL)
			entry->direction = ratan2(next->x - entry->x, next->z - entry->z) & (ANGLE_CIRCLE - 1);
		else
			entry->direction = -1;
	}

	// no turn of 90 degrees or more
	for (entry = routeEntries; entry != NULL; entry = entry->next)
	{
		next = entry->next;
		if (next == NULL || next->direction == -1)
			continue;

		angleDiff = (entry->direction - next->direction + ANGLE_CIRCLE / 2) & (ANGLE_CIRCLE - 1);
		if (angleDiff < ANGLE_CIRCLE / 2)
		{
			if (ANGLE_CIRCLE / 2 - angleDiff >= ROUTE_MAX_TURN)
				return 0;
		}
		else if (angleDiff - ANGLE_CIRCLE / 2 >= ROUTE_MAX_TURN)
		{
			return 0;
		}
	}

	return num_route_entries <= MAX_COP_ROUTE_ENTRIES;
}

// [0x62DB0] [D]
// Marks the quarter cells under the other traffic cars (other cops too) as occupied: two
// lines along each car, longer the faster it goes.
void AddOtherCarsToOccupancyGrid(COP *cop)
{
	CIV_STATE *ai;
	CAR_DATA *cp;
	int slot;
	int side;
	int length;
	int along;
	int s, c;
	int stepX, stepZ;
	int originX, originZ;
	int leftX;
	int sampleX, sampleZ;
	int gridX, gridZ;

	for (slot = 0; slot < MAX_CIV_CARS; slot++)
	{
		ai = &civilian_ai_data[slot];
		cp = &car_data[slot + 1];

		if (ai->ctrlState == CIVSTATE_EMPTY || ai->IsCopCar == cop->id + 1)
			continue;

		s = RSIN(cp->direction);
		c = RCOS(cp->direction);
		length = OCCUPANCY_SPEED_LENGTH * cp->speed + OCCUPANCY_FRONT_LENGTH;

		stepX = (-MAP_HALF_CELL * s + 2048) >> 12;
		stepZ = (MAP_HALF_CELL * c + 2048) >> 12;

		originX = cp->location.vx + RoadMapUnitXMid;
		originZ = RoadMapUnitZMid + MAP_HALF_CELL - cp->location.vz;
		leftX = originX + ((OCCUPANCY_CAR_HALF_WIDTH * c + OCCUPANCY_CAR_HALF_LENGTH * s + 2048) >> 12);
		sampleX = originX + ((OCCUPANCY_CAR_HALF_LENGTH * s - OCCUPANCY_CAR_HALF_WIDTH * c + 2048) >> 12);
		sampleZ = originZ + ((OCCUPANCY_CAR_HALF_WIDTH * s - OCCUPANCY_CAR_HALF_LENGTH * c + 2048) >> 12);

		for (side = 0; side < 2; side++)
		{
			if (side != 0)
			{
				sampleX = leftX;
				sampleZ = originZ + ((-OCCUPANCY_CAR_HALF_WIDTH * s - OCCUPANCY_CAR_HALF_LENGTH * c + 2048) >> 12);
			}

			for (along = -OCCUPANCY_CAR_HALF_LENGTH; along < length; along += MAP_HALF_CELL)
			{
				// the half-cell position relative to the grid corner
				gridX = (sampleX + OCCUPANCY_BIAS_CELLS * MAP_HALF_CELL) / MAP_HALF_CELL
					- 2 * cop->targetX - (OCCUPANCY_BIAS_CELLS - ROUTE_GRID_SIZE);
				gridZ = (sampleZ + OCCUPANCY_BIAS_CELLS * MAP_HALF_CELL) / MAP_HALF_CELL
					- 2 * cop->targetZ - (OCCUPANCY_BIAS_CELLS - ROUTE_GRID_SIZE);

				if ((unsigned int)gridX < 2 * ROUTE_GRID_SIZE && (unsigned int)gridZ < 2 * ROUTE_GRID_SIZE)
				{
					routeSearchNodes[(gridX >> 1) + ((gridZ >> 1) << ROUTE_GRID_SHIFT)].roadInfo |=
						ROADINFO_CAR | QUARTER_BIT(((gridZ & 1) << 1) | (gridX & 1));
				}

				sampleX += stepX;
				sampleZ += stepZ;
			}
		}
	}
}

// [0x63114] [D]
// A* search from the cop's node (dx, dz from the centre; offset is its grid index) to the grid
// centre. A cop with a route first saves the part from its current node on to
// routeNodeScratch. Returns ExpandRouteNode's result once the centre is reached, 0 when the
// cop is too far away, the centre is blocked or the open list runs empty.
BOOL GetRouteAStar(COP *cop, int dx, int dz, int offset)
{
	COP_ROUTE_ENTRY *entry;
	ROUTE_SEARCH_NODE_PSX *node;
	ROUTE_SEARCH_NODE_PSX *neighbour;
	unsigned int blocked;
	int baseCost;
	int moveCost;
	int newCost;
	int inHeap;
	int adx, adz;
	int i;

	adx = dx < 0 ? -dx : dx;
	if (adx >= ROUTE_MAX_SEARCH)
		return 0;

	adz = dz < 0 ? -dz : dz;
	if (adz >= ROUTE_MAX_SEARCH)
		return 0;

	if (offset != dx + (dz << ROUTE_GRID_SHIFT) + ROUTE_GRID_CENTER)
		return 0;

	if ((unsigned int)(dx + ROUTE_GRID_HALF) >= ROUTE_GRID_SIZE || (unsigned int)(dz + ROUTE_GRID_HALF) >= ROUTE_GRID_SIZE)
		return 0;

	if (cop->routeInMemory == 1)
	{
		entry = cop->route_entries;
		for (i = cop->current_node; i != 0; i--)
			entry = entry->next;

		for (i = 0; i < num_nodes_to_copy; i++)
		{
			routeNodeScratch[i] = *entry;
			entry = entry->next;
		}
	}

	if (roadCostValues[ROUTE_GRID_CENTRE->roadInfo] == ROAD_COST_BLOCKED)
		return 0;

	// empty heap: slot 0 holds a zero-cost root, the others the max-cost sentinel
	routeHeap[0] = &routeHeapRootNode;
	routeHeapCount = 0;
	routeHeapRootNode.cost = 0;
	routeHeapSentinel.cost = ROUTE_NODE_UNREACHED;
	for (i = 1; i < ROUTE_HEAP_SIZE; i++)
		routeHeap[i] = &routeHeapSentinel;

	node = &routeSearchNodes[offset];
	node->cost = ROUTE_HEURISTIC_SCALE * (adx + adz);
	PushRouteNode(node, ROUTE_HEURISTIC_SCALE * (adx + adz));

	while (routeHeapCount != 0)
	{
		node = PopRouteNode();

		if (node == ROUTE_GRID_CENTRE)
			return ExpandRouteNode(cop, dx, dz);

		baseCost = node->cost - NodeHeuristic(node);

		// a blocked orthogonal neighbour forbids the diagonal clockwise of it
		// NOTE: the original sets 0x101 for the left neighbour; bit 8 is never tested.
		blocked = 0;
		if (node[-1].roadInfo & ROADINFO_ROAD_MASK)
			blocked = 0x101;
		if (node[-ROUTE_GRID_SIZE].roadInfo & ROADINFO_ROAD_MASK)
			blocked |= 1 << 2;
		if (node[1].roadInfo & ROADINFO_ROAD_MASK)
			blocked |= 1 << 4;
		if (node[ROUTE_GRID_SIZE].roadInfo & ROADINFO_ROAD_MASK)
			blocked |= 1 << 6;

		for (i = 7; i >= 0; i--)
		{
			neighbour = &node[routeNeighborTable[i]];
			moveCost = roadCostValues[neighbour->roadInfo];

			if (moveCost >= ROAD_COST_BLOCKED)
				continue;

			if ((i & 1) == 0)
			{
				moveCost += ROUTE_DIAGONAL_EXTRA_COST;
				if ((blocked >> i) & 1)
					continue;
			}

			newCost = baseCost + moveCost + NodeHeuristic(neighbour);

			// NOTE: heapIndex is a byte, so a heap slot that is a multiple of 256 reads as
			// "never queued" and slot 255 as closed, as in the original.
			inHeap = 0;
			if (neighbour->heapIndex != ROUTE_NODE_CLOSED)
				inHeap = neighbour->heapIndex != 0;

			if (neighbour->heapIndex == 0 || neighbour->cost >= newCost)
			{
				// NOTE: a queued node takes the lower cost without moving up the heap, as in
				// the original.
				neighbour->cost = newCost;
				if (!inHeap)
					PushRouteNode(neighbour, newCost);
			}
		}
	}

	return 0;
}

// [0x635A8] [D]
// Empty in the release; ControlCops calls it while OverlayOccupancyGrid is set.
void DisplayOccupancyGrid(void)
{
}
