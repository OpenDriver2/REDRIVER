/* exit.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FLAT_EXIT_H
#define DR_FLAT_EXIT_H

extern FE_TEXT areyousure_textitems[4];                                         /* 0x1CF208 */
extern FE_BUTTON areyousure_buttons[2];                                         /* 0x1CF248 */
extern int areyousure_selected;                                                 /* 0x1CF26C */
extern int areyousure_answer;                                                   /* 0x1CF278 */
extern int areyousure_done;                                                     /* 0x1CF27C */

int DoMotelExit(void);                                                          /* 0x1CAF70 */
/* ---- hand-written, kept by gen_headers.py ---- */
void areyousure__yes_selfunc(int flag);
void areyousure__yes_unselfunc(int flag);
int areyousure__yes_choosefunc(void);
void areyousure__no_selfunc(int flag);
void areyousure__no_unselfunc(int flag);
int areyousure__no_choosefunc(void);
/* ---- end of hand-written ---- */

#endif
