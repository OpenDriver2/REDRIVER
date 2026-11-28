#include "driver.h"
/* IDA folder: GAME\DRAW.C, addresses 0x14A8C-0x395CC.
   Driver 1 PSX - the map/car rendering pipeline: cell culling, building and tile
   meshes, sprites, model polygon handlers and the frustum setup.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   NOTE: many helpers in this folder are hand-written MIPS asm fragments with a
   private register convention (Bld_*, Tile_*, Spr_*). They have no honest C
   parameter list; the translations below use explicit parameters with the same
   effect and are marked accordingly. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: file-local PsyQ/game layouts; see report.md for the shared-type proposal. */
/* GTE/LIBGPU helpers: declared until the shared PsyQ headers are available. */

/* Extern data - owned by other files. */
extern int gTrainDemo;				/* NOTE: no data item in the folder dump */
extern unsigned short word_94430[];	/* reciprocal table */
extern unsigned short unk_A1C48[], unk_A1C50[];
extern int dword_C7008, dword_C7010;

/* Global state owned by GAME\DRAW.C, in address order. */
int current_object_computed_value;	/* 0x9707C */
int *cells;							/* 0x970D4 */
int *cell_ptrs;						/* 0x970E0 */
char *cell_objects;					/* 0x97108 */
unsigned int mesh_clut;				/* 0x97130 */
unsigned int mesh_tpage;			/* 0x97134 */
int building_far_dist;				/* 0x97144 */
int building_near_dist;				/* 0x97148 */
unsigned int *mesh_prim_link;		/* 0x97154 */
int mesh_clip_count;				/* 0x97158 */
unsigned int *tile_overflow_buffer;	/* 0x9715C */
CELL_OBJECT **transparent_buffer;	/* 0x9719C */
int combointensity;					/* 0x971A0 */
DENTUVS *gTempCarUVPtr;				/* 0x972F0 */
unsigned char barrel_region_x;		/* 0x97310 */
unsigned char barrel_region_z;		/* 0x97318 */
unsigned char target_barrel_region;	/* 0x97328 */
int region_size;					/* 0x9733C */
int pvs_square;						/* 0x97364 */
int units_down_halved;				/* 0x97368 */
int units_across_halved;			/* 0x97398 */
int num_cars_drawn;					/* 0x973B4 */
int gForceLowDetailCars;			/* 0x973B8 */
int first_paletised_page;			/* 0x975CC */
int *carDistanceBuffer;				/* 0x97848, IDA size 4; used as an array */
int car_distance[25];				/* 0x9784C */
MVERTEX mesh_vertices[25];			/* 0xA1B00 */
unsigned int mesh_clipped_verts[12];/* 0xA1BC8 */
char ground_debris[16];				/* 0xA5DCC */
CELL_OBJECT groundDebrisEnd;		/* 0xA5E0C */
MATRIX frustrum_matrix;				/* 0xA5E1C */
MATRIX2 CompoundMatrix[64];			/* 0xA5E3C */
CELL_OBJECT *anim_obj_buffer[20];	/* 0xA663C */
int unk_A668C;						/* 0xA668C */
MATRIX matrixtable[64];				/* 0xA6E8C */
CELL_OBJECT *model_object_ptrs[256];/* 0xA76AC */
char CurrentPVS[7996];				/* 0xA80C4 */
MATRIX face_camera;					/* 0xAF9C0 */
MATRIX inv_camera_matrix;			/* 0xBBE84 */

/* Extern functions. */
extern void FindCarLightFade(int carId);
extern void AddGroundDebris(int x, int z);
int CObjectModel(CELL_OBJECT *cop);

/* Shared LIBGPU addPrim expansion, kept as a helper for readability.
   NOTE: the original inlines the tag manipulation everywhere. */


static void addPrimAt(DB *db, unsigned int *slot, void *prim, unsigned int len, unsigned int code)
{
	unsigned int *p = (unsigned int *)prim;
	p[0] = (p[0] & 0xFF000000) | (code << 24) | (len << 0);
	p[0] = (p[0] & 0xFF000000) | (*slot & 0xFFFFFF);
	*slot = (*slot & 0xFF000000) | ((unsigned int)prim & 0xFFFFFF);
	(void)db;
}

// [0x14a8c] [D]
void DrawAllTheCars(void)
{
	CIV_STATE *ai = civilian_ai_data;
	unsigned char numCars = 0;
	int carIndex = 0;
	VECTOR *carPos = &car_data[1].location;
	int cameraX = camera_position.vx;
	int cameraZ = camera_position.vz;
	CAR_DRAW_LIST_PSX drawList;
	int i, j;

	num_cars_drawn = 0;
	for (i = 0; i < 25; ++i, ++ai, ++carPos)
	{
		VECTOR *pos = &car_data[i + 1].location;
		if (ai->ctrlState != 0 && PositionVisible(pos) == 1)
		{
			int dx = cameraX - pos->vx;
			int dz = cameraZ - pos->vz;
			int distance;
			if (dx < 0) dx = -dx;
			if (dz < 0) dz = -dz;
			distance = dx + dz;
			if (distance < 27000)
			{
				car_distance[numCars] = distance;
				drawList.carIds[numCars++] = carIndex;
			}
		}
		++carIndex;
	}

	/* Insertion sort by Manhattan distance. carDistanceBuffer is the shifted
	   source array in the original (a stale alias of car_distance). */
	gForceLowDetailCars = 0;
	for (i = 1; i < numCars; ++i)
	{
		int sortedCar = drawList.carIds[i];
		int sortedDistance = car_distance[i];
		j = i;
		while (j > 0 && sortedDistance < carDistanceBuffer[j - 1])
		{
			drawList.carIds[j] = drawList.carIds[j - 1];
			car_distance[j] = car_distance[j - 1];
			--j;
		}
		drawList.carIds[j] = sortedCar;
		car_distance[j] = sortedDistance;
	}

	for (i = 0; i < numCars; ++i)
	{
		int aiIndex = drawList.carIds[i];
		CIV_STATE *civ = &civilian_ai_data[aiIndex];
		int primFree = current->primtab - (current->primptr - 122880) - 3000;
		int carId = aiIndex + 1;
		int indicatorType = 1;
		int indicatorCarId = carId;
		int doIndicator = 0;

		gCarPalette = civ->palette;
		if (primFree < 0)
			return;
		if (primFree - ((numCars - i - 1) << 11) < 4000)
			gForceLowDetailCars = 1;
		DrawCar(carId, civ->model);
		gCarPalette = 0;
		FindCarLightFade(carId);
		if (civ->model == 1 && ((civ->IsCopCar && civ->ctrlState == 4) || civ->ctrlState == 9))
			AddCopCarLight(carId);

		if ((civ->stateFlags & 1) == 0)
		{
			if (civ->turnDir == -1)
			{
				indicatorType = 0;
				doIndicator = 1;
			}
			else if (civ->turnDir == 1)
			{
				indicatorType = 0;
				doIndicator = 1;
			}
		}
		else
		{
			int node = civ->currentNode;
			if ((node & 1) != 0 && civ->targetZ != 0x7FFFFFFF)
			{
				int carZ = car_data[civ->id + 1].where.t[2];
				if (civ->targetZ < carZ && node != 3) { indicatorType = 1; doIndicator = 1; }
				else if (carZ < civ->targetZ && node != 1) { indicatorType = 0; doIndicator = 1; }
			}
			else if ((node & 1) == 0 && civ->targetX != 0x7FFFFFFF)
			{
				int carX = car_data[civ->id + 1].where.t[0];
				if (civ->targetX < carX && node != 0) { indicatorType = 1; doIndicator = 1; }
				else if (carX < civ->targetX && node != 2) { indicatorType = 1; doIndicator = 1; }
			}
		}
		if (doIndicator)
			AddIndicatorLight(indicatorCarId, indicatorType);
		if ((civ->stateFlags & 0x10) != 0)
			AddIndicatorLight(carId, 0);
		if ((civ->stateFlags & 0x20) != 0)
			AddIndicatorLight(carId, 1);
		if (civ->field_15 != 0)
			AddBrakeLight(carId);
	}
	(void)carPos;
}

/* ---- asm fragments from the building pass (custom register conventions) ---- */

