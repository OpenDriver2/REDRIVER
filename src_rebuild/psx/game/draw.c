#include "driver.h"
/* IDA folder: GAME\DRAW.C, addresses 0x14A8C-0x395CC.
   Driver 1 PSX - the map draw: cell culling, the frustum and camera matrices, and the
   sorting of the visible cell objects to the building, tile, sprite and motel draws.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   NOTE: only the functions checked against the IDB are here; the rest of the folder
   (the Bld_* / Tile_* / Spr_* asm fragments, the meshes, the car and polygon draws) come
   from stubs.c until they are translated.
   NOTE: the MSVC division guards (_break 6/7) of the IDA output are omitted. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"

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

// [0x2C5F0] [D]
// The object's position relative to the camera (in the GTE far colour, SetCameraVector)
// through the frustum planes (the light matrix, SetFrustrumMatrix): -1 outside, 0 inside.
int FrustrumCheck(CELL_OBJECT *cop, int bounding_sphere)
{
	VECTOR camera;
	SVECTOR local;
	VECTOR result;
	int limit;

	gte_stfc(&camera);

	local.vx = (cop->pos.vx - camera.vx) >> 1;
	local.vy = (cop->pos.vy - camera.vy) >> 1;
	local.vz = (cop->pos.vz - camera.vz) >> 1;

	gte_ldsv(&local);
	gte_llir();
	gte_stlvnl(&result);

	limit = frustrum_matrix.t[0] - (bounding_sphere >> 1);

	if (result.vx >= limit && result.vy >= limit && result.vz >= limit)
		return 0;

	return -1;
}

// [0x2C8FC] [D]
// Scans the 19x19 cell window (the corners clipped by 4 cells) against the PVS and the
// right, left and back planes of the view, then sorts each visible cell object: sprites
// (Asm_PlotSprite, with shadows by day), buildings (DrawAllBuildings), shiny objects
// (DrawShinyObjects) and the other models (DrawMotelModel in the motel, else DrawTILES);
// animated objects are drawn last.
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
	VECTOR newpos;
	VECTOR tr;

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

						if (cop->pos.vx != -45678912 && (shape_flags & 0x10) == 0 &&
							FrustrumCheck(cop, model->bounding_sphere) != -1)
						{
							if (shape_flags & 0x4000)
							{
								/* a sprite */
								current->primptr = Asm_PlotSprite(model, current->primptr, current->ot, cop->yang);

								gte_sttr(&tr);
								sprite_z = tr.vz;

								if (wetness == 0 && gNight == 0 && (cop->yang & 0x20) == 0 && sprite_z < 10000)
								{
									gte_SetRotMatrix(&inv_camera_matrix);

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

									gte_SetRotMatrix(&face_camera);
								}

								/* trees leave ground debris, one in 16 */
								if ((model->flags2 & 0x2000) && (treecount++ & 0xF) == 0)
								{
									if (groundDebrisPtr < &ground_debris[16])
										*groundDebrisPtr++ = cop;
								}

								if (shape_flags & 4)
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
							else if ((shape_flags & 0x480) || (model->flags2 & 0xC000))
							{
								/* a building */

								/* alleys leave ground debris, one in 16 */
								if ((model->flags2 & 0x80) && (alleycount++ & 0xF) == 0)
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
							else if (shape_flags & 8)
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
										MulMatrix0(&inv_camera_matrix, &matrixtable[cop->yang], (MATRIX *)cmat);
									}

									gte_SetRotMatrix(&face_camera);
								}

								if (shape_flags & 4)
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
		scratchpad.plot.bld_poly_mode[0] = (void (*)())BldPolyMode0;
		scratchpad.plot.bld_poly_mode[1] = (void (*)())BldPolyMode1;
		scratchpad.plot.bld_poly_mode[2] = (void (*)())BldPolyMode2;
		scratchpad.plot.bld_poly_mode[3] = (void (*)())BldPolyMode3;
		scratchpad.plot.bld_poly_mode[4] = (void (*)())BldPolyMode4;
		scratchpad.plot.bld_poly_mode[5] = (void (*)())BldPolyMode5;

		DrawAllBuildings(tiles_found);
	}


	if (other_models_found != 0)
	{
		if (gInMotel == 1)
		{
			DrawMotelModel(model_object_ptrs, other_models_found);
		}
		else
		{
			/* the address field of the OT tag (OTTYPE is wider on the PC) */
			scratchpad.plot.tile.ot_first = (unsigned int)getaddr(&current->ot[4222]);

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

			if (GameLevel == 1 || GameLevel == 5)
				scratchpad.plot.ot = (unsigned int *)(current->ot + 50);
			else
				scratchpad.plot.ot = (unsigned int *)current->ot;

			/* NOTE: the subdivision edge table, stored as 4 dwords in the original */
			scratchpad.plot.subdiv_edges[0] = 0x1C609D8E;
			scratchpad.plot.subdiv_edges[1] = 0x01F3C596;
			scratchpad.plot.subdiv_edges[2] = 0x3D8B1B2C;
			scratchpad.plot.subdiv_edges[3] = 0x00000330;
			scratchpad.plot.subdiv_edges[4] = 0x182FC2C6;
			scratchpad.plot.subdiv_edges[5] = 0x0A54BD50;
			scratchpad.plot.subdiv_edges[6] = 0x41492398;
			scratchpad.plot.subdiv_edges[7] = 0x00002B62;

			current->primptr = DrawTILES(model_object_ptrs, other_models_found, current);
		}
	}

	for (j = 0; j < anim_objs; j++)
	{
		cop = anim_obj_buffer[j];

		newpos.vx = cop->pos.vx - camera_position.vx;
		newpos.vy = cop->pos.vy - camera_position.vy;
		newpos.vz = cop->pos.vz - camera_position.vz;

		Apply_Inv_CameraMatrix(&newpos);

		gte_SetRotMatrix(&matrixtable[cop->yang]);

		DrawAnimatingObject(modelpointers[cop->type], cop);
	}

	if (shiny_found != 0)
		DrawShinyObjects(shiny_found);
}

