#include "driver.h"
/* IDA folder: GAME\CARS.C, addresses 0x3A45C-0x52808.
   Driver 1 PSX - car model construction, drawing, wheels, lighting and cosmetics.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

// [0x52620] [D]
// NOTE: car_cosmetics[0] is the player's car (gPlayerCarModelType), 1-3 the level's other models
// (entries 5-7 of the level's block of 8).
void InitCarCosmetics(void)
{
	int base;

	switch (GameLevel)
	{
	case 1: base = 8; break;
	case 2: base = 16; break;
	case 3: base = 24; break;
	case 5: base = 32; break;
	case 7: base = 40; break;
	default: base = 0; break;
	}

	car_cosmetics[0] = player_car_cosmetics[gPlayerCarModelType + base];
	car_cosmetics[1] = player_car_cosmetics[base + 5];
	car_cosmetics[2] = player_car_cosmetics[base + 6];
	car_cosmetics[3] = player_car_cosmetics[base + 7];
	UpdateWheelPoints();
}

/* The rest of the folder, not checked against the IDB yet: these come from stubs.c. The
   marks keep their IDB prototypes in the header. */
// [0x3A45C] plotNewCarModel
// [0x3A698] DrawCar
// [0x3B168] DrawCarObject
// [0x3B208] DrawCarWheels
// [0x3B748] DrawWheelObject
// [0x3B994] PlayerCarFX
// [0x3BA7C] ComputeCarLightingLevels
// [0x3BBF8] buildNewCars
// [0x3BDC8] buildNewCarFromModel
// [0x3C6CC] MangleWheelModels
// [0x3DF94] plotCarPolyFT3
// [0x3E244] plotCarPolyFT4
// [0x3EAE0] ResetPlayerDenting
// [0x3ED58] ResetHubcaps
