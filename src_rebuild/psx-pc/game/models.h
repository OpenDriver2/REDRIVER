/* models.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_MODELS_H
#define DR_GAME_MODELS_H

extern int num_models_in_pack;                                                  /* 0x97370 */
extern MODEL *gCarCleanModelPtr[4];                                             /* 0xA1AB0 */
extern MODEL *gCarDamModelPtr[4];                                               /* 0xA1AD0 */
extern MODEL *gCarLowModelPtr[4];                                               /* 0xA1AE0 */

void ProcessMDSLump(int *lumpFile);                                             /* 0x52434 */
void ProcessCarModelLump(int lumpPtr);                                          /* 0x527BC */
MODEL *GetCarModel(char *src, int keepPolyBlock, int keepPointNormals);         /* 0x52944 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* MODEL shape_flags and flags2, as REDRIVER2 engine/mdl.h */
enum ModelShapeFlags
{
	SHAPE_FLAG_LITPOLY			= 0x1,
	SHAPE_FLAG_BSPDATA			= 0x2,
	SHAPE_FLAG_ANIMOBJ			= 0x4,		/* NOTE: D1 only: an animated object (objanim.c sets it, DrawMapPSX collects these) */
	SHAPE_FLAG_TRANS			= 0x8,
	SHAPE_FLAG_NOCOLLIDE		= 0x10,
	SHAPE_FLAG_WATER			= 0x80,		/* model is water */
	SHAPE_FLAG_AMBIENT2			= 0x100,	/* ambient sound 2 associated */
	SHAPE_FLAG_AMBIENT1			= 0x200,	/* ambient sound 1 associated */
	SHAPE_FLAG_TILE				= 0x400,	/* treat as road */
	SHAPE_FLAG_SHADOW			= 0x800,
	SHAPE_FLAG_ALPHA			= 0x1000,	/* alpha tested object */
	SHAPE_FLAG_ROAD				= 0x2000,	/* section of road */
	SHAPE_FLAG_SPRITE			= 0x4000,
};

/* COLLISION_PACKET type, as REDRIVER2 engine/mdl.h; D1 tests 0 (box) and 1 (cylinder) */
#define COLLISION_BOX		0
#define COLLISION_CYLINDER	1
#define COLLISION_CONE		2
#define COLLISION_SPHERE	3
#define COLLISION_INDOORS	4

/* CELL_OBJECT pos.vx of a knocked down smashable, as REDRIVER2 debris.h */
#define OBJECT_SMASHED_MARK	0xFD46FEC0

enum ModelFlags2
{
	MODEL_FLAG_MEDIAN			= 0x20,
	MODEL_FLAG_JUNC				= 0x40,
	MODEL_FLAG_ALLEY			= 0x80,		/* alley tile */
	MODEL_FLAG_INDOORS			= 0x100,
	MODEL_FLAG_CHAIR			= 0x200,
	MODEL_FLAG_BARRIER			= 0x400,
	MODEL_FLAG_SMASHABLE		= 0x800,
	MODEL_FLAG_LAMP				= 0x1000,
	MODEL_FLAG_TREE				= 0x2000,
	MODEL_FLAG_GRASS			= 0x4000,
	MODEL_FLAG_PATH				= 0x8000,
};
/* ---- end of hand-written ---- */

#endif
