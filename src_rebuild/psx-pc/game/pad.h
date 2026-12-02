/* pad.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_PAD_H
#define DR_GAME_PAD_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct PAD_PSX PAD_PSX;

struct PAD_PSX
{
  unsigned char unk0[4];
  unsigned short mapped;
  unsigned short unk6;
  unsigned char analog;
  unsigned char type;
  unsigned char unkA;
  unsigned char dsactive;
  unsigned char motors[2];
  unsigned char unkE[2];
};
DR_SIZE(PAD_PSX, 16);
/* ---- end of IDB types ---- */

extern unsigned char High_shake_data[20];                                       /* 0x89EE4 */
extern unsigned char Med_shake_data[12];                                        /* 0x89EF8 */
extern unsigned char Low_shake_data[8];                                         /* 0x89F04 */
extern int gVibration;                                                          /* 0x967EC */
extern int gDualShockMax;                                                       /* 0x96A04 */
extern int pad_connected;                                                       /* 0x96A08 */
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

/* padd / paddp bits (D2 pad.h names) */
#define MPAD_L2			0x1
#define MPAD_R2			0x2
#define MPAD_L1			0x4
#define MPAD_R1			0x8
#define MPAD_TRIANGLE	0x10
#define MPAD_CIRCLE		0x20
#define MPAD_CROSS		0x40
#define MPAD_SQUARE		0x80
#define MPAD_SELECT		0x100
#define MPAD_START		0x800
#define MPAD_D_UP		0x1000
#define MPAD_D_RIGHT	0x2000
#define MPAD_D_DOWN		0x4000
#define MPAD_D_LEFT		0x8000

/* ---- end of hand-written ---- */

#endif
