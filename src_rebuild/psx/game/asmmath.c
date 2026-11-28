#include "driver.h"
/* Driver 1 PSX - math helpers: 2D point tests, GTE camera helpers and matrices.
   IDA folder: GAME\ASMMATH.C, addresses 0x24370-0x1C9EBC.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts: the fields used here sit at the verified
   IDA offsets. Propose moving these to a shared PSX type header. */





/* NOTE: BOOL is int in the original PSX build. */

/* GTE helpers. The original used raw cop2 instructions where PsyQ has no
   macro; those register details are not bit-exact in the Windows build.
   NOTE: the fallback macros keep this file compiling without libgte.h. */
#ifndef gte_ldir
#define gte_ldir(x, y, z)	((void)((x), (y), (z)))
#endif
#ifndef gte_lcir
#define gte_lcir()			((void)0)
#endif
#ifndef gte_ldtr
#define gte_ldtr(x, y, z)	((void)((x), (y), (z)))
#endif
#ifndef gte_ldfcdir
#define gte_ldfcdir(x, y, z)	((void)((x), (y), (z)))
#endif
#ifndef gte_ldlvl
#define gte_ldlvl(v)		((void)(v))
#endif
#ifndef gte_stlvl
#define gte_stlvl(v)		((void)(v))
#endif


/* Other-file data (addresses from the IDB). */

// [0x24370] [D]
BOOL PointInTri2d(int x, int z, XYPAIR *verts)
{
	int x0, y0, x1, y1, x2, y2;

	x0 = verts[0].x;
	y0 = verts[0].y;
	x1 = verts[1].x;
	y1 = verts[1].y;
	x2 = verts[2].x;
	y2 = verts[2].y;
	if ((x - x0) * (y1 - y0) - (z - y0) * (x1 - x0) < 0)
		return 0;
	return (x - x1) * (y2 - y1) - (z - y1) * (x2 - x1) >= 0
		&& (x - x2) * (y0 - y2) - (z - y2) * (x0 - x2) >= 0;
}

// [0x24418] [D]
// NOTE: the PSX version tests the bounding box of corners 0 and 2, not the
// polygon edges (unlike the PC PointInQuad2d).
BOOL PointInQuad2d(int x, int z, XYPAIR *verts)
{
	int x2, y0, y2;
	int inside;

	x2 = verts[2].x;
	if (verts[0].x >= x2)
	{
		if (x < x2 || verts[0].x < x)
			return 0;
	}
	else
	{
		if (x < verts[0].x || x2 < x)
			return 0;
	}
	y0 = verts[0].y;
	y2 = verts[2].y;
	if (y0 >= y2)
	{
		if (z < y2)
			return 0;
		inside = y0 < z;
	}
	else
	{
		if (z < y0)
			return 0;
		inside = y2 < z;
	}
	return !inside;
}

// [0x26794] [D]
// NOTE: the original subtracts the GTE far-colour registers RFC/GFC/BFC (used
// as scratch for camera_position by SetCameraVector) and applies the matrix to
// IR with gte_lcir before storing the result into TRX/TRY/TRZ. The C compute
// below reproduces that fixed-point result; the macro calls keep the GTE side
// effects of the original.
int Apply_InvCameraMatrixAndSetMatrix(VECTOR *pos, MATRIX *matrix)
{
	int x, y, z;
	int tx, ty, tz;

	// NOTE: cfc2 RFC/GFC/BFC (no PsyQ macro) read camera_position.
	x = pos->vx - camera_position.vx;
	y = pos->vy - camera_position.vy;
	z = pos->vz - camera_position.vz;
	gte_ldir(x, y, z);					// original: mtc2 IR1/IR2/IR3
	gte_lcir();
	SetRotMatrix(matrix);				// original: ctc2 R11R12 .. R33
	tx = (matrix->m[0][0] * x + matrix->m[0][1] * y + matrix->m[0][2] * z) >> 12;
	ty = (matrix->m[1][0] * x + matrix->m[1][1] * y + matrix->m[1][2] * z) >> 12;
	tz = (matrix->m[2][0] * x + matrix->m[2][1] * y + matrix->m[2][2] * z) >> 12;
	gte_ldtr(tx, ty, tz);				// original: mfc2 IR1/IR2/IR3, ctc2 TRX/TRZ
	return tz;
}

