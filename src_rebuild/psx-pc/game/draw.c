#include "driver.h"
/* IDA folder: GAME\DRAW.C, addresses 0x14A8C-0x395CC.
   Driver 1 PSX - the map draw: cell culling, the frustum and camera matrices, and the
   sorting of the visible cell objects to the building, tile, sprite and motel draws.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   SetupDrawMap, DrawEventModel, DrawShinyObjects and DrawLevel5FixedMesh were tagged MAP.C in
   the IDB, but lie inside this object; their IDB folder is now DRAW.C.
   NOTE: the MSVC division guards (_break 6/7) of the IDA output are omitted. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
// [A] psx-pc: #include "../stubs.h" - not in psx-pc (the PsyCross host build only)

/* Data owned by this file: the IDB types and initial values, in address order. */
// NOTE: the area where the asm DrawAllBuildings saves $ra and $s0-$s7 (IDB: tileDrawFunc,
// dword_89498..dword_894B4); not used by the C DrawAllBuildings, kept as unused words.
static int draw_unused_89494[9];	/* 0x89494 */
// NOTE: [A] psx-pc: the polygon handler tables PolygonDrawFunction (0x89FFC), the unread one at
// 0x8A0DC and modelPolyDrawFuncs (0x8A1BC) are not here: the PSX model polygon handlers are not
// in psx-pc (the PC drawing draws the models).
IMATRIX fixedMeshMatrix = { { { 4096 }, { 0, 4096 }, { 0, 0, 4096 } } };	/* 0x890BC */
/* 0x89F1C */
int PolySizes[56] =
{
	8, 12, 16, 24, 20, 20, 28, 32, 8, 12, 16, 16, 0, 0, 0, 0, 12, 12, 12, 16, 20, 20, 24, 24, 0, 0,
	0, 0, 0, 0, 0, 0, 8, 12, 16, 24, 20, 20, 28, 32, 0, 0, 0, 0, 0, 0, 0, 0, 12, 12, 12, 16, 20, 20,
	24, 24,
};
CELL_OBJECT **groundDebrisPtr = (CELL_OBJECT **)&ground_debris;	/* 0x9697C */
int alleycount;	/* 0x96984 */
// NOTE: guess - nothing reads the words at 0x96988, 0x9698C, 0x96994 and 0x9699C; they lie
// between this file's small data, the owner file is not known.
static int draw_unused_96988 = 0;	/* 0x96988 */
static int draw_unused_9698C = 0;	/* 0x9698C */
int gCarPalette;	/* 0x96990 */
static int draw_unused_96994 = 255;	/* 0x96994 */
int treecount;	/* 0x96998 */
static int draw_unused_9699C = 0x1F800038;	/* 0x9699C */
int lvl5MeshColour0 = 7640224;	/* 0x969A8 */
int lvl5MeshColour1 = 6321286;	/* 0x969AC */
int lvl5MeshColour2 = 3159092;	/* 0x969B0 */
int current_object_computed_value;	/* 0x9707C */
CELL_OBJECT **transparent_buffer;	/* 0x9719C */
int combointensity;	/* 0x971A0 */
int FrAng;	/* 0x971B4 */
unsigned char barrel_region_x;	/* 0x97310 */
unsigned char barrel_region_z;	/* 0x97318 */
int num_cars_drawn;	/* 0x973B4 */
int gForceLowDetailCars;	/* 0x973B8 */
int first_paletised_page;	/* 0x975CC */
// NOTE: the word before car_distance: the original's sort in DrawAllTheCars reads
// car_distance[j - 1] through it; not read by the C.
int carDistanceBuffer[1];	/* 0x97848 */
int car_distance[MAX_CIV_AI_DATA];	/* 0x9784C */
IMATRIX frustrum_matrix;	/* 0xA5E1C */
MATRIX2 CompoundMatrix[64];	/* 0xA5E3C */
CELL_OBJECT *anim_obj_buffer[20];	/* 0xA663C */
IMATRIX inv_matrixtable[64];	/* 0xA668C */
IMATRIX matrixtable[64];	/* 0xA6E8C */
CELL_OBJECT *model_object_ptrs[256];	/* 0xA76AC */
IMATRIX face_camera;	/* 0xAF9C0 */

/* [A] psx-pc: the GTE state the PSX drawing code of this file keeps between its functions. It is
   the drawing's own (rule 5): the integer parts are the helpers below, the PC drawing takes the
   float camera (testmath.c). The step's GTE (ISetRotMatrix, MulMatrix0, ... in asmmath.c) is not
   touched. */
static IMATRIX draw_light_matrix;	/* the light matrix of SetFrustrumMatrix (FrustrumCheck) */

/* [A] psx-pc: the world position of the model RenderModelWorld / DrawEventModelWorld draw (NULL:
   RenderModel / DrawEventModel take the caller's view-space pos as the translation) */
static const IVECTOR *draw_model_world;

// [A]
// NOTE: [A] psx-pc: the GTE MVMVA of the drawing with an integer matrix m (light or colour
// matrix): the input IR registers are shorts (as MTC2 / gte_ldsv load them), mac the 32-bit
// MAC1..3 (>> 12), ir the IR1..3 limited to shorts (lm = 0). Any may be NULL.
static void Draw_MulVec(const IMATRIX *m, int x, int y, int z, int *mac, int *ir)
{
	int v[3];
	int i;
	int r;

	/* NOTE: [A] psx-pc: the inputs are not cut to shorts: the PC draw distance (DrawMap)
	   reaches past 32767 from the camera; within the PSX window they fit, the same result */
	v[0] = x;
	v[1] = y;
	v[2] = z;

	for (i = 0; i < 3; i++)
	{
		r = (int)(((long long)m->m[i][0] * v[0] + (long long)m->m[i][1] * v[1] + (long long)m->m[i][2] * v[2]) >> 12);

		if (mac)
			mac[i] = r;

		if (ir)
			ir[i] = r > 0x7FFF ? 0x7FFF : r < -0x8000 ? -0x8000 : r;
	}
}

// [A]
// NOTE: [A] psx-pc: MulMatrix0 of the drawing: m2 = m0 * m1 with the same rounding and limits as
// the step's MulMatrix0 (asmmath.c), which would also load the step's GTE rotation.
static void Draw_MulMatrix0(const IMATRIX *m0, const IMATRIX *m1, IMATRIX *m2)
{
	short r[3][3];
	int i;
	int j;
	int v;

	for (j = 0; j < 3; j++)
	{
		for (i = 0; i < 3; i++)
		{
			v = (int)(((long long)m0->m[i][0] * m1->m[0][j] + (long long)m0->m[i][1] * m1->m[1][j]
				+ (long long)m0->m[i][2] * m1->m[2][j]) >> 12);
			r[i][j] = v > 0x7FFF ? 0x7FFF : v < -0x8000 ? -0x8000 : (short)v;
		}
	}

	memcpy(m2->m, r, sizeof(r));
}

// [0x2C598] [D]
// Copies size bytes in 32-byte blocks (at least one block).
void CopyBlocks32(void *dst, void *src, int size)
{
	int *d;
	int *s;

	d = (int *)dst;
	s = (int *)src;

	do
	{
		d[0] = s[0];
		d[1] = s[1];
		d[2] = s[2];
		d[3] = s[3];
		d[4] = s[4];
		d[5] = s[5];
		d[6] = s[6];
		d[7] = s[7];

		d += 8;
		s += 8;
		size -= 32;
	}
	while (size > 0);
}

// [0x2C5F0] [D] [A]
// The object's position relative to the camera (in the GTE far colour, SetCameraVector)
// through the frustum planes (the light matrix, SetFrustrumMatrix): -1 outside, 0 inside.
/* NOTE: $t3..$t5 after FrustrumCheck: cop->pos - camera, read by Asm_PlotSprite (2ce2c) */
static IVECTOR frustrum_delta;

// NOTE: [A] psx-pc: the far colour is camera_position (SetCameraVector), the light matrix the
// copy SetFrustrumMatrix keeps (draw_light_matrix); gte_llir / gte_stlvnl are Draw_MulVec (MAC).
int FrustrumCheck(CELL_OBJECT *cop, int bounding_sphere)
{
	SVECTOR local;
	int result[3];
	int limit;

	frustrum_delta.vx = cop->pos.vx - camera_position.vx;
	frustrum_delta.vy = cop->pos.vy - camera_position.vy;
	frustrum_delta.vz = cop->pos.vz - camera_position.vz;
	local.vx = frustrum_delta.vx >> 1;
	local.vy = frustrum_delta.vy >> 1;
	local.vz = frustrum_delta.vz >> 1;

	Draw_MulVec(&draw_light_matrix, local.vx, local.vy, local.vz, result, NULL);

	limit = frustrum_matrix.t[0] - (bounding_sphere >> 1);

	if (result[0] >= limit && result[1] >= limit && result[2] >= limit)
		return 0;

	return -1;
#if 0
	IVECTOR camera;
	SVECTOR local;
	IVECTOR result;
	int limit;

	gte_stfc(&camera);

	frustrum_delta.vx = cop->pos.vx - camera.vx;
	frustrum_delta.vy = cop->pos.vy - camera.vy;
	frustrum_delta.vz = cop->pos.vz - camera.vz;
	local.vx = frustrum_delta.vx >> 1;
	local.vy = frustrum_delta.vy >> 1;
	local.vz = frustrum_delta.vz >> 1;

	gte_ldsv(&local);
	gte_llir();
	gte_stlvnl(&result);

	limit = frustrum_matrix.t[0] - (bounding_sphere >> 1);

	if (result.vx >= limit && result.vy >= limit && result.vz >= limit)
		return 0;

	return -1;
#endif
}

/* [A] psx-pc: DrawMap is the PC's (map.c DrawMap 0x4f0a14) on the PSX content:
   - the float camera of the frame (BuildWorldMatrix), the PC frustum (SetupFrustrum) and the
     ambient light of the PSX night / rain are made first (DrawMap is the first draw of every
     caller: RenderGame, the motel, the frontend);
   - the view arc of the PC (mirror.c CalculateNormalViewArc: 31 x 31 cells, per row the first
     cell and the number of cells) is made in code every frame (CalculateViewArc): the cells
     within far_clip (15000 - 45000, [render] drawDistance, F1 / F2) in front of the camera (the
     PSX view planes of DrawMapPSX) and the cells of the PSX window;
   - one walk of the arc as the PC does, row by row; the draw type of each object from the PSX
     shape flags: water into water_objects (DrawWater), SHAPE_FLAG_TRANS (the PSX shiny objects)
     into trans_objects (DrawTransparentObjects), the rest drawn at once by
     DrawCellObjectCheckIfRoad (DrawObjectOS* of Engine/3dfx/object.c on the PSX models);
   - the PVS of the PSX covers its 19 x 19 window; the cells past it are visible;
   - a cell outside the PSX window is drawn only from a loaded region (the PSX keeps 2 x 2).
   The game state DrawMapPSX writes is kept as on the PSX: for the cells of the PSX window (the
   19 x 19 window with its corners clipped, the view planes, the PVS), which the walk meets in the
   PSX order (rows, then columns, both ascending), the objects get cop->pad, ground_debris,
   treecount, alleycount, anim_obj_buffer with its limits (DrawAnimatingObject calls rand(), after
   the walk), tile_overflow_buffer (cell_list_buffer) and the barrel globals as the PSX leaves them
   (MapPsxObject, SetPsxBarrelEnd). Whether an object is drawn this frame is a mark of the
   drawing's own (map_draw_mark: the PC's cop->computed, the PSX cop->pad is the step's). */
#include "pc_types.h"
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "game/testmath.h"
#include "D3DGlide/glide_ptrs.h"

/* NOTE: [A] psx-pc: game/asmmath.h declares the PC float math only where pc_types.h came before it */
void MatrixRotate(VECTOR4 *v);

#define MAP_CELL_HALF_DIAG		2122	/* half the diagonal of a cell */
#define MAP_ARC_HALF			15		/* the PC view arc: 31 x 31 cells */
#define MAP_ARC_SIZE			(MAP_ARC_HALF * 2 + 1)
#define MAP_PSX_HALF			9		/* the PSX window: 19 x 19 cells */
#define MAP_PSX_TILES_SCRATCH	128		/* scratchpad.plot.tiles: the PSX tile list before tile_overflow_buffer */
#define MAP_PSX_ANIM_SPRITES	20		/* anim_obj_buffer: the sprites' limit */
#define MAP_PSX_ANIM_MODELS		11		/* anim_obj_buffer: the other models' limit */
#define MAP_MAX_MARKS			32768	/* the cell objects of the 4 regions and the straddlers */
#define MAX_DRAWN_OBJECTS		1024	/* the PC lists (map.c) */
#define SPRITE_SHADOW_FAR		10000	/* DrawMapPSX: no sprite shadow further (view z) */
#define SPRITE_SHADOW_SUBDIV	2000	/* nearer: the subdivided shadow */
#define PSX_COLOUR_ONE			128.0f	/* 1.0 of a PSX vertex colour */
#define DAY_AMBIENT_LIGHT		0.5f	/* the PSX building colours by day: 0x40 .. 0x80 */

static short map_view_arc[2 + MAP_ARC_SIZE * 2];	/* the PC arc_view format */
static int map_draw_mark[MAP_MAX_MARKS];			/* the frame + 1 an object was drawn */

/* the PC lists of the objects drawn after the walk (map.c) */
static CELL_OBJECT *water_objects[MAX_DRAWN_OBJECTS];
static CELL_OBJECT *trans_objects[MAX_DRAWN_OBJECTS];
static int water_count;
static int trans_count;

/* [A] psx-pc: the rear view mirror (DrawMirrorMap): drawing only, and the camera cell of the
   frame's DrawMap, whose PSX PVS it takes */
static int map_mirror;
static int map_main_mark;		/* [A] the drawing mark of the frame's DrawMap (DrawMirrorMap's lamps) */
static int map_main_camx;
static int map_main_camz;

/* the PSX window's own state (DrawMapPSX) */
static int map_psx_tiles;
static int map_anim_objs;
static CELL_OBJECT **map_anim_ptr;

// [A]
// 1 if the PSX window of DrawMapPSX holds the cell dx, dz from the camera cell: 19 x 19 cells, the
// first and last 4 rows clipped by 4 .. 1 cells.
static int InPsxWindow(int dx, int dz)
{
	int clip;

	if (dx < -MAP_PSX_HALF || dx > MAP_PSX_HALF || dz < -MAP_PSX_HALF || dz > MAP_PSX_HALF)
		return 0;

	clip = (dz < 0 ? -dz : dz) - 5;

	if (clip < 0)
		clip = 0;

	return (dx < 0 ? -dx : dx) <= MAP_PSX_HALF - clip;
}

// [A]
// The view planes of DrawMapPSX (right, left, back) at the cell dx, dz from the camera cell.
static int InPsxPlanes(int dx, int dz, const int *planes)
{
	return dx * planes[0] + dz * planes[1] - 8144 < 0 && dx * planes[2] + dz * planes[3] + 8144 > 0
		&& dx * planes[4] + dz * planes[5] + 6144 > 0;
}

// [A]
// The PC view arc (mirror.c CalculateNormalViewArc / PackViewArc) for this frame: arc[0] the
// first row, arc[1] the number of rows, then per row the first cell (-1 none) and the number of
// cells. A cell is in it when its centre is within far_clip and a half cell diagonal and it is
// in front of the camera (the PSX view planes), or when it is in the PSX window (window 1). camx /
// camz: the camera cell.
static void CalculateViewArc(short *arc, int camx, int camz, const int *planes, int window)
{
	int limit;
	int ccx, ccz;
	int dx, dz;
	int row;
	int first, last;

	limit = ((int)far_clip + MAP_CELL_HALF_DIAG) / 100;
	limit *= limit;

	arc[0] = -1;
	arc[1] = 0;

	for (row = 0; row < MAP_ARC_SIZE; row++)
	{
		dz = row - MAP_ARC_HALF;
		first = -1;
		last = -1;

		for (dx = -MAP_ARC_HALF; dx <= MAP_ARC_HALF; dx++)
		{
			if (!InPsxPlanes(dx, dz, planes))
				continue;

			if (!window || !InPsxWindow(dx, dz))
			{
				// the distance of the cell centre, in hundreds
				ccx = ((camx + dx) * CELL_SIZE + CELL_SIZE / 2 - units_across_halved - camera_position.vx) / 100;
				ccz = ((camz + dz) * CELL_SIZE + CELL_SIZE / 2 - units_down_halved - camera_position.vz) / 100;

				if (ccx * ccx + ccz * ccz > limit)
					continue;
			}

			if (first == -1)
				first = dx + MAP_ARC_HALF;

			last = dx + MAP_ARC_HALF;
		}

		arc[2 + row * 2] = first;
		arc[3 + row * 2] = first == -1 ? 0 : last - first + 1;

		if (first != -1)
		{
			if (arc[0] == -1)
				arc[0] = row;

			arc[1] = row - arc[0] + 1;
		}
	}

	if (arc[0] == -1)
		arc[0] = 0;
}

