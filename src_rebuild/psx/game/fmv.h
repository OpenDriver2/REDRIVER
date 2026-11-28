/* fmv.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_FMV_H
#define DR_GAME_FMV_H

extern POLY_F4 flyby_bar_bottom[2];                                             /* 0xC746C */
extern POLY_F4 flyby_bar_top[2];                                                /* 0xC749C */
extern POLY_GT4 flyby_fade_tpage[2];                                            /* 0xC775C */
extern POLY_G4 flyby_fade[2];                                                   /* 0xC77E4 */

void ReInitSystem(void);                                                        /* 0x6D56C */
void PlayRender(int render);                                                    /* 0x6D610 */
void CalcSplinePoint(VECTOR *points, VECTOR *out, int reverse, int frame);      /* 0x6D688 */
void InitFlyByBars(void);                                                       /* 0x6DEC0 */
void DrawFlyByBars(void);                                                       /* 0x6E040 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