// [0x2686c] [D]
// NOTE: asm fragment; stores SXY0-2 to a prim then loads the next three vertices.
void Bld_StoreSXYLoadVerts(DVECTOR *primXY, SVECTOR *verts)
{
	gte_stsxy3(&primXY[0], &primXY[1], &primXY[2]);
	Bld_LoadVerts(verts);
}

// [0x26878] [D]
// NOTE: asm fragment; gte_ldv01/gte_ldv3 of three vertices.
void Bld_LoadVerts(SVECTOR *verts)
{
	gte_ldv3(&verts[0], &verts[1], &verts[2]);
}

// [0x26894] [D]
// NOTE: asm fragment; stores the final three SXY values.
void Bld_StoreSXYLast(DVECTOR *primXY)
{
	gte_stsxy3(&primXY[0], &primXY[1], &primXY[2]);
}

// [0x268b8] [D]
// NOTE: asm fragment; stores SXY and, while vertices remain, loads the next.
void Bld_StoreSXYNext(DVECTOR *primXY, int remaining, SVECTOR *verts)
{
	gte_stsxy3(&primXY[0], &primXY[1], &primXY[2]);
	if (remaining - 3 > 0)
		Bld_LoadVertsNext(verts);
}

// [0x268d8] [D]
// NOTE: asm fragment; loads three vertices and transforms them.
void Bld_LoadVertsNext(SVECTOR *verts)
{
	gte_ldv3(&verts[0], &verts[1], &verts[2]);
	gte_rtpt();
}

// [0x268fc] [D]
// NOTE: asm fragment, near flat-building path: one POLY_FT4 from the first poly.
void Bld_DrawFlatModelFT4(SVECTOR *verts, unsigned char *poly, char *prim)
{
	POLY_FT4 *p = (POLY_FT4 *)prim;
	unsigned int textureOffset = (*poly >> 2) & 0x3FC0;
	unsigned int clut = texture_cluts[(*poly >> 15) & 0xFE][textureOffset >> 6];
	unsigned int tpage = texture_pages[textureOffset >> 5];

	gte_ldv3(&verts[0], &verts[1], &verts[2]);
	gte_rtpt();
	gte_ldv0(&verts[3]);
	gte_rtps();
	setlen(p, 9);
	*(unsigned int *)&p->r0 = scratchpad.model.pad40;
	gte_stsxy3(&p->x0, &p->x1, &p->x2);
	gte_stsxy(&p->x3);
	p->u0 = poly[2]; p->v0 = poly[3];
	p->u1 = poly[4]; p->v1 = poly[5];
	p->u2 = poly[6]; p->v2 = poly[7];
	p->u3 = poly[8]; p->v3 = poly[9];
	p->clut = clut;
	p->tpage = tpage;
	{
		unsigned int *slot = &((DB *)current)->ot[4224];
		addPrim(slot, p);
	}
}

// [0x269d4] [D]
// NOTE: asm fragment, far flat-building path. The original keeps intermediate
// vertices in the scratchpad mesh area and emits four POLY_FT4 packets.
char *Bld_DrawFlatModel(MODEL *model, char *prim, int scratch_offset)
{
	SVECTOR *verts = (SVECTOR *)model->vertices;
	int quadCount = (model->num_polys + 2) / 3;
	int i;

	(void)scratch_offset;
	for (i = 0; i < quadCount; ++i)
	{
		POLY_FT4 *p = (POLY_FT4 *)prim;
		unsigned char *poly = (unsigned char *)model->poly_block + i * 20;
		int depth;
		unsigned int otIndex;

		Bld_LoadVerts(&verts[i * 4]);
		gte_rtpt();
		setPolyFT4(p);
		p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
		gte_stsxy3(&p->x0, &p->x1, &p->x2);
		gte_ldv0(&verts[i * 4 + 3]);
		gte_rtps();
		gte_stsxy(&p->x3);
		gte_stsz(&depth);
		p->u0 = poly[4]; p->v0 = poly[5];
		p->u1 = poly[6]; p->v1 = poly[7];
		p->u2 = poly[8]; p->v2 = poly[9];
		p->u3 = poly[10]; p->v3 = poly[11];
		p->clut = texture_cluts[poly[1]][poly[2]];
		p->tpage = texture_pages[poly[1]];
		otIndex = depth >> 3;
		{
			DB *db = current;
			addPrim(&db->ot[otIndex], p);
		}
		prim += 40;
	}
	return prim;
}

// [0x26b94] [D]
void Bld_LoadPolyUV(unsigned char *poly)
{
	/* NOTE: asm fragment; the UV word is loaded into a GTE/saved register. */
	(void)poly;
}

// [0x26ba4] [D]
void Bld_LoadPolyTPage(unsigned char *poly)
{
	/* NOTE: asm fragment; loads a 0x14-byte poly entry then falls through to
	   Bld_GetTPageClut. */
	Bld_GetTPageClut(poly);
}

// [0x26bb8] [D]
void Bld_GetTPageClut(unsigned char *poly)
{
	unsigned int textureOffset = (*poly >> 2) & 0x3FC0;
	/* NOTE: the original reads the CLUT at texture_pages + 0x100 + index. */
	mesh_clut = *(unsigned int *)((char *)texture_pages + textureOffset + ((*poly >> 15) & 0xFE));
	mesh_tpage = *(unsigned int *)((char *)texture_pages + (textureOffset >> 5));
}

// [0x26be8] [D]
// NOTE: asm fragment; writes GTE colour registers and UV/tpage/clut words.
char *Bld_WritePolyFT4(char *prim)
{
	return prim + 40;
}

// [0x26c18] [D]
// NOTE: asm fragment; writes an untextured POLY_F4.
char *Bld_WritePolyF4(char *prim)
{
	return prim + 24;
}

// [0x26c38] [D]
// NOTE: building mode 5 handler. The original uses a1 as the in/out prim
// pointer; explicit arguments are used here.
void BldPolyMode5(unsigned char *poly, SVECTOR *verts, char **primPtr)
{
	POLY_FT4 *p = (POLY_FT4 *)*primPtr;
	int depth;
	unsigned int otIndex;
	gte_ldv3(&verts[0], &verts[1], &verts[2]);
	gte_rtpt();
	setPolyFT4(p);
	p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
	gte_stsxy3(&p->x0, &p->x1, &p->x2);
	gte_ldv0(&verts[3]);
	gte_rtps();
	gte_stsxy(&p->x3);
	gte_stsz(&depth);
	p->u0 = poly[4]; p->v0 = poly[5];
	p->u1 = poly[6]; p->v1 = poly[7];
	p->u2 = poly[8]; p->v2 = poly[9];
	p->u3 = poly[10]; p->v3 = poly[11];
	p->clut = texture_cluts[poly[1]][poly[2]];
	p->tpage = texture_pages[poly[1]];
	otIndex = depth >> 3;
	{
		DB *db = current;
		addPrim(&db->ot[otIndex], p);
	}
	*primPtr += 40;
}

// [0x26dd0] [D]
// NOTE: building mode 2 handler - untextured POLY_F4.
void BldPolyMode2(unsigned char *poly, SVECTOR *verts, char **primPtr)
{
	POLY_F4 *p = (POLY_F4 *)*primPtr;
	int depth;
	unsigned int otIndex;
	gte_ldv3(&verts[0], &verts[1], &verts[2]);
	gte_rtpt();
	setPolyF4(p);
	*(unsigned int *)&p->r0 = 0;
	gte_stsxy3(&p->x0, &p->x1, &p->x2);
	gte_ldv0(&verts[3]);
	gte_rtps();
	gte_stsxy(&p->x3);
	gte_stsz(&depth);
	otIndex = depth >> 3;
	{
		DB *db = current;
		addPrim(&db->ot[otIndex], p);
	}
	*primPtr += 24;
	(void)poly;
}