// [0x2680C] [D]
// NOTE: same GTE sequence as above without loading a rotation matrix.
int Apply_InvCameraMatrixSetTrans(VECTOR *pos)
{
	int x, y, z;
	int tx, ty, tz;

	// NOTE: cfc2 RFC/GFC/BFC (no PsyQ macro) read camera_position.
	x = pos->vx - camera_position.vx;
	y = pos->vy - camera_position.vy;
	z = pos->vz - camera_position.vz;
	gte_ldir(x, y, z);
	gte_lcir();
	tx = x;
	ty = y;
	tz = z;
	gte_ldtr(tx, ty, tz);
	return tz;
}

// [0x2C53C] [D]
// NOTE: the original writes camera_position into the GTE far-colour registers
// with ctc2 21/22/23; gte_ldfcdir is the equivalent PsyQ macro.
void SetCameraVector(void)
{
	gte_ldfcdir(camera_position.vx, camera_position.vy, camera_position.vz);
}

// [0x2C564] [D]
void Apply_Inv_CameraMatrix(VECTOR *v)
{
	gte_ldlvl(v);
	gte_lcir();
	gte_stlvl(v);
}

// [0x4EA40] [D]
// NOTE: IDA symbol _RotMatrixX: the game wrapper, distinct from LIBGTE's
// RotMatrixX(int r, MATRIX *m) which it calls.
MATRIX *_RotMatrixX(MATRIX *m, short angle)
{
	return RotMatrixX(angle, m);
}

// [0x4EA6C] [D]
// NOTE: IDA symbol _RotMatrixY: the game wrapper, see _RotMatrixX.
MATRIX *_RotMatrixY(MATRIX *m, short angle)
{
	return RotMatrixY(angle, m);
}

// [0x4EAC0] [D]
// NOTE: IDA symbol _MatrixRotate. Applies the current GTE rotation; the VECTOR
// pad is deliberately not copied back.
void MatrixRotate(VECTOR *pos)
{
	VECTOR rotated;

	ApplyRotMatrixLV(pos, &rotated);
	pos->vx = rotated.vx;
	pos->vy = rotated.vy;
	pos->vz = rotated.vz;
}

// [0x4EB10] [D]
// NOTE: only the 3x3 rotation part is transposed; translation is not inverted.
void InvertMatrix(MATRIX *a, MATRIX *b)
{
	b->m[0][0] = a->m[0][0];
	b->m[0][1] = a->m[1][0];
	b->m[0][2] = a->m[2][0];
	b->m[1][0] = a->m[0][1];
	b->m[1][1] = a->m[1][1];
	b->m[1][2] = a->m[2][1];
	b->m[2][0] = a->m[0][2];
	b->m[2][1] = a->m[1][2];
	b->m[2][2] = a->m[2][2];
}

// [0x4EB7C] [D]
MATRIX *BuildWorldMatrix(void)
{
	MATRIX m;

	memset(&m, 0, sizeof(m));
	m.m[0][0] = 4096;
	m.m[1][1] = 4096;
	m.m[2][2] = 4096;
	RotMatrixY(camera_angle.vy, &m);
	RotMatrixZ(camera_angle.vz, &m);
	RotMatrixX(camera_angle.vx, &m);
	MulMatrix0(&aspect, &m, &inv_camera_matrix);
	if (gCheatFlags.Australia)
	{
		inv_camera_matrix.m[1][0] = -inv_camera_matrix.m[1][0];
		inv_camera_matrix.m[1][2] = -inv_camera_matrix.m[1][2];
		inv_camera_matrix.m[1][1] = -inv_camera_matrix.m[1][1];
	}
	if (gCheatFlags.Australia != gCheatFlags.MagicMirror)
	{
		inv_camera_matrix.m[0][0] = -inv_camera_matrix.m[0][0];
		inv_camera_matrix.m[0][1] = -inv_camera_matrix.m[0][1];
		inv_camera_matrix.m[0][2] = -inv_camera_matrix.m[0][2];
	}

	memset(&face_camera_work, 0, sizeof(face_camera_work));
	face_camera_work.m[0][0] = 4096;
	face_camera_work.m[2][2] = 4096;
	camera_matrix.m[0][0] = inv_camera_matrix.m[0][0];
	camera_matrix.m[0][1] = inv_camera_matrix.m[1][0];
	camera_matrix.m[0][2] = inv_camera_matrix.m[2][0];
	camera_matrix.m[1][0] = inv_camera_matrix.m[0][1];
	camera_matrix.m[1][1] = inv_camera_matrix.m[1][1];
	camera_matrix.m[1][2] = inv_camera_matrix.m[2][1];
	camera_matrix.m[2][0] = inv_camera_matrix.m[0][2];
	camera_matrix.m[2][1] = inv_camera_matrix.m[1][2];
	camera_matrix.m[2][2] = inv_camera_matrix.m[2][2];
	RotMatrixY(-camera_angle.vy & 0xFFF, &face_camera_work);
	return MulMatrix0(&inv_camera_matrix, &face_camera_work, &face_camera);
}

