/* pathfind.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_PATHFIND_H
#define DR_GAME_PATHFIND_H

unsigned short *PopRouteNode(void);                                             /* 0x61B9C */
int CopyRun(int targetX, int targetZ);                                          /* 0x61C58 */
void GenerateOccupancyGrid(int targetX, int targetZ, COP *cop);                 /* 0x61EDC */
BOOL ExpandRouteNode(COP *cop, int dx, int dz);                                 /* 0x61F5C */
void AddOtherCarsToOccupancyGrid(COP *cop);                                     /* 0x62DB0 */
BOOL GetRouteAStar(COP *cop, int dx, int dz, int offset);                       /* 0x63114 */
void DisplayOccupancyGrid(void);                                                /* 0x635A8 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
