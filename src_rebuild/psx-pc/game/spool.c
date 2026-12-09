#include "driver.h"
/* IDA folder: GAME\SPOOL.C, addresses 0x32DEC-0x357B4.
   Driver 1 PSX - spooling: the queue of region, texture page and model reads
   (psx-pc: from the level file, no CD callbacks) and the unpacking of the spooled region data.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. The layout follows
   REDRIVER2's spool.c where D1 matches it.
   NOTE: the MSVC division guards (_break 6/7) of the IDA output are omitted.
   Spool types: 0 regions, 1 texture pages, 2 sound bank (never queued), 3 misc (area models). */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */


/* Data owned by this file: the IDB types and initial values, in address order. */
int LoadingArea;	/* 0x969E8 */
int spoolpos_reading;	/* 0x969EC */
int spoolpos_writing;	/* 0x969F0 */
// NOTE: guess, three zero words between spool.c's and pad.c's small data (0x96A00 = 9 follows,
// before gDualShockMax); nothing reads them and the owner file is ambiguous
static int spool_unused_969F4;	/* 0x969F4 */
static int spool_unused_969F8;	/* 0x969F8 */
static int spool_unused_969FC;	/* 0x969FC */
int nTPchunks;	/* 0x97208 */
// NOTE: guess, the spool_unused_* words below lie between this file's small common data and
// nothing references them; the linker mixes other files' items into this range, so the owner
// file is ambiguous
static int spool_unused_97214;	/* 0x97214 */
RECT16 tpage_send;	/* 0x97218 */
int new_area_location;	/* 0x97230 */
int spoolpos;	/* 0x97234 */
char *model_spool_buffer;	/* 0x97238 */
SXYPAIR *Music_And_AmbientOffsets;	/* 0x9723C */
static int spool_unused_97240;	/* 0x97240 */
int loadbank_write;	/* 0x97244 */
int models_ready;	/* 0x97248 */
char *packed_cell_pointers;	/* 0x9724C */
int tsetpos;	/* 0x97250 */
char *RegionSpoolInfo;	/* 0x97254 */
short *unpack_roadm_dest;	/* 0x97258 */
short *unpack_roadm_src;	/* 0x9725C */
int spoolseek;	/* 0x97260 */
int NumAreas;	/* 0x97264 */
int loadbank_read;	/* 0x97268 */
static int spool_unused_9726C;	/* 0x9726C */
u_char *AreaTPages;	/* 0x97270 */
static int spool_unused_97278;	/* 0x97278 */
int spool_regioncounter;	/* 0x9727C */
static int spool_unused_97284;	/* 0x97284 */
static int spool_unused_97288;	/* 0x97288 */
short loading_region[4];	/* 0x9728C */
AreaDataStr *AreaData;	/* 0x97294 */
int unpack_cellptr_flag;	/* 0x972A0 */
int unpack_roadmap_flag;	/* 0x972A4 */
int unpack_roadinfo_flag;	/* 0x972A8 */
unsigned short *spoolinfo_offsets;	/* 0x972AC */
int spoolcounter;	/* 0x972B0 */
int tsetcounter;	/* 0x972B4 */
static int spool_unused_972B8;	/* 0x972B8 */
int spool_regionpos;	/* 0x972BC */
static int spool_unused_972C4;	/* 0x972C4, after map.c's LoadedArea (0x972C0) */
int *unpack_roadi_dest;	/* 0x972C8 */
int *unpack_roadi_src;	/* 0x972CC */
unsigned short *newmodels;	/* 0x972D0 */
int spoolactive;	/* 0x972D4 */
int spoolerror;	/* 0x972D8 */
// NOTE: guess, 64 unreferenced bytes between cd_sprite and spooldata
static int spool_unused_A7B64[16];	/* 0xA7B64 */
SPOOLQ spooldata[48];	/* 0xA7BA4 */
SPL_REGIONINFO_D1 spool_regioninfo[8];	/* 0xA7EA4 */
int unpack_cellptr_tbl[3];	/* 0xA7F44 */
int tsetinfo[32];	/* 0xA7F50 */
int cell_slots_add[5];	/* 0xAA7D4 */
// NOTE: unnamed in the IDB: ProcessSpoolInfoLump fills it with -1 and nothing reads it; it is not
// the map's regions_unpacked (0xA8024).
static int dword_AAF90[4];	/* 0xAAF90 */
int cell_objects_add[5];	/* 0xAB040 */

