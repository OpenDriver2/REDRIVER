#include "driver.h"
/* IDA folder: GAME\TILE.C, addresses 0x2686C-0x298BC.
   Driver 1 PSX - the road and ground tiles (DrawTILES and its Tiles_* / PlotBuildingModel
   draws) and the subdivision/LOD lump setup.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: file-local PsyQ layouts; see report.md for the shared-type proposal. */

/* Extern data - owned by other files. */

/* Global state owned by GAME\TILE.C, in address order. */
int LowDetailColour;				/* 0x97138 */
unsigned short *Low2HighDetailTable;/* 0x9713C */
unsigned short *Low2LowerDetailTable;/* 0x97140 */
char *SubDivisionArrays;			/* 0x9714C */
int LowDetailColour2;				/* 0x97150 */


/* Extern functions. */

/* ---- Road and ground tiles (DrawTILES -> Tiles_* / PlotBuildingModel) ---------------------
   Far tiles (beyond building_near_dist) go through the Tile1x1 asm: every poly is
   one prim, its handler picked by 3-bit modes. Middle tiles (2000 and beyond) go through
   TileNxN, whose first poly is a flat quad subdivided 3x3 (TilesPolyMode5); near
   tiles through PlotBuildingModel, whose quads are subdivided 4x1 or 4x4 (MakeMesh*,
   DrawMesh*) and clipped at x -128 and 640.

   D1 tile models continue after the 36-byte MODEL: word 0x24 the modes of ModesA and of
   PlotBuildingModel, 0x28 the modes of ModesB, then from 0x2C the subdivision words (bits
   0-15 the byte offset of 9 SVECTORs in SubDivisionArrays, 16-31 that of their 9 uvs).
   NOTE: read as ((unsigned int *)(model + 1))[n], the shared MODEL type is not extended.

   The Tiles fragments share registers instead of arguments; those are the tiles_* statics. The
   screen xy of the model vertices are at scratch 0x5C (scratchpad.mesh.screen), the 3x3 grid
   of TilesPolyMode5 and Tiles_DrawFlatModel at scratch 0xE0 and its uvs at 0xCC, so as in the
   original the grid overwrites the screen xy of vertices 28-41.

   NOTE: the original links the prims to OT list heads it copies into scratch (ot_save[0..3])
   and writes back after the model, which is the same as linking to the OT entries; here the
   entries are tiles_ot[0..3], and prim_link of DrawMeshFT4 / DrawMeshF4 / DrawClippedMeshPoly
   is one of them (the IDB type unsigned int * is kept).

   [A] psx-pc, the 3D path (docs/psx_render.md): every tile poly goes to PD_AddPoly3 with view
   vertices made from the model (tiles_view, tiles_grid_view) under the float transform DrawTILES
   sets. The near tiles are not subdivided: PlotBuildingModel draws each poly's quad once
   (Tiles_DrawQuad3), so MakeMeshF4x1, MakeMeshFT4x4, MakeMeshFT4x4Quad, DrawMeshFT4, DrawMeshF4,
   DrawClippedMeshPoly / ClipMeshEdge (the screen-space mesh and its 2D clipping) are not used;
   MakeMeshFT4x1 is still made for the back-face test of mode 4. */

static char *tiles_prim;					/* $a1: primptr */
static unsigned int *tiles_poly;			/* $a3: the current poly */
static unsigned int *tiles_subdiv;		/* $s5: the next subdivision word */
static SVECTOR *tiles_verts;				/* $t0: the next model vertices */
static SVECTOR *tiles_sub_verts;			/* $t4: the next subdivision vertices */
static int tiles_verts_left;				/* $t6 */
static unsigned int *tiles_sxy_next;		/* $t1: where the next model screen xy go */
static unsigned int *tiles_grid_next;		/* $v0: where the next grid screen xy go */
static unsigned int tiles_w[4];			/* $t2..$t5: the poly words of Tiles_LoadPolyTPage */
static unsigned short tiles_tpage;		/* $t9 >> 16 after Tiles_GetTPageClut */
static unsigned short tiles_clut;			/* $t8 >> 16 after Tiles_GetTPageClut */
static int tiles_ot[4];					/* scratch 0..0xC: the OT entries of the tile (psx-pc: indices) */

/* [A] psx-pc: the GTE registers the Tiles fragments share: V0-V2 and the SXY0-2 results of the
   last rtpt (the drawing's own GTE, rule 5; the projection is PD_RotTransPersXY). */
static SVECTOR tiles_gte_v[3];
static unsigned int tiles_gte_sxy[3];

/* [A] psx-pc: the 3D path (docs/psx_render.md): the model vertices and the 3x3 grid in view space,
   beside their screen xy. Unlike the screen xy at scratch 0x5C, the grid does not overwrite the
   model vertices here. */
#define TILES_MAX_VIEW		256		/* the poly words index the vertices with a byte */
static PD_VIEW tiles_view[TILES_MAX_VIEW];
static PD_VIEW tiles_grid_view[9];

// [A]
// NOTE: [A] psx-pc: the 3D path: all model vertices in view space (the transform DrawTILES set).
static void Tiles_ModelViews(MODEL *model)
{
	SVECTOR *v = (SVECTOR *)model->vertices;
	int n = model->num_vertices;
	int i;

	if (n > TILES_MAX_VIEW)
		n = TILES_MAX_VIEW;

	for (i = 0; i < n; i++)
		PD_TransformV(&v[i], &tiles_view[i]);
}

// [A]
// NOTE: [A] psx-pc: the 3D path: the view vertices of 4 vertex indices into p.
static void Tiles_Views4(PD_VIEW *p, int i0, int i1, int i2, int i3)
{
	p[0] = tiles_view[i0];
	p[1] = tiles_view[i1];
	p[2] = tiles_view[i2];
	p[3] = tiles_view[i3];
}

// [A]
// NOTE: [A] psx-pc: gte_ldv3 into tiles_gte_v.
static void Tiles_GteLoad(const SVECTOR *v)
{
	tiles_gte_v[0] = v[0];
	tiles_gte_v[1] = v[1];
	tiles_gte_v[2] = v[2];
}

// [A]
// NOTE: [A] psx-pc: gte_rtpt of tiles_gte_v into tiles_gte_sxy.
static void Tiles_GteRtpt(void)
{
	tiles_gte_sxy[0] = PD_RotTransPersXY(&tiles_gte_v[0], NULL);
	tiles_gte_sxy[1] = PD_RotTransPersXY(&tiles_gte_v[1], NULL);
	tiles_gte_sxy[2] = PD_RotTransPersXY(&tiles_gte_v[2], NULL);
}

// [A]
// NOTE: [A] psx-pc: gte_stsxy3 of tiles_gte_sxy.
static void Tiles_GteStore(unsigned int *out)
{
	out[0] = tiles_gte_sxy[0];
	out[1] = tiles_gte_sxy[1];
	out[2] = tiles_gte_sxy[2];
}

/* NOTE: [A] psx-pc: prim_link of DrawMeshFT4 / DrawMeshF4 / DrawClippedMeshPoly carries the OT
   index (the IDB type is kept; the OT is not in memory). */
#define MESH_LINK(index)	((unsigned int *)(size_t)(index))
#define MESH_LINK_OT(link)	((int)(size_t)(link))

#define tiles_sxy		((unsigned int *)scratchpad.mesh.screen)		/* scratch 0x5C */
#define tiles_grid	((unsigned int *)(scratchpad.raw + 0xE0))		/* scratch 0xE0: 3x3 grid xy */

/* the 4 quads of the 3x3 grid: byte k is 2 * grid index (corners 0, 1, 3, 2) */
static const unsigned int tiles_quad_indices[4] =		/* 0x86F20 */
{
	0x08040200, 0x0A080602, 0x0E0C0804, 0x100E0A08
};

/* where the mesh points go in mesh_vertices, 5 indices of 5 bits per row */
static const unsigned int mesh_vertex_order_x4[5] =	/* 0x89030 */
{
	0x00730C20, 0x008490A2, 0x00B5320F, 0x01573632, 0x016BE293
};

static const unsigned int mesh_vertex_order_x1[2] =	/* 0x89044 */
{
	0x00730C20, 0x00221509
};

/* the quads of the meshes, 4 indices per byte (corners 0, 1, 3, 2) */
static const unsigned int mesh_quad_indices_x1[4] =	/* 0x8904C */
{
	0x04020100, 0x05040301, 0x08050603, 0x09080706
};

static const unsigned int mesh_quad_indices_x4[16] =	/* 0x8905C */
{
	0x05020100, 0x04050301, 0x09040603, 0x08090706, 0x100F0502, 0x0C100405, 0x0A0C0904, 0x0B0A0809,
	0x1112100F, 0x0D110C10, 0x0E0D0A0C, 0x150E0B0A, 0x14131112, 0x18140D11, 0x17180E0D, 0x1617150E
};

typedef struct
{
	short x, y;
	unsigned char u, v;
	unsigned short pad;
} MESH_CLIP_VERT;

static MVERTEX mesh_vertices[25];			/* 0xA1B00 */
static MESH_CLIP_VERT mesh_clipped_verts[6];	/* 0xA1BC8 */
static int mesh_clip_count;					/* 0x97158 */
static unsigned int *mesh_prim_link;		/* 0x97154 (psx-pc: MESH_LINK of an OT index) */
static unsigned int mesh_tpage;				/* 0x97134: tpage << 16 */
static unsigned int mesh_clut;				/* 0x97130: clut << 16 */

// [0x26878] [D] [A]
// NOTE: [A] asm fragment: the next 3 subdivision vertices into V0-V2 (the caller starts rtpt).
// NOTE: [A] psx-pc: the GTE registers are tiles_gte_v / tiles_gte_sxy (Tiles_Gte*).
void Tiles_LoadVerts(void)
{
	Tiles_GteLoad(tiles_sub_verts);
#if 0
	gte_ldv3(&tiles_sub_verts[0], &tiles_sub_verts[1], &tiles_sub_verts[2]);
#endif
}

// [0x2686C] [D] [A]
// NOTE: [A] asm fragment: SXY0-2 to the grid, then Tiles_LoadVerts.
// NOTE: [A] psx-pc: the GTE registers are tiles_gte_v / tiles_gte_sxy (Tiles_Gte*).
void Tiles_StoreSXYLoadVerts(void)
{
	Tiles_GteStore(tiles_grid_next);
	Tiles_LoadVerts();
#if 0
	gte_stsxy3(&tiles_grid_next[0], &tiles_grid_next[1], &tiles_grid_next[2]);
	Tiles_LoadVerts();
#endif
}

// [0x268D8] [D] [A]
// NOTE: [A] asm fragment: the next 3 model vertices through rtpt.
// NOTE: [A] psx-pc: the GTE registers are tiles_gte_v / tiles_gte_sxy (Tiles_Gte*).
void Tiles_LoadVertsNext(void)
{
	Tiles_GteLoad(tiles_verts);
	tiles_verts += 3;
	Tiles_GteRtpt();
#if 0
	gte_ldv3(&tiles_verts[0], &tiles_verts[1], &tiles_verts[2]);
	tiles_verts += 3;
	gte_rtpt();
#endif
}

