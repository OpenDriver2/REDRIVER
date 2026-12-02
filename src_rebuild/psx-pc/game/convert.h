/* convert.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_CONVERT_H
#define DR_GAME_CONVERT_H

void Calc_Object_MatrixYZX(IMATRIX *mat, SVECTOR *angles);                       /* 0x4E948 */
IMATRIX *Calc_Object_MatrixXYZ(IMATRIX *matrix, SVECTOR *angles);                 /* 0x4E9C4 */
IMATRIX *RotMatrixXYZ(IMATRIX *matrix, SVECTOR *rotation);                        /* 0x4EA98 */
void ScaleCamera(void);                                                         /* 0x4FA7C */
void RandomInit(int seed1, int seed2);                                          /* 0x4FF4C */
int Random(char index);                                                         /* 0x4FFE8 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
