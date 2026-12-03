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
int gCarPalette;	/* 0x96990 */
int treecount;	/* 0x96998 */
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
int car_distance[25];	/* 0x9784C */
IMATRIX frustrum_matrix;	/* 0xA5E1C */
MATRIX2 CompoundMatrix[64];	/* 0xA5E3C */
CELL_OBJECT *anim_obj_buffer[20];	/* 0xA663C */
IMATRIX inv_matrixtable[64];	/* 0xA668C */
IMATRIX matrixtable[64];	/* 0xA6E8C */
CELL_OBJECT *model_object_ptrs[256];	/* 0xA76AC */
IMATRIX face_camera;	/* 0xAF9C0 */

/* [A] psx-pc: the GTE state the PSX drawing code of this file keeps between its functions. It is
   the drawing's own (rule 5): the projection goes to Engine/psxdraw.c (PD_SetRotMatrix,
   PD_SetTransVector, PD_RotTransPers*), the integer parts are the helpers below. The step's GTE
   (ISetRotMatrix, MulMatrix0, ... in asmmath.c) is not touched. */
static IMATRIX draw_light_matrix;	/* the light matrix of SetFrustrumMatrix (FrustrumCheck) */
static IVECTOR draw_tr;				/* the translation last set here (gte_sttr) */
static int draw_last_sz;			/* the screen z of the last projection (SZ3 of the GTE FIFO) */
static int tile_ot_base;			/* scratchpad.plot.ot: the OT index of the buildings' sort (0 or 50) */

/* [A] psx-pc: the 3D path: the model vertices in view space beside scratchpad.model.verts, made by
   PlotMDL_less_than_128, RenderModel and DrawEventModel and read by the polygon handlers
   (Mdl_AddPoly). The poly bytes index the vertices with a byte. */
#define MDL_MAX_VIEW		256
static PD_VIEW mdl_view[MDL_MAX_VIEW];

/* [A] psx-pc: the world position of the model RenderModelWorld / DrawEventModelWorld draw (NULL:
   RenderModel / DrawEventModel take the caller's view-space pos as the translation) */
static const IVECTOR *draw_model_world;

// [A]
// NOTE: [A] psx-pc: the translation of the drawing (gte_ldtr / CTC2 5-7), kept for gte_sttr.
static void Draw_SetTrans(int x, int y, int z)
{
	draw_tr.vx = x;
	draw_tr.vy = y;
	draw_tr.vz = z;
	PD_SetTransVector(x, y, z);
}

// [A]
// NOTE: [A] psx-pc: gte_rtps of the drawing: the packed screen xy (SXY); sz (may be NULL) the
// screen z, which also goes to draw_last_sz (the SZ FIFO the subdivided buildings read).
static unsigned int Draw_RtpsV(const void *v, int *sz, PD_VIEW *view);

static unsigned int Draw_Rtps(const void *v, int *sz)
{
	return Draw_RtpsV(v, sz, NULL);
}

// [A]
// NOTE: [A] psx-pc: Draw_Rtps that also gives the vertex in view space (the 3D path).
static unsigned int Draw_RtpsV(const void *v, int *sz, PD_VIEW *view)
{
	int z;
	unsigned int xy;

	xy = PD_RotTransPersXYV((const SVECTOR *)v, &z, view);
	draw_last_sz = z;

	if (sz)
		*sz = z;

	return xy;
}

