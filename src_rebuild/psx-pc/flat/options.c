#include "driver.h"
/* Driver 1 PSX - the motel Options menu. psx-pc: the menus themselves are in moteloptions.c.
   IDA folder: FLAT/OPTIONS.C, addresses 0x1CB0FC-0x1CDC44.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"
#include "moteloptions.h"	/* [A] psx-pc: the PC options menus */

// [0x1CD5A8] [D] [A]
// NOTE: frontend (pc): PC DoMotelOptions - motel Options menu (Music Volume,
// Sfx Volume, Auto Handbrake, Vibration, Accept).
// NOTE: [A] psx-pc: the options menu of the PC motel (SelectMotelOptions, moteloptions.c) in place of the
// PSX one, between the same camera moves. As on the PC there is no Accept: the changes stay.
int DoMotelOptions(void)
{
	DoMotelCamera(8);
	SelectMotelOptions();
	motel_saved_music_volume = gMusicVolume;
	SetTextColour(0, 0, 0);
	SetFade(255, 255, 255, 64);
	DoMotelCamera(3);
	return -1;
}
