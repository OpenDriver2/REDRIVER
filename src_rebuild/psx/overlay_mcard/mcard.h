/* mcard.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_OVERLAY_MCARD_MCARD_H
#define DR_OVERLAY_MCARD_MCARD_H

extern char CardScreenTitle[64];                                                /* 0xED784 */
extern int CardIconFrame;                                                       /* 0xED7C4 */
extern int CardIconTimer;                                                       /* 0xED7C8 */
extern int CardIconPause;                                                       /* 0xED7CC */
extern int CardBlocksNeeded;                                                    /* 0xED870 */
extern int CardDataChecksum;                                                    /* 0xEE900 */
extern MCARD_SLOT CardSlots[2];                                                 /* 0xEE930 */
extern int CardPortChan;                                                        /* 0xEF138 */
extern int CardSelected;                                                        /* 0xEF13C */
extern int CardBlockSelected;                                                   /* 0xEF140 */
extern int CardMode;                                                            /* 0xEF144 */
extern int CardScreenFrame;                                                     /* 0xEFC00 */

void CallMemoryCard(int mode, void *buffer, unsigned int size);                 /* 0xE7508 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
