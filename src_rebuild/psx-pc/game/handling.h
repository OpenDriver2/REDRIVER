/* handling.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_HANDLING_H
#define DR_GAME_HANDLING_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct BOUND_BOX BOUND_BOX;
typedef struct CAR_LOCALS CAR_LOCALS;
typedef struct PLANE_PSX PLANE_PSX;
typedef struct SIPOLY SIPOLY;

struct BOUND_BOX
{
  int x0;
  int y0;
  int z0;
  int x1;
  int y1;
  int z1;
};
DR_SIZE(BOUND_BOX, 24);

struct CAR_LOCALS
{
  int field_00[4];
  int field_04;
  int where[3];
  LONGVECTOR vel;
  LONGVECTOR acc;
  LONGVECTOR avel;
  LONGVECTOR aacc;
  int extraangulardamping;
};
DR_SIZE(CAR_LOCALS, 100);

typedef int LONGQUATERNION[4];

typedef enum CAR_PAD
{
  CAR_PAD_FASTSTEER = 0x4,
  CAR_PAD_HORN = 0x8,
  CAR_PAD_HANDBRAKE = 0x10,
  CAR_PAD_WHEELSPIN = 0x20,
  CAR_PAD_ACCEL = 0x40,
  CAR_PAD_BRAKE = 0x80,
  CAR_PAD_RIGHT = 0x2000,
  CAR_PAD_LEFT = 0x8000,
} CAR_PAD;

struct PLANE_PSX
{
  int a;
  int b;
  int c;
  int d;
};
DR_SIZE(PLANE_PSX, 16);

struct SIPOLY
{
  XYPAIR xz[4];
  PLANE_PSX normals;
  short num_vertices;
  short pad;
};
DR_SIZE(SIPOLY, 52);
/* ---- end of IDB types ---- */

extern IVECTOR sparkVelocity;                                                    /* 0x10034 */
extern IVECTOR debrisVelocity;                                                   /* 0x10044 */
extern SVECTOR ShadowPoints[12];                                                /* 0x86698 */
extern int frictionLimit[6];                                                    /* 0x866F8 */
extern int gEngineDamage;                                                       /* 0x96788 */
extern unsigned char DebrisTimer;                                               /* 0x9678C */
extern int last_track_state[2];                                                 /* 0x96790 */
extern int playerghost;                                                         /* 0x96798 */
extern int playerhitcopsanyway;                                                 /* 0x9679C */
extern int ghost_mode;                                                          /* 0x96880 */
extern int gCheckPlayerScenary;                                                 /* 0x97000 */
extern int gTimeInWater;                                                        /* 0x97004 */
extern int gThrustAdjust;                                                       /* 0x9700C */
extern int wasOnGround;                                                         /* 0x97010 */
extern int gDamageThrustMax;                                                    /* 0x97018 */
extern char continuous_track;                                                   /* 0x9701C */
extern char gPlayerOnGrass;                                                     /* 0x97028 */
extern char rear_only;                                                          /* 0x9702C */
extern int gReverseThrustAdjust;                                                /* 0x97034 */
extern char InWater;                                                            /* 0x970F8 */
extern unsigned char shake_request;                                             /* 0x972DC */
extern int wetness;                                                             /* 0x97424 */
extern RigidBodyState tp[25];                                                   /* 0x99CE8 */
extern RigidBodyState d0[25];                                                   /* 0x9A208 */
extern RigidBodyState d1[25];                                                   /* 0x9A728 */
extern CAR_DATA *active_car_list[25];                                           /* 0x9AC48 */
extern BOUND_BOX bbox[25];                                                      /* 0x9ACAC */
extern CAR_COSMETICS car_cosmetics[4];                                          /* 0x9AF04 */
extern int wheelheight[4];                                                      /* 0x9B094 */
extern CAR_DATA car_data[26];                                                   /* 0x9B0A4 */

void LongQuaternion2Matrix(LONGQUATERNION *qua, IMATRIX *m);                     /* 0x1B380 */
void InitCarPhysics(CAR_DATA *cp, LONGVECTOR *startpos);                        /* 0x1B4A4 */
void TempBuildHandlingMatrix(CAR_DATA *cp, int init);                           /* 0x1B720 */
void UpdateWheelPoints(void);                                                   /* 0x1BA14 */
void GlobalTimeStep(void);                                                      /* 0x1BAC0 */
void SetShadowPoints(CAR_DATA *c0);                                             /* 0x1D3EC */
void CalcCarRotation(CAR_DATA *car);                                            /* 0x1D590 */
void StepCarPhysics(CAR_DATA *cp, int phys);                                    /* 0x1D608 */
void StepCars(void);                                                            /* 0x1D648 */
void StepOneCar(CAR_DATA *cp, int phys);                                        /* 0x1D6E4 */
int FindSurface(IVECTOR *pos, IVECTOR *normal, IVECTOR *out, int id);              /* 0x1EEB4 */
void ConvertTorqueToAngularAcceleration(CAR_DATA *cp, CAR_LOCALS *cl);          /* 0x1F490 */
int MapHeight(IVECTOR *pos);                                                     /* 0x1F5B0 */
BOOL InitialiseCarHandling(void);                                               /* 0x1FA1C */
void CheckCarToCarCollisions(void);                                             /* 0x1FAFC */
void ProcessCarPad(int id, CAR_PAD pad, char PadSteer, char use_analogue);      /* 0x1FF24 */
void CheckCarEffects(int id);                                                   /* 0x2054C */
void CheckOtherCarEffects(int id);                                              /* 0x20780 */
void jump_debris(CAR_DATA *cp);                                                 /* 0x20844 */
void nose_down(CAR_DATA *cp);                                                   /* 0x20998 */
void InitPingedCar(CAR_DATA *car);                                              /* 0x20A64 */
int GetLevelCarCosmeticsBase(void);                                             /* 0x525B8 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
