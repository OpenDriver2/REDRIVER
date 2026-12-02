#include "driver.h"
/* Driver 1 PSX - the road map: roads and junctions per 1500 unit cell, lanes, surfaces and
   traffic lights.
   IDA folder: GAME\ROADBITS.C, addresses 0x20AE4-0x22134.

   Like the cell map, the road map is kept as the four 60x60 cell regions around the player
   (RoadMapDataRegions: the road or junction of each cell, RoadMapInfoRegions: its info word),
   unpacked by map.c. A cell's info word: bits 0-15 the ground height, 16-25 the surface model
   type (SurfacePtrs), 30-31 the heading. */

#include <string.h>

#include "../dr_types.h"
#include "../sound/xmcompat.h"

/* the road map cell of a world position */
#define ROAD_CELL_X(x)		(((x) + RoadMapUnitXMid) / MAP_CELL_SIZE)
#define ROAD_CELL_Z(z)		((RoadMapUnitZMid + MAP_HALF_CELL - (z)) / MAP_CELL_SIZE)

/* the region slot of road map cell (cx, cz) and the index in it */
#define ROAD_REGION(cx, cz)	(2 * ((regions_down - (cz) / MAP_REGION_CELLS) & 1) + (((cx) / MAP_REGION_CELLS) & 1))
#define ROAD_INDEX(cx, cz)	(MAP_REGION_CELLS * ((cz) % MAP_REGION_CELLS) + (cx) % MAP_REGION_CELLS)

#define ROAD_MAP_CELL(regions, cx, cz)	((regions)[ROAD_REGION(cx, cz)][ROAD_INDEX(cx, cz)])

#define ROAD_CELL_VALID(cx, cz)	((cx) >= 0 && (cx) < RoadMapWidth && (cz) >= 0 && (cz) < RoadMapHeight)

/* a road not entered from the north or south of its junction A runs east - west */
#define ROAD_RUNS_ACROSS(road) \
	(Junctions[Roads[road].JunctionA].JunctionEntry[0].ViaRoad != (road) && \
	 Junctions[Roads[road].JunctionA].JunctionEntry[2].ViaRoad != (road))

/* Data owned by this file: the IDB types and initial values, in address order. */
unsigned char lanes[9] = { 0, 1, 3, 7, 15, 31, 63, 127, 255 };	/* 0x86710 */
unsigned char headings[4] = { 2, 3, 0, 1 };	/* 0x967B4 */
char JunctionLightsChanged;	/* 0x97038 */
unsigned char JunctionLightsWE;	/* 0x97050 */
unsigned char JunctionLightsNS;	/* 0x97054 */
int JunctionLightsTimer;	/* 0x97058 */
int *RoadMapInfoRegions[4];	/* 0x9D8F4 */
SURFACEINFO *SurfacePtrs[900];	/* 0x9D904 */
int RoadMapWidth;	/* 0x9E714 */
int RoadMapHeight;	/* 0x9E718 */
int RoadMapUnitXMid;	/* 0x9E71C */
int RoadMapUnitZMid;	/* 0x9E720 */
short *RoadMapDataRegions[4];	/* 0x9E724 */

// [0x20AE4] [D]
// The direction (0-3) of the lane at a world position: counts the road's cells from there to
// its edge and looks up that lane's bit in LaneDirs. -1 off the map; the cell value itself for
// a junction or an empty cell.
int ROADS_GetDirectionOfTravel(int vx, int vz)
{
	char reverse;
	char steps;
	int cellX;
	int cellZ;
	int road;
	int i;
	JUNCTION *junction;

	reverse = 0;
	steps = 0;

	if (NumRoads == 0)
		return -1;

	cellX = ROAD_CELL_X(vx);
	cellZ = ROAD_CELL_Z(vz);

	if (!ROAD_CELL_VALID(cellX, cellZ))
		return -1;

	road = ROAD_MAP_CELL(RoadMapDataRegions, cellX, cellZ);

	if (road & ROAD_NOT_ROAD)
		return road;

	junction = &Junctions[Roads[road].JunctionA];

	for (i = 0; i < MAX_JUNCTION_ENTRIES; i++)
	{
		if (junction->JunctionEntry[i].ViaRoad == road)
			break;

		reverse ^= 1;
	}

	while (road == ROAD_MAP_CELL(RoadMapDataRegions, cellX, cellZ))
	{
		steps++;

		if (reverse)
			cellZ++;
		else
			cellX++;
	}

	if (Roads[road].LaneDirs & (1 << (Roads[road].NumLanes - steps)))
		return reverse != 0;

	if (reverse)
		return 3;

	return 2;
}

