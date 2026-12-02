/* taxisnd.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_SOUND_TAXISND_H
#define DR_SOUND_TAXISND_H

extern unsigned char taxiScareFlags[88];                                        /* 0xC6EA8 */

BOOL InitTaxiSounds(short *scareCounters);                                      /* 0x6B97C */
int HandleTaxiSounds(unsigned char *scareFlags, CAR_DATA *car, short scareMeter);/* 0x6B9D8 */
BOOL Scare_HighSpeed(CAR_DATA *car, unsigned char *scareFlags);                 /* 0x6BB24 */
BOOL Scare_Spin(CAR_DATA *car, unsigned char *scareFlags);                      /* 0x6BB38 */
BOOL Scare_ReverseSpin(CAR_DATA *car, unsigned char *scareFlags);               /* 0x6BB58 */
BOOL Scare_BigSpin(CAR_DATA *car, unsigned char *scareFlags);                   /* 0x6BB9C */
int Scare_Damaged(CAR_DATA *car, unsigned char *scareFlags);                    /* 0x6BBBC */
BOOL Scare_InAir(CAR_DATA *car, unsigned char *scareFlags);                     /* 0x6BBC8 */
int Scare_Pedestrian(CAR_DATA *car, unsigned char *scareFlags);                 /* 0x6BC00 */
int Scare_Felony(CAR_DATA *car, unsigned char *scareFlags);                     /* 0x6BC0C */
int Scare_NearMiss(CAR_DATA *car, unsigned char *scareFlags);                   /* 0x6BC18 */
BOOL Scare_NearScenery(CAR_DATA *car, unsigned char *scareFlags);               /* 0x6BCD8 */
BOOL Scare_Skid(CAR_DATA *car, unsigned char *scareFlags);                      /* 0x6BD18 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
