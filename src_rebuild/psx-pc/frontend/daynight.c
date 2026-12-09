#include "driver.h"
/* Driver 1 PSX - day/night selection screen.
   IDA folder: FRONTEND\DAYNIGHT.C, addresses 0x1C03B4-0x1C4AE4 (data 0x1C03B4-0x1D2DC0).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"


/* Menu strings (0x1C03B4..0x1C03C1), in address order; "Choose your city:"
   belongs to the cityselect chunk in takearide.c. */


/* 0x1CE0CC: Day, Night, terminator. */
static FE_TEXT daynight_textitems[3] =
{
	{ 320, 240, 0, 2, 0, 0, NULL,   { 255, 255, 255, 255 } },
	{ 320, 300, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL,   { 255, 255, 255, 255 } },
};

/* 0x1CE0FC: both items share the three handlers; a zero dword follows at
   0x1CE11C (no explicit terminator). */
static FE_BUTTON daynight_menufunc[2] =
{
	{ daynight__daynight_selfunc, daynight__daynight_unselfunc, daynight__daynight_choosefunc, 0, 0, 1, 1 },
	{ daynight__daynight_selfunc, daynight__daynight_unselfunc, daynight__daynight_choosefunc, 1, 1, 0, 0 },
};

/* 0x1D2DB8 and 0x1D2DC0 (bss). */
int daynight_prev_selection;
int daynight_selection;

// [0x1C4A2C] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX menu table;
// item not in Driver PC or shared by several items.
void daynight__daynight_selfunc(int flag)
{
	daynight_textitems[daynight_selection].font = 1;
}

// [0x1C4A50] [D]
// NOTE: frontend menu handler; see above for the name.
void daynight__daynight_unselfunc(int flag)
{
	if ( daynight_prev_selection != -1 )
		daynight_textitems[daynight_prev_selection].font = 0;
}

// [0x1C4A7C] [D] [A]
// NOTE: frontend menu handler; see above for the name.
// NOTE: [A] psx-pc: DrawSync, VSync and SetDispMask are left out (EndFrame waits for the vertical blank).
int daynight__daynight_choosefunc(void)
{
	EndFrame();
	FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
	gCurrentMissionNumber += daynight_selection;
	return daynight_selection + 1;
#if 0 // the PSX code
	EndFrame();
	DrawSync(0);
	VSync(0);
	FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
	SetDispMask(0);
	gCurrentMissionNumber += daynight_selection;
	return daynight_selection + 1;
#endif
}

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupDayNight(void)
{
	daynight_textitems[0].text = gLanguageStrings[GTXT_Day];
	daynight_textitems[1].text = gLanguageStrings[GTXT_Night];
}

// [0x1C4AE4] [D]
// NOTE: frontend (pc): runs the day/night menu (table 0x1CE0FC).
int SelectDayNight(void)
{
	int ret;

	daynight_selection = 0;
	FESetMenu(daynight_menufunc, 2, 0);
	gFrontendScreen = 6;
	SetupDayNight();
	FEOpenCloseScreen(0, daynight_textitems, 1);
	daynight_prev_selection = -1;
	for ( ;; )
	{
		ReadInput();
		daynight_prev_selection = daynight_selection;
		ret = HandleMenu(daynight_menufunc, &daynight_selection);
		if ( ret != 0 )
			break;
		DrawFrontend();
		DrawMenu(daynight_textitems);
		EndFrame();
	}
	gFrontendScreen = 2;
	if ( ret == -1 )
		return 0;
	return ret;
}
