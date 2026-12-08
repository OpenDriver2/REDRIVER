#include "driver.h"
/* IDA folder: GAME\SPOOL.C, addresses 0x32DEC-0x357B4.
   Driver 1 PSX - CD spooling: the queue of region, texture page, sound bank and model
   reads, their CD callbacks and the unpacking of the spooled region data.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. The layout follows
   REDRIVER2's spool.c where D1 matches it.
   NOTE: the MSVC division guards (_break 6/7) of the IDA output are omitted.
   Spool types: 0 regions, 1 texture pages, 2 sound bank, 3 misc (area models). */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */


/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x89104 */
unsigned short cd_icon[288] =
{
	16, 0, 8, 0, 44, 0, 0, 480, 16, 1, 29727, 10405, 11529, 13582, 18797, 23075, 7822, 11990, 24146,
	21999, 18828, 15690, 12519, 10405, 10570, 15855, 524, 0, 0, 0, 8, 32, 0, 0, 65024, 30583, 63351,
	14, 0, 0, 0, 0, 26222, 30583, 34679, 3720, 0, 0, 0, 24064, 26214, 30582, 34935, 39048, 14, 0, 0,
	21984, 26214, 30582, 34935, 39304, 233, 0, 0, 21854, 26213, 30582, 34935, 39304, 3737, 0, 57344,
	21844, 26213, 30582, 34935, 39320, 60073, 0, 19968, 21828, 26197, 30566, 34935, 39320, 43690,
	14, 17408, 21572, 26197, 30566, 34935, 39321, 43690, 11, 17376, 17476, 25941, 30566, 34951,
	43417, 47786, 235, 13104, 17475, 25941, 30566, 34951, 43673, 48042, 187, 13118, 17459, 21844,
	30566, 39047, 43689, 48059, 3771, 13102, 17203, 21828, 65526, 39423, 47786, 48059, 3787, 8738,
	13106, 21571, 65535, 45055, 48042, 52155, 3276, 8738, 8738, 62515, 61183, 65534, 52154, 52428,
	3276, 8465, 8738, 61986, 239, 65504, 52428, 52428, 3549, 4369, 4369, 61713, 239, 65504, 56797,
	56797, 3549, 56797, 56797, 64989, 239, 65504, 4369, 4369, 273, 52701, 52428, 64716, 239, 65504,
	8738, 8738, 273, 52428, 52428, 64187, 61183, 65534, 9012, 8738, 546, 52428, 48059, 43691, 65535,
	20479, 13124, 9011, 546, 48078, 48059, 39594, 65529, 22015, 13380, 13107, 3635, 48062, 43963,
	39338, 30600, 22119, 17477, 13107, 3635, 48048, 43691, 35226, 30600, 22119, 17477, 13124, 51,
	48096, 43690, 35225, 30600, 26215, 17493, 13380, 227, 43776, 39594, 35225, 30584, 26231, 17749,
	17476, 3, 44544, 39594, 34969, 30584, 26231, 17749, 17476, 14, 57344, 39338, 34969, 30584,
	26231, 21846, 58436, 0, 0, 39326, 34953, 30584, 26231, 21846, 3653, 0, 0, 39392, 34953, 30584,
	26231, 21862, 229, 0, 0, 40448, 34952, 30584, 26231, 21862, 14, 0, 0, 0, 34958, 30583, 26487,
	3686, 0, 0, 0, 0, 65024, 30583, 63351, 14,
};
int LoadingArea;	/* 0x969E8 */
int spoolpos_reading;	/* 0x969EC */
int spoolpos_writing;	/* 0x969F0 */
// NOTE: guess, three zero words between spool.c's and pad.c's small data (0x96A00 = 9 follows,
// before gDualShockMax); nothing reads them and the owner file is ambiguous
static int spool_unused_969F4;	/* 0x969F4 */
static int spool_unused_969F8;	/* 0x969F8 */
static int spool_unused_969FC;	/* 0x969FC */
char *target_address;	/* 0x971F0 */
int current_sector;	/* 0x971F4 */
int sectors_to_read;	/* 0x971F8 */
int sectors_this_chunk;	/* 0x971FC */
int chunk_complete;	/* 0x97200 */
int switch_spooltype;	/* 0x97204 */
int nTPchunks;	/* 0x97208 */
int nTPchunks_reading;	/* 0x9720C */
int nTPchunks_writing;	/* 0x97210 */
// NOTE: guess, the spool_unused_* words below lie between this file's small common data and
// nothing references them; the linker mixes other files' items into this range, so the owner
// file is ambiguous
static int spool_unused_97214;	/* 0x97214 */
RECT16 tpage_send;	/* 0x97218 */
int ntpages;	/* 0x97220 */
int endchunk;	/* 0x97224 */
int num_samples;	/* 0x97228 */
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
int sample_chunk;	/* 0x97274 */
static int spool_unused_97278;	/* 0x97278 */
int spool_regioncounter;	/* 0x9727C */
int send_bank;	/* 0x97280 */
static int spool_unused_97284;	/* 0x97284 */
static int spool_unused_97288;	/* 0x97288 */
short loading_region[4];	/* 0x9728C */
AreaDataStr *AreaData;	/* 0x97294 */
unsigned int spuaddress;	/* 0x9729C */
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
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_FT4 cd_sprite;	/* 0xA7B3C */
#endif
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