// [0x26894] [D] [A]
// NOTE: [A] asm fragment: stores the last rtpt of model vertices, tiles_verts_left 0 when done.
// The callers call it (and Tiles_StoreSXYNext) only while tiles_verts_left >= 0.
// NOTE: [A] psx-pc: the GTE registers are tiles_gte_v / tiles_gte_sxy (Tiles_Gte*).
void Tiles_StoreSXYLast(void)
{
	tiles_verts_left -= 3;
	Tiles_GteStore(tiles_sxy_next);
	tiles_sxy_next += 3;
	if (tiles_verts_left <= 0)
		tiles_verts_left = 0;
#if 0
	tiles_verts_left -= 3;
	gte_stsxy3(&tiles_sxy_next[0], &tiles_sxy_next[1], &tiles_sxy_next[2]);
	tiles_sxy_next += 3;
	if (tiles_verts_left <= 0)
		tiles_verts_left = 0;
#endif
}

// [0x268B8] [D] [A]
// NOTE: [A] asm fragment: stores the last rtpt of model vertices and starts the next one,
// tiles_verts_left -1 when done.
// NOTE: [A] psx-pc: the GTE registers are tiles_gte_v / tiles_gte_sxy (Tiles_Gte*).
void Tiles_StoreSXYNext(void)
{
	tiles_verts_left -= 3;
	Tiles_GteStore(tiles_sxy_next);
	tiles_sxy_next += 3;
	if (tiles_verts_left > 0)
		Tiles_LoadVertsNext();
	else
		tiles_verts_left = -1;
#if 0
	tiles_verts_left -= 3;
	gte_stsxy3(&tiles_sxy_next[0], &tiles_sxy_next[1], &tiles_sxy_next[2]);
	tiles_sxy_next += 3;
	if (tiles_verts_left > 0)
		Tiles_LoadVertsNext();
	else
		tiles_verts_left = -1;
#endif
}

// NOTE: [A] helper: the bgezal of the callers.
static void Tiles_StoreSXYNextIf(void)
{
	if (tiles_verts_left >= 0)
		Tiles_StoreSXYNext();
}

// [0x26B94] [D] [A]
// NOTE: [A] asm fragment nothing calls: loads poly word 1 into $t2 and $t3.
void Tiles_LoadPolyUV(void)
{
	tiles_w[0] = tiles_poly[1];
	tiles_w[1] = tiles_poly[1];
}

// [0x26BB8] [D] [A]
// NOTE: [A] asm fragment: tpage and clut of the poly word in tiles_w[0] (as Tile_GetPolyTPage).
void Tiles_GetTPageClut(void)
{
	int page = (tiles_w[0] >> 8) & 0xFF;

	tiles_clut = texture_cluts[0][page * 32 + ((tiles_w[0] >> 16) & 0x7F)];
	tiles_tpage = texture_pages[page];
}

// [0x26BA4] [D] [A]
// NOTE: [A] asm fragment: poly words 0-3 into tiles_w, the next poly, then Tiles_GetTPageClut.
void Tiles_LoadPolyTPage(void)
{
	tiles_w[0] = tiles_poly[0];
	tiles_w[1] = tiles_poly[1];
	tiles_w[2] = tiles_poly[2];
	tiles_w[3] = tiles_poly[3];
	tiles_poly += 5;
	Tiles_GetTPageClut();
}

// [0x26BE8] [D] [A]
// NOTE: [A] asm fragment: writes a POLY_FT4 from the registers ($s1-$s4, GTE RGB0-RES1); inline in
// Tiles_WriteFT4 below.

// [0x26C18] [D] [A]
// NOTE: [A] asm fragment: writes a POLY_F4 from the registers; inline in TilesPolyMode2.

// NOTE: [A] helper (Tiles_WritePolyFT4 with the OT link of its callers): xy and uv words of the
// 4 corners in prim order; uv0 carries the clut, uv1 the tpage.
// NOTE: [A] psx-pc: the 3D path: a PD_AddPoly3 at the OT index entry with the view vertices p (prim
// order) and the extra flags (PD_DECAL); the tpage / clut from the uv1 / uv0 words.
static void Tiles_WriteFT4(int entry, unsigned int colour,
						 unsigned int xy0, unsigned int uv0, unsigned int xy1, unsigned int uv1,
						 unsigned int xy2, unsigned int uv2, unsigned int xy3, unsigned int uv3,
						 const PD_VIEW *p, int extra)
{
	PD_VERT v[4];

	PD_SetVert(&v[0], xy0, uv0, colour);
	PD_SetVert(&v[1], xy1, uv1, colour);
	PD_SetVert(&v[2], xy2, uv2, colour);
	PD_SetVert(&v[3], xy3, uv3, colour);
	PD_AddPoly3(entry, 4, PD_CodeFlags(colour | 0x2C000000) | extra, (unsigned short)(uv1 >> 16), (unsigned short)(uv0 >> 16), v, p);
#if 0
	POLY_FT4 *prim = (POLY_FT4 *)tiles_prim;

	setPolyFT4(prim);
	*(unsigned int *)&prim->r0 = colour;
	*(unsigned int *)&prim->x0 = xy0;
	*(unsigned int *)&prim->u0 = uv0;
	*(unsigned int *)&prim->x1 = xy1;
	*(unsigned int *)&prim->u1 = uv1;
	*(unsigned int *)&prim->x2 = xy2;
	*(unsigned int *)&prim->u2 = uv2;
	*(unsigned int *)&prim->x3 = xy3;
	*(unsigned int *)&prim->u3 = uv3;
	addPrim(entry, prim);
	tiles_prim += sizeof(POLY_FT4);
#endif
}

// NOTE: [A] helper (the loops of TilesPolyMode5 and Tiles_DrawFlatModel): copies the 9 uvs of the
// subdivision word to scratch 0xCC (from the word below them, as the original) and returns
// them; the vertices are set up in tiles_sub_verts.
static unsigned short *Tiles_SubdivSetup(unsigned int w)
{
	char *uv = SubDivisionArrays + (w >> 16);
	int at = (int)((size_t)uv & 3);

	tiles_sub_verts = (SVECTOR *)(SubDivisionArrays + (w & 0xFFFF));
	memcpy(scratchpad.raw + 0xCC, uv - at, 20);
	return (unsigned short *)(scratchpad.raw + 0xCC + at);
}

// NOTE: [A] helper: the 3x3 grid through rtpt into tiles_grid, interleaved with the model
// vertices as the original (tiles_sub_verts set by Tiles_SubdivSetup).
// NOTE: [A] psx-pc: the GTE registers are tiles_gte_v / tiles_gte_sxy (Tiles_Gte*). The 3D path:
// the 9 grid points also go to tiles_grid_view (grid point k is subdivision vertex k).
static void Tiles_SubdivGrid(void)
{
	int k;

	for (k = 0; k < 9; k++)
		PD_TransformV(&tiles_sub_verts[k], &tiles_grid_view[k]);

	Tiles_LoadVerts();
	tiles_sub_verts += 3;
	Tiles_GteRtpt();
	tiles_grid_next = tiles_grid;
	Tiles_StoreSXYLoadVerts();
	tiles_sub_verts += 3;
	tiles_grid_next += 3;
	Tiles_GteRtpt();
	Tiles_StoreSXYLoadVerts();
	tiles_sub_verts += 3;
	tiles_grid_next += 3;
	Tiles_GteRtpt();
	Tiles_GteStore(tiles_grid_next);
#if 0
	Tiles_LoadVerts();
	tiles_sub_verts += 3;
	gte_rtpt();
	tiles_grid_next = tiles_grid;
	Tiles_StoreSXYLoadVerts();
	tiles_sub_verts += 3;
	tiles_grid_next += 3;
	gte_rtpt();
	Tiles_StoreSXYLoadVerts();
	tiles_sub_verts += 3;
	tiles_grid_next += 3;
	gte_rtpt();
	gte_stsxy3(&tiles_grid_next[0], &tiles_grid_next[1], &tiles_grid_next[2]);
#endif
}

// [0x26C38] [D] [A]
// NOTE: [A] asm fragment: a flat textured quad subdivided as a 3x3 grid (from the next
// subdivision word) into 4 POLY_FT4s, linked to tiles_ot[1]. The model vertices pipeline is
// stored first and goes on in the quad loop.
// NOTE: [A] psx-pc: on the 3D path (PD_AddPoly3 of the grid's view vertices, tiles_grid_view). The
// 4 quads stay: the grid points are model data (SubDivisionArrays, 3D points with their own uvs),
// not a screen-space split, so drawing them in 3D is exact.
char *TilesPolyMode5(void)
{
	unsigned short *uv;
	PD_VIEW p[4];
	int q;

	if (tiles_verts_left >= 0)
		Tiles_StoreSXYLast();

	uv = Tiles_SubdivSetup(*tiles_subdiv++);
	Tiles_SubdivGrid();
	tiles_w[0] = tiles_poly[0];
	Tiles_GetTPageClut();

	if (tiles_verts_left >= 0)
		Tiles_LoadVertsNext();

	for (q = 0; q < 4; q++)
	{
		unsigned int k = tiles_quad_indices[q];
		int k0 = (k & 0x1E) >> 1;
		int k1 = ((k >> 8) & 0x1E) >> 1;
		int k2 = ((k >> 16) & 0x1E) >> 1;
		int k3 = (k >> 24) >> 1;

		unsigned int uv0, uv1, xy0;

		/* NOTE: the model screen xy stored here can reach the grid and its uvs: read in the
		   original order */
		uv0 = uv[k0] | (tiles_clut << 16);
		xy0 = tiles_grid[k0];
		uv1 = uv[k1] | (tiles_tpage << 16);
		Tiles_StoreSXYNextIf();
		p[0] = tiles_grid_view[k0];
		p[1] = tiles_grid_view[k1];
		p[2] = tiles_grid_view[k2];
		p[3] = tiles_grid_view[k3];
		Tiles_WriteFT4(tiles_ot[1], scratchpad.plot.colours[0],
					 xy0, uv0,
					 tiles_grid[k1], uv1,
					 tiles_grid[k2], uv[k2],
					 tiles_grid[k3], uv[k3], p, 0);
	}

	tiles_poly += 5;
	return tiles_prim;
}