// [A]
// The adjacent road cell found by ROADS_FindAdjacentRoad: -1 unless it is a road; otherwise its
// offset and whether the gap to it (the position moved by dx, dz) is clear of objects.
static int AdjacentRoad(unsigned short cell, int x, int z, int dx, int dz, int offsetX, int offsetZ, ADJACENT_ROAD_INFO *info)
{
	IVECTOR position;

	if (cell >= ROAD_ADJACENT_LIMIT)
		return -1;

	position.vx = x + dx;
	position.vy = 0;
	position.vz = z + dz;
	position.pad = 0;

	info->offset.vx = offsetX;
	info->offset.vy = offsetZ;

	if (CellEmpty(&position))
	{
		info->gap.clear = 1;
		info->gap.offset.vx = position.vx;
		info->gap.offset.vy = position.vz;
	}
	else
	{
		info->gap.clear = 0;
	}

	return (short)cell;
}

// [0x20DB4] [D]
// The road beside the one at a world position, across its width for a block in dir (odd: along
// z, first the far side; even: along x, first the near side), within the cell's region. -1 if
// none; info gets its offset and the gap.
// NOTE: the cell beyond the road is read as an unsigned short and taken only below 0x3C00; the
// result is the sign-extended short (the draft returned 0xFFFF for none).
int ROADS_FindAdjacentRoad(int x, int z, char dir, ADJACENT_ROAD_INFO *info)
{
	int cellX;
	int cellZ;
	short *mapCell;
	short *scan;
	int dist;
	int road;

	cellX = ROAD_CELL_X(x);
	cellZ = ROAD_CELL_Z(z);

	if (!ROAD_CELL_VALID(cellX, cellZ))
		return -1;

	mapCell = &ROAD_MAP_CELL(RoadMapDataRegions, cellX, cellZ);

	if (*mapCell == -1)
		return -1;

	if (dir & 1)
	{
		scan = mapCell;
		dist = 0;

		do
		{
			scan += MAP_REGION_CELLS;
			dist += MAP_CELL_SIZE;
		} while (*scan == *mapCell);

		road = AdjacentRoad(scan[MAP_REGION_CELLS], x, z, 0, dist, 0, dist + MAP_CELL_SIZE, info);

		if (road != -1)
			return road;

		scan = mapCell;
		dist = 0;

		do
		{
			scan -= MAP_REGION_CELLS;
			dist -= MAP_CELL_SIZE;
		} while (*scan == *mapCell);

		return AdjacentRoad(scan[-MAP_REGION_CELLS], x, z, 0, dist, 0, dist - MAP_CELL_SIZE, info);
	}

	scan = mapCell;
	dist = 0;

	do
	{
		scan--;
		dist -= MAP_CELL_SIZE;
	} while (*scan == *mapCell);

	road = AdjacentRoad(scan[-1], x, z, dist, 0, dist - MAP_CELL_SIZE, 0, info);

	if (road != -1)
		return road;

	scan = mapCell;
	dist = 0;

	do
	{
		scan++;
		dist += MAP_CELL_SIZE;
	} while (*scan == *mapCell);

	return AdjacentRoad(scan[1], x, z, dist, 0, dist + MAP_CELL_SIZE, 0, info);
}

