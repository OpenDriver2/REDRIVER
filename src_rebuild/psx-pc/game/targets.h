/* targets.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_TARGETS_H
#define DR_GAME_TARGETS_H

extern IVECTOR stopZonePoints[4];                                                /* 0x10C94 */

void DrawTargetArrowModel(TARGET_ARROW_MODEL *model, IVECTOR *position, int skipStopZone);/* 0x56754 */
char *Draw3DTarget(IVECTOR *position);                                           /* 0x57510 */
void DrawStopZone(IVECTOR *position);                                            /* 0x57734 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
