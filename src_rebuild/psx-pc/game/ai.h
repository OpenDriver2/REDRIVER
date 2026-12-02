/* ai.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_AI_H
#define DR_GAME_AI_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct ROADBLOCK ROADBLOCK;
typedef struct XZPAIR XZPAIR;
typedef struct ROAD_LANE_INFO ROAD_LANE_INFO;
typedef struct PING_POINT PING_POINT;

struct ROADBLOCK
{
  IVECTOR position;
  ADJACENT_ROAD_INFO adjacentRoadInfo;
  short RoadToBlock;
  short AdjacentRoad;
  short RoadblockTimer;
  int copRespawnTime;
  char NumCarsNeededForRoad;
  char NumCarsNeededForAdjacentRoad;
  char NumCarsSavedForBlock;
  char DirectionToRoadblock;
  char status;
  char AI_Slot[13];
};
DR_SIZE(ROADBLOCK, 56);

struct XZPAIR
{
  int x;
  int z;
};
DR_SIZE(XZPAIR, 8);

struct ROAD_LANE_INFO
{
  char lanes[4];
  SXYPAIR bounds[4];
};
DR_SIZE(ROAD_LANE_INFO, 20);

struct PING_POINT
{
  short field_00;
  char field_02;
  char field_03;
  int x;
  int z;
};
DR_SIZE(PING_POINT, 12);

typedef void (*CIV_STATE_CALLBACK)(CIV_STATE *ai);
/* ---- end of IDB types ---- */

extern IVECTOR StartPositions[8];                                                /* 0x8531C */
extern CIV_STATE_CALLBACK CivilianStateFunction[11];                            /* 0x8539C */
extern int gUseCopModel;                                                        /* 0x96770 */
extern int gUseBadGuyModel;                                                     /* 0x96774 */
extern int gMissionRecording;                                                   /* 0x9677C */
extern int gMissionReplaying;                                                   /* 0x96780 */
extern int debugRotation;                                                       /* 0x96C5C */
extern CAR_DATA *LastCopCar;                                                    /* 0x96FC0 */
extern unsigned char num_civilian_ai_cars;                                      /* 0x96FC4 */
extern int num_ai_cars_inactive;                                                /* 0x96FCC */
extern int lastRemovedCarFrame;                                                 /* 0x96FD0 */
extern int num_road_ping_points;                                                /* 0x96FD4 */
extern int num_path_ping_points;                                                /* 0x96FD8 */
extern short PlayerLastRoad;                                                    /* 0x96FE8 */
extern int num_ai_cars_active;                                                  /* 0x96FEC */
extern int lastRemovedCarSlot;                                                  /* 0x96FF0 */
extern int RequestCopCar;                                                       /* 0x96FF4 */
extern short pre_rotated_boxes[256][4][2];                                      /* 0x978B0 */
extern unsigned char slowCarFlags[24];                                          /* 0x988B0 */
extern CIV_STATE civilian_ai_data[25];                                          /* 0x98950 */
extern ROADBLOCK Roadblock;                                                     /* 0x99120 */
extern int barrelRegionOrigins[5][2];                                           /* 0x99158 */
extern PING_POINT road_ping_points[120];                                        /* 0x99180 */
extern XZPAIR path_ping_points[120];                                            /* 0x99720 */
extern int numCarsOnRoad1;                                                      /* 0x99AE0 */
extern int numCarsOnRoad2;                                                      /* 0x99AE4 */
extern int numCarsOnRoad3;                                                      /* 0x99AE8 */
extern int numCarsOnRoad4;                                                      /* 0x99AEC */
extern unsigned char civilian_slots[24];                                        /* 0x99AF0 */
extern short cutout_offsets[120][2];                                            /* 0x99B08 */
extern ROAD_LANE_INFO RoadLaneInfo[422];                                        /* 0x9E744 */