// [0x334B4] [D] [A]
// NOTE: psx-pc: the spool reads the whole queue at once (UpdateSpoolPC), so spoolactive is 0 here;
// the PSX wait for the CD with the CD icon is left out.
void CheckValidSpoolData(void)
{
	if (models_ready != 0)
		init_spooled_models();
}

// [0x33604] [D] [A]
// NOTE: psx-pc: REDRIVER2 SIMPLE_SPOOL - UpdateSpoolPC reads the whole queue from the level file;
// the PSX CD reading is left out.
void UpdateSpool(void)
{
	UpdateSpoolPC();
}

// [0x337D4] [D]
void InitSpooling(void)
{
	int i;

	for (i = 0; i < 4; i++)
	{
		loading_region[i] = -1;
		ClearRegion(i);
	}

	spoolactive = 0;
	spoolpos = 0;
	loadbank_write = 0;
	loadbank_read = 0;
	tsetcounter = 0;
	tsetpos = 0;
	spool_regioncounter = 0;
	spool_regionpos = 0;
	unpack_cellptr_flag = 0;
	unpack_roadinfo_flag = 0;
	unpack_roadmap_flag = 0;
	models_ready = 0;
	spoolseek = 0;
	spoolerror = 0;
	spoolcounter = 0;
}

// [0x33870] [D] [A]
// The texture page buffer at model_spool_buffer + 0xA000: chunk 0 (the CLUTs, read to
// +0x4000) then four 4-sector chunks of the page in the 0x2000-byte double buffer.
// NOTE: [A] psx-pc: the CLUTs and the page chunks go to the texture store (LoadClutImage,
// LoadTPageImage, Engine/3dfx/tset.c) instead of LoadImage.
void SendTPage(void)
{
	int tpage2send;
	int slot;
	int old;
	int npalettes;
	int i;
	char *tpagebuf;
	u_int *clutptr;
	RECT16 cluts;

	tpagebuf = model_spool_buffer + 0xA000;

	tpage2send = tsetinfo[tsetpos * 2];
	slot = tsetinfo[tsetpos * 2 + 1];

	if (nTPchunks == 0)
	{
		if (slot != tpageloaded[tpage2send] - 1)
		{
			npalettes = *(int *)(tpagebuf + 0x4000);

			tpage_send.x = slot_tpagepos[slot].vx;
			tpage_send.y = slot_tpagepos[slot].vy;
			tpage_send.w = 64;
			tpage_send.h = 64;

			cluts.x = slot_clutpos[slot].vx;
			cluts.y = slot_clutpos[slot].vy;
			cluts.w = 64;
			cluts.h = npalettes / 4 + 1;

			LoadClutImage(&cluts, tpagebuf + 0x4004);

			clutptr = (u_int *)texture_cluts[tpage2send];

			for (i = 0; i < npalettes; i += 4)
			{
				clutptr[0] = getClut(cluts.x + 16, cluts.y) << 16 | getClut(cluts.x, cluts.y);
				clutptr[1] = getClut(cluts.x + 48, cluts.y) << 16 | getClut(cluts.x + 32, cluts.y);
				clutptr += 2;

				cluts.y++;
			}

			texture_pages[tpage2send] = getTPage(0, 0, tpage_send.x, tpage_send.y);
		}
	}
	else
	{
		if (slot != tpageloaded[tpage2send] - 1)
		{
			LoadTPageImage(&tpage_send, tpagebuf + 0x2000 * (loadbank_write & 1));
			tpage_send.y += tpage_send.h;
		}

		if (nTPchunks == 4)
		{
			old = tpageslots[slot];
			tpageslots[slot] = tpage2send;

			/* NOTE: [A] a free slot holds 0xFF; the original then clears tpageloaded[255],
			   a byte past the array */
			if (old != 0xFF)
				tpageloaded[old] = 0;

			tpageloaded[tpage2send] = slot + 1;

			tsetpos++;

			if (tsetpos == tsetcounter)
			{
				tsetcounter = 0;
				tsetpos = 0;
			}
		}
	}
}

