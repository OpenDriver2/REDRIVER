#include "driver.h"
/* Driver 1 PSX - matrix / GTE conversion helpers and the random table.
   IDA folder: GAME\CONVERT.C, addresses 0x4E948-0x4FFE8.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdlib.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts: the fields used here sit at the verified
   IDA offsets. Propose moving SVECTOR/VECTOR/MATRIX to a shared PSX header. */



/* Other-file data. NOTE: IDA types CameraCnt as char[4]; game/main.c defines
   it as an int and iview/interview.c as int[4]. The byte array matches the
   accesses in this file (the first byte of the little-endian int). */

/* LIBGTE / LIBC externs (PsyQ prototypes). */

/* NOTE: randomTable occupies 0xBDD40-0xBDE3E and IDA's unk_BDE3F is the byte
   at 0xBDE3F. RandomInit's descending loop relies on their adjacency, so one
   256-byte array is used: randomTable[i] = i, unk_BDE3F = 255. */
static unsigned char randomTable[256];

// [0x4E948] [D]
void Calc_Object_MatrixYZX(MATRIX *mat, SVECTOR *angles)
{
	memset(mat, 0, sizeof(*mat));
	mat->m[0][0] = 4096;
	mat->m[1][1] = 4096;
	mat->m[2][2] = 4096;
	RotMatrixX(angles->vx, mat);
	RotMatrixZ(angles->vz, mat);
	RotMatrixY(angles->vy, mat);
}

// [0x4E9C4] [D]
MATRIX *Calc_Object_MatrixXYZ(MATRIX *matrix, SVECTOR *angles)
{
	memset(matrix, 0, sizeof(*matrix));
	matrix->m[0][0] = 4096;
	matrix->m[1][1] = 4096;
	matrix->m[2][2] = 4096;
	RotMatrixX(angles->vx, matrix);
	RotMatrixY(angles->vy, matrix);
	return RotMatrixZ(angles->vz, matrix);
}

// [0x4EA98] [D]
MATRIX *RotMatrixXYZ(MATRIX *matrix, SVECTOR *rotation)
{
	return RotMatrix(rotation, matrix);
}

// [0x4FA7C] [D]
// NOTE: IDA's v1..v9 copy the rotated matrix into dead locals; dropped.
void ScaleCamera(void)
{
	MATRIX m;
	MATRIX m0;
	MATRIX m2;
	VECTOR v;
	SVECTOR r;

	r.vx = 0;
	r.vz = 0;
	memset(&v, 0, 12);
	r.vy = camera_angle.vy;
	RotMatrixYXZ(&r, &m);

	memset(&m0, 0, sizeof(m0));
	m0.m[0][0] = 4096;
	m0.m[1][1] = 4096;
	m0.m[2][2] = 4096;

	MulMatrix0(&m0, &inv_camera_matrix, &m2);
	TransMatrix(&m2, &v);
	SetRotMatrix(&m2);
	SetTransMatrix(&m2);
}

// [0x4FF4C] [D]
// NOTE: seed1 and seed2 are in the IDB signature but never read by the body.
void RandomInit(int seed1, int seed2)
{
	int i;
	int j;
	int k;
	unsigned char tmp;

	(void)seed1;
	(void)seed2;
	for (i = 0; i < 256; i++)
		randomTable[i] = (unsigned char)i;
	for (i = 0; i < 1000; i++)
	{
		j = rand() & 0xFF;
		k = rand() & 0xFF;
		tmp = randomTable[j];
		randomTable[j] = randomTable[k];
		randomTable[k] = tmp;
	}
}

// [0x4FFE8] [D]
int Random(unsigned char index)
{
	return randomTable[(CameraCnt + index) & 0xFF] | (randomTable[(CameraCnt - index) & 0xFF] << 8);
}
