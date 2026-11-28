/* denting.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_DENTING_H
#define DR_GAME_DENTING_H

extern VECTOR ShadowPos;                                                        /* 0xB6E84 */
extern HUBCAP gHubcap;                                                          /* 0xB700C */

void InitialiseDenting(void);                                                   /* 0x3E540 */
void DentCar(int id);                                                           /* 0x3E6A0 */
void CreateDentableCar(int id, int model);                                      /* 0x3EB0C */
HUBCAP *InitHubcap(void);                                                       /* 0x3ECD4 */
void LoseHubcap(int hubcap);                                                    /* 0x3ED78 */
void MoveHubcap(void);                                                          /* 0x3F01C */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
