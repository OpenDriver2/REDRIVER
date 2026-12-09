/* debris.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_DEBRIS_H
#define DR_GAME_DEBRIS_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct RGB16 RGB16;
typedef struct BVECTOR BVECTOR;
typedef struct SMOKE SMOKE;
typedef struct DEBRIS DEBRIS;
typedef struct LEAF LEAF;
typedef struct TRI_POINT TRI_POINT;
typedef struct TRI_POINT_LONG TRI_POINT_LONG;
typedef struct RAIN_TYPE RAIN_TYPE;
typedef struct LAMP_STREAK LAMP_STREAK;
typedef struct FLAREREC FLAREREC;
typedef struct BIRD BIRD;

struct RGB16
{
  short r;
  short g;
  short b;
  short pad;
};
DR_SIZE(RGB16, 8);

struct BVECTOR
{
  char vx;
  char vy;
  char vz;
  char pad;
};
DR_SIZE(BVECTOR, 4);

struct SMOKE
{
  IVECTOR position;
  IVECTOR drift;
  SVECTOR drift_change;
  IVECTOR final_tail_pos;
  short start_w;
  short final_w;
  short transparency;
  short t_step;
  int step;
  char life;
  char halflife;
  int flags;
  short num;
};
DR_SIZE(SMOKE, 80);

struct DEBRIS
{
  IVECTOR position;
  SVECTOR direction;
  unsigned short life;
  unsigned short flags;
  unsigned short num;
  unsigned short pos;
  RGB rgb;
  char step;
  char type;
};
DR_SIZE(DEBRIS, 40);

struct LEAF
{
  IVECTOR position;
  SVECTOR direction;
  unsigned short life;
  unsigned short flags;
  unsigned short num;
  unsigned short pos;
  RGB rgb;
  char step;
  char type;
  short sin_index1;
  short sin_index2;
  char sin_addition1;
  char sin_addition2;
};
DR_SIZE(LEAF, 44);

struct TRI_POINT
{
  BVECTOR v0;
  BVECTOR v1;
  BVECTOR v2;
};
DR_SIZE(TRI_POINT, 12);

struct TRI_POINT_LONG
{
  VECTOR_NOPAD v0;
  VECTOR_NOPAD v1;
  VECTOR_NOPAD v2;
};
DR_SIZE(TRI_POINT_LONG, 36);

struct RAIN_TYPE
{
  VECTOR_NOPAD position;
  SVECTOR oldposition;
};
DR_SIZE(RAIN_TYPE, 20);

struct LAMP_STREAK
{
  SXYPAIR light_trails[4];
  int id;
  short clock;
  char set;
};
DR_SIZE(LAMP_STREAK, 24);

struct FLAREREC
{
  RGB16 transparency;
  char size;
  short gapmod;
};
DR_SIZE(FLAREREC, 12);

struct BIRD
{
  IVECTOR position;
  SVECTOR direction;
  short life;
  short step;
};
DR_SIZE(BIRD, 28);
/* ---- end of IDB types ---- */