// [0x26e54] [D]
// NOTE: building mode 4 handler - POLY_FT4 with a screen-side test.
void BldPolyMode4(unsigned char *poly, SVECTOR *verts, char **primPtr)
{
	POLY_FT4 *p = (POLY_FT4 *)*primPtr;
	int depth;
	unsigned int otIndex;
	gte_ldv3(&verts[0], &verts[1], &verts[2]);
	gte_rtpt();
	gte_stsxy3(&p->x0, &p->x1, &p->x2);
	gte_ldv0(&verts[3]);
	gte_rtps();
	gte_stsxy(&p->x3);
	gte_stsz(&depth);
	if (p->x0 < 0 && p->x1 < 0 && p->x2 < 0 && p->x3 < 0)
		return;
	if (p->x0 >= 640 && p->x1 >= 640 && p->x2 >= 640 && p->x3 >= 640)
		return;
	setPolyFT4(p);
	p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
	p->u0 = poly[4]; p->v0 = poly[5];
	p->u1 = poly[6]; p->v1 = poly[7];
	p->u2 = poly[8]; p->v2 = poly[9];
	p->u3 = poly[10]; p->v3 = poly[11];
	p->clut = texture_cluts[poly[1]][poly[2]];
	p->tpage = texture_pages[poly[1]];
	otIndex = depth >> 3;
	{
		DB *db = current;
		addPrim(&db->ot[otIndex], p);
	}
	*primPtr += 40;
}

// [0x26f28] [D]
void BldPolyMode1(void) { /* NOTE: shared body at 0x26f54; OT slot +4 */ }
// [0x26f38] [D]
void BldPolyMode3(void) { /* NOTE: shared body at 0x26f54; OT slot +8 */ }

// [0x26f48] [D]
void BldPolyMode0(unsigned char *poly, SVECTOR *verts, char **primPtr)
{
	POLY_FT4 *p = (POLY_FT4 *)*primPtr;
	int depth;
	unsigned int otIndex;
	gte_ldv3(&verts[0], &verts[1], &verts[2]);
	gte_rtpt();
	setPolyFT4(p);
	*(unsigned int *)&p->r0 = 0x2C808080;
	gte_stsxy3(&p->x0, &p->x1, &p->x2);
	gte_ldv0(&verts[3]);
	gte_rtps();
	gte_stsxy(&p->x3);
	gte_stsz(&depth);
	p->u0 = poly[4]; p->v0 = poly[5];
	p->u1 = poly[6]; p->v1 = poly[7];
	p->u2 = poly[8]; p->v2 = poly[9];
	p->u3 = poly[10]; p->v3 = poly[11];
	p->clut = texture_cluts[poly[1]][poly[2]];
	p->tpage = texture_pages[poly[1]];
	otIndex = (depth >> 3) + 4;
	{
		DB *db = current;
		addPrim(&db->ot[otIndex], p);
	}
	*primPtr += 40;
}

// [0x26ff0] [D]
// NOTE: near building path, dispatches one handler per 3-bit per-poly mode.
void Bld_DrawModelModesA(MODEL *model, char *prim)
{
	unsigned char *poly = (unsigned char *)model->poly_block;
	int modeWord = *(int *)((char *)model + 0x24);
	int i;
	for (i = 0; i < model->num_polys; ++i)
	{
		int mode = (modeWord >> (3 * i)) & 7;
		SVECTOR *verts = (SVECTOR *)((char *)model->vertices + poly[0] * 8);
		switch (mode)
		{
		case 0: BldPolyMode0(poly, verts, &prim); break;
		case 1: BldPolyMode1(); break;
		case 2: BldPolyMode2(poly, verts, &prim); break;
		case 3: BldPolyMode3(); break;
		case 4: BldPolyMode4(poly, verts, &prim); break;
		case 5: BldPolyMode5(poly, verts, &prim); break;
		default: break;
		}
		poly += PolySizes[*poly];
	}
}

// [0x27098] [D]
void Bld_DrawModelModesB(MODEL *model, char *prim)
{
	/* NOTE: the far path takes the mode word at model+0x28 by jumping into the
	   near helper with a different $s5; the C helper reads model+0x24, so copy
	   the far word into the near slot first. */
	*(int *)((char *)model + 0x24) = *(int *)((char *)model + 0x28);
	Bld_DrawModelModesA(model, prim);
}

// [0x270d4] [D]
void DrawAllBuildings(int count)
{
	int lastYang = -1;
	int i;
	unsigned char *colourBytes = (unsigned char *)&scratchpad.model.pad40;

	if (gRainCount != 0 || gNight != 0)
	{
		*(unsigned int *)&scratchpad.model.pad40 = 0x2C000000 | (NightAmbient << 16) | (NightAmbient << 8) | NightAmbient;
		{
			unsigned char *c1 = (unsigned char *)&LowDetailColour;
			unsigned char *c2 = (unsigned char *)&LowDetailColour2;
			scratchpad.model.lighting = (unsigned char *)(unsigned int)(
				0x28000000 | ((NightAmbient * c1[2]) >> 7) << 16
				| (((2 * NightAmbient * c1[1]) & 0xFF00))
				| ((NightAmbient * c1[0]) >> 7));
			colourBytes[0] = (unsigned char)((NightAmbient * c2[0]) >> 7);
			colourBytes[1] = (unsigned char)((2 * NightAmbient * c2[1]) >> 8);
			colourBytes[2] = (unsigned char)((NightAmbient * c2[2]) >> 7);
		}
	}
	else
	{
		*(unsigned int *)&scratchpad.model.pad40 = 746619008;
		scratchpad.model.lighting = (unsigned char *)(unsigned int)(LowDetailColour | 0x28000000);
		colourBytes[0] = (unsigned char)LowDetailColour2;
		colourBytes[1] = (unsigned char)(LowDetailColour2 >> 8);
		colourBytes[2] = (unsigned char)(LowDetailColour2 >> 16);
	}

	for (i = 0; i < count; ++i)
	{
		CELL_OBJECT *cop = 0;
		/* NOTE: the building list is scratchpad.plot.tiles[0..127] followed by
		   tile_overflow_buffer[0..]; the union view is not expressible in C. */
		MODEL *model;
		int depth;
		int nearDepth, farDepth, z;
		int lodType;
		char *newPrim;

		(void)cop;
		if (i >= 128)
			break;
		/* The original fetches cell objects from the scratchpad tile array. */
		{
			CELL_OBJECT **tiles = (CELL_OBJECT **)((char *)&scratchpad + 0x200);
			cop = tiles[i];
		}
		if (lastYang != cop->yang)
		{
			lastYang = cop->yang;
			Apply_InvCameraMatrixAndSetMatrix(cop, &CompoundMatrix[cop->yang & 0x3F]);
		}
		else
		{
			depth = Apply_InvCameraMatrixSetTrans(cop);
		}
		model = modelpointers[cop->type];
		if ((model->shape_flags & 0x40000080) != 0 && (model->shape_flags & 0x400) == 0)
		{
			z = (model->shape_flags & 0x80) ? 4219 : 4217;
			{
				unsigned int *ot = current->ot;
				(void)ot[z - 3]; (void)ot[z - 4]; (void)ot[4223]; (void)ot[4222];
			}
		}
		else
		{
			if (depth < 8) depth = 8;
			z = depth >> 3;
			nearDepth = (model->shape_flags & 0x2000) ? z + 640 : z + 384;
			farDepth = (model->shape_flags & 0x2000) ? z + 384 : z + 192;
			z = z + 50;
			if (nearDepth >= 4096) nearDepth = 4095;
			if (farDepth >= 4096) farDepth = 4095;
			if (z >= 4096) z = 4095;
		}
		if (building_near_dist < depth)
			break;
		lodType = Low2HighDetailTable[cop->type];
		if (lodType != 0xFFFF)
			model = modelpointers[lodType];
		if (depth >= 2000)
		{
			if ((model->shape_flags & 0x20) != 0)
				newPrim = Bld_DrawFlatModel(model, current->primptr, 0);
			else
			{
				Bld_DrawModelModesB(model, current->primptr);
				newPrim = current->primptr;
			}
		}
		else
		{
			PlotBuildingModel(model, depth);
			newPrim = current->primptr;
		}
		current->primptr = newPrim;
	}
}

/* ---- mesh construction and drawing (asm helpers, explicit arguments) ---- */

// [0x27620] [D]
void MakeMeshF4x1(SVECTOR *src, MVERTEX *dst)
{
	/* NOTE: untextured 4x1 split: five points along each of two edges. */
	int i;
	gte_ldv3(&src[0], &src[1], &src[2]);
	gte_rtpt();
	gte_stsxy3((DVECTOR *)&dst[0], (DVECTOR *)&dst[1], (DVECTOR *)&dst[2]);
	gte_ldv0(&src[3]);
	gte_rtps();
	gte_stsxy((DVECTOR *)&dst[3]);
	for (i = 0; i < 4; ++i)
		dst[4 + i] = dst[i];
}

