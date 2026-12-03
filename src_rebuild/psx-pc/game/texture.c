#include "driver.h"
/* IDA folder: GAME\TEXTURE.C, addresses 0x317B0-0x52480.
   Driver 1 PSX - texture page/CLUT management and texture name lookup.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */

/* NOTE: file-local PsyQ layouts; see report.md for the shared-type proposal. */
/* Extern data - owned by other files. */

/* Global state owned by GAME\TEXTURE.C, in address order. */
int ShinyTexturePage;				/* 0x974B4 */
XYPAIR *speclist;					/* 0x97548 */
int icon_tpage;						/* 0x9754C */
RECT16 clutpos;						/* 0x97550 */
int texamount;						/* 0x97558 */
int tpage_amount;					/* 0x9755C */
int slotsused;						/* 0x97560 */
TP *tpage_position;					/* 0x97564 */
int nspecpages;						/* 0x97570 */
RECT16 tpage;							/* 0x97574 */
int NoTextureMemory;				/* 0x9757C */
int icons_sector;					/* 0x97580 */
int icons_nsectors;					/* 0x97584 */
int icons_tpage2send;				/* 0x97588 */
int nperms;							/* 0x9758C */
int icons_slot;						/* 0x97590 */
XYPAIR *permlist;					/* 0x97594 */
RECT16 icons_clutpos;					/* 0x97598 */
RECT16 mapclutpos;					/* 0x975A0 */
RECT16 MapRect;						/* 0x975F0 */
DVECTOR slot_clutpos[15];			/* 0xBE1BC */
unsigned char tpageloaded[128];		/* 0xBE278 */
int tpage_texamts[128];				/* 0xBE2F8 */
unsigned char tpageslots[15];		/* 0xBE4F8 */
TEXINF *tpage_ids[128];				/* 0xBE508 */
DVECTOR slot_tpagepos[15];			/* 0xBE708 */


/* Data owned by this file: the IDB types and initial values, in address order. */
unsigned short texture_pages[128];	/* 0x86F30 */
unsigned short texture_cluts[128][32];	/* 0x87030 */
RECT16 fontclutpos;	/* 0x976A4 */

// [0x317b0] [D]
void InitTextureNames(void)
{
	if (gDoCredits == 1)
	{
		GetTextureDetails("DLOGO", &credits_dlogo_tex);
		GetTextureDetails("GT", &credits_gt_tex);
		GetTextureDetails("REFLEC", &credits_reflec_tex);
	}
}

// [0x516ac] [D]
void IncrementClutNum(RECT16 *clut)
{
	short x = clut->x + 16;
	clut->x = x;
	if (x == 1024)
	{
		clut->x = 960;
		clut->y += 1;
	}
}

// [0x516e4] [D] [A]
// NOTE: [A] psx-pc: the CLUTs and the page go to the texture store (LoadClutImage, LoadTPageImage,
// Engine/3dfx/tset.c) instead of LoadImage.
void LoadTPageAndCluts(RECT16 *tpageRect, RECT16 *cluts, int tpage2send, char *tpageaddress)
{
	int npalettes = *(int *)tpageaddress;
	int i;
	unsigned short *clutEntry = texture_cluts[tpage2send];
	RECT16 temptpage;

	tpageaddress += 4;
	for (i = 0; i < npalettes; ++i)
	{
		LoadClutImage(cluts, tpageaddress);
		tpageaddress += 32;
		*clutEntry = GetClut(cluts->x, cluts->y);
		IncrementClutNum(cluts);
		++clutEntry;
	}

	temptpage.x = tpageRect->x;
	temptpage.y = tpageRect->y;
	temptpage.w = tpageRect->w;
	temptpage.h = 256;
	decomp_asm(_other_buffer, tpageaddress);
	LoadTPageImage(&temptpage, _other_buffer);
	texture_pages[tpage2send] = GetTPage(0, 0, tpageRect->x, tpageRect->y);

	{
		int x = tpageRect->x + 64;
		tpageRect->x = x;
		if (x == 1024)
		{
			tpageRect->x = 512;
			tpageRect->y += 256;
			if (tpageRect->y == 512)
			{
				NoTextureMemory = 100;
				tpageRect->y = 256;
			}
		}
	}
	if (NoTextureMemory != 0)
	{
		tpageRect->x = 896;
		tpageRect->y = 256;
	}
}

