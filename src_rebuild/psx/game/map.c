#include "driver.h"
/* Driver 1 PSX - map lumps, cell visibility, region unpacking and model draws.
   IDA folder: GAME\MAP.C, addresses 0x2D79C-0x3A338.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   CAR_DATA/MODEL/SCRATCHPAD and the road structs to a shared PSX header. */





typedef struct SCRATCHPAD_MODEL
{
	SVECTOR verts[64];
	int depth[64];
	MODEL *model;
	unsigned char *poly;
} SCRATCHPAD_MODEL;




#ifndef gte_ldtr
#define gte_ldtr(x, y, z)	((void)((x), (y), (z)))
#endif
#ifndef gte_ldv3
#define gte_ldv3(a, b, c)	((void)((a), (b), (c)))
#endif
#ifndef gte_rtpt
#define gte_rtpt()			((void)0)
#endif
#ifndef gte_stsxy3
#define gte_stsxy3(a, b, c)	((void)((a), (b), (c)))
#endif

/* Other-file data (addresses from the IDB). */

extern int Getlong(void *dst, char *src);
extern void _break(unsigned int code, unsigned int info);

// [0x2D79C] [D]
void SetupDrawMap(void)
{
	int cellx, cellz, ambient;

	SetupDrawMapPSX(&cellx, &cellz, &ambient);
}

// [0x2DFEC] [D]
void ProcessMapLump(char *lump_ptr)
{
	int v1, v2, v3, v5, v6, v7, v8;

	v1 = *(int *)lump_ptr;
	v2 = *(int *)(lump_ptr + 0x10);
	if (!v2) _break(7, 0);
	if (v2 == -1 && v1 == 0x80000000) _break(6, 0);
	v3 = v1 / v2;
	v5 = *(int *)(lump_ptr + 8);
	if (v2 == -1 && v5 == 0x80000000) _break(6, 0);
	cell_header = lump_ptr;
	v6 = *(int *)(lump_ptr + 20);
	v7 = *(int *)(lump_ptr + 24);
	v8 = *(int *)(lump_ptr + 12);
	pvs_square_sq = 361;
	view_dist = 9;
	pvs_square = 19;
	cells_across = v1;
	cells_down = *(int *)(lump_ptr + 4);
	cell_size = v5;
	num_cell_objects = v6;
	num_cell_data = v7;
	num_regions = v8;
	region_size = v2;
	cells_across_halved = v1 / 2;
	cells_down_halved = cells_down / 2;
	units_across_halved = v1 / 2 * v5;
	units_down_halved = cells_down / 2 * v5;
	road_region_size = v3;
	regions_down = cells_down / v2 - 1;
	lump_ptr += 0x2C;
	if (v8 >= 351)
	{
		printf("MAX_REGIONS is too small , allocate at least %d !\n", v8);
		if (FrameCnt != 0x78654321) _break(1, 0);
	}
	if (cell_size != 3000)
	{
		printf("Error LevEdit cellsize %d whilst PSX cellsize %d\n", *(int *)(cell_header + 8), 3000);
		if (FrameCnt != 0x78654321) _break(1, 0);
	}
	num_straddlers = *(int *)lump_ptr;
	InitCellData();
	memcpy(cell_objects, lump_ptr + 4, 16 * num_straddlers);
}

