#include "driver.h"
/* Driver 1 PSX - math helpers: 2D point tests, GTE camera helpers and matrices.
   IDA folder: GAME\ASMMATH.C, addresses 0x24370-0x1C9EBC.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* [A] psx-pc: the PC float math of the drawing (rule 5: the drawing is float) */
#include "pc_types.h"
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/polydraw.h"
#include "testmath.h"

/* [A] psx-pc: the GTE of the step is the integer current matrix of the I functions at the end
   of this file; the GTE code of the drawing waits under #if 0 for stage 4. */

// [0x24370] [D]
// NOTE: psx-pc: I prefix, the name of the PC float version.
BOOL IPointInTri2d(int x, int z, XYPAIR *verts)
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
// NOTE: psx-pc: I prefix (see IPointInTri2d). The PSX version tests the bounding box of corners 0 and 2, not the
// polygon edges (unlike the PC PointInQuad2d).
BOOL IPointInQuad2d(int x, int z, XYPAIR *verts)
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

// [A] psx-pc: the GTE lcir of the drawing: the colour matrix (inv_camera_matrix, Set_Inv_CameraMatrix)
// times the IR registers (16 bits each, as MTC2 loads them), >> 12; mac the 32-bit MAC1..3, ir
// the IR1..3 limited to a short (lm = 0). Not the step's GTE (rule 5).
static void DrawLcir(int x, int y, int z, int *mac, int *ir)
{
	int v[3];
	int i;

	/* NOTE: [A] psx-pc: the inputs are not cut to shorts: the PC draw distance (DrawMap)
	   reaches past 32767 from the camera; within the PSX window they fit, the same result */
	v[0] = x;
	v[1] = y;
	v[2] = z;

	for (i = 0; i < 3; i++)
	{
		long long sum = (long long)inv_camera_matrix.m[i][0] * v[0] + (long long)inv_camera_matrix.m[i][1] * v[1]
			+ (long long)inv_camera_matrix.m[i][2] * v[2];

		mac[i] = (int)(sum >> 12);

		if (mac[i] > 0x7FFF)
			ir[i] = 0x7FFF;
		else if (mac[i] < -0x8000)
			ir[i] = -0x8000;
		else
			ir[i] = mac[i];
	}
}

// [0x26794] [D] [A]
// NOTE: SetCameraVector keeps camera_position in the GTE far-colour registers RFC/GFC/BFC
// and the colour matrix holds the inverse camera matrix, so gte_lcir turns pos - camera
// into view space; the result is the translation, the matrix the rotation.
// NOTE: [A] psx-pc: the GTE of the drawing: the far colour is camera_position and the colour matrix
// inv_camera_matrix (DrawLcir) as SetCameraVector / Set_Inv_CameraMatrix load them each frame. The
// rotation and translation are not loaded: the PC drawing takes its transform from its callers
// (SetModelDrawObject, BeginGlideModel), so matrix is not used.
int Apply_InvCameraMatrixAndSetMatrix(IVECTOR *pos, IMATRIX *matrix)
{
	int mac[3];
	int ir[3];

	DrawLcir(pos->vx - camera_position.vx, pos->vy - camera_position.vy, pos->vz - camera_position.vz, mac, ir);
	(void)matrix;
	return ir[2];
#if 0
	MTC2(pos->vx - CFC2(21), 9);
	MTC2(pos->vy - CFC2(22), 10);
	MTC2(pos->vz - CFC2(23), 11);
	gte_lcir();
	gte_SetRotMatrix(matrix);
	CTC2(MFC2(9), 5);
	CTC2(MFC2(10), 6);
	CTC2(MFC2(11), 7);
	return MFC2_S(11);
#endif
}

