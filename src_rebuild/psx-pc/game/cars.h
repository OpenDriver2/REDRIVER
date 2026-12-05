/* cars.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_CARS_H
#define DR_GAME_CARS_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct CAR_POLY CAR_POLY;
typedef struct CAR_MODEL CAR_MODEL;
typedef struct plotCarGlobals plotCarGlobals;

struct CAR_POLY
{
  int vindices;
  int nindices;
  int clut_uv0;
  int tpage_uv1;
  int uv3_uv2;
  int originalindex;
};
DR_SIZE(CAR_POLY, 24);

struct CAR_MODEL
{
  int numFT3;
  CAR_POLY *pFT3;
  int numFT4;
  CAR_POLY *pFT4;
  int numGT3;
  CAR_POLY *pGT3;
  int numGT4;
  CAR_POLY *pGT4;
  int numGT3ref;
  CAR_POLY *pGT3ref;
  int numGT4ref;
  CAR_POLY *pGT4ref;
  int numF3;
  CAR_POLY *pF3;
  SVECTOR *vlist;
};
DR_SIZE(CAR_MODEL, 60);

struct plotCarGlobals
{
  unsigned char *primptr;
  int *ot;
  unsigned int intensity;
  unsigned short *pciv_clut;
  unsigned int ShineyTPageASL16;
  unsigned int ShineyClutASL16;
  unsigned char *damageLevel;
  unsigned char *shineyTable;
  int ghost;
};
DR_SIZE(plotCarGlobals, 36);
/* ---- end of IDB types ---- */

extern CAR_COSMETICS player_car_cosmetics[48];                                  /* 0x853D8 */
extern int transparent;                                                         /* 0x96978 */
extern int trayoffset;                                                          /* 0x96A3C */
extern int gDoSmoke;                                                            /* 0x96A44 */
extern SVECTOR carDisplayOffset;                                                /* 0x96A4C */
extern int shinyCarsOption;                                                     /* 0x96A88 */
extern DENTUVS *gTempCarUVPtr;                                                  /* 0x972F0 */
extern unsigned int savedSP;                                                    /* 0x973AC */
extern int whichCP;                                                             /* 0x973B0 */
extern char LeftLight;                                                          /* 0x97458 */
extern char RightLight;                                                         /* 0x97460 */
extern unsigned char carLightingNormals[512];                                   /* 0xAB454 */
extern int FrontWheelRotation[25];                                              /* 0xAB654 */
extern int BackWheelRotation[25];                                               /* 0xAB6C4 */
extern CAR_POLY carPolyBuffer[667];                                             /* 0xAB728 */
extern CAR_MODEL NewCarModel[4];                                                /* 0xAF5B0 */
extern DENTUVS gTempHDCarUVDump[25][150];                                       /* 0xAFA10 */
extern DENTUVS gTempLDCarUVDump[4][50];                                         /* 0xB6DBC */
extern unsigned short civ_clut[600];                                            /* 0xBE9FC */

void plotNewCarModel(CAR_MODEL *car, int ghost);                                /* 0x3A45C */
void DrawCar(int id, int slot);                                                 /* 0x3A698 */
void DrawCarObject(CAR_MODEL *car, IMATRIX *matrix, IVECTOR *pos);                /* 0x3B168 */
void DrawCarWheels(int id, IMATRIX *matrix, IVECTOR *pos, int zclip, int cosmeticsIndex);/* 0x3B208 */
void DrawWheelObject(MODEL *model, SVECTOR *verts, int transparent);            /* 0x3B748 */
void PlayerCarFX(CAR_DATA *cp, int id);                                         /* 0x3B994 */
void ComputeCarLightingLevels(int id, unsigned char *normal_out);               /* 0x3BA7C */
void buildNewCars(void);                                                        /* 0x3BBF8 */
void buildNewCarFromModel(CAR_MODEL *car, MODEL *model, int first, int paletted, int shiny);/* 0x3BDC8 */
int MangleWheelModels(void);                                                    /* 0x3C6CC */
void plotCarPolyFT3(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny);/* 0x3DF94 */
void plotCarPolyFT4(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny);/* 0x3E244 */
void InitCarCosmetics(void);                                                    /* 0x52620 */
/* ---- hand-written, kept by gen_headers.py ---- */
void SetDrawCarMatrix(int id);	/* [A] the draw matrix of DrawCar (psx-pc stage 3: DrawAllTheCars) */
void DrawMirrorCars(void);		/* [A] psx-pc: the cars of the rear view mirror (game/mirror.c) */
/* ---- end of hand-written ---- */

#endif
