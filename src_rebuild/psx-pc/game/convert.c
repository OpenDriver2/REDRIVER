#include "driver.h"
/* Driver 1 PSX - matrix / GTE conversion helpers and the random table.
   IDA folder: GAME\CONVERT.C, addresses 0x4E948-0x4FFE8.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdlib.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: randomTable occupies 0xBDD40-0xBDE3E and IDA's unk_BDE3F is the byte
   at 0xBDE3F. RandomInit's descending loop relies on their adjacency, so one
   256-byte array is used: randomTable[i] = i, unk_BDE3F = 255. */
static unsigned char randomTable[256];

// [0x4E948] [D]
void Calc_Object_MatrixYZX(IMATRIX *mat, SVECTOR *angles)
{
	/* only the rotation part: the translation is kept */
	mat->m[0][0] = ONE;
	mat->m[0][1] = 0;
	mat->m[0][2] = 0;
	mat->m[1][0] = 0;
	mat->m[1][1] = ONE;
	mat->m[1][2] = 0;
	mat->m[2][0] = 0;
	mat->m[2][1] = 0;
	mat->m[2][2] = ONE;
	IRotMatrixX(angles->vx, mat);
	IRotMatrixZ(angles->vz, mat);
	IRotMatrixY(angles->vy, mat);
}

// [0x4E9C4] [D]
IMATRIX *Calc_Object_MatrixXYZ(IMATRIX *matrix, SVECTOR *angles)
{
	/* only the rotation part: the translation is kept */
	matrix->m[0][0] = ONE;
	matrix->m[0][1] = 0;
	matrix->m[0][2] = 0;
	matrix->m[1][0] = 0;
	matrix->m[1][1] = ONE;
	matrix->m[1][2] = 0;
	matrix->m[2][0] = 0;
	matrix->m[2][1] = 0;
	matrix->m[2][2] = ONE;
	IRotMatrixX(angles->vx, matrix);
	IRotMatrixY(angles->vy, matrix);
	return IRotMatrixZ(angles->vz, matrix);
}

// [0x4EA98] [D] [A]
// NOTE: [A] psx-pc: the PsyQ LIBGTE RotMatrix it wraps, in integers here (no GTE state):
// m = Rx * Ry * Rz of the angles, with the PsyQ sums of products. Its users draw (InitDebris'
// debris spin tables, ShowFlare, the overhead map).
IMATRIX *RotMatrixXYZ(IMATRIX *matrix, SVECTOR *rotation)
{
	int c0, c1, c2;
	int s0, s1, s2;
	int s2p0, s2m0, c2p0, c2m0;
	int s2c0, s2s0, c2c0, c2s0;

	c0 = rcos(rotation->vx);
	c1 = rcos(rotation->vy);
	c2 = rcos(rotation->vz);
	s0 = rsin(rotation->vx);
	s1 = rsin(rotation->vy);
	s2 = rsin(rotation->vz);
	s2p0 = rsin(rotation->vz + rotation->vx);
	s2m0 = rsin(rotation->vz - rotation->vx);
	c2p0 = rcos(rotation->vz + rotation->vx);
	c2m0 = rcos(rotation->vz - rotation->vx);
	s2c0 = (s2p0 + s2m0) / 2;
	c2s0 = (s2p0 - s2m0) / 2;
	s2s0 = (c2m0 - c2p0) / 2;
	c2c0 = (c2m0 + c2p0) / 2;

	matrix->m[0][0] = (c2 * c1) >> 12;
	matrix->m[1][0] = s2c0 + ((c2s0 * s1) >> 12);
	matrix->m[2][0] = s2s0 - ((c2c0 * s1) >> 12);
	matrix->m[0][1] = -((s2 * c1) >> 12);
	matrix->m[1][1] = c2c0 - ((s2s0 * s1) >> 12);
	matrix->m[2][1] = c2s0 + ((s2c0 * s1) >> 12);
	matrix->m[0][2] = s1;
	matrix->m[1][2] = -((c1 * s0) >> 12);
	matrix->m[2][2] = (c1 * c0) >> 12;

	return matrix;
#if 0 // the PSX call
	return RotMatrix(rotation, matrix);
#endif
}

// [0x4FA7C] [D] [A]
// NOTE: IDA's v1..v9 copy the rotated matrix into dead locals; dropped.
// NOTE: [A] psx-pc: the matrix (inv_camera_matrix, no translation) goes to the projection of the
// PC drawing (PD_SetRotMatrix, Engine/psxdraw.c; rule 5), not to the GTE of the step
// (ISetRotMatrix): the PSX drawing after it (DrawSkyDome) projects with it. m (RotMatrixYXZ of
// the camera angle) is not used by the original either and is left out. The PSX code is kept below.
void ScaleCamera(void)
{
	IMATRIX m2;

	// MulMatrix0 of the identity and inv_camera_matrix: inv_camera_matrix itself. Not called: the
	// integer MulMatrix0 of the step loads the step's GTE matrix (asmmath.c).
	m2 = inv_camera_matrix;
	m2.t[0] = 0;		// TransMatrix(&m2, &v), v zero
	m2.t[1] = 0;
	m2.t[2] = 0;
	PD_SetRotMatrix(&m2);
	PD_SetTransMatrix(&m2);
#if 0
	IMATRIX m;
	IMATRIX m0;
	IMATRIX m2;
	IVECTOR v;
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
	ISetRotMatrix(&m2);
	ISetTransMatrix(&m2);
#endif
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