// [A]
// NOTE: [A] psx-pc: the GTE MVMVA of the drawing with an integer matrix m (light or colour
// matrix): the input IR registers are shorts (as MTC2 / gte_ldsv load them), mac the 32-bit
// MAC1..3 (>> 12), ir the IR1..3 limited to shorts (lm = 0). Any may be NULL.
static void Draw_MulVec(const IMATRIX *m, int x, int y, int z, int *mac, int *ir)
{
	short v[3];
	int i;
	int r;

	v[0] = (short)x;
	v[1] = (short)y;
	v[2] = (short)z;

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

// [0x2C8FC] [D] [A]
// Scans the 19x19 cell window (the corners clipped by 4 cells) against the PVS and the
// right, left and back planes of the view, then sorts each visible cell object: sprites
// (Asm_PlotSprite, with shadows by day), road and ground tiles (DrawTILES), shiny objects
// (DrawShinyObjects) and the other models, the buildings (DrawMotelModel in the motel, else
// DrawAllBuildings);
// animated objects are drawn last.
// NOTE: [A] psx-pc: the GTE loads of the original are the drawing's (PD_SetRotMatrix, Draw_MulMatrix0,
// draw_tr for gte_sttr); the OT of the buildings is an index (tile_ot_base). The game-state
// writes (cop->pad, ground_debris, treecount, alleycount) are kept. The 3D path: the sprite
// shadows get the camera rotation in float (PD_SetObjectRot(NULL)); the draws it calls set their
// own float transforms.
void DrawMapPSX(void)
{
	int cellx;
	int cellz;
	int ambient;
	int sprite_z;
	int angle;
	int rightcos, rightsin;
	int leftcos, leftsin;
	int backcos, backsin;
	int rightPlane0, leftPlane0, backPlane0;
	int rightPlane, leftPlane, backPlane;
	int row;
	int col;
	int col_end;
	int clip;
	int cx;
	int xcell;
	int zcell;
	int region_cells;
	int cell_index;
	int anim_objs;
	int tiles_found;
	int shiny_found;
	int other_models_found;
	int copied;
	int j;
	char *PVS_ptr;
	CELL_DATA *cell_ptr;
	CELL_OBJECT *cop;
	CELL_OBJECT **anim_ptr;
	CELL_OBJECT **scratch_models;
	MODEL *model;
	MODEL *spr;
	MATRIX2 *cmat;
	unsigned short shape_flags;
	IVECTOR newpos;

	scratch_models = scratchpad.plot.found;

	angle = (camera_angle.vy - FrAng / 2) & 0xFFF;
	rightsin = rcossin_tbl[angle * 2];
	rightcos = rcossin_tbl[angle * 2 + 1];

	angle = (camera_angle.vy + FrAng / 2) & 0xFFF;
	leftsin = rcossin_tbl[angle * 2];
	leftcos = rcossin_tbl[angle * 2 + 1];

	angle = (camera_angle.vy + 1024) & 0xFFF;
	backsin = rcossin_tbl[angle * 2];
	backcos = rcossin_tbl[angle * 2 + 1];

	rightPlane0 = -9 * (rightcos + rightsin) - 8144;
	leftPlane0 = -9 * (leftcos + leftsin) + 8144;
	backPlane0 = -9 * (backcos + backsin) + 6144;

	treecount = 0;

	if (gInMotel == 0)
		UpdateAnimObjectLampPolys();

	current_object_computed_value = FrameCnt;

	SetupDrawMapPSX(&cellx, &cellz, &ambient);

	barrel_region_z = cellz / region_size;

	anim_objs = 0;
	tiles_found = 0;
	other_models_found = 0;
	copied = 0;
	shiny_found = 0;

	PVS_ptr = CurrentPVS;
	region_cells = region_size * region_size;
	zcell = cellz - (cellz / region_size) * region_size;

	anim_ptr = anim_obj_buffer;

	for (row = 0; row < 19; row++)
	{
		rightPlane = rightPlane0;
		leftPlane = leftPlane0;
		backPlane = backPlane0;

		rightPlane0 += rightsin;
		leftPlane0 += leftsin;
		backPlane0 += backsin;

		/* the window corners: 4 cells clipped in the first and last 4 rows */
		clip = 0;

		if (row < 4)
			clip = 4 - row;
		else if (18 - row < 4)
			clip = row - 14;

		if (clip != 0)
		{
			rightPlane += clip * rightcos;
			leftPlane += clip * leftcos;
			backPlane += clip * backcos;
		}

		cx = cellx + clip;
		barrel_region_x = cx / region_size;
		xcell = cx - (cx / region_size) * region_size;

		col_end = 19 - clip;

		for (col = clip; col < col_end; col++, cx++)
		{
			if (rightPlane < 0 && leftPlane > 0 && backPlane > 0 &&
				cx >= 0 && cellz >= 0 && cx < cells_across && cellz < cells_down &&
				PVS_ptr[col] != 0)
			{
				target_barrel_region = (barrel_region_x & 1) + (barrel_region_z & 1) * 2;
				cell_index = cell_ptrs[target_barrel_region * region_cells + xcell + zcell * region_size];

				/* NOTE: the original reloads anim_ptr here from anim_objs */
				anim_ptr = &anim_obj_buffer[anim_objs];

				while (cell_index != 0xFFFF)
				{
					cell_ptr = &cells[cell_index];
					cop = (CELL_OBJECT *)cell_objects + cell_ptr->num;

					if (cop->pad != (unsigned char)current_object_computed_value)
					{
						model = modelpointers[cop->type];
						shape_flags = model->shape_flags;

						if (cop->pos.vx != -45678912 && (shape_flags & SHAPE_FLAG_NOCOLLIDE) == 0 &&
							FrustrumCheck(cop, model->bounding_sphere) != -1)
						{
							if (shape_flags & SHAPE_FLAG_SPRITE)
							{
								/* a sprite */
								/* NOTE: [A] psx-pc: no prim buffer and OT in memory (current->primptr / ot) */
								Asm_PlotSprite(model, NULL, NULL, cop->yang);

								sprite_z = draw_tr.vz;		/* gte_sttr */

								if (wetness == 0 && gNight == 0 && (cop->yang & 0x20) == 0 && sprite_z < 10000)
								{
									PD_SetRotMatrix(&inv_camera_matrix);
									PD_SetObjectRot(NULL);	/* [A] psx-pc: the 3D path (the translation is the sprite's) */

									spr = modelpointers[cop->type];

									if (sprite_z < 2000)
									{
										addSubdivSpriteShadow((POLYFT4LIT *)spr->poly_block, (SVECTOR *)spr->vertices);

										if (model->num_polys == 2)
											addSubdivSpriteShadow((POLYFT4LIT *)(spr->poly_block + 20), (SVECTOR *)spr->vertices);
									}
									else
									{
										addSpriteShadow((POLYFT4LIT *)spr->poly_block, (SVECTOR *)spr->vertices);

										if (model->num_polys == 2)
											addSpriteShadow((POLYFT4LIT *)(spr->poly_block + 20), (SVECTOR *)spr->vertices);
									}

									PD_SetRotMatrix(&face_camera);
								}

								/* trees leave ground debris, one in 16 */
								if ((model->flags2 & MODEL_FLAG_TREE) && (treecount++ & 0xF) == 0)
								{
									if (groundDebrisPtr < &ground_debris[16])
										*groundDebrisPtr++ = cop;
								}

								if (shape_flags & SHAPE_FLAG_ANIMOBJ)
								{
									if (anim_objs == 20)
									{
										anim_ptr = &anim_obj_buffer[19];
										anim_objs = 19;
									}

									*anim_ptr++ = cop;
									anim_objs++;
								}
							}
							else if ((shape_flags & (SHAPE_FLAG_WATER | SHAPE_FLAG_TILE)) || (model->flags2 & (MODEL_FLAG_PATH | MODEL_FLAG_GRASS)))
							{
								/* a building */

								/* alleys leave ground debris, one in 16 */
								if ((model->flags2 & MODEL_FLAG_ALLEY) && (alleycount++ & 0xF) == 0)
								{
									if (groundDebrisPtr < &ground_debris[16])
										*groundDebrisPtr++ = cop;
								}

								if (tiles_found < 128)
									scratchpad.plot.tiles[tiles_found] = cop;
								else
									tile_overflow_buffer[tiles_found - 128] = cop;

								tiles_found++;
							}
							else if (shape_flags & SHAPE_FLAG_TRANS)
							{
								transparent_buffer[shiny_found++] = cop;
							}
							else
							{
								if (cop->yang & 0xF)
								{
									cmat = &CompoundMatrix[cop->yang];

									if (cmat->computed != (short)current_object_computed_value)
									{
										cmat->computed = current_object_computed_value;
										Draw_MulMatrix0(&inv_camera_matrix, &matrixtable[cop->yang], (IMATRIX *)cmat);
									}

									PD_SetRotMatrix(&face_camera);
								}

								if (shape_flags & SHAPE_FLAG_ANIMOBJ)
								{
									*anim_ptr++ = cop;
									anim_objs++;

									if (anim_objs >= 11)
									{
										anim_ptr = &anim_obj_buffer[11];
										anim_objs = 11;
									}
								}

								/* 32 at a time through the scratchpad */
								scratch_models[other_models_found & 0x1F] = cop;
								other_models_found++;

								if ((other_models_found & 0x1F) == 0)
								{
									CopyBlocks32(&model_object_ptrs[copied / 4], scratch_models, 128);
									copied += 128;
								}
							}
						}

						cop->pad = current_object_computed_value;
					}

					cell_index = cell_ptr->next;
				}
			}

			if (++xcell == region_size)
			{
				xcell = 0;
				barrel_region_x++;
			}

			rightPlane += rightcos;
			leftPlane += leftcos;
			backPlane += backcos;
		}

		if (++zcell == region_size)
		{
			zcell = 0;
			barrel_region_z++;
		}

		PVS_ptr += pvs_square;
		cellz++;
	}

	if (other_models_found & 0x1F)
		CopyBlocks32(&model_object_ptrs[copied / 4], scratch_models, (other_models_found & 0x1F) * 4);

	if (tiles_found != 0)
	{
		scratchpad.plot.tiles_poly_mode[0] = (void (*)())TilesPolyMode0;
		scratchpad.plot.tiles_poly_mode[1] = (void (*)())TilesPolyMode1;
		scratchpad.plot.tiles_poly_mode[2] = (void (*)())TilesPolyMode2;
		scratchpad.plot.tiles_poly_mode[3] = (void (*)())TilesPolyMode3;
		scratchpad.plot.tiles_poly_mode[4] = (void (*)())TilesPolyMode4;
		scratchpad.plot.tiles_poly_mode[5] = (void (*)())TilesPolyMode5;

		DrawTILES(tiles_found);
	}


	if (other_models_found != 0)
	{
		if (gInMotel == 1)
		{
			DrawMotelModel(model_object_ptrs, other_models_found);
		}
		else
		{
			/* NOTE: [A] psx-pc: scratchpad.plot.tile.ot_first (the address field of the OT tag
			   current->ot[4222]) is not written: nothing reads it and the OT is not in memory. */

			if (gRainCount != 0 || gNight != 0)
			{
				scratchpad.plot.planeColours[0] = ambient;
				scratchpad.plot.planeColours[1] = ambient + 0x10101;
				scratchpad.plot.planeColours[2] = ambient + 0x20202;
				scratchpad.plot.planeColours[3] = ambient + 0x30303;
				scratchpad.plot.planeColours[4] = ambient + 0x40404;
				scratchpad.plot.planeColours[5] = ambient + 0x30303;
				scratchpad.plot.planeColours[6] = ambient + 0x20202;
				scratchpad.plot.planeColours[7] = ambient + 0x10101;
			}
			else
			{
				scratchpad.plot.planeColours[0] = 0x808080;
				scratchpad.plot.planeColours[1] = 0x707070;
				scratchpad.plot.planeColours[2] = 0x606060;
				scratchpad.plot.planeColours[3] = 0x505050;
				scratchpad.plot.planeColours[4] = 0x404040;
				scratchpad.plot.planeColours[5] = 0x505050;
				scratchpad.plot.planeColours[6] = 0x606060;
				scratchpad.plot.planeColours[7] = 0x707070;
			}

			scratchpad.plot.tile_poly[0] = (void (*)())TilePolyF3;
			scratchpad.plot.tile_poly[1] = (void (*)())TilePolyF4;
			scratchpad.plot.tile_poly[2] = (void (*)())TilePolyFT3;
			scratchpad.plot.tile_poly[3] = (void (*)())TilePolyFT4;
			scratchpad.plot.tile_poly[4] = (void (*)())Tile_NullPoly;
			scratchpad.plot.tile_poly[5] = (void (*)())Tile_NullPoly;
			scratchpad.plot.tile_poly[6] = (void (*)())TilePolyFT3_Sub1;
			scratchpad.plot.tile_poly[7] = (void (*)())TilePolyFT4_Sub1;
			scratchpad.plot.tile_poly[8] = (void (*)())Tile_NullPoly;
			scratchpad.plot.tile_poly[9] = (void (*)())Tile_NullPoly;
			scratchpad.plot.tile_poly[10] = (void (*)())TilePolyFT3_Sub2;
			scratchpad.plot.tile_poly[11] = (void (*)())TilePolyFT4_Sub2;

			/* NOTE: [A] psx-pc: scratchpad.plot.ot is the OT index tile_ot_base */
			if (GameLevel == 1 || GameLevel == 5)
				tile_ot_base = 50;
			else
				tile_ot_base = 0;

			/* NOTE: the subdivision edge table, stored as 4 dwords in the original */
			scratchpad.plot.subdiv_edges[0] = 0x1C609D8E;
			scratchpad.plot.subdiv_edges[1] = 0x01F3C596;
			scratchpad.plot.subdiv_edges[2] = 0x3D8B1B2C;
			scratchpad.plot.subdiv_edges[3] = 0x00000330;
			scratchpad.plot.subdiv_edges[4] = 0x182FC2C6;
			scratchpad.plot.subdiv_edges[5] = 0x0A54BD50;
			scratchpad.plot.subdiv_edges[6] = 0x41492398;
			scratchpad.plot.subdiv_edges[7] = 0x00002B62;

			DrawAllBuildings(model_object_ptrs, other_models_found, current);	/* NOTE: [A] psx-pc: no primptr */
		}
	}

	for (j = 0; j < anim_objs; j++)
	{
		cop = anim_obj_buffer[j];

		newpos.vx = cop->pos.vx - camera_position.vx;
		newpos.vy = cop->pos.vy - camera_position.vy;
		newpos.vz = cop->pos.vz - camera_position.vz;

		Apply_Inv_CameraMatrix(&newpos);

		PD_SetRotMatrix(&matrixtable[cop->yang]);

		DrawAnimatingObject(modelpointers[cop->type], cop);
	}

	if (shiny_found != 0)
		DrawShinyObjects(shiny_found);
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
// NOTE: [A] psx-pc: MulMatrix0 is Draw_MulMatrix0 and gte_SetRotMatrix PD_SetRotMatrix (the
// drawing's GTE, not the step's).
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
	PD_SetRotMatrix(&face_camera);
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
	frustrum_matrix.m[0][0] = rcossin_tbl[(angle & 0xFFF) * 2];
	frustrum_matrix.m[0][1] = 0;
	frustrum_matrix.m[0][2] = rcos(angle);

	angle = FrAng - 1024 - camera_angle.vy;
	frustrum_matrix.m[1][0] = rcossin_tbl[(angle & 0xFFF) * 2];
	frustrum_matrix.m[1][1] = 0;
	frustrum_matrix.m[1][2] = rcos(angle);

	angle = -camera_angle.vy - (FrAng - 1024);
	frustrum_matrix.m[2][0] = rcossin_tbl[(angle & 0xFFF) * 2];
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

// [0x31048] [D]
// Empty: the unused slots of the tile polygon table.
void Tile_NullPoly(void)
{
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

/* ---- Buildings (DrawAllBuildings -> DrawTile) -------------------------------------------
   The original is hand-written asm: DrawTile and its fragments share registers instead of
   arguments. The registers they share are the tile_* statics below; the poly handlers are
   called through scratchpad.plot.tile_poly (set up by DrawMapPSX) with the poly in
   tile_polys.

   Model layout used here (D1 PSX tile models):
   - vertices (SVECTOR), all transformed once into tile_sxy;
   - point_normals: the plane groups. Word 0: bits 0-7 the group count, bits 16-31 the byte
     offset of the group headers after the table; then one 24-byte light matrix block per 3
     groups: 3 plane normals (L) and their distances (BK);
   - each group header word: bits 0-7 the poly count, 8-15 the bytes of run words to skip
     when the group faces away, 16-25 the bytes of its polys, bit 30 no colour rotation by
     yang, bits 24-28 the colour index, bit 31 draw at the model depth; then the run words:
     bits 0-15 a signed distance * 2, 0-4 the polys in the run, 16-25 (>> 14) their bytes,
     24-31 the bytes left to the next group header;
   - polys: word 0 bits 0-2 the type (F3 F4 FT3 FT4), 5-6 the subdivision bits. */

static char *tile_prim;					/* $v0: primptr */
static unsigned int *tile_polys;		/* $a1: the current poly */
static unsigned int tile_colour;		/* scratch 0xC: plane colour of the group */
static unsigned short tile_tpage;		/* $t4 >> 16 after Tile_GetPolyTPage */
static unsigned short tile_clut;		/* $t5 >> 16 after Tile_GetPolyTPage */
static int tile_near;					/* $s5 - scratch: 4 for each bit-31 group */
static int tile_ot_near;				/* scratch 0x78: OT entry at the model depth (psx-pc: an index) */
static int tile_ot_far;					/* scratch 0x1EC: OT entry 0x400 further back (an index) */
static unsigned int tile_sxy[256];		/* scratch 0x1F0: screen xy of every vertex */
static PD_VIEW tile_view[256];			/* [A] psx-pc: the same vertices in view space (the 3D path) */
static PD_VIEW tile_rtpt_view[3];		/* [A] psx-pc: of the last rtpt */
static unsigned int *tile_sxy_next;		/* $s0 */
static int tile_verts_left;				/* $t7 */
static SVECTOR *tile_verts;				/* $a0 */
static unsigned int *tile_lights;		/* $a3: light matrix blocks */
static SVECTOR *tile_model_verts;		/* scratch 0x74: the model's vertices */
static unsigned int tile_mesh_clut;		/* RGB0: clut << 16 of the subdivided quad */
static unsigned int tile_mesh_tpage;	/* RGB1: tpage << 16 of the subdivided quad */
static unsigned int tile_clip_out[8][2];	/* scratch 0x3C0: the clipped polygon, xy and uv words */
static int tile_clip_count;				/* $s2: its vertex count */
static int tile_clip_delta[3];			/* scratch 0x324..0x32C: dy, du, dv of the clipped edge */
static unsigned int tile_rtpt[3];		/* [A] SXY0-2 of the last rtpt of Tile_LoadVerts */
static SVECTOR tile_campos;				/* [A] V0: the camera in model space */
static int tile_plane[3];				/* [A] MAC1-3 of Tile_SetLightMatrix: the plane distances */
static int tile_clip_entry;				/* [A] the OT index Tile_ClipQuad passes to Tile_AddClipped* */

/* the quads of the meshes, 4 mesh indices of 5 bits each from bit 1 (corners 0, 1, 3, 2) */
static const unsigned int tile_mesh_quads1[4] =		/* 0x89444 */
{
	0x00041840, 0x00052082, 0x00073106, 0x00083948
};

static const unsigned int tile_mesh_quads2[16] =	/* 0x89454 */
{
	0x00051040, 0x000428C2, 0x00092186, 0x000849CC, 0x000B5212, 0x000A6248, 0x000E6A98, 0x000D8B20,
	0x000C810A, 0x00107944, 0x0011941E, 0x00149C64, 0x0018A362, 0x0017C39A, 0x0016BD5C, 0x001572D4
};

// NOTE: [A] helper: the FT3/FT4 handlers link to the model-depth OT entry when a bit-31 group
// was seen ($s5 & 0xF), else to the far entry (the original keeps that list in scratch[0] and
// writes it back after the model, which is the same as linking to it directly).
static int Tile_PolyOT(void)
{
	return (tile_near & 0xF) != 0 ? tile_ot_near : tile_ot_far;
}

// [0x30380] [D] [A]
// word 0: type, vertex indices in bits 8, 16, 24; word 1: colour and GPU code.
// NOTE: [A] psx-pc: the prim is a PD_AddPoly at the same OT index (Engine/psxdraw.c).
// The code byte of word 1 gives the semi-transparency, as on the GPU.
void TilePolyF3(void)
{
	unsigned int w0 = tile_polys[0];
	unsigned int c = tile_polys[1];
	PD_VERT v[3];

	PD_VIEW p[3];

	PD_SetVert(&v[0], tile_sxy[(w0 >> 8) & 0x7F], 0, c);
	PD_SetVert(&v[1], tile_sxy[(w0 >> 16) & 0x7F], 0, c);
	PD_SetVert(&v[2], tile_sxy[(w0 >> 24) & 0x7F], 0, c);
	p[0] = tile_view[(w0 >> 8) & 0x7F];
	p[1] = tile_view[(w0 >> 16) & 0x7F];
	p[2] = tile_view[(w0 >> 24) & 0x7F];
	PD_AddPoly3(tile_ot_near, 3, PD_CodeFlags(c) & (PD_SEMITRANS | PD_SHADETEX), 0, 0, v, p);
	tile_polys += 2;
#if 0
	POLY_F3 *prim = (POLY_F3 *)tile_prim;
	unsigned int w0 = tile_polys[0];

	setPolyF3(prim);
	*(unsigned int *)&prim->r0 = tile_polys[1];
	*(unsigned int *)&prim->x0 = tile_sxy[(w0 >> 8) & 0x7F];
	*(unsigned int *)&prim->x1 = tile_sxy[(w0 >> 16) & 0x7F];
	*(unsigned int *)&prim->x2 = tile_sxy[(w0 >> 24) & 0x7F];
	addPrim(tile_ot_near, prim);
	tile_prim += sizeof(POLY_F3);
	tile_polys += 2;
#endif
}

// [0x303E8] [D] [A]
// word 1: vertex indices 0..3 (the original orders them 0, 1, 3, 2); word 2: colour and code.
// NOTE: [A] psx-pc: the prim is a PD_AddPoly at the same OT index (Engine/psxdraw.c).
void TilePolyF4(void)
{
	unsigned int w1 = tile_polys[1];
	unsigned int c = tile_polys[2];
	PD_VERT v[4];

	PD_VIEW p[4];

	PD_SetVert(&v[0], tile_sxy[w1 & 0x7F], 0, c);
	PD_SetVert(&v[1], tile_sxy[(w1 >> 8) & 0x7F], 0, c);
	PD_SetVert(&v[2], tile_sxy[(w1 >> 24) & 0x7F], 0, c);
	PD_SetVert(&v[3], tile_sxy[(w1 >> 16) & 0x7F], 0, c);
	p[0] = tile_view[w1 & 0x7F];
	p[1] = tile_view[(w1 >> 8) & 0x7F];
	p[2] = tile_view[(w1 >> 24) & 0x7F];
	p[3] = tile_view[(w1 >> 16) & 0x7F];
	PD_AddPoly3(tile_ot_near, 4, PD_CodeFlags(c) & (PD_SEMITRANS | PD_SHADETEX), 0, 0, v, p);
	tile_polys += 3;
#if 0
	POLY_F4 *prim = (POLY_F4 *)tile_prim;
	unsigned int w1 = tile_polys[1];

	setPolyF4(prim);
	*(unsigned int *)&prim->r0 = tile_polys[2];
	*(unsigned int *)&prim->x0 = tile_sxy[w1 & 0x7F];
	*(unsigned int *)&prim->x1 = tile_sxy[(w1 >> 8) & 0x7F];
	*(unsigned int *)&prim->x2 = tile_sxy[(w1 >> 24) & 0x7F];
	*(unsigned int *)&prim->x3 = tile_sxy[(w1 >> 16) & 0x7F];
	addPrim(tile_ot_near, prim);
	tile_prim += sizeof(POLY_F4);
	tile_polys += 3;
#endif
}

// [0x30474] [D] [A]
// NOTE: [A] shared asm fragment of TilePolyFT3/FT4, results in tile_tpage and tile_clut: word 0
// bits 8-15 the texture page, 16-22 the clut (indexed from that page's clut row, unchecked as
// in the original). The OT link and the uv/xy loads it also does are in the callers.
void Tile_GetPolyTPage(void)
{
	unsigned int w0 = tile_polys[0];
	int page = (w0 >> 8) & 0xFF;

	tile_tpage = texture_pages[page];
	tile_clut = texture_cluts[0][page * 32 + ((w0 >> 16) & 0x7F)];
}

// [0x30520] [D] [A]
// word 1: vertex indices 0..2; word 2: uv0, uv1; word 3: uv2.
// NOTE: [A] psx-pc: the prim is a PD_AddPoly at the same OT index (Engine/psxdraw.c).
void TilePolyFT3(void)
{
	unsigned int w1 = tile_polys[1];
	unsigned int w2 = tile_polys[2];
	unsigned int w3 = tile_polys[3];
	PD_VERT v[3];

	Tile_GetPolyTPage();
	PD_VIEW p[3];

	PD_SetVert(&v[0], tile_sxy[w1 & 0xFF], w2, tile_colour);
	PD_SetVert(&v[1], tile_sxy[(w1 >> 8) & 0xFF], w2 >> 16, tile_colour);
	PD_SetVert(&v[2], tile_sxy[(w1 >> 16) & 0xFF], w3, tile_colour);
	p[0] = tile_view[w1 & 0xFF];
	p[1] = tile_view[(w1 >> 8) & 0xFF];
	p[2] = tile_view[(w1 >> 16) & 0xFF];
	PD_AddPoly3(Tile_PolyOT(), 3, PD_CodeFlags(tile_colour | 0x24000000), tile_tpage, tile_clut, v, p);
	tile_polys += 4;
#if 0
	POLY_FT3 *prim = (POLY_FT3 *)tile_prim;
	unsigned int w1 = tile_polys[1];
	unsigned int w2 = tile_polys[2];
	unsigned int w3 = tile_polys[3];

	Tile_GetPolyTPage();
	setPolyFT3(prim);
	*(unsigned int *)&prim->r0 = tile_colour | 0x24000000;
	*(unsigned int *)&prim->x0 = tile_sxy[w1 & 0xFF];
	*(unsigned int *)&prim->x1 = tile_sxy[(w1 >> 8) & 0xFF];
	*(unsigned int *)&prim->x2 = tile_sxy[(w1 >> 16) & 0xFF];
	*(unsigned short *)&prim->u0 = w2;
	*(unsigned short *)&prim->u1 = w2 >> 16;
	*(unsigned short *)&prim->u2 = w3;
	prim->clut = tile_clut;
	prim->tpage = tile_tpage;
	addPrim(Tile_PolyOT(), prim);
	tile_prim += sizeof(POLY_FT3);
	tile_polys += 4;
#endif
}

// [0x3056C] [D] [A]
// word 1: vertex indices 0..3 (drawn 0, 1, 3, 2); word 2: uv0, uv1; word 3: uv3, uv2.
// NOTE: [A] psx-pc: the prim is a PD_AddPoly at the same OT index (Engine/psxdraw.c).
void TilePolyFT4(void)
{
	unsigned int w1 = tile_polys[1];
	unsigned int w2 = tile_polys[2];
	unsigned int w3 = tile_polys[3];
	PD_VERT v[4];

	Tile_GetPolyTPage();
	PD_VIEW p[4];

	PD_SetVert(&v[0], tile_sxy[w1 & 0xFF], w2, tile_colour);
	PD_SetVert(&v[1], tile_sxy[(w1 >> 8) & 0xFF], w2 >> 16, tile_colour);
	PD_SetVert(&v[2], tile_sxy[(w1 >> 24) & 0xFF], w3 >> 16, tile_colour);
	PD_SetVert(&v[3], tile_sxy[(w1 >> 16) & 0xFF], w3, tile_colour);
	p[0] = tile_view[w1 & 0xFF];
	p[1] = tile_view[(w1 >> 8) & 0xFF];
	p[2] = tile_view[(w1 >> 24) & 0xFF];
	p[3] = tile_view[(w1 >> 16) & 0xFF];
	PD_AddPoly3(Tile_PolyOT(), 4, PD_CodeFlags(tile_colour | 0x2C000000), tile_tpage, tile_clut, v, p);
	tile_polys += 4;
#if 0
	POLY_FT4 *prim = (POLY_FT4 *)tile_prim;
	unsigned int w1 = tile_polys[1];
	unsigned int w2 = tile_polys[2];
	unsigned int w3 = tile_polys[3];

	Tile_GetPolyTPage();
	setPolyFT4(prim);
	*(unsigned int *)&prim->r0 = tile_colour | 0x2C000000;
	*(unsigned int *)&prim->x0 = tile_sxy[w1 & 0xFF];
	*(unsigned int *)&prim->x1 = tile_sxy[(w1 >> 8) & 0xFF];
	*(unsigned int *)&prim->x2 = tile_sxy[(w1 >> 24) & 0xFF];
	*(unsigned int *)&prim->x3 = tile_sxy[(w1 >> 16) & 0xFF];
	*(unsigned short *)&prim->u0 = w2;
	*(unsigned short *)&prim->u1 = w2 >> 16;
	*(unsigned short *)&prim->u2 = w3 >> 16;
	*(unsigned short *)&prim->u3 = w3;
	prim->clut = tile_clut;
	prim->tpage = tile_tpage;
	addPrim(Tile_PolyOT(), prim);
	tile_prim += sizeof(POLY_FT4);
	tile_polys += 4;
#endif
}

// [0x30464] [D] [A]
// NOTE: FT3 is never subdivided; the original only writes 0x8080 to the unused GTE RES1.
// NOTE: [A] psx-pc: the write to the unused GTE RES1 is left out.
void TilePolyFT3_Sub1(void)
{
	TilePolyFT3();
#if 0
	MTC2(0x8080, 23);
	TilePolyFT3();
#endif
}

// [0x307E8] [D] [A]
// NOTE: as TilePolyFT3_Sub1 with 0x408080.
// NOTE: [A] psx-pc: the write to the unused GTE RES1 is left out.
void TilePolyFT3_Sub2(void)
{
	TilePolyFT3();
#if 0
	MTC2(0x408080, 23);
	TilePolyFT3();
#endif
}

// [0x30718] [D] [A]
// NOTE: [A] asm fragment: the quad as a 3x3 mesh (Tile_MakeMesh_Sub1) of 4 quads. The mesh goes
// through rtpt 3 vertices at a time, but the original stores SZ0-SZ2 (SZ0 is the last vertex
// of the previous rtpt), so each vertex gets the depth of the one before it; kept.
// NOTE: [A] psx-pc: rtpt is Draw_Rtps; the SZ FIFO (SZ0) is draw_last_sz, the screen z of the
// last projection of this file.
void TilePolyFT4_Sub1(void)
{
	unsigned int *mesh = (unsigned int *)scratchpad.plot.mesh;
	unsigned int xy[3];
	int z[3];
	int sz0;
	int i;
	int k;

	Tile_GetTPageClut();
	tile_mesh_clut = tile_clut << 16;
	tile_mesh_tpage = tile_tpage << 16;
	Tile_MakeMesh_Sub1();

	for (i = 0; i < 9; i += 3)
	{
		sz0 = draw_last_sz;		/* SZ0 after the rtpt: the last screen z before it */

		for (k = 0; k < 3; k++)
			xy[k] = Draw_Rtps(&scratchpad.plot.mesh[i + k], &z[k]);

		mesh[i * 2] = xy[0];
		mesh[i * 2 + 1] = sz0;
		mesh[i * 2 + 2] = xy[1];
		mesh[i * 2 + 3] = z[0];
		mesh[i * 2 + 4] = xy[2];
		mesh[i * 2 + 5] = z[1];
	}

	Tile_SubdivQuad(tile_mesh_quads1, 4);
	tile_polys += 4;
#if 0
	unsigned int *mesh = (unsigned int *)scratchpad.plot.mesh;
	int i;

	Tile_GetTPageClut();
	tile_mesh_clut = tile_clut << 16;
	tile_mesh_tpage = tile_tpage << 16;
	Tile_MakeMesh_Sub1();

	for (i = 0; i < 9; i += 3)
	{
		gte_ldv3((SVECTOR *)&scratchpad.plot.mesh[i], (SVECTOR *)&scratchpad.plot.mesh[i + 1], (SVECTOR *)&scratchpad.plot.mesh[i + 2]);
		gte_rtpt();
		mesh[i * 2] = MFC2(12);
		mesh[i * 2 + 1] = MFC2(16);
		mesh[i * 2 + 2] = MFC2(13);
		mesh[i * 2 + 3] = MFC2(17);
		mesh[i * 2 + 4] = MFC2(14);
		mesh[i * 2 + 5] = MFC2(18);
	}

	Tile_SubdivQuad(tile_mesh_quads1, 4);
	tile_polys += 4;
#endif
}

// [0x30F60] [D] [A]
// NOTE: [A] asm fragment: the quad as a 5x5 mesh (Tile_MakeMesh_Sub2) of 16 quads; 8 rtpt
// (SXY0-2, SZ1-3) and one rtps for the 25 vertices.
// NOTE: [A] psx-pc: rtpt / rtps are Draw_Rtps.
void TilePolyFT4_Sub2(void)
{
	unsigned int *mesh = (unsigned int *)scratchpad.plot.mesh;
	unsigned int xy[3];
	int z[3];
	int i;
	int k;

	Tile_GetTPageClut();
	tile_mesh_clut = tile_clut << 16;
	tile_mesh_tpage = tile_tpage << 16;
	Tile_MakeMesh_Sub2();

	for (i = 0; i < 24; i += 3)
	{
		for (k = 0; k < 3; k++)
			xy[k] = Draw_Rtps(&scratchpad.plot.mesh[i + k], &z[k]);

		mesh[i * 2] = xy[0];
		mesh[i * 2 + 1] = z[0];
		mesh[i * 2 + 2] = xy[1];
		mesh[i * 2 + 3] = z[1];
		mesh[i * 2 + 4] = xy[2];
		mesh[i * 2 + 5] = z[2];
	}

	xy[0] = Draw_Rtps(&scratchpad.plot.mesh[24], &z[0]);
	mesh[48] = xy[0];
	mesh[49] = z[0];

	Tile_SubdivQuad(tile_mesh_quads2, 16);
	tile_polys += 4;
#if 0
	unsigned int *mesh = (unsigned int *)scratchpad.plot.mesh;
	int i;

	Tile_GetTPageClut();
	tile_mesh_clut = tile_clut << 16;
	tile_mesh_tpage = tile_tpage << 16;
	Tile_MakeMesh_Sub2();

	for (i = 0; i < 24; i += 3)
	{
		gte_ldv3((SVECTOR *)&scratchpad.plot.mesh[i], (SVECTOR *)&scratchpad.plot.mesh[i + 1], (SVECTOR *)&scratchpad.plot.mesh[i + 2]);
		gte_rtpt();
		mesh[i * 2] = MFC2(12);
		mesh[i * 2 + 1] = MFC2(17);
		mesh[i * 2 + 2] = MFC2(13);
		mesh[i * 2 + 3] = MFC2(18);
		mesh[i * 2 + 4] = MFC2(14);
		mesh[i * 2 + 5] = MFC2(19);
	}

	gte_ldv0((SVECTOR *)&scratchpad.plot.mesh[24]);
	gte_rtps();
	mesh[48] = MFC2(14);
	mesh[49] = MFC2(19);

	Tile_SubdivQuad(tile_mesh_quads2, 16);
	tile_polys += 4;
#endif
}

// NOTE: [A] helper: a corner of the mesh, vertex vi of the model.
static void Tile_MeshCorner(int mi, int vi)
{
	MVERTEX *m = &scratchpad.plot.mesh[mi];
	SVECTOR *v = &tile_model_verts[vi];

	m->vx = v->vx;
	m->vy = v->vy;
	m->vz = v->vz;
}

// NOTE: [A] helper: the midpoints of the mesh. Each step is the next source point s and the point d
// it makes: d = (previous source + s) / 2, starting from corner 0. mask clears bit 0 of v again in
// each new uv (Tile_MakeMesh_Sub2 only).
static void Tile_MeshMidpoints(int s, int d, unsigned short *prevuv, MVERTEX *prev, int mask)
{
	unsigned short *uv = scratchpad.plot.mesh_uv;
	MVERTEX *mesh = scratchpad.plot.mesh;
	unsigned short cur = uv[s];

	uv[d] = ((*prevuv + cur) >> 1) & mask;
	*prevuv = cur;

	mesh[d].vx = (prev->vx + mesh[s].vx) >> 1;
	mesh[d].vy = (prev->vy + mesh[s].vy) >> 1;
	mesh[d].vz = (prev->vz + mesh[s].vz) >> 1;
	prev->vx = mesh[s].vx;
	prev->vy = mesh[s].vy;
	prev->vz = mesh[s].vz;
}

// [0x305D0] [D] [A]
// NOTE: [A] asm fragment: the 3x3 mesh of the quad: corners 0, 2, 8, 6 are poly vertices 0-3 (word 1)
// and uv 0, 1, 3, 2 (words 2, 3; bit 0 of v cleared so that two uv words add without a carry into
// v), then 1 = (0 + 2) / 2, 5 = (2 + 8) / 2, 7 = (8 + 6) / 2, 3 = (6 + 0) / 2, 4 = (0 + 8) / 2.
void Tile_MakeMesh_Sub1(void)
{
	unsigned int w1 = tile_polys[1];
	unsigned int w2 = tile_polys[2];
	unsigned int w3 = tile_polys[3];
	unsigned short *uv = scratchpad.plot.mesh_uv;
	unsigned int src = 0x100D04;
	unsigned int dst = 0x86EA2;
	unsigned short prevuv;
	MVERTEX prev;
	int i;

	Tile_MeshCorner(0, w1 & 0xFF);
	Tile_MeshCorner(2, (w1 >> 8) & 0xFF);
	Tile_MeshCorner(8, (w1 >> 16) & 0xFF);
	Tile_MeshCorner(6, (w1 >> 24) & 0xFF);

	uv[0] = w2 & 0xFEFF;
	uv[2] = (w2 >> 16) & 0xFEFF;
	uv[6] = (w3 >> 16) & 0xFEFF;
	uv[8] = w3 & 0xFEFF;

	prevuv = uv[0];
	prev = scratchpad.plot.mesh[0];

	for (i = 0; i < 5; i++)
	{
		Tile_MeshMidpoints((src & 0x1E) >> 1, (dst & 0x1E) >> 1, &prevuv, &prev, 0xFFFF);
		src >>= 4;
		dst >>= 4;
	}
}

// [0x3110C] [D] [A]
// NOTE: [A] asm fragment: the 5x5 mesh as Tile_MakeMesh_Sub1: corners 0, 7, 22, 19, then 21
// midpoints from scratchpad.plot.subdiv_edges (sources in words 0-3, points in 4-7, 6 indices of
// 5 bits per word from bit 1), each uv masked again.
void Tile_MakeMesh_Sub2(void)
{
	unsigned int w1 = tile_polys[1];
	unsigned int w2 = tile_polys[2];
	unsigned int w3 = tile_polys[3];
	unsigned short *uv = scratchpad.plot.mesh_uv;
	unsigned int *edges = scratchpad.plot.subdiv_edges;
	unsigned int src = 0;
	unsigned int dst = 0;
	unsigned short prevuv;
	MVERTEX prev;
	int i;

	uv[0] = w2 & 0xFEFF;
	uv[7] = (w2 >> 16) & 0xFEFF;
	uv[19] = (w3 >> 16) & 0xFEFF;
	uv[22] = w3 & 0xFEFF;

	Tile_MeshCorner(0, w1 & 0xFF);
	Tile_MeshCorner(7, (w1 >> 8) & 0xFF);
	Tile_MeshCorner(22, (w1 >> 16) & 0xFF);
	Tile_MeshCorner(19, (w1 >> 24) & 0xFF);

	prevuv = uv[0];
	prev = scratchpad.plot.mesh[0];

	for (i = 0; i < 21; i++)
	{
		if (i % 6 == 0)
		{
			src = edges[i / 6];
			dst = edges[i / 6 + 4];
		}

		Tile_MeshMidpoints((src & 0x3E) >> 1, (dst & 0x3E) >> 1, &prevuv, &prev, 0xFEFF);
		src >>= 5;
		dst >>= 5;
	}
}

// [0x30BF0] [D] [A]
// NOTE: [A] asm fragment, the same as Tile_GetPolyTPage (texture_cluts follows texture_pages, the
// original indexes both from $s6): results in tile_tpage and tile_clut.
void Tile_GetTPageClut(void)
{
	unsigned int w0 = tile_polys[0];
	int page = (w0 >> 8) & 0xFF;

	tile_tpage = texture_pages[page];
	tile_clut = texture_cluts[0][page * 32 + ((w0 >> 16) & 0x7F)];
}

// [0x30C20] [D] [A]
// NOTE: [A] asm fragment: draws the quads of the transformed mesh (table: 4 mesh indices per
// quad). A quad is dropped when its depth (the sum of the 4 SZ / 8) is under 32 or it is off
// one side of the screen. Near ones (depth <= 320) that reach past x -128..640 are clipped
// there (Tile_ClipQuad). Bit-31 groups sort each quad by its own depth in scratchpad.plot.ot,
// the rest go to the far entry as TilePolyFT4.
// NOTE: [A] psx-pc: the prim is a PD_AddPoly at the same OT index (Engine/psxdraw.c).
// scratchpad.plot.ot is the OT index tile_ot_base.
void Tile_SubdivQuad(const unsigned int *table, int count)
{
	unsigned int *mesh = (unsigned int *)scratchpad.plot.mesh;
	unsigned short *uv = scratchpad.plot.mesh_uv;
	unsigned int colour = tile_colour | 0x2C000000;

	do
	{
		unsigned int w = *table++;
		int a = (w >> 1) & 0x1F;
		int b = (w >> 6) & 0x1F;
		int c = (w >> 11) & 0x1F;
		int d = (w >> 16) & 0x1F;
		unsigned int uv0 = uv[a] | tile_mesh_clut;
		unsigned int uv1 = uv[b] | tile_mesh_tpage;
		unsigned int xa = mesh[a * 2];
		unsigned int xb = mesh[b * 2];
		unsigned int xc = mesh[c * 2];
		unsigned int xd = mesh[d * 2];
		unsigned int all = xa & xb & xc & xd;
		unsigned int any = (xa | xb | xc | xd) & 0x80008000;
		int depth = (int)(mesh[a * 2 + 1] + mesh[b * 2 + 1] + mesh[c * 2 + 1] + mesh[d * 2 + 1]) >> 3;
		unsigned int uvc, uvd;
		int entry;
		PD_VERT v[4];

		if (depth < 0x20)
			continue;

		/* all left (x < 0) or all above (y < 0), else all right (x >= 512) or below (y >= 256) */
		if ((all & 0x80008000) != 0)
			continue;
		if (any == 0)
		{
			if ((all & 0x1000200) != 0)
				continue;
		}
		else if ((any & 0x8000) == 0)
		{
			if ((all & 0x200) != 0)
				continue;
		}
		else if ((any >> 16) == 0)
		{
			if ((all & 0x1000000) != 0)
				continue;
		}

		uvc = uv[c];
		uvd = uv[d];

		if (depth <= 0x140 &&
			((short)xa < -128 || (short)xa > 640 || (short)xb < -128 || (short)xb > 640 ||
			 (short)xc < -128 || (short)xc > 640 || (short)xd < -128 || (short)xd > 640))
		{
			/* the corners in drawing order a, b, d, c */
			scratchpad.plot.clip[0] = xa;
			scratchpad.plot.clip[1] = xb;
			scratchpad.plot.clip[2] = xd;
			scratchpad.plot.clip[3] = xc;
			scratchpad.plot.clip[4] = uv0;
			scratchpad.plot.clip[5] = uv1;
			scratchpad.plot.clip[6] = uvd | (uvc << 16);
			Tile_ClipQuad(depth);
			continue;
		}

		if ((tile_near & 0xF) == 0)
			entry = tile_ot_far;
		else
			entry = tile_ot_base + ((depth & 0x3FFC) >> 2);

		PD_SetVert(&v[0], xa, uv0, colour);
		PD_SetVert(&v[1], xb, uv1, colour);
		PD_SetVert(&v[2], xc, uvc, colour);
		PD_SetVert(&v[3], xd, uvd, colour);
		PD_AddPoly(entry, 4, PD_CodeFlags(colour), (unsigned short)(tile_mesh_tpage >> 16), (unsigned short)(tile_mesh_clut >> 16), v);
	}
	while (--count > 0);
#if 0
	unsigned int *mesh = (unsigned int *)scratchpad.plot.mesh;
	unsigned short *uv = scratchpad.plot.mesh_uv;
	unsigned int colour = tile_colour | 0x2C000000;

	do
	{
		unsigned int w = *table++;
		int a = (w >> 1) & 0x1F;
		int b = (w >> 6) & 0x1F;
		int c = (w >> 11) & 0x1F;
		int d = (w >> 16) & 0x1F;
		unsigned int uv0 = uv[a] | tile_mesh_clut;
		unsigned int uv1 = uv[b] | tile_mesh_tpage;
		unsigned int xa = mesh[a * 2];
		unsigned int xb = mesh[b * 2];
		unsigned int xc = mesh[c * 2];
		unsigned int xd = mesh[d * 2];
		unsigned int all = xa & xb & xc & xd;
		unsigned int any = (xa | xb | xc | xd) & 0x80008000;
		int depth = (int)(mesh[a * 2 + 1] + mesh[b * 2 + 1] + mesh[c * 2 + 1] + mesh[d * 2 + 1]) >> 3;
		unsigned int uvc, uvd;
		OTTYPE *entry;
		POLY_FT4 *prim;

		if (depth < 0x20)
			continue;

		/* all left (x < 0) or all above (y < 0), else all right (x >= 512) or below (y >= 256) */
		if ((all & 0x80008000) != 0)
			continue;
		if (any == 0)
		{
			if ((all & 0x1000200) != 0)
				continue;
		}
		else if ((any & 0x8000) == 0)
		{
			if ((all & 0x200) != 0)
				continue;
		}
		else if ((any >> 16) == 0)
		{
			if ((all & 0x1000000) != 0)
				continue;
		}

		uvc = uv[c];
		uvd = uv[d];

		if (depth <= 0x140 &&
			((short)xa < -128 || (short)xa > 640 || (short)xb < -128 || (short)xb > 640 ||
			 (short)xc < -128 || (short)xc > 640 || (short)xd < -128 || (short)xd > 640))
		{
			/* the corners in drawing order a, b, d, c */
			scratchpad.plot.clip[0] = xa;
			scratchpad.plot.clip[1] = xb;
			scratchpad.plot.clip[2] = xd;
			scratchpad.plot.clip[3] = xc;
			scratchpad.plot.clip[4] = uv0;
			scratchpad.plot.clip[5] = uv1;
			scratchpad.plot.clip[6] = uvd | (uvc << 16);
			Tile_ClipQuad(depth);
			continue;
		}

		if ((tile_near & 0xF) == 0)
			entry = tile_ot_far;
		else
			entry = (OTTYPE *)scratchpad.plot.ot + ((depth & 0x3FFC) >> 2);

		prim = (POLY_FT4 *)tile_prim;
		setPolyFT4(prim);
		*(unsigned int *)&prim->r0 = colour;
		*(unsigned int *)&prim->x0 = xa;
		*(unsigned int *)&prim->u0 = uv0;
		*(unsigned int *)&prim->x1 = xb;
		*(unsigned int *)&prim->u1 = uv1;
		*(unsigned int *)&prim->x2 = xc;
		*(unsigned int *)&prim->u2 = uvc;
		*(unsigned int *)&prim->x3 = xd;
		*(unsigned int *)&prim->u3 = uvd;
		addPrim(entry, prim);
		tile_prim += sizeof(POLY_FT4);
	}
	while (--count > 0);
#endif
}

// [0x31050] [D] [A]
// NOTE: [A] the asm fragment stores SXY0-2 of the last rtpt and counts tile_verts_left down by
// 3 (-1 when done); Tile_StoreSXYNext also starts the next rtpt (loc_31094).
// NOTE: [A] psx-pc: the SXY registers of the last rtpt are tile_rtpt.
void Tile_StoreSXY(void)
{
	tile_verts_left -= 3;
	tile_sxy_next[0] = tile_rtpt[0];
	tile_sxy_next[1] = tile_rtpt[1];
	tile_sxy_next[2] = tile_rtpt[2];
	memcpy(&tile_view[tile_sxy_next - tile_sxy], tile_rtpt_view, sizeof(tile_rtpt_view));
	tile_sxy_next += 3;
	if (tile_verts_left <= 0)
		tile_verts_left = -1;
#if 0
	tile_verts_left -= 3;
	gte_stsxy3(&tile_sxy_next[0], &tile_sxy_next[1], &tile_sxy_next[2]);
	tile_sxy_next += 3;
	if (tile_verts_left <= 0)
		tile_verts_left = -1;
#endif
}

// NOTE: loc_31094 of Tile_StoreSXYNext: the next 3 vertices through rtpt.
// NOTE: [A] psx-pc: rtpt is Draw_Rtps into tile_rtpt.
static void Tile_LoadVerts(void)
{
	tile_rtpt[0] = Draw_RtpsV(&tile_verts[0], NULL, &tile_rtpt_view[0]);
	tile_rtpt[1] = Draw_RtpsV(&tile_verts[1], NULL, &tile_rtpt_view[1]);
	tile_rtpt[2] = Draw_RtpsV(&tile_verts[2], NULL, &tile_rtpt_view[2]);
	tile_verts += 3;
#if 0
	gte_ldv3(&tile_verts[0], &tile_verts[1], &tile_verts[2]);
	tile_verts += 3;
	gte_rtpt();
#endif
}

// [0x31074] [D] [A]
// NOTE: [A] psx-pc: the SXY registers of the last rtpt are tile_rtpt.
void Tile_StoreSXYNext(void)
{
	tile_verts_left -= 3;
	tile_sxy_next[0] = tile_rtpt[0];
	tile_sxy_next[1] = tile_rtpt[1];
	tile_sxy_next[2] = tile_rtpt[2];
	memcpy(&tile_view[tile_sxy_next - tile_sxy], tile_rtpt_view, sizeof(tile_rtpt_view));
	tile_sxy_next += 3;
	if (tile_verts_left > 0)
		Tile_LoadVerts();
	else
		tile_verts_left = -1;
#if 0
	tile_verts_left -= 3;
	gte_stsxy3(&tile_sxy_next[0], &tile_sxy_next[1], &tile_sxy_next[2]);
	tile_sxy_next += 3;
	if (tile_verts_left > 0)
		Tile_LoadVerts();
	else
		tile_verts_left = -1;
#endif
}

// [0x310B8] [D] [A]
// NOTE: [A] asm fragment: loads 3 plane normals into the light matrix and their distances into
// the back colour, then MAC1..3 = BK + L * V0 (V0 = the camera in model space).
// NOTE: [A] psx-pc: the result (MAC1..3) is tile_plane, V0 tile_campos.
void Tile_SetLightMatrix(void)
{
	unsigned int *l = tile_lights;
	short lm[3][3];
	int bk[3];
	int i;

	/* the light matrix registers 8-12 hold L11 L12, L13 L21, L22 L23, L31 L32, L33 */
	lm[0][0] = (short)l[0];
	lm[0][1] = (short)(l[0] >> 16);
	lm[0][2] = (short)l[1];
	lm[1][0] = (short)(l[1] >> 16);
	lm[1][1] = (short)l[2];
	lm[1][2] = (short)(l[2] >> 16);
	lm[2][0] = (short)l[3];
	lm[2][1] = (short)(l[3] >> 16);
	lm[2][2] = (short)l[4];
	bk[0] = (int)l[4] >> 16;
	bk[1] = (short)l[5];
	bk[2] = (int)l[5] >> 16;
	tile_lights += 6;

	/* llv0bk: MAC = (BK << 12 + L * V0) >> 12 */
	for (i = 0; i < 3; i++)
		tile_plane[i] = (int)((((long long)bk[i] << 12) + (long long)lm[i][0] * tile_campos.vx
			+ (long long)lm[i][1] * tile_campos.vy + (long long)lm[i][2] * tile_campos.vz) >> 12);
#if 0
	unsigned int *l = tile_lights;

	CTC2(l[0], 8);
	CTC2(l[1], 9);
	CTC2(l[2], 10);
	CTC2(l[3], 11);
	CTC2(l[4], 12);
	CTC2((int)l[4] >> 16, 13);
	CTC2((int)l[5] >> 16, 15);
	CTC2((short)l[5], 14);
	tile_lights += 6;
	gte_llv0bk();
#endif
}

// [0x307FC] [D] [A]
// NOTE: [A] the asm keeps its state in GTE registers and the scratchpad; here the shared
// registers are the tile_* statics. The camera position is in RFC/GFC/BFC and the inverse
// camera matrix in the colour matrix (SetCameraVector, Set_Inv_CameraMatrix).
// NOTE: [A] psx-pc: the GTE work is the drawing's: lcir and llir are Draw_MulVec (IR), the
// translation Draw_SetTrans, the rotation PD_SetRotMatrix, V0 tile_campos; the OT entries are
// indices (ot is the OT of current, index 0).
char *DrawTile(CELL_OBJECT *cop, char *primptr, OTTYPE *ot)
{
	int dx, dy, dz;
	int yang;
	int depth;
	int otz;
	int subdiv;
	int yangrot;
	int groups;
	int planes;
	int dist;
	int mac[2];
	int mi;
	int count;
	int view[3];
	int campos[3];
	unsigned int hdr;
	unsigned int run;
	unsigned int hi;
	unsigned int *table;
	unsigned int *groupdata;
	MODEL *model;

	yang = cop->yang & 0x3F;

	/* view-space position of the model: inverse camera matrix * (pos - camera) */
	dx = cop->pos.vx - camera_position.vx;
	dy = cop->pos.vy - camera_position.vy;
	dz = cop->pos.vz - camera_position.vz;
	Draw_MulVec(&inv_camera_matrix, dx, dy, dz, NULL, view);
	Draw_SetTrans(view[0], view[1], view[2]);
	depth = view[2];

	/* the camera in model space (V0), for the plane tests */
	Draw_MulVec(&inv_matrixtable[yang], dx, dy, dz, NULL, campos);
	PD_SetRotMatrix((IMATRIX *)&CompoundMatrix[yang]);

	/* [A] psx-pc: the 3D path: the same transform in float from the world */
	PD_SetObjectRot(&matrixtable[yang]);
	PD_SetObjectPos(cop->pos.vx, cop->pos.vy, cop->pos.vz);

	tile_campos.vx = campos[0];
	tile_campos.vy = campos[1];
	tile_campos.vz = campos[2];

	model = modelpointers[cop->type];
	yangrot = (yang << 5) >> 6;

	if (depth - model->bounding_sphere >= 9000)
		subdiv = 0;
	else if (depth - model->bounding_sphere < 6000)
		subdiv = 0x20;
	else
		subdiv = 0x10;

	/* [A] psx-pc: no subdivision, the 3D path draws the polygons whole with perspective-correct
	   textures and clips them at the near plane, as the PC */
	subdiv = 0;
	scratchpad.plot.subdiv = subdiv;

	/* OT byte offsets in the original: depth / 2, clamped, and 0x1000 bytes further back */
	otz = depth >> 1;
	if (otz < 0x80)
		otz = 0x80;
	else if (otz > 0x3FFC)
		otz = 0x3FFC;
	otz &= 0xFFFC;
	tile_ot_near = otz >> 2;
	otz += 0x1000;
	if (otz > 0x3FFC)
		otz = 0x3FFC;
	tile_ot_far = (otz & 0xFFFC) >> 2;

	if ((model->shape_flags & 0x8000) != 0 || subdiv == 0)
		tile_verts_left = model->num_vertices;
	else
		tile_verts_left = model->tri_verts;

	tile_prim = primptr;
	tile_polys = (unsigned int *)model->poly_block;
	tile_verts = (SVECTOR *)model->vertices;
	tile_model_verts = tile_verts;
	tile_sxy_next = tile_sxy;
	tile_near = 0;

	table = (unsigned int *)model->point_normals;
	groups = table[0] & 0xFF;
	tile_lights = table + 1;
	groupdata = (unsigned int *)((char *)tile_lights + (table[0] >> 16));

	Tile_SetLightMatrix();

	for (;;)
	{
		/* 30a2c: the plane distances of the next 3 groups */
		dist = tile_plane[0];
		mac[0] = tile_plane[1];
		mac[1] = tile_plane[2];
		mi = 0;

		if (tile_verts_left >= 0)
		{
			Tile_LoadVerts();
			do
				Tile_StoreSXYNext();
			while (tile_verts_left >= 0);
		}

		for (planes = 3; ; )
		{
			hdr = *groupdata++;
			hi = hdr >> 16;

			if (dist <= 0)
			{
				/* facing away: skip the run words and the polys */
				groupdata = (unsigned int *)((char *)groupdata + ((hdr >> 8) & 0xFF));
				if ((hi & 0x8000) != 0)
					tile_near += 4;
				tile_polys = (unsigned int *)((char *)tile_polys + (hi & 0x3FF));
			}
			else
			{
				int idx;

				run = *groupdata;
				if ((hi & 0x8000) != 0)
					tile_near += 4;
				count = hdr & 0xFF;

				idx = hi >> 8;
				if ((hi & 0x4000) == 0)
					idx += yangrot;
				tile_colour = scratchpad.plot.planeColours[(idx & 0x1C) >> 2];

				/* the runs are sorted by distance: skip the ones the camera is past */
				while (((int)(run << 16) >> 17) + dist <= 0)
				{
					count -= run & 0x1F;
					tile_polys = (unsigned int *)((char *)tile_polys + ((run >> 14) & 0x3FC));
					run = *++groupdata;
					if (count <= 0)
					{
						// NOTE: the original loops on "break 1" here
						printError("DrawTile: bad run list in model %d\n", cop->type);
						return tile_prim;
					}
				}
				groupdata = (unsigned int *)((char *)groupdata + (run >> 24));

				if (scratchpad.plot.subdiv == 0)
				{
					do
						scratchpad.plot.tile_poly[tile_polys[0] & 7]();
					while (--count > 0);
				}
				else
				{
					do
					{
						unsigned int w0 = tile_polys[0];
						int level = 0;

						if ((w0 & 0x60) != 0)
							level = (w0 & 0x40) != 0 ? 0x10 : scratchpad.plot.subdiv;
						scratchpad.plot.tile_poly[(w0 & 7) + (level >> 2)]();
					}
					while (--count > 0);
				}
			}

			if (--groups <= 0)
				return tile_prim;

			if (--planes <= 0)
				break;
			dist = mac[mi++];
		}

		/* 30bb4: the next 3 plane normals; V0 back to the camera position */
		Tile_SetLightMatrix();
	}
#if 0
	int dx, dy, dz;
	int yang;
	int depth;
	int otz;
	int subdiv;
	int yangrot;
	int groups;
	int planes;
	int dist;
	int mac[2];
	int mi;
	int count;
	unsigned int hdr;
	unsigned int run;
	unsigned int hi;
	unsigned int *table;
	unsigned int *groupdata;
	MODEL *model;
	SVECTOR campos;

	yang = cop->yang & 0x3F;

	/* view-space position of the model: inverse camera matrix * (pos - camera) */
	dx = cop->pos.vx - CFC2_S(21);
	dy = cop->pos.vy - CFC2_S(22);
	dz = cop->pos.vz - CFC2_S(23);
	MTC2(dx, 9);
	MTC2(dy, 10);
	MTC2(dz, 11);
	gte_lcir();
	gte_SetLightMatrix(&inv_matrixtable[yang]);
	CTC2(MFC2(9), 5);
	CTC2(MFC2(10), 6);
	CTC2(MFC2(11), 7);
	depth = MFC2_S(11);

	/* the camera in model space (V0), for the plane tests */
	MTC2(dx, 9);
	MTC2(dy, 10);
	MTC2(dz, 11);
	gte_llir();
	gte_SetRotMatrix((IMATRIX *)&CompoundMatrix[yang]);
	campos.vx = MFC2(9);
	campos.vy = MFC2(10);
	campos.vz = MFC2(11);
	gte_ldv0(&campos);

	model = modelpointers[cop->type];
	yangrot = (yang << 5) >> 6;

	if (depth - model->bounding_sphere >= 9000)
		subdiv = 0;
	else if (depth - model->bounding_sphere < 6000)
		subdiv = 0x20;
	else
		subdiv = 0x10;
	scratchpad.plot.subdiv = subdiv;

	/* OT byte offsets in the original: depth / 2, clamped, and 0x1000 bytes further back */
	otz = depth >> 1;
	if (otz < 0x80)
		otz = 0x80;
	else if (otz > 0x3FFC)
		otz = 0x3FFC;
	otz &= 0xFFFC;
	tile_ot_near = ot + (otz >> 2);
	otz += 0x1000;
	if (otz > 0x3FFC)
		otz = 0x3FFC;
	tile_ot_far = ot + ((otz & 0xFFFC) >> 2);

	if ((model->shape_flags & 0x8000) != 0 || subdiv == 0)
		tile_verts_left = model->num_vertices;
	else
		tile_verts_left = model->tri_verts;

	tile_prim = primptr;
	tile_polys = (unsigned int *)model->poly_block;
	tile_verts = (SVECTOR *)model->vertices;
	tile_model_verts = tile_verts;
	tile_sxy_next = tile_sxy;
	tile_near = 0;

	table = (unsigned int *)model->point_normals;
	groups = table[0] & 0xFF;
	tile_lights = table + 1;
	groupdata = (unsigned int *)((char *)tile_lights + (table[0] >> 16));

	Tile_SetLightMatrix();

	for (;;)
	{
		/* 30a2c: the plane distances of the next 3 groups */
		dist = MFC2_S(25);
		mac[0] = MFC2_S(26);
		mac[1] = MFC2_S(27);
		mi = 0;

		if (tile_verts_left >= 0)
		{
			Tile_LoadVerts();
			do
				Tile_StoreSXYNext();
			while (tile_verts_left >= 0);
		}

		for (planes = 3; ; )
		{
			hdr = *groupdata++;
			hi = hdr >> 16;

			if (dist <= 0)
			{
				/* facing away: skip the run words and the polys */
				groupdata = (unsigned int *)((char *)groupdata + ((hdr >> 8) & 0xFF));
				if ((hi & 0x8000) != 0)
					tile_near += 4;
				tile_polys = (unsigned int *)((char *)tile_polys + (hi & 0x3FF));
			}
			else
			{
				int idx;

				run = *groupdata;
				if ((hi & 0x8000) != 0)
					tile_near += 4;
				count = hdr & 0xFF;

				idx = hi >> 8;
				if ((hi & 0x4000) == 0)
					idx += yangrot;
				tile_colour = scratchpad.plot.planeColours[(idx & 0x1C) >> 2];

				/* the runs are sorted by distance: skip the ones the camera is past */
				while (((int)(run << 16) >> 17) + dist <= 0)
				{
					count -= run & 0x1F;
					tile_polys = (unsigned int *)((char *)tile_polys + ((run >> 14) & 0x3FC));
					run = *++groupdata;
					if (count <= 0)
					{
						// NOTE: the original loops on "break 1" here
						printError("DrawTile: bad run list in model %d\n", cop->type);
						return tile_prim;
					}
				}
				groupdata = (unsigned int *)((char *)groupdata + (run >> 24));

				if (scratchpad.plot.subdiv == 0)
				{
					do
						scratchpad.plot.tile_poly[tile_polys[0] & 7]();
					while (--count > 0);
				}
				else
				{
					do
					{
						unsigned int w0 = tile_polys[0];
						int level = 0;

						if ((w0 & 0x60) != 0)
							level = (w0 & 0x40) != 0 ? 0x10 : scratchpad.plot.subdiv;
						scratchpad.plot.tile_poly[(w0 & 7) + (level >> 2)]();
					}
					while (--count > 0);
				}
			}

			if (--groups <= 0)
				return tile_prim;

			if (--planes <= 0)
				break;
			dist = mac[mi++];
		}

		/* 30bb4: the next 3 plane normals; V0 back to the camera position */
		gte_ldv0(&campos);
		Tile_SetLightMatrix();
	}
#endif
}

// [0x30ED0] [D] [A]
// NOTE: the original saves $ra and s0-s7 in a fixed area (0x89494, IDB "tileDrawFunc") because
// the DrawTile fragments use every register; the final "jr $ra" returns DrawTile's last
// primptr. The list holds at least one object (the loop tests after the call).
// NOTE: [A] psx-pc: DB has no members on the PC (no prim buffer, no OT in memory).
char *DrawAllBuildings(CELL_OBJECT **list, int count, DB *db)
{
	char *primptr = NULL;	/* NOTE: [A] psx-pc: no prim buffer and OT in memory (db->primptr, db->ot) */
	OTTYPE *ot = NULL;

	do
		primptr = DrawTile(*list++, primptr, ot);
	while (--count > 0);

	return primptr;
#if 0
	char *primptr = db->primptr;
	OTTYPE *ot = db->ot;

	do
		primptr = DrawTile(*list++, primptr, ot);
	while (--count > 0);

	return primptr;
#endif
}

// [0x31260] [D] [A]
// NOTE: [A] asm fragment: the square root, as ISquareRoot0 (the same table, 0x94430); x is never 0
// here (the edge crosses a clip line).
int Tile_Recip(int x)
{
	return ISquareRoot0(x);
}

// [0x312C4] [D] [A]
// NOTE: [A] asm fragment: the edge P-Q in tile_clip_delta (dy, du, dv) and dist (<< 12) over its
// length; the GTE registers it saves around the call are not needed here.
int Tile_ClipEdge(unsigned int pxy, unsigned int puv, unsigned int qxy, unsigned int quv, int dist)
{
	int dx = (short)qxy - (short)pxy;
	int dy = ((int)qxy >> 16) - ((int)pxy >> 16);

	tile_clip_delta[0] = dy;
	tile_clip_delta[1] = (quv & 0xFF) - (puv & 0xFF);
	tile_clip_delta[2] = (quv >> 8) - (puv >> 8);

	return dist / Tile_Recip(dx * dx + dy * dy);
}

// NOTE: [A] helper (loc_3140C, loc_314C4): a point on the clip line x (-128 or 640) at t along
// the edge from the point xy, uv (gpl12 with the 16-bit IR0).
static void Tile_ClipAddPoint(unsigned int xy, unsigned int uv, int t, int x)
{
	short ir0 = t;
	int y = ((int)xy >> 16) + ((ir0 * tile_clip_delta[0]) >> 12);
	int u = (uv & 0xFF) + ((ir0 * tile_clip_delta[1]) >> 12);
	int v = (uv >> 8) + ((ir0 * tile_clip_delta[2]) >> 12);

	tile_clip_out[tile_clip_count][0] = (y << 16) | (x & 0xFFFF);
	tile_clip_out[tile_clip_count][1] = ((v & 0xFF) << 8) | (u & 0xFF);
	tile_clip_count++;
}

// [0x3134C] [D] [A]
// NOTE: [A] asm fragment: one edge P-Q of the polygon against x -128 and 640 (Sutherland-Hodgman):
// P when inside, and where the edge crosses a line. When both ends are outside on different
// sides the original divides the second distance by P's x instead of the edge length; kept.
void Tile_ClipPoly(unsigned int pxy, unsigned int puv, unsigned int qxy, unsigned int quv)
{
	int px = (short)pxy;
	int qx = (short)qxy;
	int t;

	if (px < -128)
	{
		if (qx < -128)
			return;
		t = Tile_ClipEdge(pxy, puv, qxy, quv, (-128 - px) << 12);
	}
	else if (px <= 640)
	{
		tile_clip_out[tile_clip_count][0] = pxy;
		tile_clip_out[tile_clip_count][1] = puv;
		tile_clip_count++;

		if (qx > 640)
			t = Tile_ClipEdge(pxy, puv, qxy, quv, (qx - 640) << 12);
		else if (qx < -128)
			t = Tile_ClipEdge(pxy, puv, qxy, quv, (-128 - qx) << 12);
		else
			return;

		Tile_ClipAddPoint(qxy, quv, -t, qx > 0 ? 640 : -128);
		return;
	}
	else
	{
		if (qx > 640)
			return;
		t = Tile_ClipEdge(pxy, puv, qxy, quv, (px - 640) << 12);
	}

	Tile_ClipAddPoint(pxy, puv, t, px > 0 ? 640 : -128);

	if (qx > 640)
		t = ((qx - 640) << 12) / px;
	else if (qx < -128)
		t = ((-128 - qx) << 12) / px;
	else
		return;

	Tile_ClipAddPoint(qxy, quv, -t, qx > 0 ? 640 : -128);
}

// [0x316C8] [D] [A]
// NOTE: [A] asm fragment: a POLY_FT3 of 3 points of the clipped polygon.
// NOTE: [A] psx-pc: a PD_AddPoly at the OT index tile_clip_entry (entry is not used: the OT is not
// in memory).
void Tile_AddClippedFT3(OTTYPE *entry, int i0, int i1, int i2)
{
	unsigned int colour = tile_colour | 0x24000000;
	PD_VERT v[3];

	PD_SetVert(&v[0], tile_clip_out[i0][0], tile_clip_out[i0][1], colour);
	PD_SetVert(&v[1], tile_clip_out[i1][0], tile_clip_out[i1][1], colour);
	PD_SetVert(&v[2], tile_clip_out[i2][0], tile_clip_out[i2][1], colour);
	PD_AddPoly(tile_clip_entry, 3, PD_CodeFlags(colour), (unsigned short)(tile_mesh_tpage >> 16), (unsigned short)(tile_mesh_clut >> 16), v);
#if 0
	POLY_FT3 *prim = (POLY_FT3 *)tile_prim;

	setPolyFT3(prim);
	*(unsigned int *)&prim->r0 = tile_colour | 0x24000000;
	*(unsigned int *)&prim->x0 = tile_clip_out[i0][0];
	*(unsigned int *)&prim->u0 = (tile_clip_out[i0][1] & 0xFFFF) | tile_mesh_clut;
	*(unsigned int *)&prim->x1 = tile_clip_out[i1][0];
	*(unsigned int *)&prim->u1 = (tile_clip_out[i1][1] & 0xFFFF) | tile_mesh_tpage;
	*(unsigned int *)&prim->x2 = tile_clip_out[i2][0];
	*(unsigned int *)&prim->u2 = tile_clip_out[i2][1] & 0xFFFF;
	addPrim(entry, prim);
	tile_prim += sizeof(POLY_FT3);
#endif
}

// [0x31734] [D] [A]
// NOTE: [A] asm fragment: a POLY_FT4 of 4 points of the clipped polygon in drawing order (the
// prim takes them as 0, 1, 3, 2).
// NOTE: [A] psx-pc: see Tile_AddClippedFT3.
void Tile_AddClippedFT4(OTTYPE *entry, int i0, int i1, int i2, int i3)
{
	unsigned int colour = tile_colour | 0x2C000000;
	PD_VERT v[4];

	PD_SetVert(&v[0], tile_clip_out[i0][0], tile_clip_out[i0][1], colour);
	PD_SetVert(&v[1], tile_clip_out[i1][0], tile_clip_out[i1][1], colour);
	PD_SetVert(&v[2], tile_clip_out[i3][0], tile_clip_out[i3][1], colour);
	PD_SetVert(&v[3], tile_clip_out[i2][0], tile_clip_out[i2][1], colour);
	PD_AddPoly(tile_clip_entry, 4, PD_CodeFlags(colour), (unsigned short)(tile_mesh_tpage >> 16), (unsigned short)(tile_mesh_clut >> 16), v);
#if 0
	POLY_FT4 *prim = (POLY_FT4 *)tile_prim;

	setPolyFT4(prim);
	*(unsigned int *)&prim->r0 = tile_colour | 0x2C000000;
	*(unsigned int *)&prim->x0 = tile_clip_out[i0][0];
	*(unsigned int *)&prim->u0 = (tile_clip_out[i0][1] & 0xFFFF) | tile_mesh_clut;
	*(unsigned int *)&prim->x1 = tile_clip_out[i1][0];
	*(unsigned int *)&prim->u1 = (tile_clip_out[i1][1] & 0xFFFF) | tile_mesh_tpage;
	*(unsigned int *)&prim->x2 = tile_clip_out[i3][0];
	*(unsigned int *)&prim->u2 = tile_clip_out[i3][1] & 0xFFFF;
	*(unsigned int *)&prim->x3 = tile_clip_out[i2][0];
	*(unsigned int *)&prim->u3 = tile_clip_out[i2][1] & 0xFFFF;
	addPrim(entry, prim);
	tile_prim += sizeof(POLY_FT4);
#endif
}

// [0x31550] [D] [A]
// NOTE: [A] asm fragment: clips the quad in scratchpad.plot.clip (corners a, b, d, c, uv words
// with the clut and tpage in the first two) at x -128 and 640, then draws 3-6 points as FT3/FT4
// sorted as Tile_SubdivQuad; other counts are dropped.
// NOTE: [A] psx-pc: the OT entry is the index tile_clip_entry.
void Tile_ClipQuad(int depth)
{
	unsigned int *clip = (unsigned int *)scratchpad.plot.clip;

	tile_clip_count = 0;
	Tile_ClipPoly(clip[0], clip[4] & 0xFFFF, clip[1], clip[5] & 0xFFFF);
	Tile_ClipPoly(clip[1], clip[5] & 0xFFFF, clip[2], clip[6] & 0xFFFF);
	Tile_ClipPoly(clip[2], clip[6] & 0xFFFF, clip[3], clip[6] >> 16);
	Tile_ClipPoly(clip[3], clip[6] >> 16, clip[0], clip[4] & 0xFFFF);

	if ((tile_near & 0xF) == 0)
		tile_clip_entry = tile_ot_far;
	else
		tile_clip_entry = tile_ot_base + ((depth & 0x3FFC) >> 2);

	tile_mesh_clut = clip[4] & 0xFFFF0000;
	tile_mesh_tpage = clip[5] & 0xFFFF0000;

	switch (tile_clip_count)
	{
	case 3:
		Tile_AddClippedFT3(NULL, 0, 1, 2);
		break;
	case 4:
		Tile_AddClippedFT4(NULL, 0, 1, 2, 3);
		break;
	case 5:
		Tile_AddClippedFT3(NULL, 0, 1, 4);
		Tile_AddClippedFT4(NULL, 1, 2, 3, 4);
		break;
	case 6:
		Tile_AddClippedFT4(NULL, 0, 1, 2, 5);
		Tile_AddClippedFT4(NULL, 5, 2, 3, 4);
		break;
	}
#if 0
	unsigned int *clip = (unsigned int *)scratchpad.plot.clip;
	OTTYPE *entry;

	tile_clip_count = 0;
	Tile_ClipPoly(clip[0], clip[4] & 0xFFFF, clip[1], clip[5] & 0xFFFF);
	Tile_ClipPoly(clip[1], clip[5] & 0xFFFF, clip[2], clip[6] & 0xFFFF);
	Tile_ClipPoly(clip[2], clip[6] & 0xFFFF, clip[3], clip[6] >> 16);
	Tile_ClipPoly(clip[3], clip[6] >> 16, clip[0], clip[4] & 0xFFFF);

	if ((tile_near & 0xF) == 0)
		entry = tile_ot_far;
	else
		entry = (OTTYPE *)scratchpad.plot.ot + ((depth & 0x3FFC) >> 2);

	tile_mesh_clut = clip[4] & 0xFFFF0000;
	tile_mesh_tpage = clip[5] & 0xFFFF0000;

	switch (tile_clip_count)
	{
	case 3:
		Tile_AddClippedFT3(entry, 0, 1, 2);
		break;
	case 4:
		Tile_AddClippedFT4(entry, 0, 1, 2, 3);
		break;
	case 5:
		Tile_AddClippedFT3(entry, 0, 1, 4);
		Tile_AddClippedFT4(entry, 1, 2, 3, 4);
		break;
	case 6:
		Tile_AddClippedFT4(entry, 0, 1, 2, 5);
		Tile_AddClippedFT4(entry, 5, 2, 3, 4);
		break;
	}
#endif
}

// [0x14A8C] [D] [A]
// NOTE: [A] psx-pc: the primitives go to the PD lists (Engine/psxdraw.c), there is no primitive
// buffer, so spacefree never runs low: no car is cut and gForceLowDetailCars stays 0 here. On the
// PSX a full primitive buffer switches the far cars to low detail (and so skips their smoke rand()).
// NOTE: D1 has no view argument. It collects the visible civilian cars within 27000 (Manhattan
// X/Z distance from the camera), sorts them near to far and draws them with their model slot;
// car id = AI slot + 1. When the primitive buffer runs low the rest go low detail.
// NOTE: the loop covers 25 slots, the IDB types civilian_ai_data as [24] while its 0x7D0 bytes
// hold 25 CIV_STATEs (80 bytes); the count is taken from the array until the IDB is fixed.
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
	u_char carList[25];

	cameraX = camera_position.vx;
	cameraZ = camera_position.vz;

	num_cars_drawn = 0;
	numCars = 0;

	for (i = 0; i < (int)(sizeof(civilian_ai_data) / sizeof(civilian_ai_data[0])); i++)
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

// [A] a shadow POLY_FT4 (black, semi-transparent) of the packed screen points and uvs in prim order
// NOTE: [A] psx-pc: a PD_AddPoly3 at the OT index ot (the 3D path, the view vertices p in prim
// order), a PD_DECAL: it lies on the ground drawn before it; the prim code is kept below.
static void Spr_ShadowPoly(int ot, const unsigned int *xy, const unsigned short *uv, unsigned short clut,
	unsigned short tpage, const PD_VIEW *p)
{
	PD_VERT v[4];
	int i;

	for (i = 0; i < 4; i++)
		PD_SetVert(&v[i], xy[i], uv[i], 0);

	PD_AddPoly3(ot, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, tpage, clut, v, p);
#if 0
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
#endif
}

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
// NOTE: [A] psx-pc: the 3D path: the quad A D B C is drawn once (as addSpriteShadow draws it, the
// halves are the split of that quad for the PSX rasteriser), with the uvs uv0 uv3 uv1 uv2, through
// Spr_ShadowPoly (PD_AddPoly3, PD_DECAL); the midpoints and their uvs are not made.
// NOTE: [A] psx-pc: guess: the OT index of the whole quad is that of the halves' formula over its 4
// corners ((zA + zB + zC + zD) >> 5, + SPRITE_SHADOW_OT).
BOOL addSubdivSpriteShadow(POLYFT4LIT *poly, SVECTOR *verts)
{
	SVECTOR v[4];
	unsigned int xy[4];
	int z[4];
	PD_VIEW pv[4];
	unsigned int pxy[4];
	unsigned short puv[4];
	PD_VIEW p[4];
	unsigned short clut, tpage;
	static const int order[4] = { 0, 3, 1, 2 };	/* A D B C: the corners of the halves */
	int i, otz;

	clut = texture_cluts[poly->texture_set][*(unsigned short *)&poly->texture_id];
	tpage = texture_pages[poly->texture_set];

	Spr_ShadowVertex(&v[0], &verts[poly->v0]);
	Spr_ShadowVertex(&v[1], &verts[poly->v1]);
	Spr_ShadowVertex(&v[2], &verts[poly->v2]);
	Spr_ShadowVertex(&v[3], &verts[poly->v3]);

	for (i = 0; i < 4; i++)
		xy[i] = Draw_RtpsV(&v[i], &z[i], &pv[i]);

	for (i = 0; i < 4; i++)
	{
		pxy[i] = xy[order[i]];
		puv[i] = ((unsigned short *)&poly->uv0)[order[i]];
		p[i] = pv[order[i]];
	}

	otz = (z[0] + z[1] + z[2] + z[3]) >> 5;
	Spr_ShadowPoly(otz + SPRITE_SHADOW_OT, pxy, puv, clut, tpage, p);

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
// NOTE: [A] psx-pc: rtps / rtpt are Draw_Rtps, the prim Spr_ShadowPoly (PD_AddPoly3) at the same OT
// index; returns NULL (there is no prim; the caller ignores it). The 3D path: the view vertices go
// with it (PD_AddPoly3, PD_DECAL).
char *addSpriteShadow(POLYFT4LIT *poly, SVECTOR *verts)
{
	SVECTOR a, b, c, d;
	unsigned int xy[4];
	unsigned short uv[4];
	PD_VIEW p[4];
	unsigned short clut, tpage;
	int z;

	Spr_ShadowVertex(&a, &verts[poly->v0]);
	Spr_ShadowVertex(&b, &verts[poly->v1]);
	Spr_ShadowVertex(&c, &verts[poly->v2]);
	Spr_ShadowVertex(&d, &verts[poly->v3]);

	xy[3] = Draw_RtpsV(&a, NULL, &p[3]);
	xy[0] = Draw_RtpsV(&c, NULL, &p[0]);
	xy[1] = Draw_RtpsV(&d, NULL, &p[1]);
	xy[2] = Draw_RtpsV(&b, &z, &p[2]);

	clut = texture_cluts[poly->texture_set][*(unsigned short *)&poly->texture_id];
	tpage = texture_pages[poly->texture_set];
	uv[0] = *(unsigned short *)&poly->uv2;
	uv[1] = *(unsigned short *)&poly->uv3;
	uv[2] = *(unsigned short *)&poly->uv1;
	uv[3] = *(unsigned short *)&poly->uv0;

	Spr_ShadowPoly((z >> 3) + SPRITE_SHADOW_OT, xy, uv, clut, tpage, p);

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
// NOTE: [A] psx-pc: lcir is Draw_MulVec (IR), TR Draw_SetTrans (read back by DrawMapPSX), rtpt
// Draw_Rtps, the POLY_FT4s PD_AddPoly3 at the same OT index (relative to ot, current's OT); prim is
// returned unchanged. The 3D path: the sprite's quads in view space (Draw_RtpsV), with the float
// transform PD_SetObjectRot(&face_camera_work) (face_camera is camera x face_camera_work) and
// PD_SetObjectPos(camera + frustrum_delta: the object's world position). The face-camera rotation is
// the one the PSX uses, so the sprites still turn with the camera's yaw only (not screen-aligned).
char *Asm_PlotSprite(MODEL *model, char *prim, unsigned int *ot, int yang)
{
	SVECTOR *verts;
	unsigned int *poly;
	int entry;
	unsigned int sxy0, sxy1, sxy2, sxy3;
	unsigned int sxy4, sxy5, sxy6, sxy7;
	unsigned int colour;
	unsigned short tpage, clut;
	int view[3];
	int z;
	int otz;
	PD_VERT v[4];
	PD_VIEW pv[8];
	PD_VIEW p[4];

	Draw_MulVec(&inv_camera_matrix, frustrum_delta.vx, frustrum_delta.vy, frustrum_delta.vz, NULL, view);
	verts = (SVECTOR *)model->vertices;
	z = view[2];
	Draw_SetTrans(view[0], view[1], view[2]);

	/* [A] psx-pc: the 3D path */
	PD_SetObjectRot(&face_camera_work);
	PD_SetObjectPos(camera_position.vx + frustrum_delta.vx, camera_position.vy + frustrum_delta.vy,
		camera_position.vz + frustrum_delta.vz);

	if (z - 100 <= 0)
		return prim;

	sxy0 = Draw_RtpsV(&verts[0], NULL, &pv[0]);
	sxy1 = Draw_RtpsV(&verts[1], NULL, &pv[1]);
	sxy2 = Draw_RtpsV(&verts[2], NULL, &pv[2]);
	otz = yang == 48 ? 0x3E68 : z >> 1;
	entry = (otz & 0xFFFC) >> 2;
	poly = (unsigned int *)model->poly_block;
	colour = scratchpad.plot.colours[0];

	if ((model->num_vertices & 4) == 0)
	{
		/* two quads: vertices 4-7 (poly words 5, 7, 8) first, under vertices 0-3 */
		sxy4 = Draw_RtpsV(&verts[4], NULL, &pv[4]);
		sxy5 = Draw_RtpsV(&verts[5], NULL, &pv[5]);
		sxy6 = Draw_RtpsV(&verts[6], NULL, &pv[6]);
		tpage = SPR_TPAGE(poly[5]);
		clut = SPR_CLUT(poly[5]);
		/* V1 keeps vertex 5: SXY0 is vertex 7, SXY2 vertex 3 */
		sxy7 = Draw_RtpsV(&verts[7], NULL, &pv[7]);
		Draw_Rtps(&verts[5], NULL);
		sxy3 = Draw_RtpsV(&verts[3], NULL, &pv[3]);

		PD_SetVert(&v[0], sxy5, poly[7] >> 16, colour);
		PD_SetVert(&v[1], sxy4, poly[7], colour);
		PD_SetVert(&v[2], sxy6, poly[8], colour);
		PD_SetVert(&v[3], sxy7, poly[8] >> 16, colour);
		p[0] = pv[5];
		p[1] = pv[4];
		p[2] = pv[6];
		p[3] = pv[7];
		PD_AddPoly3(entry, 4, PD_CodeFlags(colour), tpage, clut, v, p);
	}
	else
	{
		sxy3 = Draw_RtpsV(&verts[3], NULL, &pv[3]);
	}

	tpage = SPR_TPAGE(poly[0]);
	clut = SPR_CLUT(poly[0]);
	PD_SetVert(&v[0], sxy3, poly[3] >> 16, colour);
	PD_SetVert(&v[1], sxy2, poly[3], colour);
	PD_SetVert(&v[2], sxy0, poly[2], colour);
	PD_SetVert(&v[3], sxy1, poly[2] >> 16, colour);
	p[0] = pv[3];
	p[1] = pv[2];
	p[2] = pv[0];
	p[3] = pv[1];
	PD_AddPoly3(entry, 4, PD_CodeFlags(colour), tpage, clut, v, p);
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
		*(unsigned short *)&p->u2 = poly[8];
		*(unsigned short *)&p->u3 = poly[8] >> 16;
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
	*(unsigned short *)&p->u2 = poly[2];
	*(unsigned short *)&p->u3 = poly[2] >> 16;
	p->clut = clut;
	p->tpage = tpage;
	addPrim(entry, p);
	return prim + sizeof(POLY_FT4);
#endif
}
// [0x2DCAC] [D] [A]
/* Draws a model with the current GTE matrix: the vertices are transformed into
   scratchpad.model.verts/depth, then each polygon goes to its PolygonDrawFunction handler. */
// NOTE: [A] psx-pc: rtpt / rtps are Draw_Rtps with the drawing's matrix (PD_SetRotMatrix /
// PD_SetTransVector of the caller, from its integer matrix); the handlers add PD prims on the 3D
// path, with the view vertices kept in mdl_view.
void PlotMDL_less_than_128(MODEL *model)
{
	SVECTOR *vertices;
	DVECTOR *verts;
	short *depth;
	unsigned char *poly_block;
	int i, n, type;
	int z0;

	vertices = (SVECTOR *)model->vertices;
	verts = scratchpad.model.verts;
	depth = scratchpad.model.depth;
	n = model->num_vertices;

	for (i = 0; i < n; i++)
	{
		*(unsigned int *)&verts[i] = Draw_RtpsV(&vertices[i], &z0, &mdl_view[i & (MDL_MAX_VIEW - 1)]);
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
// NOTE: [A] psx-pc: gte_ldtr is Draw_SetTrans, MulMatrix0 + ISetRotMatrix Draw_MulMatrix0 +
// PD_SetRotMatrix (the drawing's GTE, not the step's), rtpt / rtps Draw_Rtps.
// The 3D path: the rotation is PD_SetObjectRot(matrix) (camera x matrix in float); the translation
// is PD_SetObjectPos of the world position when the caller came through RenderModelWorld, else
// (the fallback) the integer view-space pos of the caller through PD_SetTransVector (Draw_SetTrans);
// the view vertices go to mdl_view for the handlers (Mdl_AddPoly, PD_AddPoly3).
void RenderModel(MODEL *model, IMATRIX *matrix, IVECTOR *pos, int zBias)
{
	SVECTOR *vertices;
	DVECTOR *verts;
	short *depth;
	unsigned char *poly_block;
	IMATRIX combined;
	int i, n;
	int z0;

	verts = scratchpad.model.verts;
	depth = scratchpad.model.depth;

	Draw_SetTrans(pos->vx, pos->vy, pos->vz);
	Draw_MulMatrix0(&inv_camera_matrix, matrix, &combined);
	PD_SetRotMatrix(&combined);
	PD_SetObjectRot(matrix);	/* [A] psx-pc: the 3D path */
	if (draw_model_world != NULL)
		PD_SetObjectPos(draw_model_world->vx, draw_model_world->vy, draw_model_world->vz);

	vertices = (SVECTOR *)model->vertices;
	n = model->num_vertices;

	for (i = 0; i < n; i++)
	{
		*(unsigned int *)&verts[i] = Draw_RtpsV(&vertices[i], &z0, &mdl_view[i & (MDL_MAX_VIEW - 1)]);

		/* a single leftover vertex gets no zBias */
		if (i == n - 1 && n % 3 == 1)
			depth[i] = z0 >> 3;
		else
			depth[i] = (z0 >> 3) + zBias;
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
// NOTE: [A] psx-pc: as RenderModel (the 3D path: PD_SetObjectRot(matrix), the world position of
// DrawEventModelWorld or else the integer pos, mdl_view).
int DrawEventModel(MODEL *model, IMATRIX *matrix, IVECTOR *pos)
{
	SVECTOR *vertices;
	DVECTOR *verts;
	short *depth;
	unsigned char *poly_block;
	IMATRIX combined;
	int i, n;
	int z0;
	int sum;

	verts = scratchpad.model.verts;
	depth = scratchpad.model.depth;
	sum = 0;

	Draw_SetTrans(pos->vx, pos->vy, pos->vz);
	Draw_MulMatrix0(&inv_camera_matrix, matrix, &combined);
	PD_SetRotMatrix(&combined);
	PD_SetObjectRot(matrix);	/* [A] psx-pc: the 3D path */
	if (draw_model_world != NULL)
		PD_SetObjectPos(draw_model_world->vx, draw_model_world->vy, draw_model_world->vz);

	vertices = (SVECTOR *)model->vertices;
	n = model->num_vertices;

	for (i = 0; i < n; i++)
	{
		*(unsigned int *)&verts[i] = Draw_RtpsV(&vertices[i], &z0, &mdl_view[i & (MDL_MAX_VIEW - 1)]);
		depth[i] = z0 >> 3;

		/* a single leftover vertex is not summed */
		if (!(i == n - 1 && n % 3 == 1))
			sum += depth[i];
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
// NOTE: [A] psx-pc: RenderModel on the 3D path with the float translation from the world: pos is
// the view-space position the PSX code passes (kept for the integer results), world the model's
// world position (PD_SetObjectPos). For the callers that have it (low-detail cars, hubcaps, heads).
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
// The window reflections: the shiny objects DrawMapPSX collected in transparent_buffer. The
// first polygon of each model gets a subtracted grey underlay (POLY_F3/F4) and the
// ShinyTexturePage reflection on top (POLY_FT3/FT4, additive), behind a DR_MODE that sets the
// underlay's subtract mode; the uvs come from the model x/y and scroll with the camera.
// NOTE: the matrix, translation, scroll and texture are set up only for the first object (as in
// the original); the others are drawn with them too.
// NOTE: the original keeps the screen points, uvs and scroll in the scratchpad
// (SCRATCHPAD.shiny: verts, uv, u_offset/v_offset); locals here.
// NOTE: [A] psx-pc: Apply_InvCameraMatrixSetTrans sets the drawing's translation, rtpt / rtps are
// Draw_Rtps, the prims PD_AddPoly3 / PD_AddDrawMode at the same OT index and in the same order.
// The 3D path: the float transform PD_SetObjectRot(&matrixtable[yang]) / PD_SetObjectPos(pos) of
// the first object, as the PSX one; the underlay and the reflection are PD_DECAL (they lie on the
// building's windows, drawn before them).
// NOTE: guess: avsz3 / avsz4 with the PsyQ default ZSF3 0x555 / ZSF4 0x400 (SetGeomScreen does not set
// them; not checked against the game's values).
void DrawShinyObjects(int count)
{
	CELL_OBJECT **list;
	CELL_OBJECT *cop;
	MODEL *model;
	SVECTOR *verts;
	unsigned char *poly_block;
	unsigned int sxy[4];
	int z[4];
	unsigned char uv[4][2];
	int u_offset, v_offset;
	unsigned short clut, tpage;
	PD_VERT fv[4];
	PD_VERT tv[4];
	PD_VIEW pv[4];
	PD_VIEW p[4];
	int index, otz, k, n;
	unsigned int under, tint;
	static const int order[4] = { 0, 1, 3, 2 };	/* the prim corners: 0, 1, 3, 2 of the model */

	list = transparent_buffer;
	u_offset = v_offset = 0;
	clut = tpage = 0;
	under = PD_RGB(SHINY_UNDERLAY, SHINY_UNDERLAY, SHINY_UNDERLAY);
	tint = PD_RGB(SHINY_TINT_RG, SHINY_TINT_RG, SHINY_TINT_B);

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
			PD_SetRotMatrix((IMATRIX *)&CompoundMatrix[cop->yang]);

			/* [A] psx-pc: the 3D path */
			PD_SetObjectRot(&matrixtable[cop->yang]);
			PD_SetObjectPos(cop->pos.vx, cop->pos.vy, cop->pos.vz);

			clut = texture_cluts[ShinyTexturePage][0];
			tpage = texture_pages[ShinyTexturePage] | TPAGE_SEMITRANS_ADD;
		}

		n = (*poly_block & 1) ? 4 : 3;

		for (k = 0; k < n; k++)
		{
			sxy[k] = Draw_RtpsV(&verts[k], &z[k], &pv[k]);
			uv[k][0] = SHINY_U(verts[k].vx, u_offset);
			uv[k][1] = SHINY_V(verts[k].vy, v_offset);
		}

		if (n == 4)
		{
			if ((short)sxy[0] < 0 && (short)sxy[1] < 0 && (short)sxy[2] < 0 && (short)sxy[3] < 0)
				continue;

			if ((short)sxy[0] > SHINY_SCREEN_RIGHT && (short)sxy[1] > SHINY_SCREEN_RIGHT &&
				(short)sxy[2] > SHINY_SCREEN_RIGHT && (short)sxy[3] > SHINY_SCREEN_RIGHT)
				continue;

			otz = (z[0] + z[1] + z[2] + z[3]) >> 2;		/* avsz4, ZSF4 0x400 */
		}
		else
		{
			if ((short)sxy[0] < 0 && (short)sxy[1] < 0 && (short)sxy[2] < 0)
				continue;

			if ((short)sxy[0] > SHINY_SCREEN_RIGHT && (short)sxy[1] > SHINY_SCREEN_RIGHT &&
				(short)sxy[2] > SHINY_SCREEN_RIGHT)
				continue;

			otz = ((z[0] + z[1] + z[2]) * 0x555) >> 12;	/* avsz3, ZSF3 0x555 */
		}

		otz = (otz >> 1) + SHINY_OT_BIAS;

		if (otz < SHINY_OT_MIN)
			continue;

		for (k = 0; k < n; k++)
		{
			int c = n == 4 ? order[k] : k;

			PD_SetVert(&tv[k], sxy[c], uv[c][0] | (uv[c][1] << 8), tint);
			PD_SetVert(&fv[k], sxy[c], 0, under);
			p[k] = pv[c];
		}

		/* addPrim of the FT, the F, then the DR_MODE: drawn mode, F, FT */
		PD_AddPoly3(otz, n, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, tpage, clut, tv, p);
		PD_AddPoly3(otz, n, PD_SEMITRANS | PD_DECAL, 0, 0, fv, p);
		PD_AddDrawMode(otz, SHINY_MODE_TPAGE);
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
// NOTE: [A] psx-pc: rtpt / rtps are Draw_Rtps, the POLY_F4 a PD_AddPoly3 at the same OT index (the
// 3D path, the view vertices of the points). The box is a backdrop scaled down by 16 (so nearer
// than it is) that the PSX draws first and everything covers: PD_NODEPTHTEST, as the sky, so it
// neither hides nor is hidden by the world through the depth buffer.
static void Lvl5MeshQuad(SVECTOR *p, const unsigned char *q)
{
	PD_VERT v[4];
	PD_VIEW pv[4];
	int colour;
	int k;

	colour = q[4] == 0 ? lvl5MeshColour0 : q[4] == 1 ? lvl5MeshColour1 : lvl5MeshColour2;

	if (gNight != 0)
		colour >>= 2;

	if (p[q[0]].vz < LVL5_MESH_MIN_Z || p[q[1]].vz < LVL5_MESH_MIN_Z ||
		p[q[2]].vz < LVL5_MESH_MIN_Z || p[q[3]].vz < LVL5_MESH_MIN_Z)
		return;

	for (k = 0; k < 4; k++)
		PD_SetVert(&v[k], Draw_RtpsV(&p[q[k]], NULL, &pv[k]), 0, colour);

	PD_AddPoly3(OTSIZE - 1, 4, PD_NODEPTHTEST, 0, 0, v, pv);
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
// NOTE: [A] psx-pc: ISetRotMatrix / gte_ldtr are PD_SetRotMatrix / Draw_SetTrans (the drawing's GTE).
// The 3D path (Lvl5MeshQuad): the points are already in view space (identity matrix), so the float
// transform from these integer loads is the PSX one.
DB *DrawLevel5FixedMesh(void)
{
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

	PD_SetRotMatrix(&fixedMeshMatrix);
	Draw_SetTrans(dummy.vx, dummy.vy, dummy.vz);

	for (i = 0; i < 4; i++)
		Lvl5MeshQuad(p, lvl5_mesh_sides[i]);

	end = inv_camera_matrix.m[2][0] <= 0 ? lvl5_mesh_end_west : lvl5_mesh_end_east;

	for (i = 0; i < 3; i++)
		Lvl5MeshQuad(p, end[i]);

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

/* The model polygon handlers. They take no arguments: the polygon is scratchpad.model.poly,
   the screen vertices scratchpad.model.verts and their depths scratchpad.model.depth_ptr
   (see PlotMDL_less_than_128). Triangles with flat/gouraud colour use vertices poly[1..3],
   all others poly[4..6] or poly[4..7]; quads are drawn in the vertex order 4, 5, 7, 6.
   The textured ones take texture set poly[1], texture id u16 at poly + 2 and combointensity. */
#define MDL_SXY(n)		(*(int *)&scratchpad.model.verts[poly[n]])
#define MDL_DEPTH3(a, b, c)	((depth_ptr[poly[a]] + depth_ptr[poly[b]] + depth_ptr[poly[c]]) / 3)
#define MDL_DEPTH4		((depth_ptr[poly[4]] + depth_ptr[poly[5]] + depth_ptr[poly[6]] + depth_ptr[poly[7]]) / 4)
#define MDL_UV(o)		(poly[o] | (poly[(o) + 1] << 8))		/* [A] the uv halfword at byte o */
#define MDL_TPAGE		texture_pages[poly[1]]
#define MDL_CLUT		texture_cluts[poly[1]][*(unsigned short *)(poly + 2)]

// [A]
// NOTE: [A] psx-pc: the prim of a model polygon handler as a PD_AddPoly3 (the 3D path): n vertices
// with the model vertex indices vi (their view vertices mdl_view, made beside
// scratchpad.model.verts by PlotMDL_less_than_128 / RenderModel / DrawEventModel), uv halfwords uv
// (NULL: untextured) and colours rgb (one, or per vertex with PD_GOURAUD).
static void Mdl_AddPoly(int ot, int n, int flags, const int *vi, const unsigned int *uv, const unsigned int *rgb,
	unsigned short tpage, unsigned short clut)
{
	PD_VERT v[4];
	PD_VIEW p[4];
	int k;

	for (k = 0; k < n; k++)
	{
		PD_SetVert(&v[k], *(unsigned int *)&scratchpad.model.verts[vi[k]], uv ? uv[k] : 0,
			(flags & PD_GOURAUD) ? rgb[k] : rgb[0]);
		p[k] = mdl_view[vi[k] & (MDL_MAX_VIEW - 1)];
	}

	PD_AddPoly3(ot, n, flags, tpage, clut, v, p);
}

// [0x35BC8] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYF3_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[3] = { poly[1], poly[2], poly[3] };
	unsigned int rgb[1] = { 0 };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(1), MDL_SXY(2), MDL_SXY(3)) > 0 )
	{
		ot_index = MDL_DEPTH3(1, 2, 3);
		Mdl_AddPoly(ot_index, 3, 0, vi, NULL, rgb, 0, 0);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_F3 *prim = (POLY_F3 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(1), MDL_SXY(2), MDL_SXY(3)) > 0 )
	{
		*(unsigned int *)&prim->r0 = 0;
		setPolyF3(prim);
		*(int *)&prim->x0 = MDL_SXY(1);
		*(int *)&prim->x1 = MDL_SXY(2);
		*(int *)&prim->x2 = MDL_SXY(3);
		ot_index = MDL_DEPTH3(1, 2, 3);
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_F3);
	}
#endif
}

// [0x35DA8] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYF4_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[4] = { poly[4], poly[5], poly[7], poly[6] };
	unsigned int rgb[1] = { 0 };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH4;
		Mdl_AddPoly(ot_index, 4, 0, vi, NULL, rgb, 0, 0);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_F4 *prim = (POLY_F4 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = 0;
		setPolyF4(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(7);
		*(int *)&prim->x3 = MDL_SXY(6);
		ot_index = MDL_DEPTH4;
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_F4);
	}
#endif
}

// [0x35FF4] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYG3_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[3] = { poly[1], poly[2], poly[3] };
	unsigned int rgb[3] = { ((unsigned int *)poly)[1], ((unsigned int *)poly)[2], ((unsigned int *)poly)[3] };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(1), MDL_SXY(2), MDL_SXY(3)) > 0 )
	{
		ot_index = MDL_DEPTH3(1, 2, 3);
		Mdl_AddPoly(ot_index, 3, PD_GOURAUD, vi, NULL, rgb, 0, 0);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_G3 *prim = (POLY_G3 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(1), MDL_SXY(2), MDL_SXY(3)) > 0 )
	{
		/* a colour per vertex: words 1..3 */
		*(unsigned int *)&prim->r0 = ((unsigned int *)poly)[1];
		*(unsigned int *)&prim->r1 = ((unsigned int *)poly)[2];
		*(unsigned int *)&prim->r2 = ((unsigned int *)poly)[3];
		setPolyG3(prim);
		*(int *)&prim->x0 = MDL_SXY(1);
		*(int *)&prim->x1 = MDL_SXY(2);
		*(int *)&prim->x2 = MDL_SXY(3);
		ot_index = MDL_DEPTH3(1, 2, 3);
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_G3);
	}
#endif
}

// [0x36218] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYG4_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[4] = { poly[4], poly[5], poly[7], poly[6] };
	unsigned int rgb[4] = { ((unsigned int *)poly)[2], ((unsigned int *)poly)[3], ((unsigned int *)poly)[4], ((unsigned int *)poly)[5] };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH4;
		Mdl_AddPoly(ot_index, 4, PD_GOURAUD, vi, NULL, rgb, 0, 0);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_G4 *prim = (POLY_G4 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		/* a colour per vertex: words 2..5 */
		*(unsigned int *)&prim->r0 = ((unsigned int *)poly)[2];
		*(unsigned int *)&prim->r1 = ((unsigned int *)poly)[3];
		*(unsigned int *)&prim->r2 = ((unsigned int *)poly)[4];
		*(unsigned int *)&prim->r3 = ((unsigned int *)poly)[5];
		setPolyG4(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(7);
		*(int *)&prim->x3 = MDL_SXY(6);
		ot_index = MDL_DEPTH4;
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_G4);
	}
#endif
}

// [0x36490] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYFT3_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[3] = { poly[4], poly[5], poly[6] };
	unsigned int uv[3] = { MDL_UV(8), MDL_UV(10), MDL_UV(12) };
	unsigned int rgb[1] = { combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH3(4, 5, 6);
		Mdl_AddPoly(ot_index, 3, PD_TEXTURED, vi, uv, rgb, MDL_TPAGE, MDL_CLUT);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_FT3 *prim = (POLY_FT3 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		setPolyFT3(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(6);
		prim->u0 = poly[8];
		prim->v0 = poly[9];
		prim->u1 = poly[10];
		prim->v1 = poly[11];
		prim->u2 = poly[12];
		prim->v2 = poly[13];
		prim->clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)];
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH3(4, 5, 6);
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_FT3);
	}
#endif
}

// [0x36724] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYFT4_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[4] = { poly[4], poly[5], poly[7], poly[6] };
	unsigned int uv[4] = { MDL_UV(8), MDL_UV(10), MDL_UV(14), MDL_UV(12) };
	unsigned int rgb[1] = { combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH4;
		Mdl_AddPoly(ot_index, 4, PD_TEXTURED, vi, uv, rgb, MDL_TPAGE, MDL_CLUT);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_FT4 *prim = (POLY_FT4 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		setPolyFT4(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(7);
		*(int *)&prim->x3 = MDL_SXY(6);
		prim->u0 = poly[8];
		prim->v0 = poly[9];
		prim->u1 = poly[10];
		prim->v1 = poly[11];
		prim->u2 = poly[14];
		prim->v2 = poly[15];
		prim->u3 = poly[12];
		prim->v3 = poly[13];
		prim->clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)];
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH4;
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_FT4);
	}
