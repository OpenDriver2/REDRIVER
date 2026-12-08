/*
 * Engine/3dfx/tset.c - texture sets and texture memory slots
 *
 * Rebuilt from Driver_sym2_94.i64 (IDA folder "Engine\3dfx\tset.c").
 *
 * psx-pc: a copy of game6.4g/Engine/3dfx/tset.c. The PC texture sets (the 256x256 sets of the PC
 * level files in the Glide texture slots) are kept under #if 0: psx-pc has the PSX texture pages
 * and CLUTs instead, kept at the end of the file ([A]), and the Glide textures made of them for
 * the PC drawing (SetPsxTexture).
 */

#include <string.h>

#include "sdk_types.h"		// [A] psx-pc: RECT16
#include "pc_types.h"		// [A] psx-pc: the PC types
#include "Engine/3dfx/tset.h"

#include "D3DGlide/glide_ptrs.h"
#include "D3DGlide/system.h"
#include "D3DGlide/glide_gl.h"	// [A] psx-pc: the images of SetPsxTexture

#if 0 // [A] psx-pc: the PC texture sets (player.current_region, num_regions and the PC level data)

// a 64k slot of (emulated) texture memory
typedef struct TextureSlot
{
	char flags;
	unsigned char texture_set;		// 255: free
	char unk_3;
	char unk_4;
	int texture_ram_address;
	GrTexInfo TInfo;
} TextureSlot;

#define MAX_TEXTURE_SETS	256
#define MAX_TEXTURE_SLOTS	64
#define TEXTURE_SLOT_SIZE	0x10000
#define MAX_REGION_TSETS	64		// texture sets per region in gUsedTSets
#define MAX_TO_BE_LOADED	64

#define TSET_FLAG_2			0x2		// NOTE: meaning unknown; makes AddTextureSet16 mark its slots with 4
#define TSET_FLAG_8BIT		0x4		// 8 bit (paletted) set of a parent / child pair
#define TSET_FLAG_CHILD		0x8		// the child of the pair (the parent is the set before)
#define TSET_FLAG_QUEUED	0x10	// in ToBeLoaded

#define SLOT_FULL			0x1		// beyond the texture memory
#define SLOT_USED			0x2
#define SLOT_FLAG_4			0x4

int AllocateTextureSlot(void);
void LoadInRegionTSets(int region);
void LoadInTextureSets(void);
void LoadTextureSet(int tset);

// uninitialised data (0xb9b61c, start of the file's block per IDA mark)
int ToBeLoadedNum;
static int region_tsets[4];		// NOTE: unnamed in IDA (tset.dword_B9B620); name guessed
int current_region;
int ToBeLoaded[MAX_TO_BE_LOADED];

// NOTE: bss globals in the linker's common area; defined here as tset.c manages them
TextureSet TextureSlots[MAX_TEXTURE_SETS];
TextureSlot gTSlot[MAX_TEXTURE_SLOTS];

// NOTE: moved here from the generated stubs; no IDA mark, the owner is a guess from the users
// and the neighbouring data
char gUsedTSets[1024][70];

// [0x48a290] [D]
void InitTextureSpace(void)
{
	FxU32 mem_min;
	FxU32 mem_max;
	int i;

	memset(gTSlot, 0, sizeof(gTSlot));
	memset(region_tsets, 0, sizeof(region_tsets));
	memset(TextureSlots, 0, sizeof(TextureSlots));

	ToBeLoadedNum = 0;
	current_region = -1;

	for (i = 0; i < MAX_TEXTURE_SETS; i++)
	{
		TextureSlots[i].flags = 0;
		TextureSlots[i].texture_slot = 255;
		TextureSlots[i].data = NULL;
		TextureSlots[i].texture_ram_address = 0;
		TextureSlots[i].TInfo = &gTSlot[0].TInfo;
	}

	mem_min = grTexMinAddress(GR_TMU0);
	mem_max = grTexMaxAddress(GR_TMU0);

	for (i = 0; i < MAX_TEXTURE_SLOTS; i++)
	{
		gTSlot[i].flags = 0;
		gTSlot[i].texture_ram_address = mem_min;
		gTSlot[i].texture_set = 255;
		gTSlot[i].TInfo.smallLod = GR_LOD_256;
		gTSlot[i].TInfo.largeLod = GR_LOD_256;
		gTSlot[i].TInfo.aspectRatio = GR_ASPECT_1x1;
		gTSlot[i].TInfo.data = NULL;
		gTSlot[i].TInfo.format = GR_TEXFMT_P_8;

		if (mem_min >= mem_max)
			gTSlot[i].flags = SLOT_FULL;

		mem_min += TEXTURE_SLOT_SIZE;
	}

	for (i = 0; i < 4; i++)
		region_tsets[i] = -1;
}

