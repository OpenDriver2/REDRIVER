/* tile.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_TILE_H
#define DR_GAME_TILE_H

extern int LowDetailColour;                                                     /* 0x97138 */
extern unsigned short *Low2HighDetailTable;                                     /* 0x9713C */
extern unsigned short *Low2LowerDetailTable;                                    /* 0x97140 */
extern char *SubDivisionArrays;                                                 /* 0x9714C */
extern int LowDetailColour2;                                                    /* 0x97150 */

void ProcessSubDivisionLump(char *lump_ptr);                                    /* 0x298B0 */
void ProcessLowDetailTable(unsigned short *lump_ptr);                           /* 0x298BC */
char *DrawTILES(CELL_OBJECT **list, int count, DB *db);                         /* 0x30ED0 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