extern IVECTOR dummy;                                                            /* 0x8909C */
extern char PoolPrimData[16];                                                   /* 0x8A73C */
extern TRI_POINT *debris_rot_table[5];                                          /* 0x8A75C */
extern CVECTOR debris_colour[16];                                               /* 0x8A770 */
extern TRI_POINT_LONG debris1_vert;                                             /* 0x8A7B0 */
extern TRI_POINT_LONG debris2_vert;                                             /* 0x8A7D4 */
extern TRI_POINT_LONG leaf_vert;                                                /* 0x8A7F8 */
extern TRI_POINT_LONG litter_vert;                                              /* 0x8A81C */
extern TRI_POINT_LONG debris3_vert;                                             /* 0x8A840 */
extern TRI_POINT_LONG *debris_data[5];                                          /* 0x8A864 */
extern FLAREREC flare_info[8];                                                  /* 0x8A878 */
extern unsigned char xpos1[8];                                                  /* 0x8A8D8 */
extern int gNight;                                                              /* 0x96850 */
extern unsigned char gRainCount;                                                /* 0x96AA8 */
extern unsigned char gSnowCount;                                                /* 0x96AA9 */
extern int variable_weather;                                                    /* 0x96AB0 */
extern int SmokeCnt;                                                            /* 0x96AB8 */
extern int gDoLeaves;                                                           /* 0x96AC0 */
extern CVECTOR streetLightColour;                                               /* 0x96C04 */
extern CVECTOR streetLightColourDim;                                            /* 0x96C08 */
extern int SinTabIndex1;                                                        /* 0x96C14 */
extern int SinTabIndex2;                                                        /* 0x96C18 */
extern int SinTabIndex3;                                                        /* 0x96C1C */
extern int WindMagnitude;                                                       /* 0x96C20 */
extern SVECTOR sun_position;                                                    /* 0x96C24 */
extern SVECTOR moon_position;                                                   /* 0x96C2C */
extern RECT16 lensflare_source;                                                 /* 0x96C34 */
extern int weather_level;                                                       /* 0x96C3C */
extern int texture_is_icon;                                                     /* 0x96CD0 */
extern int SinX;                                                                /* 0x973F0 */
extern int CosX;                                                                /* 0x973F4 */
extern int rain_rand;                                                           /* 0x973FC */
extern int carLightPitchAbs;                                                    /* 0x97404 */
extern int carLightAngleAbs;                                                    /* 0x97408 */
extern int next_debris;                                                         /* 0x97414 */
extern int numBirds;                                                            /* 0x97420 */
extern int gNextRainDrop;                                                       /* 0x97428 */
extern int next_smoke;                                                          /* 0x9742C */
extern int next_leaf;                                                           /* 0x97430 */
extern int carLightPitch;                                                       /* 0x97434 */
extern int carLightAngle;                                                       /* 0x97438 */
extern int CarLightFadeBack;                                                    /* 0x97440 */
extern int next_debris_unused;                                                  /* 0x97444 */
extern int StreakCount1;                                                        /* 0x97448 */
extern SVECTOR debris_rotvec;                                                   /* 0x9744C */
extern int LightIndex;                                                          /* 0x97464 */
extern int CarLightFadeFront;                                                   /* 0x97468 */
extern SVECTOR leaf_rotvec;                                                     /* 0x9746C */
extern int NoRainIndoors;                                                       /* 0x97474 */
extern int LightSortCorrect;                                                    /* 0x97480 */
extern int main_cop_light_pos;                                                  /* 0x97488 */
extern CELL_OBJECT *ground_debris[16];                                          /* 0xA5DCC */
extern short lensflare_buffer[160];                                             /* 0xB722C */
extern TEXTURE_DETAILS ok;                                                      /* 0xB736C */
extern TEXTURE_DETAILS playcam;                                                 /* 0xB737C */
extern LAMP_STREAK Known_Lamps[21];                                             /* 0xB738C */
extern LEAF leaf[50];                                                           /* 0xB7584 */
extern BIRD birds[4];                                                           /* 0xB7E1C */
extern TEXTURE_DETAILS restart;                                                 /* 0xB7EA8 */
extern TEXTURE_DETAILS movecampos;                                              /* 0xB7EB8 */
extern unsigned short leaf_alloc[50];                                           /* 0xB7EC8 */
extern TEXTURE_DETAILS choosecar;                                               /* 0xB7F2C */
extern short gRainAlloc[180];                                                   /* 0xB8028 */
extern TEXTURE_DETAILS frameadv;                                                /* 0xB81B8 */
extern RAIN_TYPE gRain[180];                                                    /* 0xB81C8 */
extern TEXTURE_DETAILS incar;                                                   /* 0xB8FD8 */
extern IMATRIX norot;                                                            /* 0xB8FE8 */
extern IMATRIX debris_mat;                                                       /* 0xB9008 */
extern TEXTURE_DETAILS clock;                                                   /* 0xB9028 */
extern TEXTURE_DETAILS autocam;                                                 /* 0xB9038 */
extern short debris_alloc[60];                                                  /* 0xB9048 */
extern TEXTURE_DETAILS editcam;                                                 /* 0xB90C0 */
extern TEXTURE_DETAILS litter_texture;                                          /* 0xB90D0 */
extern TEXTURE_DETAILS drop_texture;                                            /* 0xB90F0 */
extern TEXTURE_DETAILS lensflare_texture;                                       /* 0xB9110 */
extern TEXTURE_DETAILS head1_texture;                                           /* 0xB9120 */
extern TEXTURE_DETAILS flare_texture;                                           /* 0xB9130 */
extern TEXTURE_DETAILS digit_texture;                                           /* 0xB9140 */
extern TEXTURE_DETAILS jeans_texture;                                           /* 0xB9150 */
extern TEXTURE_DETAILS light_texture;                                           /* 0xB9170 */
extern TEXTURE_DETAILS debrisTextureInfo;                                       /* 0xB9180 */
extern TEXTURE_DETAILS forearm1_texture;                                        /* 0xB91A0 */
extern TEXTURE_DETAILS smoke_texture;                                           /* 0xB91B0 */
extern TEXTURE_DETAILS light_pool_texture;                                      /* 0xB91E0 */
extern TEXTURE_DETAILS sea_texture;                                             /* 0xB9200 */
extern TEXTURE_DETAILS cop_texture;                                             /* 0xB9210 */
extern TEXTURE_DETAILS chest1_texture;                                          /* 0xB9220 */
extern TEXTURE_DETAILS lightref_texture;                                        /* 0xB9230 */
extern TEXTURE_DETAILS sun_texture;                                             /* 0xB9240 */
extern TEXTURE_DETAILS arm1_texture;                                            /* 0xB9250 */
extern TEXTURE_DETAILS debris_texture;                                          /* 0xB9260 */
extern TEXTURE_DETAILS collon_texture;                                          /* 0xB9280 */
extern TEXTURE_DETAILS pause;                                                   /* 0xB9290 */
extern SMOKE smoke[80];                                                         /* 0xB92A0 */
extern TEXTURE_DETAILS lenschan;                                                /* 0xBABA0 */
extern TEXTURE_DETAILS delcam;                                                  /* 0xBABB0 */
extern DEBRIS debris[60];                                                       /* 0xBABC0 */
extern TEXTURE_DETAILS fixedcam;                                                /* 0xBB520 */
extern unsigned short smoke_alloc[80];                                          /* 0xBB530 */
extern TRI_POINT debris_rot1[32];                                               /* 0xBB5D0 */
extern TRI_POINT debris_rot2[32];                                               /* 0xBB750 */
extern TRI_POINT debris_rot3[32];                                               /* 0xBB8D0 */
extern TEXTURE_DETAILS save2card;                                               /* 0xBBA50 */
extern TEXTURE_DETAILS playpause;                                               /* 0xBBA60 */
extern TEXTURE_DETAILS addcam;                                                  /* 0xBBA70 */
extern IMATRIX leaf_mat;                                                         /* 0xBBA80 */
extern TRI_POINT leaf_rot[32];                                                  /* 0xBBAA0 */
extern TEXTURE_DETAILS chasecar;                                                /* 0xBBC20 */
extern TRI_POINT litter_rot[32];                                                /* 0xBBC30 */
extern TEXTURE_DETAILS movecam;                                                 /* 0xBBDB0 */
extern TEXTURE_DETAILS lookcar;                                                 /* 0xBBDC0 */
extern int NewLamp[21];                                                         /* 0xBBDD0 */
extern TEXTURE_DETAILS bird_texture1;                                           /* 0xBBE24 */
extern TEXTURE_DETAILS bird_texture2;                                           /* 0xBBE34 */

