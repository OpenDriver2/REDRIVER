/* map.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_MAP_H
#define DR_GAME_MAP_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct AREA_LOAD_INFO AREA_LOAD_INFO;
typedef struct JENTRY JENTRY;
typedef struct JUNCTION JUNCTION;
typedef struct ROAD ROAD;
typedef struct ROADBOUNDS ROADBOUNDS;

struct AREA_LOAD_INFO
{
  int xoffset;
  int zoffset;
};
DR_SIZE(AREA_LOAD_INFO, 8);

struct JENTRY
{
  short FromJunction;
  short ViaRoad;
  short JunctionFlags;
  short ExtraInfo;
};
DR_SIZE(JENTRY, 8);

struct JUNCTION
{
  short ID;
  char Type;
  char JWH;
  short LightTimer;
  char LightsNS;
  char LightsWE;
  JENTRY JunctionEntry[4];
  short x;
  short z;
};
DR_SIZE(JUNCTION, 44);

struct ROAD
{
  short ID;
  short JunctionA;
  short JunctionB;
  char NumLanes;
  char LaneDirs;
  short Length;
  char Flags;
  char IsOneWay;
  short x;
  short z;
};
DR_SIZE(ROAD, 16);

struct ROADBOUNDS
{
  int x1;
  int y1;
  int x2;
  int y2;
  char dir;
  char pad[3];
};
DR_SIZE(ROADBOUNDS, 20);
/* ---- end of IDB types ---- */

extern int NumRoads;                                                            /* 0x967A8 */
extern int NumJunctions;                                                        /* 0x967AC */
extern int cells_across;                                                        /* 0x96A24 */
extern int cells_down;                                                          /* 0x96A28 */
extern int cell_size;                                                           /* 0x96A2C */
extern XYPAIR *JunctionPositions;                                               /* 0x9703C */
extern JUNCTION *Junctions;                                                     /* 0x97040 */
extern ROAD *Roads;                                                             /* 0x97044 */
extern char *OrigSurfaceData;                                                   /* 0x97048 */
extern ROADBOUNDS *RoadBounds;                                                  /* 0x9704C */
extern char *cell_header;                                                       /* 0x9708C */
extern CELL_DATA *cells;                                                        /* 0x970D4 */
extern unsigned short *cell_ptrs;                                               /* 0x970E0 */
extern char *cell_objects;                                                      /* 0x97108 */
extern int LoadedArea;                                                          /* 0x972C0 */
extern int current_cell_x;                                                      /* 0x972FC */
extern int current_cell_z;                                                      /* 0x97300 */
extern int num_regions;                                                         /* 0x97304 */
extern int region_x;                                                            /* 0x9730C */
extern int region_z;                                                            /* 0x97314 */
extern int current_barrel_region_zcell;                                         /* 0x9731C */
extern int current_barrel_region_xcell;                                         /* 0x97320 */
extern int old_region;                                                          /* 0x97324 */
extern unsigned char target_barrel_region;                                      /* 0x97328 */
extern int current_region;                                                      /* 0x9732C */
extern int region_size;                                                         /* 0x9733C */
extern int initarea;                                                            /* 0x97344 */
extern int num_cell_data;                                                       /* 0x97348 */
extern int num_straddlers;                                                      /* 0x97350 */
extern int view_dist;                                                           /* 0x9735C */
extern int pvs_square;                                                          /* 0x97364 */
extern int units_down_halved;                                                   /* 0x97368 */
extern int cells_down_halved;                                                   /* 0x9736C */
extern int regions_down;                                                        /* 0x97374 */
extern int road_region_size;                                                    /* 0x9737C */
extern int num_cell_objects;                                                    /* 0x97384 */
extern int cells_across_halved;                                                 /* 0x97394 */
extern int units_across_halved;                                                 /* 0x97398 */
extern int pvs_square_sq;                                                       /* 0x973A8 */
extern unsigned int RoadMapRegions[4];                                          /* 0x9E734 */
extern int regions_unpacked[4];                                                 /* 0xA8024 */
extern char CurrentPVS[7996];                                                   /* 0xA80C4 */
extern char *PVS_Buffers[4];                                                    /* 0xAA7E8 */

void ProcessMapLump(char *lump_ptr);                                            /* 0x2DFEC */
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
int newPositionVisible(IVECTOR *pos, char *pvs, int ccx, int ccz);               /* 0x397F4 */
int PositionVisible(IVECTOR *pos);                                               /* 0x398B0 */
int CheckUnpackNewRegions(void);                                                /* 0x39978 */
void ControlMap(void);                                                          /* 0x39D94 */
void InitMap(void);                                                             /* 0x3A068 */
void GetVisSetAtPosition(IVECTOR *pos, char *pvs, int *ccx, int *ccz);           /* 0x3A100 */
void GetPVSRegionCell(int source_region, int region, int cell, char *output);   /* 0x3A270 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
