#include "driver.h"
/* Driver 1 PSX - controller screen and Centre Screen adjustment.
   IDA folder: FRONTEND\CONTROLLER.C, functions 0x1C36DC-0x1C3FB0,
   data 0x1C0260-0x1CDFB4 (menu labels belong to OPTIONS.C).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"
#include "pcoptions.h"	/* [A] psx-pc: the PC Controls and Detail screens */

/* [A] psx-pc: SelectController (0x1C37BC, the pad picture) and SelectCenterScreen (0x1C3988) are left
   out: the PC Controls and Detail screens (pcoptions.c) are in their place. The PSX code is in
   psx/frontend/controller.c. */

/* [0x1C36DC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
void options__control_selfunc(int flag)
{
	options_textitems[3].font = 1;
}

/* [0x1C36EC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
void options__control_unselfunc(int flag)
{
	options_textitems[3].font = 0;
}

/* [0x1C36F8] [D] [A]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
// NOTE: [A] psx-pc: the PC Controls screen (frontend/pcoptions.c) in place of the PSX pad picture.
int options__control_choosefunc(void)
{
	FEOpenCloseScreen(0, options_textitems, 0);
	SelectPCControls();
	FEOpenCloseScreen(0, options_textitems, 1);
	return 0;
}
