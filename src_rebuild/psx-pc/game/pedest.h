/* pedest.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_PEDEST_H
#define DR_GAME_PEDEST_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct CAR_COLLISION_BOX CAR_COLLISION_BOX;

struct CAR_COLLISION_BOX
{
  int min_x;
  int max_x;
  int min_z;
  int max_z;
};
DR_SIZE(CAR_COLLISION_BOX, 16);
/* ---- end of IDB types ---- */

extern PED_PART ped_parts[27];                                                  /* 0x8B70C */
extern PED_PART *ped_part_tables_0[15];                                         /* 0x8B8BC */
extern PED_PART *ped_part_tables_1[15];                                         /* 0x8B8F8 */
extern PED_PART *ped_part_tables_2[15];                                         /* 0x8B934 */
extern PED_PART *ped_part_tables_3[15];                                         /* 0x8B970 */
extern PED_PART *ped_part_tables_4[15];                                         /* 0x8B9AC */
extern int seated_count;                                                        /* 0x976B8 */
extern int basic_car_interest;                                                  /* 0x976BC */
extern int pedestrian_count;                                                    /* 0x976C0 */
extern int num_collision_boxes;                                                 /* 0x976C4 */
extern char ping_in_pedestrians;                                                /* 0x976C8 */
extern PEDESTRIAN pedestrians[20];                                              /* 0xBFA7C */
extern CAR_DATA *collision_car_ptr[12];                                         /* 0xC0250 */
extern CAR_COLLISION_BOX collision_box[12];                                     /* 0xC0280 */
extern int pedestrian_list[20];                                                 /* 0xC0340 */
extern PEDESTRIAN_ROADS pedestrian_roads;                                       /* 0xC0390 */
extern char gPlayerHitPedestrian;                                               /* 0xC6F01 */

void InitPedestrianMotion(PEDESTRIAN *pPed);                                    /* 0x5D974 */
void DrawAllPedestrians(void);                                                  /* 0x5DB30 */
int InitPedestrians(void);                                                      /* 0x5EF08 */
BOOL DestroyPedestrians(void);                                                  /* 0x5EFD0 */
void DestroyPedestrian(PEDESTRIAN *pPed);                                       /* 0x5F06C */
void PingInPedestrians(void);                                                   /* 0x5F0EC */
void HandlePedestrians(void);                                                   /* 0x5F3F8 */
void CalculatePedestrianInterest(PEDESTRIAN *pPed);                             /* 0x5FA9C */
int CalcPedestrianDirection(int last_dir, int wx, int wz, IVECTOR *target);      /* 0x5FBE0 */
void PedestrianRandomAction(PEDESTRIAN *pPed);                                  /* 0x5FECC */
void PedestrianActionInit_WalkToTarget(PEDESTRIAN *pPed);                       /* 0x5FFB0 */
void CorrectPathPosition(PEDESTRIAN *pPed, IVECTOR *position);                   /* 0x6009C */
void CorrectTargetPosition(PEDESTRIAN *pPed, IVECTOR *target);                   /* 0x60328 */
void CorrectPedDirection(PEDESTRIAN *pPed);                                     /* 0x604F8 */
void BuildCarCollisionBox(void);                                                /* 0x605D8 */
CAR_DATA *FindCarHittingPedestrian(PEDESTRIAN *pPed);                           /* 0x607AC */
int PointInCollisionBox(IVECTOR *pos, CAR_COLLISION_BOX *box);                   /* 0x60840 */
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
/* PEDESTRIAN.type. NOTE: names ours, from the code (1 and 5 are only in the type checks) */
#define PED_TYPE_WALKER			2
#define PED_TYPE_JOGGER			3		/* on the grass: jog motion and parts */
#define PED_TYPE_CUTSCENE		4		/* StartMiniCutScene: ped_part_tables_4 */
#define PED_TYPE_SEATED			6		/* on a chair (seated_pedestrian) */

/* PEDESTRIAN.flags. NOTE: names ours, from the code */
#define PED_FLAG_ACTIVE			0x10
#define PED_FLAG_CAMERA_TARGET	0x40	/* walks to the mini cut scene camera (PedReachedCameraTarget) */
#define PED_FLAG_ROAD_SIDE		0x100	/* walks on the side of the cell with a road */
#define PED_FLAG_WIDE_PING		0x200	/* keeps new pedestrians further away */
#define PED_FLAG_KNOCKED		0x1000	/* hit by a car */
#define PED_FLAG_TURN_RIGHT		0x2000	/* turns right to stay on the pavement */
#define PED_FLAG_BIG			0x4000	/* drawn 5/4 the size */

/* MotionCaptureData[] */
#define PED_MOTION_WALK			0
#define PED_MOTION_KNOCKED		1
#define PED_MOTION_JOG			2
#define PED_MOTION_SIT			3

/* the directions of CalcPedestrianDirection / PEDESTRIAN.last_dir */
#define PED_DIR_WEST			1
#define PED_DIR_EAST			2
#define PED_DIR_NORTH			4
#define PED_DIR_SOUTH			8

#define SEAT_LIST_END			9999	/* SEATED_PEDESTRIANS.rotation of the chair lump end */

void j__PedestrianAction_WalkToTarget(PEDESTRIAN *pPed);                        /* 0x5FF70 */
void j__StepPedestrianAnimation(PEDESTRIAN *pPed);                              /* 0x5FF90 */
int sub_604B0(PEDESTRIAN *pPed);                                                /* 0x604B0 */
/* ---- end of hand-written ---- */

#endif
