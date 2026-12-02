// [A]
/*
 * sdk_types.h - [A] the basic types of the PSX SDK that the game code uses, for psx-pc
 *
 * Not an original file. The game step keeps the PSX layouts: the PSX MATRIX is IMATRIX and the
 * PSX VECTOR is IVECTOR here (the PC names MATRIX / VECTOR are the float types of the PC drawing).
 * Only data types: no PsyQ functions and no drawing primitives (see docs/psx_platform_update.md).
 */

#ifndef SDK_TYPES_H
#define SDK_TYPES_H

typedef unsigned char	u_char;
typedef unsigned short	u_short;
typedef unsigned int	u_int;
typedef unsigned long	u_long;
typedef unsigned char	uchar;
typedef unsigned short	ushort;
typedef unsigned int	uint;
typedef unsigned long	ulong;

typedef struct SVECTOR
{
	short vx, vy, vz;
	short pad;
} SVECTOR;

// the PSX VECTOR; the 4th word is pad in the PSX code and vw in the PC code
typedef struct IVECTOR
{
	int vx, vy, vz;
	union
	{
		int pad;
		int vw;
	};
} IVECTOR;

// the PSX MATRIX: 4096 is 1.0
typedef struct IMATRIX
{
	short m[3][3];
	int t[3];
} IMATRIX;

typedef struct CVECTOR
{
	u_char r, g, b, cd;
} CVECTOR;

typedef struct DVECTOR
{
	short vx, vy;
} DVECTOR;

typedef struct RECT16
{
	short x, y;
	short w, h;
} RECT16;

#ifndef ABS
#define ABS(x)	((x) < 0 ? -(x) : (x))
#endif

#endif // SDK_TYPES_H
