#include "driver.h"
/* Driver 1 PSX - CD spooling: region/texture/soundbank queues and callbacks.
   IDA folder: GAME\SPOOL.C, addresses 0x32DEC-0x357F8.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   SPOOLQ/SPL_REGIONINFO_D1/AreaDataStr/MODEL to a shared PSX type header. */







#define HIBYTE(x)	((unsigned char)(((unsigned short)(x)) >> 8))
#define HIBYTE_L(x)	(((unsigned char *)&(x))[1])

/* Other-file data (addresses from the IDB). */
extern char __param[8], __result[8];		/* 0x971E0, 0x971E8 */
extern CdlLOC pos_dummy;
extern int DVECTOR_dummy;

#define CB(f)	((void *)(f))
extern void *CdReadyCallbackGet(void);
extern void SelectDataCallback(int type);

// [0x32DEC] [D]
void test_changemode(void)
{
	SPOOLQ *current;
	char *addr;
	int type;

	current = &spooldata[spoolpos_reading];
	if (spoolpos_reading == spoolcounter)
	{
		switch_spooltype = 0;
		CdReadyCallback(0);
		CdControlF(9, 0);
	}
	else if (current_sector == current->sector)
	{
		addr = current->addr;
		switch_spooltype = 1;
		target_address = addr;
		type = current->type;
		if (type == 1)
		{
			nTPchunks_reading = 0;
			nTPchunks_writing = 0;
			sectors_to_read = 17;
			sectors_this_chunk = 1;
			ntpages = tsetcounter;
			target_address = addr + 0x4000;
			CdReadyCallback(CB(ready_cb_textures));
		}
		else if (type >= 2)
		{
			if (type == 2)
			{
				sample_chunk = 0;
				nTPchunks_reading = 0;
				nTPchunks_writing = 0;
				sectors_this_chunk = 2;
				sectors_to_read = current->nsectors;
				send_bank = current->data;
				target_address = &addr[4096 * (loadbank_read & 1)];
				CdReadyCallback(CB(ready_cb_soundbank));
			}
			else if (type == 3)
			{
				sectors_to_read = current->nsectors;
				CdReadyCallback(CB(ready_cb_misc));
			}
		}
		else if (type == 0)
		{
			sectors_this_chunk = current->nsectors;
			sectors_to_read = spool_regioninfo[spool_regionpos + 1].nsectors;
			CdReadyCallback(CB(ready_cb_regions));
		}
	}
	else
	{
		switch_spooltype = 0;
		CdReadyCallback(0);
	}
}

// [0x32F98] [D]
int check_regions_present(void)
{
	int offsets[4][2];
	int count;
	int i;
	int dx, dz;
	int found;

	count = 0;
	dx = 0;
	dz = 0;
	if (current_barrel_region_xcell < 9)
	{
		int xdir = -1;
		if (!region_x) goto z_axis;
		dx = 1;
		offsets[0][0] = -1;
		offsets[0][1] = 0;
		count = 1;
		goto z_axis;
	}
	if (region_size - 9 < current_barrel_region_xcell)
	{
		if (!region_size) _break(7, 0);
		if (region_size == -1 && cells_across == 0x80000000) _break(6, 0);
		if (region_x < cells_across / region_size)
		{
			dx = 2;
			offsets[0][0] = 1;
			offsets[0][1] = 0;
			count = 1;
		}
	}
z_axis:
	if (current_barrel_region_zcell < 9)
	{
		if (region_z)
		{
			offsets[count][0] = 0;
			offsets[count][1] = -1;
			++count;
		}
	}
	else if (region_size - 9 < current_barrel_region_zcell)
	{
		if (region_z)
		{
			offsets[count][0] = 0;
			offsets[count][1] = 1;
			++count;
		}
	}
	found = 0;
	for (i = 0; i < count; i++)
	{
		int region = current_region + offsets[i][0] + offsets[i][1] * (cells_across / region_size);
		int barrel = 2 * ((region_z + offsets[i][1]) & 1) + ((region_x + offsets[i][0]) & 1);
		if (loading_region[barrel] != -1 && spoolinfo_offsets[region] != 0xFFFF
			&& loading_region[barrel] == region)
			++found;
	}
	if (!LoadingArea)
		return found;
	if (new_area_location == 1)
	{
		if (current_barrel_region_xcell >= 25)
			++found;
		return found;
	}
	if (new_area_location >= 2)
	{
		if (new_area_location == 2)
		{
			if (GameLevel == 1 && current_region == 223 && current_barrel_region_xcell < 10)
				return found;
			if (current_barrel_region_zcell < 6)
				return found;
		}
		else if (new_area_location == 3)
		{
			int near = (GameLevel == 5 && current_region == 72)
				? current_barrel_region_xcell < 5 : current_barrel_region_xcell < 6;
			if (near) return found;
		}
		return found + 1;
	}
	if (!new_area_location && current_barrel_region_zcell >= 25)
		++found;
	return found;
}