// [0x26DD0] [D] [A]
// NOTE: [A] asm fragment: a POLY_F4 (3-word poly: word 0 byte 1 bit 0 picks colours[1] or [2],
// word 1 the vertex indices, drawn 0, 1, 3, 2), linked to tiles_ot[2].
// NOTE: [A] psx-pc: the POLY_F4 is a PD_AddPoly3 (the 3D path, tiles_view) at the same OT index,
// a PD_DECAL: tiles_ot[2] is drawn over the tile's ground (tiles_ot[0] / [1], see DrawTILES).
char *TilesPolyMode2(void)
{
	unsigned int w1;
	unsigned int colour;
	unsigned int xy0, xy1, xy2, xy3;
	PD_VERT v[4];
	PD_VIEW p[4];

	Tiles_StoreSXYNextIf();
	w1 = tiles_poly[1];
	colour = scratchpad.plot.colours[1 + (((unsigned char *)tiles_poly)[1] & 1)];
	xy0 = tiles_sxy[w1 & 0xFF];
	xy1 = tiles_sxy[(w1 >> 8) & 0xFF];
	xy3 = tiles_sxy[(w1 >> 16) & 0xFF];
	Tiles_StoreSXYNextIf();
	xy2 = tiles_sxy[w1 >> 24];

	PD_SetVert(&v[0], xy0, 0, colour);
	PD_SetVert(&v[1], xy1, 0, colour);
	PD_SetVert(&v[2], xy2, 0, colour);
	PD_SetVert(&v[3], xy3, 0, colour);
	Tiles_Views4(p, w1 & 0xFF, (w1 >> 8) & 0xFF, w1 >> 24, (w1 >> 16) & 0xFF);
	PD_AddPoly3(tiles_ot[2], 4, PD_DECAL, 0, 0, v, p);
	tiles_poly += 3;
	return tiles_prim;
#if 0
	POLY_F4 *prim = (POLY_F4 *)tiles_prim;
	unsigned int w1;
	unsigned int colour;
	unsigned int xy0, xy1, xy2, xy3;

	Tiles_StoreSXYNextIf();
	w1 = tiles_poly[1];
	colour = scratchpad.plot.colours[1 + (((unsigned char *)tiles_poly)[1] & 1)];
	xy0 = tiles_sxy[w1 & 0xFF];
	xy1 = tiles_sxy[(w1 >> 8) & 0xFF];
	xy3 = tiles_sxy[(w1 >> 16) & 0xFF];
	Tiles_StoreSXYNextIf();
	xy2 = tiles_sxy[w1 >> 24];

	setPolyF4(prim);
	*(unsigned int *)&prim->r0 = colour;
	*(unsigned int *)&prim->x0 = xy0;
	*(unsigned int *)&prim->x1 = xy1;
	*(unsigned int *)&prim->x2 = xy2;
	*(unsigned int *)&prim->x3 = xy3;
	addPrim(tiles_ot[2], prim);
	tiles_prim += sizeof(POLY_F4);
	tiles_poly += 3;
	return tiles_prim;
#endif
}

// [0x26E54] [D] [A]
// NOTE: [A] asm fragment: a back-face culled POLY_FT4 (nclip of vertices 0, 1, 2), linked to
// tiles_ot[3]. It does not go on with the model vertices pipeline, and it overwrites the GTE
// SXY registers of the pending rtpt (as the original).
// NOTE: [A] psx-pc: nclip is PD_NormalClip of the SXY registers (tiles_gte_sxy), which it overwrites.
// The quad is on the 3D path (tiles_view); the back-face test stays on the screen xy.
char *TilesPolyMode4(void)
{
	unsigned int w0 = tiles_poly[0];
	unsigned int w1 = tiles_poly[1];
	unsigned int w2 = tiles_poly[2];
	unsigned int w3 = tiles_poly[3];
	PD_VIEW p[4];

	tiles_gte_sxy[0] = tiles_sxy[w1 & 0xFF];
	tiles_gte_sxy[1] = tiles_sxy[(w1 >> 8) & 0xFF];
	tiles_gte_sxy[2] = tiles_sxy[(w1 >> 16) & 0xFF];
	if (PD_NormalClip(tiles_gte_sxy[0], tiles_gte_sxy[1], tiles_gte_sxy[2]) >= 0)
	{
		tiles_w[0] = w0;
		Tiles_GetTPageClut();
		Tiles_Views4(p, w1 & 0xFF, w1 >> 24, (w1 >> 8) & 0xFF, (w1 >> 16) & 0xFF);
		Tiles_WriteFT4(tiles_ot[3], scratchpad.plot.colours[0],
					 tiles_gte_sxy[0], (tiles_clut << 16) | (w2 & 0xFFFF),
					 tiles_sxy[w1 >> 24], (tiles_tpage << 16) | (w3 >> 16),
					 tiles_gte_sxy[1], w2 >> 16,
					 tiles_gte_sxy[2], w3, p, 0);
	}

	tiles_poly += 5;
	return tiles_prim;
#if 0
	unsigned int w0 = tiles_poly[0];
	unsigned int w1 = tiles_poly[1];
	unsigned int w2 = tiles_poly[2];
	unsigned int w3 = tiles_poly[3];

	MTC2(tiles_sxy[w1 & 0xFF], 12);
	MTC2(tiles_sxy[(w1 >> 8) & 0xFF], 13);
	MTC2(tiles_sxy[(w1 >> 16) & 0xFF], 14);
	gte_nclip();
	if (MFC2_S(24) >= 0)
	{
		tiles_w[0] = w0;
		Tiles_GetTPageClut();
		Tiles_WriteFT4(tiles_ot[3], scratchpad.plot.colours[0],
					 MFC2(12), (tiles_clut << 16) | (w2 & 0xFFFF),
					 tiles_sxy[w1 >> 24], (tiles_tpage << 16) | (w3 >> 16),
					 MFC2(13), w2 >> 16,
					 MFC2(14), w3);
	}

	tiles_poly += 5;
	return tiles_prim;
#endif
}

// NOTE: [A] helper (loc_26F54): TilesPolyMode0/1/3, a POLY_FT4 (word 0 tpage/clut, 1 the vertex
// indices drawn 0, 1, 3, 2, 2 uv0 uv2, 3 uv3 uv1) to the given OT entry.
// NOTE: [A] psx-pc: on the 3D path (tiles_view), with the extra flags (PD_DECAL).
static char *Tiles_PolyFT4(int entry, int extra)
{
	unsigned int xy0, xy1, xy2, xy3;
	PD_VIEW p[4];

	Tiles_StoreSXYNextIf();
	Tiles_LoadPolyTPage();
	Tiles_StoreSXYNextIf();
	xy0 = tiles_sxy[tiles_w[1] & 0xFF];
	xy2 = tiles_sxy[(tiles_w[1] >> 8) & 0xFF];
	xy3 = tiles_sxy[(tiles_w[1] >> 16) & 0xFF];
	Tiles_StoreSXYNextIf();
	xy1 = tiles_sxy[tiles_w[1] >> 24];

	Tiles_Views4(p, tiles_w[1] & 0xFF, tiles_w[1] >> 24, (tiles_w[1] >> 8) & 0xFF, (tiles_w[1] >> 16) & 0xFF);
	Tiles_WriteFT4(entry, scratchpad.plot.colours[0],
				 xy0, (tiles_clut << 16) | (tiles_w[2] & 0xFFFF),
				 xy1, (tiles_tpage << 16) | (tiles_w[3] >> 16),
				 xy2, tiles_w[2] >> 16,
				 xy3, tiles_w[3], p, extra);
	return tiles_prim;
}

// [0x26F28] [D] [A]
// NOTE: [A] asm fragment: Tiles_PolyFT4 to tiles_ot[2].
// NOTE: [A] psx-pc: the 3D path; a PD_DECAL (tiles_ot[2] is drawn over the tile's ground).
char *TilesPolyMode1(void)
{
	return Tiles_PolyFT4(tiles_ot[2], PD_DECAL);
}

// [0x26F38] [D] [A]
// NOTE: [A] asm fragment: the same as TilesPolyMode1.
// NOTE: [A] psx-pc: the 3D path; a PD_DECAL (tiles_ot[2] is drawn over the tile's ground).
char *TilesPolyMode3(void)
{
	return Tiles_PolyFT4(tiles_ot[2], PD_DECAL);
}

// [0x26F48] [D] [A]
// NOTE: [A] asm fragment: Tiles_PolyFT4 to tiles_ot[1].
// NOTE: [A] psx-pc: the 3D path; the ground, opaque, writes the depth.
char *TilesPolyMode0(void)
{
	return Tiles_PolyFT4(tiles_ot[1], 0);
}

// NOTE: [A] helper (loc_27024): the poly loop of Tile1x1/B; after the first poly
// the handler of each is scratchpad.plot.tiles_poly_mode[3 bits of modes].
static char *Tiles_DrawModelModes(MODEL *model, char *prim, unsigned int modes, char *(*first)(void))
{
	int polys = model->num_polys;
	char *(*handler)(void) = first;

	tiles_prim = prim;
	tiles_verts_left = model->num_vertices;
	tiles_verts = (SVECTOR *)model->vertices;
	Tiles_LoadVertsNext();
	tiles_poly = (unsigned int *)model->poly_block;
	tiles_sxy_next = tiles_sxy;
	Tiles_ModelViews(model);	/* [A] psx-pc: the 3D path */

	do
	{
		handler();
		handler = (char *(*)(void))scratchpad.plot.tiles_poly_mode[(modes & 0x1C) >> 2];
		modes >>= 3;
	}
	while (--polys != 0);

	return tiles_prim;
}

// [0x26FF0] [D] [A]
// NOTE: [A] asm entry: the first poly is TilesPolyMode0, the modes are word 0x24.
char *Tile1x1(MODEL *model, char *prim)
{
	return Tiles_DrawModelModes(model, prim, ((unsigned int *)(model + 1))[0], TilesPolyMode0);
}

// [0x27098] [D] [A]
// NOTE: [A] asm entry: the first poly is TilesPolyMode5, the modes are word 0x28 and the
// subdivision words follow.
char *TileNxN(MODEL *model, char *prim)
{
	tiles_subdiv = (unsigned int *)(model + 1) + 2;
	return Tiles_DrawModelModes(model, prim, ((unsigned int *)(model + 1))[1], TilesPolyMode5);
}

// [0x269D4] [D] [A]
// NOTE: [A] asm: a flat model of one quad as the 3x3 grid of its first subdivision word into 4
// POLY_FT4s, linked to the OT entry at scratch_offset (DrawTILES passes 0: tiles_ot[0]). The
// original links the prims unmasked (the PSX ignores the top byte); addPrim here.
// NOTE: [A] psx-pc: the OT entry is an index; the prims PD_AddPoly3 (Tiles_WriteFT4), the 3D path of
// the grid's view vertices (tiles_grid_view; the 4 grid quads stay, see TilesPolyMode5).
char *Tiles_DrawFlatModel(MODEL *model, char *prim, int scratch_offset)
{
	int entry = tiles_ot[scratch_offset >> 2];
	unsigned short *uv;
	PD_VIEW p[4];
	int q;

	tiles_prim = prim;
	uv = Tiles_SubdivSetup(((unsigned int *)(model + 1))[2]);
	Tiles_SubdivGrid();
	tiles_w[0] = *(unsigned int *)model->poly_block;
	Tiles_GetTPageClut();

	for (q = 0; q < 4; q++)
	{
		unsigned int k = tiles_quad_indices[q];
		int k0 = (k & 0x1E) >> 1;
		int k1 = ((k >> 8) & 0x1E) >> 1;
		int k2 = ((k >> 16) & 0x1E) >> 1;
		int k3 = (k >> 24) >> 1;

		p[0] = tiles_grid_view[k0];
		p[1] = tiles_grid_view[k1];
		p[2] = tiles_grid_view[k2];
		p[3] = tiles_grid_view[k3];
		Tiles_WriteFT4(entry, scratchpad.plot.colours[0],
					 tiles_grid[k0], uv[k0] | (tiles_clut << 16),
					 tiles_grid[k1], uv[k1] | (tiles_tpage << 16),
					 tiles_grid[k2], uv[k2],
					 tiles_grid[k3], uv[k3], p, 0);
	}

	return tiles_prim;
#if 0
	OTTYPE *entry = tiles_ot[scratch_offset >> 2];
	unsigned short *uv;
	int q;

	tiles_prim = prim;
	uv = Tiles_SubdivSetup(((unsigned int *)(model + 1))[2]);
	Tiles_SubdivGrid();
	tiles_w[0] = *(unsigned int *)model->poly_block;
	Tiles_GetTPageClut();

	for (q = 0; q < 4; q++)
	{
		unsigned int k = tiles_quad_indices[q];
		int k0 = (k & 0x1E) >> 1;
		int k1 = ((k >> 8) & 0x1E) >> 1;
		int k2 = ((k >> 16) & 0x1E) >> 1;
		int k3 = (k >> 24) >> 1;

		Tiles_WriteFT4(entry, scratchpad.plot.colours[0],
					 tiles_grid[k0], uv[k0] | (tiles_clut << 16),
					 tiles_grid[k1], uv[k1] | (tiles_tpage << 16),
					 tiles_grid[k2], uv[k2],
					 tiles_grid[k3], uv[k3]);
	}

	return tiles_prim;
#endif
}