int PlacePoolForCar(int id, CVECTOR *col, int front);                           /* 0x40BAC */
int AddWater(int id, short height, int lastSplash);                             /* 0x412D4 */
int CreateBirds(IVECTOR *position, int count);                                   /* 0x4157C */
void DisplayBirds(void);                                                        /* 0x41690 */
int AddLeaf(IVECTOR *position, int numLeaves, int type);                         /* 0x41AC4 */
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
char *ShowLight1(IVECTOR *position, CVECTOR *colour, short size, TEXTURE_DETAILS *texture);/* 0x4428C */
int ShowLight(IVECTOR *position, CVECTOR *colour, short size, TEXTURE_DETAILS *texture);/* 0x4449C */
char *ShowGroundLight(IVECTOR *position, CVECTOR *colour, short size);           /* 0x451A8 */
void RoundShadow(IVECTOR *position, CVECTOR *colour, short size);                /* 0x45460 */
char *ShowFlare(IVECTOR *position, CVECTOR *colour, short size, int rotation);   /* 0x45718 */
void DisplayWater(SMOKE *smoke);                                                /* 0x45A04 */
void DisplaySpark(SMOKE *spark);                                                /* 0x45CEC */
void GetSmokeDrift(IVECTOR *Wind);                                               /* 0x466D4 */
void DrawLensFlare(void);                                                       /* 0x46E44 */
void Setup_Debris(IVECTOR *ipos, IVECTOR *ispeed, int num_debris, int type);      /* 0x47824 */
void Setup_Smoke(IVECTOR *ipos, int start_w, int end_w, int SmokeType, int WheelSpeed, IVECTOR *Drift, int Exhaust);/* 0x47A90 */
void Setup_Sparks(IVECTOR *ipos, IVECTOR *ispeed, int num_sparks, char SparkType);/* 0x47FA4 */
void DisplayDebris(DEBRIS *debris, char type);                                  /* 0x481C8 */
void HandleDebris(void);                                                        /* 0x48660 */
void DisplaySmoke(SMOKE *smoke);                                                /* 0x48E88 */
void add_haze(int top_col, int bot_col, short ot_pos);                          /* 0x493CC */
void DoWeather(void);                                                           /* 0x49DB8 */
/* ---- hand-written, kept by gen_headers.py ---- */
void AddCellStreetLamp(CELL_OBJECT *cop, int y, int range, int r, int g, int b, int small);	/* [A] psx-pc: the lamp of a lamp post (objanim.c) */
void PcSmoke_AddTyre(IVECTOR *ipos, int grass);	/* [A] psx-pc: the front wheel tyre smoke */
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

/* [A] psx-pc: the integer GTE work of the drawing code without the step's GTE state (debris.c) */
void FxMatrixRotate(const IMATRIX *m, IVECTOR *pos);
void FxApplyInvCamera(IVECTOR *v);
void FxRotTrans(const IMATRIX *m, int tx, int ty, int tz, const SVECTOR *v, IVECTOR *out, SVECTOR *sout);
void FxMulMatrix0(const IMATRIX *m0, const IMATRIX *m1, IMATRIX *m2);
/* [A] psx-pc: the PC effects list (debris.c): emptied each frame, drawn at the end of HandleDebris */
void StartOfEffectsFrame(void);
void DisplayEffects(void);
/* ---- end of hand-written ---- */

#endif
