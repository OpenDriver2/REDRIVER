#include "driver.h"
/* IDA folder: GAME\MAP.C, addresses 0x2DFEC-0x3A338.
   Driver 1 PSX - map lumps, the cell regions around the player and the PVS.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   NOTE: ProcessMapLump and CheckRegionAhead lie inside the DRAW.C address range but stay here
   (map.c in PC and REDRIVER2 too).
   NOTE: the MSVC division guards (_break 6/7) of the IDA output are omitted. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
#include "../sound/xmcompat.h"

/* Data owned by this file: the IDB types and initial values, in address order. */
int NumRoads;	/* 0x967A8 */
int NumJunctions;	/* 0x967AC */
int cells_across = 1000;	/* 0x96A24 */
int cells_down = 1000;	/* 0x96A28 */
int cell_size = 2;	/* 0x96A2C */
XYPAIR *JunctionPositions;	/* 0x9703C */
JUNCTION *Junctions;	/* 0x97040 */
ROAD *Roads;	/* 0x97044 */
char *OrigSurfaceData;	/* 0x97048 */
ROADBOUNDS *RoadBounds;	/* 0x9704C */
char *cell_header;	/* 0x9708C */
CELL_DATA *cells;	/* 0x970D4 */
unsigned short *cell_ptrs;	/* 0x970E0 */
char *cell_objects;	/* 0x97108 */
int LoadedArea;	/* 0x972C0 */
int current_cell_x;	/* 0x972FC */
int current_cell_z;	/* 0x97300 */
int num_regions;	/* 0x97304 */
int region_x;	/* 0x9730C */
int region_z;	/* 0x97314 */
int current_barrel_region_zcell;	/* 0x9731C */
int current_barrel_region_xcell;	/* 0x97320 */
int old_region;	/* 0x97324 */
unsigned char target_barrel_region;	/* 0x97328 */
int current_region;	/* 0x9732C */
int region_size;	/* 0x9733C */
int initarea;	/* 0x97344 */
int num_cell_data;	/* 0x97348 */
int num_straddlers;	/* 0x97350 */
int view_dist;	/* 0x9735C */
int pvs_square;	/* 0x97364 */
int units_down_halved;	/* 0x97368 */
int cells_down_halved;	/* 0x9736C */
int regions_down;	/* 0x97374 */
int road_region_size;	/* 0x9737C */
int num_cell_objects;	/* 0x97384 */
int cells_across_halved;	/* 0x97394 */
int units_across_halved;	/* 0x97398 */
int pvs_square_sq;	/* 0x973A8 */
unsigned int RoadMapRegions[4];	/* 0x9E734 */
char CurrentPVS[7996];	/* 0xA80C4 */
char *PVS_Buffers[4];	/* 0xAA7E8 */

// [0x2DFEC] [D]
void ProcessMapLump(char *lump_ptr)
{
	cell_header = lump_ptr;

	pvs_square_sq = 361;
	view_dist = 9;
	pvs_square = 19;

	cells_across = *(int *)(lump_ptr + 0);
	cells_down = *(int *)(lump_ptr + 4);
	cell_size = *(int *)(lump_ptr + 8);
	num_regions = *(int *)(lump_ptr + 12);
	region_size = *(int *)(lump_ptr + 16);
	num_cell_objects = *(int *)(lump_ptr + 20);
	num_cell_data = *(int *)(lump_ptr + 24);

	cells_across_halved = cells_across / 2;
	cells_down_halved = cells_down / 2;

	units_across_halved = cells_across_halved * cell_size;
	units_down_halved = cells_down_halved * cell_size;

	road_region_size = cells_across / region_size;
	regions_down = cells_down / region_size - 1;

	lump_ptr += 0x2C;

	if (num_regions >= 351)
	{
		printError("MAX_REGIONS is too small , allocate at least %d !\n", num_regions);
		if (FrameCnt != 0x78654321)
			trap(0x400);
	}

	if (cell_size != 3000)
	{
		printError("Error LevEdit cellsize %d whilst PSX cellsize %d\n", *(int *)(cell_header + 8), 3000);
		if (FrameCnt != 0x78654321)
			trap(0x400);
	}

	num_straddlers = *(int *)lump_ptr;

	InitCellData();
	memcpy(cell_objects, lump_ptr + 4, sizeof(CELL_OBJECT) * num_straddlers);
}

