#include "driver.h"
/* Driver 1 PSX - frontend gameplay options.
   IDA folder: FRONTEND\GAMEPLAY.C.
   Functions: 0x1C3668-0x1C3698 (options callback), 0x1C6438-0x1C6748
   (Gameplay menu); data: 0x1C0628-0x1C0691 (strings),
   0x1CE7A8-0x1CE8A0 (menu tables), 0x1D2E28-0x1D2E34 (saved values).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"

/* Menu strings (0x1C0628..0x1C0691), in address order.
   NOTE: unk_1C0628 is four zero bytes (empty string). */
static char gameplay_empty_text[4] = "";	/* 0x1C0628 */

/* 0x1CE7A8: terminator-only FE_POLY list (PC gameplay.c polyitems[1]). */
static FE_POLY gameplay_polyitems[1] =
{
	{ 0, 0, gameplay_empty_text, 4, 0, 0, { 0, 0, 0, 0 }, 0 },
};

/* 0x1CE7BC: title, label/value pairs, Accept row, terminator.
   IDA gameplay_*_font / *_value_text are fields of these rows. */
static FE_TEXT gameplay_textitems[9] =
{
	{  40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  60, 200, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 580, 200, 0, 1, 0, 0, gameplay_empty_text, { 255, 255, 255, 255 } },
	{  60, 225, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 580, 225, 0, 1, 0, 0, gameplay_empty_text, { 255, 255, 255, 255 } },
	{  60, 250, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 580, 250, 0, 1, 0, 0, gameplay_empty_text, { 255, 255, 255, 255 } },
	{ 320, 305, 2, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

/* Forward declarations for the handlers in the menu table. */
static void gameplay__accept_selfunc(int flag);
static void gameplay__accept_unselfunc(int flag);
static int gameplay__accept_choosefunc(void);
static void gameplay__difficulty_selfunc(int flag);
static void gameplay__difficulty_unselfunc(int flag);
static int gameplay__difficulty_choosefunc(void);
static void gameplay__autobrake_selfunc(int flag);
static void gameplay__autobrake_unselfunc(int flag);
static int gameplay__autobrake_choosefunc(void);
static void gameplay__vibration_selfunc(int flag);
static void gameplay__vibration_unselfunc(int flag);
static int gameplay__vibration_choosefunc(void);

/* 0x1CE84C: difficulty, auto handbrake, vibration, Accept. */
static FE_BUTTON gameplay_menufunc[4] =
{
	{ gameplay__difficulty_selfunc, gameplay__difficulty_unselfunc, gameplay__difficulty_choosefunc, 0, 0, 3, 1 },
	{ gameplay__autobrake_selfunc, gameplay__autobrake_unselfunc, gameplay__autobrake_choosefunc, 1, 1, 0, 2 },
	{ gameplay__vibration_selfunc, gameplay__vibration_unselfunc, gameplay__vibration_choosefunc, 2, 2, 1, 3 },
	{ gameplay__accept_selfunc, gameplay__accept_unselfunc, gameplay__accept_choosefunc, 3, 3, 2, 0 },
};

/* 0x1CE88C / 0x1CE890 / 0x1CE898: HandleMenu index and value strings. */
static int gameplay_selection = 0;
static int gameplay_onoff_texts[2] = { GTXT_Off, GTXT_On };
static int gameplay_difficulty_texts[3] = { GTXT_Easy, GTXT_Medium, GTXT_Hard };

/* 0x1D2E28..0x1D2E30: values restored when the menu is cancelled. */
static int gameplay_saved_difficulty = 0;
static int gameplay_saved_training = 0;
static int gameplay_saved_vibration = 0;


/* [0x1C3668] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
void options__gameplay_selfunc(int flag)
{
	options_textitems[2].font = 1;
}

/* [0x1C3678] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
void options__gameplay_unselfunc(int flag)
{
	options_textitems[2].font = 0;
}

/* [0x1C3684] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
int options__gameplay_choosefunc(void)
{
	int result;

	FEOpenCloseScreen(0, options_textitems, 0);
	result = SelectGameplayOptions();
	FEOpenCloseScreen(0, options_textitems, 1);
	return result;
}

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupGameplayOptions(void)
{
	gameplay_textitems[0].text = gLanguageStrings[GTXT_GameplayTitle];
	gameplay_textitems[1].text = gLanguageStrings[GTXT_CopDifficulty];
	gameplay_textitems[3].text = gLanguageStrings[GTXT_AutoHandbrake];
	gameplay_textitems[5].text = gLanguageStrings[GTXT_Vibration];
	gameplay_textitems[7].text = gLanguageStrings[GTXT_AcceptChanges];
}

/* [0x1C6438] [D]
   NOTE: frontend (pc): runs the Gameplay menu (gDifficulty). */
int SelectGameplayOptions(void)
{
	int result;

	gameplay_saved_difficulty = gDifficulty;
	gameplay_saved_training = gTrainingMode;
	gameplay_saved_vibration = gVibration;
	SetOptionsGameplay();
	gameplay_selection = 0;
	FESetMenu(gameplay_menufunc, 4, 0);
	SetupGameplayOptions();
	FEOpenCloseScreen(gameplay_polyitems, gameplay_textitems, 1);
	for ( ;; )
	{
		ReadInput();
		result = HandleMenu(gameplay_menufunc, &gameplay_selection);
		if (result != 0)
			break;
		DrawFrontend();
		DrawMenu(gameplay_textitems);
		EndFrame();
	}
	if (result == -1)
	{
		gDifficulty = gameplay_saved_difficulty;
		gTrainingMode = gameplay_saved_training;
		gVibration = gameplay_saved_vibration;
	}
	return 0;
}

/* [0x1C6554] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void gameplay__accept_selfunc(int flag)
{
	gameplay_textitems[7].font = 3;
}

/* [0x1C6564] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void gameplay__accept_unselfunc(int flag)
{
	gameplay_textitems[7].font = 2;
}

/* [0x1C6574] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static int gameplay__accept_choosefunc(void)
{
	return 1;
}

/* [0x1C657C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void gameplay__difficulty_selfunc(int flag)
{
	gameplay_textitems[1].font = 3;
	gameplay_textitems[2].font = 3;
}

/* [0x1C6594] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void gameplay__difficulty_unselfunc(int flag)
{
	gameplay_textitems[1].font = 2;
	gameplay_textitems[2].font = 2;
}

/* [0x1C65AC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int gameplay__difficulty_choosefunc(void)
{
	if (++gDifficulty == 3)
		gDifficulty = 0;
	SetOptionsGameplay();
	return 0;
}

/* [0x1C65E8] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void gameplay__autobrake_selfunc(int flag)
{
	gameplay_textitems[3].font = 3;
	gameplay_textitems[4].font = 3;
}

/* [0x1C6600] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void gameplay__autobrake_unselfunc(int flag)
{
	gameplay_textitems[3].font = 2;
	gameplay_textitems[4].font = 2;
}

/* [0x1C6618] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int gameplay__autobrake_choosefunc(void)
{
	gTrainingMode ^= 1;
	SetOptionsGameplay();
	return 0;
}

/* [0x1C6644] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void gameplay__vibration_selfunc(int flag)
{
	gameplay_textitems[5].font = 3;
	gameplay_textitems[6].font = 3;
}

/* [0x1C665C] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void gameplay__vibration_unselfunc(int flag)
{
	gameplay_textitems[5].font = 2;
	gameplay_textitems[6].font = 2;
}

/* [0x1C6674] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static int gameplay__vibration_choosefunc(void)
{
	if ((Pads[0].type & 4) != 0)
	{
		gVibration ^= 1;
		SetOptionsGameplay();
	}
	return 0;
}

/* [0x1C66B4] [D]
   NOTE: frontend (guess): fills the Gameplay menu value labels (difficulty,
   auto handbrake, vibration). Hex-Rays returned a char * built from an
   unrelated rcossin_tbl address; no caller uses the value, so the function
   is void here. */
void SetOptionsGameplay(void)
{
	gameplay_textitems[2].text = gLanguageStrings[gameplay_difficulty_texts[gDifficulty]];
	gameplay_textitems[4].text = gLanguageStrings[gameplay_onoff_texts[gTrainingMode]];
	if ((Pads[0].type & 4) != 0)
		gameplay_textitems[6].text = gLanguageStrings[gameplay_onoff_texts[gVibration]];
	else
	{
		gVibration = 0;
		gameplay_textitems[6].text = gLanguageStrings[gameplay_onoff_texts[0]];
	}
}
