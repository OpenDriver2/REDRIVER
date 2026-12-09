#include "driver.h"
/* Driver 1 PSX - New Game / Load Saved Game screen.
   IDA folder: FRONTEND\NEWGAME.C, addresses 0x1C6DE0-0x1C70BC (data 0x1C06F0-0x1CEA38).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"
#include "../saves.h"		/* [A] psx-pc: the saves of the PC */
#include "loadslot.h"

/* Forward declarations for the menu callbacks in this file. */
static void newgame__newgame_selfunc(int flag);
static void newgame__newgame_unselfunc(int flag);
static int newgame__newgame_choosefunc(void);
static void newgame__loadgame_selfunc(int flag);
static void newgame__loadgame_unselfunc(int flag);
static int newgame__loadgame_choosefunc(void);

/* 0x1CE9E8: New Game, Load Saved Game, terminator. */
static FE_TEXT newgame_textitems[3] =
{
	{ 320, 200, 0, 2, 0, 0, NULL,        { 255, 255, 255, 255 } },
	{ 320, 240, 0, 2, 0, 0, NULL,  { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL,            { 255, 255, 255, 255 } },
};

/* 0x1CEA18: New Game, Load Saved Game. */
static FE_BUTTON newgame_menufunc[2] =
{
	{ newgame__newgame_selfunc,  newgame__newgame_unselfunc,  newgame__newgame_choosefunc,  0, 0, 1, 1 },
	{ newgame__loadgame_selfunc, newgame__loadgame_unselfunc, newgame__loadgame_choosefunc, 1, 1, 0, 0 },
};

/* 0x1CEA38. */
int newgame_selection;

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupNewGame(void)
{
	newgame_textitems[0].text = gLanguageStrings[GTXT_NewGame];
	newgame_textitems[1].text = gLanguageStrings[GTXT_LoadSavedGame];
}

// [0x1C6DE0] [D]
// NOTE: frontend (pc): runs the New Game / Load menu.
int SelectNewGame(void)
{
	int ret;

	newgame_selection = 0;
	FESetMenu(newgame_menufunc, 2, 0);
	SetupNewGame();
	FEOpenCloseScreen(0, newgame_textitems, 1);
	for ( ;; )
	{
		ReadInput();
		ret = HandleMenu(newgame_menufunc, &newgame_selection);
		if ( ret != 0 )
			break;
		DrawFrontend();
		DrawMenu(newgame_textitems);
		EndFrame();
	}
	FEOpenCloseScreen(0, newgame_textitems, 0);
	return ret;
}

// [0x1C6EA4] [D]
// NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order.
static void newgame__newgame_selfunc(int flag)
{
	newgame_textitems[0].font = 1;
	GameType = GT_NEWGAME;
}

// [0x1C6EBC] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void newgame__newgame_unselfunc(int flag)
{
	newgame_textitems[0].font = 0;
}

// [0x1C6EC8] [D] [A]
// NOTE: frontend menu handler; name from Driver PC.
// NOTE: [A] psx-pc: DrawSync, VSync and SetDispMask are left out (EndFrame waits for the vertical blank).
static int newgame__newgame_choosefunc(void)
{
	EndFrame();
	GameType = GT_NEWGAME;
	FEOpenCloseScreen(0, newgame_textitems, 0);
	GameStart();
	return 1;
#if 0 // the PSX code
	DrawSync(0);
	VSync(0);
	EndFrame();
	GameType = GT_NEWGAME;
	FEOpenCloseScreen(0, newgame_textitems, 0);
	SetDispMask(0);
	GameStart();
	return 1;
#endif
}

// [0x1C6F24] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void newgame__loadgame_selfunc(int flag)
{
	newgame_textitems[1].font = 1;
}

// [0x1C6F34] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void newgame__loadgame_unselfunc(int flag)
{
	newgame_textitems[1].font = 0;
}

// [0x1C6F40] [D] [A]
// NOTE: frontend menu handler; name from Driver PC.
// NOTE: [A] psx-pc: no memory card: the 8 named slots of SAVES\GAMEn.BIN (saves.c) as a menu
// (FE_SelectLoadSlot), as the PC's Load Game; the save chosen goes into gCardBuffer
// (gCardLoadOk 1) and the game starts as after the card. Back, the menu opens again.
static int newgame__loadgame_choosefunc(void)
{
	int slot;

	FEOpenCloseScreen(0, newgame_textitems, 0);
	gCardLoadOk = 0;
	slot = FE_SelectLoadSlot(SAVE_KIND_GAME, gLanguageStrings[GTXT_LoadSavedGame]);

	if ( slot >= 0 && Saves_LoadGame(slot, &gCardBuffer) )
		gCardLoadOk = 1;

	FESetMenu(newgame_menufunc, 2, newgame_selection);

	if ( gCardLoadOk != 0 )
	{
		if ( gCardBuffer.numCitiesOpen == -1 )
			gCardLoadOk = 0;
		EndFrame();
		GameType = GT_NEWGAME;
		GameStart();
		return 1;
	}

	FEOpenCloseScreen(0, newgame_textitems, 1);
	return 0;
#if 0 // the PSX code
	int mask;

	FEOpenCloseScreen(0, newgame_textitems, 0);
	SetupMemCardScreen(0);
	LoadFont2("frontend\\font3.bnk", "DRFONT3", 1, -2);
	UnprepareXA();
	CallMemoryCard(0, &gCardBuffer, 0x1E00u);
	SetDispMask(0);
	if ( gCardLoadOk != 0 )
	{
		mask = 0;
	}
	else
	{
		SetFEDrawMode();
		LoadFrontendScreens();
		InitFrontendSound();
		ClearOTagR(MPBuff[0].ot, 4224);
		ClearOTagR(MPBuff[1].ot, 4224);
		mask = 1;
	}
	SetDispMask(mask);
	FESetMenu(newgame_menufunc, 2, newgame_selection);
	if ( gCardLoadOk != 0 )
	{
		if ( gCardBuffer.numCitiesOpen == -1 )
			gCardLoadOk = 0;
		DrawSync(0);
		VSync(0);
		EndFrame();
		GameType = GT_NEWGAME;
		FEOpenCloseScreen(0, newgame_textitems, 0);
		SetDispMask(0);
		GameStart();
		return 1;
	}
	FEOpenCloseScreen(0, newgame_textitems, 1);
	return 0;
#endif
}
