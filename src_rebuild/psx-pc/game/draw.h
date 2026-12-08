/* draw.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_DRAW_H
#define DR_GAME_DRAW_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct POLYFT4LIT POLYFT4LIT;
typedef struct MATRIX2 MATRIX2;

struct POLYFT4LIT
{
  unsigned char id;
  unsigned char texture_set;
  unsigned char texture_id;
  unsigned char spare;
  unsigned char v0;
  unsigned char v1;
  unsigned char v2;
  unsigned char v3;
  UV_INFO uv0;
  UV_INFO uv1;
  UV_INFO uv2;
  UV_INFO uv3;
  RGB color;
};
DR_SIZE(POLYFT4LIT, 20);

struct MATRIX2
{
  short m[3][3];
  short computed;
  char null[12];
};
DR_SIZE(MATRIX2, 32);
/* ---- end of IDB types ---- */

extern IMATRIX fixedMeshMatrix;                                                  /* 0x890BC */
extern int PolySizes[56];                                                       /* 0x89F1C */
extern CELL_OBJECT **groundDebrisPtr;                                           /* 0x9697C */
extern int alleycount;                                                          /* 0x96984 */
extern int gCarPalette;                                                         /* 0x96990 */
extern int treecount;                                                           /* 0x96998 */
extern int lvl5MeshColour0;                                                     /* 0x969A8 */
extern int lvl5MeshColour1;                                                     /* 0x969AC */
extern int lvl5MeshColour2;                                                     /* 0x969B0 */
extern int current_object_computed_value;                                       /* 0x9707C */
extern CELL_OBJECT **transparent_buffer;                                        /* 0x9719C */
extern int combointensity;                                                      /* 0x971A0 */
extern int FrAng;                                                               /* 0x971B4 */
extern unsigned char barrel_region_x;                                           /* 0x97310 */
extern unsigned char barrel_region_z;                                           /* 0x97318 */
extern int num_cars_drawn;                                                      /* 0x973B4 */
extern int gForceLowDetailCars;                                                 /* 0x973B8 */
extern int first_paletised_page;                                                /* 0x975CC */
extern int carDistanceBuffer[1];                                                /* 0x97848 */
extern int car_distance[25];                                                    /* 0x9784C */
extern IMATRIX frustrum_matrix;                                                  /* 0xA5E1C */
extern MATRIX2 CompoundMatrix[64];                                              /* 0xA5E3C */
extern CELL_OBJECT *anim_obj_buffer[20];                                        /* 0xA663C */
extern IMATRIX inv_matrixtable[64];                                              /* 0xA668C */
extern IMATRIX matrixtable[64];                                                  /* 0xA6E8C */
extern CELL_OBJECT *model_object_ptrs[256];                                     /* 0xA76AC */
extern IMATRIX face_camera;                                                      /* 0xAF9C0 */