// [0x2680C] [D] [A]
// NOTE: as Apply_InvCameraMatrixAndSetMatrix without loading a rotation matrix.
// NOTE: [A] psx-pc: see Apply_InvCameraMatrixAndSetMatrix.
int Apply_InvCameraMatrixSetTrans(IVECTOR *pos)
{
	int mac[3];
	int ir[3];

	DrawLcir(pos->vx - camera_position.vx, pos->vy - camera_position.vy, pos->vz - camera_position.vz, mac, ir);
	return ir[2];
#if 0
	MTC2(pos->vx - CFC2(21), 9);
	MTC2(pos->vy - CFC2(22), 10);
	MTC2(pos->vz - CFC2(23), 11);
	gte_lcir();
	CTC2(MFC2(9), 5);
	CTC2(MFC2(10), 6);
	CTC2(MFC2(11), 7);
	return MFC2_S(11);
#endif
}

// [0x2C53C] [D] [A]
// NOTE: the original writes camera_position into the GTE far-colour registers
// with ctc2 21/22/23 (gte_ldfc); FrustrumCheck reads them back with gte_stfc.
// NOTE: [A] psx-pc: nothing to load; the drawing reads camera_position itself (it does not change
// between SetCameraVector and the drawing of the frame).
void SetCameraVector(void)
{
#if 0
	gte_ldfc(&camera_position);
#endif
}

// [0x2C564] [D] [A]
// NOTE: [A] psx-pc: gte_ldlvl / gte_lcir / gte_stlvl with the drawing's colour matrix (DrawLcir):
// the components are cut to shorts, the result is IR1..3 (limited to shorts).
// NOTE: guess: PsyQ gte_ldlvl / gte_stlvl move IR1..3 (gte_stlvnl is the one that stores MAC1..3).
void Apply_Inv_CameraMatrix(IVECTOR *v)
{
	int mac[3];
	int ir[3];

	DrawLcir(v->vx, v->vy, v->vz, mac, ir);
	v->vx = ir[0];
	v->vy = ir[1];
	v->vz = ir[2];
#if 0
	gte_ldlvl(v);
	gte_lcir();
	gte_stlvl(v);
#endif
}

// [0x4EA40] [D]
// NOTE: IDA symbol _RotMatrixX: the game wrapper, distinct from LIBGTE's
// IRotMatrixX(int r, IMATRIX *m) which it calls.
IMATRIX *_RotMatrixX(IMATRIX *m, short angle)
{
	return IRotMatrixX(angle, m);
}

// [0x4EA6C] [D]
// NOTE: IDA symbol _RotMatrixY: the game wrapper, see _RotMatrixX.
IMATRIX *_RotMatrixY(IMATRIX *m, short angle)
{
	return IRotMatrixY(angle, m);
}

// [0x4EAC0] [D]
// NOTE: IDA symbol _MatrixRotate; psx-pc: I prefix, the PC MatrixRotate is float. Applies the current GTE rotation; the IVECTOR
// pad is deliberately not copied back.
void IMatrixRotate(IVECTOR *pos)
{
	IVECTOR rotated;

	ApplyRotMatrixLV(pos, &rotated);
	pos->vx = rotated.vx;
	pos->vy = rotated.vy;
	pos->vz = rotated.vz;
}

// [0x4EB10] [D]
// NOTE: psx-pc: I prefix, the PC InvertMatrix is float. Only the 3x3 rotation part is transposed; translation is not inverted.
void IInvertMatrix(IMATRIX *a, IMATRIX *b)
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