// [A]
// The barrel globals as DrawMapPSX leaves them: barrel_region_x after the 11 cells of the last row,
// barrel_region_z after the 19 rows (cellx / cellz: the corner of the PSX window).
static void SetPsxBarrelEnd(int cellx, int cellz)
{
	int cx;
	int xcell;
	int zcell;
	int i;

	barrel_region_z = cellz / region_size;
	zcell = cellz - barrel_region_z * region_size;	/* the stored byte, as the original */

	for (i = 0; i < 19; i++)
	{
		if (++zcell == region_size)
		{
			zcell = 0;
			barrel_region_z++;
		}
	}

	cx = cellx + 4;
	barrel_region_x = cx / region_size;
	xcell = cx - barrel_region_x * region_size;	/* the stored byte, as the original */

	for (i = 4; i < 15; i++)
	{
		if (++xcell == region_size)
		{
			xcell = 0;
			barrel_region_x++;
		}
	}
}

// [A]
// The game state one object of the PSX window writes in DrawMapPSX's sort (the first time the
// window meets it this frame): the PSX FrustrumCheck, then the ground debris of the trees and
// alleys, the animated objects (anim_obj_buffer with the PSX limits), the tile count (the tiles
// past the scratchpad list go to tile_overflow_buffer, which is cell_list_buffer) and the
// compound matrix of a turned building. Draws nothing.
static void MapPsxObject(CELL_OBJECT *cop)
{
	MODEL *model;
	MATRIX2 *cmat;
	unsigned short shape_flags;

	model = modelpointers[cop->type];
	shape_flags = model->shape_flags;

	if (cop->pos.vx == (int)OBJECT_SMASHED_MARK || (shape_flags & SHAPE_FLAG_NOCOLLIDE) != 0 ||
		FrustrumCheck(cop, model->bounding_sphere) == -1)
		return;

	if (shape_flags & SHAPE_FLAG_SPRITE)
	{
		/* trees leave ground debris, one in 16 */
		if ((model->flags2 & MODEL_FLAG_TREE) && (treecount++ & 0xF) == 0)
		{
			if (groundDebrisPtr < &ground_debris[16])
				*groundDebrisPtr++ = cop;
		}

		if (shape_flags & SHAPE_FLAG_ANIMOBJ)
		{
			if (map_anim_objs == MAP_PSX_ANIM_SPRITES)
			{
				map_anim_ptr = &anim_obj_buffer[MAP_PSX_ANIM_SPRITES - 1];
				map_anim_objs = MAP_PSX_ANIM_SPRITES - 1;
			}

			*map_anim_ptr++ = cop;
			map_anim_objs++;
		}
	}
	else if ((shape_flags & (SHAPE_FLAG_WATER | SHAPE_FLAG_TILE)) || (model->flags2 & (MODEL_FLAG_PATH | MODEL_FLAG_GRASS)))
	{
		/* alleys leave ground debris, one in 16 */
		if ((model->flags2 & MODEL_FLAG_ALLEY) && (alleycount++ & 0xF) == 0)
		{
			if (groundDebrisPtr < &ground_debris[16])
				*groundDebrisPtr++ = cop;
		}

		/* the PSX list past the scratchpad (tile_overflow_buffer is cell_list_buffer) */
		if (map_psx_tiles >= MAP_PSX_TILES_SCRATCH)
			tile_overflow_buffer[map_psx_tiles - MAP_PSX_TILES_SCRATCH] = cop;

		map_psx_tiles++;
	}
	else if (shape_flags & SHAPE_FLAG_TRANS)
	{
		/* NOTE: [A] psx-pc: transparent_buffer (the drawing's list) is trans_objects of the draw */
	}
	else
	{
		/* a building */
		if (cop->yang & 0xF)
		{
			cmat = &CompoundMatrix[cop->yang];

			if (cmat->computed != current_object_computed_value)
			{
				cmat->computed = current_object_computed_value;
				Draw_MulMatrix0(&inv_camera_matrix, &matrixtable[cop->yang], (IMATRIX *)cmat);
			}
		}

		if (shape_flags & SHAPE_FLAG_ANIMOBJ)
		{
			*map_anim_ptr++ = cop;
			map_anim_objs++;

			if (map_anim_objs >= MAP_PSX_ANIM_MODELS)
			{
				map_anim_ptr = &anim_obj_buffer[MAP_PSX_ANIM_MODELS];
				map_anim_objs = MAP_PSX_ANIM_MODELS;
			}
		}
	}
}

// [A]
// The shadows of a sprite by day as DrawMapPSX adds them (addSpriteShadow /
// addSubdivSpriteShadow), at the sprite position (the translation Asm_PlotSprite set there).
// NOTE: [A] psx-pc: on the PC drawing (the PC DrawMap draws its shadow objects after the walk; the
// PSX ones are flattened sprites, drawn here as DrawMapPSX did, at once): the camera rotation
// alone at the sprite's world position (BeginGlideModel), the shadow polygons of addSpriteShadow
// through polydraw. The near / far choice of the PSX (the subdivided shadow) is kept; both draw the
// same on the PC.
static void DrawSpriteShadows(CELL_OBJECT *cop, MODEL *model)
{
	int view[3];
	int sprite_z;

	if (wetness != 0 || gNight != 0 || (cop->yang & 0x20) != 0)
		return;

	frustrum_delta.vx = cop->pos.vx - camera_position.vx;
	frustrum_delta.vy = cop->pos.vy - camera_position.vy;
	frustrum_delta.vz = cop->pos.vz - camera_position.vz;

	/* as Asm_PlotSprite: the lcir of the delta (the view z) */
	Draw_MulVec(&inv_camera_matrix, frustrum_delta.vx, frustrum_delta.vy, frustrum_delta.vz, NULL, view);
	sprite_z = view[2];

	if (sprite_z >= SPRITE_SHADOW_FAR)
		return;

	if (!BeginGlideModel(NULL, 0, cop->pos.vx, cop->pos.vy, cop->pos.vz, model->bounding_sphere, NULL))
		return;

	if (sprite_z < SPRITE_SHADOW_SUBDIV)
	{
		addSubdivSpriteShadow((POLYFT4LIT *)model->poly_block, (SVECTOR *)model->vertices);

		if (model->num_polys == 2)
			addSubdivSpriteShadow((POLYFT4LIT *)(model->poly_block + 20), (SVECTOR *)model->vertices);
	}
	else
	{
		addSpriteShadow((POLYFT4LIT *)model->poly_block, (SVECTOR *)model->vertices);

		if (model->num_polys == 2)
			addSpriteShadow((POLYFT4LIT *)(model->poly_block + 20), (SVECTOR *)model->vertices);
	}

	EndGlideModel();
}

// [A]
// The clip mode of DrawObjectOS* from the PC FrustrumCheckFar (1 inside, 2 across the near
// plane, 3 across the far one): 1 near clip, 2 far clip, 0 none.
// NOTE: guess: the PC far-clips only models with model_bounding_box[type].iTheta >= 200; the PSX
// has no such table, so every model across the far plane is far-clipped.
static char MapClipMode(int clip)
{
	if (clip == 2)
		return 1;

	if (clip == 3)
		return 2;

	return 0;
}

// [A]
// The model position relative to the camera in view space (the PC: cop->pos - camera_position,
// MatrixRotate with inv_camera_matrix).
static void MapViewPos(CELL_OBJECT *cop, VECTOR4 *pos)
{
	pos->vx = (float)(cop->pos.vx - camera_position.vx);
	pos->vy = (float)(cop->pos.vy - camera_position.vy);
	pos->vz = (float)(cop->pos.vz - camera_position.vz);
	pos->vw = 0.0f;

	CurrentRotationMatrix = &inv_camera_matrix_f;
	MatrixRotate(pos);
}

// [A]
// The cell object position in the world for FrustrumCheckFar (the PC's float cop->pos).
static void MapWorldPos(CELL_OBJECT *cop, VECTOR4 *pos)
{
	pos->vx = (float)cop->pos.vx;
	pos->vy = (float)cop->pos.vy;
	pos->vz = (float)cop->pos.vz;
	pos->vw = 0.0f;
}

// [0x4f02ab] [D] [A]
// NOTE: [A] psx-pc: the PSX cell object and MODEL (modelpointers): FrustrumCheckFar on its
// position in the world, then DrawBoatModel (water) or DrawObjectOSReuseMatrices with
// yang = cop->yang & 0x3F (64 angles) and the position rotated by inv_camera_matrix_f. The PSX
// models have no axis flags (0x10 is SHAPE_FLAG_NOCOLLIDE there): no DrawObjectOSUseAxisChecks.
// The ground debris and the tree / alley counts are the PSX window's (MapPsxObject); the animated
// objects are drawn as the others (their DrawAnimatingObject, which adds the lights and calls
// rand(), is DrawMap's after the walk, as DrawMapPSX). The clip mode: MapClipMode.
void DrawCellObject(CELL_OBJECT *cop)
{
	VECTOR4 pos;
	MODEL *model;
	int flags;
	int clip;

	model = modelpointers[cop->type];
	flags = model->shape_flags;

	MapWorldPos(cop, &pos);
	clip = FrustrumCheckFar(&pos, (float)model->bounding_sphere);

	if (!clip)
		return;

	MapViewPos(cop, &pos);

	if (flags & SHAPE_FLAG_WATER)
		DrawBoatModel(model, cop->yang & 0x3F, &pos, MapClipMode(clip));
	else
		DrawObjectOSReuseMatrices(model, cop->yang & 0x3F, &pos, MapClipMode(clip));

	CurrentRotationMatrix = &inv_camera_matrix_f;
#if 0
	VECTOR4 pos;
	MODEL *model;
	int flags;
	int clip;

	model = model_pointers[cop->type];
	flags = model->shape_flags;

	clip = FrustrumCheckFar(&cop->pos, model->bounding_sphere);

	if (!clip)
		return;

	if (flags & SHAPE_FLAGS_ANIMOBJ)
	{
		DrawAnimatingObject(model, cop, clip);
		CurrentRotationMatrix = &inv_camera_matrix;
		return;
	}

	// every 16th tree and alley tile gets ground debris (leaves, litter)
	if ((flags & SHAPE_FLAG_SPRITE) && (model->flags2 & MODEL_FLAG_TREE))
	{
		if ((gTreeCount++ & 0xF) == 0 && ground_debris_ptr < &ground_debris[16])
			*ground_debris_ptr++ = cop;
	}
	else if ((flags & SHAPE_FLAG_TILE) && (model->flags2 & MODEL_FLAG_ALLEY))
	{
		if ((gAlleyCount++ & 0xF) == 0 && ground_debris_ptr < &ground_debris[16])
			*ground_debris_ptr++ = cop;
	}

	pos.vx = cop->pos.vx - camera_position.vx;
	pos.vy = cop->pos.vy - camera_position.vy;
	pos.vz = cop->pos.vz - camera_position.vz;

	MatrixRotate(&pos);

	flags = model->shape_flags;

	if (flags & SHAPE_FLAG_WATER)
	{
		DrawBoatModel(model, cop->yang, &pos, clip == 2);
	}
	else if (!(flags & SHAPE_FLAG_SPRITE) && (cop->yang & 0x3FF) == 0 && (flags & (SHAPE_FLAG_AXIS2 | SHAPE_FLAG_AXIS1)))
	{
		if (clip == 2)
			DrawObjectOSUseAxisChecks(model, cop->yang, &pos, 1);
		else if (clip != 1 && model_bounding_box[cop->type].iTheta >= 200)
			DrawObjectOSUseAxisChecks(model, cop->yang, &pos, 2);
		else
			DrawObjectOSUseAxisChecks(model, cop->yang, &pos, 0);
	}
	else
	{
		if (clip == 2)
			DrawObjectOSReuseMatrices(model, cop->yang, &pos, 1);
		else if (clip != 1 && model_bounding_box[cop->type].iTheta >= 200)
			DrawObjectOSReuseMatrices(model, cop->yang, &pos, 2);
		else
			DrawObjectOSReuseMatrices(model, cop->yang, &pos, 0);
	}

	CurrentRotationMatrix = &inv_camera_matrix;
#endif
}

// [0x4f05d7] [D] [A]
// As DrawCellObject; single polygon road and tile models use the simple DrawObjectOS.
// NOTE: [A] psx-pc: as DrawCellObject (the PSX models, no axis models, the PSX window keeps the
// debris and the animated objects); a sprite by day also gets its PSX shadows on the PD path
// (DrawSpriteShadows) for now.
// NOTE: [A] psx-pc: an object of an empty slot of the model lump (size word 0: ProcessMDSLump leaves
// its offsets unrelocated, the MODEL is the bytes of the next entry) is not drawn. The motel
// (FLAT.LEV) has such cell objects; the PSX drew whatever their offsets pointed at in low RAM,
// here they would be read outside the memory.
void DrawCellObjectCheckIfRoad(CELL_OBJECT *cop)
{
	VECTOR4 pos;
	MODEL *model;
	int flags;
	int clip;

	model = modelpointers[cop->type];

	if (((int *)model)[-1] == 0)
		return;

	MapWorldPos(cop, &pos);
	clip = FrustrumCheckFar(&pos, (float)model->bounding_sphere);

	if (!clip)
		return;

	flags = model->shape_flags;

	MapViewPos(cop, &pos);

	if (!(flags & SHAPE_FLAG_SPRITE))
	{
		if ((flags & (SHAPE_FLAG_ROAD | SHAPE_FLAG_TILE)) && model->num_polys == 1)
		{
			DrawObjectOS(model, cop->yang & 0x3F, &pos, clip == 2);
			CurrentRotationMatrix = &inv_camera_matrix_f;
			return;
		}
	}

	DrawObjectOSReuseMatrices(model, cop->yang & 0x3F, &pos, MapClipMode(clip));

	CurrentRotationMatrix = &inv_camera_matrix_f;

	/* [A] psx-pc: not in the rear view mirror (the shadows take the PSX camera) */
	if ((flags & SHAPE_FLAG_SPRITE) && !map_mirror)
		DrawSpriteShadows(cop, model);
#if 0
	VECTOR4 pos;
	MODEL *model;
	int flags;
	int clip;

	model = model_pointers[cop->type];

	clip = FrustrumCheckFar(&cop->pos, model->bounding_sphere);

	if (!clip)
		return;

	flags = model->shape_flags;

	if (flags & SHAPE_FLAGS_ANIMOBJ)
	{
		DrawAnimatingObject(model, cop, clip);
		CurrentRotationMatrix = &inv_camera_matrix;
		return;
	}

	if ((flags & SHAPE_FLAG_SPRITE) && (model->flags2 & MODEL_FLAG_TREE))
	{
		if ((gTreeCount++ & 0xF) == 0 && ground_debris_ptr < &ground_debris[16])
			*ground_debris_ptr++ = cop;
	}
	else if ((flags & SHAPE_FLAG_TILE) && (model->flags2 & MODEL_FLAG_ALLEY))
	{
		if ((gAlleyCount++ & 0xF) == 0 && ground_debris_ptr < &ground_debris[16])
			*ground_debris_ptr++ = cop;
	}

	pos.vx = cop->pos.vx - camera_position.vx;
	pos.vy = cop->pos.vy - camera_position.vy;
	pos.vz = cop->pos.vz - camera_position.vz;

	MatrixRotate(&pos);

	if (!(flags & SHAPE_FLAG_SPRITE))
	{
		if ((flags & (SHAPE_FLAG_ROAD | SHAPE_FLAG_TILE)) && model->num_polys == 1)
		{
			DrawObjectOS(model, cop->yang, &pos, clip == 2);
			CurrentRotationMatrix = &inv_camera_matrix;
			return;
		}

		if ((cop->yang & 0x3FF) == 0 && (flags & (SHAPE_FLAG_AXIS2 | SHAPE_FLAG_AXIS1)))
		{
			if (clip == 2)
				DrawObjectOSUseAxisChecks(model, cop->yang, &pos, 1);
			else if (clip != 1 && model_bounding_box[cop->type].iTheta >= 200)
				DrawObjectOSUseAxisChecks(model, cop->yang, &pos, 2);
			else
				DrawObjectOSUseAxisChecks(model, cop->yang, &pos, 0);

			CurrentRotationMatrix = &inv_camera_matrix;
			return;
		}
	}

	if (clip == 2)
		DrawObjectOSReuseMatrices(model, cop->yang, &pos, 1);
	else if (clip != 1 && model_bounding_box[cop->type].iTheta >= 200)
		DrawObjectOSReuseMatrices(model, cop->yang, &pos, 2);
	else
		DrawObjectOSReuseMatrices(model, cop->yang, &pos, 0);

	CurrentRotationMatrix = &inv_camera_matrix;
#endif
}

