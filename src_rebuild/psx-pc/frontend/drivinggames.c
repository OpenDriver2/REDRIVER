#include "driver.h"
/* Driver 1 PSX - Driving Games menu.
   IDA folder: FRONTEND\DRIVINGGAMES.C, addresses 0x1C03C0-0x1C5278 (data 0x1C03C0-0x1CE200).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

/* Menu strings (0x1C03C0..0x1C0426), in address order. */

/* Forward declarations for the menu callbacks in this file. */
static void drivinggames__pursuit_selfunc(int flag);
static void drivinggames__pursuit_unselfunc(int flag);
static int drivinggames__pursuit_choosefunc(void);
static void drivinggames__getaway_selfunc(int flag);
static void drivinggames__getaway_unselfunc(int flag);
static int drivinggames__getaway_choosefunc(void);
static void drivinggames__checkpoint_selfunc(int flag);
static void drivinggames__checkpoint_unselfunc(int flag);
static int drivinggames__checkpoint_choosefunc(void);
static void drivinggames__trail_selfunc(int flag);
static void drivinggames__trail_unselfunc(int flag);
static int drivinggames__trail_choosefunc(void);
static void drivinggames__survival_selfunc(int flag);
static void drivinggames__survival_unselfunc(int flag);
static int drivinggames__survival_choosefunc(void);
static void drivinggames__dirttrack_selfunc(int flag);
static void drivinggames__dirttrack_unselfunc(int flag);
static int drivinggames__dirttrack_choosefunc(void);
static void drivinggames__carnage_selfunc(int flag);
static void drivinggames__carnage_unselfunc(int flag);
static int drivinggames__carnage_choosefunc(void);

#define DRIVINGGAMES_MENU_COUNT	7	/* [A] psx-pc: 6 in the original */

/* 0x1CE120: title, Pursuit, Getaway, Cross Town Checkpoint, Trail Blazer,
   Survival, Dirt Track, terminator.
   NOTE: [A] psx-pc: Carnage and the rows of the PC menu, 30 lines apart (34 in the original). */