#endif
}

// [0x36A18] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYGT3_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[3] = { poly[4], poly[5], poly[6] };
	unsigned int uv[3] = { MDL_UV(8), MDL_UV(10), MDL_UV(12) };
	unsigned int rgb[3] = { combointensity, combointensity, combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH3(4, 5, 6);
		Mdl_AddPoly(ot_index, 3, PD_TEXTURED | PD_GOURAUD, vi, uv, rgb, MDL_TPAGE, MDL_CLUT);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_GT3 *prim = (POLY_GT3 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		*(unsigned int *)&prim->r1 = combointensity;
		*(unsigned int *)&prim->r2 = combointensity;
		setPolyGT3(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(6);
		prim->u0 = poly[8];
		prim->v0 = poly[9];
		prim->u1 = poly[10];
		prim->v1 = poly[11];
		prim->u2 = poly[12];
		prim->v2 = poly[13];
		prim->clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)];
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH3(4, 5, 6);
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_GT3);
	}
#endif
}

// [0x36CB4] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYGT4_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[4] = { poly[4], poly[5], poly[7], poly[6] };
	unsigned int uv[4] = { MDL_UV(8), MDL_UV(10), MDL_UV(14), MDL_UV(12) };
	unsigned int rgb[4] = { combointensity, combointensity, combointensity, combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH4;
		Mdl_AddPoly(ot_index, 4, PD_TEXTURED | PD_GOURAUD, vi, uv, rgb, MDL_TPAGE, MDL_CLUT);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_GT4 *prim = (POLY_GT4 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		*(unsigned int *)&prim->r1 = combointensity;
		*(unsigned int *)&prim->r2 = combointensity;
		*(unsigned int *)&prim->r3 = combointensity;
		setPolyGT4(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(7);
		*(int *)&prim->x3 = MDL_SXY(6);
		prim->u0 = poly[8];
		prim->v0 = poly[9];
		prim->u1 = poly[10];
		prim->v1 = poly[11];
		prim->u2 = poly[14];
		prim->v2 = poly[15];
		prim->u3 = poly[12];
		prim->v3 = poly[13];
		prim->clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)];
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH4;
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_GT4);
	}
