/* asmmath.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_ASMMATH_H
#define DR_GAME_ASMMATH_H

BOOL IPointInTri2d(int x, int z, XYPAIR *verts);                                 /* 0x24370 */
BOOL IPointInQuad2d(int x, int z, XYPAIR *verts);                                /* 0x24418 */
int Apply_InvCameraMatrixAndSetMatrix(IVECTOR *pos, IMATRIX *matrix);             /* 0x26794 */
int Apply_InvCameraMatrixSetTrans(IVECTOR *pos);                                 /* 0x2680C */
void SetCameraVector(void);                                                     /* 0x2C53C */
void Apply_Inv_CameraMatrix(IVECTOR *v);                                         /* 0x2C564 */
IMATRIX *_RotMatrixX(IMATRIX *m, short angle);                                    /* 0x4EA40 */
IMATRIX *_RotMatrixY(IMATRIX *m, short angle);                                    /* 0x4EA6C */
void IMatrixRotate(IVECTOR *pos);                                                 /* 0x4EAC0 */
void IInvertMatrix(IMATRIX *a, IMATRIX *b);                                        /* 0x4EB10 */
IMATRIX *IBuildWorldMatrix(void);                                                 /* 0x4EB7C */
void PointCameraAtTarget(int *target, int *up);                                 /* 0x1C9E58 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* [A] psx-pc: the PSX library math of the step (asmmath.c, tables in asmmath_tbl.c) */
extern const short rcossin_tbl[8192];
extern const short ratan_tbl[1025];
extern const short SQRT[192];

int psx_rand(void);
void psx_srand(unsigned int seed);
int rsin(int a);
int rcos(int a);
int ratan2(int y, int x);
int ISquareRoot0(int a);
IMATRIX *IRotMatrixX(int r, IMATRIX *m);
IMATRIX *IRotMatrixY(int r, IMATRIX *m);
IMATRIX *IRotMatrixZ(int r, IMATRIX *m);
void ISetRotMatrix(IMATRIX *m);
void ISaveGteMatrix(IMATRIX *m);
void IRestoreGteMatrix(const IMATRIX *m);
void ISetTransVector(int x, int y, int z);
void ISetTransMatrix(IMATRIX *m);
void IRotTrans(SVECTOR *v, IVECTOR *out);
IMATRIX *MulMatrix0(IMATRIX *m0, IMATRIX *m1, IMATRIX *m2);
IVECTOR *ApplyRotMatrixLV(IVECTOR *v0, IVECTOR *v1);

/* [A] psx-pc: the PC float math of the drawing; seen where pc_types.h is included before */
#ifdef PC_TYPES_H
void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *c);
void MatrixRotate(VECTOR4 *v);
void MatrixRotateB(VECTOR4 *v);
void VertexRotate(VERTEX *v);
void VertexRotatePers(VERTEX *v);
#endif
/* ---- end of hand-written ---- */

#endif