// [0x30198] [D]
// Bit 1: the region 7 units ahead of the camera is not unpacked; bit 2: its area is not loaded.
int CheckRegionAhead(void)
{
	int angle;
	int cellx;
	int cellz;
	int regx;
	int regz;
	int region;
	int result;
	int area;

	angle = -camera_angle.vy & 0xFFF;
	cellx = (camera_position.vx + 7 * rcossin_tbl[angle * 2] + units_across_halved) / 3000;
	cellz = (camera_position.vz + 7 * rcossin_tbl[angle * 2 + 1] + units_down_halved) / 3000;
	regx = cellx / region_size;
	regz = cellz / region_size;
	region = regx + regz * (cells_across / region_size);

	result = regions_unpacked[(regx & 1) + (regz & 1) * 2] != region;

	if (spoolinfo_offsets[region] != 0xFFFF)
	{
		area = ((Spool *)(RegionSpoolInfo + spoolinfo_offsets[region]))->super_region;

		if (area != LoadedArea && area != 0xFF)
			result |= 2;
	}

	return result;
}

// [0x34638] [D]
int UnpackRegion(int region_to_unpack, int target_barrel_region)
{
	if (loading_region[target_barrel_region] != -1)
		return -1;

	if (LoadRegionData(region_to_unpack, target_barrel_region) != 0)
		spool_regioncounter++;

	regions_unpacked[target_barrel_region] = region_to_unpack;
	RoadMapRegions[target_barrel_region] = region_to_unpack;

	/* NOTE: the original returns &RoadMapRegions ($v0 left from the store); no caller uses it */
	return 1;
}

// [0x39450] [D] [A]
// NOTE: [A] the only caller passes &RoadMapWidth, and the original writes RoadMapHeight,
// RoadMapUnitXMid and RoadMapUnitZMid as roadMapInfo[1..3] (they follow it at 0x9E718..0x9E720).
// Here they are separate globals, so the lump goes through a local array and is stored by name.
int NewProcessRoadMapLump(int *roadMapInfo, char *lumpFile)
{
	int info[4];

	Getlong((char *)&info[0], lumpFile);
	Getlong((char *)&info[1], lumpFile + 4);

	info[2] = 750 * (info[0] + 1);
	info[3] = 750 * info[1];

	(void)roadMapInfo;
	RoadMapWidth = info[0];
	RoadMapHeight = info[1];
	RoadMapUnitXMid = info[2];
	RoadMapUnitZMid = info[3];
	return info[3];
}

// [0x394E0] [D]
void ProcessRoadsLump(char *lumpFile)
{
	Getlong((char *)&NumRoads, lumpFile);

	if (NumRoads >= 423)
	{
		printError("MAX_ROADS = %d NumRoads = %d, guess what you gotta do!\n", 422, NumRoads);
		if (FrameCnt != 0x78654321)
			trap(0x400);
	}

	Roads = (ROAD *)(lumpFile + 4);
}

// [0x39570] [D]
int ProcessJunctionsLump(char *lumpFile)
{
	int result;

	result = Getlong((char *)&NumJunctions, lumpFile);
	Junctions = (JUNCTION *)(lumpFile + 4);

	return result;
}

// [0x395B0] [D]
void ProcessSurfaceLump(char *lumpFile)
{
	OrigSurfaceData = lumpFile;
	ROADS_InitSurfaceLookup();
}

// [0x395D8] [D]
int ProcessRoadBoundsLump(char *lumpFile)
{
	int result;

	Getlong((char *)&NumRoads, lumpFile);
	result = NumRoads < 423;

	if (NumRoads >= 423)
	{
		printError("MAX_ROADS = %d NumRoads = %d, guess what you gotta do!\n", 422, NumRoads);
		result = 0x78654321;
		if (FrameCnt != 0x78654321)
			trap(0x400);
	}

	RoadBounds = (ROADBOUNDS *)(lumpFile + 4);

	return result;
}

// [0x39668] [D]
int ProcessJuncBoundsLump(char *lumpFile)
{
	int result;

	result = Getlong((char *)&NumJunctions, lumpFile);
	JunctionPositions = (XYPAIR *)(lumpFile + 4);

	return result;
}

// [0x396A8] [D]
MODEL *FindModelPtrWithName(char *name)
{
	char *str;
	int i;

	str = modelname_buffer;

	for (i = 0; i < num_models_in_pack; i++)
	{
		if (strcmp(str, name) == 0)
			return modelpointers[i];

		while (*str++ != 0)
			;
	}

	return NULL;
}

// [0x39748] [D]
void InitCellData(void)
{
	int i;

	cell_ptrs = (unsigned short *)mallocptr;

	/* NOTE: the original loop stops at i > 0, so cell_ptrs[0] is never cleared */
	for (i = 4 * region_size * region_size - 1; i > 0; i--)
		cell_ptrs[i] = 0xFFFF;

	cell_objects = mallocptr + 8 * region_size * region_size;
	cells = (CELL_DATA *)(cell_objects + sizeof(CELL_OBJECT) * (cell_objects_add[4] + num_straddlers));
	mallocptr = (char *)(cells + cell_slots_add[4]);
}

