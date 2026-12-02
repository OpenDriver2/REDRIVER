/* roadbits.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_ROADBITS_H
#define DR_GAME_ROADBITS_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct ROUTE_DATA ROUTE_DATA;

struct ROUTE_DATA
{
  short type;
  short height;
  short objectAngle;
};
DR_SIZE(ROUTE_DATA, 6);
/* ---- end of IDB types ---- */

extern unsigned char lanes[9];                                                  /* 0x86710 */
extern unsigned char headings[4];                                               /* 0x967B4 */
extern char JunctionLightsChanged;                                              /* 0x97038 */
extern unsigned char JunctionLightsWE;                                          /* 0x97050 */
extern unsigned char JunctionLightsNS;                                          /* 0x97054 */
extern int JunctionLightsTimer;                                                 /* 0x97058 */
extern int *RoadMapInfoRegions[4];                                              /* 0x9D8F4 */
extern SURFACEINFO *SurfacePtrs[900];                                           /* 0x9D904 */
extern int RoadMapWidth;                                                        /* 0x9E714 */
extern int RoadMapHeight;                                                       /* 0x9E718 */
extern int RoadMapUnitXMid;                                                     /* 0x9E71C */
extern int RoadMapUnitZMid;                                                     /* 0x9E720 */
extern short *RoadMapDataRegions[4];                                            /* 0x9E724 */

int ROADS_GetDirectionOfTravel(int vx, int vz);                                 /* 0x20AE4 */
int ROADS_FindAdjacentRoad(int x, int z, char dir, ADJACENT_ROAD_INFO *info);   /* 0x20DB4 */
BOOL ROADS_InitRoadMapRegions(void);                                            /* 0x212F0 */
int ROADS_GetLaneBox(int road, char dir, int *box);                             /* 0x213C8 */
int ROADS_GetRoadOrJunction(int x, int z);                                      /* 0x21558 */
int ROADS_GetMapInfo(int x, int z);                                             /* 0x21690 */
char ROADS_GetRouteData(int x, int z, ROUTE_DATA *pRouteData);                  /* 0x217C8 */
int ROADS_GetNextJunction(int x, int z, char lane, CIV_ROUTE_DATA *pRouteData); /* 0x21820 */
void ROADS_InitTrafficLights(void);                                             /* 0x21BEC */
void ROADS_ControlTrafficLights(void);                                          /* 0x21C10 */
void ROADS_InitSurfaceLookup(void);                                             /* 0x21CA8 */
void ROADS_CalculateBends(void);                                                /* 0x21D54 */
void ROADS_InitOneWayRoads(void);                                               /* 0x21DE8 */
void ROADS_InitLaneLookup(void);                                                /* 0x21F5C */
/* ---- hand-written, kept by gen_headers.py ---- */
#define ROAD_NONE				(-32768)	/* ROADS_GetRoadOrJunction: no road or junction there */
#define ROAD_JUNCTION			0x4000		/* road map cell: a junction (low 14 bits: its index) */
#define ROAD_JUNCTION_MASK		0x3FFF
#define ROAD_NOT_ROAD			0xC000		/* road map cell: a junction or ROAD_NONE */
#define ROAD_ADJACENT_LIMIT		0x3C00		/* ROADS_FindAdjacentRoad: cells from here on (unsigned) are not roads */
#define ROAD_INFO_TYPE_MASK		0x3FF		/* road map info bits 16-25: the surface model type */
#define ROAD_INFO_HEADING_SHIFT	30			/* road map info bits 30-31: the heading (quarter turns) */
#define ROAD_INFO_TYPE_HDG_MASK	0xC3FF		/* road map info >> 16: the surface type and the heading */
#define JUNCTION_TRAFFIC_LIGHTS	1			/* JUNCTION.Type of a junction with traffic lights */
#define JFLAG_TRAFFIC_LIGHTS	4			/* CIV_ROUTE_DATA.flags: the junction ahead has traffic lights */
#define ISONEWAY_SPECIAL		0x80		/* ROAD.IsOneWay of a one-way road: 0x80 + the direction (0-3) of all its lanes; 0 for two-way roads */
/* ---- end of hand-written ---- */

#endif