// [0x268FC] [D] [A]
// NOTE: [A] asm: a flat model of one textured quad (vertices 0-3, drawn 0, 3, 1, 2) as one
// POLY_FT4 linked to tiles_ot[0]; the caller adds the prim size. The original takes the OT
// list offset in $a3 (0 from DrawTILES), not in the IDB prototype.
// NOTE: [A] psx-pc: the GTE registers are tiles_gte_v / tiles_gte_sxy (Tiles_Gte*); the quad is on
// the 3D path (PD_TransformV of vertices 0, 3, 1, 2).
void Tiles_DrawFlatModelFT4(SVECTOR *verts, unsigned char *poly, char *prim)
{
	unsigned int *w = (unsigned int *)poly;
	unsigned int xy0, xy1, xy2;
	PD_VIEW p[4];

	PD_TransformV(&verts[0], &p[0]);
	PD_TransformV(&verts[3], &p[1]);
	PD_TransformV(&verts[1], &p[2]);
	PD_TransformV(&verts[2], &p[3]);

	Tiles_GteLoad(verts);
	Tiles_GteRtpt();
	tiles_w[0] = w[0];
	Tiles_GetTPageClut();
	xy0 = tiles_gte_sxy[0];
	xy1 = tiles_gte_sxy[1];
	xy2 = tiles_gte_sxy[2];

	/* rtps: the SXY FIFO moves on, SXY2 is vertex 3 */
	tiles_gte_sxy[0] = tiles_gte_sxy[1];
	tiles_gte_sxy[1] = tiles_gte_sxy[2];
	tiles_gte_sxy[2] = PD_RotTransPersXY(&verts[3], NULL);

	tiles_prim = prim;
	Tiles_WriteFT4(tiles_ot[0], scratchpad.plot.colours[0],
				 xy0, (tiles_clut << 16) | (w[2] & 0xFFFF),
				 tiles_gte_sxy[2], (tiles_tpage << 16) | (w[3] >> 16),
				 xy1, w[2] >> 16,
				 xy2, w[3], p, 0);
#if 0
	unsigned int *w = (unsigned int *)poly;
	unsigned int xy0, xy1, xy2;

	gte_ldv3(&verts[0], &verts[1], &verts[2]);
	gte_rtpt();
	tiles_w[0] = w[0];
	Tiles_GetTPageClut();
	xy0 = MFC2(12);
	xy1 = MFC2(13);
	xy2 = MFC2(14);
	gte_ldv0(&verts[3]);
	gte_rtps();

	tiles_prim = prim;
	Tiles_WriteFT4(tiles_ot[0], scratchpad.plot.colours[0],
				 xy0, (tiles_clut << 16) | (w[2] & 0xFFFF),
				 MFC2(14), (tiles_tpage << 16) | (w[3] >> 16),
				 xy1, w[2] >> 16,
				 xy2, w[3]);
#endif
}

// [0x270D4] [D] [A]
// NOTE: the OT entries are linked directly (see the section comment).
// NOTE: [A] psx-pc: the OT entries are indices (tiles_ot); there is no prim buffer (current->primptr),
// the draws get NULL. Apply_* set the drawing's translation and rotation (asmmath.c); then the 3D
// path sets the float transform from the world (PD_SetObjectRot / PD_SetObjectPos), which the
// projections of the tile draws use. The near tiles (PlotBuildingModel) are no longer subdivided.
void DrawTILES(int count)
{
	CELL_OBJECT *cop;
	MODEL *model;
	int prev_yang;
	int i;
	int z;
	int d;
	int type;
	int ot0, ot1, ot2;
	unsigned int na;

	prev_yang = -1;

	if (gRainCount != 0 || gNight != 0)
	{
		na = NightAmbient;
		scratchpad.plot.colours[0] = (na << 16) | (na << 8) | na | 0x2C000000;
		scratchpad.plot.colours[1] = ((((na * ((LowDetailColour >> 16) & 0xFF)) >> 7) & 0xFF) << 16)
								   | ((2 * na * ((LowDetailColour >> 8) & 0xFF)) & 0xFF00)
								   | (((na * (LowDetailColour & 0xFF)) >> 7) & 0xFF)
								   | 0x28000000;
		scratchpad.plot.colours[2] = ((((na * ((LowDetailColour2 >> 16) & 0xFF)) >> 7) & 0xFF) << 16)
								   | ((2 * na * ((LowDetailColour2 >> 8) & 0xFF)) & 0xFF00)
								   | (((na * (LowDetailColour2 & 0xFF)) >> 7) & 0xFF)
								   | 0x28000000;
	}
	else
	{
		scratchpad.plot.colours[0] = 0x2C808080;
		scratchpad.plot.colours[1] = LowDetailColour | 0x28000000;
		scratchpad.plot.colours[2] = LowDetailColour2 | 0x28000000;
	}

	for (i = 0; i < count; i++)
	{
		cop = i < 128 ? scratchpad.plot.tiles[i] : tile_overflow_buffer[i - 128];

		if (cop->yang == prev_yang)
		{
			z = Apply_InvCameraMatrixSetTrans((IVECTOR *)&cop->pos);
		}
		else
		{
			prev_yang = cop->yang;
			z = Apply_InvCameraMatrixAndSetMatrix((IVECTOR *)&cop->pos, (IMATRIX *)&CompoundMatrix[cop->yang]);
		}

		/* [A] psx-pc: the 3D path: the same transform in float from the world */
		PD_SetObjectRot(&matrixtable[cop->yang]);
		PD_SetObjectPos(cop->pos.vx, cop->pos.vy, cop->pos.vz);

		type = cop->type;
		model = modelpointers[type];

		if (!((model->shape_flags & SHAPE_FLAG_WATER) || (model->flags2 & MODEL_FLAG_GRASS)) ||
			(model->shape_flags & SHAPE_FLAG_TILE))
		{
			if (z < 8)
				z = 8;
			d = z >> 3;

			if (model->shape_flags & SHAPE_FLAG_ROAD)
			{
				ot0 = d + 640;
				ot1 = d + 384;
			}
			else
			{
				ot0 = d + 384;
				ot1 = d + 192;
			}
			ot2 = d + 50;

			if (ot0 >= 4096)
			{
				ot0 = 4095;
				if (ot1 >= 4096)
				{
					ot1 = 4095;
					if (ot2 >= 4096)
						ot2 = 4095;
				}
			}
		}
		else
		{
			ot0 = (model->shape_flags & SHAPE_FLAG_WATER) ? 4219 : 4217;
			ot1 = 4223;
			ot2 = 4222;
		}

		/* the list heads (getaddr of the entries), written back after the model: the entries.
		   [A] psx-pc, the 3D path: tiles_ot[0] / [1] (ot0 - 3 / - 4) hold the tile's ground and
		   write the depth; tiles_ot[2] (ot1, nearer than the ground by 256 or 192 entries) holds
		   what the PSX draws over that ground (the TilesPolyMode1-3 / PlotBuildingModel mode 1-3
		   polys: road marks, paths), which lies on it and goes as PD_DECAL; tiles_ot[3] (ot2) the
		   back-face culled mode 4 polys (upright faces), opaque. */
		tiles_ot[0] = ot0 - 3;
		tiles_ot[1] = ot0 - 4;
		tiles_ot[2] = ot1;
		tiles_ot[3] = ot2;

		if (z > building_near_dist)
		{
			if (z > building_far_dist && Low2LowerDetailTable[type] != 0xFFFF)
				type = Low2LowerDetailTable[type];

			model = modelpointers[type];

			if (model->shape_flags & 0x20)
				Tiles_DrawFlatModelFT4((SVECTOR *)model->vertices, (unsigned char *)model->poly_block, NULL);
			else
				Tile1x1(model, NULL);
		}
		else
		{
			if (Low2HighDetailTable[type] != 0xFFFF)
				type = Low2HighDetailTable[type];

			model = modelpointers[type];

			if (z < 2000)
				PlotBuildingModel(model, z);
			else if (model->shape_flags & 0x20)
				Tiles_DrawFlatModel(model, NULL, 0);
			else
				TileNxN(model, NULL);
		}
	}
#if 0
	CELL_OBJECT *cop;
	MODEL *model;
	int prev_yang;
	int i;
	int z;
	int d;
	int type;
	int ot0, ot1, ot2;
	unsigned int na;

	prev_yang = -1;

	if (gRainCount != 0 || gNight != 0)
	{
		na = NightAmbient;
		scratchpad.plot.colours[0] = (na << 16) | (na << 8) | na | 0x2C000000;
		scratchpad.plot.colours[1] = ((((na * ((LowDetailColour >> 16) & 0xFF)) >> 7) & 0xFF) << 16)
								   | ((2 * na * ((LowDetailColour >> 8) & 0xFF)) & 0xFF00)
								   | (((na * (LowDetailColour & 0xFF)) >> 7) & 0xFF)
								   | 0x28000000;
		scratchpad.plot.colours[2] = ((((na * ((LowDetailColour2 >> 16) & 0xFF)) >> 7) & 0xFF) << 16)
								   | ((2 * na * ((LowDetailColour2 >> 8) & 0xFF)) & 0xFF00)
								   | (((na * (LowDetailColour2 & 0xFF)) >> 7) & 0xFF)
								   | 0x28000000;
	}
	else
	{
		scratchpad.plot.colours[0] = 0x2C808080;
		scratchpad.plot.colours[1] = LowDetailColour | 0x28000000;
		scratchpad.plot.colours[2] = LowDetailColour2 | 0x28000000;
	}

	for (i = 0; i < count; i++)
	{
		cop = i < 128 ? scratchpad.plot.tiles[i] : tile_overflow_buffer[i - 128];

		if (cop->yang == prev_yang)
		{
			z = Apply_InvCameraMatrixSetTrans((IVECTOR *)&cop->pos);
		}
		else
		{
			prev_yang = cop->yang;
			z = Apply_InvCameraMatrixAndSetMatrix((IVECTOR *)&cop->pos, (IMATRIX *)&CompoundMatrix[cop->yang]);
		}

		type = cop->type;
		model = modelpointers[type];

		if (!((model->shape_flags & SHAPE_FLAG_WATER) || (model->flags2 & MODEL_FLAG_GRASS)) ||
			(model->shape_flags & SHAPE_FLAG_TILE))
		{
			if (z < 8)
				z = 8;
			d = z >> 3;

			if (model->shape_flags & SHAPE_FLAG_ROAD)
			{
				ot0 = d + 640;
				ot1 = d + 384;
			}
			else
			{
				ot0 = d + 384;
				ot1 = d + 192;
			}
			ot2 = d + 50;

			if (ot0 >= 4096)
			{
				ot0 = 4095;
				if (ot1 >= 4096)
				{
					ot1 = 4095;
					if (ot2 >= 4096)
						ot2 = 4095;
				}
			}
		}
		else
		{
			ot0 = (model->shape_flags & SHAPE_FLAG_WATER) ? 4219 : 4217;
			ot1 = 4223;
			ot2 = 4222;
		}

		tiles_ot[0] = (OTTYPE *)getaddr(&current->ot[ot0 - 3]);
		tiles_ot[1] = (OTTYPE *)getaddr(&current->ot[ot0 - 4]);
		tiles_ot[2] = (OTTYPE *)getaddr(&current->ot[ot1]);
		tiles_ot[3] = (OTTYPE *)getaddr(&current->ot[ot2]);

		if (z > building_near_dist)
		{
			if (z > building_far_dist && Low2LowerDetailTable[type] != 0xFFFF)
				type = Low2LowerDetailTable[type];

			model = modelpointers[type];

			if (model->shape_flags & 0x20)
			{
				Tiles_DrawFlatModelFT4((SVECTOR *)model->vertices, (unsigned char *)model->poly_block, current->primptr);
				current->primptr += sizeof(POLY_FT4);
			}
			else
			{
				current->primptr = Tile1x1(model, current->primptr);
			}
		}
		else
		{
			if (Low2HighDetailTable[type] != 0xFFFF)
				type = Low2HighDetailTable[type];

			model = modelpointers[type];

			if (z < 2000)
				PlotBuildingModel(model, z);
			else if (model->shape_flags & 0x20)
				current->primptr = Tiles_DrawFlatModel(model, current->primptr, 0);
			else
				current->primptr = TileNxN(model, current->primptr);
		}
	}
#endif
}

