/* effects.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_EFFECTS_H
#define DR_GAME_EFFECTS_H

extern int LightningTimer;                                                      /* 0x96AAC */
extern int splashColour;                                                        /* 0x96C40 */
extern int splashRandomSeed;                                                    /* 0x96C44 */

void SetupRain(void);                                                           /* 0x49538 */
void DrawRainDrops(void);                                                       /* 0x49590 */
void DrawSnow(void);                                                            /* 0x49914 */
void DisplaySplashes(void);                                                     /* 0x4A064 */
char *DisplayLightReflections(IVECTOR *position, CVECTOR *colour, short size, unsigned short *uvCoords);/* 0x4A398 */
void DoLightning(void);                                                         /* 0x4A654 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