// [0x212F0] [D]
// Takes the four road map regions from mallocptr: the road cells filled with ROAD_JUNCTION,
// the info words cleared.
// NOTE: the original loops while &RoadMapInfoRegions[i] < SurfacePtrs (the array after it,
// i.e. 4 times) and returns that test (0).
BOOL ROADS_InitRoadMapRegions(void)
{
	short *cell;
	int i;

	for (i = 0; i < MAP_REGIONS; i++)
	{
		RoadMapRegions[i] = -1;

		RoadMapDataRegions[i] = (short *)mallocptr;

		for (cell = RoadMapDataRegions[i]; cell < RoadMapDataRegions[i] + MAP_REGION_CELLS * MAP_REGION_CELLS; cell++)
			*cell = ROAD_JUNCTION;

		mallocptr += MAP_REGION_CELLS * MAP_REGION_CELLS * sizeof(short);

		RoadMapInfoRegions[i] = (int *)mallocptr;
		ClearMem(mallocptr, MAP_REGION_CELLS * MAP_REGION_CELLS * sizeof(int));

		mallocptr += MAP_REGION_CELLS * MAP_REGION_CELLS * sizeof(int);
	}

	return 0;
}

// [0x213C8] [D]
// The cells (box: x1, y1, x2, y2) of the road's lanes running in dir: the lanes with their
// LaneDirs bit set go 0 / 1, the others 2 / 3. Returns 0 (box unchanged) if the road does not
// run that way.
int ROADS_GetLaneBox(int road, char dir, int *box)
{
	ROADBOUNDS *bounds;
	ROAD *rd;
	unsigned int laneDirs;
	int numLanes;
	int count;

	bounds = &RoadBounds[road];
	rd = &Roads[road];

	if (bounds->dir == 0 && (dir == 1 || dir == 3))
		return 0;

	if (bounds->dir == 1 && (dir == 0 || dir == 2))
		return 0;

	box[0] = bounds->x1;
	box[1] = bounds->y1;
	box[2] = bounds->x2;
	box[3] = bounds->y2;

	count = 0;
	laneDirs = rd->LaneDirs;

	for (numLanes = rd->NumLanes; numLanes != 0; numLanes--)
	{
		if (laneDirs & 1)
			count++;

		laneDirs >>= 1;
	}

	if (bounds->dir)
	{
		if (dir == 3)
			box[3] -= count;
		else
			box[1] += rd->NumLanes - count;
	}
	else
	{
		if (dir != 0)
			box[2] -= count;
		else
			box[0] += rd->NumLanes - count;
	}

	return 1;
}

// [0x21558] [D]
// The road (or junction: ROAD_JUNCTION set, ROAD_NONE) at a world position; -1 off the map.
int ROADS_GetRoadOrJunction(int x, int z)
{
	int cellX;
	int cellZ;

	cellX = ROAD_CELL_X(x);
	cellZ = ROAD_CELL_Z(z);

	if (!ROAD_CELL_VALID(cellX, cellZ))
		return -1;

	return ROAD_MAP_CELL(RoadMapDataRegions, cellX, cellZ);
}

// [0x21690] [D]
// The cell info word at a world position; 0 off the map.
int ROADS_GetMapInfo(int x, int z)
{
	int cellX;
	int cellZ;

	cellX = ROAD_CELL_X(x);
	cellZ = ROAD_CELL_Z(z);

	if (!ROAD_CELL_VALID(cellX, cellZ))
		return 0;

	return ROAD_MAP_CELL(RoadMapInfoRegions, cellX, cellZ);
}

// [0x217C8] [D]
// The surface type, height and heading of the cell at a world position; 0 off the map or for
// an empty cell.
char ROADS_GetRouteData(int x, int z, ROUTE_DATA *pRouteData)
{
	unsigned int mapInfo;

	mapInfo = ROADS_GetMapInfo(x, z);

	if (mapInfo == 0)
		return 0;

	pRouteData->type = (mapInfo >> 16) & ROAD_INFO_TYPE_MASK;
	pRouteData->height = mapInfo;
	pRouteData->objectAngle = (mapInfo >> ROAD_INFO_HEADING_SHIFT) * (ANGLE_CIRCLE / 4);

	return 1;
}