// NOTE: [A] helper: mesh_vertices[0..count-1] through rtpt (3 at a time) into the mesh screen
// xy, and their screen z into the mesh depths when depth is set. The original interleaves this
// with making the mesh; the vertices it transforms are always made already, so the result is
// the same.
// NOTE: [A] psx-pc: rtpt is PD_RotTransPersXY.
static void Mesh_Transform(int count, int depth)
{
	int i;
	int z;

	for (i = 0; i < count; i++)
	{
		*(unsigned int *)&scratchpad.mesh.screen[i] = PD_RotTransPersXY((SVECTOR *)&mesh_vertices[i], &z);
		if (depth)
			scratchpad.mesh.depth[i] = z;
	}
#if 0
	int i;

	for (i = 0; i < count; i += 3)
	{
		gte_ldv3((SVECTOR *)&mesh_vertices[i], (SVECTOR *)&mesh_vertices[i + 1], (SVECTOR *)&mesh_vertices[i + 2]);
		gte_rtpt();
		gte_stsxy3((unsigned int *)&scratchpad.mesh.screen[i], (unsigned int *)&scratchpad.mesh.screen[i + 1],
				   (unsigned int *)&scratchpad.mesh.screen[i + 2]);
		if (depth)
		{
			scratchpad.mesh.depth[i] = MFC2(17);
			scratchpad.mesh.depth[i + 1] = MFC2(18);
			scratchpad.mesh.depth[i + 2] = MFC2(19);
		}
	}
#endif
}

// NOTE: [A] helper: the last mesh vertex through rtps (xy, and z when depth is set).
// NOTE: [A] psx-pc: rtps is PD_RotTransPersXY.
static void Mesh_TransformLast(int i, int depth)
{
	int z;

	*(unsigned int *)&scratchpad.mesh.screen[i] = PD_RotTransPersXY((SVECTOR *)&mesh_vertices[i], &z);
	if (depth)
		scratchpad.mesh.depth[i] = z;
#if 0
	gte_ldv0((SVECTOR *)&mesh_vertices[i]);
	gte_rtps();
	*(unsigned int *)&scratchpad.mesh.screen[i] = MFC2(14);
	if (depth)
		scratchpad.mesh.depth[i] = MFC2(19);
#endif
}

// NOTE: [A] helper: one row of 5 mesh points from (x, y, z) by (dx, dy, dz), with uv (<< 4
// fixed point) when uv is set; order holds their mesh_vertices indices.
static void Mesh_Row(unsigned int order, int x, int y, int z, short dx, short dy, short dz,
					 int uv, unsigned int u, unsigned int v, short du, short dv)
{
	int column;
	int k;

	for (column = 0; column < 5; column++)
	{
		k = order & 0x1F;
		order >>= 5;
		mesh_vertices[k].vx = x;
		mesh_vertices[k].vy = y;
		mesh_vertices[k].vz = z;
		if (uv)
		{
			scratchpad.mesh.uv[k][0] = u >> 4;
			scratchpad.mesh.uv[k][1] = v >> 4;
		}
		x += dx;
		y += dy;
		z += dz;
		u += du;
		v += dv;
	}
}

// [0x27620] [D]
// two rows of 5 points: from vertex byte 0 to byte 1, then byte 2 to byte 3.
// NOTE: vertex 9 gets no depth (as the original).
void MakeMeshF4x1(unsigned int vertex_indices, SVECTOR *verts)
{
	SVECTOR *a, *b;
	int row;

	for (row = 0; row < 2; row++)
	{
		a = &verts[vertex_indices & 0xFF];
		b = &verts[(vertex_indices >> 8) & 0xFF];
		Mesh_Row(mesh_vertex_order_x1[row], a->vx, a->vy, a->vz,
				 (b->vx - a->vx) >> 2, (b->vy - a->vy) >> 2, (b->vz - a->vz) >> 2, 0, 0, 0, 0, 0);
		vertex_indices >>= 16;
	}

	Mesh_Transform(9, 1);
	Mesh_TransformLast(9, 0);
}

// [0x277D4] [D]
// as MakeMeshF4x1 with uvs: row 0 from uv01 low to high, row 1 from uv23.
void MakeMeshFT4x1(unsigned int vertex_indices, unsigned int uv01, unsigned int uv23, SVECTOR *verts)
{
	SVECTOR *a, *b;
	unsigned int u, v, uo;
	int row;

	for (row = 0; row < 2; row++)
	{
		a = &verts[vertex_indices & 0xFF];
		b = &verts[(vertex_indices >> 8) & 0xFF];
		u = (uv01 & 0xFF) << 4;
		v = (uv01 & 0xFF00) >> 4;
		uo = uv01 >> 16;
		Mesh_Row(mesh_vertex_order_x1[row], a->vx, a->vy, a->vz,
				 (b->vx - a->vx) >> 2, (b->vy - a->vy) >> 2, (b->vz - a->vz) >> 2,
				 1, u, v, (short)((((uo & 0xFF) << 4) - u) >> 2), (short)((((uo & 0xFF00) >> 4) - v) >> 2));
		vertex_indices >>= 16;
		uv01 = uv23;
	}

	Mesh_Transform(9, 1);
	Mesh_TransformLast(9, 1);
}

// [0x27A4C] [D]
// 5 rows of 5 points: columns from vertex byte 0 toward byte 1, rows toward byte 3; uv
// columns toward uv01 high, rows toward uv23 high.
void MakeMeshFT4x4(unsigned int vertex_indices, unsigned int uv01, unsigned int uv23, SVECTOR *verts)
{
	SVECTOR *a = &verts[vertex_indices & 0xFF];
	SVECTOR *b = &verts[(vertex_indices >> 8) & 0xFF];
	SVECTOR *c = &verts[vertex_indices >> 24];
	unsigned int u = (uv01 & 0xFF) << 4;
	unsigned int v = (uv01 & 0xFF00) >> 4;
	unsigned int uo = uv01 >> 16;
	unsigned int uf = uv23 >> 16;
	short du_x = (((uo & 0xFF) << 4) - u) >> 2;
	short dv_x = (((uo & 0xFF00) >> 4) - v) >> 2;
	short du_y = (((uf & 0xFF) << 4) - u) >> 2;
	short dv_y = (((uf & 0xFF00) >> 4) - v) >> 2;
	short dx_x = (b->vx - a->vx) >> 2;
	short dx_y = (b->vy - a->vy) >> 2;
	short dx_z = (b->vz - a->vz) >> 2;
	short dy_x = (c->vx - a->vx) >> 2;
	short dy_y = (c->vy - a->vy) >> 2;
	short dy_z = (c->vz - a->vz) >> 2;
	int x = a->vx;
	int y = a->vy;
	int z = a->vz;
	int row;

	for (row = 0; row < 5; row++)
	{
		Mesh_Row(mesh_vertex_order_x4[row], x, y, z, dx_x, dx_y, dx_z, 1, u, v, du_x, dv_x);
		x += dy_x;
		y += dy_y;
		z += dy_z;
		u += du_y;
		v += dv_y;
	}

	Mesh_Transform(24, 1);
	Mesh_TransformLast(24, 1);
}

// [0x29448] [D]
// as MakeMeshFT4x4 from all 4 corners (bytes 0, 1, 2, 3): the column step changes along the
// rows by the difference of the edges 0-1 and 3-2, the uv step by that of uv01 and uv23.
// NOTE: no depths are stored (as the original): DrawMeshFT4 tests those of the last mesh.
void MakeMeshFT4x4Quad(unsigned int vertex_indices, unsigned int uv01, unsigned int uv23, SVECTOR *verts)
{
	SVECTOR *a = &verts[vertex_indices & 0xFF];
	SVECTOR *b = &verts[(vertex_indices >> 8) & 0xFF];
	SVECTOR *c = &verts[(vertex_indices >> 16) & 0xFF];
	SVECTOR *d = &verts[vertex_indices >> 24];
	unsigned int u = (uv01 & 0xFF) << 4;
	unsigned int v = (uv01 & 0xFF00) >> 4;
	unsigned int uo = uv01 >> 16;
	unsigned int uf_u = ((uv23 >> 16) & 0xFF) << 4;
	unsigned int uf_v = ((uv23 >> 16) & 0xFF00) >> 4;
	short du1 = (uf_u - u) >> 2;
	short dv1 = (uf_v - v) >> 2;
	unsigned int last_u = (((uv23 & 0xFF) << 4) - uf_u) >> 2;
	unsigned int last_v = (((uv23 & 0xFF00) >> 4) - uf_v) >> 2;
	short du0 = (((uo & 0xFF) << 4) - u) >> 2;
	short dv0 = (((uo & 0xFF00) >> 4) - v) >> 2;
	short step_x0 = (b->vx - a->vx) >> 2;
	short step_y0 = (b->vy - a->vy) >> 2;
	short step_z0 = (b->vz - a->vz) >> 2;
	short step_x1 = (d->vx - a->vx) >> 2;
	short step_y1 = (d->vy - a->vy) >> 2;
	short step_z1 = (d->vz - a->vz) >> 2;
	short curve_x = (((c->vx - d->vx) >> 2) - ((b->vx - a->vx) >> 2)) >> 2;
	short curve_y = (((c->vy - d->vy) >> 2) - ((b->vy - a->vy) >> 2)) >> 2;
	short curve_z = (((c->vz - d->vz) >> 2) - ((b->vz - a->vz) >> 2)) >> 2;
	short curve_u = ((short)last_u - du0) >> 2;
	short curve_v = ((short)last_v - dv0) >> 2;
	int x = a->vx;
	int y = a->vy;
	int z = a->vz;
	int row;

	for (row = 0; row < 5; row++)
	{
		Mesh_Row(mesh_vertex_order_x4[row], x, y, z, step_x0, step_y0, step_z0, 1, u, v, du0, dv0);
		x += step_x1;
		y += step_y1;
		z += step_z1;
		u += du1;
		v += dv1;
		step_x0 += curve_x;
		step_y0 += curve_y;
		step_z0 += curve_z;
		du0 += curve_u;
		dv0 += curve_v;
	}

	Mesh_Transform(24, 0);
	Mesh_TransformLast(24, 0);
}