// [0x1C9E58] [D]
// NOTE: builds inv_camera_matrix as a look-at matrix. Field names guessed from
// the code; the _break calls are PsyQ divide-by-zero breakpoints.
void PointCameraAtTarget(int *target, int *up)
{
	int dx, dy, dz;
	int length;
	int nx, ny, nz;
	int up_z;
	int cross_x, cross_y, cross_z;
	int cross_length;
	int right_x, right_y, right_z;
	int cross_x_fixed, cross_y_fixed, cross_z_fixed;

	motel_camera_basis[0] = *target - camera_position.vx;
	dx = motel_camera_basis[0];
	motel_camera_basis[1] = target[1] - camera_position.vy;
	dy = motel_camera_basis[1];
	motel_camera_basis[2] = target[2] - camera_position.vz;
	dz = motel_camera_basis[2];
	length = SquareRoot0(dx * dx + dy * dy + dz * dz);
	cross_x_fixed = dx << 12;				// NOTE: dx_fixed in IDA
	nx = cross_x_fixed / length;
	cross_y_fixed = dy << 12;				// NOTE: dy_fixed in IDA
	ny = cross_y_fixed / length;
	cross_z_fixed = dz << 12;				// NOTE: dz_fixed in IDA
	nz = cross_z_fixed / length;
	motel_camera_basis[0] = nx;
	motel_camera_basis[1] = ny;
	motel_camera_basis[2] = nz;

	motel_camera_basis[4] = *up;
	motel_camera_basis[5] = up[1];
	up_z = up[2];
	cross_x = (ny * up_z - nz * motel_camera_basis[5]) >> 12;
	cross_y = (nz * motel_camera_basis[4] - nx * up_z) >> 12;
	cross_z = (nx * motel_camera_basis[5] - ny * motel_camera_basis[4]) >> 12;
	motel_camera_basis[6] = up_z;
	motel_camera_basis_10 = cross_z;
	motel_camera_basis[8] = cross_x;
	motel_camera_basis_9 = cross_y;

	cross_length = SquareRoot0(cross_x * cross_x + cross_y * cross_y + cross_z * cross_z);
	cross_x_fixed = cross_x << 12;
	right_x = cross_x_fixed / cross_length;
	cross_y_fixed = cross_y << 12;
	right_y = cross_y_fixed / cross_length;
	cross_z_fixed = cross_z << 12;
	right_z = cross_z_fixed / cross_length;
	motel_camera_basis[8] = right_x;
	motel_camera_basis_9 = right_y;
	motel_camera_basis_10 = cross_z_fixed / cross_length;
	motel_camera_basis[4] = (motel_camera_basis[1] * right_z - motel_camera_basis[2] * right_y) >> 12;
	motel_camera_basis[5] = (motel_camera_basis[2] * right_x - motel_camera_basis[0] * right_z) >> 12;
	motel_camera_basis[6] = (motel_camera_basis[0] * right_y - motel_camera_basis[1] * right_x) >> 12;

	inv_camera_matrix.m[2][0] = (short)nx;
	inv_camera_matrix.m[2][1] = (short)ny;
	inv_camera_matrix.m[2][2] = (short)nz;
	inv_camera_matrix.m[0][0] = (short)right_x;
	inv_camera_matrix.m[0][1] = (short)right_y;
	inv_camera_matrix.m[0][2] = (short)(cross_z_fixed / cross_length);
	inv_camera_matrix.m[1][0] = (short)motel_camera_basis[4];
	inv_camera_matrix.m[1][1] = (short)motel_camera_basis[5];
	inv_camera_matrix.m[1][2] = (short)motel_camera_basis[6];
}