// [0x33AF8] [D]
void SpoolSYNC(void)
{
	while (spoolactive != 0)
		;
}

// [0x33B10] [D]
void LoadInAreaTSets(int area)
{
	unsigned char *tpages;
	int ntpages_to_load;
	int i, j;
	int slot;
	int offset;
	int availableslots[16];
	int navailable;
	SPOOLQ *next;

	tpages = AreaTPages + area * 16;
	ntpages_to_load = AreaData[area].num_tpages;
	navailable = 0;

	/* the slots that are free or hold a page this area does not use */
	for (i = slotsused; i < 15; i++)
	{
		if (tpageslots[i] != 0xFF)
		{
			for (j = 0; j < ntpages_to_load; j++)
			{
				if (tpageslots[i] == tpages[j])
					break;
			}

			if (j != ntpages_to_load)
				continue;
		}

		availableslots[navailable++] = i;
	}

	offset = AreaData[area].gfx_offset;

	for (i = 0; i < ntpages_to_load; i++)
	{
		if (tpageloaded[*tpages] != 0)
		{
			slot = tpageloaded[*tpages] - 1;
		}
		else
		{
			if (navailable <= 0)
				return;

			slot = availableslots[--navailable];
		}

		tsetinfo[tsetcounter * 2 + 1] = slot;

		next = &spooldata[spoolcounter++];
		next->type = 1;
		next->data = 0;
		next->sector = citylumps[GameLevel][3].x / CDSECTOR_SIZE + offset;
		next->nsectors = 17;
		next->addr = model_spool_buffer + 0xA000;
		next->func = SendTPage;

		offset += 17;

		tsetinfo[tsetcounter * 2] = *tpages++;
		tsetcounter++;
	}
}

// [0x33E54] [D]
// The area models spooled to model_spool_buffer: each is a size word and the MODEL;
// newmodels (the last sector) holds the count and the model numbers.
void init_spooled_models(void)
{
	char *addr;
	int nmodels;
	int i;
	int size;
	MODEL *model;
	MODEL *parent;

	addr = model_spool_buffer;
	models_ready = 0;

	nmodels = *newmodels++;

	for (i = 0; i < nmodels; i++)
	{
		size = *(int *)addr;
		model = (MODEL *)(addr + 4);

		modelpointers[newmodels[i]] = model;

		if (model->instance_number == -1)
		{
			if (model->collision_block != 0)
				model->collision_block += (int)model;

			model->vertices += (int)model;
			model->point_normals += (int)model;
			model->normals += (int)model;
		}
		else
		{
			parent = modelpointers[model->instance_number];

			if (parent->collision_block != 0)
				model->collision_block = parent->collision_block;

			model->vertices = parent->vertices;
			model->normals = parent->normals;
			model->point_normals = parent->point_normals;
		}

		model->poly_block += (int)model;

		addr = (char *)model + size;
	}

	LoadingArea = 0;
}

// [0x33F5C] [D]
void SetupModels(void)
{
	if (old_region == -1)
		init_spooled_models();
	else
		models_ready = 1;
}

// [0x33F9C] [D]
// Starts loading the area of the current region, or the connected area whose border
// the player approaches.
void CheckLoadAreaData(int cellx, int cellz)
{
	Spool *spoolptr;
	int i;
	int load;
	int area;
	int nAreas;
	int force_load_boundary;
	SPOOLQ *next;

	load = 0;
	spoolptr = (Spool *)(RegionSpoolInfo + spoolinfo_offsets[current_region]);

	if (old_region == -1 && spoolptr->super_region != 0xFF)
	{
		area = spoolptr->super_region;
	}
	else
	{
		nAreas = spoolptr->num_connected_areas;

		if (old_region == -1)
			LoadedArea = -1;
		else if (spoolptr->super_region != 0xFF || nAreas == 0)
			return;

		force_load_boundary = 13;

		if (TheRecordingCar == 0)
			force_load_boundary = 15;

		for (i = 0; i < nAreas; i++)
		{
			if (LoadedArea != (spoolptr->connected_areas[i] & 0x3F))
			{
				new_area_location = spoolptr->connected_areas[i] >> 6;

				if (new_area_location == 0)
					load = region_size - force_load_boundary < cellz;
				else if (new_area_location == 1)
					load = region_size - force_load_boundary < cellx;
				else if (new_area_location == 2)
					load = cellz < force_load_boundary;
				else if (new_area_location == 3)
					load = cellx < force_load_boundary;
			}

			if (load)
				break;
		}

		if (i != nAreas)
		{
			area = spoolptr->connected_areas[i] & 0x3F;
		}
		else
		{
			if (LoadedArea != -1 || initarea == -1)
				return;

			area = initarea;
		}
	}

	LoadedArea = area;
	LoadingArea = 1;

	LoadInAreaTSets(area);

	newmodels = (unsigned short *)(model_spool_buffer + (AreaData[LoadedArea].model_size - 1) * CDSECTOR_SIZE);

	next = &spooldata[spoolcounter++];
	next->type = 3;
	next->data = 0;
	next->sector = citylumps[GameLevel][3].x / CDSECTOR_SIZE + AreaData[LoadedArea].model_offset;
	next->nsectors = AreaData[LoadedArea].model_size;
	next->addr = model_spool_buffer;
	next->func = SetupModels;
}

