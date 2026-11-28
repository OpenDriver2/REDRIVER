#include "driver.h"
/* Driver 1 PSX - frontend Options menu.
   IDA folder: FRONTEND\OPTIONS.C, functions 0x1C3530-0x1C35C4,
   data 0x1C0260-0x1CDF8C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"

/* Other-file symbols. */

/* Menu callbacks live in SOUNDOPTIONS.C, GAMEPLAY.C, CONTROLLER.C and MAIN.C. */
extern void options__audio_selfunc(int flag);
extern void options__audio_unselfunc(int flag);
extern int options__audio_choosefunc(void);
extern void options__gameplay_selfunc(int flag);
extern void options__gameplay_unselfunc(int flag);
extern int options__gameplay_choosefunc(void);
extern void options__control_selfunc(int flag);
extern void options__control_unselfunc(int flag);
extern int options__control_choosefunc(void);
extern void options__centerscreen_selfunc(int flag);
extern void options__centerscreen_unselfunc(int flag);
extern int options__centerscreen_choosefunc(void);

/* Menu labels (0x1C0260..0x1C029C), in address order. *
   NOTE: these strings are also pointed at by the CONTROLLER.C dump because
   options_textitems references them; they are defined here, next to that table. */

/* 0x1CDEE8: NOTE: invented name (IDA "options.textitems"). Options title,
   Sound, Gameplay, View Controls, Center Screen, terminator. */
FE_TEXT options_textitems[6] =
{
	{  40, 150, 0, 0, 0, 0, "Options:",      { 255, 255, 255, 255 } },
	{ 200, 200, 0, 0, 0, 0, "Sound",        { 255, 255, 255, 255 } },
	{ 200, 240, 0, 0, 0, 0, "Gameplay",     { 255, 255, 255, 255 } },
	{ 200, 280, 0, 0, 0, 0, "View Controls", { 255, 255, 255, 255 } },
	{ 200, 320, 0, 0, 0, 0, "Center Screen", { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },
};

/* 0x1CDF48: NOTE: invented name (IDA "options.menufunc"). SelectOptions
   passes 2 to FESetMenu, so only the first two items get their highlight reset. */
static FE_BUTTON options_menufunc[4] =
{
	{ options__audio_selfunc,        options__audio_unselfunc,        options__audio_choosefunc,        0, 0, 3, 1 },
	{ options__gameplay_selfunc,     options__gameplay_unselfunc,     options__gameplay_choosefunc,     1, 1, 0, 2 },
	{ options__control_selfunc,      options__control_unselfunc,      options__control_choosefunc,      2, 2, 1, 3 },
	{ options__centerscreen_selfunc, options__centerscreen_unselfunc, options__centerscreen_choosefunc, 3, 3, 2, 0 },
};

/* 0x1CDF88: NOTE: invented name (IDA "options.selection"). */
static int options_selection = 0;

/* [0x1C3530] [D] */
int SelectOptions(void)
{
	int ret;

	options_selection = 0;
	FESetMenu(options_menufunc, 2, 0);
	FEOpenCloseScreen(0, options_textitems, 1);
	for (;;)
	{
		ReadInput();
		ret = HandleMenu(options_menufunc, &options_selection);
		if (ret != 0)
			break;
		DrawFrontend();
		DrawMenu(options_textitems);
		EndFrame();
	}
	FEOpenCloseScreen(0, options_textitems, 0);
	return ret;
}
