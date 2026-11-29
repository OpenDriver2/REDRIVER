/* smashable.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_SMASHABLE_H
#define DR_GAME_SMASHABLE_H

extern MATRIX smashableFaceCamera;                                              /* 0x1064C */
extern int model_draw_flag;                                                     /* 0x971C0 */
extern int NextDamagedPmeter;                                                   /* 0x9741C */
extern int giSmashablesHit;                                                     /* 0x9745C */
extern int damagedLampIndex;                                                    /* 0x97478 */
extern DAMAGED_OBJECT damaged_object[8];                                        /* 0xB7F3C */

void DrawSmashable_sprites(void);                                               /* 0x4287C */
void MoveSmashable_object(void);                                                /* 0x42BD0 */
BOOL damage_lamp(int lampId);                                                   /* 0x431CC */
int damage_object(CELL_OBJECT *cop, VECTOR *velocity);                          /* 0x43270 */
/* ---- hand-written, kept by gen_headers.py ---- */
extern DAMAGED_LAMP damaged_lamp[5];							/* 0xB8190 (unk_B8190) */
/* ---- end of hand-written ---- */

#endif
