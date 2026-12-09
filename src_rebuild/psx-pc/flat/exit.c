#include "driver.h"
/* Driver 1 PSX - motel exit ("Are You Sure?") menu.
   IDA folder: FLAT/EXIT.C, addresses 0x1CAF70-0x1CB10C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"


/* Data at 0x1CF208..0x1CF280, in address order. */
// NOTE: [A] psx-pc: the places of the PC on 640 x 480: the title at the left, YES above NO in the middle
// (the PSX on 512 x 240: the title centred at 80, YES and NO side by side at x 196 and 280, y 100)
FE_TEXT areyousure_textitems[4] =
{
	{ 40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 200, 0, 1, 0, 0, NULL,      { 255, 255, 255, 255 } },
	{ 320, 230, 0, 1, 0, 0, NULL,       { 255, 255, 255, 255 } },
	{ -1, -1, 0, 0, 0, 0, NULL,         { 255, 255, 255, 255 } },
};

// NOTE: [A] psx-pc: up / down change the item too, as YES is above NO (the PSX: only left / right)
FE_BUTTON areyousure_buttons[2] =
{
	{ areyousure__yes_selfunc, areyousure__yes_unselfunc, areyousure__yes_choosefunc, 1, 1, 1, 1 },
	{ areyousure__no_selfunc, areyousure__no_unselfunc, areyousure__no_choosefunc, 0, 0, 0, 0 },
};

int areyousure_selected = 0;
/* 0x1CF270 / 0x1CF274 are never read. */
static int areyousure_unused_1CF270 = 1;
static int areyousure_unused_1CF274 = 2;
int areyousure_answer = -1;
int areyousure_done = 0;

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupMotelExit(void)
{
	areyousure_textitems[0].text = gLanguageStrings[GTXT_AreYouSure];
	areyousure_textitems[1].text = gLanguageStrings[GTXT_ExitYes];
	areyousure_textitems[2].text = gLanguageStrings[GTXT_ExitNo];
}

// [0x1CAF70] [D] [A]
// NOTE: [A] psx-pc: the frames end with MotelEndFrame (DrawSync, SwapDrawBuffers).
int DoMotelExit(void)
{
	areyousure_selected = 1;
	SetupMotelExit();
	areyousure_textitems[1].color.r = 255;
	areyousure_textitems[1].color.g = 255;
	areyousure_textitems[1].color.b = 255;
	areyousure_textitems[2].color.r = 255;
	areyousure_textitems[2].color.g = 0;
	areyousure_textitems[2].color.b = 0;
	areyousure_done = 0;
	on_slider = 0;
	do
	{
		ReadInput();
		areyousure_selected = MotelMenuKeyControl(areyousure_buttons, areyousure_selected);
		if ( areyousure_selected == -1 )
			areyousure_done = 1;
		StartOfMotelFrame();
		FadeTextToFadeColour();
		DrawMotelMenu(areyousure_textitems);
		MotelEndFrame();
	}
	while ( areyousure_done == 0 );
	return areyousure_answer;
#if 0 // the PSX code
	areyousure_selected = 1;
	areyousure_textitems[1].color.r = 255;
	areyousure_textitems[1].color.g = 255;
	areyousure_textitems[1].color.b = 255;
	areyousure_textitems[2].color.r = 255;
	areyousure_textitems[2].color.g = 0;
	areyousure_textitems[2].color.b = 0;
	areyousure_done = 0;
	on_slider = 0;
	do
	{
		ReadInput();
		areyousure_selected = MotelMenuKeyControl(areyousure_buttons, areyousure_selected);
		if ( areyousure_selected == -1 )
			areyousure_done = 1;
		StartOfMotelFrame();
		FadeTextToFadeColour();
		DrawMotelMenu(areyousure_textitems);
		DrawSync(0);
		SwapDrawBuffers();
	}
	while ( areyousure_done == 0 );
	return areyousure_answer;
#endif
}

// [0x1CB054] [D]
// NOTE: menu callbacks are named after the PC menu scheme (item._kind) and are
// non-static because FLAT/FRONTEND.C's generic handler invokes them.
void areyousure__yes_selfunc(int flag)
{
	areyousure_textitems[1].color.r = 255;
	areyousure_textitems[1].color.g = 0;
	areyousure_textitems[1].color.b = 0;
}

// [0x1CB070] [D]
void areyousure__yes_unselfunc(int flag)
{
	areyousure_textitems[1].color.r = 255;
	areyousure_textitems[1].color.g = 255;
	areyousure_textitems[1].color.b = 255;
}

// [0x1CB08C] [D]
int areyousure__yes_choosefunc(void)
{
	areyousure_done = 1;
	areyousure_answer = 1;
	return -1;
}

// [0x1CB0A8] [D]
void areyousure__no_selfunc(int flag)
{
	areyousure_textitems[2].color.r = 255;
	areyousure_textitems[2].color.g = 0;
	areyousure_textitems[2].color.b = 0;
}

// [0x1CB0C4] [D]
void areyousure__no_unselfunc(int flag)
{
	areyousure_textitems[2].color.r = 255;
	areyousure_textitems[2].color.g = 255;
	areyousure_textitems[2].color.b = 255;
}

// [0x1CB0E0] [D]
int areyousure__no_choosefunc(void)
{
	areyousure_done = 1;
	areyousure_answer = -1;
	return -1;
}
