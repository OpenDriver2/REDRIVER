#include "driver.h"
/* IDA folder: GAME\GENERAL.C, addresses 0x22700-0x22818.
   Driver 1 PSX - model name lookup at level start.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* Data in address order. */
MODEL *gFastWheelModelPtr;				/* 0x970AC */
MODEL *gPed1HeadModelPtr;				/* 0x970B0 */
MODEL *gPed2HeadModelPtr;				/* 0x970B4 */
MODEL *gPed3HeadModelPtr;				/* 0x970B8 */
MODEL *gPed4HeadModelPtr;				/* 0x970BC */
MODEL *gCleanWheelModelPtr;				/* 0x970C0 */
MODEL *gDamWheelModelPtr;				/* 0x970C4 */
MODEL *gBoxModelPtr;					/* 0x970C8 */
MODEL *gHubcapModelPtr;					/* 0x970CC */
MODEL *gRotorPtr;						/* 0x97120 */

// [0x22700] [D]
int InitModelNames(void)
{
	if ( gInMotel == 1 )
		return 1;

	gHubcapModelPtr = FindModelPtrWithName("HUBCAP1");
	gCleanWheelModelPtr = FindModelPtrWithName("CLEANWHEEL");
	gFastWheelModelPtr = FindModelPtrWithName("FASTWHEEL");
	gDamWheelModelPtr = FindModelPtrWithName("DAMWHEEL");
	gPed1HeadModelPtr = FindModelPtrWithName("PEDHEAD1");
	gPed2HeadModelPtr = FindModelPtrWithName("PEDHEAD2");
	gPed3HeadModelPtr = FindModelPtrWithName("PEDHEAD3");
	gPed4HeadModelPtr = FindModelPtrWithName("PEDHEAD4");
	gBoxModelPtr = FindModelPtrWithName("CRATE");
	gRotorPtr = FindModelPtrWithName("ROTOR");
	modelpointers[800] = FindModelPtrWithName("BASE1");
	modelpointers[801] = FindModelPtrWithName("BASE2");
	modelpointers[802] = FindModelPtrWithName("BASE3");
	modelpointers[803] = FindModelPtrWithName("BASE4");
	return MangleWheelModels();
}
