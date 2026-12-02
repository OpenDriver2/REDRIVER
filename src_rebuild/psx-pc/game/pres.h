/* pres.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_PRES_H
#define DR_GAME_PRES_H

extern char gFontFadeR;                                                         /* 0x97680 */
extern char gFontFadeG;                                                         /* 0x97681 */
extern char gFontFadeB;                                                         /* 0x97682 */
extern int gFontFadeTick;                                                       /* 0x9768C */
extern int gFontFadeTarget;                                                     /* 0x97690 */

void SetFade(char r, char g, char b, int frames);                               /* 0x1CA270 */
int FadeTextToFadeColour(void);                                                 /* 0x1CA298 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
