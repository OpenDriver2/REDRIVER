/* handling.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_HANDLING_H
#define DR_GAME_HANDLING_H

extern int gCheckPlayerScenary;                                                 /* 0x97000 */
extern int gThrustAdjust;                                                       /* 0x9700C */
extern int wasOnGround;                                                         /* 0x97010 */
extern int gDamageThrustMax;                                                    /* 0x97018 */
extern char rear_only;                                                          /* 0x9702C */
extern int gReverseThrustAdjust;                                                /* 0x97034 */
extern char InWater;                                                            /* 0x970F8 */
extern unsigned char shake_request;                                             /* 0x972DC */
extern RigidBodyState tp[25];                                                   /* 0x99CE8 */
extern RigidBodyState d0[25];                                                   /* 0x9A208 */
extern RigidBodyState d1[25];                                                   /* 0x9A728 */

void LongQuaternion2Matrix(LONGQUATERNION *qua, MATRIX *m);                     /* 0x1B380 */
void InitCarPhysics(CAR_DATA *cp, LONGVECTOR *startpos);                        /* 0x1B4A4 */
void TempBuildHandlingMatrix(CAR_DATA *cp, int init);                           /* 0x1B720 */
void UpdateWheelPoints(void);                                                   /* 0x1BA14 */
void GlobalTimeStep(void);                                                      /* 0x1BAC0 */
void SetShadowPoints(CAR_DATA *c0);                                             /* 0x1D3EC */
void CalcCarRotation(CAR_DATA *car);                                            /* 0x1D590 */
void StepCarPhysics(CAR_DATA *cp, int phys);                                    /* 0x1D608 */
void StepCars(void);                                                            /* 0x1D648 */
void StepOneCar(CAR_DATA *cp, int phys);                                        /* 0x1D6E4 */
int FindSurface(VECTOR *pos, VECTOR *normal, VECTOR *out, int id);              /* 0x1EEB4 */
void ConvertTorqueToAngularAcceleration(CAR_DATA *cp, CAR_LOCALS *cl);          /* 0x1F490 */
int MapHeight(VECTOR *pos);                                                     /* 0x1F5B0 */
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