#endif
}

// [0x36FB4] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
// The off-screen POLY_FT3 that only sets its tpage is a PD_AddDrawMode.
void DrawPOLYF3_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[3] = { poly[1], poly[2], poly[3] };
	unsigned int rgb[1] = { 0 };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(1), MDL_SXY(2), MDL_SXY(3)) > 0 )
	{
		ot_index = MDL_DEPTH3(1, 2, 3);
		Mdl_AddPoly(ot_index, 3, transparent != 0 ? PD_SEMITRANS : 0, vi, NULL, rgb, 0, 0);

		if ( transparent != 0 )
		{
			/* the off-screen FT3 at the same depth, drawn before the F3: its tpage 0x20 sets the
			   semi-transparency mode (abr 1, additive) */
			PD_AddDrawMode(ot_index, 0x20);
		}
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_F3 *prim = (POLY_F3 *)current->primptr;
	POLY_FT3 *null;
	int ot_index;

	if ( NormalClip(MDL_SXY(1), MDL_SXY(2), MDL_SXY(3)) > 0 )
	{
		*(unsigned int *)&prim->r0 = 0;
		setPolyF3(prim);
		*(int *)&prim->x0 = MDL_SXY(1);
		*(int *)&prim->x1 = MDL_SXY(2);
		*(int *)&prim->x2 = MDL_SXY(3);
		ot_index = MDL_DEPTH3(1, 2, 3);
		setSemiTrans(prim, transparent != 0);
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_F3);

		if ( transparent != 0 )
		{
			/* an off-screen FT3 at the same depth, drawn before the F3: its tpage 0x20
			   sets the semi-transparency mode (abr 1, additive) the F3 is drawn with */
			null = (POLY_FT3 *)current->primptr;
			setPolyFT3(null);
			null->x0 = -1;
			null->y0 = -1;
			null->x1 = -1;
			null->y1 = -1;
			null->x2 = -1;
			null->y2 = -1;
			null->tpage = 0x20;
			addPrim(current->ot + ot_index, null);
			current->primptr += sizeof(POLY_FT3);
		}
	}
