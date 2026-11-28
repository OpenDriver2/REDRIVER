#include "driver.h"
/* IDA folder: GAME\ENVIRO.C, addresses 0x4C1C8.
   Driver 1 PSX - initialization of the car shine/transparency lookup tables.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: gPlayerCar0ShinyFaces has no data item in the IDB folder dump; its type
   (short, -1 terminator, -2 escape) is taken from the assembly lhu/sra accesses. */

/* Global state owned by GAME\ENVIRO.C, in address order. */
int ShinyTextureNum;					/* 0x974B8 */
unsigned char Car0_ShinyTable[256];		/* 0xBC7AC */
unsigned char VeryShinyTable[256];		/* 0xBC8AC */

// [0x4c1c8] [D]
void Init_Reflection_Mapping(void)
{
	int i;
	int face;
	unsigned char shine;
	short *cursor;

	for (i = 255; i >= 0; --i)
		VeryShinyTable[i] = 48;

	ShinyTextureNum = 0;
	memset(Car0_ShinyTable, 14, sizeof(Car0_ShinyTable));

	shine = (unsigned char)gPlayerCar0ShinyFaces[0];
	cursor = &gPlayerCar0ShinyFaces[2];
	for (face = gPlayerCar0ShinyFaces[1]; face != -1; face = *cursor++)
	{
		if (face == -2)
			shine = (unsigned char)*cursor++;
		else
			Car0_ShinyTable[face] = shine;
	}
}
