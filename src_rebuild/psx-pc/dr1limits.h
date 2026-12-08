#ifndef DR1LIMITS_H
#define DR1LIMITS_H

/* Driver 1 PSX engine limits, grounded in the IDB data sizes (the DR_SIZE checks in
   dr_types.h and the array definitions in the game files). Populate this
   file only with engine limits; per-function tuning lives in its own module.
   Names mirror ReDriver2's dr2limits.h where a D2 counterpart exists. */

#define MAX_CARS				26	/* car_data[26]: 0 player, 1-22 traffic, 23 mission car (ghost/chase), 24-25 special */
#define MAX_ACTIVE_CARS			25	/* active_car_list[25] */
#define MAX_CIV_CARS			22	/* traffic AI cars, ids 1-22; the num_civilian_ai_cars cap */
#define MAX_CIV_CARS_MISSION	24	/* the traffic cap while a mission is recorded or replayed */
#define MAX_CIV_AI_DATA		25	/* civilian_ai_data[25]: one CIV_STATE per car id 1-25 (InitialiseAI clears 0x98950..0x99120) */
#define NUM_DAMAGE_ZONES		6	/* CAR_DATA.damage[6], SAVED_*_POS_PSX.damage[6] */
#define MAX_COPS				4	/* cop_data[4] */
#define MAX_ROADBLOCK_CARS		13	/* ROADBLOCK.AI_Slot[13] */
#define MAX_PING_POINTS			120	/* road_ping_points / path_ping_points / cutout_offsets */

/* cop routes (pathfind.c) */
#define MAX_COP_ROUTE_ENTRIES	64	/* COP.route_entries[64] */
#define ROUTE_GRID_SIZE			64	/* routeSearchNodes is a 64x64 grid */
#define ROUTE_GRID_NODES		(ROUTE_GRID_SIZE * ROUTE_GRID_SIZE)
#define ROUTE_HEAP_SIZE			502	/* routeHeap[502]: slot 0 the root, 1-501 the open list */
#define ROUTE_SCRATCH_ENTRIES	8	/* routeNodeScratch[8]: the kept part of the old route */

/* replays (replays.c, director.c) */
#define MAX_REPLAY_CAMERAS		60	/* PlaybackCamera[60] */
#define MAX_REPLAY_ICONS		24	/* GreyIcons[24]: replay_icons[23] */

#define MISSION_CAR_ID			23	/* car_data[23]: the mission special car (CarHitByPlayer chase check, recording ghost, Scare_NearMiss) */
#define CAMERA_CAR_ID			25	/* car_data[25]: the camera's collision box (CheckScenaryCollisions, CarBuildingCollision) */

#define MAX_JUNCTION_ENTRIES	4	/* JUNCTION.JunctionEntry[4] */
#define ANGLE_CIRCLE			4096	/* the 4096-unit angle circle of rcossin_tbl */

#define MAP_CELL_SIZE			1500	/* the road-map cell in world units (D2: MAP_CELL_SIZE 2048) */
#define MAP_HALF_CELL			(MAP_CELL_SIZE / 2)	/* 750: the cell centre offset */
#define MAP_REGION_CELLS		60	/* the road map is a 60x60 cell grid per region */
#define MAP_REGIONS				4	/* RoadMapRegions[4]: the road map regions kept around the player */
#define MAX_SURFACE_TYPES		900	/* SurfacePtrs[900]: the surface model types of the road map info */
#define NUM_CITIES				4		/* gNumCitiesOpen: Miami, San Francisco, Los Angeles, New York */
#define CELL_SIZE				3000	/* the cell of the cell-object map (ProcessMapLump: the PSX cellsize) */

#define MAX_TPAGES				128	/* texture_pages[128], texture_cluts[128][32]: the texture sets */

/* civ_clut[600]: the car palette cluts, built by ProcessCarModelLump */
#define CIV_CLUT_PER_PAGE		300	/* civ_clut entries per paletted texture page (first_paletised_page on) */
#define CIV_CLUT_PER_TEXTURE	10	/* civ_clut entries per texture: two per palette 2..6 */

/* pedestrians (pedest.c, motion_c.c) */
#define MAX_PEDESTRIANS			20	/* pedestrians[20], pedestrian_list[20] */
#define MAX_COLLISION_BOXES		12	/* collision_box[12] / collision_car_ptr[12]: 2 for the player car, up to 7 for traffic */
#define MAX_MOTION_CAPTURES		8	/* MotionCaptureData[8], motionLumpFlags[8] */
#define PED_PART_TABLE_SIZE		15	/* ped_part_tables_N[15]: 14 parts and a NULL end */

/* traffic lights (ROADS_InitTrafficLights / ROADS_ControlTrafficLights / CheckRedLights) */
#define TRAFFIC_LIGHT_PHASES	4	/* the phases cycle 1..4 */
#define LIGHT_LONG_PERIOD		300	/* JunctionLightsTimer for the red/amber phases */
#define LIGHT_SHORT_PERIOD		100
#define RED_LIGHT_GRACE_TIMER	295	/* the first 5 frames of red are forgiven (JunctionLightsTimer < 295) */

/* debris, smoke, leaves, birds, lamps, rain (debris.c) */
#define MAX_DEBRIS				60	/* debris[60], debris_alloc[60] */
#define MAX_SMOKE				80	/* smoke[80], smoke_alloc[80] */
#define MAX_LEAVES				50	/* leaf[50], leaf_alloc[50] */
#define MAX_BIRDS				4	/* birds[4] */
#define MAX_LAMP_STREAKS		20	/* Known_Lamps[21] / NewLamp[21]: the loops use 20 */
#define MAX_RAIN_DROPS			180	/* gRain[180], gRainAlloc[180] */
#define MAX_GROUND_DEBRIS		16	/* ground_debris[16] */
#define MAX_DAMAGED_OBJECTS		8	/* damaged_object[8] */
#define DEBRIS_ROT_STEPS		32	/* debris_rot1..3/leaf_rot/litter_rot[32]: precomputed spin frames */
#define NUM_DEBRIS_SHAPES		5	/* debris_rot_table[5], debris_data[5] */
#define NUM_FLARES				8	/* flare_info[8] */

/* tyre tracks and car shadows (shadow.c) */
#define MAX_TYRE_TRACKS			64	/* track_buffer[4][64]: a ring of quads per wheel */
#define NUM_TRACK_WHEELS		4	/* 2 rear wheels of the player, 2 of the tracked civilian car */
#define MAX_SHADOW_CARS			25	/* shadowPolys[2][25]: one shadow quad per car per draw buffer */

#endif // DR1LIMITS_H