// [0x34204] [D]
void ClearRegion(int target_region)
{
	int i;
	unsigned short *cellptr;
	short *roadm;
	int *roadi;
	int *pvs;

	roadm = RoadMapDataRegions[target_region];
	roadi = RoadMapInfoRegions[target_region];

	cellptr = cell_ptrs + target_region * region_size * region_size;

	for (i = region_size * region_size; i != 0; i--)
		*cellptr++ = 0xFFFF;

	for (i = 3600; i != 0; i--)
	{
		*roadm++ = -1;
		*roadi++ = 0x38000000;
	}

	pvs = (int *)PVS_Buffers[target_region];

	for (i = 900; i != 0; i--)
		*pvs++ = 0;
}

// [0x342D4] [D]
// Queues a region: road map, road info, packed cell pointers, cells, cell objects and
// the PVS, in their order on the CD.
int LoadRegionData(int region, int target_region)
{
	Spool *spoolptr;
	int base;
	int offset;
	char *roadmap_buffer;
	SPOOLQ *next;
	SPL_REGIONINFO_D1 *info;

	loading_region[target_region] = region;

	spoolptr = (Spool *)(RegionSpoolInfo + spoolinfo_offsets[region]);
	roadmap_buffer = PVS_Buffers[target_region];

	base = citylumps[GameLevel][3].x / CDSECTOR_SIZE;
	offset = spoolptr->offset;

	next = &spooldata[spoolcounter++];
	next->type = 0;
	next->data = 0;
	next->sector = base + offset;
	next->nsectors = spoolptr->roadm_size;
	next->addr = roadmap_buffer;
	next->func = GotRoadMapDataRegion;
	offset += spoolptr->roadm_size;

	next = &spooldata[spoolcounter++];
	next->type = 0;
	next->data = 0;
	next->sector = base + offset;
	next->nsectors = spoolptr->roadh_size;
	next->addr = roadmap_buffer + 4096;
	next->func = GotRoadMapInfoRegion;
	offset += spoolptr->roadh_size;

	next = &spooldata[spoolcounter++];
	next->type = 0;
	next->data = 0;
	next->sector = base + offset;
	next->nsectors = spoolptr->cell_data_size[1];
	next->addr = packed_cell_pointers;
	next->func = NULL;
	offset += spoolptr->cell_data_size[1];

	next = &spooldata[spoolcounter++];
	next->type = 0;
	next->data = 0;
	next->sector = base + offset;
	next->nsectors = spoolptr->cell_data_size[0];
	next->addr = (char *)(cells + cell_slots_add[target_region]);
	next->func = NULL;
	offset += spoolptr->cell_data_size[0];

	next = &spooldata[spoolcounter++];
	next->type = 0;
	next->data = 0;
	next->sector = base + offset;
	next->nsectors = spoolptr->cell_data_size[2];
	next->addr = cell_objects + sizeof(CELL_OBJECT) * (num_straddlers + cell_objects_add[target_region]);
	next->func = NULL;
	offset += spoolptr->cell_data_size[2];

	next = &spooldata[spoolcounter++];
	next->type = 0;
	next->data = 0;
	next->sector = base + offset;
	next->nsectors = spoolptr->pvs_size;
	next->addr = PVS_Buffers[target_region];
	next->func = GotRegion;
	offset += spoolptr->pvs_size;

	info = &spool_regioninfo[spool_regioncounter];
	info->region_to_unpack = region;
	info->target_barrel_region = target_region;
	info->cell_addr = packed_cell_pointers;
	info->roadm_addr = roadmap_buffer;
	info->roadi_addr = roadmap_buffer + 4096;
	info->nsectors = offset - spoolptr->offset;

	return 1;
}

