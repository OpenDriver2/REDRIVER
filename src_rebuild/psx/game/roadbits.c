#include "driver.h"
/* Driver 1 PSX - road map lookup, junctions, lanes and traffic lights.
   IDA folder: GAME\ROADBITS.C, addresses 0x20AE4-0x22134.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   JUNCTION/ROAD/ROADBOUNDS/ROAD_LANE_INFO/CIV_ROUTE_DATA to a shared header. */



#define HIWORD(x)	((unsigned short)(((unsigned int)(x)) >> 16))

/* Other-file data (addresses from the IDB). */

extern int Getlong(char *dest, char *source);

// [0x20AE4] [D]
int ROADS_GetDirectionOfTravel(int vx, int vz)
{
	char reverse;
	char steps;
	int cellX, cellZ;
	int result;
	short *roadCell;
	int road;
	short startRoad;
	int entryIndex;
	JUNCTION *junction;

	reverse = 0;
	steps = 0;
	if (!*NumRoads)
		return -1;
	cellX = (vx + RoadMapUnitXMid) / 1500;
	cellZ = (RoadMapUnitZMid + 750 - vz) / 1500;
	if (cellX < 0)
		return -1;
	result = -1;
	if (cellX < RoadMapWidth && cellZ >= 0)
	{
		if (cellZ >= RoadMapHeight)
			return -1;
		roadCell = &(&RoadMapDataRegions[2 * ((regions_down - (cellZ / 60)) & 1)])[(cellX / 60) & 1]
			[60 * (cellZ % 60) + cellX % 60];
		road = *roadCell;
		startRoad = (short)road;
		result = road;
		if ((road & 0xC000) == 0)
		{
			entryIndex = 0;
			junction = &Junctions[Roads[road].JunctionA];
			do
			{
				++entryIndex;
				if (junction->JunctionEntry[0].ViaRoad == road)
					break;
				reverse ^= 1;
				junction = (JUNCTION *)((unsigned char *)junction + 8);
			}
			while (entryIndex < 4);
			while (startRoad == (&RoadMapDataRegions[2 * ((regions_down - (cellZ / 60)) & 1)])[(cellX / 60) & 1]
				[60 * (cellZ % 60) + cellX % 60])
			{
				++steps;
				if (reverse)
					++cellZ;
				else
					++cellX;
			}
			if (Roads[startRoad].LaneDirs & (1 << (Roads[startRoad].NumLanes - steps)))
				return reverse != 0;
			result = 3;
			if (!reverse)
				return 2;
		}
	}
	return result;
}

// [0x20DB4] [D]
// NOTE: `LOWORD(v14) = -1` is a 16-bit truncation of the map-cell word.
int ROADS_FindAdjacentRoad(int x, int z, char dir, ADJACENT_ROAD_INFO *info)
{
	int cellX, cellZ, result;
	short *mapCell;
	int v13, v16, v19, v22;
	unsigned short v14, v17, v20;
	VECTOR position;
	int origin[4], scratchPos[4];

	cellX = (x + RoadMapUnitXMid) / 1500;
	cellZ = (RoadMapUnitZMid + 750 - z) / 1500;
	if (cellX < 0)
		return -1;
	result = -1;
	if (cellX >= RoadMapWidth || cellZ < 0)
		return result;
	if (cellZ < RoadMapHeight)
	{
		mapCell = &(&RoadMapDataRegions[2 * ((regions_down - (cellZ / 60)) & 1)])[(cellX / 60) & 1]
			[60 * (cellZ % 60) + cellX % 60];
		result = -1;
		if (*mapCell == -1)
			return result;
		memset(origin, 0, sizeof(origin));
		origin[0] = x;
		origin[2] = z;
		position.vx = origin[0];
		position.vy = 0;
		position.vz = origin[2];
		position.pad = 0;
		if (dir & 1)
		{
			short *scan = mapCell;
			v13 = 0;
			do
			{
				scan += 60;
				v13 += 1500;
			}
			while (*scan == *mapCell);
			v14 = (unsigned short)scan[60];
			if (v14 >= 0x3C00)
			{
				v14 = 0xFFFF;
			}
			else
			{
				position.vz += v13;
				info->offset.vx = 0;
				info->offset.vy = v13 + 1500;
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
			}
			result = v14;
			if (v14 == 0xFFFF)
			{
				short *back = mapCell;
				v16 = 0;
				do
				{
					back -= 60;
					v16 -= 1500;
				}
				while (*back == *mapCell);
				v17 = (unsigned short)back[-60];
				if (v17 < 0x3C00)
				{
					position.vz += v16;
					info->offset.vx = 0;
					info->offset.vy = v16 - 1500;
					if (!CellEmpty(&position))
					{
						info->gap.clear = 0;
						return v17;
					}
					info->gap.clear = 1;
					info->gap.offset.vx = position.vx;
					info->gap.offset.vy = position.vz;
					return v17;
				}
				v17 = 0xFFFF;
				return v17;
			}
		}
		else
		{
			short *scan = mapCell;
			v19 = 0;
			do
			{
				--scan;
				v19 -= 1500;
			}
			while (*scan == *mapCell);
			v20 = (unsigned short)scan[-1];
			if (v20 >= 0x3C00)
			{
				v20 = 0xFFFF;
			}
			else
			{
				position.vx += v19;
				info->offset.vx = v19 - 1500;
				info->offset.vy = 0;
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
			}
			result = v20;
			if (v20 == 0xFFFF)
			{
				short *forward = mapCell;
				v22 = 0;
				do
				{
					++forward;
					v22 += 1500;
				}
				while (*forward == *mapCell);
				v17 = (unsigned short)forward[1];
				if (v17 < 0x3C00)
				{
					position.vx += v22;
					info->offset.vx = v22 + 1500;
					info->offset.vy = 0;
					if (!CellEmpty(&position))
					{
						info->gap.clear = 0;
						return v17;
					}
					info->gap.clear = 1;
					info->gap.offset.vx = position.vx;
					info->gap.offset.vy = position.vz;
					return v17;
				}
				v17 = 0xFFFF;
				return v17;
			}
		}
		return result;
	}
	return -1;
}