#endif
}

// [0x37274] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYF4_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[4] = { poly[4], poly[5], poly[7], poly[6] };
	unsigned int rgb[1] = { 0 };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH4;
		Mdl_AddPoly(ot_index, 4, 0, vi, NULL, rgb, 0, 0);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_F4 *prim = (POLY_F4 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = 0;
		setPolyF4(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(7);
		*(int *)&prim->x3 = MDL_SXY(6);
		ot_index = MDL_DEPTH4;
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_F4);
	}
#endif
}

// [0x374C0] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYG3_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[3] = { poly[1], poly[2], poly[3] };
	unsigned int rgb[3] = { PD_RGB(poly[8], poly[9], poly[10]), PD_RGB(poly[8], poly[9], poly[10]), PD_RGB(poly[8], poly[9], poly[10]) };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(1), MDL_SXY(2), MDL_SXY(3)) > 0 )
	{
		ot_index = MDL_DEPTH3(1, 2, 3);
		Mdl_AddPoly(ot_index, 3, PD_GOURAUD, vi, NULL, rgb, 0, 0);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_G3 *prim = (POLY_G3 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(1), MDL_SXY(2), MDL_SXY(3)) > 0 )
	{
		/* one colour (bytes 8..10) for all vertices */
		setRGB0(prim, poly[8], poly[9], poly[10]);
		setRGB1(prim, poly[8], poly[9], poly[10]);
		setRGB2(prim, poly[8], poly[9], poly[10]);
		setPolyG3(prim);
		*(int *)&prim->x0 = MDL_SXY(1);
		*(int *)&prim->x1 = MDL_SXY(2);
		*(int *)&prim->x2 = MDL_SXY(3);
		ot_index = MDL_DEPTH3(1, 2, 3);
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_G3);
	}
