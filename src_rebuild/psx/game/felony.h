/* felony.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_FELONY_H
#define DR_GAME_FELONY_H

void CarHitByPlayer(int id0, int id1, int howHard);                             /* 0x13B80 */
void CheckPlayerMiscFelonies(void);                                             /* 0x1A9BC */
int PlaySpeechSeq(int *queueCount, int *speechIds, int count);                  /* 0x4C9EC */
void NoteFelony(FELONY_DATA *pFelonyData, unsigned char type, short scale);     /* 0x650E4 */
void AdjustFelony(FELONY_DATA *pFelonyData);                                    /* 0x651F0 */
/* ---- hand-written, kept by gen_headers.py ---- */

/* felony rating values (names from ReDriver2's felony.h; D1 values from the IDB) */
#define FELONY_SCALE				4096	/* the 12-bit NoteFelony scale */
#define FELONY_MAX_VALUE			4096	/* FelonyRating cap */
#define FELONY_PURSUIT_MIN_VALUE	659		/* placid below, angry at or above (D2: 658) */

/* howHard thresholds in CarHitByPlayer that raise the felony at once, at full scale */
#define FELONY_HARD_HIT_COP			16
#define FELONY_HARD_HIT_CIV			32

/* ---- end of hand-written ---- */

#endif
