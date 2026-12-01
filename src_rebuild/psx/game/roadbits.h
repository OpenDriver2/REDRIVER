/* roadbits.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_ROADBITS_H
#define DR_GAME_ROADBITS_H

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
/* ---- end of hand-written ---- */

#endif
