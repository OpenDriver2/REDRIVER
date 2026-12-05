// [A]
/* flat/savegame.c - [A] psx-pc: Save Game of the motel, as the PC's (game6.4g flat/savegame.c)
 *
 * Not an original file. The PSX motel saved to the memory card (MCARD.BIN, CallMemoryCard 4);
 * here the camera moves to the save position and the slots of SAVES\GAMEn.BIN are shown in the
 * room (saves.c), as the PC's DoMotelSavegame. */

#include "driver.h"
#include "../dr_types.h"
#include "../frontend/frontend.h"
#include "../saves.h"
#include "savegame.h"

// [A]
static void MotelSaveFrameStart(void)
{
	ReadInput();
	StartOfMotelFrame();
}

// [A]
// NOTE: [A] psx-pc: the PC DoMotelSavegame: once the camera got to the save position (DoMotelCamera
// 5, DoMotelSelect), the slots screen over the room; the progress saved is that of gSaveData.
int DoMotelSavegame(void)
{
	while (motel_camera_moving != 0)
	{
		ReadInput();
		StartOfMotelFrame();
		FadeTextToFadeColour();
		MotelEndFrame();
	}

	return Saves_SelectSaveSlot(SAVE_KIND_GAME, NULL, 0, MotelSaveFrameStart, MotelEndFrame);
}
