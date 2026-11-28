/* pad.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_PAD_H
#define DR_GAME_PAD_H

extern unsigned char alarmShakeCounter;                                         /* 0x972E8 */
extern short padd;                                                              /* 0x9752C */
extern short paddp;                                                             /* 0x97538 */
extern short paddOld;                                                           /* 0x97544 */
extern PAD_PSX Pads[1];                                                         /* 0xA8014 */

void InitControllers(void);                                                     /* 0x357B4 */
void ReadControllers(void);                                                     /* 0x357F0 */
int MapPad(int pad, PADRAW *pData);                                             /* 0x35818 */
void StopPadVibration(void);                                                    /* 0x359BC */
void HandlePadVibration(void);                                                  /* 0x359D0 */
void SetPadVibration(unsigned char type);                                       /* 0x35B50 */
void ReadInput(void);                                                           /* 0x514E0 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
