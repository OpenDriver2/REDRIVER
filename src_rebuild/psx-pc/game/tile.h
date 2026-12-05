/* tile.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_TILE_H
#define DR_GAME_TILE_H

extern unsigned int tiles_quad_indices[4];                                      /* 0x86F20 */
extern unsigned int mesh_vertex_order_x4[5];                                    /* 0x89030 */
extern unsigned int mesh_vertex_order_x1[2];                                    /* 0x89044 */
extern unsigned int mesh_quad_indices_x1[4];                                    /* 0x8904C */
extern unsigned int mesh_quad_indices_x4[16];                                   /* 0x8905C */
extern DVECTOR *mesh_screen_ptr;                                                /* 0x96938 */
extern DVECTOR *mesh_screen_ptr_alias;                                          /* 0x9693C */
extern unsigned char *mesh_uv_ptr;                                              /* 0x96940 */
extern short *mesh_depth_ptr;                                                   /* 0x96944 */
extern DVECTOR *mesh_clip_xy_ptr;                                               /* 0x96948 */
extern unsigned char *mesh_clip_uv_ptr;                                         /* 0x9694C */
extern unsigned int *mesh_clip_colour_ptr;                                      /* 0x96950 */
extern unsigned int mesh_clut;                                                  /* 0x97130 */
extern unsigned int mesh_tpage;                                                 /* 0x97134 */
extern int LowDetailColour;                                                     /* 0x97138 */
extern unsigned short *Low2HighDetailTable;                                     /* 0x9713C */
extern unsigned short *Low2LowerDetailTable;                                    /* 0x97140 */
extern char *SubDivisionArrays;                                                 /* 0x9714C */
extern int LowDetailColour2;                                                    /* 0x97150 */
extern unsigned int *mesh_prim_link;                                            /* 0x97154 */
extern int mesh_clip_count;                                                     /* 0x97158 */
extern MVERTEX mesh_vertices[25];                                               /* 0xA1B00 */
extern unsigned int mesh_clipped_verts[12];                                     /* 0xA1BC8 */

void Tiles_StoreSXYLoadVerts(void);                                             /* 0x2686C */
void Tiles_LoadVerts(void);                                                     /* 0x26878 */
void Tiles_StoreSXYLast(void);                                                  /* 0x26894 */
void Tiles_StoreSXYNext(void);                                                  /* 0x268B8 */
void Tiles_LoadVertsNext(void);                                                 /* 0x268D8 */
void Tiles_DrawFlatModelFT4(SVECTOR *verts, unsigned char *poly, char *prim);   /* 0x268FC */
char *Tiles_DrawFlatModel(MODEL *model, char *prim, int scratch_offset);        /* 0x269D4 */
void Tiles_LoadPolyUV(void);                                                    /* 0x26B94 */
void Tiles_LoadPolyTPage(void);                                                 /* 0x26BA4 */
void Tiles_GetTPageClut(void);                                                  /* 0x26BB8 */
char *Tiles_WritePolyFT4(void);                                                 /* 0x26BE8 */
char *Tiles_WritePolyF4(void);                                                  /* 0x26C18 */
char *TilesPolyMode5(void);                                                     /* 0x26C38 */
char *TilesPolyMode2(void);                                                     /* 0x26DD0 */
char *TilesPolyMode4(void);                                                     /* 0x26E54 */
char *TilesPolyMode1(void);                                                     /* 0x26F28 */
char *TilesPolyMode3(void);                                                     /* 0x26F38 */
char *TilesPolyMode0(void);                                                     /* 0x26F48 */
char *Tile1x1(MODEL *model, char *prim);                                        /* 0x26FF0 */
char *TileNxN(MODEL *model, char *prim);                                        /* 0x27098 */
void DrawTILES(int count);                                                      /* 0x270D4 */
void MakeMeshF4x1(unsigned int vertex_indices, SVECTOR *verts);                 /* 0x27620 */
void MakeMeshFT4x1(unsigned int vertex_indices, unsigned int uv01, unsigned int uv23, SVECTOR *verts);/* 0x277D4 */
void MakeMeshFT4x4(unsigned int vertex_indices, unsigned int uv01, unsigned int uv23, SVECTOR *verts);/* 0x27A4C */
void DrawMeshFT4(unsigned int texture_id, unsigned int colour, int num_quads, unsigned int *prim_link);/* 0x27E08 */
void DrawMeshF4(unsigned int colour, int num_quads, unsigned int *prim_link);   /* 0x28340 */
void PlotBuildingModel(MODEL *model, int distance);                             /* 0x287A4 */
void ClipMeshEdge(int index_a, int index_b);                                    /* 0x28AF8 */
void DrawClippedMeshPoly(unsigned int *prim_link);                              /* 0x28FA4 */
void MakeMeshFT4x4Quad(unsigned int vertex_indices, unsigned int uv01, unsigned int uv23, SVECTOR *verts);/* 0x29448 */
void ProcessSubDivisionLump(char *lump_ptr);                                    /* 0x298B0 */
void ProcessLowDetailTable(unsigned short *lump_ptr);                           /* 0x298BC */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