// [A]
// One cell object of the walk for the drawing (the first time the walk meets it this frame): the
// draw type of the PC from the PSX shape flags. The PSX does not draw a smashed object or a
// SHAPE_FLAG_NOCOLLIDE one (the PC's ghost / ModelActive). The PSX SHAPE_FLAG_ALPHA and
// SHAPE_FLAG_SHADOW models are drawn as the normal ones (as DrawMapPSX does).
static void MapDrawObject(CELL_OBJECT *cop)
{
	MODEL *model;
	unsigned short shape_flags;

	model = modelpointers[cop->type];
	shape_flags = model->shape_flags;

	if (cop->pos.vx == (int)OBJECT_SMASHED_MARK || (shape_flags & SHAPE_FLAG_NOCOLLIDE) != 0)
		return;

	/* NOTE: [A] psx-pc: the lists are bounds checked (the PC checks them only in the top-down view) */
	if (shape_flags & SHAPE_FLAG_WATER)
	{
		if (water_count < MAX_DRAWN_OBJECTS)
			water_objects[water_count++] = cop;
	}
	else if (shape_flags & SHAPE_FLAG_TRANS)
	{
		if (trans_count < MAX_DRAWN_OBJECTS)
			trans_objects[trans_count++] = cop;
	}
	else
	{
		DrawCellObjectCheckIfRoad(cop);
	}
}

// [A]
// ambient_light_level of the PC drawing from the PSX light: by day the PSX building colours go
// from 0x40 to 0x80 (0.5 .. 1.0 of 128: the ambient 0.5, as the PC's default), at night and in the
// rain from NightAmbient up (SetupDrawMapPSX: planeColours ambient + 0 .. 0x40). The PC sets it
// from the city (ProcessMapLump) and the lightning (effects.c).
static void SetAmbientLight(void)
{
	if (gRainCount != 0 || gNight != 0)
		ambient_light_level = (float)NightAmbient / PSX_COLOUR_ONE;
	else
		ambient_light_level = DAY_AMBIENT_LIGHT;
}

// [0x2C8FC] [D] [A]
// NOTE: [A] psx-pc: DrawMapPSX of the IDB, replaced by the PC DrawMap (map.c 0x4f0a14) on the PSX
// content (see above): the float camera, the frustum and the light first, the view arc of the PC
// made every frame, one walk of it, the normal objects drawn at once (DrawCellObjectCheckIfRoad),
// water and the shiny (SHAPE_FLAG_TRANS) objects into the lists DrawWater and
// DrawTransparentObjects draw later in the frame (main.c RenderGame), the animated objects of the
// PSX window last (DrawAnimatingObject: their lights, rand()); the game state of the PSX window
// kept (MapPsxObject). The PSX lists (scratchpad blocks of 32 into model_object_ptrs, 128 tiles +
// tile_overflow_buffer, transparent_buffer) are not used for the drawing; the PC's neon, alpha and
// shadow lists and its top-down view (cameraview 6) have no PSX content.
// The PSX one scanned the 19x19 cell window (the corners clipped by 4 cells) against the PVS and
// the right, left and back planes of the view and sorted each visible cell object: sprites
// (Asm_PlotSprite, with shadows by day), road and ground tiles (DrawTILES), shiny objects
// (DrawShinyObjects) and the other models, the buildings (DrawMotelModel in the motel, else
// DrawAllBuildings); animated objects last.
// NOTE: [A] psx-pc: the GTE rotation loads of the original (face_camera, matrixtable[yang]) are not
// made: the PC drawing takes its transforms itself (Draw_MulMatrix0 for the integer ones).
void DrawMap(void)
{
	int cellx;
	int cellz;
	int camx;
	int camz;
	int ambient;
	int angle;
	int planes[6];
	int vloop, vcount;
	int hloop, hpos, hcount;
	int dx, dz;
	int cx, cz;
	int rx, rz;
	int slot;
	int psx_cell;
	int mark;
	int index;
	int draw_new;
	int last_target;
	int cell_index;
	int j;
	char *PVS_ptr;
	short *arc;
	CELL_DATA *cell_ptr;
	CELL_OBJECT *cop;
	IVECTOR newpos;

	/* [A] the camera, the frustum and the light of the PC drawing for this frame */
	BuildWorldMatrix();
	SetupFrustrum();
	SetAmbientLight();

	/* [A] psx-pc: the texture filter of the world, as the PC sets it in LaunchGame (bilinear),
	   by [render] bilinearFiltering */
	if (gBilinearFiltering)
		grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR);
	else
		grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_POINT_SAMPLED, GR_TEXTUREFILTER_POINT_SAMPLED);

	/* the view planes of DrawMapPSX: right, left, back (cos, sin) */
	angle = camera_angle.vy - FrAng / 2;
	planes[1] = RSIN(angle);
	planes[0] = RCOS(angle);

	angle = camera_angle.vy + FrAng / 2;
	planes[3] = RSIN(angle);
	planes[2] = RCOS(angle);

	angle = camera_angle.vy + 1024;
	planes[5] = RSIN(angle);
	planes[4] = RCOS(angle);

	treecount = 0;

	if (gInMotel == 0)
		UpdateAnimObjectLampPolys();

	current_object_computed_value = FrameCnt & 0xFF;
	/* [A] psx-pc: the drawing's mark counts the whole FrameCnt (current_object_computed_value
	   repeats every 256 frames) */
	mark = FrameCnt + 1;
	map_main_mark = mark;

	SetupDrawMapPSX(&cellx, &cellz, &ambient);

	/* [A] psx-pc: the lamps of the frame, as the PC Game_Draw adds them before DrawMap(1)
	   (FlushLamps, DoNightSpecificStuff at night, DoExplosionLamps); here after the PSX PVS of
	   SetupDrawMapPSX, which AddLamp tests. No ProcessLamps: the PSX levels have no lamps lump
	   (GLMP); the street lamps are the pending lamps of the lamp posts the PSX draws
	   (debris.c AddSmallStreetLight, AddLightEffect) */
	FlushLamps();
	SetLampDawnScale();

	if (LampsOn())
		DoNightSpecificStuff();

	DoExplosionLamps();

	/* the PC DrawMap(1) */
	GenerateAxisPrecalcs();

	camx = cellx + MAP_PSX_HALF;
	camz = cellz + MAP_PSX_HALF;

	CalculateViewArc(map_view_arc, camx, camz, planes, 1);

	/* [A] psx-pc: the rear view mirror: its PVS is this cell's */
	map_main_camx = camx;
	map_main_camz = camz;
	arc = map_view_arc;

	water_count = 0;
	trans_count = 0;

	map_anim_objs = 0;
	map_psx_tiles = 0;
	map_anim_ptr = anim_obj_buffer;
	last_target = -1;

	CurrentRotationMatrix = &inv_camera_matrix_f;

	vloop = arc[0];
	vcount = arc[1] + vloop;

	for (; vloop < vcount; vloop++)
	{
		hpos = arc[2 * vloop + 2];

		if (hpos == -1)
			continue;

		hcount = arc[2 * vloop + 3] + hpos;
		dz = vloop - MAP_ARC_HALF;
		cz = camz + dz;

		for (hloop = hpos; hloop < hcount; hloop++)
		{
			dx = hloop - MAP_ARC_HALF;
			cx = camx + dx;

			if (cx < 0 || cz < 0 || cx >= cells_across || cz >= cells_down)
				continue;

			/* the PVS of the PSX: its 19 x 19 window; the cells past it are visible */
			if (dx >= -MAP_PSX_HALF && dx <= MAP_PSX_HALF && dz >= -MAP_PSX_HALF && dz <= MAP_PSX_HALF)
			{
				PVS_ptr = &CurrentPVS[(dz + MAP_PSX_HALF) * pvs_square + dx + MAP_PSX_HALF];

				if (*PVS_ptr == 0)
					continue;
			}

			psx_cell = InPsxWindow(dx, dz) && InPsxPlanes(dx, dz, planes);

			rx = cx / region_size;
			rz = cz / region_size;
			slot = (rx & 1) + (rz & 1) * 2;

			/* outside the PSX window, a region that is loaded */
			if (!psx_cell && (regions_unpacked[slot] != rx + rz * (cells_across / region_size) || loading_region[slot] != -1))
				continue;

			barrel_region_x = rx;
			barrel_region_z = rz;
			target_barrel_region = slot;

			if (psx_cell)
			{
				last_target = slot;

				/* NOTE: the original reloads anim_ptr here from anim_objs */
				map_anim_ptr = &anim_obj_buffer[map_anim_objs];
			}

			cell_index = cell_ptrs[slot * region_size * region_size + (cx % region_size) + (cz % region_size) * region_size];

			while (cell_index != 0xFFFF)
			{
				cell_ptr = &cells[cell_index];
				cop = (CELL_OBJECT *)cell_objects + cell_ptr->num;
				cell_index = cell_ptr->next;

				/* the PSX window: the game state, once a frame (cop->pad) */
				if (psx_cell && cop->pad != current_object_computed_value)
				{
					MapPsxObject(cop);
					cop->pad = current_object_computed_value;
				}

				/* the drawing: once a frame (the PC's cop->computed) */
				index = cop - (CELL_OBJECT *)cell_objects;
				draw_new = 1;

				if (index >= 0 && index < MAP_MAX_MARKS)
				{
					draw_new = map_draw_mark[index] != mark;
					map_draw_mark[index] = mark;
				}

				if (draw_new)
				{
					MapDrawObject(cop);
					AddAnimObjectLamps(cop);	/* [A] psx-pc: the lamp posts' lamps, next frame */
				}
			}
		}
	}

	/* the barrel globals as DrawMapPSX leaves them */
	SetPsxBarrelEnd(cellx, cellz);

	if (last_target != -1)
		target_barrel_region = last_target;

	CurrentRotationMatrix = &inv_camera_matrix_f;

	/* the animated objects of the PSX window: their lights (rand()), as DrawMapPSX */

	for (j = 0; j < map_anim_objs; j++)
	{
		cop = anim_obj_buffer[j];

		newpos.vx = cop->pos.vx - camera_position.vx;
		newpos.vy = cop->pos.vy - camera_position.vy;
		newpos.vz = cop->pos.vz - camera_position.vz;

		Apply_Inv_CameraMatrix(&newpos);

		DrawAnimatingObject(modelpointers[cop->type], cop);
	}
#if 0
	/* the PC DrawMap, normal view (the lists of the PC draw types) */
	for (vloop = vpos; vloop < vcount; vloop++)
	{
		hpos = arc[2 * vloop + 2];

		if (hpos != -1)
		{
			cellx = cellxpos + hpos;
			hcount = arc[2 * vloop + 3] + hpos;

			camera.barrel_region_x = (cellxpos + hpos) / region_size;
			camx = cellxpos + hpos - region_size * camera.barrel_region_x;

			for (hloop = hpos; hloop < hcount; hloop++)
			{
				if (cellx >= 0 && cellz >= 0 && cellx < cells_across && cellz < cells_down && PVS_ptr[hloop])
				{
					camera.current_barrel_region = (camera.barrel_region_x & 1) + 2 * (camera.barrel_region_z & 1);

					for (i = cell_ptrs[region_size * camz + camx + cell_region_size * camera.current_barrel_region]; i != -1; i = cdp->next)
					{
						cdp = &cells[i];
						cop = &cell_objects[cdp->num];

						if (cop->computed == current_object_computed_value || cop->ghost)
							continue;

						if (ModelActive[cop->type])
						{
							switch (draw_type[cop->type])
							{
								case DRAW_NORMAL:
									DrawCellObjectCheckIfRoad(cop);
									break;
								case DRAW_WATER:
									water_objects[water_count++] = cop;
									break;
								case DRAW_SHADOW:
									shadow_objects[shadow_count++] = cop;
									break;
								case DRAW_ALPHA:
									alpha_objects[alpha_count++] = cop;
									break;
								case DRAW_SUBMERGED:
									if (DrawSubmergedObjects)
										DrawCellObjectCheckIfRoad(cop);
									break;
								case DRAW_TRANS:
									trans_objects[trans_count++] = cop;
									break;
								case DRAW_NEON:
									neon_objects[neon_count++] = cop;
									break;
							}
						}

						cop->computed = current_object_computed_value;
					}
				}

				if (++camx == region_size)
				{
					camx = 0;
					camera.barrel_region_x++;
				}

				cellx++;
			}
		}

		if (++camz == region_size)
		{
			camz = 0;
			camera.barrel_region_z++;
		}

		PVS_ptr += pvs_square;
		cellz++;
	}
#endif
}

// [A]
// NOTE: [A] psx-pc: the world of the rear view mirror (game/mirror.c), as the PC mirror draws it
// with DrawMap(1) and DrawWater under the mirror's camera (camera_position and the float camera
// set by the caller; view_angle its PSX y angle for the view planes): the walk of DrawMap on a view
// arc within far_clip (the mirror's), the cells of the PSX window by the PVS of the frame's camera
// cell, the others from loaded regions; the objects drawn as DrawMap draws them, water after. It
// writes no game state: no cop->pad, debris, counts, barrel globals or animated objects (their
// lights), no sprite shadows; the water, then the shiny (SHAPE_FLAG_TRANS) objects after the others
// (DrawTransparentObjects, the reflection scrolled by the mirror's camera).
void DrawMirrorMap(int view_angle)
{
	int camx;
	int camz;
	int angle;
	int planes[6];
	int vloop, vcount;
	int hloop, hpos, hcount;
	int dx, dz;
	int cx, cz;
	int rx, rz;
	int slot;
	int mark;
	int index;
	int cell_index;
	int lamp;
	short *arc;
	CELL_DATA *cell_ptr;
	CELL_OBJECT *cop;

	angle = view_angle - FrAng / 2;
	planes[1] = RSIN(angle);
	planes[0] = RCOS(angle);

	angle = view_angle + FrAng / 2;
	planes[3] = RSIN(angle);
	planes[2] = RCOS(angle);

	angle = view_angle + 1024;
	planes[5] = RSIN(angle);
	planes[4] = RCOS(angle);

	camx = (camera_position.vx + units_across_halved) / CELL_SIZE;
	camz = (camera_position.vz + units_down_halved) / CELL_SIZE;

	CalculateViewArc(map_view_arc, camx, camz, planes, 0);
	arc = map_view_arc;

	/* a mark of its own: the frame's DrawMap marks with FrameCnt + 1 */
	mark = -(FrameCnt + 1);

	water_count = 0;
	trans_count = 0;
	map_mirror = 1;

	CurrentRotationMatrix = &inv_camera_matrix_f;

	vloop = arc[0];
	vcount = arc[1] + vloop;

	for (; vloop < vcount; vloop++)
	{
		hpos = arc[2 * vloop + 2];

		if (hpos == -1)
			continue;

		hcount = arc[2 * vloop + 3] + hpos;
		cz = camz + vloop - MAP_ARC_HALF;

		for (hloop = hpos; hloop < hcount; hloop++)
		{
			cx = camx + hloop - MAP_ARC_HALF;

			if (cx < 0 || cz < 0 || cx >= cells_across || cz >= cells_down)
				continue;

			dx = cx - map_main_camx;
			dz = cz - map_main_camz;

			if (dx >= -MAP_PSX_HALF && dx <= MAP_PSX_HALF && dz >= -MAP_PSX_HALF && dz <= MAP_PSX_HALF)
			{
				if (CurrentPVS[(dz + MAP_PSX_HALF) * pvs_square + dx + MAP_PSX_HALF] == 0)
					continue;
			}

			rx = cx / region_size;
			rz = cz / region_size;
			slot = (rx & 1) + (rz & 1) * 2;

			if (regions_unpacked[slot] != rx + rz * (cells_across / region_size) || loading_region[slot] != -1)
				continue;

			cell_index = cell_ptrs[slot * region_size * region_size + (cx % region_size) + (cz % region_size) * region_size];

			while (cell_index != 0xFFFF)
			{
				cell_ptr = &cells[cell_index];
				cop = (CELL_OBJECT *)cell_objects + cell_ptr->num;
				cell_index = cell_ptr->next;

				index = cop - (CELL_OBJECT *)cell_objects;
				lamp = 1;

				if (index >= 0 && index < MAP_MAX_MARKS)
				{
					if (map_draw_mark[index] == mark)
						continue;

					lamp = map_draw_mark[index] != map_main_mark;
					map_draw_mark[index] = mark;
				}

				MapDrawObject(cop);

				if (lamp)
					AddAnimObjectLamps(cop);
			}
		}
	}

	DrawWater();
	DrawTransparentObjects();

	water_count = 0;
	trans_count = 0;
	map_mirror = 0;

	CurrentRotationMatrix = &inv_camera_matrix_f;
}

