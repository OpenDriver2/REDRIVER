/* sky.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_SKY_H
#define DR_GAME_SKY_H

extern unsigned int HorizonLookup[13];                                          /* 0x8AA58 */
extern unsigned char HorizonTextures[48];                                       /* 0x8AA8C */
extern unsigned int sky_dome_textures[4][4];                                    /* 0x8AABC */
extern int skycolour;                                                           /* 0x97090 */
extern int skyblue;                                                             /* 0x974DC */
extern RECT16 skyclutpos;                                                       /* 0x974E0 */
extern int gDrawLowerSky;                                                       /* 0x974E8 */
extern int skynum;                                                              /* 0x974EC */
extern int skyred;                                                              /* 0x974F0 */
extern int skygreen;                                                            /* 0x974F4 */
extern unsigned short skytpage;                                                 /* 0x974F8 */
extern MODEL *modelpointers[804];                                               /* 0xA0E20 */
extern TEXTURE_DETAILS sky_texture;                                             /* 0xBDCE8 */
extern unsigned short skyclut[16];                                              /* 0xBDD20 */
extern UV skytexuv[16];                                                         /* 0xBDE40 */

void DisplaySun(DVECTOR *pos, CVECTOR *col, int size, int flare_col);           /* 0x473F0 */
void LoadSky(void);                                                             /* 0x4ED34 */
void calc_sky_brightness(void);                                                 /* 0x4F200 */
void PlotSkyPoly(int skytexnum);                                                /* 0x4F34C */
int PlotLowerSky(MODEL *model, int horizontaboffset);                           /* 0x4F7C8 */
void PlotHorizonMDL(MODEL *model, int texture_offset);                          /* 0x4FBA0 */
void DrawSkyDome(void);                                                         /* 0x50024 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
