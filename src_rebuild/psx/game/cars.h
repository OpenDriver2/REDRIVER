/* cars.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_CARS_H
#define DR_GAME_CARS_H

extern int model_draw_flag;                                                     /* 0x971C0 */

void plotNewCarModel(CAR_MODEL *car, int ghost);                                /* 0x3A45C */
void DrawCar(int id, int slot);                                                 /* 0x3A698 */
void DrawCarObject(CAR_MODEL *car, MATRIX *matrix, VECTOR *pos);                /* 0x3B168 */
void DrawCarWheels(int id, MATRIX *matrix, VECTOR *pos, int zclip, int cosmeticsIndex);/* 0x3B208 */
void DrawWheelObject(MODEL *model, SVECTOR *verts, int transparent);            /* 0x3B748 */
void PlayerCarFX(CAR_DATA *cp, int id);                                         /* 0x3B994 */
void ComputeCarLightingLevels(int id, unsigned char *normal_out);               /* 0x3BA7C */
void buildNewCars(void);                                                        /* 0x3BBF8 */
void buildNewCarFromModel(CAR_MODEL *car, MODEL *model, int first, int paletted, int shiny);/* 0x3BDC8 */
int MangleWheelModels(void);                                                    /* 0x3C6CC */
void plotCarPolyFT3(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny);/* 0x3DF94 */
void plotCarPolyFT4(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny);/* 0x3E244 */
void ResetPlayerDenting(void);                                                  /* 0x3EAE0 */
HUBCAP *ResetHubcaps(void);                                                     /* 0x3ED58 */
void InitCarCosmetics(void);                                                    /* 0x52620 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