// [0x4f1429] [D] [A]
// NOTE: [A] psx-pc: the PSX water objects of DrawMap (DrawCellObject: DrawBoatModel).
void DrawWater(void)
{
	CELL_OBJECT **list;
	int count;

	if (water_count)
	{
		CurrentRotationMatrix = &inv_camera_matrix_f;

		count = water_count;
		list = water_objects;

		while (count--)
			DrawCellObject(*list++);
	}
}

// [0x4f1484] [D] [A]
// NOTE: [A] psx-pc: the PSX SHAPE_FLAG_TRANS objects are the shiny window reflections, drawn by
// the PSX DrawShinyObjects (the PD path, transparent_buffer pointing at trans_objects meanwhile)
// for now; the PC draws its trans objects by DrawCellObject with force_transparency 2 (below).
// TODO: psx-pc stage 4 - the shine of the PSX shiny objects on the PC drawing.
void DrawTransparentObjects(void)
{
	CELL_OBJECT **save_list;

	if (trans_count)
	{
		save_list = transparent_buffer;
		transparent_buffer = trans_objects;
		DrawShinyObjects(trans_count);
		transparent_buffer = save_list;
	}
#if 0
	CELL_OBJECT **list;
	int count;

	if (trans_count)
	{
		CurrentRotationMatrix = &inv_camera_matrix;

		count = trans_count;
		list = trans_objects;

		force_transparency = 2;

		while (count--)
			DrawCellObject(*list++);

		force_transparency = 0;
	}
#endif
}

// [0x2D79C] [D]
void SetupDrawMap(void)
{
	int cellx;
	int cellz;
	int ambient;

	SetupDrawMapPSX(&cellx, &cellz, &ambient);
}

// [0x2D7C4] [D] [A]
// ControlMap, the PVS of the camera cell, the window corner (cellx/cellz), the compound
// matrices of the 4 main angles and the ambient colour.
// NOTE: [A] psx-pc: MulMatrix0 is Draw_MulMatrix0 (the drawing's GTE, not the step's);
// gte_SetRotMatrix(face_camera) is not made (the PC drawing takes its transforms itself).
void SetupDrawMapPSX(int *cellx, int *cellz, int *ambient)
{
	int cx;
	int cz;

	if (ReplayMode == 3 && (CheckRegionAhead() & 2) != 0)
	{
		mission.objective = 4080;
		mission.failed_reason = 3;
	}

	ControlMap();

	cx = (camera_position.vx + units_across_halved) / 3000;
	cz = (camera_position.vz + units_down_halved) / 3000;

	GetPVSRegionCell(
		((cx / region_size) & 1) | ((cz / region_size) & 1) * 2,
		cx / region_size + (cz / region_size) * (cells_across / region_size),
		(cz % region_size) * region_size + cx % region_size,
		CurrentPVS);

	*cellx = cx - 9;
	*cellz = cz - 9;

	*ambient = NightAmbient << 16 | NightAmbient << 8 | NightAmbient;

	{
		int i;

		for (i = 0; i < 64; i += 16)
			Draw_MulMatrix0(&inv_camera_matrix, &matrixtable[i], (IMATRIX *)&CompoundMatrix[i]);
	}

	if (gRainCount != 0 || gNight != 0)
		scratchpad.plot.colours[0] = *ambient | 0x2C000000;
	else
		scratchpad.plot.colours[0] = 0x2C808080;

	SetFrustrumMatrix();

	scratchpad.plot.matrix = face_camera;
#if 0
	for (i = 0; i < 64; i += 16)
		MulMatrix0(&inv_camera_matrix, &matrixtable[i], (IMATRIX *)&CompoundMatrix[i]);

	if (gRainCount != 0 || gNight != 0)
		scratchpad.plot.colours[0] = *ambient | 0x2C000000;
	else
		scratchpad.plot.colours[0] = 0x2C808080;

	SetFrustrumMatrix();

	scratchpad.plot.matrix = face_camera;
	gte_SetRotMatrix(&face_camera);
#endif
}

// [0x2DADC] [D]
// The frustum planes (rows: back, right, left) for FrustrumCheck.
void InitFrustrumMatrix(void)
{
	int angle;

	angle = -camera_angle.vy;
	frustrum_matrix.m[0][0] = RSIN(angle);
	frustrum_matrix.m[0][1] = 0;
	frustrum_matrix.m[0][2] = rcos(angle);

	angle = FrAng - 1024 - camera_angle.vy;
	frustrum_matrix.m[1][0] = RSIN(angle);
	frustrum_matrix.m[1][1] = 0;
	frustrum_matrix.m[1][2] = rcos(angle);

	angle = -camera_angle.vy - (FrAng - 1024);
	frustrum_matrix.m[2][0] = RSIN(angle);
	frustrum_matrix.m[2][1] = 0;
	frustrum_matrix.m[2][2] = rcos(angle);

	frustrum_matrix.t[0] = -100;
}

// [0x2DBB4] [D] [A]
// NOTE: [A] psx-pc: the light matrix of the drawing is a copy FrustrumCheck reads.
void SetFrustrumMatrix(void)
{
	draw_light_matrix = frustrum_matrix;
#if 0
	gte_SetLightMatrix(&frustrum_matrix);
#endif
}

// [0x2DBEC] [D] [A]
// NOTE: [A] psx-pc: nothing to load; the drawing's lcir (Apply_Inv_CameraMatrix and the others in
// asmmath.c, Asm_PlotSprite, DrawTile) reads inv_camera_matrix, which does not change between
// this call and the drawing of the frame.
void Set_Inv_CameraMatrix(void)
{
	/* the colour matrix of the drawing is inv_camera_matrix itself (asmmath.c, Apply_*) */
#if 0
	gte_SetColorMatrix(&inv_camera_matrix);
#endif
}

// [0x2DC24] [D]
// NOTE: psx-pc: PsyQ RotMatrix of a y angle only is the identity times IRotMatrixY (the same sin /
// cos, exact for 4096 * c >> 12); RotMatrix does not use the GTE. matrixtable is read by the step
// (camera.c, objcoll.c, motion_c.c).
void CalcObjectRotationMatrices(void)
{
	int i;

	for (i = 0; i < 64; i++)
	{
		/* RotMatrix of (0, i * 64, 0): the identity turned about y */
		memset(&matrixtable[i], 0, sizeof(IMATRIX));
		matrixtable[i].m[0][0] = 4096;
		matrixtable[i].m[1][1] = 4096;
		matrixtable[i].m[2][2] = 4096;
		IRotMatrixY(i * 64, &matrixtable[i]);
		IInvertMatrix(&matrixtable[i], &inv_matrixtable[i]);
	}
#if 0
	int i;
	SVECTOR r;

	r.vx = 0;
	r.vy = 0;
	r.vz = 0;

	for (i = 0; i < 64; i++)
	{
		RotMatrix(&r, &matrixtable[i]);
		IInvertMatrix(&matrixtable[i], &inv_matrixtable[i]);

		r.vy += 64;
	}
#endif
}

// [0x35B5C] [D]
// Unpacks a 32 KB image backwards from its end: a signed count byte, then -count + 2
// copies of the next byte, or count + 1 literal bytes.
char *decomp_asm(char *destBuffer, char *compressedData)
{
	char *dest;
	int count;
	char value;

	dest = destBuffer + 0x7FFF;

	do
	{
		count = *(signed char *)compressedData++;

		if (count & 0x80)
		{
			value = *compressedData++;

			*dest-- = value;

			do
			{
				*dest-- = value;
			}
			while (count++ != 0);
		}
		else
		{
			do
			{
				*dest-- = *compressedData++;
			}
			while (count-- != 0);
		}
	}
	while (dest >= destBuffer);

	return compressedData;
}

/* [A] psx-pc: the PSX drawing of the buildings (DrawAllBuildings, DrawTile, TilePoly*, Tile_*,
   0x30380-0x31734) and the model polygon handlers with their tables (DrawPOLY*_1 / _2 / _CAR,
   PolygonDrawFunction, modelPolyDrawFuncs, 0x35BC8-0x390C8) are not here: the PC drawing draws the
   buildings (Engine/3dfx/object.c) and the models (polydraw.c tables, Draw_GenericModel). The PSX
   code is in src_rebuild/psx/game/draw.c. */

// [0x14A8C] [D] [A]
// NOTE: [A] psx-pc: the cars are drawn through Glide (DrawCar, object.c), there is no primitive
// buffer, so spacefree never runs low: no car is cut and gForceLowDetailCars stays 0 here. On the
// PSX a full primitive buffer switches the far cars to low detail (and so skips their smoke rand()).
// NOTE: D1 has no view argument. It collects the visible civilian cars within 27000 (Manhattan
// X/Z distance from the camera), sorts them near to far and draws them with their model slot;
// car id = AI slot + 1. When the primitive buffer runs low the rest go low detail.
void DrawAllTheCars(void)
{
	int i, j;
	int dx, dz, dist;
	int numCars;
	int carId;
	int spacefree;
	int cameraX, cameraZ;
	u_char sortId;
	CIV_STATE *civ;
	CAR_DATA *cp;
	u_char carList[MAX_CIV_AI_DATA];

	cameraX = camera_position.vx;
	cameraZ = camera_position.vz;

	num_cars_drawn = 0;
	numCars = 0;

	for (i = 0; i < MAX_CIV_AI_DATA; i++)
	{
		if (civilian_ai_data[i].ctrlState != 0 && PositionVisible(&car_data[i + 1].location) == 1)
		{
			dx = cameraX - car_data[i + 1].location.vx;
			if (dx < 0)
				dx = -dx;

			dz = cameraZ - car_data[i + 1].location.vz;
			if (dz < 0)
				dz = -dz;

			dist = dx + dz;

			if (dist < 27000)
			{
				car_distance[numCars] = dist;
				carList[numCars] = i;
				numCars++;
			}
		}
	}

	if (numCars == 0)
		return;

	gForceLowDetailCars = 0;

	// sort cars by distance
	// NOTE: the original reads car_distance[j - 1] through carDistanceBuffer (0x97848, the word
	// before car_distance).
	for (i = 1; i < numCars; i++)
	{
		sortId = carList[i];
		dist = car_distance[i];

		for (j = i; j > 0 && dist < car_distance[j - 1]; j--)
		{
			carList[j] = carList[j - 1];
			car_distance[j] = car_distance[j - 1];
		}

		carList[j] = sortId;
		car_distance[j] = dist;
	}

	for (i = 0; i < numCars; i++)
	{
		civ = &civilian_ai_data[carList[i]];

		// NOTE: [A] psx-pc: no primitive buffer (DB / current are PSX platform types); the free space
		// is that of an empty buffer. The PSX: PRIMTAB_SIZE - (current->primptr - current->primtab) - 3000.
		spacefree = PRIMTAB_SIZE - 3000;

		gCarPalette = civ->palette;

		if (spacefree < 0)
			return;

		if (spacefree - (numCars - i - 1) * 2048 < 4000)
			gForceLowDetailCars = 1;

		carId = carList[i] + 1;

		DrawCar(carId, civ->model);

		gCarPalette = 0;

		FindCarLightFade(carId);

		if (civ->model == 1 && (civ->IsCopCar != 0 && civ->ctrlState == 4 || civ->ctrlState == 9))
			AddCopCarLight(carId);

		// indicators
		if ((civ->stateFlags & 1) == 0)
		{
			if (civ->ctrlState != 1 && ((civ->currentRoad & 0x4000) != 0 || civ->ctrlState == 3 || civ->distAhead < 5000))
			{
				if (civ->turnDir == -1)
					AddIndicatorLight(carId, 0);
				else if (civ->turnDir == 1)
					AddIndicatorLight(carId, 1);
			}
		}
		else
		{
			cp = &car_data[civ->id + 1];

			if (civ->currentNode & 1)
			{
				if (civ->targetZ != 0x7fffffff)
				{
					if (civ->targetZ < cp->where.t[2])
						AddIndicatorLight(carId, civ->currentNode != 3);
					else if (cp->where.t[2] < civ->targetZ)
						AddIndicatorLight(carId, civ->currentNode != 1);
				}
			}
			else
			{
				if (civ->targetX != 0x7fffffff)
				{
					if (civ->targetX < cp->where.t[0])
						AddIndicatorLight(carId, civ->currentNode != 0);
					else if (cp->where.t[0] < civ->targetX)
						AddIndicatorLight(carId, civ->currentNode != 2);
				}
			}
		}

		if (civ->stateFlags & 0x10)
			AddIndicatorLight(carId, 0);

		if (civ->stateFlags & 0x20)
			AddIndicatorLight(carId, 1);

		if (civ->field_15 != 0)
			AddBrakeLight(carId);
	}
}

/* ---- [A] psx-pc: the PC drawing of the world objects (docs/psx_pc_render.md, wave 2 B) --------
   The generic models (events, smashables, the garage door, the guitar, the crate, hubcaps, heads)
   are drawn as the PC DrawObject (object.c 0x4290d9) draws a model with a matrix: the float draw
   matrix (the model rotation times the camera), the translation in view space, the clip mode of
   FrustrumCheckFar, the polygons through the generic Glide tables of Engine/3dfx/polydraw.c (by
   the PSX type byte, as object.c DrawGenericPolys). The polygons the PSX builds itself (the sprite
   shadows, the shiny windows, the targets, the stop zone, the level 5 mesh) are made here as PSX
   generic polygons in the layouts polydraw reads (ReadModelPoly) over their own vertices and drawn
   through the same tables (DrawGlidePoly). Nothing here calls PD or writes game state. */
#include "Engine/3dfx/polydraw.h"

void MulMatrix(MATRIX *a, MATRIX *b, MATRIX *c);

#define DRAW_PSX_ONE		4096.0f
/* NOTE: guess: the depth bias of the polygons lying on a surface drawn before (shadows, the stop
   zone, the shiny windows): polydraw.c's DECAL_DEPTH_BIAS */
#define DRAW_DECAL_BIAS		(-256)
/* the level 5 mesh: as far as the depth bias goes (the PSX draws it in the farthest OT entry, under
   everything) */
#define DRAW_BACKDROP_BIAS	32767

/* the PSX generic polygon types made here (polydraw.c ReadModelPoly, the draw.c handlers) */
#define GPOLY_G3			2		/* bytes 1-3 the vertices, colour words 1-3 */
#define GPOLY_G4			3		/* bytes 4-7, colour words 2-5 (in the prim order 4 5 7 6) */
#define GPOLY_FT3			4		/* bytes 4-6; texture set byte 1, texture u16 at 2; uvs from 8 */
#define GPOLY_FT4			5		/* bytes 4-7; uvs from 8 */
#define GPOLY_F3			18		/* bytes 1-3, one colour bytes 8-10 */
#define GPOLY_F4			19		/* bytes 4-7, one colour bytes 12-14 */
#define GPOLY_WORDS			6		/* the largest: G4, 24 bytes */

#define DRAW_RGB(r, g, b)	((unsigned int)(r) | ((unsigned int)(g) << 8) | ((unsigned int)(b) << 16))

static MATRIX draw_cur_matrix;		/* the draw matrix of the model being drawn here (FlipX in it) */
static int draw_glide_clip;			/* its clip mode: 0 none, 1 near, 2 far */

/* the transform of the next PlotMDL_less_than_128 / Asm_PlotSprite (SetModelDrawObject /
   SetModelDrawView): the draw matrix and the position in view space */
static MATRIX plot_matrix;
static VECTOR4 plot_view;
static int plot_set;