// [0x51898] [D]
int ModelUsesTPage(MODEL *model, int tpageId)
{
	unsigned char *polyBlock = (unsigned char *)model->poly_block;
	int polyIndex = 0;
	int result;

	if (model->num_polys == 0)
		return 0;
	for (;;)
	{
		switch (*polyBlock & 0x1F)
		{
		case 4: case 5: case 6: case 7:
		case 0x14: case 0x15: case 0x16: case 0x17:
			result = 1;
			if (*(polyBlock + 1) != tpageId)
				goto next;
			return result;
		default:
		next:
			++polyIndex;
			polyBlock += PolySizes[*polyBlock];
			if (polyIndex >= model->num_polys)
				return 0;
			continue;
		}
	}
}

// [0x5192c] [D]
TEXINF *GetTEXINFName(char *name, TPAN *tpan)
{
	char *nametable = texturename_buffer;
	int tpage = 0;
	TEXINF *texinfs = 0;
	unsigned char found_page = 0, found_num = 0;
	TEXINF *result;
	int ntex;

	if (tpage_amount <= 0)
	{
		result = texinfs;
	}
	else
	{
		TEXINF **tpageId = tpage_ids;
		int *texamt = tpage_texamts;
		int texnum;
		while (1)
		{
			ntex = *texamt;
			texinfs = *tpageId;
			texnum = 0;
			if (ntex > 0)
				break;
			++tpageId;
			++tpage;
			++texamt;
			if (tpage >= tpage_amount)
			{
				result = texinfs;
				goto done;
			}
		}
		while (1)
		{
			result = &texinfs[texnum];
			if (strcmp(&nametable[texinfs[texnum].nameoffset], name) == 0)
				break;
			++texnum;
			if (texnum >= ntex)
			{
				++tpageId;
				++tpage;
				++texamt;
				if (tpage >= tpage_amount)
				{
					result = texinfs;
					goto done;
				}
				ntex = *texamt;
				texinfs = *tpageId;
				texnum = 0;
				if (ntex <= 0)
				{
					result = texinfs;
					goto done;
				}
			}
		}
		found_page = tpage;
		found_num = texnum;
	}
done:
	tpan->texture_page = found_page;
	tpan->texture_number = found_num;
	return result;
}

// [0x51a40] [D]
char *ProcessTextureInfo(TP *lumpPtr)
{
	int flags = lumpPtr->flags;
	int i;
	unsigned int offset = lumpPtr->offset;
	TP *entry = &lumpPtr[flags + 2];

	tpage_amount = flags;
	tpage_position = lumpPtr + 1;
	texamount = offset;

	for (i = 0; i < flags; ++i)
	{
		int count = entry->flags;
		tpage_texamts[i] = count;
		tpage_ids[i] = (TEXINF *)&entry->offset;
		entry = (TP *)((char *)&entry->offset + count * 8);
		texamount = count;
	}
	permlist = (XYPAIR *)&entry->offset;
	nperms = entry->flags;
	{
		unsigned int *spec = (unsigned int *)&entry[16].offset;
		nspecpages = *spec;
		speclist = (XYPAIR *)(spec + 1);
		return (char *)(spec + 1);
	}
}