// [0x32DEC] [D]
void test_changemode(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	SPOOLQ *current;

	current = &spooldata[spoolpos_reading];

	if (spoolpos_reading == spoolcounter)
	{
		switch_spooltype = 0;
		CdReadyCallback(NULL);
		CdControlF(CdlPause, NULL);
	}
	else if (current_sector == current->sector)
	{
		target_address = current->addr;
		switch_spooltype = 1;

		if (current->type == 0)
		{
			sectors_this_chunk = current->nsectors;
			sectors_to_read = spool_regioninfo[spool_regionpos + 1].nsectors;
			CdReadyCallback(ready_cb_regions);
		}
		else if (current->type == 1)
		{
			nTPchunks_reading = 0;
			nTPchunks_writing = 0;
			sectors_to_read = 17;
			sectors_this_chunk = 1;
			ntpages = tsetcounter;
			target_address = current->addr + 0x4000;
			CdReadyCallback(ready_cb_textures);
		}
		else if (current->type == 2)
		{
			sample_chunk = 0;
			nTPchunks_reading = 0;
			nTPchunks_writing = 0;
			sectors_this_chunk = 2;
			sectors_to_read = current->nsectors;
			target_address = current->addr + 4096 * (loadbank_read & 1);
			send_bank = current->data;
			CdReadyCallback(ready_cb_soundbank);
		}
		else if (current->type == 3)
		{
			sectors_to_read = current->nsectors;
			CdReadyCallback(ready_cb_misc);
		}
	}
	else
	{
		switch_spooltype = 0;
		CdReadyCallback(NULL);
	}
#endif
}