// [0x2D7C4] [D]
// ControlMap, the PVS of the camera cell, the window corner (cellx/cellz), the compound
// matrices of the 4 main angles and the ambient colour.
void SetupDrawMapPSX(int *cellx, int *cellz, int *ambient)
{
	int i;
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

	for (i = 0; i < 64; i += 16)
		MulMatrix0(&inv_camera_matrix, &matrixtable[i], (MATRIX *)&CompoundMatrix[i]);

	*ambient = NightAmbient << 16 | NightAmbient << 8 | NightAmbient;

	if (gRainCount != 0 || gNight != 0)
		scratchpad.plot.colours[0] = *ambient | 0x2C000000;
	else
		scratchpad.plot.colours[0] = 0x2C808080;

	SetFrustrumMatrix();

	scratchpad.plot.matrix = face_camera;
	gte_SetRotMatrix(&face_camera);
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

// [0x2DBB4] [D]
void SetFrustrumMatrix(void)
{
	gte_SetLightMatrix(&frustrum_matrix);
}

// [0x2DBEC] [D]
void Set_Inv_CameraMatrix(void)
{
	gte_SetColorMatrix(&inv_camera_matrix);
}

// [0x2DC24] [D]
void CalcObjectRotationMatrices(void)
{
	int i;
	SVECTOR r;

	r.vx = 0;
	r.vy = 0;
	r.vz = 0;

	for (i = 0; i < 64; i++)
	{
		RotMatrix(&r, &matrixtable[i]);
		InvertMatrix(&matrixtable[i], &inv_matrixtable[i]);

		r.vy += 64;
	}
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

/* The rest of the folder, not translated yet: these come from stubs.c. The marks keep their
   IDB prototypes in draw.h. */
// [0x14A8C] DrawAllTheCars
// [0x2686C] Bld_StoreSXYLoadVerts
// [0x26878] Bld_LoadVerts
// [0x26894] Bld_StoreSXYLast
// [0x268B8] Bld_StoreSXYNext
// [0x268D8] Bld_LoadVertsNext
// [0x268FC] Bld_DrawFlatModelFT4
// [0x269D4] Bld_DrawFlatModel
// [0x26B94] Bld_LoadPolyUV
// [0x26BA4] Bld_LoadPolyTPage
// [0x26BB8] Bld_GetTPageClut
// [0x26BE8] Bld_WritePolyFT4
// [0x26C18] Bld_WritePolyF4
// [0x26C38] BldPolyMode5
// [0x26DD0] BldPolyMode2
// [0x26E54] BldPolyMode4
// [0x26F28] BldPolyMode1
// [0x26F38] BldPolyMode3
// [0x26F48] BldPolyMode0
// [0x26FF0] Bld_DrawModelModesA
// [0x27098] Bld_DrawModelModesB
// [0x270D4] DrawAllBuildings
// [0x27620] MakeMeshF4x1
// [0x277D4] MakeMeshFT4x1
// [0x27A4C] MakeMeshFT4x4
// [0x27E08] DrawMeshFT4
// [0x28340] DrawMeshF4
// [0x287A4] PlotBuildingModel
// [0x28AF8] ClipMeshEdge
// [0x28FA4] DrawClippedMeshPoly
// [0x29448] MakeMeshFT4x4Quad
// [0x2BDB0] addSubdivSpriteShadow
// [0x2C29C] addSpriteShadow
// [0x2C688] Spr_StoreSXYLoadVerts
// [0x2C694] Spr_LoadVerts
// [0x2C6B0] Spr_GetTPageClut
// [0x2C6DC] Asm_PlotSprite
// [0x2DCAC] PlotMDL_less_than_128
// [0x2E230] RenderModel
// [0x30380] TilePolyF3
// [0x303E8] TilePolyF4
// [0x30464] TilePolyFT3_Sub1
// [0x30474] Tile_GetPolyTPage
// [0x30520] TilePolyFT3
// [0x3056C] TilePolyFT4
// [0x305D0] Tile_MakeMesh_Sub1
// [0x30718] TilePolyFT4_Sub1
// [0x307E8] TilePolyFT3_Sub2
// [0x307FC] DrawTile
// [0x30BF0] Tile_GetTPageClut
// [0x30C20] Tile_SubdivQuad
// [0x30F60] TilePolyFT4_Sub2
// [0x31050] Tile_StoreSXY
// [0x31074] Tile_StoreSXYNext
// [0x310B8] Tile_SetLightMatrix
// [0x3110C] Tile_MakeMesh_Sub2
// [0x31260] Tile_Recip
// [0x312C4] Tile_ClipEdge
// [0x3134C] Tile_ClipPoly
// [0x31550] Tile_ClipQuad
// [0x316C8] Tile_AddClippedFT3
// [0x31734] Tile_AddClippedFT4
// [0x35BC8] DrawPOLYF3_1
// [0x35DA8] DrawPOLYF4_1
// [0x35FF4] DrawPOLYG3_1
// [0x36218] DrawPOLYG4_1
// [0x36490] DrawPOLYFT3_1
// [0x36724] DrawPOLYFT4_1
// [0x36A18] DrawPOLYGT3_1
// [0x36CB4] DrawPOLYGT4_1
// [0x36FB4] DrawPOLYF3_2
// [0x37274] DrawPOLYF4_2
// [0x374C0] DrawPOLYG3_2
// [0x3772C] DrawPOLYG4_2
// [0x37A04] DrawPOLYFT3_2
// [0x37C9C] DrawPOLYFT4_2
// [0x37EF8] DrawPOLYGT3_2
// [0x3811C] DrawPOLYGT4_2
// [0x3837C] DrawPOLYGT3_nolight
// [0x3881C] DrawPOLYGT4_nolight
// [0x38D9C] SkipDrawPOLY
// [0x38DA4] DrawPOLYGT3_CAR
// [0x390C8] DrawPOLYGT4_CAR
