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

typedef struct PSXGLVERTEX
{
	float x;					// PSX screen pixels (512 x 240)
	float y;
	float z;					// 0 for the screen-space primitives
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
} PSXGLVERTEX;

#define PSXGL_TRIANGLES		0
#define PSXGL_LINES			1

int psxgl_Init(void);
void psxgl_Shutdown(void);
int psxgl_Active(void);
void psxgl_UseLayer(int layer);
void psxgl_Begin(void);
void psxgl_Draw(int primitive, int subtract, const PSXGLVERTEX *v, int count);
void psxgl_End(void);
void psxgl_ReadPixels(int x, int y, int w, int h, unsigned short *out);
void psxgl_SetDrawArea(int x, int y, int w, int h);	// [A] DR_AREA

#endif // PSX_GL_H
