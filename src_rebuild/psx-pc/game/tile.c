#include "driver.h"
/* IDA folder: GAME\TILE.C, addresses 0x2686C-0x298BC.
   Driver 1 PSX - the road and ground tiles (DrawTILES and its Tiles_* / PlotBuildingModel
   draws) and the subdivision/LOD lump setup. psx-pc: the lump setup only.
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


/* [A] psx-pc: the drawing of the road and ground tiles (DrawTILES, Tile1x1, TileNxN,
   TilesPolyMode0-5, Tiles_*, PlotBuildingModel and the mesh functions MakeMesh*, DrawMesh*,
   ClipMeshEdge, DrawClippedMeshPoly, 0x2686C-0x29448) is not here: the PC drawing draws the tiles
   (Engine/3dfx/object.c, polydraw.c DrawTilePoly) from the same model data. The PSX code is in
   src_rebuild/psx/game/tile.c. */

// [0x298b0] [D]
// NOTE: psx-pc: the 3x3 grids of the tiles are not drawn (object.c DrawTileModel)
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