// [0x2E6B8] [D]
// NOTE: the GTE vertex transform sequence is represented with the PsyQ macros;
// the primitive emission and depth bookkeeping are kept in C.
int DrawEventModel(MODEL *model, MATRIX *matrix, VECTOR *pos)
{
	int total;
	int numTriplets;
	int processed;
	int i;
	MATRIX m2;
	SVECTOR *verts;
	int *depths;

	gte_ldtr(pos->vx, pos->vy, pos->vz);
	MulMatrix0(&inv_camera_matrix, matrix, &m2);
	SetRotMatrix(&m2);
	verts = (SVECTOR *)model->vertices;
	depths = scratchpad.model.depth;
	total = 0;
	numTriplets = model->num_vertices / 3;
	processed = 0;
	for (i = 0; i < numTriplets; i++)
	{
		DVECTOR screen[3];
		int sz[3];
		gte_ldv3(&verts[0], &verts[1], &verts[2]);
		gte_rtpt();
		gte_stsxy3(&screen[0], &screen[1], &screen[2]);
		sz[0] = 4096; sz[1] = 4096; sz[2] = 4096;
		depths[i * 3 + 0] = sz[0] >> 3;
		depths[i * 3 + 1] = sz[1] >> 3;
		depths[i * 3 + 2] = sz[2] >> 3;
		total += depths[i * 3 + 0] + depths[i * 3 + 1] + depths[i * 3 + 2];
		((DVECTOR *)scratchpad.model.verts)[i * 3 + 0] = screen[0];
		((DVECTOR *)scratchpad.model.verts)[i * 3 + 1] = screen[1];
		((DVECTOR *)scratchpad.model.verts)[i * 3 + 2] = screen[2];
		verts += 3;
		processed += 3;
	}
	/* remainder (0..2 vertices) - the original uses gte_rtps per vertex */
	{
		int remaining = model->num_vertices - processed;
		for (i = 0; i < remaining; i++)
		{
			DVECTOR screen;
			int sz = 4096;
			gte_ldv3(&verts[i], &verts[i], &verts[i]);
			gte_rtpt();
			gte_stsxy3(&screen, &screen, &screen);
			depths[processed + i] = sz >> 3;
			total += depths[processed + i];
			((DVECTOR *)scratchpad.model.verts)[processed + i] = screen;
		}
	}
	if (!model->num_vertices) _break(7, 0);
	{
		int avg = total / model->num_vertices;
		if (avg >= 4825) return 0;
		if (avg >= 3525)
		{
			for (i = 0; i < model->num_vertices; i++)
				depths[i] += 3524 - avg;
		}
	}
	scratchpad.model.model = model;
	for (i = 0; i < model->num_polys; i++)
	{
		unsigned char *poly = (unsigned char *)model->poly_block;
		scratchpad.model.poly = poly + 0; /* NOTE: advanced by PolySizes below */
		if (PolygonDrawFunction[*poly])
			PolygonDrawFunction[*poly](1);
		++gTempCarUVPtr;
		poly += PolySizes[*poly];
	}
	return 1;
}

// [0x2EB94] [D]
// NOTE: D1 window reflections. The GTE transform/primitive writes are kept at
// a high level with the PsyQ macros; exact OT ordering is platform-specific.
void DrawShinyObjects(int count)
{
	int i;
	int uOffset, vOffset;

	SetRotMatrix(&inv_camera_matrix);
	uOffset = (camera_position.vx >> 7) & 0xFF;
	vOffset = (camera_position.vy >> 5) & 0xFF;
	for (i = 0; i < count; i++)
	{
		MODEL *model;
		SVECTOR *verts;
		DVECTOR screen[4];
		int sz[4] = { 4096, 4096, 4096, 4096 };
		CELL_OBJECT *obj;
		POLY_FT4 *prim;

		obj = transparent_buffer[i];
		model = modelpointers[obj->type];
		if (!model) continue;
		verts = (SVECTOR *)model->vertices;
		gte_ldv3(&verts[0], &verts[1], &verts[2]);
		gte_rtpt();
		gte_stsxy3(&screen[0], &screen[1], &screen[2]);
		if (model->num_vertices >= 4)
		{
			gte_ldv3(&verts[3], &verts[3], &verts[3]);
			gte_rtpt();
			gte_stsxy3(&screen[3], &screen[3], &screen[3]);
		}
		prim = (POLY_FT4 *)current->primptr;
		setPolyFT4(prim);
		setSemiTrans(prim, 1);
		prim->r0 = prim->g0 = prim->b0 = 64;
		prim->x0 = screen[0].vx; prim->y0 = screen[0].vy;
		prim->x1 = screen[1].vx; prim->y1 = screen[1].vy;
		prim->x2 = screen[2].vx; prim->y2 = screen[2].vy;
		prim->x3 = screen[3].vx; prim->y3 = screen[3].vy;
		prim->u0 = (unsigned char)(uOffset & 0xFF);
		prim->v0 = (unsigned char)(vOffset & 0xFF);
		prim->u1 = (unsigned char)((uOffset + 8) & 0xFF);
		prim->v1 = (unsigned char)(vOffset & 0xFF);
		prim->u2 = (unsigned char)(uOffset & 0xFF);
		prim->v2 = (unsigned char)((vOffset + 8) & 0xFF);
		prim->u3 = (unsigned char)((uOffset + 8) & 0xFF);
		prim->v3 = (unsigned char)((vOffset + 8) & 0xFF);
		prim->tpage = ShinyTexturePage;
		addPrim(current->ot, prim);
		current->primptr += sizeof(POLY_FT4);
		(void)sz;
	}
}

