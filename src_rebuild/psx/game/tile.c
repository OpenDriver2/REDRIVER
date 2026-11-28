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

/* NOTE: the register-save slots used by the original sibling asm fragments. */
extern char *(*tileDrawFunc)(void);	/* 0x89490, saved $ra / dispatch handler */
extern int dword_89498, dword_8949C, dword_894A0, dword_894A4;
extern int dword_894A8, dword_894AC, dword_894B0, dword_894B4;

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
// NOTE: the original saves eight callee-saved registers and $ra into fixed
// slots for the sibling asm tile handlers; those stores have no C equivalent
// and are omitted. The visible behaviour is the DrawTile loop and the call
// through the saved handler pointer.
char *DrawTILES(CELL_OBJECT **list, int count, DB *db)
{
	char *primptr = db->primptr;
	unsigned int *ot = db->ot;

	while (count > 0)
	{
		--count;
		DrawTile(*list, primptr, ot);
		/* NOTE: Hex-Rays reads the advanced prim pointer from $v0 after
		   DrawTile (typed void in the IDB). */
		primptr = current->primptr;
		++list;
	}
	return tileDrawFunc();
}