// [0x4EB7C] [D] [A]
// NOTE: psx-pc: I prefix, the PC IBuildWorldMatrix (testmath.c) is float.
// NOTE: [A] psx-pc: also gives the camera to the PC drawing (SetFloatCameraAngles, testmath.c).
IMATRIX *IBuildWorldMatrix(void)
{
	IMATRIX m;

	memset(&m, 0, sizeof(m));
	m.m[0][0] = 4096;
	m.m[1][1] = 4096;
	m.m[2][2] = 4096;
	IRotMatrixY(camera_angle.vy, &m);
	IRotMatrixZ(camera_angle.vz, &m);
	IRotMatrixX(camera_angle.vx, &m);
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

	// [A] psx-pc: the same camera in float for the PC drawing (testmath.c BuildWorldMatrix); it
	// only keeps a copy, the step does not read it
	SetFloatCameraAngles(camera_angle.vx, camera_angle.vy, camera_angle.vz,
		gCheatFlags.Australia, gCheatFlags.Australia != gCheatFlags.MagicMirror);

	/* only the Y rotation part: m[1][1] keeps 4096 from the data (sprites need it) */
	face_camera_work.m[0][0] = 4096;
	face_camera_work.m[0][2] = 0;
	face_camera_work.m[2][0] = 0;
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
	IRotMatrixY(-camera_angle.vy & 0xFFF, &face_camera_work);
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
	length = ISquareRoot0(dx * dx + dy * dy + dz * dz);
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

	cross_length = ISquareRoot0(cross_x * cross_x + cross_y * cross_y + cross_z * cross_z);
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

/* ---- [A] psx-pc: the PSX library math of the step, integer, PC style ----
   The GTE keeps its rotation matrix and translation between calls (SetRotMatrix in one function,
   MatrixRotate in another); the I functions keep them as the current integer matrix and
   translation (gteRot, gteTrans). The results follow the PsyQ LIBGTE code and the GTE (as
   PsyCross emulates them), so the step matches the psx-port build. The tables: asmmath_tbl.c. */

static IMATRIX gteRot;		// the current rotation (the GTE RT registers)
static int gteTrans[3];		// the current translation (the GTE TR registers)

static unsigned int psxRandSeed = 0;	// NOTE: guess (as PsyCross) - the BIOS seed before the first srand

// [A]
// NOTE: the PSX BIOS rand (A(2Fh)), as PsyCross psx_rand: x = x * 0x41C64E6D + 0x3039, bits 16-30.
int psx_rand(void)
{
	psxRandSeed = psxRandSeed * 0x41C64E6Du + 0x3039u;
	return (psxRandSeed >> 16) & 0x7FFF;
}

// [A]
// NOTE: the PSX BIOS srand (A(30h)).
void psx_srand(unsigned int seed)
{
	psxRandSeed = seed;
}

// [A]
// NOTE: PsyQ LIBGTE rsin; a is in 4096 units.
int rsin(int a)
{
	if (a < 0)
		return -rcossin_tbl[(-a & 0xFFF) * 2];
	return rcossin_tbl[(a & 0xFFF) * 2];
}

// [A]
// NOTE: PsyQ LIBGTE rcos.
int rcos(int a)
{
	if (a < 0)
		return rcossin_tbl[(-a & 0xFFF) * 2 + 1];
	return rcossin_tbl[(a & 0xFFF) * 2 + 1];
}

// [A]
// NOTE: PsyQ LIBGTE ratan2: the angle of (x, y) in 4096 units, -2048..2048.
int ratan2(int y, int x)
{
	int v;
	unsigned int ang;
	int xneg, yneg;

	xneg = x < 0;
	yneg = y < 0;
	if (x == 0 && y == 0)
		return 0;
	if (x < 0)
		x = -x;
	if (y < 0)
		y = -y;

	if (y < x)
	{
		if (((unsigned int)y & 0x7FE00000u) == 0)
			ang = (y << 10) / x;
		else
			ang = y / (x >> 10);
		v = ratan_tbl[ang];
	}
	else
	{
		if (((unsigned int)x & 0x7FE00000u) == 0)
			ang = (x << 10) / y;
		else
			ang = x / (y >> 10);
		v = 1024 - ratan_tbl[ang];
	}

	if (xneg)
		v = 2048 - v;
	if (yneg)
		v = -v;
	return v;
}

// [A]
// NOTE: PsyQ LIBGTE ISquareRoot0 (the integer square root through the GTE leading zero count);
// I prefix: the PC SquareRoot0 is float.
int ISquareRoot0(int a)
{
	int lzc;
	int idx;
	unsigned int bits;

	/* the GTE LZCR: the leading zeros of a positive value, the leading ones of a negative one */
	bits = a < 0 ? ~(unsigned int)a : (unsigned int)a;
	for (lzc = 0; lzc < 32 && !(bits & 0x80000000u); lzc++)
		bits <<= 1;
	if (lzc == 32)
		return 0;

	lzc &= ~1;
	if (lzc - 24 < 0)
		idx = a >> (24 - lzc);
	else
		idx = a << (lzc - 24);
	return SQRT[idx - 64] << ((31 - lzc) >> 1) >> 12;
}

// [A]
// NOTE: PsyQ LIBGTE RotMatrixX: m = Rx(r) * m. I prefix: the PC RotMatrixX is float.
IMATRIX *IRotMatrixX(int r, IMATRIX *m)
{
	int s, c, t1, t2, i;

	s = rsin(r);
	c = rcos(r);
	for (i = 0; i < 3; i++)
	{
		t1 = m->m[1][i];
		t2 = m->m[2][i];
		m->m[1][i] = (short)((t1 * c - t2 * s) >> 12);
		m->m[2][i] = (short)((t1 * s + t2 * c) >> 12);
	}
	return m;
}

// [A]
// NOTE: PsyQ LIBGTE RotMatrixY: m = Ry(r) * m.
IMATRIX *IRotMatrixY(int r, IMATRIX *m)
{
	int s, c, t1, t2, i;

	s = rsin(r);
	c = rcos(r);
	for (i = 0; i < 3; i++)
	{
		t1 = m->m[0][i];
		t2 = m->m[2][i];
		m->m[0][i] = (short)((t1 * c + t2 * s) >> 12);
		m->m[2][i] = (short)((-t1 * s + t2 * c) >> 12);
	}
	return m;
}

// [A]
// NOTE: PsyQ LIBGTE RotMatrixZ: m = Rz(r) * m.
IMATRIX *IRotMatrixZ(int r, IMATRIX *m)
{
	int s, c, t1, t2, i;

	s = rsin(r);
	c = rcos(r);
	for (i = 0; i < 3; i++)
	{
		t1 = m->m[0][i];
		t2 = m->m[1][i];
		m->m[0][i] = (short)((t1 * c - t2 * s) >> 12);
		m->m[1][i] = (short)((t1 * s + t2 * c) >> 12);
	}
	return m;
}

// [A]
// NOTE: PsyQ SetRotMatrix / gte_SetRotMatrix: the current rotation.
void ISetRotMatrix(IMATRIX *m)
{
	memcpy(gteRot.m, m->m, sizeof(gteRot.m));
}

// [A]
// NOTE: psx-pc: PsyQ ReadRotMatrix and back: the current rotation and translation kept around a drawing that may load
// others (the rear view mirror)
void ISaveGteMatrix(IMATRIX *m)
{
	*m = gteRot;
	m->t[0] = gteTrans[0];
	m->t[1] = gteTrans[1];
	m->t[2] = gteTrans[2];
}

// [A]
// NOTE: psx-pc: see ISaveGteMatrix
void IRestoreGteMatrix(const IMATRIX *m)
{
	gteRot = *m;
	gteTrans[0] = m->t[0];
	gteTrans[1] = m->t[1];
	gteTrans[2] = m->t[2];
}

// [A]
// NOTE: gte_ldtr: the current translation.
void ISetTransVector(int x, int y, int z)
{
	gteTrans[0] = x;
	gteTrans[1] = y;
	gteTrans[2] = z;
}

// [A]
// NOTE: PsyQ SetTransMatrix: the current translation from m->t.
void ISetTransMatrix(IMATRIX *m)
{
	ISetTransVector(m->t[0], m->t[1], m->t[2]);
}

/* the GTE MVMVA sum of one row: (tr << 12) + row * v, 64-bit, then >> 12 when sf is set */
static int IMvmvaRow(int tr, const short *row, int vx, int vy, int vz, int sf)
{
	long long mac;

	mac = ((long long)tr << 12) + row[0] * vx + row[1] * vy + row[2] * vz;
	return (int)(sf ? mac >> 12 : mac);
}

/* the GTE IR limit (lm = 0) */
static short ILimitIR(int v)
{
	if (v > 0x7FFF)
		return 0x7FFF;
	if (v < -0x8000)
		return -0x8000;
	return (short)v;
}

// [A]
// NOTE: gte_ldv0 + gte_rt + gte_stlvnl: out = current rotation * v + current translation.
void IRotTrans(SVECTOR *v, IVECTOR *out)
{
	int i;
	int r[3];

	for (i = 0; i < 3; i++)
		r[i] = IMvmvaRow(gteTrans[i], gteRot.m[i], v->vx, v->vy, v->vz, 1);
	out->vx = r[0];
	out->vy = r[1];
	out->vz = r[2];
}

// [A]
// NOTE: PsyQ LIBGTE MulMatrix0: m2 = m0 * m1 through gte_rtv0 / gte_stsv (each element limited
// to a short); as the original it leaves m0 as the current rotation.
IMATRIX *MulMatrix0(IMATRIX *m0, IMATRIX *m1, IMATRIX *m2)
{
	int i, j;
	short r[3][3];

	ISetRotMatrix(m0);
	for (j = 0; j < 3; j++)
		for (i = 0; i < 3; i++)
			r[i][j] = ILimitIR(IMvmvaRow(0, gteRot.m[i], m1->m[0][j], m1->m[1][j], m1->m[2][j], 1));
	memcpy(m2->m, r, sizeof(r));
	return m2;
}

/* the PsyQ split of a long component: lo = v / 32768 (towards 0), hi = the rest, both kept in
   the 16-bit IR registers by gte_ldlvl */
static void ISplitLV(int v, int *hi, int *lo)
{
	if (v < 0)
	{
		*lo = (short)-(-v >> 15);
		*hi = (short)-(-v & 0x7FFF);
	}
	else
	{
		*lo = (short)(v >> 15);
		*hi = (short)(v & 0x7FFF);
	}
}

// [A]
// NOTE: PsyQ LIBGTE ApplyRotMatrixLV: v1 = current rotation * v0 for 32-bit components (two
// gte_rtir passes: the bits above 15 with sf 0, times 8, plus the low 15 bits with sf 1).
IVECTOR *ApplyRotMatrixLV(IVECTOR *v0, IVECTOR *v1)
{
	int hi[3], lo[3];
	int rl[3], rh[3];
	int i;

	ISplitLV(v0->vx, &hi[0], &lo[0]);
	ISplitLV(v0->vy, &hi[1], &lo[1]);
	ISplitLV(v0->vz, &hi[2], &lo[2]);
	for (i = 0; i < 3; i++)
	{
		rl[i] = IMvmvaRow(0, gteRot.m[i], lo[0], lo[1], lo[2], 0);
		rh[i] = IMvmvaRow(0, gteRot.m[i], hi[0], hi[1], hi[2], 1);
	}
	v1->vx = rh[0] + rl[0] * 8;
	v1->vy = rh[1] + rl[1] * 8;
	v1->vz = rh[2] + rl[2] * 8;
	return v1;
}

/* ---- [A] psx-pc: the PC float math of the drawing (game6.4g/asmmath.c) -------------------
   The PC drawing (Engine/3dfx/object.c, polydraw.c, DrawMap) rotates and projects with these;
   the step keeps the integer functions above. */

static float px;		// the PC file's statics

// [0x52a2fc] [D]
// c = a * b (rotation parts)
void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *c)
{
	c->m[0][0] = a->m[0][0] * b->m[0][0] + a->m[0][1] * b->m[1][0] + a->m[0][2] * b->m[2][0];
	c->m[1][0] = a->m[1][0] * b->m[0][0] + a->m[1][1] * b->m[1][0] + a->m[1][2] * b->m[2][0];
	c->m[2][0] = a->m[2][0] * b->m[0][0] + a->m[2][1] * b->m[1][0] + a->m[2][2] * b->m[2][0];
	c->m[0][1] = a->m[0][0] * b->m[0][1] + a->m[0][1] * b->m[1][1] + a->m[0][2] * b->m[2][1];
	c->m[1][1] = a->m[1][0] * b->m[0][1] + a->m[1][1] * b->m[1][1] + a->m[1][2] * b->m[2][1];
	c->m[2][1] = a->m[2][0] * b->m[0][1] + a->m[2][1] * b->m[1][1] + a->m[2][2] * b->m[2][1];
	c->m[0][2] = a->m[0][0] * b->m[0][2] + a->m[0][1] * b->m[1][2] + a->m[0][2] * b->m[2][2];
	c->m[1][2] = a->m[1][0] * b->m[0][2] + a->m[1][1] * b->m[1][2] + a->m[1][2] * b->m[2][2];
	c->m[2][2] = a->m[2][0] * b->m[0][2] + a->m[2][1] * b->m[1][2] + a->m[2][2] * b->m[2][2];
}

