/* draw.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_DRAW_H
#define DR_GAME_DRAW_H

extern int current_object_computed_value;                                       /* 0x9707C */
extern CELL_DATA *cells;                                                        /* 0x970D4 */
extern unsigned short *cell_ptrs;                                               /* 0x970E0 */
extern char *cell_objects;                                                      /* 0x97108 */
extern unsigned int mesh_clut;                                                  /* 0x97130 */
extern unsigned int mesh_tpage;                                                 /* 0x97134 */
extern int building_far_dist;                                                   /* 0x97144 */
extern int building_near_dist;                                                  /* 0x97148 */
extern unsigned int *mesh_prim_link;                                            /* 0x97154 */
extern int mesh_clip_count;                                                     /* 0x97158 */
extern unsigned int *tile_overflow_buffer;                                      /* 0x9715C */
extern CELL_OBJECT **transparent_buffer;                                        /* 0x9719C */
extern int combointensity;                                                      /* 0x971A0 */
extern DENTUVS *gTempCarUVPtr;                                                  /* 0x972F0 */
extern unsigned char barrel_region_x;                                           /* 0x97310 */
extern unsigned char barrel_region_z;                                           /* 0x97318 */
extern int target_barrel_region;                                                /* 0x97328 */
extern int region_size;                                                         /* 0x9733C */
extern int pvs_square;                                                          /* 0x97364 */
extern int units_down_halved;                                                   /* 0x97368 */
extern int units_across_halved;                                                 /* 0x97398 */
extern int num_cars_drawn;                                                      /* 0x973B4 */
extern int gForceLowDetailCars;                                                 /* 0x973B8 */
extern int first_paletised_page;                                                /* 0x975CC */
extern int carDistanceBuffer[1];                                                /* 0x97848 */
extern int car_distance[25];                                                    /* 0x9784C */
extern MVERTEX mesh_vertices[25];                                               /* 0xA1B00 */
extern unsigned int mesh_clipped_verts[12];                                     /* 0xA1BC8 */
extern CELL_OBJECT groundDebrisEnd;                                             /* 0xA5E0C */
extern MATRIX frustrum_matrix;                                                  /* 0xA5E1C */
extern MATRIX2 CompoundMatrix[64];                                              /* 0xA5E3C */
extern CELL_OBJECT *anim_obj_buffer[20];                                        /* 0xA663C */
extern MATRIX matrixtable[64];                                                  /* 0xA6E8C */
extern CELL_OBJECT *model_object_ptrs[256];                                     /* 0xA76AC */
extern char CurrentPVS[7996];                                                   /* 0xA80C4 */
extern MATRIX face_camera;                                                      /* 0xAF9C0 */
extern MATRIX inv_camera_matrix;                                                /* 0xBBE84 */