// [A]
// NOTE: [A] psx-pc: the x scale of the PSX view space (the aspect matrix in inv_camera_matrix: the
// 512 pixel wide screen), which the float camera does not have (testmath.c BuildWorldMatrix)
static float Draw_AspectX(void)
{
	return (float)aspect.m[0][0] / DRAW_PSX_ONE;
}

// [A]
// NOTE: [A] psx-pc: the float draw matrix of a model rotation obj in the world: obj (applied as
// m * v, 4096 = 1.0) in the PC row form times inv_camera_matrix_f, as object.c ObjectDrawMatrix;
// NULL: the camera alone
static void Draw_ObjectMatrix(const IMATRIX *obj, MATRIX *out)
{
	MATRIX objf;
	int j;
	int k;

	if (obj == NULL)
	{
		*out = inv_camera_matrix_f;
		return;
	}

	memset(&objf, 0, sizeof(objf));

	for (j = 0; j < 3; j++)
		for (k = 0; k < 3; k++)
			objf.m[j][k] = (float)obj->m[k][j] / DRAW_PSX_ONE;

	MulMatrix(&objf, &inv_camera_matrix_f, out);
}

// [A]
// NOTE: [A] psx-pc: the float draw matrix of a PSX GTE rotation that is already in view space
// (the PSX loads it without the camera: norot, the smashables' face-camera matrix): in the row
// form, the view x without the PSX aspect
static void Draw_ViewMatrix(const IMATRIX *m, MATRIX *out)
{
	float ax;
	int i;
	int j;

	ax = Draw_AspectX();

	memset(out, 0, sizeof(*out));

	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
			out->m[i][j] = (float)m->m[j][i] / DRAW_PSX_ONE;

		out->m[i][0] /= ax;
	}
}

// [A]
// NOTE: [A] psx-pc: a PSX view space position (Apply_Inv_CameraMatrix / IMatrixRotate with
// inv_camera_matrix: the aspect in x) in the float view space
static void Draw_PsxViewPos(const IVECTOR *pos, VECTOR4 *view)
{
	view->vx = (float)pos->vx / Draw_AspectX();
	view->vy = (float)pos->vy;
	view->vz = (float)pos->vz;
	view->vw = 0.0f;
}

// [A]
// NOTE: [A] psx-pc: a world position in the float view space (as DrawMap's MapViewPos)
static void Draw_WorldViewPos(int wx, int wy, int wz, VECTOR4 *view)
{
	view->vx = (float)(wx - camera_position.vx);
	view->vy = (float)(wy - camera_position.vy);
	view->vz = (float)(wz - camera_position.vz);
	view->vw = 0.0f;

	CurrentRotationMatrix = &inv_camera_matrix_f;
	MatrixRotate(view);
}

// [A]
// NOTE: [A] psx-pc: sets up the drawing of a model as the PC DrawObject does: FrustrumCheckFar of
// its world position (from view) with radius (the clip mode, do_clipping; radius < 0: no check,
// clip 0 with the screen clipping on), the translation, the draw matrix (FlipX), the vertices.
// Returns 0 when it is not drawn; else Draw_EndModel after the polygons.
static int Draw_BeginModel(const MATRIX *drawmat, const VECTOR4 *view, float radius, SVECTOR *verts)
{
	VECTOR4 world;
	int clip;

	if (radius >= 0.0f)
	{
		world = *view;
		CurrentRotationMatrix = &camera_matrix_f;
		MatrixRotate(&world);

		world.vx += camera_position_f.vx;
		world.vy += camera_position_f.vy;
		world.vz += camera_position_f.vz;

		clip = FrustrumCheckFar(&world, radius);

		CurrentRotationMatrix = &inv_camera_matrix_f;

		if (clip == 0)
			return 0;

		draw_glide_clip = clip == 2 ? 1 : clip == 3 ? 2 : 0;
	}
	else
	{
		do_clipping = 1;
		draw_glide_clip = 0;
	}

	draw_cur_matrix = *drawmat;

	if (FlipX)
	{
		x_trans = -view->vx;
		draw_cur_matrix.m[0][0] = -draw_cur_matrix.m[0][0];
		draw_cur_matrix.m[1][0] = -draw_cur_matrix.m[1][0];
		draw_cur_matrix.m[2][0] = -draw_cur_matrix.m[2][0];
	}
	else
	{
		x_trans = view->vx;
	}

	y_trans = view->vy;
	z_trans = view->vz;

	CurrentRotationMatrix = &draw_cur_matrix;
	input_vertices_ptr = verts;

	return 1;
}

// [A]
// NOTE: [A] psx-pc: the end of a model (the vertices made again for the next, as the PC)
static void Draw_EndModel(void)
{
	current_vertex_computed_value++;
	CurrentRotationMatrix = &inv_camera_matrix_f;
}

// [A]
// NOTE: [A] psx-pc: the Glide polygon table of the clip mode
static void (**Draw_PolyTable(int clip))(int)
{
	if (clip == 1)
		return ClipNearPolygonDrawFunction_Glide;

	if (clip)
		return ClipFarPolygonDrawFunction_Glide;

	return PolygonDrawFunction_Glide;
}

// [A]
// NOTE: [A] psx-pc: the polygons of a generic model in the clip mode of Draw_BeginModel, as object.c
// DrawGenericPolys; the table index is the type byte & mask (0x1F as PlotMDL_less_than_128, 0xFF
// as RenderModel / DrawEventModel), stopping at a type without a handler (the PSX loops do not
// get past one either: its size is 0)
static void Draw_ModelPolys(MODEL *model, int mask)
{
	void (**fn)(int);
	int type;
	int i;

	fn = Draw_PolyTable(draw_glide_clip);
	polyblock = model->poly_block;

	for (i = 0; i < model->num_polys; i++)
	{
		type = *(unsigned char *)polyblock & mask;

		if (type >= 56 || fn[type] == NULL || PolySizes[type] == 0)
			break;

		fn[type](0);
	}
}

// [A]
// NOTE: [A] psx-pc: a whole generic model at view with the draw matrix drawmat; 0 when culled
static int Draw_GenericModel(MODEL *model, const MATRIX *drawmat, const VECTOR4 *view, int mask)
{
	if (!Draw_BeginModel(drawmat, view, (float)model->bounding_sphere, (SVECTOR *)model->vertices))
		return 0;

	Draw_ModelPolys(model, mask);
	Draw_EndModel();
	return 1;
}

// [A]
// NOTE: [A] psx-pc: dp as a PSX generic polygon (GPOLY_*) with its vertices in the order given
static void Draw_BuildPoly(const DRAW_POLY *dp, const int *order, unsigned int *words)
{
	unsigned char *poly;
	int i;
	int k;

	memset(words, 0, GPOLY_WORDS * sizeof(unsigned int));
	poly = (unsigned char *)words;

	for (i = 0; i < dp->n; i++)
	{
		k = order[i];

		if (dp->textured)
		{
			poly[4 + i] = (unsigned char)dp->vi[k];
			*(unsigned short *)(poly + 8 + i * 2) = dp->uv[k];
		}
		else if (dp->gouraud)
		{
			if (dp->n == 3)
			{
				poly[1 + i] = (unsigned char)dp->vi[k];
				words[1 + i] = dp->rgb[k];
			}
			else
			{
				poly[4 + i] = (unsigned char)dp->vi[k];
				words[2 + (i < 2 ? i : 5 - i)] = dp->rgb[k];
			}
		}
		else if (dp->n == 3)
		{
			poly[1 + i] = (unsigned char)dp->vi[k];
		}
		else
		{
			poly[4 + i] = (unsigned char)dp->vi[k];
		}
	}

	if (dp->textured)
	{
		poly[0] = dp->n == 4 ? GPOLY_FT4 : GPOLY_FT3;
		poly[1] = (unsigned char)dp->tset;
		*(unsigned short *)(poly + 2) = (unsigned short)dp->tex;
	}
	else if (dp->gouraud)
	{
		poly[0] = dp->n == 4 ? GPOLY_G4 : GPOLY_G3;
	}
	else
	{
		poly[0] = dp->n == 4 ? GPOLY_F4 : GPOLY_F3;
		i = dp->n == 4 ? 12 : 8;
		poly[i] = dp->rgb[0] & 0xFF;
		poly[i + 1] = (dp->rgb[0] >> 8) & 0xFF;
		poly[i + 2] = (dp->rgb[0] >> 16) & 0xFF;
	}
}

// [A]
// The PC transparency of a PSX tpage's ABR (as polydraw.c PsxTransparency): 0 B/2 + F/2, 1 B + F,
// 2 B - F (the PC subtractive B * (1 - F)), 3 B + F/4.
int GlideAbrTrans(unsigned int tpage)
{
	switch ((tpage >> 5) & 3)
	{
		case 0:
			return TRANS_HALF;
		case 1:
			return 3;
		case 2:
			return 2;
	}

	return TRANS_QUARTER;
}

// [A]
// NOTE: [A] psx-pc: sets up the drawing of polygons the PSX builds itself (DrawGlidePoly) over the
// vertices verts: rot the rotation (rot_in_view: a PSX GTE rotation already in view space, as
// norot; else the model's rotation in the world; NULL: none), wx..wz the world position, radius
// the bounding sphere for FrustrumCheckFar (< 0: no check). Returns 0 when not drawn; else
// EndGlideModel after the polygons.
int BeginGlideModel(const IMATRIX *rot, int rot_in_view, int wx, int wy, int wz, int radius, SVECTOR *verts)
{
	MATRIX drawmat;
	VECTOR4 view;

	if (rot != NULL && rot_in_view)
		Draw_ViewMatrix(rot, &drawmat);
	else
		Draw_ObjectMatrix(rot, &drawmat);

	Draw_WorldViewPos(wx, wy, wz, &view);

	return Draw_BeginModel(&drawmat, &view, (float)radius, verts);
}

// [A]
void EndGlideModel(void)
{
	Draw_EndModel();
}

// [A]
// NOTE: [A] psx-pc: one polygon of BeginGlideModel through the Glide tables of its clip mode: trans
// the PC transparency (0 opaque), the colour of a textured one rgb[0] (as combointensity).
// GLIDEPOLY_TWOSIDED: also drawn in the other winding (polydraw culls the back faces as the PSX
// NormalClip, the PSX did not test these); GLIDEPOLY_DECAL: it lies on a surface drawn before
// (depth bias, no depth write); GLIDEPOLY_BACKDROP: behind everything drawn (the largest depth
// bias, no depth write).
void DrawGlidePoly(const DRAW_POLY *dp, int trans, int flags)
{
	static const int fwd[4] = { 0, 1, 2, 3 };
	static const int rev3[3] = { 0, 2, 1 };
	static const int rev4[4] = { 0, 3, 2, 1 };
	unsigned int words[GPOLY_WORDS];
	void (**fn)(int);
	int save_intensity;
	int depth_mask;

	fn = Draw_PolyTable(draw_glide_clip);
	save_intensity = combointensity;
	depth_mask = 1;

	if (dp->textured)
		combointensity = dp->rgb[0];

	if (flags & (GLIDEPOLY_DECAL | GLIDEPOLY_BACKDROP))
	{
		grDepthBiasLevel((flags & GLIDEPOLY_BACKDROP) ? DRAW_BACKDROP_BIAS : DRAW_DECAL_BIAS);
		depth_mask = EnableDepthMask(0);
	}

	Draw_BuildPoly(dp, fwd, words);
	polyblock = (int)(size_t)words;
	fn[words[0] & 0x1F](trans);

	if (flags & GLIDEPOLY_TWOSIDED)
	{
		Draw_BuildPoly(dp, dp->n == 4 ? rev4 : rev3, words);
		polyblock = (int)(size_t)words;
		fn[words[0] & 0x1F](trans);
	}

	if (flags & (GLIDEPOLY_DECAL | GLIDEPOLY_BACKDROP))
	{
		grDepthBiasLevel(0);
		EnableDepthMask(depth_mask);
	}

	combointensity = save_intensity;
}

// [A]
// NOTE: [A] psx-pc: the transform the PSX callers of PlotMDL_less_than_128 load into the GTE, for
// the PC drawing: obj the model's rotation in the world (the PSX MulMatrix0(inv_camera_matrix,
// obj) + ISetRotMatrix; NULL: the camera alone), wx..wz its world position (the PSX gte_ldtr of
// pos - camera turned by inv_camera_matrix). Used by the next PlotMDL_less_than_128.
void SetModelDrawObject(const IMATRIX *obj, int wx, int wy, int wz)
{
	Draw_ObjectMatrix(obj, &plot_matrix);
	Draw_WorldViewPos(wx, wy, wz, &plot_view);
	plot_set = 1;
}

// [A]
// NOTE: [A] psx-pc: as SetModelDrawObject with a rotation already in view space (the PSX
// ISetRotMatrix of a matrix not multiplied by the camera: the smashables); also the rotation of
// the next Asm_PlotSprite.
void SetModelDrawView(const IMATRIX *view, int wx, int wy, int wz)
{
	Draw_ViewMatrix(view, &plot_matrix);
	Draw_WorldViewPos(wx, wy, wz, &plot_view);
	plot_set = 1;
}

/* Sprite shadows: the sprite quad laid flat on the ground (x = vz - vy, z = vx), drawn black
   and additive-semitransparent behind the near part of the OT. */
#define SPRITE_SHADOW_OT		256		/* the OT index offset (0x400 bytes) */

// [A] a sprite vertex flattened onto the ground
static void Spr_ShadowVertex(SVECTOR *out, SVECTOR *v)
{
	out->vx = v->vz - v->vy;
	out->vy = 0;
	out->vz = v->vx;
}

// [A]
// NOTE: [A] psx-pc: the shadow quad of a sprite polygon on the PC drawing (DrawGlidePoly, the
// transform DrawSpriteShadows set up: the camera rotation at the sprite position): the 4 vertices
// flattened, in perimeter order v0 v1 v2 v3 (the prims of addSpriteShadow / addSubdivSpriteShadow
// are this quad), black, the semi-transparency of the page's ABR, lying on the ground drawn before
// (GLIDEPOLY_DECAL), both windings (the PSX did not test the facing).
// NOTE: [A] psx-pc: the PSX blends only the texels with the STP bit and draws the others opaque
// black; the PC has no STP bit (package T): all the texels drawn blend.
static void Spr_ShadowGlide(POLYFT4LIT *poly, SVECTOR *verts)
{
	SVECTOR v[4];
	DRAW_POLY dp;
	int i;

	Spr_ShadowVertex(&v[0], &verts[poly->v0]);
	Spr_ShadowVertex(&v[1], &verts[poly->v1]);
	Spr_ShadowVertex(&v[2], &verts[poly->v2]);
	Spr_ShadowVertex(&v[3], &verts[poly->v3]);

	memset(&dp, 0, sizeof(dp));
	dp.n = 4;
	dp.textured = 1;
	dp.tset = poly->texture_set;
	dp.tex = *(unsigned short *)&poly->texture_id;
	dp.uv[0] = *(unsigned short *)&poly->uv0;
	dp.uv[1] = *(unsigned short *)&poly->uv1;
	dp.uv[2] = *(unsigned short *)&poly->uv2;
	dp.uv[3] = *(unsigned short *)&poly->uv3;

	for (i = 0; i < 4; i++)
		dp.vi[i] = i;

	input_vertices_ptr = v;
	DrawGlidePoly(&dp, GlideAbrTrans(texture_pages[poly->texture_set]), GLIDEPOLY_TWOSIDED | GLIDEPOLY_DECAL);

	/* the next quad's vertices are other ones under the same indices */
	current_vertex_computed_value++;
}


#if 0
// the PSX prim of the shadow (Spr_ShadowPoly of the PSX code below)
static void Spr_ShadowPoly(POLY_FT4 *p, unsigned short uv0, unsigned short uv1, unsigned short uv2,
	unsigned short uv3, unsigned short clut, unsigned short tpage)
{
	setPolyFT4(p);
	setSemiTrans(p, 1);
	setRGB0(p, 0, 0, 0);
	*(unsigned short *)&p->u0 = uv0;
	p->clut = clut;
	*(unsigned short *)&p->u1 = uv1;
	p->tpage = tpage;
	*(unsigned short *)&p->u2 = uv2;
	p->pad1 = 0;
	*(unsigned short *)&p->u3 = uv3;
	p->pad2 = 0;
}
#endif

/* addSubdivSpriteShadow: the two halves of the quad, by the screen points
   A B C D, mid(A, B), mid(C, D) */