// NOTE: [A] helper: copies a mesh point to clip corner n.
static void Mesh_ClipCorner(int n, int k)
{
	scratchpad.mesh.clip_quad[n] = scratchpad.mesh.screen[k];
	scratchpad.mesh.clip_uv[n][0] = scratchpad.mesh.uv[k][0];
	scratchpad.mesh.clip_uv[n][1] = scratchpad.mesh.uv[k][1];
}

// [0x27E08] [D] [A]
// the 16 (4x4) or 4 (4x1) quads of the mesh as POLY_FT4s; skipped when all 4 depths are 0 or
// the quad is off screen, clipped (DrawClippedMeshPoly) when it crosses x -128 or 640.
// NOTE: colour is not read; the prims take scratchpad colours[0]. prim_link is an OT entry.
// NOTE: [A] psx-pc: the POLY_FT4 is a PD_AddPoly at the OT index of prim_link (MESH_LINK).
void DrawMeshFT4(unsigned int texture_id, unsigned int colour, int num_quads, unsigned int *prim_link)
{
	const unsigned int *quad_indices = num_quads == 16 ? mesh_quad_indices_x4 : mesh_quad_indices_x1;
	int set = (texture_id >> 8) & 0x7F;
	DVECTOR *cq = scratchpad.mesh.clip_quad;
	short *depth = scratchpad.mesh.depth;
	unsigned int c0 = scratchpad.plot.colours[0];
	unsigned int k;
	int i0, i1, i2, i3;
	int q;
	PD_VERT v[4];

	mesh_clut = texture_cluts[0][set * 32 + ((texture_id >> 16) & 0x7F)] << 16;
	mesh_tpage = texture_pages[set] << 16;

	for (q = 0; q < num_quads; q++)
	{
		k = quad_indices[q];
		i0 = k & 0x1F;
		i1 = (k >> 8) & 0x1F;
		i2 = (k >> 16) & 0x1F;
		i3 = (k >> 24) & 0x1F;

		if (depth[i0] == 0 && depth[i1] == 0 && depth[i2] == 0 && depth[i3] == 0)
			continue;

		cq[0] = scratchpad.mesh.screen[i0];
		cq[1] = scratchpad.mesh.screen[i1];
		cq[3] = scratchpad.mesh.screen[i2];
		cq[2] = scratchpad.mesh.screen[i3];

		if ((*(unsigned int *)&cq[0] & *(unsigned int *)&cq[1] & 0x80008000 &
			 *(unsigned int *)&cq[2] & *(unsigned int *)&cq[3]) != 0)
			continue;
		if (cq[0].vx >= 512 && cq[1].vx >= 512 && cq[2].vx >= 512 && cq[3].vx >= 512)
			continue;
		if (cq[0].vy >= 256 && cq[1].vy >= 256 && cq[2].vy >= 256 && cq[3].vy >= 256)
			continue;

		Mesh_ClipCorner(0, i0);
		Mesh_ClipCorner(1, i1);
		Mesh_ClipCorner(3, i2);
		Mesh_ClipCorner(2, i3);

		if (cq[0].vx < -128 || cq[1].vx < -128 || cq[2].vx < -128 || cq[3].vx < -128 ||
			cq[0].vx >= 641 || cq[1].vx >= 641 || cq[2].vx >= 641 || cq[3].vx >= 641)
		{
			DrawClippedMeshPoly(prim_link);
			continue;
		}

		PD_SetVert(&v[0], *(unsigned int *)&cq[0], *(unsigned short *)scratchpad.mesh.clip_uv[0], c0);
		PD_SetVert(&v[1], *(unsigned int *)&cq[1], *(unsigned short *)scratchpad.mesh.clip_uv[1], c0);
		PD_SetVert(&v[2], *(unsigned int *)&cq[3], *(unsigned short *)scratchpad.mesh.clip_uv[3], c0);
		PD_SetVert(&v[3], *(unsigned int *)&cq[2], *(unsigned short *)scratchpad.mesh.clip_uv[2], c0);
		PD_AddPoly(MESH_LINK_OT(prim_link), 4, PD_CodeFlags(c0 | 0x2C000000), (unsigned short)(mesh_tpage >> 16),
			(unsigned short)(mesh_clut >> 16), v);
	}
#if 0
	const unsigned int *quad_indices = num_quads == 16 ? mesh_quad_indices_x4 : mesh_quad_indices_x1;
	int set = (texture_id >> 8) & 0x7F;
	DVECTOR *cq = scratchpad.mesh.clip_quad;
	short *depth = scratchpad.mesh.depth;
	POLY_FT4 *prim;
	unsigned int k;
	int i0, i1, i2, i3;
	int q;

	mesh_clut = texture_cluts[0][set * 32 + ((texture_id >> 16) & 0x7F)] << 16;
	mesh_tpage = texture_pages[set] << 16;

	for (q = 0; q < num_quads; q++)
	{
		k = quad_indices[q];
		i0 = k & 0x1F;
		i1 = (k >> 8) & 0x1F;
		i2 = (k >> 16) & 0x1F;
		i3 = (k >> 24) & 0x1F;

		if (depth[i0] == 0 && depth[i1] == 0 && depth[i2] == 0 && depth[i3] == 0)
			continue;

		cq[0] = scratchpad.mesh.screen[i0];
		cq[1] = scratchpad.mesh.screen[i1];
		cq[3] = scratchpad.mesh.screen[i2];
		cq[2] = scratchpad.mesh.screen[i3];

		if ((*(unsigned int *)&cq[0] & *(unsigned int *)&cq[1] & 0x80008000 &
			 *(unsigned int *)&cq[2] & *(unsigned int *)&cq[3]) != 0)
			continue;
		if (cq[0].vx >= 512 && cq[1].vx >= 512 && cq[2].vx >= 512 && cq[3].vx >= 512)
			continue;
		if (cq[0].vy >= 256 && cq[1].vy >= 256 && cq[2].vy >= 256 && cq[3].vy >= 256)
			continue;

		Mesh_ClipCorner(0, i0);
		Mesh_ClipCorner(1, i1);
		Mesh_ClipCorner(3, i2);
		Mesh_ClipCorner(2, i3);

		if (cq[0].vx < -128 || cq[1].vx < -128 || cq[2].vx < -128 || cq[3].vx < -128 ||
			cq[0].vx >= 641 || cq[1].vx >= 641 || cq[2].vx >= 641 || cq[3].vx >= 641)
		{
			DrawClippedMeshPoly(prim_link);
			continue;
		}

		prim = (POLY_FT4 *)current->primptr;
		setPolyFT4(prim);
		*(unsigned int *)&prim->r0 = scratchpad.plot.colours[0];
		*(unsigned int *)&prim->x0 = *(unsigned int *)&cq[0];
		*(unsigned int *)&prim->u0 = *(unsigned short *)scratchpad.mesh.clip_uv[0] | mesh_clut;
		*(unsigned int *)&prim->x1 = *(unsigned int *)&cq[1];
		*(unsigned int *)&prim->u1 = *(unsigned short *)scratchpad.mesh.clip_uv[1] | mesh_tpage;
		*(unsigned int *)&prim->x2 = *(unsigned int *)&cq[3];
		*(unsigned int *)&prim->u2 = *(unsigned short *)scratchpad.mesh.clip_uv[3];
		*(unsigned int *)&prim->x3 = *(unsigned int *)&cq[2];
		*(unsigned int *)&prim->u3 = *(unsigned short *)scratchpad.mesh.clip_uv[2];
		addPrim((OTTYPE *)prim_link, prim);
		current->primptr += sizeof(POLY_FT4);
	}
#endif
}

// NOTE: [A] helper: clamps x to [-250, 762].
static void Mesh_ClampX(DVECTOR *p)
{
	if (p->vx < -250)
		p->vx = -250;
	else if (p->vx >= 763)
		p->vx = 762;
}

// [0x28340] [D] [A]
// the 4 quads of the 4x1 mesh as POLY_F4s, when a depth is not 0 and a corner is on screen.
// NOTE: x of corners 1-3 (not 0) and y of all 4 are clamped in the mesh screen xy (as the
// original). prim_link is an OT entry.
// NOTE: [A] psx-pc: the POLY_F4 is a PD_AddPoly at the OT index of prim_link (MESH_LINK).
void DrawMeshF4(unsigned int colour, int num_quads, unsigned int *prim_link)
{
	DVECTOR *s = scratchpad.mesh.screen;
	short *depth = scratchpad.mesh.depth;
	unsigned int k;
	int i0, i1, i2, i3;
	int q;
	PD_VERT v[4];

	for (q = 0; q < num_quads; q++)
	{
		k = mesh_quad_indices_x1[q];
		i0 = k & 0x1F;
		i1 = (k >> 8) & 0x1F;
		i2 = (k >> 16) & 0x1F;
		i3 = (k >> 24) & 0x1F;

		if (depth[i0] == 0 && depth[i1] == 0 && depth[i2] == 0 && depth[i3] == 0)
			continue;
		if (s[i0].vx < 0 && s[i1].vx < 0 && s[i2].vx < 0 && s[i3].vx < 0)
			continue;
		if (s[i0].vx >= 513 && s[i1].vx >= 513 && s[i2].vx >= 513 && s[i3].vx >= 513)
			continue;
		if (s[i0].vy >= 241 && s[i1].vy >= 241 && s[i2].vy >= 241 && s[i3].vy >= 241)
			continue;

		Mesh_ClampX(&s[i1]);
		Mesh_ClampX(&s[i2]);
		Mesh_ClampX(&s[i3]);
		if (s[i0].vy >= 507)
			s[i0].vy = 506;
		if (s[i1].vy >= 507)
			s[i1].vy = 506;
		if (s[i2].vy >= 507)
			s[i2].vy = 506;
		if (s[i3].vy >= 507)
			s[i3].vy = 506;

		PD_SetVert(&v[0], *(unsigned int *)&s[i0], 0, colour);
		PD_SetVert(&v[1], *(unsigned int *)&s[i1], 0, colour);
		PD_SetVert(&v[2], *(unsigned int *)&s[i2], 0, colour);
		PD_SetVert(&v[3], *(unsigned int *)&s[i3], 0, colour);
		PD_AddPoly(MESH_LINK_OT(prim_link), 4, PD_CodeFlags(colour) & (PD_SEMITRANS | PD_SHADETEX), 0, 0, v);
	}
#if 0
	DVECTOR *s = scratchpad.mesh.screen;
	short *depth = scratchpad.mesh.depth;
	POLY_F4 *prim;
	unsigned int k;
	int i0, i1, i2, i3;
	int q;

	for (q = 0; q < num_quads; q++)
	{
		k = mesh_quad_indices_x1[q];
		i0 = k & 0x1F;
		i1 = (k >> 8) & 0x1F;
		i2 = (k >> 16) & 0x1F;
		i3 = (k >> 24) & 0x1F;

		if (depth[i0] == 0 && depth[i1] == 0 && depth[i2] == 0 && depth[i3] == 0)
			continue;
		if (s[i0].vx < 0 && s[i1].vx < 0 && s[i2].vx < 0 && s[i3].vx < 0)
			continue;
		if (s[i0].vx >= 513 && s[i1].vx >= 513 && s[i2].vx >= 513 && s[i3].vx >= 513)
			continue;
		if (s[i0].vy >= 241 && s[i1].vy >= 241 && s[i2].vy >= 241 && s[i3].vy >= 241)
			continue;

		Mesh_ClampX(&s[i1]);
		Mesh_ClampX(&s[i2]);
		Mesh_ClampX(&s[i3]);
		if (s[i0].vy >= 507)
			s[i0].vy = 506;
		if (s[i1].vy >= 507)
			s[i1].vy = 506;
		if (s[i2].vy >= 507)
			s[i2].vy = 506;
		if (s[i3].vy >= 507)
			s[i3].vy = 506;

		prim = (POLY_F4 *)current->primptr;
		setPolyF4(prim);
		*(unsigned int *)&prim->r0 = colour;
		*(unsigned int *)&prim->x0 = *(unsigned int *)&s[i0];
		*(unsigned int *)&prim->x1 = *(unsigned int *)&s[i1];
		*(unsigned int *)&prim->x2 = *(unsigned int *)&s[i2];
		*(unsigned int *)&prim->x3 = *(unsigned int *)&s[i3];
		addPrim((OTTYPE *)prim_link, prim);
		current->primptr += sizeof(POLY_F4);
	}
#endif
}