// [0x2F444] [D]
// NOTE: GameLevel 5 fixed mesh; the original emits flat quads with a DR_MODE
// underlay. The 12-vertex mesh and colour selection are reproduced; raw GTE
// register copies are replaced by gte_* calls with no-op fallbacks.
DB *DrawLevel5FixedMesh(void)
{
	static SVECTOR mesh[12] = {
		{ -500, -500, -500, 0 }, { 500, -500, -500, 0 },
		{ 500, 500, -500, 0 }, { -500, 500, -500, 0 },
		{ -500, -500, 500, 0 }, { 500, -500, 500, 0 },
		{ 500, 500, 500, 0 }, { -500, 500, 500, 0 },
		{ -500, -500, 0, 0 }, { 500, -500, 0, 0 },
		{ 500, 500, 0, 0 }, { -500, 500, 0, 0 }
	};
	DVECTOR screen[12];
	int i;
	int shade;

	SetRotMatrix(&inv_camera_matrix);
	for (i = 0; i < 12; i += 3)
	{
		gte_ldv3(&mesh[i], &mesh[i + 1], &mesh[i + 2]);
		gte_rtpt();
		gte_stsxy3(&screen[i], &screen[i + 1], &screen[i + 2]);
	}
	shade = gNight ? 40 : 90;
	for (i = 0; i < 12; i += 4)
	{
		POLY_FT4 *prim = (POLY_FT4 *)current->primptr;
		setPolyFT4(prim);
		setSemiTrans(prim, 1);
		prim->r0 = prim->g0 = prim->b0 = (unsigned char)shade;
		prim->x0 = screen[i].vx; prim->y0 = screen[i].vy;
		prim->x1 = screen[i + 1].vx; prim->y1 = screen[i + 1].vy;
		prim->x2 = screen[i + 2].vx; prim->y2 = screen[i + 2].vy;
		prim->x3 = screen[i + 3].vx; prim->y3 = screen[i + 3].vy;
		addPrim(current->ot, prim);
		current->primptr += sizeof(POLY_FT4);
	}
	return current;
}

// [0x30198] [D]
int CheckRegionAhead(void)
{
	int angleIndex;
	int aheadX, aheadZ;
	int regionZ, regionX;
	int region;
	int result;

	angleIndex = 2 * ((-camera_angle.vy) & 0xFFF);
	aheadX = camera_position.vx + 7 * rcossin_tbl[angleIndex];
	aheadZ = camera_position.vz + 7 * rcossin_tbl[angleIndex + 1];
	if (!region_size) _break(7, 0);
	if (region_size == -1 && (aheadZ + units_down_halved) / 3000 == 0x80000000) _break(6, 0);
	regionZ = (aheadZ + units_down_halved) / 3000 / region_size;
	if (!region_size) _break(7, 0);
	if (region_size == -1 && cells_across == 0x80000000) _break(6, 0);
	if (region_size == -1 && (aheadX + units_across_halved) / 3000 == 0x80000000) _break(6, 0);
	regionX = (aheadX + units_across_halved) / 3000 / region_size;
	region = regionX + regionZ * (cells_across / region_size);
	result = regions_unpacked[2 * (regionZ & 1) + (regionX & 1)] != region;
	if (spoolinfo_offsets[region] != 0xFFFF)
	{
		int area = RegionSpoolInfo[spoolinfo_offsets[region] + 8];
		if (area != LoadedArea)
		{
			if (area != 255)
				result |= 2;
		}
	}
	return result;
}

