#include "driver.h"
/* IDA folder: GAME\ENVIRO.C, addresses 0x4C1C8-0x4C29C.
   Driver 1 PSX - initialization of the car shine/transparency lookup tables.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* Data in address order. */
/* NOTE: 0x8A900..0x8A90C (zero) are never read; placed here as the words before
   gPlayerCar0ShinyFaces (guess, they may belong to camera.c after camera_position). */
static int enviro_unused_8A900 = 0;		/* 0x8A900 */
static int enviro_unused_8A904 = 0;		/* 0x8A904 */
static int enviro_unused_8A908 = 0;		/* 0x8A908 */
static int enviro_unused_8A90C = 0;		/* 0x8A90C */

/* the shine of the player car faces: shine byte, face numbers, -2 then a new shine byte, -1 ends */
short gPlayerCar0ShinyFaces[38] =
{
	23, 0, 1, 2, 3, 20, 21, 22, 23, 36, 37, 38, 39, 48, 49, 50, 51, 64, 65, 66, 67, 70, 71, 74, 75,
	104, 105, 116, 117, 118, 119, 120, 121, 166, 176, 188, 192, -1,
};										/* 0x8A910 */

/* NOTE: 0x8A95C..0x8A968 (8000, 11025, 16000, 22500, sample rates) are never read; placed here
   as the words after gPlayerCar0ShinyFaces (guess, they may belong to sound/gamesnd.c before
   LevelSFXLumps). */
static int enviro_unused_8A95C = 8000;	/* 0x8A95C */
static int enviro_unused_8A960 = 11025;	/* 0x8A960 */
static int enviro_unused_8A964 = 16000;	/* 0x8A964 */
static int enviro_unused_8A968 = 22500;	/* 0x8A968 */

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
