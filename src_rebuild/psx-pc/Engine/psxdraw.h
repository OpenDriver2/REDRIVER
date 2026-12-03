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
extern void PD_AddDrawArea(int ot, int x, int y, int w, int h);	// [A] DR_AREA
extern void PD_MakeImmediate(void);								// [A] DrawPrim: the last command at index 0 moved to the end
extern void PD_UseTPage(unsigned short tpage);					// [A] in a callback that loaded a page

// reading the frame back (for a PSX DR_MOVE / StoreImage of screen pixels): call it from a
// PD_AddCallback function, so it sees what was drawn up to that place of the order
extern void PD_ReadPixels(int x, int y, int w, int h, unsigned short *out);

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

// packed-word helpers of the PSX drawing code (psx-pc stage 4, appended)
extern unsigned int PD_RotTransPersXY(const SVECTOR *v, int *sz);
extern void PD_SetVert(PD_VERT *p, unsigned int xy, unsigned int uv, unsigned int rgb);
extern int PD_CodeFlags(unsigned int word);
extern int PD_NormalClip(unsigned int xy0, unsigned int xy1, unsigned int xy2);

//------------------------------------------------------------------------------------------
// [A] The 3D path: the float drawing as the PC engine (docs/psx_render.md, "The 3D path").
//
// The vertices of the world, the cars and the effects go to the device in view space as floats;
// the device projects them at the window's resolution (sub-pixel), with perspective-correct
// textures, clips them at the near plane and tests them against the depth buffer (the view z, as
// the PC's w-buffer). The PSX code keeps its integer results (PD_RotTransPers*) for its culling and
// OT indices; the OT index still orders the 3D primitives among the 2D ones and the transparent
// ones among themselves.

// a vertex in view space, the PSX axes: x right, y down, z ahead (the aspect of the camera
// matrix included, so the screen is ofx + x * scr_z / z, ofy + y * scr_z / z)
typedef struct PD_VIEW
{
	float x;
	float y;
	float z;
} PD_VIEW;

// more flags of PD_AddPoly3 / PD_AddLine3 (with PD_SEMITRANS ...)
#define PD_NODEPTHWRITE		0x10	// tested but not written (semi-transparent primitives always)
#define PD_DECAL			0x20	// lies on a surface drawn before it: shadows, tracks, road marks
#define PD_NODEPTHTEST		0x40	// projected only, no depth (the sky)

// The camera: the float rotation is made from camera_angle by IBuildWorldMatrix (asmmath.c), as
// the integer inv_camera_matrix is; when inv_camera_matrix was set some other way (the motel, the
// look-at cameras) it is taken from that. The position is camera_position.
extern void PD_SetCameraAngles(int ax, int ay, int az, int flip_y, int flip_x);

// The transform of the next PD_RotTransPersV / PD_TransformV calls (as PD_SetRotMatrix and
// PD_SetTransVector, but in float from the world):
// rotation = camera * obj (obj NULL: the camera alone), translation = camera * (world - camera).
extern void PD_SetObjectRot(const IMATRIX *obj);
extern void PD_SetObjectPos(int wx, int wy, int wz);

// v transformed by the current transform (PD_SetObject* or PD_SetRotMatrix / PD_SetTransVector)
extern void PD_TransformV(const SVECTOR *v, PD_VIEW *view);

// PD_RotTransPers that also gives the view space vertex (view may be NULL)
extern int PD_RotTransPersV(const SVECTOR *v, DVECTOR *sxy, int *sz, PD_VIEW *view);
extern unsigned int PD_RotTransPersXYV(const SVECTOR *v, int *sz, PD_VIEW *view);

// PD_AddPoly with the vertices p in view space: v gives the colours and u / v only (its x / y are
// not used). nverts 3 or 4 in the PSX order. Opaque primitives write the depth; PD_SEMITRANS ones
// do not.
extern void PD_AddPoly3(int ot, int nverts, int flags, unsigned short tpage, unsigned short clut, const PD_VERT *v, const PD_VIEW *p);
extern void PD_AddLine3(int ot, int flags, const PD_VERT *v0, const PD_VERT *v1, const PD_VIEW *p0, const PD_VIEW *p1);

#endif // PSXDRAW_H