void DrawAllTheCars(void);                                                      /* 0x14A8C */
void Bld_StoreSXYLoadVerts(void);                                               /* 0x2686C */
void Bld_LoadVerts(void);                                                       /* 0x26878 */
void Bld_StoreSXYLast(void);                                                    /* 0x26894 */
void Bld_StoreSXYNext(void);                                                    /* 0x268B8 */
void Bld_LoadVertsNext(void);                                                   /* 0x268D8 */
void Bld_DrawFlatModelFT4(SVECTOR *verts, unsigned char *poly, char *prim);     /* 0x268FC */
char *Bld_DrawFlatModel(MODEL *model, char *prim, int scratch_offset);          /* 0x269D4 */
void Bld_LoadPolyUV(void);                                                      /* 0x26B94 */
void Bld_LoadPolyTPage(void);                                                   /* 0x26BA4 */
void Bld_GetTPageClut(void);                                                    /* 0x26BB8 */
char *Bld_WritePolyFT4(void);                                                   /* 0x26BE8 */
char *Bld_WritePolyF4(void);                                                    /* 0x26C18 */
char *BldPolyMode5(void);                                                       /* 0x26C38 */
char *BldPolyMode2(void);                                                       /* 0x26DD0 */
char *BldPolyMode4(void);                                                       /* 0x26E54 */
char *BldPolyMode1(void);                                                       /* 0x26F28 */
char *BldPolyMode3(void);                                                       /* 0x26F38 */
char *BldPolyMode0(void);                                                       /* 0x26F48 */
char *Bld_DrawModelModesA(MODEL *model, char *prim);                            /* 0x26FF0 */
char *Bld_DrawModelModesB(MODEL *model, char *prim);                            /* 0x27098 */
void DrawAllBuildings(int count);                                               /* 0x270D4 */
void MakeMeshF4x1(unsigned int vertex_indices, SVECTOR *verts);                 /* 0x27620 */
void MakeMeshFT4x1(unsigned int vertex_indices, unsigned int uv01, unsigned int uv23, SVECTOR *verts);/* 0x277D4 */
void MakeMeshFT4x4(unsigned int vertex_indices, unsigned int uv01, unsigned int uv23, SVECTOR *verts);/* 0x27A4C */
void DrawMeshFT4(unsigned int texture_id, unsigned int colour, int num_quads, unsigned int *prim_link);/* 0x27E08 */
void DrawMeshF4(unsigned int colour, int num_quads, unsigned int *prim_link);   /* 0x28340 */
void PlotBuildingModel(MODEL *model, int distance);                             /* 0x287A4 */
void ClipMeshEdge(int index_a, int index_b);                                    /* 0x28AF8 */
void DrawClippedMeshPoly(unsigned int *prim_link);                              /* 0x28FA4 */
void MakeMeshFT4x4Quad(unsigned int vertex_indices, unsigned int uv01, unsigned int uv23, SVECTOR *verts);/* 0x29448 */
BOOL addSubdivSpriteShadow(POLYFT4LIT *poly, SVECTOR *verts);                   /* 0x2BDB0 */
char *addSpriteShadow(POLYFT4LIT *poly, SVECTOR *verts);                        /* 0x2C29C */
void CopyBlocks32(void *dst, void *src, int size);                              /* 0x2C598 */
int FrustrumCheck(CELL_OBJECT *cop, int bounding_sphere);                       /* 0x2C5F0 */
void Spr_StoreSXYLoadVerts(void);                                               /* 0x2C688 */
void Spr_LoadVerts(void);                                                       /* 0x2C694 */
void Spr_GetTPageClut(void);                                                    /* 0x2C6B0 */
char *Asm_PlotSprite(MODEL *model, char *prim, unsigned int *ot, int yang);     /* 0x2C6DC */
void DrawMapPSX(void);                                                          /* 0x2C8FC */
void SetupDrawMapPSX(int *cellx, int *cellz, int *ambient);                     /* 0x2D7C4 */
void InitFrustrumMatrix(void);                                                  /* 0x2DADC */
void SetFrustrumMatrix(void);                                                   /* 0x2DBB4 */
void Set_Inv_CameraMatrix(void);                                                /* 0x2DBEC */
BOOL CalcObjectRotationMatrices(void);                                          /* 0x2DC24 */
void PlotMDL_less_than_128(MODEL *model);                                       /* 0x2DCAC */
void RenderModel(MODEL *model, MATRIX *matrix, VECTOR *pos, int zBias);         /* 0x2E230 */
void TilePolyF3(void);                                                          /* 0x30380 */
void TilePolyF4(void);                                                          /* 0x303E8 */
void TilePolyFT3_Sub1(void);                                                    /* 0x30464 */
int Tile_GetPolyTPage(int tileIndex, char *polyData);                           /* 0x30474 */
void TilePolyFT3(void);                                                         /* 0x30520 */
void TilePolyFT4(void);                                                         /* 0x3056C */
void Tile_MakeMesh_Sub1(void);                                                  /* 0x305D0 */
void TilePolyFT4_Sub1(void);                                                    /* 0x30718 */
void TilePolyFT3_Sub2(void);                                                    /* 0x307E8 */
void DrawTile(CELL_OBJECT *cop, char *primptr, unsigned int *ot);               /* 0x307FC */
void Tile_GetTPageClut(void);                                                   /* 0x30BF0 */
unsigned int *Tile_SubdivQuad(void);                                            /* 0x30C20 */
void TilePolyFT4_Sub2(void);                                                    /* 0x30F60 */
void Tile_StoreSXY(void);                                                       /* 0x31050 */
void Tile_StoreSXYNext(int _$A0);                                               /* 0x31074 */
void Tile_SetLightMatrix(int lightReg0, int lightReg1, int lightReg2, int *lightMatrix);/* 0x310B8 */
void Tile_MakeMesh_Sub2(void);                                                  /* 0x3110C */
void Tile_Recip(void);                                                          /* 0x31260 */
int Tile_ClipEdge(void);                                                        /* 0x312C4 */
int Tile_ClipPoly(void);                                                        /* 0x3134C */
int Tile_ClipQuad(void);                                                        /* 0x31550 */
int *Tile_AddClippedFT3(void);                                                  /* 0x316C8 */
int *Tile_AddClippedFT4(void);                                                  /* 0x31734 */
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
/* ---- end of hand-written ---- */

#endif