// [0x3336C] [D]
void FEInitCdIcon(void)
{
	int i;
	RECT16 rect;

	for (i = 0; i < 14; i++)
		cd_icon[10 + i] &= (unsigned short)~0x8000;
	cd_icon[10] = 0;
	rect.x = 960; rect.y = 427; rect.w = 8; rect.h = 32;
	cd_icon[24] |= 0x8000;
	cd_icon[25] |= 0x8000;
	LoadImage(&rect, &cd_icon[24]);
	HIBYTE_L(cd_sprite.tag) = 9;
	cd_sprite.code = 46;
	cd_sprite.r0 = cd_sprite.g0 = cd_sprite.b0 = 0x80;
	cd_sprite.v0 = cd_sprite.v1 = (unsigned char)-84;
	cd_sprite.u0 = 0; cd_sprite.u1 = 32; cd_sprite.u2 = 0;
	cd_sprite.v2 = (unsigned char)-52; cd_sprite.u3 = 32; cd_sprite.v3 = (unsigned char)-52;
	cd_sprite.clut = GetClut(960, 426);
	cd_sprite.tpage = GetTPage(0, 0, 960, 256);
	cd_sprite.y0 = cd_sprite.y1 = 128;
	cd_sprite.x0 = cd_sprite.x2 = 432;
	cd_sprite.x1 = cd_sprite.x3 = 470;
	cd_sprite.y2 = cd_sprite.y3 = 149;
}

// [0x334B4] [D]
void CheckValidSpoolData(void)
{
	unsigned short first;
	int i;
	unsigned short *slot;
	RECT16 rect;

	if (models_ready)
		init_spooled_models();
	if (spoolactive && check_regions_present())
	{
		StopPadVibration();
		PauseSFX();
		DrawSync(0);
		PutDrawEnv((char *)&last->draw + 0);
		while (spoolactive)
		{
			first = cd_icon[11];
			slot = &cd_icon[11];
			for (i = 1; i < 13; i++, slot++)
				*slot = slot[1];
			cd_icon[i + 10] = first;
			rect.x = 960; rect.y = 426; rect.w = 16; rect.h = 1;
			LoadImage(&rect, &cd_icon[10]);
			DrawPrim(&cd_sprite);
			DrawSync(0);
			VSync(0);
		}
		PutDrawEnv((char *)&current->draw + 0);
		UnPauseSFX();
	}
}