// [A]
// NOTE: [A] psx-pc: the 3D path of PlotBuildingModel: the poly's quad once, in place of its 4x4 /
// 4x1 mesh (MakeMesh* + DrawMeshFT4 / DrawMeshF4). The corners are the poly's vertex bytes 0, 1, 3,
// 2 in prim order with uv01 low / high, uv23 high / low (the mesh corners: points 0, 7, 2, 9 of the
// 4x1 mesh, 0, 7, 19, 22 of the 4x4). The culling of the mesh quads is kept for the whole quad: not
// drawn when the screen z of all 4 corners is 0, or all are off one side of the screen (FT4: left
// or top, x >= 512, y >= 256; F4: x < 0, x >= 513, y >= 241). The clipping at x -128 / 640 and the
// screen clamps of the meshes are dropped (the device clips). textured: FT4 (the texture of the
// poly word w0, the colour scratchpad colours[0] as DrawMeshFT4), else F4 in colour.
static void Tiles_DrawQuad3(int ot, int textured, unsigned int w0, unsigned int colour, SVECTOR *verts,
	unsigned int vi, unsigned int uva, unsigned int uvb, int extra)
{
	const int idx[4] = { vi & 0xFF, (vi >> 8) & 0xFF, vi >> 24, (vi >> 16) & 0xFF };
	const unsigned int uv[4] = { uva & 0xFFFF, uva >> 16, uvb >> 16, uvb & 0xFFFF };
	unsigned int xy[4];
	int sz[4];
	PD_VIEW p[4];
	PD_VERT v[4];
	unsigned short tpage = 0;
	unsigned short clut = 0;
	int flags;
	int set;
	int k;

	for (k = 0; k < 4; k++)
		xy[k] = PD_RotTransPersXYV(&verts[idx[k]], &sz[k], &p[k]);

	if (sz[0] == 0 && sz[1] == 0 && sz[2] == 0 && sz[3] == 0)
		return;

#define QX(k)	((short)xy[k])
#define QY(k)	((short)(xy[k] >> 16))
	if (textured)
	{
		if ((xy[0] & xy[1] & xy[2] & xy[3] & 0x80008000) != 0)
			return;
		if (QX(0) >= 512 && QX(1) >= 512 && QX(2) >= 512 && QX(3) >= 512)
			return;
		if (QY(0) >= 256 && QY(1) >= 256 && QY(2) >= 256 && QY(3) >= 256)
			return;

		set = (w0 >> 8) & 0x7F;
		mesh_clut = texture_cluts[0][set * 32 + ((w0 >> 16) & 0x7F)] << 16;
		mesh_tpage = texture_pages[set] << 16;
		clut = (unsigned short)(mesh_clut >> 16);
		tpage = (unsigned short)(mesh_tpage >> 16);
		colour = scratchpad.plot.colours[0];
		flags = PD_CodeFlags(colour | 0x2C000000);
	}
	else
	{
		if (QX(0) < 0 && QX(1) < 0 && QX(2) < 0 && QX(3) < 0)
			return;
		if (QX(0) >= 513 && QX(1) >= 513 && QX(2) >= 513 && QX(3) >= 513)
			return;
		if (QY(0) >= 241 && QY(1) >= 241 && QY(2) >= 241 && QY(3) >= 241)
			return;

		flags = PD_CodeFlags(colour) & (PD_SEMITRANS | PD_SHADETEX);
	}
#undef QX
#undef QY

	for (k = 0; k < 4; k++)
		PD_SetVert(&v[k], xy[k], uv[k], colour);

	PD_AddPoly3(ot, 4, flags | extra, tpage, clut, v, p);
}

// [0x287A4] [D] [A]
// near tiles: each poly as a subdivided mesh by its 3-bit mode (word 0x24 >> 2, the first poly
// mode 0): 0 FT4 4x4 (4x4Quad for shape_flags 0x42) to tiles_ot[0] for water/grass else [1],
// 1 FT4 4x4, 2 F4 4x1, 3 FT4 4x1, 4 back-face culled FT4 4x1, all to tiles_ot[2].
// NOTE: distance is not read. Poly words: 0 texture (mode 2: byte 1 bit 0 the colour), 1 the
// vertex indices, 2 uv01, 3 uv23 (kept from the previous poly for mode 2).
// NOTE: [A] psx-pc: nclip is PD_NormalClip. The 3D path: each poly is its quad once
// (Tiles_DrawQuad3) at the mode's OT entry with the mode's colour, not a 4x4 / 4x1 mesh; mode 4
// keeps its back-face test on the points of the 4x1 mesh (MakeMeshFT4x1 is still made for it).
// Modes 1-3 (tiles_ot[2], drawn over the ground) are PD_DECAL. The meshes (MakeMeshF4x1,
// MakeMeshFT4x4, MakeMeshFT4x4Quad, DrawMeshFT4, DrawMeshF4, DrawClippedMeshPoly) are not used.
// NOTE: [A] psx-pc: guess: the 4x4 mesh of mode 0 without shape_flags 0x42 is the parallelogram
// of vertices 0, 1, 3 (byte 2 not read, the steps rounded to >> 2); the quad uses vertex byte 2 as
// its fourth corner, as the far tiles (Tile1x1) draw the same poly.
void PlotBuildingModel(MODEL *model, int distance)
{
	unsigned char *poly = (unsigned char *)model->poly_block;
	SVECTOR *verts = (SVECTOR *)model->vertices;
	unsigned int modes = ((unsigned int *)(model + 1))[0] >> 2;
	unsigned int uva = 0;
	unsigned int uvb = 0;
	unsigned int colour;
	unsigned int vi;
	unsigned int *w;
	DVECTOR *s;
	int mode = 0;
	int visible;
	int nclip;
	int i;

	for (i = 0; i < model->num_polys; i++)
	{
		w = (unsigned int *)poly;

		if (mode == 2)
		{
			colour = scratchpad.plot.colours[1 + (poly[1] & 1)];
		}
		else
		{
			uva = w[2];
			uvb = w[3];
			colour = scratchpad.plot.colours[0];
		}
		vi = w[1];

		switch (mode)
		{
		case 0:
			if ((model->shape_flags & SHAPE_FLAG_WATER) || (model->flags2 & MODEL_FLAG_GRASS))
				Tiles_DrawQuad3(tiles_ot[0], 1, w[0], colour, verts, vi, uva, uvb, 0);
			else
				Tiles_DrawQuad3(tiles_ot[1], 1, w[0], colour, verts, vi, uva, uvb, 0);
			break;
		case 1:
			Tiles_DrawQuad3(tiles_ot[2], 1, w[0], colour, verts, vi, uva, uvb, PD_DECAL);
			break;
		case 2:
			Tiles_DrawQuad3(tiles_ot[2], 0, w[0], colour, verts, vi, uva, uvb, PD_DECAL);
			break;
		case 3:
			Tiles_DrawQuad3(tiles_ot[2], 1, w[0], colour, verts, vi, uva, uvb, PD_DECAL);
			break;
		case 4:
			MakeMeshFT4x1(vi, uva, uvb, verts);
			s = scratchpad.mesh.screen;
			visible = (unsigned int)(s[0].vx + 255) < 0x3FF;
			if ((unsigned int)(s[1].vx + 255) < 0x3FF)
				visible++;
			if ((unsigned int)(s[2].vx + 255) < 0x3FF)
				visible++;

			/* NOTE: when fewer than 2 of the first corners are near the screen, the facing is
			   taken from points 7, 9, 8 of the other row */
			if (visible < 2)
				nclip = PD_NormalClip(*(unsigned int *)&s[7], *(unsigned int *)&s[9], *(unsigned int *)&s[8]);
			else
				nclip = PD_NormalClip(*(unsigned int *)&s[0], *(unsigned int *)&s[1], *(unsigned int *)&s[2]);

			if (nclip >= 0)
				Tiles_DrawQuad3(tiles_ot[2], 1, w[0], colour, verts, vi, uva, uvb, 0);
			break;
		default:
			printf("error!! = %d\n", mode);
			break;
		}

		mode = modes & 7;
		modes >>= 3;
		poly += PolySizes[poly[0]];
	}
#if 0
	unsigned char *poly = (unsigned char *)model->poly_block;
	SVECTOR *verts = (SVECTOR *)model->vertices;
	unsigned int modes = ((unsigned int *)(model + 1))[0] >> 2;
	unsigned int uva = 0;
	unsigned int uvb = 0;
	unsigned int colour;
	unsigned int vi;
	unsigned int *w;
	DVECTOR *s;
	int mode = 0;
	int visible;
	int i;

	for (i = 0; i < model->num_polys; i++)
	{
		w = (unsigned int *)poly;

		if (mode == 2)
		{
			colour = scratchpad.plot.colours[1 + (poly[1] & 1)];
		}
		else
		{
			uva = w[2];
			uvb = w[3];
			colour = scratchpad.plot.colours[0];
		}
		vi = w[1];

		switch (mode)
		{
		case 0:
			if (model->shape_flags & 0x42)
				MakeMeshFT4x4Quad(vi, uva, uvb, verts);
			else
				MakeMeshFT4x4(vi, uva, uvb, verts);

			if ((model->shape_flags & SHAPE_FLAG_WATER) || (model->flags2 & MODEL_FLAG_GRASS))
				DrawMeshFT4(w[0], colour, 16, (unsigned int *)tiles_ot[0]);
			else
				DrawMeshFT4(w[0], colour, 16, (unsigned int *)tiles_ot[1]);
			break;
		case 1:
			MakeMeshFT4x4(vi, uva, uvb, verts);
			DrawMeshFT4(w[0], colour, 16, (unsigned int *)tiles_ot[2]);
			break;
		case 2:
			MakeMeshF4x1(vi, verts);
			DrawMeshF4(colour, 4, (unsigned int *)tiles_ot[2]);
			break;
		case 3:
			MakeMeshFT4x1(vi, uva, uvb, verts);
			DrawMeshFT4(w[0], colour, 4, (unsigned int *)tiles_ot[2]);
			break;
		case 4:
			MakeMeshFT4x1(vi, uva, uvb, verts);
			s = scratchpad.mesh.screen;
			visible = (unsigned int)(s[0].vx + 255) < 0x3FF;
			if ((unsigned int)(s[1].vx + 255) < 0x3FF)
				visible++;
			if ((unsigned int)(s[2].vx + 255) < 0x3FF)
				visible++;

			/* NOTE: when fewer than 2 of the first corners are near the screen, the facing is
			   taken from points 7, 9, 8 of the other row */
			if (visible < 2)
			{
				MTC2(*(unsigned int *)&s[7], 12);
				MTC2(*(unsigned int *)&s[9], 13);
				MTC2(*(unsigned int *)&s[8], 14);
			}
			else
			{
				MTC2(*(unsigned int *)&s[0], 12);
				MTC2(*(unsigned int *)&s[1], 13);
				MTC2(*(unsigned int *)&s[2], 14);
			}
			gte_nclip();
			if (MFC2_S(24) >= 0)
				DrawMeshFT4(w[0], colour, 4, (unsigned int *)tiles_ot[2]);
			break;
		default:
			printf("error!! = %d\n", mode);
			break;
		}

		mode = modes & 7;
		modes >>= 3;
		poly += PolySizes[poly[0]];
	}
#endif
}

