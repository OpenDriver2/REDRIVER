/* card.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_OVERLAY_MCARD_CARD_H
#define DR_OVERLAY_MCARD_CARD_H

extern int CardFrameCount;                                                      /* 0xED780 */
extern int gMemCardBootCheck;                                                   /* 0xED7D0 */
extern unsigned int *CardDataPtr;                                               /* 0xED86C */
extern int gMemCardDirResult;                                                   /* 0xEE920 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_FT4 MemCardPolyA[2];                                                /* 0xEF8D0 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_FT4 MemCardPolyB[2];                                                /* 0xEF920 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_F4 MemCardBox1;                                                     /* 0xEF970 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_F4 MemCardBox2;                                                     /* 0xEF988 */
#endif

void ReadCardDirectory(int card);                                               /* 0xE7B2C */
int ReadCardFile(int card, char *filename, void *buffer, int size);             /* 0xE7F5C */
int WriteCardFile(int card, char *filename, unsigned char *title, unsigned char *data, int size);/* 0xE806C */
int DeleteCardFile(int card, int block);                                        /* 0xE8B80 */
int CardWasRemoved(int card, int wait);                                         /* 0xE8CBC */
void ClearCardSlot(int card);                                                   /* 0xE8DD4 */
void SjisToAscii(unsigned char *sjis, char *ascii);                             /* 0xE8E84 */
void AsciiToSjis(unsigned char *ascii, char *sjis);                             /* 0xE8F68 */
int CalcCardChecksum(unsigned char *data, unsigned int size);                   /* 0xEC4DC */
void CheckMemoryCards(void);                                                    /* 0xEC89C */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