void DrawAllTheCars(void);                                                      /* 0x14A8C */
BOOL addSubdivSpriteShadow(POLYFT4LIT *poly, SVECTOR *verts);                   /* 0x2BDB0 */
char *addSpriteShadow(POLYFT4LIT *poly, SVECTOR *verts);                        /* 0x2C29C */
void CopyBlocks32(void *dst, void *src, int size);                              /* 0x2C598 */
int FrustrumCheck(CELL_OBJECT *cop, int bounding_sphere);                       /* 0x2C5F0 */
void Spr_StoreSXYLoadVerts(void);                                               /* 0x2C688 */
void Spr_LoadVerts(void);                                                       /* 0x2C694 */
void Spr_GetTPageClut(void);                                                    /* 0x2C6B0 */
char *Asm_PlotSprite(MODEL *model, char *prim, unsigned int *ot, int yang);     /* 0x2C6DC */
void DrawMapPSX(void);                                                          /* 0x2C8FC */
void SetupDrawMap(void);                                                        /* 0x2D79C */
void SetupDrawMapPSX(int *cellx, int *cellz, int *ambient);                     /* 0x2D7C4 */
void InitFrustrumMatrix(void);                                                  /* 0x2DADC */
void SetFrustrumMatrix(void);                                                   /* 0x2DBB4 */
void Set_Inv_CameraMatrix(void);                                                /* 0x2DBEC */
void CalcObjectRotationMatrices(void);                                          /* 0x2DC24 */
void PlotMDL_less_than_128(MODEL *model);                                       /* 0x2DCAC */
void RenderModel(MODEL *model, IMATRIX *matrix, IVECTOR *pos, int zBias);         /* 0x2E230 */
int DrawEventModel(MODEL *model, IMATRIX *matrix, IVECTOR *pos);                  /* 0x2E6B8 */
void DrawShinyObjects(int count);                                               /* 0x2EB94 */
DB *DrawLevel5FixedMesh(void);                                                  /* 0x2F444 */
void TilePolyF3(void);                                                          /* 0x30380 */
void TilePolyF4(void);                                                          /* 0x303E8 */
void TilePolyFT3_Sub1(void);                                                    /* 0x30464 */
void Tile_GetPolyTPage(void);                                                   /* 0x30474 */
void TilePolyFT3(void);                                                         /* 0x30520 */
void TilePolyFT4(void);                                                         /* 0x3056C */
void Tile_MakeMesh_Sub1(void);                                                  /* 0x305D0 */
void TilePolyFT4_Sub1(void);                                                    /* 0x30718 */
void TilePolyFT3_Sub2(void);                                                    /* 0x307E8 */
char *DrawTile(CELL_OBJECT *cop, char *primptr, OTTYPE *ot);                    /* 0x307FC */
void Tile_GetTPageClut(void);                                                   /* 0x30BF0 */
void Tile_SubdivQuad(const unsigned int *table, int count);                     /* 0x30C20 */
char *DrawAllBuildings(CELL_OBJECT **list, int count, DB *db);                  /* 0x30ED0 */
void TilePolyFT4_Sub2(void);                                                    /* 0x30F60 */
void Tile_NullPoly(void);                                                       /* 0x31048 */
void Tile_StoreSXY(void);                                                       /* 0x31050 */
void Tile_StoreSXYNext(void);                                                   /* 0x31074 */
void Tile_SetLightMatrix(void);                                                 /* 0x310B8 */
void Tile_MakeMesh_Sub2(void);                                                  /* 0x3110C */
int Tile_Recip(int x);                                                          /* 0x31260 */
int Tile_ClipEdge(unsigned int pxy, unsigned int puv, unsigned int qxy, unsigned int quv, int dist);/* 0x312C4 */
void Tile_ClipPoly(unsigned int pxy, unsigned int puv, unsigned int qxy, unsigned int quv);/* 0x3134C */
void Tile_ClipQuad(int depth);                                                  /* 0x31550 */
void Tile_AddClippedFT3(OTTYPE *entry, int i0, int i1, int i2);                 /* 0x316C8 */
void Tile_AddClippedFT4(OTTYPE *entry, int i0, int i1, int i2, int i3);         /* 0x31734 */
char *decomp_asm(char *destBuffer, char *compressedData);                       /* 0x35B5C */
void DrawPOLYF3_1(void);                                                        /* 0x35BC8 */
void DrawPOLYF4_1(void);                                                        /* 0x35DA8 */
void DrawPOLYG3_1(void);                                                        /* 0x35FF4 */
void DrawPOLYG4_1(void);                                                        /* 0x36218 */
void DrawPOLYFT3_1(void);                                                       /* 0x36490 */
void DrawPOLYFT4_1(void);                                                       /* 0x36724 */
void DrawPOLYGT3_1(void);                                                       /* 0x36A18 */
void DrawPOLYGT4_1(void);                                                       /* 0x36CB4 */
void DrawPOLYF3_2(void);                                                        /* 0x36FB4 */
void DrawPOLYF4_2(void);                                                        /* 0x37274 */
void DrawPOLYG3_2(void);                                                        /* 0x374C0 */
void DrawPOLYG4_2(void);                                                        /* 0x3772C */
void DrawPOLYFT3_2(void);                                                       /* 0x37A04 */
void DrawPOLYFT4_2(void);                                                       /* 0x37C9C */
void DrawPOLYGT3_2(void);                                                       /* 0x37EF8 */
void DrawPOLYGT4_2(void);                                                       /* 0x3811C */
int DrawPOLYGT3_nolight(unsigned char intensity);                               /* 0x3837C */
int DrawPOLYGT4_nolight(unsigned char intensity);                               /* 0x3881C */
void SkipDrawPOLY(void);                                                        /* 0x38D9C */
void DrawPOLYGT3_CAR(void);                                                     /* 0x38DA4 */
void DrawPOLYGT4_CAR(void);                                                     /* 0x390C8 */
/* ---- hand-written, kept by gen_headers.py ---- */
void DrawMap(void);	/* [A] psx-pc: DrawMapPSX (0x2C8FC) replaced by the PC DrawMap (map.c 0x4f0a14) */
void DrawCellObject(CELL_OBJECT *cop);				/* [A] psx-pc: the PC map.c 0x4f02ab */
void DrawCellObjectCheckIfRoad(CELL_OBJECT *cop);	/* [A] psx-pc: the PC map.c 0x4f05d7 */
void DrawWater(void);								/* [A] psx-pc: the PC map.c 0x4f1429 */
void DrawTransparentObjects(void);					/* [A] psx-pc: the PC map.c 0x4f1484 */
void DrawMirrorMap(int view_angle);					/* [A] psx-pc: the world of the rear view mirror (game/mirror.c) */
void DrawRearViewMirror(void);						/* [A] psx-pc: game/mirror.c, the PC mirror.c 0x4f4480 */
int RearViewMirrorShown(void);						/* [A] psx-pc: game/mirror.c, the mirror is drawn this frame */
#define MIRROR_TIMER_X	10		/* [A] psx-pc: the timer with the mirror (mission.c DrawMission), the PC DisplayTimer */
#define MIRROR_TIMER_Y	424
int DrawMirrorModel(MODEL *model, IMATRIX *matrix, const IVECTOR *world, int far);	/* [A] psx-pc: a model of the rear view mirror */
extern void (*PolygonDrawFunction[56])(void);						/* 0x89FFC */
extern void (*modelPolyDrawFuncs[8])(void);							/* 0x8A1BC */
/* [A] psx-pc: the PC drawing of the world objects (draw.c, docs/psx_pc_render.md wave 2 B) */
typedef struct DRAW_POLY		/* a polygon the PSX builds itself, for DrawGlidePoly */
{
	int n;						/* 3 or 4 */
	int vi[4];					/* the vertex indices (BeginGlideModel's verts), in perimeter order */
	unsigned int rgb[4];		/* 0xBBGGRR: one ([0]), per vertex with gouraud; textured: [0] as combointensity */
	int gouraud;
	int textured;
	int tset;					/* textured: the texture set (texture_pages) */
	int tex;					/* textured: the texture of the set (texture_cluts) */
	unsigned short uv[4];		/* textured: the uvs (u low byte) */
} DRAW_POLY;
#define GLIDEPOLY_TWOSIDED	0x1
#define GLIDEPOLY_DECAL		0x2
#define GLIDEPOLY_BACKDROP	0x4
int BeginGlideModel(const IMATRIX *rot, int rot_in_view, int wx, int wy, int wz, int radius, SVECTOR *verts);	/* [A] */
void EndGlideModel(void);																						/* [A] */
void DrawGlidePoly(const DRAW_POLY *dp, int trans, int flags);													/* [A] */
int GlideAbrTrans(unsigned int tpage);																			/* [A] */
void SetModelDrawObject(const IMATRIX *obj, int wx, int wy, int wz);											/* [A] */
void SetModelDrawView(const IMATRIX *view, int wx, int wy, int wz);											/* [A] */
/* ---- end of hand-written ---- */

#endif