// [0x51adc] [D]
void LoadPermanentTPages(int *sector)
{
	int tloop;
	unsigned short *tpageptr;
	unsigned short *clutrow;
	int tset;
	unsigned short *clutptr;
	int nsectors = 0;
	char *tpagebuffer;
	int i, j, slot;
	unsigned int tpagesize;
	int tp;
	int specpage;
	int specsectors;

	for (tloop = 0, tpageptr = texture_pages; tloop < 128; ++tloop, ++tpageptr)
		*tpageptr = GetTPage(0, 0, 960, 0);
	for (tloop = 0, clutrow = texture_cluts[0]; tloop < 128; ++tloop, clutrow += 32)
		for (tset = 0, clutptr = clutrow; tset < 32; ++tset, ++clutptr)
			*clutptr = GetClut(960, 16);
	slotsused = 0;
	memset(tpageloaded, 0, sizeof(tpageloaded));

	clutpos.y = 256;
	clutpos.w = 16;
	clutpos.h = 1;
	clutpos.x = 976;
	skyclutpos = clutpos;

	tpage.x = 512;
	tpage.w = 64;
	tpage.y = 0;
	tpage.h = 256;

	mapclutpos.x = 960;
	mapclutpos.y = 256;
	mapclutpos.w = 16;
	mapclutpos.h = 1;

	clutpos.y = 259;
	fontclutpos = clutpos;
	clutpos.x = 992;

	if (gInMotel == 0)
	{
		ProcessPalletLump(palette_lump, 0);
		nsectors = 0;
		load_civ_palettes(&clutpos);
	}

	tpagebuffer = mallocptr;
	for (i = 0; i < nperms; ++i)
	{
		int y = permlist[i].y;
		int count = ((y + 2047) >= 0) ? (y + 2047) >> 11 : (y + 4094) >> 11;
		nsectors += count;
	}
	loadsectors(mallocptr, *sector, nsectors);
	*sector += nsectors;

	for (i = 0; i < nperms; ++slotsused)
	{
		XYPAIR *item = &permlist[i++];
		tpagesize = (item->y + 2047) & 0xFFFFF800;
		tp = item->x;
		tpageslots[slotsused] = tp;
		tpageloaded[tp] = slotsused;
		slot_tpagepos[slotsused].vx = tpage.x;
		slot_tpagepos[slotsused].vy = tpage.y;
		/* NOTE: $a3 is loaded before the buffer advances (0x51D94); Hex-Rays shows
		   the add first, which would load each page from the next page's data. */
		LoadTPageAndCluts(&tpage, &clutpos, tp, tpagebuffer);
		tpagebuffer += tpagesize;
	}

	tpagebuffer = mallocptr;
	if (gInMotel == 0)
	{
		for (j = 0; j < 2 * gPlayerCarModelType; ++j)
		{
			int y = speclist[j].y;
			int count = (y + 2047 >= 0) ? (y + 2047) : (y + 4094);
			*sector += count >> 11;
		}
		for (; j < 2 * (gPlayerCarModelType + 1); ++j)
		{
			int y = speclist[j].y;
			int count;
			specpage = speclist[j].x;
			count = (y + 2047 >= 0) ? (y + 2047) : (y + 4094);
			specsectors = count >> 11;
			if (j == 2 * gPlayerCarModelType)
			{
				MapRect = tpage;
				icons_clutpos = clutpos;
				icon_tpage = specpage;
				ShinyTexturePage = specpage;
				icons_tpage2send = specpage;
				icons_slot = slotsused;
				icons_sector = *sector;
				icons_nsectors = count >> 11;
			}
			loadsectors(tpagebuffer, *sector, specsectors);
			tpageslots[slotsused] = specpage;
			tpageloaded[specpage] = slotsused;
			slot_tpagepos[slotsused].vx = tpage.x;
			slot_tpagepos[slotsused].vy = tpage.y;
			LoadTPageAndCluts(&tpage, &clutpos, specpage, tpagebuffer);
			++slotsused;
			*sector += specsectors;
		}
	}
	if (clutpos.x != 960)
	{
		clutpos.x = 960;
		++clutpos.y;
	}
	for (slot = slotsused; slot < 15; ++slot)
	{
		tpageslots[slot] = -1;
		slot_clutpos[slot].vx = clutpos.x;
		slot_clutpos[slot].vy = clutpos.y;
		slot_tpagepos[slot].vx = tpage.x;
		slot_tpagepos[slot].vy = tpage.y;
		tpage.x += 64;
		if (tpage.x == 1024)
		{
			tpage.x = 512;
			tpage.y += 256;
			if (tpage.y == 512)
			{
				NoTextureMemory = 100;
				tpage.y = 256;
			}
		}
		if (NoTextureMemory != 0)
		{
			tpage.x = 896;
			tpage.y = 256;
		}
		clutpos.y += 8;
	}
}

