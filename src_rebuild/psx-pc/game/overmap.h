/* overmap.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_OVERMAP_H
#define DR_GAME_OVERMAP_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct OVERMAP OVERMAP;

struct OVERMAP
{
  int x_offset;
  int y_offset;
  int width;
  int height;
  unsigned char toptile;
  unsigned char dummy;
  int scale;
};
DR_SIZE(OVERMAP, 24);
/* ---- end of IDB types ---- */

extern IVECTOR map_translate;                                                    /* 0x10C84 */
extern int carTpages[8][8];                                                     /* 0x8ABAC */
extern OVERMAP overlaidmaps[8];                                                 /* 0x8B080 */
extern SXYPAIR MapSegmentPos[16];                                               /* 0x8B140 */
extern short fullscreen_map_angles[8];                                          /* 0x8B268 */
extern int ptab[16];                                                            /* 0x8B278 */
extern int ptab2[12];                                                           /* 0x8B2B8 */
extern unsigned char map_blip_grey[4];                                          /* 0x96D1C */
extern int x_map;                                                               /* 0x96D24 */
extern int y_map;                                                               /* 0x96D28 */
extern int w_map;                                                               /* 0x96D2C */
extern int h_map;                                                               /* 0x96D30 */
extern unsigned char tile_size;                                                 /* 0x96D34 */
extern int flashtimer;                                                          /* 0x96D54 */
extern int mapTileSize;                                                         /* 0x96D5C */
extern int map_dot_flash;                                                       /* 0x975B0 */
extern int old_x_mod;                                                           /* 0x975D0 */
extern int old_y_mod;                                                           /* 0x975D4 */
extern int tilehnum;                                                            /* 0x975D8 */
extern char *MapBitMaps;                                                        /* 0x975F8 */
extern char MapBuffer[520];                                                     /* 0xBE790 */
extern unsigned char maptile[4][4];                                             /* 0xBEEAC */

void WorldToOverheadMapPositions(IVECTOR *pGlobalPosition, IVECTOR *pOverheadMapPosition, int count, char inputRelative, int outputRelative);/* 0x539C8 */
void ProcessOverlayLump(char *lump_ptr, int lump_size);                         /* 0x54140 */
void InitOverheadMap(void);                                                     /* 0x541C8 */
void DrawOverheadMap(void);                                                     /* 0x5474C */
void DrawCopIndicators(void);                                                   /* 0x55820 */
void DrawSightCone(COP_SIGHT_DATA *pCopSightData, IVECTOR *pPosition, int direction);/* 0x55A20 */
void LoadMapTile(int tpage, int x, int y);                                      /* 0x56278 */
void SetMapPos(void);                                                           /* 0x563CC */
void draw_box(void);                                                            /* 0x564A4 */
void ProcessPalletLump(char *lump_ptr, int lump_size);                          /* 0x56610 */
void load_civ_palettes(RECT16 *clutRect);                                       /* 0x5674C */
void DrawBlip(IVECTOR *position, int count, char *colour, unsigned char size, char flash, short tpageFlags);/* 0x5717C */
void DrawTargetBlip(IVECTOR *positions, int count, char *colour, unsigned char size, char flash, unsigned short tpageFlags);/* 0x573AC */
void DrawFullscreenBlip(char *colour, IVECTOR *position);                        /* 0x5813C */
void WorldToFullscreenMap(IVECTOR *position);                                    /* 0x58278 */
void DrawFullscreenPlayerArrow(IVECTOR *player, IVECTOR *target);                 /* 0x5847C */
BOOL DrawBigCompass(IVECTOR *root);                                              /* 0x585D8 */
int Long2DDistance(IVECTOR *pPoint1, IVECTOR *pPoint2);                           /* 0x67EE0 */
/* ---- hand-written, kept by gen_headers.py ---- */
void MakeFullscreenMapImage(void);	/* [A] psx-pc: the full screen map in the image slots of tset.c (DrawFullscreenMap) */
void WorldToOverheadMapPositionsF(IVECTOR *pGlobalPosition, float *xy, int count, char inputRelative, int outputRelative);	/* [A] psx-pc: on the HUD space, between the whole pixels */
/* [A] psx-pc: the overhead map where the PC has it, on its 640 x 480 HUD (D2_SetHud; the PC
   DisplayOverlays, DisplayOverheadMap): the centre, half the size, HUD pixels a world unit */
#define HUD_MAP_X		540
#define HUD_MAP_Y		380
#define HUD_MAP_HALF	64
#define HUD_MAP_UNIT	1500		/* a map unit of the PC: a pixel of its map */
#define HUD_MAP_SCALE	(0.0022216798f * 640.0f / HUD_MAP_UNIT)
/* ---- end of hand-written ---- */

#endif
