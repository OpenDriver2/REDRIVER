/* objanim.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_OBJANIM_H
#define DR_GAME_OBJANIM_H

extern void *animObjectNameTable;                                               /* 0x8AE90 */
extern CELL_OBJECT **cell_list_buffer;                                          /* 0x974A4 */

void AddManhole(CELL_OBJECT *cop);                                              /* 0x4A718 */
char *AddBurningDrum(CELL_OBJECT *cop);                                         /* 0x4A83C */
int MergeCellObjectLists(int a, int b, int dst);                                /* 0x4AC88 */
char *InitAnimatingObjects(void);                                               /* 0x52A78 */
void int_garage_door(void);                                                     /* 0x52C04 */
void DrawAnimatingObject(MODEL *model, CELL_OBJECT *cop);                       /* 0x52C10 */
void animate_object(CELL_OBJECT *cop, int type);                                /* 0x52CDC */
void setup_garage_door(CELL_OBJECT *cop);                                       /* 0x5326C */
void animate_garage_door(void);                                                 /* 0x5334C */
void draw_garage_door(void);                                                    /* 0x5347C */
void setup_guitar(CELL_OBJECT *cop);                                            /* 0x53600 */
void draw_guitar(void);                                                         /* 0x53644 */
void AddTrafficLight2(short angle, CELL_OBJECT *cop, int zOffset);              /* 0x53764 */
void UpdateAnimObjectLampPolys(void);                                           /* 0x53828 */
int SetStreetLampPolys(MODEL *model);                                           /* 0x538E8 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