// [0x397F4] [D]
int newPositionVisible(IVECTOR *pos, char *pvs, int ccx, int ccz)
{
	int dx;
	int dz;

	dx = (pos->vx + units_across_halved) / 3000 - ccx;
	dz = (pos->vz + units_down_halved) / 3000 - ccz;

	if (ABS(dx) > view_dist || ABS(dz) > view_dist)
		return 0;

	return pvs[dx + 9 + (dz + 9) * pvs_square] != 0;
}

// [0x398B0] [D]
int PositionVisible(IVECTOR *pos)
{
	int dx;
	int dz;

	dx = (pos->vx + units_across_halved) / 3000 - current_cell_x;
	dz = (pos->vz + units_down_halved) / 3000 - current_cell_z;

	if (ABS(dx) > view_dist || ABS(dz) > view_dist)
		return 0;

	return CurrentPVS[dx + 9 + (dz + 9) * pvs_square] != 0;
}

// [0x39978] [D]
int CheckUnpackNewRegions(void)
{
	unsigned short sort;
	unsigned short *destsort;
	unsigned short *srcsort;
	int x, z;
	int i, j;
	int sortcount;
	int leftright_unpack;
	int topbottom_unpack;
	int target_region;
	int region_to_unpack;
	int num_regions_to_unpack;
	int force_load_boundary;
	AREA_LOAD_INFO regions_to_unpack[3];
	SVECTOR sortregions[4];
	unsigned short sortorder[4];

	leftright_unpack = 0;
	topbottom_unpack = 0;
	num_regions_to_unpack = 0;

	if (saved_leadcar_pos != 0)
		return saved_leadcar_pos;

	force_load_boundary = 12;

	if (TheRecordingCar == 0)
		force_load_boundary = 17;

	if (current_barrel_region_xcell < force_load_boundary)
	{
		if (region_x != 0)
		{
			leftright_unpack = 1;
			num_regions_to_unpack = 1;
			regions_to_unpack[0].xoffset = -1;
			regions_to_unpack[0].zoffset = 0;
		}
	}
	else if (region_size - force_load_boundary < current_barrel_region_xcell)
	{
		if (region_x < cells_across / region_size)
		{
			leftright_unpack = 2;
			num_regions_to_unpack = 1;
			regions_to_unpack[0].xoffset = 1;
			regions_to_unpack[0].zoffset = 0;
		}
	}

	if (current_barrel_region_zcell < force_load_boundary)
	{
		if (region_z != 0)
		{
			topbottom_unpack = 1;
			regions_to_unpack[num_regions_to_unpack].xoffset = 0;
			regions_to_unpack[num_regions_to_unpack].zoffset = -1;
			num_regions_to_unpack++;
		}
	}
	else if (region_size - force_load_boundary < current_barrel_region_zcell && region_z != 0)
	{
		topbottom_unpack = 2;
		regions_to_unpack[num_regions_to_unpack].xoffset = 0;
		regions_to_unpack[num_regions_to_unpack].zoffset = 1;
		num_regions_to_unpack++;
	}

	if (num_regions_to_unpack == 2)
	{
		if (topbottom_unpack == 1)
		{
			regions_to_unpack[2].xoffset = leftright_unpack == 1 ? -1 : 1;
			regions_to_unpack[2].zoffset = -1;
		}
		else
		{
			regions_to_unpack[2].xoffset = leftright_unpack == 1 ? -1 : 1;
			regions_to_unpack[2].zoffset = 1;
		}

		num_regions_to_unpack = 3;
	}

	for (i = 0, sortcount = 0; i < num_regions_to_unpack; i++)
	{
		x = regions_to_unpack[i].xoffset;
		z = regions_to_unpack[i].zoffset;

		target_region = ((region_x + x) & 1) + ((region_z + z) & 1) * 2;
		region_to_unpack = current_region + x + z * (cells_across / region_size);

		if (region_to_unpack != regions_unpacked[target_region] && loading_region[target_region] == -1)
		{
			ClearRegion(target_region);

			if (spoolinfo_offsets[region_to_unpack] == 0xFFFF)
			{
				regions_unpacked[target_region] = region_to_unpack;
			}
			else
			{
				Spool *spoolptr = (Spool *)(RegionSpoolInfo + spoolinfo_offsets[region_to_unpack]);

				if (old_region == -1 && spoolptr->super_region != 0xFF)
					initarea = spoolptr->super_region;

				sortregions[sortcount].vx = region_to_unpack;
				sortregions[sortcount].vy = target_region;
				sortregions[sortcount].vz = spoolptr->offset;

				sortorder[sortcount] = sortcount;
				sortcount++;
			}
		}
	}

	/* load the regions in the order of their CD offset */
	for (i = 0; i < sortcount; i++)
	{
		srcsort = sortorder + i;
		destsort = sortorder + i + 1;

		for (j = i + 1; j < sortcount; j++)
		{
			sort = *srcsort;

			if (sortregions[*destsort].vz < sortregions[*srcsort].vz)
			{
				*srcsort = *destsort;
				*destsort = sort;
			}

			destsort++;
		}

		UnpackRegion(sortregions[sortorder[i]].vx, sortregions[sortorder[i]].vy);
	}

	/* NOTE: the original returns its loop flag ($v0); no caller uses it */
	return 2;
}