// [0x52a7d2] [D]
// v = v * CurrentRotationMatrix (rows)
void MatrixRotate(VECTOR4 *v)
{
	MATRIX *m;
	float x;
	float y;
	float z;

	m = CurrentRotationMatrix;

	x = v->vx;
	y = v->vy;
	z = v->vz;

	v->vy = x * m->m[0][1] + y * m->m[1][1] + z * m->m[2][1];
	v->vx = x * m->m[0][0] + y * m->m[1][0] + z * m->m[2][0];
	v->vz = x * m->m[0][2] + y * m->m[1][2] + z * m->m[2][2];
}

// [0x52a832] [D]
// v = CurrentRotationMatrix * v (columns)
void MatrixRotateB(VECTOR4 *v)
{
	MATRIX *m;
	float x;
	float y;
	float z;

	m = CurrentRotationMatrix;

	x = v->vx;
	y = v->vy;
	z = v->vz;

	v->vy = x * m->m[1][0] + y * m->m[1][1] + z * m->m[1][2];
	v->vx = x * m->m[0][0] + y * m->m[0][1] + z * m->m[0][2];
	v->vz = x * m->m[2][0] + y * m->m[2][1] + z * m->m[2][2];
}

// [0x52a892] [D]
// Rotates (rows) and translates (x_trans ...) a model vertex in place.
void VertexRotate(VERTEX *v)
{
	MATRIX *m;
	float x;
	float y;
	float z;

	m = CurrentRotationMatrix;

	x = v->vx;
	y = v->vy;
	z = v->vz;

	v->vx = x * m->m[0][0] + y * m->m[1][0] + z * m->m[2][0] + x_trans;
	v->vy = x * m->m[0][1] + y * m->m[1][1] + z * m->m[2][1] + y_trans;
	v->vz = x * m->m[0][2] + y * m->m[1][2] + z * m->m[2][2] + z_trans;

	v->computed = current_vertex_computed_value;
}