// [0x212F0] [D]
int ROADS_InitRoadMapRegions(void)
{
	int **regionInfo;
	short **regionData;
	char *ptr;
	int *region;
	char *fill;
	char *info;
	int result;

	regionInfo = RoadMapInfoRegions;
	regionData = RoadMapDataRegions;
	ptr = mallocptr;
	region = RoadMapRegions;
	do
	{
		*region = -1;
		*regionData = (short *)ptr;
		for (fill = ptr; fill < ptr + 7200; fill += 2)
			*(short *)fill = 0x4000;
		info = ptr + 7200;
		*regionInfo = (int *)info;
		ClearMem(info, 14400);
		ptr = info + 14400;
		++regionInfo;
		++regionData;
		result = regionInfo < (int **)SurfacePtrs;
		++region;
	}
	while (regionInfo < (int **)SurfacePtrs);
	mallocptr = ptr;
	return result;
}

// [0x213C8] [D]
int ROADS_GetLaneBox(int road, char dir, int *box)
{
	ROADBOUNDS *bounds;
	ROAD *rd;
	int v4;
	int base;
	int *src;
	int count;
	unsigned int laneDirs;
	int laneCount;

	bounds = &RoadBounds[road];
	v4 = bounds->dir;
	rd = &Roads[road];
	if (!v4)
	{
		if (dir == 1)
			return 0;
		if (dir == 3)
			return 0;
	}
	base = 4 * road;
	if (v4 == 1)
	{
		if (dir == 0)
			return 0;
		if (dir == 2)
			return 0;
	}
	src = &RoadBounds->x1 + base + road;
	*box = src[0];
	box[1] = src[1];
	box[2] = src[2];
	box[3] = src[3];
	if (v4)
	{
		count = 0;
		laneDirs = rd->LaneDirs;
		for (laneCount = rd->NumLanes; laneCount; laneCount--)
		{
			if (laneDirs & 1)
				++count;
			laneDirs >>= 1;
		}
		if (dir == 3)
			box[3] -= count;
		else
			box[1] += rd->NumLanes - count;
	}
	else
	{
		count = 0;
		laneDirs = rd->LaneDirs;
		for (laneCount = rd->NumLanes; laneCount; laneCount--)
		{
			if (laneDirs & 1)
				++count;
			laneDirs >>= 1;
		}
		if (dir)
			box[2] -= count;
		else
			*box += rd->NumLanes - count;
	}
	return 1;
}

// [0x21558] [D]
int ROADS_GetRoadOrJunction(int x, int z)
{
	int cellX, cellZ;

	cellX = (x + RoadMapUnitXMid) / 1500;
	cellZ = (RoadMapUnitZMid + 750 - z) / 1500;
	if (cellX < 0)
		return -1;
	if (cellX < RoadMapWidth && cellZ >= 0)
	{
		if (cellZ >= RoadMapHeight)
			return -1;
		return (&RoadMapDataRegions[2 * ((regions_down - (cellZ / 60)) & 1)])[(cellX / 60) & 1]
			[60 * (cellZ % 60) + cellX % 60];
	}
	return -1;
}