static const int spr_shadow_quads[2][4] =	/* 0x890DC */
{
	{ 0, 3, 4, 5 },
	{ 4, 5, 1, 2 }
};

// [0x2BDB0] [D] [A]
// A near sprite's shadow, split in two quads across the middle (less affine warping). Draws to
// current; returns 0.
// NOTE: the original computes the midpoints' vz ((A.vz + B.vz) / 2, (C.vz + D.vz) / 2), then
// overwrites them with 0, so the midpoints are (avg vx, 0, 0); kept (for a sprite symmetric in
// x the averages are 0 anyway).
// NOTE: the clut index is the halfword texture_id | spare << 8, as the original's lhu.
// NOTE: [A] psx-pc: on the PC drawing the quad A D B C is drawn once (the halves are the split of
// that quad for the PSX rasteriser) by Spr_ShadowGlide, with the transform the caller
// (DrawSpriteShadows, BeginGlideModel) set up; the midpoints and their uvs are not made.
BOOL addSubdivSpriteShadow(POLYFT4LIT *poly, SVECTOR *verts)
{
	Spr_ShadowGlide(poly, verts);
	return 0;
#if 0
	SVECTOR v[6];
	unsigned int xy[6];
	int z[6];
	unsigned short uv[6];
	unsigned char *uvb;
	unsigned char *src;
	unsigned short clut, tpage;
	const int *idx;
	POLY_FT4 *p;
	int i, otz;

	clut = texture_cluts[poly->texture_set][*(unsigned short *)&poly->texture_id];
	tpage = texture_pages[poly->texture_set];

	Spr_ShadowVertex(&v[0], &verts[poly->v0]);
	Spr_ShadowVertex(&v[1], &verts[poly->v1]);
	Spr_ShadowVertex(&v[2], &verts[poly->v2]);
	Spr_ShadowVertex(&v[3], &verts[poly->v3]);

	gte_ldv3(&v[0], &v[1], &v[2]);
	gte_rtpt();

	v[4].vx = (v[0].vx + v[1].vx) >> 1;
	v[4].vy = 0;
	v[4].vz = 0;
	v[5].vx = (v[2].vx + v[3].vx) >> 1;
	v[5].vy = 0;
	v[5].vz = 0;

	gte_stsxy3(&xy[0], &xy[1], &xy[2]);
	gte_stsz3(&z[0], &z[1], &z[2]);

	gte_ldv3(&v[3], &v[4], &v[5]);
	gte_rtpt();

	/* the uvs, and the per-byte averages of uv0/uv1 and uv2/uv3 */
	src = (unsigned char *)&poly->uv0;
	uvb = (unsigned char *)uv;

	for (i = 0; i < 8; i++)
		uvb[i] = src[i];

	uvb[8] = (uvb[0] + uvb[2]) >> 1;
	uvb[9] = (uvb[1] + uvb[3]) >> 1;
	uvb[10] = (uvb[4] + uvb[6]) >> 1;
	uvb[11] = (uvb[5] + uvb[7]) >> 1;

	gte_stsxy3(&xy[3], &xy[4], &xy[5]);
	gte_stsz3(&z[3], &z[4], &z[5]);

	for (i = 0; i < 2; i++)
	{
		idx = spr_shadow_quads[i];
		p = (POLY_FT4 *)current->primptr;

		Spr_ShadowPoly(p, uv[idx[0]], uv[idx[1]], uv[idx[2]], uv[idx[3]], clut, tpage);
		*(unsigned int *)&p->x0 = xy[idx[0]];
		*(unsigned int *)&p->x1 = xy[idx[1]];
		*(unsigned int *)&p->x2 = xy[idx[2]];
		*(unsigned int *)&p->x3 = xy[idx[3]];

		otz = (z[idx[0]] + z[idx[1]] + z[idx[2]] + z[idx[3]]) >> 5;
		addPrim(current->ot + otz + SPRITE_SHADOW_OT, p);
		current->primptr += sizeof(POLY_FT4);
	}

	return 0;
#endif
}

// [0x2C29C] [D] [A]
// A far sprite's shadow, one quad. Draws to current; returns the prim's x1 field.
// NOTE: the screen points are A -> x3, C D B -> x0 x1 x2; the OT index from B's depth; the clut
// index is the halfword texture_id | spare << 8, as the original's lhu.
// NOTE: the returned pointer is what the original leaves in $v0 (the caller ignores it).
// NOTE: [A] psx-pc: on the PC drawing the quad (C D A B in the prim's perimeter, the same as
// v0 v1 v2 v3) is drawn by Spr_ShadowGlide with the transform the caller (DrawSpriteShadows,
// BeginGlideModel) set up; returns NULL (there is no prim; the caller ignores it).
char *addSpriteShadow(POLYFT4LIT *poly, SVECTOR *verts)
{
	Spr_ShadowGlide(poly, verts);
	return NULL;
#if 0
	SVECTOR a, b, c, d;
	POLY_FT4 *p;
	unsigned short clut, tpage;
	int z;

	Spr_ShadowVertex(&a, &verts[poly->v0]);
	Spr_ShadowVertex(&b, &verts[poly->v1]);
	Spr_ShadowVertex(&c, &verts[poly->v2]);
	Spr_ShadowVertex(&d, &verts[poly->v3]);

	gte_ldv0(&a);
	gte_rtps();

	p = (POLY_FT4 *)current->primptr;
	gte_stsxy(&p->x3);

	gte_ldv3(&c, &d, &b);
	gte_rtpt();

	clut = texture_cluts[poly->texture_set][*(unsigned short *)&poly->texture_id];
	tpage = texture_pages[poly->texture_set];
	Spr_ShadowPoly(p, *(unsigned short *)&poly->uv2, *(unsigned short *)&poly->uv3,
		*(unsigned short *)&poly->uv1, *(unsigned short *)&poly->uv0, clut, tpage);

	gte_stsz(&z);
	addPrim(current->ot + (z >> 3) + SPRITE_SHADOW_OT, p);
	current->primptr += sizeof(POLY_FT4);

	gte_stsxy3(&p->x0, &p->x1, &p->x2);

	return (char *)&p->x1;
#endif
}

// [0x2C688] [D]
// NOTE: asm fragment of Asm_PlotSprite: SXY0-SXY2 stored to 3 words at $v0; inline there.

// [0x2C694] [D]
// NOTE: asm fragment of Asm_PlotSprite: V0-V2 from the 3 vertices at $v1; inline there.

// [0x2C6B0] [D]
// NOTE: asm fragment of Asm_PlotSprite: tpage and clut of a poly's first word (the same as
// Tile_GetPolyTPage); inline there (SPR_TPAGE, SPR_CLUT).
#define SPR_TPAGE(w0)	texture_pages[((w0) >> 8) & 0xFF]
#define SPR_CLUT(w0)	texture_cluts[0][(((w0) >> 8) & 0xFF) * 32 + (((w0) >> 16) & 0x7F)]	/* flat, as the original */

// [0x2C6DC] [D] [A]
// NOTE: a sprite: the model's 4 (or 8: two quads) vertices through the face-camera rotation set
// by the caller at cop->pos - camera (left by FrustrumCheck in $t3..$t5, here frustrum_delta),
// into POLY_FT4s coloured by scratchpad colours[0]. Not drawn nearer than 100; the TR (view
// position) is set anyway, the caller reads its depth. yang 48: a fixed far OT slot (0x3E68).
// The poly words: 0 tpage/clut, 2 uv2 uv3, 3 uv1 uv0 (5, 7, 8 for the second quad).
// NOTE: ot is an OTTYPE list (the original indexes it in bytes: otz & 0xFFFC).
// NOTE: [A] psx-pc: on the PC drawing (the sprites of the map are polydraw's DrawSpriteModel by
// object.c; this one draws the smashable sprites): the sprite drawn by DrawSpriteModel at the
// object's world position (camera + frustrum_delta), FrustrumCheckFar for the clip mode, under the
// rotation the caller loads into the GTE on the PSX (SetModelDrawView of the smashables; without
// one the face-camera rotation of DrawMapPSX, face_camera = camera x face_camera_work). The view z
// test (lcir of frustrum_delta) is kept; the OT slot (yang 48) is not
// used. The colour is DrawSpriteModel's (the tile colour 0: 0x808080, NightAmbient at night or in
// the rain), the value the callers put in scratchpad colours[0]. prim is returned unchanged.
char *Asm_PlotSprite(MODEL *model, char *prim, unsigned int *ot, int yang)
{
	MATRIX drawmat;
	VECTOR4 fview;
	int view[3];

	Draw_MulVec(&inv_camera_matrix, frustrum_delta.vx, frustrum_delta.vy, frustrum_delta.vz, NULL, view);

	if (plot_set)
		drawmat = plot_matrix;
	else
		Draw_ObjectMatrix(&face_camera_work, &drawmat);

	plot_set = 0;

	if (view[2] - 100 <= 0)
		return prim;

	Draw_WorldViewPos(camera_position.vx + frustrum_delta.vx, camera_position.vy + frustrum_delta.vy,
		camera_position.vz + frustrum_delta.vz, &fview);

	if (Draw_BeginModel(&drawmat, &fview, (float)model->bounding_sphere, (SVECTOR *)model->vertices))
	{
		DrawSpriteModel(model, draw_glide_clip);
		Draw_EndModel();
	}

	return prim;
#if 0
	SVECTOR *verts;
	unsigned int *poly;
	OTTYPE *entry;
	POLY_FT4 *p;
	unsigned int sxy0, sxy1, sxy2;
	unsigned int sxy4, sxy5, sxy6;
	unsigned short tpage, clut;
	int z;
	int otz;

	MTC2(frustrum_delta.vx, 9);
	MTC2(frustrum_delta.vy, 10);
	MTC2(frustrum_delta.vz, 11);
	gte_lcir();
	verts = (SVECTOR *)model->vertices;
	CTC2(MFC2(9), 5);
	CTC2(MFC2(10), 6);
	z = MFC2_S(11);
	CTC2(z, 7);
	if (z - 100 <= 0)
		return prim;

	gte_ldv3(&verts[0], &verts[1], &verts[2]);
	gte_rtpt();
	otz = yang == 48 ? 0x3E68 : z >> 1;
	entry = (OTTYPE *)ot + ((otz & 0xFFFC) >> 2);
	poly = (unsigned int *)model->poly_block;
	sxy0 = MFC2(12);
	sxy1 = MFC2(13);
	sxy2 = MFC2(14);

	if ((model->num_vertices & 4) == 0)
	{
		/* two quads: vertices 4-7 (poly words 5, 7, 8) first, under vertices 0-3 */
		gte_ldv3(&verts[4], &verts[5], &verts[6]);
		gte_rtpt();
		tpage = SPR_TPAGE(poly[5]);
		clut = SPR_CLUT(poly[5]);
		sxy4 = MFC2(12);
		sxy5 = MFC2(13);
		sxy6 = MFC2(14);
		/* V1 keeps vertex 5: SXY0 is vertex 7 */
		gte_ldv0(&verts[7]);
		gte_ldv2(&verts[3]);
		gte_rtpt();

		p = (POLY_FT4 *)prim;
		setPolyFT4(p);
		*(unsigned int *)&p->r0 = scratchpad.plot.colours[0];
		*(unsigned int *)&p->x0 = sxy5;
		*(unsigned int *)&p->x1 = sxy4;
		*(unsigned int *)&p->x2 = sxy6;
		*(unsigned int *)&p->x3 = MFC2(12);
		*(unsigned short *)&p->u0 = poly[7] >> 16;
		*(unsigned short *)&p->u1 = poly[7];
		*(unsigned int *)&p->u2 = poly[8];		/* pad1 = the high half, as the original */
		*(unsigned int *)&p->u3 = poly[8] >> 16;
		p->clut = clut;
		p->tpage = tpage;
		addPrim(entry, p);
		prim += sizeof(POLY_FT4);
	}
	else
	{
		gte_ldv0(&verts[3]);
		gte_rtps();
	}

	tpage = SPR_TPAGE(poly[0]);
	clut = SPR_CLUT(poly[0]);
	p = (POLY_FT4 *)prim;
	setPolyFT4(p);
	*(unsigned int *)&p->r0 = scratchpad.plot.colours[0];
	*(unsigned int *)&p->x0 = MFC2(14);
	*(unsigned int *)&p->x1 = sxy2;
	*(unsigned int *)&p->x2 = sxy0;
	*(unsigned int *)&p->x3 = sxy1;
	*(unsigned short *)&p->u0 = poly[3] >> 16;
	*(unsigned short *)&p->u1 = poly[3];
	*(unsigned int *)&p->u2 = poly[2];		/* pad1 = the high half, as the original */
	*(unsigned int *)&p->u3 = poly[2] >> 16;
	p->clut = clut;
	p->tpage = tpage;
	addPrim(entry, p);
	return prim + sizeof(POLY_FT4);
#endif
}

// [0x2DCAC] [D] [A]
/* Draws a model with the current GTE matrix: the vertices are transformed into
   scratchpad.model.verts/depth, then each polygon goes to its PolygonDrawFunction handler. */
// NOTE: [A] psx-pc: on the PC drawing, with the transform the caller gave by SetModelDrawObject /
// SetModelDrawView (what the PSX caller loads into the GTE): FrustrumCheckFar for the clip mode,
// the polygons through the generic Glide tables of polydraw.c by the type & 0x1F (the PSX table
// PolygonDrawFunction), as object.c DrawGenericPolys. The screen points and depths of the
// scratchpad (the OT) are not made. A caller without that transform draws nothing (every
// caller gives one).
void PlotMDL_less_than_128(MODEL *model)
{
	if (!plot_set)
		return;

	plot_set = 0;
	Draw_GenericModel(model, &plot_matrix, &plot_view, 0x1F);
#if 0
	SVECTOR *vertices;
	DVECTOR *verts;
	short *depth;
	unsigned char *poly_block;
	int i, n, type;
	int z0, z1, z2;

	vertices = (SVECTOR *)model->vertices;
	verts = scratchpad.model.verts;
	depth = scratchpad.model.depth;
	n = model->num_vertices;

	/* three vertices at a time */
	for ( i = 0; i + 3 <= n; i += 3 )
	{
		gte_ldv3(&vertices[i], &vertices[i + 1], &vertices[i + 2]);
		gte_rtpt();
		gte_stsxy3(&verts[i], &verts[i + 1], &verts[i + 2]);
		gte_stsz3(&z0, &z1, &z2);
		depth[i] = z0 >> 3;
		depth[i + 1] = z1 >> 3;
		depth[i + 2] = z2 >> 3;
	}

	/* the last one or two */
	for ( ; i < n; i++ )
	{
		gte_ldv0(&vertices[i]);
		gte_rtps();
		gte_stsxy(&verts[i]);
		gte_stsz(&z0);
		depth[i] = z0 >> 3;
	}

	poly_block = (unsigned char *)model->poly_block;
	scratchpad.model.model = model;
	scratchpad.model.depth_ptr = scratchpad.model.depth;

	for ( i = 0; i < model->num_polys; i++ )
	{
		type = *poly_block & 0x1F;
		scratchpad.model.poly = poly_block;
		PolygonDrawFunction[type]();
		poly_block += PolySizes[type];
	}
#endif
}