// [0x48a446] [D]
// When the player enters another region, marks the slots of its texture sets used and loads
// the ones not in texture memory.
void CheckUnpackRegionTSets(void)
{
	int slot;

	if (player.current_region != current_region)
	{
		ToBeLoadedNum = 0;

		for (slot = 0; slot < MAX_TEXTURE_SLOTS; slot++)
			gTSlot[slot].flags &= ~SLOT_USED;

		LoadInRegionTSets(player.current_region);

		if (ToBeLoadedNum)
			LoadInTextureSets();
	}

	current_region = player.current_region;
}

// [0x48a4c0] [D]
// Loads an 8 bit texture set pair (parent and child, one slot each) into a pair of slots;
// either set of the pair may be given. NULL data: the set's own data.
void AddTextureSet8(int Parent, char *ParentData, char *ChildData)
{
	int other;
	int slot;
	int Child;
	char flags;

	flags = 0;

	if (TextureSlots[Parent].flags & TSET_FLAG_CHILD)
	{
		if (TextureSlots[Parent].flags & TSET_FLAG_2)
			flags = SLOT_FLAG_4;

		Parent--;
	}

	if (TextureSlots[Parent].texture_slot != 255)
		return;

	slot = AllocateTextureSlot();

	if (slot == -1)
		return;

	if (TextureSlots[Parent].flags & TSET_FLAG_2)
		flags = SLOT_FLAG_4;

	// evict the texture set that was there
	other = gTSlot[slot].texture_set;

	if (other != 255)
		TextureSlots[other].texture_slot = 255;

	if (!ParentData)
		ParentData = (char *)TextureSlots[Parent].data;

	gTSlot[slot].TInfo.smallLod = GR_LOD_256;
	gTSlot[slot].TInfo.largeLod = GR_LOD_256;
	gTSlot[slot].TInfo.aspectRatio = GR_ASPECT_1x1;
	gTSlot[slot].TInfo.data = ParentData;
	gTSlot[slot].TInfo.format = GR_TEXFMT_P_8;
	gTSlot[slot].texture_set = Parent;
	gTSlot[slot].flags |= flags | SLOT_USED;

	grTexDownloadMipMap2(GR_TMU0, gTSlot[slot].texture_ram_address, GR_MIPMAPLEVELMASK_BOTH, &gTSlot[slot].TInfo, Parent);

	TextureSlots[Parent].texture_slot = slot;
	TextureSlots[Parent].texture_ram_address = gTSlot[slot].texture_ram_address;
	TextureSlots[Parent].TInfo = &gTSlot[slot].TInfo;

	// the child in the following slot
	slot++;
	Child = Parent + 1;

	other = gTSlot[slot].texture_set;

	if (other != 255)
		TextureSlots[other].texture_slot = 255;

	if (!ChildData)
		ChildData = (char *)TextureSlots[Child].data;

	gTSlot[slot].TInfo.smallLod = GR_LOD_256;
	gTSlot[slot].TInfo.largeLod = GR_LOD_256;
	gTSlot[slot].TInfo.aspectRatio = GR_ASPECT_1x1;
	gTSlot[slot].TInfo.data = ChildData;
	gTSlot[slot].TInfo.format = GR_TEXFMT_P_8;
	gTSlot[slot].texture_set = Child;
	gTSlot[slot].flags |= flags | SLOT_USED;

	grTexDownloadMipMap2(GR_TMU0, gTSlot[slot].texture_ram_address, GR_MIPMAPLEVELMASK_BOTH, &gTSlot[slot].TInfo, Child);

	TextureSlots[Child].texture_slot = slot;
	TextureSlots[Child].texture_ram_address = gTSlot[slot].texture_ram_address;
	TextureSlots[Child].TInfo = &gTSlot[slot].TInfo;
}

// [0x48a7a9] [D]
// Loads a 16 bit (ARGB1555) texture set into a pair of slots.
void AddTextureSet16(int tset, void *data)
{
	int other;
	int slot;
	char flags;

	flags = 0;

	if (TextureSlots[tset].texture_slot != 255)
		return;

	slot = AllocateTextureSlot();

	if (slot == -1)
		return;

	if (TextureSlots[tset].flags & TSET_FLAG_2)
		flags = SLOT_FLAG_4;

	// evict the texture set that was there
	other = gTSlot[slot].texture_set;

	if (other != 255)
		TextureSlots[other].texture_slot = 255;

	if (!data)
		data = TextureSlots[tset].data;

	gTSlot[slot].TInfo.smallLod = GR_LOD_256;
	gTSlot[slot].TInfo.largeLod = GR_LOD_256;
	gTSlot[slot].TInfo.aspectRatio = GR_ASPECT_1x1;
	gTSlot[slot].TInfo.data = data;
	gTSlot[slot].TInfo.format = GR_TEXFMT_ARGB_1555;
	gTSlot[slot].texture_set = tset;
	gTSlot[slot].flags |= flags | SLOT_USED;

	grTexDownloadMipMap2(GR_TMU0, gTSlot[slot].texture_ram_address, GR_MIPMAPLEVELMASK_BOTH, &gTSlot[slot].TInfo, tset);

	TextureSlots[tset].texture_slot = slot;
	TextureSlots[tset].texture_ram_address = gTSlot[slot].texture_ram_address;
	TextureSlots[tset].TInfo = &gTSlot[slot].TInfo;

	// a 16 bit set takes the following slot too
	slot++;

	other = gTSlot[slot].texture_set;

	if (other != 255)
		TextureSlots[other].texture_slot = 255;

	gTSlot[slot].TInfo.smallLod = GR_LOD_256;
	gTSlot[slot].TInfo.largeLod = GR_LOD_256;
	gTSlot[slot].TInfo.aspectRatio = GR_ASPECT_1x1;
	gTSlot[slot].TInfo.data = TextureSlots[tset].data;
	gTSlot[slot].TInfo.format = GR_TEXFMT_ARGB_1555;
	gTSlot[slot].texture_set = tset;
	gTSlot[slot].flags |= flags | SLOT_USED;
}

