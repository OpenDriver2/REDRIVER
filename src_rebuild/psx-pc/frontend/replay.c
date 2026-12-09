#include "driver.h"
/* Driver 1 PSX - Car Chases / film replay screen.
   IDA folder: FRONTEND\REPLAY.C, addresses 0x1C8D08-0x1C9048 (data 0x1C0930-0x1CEF30).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"
#include "../saves.h"		/* [A] psx-pc: the saves of the PC */
#include "loadslot.h"

/* NOTE: IDA's jump table at 0x1C0990 is compiler-generated and is not rebuilt. */

/* Forward declarations for the menu callbacks in this file. */
static void replay__chase_selfunc(int flag);
static void replay__chase_unselfunc(int flag);
static int replay__chase_choosefunc(void);

/* 0x1CEE68: title, Load Film Replays, Play Chase 1..4, terminator. */
static FE_TEXT replay_textitems[7] =
{
	{  40, 150, 0, 0, 0, 0, NULL,    { 255, 255, 255, 255 } },
	{ 320, 190, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 228, 0, 2, 0, 0, NULL,     { 255, 255, 255, 255 } },
	{ 320, 266, 0, 2, 0, 0, NULL,     { 255, 255, 255, 255 } },
	{ 320, 304, 0, 2, 0, 0, NULL,     { 255, 255, 255, 255 } },
	{ 320, 342, 0, 2, 0, 0, NULL,     { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL,            { 255, 255, 255, 255 } },
};

/* 0x1CEED8: all five items share the chase handlers. */
static FE_BUTTON replay_menufunc[5] =
{
	{ replay__chase_selfunc, replay__chase_unselfunc, replay__chase_choosefunc, 0, 0, 4, 1 },
	{ replay__chase_selfunc, replay__chase_unselfunc, replay__chase_choosefunc, 0, 0, 0, 2 },
	{ replay__chase_selfunc, replay__chase_unselfunc, replay__chase_choosefunc, 0, 0, 1, 3 },
	{ replay__chase_selfunc, replay__chase_unselfunc, replay__chase_choosefunc, 0, 0, 2, 4 },
	{ replay__chase_selfunc, replay__chase_unselfunc, replay__chase_choosefunc, 0, 0, 3, 0 },
};

/* 0x1CEF28 and 0x1CEF2C. */
int replay_selection;
int replay_prev_selection = -1;

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupReplay(void)
{
	replay_textitems[0].text = gLanguageStrings[GTXT_CarChasesTitle];
	replay_textitems[1].text = gLanguageStrings[GTXT_LoadFilmReplays];
	replay_textitems[2].text = gLanguageStrings[GTXT_PlayChase1];
	replay_textitems[3].text = gLanguageStrings[GTXT_PlayChase2];
	replay_textitems[4].text = gLanguageStrings[GTXT_PlayChase3];
	replay_textitems[5].text = gLanguageStrings[GTXT_PlayChase4];
}

// [0x1C8D08] [D]
// NOTE: frontend (pc): runs the Car Chases menu.
int SelectReplay(void)
{
	int ret;

	replay_selection = 0;
	FESetMenu(replay_menufunc, 5, 0);
	SetupReplay();
	FEOpenCloseScreen(0, replay_textitems, 1);
	for ( ;; )
	{
		ReadInput();
		replay_prev_selection = replay_selection;
		ret = HandleMenu(replay_menufunc, &replay_selection);
		if ( ret != 0 )
			break;
		DrawFrontend();
		DrawMenu(replay_textitems);
		EndFrame();
	}
	if ( ret == -1 )
		return 0;
	return ret;
}

// [0x1C8DC8] [D]
// NOTE: frontend menu handler, name in the PC scheme; item not in Driver PC or shared by several items.
static void replay__chase_selfunc(int flag)
{
	replay_textitems[replay_selection + 1].font = 1;
}

// [0x1C8DF0] [D]
// NOTE: frontend menu handler; see above for the name.
static void replay__chase_unselfunc(int flag)
{
	if ( replay_prev_selection != -1 )
		replay_textitems[replay_prev_selection + 1].font = 0;
}

// [0x1C8E20] [D]
// NOTE: frontend menu handler; see above for the name. The four identical chase
// cases 1..4 are merged; each sets mission number = selection and GameType 7,
// and after the game reselects that item with the case constant (not a reread
// of replay_selection).
static int replay__chase_choosefunc(void)
{
	int chase;

	FEOpenCloseScreen(0, replay_textitems, 0);
	switch ( replay_selection )
	{
		case 0:
			LoadReplayFromMemCard();
			return 1;
		case 1:
		case 2:
		case 3:
		case 4:
			chase = replay_selection;
			gCurrentMissionNumber = chase;
			GameType = GT_DEMO;
			GameStart();
			FESetMenu(replay_menufunc, 5, chase);
			break;
		default:
			return 1;
	}
	return 1;
}

// [0x1C8F54] [D] [A]
// NOTE: frontend (guess): loads a replay from the memory card (MCARD overlay entry mode 1)
// and starts it; from replay__chase_choosefunc.
// NOTE: [A] psx-pc: no memory card: the 8 named slots of SAVES\REPLAYn.BIN (saves.c) as a menu
// (FE_SelectLoadSlot), as the PC's Load Replay; the replay chosen goes into replay_buffer
// (gCardLoadOk 1, as CallMemoryCard set it).
int LoadReplayFromMemCard(void)
{
	int slot;

	gCardLoadOk = 0;
	slot = FE_SelectLoadSlot(SAVE_KIND_REPLAY, gLanguageStrings[GTXT_LoadReplay]);

	if ( slot >= 0 && Saves_LoadReplay(slot, replay_buffer, REPLAY_SAVE_SIZE) )
	{
		gCardLoadOk = 1;
		gKeepReplayCameras = 1;
		quick_replay = 0;
		return 1;
	}

	return 0;
#if 0 // the PSX code
	SetupMemCardScreen(0);
	LoadFont2("frontend\\font3.bnk", "DRFONT3", 1, -2);
	ClearOTagR(MPBuff[0].ot, 4224);
	ClearOTagR(MPBuff[1].ot, 4224);
	UnprepareXA();
	CallMemoryCard(1, replay_buffer, 0x3E00u);
	SetDispMask(0);
	if ( gCardLoadOk != 0 )
	{
		SetDispMask(0);
		gKeepReplayCameras = 1;
		quick_replay = 0;
		return 1;
	}
	SetFEDrawMode();
	LoadFrontendScreens();
	ClearOTagR(MPBuff[0].ot, 4224);
	ClearOTagR(MPBuff[1].ot, 4224);
	SetDispMask(1);
	return 0;
#endif
}