// [0x21690] [D]
int ROADS_GetMapInfo(int x, int z)
{
	int cellX, cellZ;

	cellX = (x + RoadMapUnitXMid) / 1500;
	cellZ = (RoadMapUnitZMid + 750 - z) / 1500;
	if (cellX < 0)
		return 0;
	if (cellX < RoadMapWidth && cellZ >= 0)
	{
		if (cellZ >= RoadMapHeight)
			return 0;
		return (&RoadMapInfoRegions[2 * ((regions_down - (cellZ / 60)) & 1)])[(cellX / 60) & 1]
			[60 * (cellZ % 60) + cellX % 60];
	}
	return 0;
}

// [0x217C8] [D]
char ROADS_GetRouteData(int x, int z, ROUTE_DATA *pRouteData)
{
	unsigned int mapInfo;

	mapInfo = (unsigned int)ROADS_GetMapInfo(x, z);
	if (!mapInfo)
		return 0;
	pRouteData->type = (short)(HIWORD(mapInfo) & 0x3FF);
	pRouteData->height = (short)mapInfo;
	pRouteData->objectAngle = (short)(mapInfo >> 30 << 10);
	return 1;
}

// [0x21820] [D]
int ROADS_GetNextJunction(int x, int z, char lane, CIV_ROUTE_DATA *pRouteData)
{
	int cellX, cellZ;
	int result;
	int cellIndex, regionIndex;
	short roadCell;
	int mapInfo;
	ROAD *road;
	int headingIndex;
	JUNCTION *junction;
	int distance;
	ROADBOUNDS *bounds;

	pRouteData->junction = -1;
	pRouteData->road = -1;
	pRouteData->field_12 = 0;
	pRouteData->flags = 0;
	cellX = (x + RoadMapUnitXMid) / 1500;
	cellZ = (RoadMapUnitZMid + 750 - z) / 1500;
	if (cellX < 0)
		return -1;
	result = -1;
	if (cellX < RoadMapWidth && cellZ >= 0)
	{
		if (cellZ >= RoadMapHeight)
			return -1;
		cellIndex = 60 * (cellZ % 60) + cellX % 60;
		regionIndex = ((cellX / 60) & 1) + 2 * ((regions_down - (cellZ / 60)) & 1);
		roadCell = RoadMapDataRegions[regionIndex][cellIndex];
		mapInfo = RoadMapInfoRegions[regionIndex][cellIndex];
		pRouteData->distAlongSegment = 0x7FFFFFFF;
		pRouteData->distAhead = 0x7FFFFFFF;
		if (roadCell == -32768)
			return -1;
		if (roadCell & 0x4000)
		{
			pRouteData->junction = roadCell & 0x3FFF;
			return 1;
		}
		pRouteData->type = (short)(HIWORD(mapInfo) & 0xC3FF);
		pRouteData->height = (short)mapInfo;
		road = &Roads[roadCell];
		pRouteData->road = roadCell;
		headingIndex = headings[lane];
		if (Junctions[road->JunctionA].JunctionEntry[headingIndex].ViaRoad == roadCell)
			pRouteData->junction = road->JunctionA;
		else
			pRouteData->junction = road->JunctionB;
		junction = &Junctions[pRouteData->junction];
		pRouteData->flags = junction->JunctionEntry[headingIndex].JunctionFlags;
		distance = 0;
		if (junction->Type == 1)
			pRouteData->flags = 4;
		bounds = &RoadBounds[roadCell];
		if (lane == 1)
		{
			distance = 1500 * (bounds->x2 + 1) - 750 - x;
		}
		else if (lane >= 2)
		{
			if (lane == 2)
			{
				distance = 1500 * (bounds->y2 + 1) - 750 + z;
			}
			else if (lane != 3)
			{
				pRouteData->distAhead = 0;
				goto done;
			}
			else
			{
				distance = x - (1500 * bounds->x1 - 750);
			}
		}
		else if (lane != 0)
		{
			pRouteData->distAhead = 0;
		done:
			pRouteData->distAlongSegment = 1500 * road->Length - distance;
			return 0;
		}
		else
		{
			distance = -(1500 * bounds->y1 - 750 + z);
		}
		pRouteData->distAhead = distance;
		pRouteData->distAlongSegment = 1500 * road->Length - distance;
		return 0;
	}
	return result;
}

// [0x21BEC] [D]
void ROADS_InitTrafficLights(void)
{
	JunctionLightsTimer = 300;
	JunctionLightsNS = 1;
	JunctionLightsWE = 3;
	JunctionLightsChanged = 0;
}

// [0x21C10] [D]
void ROADS_ControlTrafficLights(void)
{
	int v0;

	if (--JunctionLightsTimer == 0)
	{
		if (++JunctionLightsNS >= 5)
			JunctionLightsNS = 1;
		if (++JunctionLightsWE >= 5)
			JunctionLightsWE = 1;
		v0 = 100;
		if (JunctionLightsNS == 1 || JunctionLightsNS == 3)
			v0 = 300;
		JunctionLightsTimer = v0;
	}
	++JunctionLightsChanged;
}

