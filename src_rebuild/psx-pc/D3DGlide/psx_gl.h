// [A]
/*
 * D3DGlide/psx_gl.h - [A] psx-pc: the PSX drawing on the OpenGL device (psx_gl.c)
 *
 * Not an original file. Engine/psxdraw.c orders the primitives (the OT) and hands them here.
 */

#ifndef PSX_GL_H
#define PSX_GL_H

// texture layers of PSXGLVERTEX.layer
#define PSXGL_LAYER_NONE	-1
#define PSXGL_LAYER_4BIT	0		// + page: 4 bit indices of the page
#define PSXGL_LAYER_8BIT	32		// + page: 8 bit indices of the page and the next
#define PSXGL_LAYER_15BIT	64		// + page: 15 bit colours of the page and the 3 next

// PSXGLVERTEX.flags
#define PSXGL_SHADETEX		0x01
#define PSXGL_SEMITRANS		0x02
#define PSXGL_ABR_SHIFT		2		// bits 2-3: the semi-transparency mode
#define PSXGL_3D			0x10	// x y z are view space (PD_VIEW): projected, clipped and depth tested
#define PSXGL_NODEPTHWRITE	0x20	// 3D: tested, the depth buffer is not written
#define PSXGL_DECAL			0x40	// 3D: the depth moved towards the eye (on a surface: shadows, tracks)
#define PSXGL_NODEPTHTEST	0x80	// 3D: projected and clipped only (the sky)

// the depth range of the 3D primitives, view z (PSX units)
#define PSXGL_NEAR			8.0f
#define PSXGL_FAR			131072.0f

typedef struct PSXGLVERTEX
{
	float x;					// PSX screen pixels (512 x 240); PSXGL_3D: view space
	float y;
	float z;					// 0 for the screen-space primitives; PSXGL_3D: the view z
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char a;
	float u;					// texels of the page
	float v;
	short clutx;				// the CLUT in the CLUT texture: (clut & 63) * 16, clut >> 6
	short cluty;
	short layer;
	short flags;
	unsigned char umin;			// [A] the texels of the primitive (its u/v bounds): the bilinear
	unsigned char vmin;			// filter does not read past them
	unsigned char umax;
	unsigned char vmax;
} PSXGLVERTEX;

#define PSXGL_TRIANGLES		0
#define PSXGL_LINES			1

int psxgl_Init(void);
void psxgl_Shutdown(void);
int psxgl_Active(void);
void psxgl_UseLayer(int layer);
void psxgl_Begin(void);
void psxgl_Draw(int primitive, int subtract, const PSXGLVERTEX *v, int count);
void psxgl_SetProjection(float ofx, float ofy, float h);	// [A] the 3D primitives: SetGeomOffset, scr_z

// depth state of a batch (psxgl_SetDepth): no test (the 2D primitives), test and write, test only
#define PSXGL_DEPTH_OFF		0
#define PSXGL_DEPTH_WRITE	1
#define PSXGL_DEPTH_TEST	2
void psxgl_SetDepth(int mode);
void psxgl_End(void);
void psxgl_ReadPixels(int x, int y, int w, int h, unsigned short *out);
void psxgl_SetDrawArea(int x, int y, int w, int h);	// [A] DR_AREA
void psxgl_SetFilter(int bilinear);	// [A] the bilinear texture filter of the 3D primitives

#endif // PSX_GL_H