// [0x21820] [D]
// The junction ahead of a position driving in lane (direction 0-3): the junction, its entry
// flags (JFLAG_TRAFFIC_LIGHTS for traffic lights), the distance ahead and along the road, the
// cell's type and height. Returns 0 on a road, 1 in a junction (junction only), -1 off the map
// or on an empty cell.
int ROADS_GetNextJunction(int x, int z, char lane, CIV_ROUTE_DATA *pRouteData)
{
	int cellX;
	int cellZ;
	int region;
	int index;
	short roadCell;
	int mapInfo;
	ROAD *road;
	int entry;
	JUNCTION *junction;
	ROADBOUNDS *bounds;
	int distance;

	pRouteData->junction = -1;
	pRouteData->road = -1;
	pRouteData->field_12 = 0;
	pRouteData->flags = 0;

	cellX = ROAD_CELL_X(x);
	cellZ = ROAD_CELL_Z(z);

	if (!ROAD_CELL_VALID(cellX, cellZ))
		return -1;

	index = ROAD_INDEX(cellX, cellZ);
	region = ROAD_REGION(cellX, cellZ);

	roadCell = RoadMapDataRegions[region][index];
	mapInfo = RoadMapInfoRegions[region][index];

	pRouteData->distAlongSegment = INT_MAX;
	pRouteData->distAhead = INT_MAX;

	if (roadCell == ROAD_NONE)
		return -1;

	if (roadCell & ROAD_JUNCTION)
	{
		pRouteData->junction = roadCell & ROAD_JUNCTION_MASK;
		return 1;
	}

	pRouteData->type = (mapInfo >> 16) & ROAD_INFO_TYPE_HDG_MASK;
	pRouteData->height = mapInfo;

	road = &Roads[roadCell];
	pRouteData->road = roadCell;

	entry = headings[lane];

	if (Junctions[road->JunctionA].JunctionEntry[entry].ViaRoad == roadCell)
		pRouteData->junction = road->JunctionA;
	else
		pRouteData->junction = road->JunctionB;

	junction = &Junctions[pRouteData->junction];
	pRouteData->flags = junction->JunctionEntry[entry].JunctionFlags;

	if (junction->Type == JUNCTION_TRAFFIC_LIGHTS)
		pRouteData->flags = JFLAG_TRAFFIC_LIGHTS;

	bounds = &RoadBounds[roadCell];

	switch (lane)
	{
		case 0:
			distance = MAP_HALF_CELL - (MAP_CELL_SIZE * bounds->y1 + z);
			break;
		case 1:
			distance = MAP_CELL_SIZE * (bounds->x2 + 1) - MAP_HALF_CELL - x;
			break;
		case 2:
			distance = MAP_CELL_SIZE * (bounds->y2 + 1) - MAP_HALF_CELL + z;
			break;
		case 3:
			distance = x - (MAP_CELL_SIZE * bounds->x1 - MAP_HALF_CELL);
			break;
		default:
			distance = 0;
			break;
	}

	pRouteData->distAhead = distance;
	pRouteData->distAlongSegment = MAP_CELL_SIZE * road->Length - distance;

	return 0;
}

// [0x21BEC] [D]
void ROADS_InitTrafficLights(void)
{
	JunctionLightsTimer = LIGHT_LONG_PERIOD;
	JunctionLightsNS = 1;
	JunctionLightsWE = 3;
	JunctionLightsChanged = 0;
}

// [0x21C10] [D]
// Steps the traffic lights of all junctions: phases 1-4; phases 1 and 3 last
// LIGHT_LONG_PERIOD frames, the others LIGHT_SHORT_PERIOD.
void ROADS_ControlTrafficLights(void)
{
	if (--JunctionLightsTimer == 0)
	{
		if (++JunctionLightsNS > TRAFFIC_LIGHT_PHASES)
			JunctionLightsNS = 1;

		if (++JunctionLightsWE > TRAFFIC_LIGHT_PHASES)
			JunctionLightsWE = 1;

		if (JunctionLightsNS == 1 || JunctionLightsNS == 3)
			JunctionLightsTimer = LIGHT_LONG_PERIOD;
		else
			JunctionLightsTimer = LIGHT_SHORT_PERIOD;
	}

	JunctionLightsChanged++;
}

