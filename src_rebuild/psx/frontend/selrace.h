/* selrace.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FRONTEND_SELRACE_H
#define DR_FRONTEND_SELRACE_H

int AddScore(int *score, int type, int index);                                  /* 0x6E644 */
int SelectRace(void);                                                           /* 0x1C5268 */
/* ---- hand-written, kept by gen_headers.py ---- */
extern FE_TEXT timetrial_textitems[3];
extern FE_BUTTON timetrial_menufunc[2];
extern int timetrial_prev_selection;
extern int timetrial_selection;
void timetrial__mode_selfunc(int flag);
void timetrial__mode_unselfunc(int flag);
int timetrial__mode_choosefunc(void);
/* ---- end of hand-written ---- */

#endif
