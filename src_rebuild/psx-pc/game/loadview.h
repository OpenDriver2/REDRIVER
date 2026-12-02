/* loadview.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_LOADVIEW_H
#define DR_GAME_LOADVIEW_H

extern int screen_fade_value;                                                   /* 0x96CB4 */
extern int screen_fade_start;                                                   /* 0x96CB8 */
extern int screen_fade_end;                                                     /* 0x96CBC */
extern int screen_fade_speed;                                                   /* 0x96CC0 */
extern int FadingScreen;                                                        /* 0x96CC4 */
extern int loading_bar_pos;                                                     /* 0x97504 */
extern int load_steps;                                                          /* 0x97508 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_G4 fade_poly;                                                       /* 0xBDEC0 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_GT4 fade_tpage_poly;                                                /* 0xBDEF0 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern DRAWENV load_draw;                                                       /* 0xBDF24 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern DISPENV load_disp;                                                       /* 0xBDF80 */
#endif

void ShowLoading(void);                                                         /* 0x505E0 */
void SetupScreenFade(int start, int end, int speed);                            /* 0x5071C */
void FadeGameScreen(int flag, int speed);                                       /* 0x5073C */
void ShowLoadingScreen(char *screen_name, int effect);                          /* 0x508B0 */
void CloseShutters(int speed, int width, int height);                           /* 0x50CF8 */
/* ---- hand-written, kept by gen_headers.py ---- */
extern int gFastLoadingScreens;	/* [A] REDRIVER2: fast loading screens and fades */
/* ---- end of hand-written ---- */

#endif