// [0x2E230] [D] [A]
// Draws a model at pos with matrix (relative to the camera): the vertices are transformed into
// scratchpad.model.verts/depth (zBias added to each depth), then each polygon goes to its
// PolygonDrawFunction handler, or with gCarPalette set to modelPolyDrawFuncs (the car low
// detail models, poly[0] & 7). gTempCarUVPtr steps once per polygon.
// NOTE: the original writes each triple's depths one loop pass late from the stack, so with
// fewer than three vertices it also writes three stale shorts just before
// scratchpad.model.depth; that write is left out here. A single leftover vertex gets its depth
// without zBias, as in the original.
// NOTE: [A] psx-pc: on the PC drawing as the PC DrawObject: the draw matrix is matrix times the
// camera in float, the translation the caller's view space pos (without the PSX aspect; the world
// position of RenderModelWorld when given), FrustrumCheckFar of its world position for the clip
// mode, the polygons through the generic Glide tables of polydraw.c by the type byte (the PSX
// table PolygonDrawFunction). zBias and the depths only order the OT: not used. gTempCarUVPtr
// steps once per polygon and transparent is cleared, as on the PSX. The car low detail models
// (gCarPalette set: the PSX table modelPolyDrawFuncs, the palette cluts and dent uvs of
// DrawPOLYGT3_CAR / DrawPOLYGT4_CAR) do not come here: DrawCar draws them by object.c
// DrawCarLowModel.
void RenderModel(MODEL *model, IMATRIX *matrix, IVECTOR *pos, int zBias)
{
	MATRIX drawmat;
	VECTOR4 view;

	Draw_ObjectMatrix(matrix, &drawmat);

	if (draw_model_world != NULL)
		Draw_WorldViewPos(draw_model_world->vx, draw_model_world->vy, draw_model_world->vz, &view);
	else
		Draw_PsxViewPos(pos, &view);

	Draw_GenericModel(model, &drawmat, &view, 0xFF);

	gTempCarUVPtr += model->num_polys;
	/* NOTE: the original clears only the low byte (sb) of the int; the flag is 0 or 1 */
	transparent = 0;
#if 0
	SVECTOR *vertices;
	DVECTOR *verts;
	short *depth;
	unsigned char *poly_block;
	IMATRIX combined;
	int i, n;
	int z0, z1, z2;

	verts = scratchpad.model.verts;
	depth = scratchpad.model.depth;

	gte_ldtr(pos->vx, pos->vy, pos->vz);
	MulMatrix0(&inv_camera_matrix, matrix, &combined);
	ISetRotMatrix(&combined);

	vertices = (SVECTOR *)model->vertices;
	n = model->num_vertices;

	/* three vertices at a time */
	for (i = 0; i + 3 <= n; i += 3)
	{
		gte_ldv3(&vertices[i], &vertices[i + 1], &vertices[i + 2]);
		gte_rtpt();
		gte_stsxy3(&verts[i], &verts[i + 1], &verts[i + 2]);
		gte_stsz3(&z0, &z1, &z2);
		depth[i] = (z0 >> 3) + zBias;
		depth[i + 1] = (z1 >> 3) + zBias;
		depth[i + 2] = (z2 >> 3) + zBias;
	}

	/* the last one or two */
	if (n - i == 1)
	{
		gte_ldv0(&vertices[i]);
		gte_rtps();
		gte_stsxy(&verts[i]);
		gte_stsz(&z0);
		depth[i] = z0 >> 3;
	}
	else if (n - i == 2)
	{
		gte_ldv0(&vertices[i]);
		gte_rtps();
		gte_stsxy(&verts[i]);
		gte_stsz(&z0);
		depth[i] = (z0 >> 3) + zBias;

		gte_ldv0(&vertices[i + 1]);
		gte_rtps();
		gte_stsxy(&verts[i + 1]);
		gte_stsz(&z0);
		depth[i + 1] = (z0 >> 3) + zBias;
	}

	poly_block = (unsigned char *)model->poly_block;
	scratchpad.model.model = model;
	scratchpad.model.depth_ptr = scratchpad.model.depth;

	if (gCarPalette != 0)
	{
		for (i = 0; i < model->num_polys; i++)
		{
			scratchpad.model.poly = poly_block;

			if (modelPolyDrawFuncs[*poly_block & 7] != NULL)
				modelPolyDrawFuncs[*poly_block & 7]();

			gTempCarUVPtr++;
			poly_block += PolySizes[*poly_block];
		}
	}
	else
	{
		for (i = 0; i < model->num_polys; i++)
		{
			scratchpad.model.poly = poly_block;

			if (PolygonDrawFunction[*poly_block] != NULL)
				PolygonDrawFunction[*poly_block]();

			gTempCarUVPtr++;
			poly_block += PolySizes[*poly_block];
		}
	}

	/* NOTE: the original clears only the low byte (sb) of the int; the flag is 0 or 1 */
	transparent = 0;
#endif
}

/* DrawEventModel: the average depth from which an event model is not drawn, and from which its
   depths are pulled in to stay inside the OT */
#define EVENT_MODEL_MAX_DEPTH	4825
#define EVENT_MODEL_FAR_DEPTH	3525

// [0x2E6B8] [D] [A]
// Draws an event model (the bridges, the rotor) at pos with matrix (relative to the camera), like
// RenderModel without zBias: the vertices are transformed into scratchpad.model.verts/depth,
// then each polygon goes to its PolygonDrawFunction handler; gTempCarUVPtr steps once per
// polygon. Not drawn (returns 0) when the average depth is EVENT_MODEL_MAX_DEPTH or more; from
// EVENT_MODEL_FAR_DEPTH on, all depths are moved so that the average is EVENT_MODEL_FAR_DEPTH - 1.
// Returns 1 when drawn.
// NOTE: as in RenderModel, the original writes each triple's depths one loop pass late from the
// stack; with fewer than three vertices it also writes (and sums) three stale shorts just before
// scratchpad.model.depth; that is left out here. A single leftover vertex is not added to the
// depth sum, as in the original (the sum is still divided by all the vertices).
// NOTE: the original passes 1 to the handlers in $a0; they take no arguments.
// NOTE: [A] psx-pc: on the PC drawing as RenderModel (the draw matrix of matrix, the view space pos
// or the world position of DrawEventModelWorld, FrustrumCheckFar, the generic Glide tables by the
// type byte). The PSX cull by the average depth stays: the screen z of each vertex as the GTE rtps
// gives it (TRZ + row 3 of inv_camera_matrix x matrix, limited to 0..0xFFFF), >> 3, summed and
// divided as on the PSX; the pull-in of the far depths only kept the OT index in range: not used.
int DrawEventModel(MODEL *model, IMATRIX *matrix, IVECTOR *pos)
{
	SVECTOR *vertices;
	IMATRIX combined;
	MATRIX drawmat;
	VECTOR4 view;
	int i, n;
	int z;
	int sum;

	Draw_MulMatrix0(&inv_camera_matrix, matrix, &combined);

	vertices = (SVECTOR *)model->vertices;
	n = model->num_vertices;
	sum = 0;

	for (i = 0; i < n; i++)
	{
		/* a single leftover vertex is not summed */
		if (i == n - 1 && n % 3 == 1)
			break;

		z = (int)(((long long)pos->vz * 4096 + (long long)combined.m[2][0] * vertices[i].vx
			+ (long long)combined.m[2][1] * vertices[i].vy + (long long)combined.m[2][2] * vertices[i].vz) >> 12);

		if (z < 0)
			z = 0;
		else if (z > 0xFFFF)
			z = 0xFFFF;

		sum += z >> 3;
	}

	/* NOTE: [A] psx-pc: a model without vertices (the PSX would divide by 0) is not drawn */
	if (n == 0)
		return 0;

	sum /= n;

	if (sum >= EVENT_MODEL_MAX_DEPTH)
		return 0;

	Draw_ObjectMatrix(matrix, &drawmat);

	if (draw_model_world != NULL)
		Draw_WorldViewPos(draw_model_world->vx, draw_model_world->vy, draw_model_world->vz, &view);
	else
		Draw_PsxViewPos(pos, &view);

	Draw_GenericModel(model, &drawmat, &view, 0xFF);

	gTempCarUVPtr += model->num_polys;

	return 1;
#if 0
	SVECTOR *vertices;
	DVECTOR *verts;
	short *depth;
	unsigned char *poly_block;
	IMATRIX combined;
	int i, n;
	int z0, z1, z2;
	int sum;

	verts = scratchpad.model.verts;
	depth = scratchpad.model.depth;
	sum = 0;

	gte_ldtr(pos->vx, pos->vy, pos->vz);
	MulMatrix0(&inv_camera_matrix, matrix, &combined);
	ISetRotMatrix(&combined);

	vertices = (SVECTOR *)model->vertices;
	n = model->num_vertices;

	/* three vertices at a time */
	for (i = 0; i + 3 <= n; i += 3)
	{
		gte_ldv3(&vertices[i], &vertices[i + 1], &vertices[i + 2]);
		gte_rtpt();
		gte_stsxy3(&verts[i], &verts[i + 1], &verts[i + 2]);
		gte_stsz3(&z0, &z1, &z2);
		depth[i] = z0 >> 3;
		depth[i + 1] = z1 >> 3;
		depth[i + 2] = z2 >> 3;
		sum += depth[i] + depth[i + 1] + depth[i + 2];
	}

	/* the last one or two */
	if (n - i == 1)
	{
		gte_ldv0(&vertices[i]);
		gte_rtps();
		gte_stsxy(&verts[i]);
		gte_stsz(&z0);
		depth[i] = z0 >> 3;
	}
	else if (n - i == 2)
	{
		gte_ldv0(&vertices[i]);
		gte_rtps();
		gte_stsxy(&verts[i]);
		gte_stsz(&z0);
		depth[i] = z0 >> 3;
		sum += depth[i];

		gte_ldv0(&vertices[i + 1]);
		gte_rtps();
		gte_stsxy(&verts[i + 1]);
		gte_stsz(&z0);
		depth[i + 1] = z0 >> 3;
		sum += depth[i + 1];
	}

	sum /= model->num_vertices;

	if (sum >= EVENT_MODEL_MAX_DEPTH)
		return 0;

	if (sum >= EVENT_MODEL_FAR_DEPTH)
	{
		for (i = 0; i < model->num_vertices; i++)
			depth[i] += EVENT_MODEL_FAR_DEPTH - 1 - sum;
	}

	poly_block = (unsigned char *)model->poly_block;
	scratchpad.model.model = model;
	scratchpad.model.depth_ptr = scratchpad.model.depth;

	for (i = 0; i < model->num_polys; i++)
	{
		scratchpad.model.poly = poly_block;

		if (PolygonDrawFunction[*poly_block] != NULL)
			PolygonDrawFunction[*poly_block]();

		gTempCarUVPtr++;
		poly_block += PolySizes[*poly_block];
	}

	return 1;
#endif
}

// [A]
// NOTE: [A] psx-pc: RenderModel with the float translation from the world: pos is the view-space
// position the PSX code passes (kept for the integer results), world the model's world position. For the callers that have it (low-detail cars, hubcaps, heads).
void RenderModelWorld(MODEL *model, IMATRIX *matrix, IVECTOR *pos, const IVECTOR *world, int zBias)
{
	draw_model_world = world;
	RenderModel(model, matrix, pos, zBias);
	draw_model_world = NULL;
}

// [A]
// NOTE: [A] psx-pc: DrawEventModel with the world position, as RenderModelWorld.
int DrawEventModelWorld(MODEL *model, IMATRIX *matrix, IVECTOR *pos, const IVECTOR *world)
{
	int drawn;

	draw_model_world = world;
	drawn = DrawEventModel(model, matrix, pos);
	draw_model_world = NULL;
	return drawn;
}

// [A]
// NOTE: [A] psx-pc: a model of the rear view mirror (game/event.c DrawMirrorEvents): matrix the
// PSX rotation of the model into the world, world its world position; drawn as RenderModel /
// DrawEventModel draw it (Draw_GenericModel, the PC frustum of the mirror's camera) without their
// writes to the game globals (gTempCarUVPtr, transparent). far: DrawEventModel's depth limit,
// tested on the view z of the position (the PSX averages the depths of the vertices).
int DrawMirrorModel(MODEL *model, IMATRIX *matrix, const IVECTOR *world, int far)
{
	MATRIX drawmat;
	VECTOR4 view;

	Draw_WorldViewPos(world->vx, world->vy, world->vz, &view);

	if (far && view.vz >= (float)(EVENT_MODEL_MAX_DEPTH << 3))
		return 0;

	Draw_ObjectMatrix(matrix, &drawmat);

	return Draw_GenericModel(model, &drawmat, &view, 0xFF);
}

/* DrawShinyObjects: the window reflections */
#define SHINY_U_ORIGIN		1125	/* model x -> u: (x + 1125) / 64 */
#define SHINY_U_SHIFT		6
#define SHINY_V_ORIGIN		800		/* model y -> v: (y + 800) / 32 */
#define SHINY_V_SHIFT		5
#define SHINY_SCROLL_MASK	0x3F	/* the camera scroll of the uvs, 0..63 */
#define SHINY_SCREEN_RIGHT	512		/* drawn when a corner is at x <= 512 */
#define SHINY_OT_BIAS		20		/* added to OTZ / 2 */
#define SHINY_OT_MIN		10		/* not drawn nearer */
#define SHINY_UNDERLAY		20		/* the subtracted grey under the reflection */
#define SHINY_TINT_RG		30		/* the reflection colour */
#define SHINY_TINT_B		34
#define SHINY_MODE_TPAGE	0x40	/* the DR_MODE tpage: semitransparency 2 (subtract) for the underlay */
#define SHINY_YANG_X		0x20	/* yang bit: the uvs scroll with camera x, else with camera z */

// [A] a model coordinate -> its shiny u/v (C division, as the original's rounding)
#define SHINY_U(x, off)		((off) + ((x) + SHINY_U_ORIGIN) / (1 << SHINY_U_SHIFT))
#define SHINY_V(y, off)		((off) + ((y) + SHINY_V_ORIGIN) / (1 << SHINY_V_SHIFT))