// NOTE: [A] helper: point n of the clip quad moved along the edge by t (<< 12) to x.
static void Mesh_ClipAddPoint(int n, int t, int x, int dy, int du, int dv)
{
	MESH_CLIP_VERT *out = &mesh_clipped_verts[mesh_clip_count];

	out->x = x;
	out->y = scratchpad.mesh.clip_quad[n].vy + t * dy / 4096;
	out->u = scratchpad.mesh.clip_uv[n][0] + t * du / 4096;
	out->v = scratchpad.mesh.clip_uv[n][1] + t * dv / 4096;
	mesh_clip_count++;
}

// [0x28AF8] [D]
// one edge a-b of the clip quad against x -128 and 640: point a (moved onto the line when it is
// outside), and where the edge leaves when b is outside.
// NOTE: the uv length is computed with SquareRoot0 and not used (as the original).
void ClipMeshEdge(int index_a, int index_b)
{
	DVECTOR *a = &scratchpad.mesh.clip_quad[index_a];
	DVECTOR *b = &scratchpad.mesh.clip_quad[index_b];
	unsigned char *uva = scratchpad.mesh.clip_uv[index_a];
	unsigned char *uvb = scratchpad.mesh.clip_uv[index_b];
	int dx, len, d, t;
	short dy, du, dv;

	if ((a->vx < -128 && b->vx < -128) || (a->vx >= 641 && b->vx >= 641))
		return;

	dx = b->vx - a->vx;
	dy = b->vy - a->vy;
	len = ISquareRoot0(dx * dx + dy * dy);
	if (len == 0)
		return;

	du = uvb[0] - uva[0];
	dv = uvb[1] - uva[1];
	ISquareRoot0(du * du + dv * dv);

	if ((unsigned int)(a->vx + 128) > 768)
	{
		if (a->vx >= -128)
		{
			d = a->vx - 640;
			t = (d << 12) / len;
			Mesh_ClipAddPoint(index_a, t, 640, dy, du, dv);
		}
		else
		{
			d = -a->vx - 128;
			t = (d << 12) / len;
			Mesh_ClipAddPoint(index_a, t, -128, dy, du, dv);
		}
	}
	else
	{
		MESH_CLIP_VERT *out = &mesh_clipped_verts[mesh_clip_count];

		*(DVECTOR *)&out->x = *a;
		out->u = uva[0];
		out->v = uva[1];
		mesh_clip_count++;
	}

	if ((unsigned int)(b->vx + 128) > 768)
	{
		if (b->vx >= -128)
		{
			d = b->vx - 640;
			t = (d << 12) / len;
			Mesh_ClipAddPoint(index_b, -t, 640, dy, du, dv);
		}
		else
		{
			d = -b->vx - 128;
			t = (d << 12) / len;
			Mesh_ClipAddPoint(index_b, -t, -128, dy, du, dv);
		}
	}
}

// NOTE: [A] helper: the xy and uv words of clipped point n.
#define MESH_CV_XY(n)	(*(unsigned int *)&mesh_clipped_verts[n].x)
#define MESH_CV_UV(n)	(*(unsigned short *)&mesh_clipped_verts[n].u)

// NOTE: [A] helper: a POLY_FT3 of clipped points.
// NOTE: [A] psx-pc: a PD_AddPoly at the OT index of mesh_prim_link.
static void Mesh_AddClippedFT3(int i0, int i1, int i2)
{
	unsigned int colour = (scratchpad.plot.colours[0] & 0xFFFFFF) | 0x24000000;
	PD_VERT v[3];

	PD_SetVert(&v[0], MESH_CV_XY(i0), MESH_CV_UV(i0), colour);
	PD_SetVert(&v[1], MESH_CV_XY(i1), MESH_CV_UV(i1), colour);
	PD_SetVert(&v[2], MESH_CV_XY(i2), MESH_CV_UV(i2), colour);
	PD_AddPoly(MESH_LINK_OT(mesh_prim_link), 3, PD_CodeFlags(colour), (unsigned short)(mesh_tpage >> 16),
		(unsigned short)(mesh_clut >> 16), v);
#if 0
	POLY_FT3 *prim = (POLY_FT3 *)current->primptr;

	setPolyFT3(prim);
	*(unsigned int *)&prim->r0 = (scratchpad.plot.colours[0] & 0xFFFFFF) | 0x24000000;
	*(unsigned int *)&prim->x0 = MESH_CV_XY(i0);
	*(unsigned int *)&prim->u0 = MESH_CV_UV(i0) | mesh_clut;
	*(unsigned int *)&prim->x1 = MESH_CV_XY(i1);
	*(unsigned int *)&prim->u1 = MESH_CV_UV(i1) | mesh_tpage;
	*(unsigned int *)&prim->x2 = MESH_CV_XY(i2);
	*(unsigned int *)&prim->u2 = MESH_CV_UV(i2);
	addPrim((OTTYPE *)mesh_prim_link, prim);
	current->primptr += sizeof(POLY_FT3);
#endif
}

// NOTE: [A] helper: a POLY_FT4 of clipped points in prim order.
// NOTE: [A] psx-pc: a PD_AddPoly at the OT index of mesh_prim_link.
static void Mesh_AddClippedFT4(int i0, int i1, int i2, int i3)
{
	unsigned int colour = scratchpad.plot.colours[0];
	PD_VERT v[4];

	PD_SetVert(&v[0], MESH_CV_XY(i0), MESH_CV_UV(i0), colour);
	PD_SetVert(&v[1], MESH_CV_XY(i1), MESH_CV_UV(i1), colour);
	PD_SetVert(&v[2], MESH_CV_XY(i2), MESH_CV_UV(i2), colour);
	PD_SetVert(&v[3], MESH_CV_XY(i3), MESH_CV_UV(i3), colour);
	PD_AddPoly(MESH_LINK_OT(mesh_prim_link), 4, PD_CodeFlags(colour | 0x2C000000), (unsigned short)(mesh_tpage >> 16),
		(unsigned short)(mesh_clut >> 16), v);
#if 0
	POLY_FT4 *prim = (POLY_FT4 *)current->primptr;

	setPolyFT4(prim);
	*(unsigned int *)&prim->r0 = scratchpad.plot.colours[0];
	*(unsigned int *)&prim->x0 = MESH_CV_XY(i0);
	*(unsigned int *)&prim->u0 = MESH_CV_UV(i0) | mesh_clut;
	*(unsigned int *)&prim->x1 = MESH_CV_XY(i1);
	*(unsigned int *)&prim->u1 = MESH_CV_UV(i1) | mesh_tpage;
	*(unsigned int *)&prim->x2 = MESH_CV_XY(i2);
	*(unsigned int *)&prim->u2 = MESH_CV_UV(i2);
	*(unsigned int *)&prim->x3 = MESH_CV_XY(i3);
	*(unsigned int *)&prim->u3 = MESH_CV_UV(i3);
	addPrim((OTTYPE *)mesh_prim_link, prim);
	current->primptr += sizeof(POLY_FT4);
#endif
}

// [0x28FA4] [D]
// the clip quad clipped at x -128 and 640 by its 4 edges, then 3-6 points as POLY_FT3/FT4;
// other counts are dropped. NOTE: prim_link is an OT entry.
void DrawClippedMeshPoly(unsigned int *prim_link)
{
	mesh_prim_link = prim_link;
	mesh_clip_count = 0;
	ClipMeshEdge(0, 1);
	ClipMeshEdge(1, 2);
	ClipMeshEdge(2, 3);
	ClipMeshEdge(3, 0);

	switch (mesh_clip_count)
	{
	case 3:
		Mesh_AddClippedFT3(0, 1, 2);
		break;
	case 4:
		Mesh_AddClippedFT4(0, 1, 3, 2);
		break;
	case 5:
		Mesh_AddClippedFT3(0, 1, 4);
		Mesh_AddClippedFT4(1, 2, 4, 3);
		break;
	case 6:
		Mesh_AddClippedFT4(0, 1, 5, 2);
		Mesh_AddClippedFT4(5, 2, 4, 3);
		break;
	}
}

// [0x298b0] [D]
void ProcessSubDivisionLump(char *lump_ptr)
{
	SubDivisionArrays = lump_ptr;
}

// [0x298bc] [D]
void ProcessLowDetailTable(unsigned short *lump_ptr)
{
	int colour;
	int colour2;

	Low2HighDetailTable = lump_ptr;
	Low2LowerDetailTable = &lump_ptr[num_models_in_pack];

	if (GameLevel == 3)
	{
		LowDetailColour = 4539720;
		colour2 = 12867;
	}
	else
	{
		if (GameLevel == 1)
		{
			colour = 11580604;
			colour2 = 7317178;
		}
		else if (GameLevel == 5)
		{
			colour = 7632766;
			colour2 = 2712440;
		}
		else if (GameLevel == 6)
		{
			colour = 6648713;
			colour2 = 3160681;
		}
		else
		{
			colour = 15724527;
			colour2 = 6275295;
		}
		LowDetailColour = colour;
	}
	LowDetailColour2 = colour2;
}
