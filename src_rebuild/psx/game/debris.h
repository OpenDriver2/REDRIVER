/* debris.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_DEBRIS_H
#define DR_GAME_DEBRIS_H

int PlacePoolForCar(int id, CVECTOR *col, int front);                           /* 0x40BAC */
int AddWater(int id, short height, int lastSplash);                             /* 0x412D4 */
int CreateBirds(VECTOR *position, int count);                                   /* 0x4157C */
void DisplayBirds(void);                                                        /* 0x41690 */
int AddLeaf(VECTOR *position, int numLeaves, int type);                         /* 0x41AC4 */
void SwirlLeaves(int id);                                                       /* 0x41CE4 */
void InitDebrisNames(void);                                                     /* 0x41E2C */
void InitDebris(void);                                                          /* 0x42290 */
int AllocateSmoke(void);                                                        /* 0x42678 */
void AddGroundDebris(void);                                                     /* 0x426B4 */
int AddSmallStreetLight(CELL_OBJECT *cop, int x, int y, int z, int type);       /* 0x42C8C */
char *AddLightEffect(CELL_OBJECT *cop, int x, int y, int z);                    /* 0x42EBC */
void PreLampStreak(void);                                                       /* 0x430B8 */
int find_lamp_streak(int lampId);                                               /* 0x4315C */
int AddTrafficLight(CELL_OBJECT *cop, int x, int y, int z, short flags);        /* 0x4343C */
void FindCarLightFade(int id);                                                  /* 0x43E8C */
void ShowCarlight(SVECTOR *position, int carId, CVECTOR *colour, short size, TEXTURE_DETAILS *texture, int flag);/* 0x43FDC */
char *ShowLight1(VECTOR *position, CVECTOR *colour, short size, TEXTURE_DETAILS *texture);/* 0x4428C */
int ShowLight(VECTOR *position, CVECTOR *colour, short size, TEXTURE_DETAILS *texture);/* 0x4449C */
char *ShowGroundLight(VECTOR *position, CVECTOR *colour, short size);           /* 0x451A8 */
void RoundShadow(VECTOR *position, CVECTOR *colour, short size);                /* 0x45460 */
char *ShowFlare(VECTOR *position, CVECTOR *colour, short size, int rotation);   /* 0x45718 */
void DisplayWater(SMOKE *smoke);                                                /* 0x45A04 */
void DisplaySpark(SMOKE *spark);                                                /* 0x45CEC */
void GetSmokeDrift(VECTOR *Wind);                                               /* 0x466D4 */
void DrawLensFlare(void);                                                       /* 0x46E44 */
void Setup_Debris(VECTOR *ipos, VECTOR *ispeed, int num_debris, int type);      /* 0x47824 */
void Setup_Smoke(VECTOR *ipos, int start_w, int end_w, int SmokeType, int WheelSpeed, VECTOR *Drift, int Exhaust);/* 0x47A90 */
void Setup_Sparks(VECTOR *ipos, VECTOR *ispeed, int num_sparks, char SparkType);/* 0x47FA4 */
void DisplayDebris(DEBRIS *debris, char type);                                  /* 0x481C8 */
void HandleDebris(void);                                                        /* 0x48660 */
void DisplaySmoke(SMOKE *smoke);                                                /* 0x48E88 */
void add_haze(int top_col, int bot_col, short ot_pos);                          /* 0x493CC */
void DoWeather(void);                                                           /* 0x49DB8 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* DEBRIS.flags / LEAF.flags */
#define DEBRIS_FLAG_ACTIVE		0x2

/* SMOKE.flags */
#define SMOKE_FLAG_ACTIVE		0x2
#define SMOKE_FLAG_SMOKE		0x4		/* a smoke or water sprite (DisplaySmoke/DisplayWater) */
#define SMOKE_FLAG_SPARK		0x8		/* a spark (DisplaySpark) */
#define SMOKE_FLAG_WHITE		0x10	/* NOTE: guess; set by Setup_Smoke type 2/5, read nowhere in DEBRIS.C */
#define SMOKE_FLAG_FLAME		0x1000
#define SMOKE_FLAG_BLACK		0x2000	/* type 1: black tyre/damage smoke */
#define SMOKE_FLAG_EXHAUST		0x4000
#define SMOKE_FLAG_WATER		0x8000	/* a water splash spreading on the road */
#define SMOKE_FLAG_DUST			0x10000
#define SMOKE_FLAG_OBJECT		0x20000	/* type 6: smoke from a smashed object */
#define SMOKE_FLAG_FADES		(SMOKE_FLAG_WATER | SMOKE_FLAG_FLAME | SMOKE_FLAG_SPARK | SMOKE_FLAG_SMOKE)	/* 0x900C */

/* CVECTOR.cd of a ShowLight colour */
#define LIGHT_CD_TRAIL0			0x02	/* a car light: car_data[gcar_num].light_trails[0..3] */
#define LIGHT_CD_TRAIL1			0x04
#define LIGHT_CD_TRAIL2			0x08
#define LIGHT_CD_TRAIL3			0x10
#define LIGHT_CD_LAMP			0x20	/* a street/traffic lamp: Known_Lamps[LightIndex] */
#define LIGHT_CD_NARROW			0x40	/* a half-width streak */
/* ---- end of hand-written ---- */

#endif