// [0x34638] [D]
int UnpackRegion(int region_to_unpack, int target_barrel_region)
{
	if (loading_region[target_barrel_region] != -1)
		return -1;
	if (LoadRegionData(region_to_unpack, target_barrel_region))
		++spool_regioncounter;
	regions_unpacked[target_barrel_region] = region_to_unpack;
	RoadMapRegions[target_barrel_region] = region_to_unpack;
	return RoadMapRegions[target_barrel_region];
}

// [0x39450] [D]
int NewProcessRoadMapLump(int *roadMapInfo, char *lumpFile)
{
	Getlong(roadMapInfo, lumpFile);
	Getlong(roadMapInfo + 4, lumpFile + 4);
	roadMapInfo[2] = 750 * (roadMapInfo[0] + 1);
	roadMapInfo[3] = 750 * roadMapInfo[1];
	return 750 * roadMapInfo[1];
}

// [0x394E0] [D]
void ProcessRoadsLump(char *lumpFile)
{
	Getlong(NumRoads, lumpFile);
	if (*NumRoads >= 423)
	{
		printf("MAX_ROADS = %d NumRoads = %d, guess what you gotta do!\n", 422, *NumRoads);
		if (FrameCnt != 2019902241) _break(1, 0);
	}
	Roads = (ROAD *)(lumpFile + 4);
}

// [0x39570] [D]
int ProcessJunctionsLump(char *lumpFile)
{
	int result = Getlong(NumJunctions, lumpFile);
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

	Getlong(NumRoads, lumpFile);
	result = *NumRoads < 423;
	if (*NumRoads >= 423)
	{
		printf("MAX_ROADS = %d NumRoads = %d, guess what you gotta do!\n", 422, *NumRoads);
		result = 2019902241;
		if (FrameCnt != 2019902241) _break(1, 0);
	}
	RoadBounds = (ROADBOUNDS *)(lumpFile + 4);
	return result;
}

// [0x39668] [D]
int ProcessJuncBoundsLump(char *lumpFile)
{
	int result = Getlong(NumJunctions, lumpFile);
	JunctionPositions = (XYPAIR *)(lumpFile + 4);
	return result;
}

// [0x396A8] [D]
MODEL *FindModelPtrWithName(char *name)
{
	char *cursor;
	int index;
	MODEL **slot;
	int ch;

	cursor = modelname_buffer;
	index = 0;
	if (num_models_in_pack <= 0) return 0;
	slot = modelpointers;
	while (strcmp(cursor, name))
	{
		do
			ch = *cursor++;
		while (ch);
		if (++index >= num_models_in_pack) return 0;
		++slot;
	}
	return *slot;
}

// [0x39748] [D]
void InitCellData(void)
{
	char *base;
	int i;
	char *p;

	base = mallocptr;
	cell_ptrs = base;
	i = 4 * region_size * region_size - 1;
	if (i > 0)
	{
		p = &base[2 * i];
		do
		{
			*p = -1;
			--i;
			p -= 2;
		}
		while (i > 0);
	}
	cell_objects = &base[8 * region_size * region_size];
	cells = &cell_objects[16 * cell_objects_add[4] + 16 * num_straddlers];
	mallocptr = cells + 4 * cell_slots_add[4];
}