// [0x48a9db] [D]
// New data for an 8 bit texture set in texture memory (the sky of InitHorizon).
void ReplaceTextureSet(int num, void *tmem)
{
	int slot;

	if (TextureSlots[num].texture_slot == 255)
		return;

	slot = TextureSlots[num].texture_slot;

	TextureSlots[num].data = tmem;
	gTSlot[slot].TInfo.data = tmem;

	ReplaceEmulatedTexture8(GR_TMU0, gTSlot[slot].texture_ram_address, GR_MIPMAPLEVELMASK_BOTH, &gTSlot[slot].TInfo, num);
}

// [0x48aa51] [D]
// NOTE: no name in the database; an empty function
void sub_48AA51(void)
{
}

// [0x48aa56] [D]
// Finds a free pair of slots.
int AllocateTextureSlot(void)
{
	int i;

	for (i = 0; i < MAX_TEXTURE_SLOTS; i += 2)
	{
		if (!(gTSlot[i].flags & (SLOT_FULL | SLOT_USED | SLOT_FLAG_4)))
			return i;
	}

	return -1;
}

// [0x48aa95] [D]
// Queues the texture sets of a region (gUsedTSets, 255 ends the list) that are not in texture
// memory; marks the slots of the others used.
void LoadInRegionTSets(int region)
{
	int TSetCount;
	int NewTSet;

	if (region < 0 || region >= num_regions)
		return;

	for (TSetCount = 0; TSetCount < MAX_REGION_TSETS; TSetCount++)
	{
		NewTSet = (unsigned char)gUsedTSets[region][TSetCount];

		if (NewTSet == 255)
			break;

		if (TextureSlots[NewTSet].texture_slot == 255)
		{
			if (!(TextureSlots[NewTSet].flags & TSET_FLAG_QUEUED) && ToBeLoadedNum < MAX_TO_BE_LOADED)
			{
				TextureSlots[NewTSet].flags |= TSET_FLAG_QUEUED;
				ToBeLoaded[ToBeLoadedNum++] = NewTSet;
			}
		}
		else
		{
			gTSlot[TextureSlots[NewTSet].texture_slot].flags |= SLOT_USED;
		}
	}
}

// [0x48ab97] [D]
void LoadInTextureSets(void)
{
	int i;
	int NewTSet;

	for (i = 0; i < ToBeLoadedNum; i++)
	{
		NewTSet = ToBeLoaded[i];

		TextureSlots[NewTSet].flags &= ~TSET_FLAG_QUEUED;

		LoadTextureSet(NewTSet);
	}

	ToBeLoadedNum = 0;
}

// [0x48abfe] [D]
void LoadTextureSet(int tset)
{
	if (TextureSlots[tset].flags & TSET_FLAG_8BIT)
		AddTextureSet8(tset, NULL, NULL);
	else
		AddTextureSet16(tset, NULL);
}
#endif // the PC texture sets

//------------------------------------------------------------------------------------------
// [A] psx-pc: the PSX texture pages and CLUTs (docs/psx_platform_update.md, rule 2)
//
// The PSX code loads its texture pages and CLUTs with LoadImage at VRAM places and draws with
// the tpage / clut words of those places (getTPage, getClut). This keeps the data it loads, by the
// same numbers, for the PC drawing (SetPsxTexture) to make its textures from:
// - texture page areas: 32 of 64 x 256 halfwords, the tpage number (x / 64 + y / 256 * 16) picks
//   one; a 4 bit page is one area, an 8 bit page two, a 15 bit page four;
// - CLUTs: 16 colours each, by the clut word ((y << 6) | (x >> 4)); a 256 colour CLUT is 16
//   neighbouring words.
// NOTE: a store of what was loaded, not a VRAM: nothing draws into it and nothing shows it. A
// load site says whether it loads page data (LoadTPageImage) or CLUTs (LoadClutImage), as the
// PSX code knows; the two are kept apart.

static unsigned short tpage_area[PSX_TPAGE_COUNT][PSX_TPAGE_HEIGHT][PSX_TPAGE_WIDTH];
static unsigned short clut_data[PSX_CLUT_COUNT][16];

unsigned int tpage_version[PSX_TPAGE_COUNT];
// [A] counts the CLUT loads, for SetPsxTexture
static unsigned int clut_version;

