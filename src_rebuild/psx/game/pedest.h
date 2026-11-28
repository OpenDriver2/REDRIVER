/* pedest.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_PEDEST_H
#define DR_GAME_PEDEST_H

void InitPedestrianMotion(PEDESTRIAN *pPed);                                    /* 0x5D974 */
void DrawAllPedestrians(void);                                                  /* 0x5DB30 */
int InitPedestrians(void);                                                      /* 0x5EF08 */
BOOL DestroyPedestrians(void);                                                  /* 0x5EFD0 */
void DestroyPedestrian(PEDESTRIAN *pPed);                                       /* 0x5F06C */
void PingInPedestrians(void);                                                   /* 0x5F0EC */
void HandlePedestrians(void);                                                   /* 0x5F3F8 */
void CalculatePedestrianInterest(PEDESTRIAN *pPed);                             /* 0x5FA9C */
int CalcPedestrianDirection(int last_dir, int wx, int wz, VECTOR *target);      /* 0x5FBE0 */
void PedestrianRandomAction(PEDESTRIAN *pPed);                                  /* 0x5FECC */
void PedestrianActionInit_WalkToTarget(PEDESTRIAN *pPed);                       /* 0x5FFB0 */
void CorrectPathPosition(PEDESTRIAN *pPed, VECTOR *position);                   /* 0x6009C */
void CorrectTargetPosition(PEDESTRIAN *pPed, VECTOR *target);                   /* 0x60328 */
void CorrectPedDirection(PEDESTRIAN *pPed);                                     /* 0x604F8 */
void BuildCarCollisionBox(void);                                                /* 0x605D8 */
CAR_DATA *FindCarHittingPedestrian(PEDESTRIAN *pPed);                           /* 0x607AC */
int PointInCollisionBox(VECTOR *pos, CAR_COLLISION_BOX *box);                   /* 0x60840 */
void StepPedestrianAnimation(PEDESTRIAN *pPed);                                 /* 0x608A4 */
void PedestrianAction_WalkToTarget(PEDESTRIAN *pPed);                           /* 0x60920 */
BOOL IsPavement(int x, int z);                                                  /* 0x60AD4 */
void SetPedestrianTurn(PEDESTRIAN *pPed, int turn);                             /* 0x60C18 */
void PedReachedCameraTarget(PEDESTRIAN *pPed, MCS_DATA *mcs);                   /* 0x60C9C */
SEATED_PEDESTRIANS *FindSeated(void);                                           /* 0x60E4C */
void add_seated(SEATED_PEDESTRIANS *seat, unsigned char seatIndex);             /* 0x60F54 */
void NewTarget(PEDESTRIAN *pPed);                                               /* 0x610A4 */
void ProcessChairLump(SEATED_PEDESTRIANS *chairLump);                           /* 0x61214 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
