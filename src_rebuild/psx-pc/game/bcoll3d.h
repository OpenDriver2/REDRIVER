/* bcoll3d.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_BCOLL3D_H
#define DR_GAME_BCOLL3D_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct TestResult TestResult;
typedef struct TestBoundBox TestBoundBox;

struct TestResult
{
  int depth;
  IVECTOR location;
  IVECTOR normal;
};
DR_SIZE(TestResult, 36);

struct TestBoundBox
{
  int where[3][4];
  int trans[3];
  int bounds[4][4];
};
DR_SIZE(TestBoundBox, 124);
/* ---- end of IDB types ---- */

int collided3d(TestBoundBox *cp0, TestBoundBox *cp1, TestResult *least);        /* 0x67838 */
void PointFaceCheck(TestBoundBox *bb0, TestBoundBox *bb1, int i, TestResult *least, int nSign);/* 0x67A44 */
int CarCarCollision3(CAR_DATA *c0, CAR_DATA *c1, int *depth, IVECTOR *where, IVECTOR *normal);/* 0x67C9C */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