static void ResetPsxTextures(void);
static void ResetPsxGlyphs(void);

// [A]
void InitTextureStore(void)
{
	memset(tpage_area, 0, sizeof(tpage_area));
	memset(clut_data, 0, sizeof(clut_data));

	clut_version++;

	ResetPsxTextures();		// the textures of SetPsxTexture were made from what was here
	ResetPsxGlyphs();
}

// [A]
// The PSX LoadImage of texture page data: rect in VRAM halfwords (x 0..1023, y 0..511), data
// w * h halfwords, row by row. A rect may cross page areas.
void LoadTPageImage(RECT16 *rect, void *data)
{
	unsigned short *src;
	int x;
	int y;
	int px;
	int py;
	int page;

	src = (unsigned short *)data;

	for (y = rect->y; y < rect->y + rect->h; y++)
	{
		py = y & 511;

		for (x = rect->x; x < rect->x + rect->w; x++)
		{
			px = x & 1023;
			page = px / PSX_TPAGE_WIDTH + (py / PSX_TPAGE_HEIGHT) * 16;

			tpage_area[page][py % PSX_TPAGE_HEIGHT][px % PSX_TPAGE_WIDTH] = *src++;
		}
	}

	// the versions of every area the rect touches
	for (y = rect->y & ~(PSX_TPAGE_HEIGHT - 1); y < rect->y + rect->h; y += PSX_TPAGE_HEIGHT)
	{
		for (x = rect->x & ~(PSX_TPAGE_WIDTH - 1); x < rect->x + rect->w; x += PSX_TPAGE_WIDTH)
		{
			page = ((x & 1023) / PSX_TPAGE_WIDTH) + (((y & 511) / PSX_TPAGE_HEIGHT) * 16);
			tpage_version[page]++;
		}
	}
}

// [A]
// The PSX LoadImage of CLUTs: rect in VRAM halfwords, 16 halfwords a CLUT word.
void LoadClutImage(RECT16 *rect, void *data)
{
	unsigned short *src;
	int x;
	int y;
	int clut;

	src = (unsigned short *)data;

	for (y = rect->y; y < rect->y + rect->h; y++)
	{
		for (x = rect->x; x < rect->x + rect->w; x++)
		{
			clut = (((y & 511) << 6) | ((x & 1023) >> 4));
			clut_data[clut][x & 15] = *src++;
		}
	}

	clut_version++;
}

// [A]
// A texture page area: PSX_TPAGE_HEIGHT rows of PSX_TPAGE_WIDTH halfwords.
unsigned short *GetTPageArea(int page)
{
	return &tpage_area[page & (PSX_TPAGE_COUNT - 1)][0][0];
}

// [A]
// The 16 colours of a CLUT word; the next words follow (a 256 colour CLUT).
unsigned short *GetClutData(int clut)
{
	return clut_data[clut & (PSX_CLUT_COUNT - 1)];
}

//------------------------------------------------------------------------------------------
// [A] psx-pc: the textures of the PSX pages for the PC drawing (docs/psx_pc_render.md, package T)
//
// Each (page, colour mode, CLUT) the drawing uses is a 256 x 256 ARGB1555 texture, made as the PC
// makes the 16 bit copies of its 8 bit texture sets, one per palette (glide_gl.c
// gl_CreateEmulatedTexture, BlitMipmap8): a 4 bit page is one page area, an 8 bit page two and a
// 15 bit page four, along the row of pages (the 15 bit page and its 3 neighbours). The textures are
// glide_gl.c images by index (gl_UploadPsxTexture, gl_SelectPsxTexture); this keeps which page and
// CLUT each holds, the least recently used one is reused, and one is made again when a load
// changed its page areas (tpage_version) or its CLUT colours (compared with a copy).
//
// NOTE: the texel colour 0x0000 is not drawn on the PSX. On the PC the alpha bit of a 16 bit
// texture marks a texel the alpha test removes: the polygons that keep their holes use
// grAlphaCombine(.., GR_COMBINE_OTHER_TEXTURE, FXTRUE) (the inverted texture alpha) with
// grAlphaTestFunction(GR_CMP_GREATER) and the reference 0x82 (gfxinit.c), which glide_gl.c draws as
// "discard where the texture alpha >= 0x82". So 0x0000 becomes alpha 1 (black), every other texel
// alpha 0, as BlitMipmap8 leaves them.
// NOTE: the STP bit of the PSX (bit 15 of the CLUT colour or 15 bit texel: which texels blend in a
// semi-transparent primitive, the others are drawn opaque; texel 0x8000 is a drawn black) has no
// place in the PC model: the alpha bit is the alpha test's, and the PC blends a transparent polygon
// as a whole (SetTransparency). So a texture is made in parts (SetPsxTexturePart): all its drawn
// texels (PSX_TEX_ALL), only those without STP (PSX_TEX_OPAQUE) or only those with it
// (PSX_TEX_STP), the others not drawn; a semi-transparent primitive is drawn twice, the opaque part
// opaque and the STP part blended (draw2d.c).

