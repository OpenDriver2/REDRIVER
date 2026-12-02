/* cosmetic.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_COSMETIC_H
#define DR_GAME_COSMETIC_H

extern int gPlayerCarLights;                                                    /* 0x96AA4 */
extern int gSmokeDetail;                                                        /* 0x96ABC */
extern int gcar_num;                                                            /* 0x9740C */

void AddReverseLight(int id);                                                   /* 0x4388C */
void AddIndicatorLight(int id, int type);                                       /* 0x439E4 */
void AddBrakeLight(int id);                                                     /* 0x43D0C */
void AddCopCarLight(int id);                                                    /* 0x46000 */
int AddNightLights(int id);                                                     /* 0x46234 */
void AddExhaustSmoke(int id, int WheelSpeed, int damaged);                      /* 0x467DC */
void AddSmokingEngine(int id, int blackSmoke, int WheelSpeed);                  /* 0x46A1C */
void AddFlamingEngine(int id);                                                  /* 0x46C58 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