// [0x21CA8] [D]
void ROADS_InitSurfaceLookup(void)
{
	SURFACEINFO *surface;
	int i;
	SURFACEINFO **slot;
	int count;
	char dest[8];

	surface = (SURFACEINFO *)((unsigned char *)OrigSurfaceData + 4);
	Getlong(dest, OrigSurfaceData);
	for (i = 899, slot = &SurfacePtrs[899]; i >= 0; i--, slot--)
		*slot = 0;
	count = *(int *)dest;
	for (i = 0; i < count; i++, surface = (SURFACEINFO *)((unsigned char *)surface + 0x34 * surface->numpolys + 8))
		SurfacePtrs[surface->type] = surface;
}

// [0x21D54] [D]
void ROADS_CalculateBends(void)
{
	int i;
	char *entry;
	int count;

	i = 0;
	if (*NumJunctions > 0)
	{
		entry = &Junctions->JWH;
		do
		{
			count = entry[7] != -1;
			if (entry[15] != -1) ++count;
			if (entry[23] != -1) ++count;
			if (entry[31] != -1) ++count;
			*entry = count == 2;
			++i;
			entry += 44;
		}
		while (i < *NumJunctions);
	}
}

// [0x21DE8] [D]
void ROADS_InitOneWayRoads(void)
{
	int i;
	int roadIndex;
	int packed;
	int mask;
	JUNCTION *junction;
	int reverse;
	char oneWay;
	ROAD *road;

	i = 0;
	if (*NumRoads <= 0)
		return;
	roadIndex = 0;
	packed = 0;
	while (1)
	{
		mask = lanes[Roads[roadIndex].NumLanes];
		if (Roads[roadIndex].LaneDirs & mask)
			break;
		junction = &Junctions[Roads[packed >> 16].JunctionA];
		reverse = 0;
		if (junction->JunctionEntry[0].ViaRoad != packed >> 16)
			reverse = junction->JunctionEntry[2].ViaRoad != packed >> 16;
		oneWay = -126;
		if (reverse)
			oneWay = -125;
		Roads[roadIndex].IsOneWay = oneWay;
	advance:
		packed += 0x10000;
		++i;
		++roadIndex;
		if (i >= *NumRoads)
			return;
	}
	if ((Roads[roadIndex].LaneDirs & mask) != mask)
	{
		Roads[roadIndex].IsOneWay = 0;
		goto advance;
	}
	junction = &Junctions[Roads[packed >> 16].JunctionA];
	reverse = 0;
	if (junction->JunctionEntry[0].ViaRoad != packed >> 16)
		reverse = junction->JunctionEntry[2].ViaRoad != packed >> 16;
	oneWay = -127;
	if (reverse)
	{
		// NOTE: v8 = Roads, then LABEL_15 with v6 = -127
	}
	else
	{
		oneWay = (char)0x80;
	}
	Roads[roadIndex].IsOneWay = oneWay;
	goto advance;
}

// [0x21F5C] [D]
// NOTE: v6/v7/v8 in the IDA dump are uninitialised stack words; the lane box
// values written through them are kept as locals with a NOTE.
void ROADS_InitLaneLookup(void)
{
	ROAD_LANE_INFO *info;
	int road;
	short *p_y;
	JUNCTION *junction;
	int reverse;
	int box[4];
	short v6 = 0, v7 = 0, v8 = 0;

	info = &RoadLaneInfo;
	road = 0;
	if (*NumRoads > 0)
	{
		p_y = &RoadLaneInfo.bounds[3].y;
		do
		{
			junction = &Junctions[Roads[road].JunctionA];
			reverse = 0;
			if (junction->JunctionEntry[0].ViaRoad != road)
				reverse = junction->JunctionEntry[2].ViaRoad != road;
			ROADS_GetLaneBox(road, 0, box);
			info->lanes[0] = (char)(reverse ? 0 : v7 - box[0] + 1);
			*(p_y - 7) = box[0];
			*(p_y - 6) = -v8;
			ROADS_GetLaneBox(road, 1, box);
			*(p_y - 17) = reverse ? v8 - v6 + 1 : 0;
			*(p_y - 5) = box[1];
			*(p_y - 4) = -v6;
			ROADS_GetLaneBox(road, 2, box);
			*(p_y - 16) = reverse ? 0 : v7 - box[2] + 1;
			*(p_y - 3) = v7;
			*(p_y - 2) = -v6;
			ROADS_GetLaneBox(road, 3, box);
			*(p_y - 15) = reverse ? v8 - v6 + 1 : 0;
			++road;
			*(p_y - 1) = v7;
			++info;
			*p_y = -v8;
			p_y += 10;
		}
		while (road < *NumRoads);
	}
}