#define PSX_IMAGE_PARTS		3		// PSX_TEX_ALL, PSX_TEX_OPAQUE, PSX_TEX_STP
#define PSX_GLYPH_IMAGES	4		// the slots of GetPsxGlyph, after those of GetPsxImage
#define PSX_IMAGE_SLOTS		(PSX_IMAGE_COUNT + PSX_GLYPH_IMAGES)	// a power of two
#define PSX_TEX_COUNT		(GL_PSX_TEXTURES - PSX_IMAGE_SLOTS * PSX_IMAGE_PARTS)	// the images (GetPsxImage) take the last ones
#define PSX_TEX_HASH		512
#define PSX_TEX_FREE		0xFFFFFFFF
#define PSX_TEX_SIZE		256

#define PSX_TEXEL_NOT_DRAWN	0x8000	// ARGB1555: alpha 1, removed by the PC alpha test

typedef struct PSXTEXTURE
{
	unsigned int key;			// PsxTextureKey, PSX_TEX_FREE: not used
	int next;					// the next one of the hash bucket, -1: none
	unsigned int used;			// psx_tex_stamp when last selected
	int made;					// made with the data below
	unsigned int built[4];		// tpage_version of its page areas when made
	unsigned int clut_checked;	// clut_version when its CLUT was last compared
	unsigned short clut[256];	// the CLUT colours it was made with
} PSXTEXTURE;

static PSXTEXTURE psx_textures[PSX_TEX_COUNT];
static int psx_tex_hash[PSX_TEX_HASH];
static int psx_tex_last = -1;		// the one selected last
static int psx_tex_ready;			// ResetPsxTextures set the cache up
static unsigned int psx_tex_stamp;
static unsigned short psx_tex_pixels[PSX_TEX_SIZE * PSX_TEX_SIZE];

// [A]
// The colour mode of a tpage word: 0 4 bit, 1 8 bit, 2 15 bit.
// NOTE: guess: the reserved mode 3 is taken as 15 bit
static int PsxTPageMode(int tpage)
{
	int mode;

	mode = (tpage >> 7) & 3;

	return mode == 3 ? 2 : mode;
}

// [A]
// The cache key: the part (PSX_TEX_*), mode, page area (tpage & 31) and the CLUT word (none for
// 15 bit).
static unsigned int PsxTextureKey(int tpage, int clut, int part)
{
	int mode;

	mode = PsxTPageMode(tpage);

	if (mode == 2)
		clut = 0;

	return ((unsigned int)(part & 3) << 23) | ((unsigned int)mode << 21) | ((unsigned int)(tpage & 31) << 16) | (unsigned int)(clut & 0xFFFF);
}

// [A]
static int PsxTextureBucket(unsigned int key)
{
	return (int)((key * 2654435761u) >> 23) & (PSX_TEX_HASH - 1);
}

// [A]
// The page areas of a texture: 1 (4 bit), 2 (8 bit) or 4 (15 bit) along the row of pages.
static int PsxTexturePages(unsigned int key, int *pages)
{
	int mode;
	int page;
	int count;
	int i;

	mode = (key >> 21) & 3;
	page = (key >> 16) & 31;
	count = 1 << mode;

	for (i = 0; i < count; i++)
		pages[i] = (page & 16) | ((page + i) & 15);

	return count;
}

// [A]
// The CLUT colours of a texture: 16 (4 bit), 256 (8 bit: 16 CLUT words in a row), none (15 bit).
static int PsxTextureClutSize(unsigned int key)
{
	int mode;

	mode = (key >> 21) & 3;

	return mode == 0 ? 16 : (mode == 1 ? 256 : 0);
}

// [A]
static void GetPsxTextureClut(unsigned int key, unsigned short *dst)
{
	int size;
	int clut;
	int i;

	size = PsxTextureClutSize(key);
	clut = key & 0xFFFF;

	for (i = 0; i < size; i += 16)
		memcpy(&dst[i], clut_data[(clut + i / 16) & (PSX_CLUT_COUNT - 1)], 16 * sizeof(unsigned short));
}

// [A]
static void ResetPsxTextures(void)
{
	int i;

	for (i = 0; i < PSX_TEX_COUNT; i++)
	{
		psx_textures[i].key = PSX_TEX_FREE;
		psx_textures[i].next = -1;
		psx_textures[i].made = 0;
	}

	for (i = 0; i < PSX_TEX_HASH; i++)
		psx_tex_hash[i] = -1;

	psx_tex_last = -1;
	psx_tex_ready = 1;
}

