/*
 * Engine/3dfx/tset.h - globals and functions of Engine/3dfx/tset.c used by other files
 *
 * psx-pc: the PC texture sets are left out (tset.c keeps them under #if 0); [A] the PSX texture
 * pages and CLUTs.
 */

#ifndef ENGINE_3DFX_TSET_H
#define ENGINE_3DFX_TSET_H

#include "sdk_types.h"		// [A] psx-pc: RECT16

#if 0 // [A] psx-pc: the PC texture sets
// globals
extern TextureSet TextureSlots[];
extern char gUsedTSets[1024][70];

// functions
extern void AddTextureSet16(int tset, void *data);
extern void AddTextureSet8(int Parent, char *ParentData, char *ChildData);
extern void CheckUnpackRegionTSets(void);
extern void InitTextureSpace(void);
extern void ReplaceTextureSet(int num, void *tmem);
#endif

// [A] psx-pc: the PSX texture pages and CLUTs (tset.c)
#define PSX_TPAGE_COUNT		32		// page areas of 64 x 256 halfwords: tpage & 0x1F
#define PSX_TPAGE_WIDTH		64
#define PSX_TPAGE_HEIGHT	256
#define PSX_CLUT_COUNT		32768	// clut words: (y << 6) | (x >> 4)
#define PSX_CLUT_ROWS		512		// 64 clut words a row

extern unsigned int tpage_version[PSX_TPAGE_COUNT];	// counts the loads into each page area

extern void InitTextureStore(void);
extern void LoadTPageImage(RECT16 *rect, void *data);
extern void LoadClutImage(RECT16 *rect, void *data);
extern unsigned short *GetTPageArea(int page);
extern unsigned short *GetClutData(int clut);

// [A] psx-pc: the texture of a PSX polygon for the PC drawing (docs/psx_pc_render.md, package T):
// the Glide texture of the page tpage (the tpage word: page, colour mode, ABR) drawn with the CLUT
// word clut is made the current one (grTexSource)
extern void SetPsxTexture(int tpage, int clut);

// [A] psx-pc: the parts of a texture by the STP bit of its texels (SetPsxTexturePart): all the
// drawn texels, those without STP (drawn opaque in a semi-transparent primitive), those with it
// (blended)
#define PSX_TEX_ALL		0
#define PSX_TEX_OPAQUE	1
#define PSX_TEX_STP		2

extern void SetPsxTexturePart(int tpage, int clut, int part);

// [A] psx-pc: images of PSX colours (15 bit + STP) apart from the texture pages, for a bitmap the
// PC draws from texture pages of its own (the full screen map, overmap.c): GetPsxImage gives the
// 256 x 256 colours of a slot to fill, PsxImageChanged tells they changed, SetPsxImagePart makes
// the part (PSX_TEX_*) of the slot the current texture, as SetPsxTexturePart
#define PSX_IMAGE_COUNT		4
#define PSX_IMAGE_SIZE		256

extern unsigned short *GetPsxImage(int slot);
extern void PsxImageChanged(int slot);
extern void SetPsxImagePart(int slot, int part);

// [A] psx-pc: a copy of the w x h texels at u, v of a page (a glyph) with undrawn texels around it, for the
// bilinear filter: the glyphs of the PSX fonts touch each other. The slot for SetPsxImagePart and the place
// of the copy in it (gu, gv); -1 when there is none
extern int GetPsxGlyph(int tpage, int clut, int u, int v, int w, int h, int *gu, int *gv);

#endif // ENGINE_3DFX_TSET_H