// [0x32F98] [D]
// Counts the neighbour regions still loading near a region edge, plus 1 when an area
// is loading and the player is near its border.
int check_regions_present(void)
{
	AREA_LOAD_INFO regions_to_unpack[3];
	int leftright_unpack;
	int topbottom_unpack;
	int num_regions_to_unpack;
	int x, z;
	int i;
	int sector;
	int barrel;
	int retval;

	leftright_unpack = 0;
	topbottom_unpack = 0;
	num_regions_to_unpack = 0;

	if (current_barrel_region_xcell < 9)
	{
		if (region_x != 0)
		{
			leftright_unpack = 1;
			num_regions_to_unpack = 1;
			regions_to_unpack[0].xoffset = -1;
			regions_to_unpack[0].zoffset = 0;
		}
	}
	else if (region_size - 9 < current_barrel_region_xcell)
	{
		if (region_x < cells_across / region_size)
		{
			leftright_unpack = 2;
			num_regions_to_unpack = 1;
			regions_to_unpack[0].xoffset = 1;
			regions_to_unpack[0].zoffset = 0;
		}
	}

	if (current_barrel_region_zcell < 9)
	{
		if (region_z != 0)
		{
			topbottom_unpack = 1;
			regions_to_unpack[num_regions_to_unpack].xoffset = 0;
			regions_to_unpack[num_regions_to_unpack].zoffset = -1;
			num_regions_to_unpack++;
		}
	}
	else if (region_size - 9 < current_barrel_region_zcell)
	{
		if (region_z != 0)
		{
			topbottom_unpack = 2;
			regions_to_unpack[num_regions_to_unpack].xoffset = 0;
			regions_to_unpack[num_regions_to_unpack].zoffset = 1;
			num_regions_to_unpack++;
		}
	}

	if (num_regions_to_unpack == 2)
	{
		regions_to_unpack[2].xoffset = leftright_unpack == 1 ? -1 : 1;
		regions_to_unpack[2].zoffset = topbottom_unpack == 1 ? -1 : 1;
		num_regions_to_unpack = 3;
	}

	retval = 0;

	for (i = 0; i < num_regions_to_unpack; i++)
	{
		x = regions_to_unpack[i].xoffset;
		z = regions_to_unpack[i].zoffset;

		barrel = ((region_x + x) & 1) + ((region_z + z) & 1) * 2;
		sector = current_region + x + z * (cells_across / region_size);

		if (loading_region[barrel] != -1 && spoolinfo_offsets[sector] != 0xFFFF && loading_region[barrel] == sector)
			retval++;
	}

	if (LoadingArea == 0)
		return retval;

	if (new_area_location == 1)
	{
		if (current_barrel_region_xcell >= 25)
			retval++;
	}
	else if (new_area_location == 2)
	{
		if (GameLevel == 1 && current_region == 223 && current_barrel_region_xcell < 10)
			return retval;

		if (current_barrel_region_zcell < 6)
			retval++;
	}
	else if (new_area_location == 3)
	{
		if (GameLevel == 5 && current_region == 72)
		{
			if (current_barrel_region_xcell < 5)
				retval++;
		}
		else if (current_barrel_region_xcell < 6)
		{
			retval++;
		}
	}
	else if (new_area_location == 0)
	{
		if (current_barrel_region_zcell >= 25)
			retval++;
	}

	return retval;
}

// [0x3336C] [D]
void FEInitCdIcon(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int i;
	RECT16 rect;

	for (i = 0; i < 14; i++)
		cd_icon[10 + i] &= ~0x8000;

	cd_icon[10] = 0;

	rect.x = 960;
	rect.y = 427;
	rect.w = 8;
	rect.h = 32;

	cd_icon[24] |= 0x8000;
	cd_icon[25] |= 0x8000;

	LoadImage(&rect, (u_long *)&cd_icon[24]);

	setPolyFT4(&cd_sprite);
	setSemiTrans(&cd_sprite, 1);
	setRGB0(&cd_sprite, 128, 128, 128);

	setUV4(&cd_sprite, 0, 172, 32, 172, 0, 204, 32, 204);

	cd_sprite.clut = GetClut(960, 426);
	cd_sprite.tpage = GetTPage(0, 0, 960, 256);

	setXY4(&cd_sprite, 432, 128, 470, 128, 432, 149, 470, 149);
#endif
}

// [A] the CD icon palette cycle shared by CheckValidSpoolData and stopgame (inlined in the original)
static void CycleCdIcon(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	unsigned short first;
	int i;
	RECT16 rect;

	first = cd_icon[11];

	for (i = 1; i < 13; i++)
		cd_icon[10 + i] = cd_icon[11 + i];

	cd_icon[23] = first;

	rect.x = 960;
	rect.y = 426;
	rect.w = 16;
	rect.h = 1;

	LoadImage(&rect, (u_long *)&cd_icon[10]);
	DrawPrim(&cd_sprite);
	DrawSync(0);
	VSync(0);
#endif
}