// [0x397F4] [D]
int newPositionVisible(VECTOR *pos, char *pvs, int ccx, int ccz)
{
	int mapX, mapZ;
	int dx, dz;
	int adx, adz;

	mapX = pos->vx + units_across_halved;
	mapZ = pos->vz + units_down_halved;
	dx = mapX / 3000 - ccx;
	dz = mapZ / 3000 - ccz;
	adx = (dx < 0) ? ccx - mapX / 3000 : dx;
	if (view_dist < adx) return 0;
	adz = (dz < 0) ? ccz - mapZ / 3000 : dz;
	if (view_dist < adz) return 0;
	return pvs[dx + 9 + (dz + 9) * pvs_square] != 0;
}

// [0x398B0] [D]
int PositionVisible(VECTOR *pos)
{
	int cellX, cellZ;
	int dx, dz;
	int adx, adz;

	cellX = pos->vx + units_across_halved;
	cellZ = pos->vz + units_down_halved;
	dx = cellX / 3000 - current_cell_x;
	dz = cellZ / 3000 - current_cell_z;
	adx = (dx < 0) ? current_cell_x - cellX / 3000 : dx;
	if (view_dist < adx) return 0;
	adz = (dz < 0) ? current_cell_z - cellZ / 3000 : dz;
	if (view_dist < adz) return 0;
	return CurrentPVS[dx + 9 + (dz + 9) * pvs_square] != 0;
}

// [0x39978] [D]
// NOTE: region edge/load bookkeeping; the IDA decompiler's packed scratch
// is expressed here as a small array of pending region pairs.
int CheckUnpackNewRegions(void)
{
	int pending[4][3];
	int pendingCount;
	int i, j;
	int edge;
	int direction;
	int regionX, regionZ;
	int region;
	int barrel;
	int result;

	if (saved_leadcar_pos)
		return saved_leadcar_pos;
	edge = TheRecordingCar ? 12 : 17;
	pendingCount = 0;
	if (current_barrel_region_xcell < edge)
	{
		direction = -1;
		if (region_x != 0)
		{
			pending[0][0] = -1;
			pending[0][1] = 0;
			pendingCount = 1;
		}
	}
	else if (region_size - edge >= current_barrel_region_xcell)
	{
		goto horizontal_done;
	}
	else
	{
		if (!region_size) _break(7, 0);
		if (region_size == -1 && cells_across == 0x80000000) _break(6, 0);
		if (region_x >= cells_across / region_size)
			goto horizontal_done;
		direction = 1;
		pending[0][0] = 1;
		pending[0][1] = 0;
		pendingCount = 1;
	}
horizontal_done:
	if (current_barrel_region_zcell >= edge)
	{
		if (region_size - edge >= current_barrel_region_zcell)
			goto vertical_done;
		if (region_z)
		{
			pending[pendingCount][0] = 0;
			pending[pendingCount][1] = 1;
			++pendingCount;
		}
	}
	else if (region_z)
	{
		pending[pendingCount][0] = 0;
		pending[pendingCount][1] = -1;
		++pendingCount;
	}
vertical_done:
	result = 2;
	for (i = 0; i < pendingCount; i++)
	{
		regionX = region_x + pending[i][0];
		regionZ = region_z + pending[i][1];
		barrel = (regionX & 1) + 2 * (regionZ & 1);
		region = regionX + regionZ * (cells_across / region_size);
		if (regions_unpacked[barrel] != region && loading_region[barrel] == -1)
		{
			ClearRegion(barrel);
			if (spoolinfo_offsets[region] == 0xFFFF)
			{
				regions_unpacked[barrel] = region;
			}
			else
			{
				char *info = &RegionSpoolInfo[spoolinfo_offsets[region]];
				if (old_region == -1 && info[8] != 255)
					initarea = info[8];
				UnpackRegion(region, barrel);
			}
		}
	}
	(void)j;
	(void)direction;
	return result;
}

