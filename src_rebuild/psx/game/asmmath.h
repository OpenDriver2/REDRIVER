/* asmmath.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_ASMMATH_H
#define DR_GAME_ASMMATH_H

BOOL PointInTri2d(int x, int z, XYPAIR *verts);                                 /* 0x24370 */
BOOL PointInQuad2d(int x, int z, XYPAIR *verts);                                /* 0x24418 */
int Apply_InvCameraMatrixAndSetMatrix(VECTOR *pos, MATRIX *matrix);             /* 0x26794 */
int Apply_InvCameraMatrixSetTrans(VECTOR *pos);                                 /* 0x2680C */
void SetCameraVector(void);                                                     /* 0x2C53C */
void Apply_Inv_CameraMatrix(VECTOR *v);                                         /* 0x2C564 */
MATRIX *_RotMatrixX(MATRIX *m, short angle);                                    /* 0x4EA40 */
MATRIX *_RotMatrixY(MATRIX *m, short angle);                                    /* 0x4EA6C */
void MatrixRotate(VECTOR *pos);                                                 /* 0x4EAC0 */
void InvertMatrix(MATRIX *a, MATRIX *b);                                        /* 0x4EB10 */
MATRIX *BuildWorldMatrix(void);                                                 /* 0x4EB7C */
void PointCameraAtTarget(int *target, int *up);                                 /* 0x1C9E58 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
