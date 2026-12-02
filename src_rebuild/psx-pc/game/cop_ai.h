/* cop_ai.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_COP_AI_H
#define DR_GAME_COP_AI_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct COP_DATA COP_DATA;

struct COP_DATA
{
  int autoMaxPowerScaleLimit;
  int autoDesiredSpeedScaleLimit;
  int autoRespawnScaleLimit;
  int autoBatterPlayerTrigger;
  int immortal;
  int roadblockTrigger;
  int cutOffPowerScale;
  int cutOffDistance;
  short trigger[5];
};
DR_SIZE(COP_DATA, 44);
/* ---- end of IDB types ---- */

extern short initialOccurrenceDelay[12];                                        /* 0x8BB6C */
extern short initialReccurrenceDelay[12];                                       /* 0x8BB84 */
extern FELONY_VALUE initialFelonyValue[11];                                     /* 0x8BB9C */
extern unsigned char octagonalDistanceTable[68];                                /* 0x8BBF0 */
extern char OverlayOccupancyGrid[4];                                            /* 0x96E5C */
extern int gPuppyDogCop;                                                        /* 0x96E60 */
extern int gCopRespawnTime;                                                     /* 0x96E64 */
extern int gBatterPlayer;                                                       /* 0x96E68 */
extern int cop_respawn_timer;                                                   /* 0x96FC8 */
extern int CopsAllowed;                                                         /* 0x976F8 */
extern int player_next_junction;                                                /* 0x976FC */
extern int gCopsPowerScale;                                                     /* 0x97700 */
extern int CopsCanSeePlayer;                                                    /* 0x97704 */
extern int player_position_known;                                               /* 0x9770C */
extern int pathStraight;                                                        /* 0x97710 */
extern int gMinimumCops;                                                        /* 0x97714 */
extern int valid_target_position;                                               /* 0x97724 */
extern int LastHeading;                                                         /* 0x97728 */
extern int last_known_x;                                                        /* 0x97738 */
extern int last_known_z;                                                        /* 0x9773C */
extern int gCopsSpeedScale;                                                     /* 0x97740 */
extern int OutOfSightCount;                                                     /* 0x97744 */
extern int last_carx;                                                           /* 0x97748 */
extern int last_carz;                                                           /* 0x9774C */
extern COP_SIGHT_DATA copSightData;                                             /* 0x97758 */
extern int max_active_cops;                                                     /* 0x97760 */
extern int num_active_cops;                                                     /* 0x97764 */
extern IVECTOR CarTail;                                                          /* 0xC4C6C */
extern COP_DATA gCopData;                                                       /* 0xC4C7C */
extern char CopWorkMem[400];                                                    /* 0xC4CA8 */
extern COP cop_data[4];                                                         /* 0xC4E38 */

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
void FindPointOnPath(COP *cop, int distance, IVECTOR *target);                   /* 0x64DEC */
void ControlCopDetectModes(CIV_STATE *ai);                                      /* 0x64FE0 */
void CopState_PURSUIT(CIV_STATE *ai);                                           /* 0x65424 */
int FindCost(int targetX, int targetZ, int relVelX, int relVelZ);               /* 0x660D8 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