// [0x52198] [D]
void ReloadIcons(void)
{
	RECT16 tp = MapRect;
	RECT16 cluts = icons_clutpos;
	ReportMode(0);
	loadsectors(_primTab1, icons_sector, icons_nsectors);
	LoadTPageAndCluts(&tp, &cluts, icons_tpage2send, _primTab1);
	ReportMode(1);
}

// [0x52240] [D]
// NOTE: on lookup failure the original recurses with "SKID" as a fallback.
int GetTextureDetails(char *name, TEXTURE_DETAILS *info)
{
	int page = 0;
	char *nametable = texturename_buffer;
	unsigned short *tpages;
	TEXINF **tpageIds;
	int *tpageTexAmounts;
	TEXINF *texinf;
	int result;

	if (tpage_amount <= 0)
	{
		texture_is_icon = 0;
		return GetTextureDetails("SKID", info);
	}
	tpages = texture_pages;
	tpageIds = tpage_ids;
	tpageTexAmounts = tpage_texamts;
	while (1)
	{
		int count = *tpageTexAmounts;
		int tex = 0;
		unsigned short *clutEntry;
		if (count > 0)
		{
			clutEntry = texture_cluts[page];
			texinf = *tpageIds;
			while (1)
			{
				if (strcmp(&nametable[texinf->nameoffset], name) == 0
					&& (texture_is_icon == 0 || page == icon_tpage))
					break;
				++clutEntry;
				++tex;
				++texinf;
				if (tex >= count)
					break;
			}
			if (tex < count)
			{
				info->tpageid = *tpages;
				info->clutid = *clutEntry;
				info->texture_number = tex;
				info->texture_page = page;
				info->coords.u0 = texinf->x;
				info->coords.v0 = texinf->y;
				info->coords.u1 = texinf->x + texinf->width - 1;
				info->coords.v1 = texinf->y;
				info->coords.u2 = texinf->x;
				info->coords.v2 = texinf->y + texinf->height - 1;
				info->coords.u3 = info->coords.u1;
				result = texinf->y + texinf->height - 1;
				info->coords.v3 = result;
				return result;
			}
		}
		++tpages;
		++tpageIds;
		++tpageTexAmounts;
		++page;
		if (page >= tpage_amount)
		{
			texture_is_icon = 0;
			return GetTextureDetails("SKID", info);
		}
	}
}

// [0x1c334c] [D] [A]
// NOTE: the original walks the textures by a byte offset (page * 372 + i * 36);
// written here with the FE_TPAGE/FE_TEXTURE fields. A page with no textures is skipped.
// NOTE: [A] the original prints the message and stops on "break 1"; we return.
void frontend__GetTextureDetails(char *name, TEXTURE_DETAILS *info)
{
	char buffer[16];
	FE_TPAGE *tpage;
	FE_TEXTURE *tex;
	int i;

	for (tpage = fe_tpages; tpage < &fe_tpages[32]; ++tpage)
	{
		for (i = 0; i < tpage->num_textures; ++i)
		{
			sprintf(buffer, "%s.TIM", name);
			tex = &tpage->textures[i];

			if (strncmp(buffer, tex->name, strlen(buffer)) == 0)
			{
				info->tpageid = tpage->tpageid;
				info->texture_number = i;
				info->texture_page = tpage->vram_slot;
				info->coords.u0 = 4 * tex->x;
				info->coords.v0 = tex->y;
				info->coords.u1 = 4 * (tex->x + tex->w) - 1;
				info->coords.v1 = tex->y;
				info->coords.u2 = 4 * tex->x;
				info->coords.v2 = tex->y + tex->h - 1;
				info->coords.u3 = 4 * (tex->x + tex->w) - 1;
				info->coords.v3 = tex->y + tex->h - 1;
				info->clutid = tex->clutid;
				return;
			}
		}
	}

	printf("(details) couldn't find texture %s\n", name);
}
