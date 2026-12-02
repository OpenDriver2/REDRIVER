/* felony.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_FELONY_H
#define DR_GAME_FELONY_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct FELONY_DATA FELONY_DATA;

struct FELONY_DATA
{
  FELONY_DELAY occurrenceDelay[11];
  FELONY_DELAY reoccurrenceDelay[11];
  FELONY_VALUE value[11];
  int pursuitFelonyScale;
};
DR_SIZE(FELONY_DATA, 136);
/* ---- end of IDB types ---- */

extern unsigned int slu[4];                                                     /* 0x8BBC8 */
extern int FelonyRating;                                                        /* 0x97708 */
extern int FelonyDecreaseTimer;                                                 /* 0x97730 */
extern int FelonyIncreaseTimer;                                                 /* 0x97734 */
extern int FelonyDecreaseTime;                                                  /* 0x97750 */
extern int FelonyIncreaseTime;                                                  /* 0x97754 */
extern FELONY_DATA felonyData;                                                  /* 0x988C8 */
extern char gPlayerWrongWayFast;                                                /* 0xC6F02 */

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

/* NoteFelony types (names from the REDRIVER2 FELONY_DEBUG messages) */
#define FELONY_TYPE_PEDESTRIANS		1	/* scaring pedestrians */
#define FELONY_TYPE_SPEEDING		2
#define FELONY_TYPE_RED_LIGHT		3
#define FELONY_TYPE_HIT_CAR			4	/* collision with another vehicle */
#define FELONY_TYPE_HIT_COP			5	/* collision with a cop car */
#define FELONY_TYPE_HIT_BUILDING	6
#define FELONY_TYPE_DAMAGE_PROPERTY	7
#define FELONY_TYPE_WRONG_WAY		8
#define FELONY_TYPE_NO_LIGHTS		9	/* driving without lights (both headlights broken at night) */
#define FELONY_TYPE_RECKLESS		10	/* reckless driving (wheelspin or sliding) */

/* cop speeches queued by NoteFelony / AdjustFelony (gSpeechQueue sample slots) */
#define FELONY_SPEECH_HEADING		0	/* NOTE: guess - "suspect heading", followed by slu[direction] */
#define FELONY_SPEECH_HIT_CAR		7	/* played for FELONY_TYPE_HIT_CAR */
#define FELONY_SPEECH_RED_LIGHT		10	/* played for FELONY_TYPE_RED_LIGHT */
#define SPEECH_QUEUE_SIZE			7	/* SPEECH_QUEUE.slot[7] */

/* ---- end of hand-written ---- */

#endif