static FE_TEXT drivinggames_textitems[9] =
{
	{  40, 150, 0, 0, 0, 0, NULL,  { 255, 255, 255, 255 } },
	{ 320, 190, 0, 2, 0, 0, NULL,         { 255, 255, 255, 255 } },
	{ 320, 220, 0, 2, 0, 0, NULL,         { 255, 255, 255, 255 } },
	{ 320, 250, 0, 2, 0, 0, NULL,  { 255, 255, 255, 255 } },
	{ 320, 280, 0, 2, 0, 0, NULL,     { 255, 255, 255, 255 } },
	{ 320, 310, 0, 2, 0, 0, NULL,      { 255, 255, 255, 255 } },
	{ 320, 340, 0, 2, 0, 0, NULL,       { 255, 255, 255, 255 } },
	{ 320, 370, 0, 2, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [A] */
	{  -1,  -1, 0, 0, 0, 0, NULL,             { 255, 255, 255, 255 } },
};

/* 0x1CE1A0. NOTE: [A] psx-pc: Carnage, the last item as on the PC */
static FE_BUTTON drivinggames_menufunc[DRIVINGGAMES_MENU_COUNT] =
{
	{ drivinggames__pursuit_selfunc,   drivinggames__pursuit_unselfunc,   drivinggames__pursuit_choosefunc,   0, 0, 6, 1 },
	{ drivinggames__getaway_selfunc,   drivinggames__getaway_unselfunc,   drivinggames__getaway_choosefunc,   1, 1, 0, 2 },
	{ drivinggames__checkpoint_selfunc,drivinggames__checkpoint_unselfunc,drivinggames__checkpoint_choosefunc,2, 2, 1, 3 },
	{ drivinggames__trail_selfunc,     drivinggames__trail_unselfunc,     drivinggames__trail_choosefunc,     3, 3, 2, 4 },
	{ drivinggames__survival_selfunc,  drivinggames__survival_unselfunc,  drivinggames__survival_choosefunc,  4, 4, 3, 5 },
	{ drivinggames__dirttrack_selfunc, drivinggames__dirttrack_unselfunc, drivinggames__dirttrack_choosefunc, 5, 5, 4, 6 },
	{ drivinggames__carnage_selfunc,   drivinggames__carnage_unselfunc,   drivinggames__carnage_choosefunc,   6, 6, 5, 0 },
};

/* 0x1CE200: also read by SelectRace and the race/mode choosefuncs. */
int drivinggames_selection;

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupDrivingGames(void)
{
	drivinggames_textitems[0].text = gLanguageStrings[GTXT_ChooseYourRaceTypeTitle];
	drivinggames_textitems[1].text = gLanguageStrings[GTXT_Pursuit];
	drivinggames_textitems[2].text = gLanguageStrings[GTXT_Getaway];
	drivinggames_textitems[3].text = gLanguageStrings[GTXT_CrossTownCheckpoint];
	drivinggames_textitems[4].text = gLanguageStrings[GTXT_TrailBlazer];
	drivinggames_textitems[5].text = gLanguageStrings[GTXT_Survival];
	drivinggames_textitems[6].text = gLanguageStrings[GTXT_DirtTrack];
	drivinggames_textitems[7].text = gLanguageStrings[GTXT_Carnage];
}

// [0x1C4D04] [D]
// NOTE: frontend (pc): runs the Driving Games menu.
int SelectDrivingGames(void)
{
	int ret;

	drivinggames_selection = 0;
	FESetMenu(drivinggames_menufunc, DRIVINGGAMES_MENU_COUNT, 0);
	SetupDrivingGames();
	FEOpenCloseScreen(0, drivinggames_textitems, 1);
	for ( ;; )
	{
		ReadInput();
		ret = HandleMenu(drivinggames_menufunc, &drivinggames_selection);
		if ( ret != 0 )
			break;
		DrawFrontend();
		DrawMenu(drivinggames_textitems);
		EndFrame();
	}
	if ( ret == -1 )
		return 0;
	return ret;
}

// [0x1C4DB0] [D]
// NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order.
static void drivinggames__pursuit_selfunc(int flag)
{
	drivinggames_textitems[1].font = 1;
}

// [0x1C4DC0] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__pursuit_unselfunc(int flag)
{
	drivinggames_textitems[1].font = 0;
}

// [0x1C4DCC] [D]
// NOTE: frontend menu handler; name from Driver PC.
static int drivinggames__pursuit_choosefunc(void)
{
	FEOpenCloseScreen(0, 0, 0);
	gCityMenuTitle = 0;
	gFrontendScreen = 6;
	SelectRace();
	gFrontendScreen = 6;
	drivinggames_selection = 0;
	FESetMenu(drivinggames_menufunc, DRIVINGGAMES_MENU_COUNT, 0);
	FEOpenCloseScreen(0, drivinggames_textitems, 1);
	return 0;
}

// [0x1C4E54] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__getaway_selfunc(int flag)
{
	drivinggames_textitems[2].font = 1;
}

// [0x1C4E64] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__getaway_unselfunc(int flag)
{
	drivinggames_textitems[2].font = 0;
}

// [0x1C4E70] [D]
// NOTE: frontend menu handler; name from Driver PC.
static int drivinggames__getaway_choosefunc(void)
{
	FEOpenCloseScreen(0, 0, 0);
	gCityMenuTitle = 0;
	gFrontendScreen = 6;
	SelectRace();
	gFrontendScreen = 6;
	drivinggames_selection = 1;
	FESetMenu(drivinggames_menufunc, DRIVINGGAMES_MENU_COUNT, 1);
	FEOpenCloseScreen(0, drivinggames_textitems, 1);
	return 0;
}

// [0x1C4EFC] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__checkpoint_selfunc(int flag)
{
	drivinggames_textitems[3].font = 1;
}

// [0x1C4F0C] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__checkpoint_unselfunc(int flag)
{
	drivinggames_textitems[3].font = 0;
}

// [0x1C4F18] [D]
// NOTE: frontend menu handler; name from Driver PC.
static int drivinggames__checkpoint_choosefunc(void)
{
	FEOpenCloseScreen(0, 0, 0);
	gCityMenuTitle = 0;
	gFrontendScreen = 6;
	SelectRace();
	gFrontendScreen = 6;
	drivinggames_selection = 2;
	FESetMenu(drivinggames_menufunc, DRIVINGGAMES_MENU_COUNT, 2);
	FEOpenCloseScreen(0, drivinggames_textitems, 1);
	return 0;
}

// [0x1C4FA4] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__trail_selfunc(int flag)
{
	drivinggames_textitems[4].font = 1;
}

// [0x1C4FB4] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__trail_unselfunc(int flag)
{
	drivinggames_textitems[4].font = 0;
}

// [0x1C4FC0] [D]
// NOTE: frontend menu handler; name from Driver PC.
static int drivinggames__trail_choosefunc(void)
{
	FEOpenCloseScreen(0, 0, 0);
	gCityMenuTitle = 0;
	gFrontendScreen = 6;
	SelectRace();
	gFrontendScreen = 6;
	drivinggames_selection = 3;
	FESetMenu(drivinggames_menufunc, DRIVINGGAMES_MENU_COUNT, 3);
	FEOpenCloseScreen(0, drivinggames_textitems, 1);
	return 0;
}

// [0x1C504C] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__survival_selfunc(int flag)
{
	drivinggames_textitems[5].font = 1;
}

// [0x1C505C] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__survival_unselfunc(int flag)
{
	drivinggames_textitems[5].font = 0;
}

// [0x1C5068] [D]
// NOTE: frontend menu handler; name from Driver PC. The four city mission
// numbers are set only for levels 0, 1, 3 and 5 (other levels keep the old one).
static int drivinggames__survival_choosefunc(void)
{
	int mission;
	int difficulty;

	FEOpenCloseScreen(0, 0, 0);
	gFrontendScreen = 2;
	gCityMenuTitle = 3;
	GameType = GT_SURVIVAL;
	if ( SelectCity() != 0 )
	{
		mission = gCurrentMissionNumber;
		if ( GameLevel == 1 )
			mission = 101;
		else if ( GameLevel >= 2 )
		{
			if ( GameLevel == 3 )
				mission = 102;
			else if ( GameLevel == 5 )
				mission = 103;
		}
		else if ( GameLevel == 0 )
		{
			mission = 100;
		}
		gCurrentMissionNumber = mission;
		GameType = GT_SURVIVAL;
		difficulty = gDifficulty;
		gDifficulty = 2;
		StartGameFromFrontend(gCurrentMissionNumber - 100);
		gDifficulty = difficulty;
	}
	gFrontendScreen = 6;
	drivinggames_selection = 4;
	FESetMenu(drivinggames_menufunc, DRIVINGGAMES_MENU_COUNT, 4);
	FEOpenCloseScreen(0, drivinggames_textitems, 1);
	return 0;
}

// [0x1C51B8] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__dirttrack_selfunc(int flag)
{
	drivinggames_textitems[6].font = 1;
}

// [0x1C51C8] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void drivinggames__dirttrack_unselfunc(int flag)
{
	drivinggames_textitems[6].font = 0;
}

// [0x1C51D4] [D]
// NOTE: frontend menu handler; name from Driver PC.
static int drivinggames__dirttrack_choosefunc(void)
{
	FEOpenCloseScreen(0, 0, 0);
	gFrontendScreen = 6;
	gCityMenuTitle = 3;
	SelectDirtTrackMode();
	gFrontendScreen = 6;
	drivinggames_selection = 5;
	FESetMenu(drivinggames_menufunc, DRIVINGGAMES_MENU_COUNT, 5);
	FEOpenCloseScreen(0, drivinggames_textitems, 1);
	return 0;
}

// [A]
static void drivinggames__carnage_selfunc(int flag)
{
	drivinggames_textitems[7].font = 1;
}

// [A]
static void drivinggames__carnage_unselfunc(int flag)
{
	drivinggames_textitems[7].font = 0;
}

// [A]
// NOTE: [A] psx-pc: the Carnage game of the PC, as drivinggames__survival_choosefunc.
static int drivinggames__carnage_choosefunc(void)
{
	int index;

	FEOpenCloseScreen(0, 0, 0);
	gFrontendScreen = 2;
	gCityMenuTitle = 4;
	GameType = GT_CARNAGE;
	if ( SelectCity() != 0 )
	{
		for ( index = NUM_CARNAGE_MISSIONS - 1; index > 0; index-- )
		{
			if ( GetCarnageLevel(CARNAGE_MISSION + index) == GameLevel )
				break;
		}
		gCurrentMissionNumber = CARNAGE_MISSION + index;
		GameType = GT_CARNAGE;
		StartGameFromFrontend(index);
	}
	gFrontendScreen = 6;
	drivinggames_selection = 6;
	FESetMenu(drivinggames_menufunc, DRIVINGGAMES_MENU_COUNT, 6);
	FEOpenCloseScreen(0, drivinggames_textitems, 1);
	return 0;
}