// [0x334B4] [D] [A]
// NOTE: psx-pc: the spool reads the whole queue at once (UpdateSpoolPC), so spoolactive is 0 here;
// the PSX wait for the CD with the CD icon is kept under #if 0.
void CheckValidSpoolData(void)
{
	if (models_ready != 0)
		init_spooled_models();

	if (spoolactive != 0 && check_regions_present() != 0)
	{
#if 0
		StopPadVibration();
		PauseSFX();

		DrawSync(0);
		PutDrawEnv(&last->draw);

		while (spoolactive != 0)
		{
			CycleCdIcon();
		}

		/* NOTE: the original does both twice */
		PutDrawEnv(&current->draw);
		UnPauseSFX();
		PutDrawEnv(&current->draw);
		UnPauseSFX();
#endif
	}
}

// [0x33604] [D] [A]
// NOTE: psx-pc: REDRIVER2 SIMPLE_SPOOL - UpdateSpoolPC reads the whole queue from the level file;
// the PSX CD reading is kept under #if 0.
void UpdateSpool(void)
{
	UpdateSpoolPC();
#if 0
	SPOOLQ *current;
	CdlLOC pos;

	current = &spooldata[spoolpos_reading];
	target_address = current->addr;

	if (current->type == 0)
	{
		spoolseek = 5;
		sectors_this_chunk = current->nsectors;
		sectors_to_read = spool_regioninfo[spool_regionpos].nsectors;
		CdDataCallback(data_cb_regions);
		CdReadyCallback(ready_cb_regions);
	}
	else if (current->type == 1)
	{
		spoolseek = 5;
		nTPchunks_reading = 0;
		nTPchunks_writing = 0;
		sectors_to_read = 17;
		sectors_this_chunk = 1;
		ntpages = tsetcounter;
		CdDataCallback(data_cb_textures);
		CdReadyCallback(ready_cb_textures);
		target_address += 0x4000;
	}
	else if (current->type == 2)
	{
		spoolseek = 5;
		sample_chunk = 0;
		nTPchunks_reading = 0;
		nTPchunks_writing = 0;
		sectors_this_chunk = 2;
		sectors_to_read = current->nsectors;
		send_bank = current->data;
		CdDataCallback(data_cb_soundbank);
		CdReadyCallback(ready_cb_soundbank);
		target_address += 4096 * (loadbank_read & 1);
	}
	else if (current->type == 3)
	{
		spoolseek = 5;
		sectors_to_read = current->nsectors;
		CdDataCallback(data_cb_misc);
		CdReadyCallback(ready_cb_misc);
	}

	endchunk = 0;
	switch_spooltype = 0;
	current_sector = current->sector;

	CdIntToPos(current_sector, &pos);
	CdControlF(CdlReadS, (u_char *)&pos);
#endif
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

// [0x33D18] [D]
// One 4096-byte chunk of a spooled sound bank to SPU RAM; chunk 0 starts with
// num_samples and the sample table.
void SendSBK(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	char *address;
	int *source;
	int slength;

	address = model_spool_buffer + 0x8000 + 4096 * (loadbank_write & 1);

	if (sample_chunk == 0)
	{
		source = (int *)(address + 4);

		if (Song_ID != -1)
		{
			StopXM();
			FreeXM();
		}

		num_samples = *source++;
		memcpy(samples[2], source, num_samples * sizeof(SAMPLE_DATA));

		address = (char *)(source + num_samples * 4);
		spuaddress = bankaddr[send_bank];

		slength = 4088 - num_samples * sizeof(SAMPLE_DATA);
	}
	else
	{
		slength = 4096;
	}

	SpuSetTransferMode(SPU_TRANSFER_BY_DMA);
	SpuSetTransferStartAddr(spuaddress);
	SpuWrite((unsigned char *)address, (slength + 63) & ~63);

	sample_chunk++;
	spuaddress += slength;
#endif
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

// [0x34808] [D] [A]
// Waits for the CD lid to close (REDRIVER2 stopgame + WaitCloseLid).
// NOTE: psx-pc: no CD; the PSX code is kept under #if 0.
void stopgame(void)
{
#if 0
	CdlCB old;

	old = CdReadyCallback(NULL);

	StopPadVibration();
	PauseSFX();

	DrawSync(0);
	PutDrawEnv(&last->draw);

	while (CdDiskReady(1) != CdlComplete)
		CycleCdIcon();

	PutDrawEnv(&current->draw);
	UnPauseSFX();

	CdReadyCallback(old);
#endif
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

// [A] the chain at the end of a data callback (inlined in the four originals): the next
// queue entry of another type, or the next read, or the end of spooling
static void NextDataCallback(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	SPOOLQ *next;

	if (switch_spooltype != 0)
	{
		switch_spooltype = 0;
		endchunk = 0;

		next = &spooldata[spoolpos_writing];

		if (next->type == 0)
			CdDataCallback(data_cb_regions);
		else if (next->type == 1)
			CdDataCallback(data_cb_textures);
		else if (next->type == 2)
			CdDataCallback(data_cb_soundbank);
		else if (next->type == 3)
			CdDataCallback(data_cb_misc);
	}
	else
	{
		CdDataCallback(NULL);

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
#endif
}

// [0x3497C] [D]
void data_cb_textures(void)
{
	if (chunk_complete == 0)
		return;

	chunk_complete = 0;

	nTPchunks = nTPchunks_writing;
	SendTPage();

	if (nTPchunks != 0)
		loadbank_write++;

	if (++nTPchunks_writing == 5)
	{
		nTPchunks_writing = 0;
		spoolpos_writing++;

		if (ntpages == 0)
			NextDataCallback();
	}
}

// [0x34B18] [D]
void ready_cb_textures(u_char intr, u_char *result)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	SPOOLQ *current;
	CdlLOC pos;

	if (intr == CdlDataReady)
	{
		CdGetSector(target_address, 512);
		target_address += CDSECTOR_SIZE;

		sectors_this_chunk--;
		sectors_to_read--;
		current_sector++;

		if (sectors_this_chunk == 0)
		{
			current = &spooldata[spoolpos_reading];

			if (nTPchunks_reading != 0)
				loadbank_read++;

			chunk_complete = 1;
			nTPchunks_reading++;

			if (sectors_to_read != 0)
			{
				sectors_this_chunk = 4;
				target_address = current->addr + 0x2000 * (loadbank_read & 1);
			}
			else
			{
				ntpages--;
				spoolpos_reading++;

				if (ntpages != 0)
				{
					nTPchunks_reading = 0;
					sectors_to_read = 17;
					sectors_this_chunk = 1;
					/* the address of the entry just read, not of the next one */
					target_address = current->addr + 0x4000;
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
		if (*result & CdlStatShellOpen)
			stopgame();

		spoolerror = 60;

		CdIntToPos(current_sector, &pos);
		CdControlF(CdlReadS, (u_char *)&pos);
	}
#endif
}

// [0x34C74] [D]
void ready_cb_regions(u_char intr, u_char *result)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	CdlLOC pos;

	if (intr == CdlDataReady)
	{
		CdGetSector(target_address, 512);
		target_address += CDSECTOR_SIZE;

		sectors_this_chunk--;
		sectors_to_read--;
		current_sector++;

		if (sectors_this_chunk == 0)
		{
			chunk_complete = 1;
			spoolpos_reading++;

			if (sectors_to_read != 0)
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
		if (*result & CdlStatShellOpen)
			stopgame();

		spoolerror = 60;

		CdIntToPos(current_sector, &pos);
		CdControlF(CdlReadS, (u_char *)&pos);
	}
#endif
}

// [0x34D74] [D]
void data_cb_regions(void)
{
	if (chunk_complete == 0)
		return;

	chunk_complete = 0;

	if (spooldata[spoolpos_writing].func != NULL)
		spooldata[spoolpos_writing].func();

	spoolpos_writing++;

	if (endchunk != 0)
		NextDataCallback();
}

// [0x34EE4] [D]
void data_cb_soundbank(void)
{
	if (chunk_complete == 0)
		return;

	chunk_complete = 0;

	SendSBK();
	loadbank_write++;

	if (endchunk != 0)
	{
		spoolpos_writing++;
		NextDataCallback();
	}
}

// [0x35044] [D]
void ready_cb_soundbank(u_char intr, u_char *result)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	CdlLOC pos;

	if (intr == CdlDataReady)
	{
		CdGetSector(target_address, 512);
		target_address += CDSECTOR_SIZE;

		sectors_this_chunk--;
		sectors_to_read--;
		current_sector++;

		if (sectors_this_chunk == 0)
		{
			chunk_complete = 1;
			loadbank_read++;
			nTPchunks_reading++;

			if (sectors_to_read != 0)
			{
				sectors_this_chunk = sectors_to_read < 2 ? sectors_to_read : 2;
				target_address = spooldata[spoolpos_reading].addr + 4096 * (loadbank_read & 1);
			}
			else
			{
				endchunk = 1;
				spoolpos_reading++;
				test_changemode();
			}
		}
	}
	else
	{
		if (*result & CdlStatShellOpen)
			stopgame();

		spoolerror = 60;

		CdIntToPos(current_sector, &pos);
		CdControlF(CdlReadS, (u_char *)&pos);
	}
#endif
}

// [0x35174] [D]
void data_cb_misc(void)
{
	if (chunk_complete == 0)
		return;

	chunk_complete = 0;

	if (spooldata[spoolpos_writing].func != NULL)
		spooldata[spoolpos_writing].func();

	spoolpos_writing++;

	NextDataCallback();
}

// [0x352D4] [D]
void ready_cb_misc(u_char intr, u_char *result)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	CdlLOC pos;

	if (intr == CdlDataReady)
	{
		CdGetSector(target_address, 512);
		target_address += CDSECTOR_SIZE;

		sectors_to_read--;
		current_sector++;

		if (sectors_to_read == 0)
		{
			chunk_complete = 1;
			spoolpos_reading++;
			test_changemode();
		}
	}
	else
	{
		if (*result & CdlStatShellOpen)
			stopgame();

		spoolerror = 60;

		CdIntToPos(current_sector, &pos);
		CdControlF(CdlReadS, (u_char *)&pos);
	}
#endif
}

// [0x35394] [D] [A]
// NOTE: psx-pc: no CD mode to set and no CD error to check (kept under #if 0).
void StartSpooling(void)
{
#if 0
	/* NOTE: the IDB names these "$_param" / "$_result" (file statics at 0x971E0 / 0x971E8) */
	static u_char param[8];
	static u_char result[8];
#endif

	if (spoolcounter == 0 || spoolactive != 0)
		return;

#if 0
	param[0] = CdlModeSpeed;
	CdControlB(CdlSetmode, param, result);

	if (result[0] & 0x15)		/* error, seek error, shell open */
		stopgame();
#endif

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

#ifndef PSX
// [A] REDRIVER2 SIMPLE_SPOOL: the PC reads the whole queue at once with loadsectorsPC (the
// level file), running the same buffer steps as the CD callbacks.
int UpdateSpoolPC(void)
{
	SPOOLQ *current;
	int sector;
	int left;
	int n;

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
			case 2:		// a sound bank in 2-sector chunks
				sample_chunk = 0;
				send_bank = current->data;

				for (left = current->nsectors; left > 0; left -= n)
				{
					n = left < 2 ? left : 2;

					loadsectorsPC(current->addr + 4096 * (loadbank_write & 1), sector, n);
					sector += n;
					SendSBK();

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
#endif