// [A]
// The texture of key: the one kept, or the least recently used one (a free one first) for it.
static int FindPsxTexture(unsigned int key)
{
	PSXTEXTURE *tex;
	int bucket;
	int best;
	int i;
	int *link;

	bucket = PsxTextureBucket(key);

	for (i = psx_tex_hash[bucket]; i != -1; i = psx_textures[i].next)
	{
		if (psx_textures[i].key == key)
			return i;
	}

	best = -1;

	for (i = 0; i < PSX_TEX_COUNT; i++)
	{
		if (psx_textures[i].key == PSX_TEX_FREE)
		{
			best = i;
			break;
		}

		// the oldest by the distance from the stamp (the stamp may wrap)
		if (best == -1 || psx_tex_stamp - psx_textures[i].used > psx_tex_stamp - psx_textures[best].used)
			best = i;
	}

	tex = &psx_textures[best];

	// out of its bucket
	if (tex->key != PSX_TEX_FREE)
	{
		link = &psx_tex_hash[PsxTextureBucket(tex->key)];

		while (*link != best)
			link = &psx_textures[*link].next;

		*link = tex->next;
	}

	tex->key = key;
	tex->made = 0;
	tex->next = psx_tex_hash[bucket];
	psx_tex_hash[bucket] = best;

	return best;
}

// [A]
// The texture was made from other data than the store has now.
static int PsxTextureStale(int index)
{
	PSXTEXTURE *tex;
	unsigned short clut[256];
	int pages[4];
	int count;
	int size;
	int i;

	tex = &psx_textures[index];

	if (!tex->made || !gl_PsxTextureMade(index))
		return 1;

	count = PsxTexturePages(tex->key, pages);

	for (i = 0; i < count; i++)
	{
		if (tex->built[i] != tpage_version[pages[i]])
			return 1;
	}

	size = PsxTextureClutSize(tex->key);

	if (size != 0 && tex->clut_checked != clut_version)
	{
		tex->clut_checked = clut_version;

		GetPsxTextureClut(tex->key, clut);

		if (memcmp(tex->clut, clut, size * sizeof(unsigned short)) != 0)
			return 1;
	}

	return 0;
}

// [A]
// A PSX texel colour (bits 0-4 red, 5-9 green, 10-14 blue, 15 STP) as an ARGB1555 texel of the
// part of the texture (PSX_TEX_*): the texels of the other part are not drawn.
static unsigned short PsxTexel(unsigned short c, int part)
{
	if (c == 0)
		return PSX_TEXEL_NOT_DRAWN;

	if ((part == PSX_TEX_OPAQUE && (c & 0x8000)) || (part == PSX_TEX_STP && !(c & 0x8000)))
		return PSX_TEXEL_NOT_DRAWN;

	return (unsigned short)(((c & 31) << 10) | (c & (31 << 5)) | ((c >> 10) & 31));
}

// [A]
// The PSX colour of the texel x, y of a page: its areas (PsxTexturePages), colour mode and CLUT colours.
static unsigned short PsxPageColour(unsigned short **area, int mode, const unsigned short *clut, int x, int y)
{
	unsigned short h;

	if (mode == 0)
	{
		h = area[0][y * PSX_TPAGE_WIDTH + (x >> 2)];
		return clut[(h >> ((x & 3) * 4)) & 15];
	}

	if (mode == 1)
	{
		h = area[x >> 7][y * PSX_TPAGE_WIDTH + ((x >> 1) & 63)];
		return clut[(h >> ((x & 1) * 8)) & 255];
	}

	return area[x >> 6][y * PSX_TPAGE_WIDTH + (x & 63)];
}

// [A]
// The texture of the page and CLUT of index from the store, into its glide_gl image.
static void MakePsxTexture(int index)
{
	PSXTEXTURE *tex;
	unsigned short *area[4];
	unsigned short *dst;
	int pages[4];
	int count;
	int mode;
	int part;
	int x;
	int y;

	tex = &psx_textures[index];
	mode = (tex->key >> 21) & 3;
	part = (tex->key >> 23) & 3;
	count = PsxTexturePages(tex->key, pages);

	for (x = 0; x < count; x++)
		area[x] = &tpage_area[pages[x]][0][0];

	GetPsxTextureClut(tex->key, tex->clut);

	dst = psx_tex_pixels;

	for (y = 0; y < PSX_TEX_SIZE; y++)
	{
		for (x = 0; x < PSX_TEX_SIZE; x++)
		{
			*dst++ = PsxTexel(PsxPageColour(area, mode, tex->clut, x, y), part);
		}
	}

	for (x = 0; x < count; x++)
		tex->built[x] = tpage_version[pages[x]];

	tex->clut_checked = clut_version;
	tex->made = gl_UploadPsxTexture(index, psx_tex_pixels);
}

// [A]
// The texture of a PSX polygon for the PC drawing: tpage the tpage word (bits 0-4 the page area,
// 7-8 the colour mode; ABR is not the texture's), clut the CLUT word ((y << 6) | (x >> 4), not
// used by 15 bit pages). Made the current Glide texture until the next SetPsxTexture or grTexSource;
// the polygon's sow / tow are the texel u / v (0..255) times oow, as the PC's.
void SetPsxTexture(int tpage, int clut)
{
	SetPsxTexturePart(tpage, clut, PSX_TEX_ALL);
}