// [0x39D94] [D]
void ControlMap(void)
{
	CAR_DATA *cp;
	int cellx;
	int cellz;

	cp = &car_data[TheRecordingCar];

	cellx = (cp->location.vx + units_across_halved) / 3000;
	cellz = (cp->location.vz + units_down_halved) / 3000;

	current_cell_x = cellx;
	current_cell_z = cellz;

	region_x = cellx / region_size;
	region_z = cellz / region_size;

	barrel_region_x = region_x & 1;
	barrel_region_z = region_z & 1;

	old_region = current_region;

	target_barrel_region = (region_x & 1) + (region_z & 1) * 2;
	current_region = region_x + region_z * (cells_across / region_size);

	current_barrel_region_xcell = cellx % region_size;
	current_barrel_region_zcell = cellz - region_z * region_size;

	if (old_region == -1)
	{
		UnpackRegion(current_region, target_barrel_region);

		barrelRegionOrigins[target_barrel_region][0] = 3000 * region_x * region_size - units_across_halved;
		barrelRegionOrigins[target_barrel_region][1] = 3000 * region_z * region_size - units_down_halved;
	}

	CheckUnpackNewRegions();

	if (old_region == current_region || old_region == -1)
		CheckLoadAreaData(current_barrel_region_xcell, current_barrel_region_zcell);

	current_cell_x = (camera_position.vx + units_across_halved) / 3000;
	current_cell_z = (camera_position.vz + units_down_halved) / 3000;

	StartSpooling();
}

// [0x3A068] [D]
void InitMap(void)
{
	int i;

	initarea = -1;
	LoadedArea = -1;
	current_region = -1;

	for (i = slotsused; i < 15; i++)
	{
		if (tpageslots[i] != 0xFF)
			tpageloaded[tpageslots[i]] = 0;

		tpageslots[i] = 0xFF;
	}

	regions_unpacked[3] = -1;
	regions_unpacked[2] = -1;
	regions_unpacked[1] = -1;
	regions_unpacked[0] = -1;

	ControlMap();
}

// [0x3A100] [D]
void GetVisSetAtPosition(IVECTOR *pos, char *pvs, int *ccx, int *ccz)
{
	int cellx;
	int cellz;
	int regx;
	int regz;

	cellx = (pos->vx + units_across_halved) / 3000;
	cellz = (pos->vz + units_down_halved) / 3000;

	*ccx = cellx;
	*ccz = cellz;

	regx = cellx / region_size;
	regz = cellz / region_size;

	GetPVSRegionCell(
		(regx & 1) | (regz & 1) * 2,
		regx + regz * (cells_across / region_size),
		(cellz % region_size) * region_size + cellx % region_size,
		pvs);
}

// [0x3A270] [D]
// The PVS of a cell: runs of set bytes (8 per count) and bit-packed bytes.
void GetPVSRegionCell(int source_region, int region, int cell, char *output)
{
	char *bp;
	unsigned char *cp;
	int count;
	int runs;
	int bytes;
	int bits;
	int i;
	int dest;

	if (regions_unpacked[source_region] != region || loading_region[source_region] != -1)
	{
		for (i = 0; i < pvs_square_sq; i++)
			output[i] = 0;

		return;
	}

	bp = PVS_Buffers[source_region];

	Getlong((char *)&dest, bp + cell * 4);
	cp = (unsigned char *)bp + (dest & 0x3FFFFFFF);

	if (cp == (unsigned char *)bp)
	{
		for (i = 0; i < pvs_square_sq; i++)
			output[i] = 1;

		return;
	}

	count = pvs_square_sq;

	if (count & 7)
		count++;

	while (count != 0)
	{
		runs = *cp++;
		count -= runs * 8;

		while (runs-- != 0)
		{
			for (i = 0; i < 8; i++)
				*output++ = 1;
		}

		if (count == 0)
			break;

		bytes = *cp++;

		while (bytes-- != 0)
		{
			bits = *cp++;

			/* NOTE: as in the original, reaching count 0 ends only the current byte */
			for (i = 0; i < 8; i++)
			{
				*output++ = bits & 1;

				if (--count == 0)
					break;

				bits >>= 1;
			}
		}
	}
}
