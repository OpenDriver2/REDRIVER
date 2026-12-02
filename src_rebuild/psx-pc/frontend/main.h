/* main.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FRONTEND_MAIN_H
#define DR_FRONTEND_MAIN_H

extern int gFrontendScreen;                                                     /* 0x1CDE5C */
extern int gCityMenuTitle;                                                      /* 0x1CDE64 */
extern int demo_timer_count;                                                    /* 0x1CDE68 */

void DoFrontEnd(void);                                                          /* 0x1C0AE8 */
/* ---- hand-written, kept by gen_headers.py ---- */
extern FE_POLY polyitems[13];
extern FE_BUTTON menufunc[8];
extern int main__selection;
void options__centerscreen_selfunc(int flag);
void options__centerscreen_unselfunc(int flag);
int options__centerscreen_choosefunc(void);
/* ---- end of hand-written ---- */

#endif