#endif
}

// [0x3772C] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYG4_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[4] = { poly[4], poly[5], poly[7], poly[6] };
	unsigned int rgb[4] = { PD_RGB(poly[12], poly[13], poly[14]), PD_RGB(poly[12], poly[13], poly[14]), PD_RGB(poly[12], poly[13], poly[14]), PD_RGB(poly[12], poly[13], poly[14]) };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH4;
		Mdl_AddPoly(ot_index, 4, PD_GOURAUD, vi, NULL, rgb, 0, 0);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_G4 *prim = (POLY_G4 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		/* one colour (bytes 12..14) for all vertices */
		setRGB0(prim, poly[12], poly[13], poly[14]);
		setRGB1(prim, poly[12], poly[13], poly[14]);
		setRGB2(prim, poly[12], poly[13], poly[14]);
		setRGB3(prim, poly[12], poly[13], poly[14]);
		setPolyG4(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(7);
		*(int *)&prim->x3 = MDL_SXY(6);
		ot_index = MDL_DEPTH4;
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_G4);
	}
#endif
}

// [0x37A04] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYFT3_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[3] = { poly[4], poly[5], poly[6] };
	unsigned int uv[3] = { MDL_UV(8), MDL_UV(10), MDL_UV(12) };
	unsigned int rgb[1] = { combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH3(4, 5, 6);

		if ( ot_index > 0 )
			Mdl_AddPoly(ot_index, 3, PD_TEXTURED, vi, uv, rgb, MDL_TPAGE, MDL_CLUT);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_FT3 *prim = (POLY_FT3 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		setPolyFT3(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(6);
		prim->u0 = poly[8];
		prim->v0 = poly[9];
		prim->u1 = poly[10];
		prim->v1 = poly[11];
		prim->u2 = poly[12];
		prim->v2 = poly[13];
		prim->clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)];
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH3(4, 5, 6);

		if ( ot_index > 0 )
		{
			addPrim(current->ot + ot_index, prim);
			current->primptr += sizeof(POLY_FT3);
		}
	}
