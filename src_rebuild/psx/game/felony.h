/* felony.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_FELONY_H
#define DR_GAME_FELONY_H

void CarHitByPlayer(int id0, int id1, int howHard);                             /* 0x13B80 */
void CheckPlayerMiscFelonies(void);                                             /* 0x1A9BC */
int PlaySpeechSeq(int *queueCount, int *speechIds, int count);                  /* 0x4C9EC */
void NoteFelony(FELONY_DATA *pFelonyData, unsigned char type, short scale);     /* 0x650E4 */
void AdjustFelony(FELONY_DATA *pFelonyData);                                    /* 0x651F0 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
