/* targets.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_TARGETS_H
#define DR_GAME_TARGETS_H

extern VECTOR stopZonePoints[4];                                                /* 0x10C94 */

void DrawTargetArrowModel(TARGET_ARROW_MODEL *model, VECTOR *position, int skipStopZone);/* 0x56754 */
char *Draw3DTarget(VECTOR *position);                                           /* 0x57510 */
void DrawStopZone(VECTOR *position);                                            /* 0x57734 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
