/* motion_c.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_MOTION_C_H
#define DR_GAME_MOTION_C_H

extern unsigned char motionLumpFlags[8];                                        /* 0x8B704 */
extern CVECTOR ped_shadow_colour;                                               /* 0x96E48 */
extern char *MotionCaptureData[8];                                              /* 0xC015C */

char *ProcessMotionLump(char *lumpPtr, int lumpSize);                           /* 0x5D89C */
void DrawCiv(PEDESTRIAN *pPed, int index);                                      /* 0x5DBDC */
/* ---- hand-written, kept by gen_headers.py ---- */
#define PED_MIRROR_RADIUS	300.0f		/* [A] psx-pc: DrawAllPedestrians's FrustrumCheck radius */
void DrawMirrorPedestrians(void);	/* [A] psx-pc: the pedestrians of the rear view mirror (game/mirror.c) */
/* ---- end of hand-written ---- */

#endif