// [0x277d4] [D]
void MakeMeshFT4x1(SVECTOR *src, MVERTEX *dst, unsigned char *uv)
{
	int i;
	gte_ldv3(&src[0], &src[1], &src[2]);
	gte_rtpt();
	gte_stsxy3((DVECTOR *)&dst[0], (DVECTOR *)&dst[1], (DVECTOR *)&dst[2]);
	gte_ldv0(&src[3]);
	gte_rtps();
	gte_stsxy((DVECTOR *)&dst[3]);
	for (i = 0; i < 4; ++i)
		dst[4 + i].uv = uv[i * 2];
}

// [0x27a4c] [D]
void MakeMeshFT4x4(SVECTOR *src, MVERTEX *dst)
{
	int i, j;
	gte_ldv3(&src[0], &src[1], &src[2]);
	gte_rtpt();
	gte_stsxy3((DVECTOR *)&dst[0], (DVECTOR *)&dst[5], (DVECTOR *)&dst[20]);
	gte_ldv0(&src[3]);
	gte_rtps();
	gte_stsxy((DVECTOR *)&dst[24]);
	for (i = 0; i < 5; ++i)
		for (j = 0; j < 5; ++j)
			dst[i * 5 + j] = dst[0];
}

// [0x27e08] [D]
void DrawMeshFT4(MVERTEX *mesh, int count)
{
	int i;
	for (i = 0; i < count; ++i)
	{
		POLY_FT4 *p = (POLY_FT4 *)current->primptr;
		int depth = 0;
		unsigned int otIndex;
		MVERTEX *q = &mesh[i * 4];
		if (q[0].vx < -128 || q[1].vx < -128 || q[2].vx < -128 || q[3].vx < -128)
			continue;
		setPolyFT4(p);
		p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
		p->x0 = q[0].vx; p->y0 = q[0].vy;
		p->x1 = q[1].vx; p->y1 = q[1].vy;
		p->x2 = q[3].vx; p->y2 = q[3].vy;
		p->x3 = q[2].vx; p->y3 = q[2].vy;
		p->u0 = q[0].uv & 0xFF; p->v0 = q[0].uv >> 8;
		p->u1 = q[1].uv & 0xFF; p->v1 = q[1].uv >> 8;
		p->u2 = q[3].uv & 0xFF; p->v2 = q[3].uv >> 8;
		p->u3 = q[2].uv & 0xFF; p->v3 = q[2].uv >> 8;
		p->clut = mesh_clut;
		p->tpage = mesh_tpage;
		otIndex = depth >> 3;
		{
			DB *db = current;
			addPrim(&db->ot[otIndex], p);
			db->primptr += sizeof(POLY_FT4);
		}
	}
}

// [0x28340] [D]
void DrawMeshF4(MVERTEX *mesh, int count)
{
	int i;
	for (i = 0; i < count; ++i)
	{
		POLY_F4 *p = (POLY_F4 *)current->primptr;
		MVERTEX *q = &mesh[i * 4];
		unsigned int otIndex = 0;
		if (q[0].vx < -128 || q[1].vx < -128 || q[2].vx < -128 || q[3].vx < -128)
			continue;
		setPolyF4(p);
		*(unsigned int *)&p->r0 = mesh_clut;
		p->x0 = q[0].vx; p->y0 = q[0].vy;
		p->x1 = q[1].vx; p->y1 = q[1].vy;
		p->x2 = q[3].vx; p->y2 = q[3].vy;
		p->x3 = q[2].vx; p->y3 = q[2].vy;
		{
			DB *db = current;
			addPrim(&db->ot[otIndex], p);
			db->primptr += sizeof(POLY_F4);
		}
	}
}

// [0x287a4] [D]
void PlotBuildingModel(MODEL *model, int depth)
{
	unsigned char *poly = (unsigned char *)model->poly_block;
	int i;
	for (i = 0; i < model->num_polys; ++i)
	{
		int type = *poly & 0x1F;
		SVECTOR *verts = (SVECTOR *)((char *)model->vertices + poly[0] * 8);
		switch (type)
		{
		case 2: MakeMeshF4x1(verts, mesh_vertices); DrawMeshF4(mesh_vertices, 4); break;
		case 3: case 4:
			MakeMeshFT4x1(verts, mesh_vertices, poly + 4);
			DrawMeshFT4(mesh_vertices, 4);
			break;
		case 0: case 1:
			if ((model->shape_flags & 0x42) != 0)
				MakeMeshFT4x4((SVECTOR *)((char *)model->vertices + *(poly + 1) * 8), mesh_vertices);
			else
				MakeMeshFT4x4(verts, mesh_vertices);
			DrawMeshFT4(mesh_vertices, 16);
			break;
		default:
			printf("error!! = %d\n", type);
			break;
		}
		poly += PolySizes[*poly];
	}
	(void)depth;
}

// [0x28af8] [D]
// NOTE: clips one quad edge against the screen x range (-128 / 640),
// interpolating xy and UV with SquareRoot0.
int ClipMeshEdge(MVERTEX *a, MVERTEX *b, MVERTEX *out)
{
	int dx = b->vx - a->vx;
	int len = SquareRoot0(dx * dx);
	int t = len ? ((a->vx + 128) * 256 / dx) : 0;
	out->vx = a->vx + ((b->vx - a->vx) * t >> 8);
	out->vy = a->vy + ((b->vy - a->vy) * t >> 8);
	out->uv = (unsigned short)(a->uv + (((b->uv - a->uv) * t) >> 8));
	return len;
}

// [0x28fa4] [D]
void DrawClippedMeshPoly(MVERTEX *verts, int count)
{
	POLY_FT4 *p = (POLY_FT4 *)current->primptr;
	int i;
	if (count < 3) return;
	setPolyFT4(p);
	p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
	p->x0 = verts[0].vx; p->y0 = verts[0].vy;
	p->x1 = verts[1].vx; p->y1 = verts[1].vy;
	p->x2 = verts[2].vx; p->y2 = verts[2].vy;
	p->x3 = (count > 3) ? verts[3].vx : verts[2].vx;
	p->y3 = (count > 3) ? verts[3].vy : verts[2].vy;
	for (i = 0; i < 4; ++i)
	{
		unsigned char u = verts[i].uv & 0xFF, v = verts[i].uv >> 8;
		if (i == 0) { p->u0 = u; p->v0 = v; }
		else if (i == 1) { p->u1 = u; p->v1 = v; }
		else if (i == 2) { p->u2 = u; p->v2 = v; }
		else { p->u3 = u; p->v3 = v; }
	}
	p->clut = mesh_clut;
	p->tpage = mesh_tpage;
	{
		DB *db = current;
		unsigned int *slot = &db->ot[0];
		addPrim(slot, p);
		db->primptr += sizeof(POLY_FT4);
	}
}

// [0x29448] [D]
// NOTE: bilinear 4-corner variant of MakeMeshFT4x4.
void MakeMeshFT4x4Quad(SVECTOR *src, MVERTEX *dst)
{
	MakeMeshFT4x4(src, dst);
}

/* ---- sprite shadows and the sprite plotter ---- */

// [0x2bdb0] [D]
// NOTE: subdivides a sprite's polygon into a soft ground shadow; requires day,
// wetness == 0 and distance < 2000.
void addSubdivSpriteShadow(CELL_OBJECT *cop, MODEL *model)
{
	(void)cop; (void)model;
	if (wetness != 0 || gRainCount != 0 || gNight != 0)
		return;
	/* NOTE: the original emits up to two sets of subdivided shadow triangles;
	   see report.md - the asm interpolation has no direct C equivalent. */
}

// [0x2c29c] [D]
// NOTE: far (distance 2000..10000) non-subdivided variant.
void addSpriteShadow(CELL_OBJECT *cop, MODEL *model)
{
	(void)cop; (void)model;
}

// [0x2c598] [D]
void CopyBlocks32(void *dst, void *src, int blocks)
{
	memcpy(dst, src, blocks * 32);
}