// [A]
// As SetPsxTexture, the part of the texture (PSX_TEX_*) by the STP bit of its texels.
void SetPsxTexturePart(int tpage, int clut, int part)
{
	unsigned int key;
	int index;

	if (!gl_IsActive())
		return;

	if (!psx_tex_ready)
		ResetPsxTextures();

	key = PsxTextureKey(tpage, clut, part);

	if (psx_tex_last >= 0 && psx_textures[psx_tex_last].key == key)
		index = psx_tex_last;
	else
		index = FindPsxTexture(key);

	psx_textures[index].used = ++psx_tex_stamp;
	psx_tex_last = index;

	if (PsxTextureStale(index))
		MakePsxTexture(index);

	gl_SelectPsxTexture(index);
}

//------------------------------------------------------------------------------------------
// [A] psx-pc: images of PSX colours apart from the texture pages (tset.h GetPsxImage)
//
// A slot is PSX_IMAGE_SIZE x PSX_IMAGE_SIZE PSX colours, made into a glide_gl image per part
// (PSX_TEX_*) when drawn after a change, as the textures of the pages are.

static unsigned short psx_image[PSX_IMAGE_SLOTS][PSX_IMAGE_SIZE * PSX_IMAGE_SIZE];
static unsigned int psx_image_version[PSX_IMAGE_SLOTS];
static unsigned int psx_image_built[PSX_IMAGE_SLOTS][PSX_IMAGE_PARTS];	// the version made, 0 none

// [A]
unsigned short *GetPsxImage(int slot)
{
	return psx_image[slot & (PSX_IMAGE_SLOTS - 1)];
}

// [A]
void PsxImageChanged(int slot)
{
	slot &= PSX_IMAGE_SLOTS - 1;

	if (++psx_image_version[slot] == 0)
		psx_image_version[slot] = 1;
}

// [A]
void SetPsxImagePart(int slot, int part)
{
	unsigned short *src;
	int index;
	int i;

	if (!gl_IsActive())
		return;

	slot &= PSX_IMAGE_SLOTS - 1;
	part = part >= 0 && part < PSX_IMAGE_PARTS ? part : PSX_TEX_ALL;
	index = PSX_TEX_COUNT + slot * PSX_IMAGE_PARTS + part;

	if (psx_image_version[slot] == 0)
		psx_image_version[slot] = 1;

	if (psx_image_built[slot][part] != psx_image_version[slot] || !gl_PsxTextureMade(index))
	{
		src = psx_image[slot];

		for (i = 0; i < PSX_IMAGE_SIZE * PSX_IMAGE_SIZE; i++)
			psx_tex_pixels[i] = PsxTexel(src[i], part);

		psx_image_built[slot][part] = gl_UploadPsxTexture(index, psx_tex_pixels) ? psx_image_version[slot] : 0;
	}

	gl_SelectPsxTexture(index);
}

//------------------------------------------------------------------------------------------
// [A] psx-pc: the glyphs with undrawn texels around them (tset.h GetPsxGlyph)
//
// A glyph is copied when it is first drawn, into the image slots after those of GetPsxImage: rows of
// glyphs, PSX_GLYPH_BORDER texels not drawn between them. When a font (a page with a CLUT) was loaded
// again, or there is no more place, all of them are dropped and copied again as they are drawn.

#define PSX_GLYPH_FONTS		16
#define PSX_GLYPH_COUNT		1024
#define PSX_GLYPH_BORDER	1

typedef struct PSXGLYPHFONT
{
	unsigned int key;			// PsxTextureKey, PSX_TEX_ALL
	unsigned int built[4];		// as PSXTEXTURE
	unsigned int clut_checked;
	unsigned short clut[256];
} PSXGLYPHFONT;

typedef struct PSXGLYPH
{
	short font;
	short slot;
	short u, v, w, h;			// in the page
	short x, y;					// in the slot
} PSXGLYPH;

static PSXGLYPHFONT psx_glyph_fonts[PSX_GLYPH_FONTS];
static PSXGLYPH psx_glyphs[PSX_GLYPH_COUNT];
static int psx_glyph_font_count;
static int psx_glyph_count;
static int psx_glyph_slot;					// the place of the next glyph
static int psx_glyph_x = PSX_GLYPH_BORDER;
static int psx_glyph_y = PSX_GLYPH_BORDER;
static int psx_glyph_row;					// the highest glyph of the row

// [A]
static void ResetPsxGlyphs(void)
{
	int slot;

	for (slot = PSX_IMAGE_COUNT; slot < PSX_IMAGE_SLOTS; slot++)
	{
		memset(GetPsxImage(slot), 0, PSX_IMAGE_SIZE * PSX_IMAGE_SIZE * sizeof(unsigned short));
		PsxImageChanged(slot);
	}

	psx_glyph_font_count = 0;
	psx_glyph_count = 0;
	psx_glyph_slot = 0;
	psx_glyph_x = PSX_GLYPH_BORDER;
	psx_glyph_y = PSX_GLYPH_BORDER;
	psx_glyph_row = 0;
}

