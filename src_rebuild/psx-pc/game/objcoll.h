/* objcoll.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_OBJCOLL_H
#define DR_GAME_OBJCOLL_H

extern int maxcopcount;                                                         /* 0x96C50 */
extern int NumEventCellObjects;                                                 /* 0x971D0 */
extern CELL_OBJECT **cell_list_buffer;                                          /* 0x974A4 */
extern short gLastModelCollisionCheck;                                          /* 0x974A8 */
extern int gCameraBoxOverlap;                                                   /* 0x974AC */
extern int copcount;                                                            /* 0x974B0 */
extern CELL_OBJECT EventCellObjects[8];                                         /* 0xA7ABC */
extern CELL_OBJECT *coplist[60];                                                /* 0xBBF14 */
extern BUILDING_BOX pbbox[60];                                                  /* 0xBC004 */
extern int cell_list_count[5];                                                  /* 0xBC784 */
extern int cell_list_start[5];                                                  /* 0xBC798 */

int CellEmpty(IVECTOR *position);                                                /* 0x4A9F4 */
int MergeCellObjectLists(int a, int b, int dst);                                /* 0x4AC88 */
void CheckScenaryCollisions(int id);                                            /* 0x4AD94 */
int MergeAllBoxes(BUILDING_BOX *bbox, int a, int b, int id);                    /* 0x4BD48 */
void DoScenaryCollisions(void);                                                 /* 0x4C15C */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