#endif
}

// [0x37C9C] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYFT4_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[4] = { poly[4], poly[5], poly[7], poly[6] };
	unsigned int uv[4] = { MDL_UV(8), MDL_UV(10), MDL_UV(14), MDL_UV(12) };
	unsigned int rgb[1] = { combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH4;

		if ( ot_index > 0 )
			Mdl_AddPoly(ot_index, 4, PD_TEXTURED, vi, uv, rgb, MDL_TPAGE, MDL_CLUT);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_FT4 *prim = (POLY_FT4 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		setPolyFT4(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(7);
		*(int *)&prim->x3 = MDL_SXY(6);
		*(unsigned short *)&prim->u0 = *(unsigned short *)(poly + 8);
		*(unsigned short *)&prim->u1 = *(unsigned short *)(poly + 10);
		*(unsigned short *)&prim->u2 = *(unsigned short *)(poly + 14);
		*(unsigned short *)&prim->u3 = *(unsigned short *)(poly + 12);
		prim->clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)];
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH4;

		if ( ot_index > 0 )
		{
			addPrim(current->ot + ot_index, prim);
			current->primptr += sizeof(POLY_FT4);
		}
	}
#endif
}

// [0x37EF8] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYGT3_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[3] = { poly[4], poly[5], poly[6] };
	unsigned int uv[3] = { MDL_UV(12), MDL_UV(14), MDL_UV(16) };
	unsigned int rgb[3] = { combointensity, combointensity, combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH3(4, 5, 6);
		Mdl_AddPoly(ot_index, 3, PD_TEXTURED | PD_GOURAUD, vi, uv, rgb, MDL_TPAGE, MDL_CLUT);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_GT3 *prim = (POLY_GT3 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		*(unsigned int *)&prim->r1 = combointensity;
		*(unsigned int *)&prim->r2 = combointensity;
		setPolyGT3(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(6);
		/* uv at bytes 12, 14, 16 */
		*(unsigned short *)&prim->u0 = *(unsigned short *)(poly + 12);
		*(unsigned short *)&prim->u1 = *(unsigned short *)(poly + 14);
		*(unsigned short *)&prim->u2 = *(unsigned short *)(poly + 16);
		prim->clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)];
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH3(4, 5, 6);
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_GT3);
	}
