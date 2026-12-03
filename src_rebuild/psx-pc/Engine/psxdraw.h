// [A]
/*
 * Engine/psxdraw.h - [A] psx-pc: the drawing of the PSX game code on the PC device
 *
 * Not an original file. Each PSX addPrim site becomes a call here, with the values the PSX code
 * puts into the primitive: screen xy (the 512x240 PSX screen), colours, u/v in texels (0..255),
 * the tpage / clut words, the semi-transparency and shade-texture bits, and the OT index the
 * primitive is linked to. See docs/psx_render.md.
 *
 * Order (the PSX ordering table, no depth buffer): a frame keeps one list per OT index. Lists are
 * drawn from the highest index to 0 (far to near, as DrawOTag of a ClearOTagR table), and within
 * an index the primitive added last is drawn first (addPrim links at the head).
 *
 * The draw state is replayed in that order as on the GPU: a textured polygon or a draw mode
 * (PD_AddDrawMode: DR_TPAGE / DR_MODE) sets the current texture page and semi-transparency mode
 * (tpage bits 5-6); untextured semi-transparent primitives and sprites (SPRT) use the current one.
 */

#ifndef PSXDRAW_H
#define PSXDRAW_H

#include "sdk_types.h"

#define PD_SCREEN_W			512		// the PSX draw area (SetDefDrawEnv 512 x 240)
#define PD_SCREEN_H			240
#define PD_OT_SIZE			8192	// the OT indices PD_Add* takes: 0 .. PD_OT_SIZE - 1

// flags of PD_Add*
#define PD_SEMITRANS		0x01	// setSemiTrans
#define PD_SHADETEX			0x02	// setShadeTex: the texel as it is, no colour modulation
#define PD_TEXTURED			0x04	// a textured polygon (POLY_FT*, POLY_GT*): tpage / clut / uv used
#define PD_GOURAUD			0x08	// colours per vertex (POLY_G*, POLY_GT*, LINE_G*); else rgb of vertex 0

// a vertex: what the PSX primitive holds for it
typedef struct PD_VERT
{
	short x;
	short y;
	unsigned char u;
	unsigned char v;
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char pad;
} PD_VERT;

// the semi-transparency mode in tpage bits 5-6 (getTPage abr)
#define PD_TPAGE_ABR(tpage)	(((tpage) >> 5) & 3)

// frame (D3DGlide/psx_gl.c draws, Engine/3dfx/gfxinit.c clears and swaps)
extern int PD_Init(void);
extern void PD_Shutdown(void);
extern void PD_BeginFrame(void);
extern void PD_EndFrame(void);
extern void PD_Flush(void);
extern void PD_KeepLastFrame(void);
extern int PD_IsActive(void);

// -screenshot <file> <frame> (host_main.c): the frame shown as number <frame> into a BMP
extern char gScreenshotFile[128];
extern int gScreenshotFrame;

// primitives
extern void PD_AddPoly(int ot, int nverts, int flags, unsigned short tpage, unsigned short clut, const PD_VERT *v);
extern void PD_AddLine(int ot, int flags, const PD_VERT *v0, const PD_VERT *v1);
extern void PD_AddTile(int ot, int flags, int x, int y, int w, int h, unsigned int rgb);
extern void PD_AddSprite(int ot, int flags, int x, int y, int w, int h, int u, int v, unsigned short clut, unsigned int rgb);
extern void PD_AddDrawMode(int ot, unsigned short tpage);
extern void PD_AddCallback(int ot, void (*func)(void *data), void *data);

// projection for the drawing code (float, docs/psx_platform_update.md rule 5): the PSX GTE
// rtps / rtpt results with the limits the PSX culling tests rely on
extern void PD_SetRotMatrix(const IMATRIX *m);
extern void PD_SetTransVector(int x, int y, int z);
extern void PD_SetTransMatrix(const IMATRIX *m);
extern void PD_SetGeomOffset(int ofx, int ofy);
extern int PD_RotTransPers(const SVECTOR *v, DVECTOR *sxy, int *sz);
extern int PD_RotTransPers3(const SVECTOR *v0, const SVECTOR *v1, const SVECTOR *v2,
	DVECTOR *sxy0, DVECTOR *sxy1, DVECTOR *sxy2, int *sz0, int *sz1, int *sz2);

// colours as the PSX packs them: r in the low byte (setRGB0, CVECTOR, 0x00BBGGRR)
#define PD_RGB(r, g, b)		((unsigned int)(unsigned char)(r) | ((unsigned int)(unsigned char)(g) << 8) | ((unsigned int)(unsigned char)(b) << 16))

#endif // PSXDRAW_H