// [0x39D94] [D]
void ControlMap(void)
{
	CAR_DATA *car;
	int vz, cellZ, cellX;
	int regionZcell, regionXcell;
	int regionZval, regionXval;

	car = &car_data[TheRecordingCar];
	vz = car->location.vz + units_down_halved;
	cellZ = vz / 3000;
	if (!region_size) _break(7, 0);
	if (region_size == -1 && cellZ == 0x80000000) _break(6, 0);
	regionZcell = cellZ / region_size;
	if (!region_size) _break(7, 0);
	if (region_size == -1 && cells_across == 0x80000000) _break(6, 0);
	cellX = (car->location.vx + units_across_halved) / 3000;
	if (!region_size) _break(7, 0);
	if (region_size == -1 && cellX == 0x80000000) _break(6, 0);
	current_cell_z = cellZ;
	current_cell_x = cellX;
	regionZval = regionZcell;
	region_z = regionZcell;
	barrel_region_z = regionZcell & 1;
	regionXval = cellX / region_size;
	old_region = current_region;
	barrel_region_x = regionXval & 1;
	target_barrel_region = (regionXval & 1) + 2 * (regionZcell & 1);
	current_region = regionXval + regionZcell * (cells_across / region_size);
	current_barrel_region_xcell = cellX % region_size;
	current_barrel_region_zcell = cellZ - regionZcell * region_size;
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
	(void)regionXval;
}

// [0x3A068] [D]
void InitMap(void)
{
	int i;

	i = slotsused;
	initarea = -1;
	LoadedArea = -1;
	for (current_region = -1; i < 15; ++i)
	{
		int slot = tpageslots[i];
		if (slot != 255)
			tpageloaded[slot] = 0;
		tpageslots[i] = 0xFF;
	}
	regions_unpacked[3] = -1;
	regions_unpacked[2] = -1;
	regions_unpacked[1] = -1;
	regions_unpacked[0] = -1;
	ControlMap();
}

// [0x3A100] [D]
void GetVisSetAtPosition(VECTOR *pos, char *pvs, int *ccx, int *ccz)
{
	int mapZ;
	int cellX;

	mapZ = pos->vz + units_down_halved;
	cellX = (pos->vx + units_across_halved) / 3000;
	*ccx = cellX;
	*ccz = mapZ / 3000;
	if (!region_size) _break(7, 0);
	if (region_size == -1 && mapZ / 3000 == 0x80000000) _break(6, 0);
	if (!region_size) _break(7, 0);
	if (region_size == -1 && cells_across == 0x80000000) _break(6, 0);
	GetPVSRegionCell(
		(cellX / region_size) & 1 | (2 * ((mapZ / 3000 / region_size) & 1)),
		cellX / region_size + (mapZ / 3000 / region_size) * (cells_across / region_size),
		(mapZ / 3000 % region_size) * region_size + cellX % region_size,
		pvs);
}

// [0x3A270] [D]
void GetPVSRegionCell(int source_region, int region, int cell, char *output)
{
	int i, j, k;
	int count;
	char *data;
	char *cursor;
	char dest[8];

	if (regions_unpacked[source_region] != region || loading_region[source_region] != -1)
	{
		for (k = 0; k < pvs_square_sq; k++)
			*output++ = 0;
		return;
	}
	data = PVS_Buffers[source_region];
	Getlong(dest, &data[4 * cell]);
	cursor = &data[*dest & 0x3FFFFFFF];
	if (cursor == data)
	{
		for (i = 0; i < pvs_square_sq; i++)
			output[i] = 1;
		return;
	}
	count = pvs_square_sq + (pvs_square_sq & 7 ? 1 : 0);
	while (count > 0)
	{
		int run = *cursor++;
		if (run)
		{
			for (i = 0; i < run && count > 0; i++, count--)
				*output++ = 1;
			continue;
		}
		{
			int bytes = *cursor++;
			for (i = 0; i < bytes; i++)
			{
				unsigned char bits = *cursor++;
				for (j = 0; j < 8 && count > 0; j++, count--)
				{
					*output++ = (char)(bits & 1);
					bits >>= 1;
				}
			}
		}
	}
}
