/* objanim.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_OBJANIM_H
#define DR_GAME_OBJANIM_H

extern ANIMATED_OBJECT Lev0AnimObjects[7];                                      /* 0x8ACAC */
extern ANIMATED_OBJECT Lev1AnimObjects[6];                                      /* 0x8AD1C */
extern ANIMATED_OBJECT Lev2AnimObjects[5];                                      /* 0x8AD7C */
extern ANIMATED_OBJECT Lev3AnimObjects[7];                                      /* 0x8ADCC */
extern ANIMATED_OBJECT *Level_AnimatingObjectPtrs[8];                           /* 0x8AE3C */
extern int Level_NumAnimatedObjects[8];                                         /* 0x8AE5C */
extern VECTOR garageDoorPos;                                                    /* 0x8AE7C */
extern SMASHABLE_OBJECT smashable[25];                                          /* 0x8AE8C */
extern int GuitarModel;                                                         /* 0x96D18 */
extern int gLightsOn;                                                           /* 0x970E8 */
extern int num_anim_objects;                                                    /* 0x975AC */
extern VECTOR GuitarPos;                                                        /* 0xBE744 */
extern GARAGE_DOOR CurrentGarage;                                               /* 0xBE754 */

void AddManhole(CELL_OBJECT *cop);                                              /* 0x4A718 */
char *AddBurningDrum(CELL_OBJECT *cop);                                         /* 0x4A83C */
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
