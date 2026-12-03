// [A]
/*
 * pc_types.h - [A] psx-pc: the types of the PC engine (game6.4g/dr_types.h) that the PSX game does
 * not have
 *
 * Not an original file. The PC drawing keeps its float MATRIX / VECTOR (docs/psx_platform_update.md,
 * rule 5: rendering on the float MATRIX); the PSX game step has IMATRIX / IVECTOR (sdk_types.h).
 * The layouts are those of game6.4g/dr_types.h. Only PC-only types go here: a name the PSX game
 * defines too (MODEL, CAR_DATA, ...) is the PSX one (docs/psx_inventory.md, section 6).
 */

#ifndef PC_TYPES_H
#define PC_TYPES_H

#define FX_GLIDE_NO_FUNC_PROTO
#include <glide.h>

// math.h of the PC engine

typedef struct VECTOR
{
	float vx;
	float vy;
	float vz;
} VECTOR;

typedef struct VECTOR4
{
	float vx;
	float vy;
	float vz;
	float vw;
} VECTOR4;

typedef struct MATRIX
{
	float m[4][3];
	float t[4];
} MATRIX;

// a 256x256 texture set (texture page) of the PC game (Engine/3dfx/tset.c)
typedef struct TextureSet
{
	char flags;
	unsigned char texture_slot;		// 255: not in texture memory
	char unk_3;
	char unk_4;
	void *data;
	int texture_ram_address;
	GrTexInfo *TInfo;
} TextureSet;

typedef struct HARDWARE_SETTINGS
{
	int rbits;
	int rshift;
	int gbits;
	int gshift;
	int bbits;
	int bshift;
	int abits;
	int ashift;
	int emulate_8bit;
	int device_flags;
	unsigned short *texlookup16;
} HARDWARE_SETTINGS;

// a model vertex of the PC drawing (game6.4g/dr_types.h), rotated and projected once per object
// (conv_points, VertexRotatePers)
typedef struct VERTEX
{
	int computed;		// current_vertex_computed_value when done this frame
	float oow;
	float ooz;
	float vx;
	float vy;
	float vz;
	float tx;			// rotated x / y before the projection
	float ty;
} VERTEX;

#endif // PC_TYPES_H