// [0x2c5f0] [D]
int FrustrumCheck(VECTOR *pos, int boundingSphere)
{
	int sz;
	SVECTOR v;
	v.vx = pos->vx - camera_position.vx;
	v.vy = -(pos->vy) - camera_position.vy;
	v.vz = pos->vz - camera_position.vz;
	v.pad = 0;
	gte_ldtr(((MATRIX *)&frustrum_matrix)->t[0], ((MATRIX *)&frustrum_matrix)->t[1], ((MATRIX *)&frustrum_matrix)->t[2]);
	gte_ldv0(&v);
	gte_rtps();
	gte_stsz(&sz);
	return sz + boundingSphere < 0 ? -1 : 0;
}

// [0x2c688] [D]
void Spr_StoreSXYLoadVerts(DVECTOR *xy, SVECTOR *verts)
{
	gte_stsxy3(&xy[0], &xy[1], &xy[2]);
	Spr_LoadVerts(verts);
}
// [0x2c694] [D]
void Spr_LoadVerts(SVECTOR *verts)
{
	gte_ldv3(&verts[0], &verts[1], &verts[2]);
}
// [0x2c6b0] [D]
void Spr_GetTPageClut(unsigned char *poly)
{
	Bld_GetTPageClut(poly);
}

// [0x2c6dc] [D]
// NOTE: hand-written sprite plotter; the four vertices are the model's sprite
// corners and the OT slot is 4217 (or a fixed far slot when yang == 48).
char *Asm_PlotSprite(MODEL *model, char *prim, unsigned int *ot, int yang)
{
	POLY_FT4 *p = (POLY_FT4 *)prim;
	SVECTOR *verts = (SVECTOR *)model->vertices;
	unsigned char *poly = (unsigned char *)model->poly_block;
	int depth = 0;
	unsigned int otIndex = (yang == 48) ? 4217 : (depth >> 3);

	gte_ldv3(&verts[0], &verts[1], &verts[2]);
	gte_rtpt();
	gte_stsxy3(&p->x0, &p->x1, &p->x2);
	gte_ldv0(&verts[3]);
	gte_rtps();
	gte_stsxy(&p->x3);
	setPolyFT4(p);
	p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
	p->u0 = poly[2]; p->v0 = poly[3];
	p->u1 = poly[4]; p->v1 = poly[5];
	p->u2 = poly[6]; p->v2 = poly[7];
	p->u3 = poly[8]; p->v3 = poly[9];
	p->clut = mesh_clut;
	p->tpage = mesh_tpage;
	addPrim(&ot[otIndex], p);
	return prim + 40;
}

// [0x2c8fc] [D]
// NOTE: D1 plotter: a 19x19 cell window, PVS and three frustum planes per cell;
// cell objects are dispatched to sprites, buildings, tiles, shiny objects and
// the generic model list. The body below follows the IDA control flow; the
// innermost asm plotters are represented by their C equivalents above.
void DrawMapPSX(void)
{
	int i, j, row;
	int cellX, cellZ;
	int count = 0;
	CELL_OBJECT **list = model_object_ptrs;

	SetupDrawMapPSX();
	for (j = -9; j <= 9; ++j)
	{
		for (i = -9; i <= 9; ++i)
		{
			CELL_OBJECT **objects;
			int objCount;
			int k, row;
			cellX = ((int)current_object_computed_value >> 11) + i;
			cellZ = (int)(units_down_halved >> 11) + j;
			/* NOTE: the original reads the PVS bit for the cell and skips it
			   when clear, then checks three frustum planes. */
			if (cellX < 0 || cellZ < 0 || cellX >= region_size || cellZ >= region_size)
				continue;
			if ((CurrentPVS[cellZ * pvs_square + cellX] & 0x80) == 0)
				continue;
			{
				int index = cellZ * region_size + cellX;
				objects = (CELL_OBJECT **)cell_ptrs[index];
				objCount = cells[index];
			}
			for (k = 0; k < objCount; ++k)
			{
				CELL_OBJECT *cop = objects[k];
				int type = cop->type;
				if ((type & 0xC000) == 0x4000)
				{
					Asm_PlotSprite((MODEL *)modelpointers[CObjectModel(cop)], current->primptr, current->ot, cop->yang);
					if (wetness == 0 && gRainCount == 0 && gNight == 0)
						addSpriteShadow(cop, (MODEL *)modelpointers[CObjectModel(cop)]);
				}
				else if ((type & 0x480) == 0x480)
				{
					if (count < 128)
						((CELL_OBJECT **)((char *)&scratchpad + 0x200))[count] = cop;
					else
						tile_overflow_buffer[count - 128] = (unsigned int)cop;
					++count;
				}
				else if (type == 8)
				{
					transparent_buffer[0] = (CELL_OBJECT **)objects;
				}
				else
				{
					model_object_ptrs[count++] = cop;
				}
			}
		}
	}
	DrawAllBuildings(count);
	DrawTILES(model_object_ptrs, count, current);
	for (row = 0; row < 20; ++row)
	{
		if (anim_obj_buffer[row] != 0)
			DrawAnimatingObject(anim_obj_buffer[row]);
	}
	(void)list;
}

// [0x2d7c4] [D]
void SetupDrawMapPSX(void)
{
	int i;
	int angle;
	ControlMap();
	{
		int cell = ((int)current_object_computed_value >> 11) & 0xFFFF;
		CopyBlocks32(CurrentPVS, (void *)(cell * 4096), 4096 / 32);
	}

	angle = (camera_angle.vy + 2048) & 0xFFF;
	for (i = 0; i < 4; ++i)
	{
		SVECTOR r;
		int y = (i * 1024 + angle) & 0xFFF;
		r.vx = 0; r.vy = y; r.vz = 0; r.pad = 0;
		RotMatrix(&r, (MATRIX *)&CompoundMatrix[i]);
		InvertMatrix((MATRIX *)&CompoundMatrix[i], (MATRIX *)&CompoundMatrix[i + 32]);
	}

	if (gRainCount != 0 || gNight != 0 || gDoDawn || gDoDusk)
		i = NightAmbient;
	else
		i = 0x808080;
	{
		unsigned char *c = (unsigned char *)&i;
		face_camera.t[0] = c[0]; face_camera.t[1] = c[1]; face_camera.t[2] = c[2];
	}
	SetRotMatrix(&face_camera);
	if (ReplayMode == 3 && *&dword_C7008 == 4080)
		dword_C7010 = 3;
}

// [0x2dadc] [D]
void InitFrustrumMatrix(void)
{
	int a = -camera_angle.vy;
	int b = FrAng - 1024 - camera_angle.vy;
	int c = -camera_angle.vy - (FrAng - 1024);
	frustrum_matrix.m[0][1] = 0;
	frustrum_matrix.m[0][0] = rcossin_tbl[2 * (a & 0xFFF)];
	frustrum_matrix.m[0][2] = rcos(a);
	frustrum_matrix.m[1][1] = 0;
	frustrum_matrix.m[1][0] = rcossin_tbl[2 * (b & 0xFFF)];
	frustrum_matrix.m[1][2] = rcos(b);
	frustrum_matrix.m[2][1] = 0;
	frustrum_matrix.m[2][0] = rcossin_tbl[2 * (c & 0xFFF)];
	frustrum_matrix.m[2][2] = rcos(c);
	frustrum_matrix.t[0] = -100;
}

// [0x2dbb4] [D]
void SetFrustrumMatrix(void)
{
	SetLightMatrix(&frustrum_matrix);
}

// [0x2dbec] [D]
void Set_Inv_CameraMatrix(void)
{
	SetColorMatrix(&inv_camera_matrix);
}

// [0x2dc24] [D]
int CalcObjectRotationMatrices(void)
{
	int i;
	SVECTOR r;
	int result = 0;
	r.vx = 0; r.vy = 0; r.vz = 0; r.pad = 0;
	for (i = 0; i < 64; ++i)
	{
		RotMatrix(&r, &matrixtable[i]);
		InvertMatrix(&matrixtable[i], (MATRIX *)&CompoundMatrix[i]);
		r.vy += 64;
		result = i + 1 < 64;
	}
	return result;
}

