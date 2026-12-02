/* controller.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FRONTEND_CONTROLLER_H
#define DR_FRONTEND_CONTROLLER_H

int SelectController(void);                                                     /* 0x1C37BC */
int SelectCenterScreen(void);                                                   /* 0x1C3988 */
/* ---- hand-written, kept by gen_headers.py ---- */
void options__control_selfunc(int flag);
void options__control_unselfunc(int flag);
int options__control_choosefunc(void);
/* ---- end of hand-written ---- */

#endif
