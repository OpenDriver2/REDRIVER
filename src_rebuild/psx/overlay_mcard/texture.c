#include "driver.h"
/* Driver 1 PSX memory-card overlay - frontend texture pages and save icons.
   IDA folder: MCARD/TEXTURE.C, addresses 0xEAAFC-0xEC724.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"





/* Strings at 0xE6C0C, 0xE6C18 and 0xE6C20. */

/* Data at 0xEFC08 (zero-initialised bss, so no initializer). */
FE_TPAGE feTPages[32];

// [0xEAAFC] [D]
void LoadCardIcon(u_long *image, u_long *clut, short card, short block)
{
	RECT16 rect;

	rect.x = 4 * block + 896;
	rect.y = 48 * card + 256;
	rect.w = 4;
	rect.h = 48;
	LoadImage(&rect, image);
	DrawSync(0);
	rect.x = 912;
	rect.w = 16;
	rect.y = 16 * card + block + 352;
	rect.h = 1;
	LoadImage(&rect, clut);
	DrawSync(0);
}

// [0xEC508] [D]
void LoadTextureDetails(char *filename)
{
	int i;
	FE_TPAGE *page;

	Loadfile(filename, (char *)feTPages);
	i = 31;
	page = &feTPages[31];
	do
	{
		page->loaded = 0;
		--i;
		--page;
	}
	while ( i >= 0 );
}

// [0xEC550] [D]
void LoadFrontendTPage(int page, int slot)
{
	FE_TPAGE *scan;
	FE_TPAGE *target;
	int i;
	char name[280];
	RECT16 rect;

	sprintf(name, "frnt\\t%d.R", page);
	Loadfile(name, (char *)_other_buffer);
	rect.w = 64;
	rect.h = 256;
	scan = feTPages;
	rect.x = ((slot % 11) << 6) + 320;
	rect.y = (slot / 11) << 8;
	target = &feTPages[page];
	target->tpageid = ((rect.y & 0x100) >> 4) | ((rect.x & 0x3FF) >> 6) | (4 * (rect.y & 0x200));
	target->vram_slot = slot;
	target->loaded = 1;
	LoadImage(&rect, _other_buffer);
	DrawSync(0);
	for ( i = 0; i < 32; ++i )
	{
		if ( scan->vram_slot == slot )
			scan->loaded = 0;
		++scan;
	}
	feTPages[page].loaded = 1;
}

// [0xEC6BC] [D]
// NOTE: the IDB's `dword_F2A88` is the end of feTPages (32 * 372 bytes); the
// decompiled byte-offset field reads are expanded to the FE_TEXTURE fields.
// MSVC's `_break(1)` after the printf is a compiler abort, not source code; omitted.
void FindTextureDetail(char *name, TEXTURE_DETAILS *info)
{
	int page_index;
	FE_TPAGE *page;
	int num_textures;
	int texture_index;
	int length;
	int cmp;
	FE_TPAGE *found_page;
	FE_TEXTURE *texture;
	char buffer[16];

	page_index = 0;
	page = feTPages;
	for ( ;; )
	{
		num_textures = page->num_textures;
		if ( num_textures > 0 )
			break;
		++page;
		++page_index;
		if ( page >= &feTPages[32] )
		{
			printf("(details) couldn't find texture %s", name);
			return;
		}
	}
	texture_index = 0;
	for ( ;; )
	{
		sprintf(buffer, "%s.TIM", name);
		length = strlen(buffer);
		cmp = strncmp(buffer, page->textures[texture_index].name, length);
		found_page = page;
		if ( cmp == 0 )
			break;
		++texture_index;
		if ( texture_index >= num_textures )
		{
			++page;
			++page_index;
			if ( page >= &feTPages[32] )
			{
				printf("(details) couldn't find texture %s", name);
				return;
			}
			num_textures = page->num_textures;
			texture_index = 0;
		}
	}
	texture = &found_page->textures[texture_index];
	info->tpageid = found_page->tpageid;
	info->texture_number = texture_index;
	info->texture_page = found_page->vram_slot;
	info->coords.u0 = 4 * texture->x;
	info->coords.v0 = texture->y;
	info->coords.u1 = 4 * (texture->x + texture->w) - 1;
	info->coords.v1 = texture->y;
	info->coords.u2 = 4 * texture->x;
	info->coords.v2 = texture->y + texture->h - 1;
	info->coords.u3 = 4 * (texture->x + texture->w) - 1;
	info->coords.v3 = texture->y + texture->h - 1;
	info->clutid = texture->clutid;
}