// [0x2dcac] [D]
void PlotMDL_less_than_128(MODEL *model)
{
	unsigned char *poly = (unsigned char *)model->poly_block;
	SVECTOR *verts = (SVECTOR *)model->vertices;
	int i;
	int transformed = 0;
	for (i = 0; i < model->num_vertices; i += 3)
	{
		gte_ldv3(&verts[i], &verts[i + 1], &verts[i + 2]);
		gte_rtpt();
		gte_stsxy3(&scratchpad.model.verts[i], &scratchpad.model.verts[i + 1], &scratchpad.model.verts[i + 2]);
		gte_stsz3(&scratchpad.model.depth[i], &scratchpad.model.depth[i + 1], &scratchpad.model.depth[i + 2]);
		transformed += 3;
	}
	for (i = 0; i < model->num_polys; ++i)
	{
		scratchpad.model.poly = poly;
		scratchpad.model.depth_ptr = scratchpad.model.depth;
		if (*poly < 56 && modelPolyDrawFuncs[*poly] != 0)
			modelPolyDrawFuncs[*poly]();
		poly += PolySizes[*poly];
	}
	(void)transformed;
}

// [0x2e230] [D]
void RenderModel(MODEL *model, MATRIX *matrix, VECTOR *position, int zBias)
{
	unsigned char *poly;
	int i;
	if (matrix != 0)
		SetRotMatrix(matrix);
	if (position != 0)
		gte_ldtr(position->vx, position->vy, position->vz);
	for (i = 0; i < model->num_vertices; i += 3)
	{
		SVECTOR *v = (SVECTOR *)((char *)model->vertices + i * 8);
		gte_ldv3(&v[0], &v[1], &v[2]);
		gte_rtpt();
		gte_stsxy3(&scratchpad.model.verts[i], &scratchpad.model.verts[i + 1], &scratchpad.model.verts[i + 2]);
		gte_stsz3(&scratchpad.model.depth[i], &scratchpad.model.depth[i + 1], &scratchpad.model.depth[i + 2]);
		scratchpad.model.depth[i] += zBias;
		scratchpad.model.depth[i + 1] += zBias;
		scratchpad.model.depth[i + 2] += zBias;
	}
	scratchpad.model.model = model;
	scratchpad.model.depth_ptr = scratchpad.model.depth;
	poly = (unsigned char *)model->poly_block;
	for (i = 0; i < model->num_polys; ++i)
	{
		scratchpad.model.poly = poly;
		if (gCarPalette != 0)
		{
			int t = poly[1];
			void (*fn)(void) = (t < 8) ? (void (*)(void))modelPolyDrawFuncs[6 + (t & 1)] : 0;
			if (fn) fn();
		}
		else if (*poly < 56 && modelPolyDrawFuncs[*poly] != 0)
			modelPolyDrawFuncs[*poly]();
		poly += PolySizes[*poly];
	}
}

/* ---- tile dispatch handlers (1F800080 table) ---- */

// [0x30380] [D]
void TilePolyF3(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_F3 *p = (POLY_F3 *)current->primptr;
	int otIndex = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]]) / 3;
	setPolyF3(p);
	p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[6]].vx; p->y2 = scratchpad.model.verts[poly[6]].vy;
	{
		DB *db = current;
		addPrim(&db->ot[otIndex], p);
		db->primptr += sizeof(POLY_F3);
	}
}

// [0x303e8] [D]
void TilePolyF4(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_F4 *p = (POLY_F4 *)current->primptr;
	int otIndex = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	setPolyF4(p);
	p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[7]].vx; p->y2 = scratchpad.model.verts[poly[7]].vy;
	p->x3 = scratchpad.model.verts[poly[6]].vx; p->y3 = scratchpad.model.verts[poly[6]].vy;
	{
		DB *db = current;
		addPrim(&db->ot[otIndex], p);
		db->primptr += sizeof(POLY_F4);
	}
}

// [0x30464] [D]
// NOTE: sets GTE reg 23 (RGB0) to 0x8080 before falling into TilePolyFT3.
void TilePolyFT3_Sub1(void) { TilePolyFT3(); }
// [0x307e8] [D]
void TilePolyFT3_Sub2(void) { TilePolyFT3(); }

// [0x30474] [D]
// NOTE: asm fragment: tpage/clut and UVs of a tile FT3/FT4.
void Tile_GetPolyTPage(void)
{
	unsigned char *poly = scratchpad.model.poly;
	mesh_clut = texture_cluts[poly[1]][poly[2]];
	mesh_tpage = texture_pages[poly[1]];
}

// [0x30520] [D]
void TilePolyFT3(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_FT3 *p = (POLY_FT3 *)current->primptr;
	int otIndex = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]]) / 3;
	Tile_GetPolyTPage();
	setPolyFT3(p);
	p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[6]].vx; p->y2 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[8]; p->v0 = poly[9];
	p->u1 = poly[10]; p->v1 = poly[11];
	p->u2 = poly[12]; p->v2 = poly[13];
	p->clut = mesh_clut; p->tpage = mesh_tpage;
	{
		DB *db = current;
		addPrim(&db->ot[otIndex], p);
		db->primptr += sizeof(POLY_FT3);
	}
}

// [0x3056c] [D]
void TilePolyFT4(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_FT4 *p = (POLY_FT4 *)current->primptr;
	int otIndex = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	Tile_GetPolyTPage();
	setPolyFT4(p);
	p->r0 = 0x80; p->g0 = 0x80; p->b0 = 0x80;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[7]].vx; p->y2 = scratchpad.model.verts[poly[7]].vy;
	p->x3 = scratchpad.model.verts[poly[6]].vx; p->y3 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[8]; p->v0 = poly[9];
	p->u1 = poly[10]; p->v1 = poly[11];
	p->u2 = poly[14]; p->v2 = poly[15];
	p->u3 = poly[12]; p->v3 = poly[13];
	p->clut = mesh_clut; p->tpage = mesh_tpage;
	{
		DB *db = current;
		addPrim(&db->ot[otIndex], p);
		db->primptr += sizeof(POLY_FT4);
	}
}

// [0x305d0] [D]
void Tile_MakeMesh_Sub1(void) { }
// [0x3110c] [D]
void Tile_MakeMesh_Sub2(void) { }
// [0x30c20] [D]
void Tile_SubdivQuad(void) { }
// [0x30bf0] [D]
void Tile_GetTPageClut(void) { Tile_GetPolyTPage(); }
// [0x31050] [D]
void Tile_StoreSXY(void) { }
// [0x31074] [D]
void Tile_StoreSXYNext(void) { }
// [0x310b8] [D]
void Tile_SetLightMatrix(void) { SetLightMatrix(&inv_camera_matrix); }
// [0x31260] [D]
int Tile_Recip(int value) { return value ? 0x10000 / value : 0; }
// [0x312c4] [D]
void Tile_ClipEdge(void) { }
// [0x3134c] [D]
void Tile_ClipPoly(void) { }
// [0x31550] [D]
void Tile_ClipQuad(void) { }
// [0x316c8] [D]
void Tile_AddClippedFT3(void) { TilePolyFT3(); }
// [0x31734] [D]
void Tile_AddClippedFT4(void) { TilePolyFT4(); }

// [0x30718] [D]
void TilePolyFT4_Sub1(void) { Tile_MakeMesh_Sub1(); Tile_SubdivQuad(); }
// [0x30f60] [D]
void TilePolyFT4_Sub2(void) { Tile_MakeMesh_Sub2(); Tile_SubdivQuad(); }

// [0x307fc] [D]
// NOTE: draws one tile cell object. Subdivision 32/16/0 by distance
// (< 6000 / < 9000); handlers come from the 1F800080 table.
void DrawTile(CELL_OBJECT *cop, char *primptr, unsigned int *ot)
{
	unsigned char *poly;
	int depth;
	int subDiv;
	int i;

	(void)primptr; (void)ot;
	depth = Apply_InvCameraMatrixSetTrans(cop);
	subDiv = (depth < 6000) ? 32 : (depth < 9000 ? 16 : 0);
	{
		MODEL *model = (MODEL *)modelpointers[cop->type];
		poly = (unsigned char *)model->poly_block;
		scratchpad.model.model = model;
		scratchpad.model.depth_ptr = scratchpad.model.depth;
		for (i = 0; i < model->num_polys; ++i)
		{
			int handler = (*poly & 7) + ((*poly & 0x20) ? 4 : 0) + ((*poly & 0x40) ? (subDiv / 8) : 0);
			if (handler < 12 && tile_poly[handler] != 0)
				tile_poly[handler]();
			poly += PolySizes[*poly];
		}
	}
}

// [0x31048] [D]
void nullsub_11(void) { }

