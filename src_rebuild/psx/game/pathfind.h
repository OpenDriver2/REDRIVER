/* pathfind.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_PATHFIND_H
#define DR_GAME_PATHFIND_H

extern int roadCostValues[64];                                                  /* 0x8BA0C */
extern int routeNeighborTable[8];                                               /* 0x8BB4C */
extern unsigned char closeCopCarCount;                                          /* 0x976DC */
extern ROUTE_SEARCH_NODE_PSX routeHeapSentinel;                                 /* 0x976E0 */
extern ROUTE_SEARCH_NODE_PSX routeHeapRootNode;                                 /* 0x976E4 */
extern int num_route_entries;                                                   /* 0x976E8 */
extern int num_nodes_to_copy;                                                   /* 0x976EC */
extern int routeHeapCount;                                                      /* 0x976F4 */
extern ROUTE_SEARCH_NODE_PSX routeSearchNodes[4096];                            /* 0xC039C */
extern unsigned char closeCopCarSlots[22];                                      /* 0xC439C */
extern ROUTE_SEARCH_NODE_PSX *routeHeap[502];                                   /* 0xC43B4 */
extern COP_ROUTE_ENTRY routeNodeScratch[8];                                     /* 0xC4B8C */

ROUTE_SEARCH_NODE_PSX *PopRouteNode(void);                                      /* 0x61B9C */
void CopyRun(int targetX, int targetZ);                                         /* 0x61C58 */
void GenerateOccupancyGrid(int targetX, int targetZ, COP *cop);                 /* 0x61EDC */
BOOL ExpandRouteNode(COP *cop, int dx, int dz);                                 /* 0x61F5C */
void AddOtherCarsToOccupancyGrid(COP *cop);                                     /* 0x62DB0 */
BOOL GetRouteAStar(COP *cop, int dx, int dz, int offset);                       /* 0x63114 */
void DisplayOccupancyGrid(void);                                                /* 0x635A8 */
/* ---- hand-written, kept by gen_headers.py ---- */

/* The cop route grid: ROUTE_GRID_SIZE x ROUTE_GRID_SIZE nodes centred on the target cell. */
#define ROUTE_GRID_SHIFT		6
#define ROUTE_GRID_HALF			(ROUTE_GRID_SIZE / 2)
#define ROUTE_GRID_CENTER		(ROUTE_GRID_HALF * ROUTE_GRID_SIZE + ROUTE_GRID_HALF)	/* 2080 */
#define ROUTE_MAX_SEARCH		28		/* GetRouteAStar needs |dx|, |dz| below this */

/* ROUTE_SEARCH_NODE_PSX values. */
#define ROUTE_NODE_UNREACHED	0xFFFF	/* cost of a node the search has not reached */
#define ROUTE_NODE_CLOSED		0xFF	/* heapIndex of a node taken off the open list */
#define ROUTE_NODE_ON_PATH		0xAB	/* heapIndex of a node on the built route */

/* roadInfo: road bits of the map cell (ROUTE_ROAD_INFO) | quarter-cell car occupancy. */
#define ROUTE_ROAD_INFO(v)		((((v) >> 25) & 0x1E) | ((v) & 1))
#define ROADINFO_ROAD_MASK		0x1E	/* any bit set: not plain road */
#define ROADINFO_BLOCKED		30		/* roadCostValues[30] is ROAD_COST_BLOCKED */
#define ROADINFO_CAR			0x20	/* a car covers part of the cell */
#define QUARTER_BIT(q)			(2 << (q))	/* the covered quarter: (z & 1) << 1 | (x & 1) */

/* roadCostValues */
#define ROAD_COST_BLOCKED		4096
#define ROUTE_VALUE_OCCUPIED	9		/* COP_ROUTE_ENTRY.value of a cell with a car */

/* ---- end of hand-written ---- */

#endif
