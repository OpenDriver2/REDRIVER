#include "driver.h"
/* Driver 1 PSX - Dirt Track Practice / Time Trial menu.
   IDA folder: FRONTEND\DIRTTRACK.C, function 0x1C5968-0x1C5A30.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   NOTE: the timetrial strings, textitems/menufunc tables and the two
   selection globals (IDA 0x1C0508-0x1D2DCC) are owned by
   FRONTEND/SELRACE.C in this tree; they are declared extern below so both
   files use the same tables and the highlight is restored after a race. */

#include <stddef.h>
#include "frontend.h"

/* Other-file symbols. */
extern FE_TEXT timetrial_textitems[3];
extern FE_BUTTON timetrial_menufunc[2];
extern int timetrial_prev_selection;
extern int timetrial_selection;


/* [0x1C5968] [D] */
int SelectDirtTrackMode(void)
{
	int ret;
	int result;

	timetrial_selection = 0;
	FESetMenu(timetrial_menufunc, 2, 0);
	FEOpenCloseScreen(0, timetrial_textitems, 1);
	for (;;)
	{
		ReadInput();
		timetrial_prev_selection = timetrial_selection;
		ret = HandleMenu(timetrial_menufunc, &timetrial_selection);
		if (ret != 0)
			break;
		DrawFrontend();
		DrawMenu(timetrial_textitems);
		EndFrame();
	}
	result = ret;
	if (ret == -1)
	{
		gPracticeMode = 0;
		return 0;
	}
	return result;
}