BOOL BuildPreRotatedBoxes(void);                                                /* 0x1250C */
int SlowCarInWayCheck(CIV_STATE *ai);                                           /* 0x1262C */
int RoadNotSafeToEnter(CIV_STATE *ai, int checkJunction);                       /* 0x12E98 */
BOOL SafeToEnterRoadGiveWay(CIV_STATE *ai);                                     /* 0x130D4 */
BOOL SafeToSpeedUp(CIV_STATE *ai);                                              /* 0x138A0 */
int CarsOnRoads(int road1, int road2, int road3, int road4);                    /* 0x13A90 */
void ControlSpeed(CIV_STATE *ai, CAR_DATA *cp);                                 /* 0x13D88 */
int ControlMaxSpeed(CIV_STATE *ai);                                             /* 0x142CC */
void GetPingPoints(void);                                                       /* 0x143CC */
int BuildJunctionPingInfo(void);                                                /* 0x147C4 */
void InitPlayerCarPosition(void);                                               /* 0x148C4 */
void CheckCivilianScenaryCollisions(void);                                      /* 0x14F28 */
int GetTargetLaneCoords(int road, int node, int direction, int fixed, unsigned char laneOffset, XYPAIR *coords);/* 0x14FC4 */
int GetLaneOffset(CIV_STATE *ai);                                               /* 0x15338 */
void InitCopState(CAR_DATA *car, COP *cop);                                     /* 0x1548C */
int AllocateAndPlaceCar(int civ_id, int road_id, unsigned char direction, int posX, int posZ);/* 0x154A8 */
CAR_DATA *InstantCivilianCar(char model, char palette, int direction, int x, int z);/* 0x16094 */
CAR_DATA *InstantCopCar(int dir, int x, int z);                                 /* 0x1638C */
int InstantCivCar(int x, int y, int z, int direction, int type);                /* 0x16760 */
void AddCarRelativeToPlayer(void);                                              /* 0x16B24 */
BOOL InitialiseAI(void);                                                        /* 0x16CE4 */
int SelectNextRoad(CIV_STATE *ai, CIV_ROUTE_DATA *pRouteData);                  /* 0x16F0C */
int SteerCarIntoAllignment(CIV_STATE *ai, IVECTOR *pos, int *pos_z, char lane);  /* 0x17780 */
BOOL RoomForMoreCars(void);                                                     /* 0x17A50 */
int AddCivilianCar(void);                                                       /* 0x17A64 */
int EnsureFreeCarSlot(unsigned char type);                                      /* 0x17AA0 */
void RemoveCivilianCar(int id);                                                 /* 0x17C50 */
void CivilianState_EMPTY(void);                                                 /* 0x17D6C */
void CivilianState_PARKED(CIV_STATE *ai);                                       /* 0x17D74 */
void CivilianState_MOVING(CIV_STATE *ai);                                       /* 0x17DE8 */
int SetWheelAngle(CIV_STATE *ai, int direction);                                /* 0x18100 */
int CivilianState_TURNING(CIV_STATE *ai);                                       /* 0x181B4 */
int CivilianState_SWERVING_LEFT(CIV_STATE *ai);                                 /* 0x18478 */
int CivilianState_SWERVING_RIGHT(CIV_STATE *ai);                                /* 0x184DC */
void CivilianState_LEADING(void);                                               /* 0x18540 */
void CivilianState_LEADREC(void);                                               /* 0x18548 */
int CivilianState_BLOCKING(CIV_STATE *ai);                                      /* 0x18550 */
void TryParkingCar(CIV_STATE *ai);                                              /* 0x18618 */
int TryUnparkingCar(CIV_STATE *ai);                                             /* 0x18900 */
void TryChangingLanes(CIV_STATE *ai);                                           /* 0x18C74 */
int FindCarAhead(CIV_STATE *ai, int minDist, int type);                         /* 0x18F44 */
int IsRoadblockCar(ROADBLOCK *rb, int carId);                                   /* 0x192D0 */
int RequestRoadBlock(ROADBLOCK *rb, unsigned char dir);                         /* 0x19314 */
int SetupRoadBlock(ROADBLOCK *rb);                                              /* 0x1943C */
BOOL AddRoadBlockCar(int vx, int vz, int road, int direction, int numCars, char flag);/* 0x197E0 */
int CreateRoadblock(ROADBLOCK *rb);                                             /* 0x19AF4 */
BOOL CanPlaceRoadblock(ROADBLOCK *rb, int x, int z);                            /* 0x19DAC */
int IsRoadBlockPossible(ROADBLOCK *rb, int x, int z, int road);                 /* 0x19E88 */
void ControlRoadBlock(ROADBLOCK *rb);                                           /* 0x19FEC */
int ResetRoadBlock(ROADBLOCK *rb);                                              /* 0x1A008 */
int RemoveRoadBlock(ROADBLOCK *rb);                                             /* 0x1A024 */
BOOL PlayerCloseToCar(CAR_DATA *cp);                                            /* 0x1A1BC */
void ControlAI(void);                                                           /* 0x1A30C */
int CheckRedLights(int roadId);                                                 /* 0x1AC18 */
int StoreGameFlags(void);                                                       /* 0x1AE7C */
int RestoreGameFlags(void);                                                     /* 0x1AECC */
int InitCar(int carId, int *pos, int direction, char model, char palette);      /* 0x1AF2C */
CAR_DATA *FindOncomingCivilianCar(char *pvs, int ccx, int ccz);                 /* 0x1B198 */
int SetLastHitCar(int carId);                                                   /* 0x4C8F8 */
/* ---- hand-written, kept by gen_headers.py ---- */

/* In the original, the per-car AI records are addressed as
   &felonyData.reoccurrenceDelay[20 * id + 3]: reoccurrenceDelay sits at 0x2C of the
   136-byte FELONY_DATA at 0x988C8, and civilian_ai_data (25 x 80 bytes) follows it at
   0x98950, so the address is felonyData + 0x38 + 80*id - i.e. civilian_ai_data[id - 1]
   for id >= 1, and felonyData.reoccurrenceDelay[3] for id 0 (the player). The port keeps
   felonyData and civilian_ai_data as separate globals, so the record is computed from
   the civilian table directly; use this everywhere the IDB shows the reoccurrenceDelay
   walk (CarHitByPlayer, SlowCarInWayCheck, cop_ai, InvalidCamera). */
#define CivRecord(id) \
	((FELONY_DELAY *)(void *)((id) == 0 \
		? (void *)&felonyData.reoccurrenceDelay[3] \
		: (void *)&civilian_ai_data[(id) - 1]))

/* the same record as CIV_STATE (for car 0 its fields overlap felonyData.reoccurrenceDelay[3..]) */
#define CivState(id)	((CIV_STATE *)(void *)CivRecord(id))

#define STATEFLAGS_LIGHTS_ON	0x40	/* CIV_STATE.stateFlags: the headlights are on (set from gLightsOn in DrawCar) */

/* EnsureFreeCarSlot types */
#define CARSLOT_ANY				0
#define CARSLOT_COPS			1
#define CARSLOT_CIVILIAN		2	/* any car but a cop car */

/* ---- end of hand-written ---- */

#endif