#endif
}

// [0x3811C] [D] [A]
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYGT4_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[4] = { poly[4], poly[5], poly[7], poly[6] };
	unsigned int uv[4] = { MDL_UV(12), MDL_UV(14), MDL_UV(18), MDL_UV(16) };
	unsigned int rgb[4] = { combointensity, combointensity, combointensity, combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		ot_index = MDL_DEPTH4;
		Mdl_AddPoly(ot_index, 4, PD_TEXTURED | PD_GOURAUD, vi, uv, rgb, MDL_TPAGE, MDL_CLUT);
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_GT4 *prim = (POLY_GT4 *)current->primptr;
	int ot_index;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		*(unsigned int *)&prim->r1 = combointensity;
		*(unsigned int *)&prim->r2 = combointensity;
		*(unsigned int *)&prim->r3 = combointensity;
		setPolyGT4(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(7);
		*(int *)&prim->x3 = MDL_SXY(6);
		/* uv at bytes 12..19 */
		*(unsigned short *)&prim->u0 = *(unsigned short *)(poly + 12);
		*(unsigned short *)&prim->u1 = *(unsigned short *)(poly + 14);
		*(unsigned short *)&prim->u2 = *(unsigned short *)(poly + 18);
		*(unsigned short *)&prim->u3 = *(unsigned short *)(poly + 16);
		prim->clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)];
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH4;
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_GT4);
	}
#endif
}

/* indexed by the polygon type (poly[0] & 0x1F); types 32..55 repeat 0..23 */
void (*PolygonDrawFunction[56])(void) = {
	DrawPOLYF3_1, DrawPOLYF4_1, DrawPOLYG3_1, DrawPOLYG4_1, DrawPOLYFT3_2, DrawPOLYFT4_2, DrawPOLYGT3_1, DrawPOLYGT4_1,
	DrawPOLYF3_1, DrawPOLYF4_1, DrawPOLYFT3_2, DrawPOLYFT4_2, NULL, NULL, NULL, NULL,
	DrawPOLYF3_2, DrawPOLYF4_2, DrawPOLYG3_2, DrawPOLYG4_2, DrawPOLYFT3_1, DrawPOLYFT4_1, DrawPOLYGT3_2, DrawPOLYGT4_2,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawPOLYF3_1, DrawPOLYF4_1, DrawPOLYG3_1, DrawPOLYG4_1, DrawPOLYFT3_2, DrawPOLYFT4_2, DrawPOLYGT3_1, DrawPOLYGT4_1,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawPOLYF3_2, DrawPOLYF4_2, DrawPOLYG3_2, DrawPOLYG4_2, DrawPOLYFT3_2, DrawPOLYFT4_2, DrawPOLYGT3_2, DrawPOLYGT4_2
};	/* 0x89FFC */

// [A]
// NOTE: added - the clut of a car polygon (texture set poly[1], texture id u16 at poly + 2) in
// the palette gCarPalette: texture_cluts for palette 1, else the civ_clut entry made by
// ProcessCarModelLump (CIV_CLUT_PER_PAGE per page, CIV_CLUT_PER_TEXTURE per texture, two per
// palette from palette 2); inline in DrawPOLYGT3_CAR and DrawPOLYGT4_CAR.
static unsigned short CarPolyClut(unsigned char *poly)
{
	int texture = *(unsigned short *)(poly + 2);

	if (gCarPalette == 1)
		return texture_cluts[poly[1]][texture];

	return civ_clut[(poly[1] - first_paletised_page) * CIV_CLUT_PER_PAGE
		+ texture * CIV_CLUT_PER_TEXTURE + (gCarPalette - 2) * 2];
}

// [0x38DA4] [D] [A]
// A car low detail model triangle (modelPolyDrawFuncs[6]): as DrawPOLYGT3_2, but the u values
// are moved by the car's dent uv offset (gTempCarUVPtr) and the clut is the car palette
// (texture_cluts with gCarPalette 1, else civ_clut).
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYGT3_CAR(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[3] = { poly[4], poly[5], poly[6] };
	unsigned char du;
	unsigned int uv[3];
	unsigned int rgb[3] = { combointensity, combointensity, combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		du = gTempCarUVPtr->u3;
		uv[0] = (unsigned char)(poly[12] + du) | (poly[13] << 8);
		uv[1] = (unsigned char)(poly[14] + du) | (poly[15] << 8);
		uv[2] = (unsigned char)(poly[16] + du) | (poly[17] << 8);
		ot_index = MDL_DEPTH3(4, 5, 6);
		Mdl_AddPoly(ot_index, 3, PD_TEXTURED | PD_GOURAUD, vi, uv, rgb, MDL_TPAGE, CarPolyClut(poly));
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_GT3 *prim = (POLY_GT3 *)current->primptr;
	int ot_index;
	unsigned char du;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		*(unsigned int *)&prim->r1 = combointensity;
		*(unsigned int *)&prim->r2 = combointensity;
		setPolyGT3(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(6);
		/* uv at bytes 12, 14, 16 */
		du = gTempCarUVPtr->u3;
		prim->u0 = poly[12] + du;
		prim->v0 = poly[13];
		prim->u1 = poly[14] + du;
		prim->v1 = poly[15];
		prim->u2 = poly[16] + du;
		prim->v2 = poly[17];
		prim->clut = CarPolyClut(poly);
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH3(4, 5, 6);
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_GT3);
	}
#endif
}

// [0x390C8] [D] [A]
// A car low detail model quad (modelPolyDrawFuncs[7]), see DrawPOLYGT3_CAR.
// NOTE: [A] psx-pc: the prim is a PD_AddPoly3 (Mdl_AddPoly, the 3D path) at the same OT index.
void DrawPOLYGT4_CAR(void)
{
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	int vi[4] = { poly[4], poly[5], poly[7], poly[6] };
	unsigned char du;
	unsigned int uv[4];
	unsigned int rgb[4] = { combointensity, combointensity, combointensity, combointensity };
	int ot_index;

	if ( PD_NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		du = gTempCarUVPtr->u3;
		uv[0] = (unsigned char)(poly[12] + du) | (poly[13] << 8);
		uv[1] = (unsigned char)(poly[14] + du) | (poly[15] << 8);
		uv[2] = (unsigned char)(poly[18] + du) | (poly[19] << 8);
		uv[3] = (unsigned char)(poly[16] + du) | (poly[17] << 8);
		ot_index = MDL_DEPTH4;
		Mdl_AddPoly(ot_index, 4, PD_TEXTURED | PD_GOURAUD, vi, uv, rgb, MDL_TPAGE, CarPolyClut(poly));
	}
#if 0
	unsigned char *poly = scratchpad.model.poly;
	short *depth_ptr = scratchpad.model.depth_ptr;
	POLY_GT4 *prim = (POLY_GT4 *)current->primptr;
	int ot_index;
	unsigned char du;

	if ( NormalClip(MDL_SXY(4), MDL_SXY(5), MDL_SXY(6)) > 0 )
	{
		*(unsigned int *)&prim->r0 = combointensity;
		*(unsigned int *)&prim->r1 = combointensity;
		*(unsigned int *)&prim->r2 = combointensity;
		*(unsigned int *)&prim->r3 = combointensity;
		setPolyGT4(prim);
		*(int *)&prim->x0 = MDL_SXY(4);
		*(int *)&prim->x1 = MDL_SXY(5);
		*(int *)&prim->x2 = MDL_SXY(7);
		*(int *)&prim->x3 = MDL_SXY(6);
		/* uv at bytes 12..19 */
		du = gTempCarUVPtr->u3;
		prim->u0 = poly[12] + du;
		prim->v0 = poly[13];
		prim->u1 = poly[14] + du;
		prim->v1 = poly[15];
		prim->u2 = poly[18] + du;
		prim->v2 = poly[19];
		prim->u3 = poly[16] + du;
		prim->v3 = poly[17];
		prim->clut = CarPolyClut(poly);
		prim->tpage = texture_pages[poly[1]];
		ot_index = MDL_DEPTH4;
		addPrim(current->ot + ot_index, prim);
		current->primptr += sizeof(POLY_GT4);
	}
#endif
}

/* indexed by poly[0] & 7 for the car low detail models (RenderModel with gCarPalette set) */
void (*modelPolyDrawFuncs[8])(void) = {
	DrawPOLYF3_2, DrawPOLYF4_2, DrawPOLYG3_2, DrawPOLYG4_2, DrawPOLYFT3_2, DrawPOLYFT4_2, DrawPOLYGT3_CAR, DrawPOLYGT4_CAR
};	/* 0x8A1BC */

#undef MDL_SXY
#undef MDL_DEPTH3
#undef MDL_DEPTH4
#undef MDL_UV
#undef MDL_TPAGE
#undef MDL_CLUT

// [0x3837C] DrawPOLYGT3_nolight
// [0x3881C] DrawPOLYGT4_nolight
// [0x38D9C] SkipDrawPOLY
