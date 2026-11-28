/* cop_ai.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_COP_AI_H
#define DR_GAME_COP_AI_H

unsigned char GetCarDirectionOfTravel(short direction);                         /* 0x635B0 */
void ControlCopDetection(void);                                                 /* 0x635C0 */
BOOL RoomForMoreCops(void);                                                     /* 0x63AA8 */
void RemoveCop(COP *cop);                                                       /* 0x63AB4 */
int GetCopCarSlot(void);                                                        /* 0x63B14 */
COP *AllocateCopCar(CIV_STATE *ai, CAR_DATA *car);                              /* 0x63B74 */
void InitCops(void);                                                            /* 0x63C60 */
BOOL AddCopCar(COP *cop, CIV_STATE *ai);                                        /* 0x63E54 */
int ControlCopTargetting(COP *cop);                                             /* 0x641C0 */
void ControlGridGeneration(COP *cop, int *dvx, int *dvz, int targetPlayer);     /* 0x64360 */
void CalculateRoadRouteToPlayer(COP *cop);                                      /* 0x6466C */
void ControlCops(void);                                                         /* 0x64A64 */
int GetDistanceAlongRoute(COP *cop);                                            /* 0x64C90 */
void FindPointOnPath(COP *cop, int distance, VECTOR *target);                   /* 0x64DEC */
void ControlCopDetectModes(CIV_STATE *ai);                                      /* 0x64FE0 */
void CopState_PURSUIT(CIV_STATE *ai);                                           /* 0x65424 */
int FindCost(int targetX, int targetZ, int relVelX, int relVelZ);               /* 0x660D8 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
