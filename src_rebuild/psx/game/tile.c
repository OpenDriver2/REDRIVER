#include "driver.h"
/* IDA folder: GAME\TILE.C, addresses 0x298B0-0x31048.
   Driver 1 PSX - subdivision/LOD lump setup and the tile drawing entry point.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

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

// [0x30ed0] [D]
// NOTE: the original saves $ra and s0-s7 in a fixed area (0x89494, IDB "tileDrawFunc") because
// the DrawTile fragments use every register; the final "jr $ra" returns DrawTile's last
// primptr. The list holds at least one object (the loop tests after the call).
char *DrawTILES(CELL_OBJECT **list, int count, DB *db)
{
	char *primptr = db->primptr;
	OTTYPE *ot = db->ot;

	do
		primptr = DrawTile(*list++, primptr, ot);
	while (--count > 0);

	return primptr;
}