// [0x33604] [D]
void UpdateSpool(void)
{
	SPOOLQ *currentQ;
	int type;
	int sector;
	CdlLOC pos;

	currentQ = &spooldata[spoolpos_reading];
	target_address = currentQ->addr;
	type = currentQ->type;
	if (type == 1)
	{
		spoolseek = 5;
		nTPchunks_reading = 0;
		nTPchunks_writing = 0;
		sectors_to_read = 17;
		sectors_this_chunk = 1;
		ntpages = tsetcounter;
		CdDataCallback(CB(data_cb_textures));
		CdReadyCallback(CB(ready_cb_textures));
		target_address += 0x4000;
	}
	else if (type >= 2)
	{
		if (type == 2)
		{
			spoolseek = 5;
			sample_chunk = 0;
			nTPchunks_reading = 0;
			nTPchunks_writing = 0;
			sectors_this_chunk = 2;
			sectors_to_read = currentQ->nsectors;
			send_bank = currentQ->data;
			CdDataCallback(CB(data_cb_soundbank));
			CdReadyCallback(CB(ready_cb_soundbank));
			target_address += 4096 * (loadbank_read & 1);
		}
		else if (type == 3)
		{
			spoolseek = 5;
			sectors_to_read = currentQ->nsectors;
			CdDataCallback(CB(data_cb_misc));
			CdReadyCallback(CB(ready_cb_misc));
		}
	}
	else if (type == 0)
	{
		spoolseek = 5;
		sectors_this_chunk = currentQ->nsectors;
		sectors_to_read = spool_regioninfo[spool_regionpos].nsectors;
		CdDataCallback(CB(data_cb_regions));
		CdReadyCallback(CB(ready_cb_regions));
	}
	sector = currentQ->sector;
	endchunk = 0;
	switch_spooltype = 0;
	current_sector = sector;
	CdIntToPos(sector, &pos);
	CdControlF(0x1B, &pos);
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

// [0x33870] [D]
void SendTPage(void)
{
	int *tset;
	int tpage;
	int slot;
	int oldSlot;
	unsigned short *clutPtr;
	int i;
	RECT16 cluts;
	int npalettes;

	tset = (int *)&tsetinfo[2 * tsetpos];
	tpage = tset[0];
	slot = tset[1];
	if (nTPchunks)
	{
		if (slot != tpageloaded[tpage] - 1)
		{
			LoadImage(&tpage_send, &model_spool_buffer[0x2000 * (loadbank_write & 1) + 40960]);
			tpage_send.y += tpage_send.h;
		}
		if (nTPchunks == 4)
		{
			oldSlot = tpageslots[slot];
			tpageslots[slot] = tpage;
			tpageloaded[oldSlot] = 0;
			tpageloaded[tpage] = slot + 1;
			if (++tsetpos == tsetcounter)
			{
				tsetcounter = 0;
				tsetpos = 0;
			}
		}
	}
	else if (slot != tpageloaded[tpage] - 1)
	{
		DVECTOR *pos = &slot_tpagepos[slot];
		npalettes = *(int *)(model_spool_buffer + 0x3800);
		tpage_send.x = pos->vx;
		tpage_send.w = 64;
		tpage_send.h = 64;
		tpage_send.y = pos->vy;
		cluts.x = slot_clutpos[slot].vx;
		cluts.w = 64;
		cluts.y = slot_clutpos[slot].vy;
		cluts.h = npalettes / 4 + 1;
		LoadImage(&cluts, model_spool_buffer + 0x3801);
		clutPtr = texture_cluts[tpage];
		for (i = 0; i < npalettes; i += 4, clutPtr += 2)
		{
			*clutPtr = ((unsigned)(cluts.y << 6) | ((cluts.x + 16) >> 4) & 0x3F) << 16
				| (cluts.y << 6) | ((cluts.x >> 4) & 0x3F);
			clutPtr[1] = ((unsigned)(cluts.y << 6) | ((cluts.x + 48) >> 4) & 0x3F) << 16
				| (cluts.y << 6) | (((cluts.x + 32) >> 4) & 0x3F);
			++cluts.y;
		}
		texture_pages[tpage] = ((tpage_send.y & 0x100) >> 4)
			| ((tpage_send.x & 0x3FF) >> 6) | (4 * (tpage_send.y & 0x200));
	}
}

// [0x33AF8] [D]
void SpoolSYNC(void)
{
	while (spoolactive)
		;
}

// [0x33B10] [D]
int LoadInAreaTSets(int area)
{
	int slot;
	int numTpages;
	int freeSlots[16];
	int freeCount;
	int i, j;
	int loaded;
	SPOOLQ *entry;
	int sector;

	slot = slotsused;
	numTpages = AreaData[area].num_tpages;
	freeCount = 0;
	if (slotsused < 15)
	{
		for (i = slotsused; i < 15; i++)
		{
			unsigned char tpage = AreaTPages[16 * area + i - slotsused];
			int used = 0;
			for (j = 0; j < numTpages; j++)
			{
				if (tpageslots[i] == AreaTPages[16 * area + j])
				{
					used = 1;
					break;
				}
			}
			if (tpageslots[i] == 255 || !used)
				freeSlots[freeCount++] = i;
		}
	}
	for (i = 0; i < numTpages; i++)
	{
		int tpage = AreaTPages[16 * area + i];
		loaded = tpageloaded[tpage];
		if (loaded)
			tsetinfo[2 * tsetcounter + 1] = loaded - 1;
		else
		{
			if (freeCount <= 0)
				return tpage;
			--freeCount;
			tsetinfo[2 * tsetcounter + 1] = freeSlots[freeCount];
		}
		entry = &spooldata[spoolcounter];
		sector = citylumps[GameLevel][3].x / 2048 + AreaData[area].gfx_offset + 17 * i;
		entry->type = 1;
		entry->sector = sector;
		entry->nsectors = 17;
		entry->addr = model_spool_buffer + 0xA000;
		entry->func = SendTPage;
		++spoolcounter;
		tsetinfo[2 * tsetcounter] = tpage;
		++tsetcounter;
	}
	return numTpages;
}

// [0x33D18] [D]
void SendSBK(void)
{
	unsigned char *address;
	int *source;
	int i;
	int num;
	SAMPLE_DATA *dest;
	unsigned int slength;

	address = (unsigned char *)&model_spool_buffer[4096 * (loadbank_write & 1) + 0x8000];
	if (sample_chunk)
	{
		slength = 4096;
	}
	else
	{
		source = (int *)&model_spool_buffer[4096 * (loadbank_write & 1) + 32772];
		if (Song_ID != -1)
		{
			StopXM();
			FreeXM();
		}
		num_samples = *source;
		num = 4 * num_samples;
		dest = samples[2];
		for (i = 0; i < num; i++)
		{
			dest->address = *++source;
			dest++;
		}
		address = (unsigned char *)(source + 1);
		spuaddress = bankaddr[send_bank];
		slength = 4088 - 16 * num_samples;
	}
	SpuSetTransferMode(0);
	SpuSetTransferStartAddr(spuaddress);
	SpuWrite(address, (slength + 63) & 0xFFFFFFC0);
	++sample_chunk;
	spuaddress += slength;
}

// [0x33E54] [D]
void init_spooled_models(void)
{
	char *cursor;
	int count;
	unsigned short *index;
	int i;
	MODEL *model;
	int instance;
	MODEL *other;
	int value;

	cursor = model_spool_buffer;
	models_ready = 0;
	count = *newmodels;
	index = newmodels + 1;
	for (i = 0; i < count; i++)
	{
		value = *(int *)cursor;
		model = (MODEL *)(cursor + 4);
		modelpointers[index[i]] = model;
		instance = model->instance_number;
		other = model;
		if (instance == -1)
		{
			int collision = model->collision_block;
			if (collision)
				model->collision_block = (int)((char *)model + collision);
			model->vertices += (int)model;
			int pointNormals = model->point_normals;
			int normals = model->normals;
			model->point_normals = (int)((char *)model + pointNormals);
			model->normals = (int)((char *)model + normals);
		}
		else
		{
			other = modelpointers[instance];
			if (other->collision_block)
				model->collision_block = other->collision_block;
			model->vertices = other->vertices;
			model->normals = other->normals;
			model->point_normals = other->point_normals;
		}
		model->poly_block += (int)model;
		cursor = (char *)model + value;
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
void CheckLoadAreaData(int cellx, int cellz)
{
	char *info;
	int area;
	int count;
	int i;
	int edge;
	int location;
	int found;
	int modelSize;

	info = &RegionSpoolInfo[spoolinfo_offsets[current_region]];
	if (old_region == -1 && info[8] != 255)
	{
		area = info[8];
		goto load_area;
	}
	count = info[9];
	if (old_region == -1)
		LoadedArea = -1;
	else if (info[8] != 255 || !info[9])
		return;
	edge = TheRecordingCar ? 13 : 15;
	found = 0;
	for (i = 0; i < count; i++)
	{
		location = info[i + 2] >> 6;
		if ((info[i + 2] & 0x3F) != LoadedArea)
		{
			new_area_location = location;
			int near = 0;
			if (location == 1)
				near = region_size - edge < cellx;
			else if (location >= 2)
			{
				if (location == 2)
					near = cellz < edge;
				else if (location == 3)
					near = cellx < edge;
			}
			else if (!location)
			{
				near = region_size - edge < cellz;
			}
			if (near)
			{
				found = 1;
				break;
			}
		}
	}
	if (!found)
	{
		if (LoadedArea == -1 && initarea != -1)
		{
			area = initarea;
			goto load_area;
		}
		return;
	}
	area = info[i + 2] & 0x3F;
load_area:
	LoadedArea = area;
	LoadingArea = 1;
	LoadInAreaTSets(area);
	modelSize = AreaData[LoadedArea].model_size;
	newmodels = (unsigned short *)&model_spool_buffer[2048 * modelSize - 2048];
	{
		SPOOLQ *entry = &spooldata[spoolcounter];
		entry->type = 3;
		entry->data = 0;
		entry->sector = citylumps[GameLevel][3].x / 2048 + AreaData[LoadedArea].model_offset;
		entry->nsectors = modelSize;
		entry->addr = model_spool_buffer;
		entry->func = SetupModels;
		++spoolcounter;
	}
}

// [0x34204] [D]
void ClearRegion(int target_region)
{
	short *data;
	int *info;
	int count;
	int i;
	char *pvs;

	data = RoadMapDataRegions[target_region];
	info = RoadMapInfoRegions[target_region];
	count = region_size * region_size;
	for (i = 0; i < count; i++)
		((short *)cell_ptrs)[2 * target_region * count + i] = -1;
	for (i = 0; i < 3600; i++)
	{
		*data++ = -1;
		*info++ = 939524096;
	}
	pvs = PVS_Buffers[target_region];
	for (i = 0; i < 900; i++)
	{
		*pvs = 0;
		pvs += 4;
	}
}

// [0x342D4] [D]
int LoadRegionData(int region, int targetRegion)
{
	SPL_REGIONINFO_D1 *info;
	char *regionInfo;
	int baseSector;
	int sector;
	SPOOLQ *entry;
	int i;

	loading_region[targetRegion] = region;
	regionInfo = &RegionSpoolInfo[spoolinfo_offsets[region]];
	baseSector = citylumps[GameLevel][3].x / 2048 + *(int *)regionInfo;
	sector = baseSector;
	for (i = 0; i < 6; i++)
	{
		int nsectors = *(int *)&regionInfo[8 + 2 * i];
		char *addr;
		void (*func)(void);
		entry = &spooldata[spoolcounter];
		entry->type = 0;
		entry->data = 0;
		entry->sector = sector;
		entry->nsectors = nsectors;
		switch (i)
		{
		case 0: addr = PVS_Buffers[targetRegion]; func = GotRoadMapDataRegion; break;
		case 1: addr = PVS_Buffers[targetRegion] + 4096; func = GotRoadMapInfoRegion; break;
		case 2: addr = packed_cell_pointers; func = 0; break;
		case 3: addr = cells + 4 * cell_slots_add[targetRegion]; func = 0; break;
		case 4: addr = cell_objects + 16 * num_straddlers + 16 * cell_objects_add[targetRegion]; func = 0; break;
		default: addr = PVS_Buffers[targetRegion]; func = GotRegion; break;
		}
		entry->addr = addr;
		entry->func = func;
		sector += nsectors;
		++spoolcounter;
	}
	info = &spool_regioninfo[spool_regioncounter];
	info->region_to_unpack = region;
	info->target_barrel_region = targetRegion;
	info->cell_addr = packed_cell_pointers;
	info->roadm_addr = PVS_Buffers[targetRegion];
	info->roadi_addr = PVS_Buffers[targetRegion] + 4096;
	info->nsectors = sector - baseSector;
	return 1;
}

// [0x346C8] [D]
char *ProcessSpoolInfoLump(SXYPAIR *lumpData)
{
	int size;
	int i;
	char *pvsBase;
	char *cursor;
	int count;
	int cellsCount;
	int slotsCount;

	size = lumpData->x << 11;
	model_spool_buffer = mallocptr;
	cursor = (char *)(lumpData + 1);
	if (size <= 0xFFFF) size = 0x10000;
	pvsBase = mallocptr + size;
	mallocptr += size;
	{
		SXYPAIR first = *(SXYPAIR *)((char *)(lumpData + 1) + 4 + 0);
		Music_And_AmbientOffsets = lumpData + 2;
	}
	{
		char *p = (char *)(lumpData + 2);
		count = *(int *)(p + 4);
		AreaData = (AreaDataStr *)(p + 8);
		AreaTPages = (unsigned char *)(p + 8 + 16 * count);
		cursor = (char *)(AreaTPages + 16 * count);
	}
	NumAreas = count;
	cellsCount = 0;
	slotsCount = 0;
	for (i = 0; i < 4; i++)
	{
		PVS_Buffers[i] = pvsBase;
		regions_unpacked[i] = -1;
		cell_slots_add[i] = slotsCount;
		cell_objects_add[i] = cellsCount;
		{
			int *entry = (int *)cursor;
			slotsCount += entry[0];
			cellsCount += entry[1];
			pvsBase += (entry[2] + 2047) & 0xFFFFF800;
			cursor += 16;
		}
	}
	cell_slots_add[4] = slotsCount;
	cell_objects_add[4] = cellsCount;
	mallocptr = pvsBase;
	spoolinfo_offsets = (unsigned short *)(cursor + 4);
	return cursor + 2 * *(int *)cursor + 8;
}

// [0x34808] [D]
void stopgame(void)
{
	void (*oldCallback)(void);
	unsigned short first;
	int i;
	unsigned short *slot;
	RECT16 rect;

	oldCallback = (void (*)(void))CdReadyCallback(0);
	StopPadVibration();
	PauseSFX();
	DrawSync(0);
	PutDrawEnv((char *)&last->draw + 0);
	while (CdDiskReady(1) != 2)
	{
		first = cd_icon[11];
		slot = &cd_icon[11];
		for (i = 1; i < 13; i++, slot++)
			*slot = slot[1];
		cd_icon[i + 10] = first;
		rect.x = 960; rect.y = 426; rect.w = 16; rect.h = 1;
		LoadImage(&rect, &cd_icon[10]);
		DrawPrim(&cd_sprite);
		DrawSync(0);
		VSync(0);
	}
	PutDrawEnv((char *)&current->draw + 0);
	UnPauseSFX();
	CdReadyCallback(oldCallback);
}

// [0x3490C] [D]
void GotRegion(void)
{
	int barrel;

	Unpack_CellPtrs();
	barrel = spool_regioninfo[spool_regionpos++].target_barrel_region;
	loading_region[barrel] = -1;
	if (spool_regionpos == spool_regioncounter)
	{
		spool_regioncounter = 0;
		spool_regionpos = 0;
	}
}

// [0x3497C] [D]
void data_cb_textures(void)
{
	int type;

	if (!chunk_complete) return;
	chunk_complete = 0;
	nTPchunks = nTPchunks_writing;
	SendTPage();
	if (nTPchunks) ++loadbank_write;
	if (++nTPchunks_writing == 5)
	{
		nTPchunks_writing = 0;
		++spoolpos_writing;
		if (!ntpages)
		{
			if (switch_spooltype)
			{
				switch_spooltype = 0;
				endchunk = 0;
				type = spooldata[spoolpos_writing].type;
				SelectDataCallback(type);
			}
			else
			{
				CdDataCallback(0);
				if (spoolpos_writing == spoolcounter)
				{
					spoolcounter = 0;
					spoolpos_writing = 0;
					spoolpos_reading = 0;
					spoolactive = 0;
				}
				else
				{
					UpdateSpool();
				}
			}
		}
	}
}

// [A]
// NOTE: helper factored from the identical callback-selection blocks in the
// four data_cb_* functions; no behaviour change.
static void SelectDataCallback(int type)
{
	if (type == 1)
		CdDataCallback(CB(data_cb_textures));
	else if (type == 2)
		CdDataCallback(CB(data_cb_soundbank));
	else if (type == 3)
		CdDataCallback(CB(data_cb_misc));
	else if (type == 0)
		CdDataCallback(CB(data_cb_regions));
}

// [0x34B18] [D]
void ready_cb_textures(unsigned char intr, unsigned char *result)
{
	int remaining;
	int sector;

	if (intr == 1)
	{
		CdGetSector(target_address, 512);
		target_address += 2048;
		remaining = sectors_to_read - 1;
		--sectors_this_chunk;
		--sectors_to_read;
		++current_sector;
		if (!sectors_this_chunk)
		{
			if (nTPchunks_reading) ++loadbank_read;
			chunk_complete = 1;
			++nTPchunks_reading;
			if (remaining)
			{
				sectors_this_chunk = 4;
				target_address = spooldata[spoolpos_reading].addr + 0x2000 * (loadbank_read & 1);
			}
			else
			{
				--ntpages;
				++spoolpos_reading;
				if (ntpages)
				{
					sector = spooldata[spoolpos_reading].sector;
					nTPchunks_reading = 0;
					sectors_to_read = 17;
					sectors_this_chunk = 1;
					target_address = sector + 0x4000;
				}
				else
				{
					test_changemode();
				}
			}
		}
	}
	else
	{
		if ((*result & 0x10)) stopgame();
		spoolerror = 60;
		CdIntToPos(current_sector, &pos_dummy);
		CdControlF(0x1B, &pos_dummy);
	}
}

// [0x34C74] [D]
void ready_cb_regions(unsigned char intr, unsigned char *result)
{
	int remaining;

	if (intr == 1)
	{
		CdGetSector(target_address, 512);
		target_address += 2048;
		remaining = sectors_to_read - 1;
		--sectors_this_chunk;
		--sectors_to_read;
		++current_sector;
		if (!sectors_this_chunk)
		{
			chunk_complete = 1;
			++spoolpos_reading;
			if (remaining)
			{
				target_address = spooldata[spoolpos_reading].addr;
				sectors_this_chunk = spooldata[spoolpos_reading].nsectors;
			}
			else
			{
				endchunk = 1;
				test_changemode();
			}
		}
	}
	else
	{
		if ((*result & 0x10)) stopgame();
		spoolerror = 60;
		CdIntToPos(current_sector, &pos_dummy);
		CdControlF(0x1B, &pos_dummy);
	}
}

// [0x34D74] [D]
void data_cb_regions(void)
{
	void (*func)(void);

	if (!chunk_complete) return;
	func = spooldata[spoolpos_writing].func;
	chunk_complete = 0;
	if (func) func();
	++spoolpos_writing;
	if (endchunk)
	{
		if (switch_spooltype)
		{
			switch_spooltype = 0;
			endchunk = 0;
			SelectDataCallback(spooldata[spoolpos_writing].type);
		}
		else
		{
			CdDataCallback(0);
			if (spoolpos_writing == spoolcounter)
			{
				spoolcounter = 0;
				spoolpos_writing = 0;
				spoolpos_reading = 0;
				spoolactive = 0;
			}
			else
			{
				UpdateSpool();
			}
		}
	}
}

// [0x34EE4] [D]
void data_cb_soundbank(void)
{
	if (!chunk_complete) return;
	chunk_complete = 0;
	SendSBK();
	++loadbank_write;
	if (endchunk)
	{
		++spoolpos_writing;
		if (switch_spooltype)
		{
			switch_spooltype = 0;
			endchunk = 0;
			SelectDataCallback(spooldata[spoolpos_writing].type);
		}
		else
		{
			CdDataCallback(0);
			if (spoolpos_writing == spoolcounter)
			{
				spoolcounter = 0;
				spoolpos_writing = 0;
				spoolpos_reading = 0;
				spoolactive = 0;
			}
			else
			{
				UpdateSpool();
			}
		}
	}
}

// [0x35044] [D]
void ready_cb_soundbank(unsigned char intr, unsigned char *result)
{
	int remaining;
	int bank;

	if (intr == 1)
	{
		CdGetSector(target_address, 512);
		target_address += 2048;
		remaining = sectors_to_read - 1;
		--sectors_this_chunk;
		--sectors_to_read;
		++current_sector;
		if (!sectors_this_chunk)
		{
			chunk_complete = 1;
			bank = ++loadbank_read;
			++nTPchunks_reading;
			if (remaining)
			{
				sectors_this_chunk = (remaining < 2) ? remaining : 2;
				target_address = spooldata[spoolpos_reading].addr + 4096 * (bank & 1);
			}
			else
			{
				endchunk = 1;
				++spoolpos_reading;
				test_changemode();
			}
		}
	}
	else
	{
		if ((*result & 0x10)) stopgame();
		spoolerror = 60;
		CdIntToPos(current_sector, &pos_dummy);
		CdControlF(0x1B, &pos_dummy);
	}
}

// [0x35174] [D]
void data_cb_misc(void)
{
	void (*func)(void);

	if (!chunk_complete) return;
	func = spooldata[spoolpos_writing].func;
	chunk_complete = 0;
	if (func) func();
	++spoolpos_writing;
	if (switch_spooltype)
	{
		switch_spooltype = 0;
		endchunk = 0;
		SelectDataCallback(spooldata[spoolpos_writing].type);
	}
	else
	{
		CdDataCallback(0);
		if (spoolpos_writing == spoolcounter)
		{
			spoolcounter = 0;
			spoolpos_writing = 0;
			spoolpos_reading = 0;
			spoolactive = 0;
		}
		else
		{
			UpdateSpool();
		}
	}
}

// [0x352D4] [D]
void ready_cb_misc(unsigned char intr, unsigned char *result)
{
	if (intr == 1)
	{
		CdGetSector(target_address, 512);
		target_address += 2048;
		--sectors_to_read;
		++current_sector;
		if (!sectors_to_read)
		{
			chunk_complete = 1;
			++spoolpos_reading;
			test_changemode();
		}
	}
	else
	{
		if ((*result & 0x10)) stopgame();
		spoolerror = 60;
		CdIntToPos(current_sector, &pos_dummy);
		CdControlF(0x1B, &pos_dummy);
	}
}

// [0x35394] [D]
void StartSpooling(void)
{
	int i;

	if (spoolcounter && !spoolactive)
	{
		__param[0] = 0x80;
		CdControlB(0x0E, __param, __result);
		if (__result[0] & 0x15)
			stopgame();
		spoolactive = 1;
		UpdateSpool();
		for (i = FastForward; i; i = spoolactive)
			;
	}
}

// [0x3542C] [D]
void GotRoadMapDataRegion(void)
{
	SPL_REGIONINFO_D1 *spool;
	short *dest, *src;
	int count;

	unpack_roadmap_flag = 0;
	spool = &spool_regioninfo[spool_regionpos];
	dest = RoadMapDataRegions[spool->target_barrel_region];
	src = (short *)spool->roadm_addr;
	unpack_roadm_src = src;
	unpack_roadm_dest = dest;
	count = 3600;
	if (*src == -1)
	{
		while (count--)
			*dest++ = -1;
	}
	else
	{
		while (count > 0)
		{
			int run = *src++;
			short value = *src++;
			count -= run;
			while (run-- > 0)
				*dest++ = value;
		}
	}
}

// [0x354D8] [D]
void GotRoadMapInfoRegion(void)
{
	SPL_REGIONINFO_D1 *spool;
	int *src, *dest;
	int count;

	spool = &spool_regioninfo[spool_regionpos];
	src = (int *)spool->roadi_addr;
	dest = RoadMapInfoRegions[spool->target_barrel_region];
	count = 3600;
	unpack_roadinfo_flag = 0;
	unpack_roadi_src = src;
	unpack_roadi_dest = dest;
	do
	{
		int run = *src++;
		int value = *src++;
		count -= run;
		while (run-- > 0)
			*dest++ = value;
	}
	while (count);
}

// [0x35558] [D]
int unpack_cellpointers(void)
{
	int mode;
	int barrel;
	int *table;
	int count;
	int i;
	int result;

	unpack_cellptr_flag = 0;
	mode = unpack_cellptr_tbl[0 + 4];
	barrel = unpack_cellptr_tbl[1];
	table = (int *)unpack_cellptr_tbl[2];
	count = region_size * region_size;
	result = count;
	if (!mode)
	{
		for (i = 0; i < count; i++)
			((short *)cell_ptrs)[2 * (barrel * count + i)] = -1;
		return result;
	}
	if (mode == 1)
	{
		for (i = 0; i < count; i++)
		{
			int value = ((unsigned short *)table)[i];
			if (value != 0xFFFF)
				value = (short)((unsigned short)value + cell_slots_add[barrel]);
			((short *)cell_ptrs)[2 * (barrel * count + i)] = (short)value;
		}
		result = 1;
	}
	else if (mode == 2)
	{
		unsigned short mask = 0x8000;
		unsigned short word = ((unsigned short *)table)[0];
		int cursor = 1;
		for (i = 0; i < count; i++)
		{
			int value;
			if (word & mask)
				value = ((unsigned short *)table)[cursor++] + cell_slots_add[barrel];
			else
				value = -1;
			mask >>= 1;
			if (!mask)
			{
				mask = 0x8000;
				word = ((unsigned short *)table)[cursor++];
			}
			((short *)cell_ptrs)[2 * (barrel * count + i)] = (short)value;
		}
		result = 2;
	}
	else
	{
		printf("Ulp!!! error\n");
		result = FrameCnt;
		if (FrameCnt != 2019902241) _break(1, 0);
	}
	return result;
}

// [0x3575C] [D]
void Unpack_CellPtrs(void)
{
	SPL_REGIONINFO_D1 *info = &spool_regioninfo[spool_regionpos];

	unpack_cellptr_tbl[0] = info->region_to_unpack;
	unpack_cellptr_tbl[1] = info->target_barrel_region;
	unpack_cellptr_tbl[2] = (int)info->cell_addr;
	unpack_cellpointers();
}