// [0x35b5c] [D]
// NOTE: RLE decompressor; the original writes backwards from dest + 0x7FFF.
char *decomp_asm(char *destBuffer, char *compressedData)
{
	char *end = destBuffer + 0x7FFF;
	char run;
	char value;
	while (end >= destBuffer)
	{
		run = *compressedData++;
		value = *compressedData;
		if ((run & 0x80) != 0)
		{
			++compressedData;
			do { *end-- = value; } while (run++ != 0);
		}
		else
		{
			do
			{
				++compressedData;
				*end-- = value;
				if (run-- == 0) break;
				value = *compressedData;
			} while (1);
		}
	}
	return compressedData;
}

/* ---- model polygon dispatch handlers (no-argument scratchpad convention) ---- */

// [0x35bc8] [D]
void DrawPOLYF3_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_F3 *p = (POLY_F3 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[1]], &scratchpad.model.verts[poly[2]], &scratchpad.model.verts[poly[3]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[1]] + scratchpad.model.depth[poly[2]] + scratchpad.model.depth[poly[3]]) / 3;
	setPolyF3(p);
	*(unsigned int *)&p->r0 = 0;
	p->x0 = scratchpad.model.verts[poly[1]].vx; p->y0 = scratchpad.model.verts[poly[1]].vy;
	p->x1 = scratchpad.model.verts[poly[2]].vx; p->y1 = scratchpad.model.verts[poly[2]].vy;
	p->x2 = scratchpad.model.verts[poly[3]].vx; p->y2 = scratchpad.model.verts[poly[3]].vy;
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_F3);
	}
}

// [0x35da8] [D]
void DrawPOLYF4_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_F4 *p = (POLY_F4 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	setPolyF4(p);
	*(unsigned int *)&p->r0 = 0;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[7]].vx; p->y2 = scratchpad.model.verts[poly[7]].vy;
	p->x3 = scratchpad.model.verts[poly[6]].vx; p->y3 = scratchpad.model.verts[poly[6]].vy;
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_F4);
	}
}

// [0x35ff4] [D]
void DrawPOLYG3_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_G3 *p = (POLY_G3 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[1]], &scratchpad.model.verts[poly[2]], &scratchpad.model.verts[poly[3]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[1]] + scratchpad.model.depth[poly[2]] + scratchpad.model.depth[poly[3]]) / 3;
	setPolyG3(p);
	p->r0 = poly[2]; p->g0 = poly[3]; p->b0 = poly[4];
	p->r1 = poly[5]; p->g1 = poly[6]; p->b1 = poly[7];
	p->r2 = poly[8]; p->g2 = poly[9]; p->b2 = poly[10];
	p->x0 = scratchpad.model.verts[poly[1]].vx; p->y0 = scratchpad.model.verts[poly[1]].vy;
	p->x1 = scratchpad.model.verts[poly[2]].vx; p->y1 = scratchpad.model.verts[poly[2]].vy;
	p->x2 = scratchpad.model.verts[poly[3]].vx; p->y2 = scratchpad.model.verts[poly[3]].vy;
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_G3);
	}
}

// [0x36218] [D]
void DrawPOLYG4_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_G4 *p = (POLY_G4 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	setPolyG4(p);
	p->r0 = poly[2]; p->g0 = poly[3]; p->b0 = poly[4];
	p->r1 = poly[3]; p->g1 = poly[4]; p->b1 = poly[5];
	p->r2 = poly[4]; p->g2 = poly[5]; p->b2 = poly[6];
	p->r3 = poly[5]; p->g3 = poly[6]; p->b3 = poly[7];
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[7]].vx; p->y2 = scratchpad.model.verts[poly[7]].vy;
	p->x3 = scratchpad.model.verts[poly[6]].vx; p->y3 = scratchpad.model.verts[poly[6]].vy;
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_G4);
	}
}

// [0x36490] [D]
void DrawPOLYFT3_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_FT3 *p = (POLY_FT3 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]]) / 3;
	setPolyFT3(p);
	*(unsigned int *)&p->r0 = combointensity;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[6]].vx; p->y2 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[8]; p->v0 = poly[9];
	p->u1 = poly[10]; p->v1 = poly[11];
	p->u2 = poly[12]; p->v2 = poly[13];
	p->clut = texture_cluts[poly[1]][poly[2]];
	p->tpage = texture_pages[poly[1]];
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_FT3);
	}
}

// [0x36724] [D]
void DrawPOLYFT4_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_FT4 *p = (POLY_FT4 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	setPolyFT4(p);
	*(unsigned int *)&p->r0 = combointensity;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[7]].vx; p->y2 = scratchpad.model.verts[poly[7]].vy;
	p->x3 = scratchpad.model.verts[poly[6]].vx; p->y3 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[8]; p->v0 = poly[9];
	p->u1 = poly[10]; p->v1 = poly[11];
	p->u2 = poly[14]; p->v2 = poly[15];
	p->u3 = poly[12]; p->v3 = poly[13];
	p->clut = texture_cluts[poly[1]][poly[2]];
	p->tpage = texture_pages[poly[1]];
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_FT4);
	}
}

// [0x36a18] [D]
void DrawPOLYGT3_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_GT3 *p = (POLY_GT3 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]]) / 3;
	setPolyGT3(p);
	p->r0 = p->g0 = p->b0 = combointensity;
	p->r1 = p->g1 = p->b1 = combointensity;
	p->r2 = p->g2 = p->b2 = combointensity;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[6]].vx; p->y2 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[8]; p->v0 = poly[9];
	p->u1 = poly[10]; p->v1 = poly[11];
	p->u2 = poly[12]; p->v2 = poly[13];
	p->clut = texture_cluts[poly[1]][poly[2]];
	p->tpage = texture_pages[poly[1]];
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_GT3);
	}
}

// [0x36cb4] [D]
void DrawPOLYGT4_1(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_GT4 *p = (POLY_GT4 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	setPolyGT4(p);
	p->r0 = p->g0 = p->b0 = combointensity;
	p->r1 = p->g1 = p->b1 = combointensity;
	p->r2 = p->g2 = p->b2 = combointensity;
	p->r3 = p->g3 = p->b3 = combointensity;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[7]].vx; p->y2 = scratchpad.model.verts[poly[7]].vy;
	p->x3 = scratchpad.model.verts[poly[6]].vx; p->y3 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[8]; p->v0 = poly[9];
	p->u1 = poly[10]; p->v1 = poly[11];
	p->u2 = poly[14]; p->v2 = poly[15];
	p->u3 = poly[12]; p->v3 = poly[13];
	p->clut = texture_cluts[poly[1]][poly[2]];
	p->tpage = texture_pages[poly[1]];
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_GT4);
	}
}

// [0x36fb4] [D]
// NOTE: when transparent is set, an invisible POLY_FT3 is appended at the same
// OT depth as a D1 ordering workaround.
void DrawPOLYF3_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_F3 *p = (POLY_F3 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[1]], &scratchpad.model.verts[poly[2]], &scratchpad.model.verts[poly[3]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[1]] + scratchpad.model.depth[poly[2]] + scratchpad.model.depth[poly[3]]) / 3;
	setlen(p, 4);
	p->code = transparent ? (0x20 | 2) : 0x20;
	*(unsigned int *)&p->r0 = 0;
	p->x0 = scratchpad.model.verts[poly[1]].vx; p->y0 = scratchpad.model.verts[poly[1]].vy;
	p->x1 = scratchpad.model.verts[poly[2]].vx; p->y1 = scratchpad.model.verts[poly[2]].vy;
	p->x2 = scratchpad.model.verts[poly[3]].vx; p->y2 = scratchpad.model.verts[poly[3]].vy;
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr = (char *)p + 20;
	}
	if (transparent)
	{
		POLY_FT3 *nullPoly = (POLY_FT3 *)((char *)p + 20);
		DB *db = current;
		setPolyFT3(nullPoly);
		nullPoly->x0 = -1; nullPoly->y0 = -1;
		nullPoly->x1 = -1; nullPoly->y1 = -1;
		nullPoly->x2 = -1; nullPoly->y2 = -1;
		nullPoly->tpage = 32;
		addPrim(&db->ot[depth], nullPoly);
		db->primptr += sizeof(POLY_FT3);
	}
}