// [0x346C8] [D]
// Lump layout (ints): model buffer sectors, the music/ambient table, the areas
// (AreaDataStr[n], tpages[n][16]), the 4 barrel regions' cell slots, cell objects
// and PVS sizes, the region offsets (ushort[n]), then the region spool info.
char *ProcessSpoolInfoLump(SXYPAIR *lumpData)
{
	int *lump;
	char *ptr;
	char *pvs;
	int size;
	int i;
	int slots_count;
	int objects_count;
	int *sizes;

	lump = (int *)lumpData;

	size = lump[0] * CDSECTOR_SIZE;

	if (size < 0x10000)
		size = 0x10000;

	model_spool_buffer = mallocptr;
	pvs = mallocptr + size;
	mallocptr = pvs;

	ptr = (char *)(lump + 1);

	Music_And_AmbientOffsets = (SXYPAIR *)(ptr + 4);
	ptr += *(int *)ptr + 4;

	NumAreas = *(int *)ptr;
	AreaData = (AreaDataStr *)(ptr + 4);
	AreaTPages = (u_char *)(ptr + 4 + NumAreas * sizeof(AreaDataStr));
	ptr = (char *)AreaTPages + NumAreas * 16;

	sizes = (int *)ptr;
	slots_count = 0;
	objects_count = 0;

	for (i = 0; i < 4; i++)
	{
		PVS_Buffers[i] = pvs;
		dword_AAF90[i] = -1;
		cell_slots_add[i] = slots_count;
		cell_objects_add[i] = objects_count;

		slots_count += sizes[i];
		objects_count += sizes[i + 4];
		pvs += (sizes[i + 8] + 2047) & ~2047;
	}

	ptr += 48;

	cell_slots_add[4] = slots_count;
	cell_objects_add[4] = objects_count;

	mallocptr = pvs;

	spoolinfo_offsets = (unsigned short *)(ptr + 4);
	ptr += *(int *)ptr * 2 + 4;

	RegionSpoolInfo = ptr + 4;

	return RegionSpoolInfo;
}

// [0x3490C] [D]
void GotRegion(void)
{
	int target_barrel_region;

	Unpack_CellPtrs();

	target_barrel_region = spool_regioninfo[spool_regionpos++].target_barrel_region;
	loading_region[target_barrel_region] = -1;

	if (spool_regionpos == spool_regioncounter)
	{
		spool_regioncounter = 0;
		spool_regionpos = 0;
	}
}

// [0x35394] [D] [A]
// NOTE: psx-pc: no CD mode to set and no CD error to check.
void StartSpooling(void)
{
	if (spoolcounter == 0 || spoolactive != 0)
		return;

	spoolactive = 1;
	UpdateSpool();

	if (FastForward != 0)
		SpoolSYNC();
}

// [0x3542C] [D]
// The road map of the region being unpacked: (count, value) shorts runs; -1 first = empty.
void GotRoadMapDataRegion(void)
{
	SPL_REGIONINFO_D1 *spool;
	short *src;
	short *dest;
	int count;
	int run;
	short value;

	unpack_roadmap_flag = 0;

	spool = &spool_regioninfo[spool_regionpos];

	dest = RoadMapDataRegions[spool->target_barrel_region];
	src = (short *)spool->roadm_addr;

	unpack_roadm_src = src;
	unpack_roadm_dest = dest;

	count = 3600;

	if (*src == -1)
	{
		while (count-- != 0)
			*dest++ = -1;

		return;
	}

	do
	{
		run = *src++;
		value = *src++;
		count -= run;

		while (run-- > 0)
			*dest++ = value;
	}
	while (count > 0);
}