// [0x21CA8] [D]
// Points SurfacePtrs[type] at each surface model of the surface lump (OrigSurfaceData: a count,
// then the SURFACEINFO records with their polygons).
void ROADS_InitSurfaceLookup(void)
{
	SURFACEINFO *surface;
	int count;
	int i;

	surface = (SURFACEINFO *)(OrigSurfaceData + sizeof(int));
	Getlong((char *)&count, OrigSurfaceData);

	for (i = MAX_SURFACE_TYPES - 1; i >= 0; i--)
		SurfacePtrs[i] = NULL;

	for (i = 0; i < count; i++)
	{
		SurfacePtrs[surface->type] = surface;
		surface = (SURFACEINFO *)((char *)surface + sizeof(SIPOLY) * surface->numpolys + sizeof(SURFACEINFO));
	}
}

// [0x21D54] [D]
// Marks the junctions with two roads (bends).
void ROADS_CalculateBends(void)
{
	JUNCTION *junction;
	int numRoads;
	int i;

	junction = Junctions;

	for (i = 0; i < NumJunctions; i++, junction++)
	{
		numRoads = junction->JunctionEntry[0].ViaRoad != -1;

		if (junction->JunctionEntry[1].ViaRoad != -1)
			numRoads++;

		if (junction->JunctionEntry[2].ViaRoad != -1)
			numRoads++;

		if (junction->JunctionEntry[3].ViaRoad != -1)
			numRoads++;

		junction->JWH = numRoads == 2;
	}
}

// [0x21DE8] [D]
// Marks the one-way roads (all lanes one way): ISONEWAY_SPECIAL + the direction of the lanes;
// 0 for two-way roads.
void ROADS_InitOneWayRoads(void)
{
	int mask;
	int road;

	for (road = 0; road < NumRoads; road++)
	{
		mask = lanes[Roads[road].NumLanes];

		if ((Roads[road].LaneDirs & mask) == 0)
			Roads[road].IsOneWay = ISONEWAY_SPECIAL + (ROAD_RUNS_ACROSS(road) ? 3 : 2);
		else if ((Roads[road].LaneDirs & mask) == mask)
			Roads[road].IsOneWay = ISONEWAY_SPECIAL + (ROAD_RUNS_ACROSS(road) ? 1 : 0);
		else
			Roads[road].IsOneWay = 0;
	}
}

// [0x21F5C] [D]
// For every road: the number of lanes leaving through each side (direction 0-3) and the
// corner cell of that side (bounds), from the road's lane boxes.
// NOTE: the original reads the box entries 1-3 as shorts (the low halves of the ints).
void ROADS_InitLaneLookup(void)
{
	ROAD_LANE_INFO *info;
	int box[4];
	int across;
	int road;

	/* NOTE: ROADS_GetLaneBox leaves box unchanged for a side the road does not run to, so the
	   original keeps the previous box there (uninitialised stack for road 0). */
	box[0] = box[1] = box[2] = box[3] = 0;

	info = RoadLaneInfo;

	for (road = 0; road < NumRoads; road++, info++)
	{
		across = ROAD_RUNS_ACROSS(road);

		ROADS_GetLaneBox(road, 0, box);
		info->lanes[0] = across ? 0 : (short)box[2] - box[0] + 1;
		info->bounds[0].x = box[0];
		info->bounds[0].y = -(short)box[3];

		ROADS_GetLaneBox(road, 1, box);
		info->lanes[1] = across ? (short)box[3] - (short)box[1] + 1 : 0;
		info->bounds[1].x = box[0];
		info->bounds[1].y = -(short)box[1];

		ROADS_GetLaneBox(road, 2, box);
		info->lanes[2] = across ? 0 : (short)box[2] - box[0] + 1;
		info->bounds[2].x = box[2];
		info->bounds[2].y = -(short)box[1];

		ROADS_GetLaneBox(road, 3, box);
		info->lanes[3] = across ? (short)box[3] - (short)box[1] + 1 : 0;
		info->bounds[3].x = box[2];
		info->bounds[3].y = -(short)box[3];
	}
}