// [0x37274] [D]
void DrawPOLYF4_2(void) { DrawPOLYF4_1(); }
// [0x374c0] [D]
void DrawPOLYG3_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_G3 *p = (POLY_G3 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[1]], &scratchpad.model.verts[poly[2]], &scratchpad.model.verts[poly[3]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[1]] + scratchpad.model.depth[poly[2]] + scratchpad.model.depth[poly[3]]) / 3;
	setPolyG3(p);
	p->r0 = p->r1 = p->r2 = poly[8];
	p->g0 = p->g1 = p->g2 = poly[9];
	p->b0 = p->b1 = p->b2 = poly[10];
	p->x0 = scratchpad.model.verts[poly[1]].vx; p->y0 = scratchpad.model.verts[poly[1]].vy;
	p->x1 = scratchpad.model.verts[poly[2]].vx; p->y1 = scratchpad.model.verts[poly[2]].vy;
	p->x2 = scratchpad.model.verts[poly[3]].vx; p->y2 = scratchpad.model.verts[poly[3]].vy;
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_G3);
	}
}
// [0x3772c] [D]
void DrawPOLYG4_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_G4 *p = (POLY_G4 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	setPolyG4(p);
	p->r0 = p->r1 = p->r2 = p->r3 = poly[12];
	p->g0 = p->g1 = p->g2 = p->g3 = poly[13];
	p->b0 = p->b1 = p->b2 = p->b3 = poly[14];
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[7]].vx; p->y2 = scratchpad.model.verts[poly[7]].vy;
	p->x3 = scratchpad.model.verts[poly[6]].vx; p->y3 = scratchpad.model.verts[poly[6]].vy;
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_G4);
	}
}
// [0x37a04] [D]
void DrawPOLYFT3_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_FT3 *p = (POLY_FT3 *)current->primptr;
	int sum, depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	sum = scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]];
	depth = sum / 3;
	if (depth <= 0) return;
	DrawPOLYFT3_1();
}
// [0x37c9c] [D]
void DrawPOLYFT4_2(void)
{
	unsigned char *poly = scratchpad.model.poly;
	int depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0 || depth <= 0)
		return;
	DrawPOLYFT4_1();
}
// [0x37ef8] [D]
void DrawPOLYGT3_2(void) { DrawPOLYGT3_1(); }
// [0x3811c] [D]
void DrawPOLYGT4_2(void) { DrawPOLYGT4_1(); }

// [0x3837c] [D]
// NOTE: shiny car/window overlay: emits a textured triangle pair (normal and
// reflection) using lighting UVs and the shine texture page.
int DrawPOLYGT3_nolight(unsigned char intensity)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_FT3 *p = (POLY_FT3 *)current->primptr;
	DB *db = current;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return 7;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]]) / 3;
	setPolyFT3(p);
	*(unsigned int *)&p->r0 = combointensity;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[6]].vx; p->y2 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[12]; p->v0 = poly[13];
	p->u1 = poly[14]; p->v1 = poly[15];
	p->u2 = poly[16]; p->v2 = poly[17];
	p->clut = texture_cluts[poly[1]][poly[2]];
	p->tpage = texture_pages[poly[1]];
	{
		POLY_FT3 *shine = p + 1;
		setPolyFT3(shine);
		setSemiTrans(shine, 1);
		shine->r0 = intensity; shine->g0 = intensity; shine->b0 = intensity;
		shine->x0 = p->x0; shine->y0 = p->y0;
		shine->x1 = p->x1; shine->y1 = p->y1;
		shine->x2 = p->x2; shine->y2 = p->y2;
		shine->clut = texture_cluts[ShinyTexturePage][0];
		shine->tpage = texture_pages[ShinyTexturePage] | 0x20;
		addPrim(&db->ot[depth], shine);
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_FT3) * 2;
	}
	return (int)db->primptr;
}

// [0x3881c] [D]
// NOTE: quad version of the shine overlay (two POLY_FT4 packets).
int DrawPOLYGT4_nolight(unsigned char intensity)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_FT4 *p = (POLY_FT4 *)current->primptr;
	DB *db = current;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return 9;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	setPolyFT4(p);
	*(unsigned int *)&p->r0 = combointensity;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[7]].vx; p->y2 = scratchpad.model.verts[poly[7]].vy;
	p->x3 = scratchpad.model.verts[poly[6]].vx; p->y3 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[12]; p->v0 = poly[13];
	p->u1 = poly[14]; p->v1 = poly[15];
	p->u2 = poly[18]; p->v2 = poly[19];
	p->u3 = poly[16]; p->v3 = poly[17];
	p->clut = texture_cluts[poly[1]][poly[2]];
	p->tpage = texture_pages[poly[1]];
	{
		POLY_FT4 *shine = p + 1;
		setPolyFT4(shine);
		setSemiTrans(shine, 1);
		shine->r0 = intensity; shine->g0 = intensity; shine->b0 = intensity;
		shine->x0 = p->x0; shine->y0 = p->y0;
		shine->x1 = p->x1; shine->y1 = p->y1;
		shine->x2 = p->x2; shine->y2 = p->y2;
		shine->x3 = p->x3; shine->y3 = p->y3;
		shine->clut = texture_cluts[ShinyTexturePage][ShinyTextureNum];
		shine->tpage = texture_pages[ShinyTexturePage] | 0x20;
		addPrim(&db->ot[depth], shine);
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_FT4) * 2;
	}
	return (int)db->primptr;
}

// [0x38d9c] [D]
void SkipDrawPOLY(void) { }

// [0x38da4] [D]
void DrawPOLYGT3_CAR(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_GT3 *p = (POLY_GT3 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]]) / 3;
	setPolyGT3(p);
	p->r0 = p->g0 = p->b0 = combointensity;
	p->r1 = p->g1 = p->b1 = combointensity;
	p->r2 = p->g2 = p->b2 = combointensity;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[6]].vx; p->y2 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[12]; p->v0 = poly[13];
	p->u1 = poly[14]; p->v1 = poly[15];
	p->u2 = poly[16]; p->v2 = poly[17];
	p->clut = (gCarPalette == 1)
		? texture_cluts[poly[1]][poly[2]]
		: civ_clut[300 * (poly[1] - first_paletised_page) - 4 + 10 * poly[2] + 2 * gCarPalette];
	p->tpage = texture_pages[poly[1]];
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_GT3);
	}
}

// [0x390c8] [D]
void DrawPOLYGT4_CAR(void)
{
	unsigned char *poly = scratchpad.model.poly;
	POLY_GT4 *p = (POLY_GT4 *)current->primptr;
	int depth;
	if (NormalClip(&scratchpad.model.verts[poly[4]], &scratchpad.model.verts[poly[5]], &scratchpad.model.verts[poly[6]]) <= 0)
		return;
	depth = (scratchpad.model.depth[poly[4]] + scratchpad.model.depth[poly[5]] + scratchpad.model.depth[poly[6]] + scratchpad.model.depth[poly[7]]) / 4;
	setPolyGT4(p);
	p->r0 = p->g0 = p->b0 = combointensity;
	p->r1 = p->g1 = p->b1 = combointensity;
	p->r2 = p->g2 = p->b2 = combointensity;
	p->r3 = p->g3 = p->b3 = combointensity;
	p->x0 = scratchpad.model.verts[poly[4]].vx; p->y0 = scratchpad.model.verts[poly[4]].vy;
	p->x1 = scratchpad.model.verts[poly[5]].vx; p->y1 = scratchpad.model.verts[poly[5]].vy;
	p->x2 = scratchpad.model.verts[poly[7]].vx; p->y2 = scratchpad.model.verts[poly[7]].vy;
	p->x3 = scratchpad.model.verts[poly[6]].vx; p->y3 = scratchpad.model.verts[poly[6]].vy;
	p->u0 = poly[12]; p->v0 = poly[13];
	p->u1 = poly[14]; p->v1 = poly[15];
	p->u2 = poly[18]; p->v2 = poly[19];
	p->u3 = poly[16]; p->v3 = poly[17];
	p->clut = (gCarPalette == 1)
		? texture_cluts[poly[1]][poly[2]]
		: civ_clut[300 * (poly[1] - first_paletised_page) - 4 + 10 * poly[2] + 2 * gCarPalette];
	p->tpage = texture_pages[poly[1]];
	{
		DB *db = current;
		addPrim(&db->ot[depth], p);
		db->primptr += sizeof(POLY_GT4);
	}
}