// [0x354D8] [D]
// The road info of the region being unpacked: (count, value) int runs.
void GotRoadMapInfoRegion(void)
{
	SPL_REGIONINFO_D1 *spool;
	int *src;
	int *dest;
	int count;
	int run;
	int value;

	spool = &spool_regioninfo[spool_regionpos];

	src = (int *)spool->roadi_addr;
	dest = RoadMapInfoRegions[spool->target_barrel_region];

	count = 3600;
	unpack_roadinfo_flag = 0;

	unpack_roadi_src = src;
	unpack_roadi_dest = dest;

	do
	{
		run = *src++;
		value = *src++;
		count -= run;

		while (run-- != 0)
			*dest++ = value;
	}
	while (count != 0);
}

// [0x35558] [D]
// Packed cell pointers: int region, int mode, then mode 0 none, 1 a ushort per cell,
// 2 a 16-bit presence mask per 16 cells followed by the present cells' ushorts.
int unpack_cellpointers(void)
{
	int mode;
	int target_barrel_region;
	int num_cells;
	int i;
	unsigned short *dest;
	unsigned short *src;
	unsigned short ptr;
	unsigned int bitpos;
	unsigned int pcode;

	unpack_cellptr_flag = 0;

	target_barrel_region = unpack_cellptr_tbl[1];
	mode = *(int *)(unpack_cellptr_tbl[2] + 4);
	src = (unsigned short *)(unpack_cellptr_tbl[2] + 8);

	num_cells = region_size * region_size;
	dest = cell_ptrs + target_barrel_region * num_cells;

	if (mode == 0)
	{
		for (i = 0; i < num_cells; i++)
			dest[i] = 0xFFFF;
	}
	else if (mode == 1)
	{
		for (i = 0; i < num_cells; i++)
		{
			ptr = *src++;

			if (ptr != 0xFFFF)
				ptr += cell_slots_add[target_barrel_region];

			dest[i] = ptr;
		}
	}
	else if (mode == 2)
	{
		bitpos = 0x8000;
		pcode = *src++;

		for (i = 0; i < num_cells; i++)
		{
			if (pcode & bitpos)
				ptr = *src++ + cell_slots_add[target_barrel_region];
			else
				ptr = 0xFFFF;

			bitpos >>= 1;
			dest[i] = ptr;

			if (bitpos == 0)
			{
				bitpos = 0x8000;
				pcode = *src++;
			}
		}
	}
	else
	{
		printError("Ulp!!! error\n");

		if (FrameCnt != 0x78654321)
			trap(0x400);
	}

	/* NOTE: the original returns a leftover register; no caller uses it */
	return mode;
}

// [0x3575C] [D]
void Unpack_CellPtrs(void)
{
	SPL_REGIONINFO_D1 *spool;

	spool = &spool_regioninfo[spool_regionpos];

	unpack_cellptr_tbl[0] = spool->region_to_unpack;
	unpack_cellptr_tbl[1] = spool->target_barrel_region;
	unpack_cellptr_tbl[2] = (int)spool->cell_addr;

	unpack_cellpointers();
}

// [A] REDRIVER2 SIMPLE_SPOOL: the PC reads the whole queue at once with loadsectorsPC (the
// level file), running the same buffer steps as the CD callbacks.
int UpdateSpoolPC(void)
{
	SPOOLQ *current;
	int sector;

	for (; spoolpos_reading < spoolcounter; spoolpos_reading++)
	{
		current = &spooldata[spoolpos_reading];
		sector = current->sector;

		switch (current->type)
		{
			case 0:		// regions
			case 3:		// misc
				loadsectorsPC(current->addr, sector, current->nsectors);

				if (current->func != NULL)
					current->func();
				break;
			case 1:		// a texture page: the CLUT sector, then 4 chunks of 4 sectors
				nTPchunks = 0;
				loadsectorsPC(current->addr + 0x4000, sector, 1);
				sector++;
				SendTPage();

				for (nTPchunks = 1; nTPchunks < 5; nTPchunks++)
				{
					loadsectorsPC(current->addr + 0x2000 * (loadbank_write & 1), sector, 4);
					sector += 4;
					SendTPage();

					loadbank_write++;
					loadbank_read++;
				}
				break;
		}
	}

	spoolcounter = 0;
	spoolpos_reading = 0;
	spoolpos_writing = 0;
	spoolactive = 0;

	return 1;
}