// [0x2EB94] [D] [A]
// The window reflections: the shiny objects DrawMap collected in transparent_buffer. The
// first polygon of each model gets a subtracted grey underlay (POLY_F3/F4) and the
// ShinyTexturePage reflection on top (POLY_FT3/FT4, additive), behind a DR_MODE that sets the
// underlay's subtract mode; the uvs come from the model x/y and scroll with the camera.
// NOTE: the matrix, translation, scroll and texture are set up only for the first object (as in
// the original); the others are drawn with them too.
// NOTE: the original keeps the screen points, uvs and scroll in the scratchpad
// (SCRATCHPAD.shiny: verts, uv, u_offset/v_offset); locals here.
// NOTE: [A] psx-pc: on the PC drawing (DrawTransparentObjects of DrawMap calls it with its trans
// objects in transparent_buffer): each object at its own matrixtable[yang] and position
// (BeginGlideModel), with its own uv scroll - the PSX set these up for the first object only, which
// its 19 x 19 window got away with; the PC draw distance collects several. Its first polygon (the
// model's vertices 0-2 or 0-3) is drawn as the PSX made it: the grey underlay (one colour,
// subtractive: the DR_MODE's ABR 2, the PC B * (1 - F) for the PSX B - F), then the reflection of
// ShinyTexturePage (textured, the tint as its colour, additive), both lying on the windows drawn
// before (GLIDEPOLY_DECAL) and in both windings (the PSX did not test the facing). The PSX screen
// tests (all corners left of 0 or right of 512, the OT index below 10) are polydraw's off screen
// test and the frustum here.
void DrawShinyObjects(int count)
{
	CELL_OBJECT **list;
	CELL_OBJECT *cop;
	MODEL *model;
	SVECTOR *verts;
	DRAW_POLY under;
	DRAW_POLY shine;
	int u_offset, v_offset;
	int index, k;

	list = transparent_buffer;

	memset(&under, 0, sizeof(under));
	memset(&shine, 0, sizeof(shine));

	under.rgb[0] = DRAW_RGB(SHINY_UNDERLAY, SHINY_UNDERLAY, SHINY_UNDERLAY);

	shine.textured = 1;
	shine.tset = ShinyTexturePage;
	shine.tex = 0;
	shine.rgb[0] = DRAW_RGB(SHINY_TINT_RG, SHINY_TINT_RG, SHINY_TINT_B);

	for (index = 0; index < count; index++)
	{
		cop = list[index];
		model = modelpointers[cop->type];
		verts = (SVECTOR *)model->vertices;

		if (cop->yang & SHINY_YANG_X)
			u_offset = (camera_position.vx >> 7) & SHINY_SCROLL_MASK;
		else
			u_offset = (camera_position.vz >> 7) & SHINY_SCROLL_MASK;

		v_offset = (camera_position.vy >> 5) & SHINY_SCROLL_MASK;

		if (!BeginGlideModel(&matrixtable[cop->yang], 0, cop->pos.vx, cop->pos.vy, cop->pos.vz, model->bounding_sphere, verts))
			continue;

		under.n = shine.n = (*(unsigned char *)model->poly_block & 1) ? 4 : 3;

		for (k = 0; k < under.n; k++)
		{
			under.vi[k] = shine.vi[k] = k;
			shine.uv[k] = (unsigned char)SHINY_U(verts[k].vx, u_offset) | ((unsigned char)SHINY_V(verts[k].vy, v_offset) << 8);
		}

		/* the PSX draws the DR_MODE, the underlay, then the reflection */
		DrawGlidePoly(&under, GlideAbrTrans(SHINY_MODE_TPAGE), GLIDEPOLY_TWOSIDED | GLIDEPOLY_DECAL);
		DrawGlidePoly(&shine, GlideAbrTrans(TPAGE_SEMITRANS_ADD), GLIDEPOLY_TWOSIDED | GLIDEPOLY_DECAL);

		EndGlideModel();
	}
#if 0
	CELL_OBJECT **list;
	CELL_OBJECT *cop;
	MODEL *model;
	SVECTOR *verts;
	unsigned char *poly_block;
	DVECTOR sxy[4];
	unsigned char uv[4][2];
	int u_offset, v_offset;
	unsigned short clut, tpage;
	POLY_FT3 *ft3;
	POLY_F3 *f3;
	POLY_FT4 *ft4;
	POLY_F4 *f4;
	DR_MODE *mode;
	OTTYPE *ot;
	int index, otz;

	list = transparent_buffer;
	u_offset = v_offset = 0;
	clut = tpage = 0;

	for (index = 0; index < count; index++)
	{
		cop = list[index];
		model = modelpointers[cop->type];
		poly_block = (unsigned char *)model->poly_block;
		verts = (SVECTOR *)model->vertices;

		if (index == 0)
		{
			if (cop->yang & SHINY_YANG_X)
				u_offset = (camera_position.vx >> 7) & SHINY_SCROLL_MASK;
			else
				u_offset = (camera_position.vz >> 7) & SHINY_SCROLL_MASK;

			v_offset = (camera_position.vy >> 5) & SHINY_SCROLL_MASK;

			Apply_InvCameraMatrixSetTrans((IVECTOR *)&cop->pos);
			gte_SetRotMatrix((IMATRIX *)&CompoundMatrix[cop->yang]);

			clut = texture_cluts[ShinyTexturePage][0];
			tpage = texture_pages[ShinyTexturePage] | TPAGE_SEMITRANS_ADD;
		}

		gte_ldv3(&verts[0], &verts[1], &verts[2]);
		gte_rtpt();

		uv[0][0] = SHINY_U(verts[0].vx, u_offset);
		uv[1][0] = SHINY_U(verts[1].vx, u_offset);
		uv[2][0] = SHINY_U(verts[2].vx, u_offset);
		uv[0][1] = SHINY_V(verts[0].vy, v_offset);
		uv[1][1] = SHINY_V(verts[1].vy, v_offset);
		uv[2][1] = SHINY_V(verts[2].vy, v_offset);

		gte_stsxy3(&sxy[0], &sxy[1], &sxy[2]);

		if (*poly_block & 1)
		{
			/* a quad: the fourth vertex */
			gte_ldv0(&verts[3]);
			gte_rtps();

			uv[3][0] = SHINY_U(verts[3].vx, u_offset);
			uv[3][1] = SHINY_V(verts[3].vy, v_offset);

			gte_avsz4();
			gte_stsxy(&sxy[3]);

			if (sxy[0].vx < 0 && sxy[1].vx < 0 && sxy[2].vx < 0 && sxy[3].vx < 0)
				continue;

			if (sxy[0].vx > SHINY_SCREEN_RIGHT && sxy[1].vx > SHINY_SCREEN_RIGHT &&
				sxy[2].vx > SHINY_SCREEN_RIGHT && sxy[3].vx > SHINY_SCREEN_RIGHT)
				continue;
		}
		else
		{
			gte_avsz3();

			if (sxy[0].vx < 0 && sxy[1].vx < 0 && sxy[2].vx < 0)
				continue;

			if (sxy[0].vx > SHINY_SCREEN_RIGHT && sxy[1].vx > SHINY_SCREEN_RIGHT &&
				sxy[2].vx > SHINY_SCREEN_RIGHT)
				continue;
		}

		gte_stotz(&otz);
		otz = (otz >> 1) + SHINY_OT_BIAS;

		if (otz < SHINY_OT_MIN)
			continue;

		ot = current->ot + otz;

		if (*poly_block & 1)
		{
			ft4 = (POLY_FT4 *)current->primptr;
			f4 = (POLY_F4 *)(ft4 + 1);
			mode = (DR_MODE *)(f4 + 1);

			setPolyF4(f4);
			setPolyFT4(ft4);
			setSemiTrans(f4, 1);
			setSemiTrans(ft4, 1);
			setRGB0(f4, SHINY_UNDERLAY, SHINY_UNDERLAY, SHINY_UNDERLAY);
			setRGB0(ft4, SHINY_TINT_RG, SHINY_TINT_RG, SHINY_TINT_B);

			*(DVECTOR *)&ft4->x0 = sxy[0];
			*(DVECTOR *)&ft4->x1 = sxy[1];
			*(DVECTOR *)&ft4->x2 = sxy[3];
			*(DVECTOR *)&ft4->x3 = sxy[2];
			*(DVECTOR *)&f4->x0 = sxy[0];
			*(DVECTOR *)&f4->x1 = sxy[1];
			*(DVECTOR *)&f4->x2 = sxy[3];
			*(DVECTOR *)&f4->x3 = sxy[2];

			setUV4(ft4, uv[0][0], uv[0][1], uv[1][0], uv[1][1], uv[3][0], uv[3][1], uv[2][0], uv[2][1]);
			ft4->clut = clut;
			ft4->tpage = tpage;
			ft4->pad1 = 0;
			ft4->pad2 = 0;

			SetDrawMode(mode, 1, 1, SHINY_MODE_TPAGE, NULL);

			addPrim(ot, ft4);
			addPrim(ot, f4);
			addPrim(ot, mode);
			current->primptr = (char *)(mode + 1);
		}
		else
		{
			ft3 = (POLY_FT3 *)current->primptr;
			f3 = (POLY_F3 *)(ft3 + 1);
			mode = (DR_MODE *)(f3 + 1);

			setPolyF3(f3);
			setPolyFT3(ft3);
			setSemiTrans(f3, 1);
			setSemiTrans(ft3, 1);
			setRGB0(f3, SHINY_UNDERLAY, SHINY_UNDERLAY, SHINY_UNDERLAY);
			setRGB0(ft3, SHINY_TINT_RG, SHINY_TINT_RG, SHINY_TINT_B);

			*(DVECTOR *)&ft3->x0 = sxy[0];
			*(DVECTOR *)&ft3->x1 = sxy[1];
			*(DVECTOR *)&ft3->x2 = sxy[2];
			*(DVECTOR *)&f3->x0 = sxy[0];
			*(DVECTOR *)&f3->x1 = sxy[1];
			*(DVECTOR *)&f3->x2 = sxy[2];

			setUV3(ft3, uv[0][0], uv[0][1], uv[1][0], uv[1][1], uv[2][0], uv[2][1]);
			ft3->clut = clut;
			ft3->tpage = tpage;
			ft3->pad1 = 0;

			SetDrawMode(mode, 1, 1, SHINY_MODE_TPAGE, NULL);

			addPrim(ot, ft3);
			addPrim(ot, f3);
			addPrim(ot, mode);
			current->primptr = (char *)(mode + 1);
		}
	}
#endif
}

/* DrawLevel5FixedMesh: a long box of flat quads on level 5 (x -110250..192750, z near -447750),
   drawn behind everything */
#define LVL5_MESH_POINTS	12
#define LVL5_MESH_SHIFT		4		/* the camera-relative points are scaled down by 16 */
#define LVL5_MESH_X_NEAR	20000	/* the relative x is kept in near..far on the side faced */
#define LVL5_MESH_X_FAR		262000
#define LVL5_MESH_MIN_Z		701		/* a quad is drawn when all its points are this far */

static const IVECTOR lvl5_mesh_points[LVL5_MESH_POINTS] =	/* 0x89384 */
{
	{ -95250, 0, -446250 },  { -95250, 0, -449250 },  { -95250, 1500, -449250 },  { -95250, 1500, -446250 },
	{ 177750, 0, -446250 },  { 177750, 0, -449250 },  { 177750, 1500, -449250 },  { 177750, 1500, -446250 },
	{ -110250, 0, -449250 }, { -110250, 0, -446250 }, { 192750, 0, -449250 },  { 192750, 0, -446250 }
};

/* the quads: points x0 x1 x2 x3 and the colour (lvl5MeshColour0..2); 3-point ones repeat x2 */
static const unsigned char lvl5_mesh_sides[4][5] =
{
	{ 0, 1, 4, 5, 0 }, { 1, 2, 5, 6, 1 }, { 2, 3, 6, 7, 2 }, { 3, 0, 7, 4, 1 }
};

static const unsigned char lvl5_mesh_end_west[3][5] =	/* inv_camera_matrix.m[2][0] <= 0 */
{
	{ 2, 3, 8, 9, 2 }, { 1, 2, 8, 8, 2 }, { 0, 3, 9, 9, 2 }
};

static const unsigned char lvl5_mesh_end_east[3][5] =	/* inv_camera_matrix.m[2][0] > 0 */
{
	{ 6, 7, 10, 11, 2 }, { 5, 6, 10, 10, 2 }, { 4, 7, 11, 11, 2 }
};

// [A] one quad of DrawLevel5FixedMesh (the original repeats this code nine times)
// NOTE: [A] psx-pc: on the PC drawing: the POLY_F4 (rtpt / rtps of the points, the PSX order
// 0 1 2 3, perimeter 0 1 3 2) is a flat DrawGlidePoly over the points DrawLevel5FixedMesh set up.
// The box is a backdrop scaled down by 16 (so nearer than it is) that the PSX puts in the farthest
// OT entry so everything covers it: GLIDEPOLY_BACKDROP (the largest depth bias, no depth write);
// both windings, the PSX did not test the facing.
static void Lvl5MeshQuad(SVECTOR *p, const unsigned char *q)
{
	DRAW_POLY dp;
	int colour;

	colour = q[4] == 0 ? lvl5MeshColour0 : q[4] == 1 ? lvl5MeshColour1 : lvl5MeshColour2;

	if (gNight != 0)
		colour >>= 2;

	if (p[q[0]].vz < LVL5_MESH_MIN_Z || p[q[1]].vz < LVL5_MESH_MIN_Z ||
		p[q[2]].vz < LVL5_MESH_MIN_Z || p[q[3]].vz < LVL5_MESH_MIN_Z)
		return;

	memset(&dp, 0, sizeof(dp));
	dp.n = 4;
	dp.vi[0] = q[0];
	dp.vi[1] = q[1];
	dp.vi[2] = q[3];
	dp.vi[3] = q[2];
	dp.rgb[0] = colour & 0xFFFFFF;

	DrawGlidePoly(&dp, 0, GLIDEPOLY_TWOSIDED | GLIDEPOLY_BACKDROP);
#if 0
	POLY_F4 *poly;
	int colour;

	colour = q[4] == 0 ? lvl5MeshColour0 : q[4] == 1 ? lvl5MeshColour1 : lvl5MeshColour2;

	if (gNight != 0)
		colour >>= 2;

	if (p[q[0]].vz < LVL5_MESH_MIN_Z || p[q[1]].vz < LVL5_MESH_MIN_Z ||
		p[q[2]].vz < LVL5_MESH_MIN_Z || p[q[3]].vz < LVL5_MESH_MIN_Z)
		return;

	poly = (POLY_F4 *)current->primptr;

	gte_ldv3(&p[q[0]], &p[q[1]], &p[q[2]]);
	gte_rtpt();

	setPolyF4(poly);
	setRGB0(poly, colour & 0xFF, (colour >> 8) & 0xFF, (colour >> 16) & 0xFF);
	gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);

	gte_ldv0(&p[q[3]]);
	gte_rtps();

	addPrim(current->ot + OTSIZE - 1, poly);
	gte_stsxy(&poly->x3);
	current->primptr += sizeof(POLY_F4);
#endif
}

// [0x2F444] [D] [A]
// A fixed mesh on level 5 (RenderGame, near camera z < -445000, x > -123000): the 12 points
// relative to the camera (x clamped to 20000..262000 on the side faced, so the box ends stay in
// GTE range), scaled down by 16 and turned by inv_camera_matrix, then the four long sides and
// the three quads of the end faced are drawn flat, in the farthest OT entry; darker at night.
// NOTE: the original returns whatever is in $v0 (current, or a compare result); the caller
// ignores it. Here current.
// NOTE: [A] psx-pc: on the PC drawing: ISetRotMatrix / gte_ldtr are the draw matrix of
// fixedMeshMatrix (a rotation in view space, Draw_ViewMatrix) and the translation dummy (a PSX
// view position) of Draw_BeginModel over the points (already in PSX view space); no frustum check
// (the PSX has none), the screen clipping on.
DB *DrawLevel5FixedMesh(void)
{
	SVECTOR p[LVL5_MESH_POINTS];
	MATRIX drawmat;
	VECTOR4 view;
	IVECTOR v;
	const unsigned char (*end)[5];
	int i;

	for (i = 0; i < LVL5_MESH_POINTS; i++)
	{
		v.vx = lvl5_mesh_points[i].vx - camera_position.vx;
		v.vy = lvl5_mesh_points[i].vy - camera_position.vy;
		v.vz = lvl5_mesh_points[i].vz - camera_position.vz;

		if (inv_camera_matrix.m[2][0] > 0)
		{
			if (v.vx > LVL5_MESH_X_FAR)
				v.vx = LVL5_MESH_X_FAR;

			if (v.vx < LVL5_MESH_X_NEAR)
				v.vx = LVL5_MESH_X_NEAR;
		}
		else
		{
			if (v.vx > -LVL5_MESH_X_NEAR)
				v.vx = -LVL5_MESH_X_NEAR;

			if (v.vx < -LVL5_MESH_X_FAR)
				v.vx = -LVL5_MESH_X_FAR;
		}

		v.vx >>= LVL5_MESH_SHIFT;
		v.vz >>= LVL5_MESH_SHIFT;
		v.vy >>= LVL5_MESH_SHIFT;
		Apply_Inv_CameraMatrix(&v);

		p[i].vx = v.vx;
		p[i].vy = v.vy;
		p[i].vz = v.vz;
	}

	Draw_ViewMatrix(&fixedMeshMatrix, &drawmat);
	Draw_PsxViewPos(&dummy, &view);

	if (Draw_BeginModel(&drawmat, &view, -1.0f, p))
	{
		for (i = 0; i < 4; i++)
			Lvl5MeshQuad(p, lvl5_mesh_sides[i]);

		end = inv_camera_matrix.m[2][0] <= 0 ? lvl5_mesh_end_west : lvl5_mesh_end_east;

		for (i = 0; i < 3; i++)
			Lvl5MeshQuad(p, end[i]);

		Draw_EndModel();
	}

	return current;
#if 0
	SVECTOR p[LVL5_MESH_POINTS];
	IVECTOR v;
	const unsigned char (*end)[5];
	int i;

	for (i = 0; i < LVL5_MESH_POINTS; i++)
	{
		v.vx = lvl5_mesh_points[i].vx - camera_position.vx;
		v.vy = lvl5_mesh_points[i].vy - camera_position.vy;
		v.vz = lvl5_mesh_points[i].vz - camera_position.vz;

		if (inv_camera_matrix.m[2][0] > 0)
		{
			if (v.vx > LVL5_MESH_X_FAR)
				v.vx = LVL5_MESH_X_FAR;

			if (v.vx < LVL5_MESH_X_NEAR)
				v.vx = LVL5_MESH_X_NEAR;
		}
		else
		{
			if (v.vx > -LVL5_MESH_X_NEAR)
				v.vx = -LVL5_MESH_X_NEAR;

			if (v.vx < -LVL5_MESH_X_FAR)
				v.vx = -LVL5_MESH_X_FAR;
		}

		v.vx >>= LVL5_MESH_SHIFT;
		v.vz >>= LVL5_MESH_SHIFT;
		v.vy >>= LVL5_MESH_SHIFT;
		Apply_Inv_CameraMatrix(&v);

		p[i].vx = v.vx;
		p[i].vy = v.vy;
		p[i].vz = v.vz;
	}

	ISetRotMatrix(&fixedMeshMatrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	for (i = 0; i < 4; i++)
		Lvl5MeshQuad(p, lvl5_mesh_sides[i]);

	end = inv_camera_matrix.m[2][0] <= 0 ? lvl5_mesh_end_west : lvl5_mesh_end_east;

	for (i = 0; i < 3; i++)
		Lvl5MeshQuad(p, end[i]);

	return current;
#endif
}

// [0x3837C] DrawPOLYGT3_nolight
// [0x3881C] DrawPOLYGT4_nolight
// [0x38D9C] SkipDrawPOLY
