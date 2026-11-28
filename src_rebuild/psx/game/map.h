/* map.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_MAP_H
#define DR_GAME_MAP_H

void SetupDrawMap(void);                                                        /* 0x2D79C */
void ProcessMapLump(char *lump_ptr);                                            /* 0x2DFEC */
int DrawEventModel(MODEL *model, MATRIX *matrix, VECTOR *pos);                  /* 0x2E6B8 */
void DrawShinyObjects(int count);                                               /* 0x2EB94 */
DB *DrawLevel5FixedMesh(void);                                                  /* 0x2F444 */
int CheckRegionAhead(void);                                                     /* 0x30198 */
int UnpackRegion(int region_to_unpack, int target_barrel_region);               /* 0x34638 */
int NewProcessRoadMapLump(int *roadMapInfo, char *lumpFile);                    /* 0x39450 */
void ProcessRoadsLump(char *lumpFile);                                          /* 0x394E0 */
int ProcessJunctionsLump(char *lumpFile);                                       /* 0x39570 */
void ProcessSurfaceLump(char *lumpFile);                                        /* 0x395B0 */
int ProcessRoadBoundsLump(char *lumpFile);                                      /* 0x395D8 */
int ProcessJuncBoundsLump(char *lumpFile);                                      /* 0x39668 */
MODEL *FindModelPtrWithName(char *name);                                        /* 0x396A8 */
void InitCellData(void);                                                        /* 0x39748 */
int newPositionVisible(VECTOR *pos, char *pvs, int ccx, int ccz);               /* 0x397F4 */
int PositionVisible(VECTOR *pos);                                               /* 0x398B0 */
int CheckUnpackNewRegions(void);                                                /* 0x39978 */
void ControlMap(void);                                                          /* 0x39D94 */
void InitMap(void);                                                             /* 0x3A068 */
void GetVisSetAtPosition(VECTOR *pos, char *pvs, int *ccx, int *ccz);           /* 0x3A100 */
void GetPVSRegionCell(int source_region, int region, int cell, char *output);   /* 0x3A270 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