// [0x52a918] [D] [A]
// VertexRotate into tx / ty / vz, then the perspective projection into vx / vy (Glide: the
// screen position plus VERTEX_SNAPPER, taken off here again; see ResetViewport).
// NOTE: [A] psx-pc: 1 / z of the exact z, kept within ooz_table (GetOOZ); the PC took the whole z and read past
// the table for a z beyond OOZ_TABLE_SIZE or below 0.
void VertexRotatePers(VERTEX *v)
{
	MATRIX *m;
	float x;
	float y;
	float z;
	float scale;

	m = CurrentRotationMatrix;

	x = v->vx;
	y = v->vy;
	z = v->vz;

	v->tx = x * m->m[0][0] + y * m->m[1][0] + z * m->m[2][0] + x_trans;
	v->ty = x * m->m[0][1] + y * m->m[1][1] + z * m->m[2][1] + y_trans;
	z = x * m->m[0][2] + y * m->m[1][2] + z * m->m[2][2] + z_trans;

	v->vz = z;
	v->computed = current_vertex_computed_value;

	v->oow = GetOOZ(z);

	scale = v->oow * DIST;
	px = v->tx * scale;

	v->vx = px + screen_xmid - VERTEX_SNAPPER;
	v->vy = scale * v->ty + screen_ymid - VERTEX_SNAPPER;
}