// [A]
// 1: the page or the CLUT of the font are not those its glyphs were copied from.
static int PsxGlyphFontStale(PSXGLYPHFONT *font)
{
	unsigned short clut[256];
	int pages[4];
	int count;
	int size;
	int i;

	count = PsxTexturePages(font->key, pages);

	for (i = 0; i < count; i++)
	{
		if (font->built[i] != tpage_version[pages[i]])
			return 1;
	}

	size = PsxTextureClutSize(font->key);

	if (size != 0 && font->clut_checked != clut_version)
	{
		font->clut_checked = clut_version;

		GetPsxTextureClut(font->key, clut);

		if (memcmp(font->clut, clut, size * sizeof(unsigned short)) != 0)
			return 1;
	}

	return 0;
}

// [A]
static int FindPsxGlyphFont(unsigned int key)
{
	PSXGLYPHFONT *font;
	int pages[4];
	int count;
	int i;

	for (i = 0; i < psx_glyph_font_count; i++)
	{
		if (psx_glyph_fonts[i].key == key)
		{
			if (!PsxGlyphFontStale(&psx_glyph_fonts[i]))
				return i;

			ResetPsxGlyphs();
			break;
		}
	}

	if (psx_glyph_font_count == PSX_GLYPH_FONTS)
		ResetPsxGlyphs();

	font = &psx_glyph_fonts[psx_glyph_font_count];
	font->key = key;
	font->clut_checked = clut_version;
	GetPsxTextureClut(key, font->clut);

	count = PsxTexturePages(key, pages);

	for (i = 0; i < count; i++)
		font->built[i] = tpage_version[pages[i]];

	return psx_glyph_font_count++;
}

// [A]
// A place for w x h texels; 0: all the slots are full.
static int PlacePsxGlyph(int w, int h)
{
	if (psx_glyph_x + w + PSX_GLYPH_BORDER > PSX_IMAGE_SIZE)
	{
		psx_glyph_x = PSX_GLYPH_BORDER;
		psx_glyph_y += psx_glyph_row + PSX_GLYPH_BORDER;
		psx_glyph_row = 0;
	}

	if (psx_glyph_y + h + PSX_GLYPH_BORDER > PSX_IMAGE_SIZE)
	{
		if (psx_glyph_slot == PSX_GLYPH_IMAGES - 1)
			return 0;

		psx_glyph_slot++;
		psx_glyph_x = PSX_GLYPH_BORDER;
		psx_glyph_y = PSX_GLYPH_BORDER;
		psx_glyph_row = 0;
	}

	return 1;
}

// [A]
int GetPsxGlyph(int tpage, int clut, int u, int v, int w, int h, int *gu, int *gv)
{
	PSXGLYPH *glyph;
	unsigned short *area[4];
	unsigned short *image;
	unsigned int key;
	int pages[4];
	int count;
	int font;
	int x;
	int y;
	int i;

	if (w <= 0 || h <= 0 || u < 0 || v < 0 || u + w > PSX_TEX_SIZE || v + h > PSX_TEX_SIZE
		|| w + PSX_GLYPH_BORDER * 2 > PSX_IMAGE_SIZE || h + PSX_GLYPH_BORDER * 2 > PSX_IMAGE_SIZE)
		return -1;

	key = PsxTextureKey(tpage, clut, PSX_TEX_ALL);
	font = FindPsxGlyphFont(key);

	for (i = 0; i < psx_glyph_count; i++)
	{
		glyph = &psx_glyphs[i];

		if (glyph->font == font && glyph->u == u && glyph->v == v && glyph->w == w && glyph->h == h)
		{
			*gu = glyph->x;
			*gv = glyph->y;
			return glyph->slot;
		}
	}

	if (psx_glyph_count == PSX_GLYPH_COUNT || !PlacePsxGlyph(w, h))
	{
		ResetPsxGlyphs();
		font = FindPsxGlyphFont(key);
	}

	glyph = &psx_glyphs[psx_glyph_count++];
	glyph->font = (short)font;
	glyph->slot = (short)(PSX_IMAGE_COUNT + psx_glyph_slot);
	glyph->u = (short)u;
	glyph->v = (short)v;
	glyph->w = (short)w;
	glyph->h = (short)h;
	glyph->x = (short)psx_glyph_x;
	glyph->y = (short)psx_glyph_y;

	psx_glyph_x += w + PSX_GLYPH_BORDER;

	if (h > psx_glyph_row)
		psx_glyph_row = h;

	count = PsxTexturePages(key, pages);

	for (i = 0; i < count; i++)
		area[i] = GetTPageArea(pages[i]);

	image = GetPsxImage(glyph->slot);

	for (y = 0; y < h; y++)
	{
		for (x = 0; x < w; x++)
			image[(glyph->y + y) * PSX_IMAGE_SIZE + glyph->x + x] = PsxPageColour(area, PsxTPageMode(tpage), psx_glyph_fonts[font].clut, u + x, v + y);
	}

	PsxImageChanged(glyph->slot);

	*gu = glyph->x;
	*gv = glyph->y;
	return glyph->slot;
}
