#include "driver.h"
/* Driver 1 PSX - Driving Games menu.
   IDA folder: FRONTEND\DRIVINGGAMES.C, addresses 0x1C03C0-0x1C5278 (data 0x1C03C0-0x1CE200).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"

/* Externs owned by other files (IDA has no @file marks on the PSX database). */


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

/* 0x1CE120: title, Pursuit, Getaway, Cross Town Checkpoint, Trail Blazer,
   Survival, Dirt Track, terminator. */
static FE_TEXT drivinggames_textitems[8] =
{
	{  40, 150, 0, 0, 0, 0, "Choose Your Race Type:",  { 255, 255, 255, 255 } },
	{ 320, 190, 0, 2, 0, 0, "Pursuit",         { 255, 255, 255, 255 } },
	{ 320, 224, 0, 2, 0, 0, "Getaway",         { 255, 255, 255, 255 } },
	{ 320, 258, 0, 2, 0, 0, "Cross Town Checkpoint",  { 255, 255, 255, 255 } },
	{ 320, 292, 0, 2, 0, 0, "Trail Blazer",     { 255, 255, 255, 255 } },
	{ 320, 326, 0, 2, 0, 0, "Survival",      { 255, 255, 255, 255 } },
	{ 320, 360, 0, 2, 0, 0, "Dirt Track",       { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL,             { 255, 255, 255, 255 } },
};

/* 0x1CE1A0. */
static FE_BUTTON drivinggames_menufunc[6] =
{
	{ drivinggames__pursuit_selfunc,   drivinggames__pursuit_unselfunc,   drivinggames__pursuit_choosefunc,   0, 0, 5, 1 },
	{ drivinggames__getaway_selfunc,   drivinggames__getaway_unselfunc,   drivinggames__getaway_choosefunc,   1, 1, 0, 2 },
	{ drivinggames__checkpoint_selfunc,drivinggames__checkpoint_unselfunc,drivinggames__checkpoint_choosefunc,2, 2, 1, 3 },
	{ drivinggames__trail_selfunc,     drivinggames__trail_unselfunc,     drivinggames__trail_choosefunc,     3, 3, 2, 4 },
	{ drivinggames__survival_selfunc,  drivinggames__survival_unselfunc,  drivinggames__survival_choosefunc,  4, 4, 3, 5 },
	{ drivinggames__dirttrack_selfunc, drivinggames__dirttrack_unselfunc, drivinggames__dirttrack_choosefunc, 5, 5, 4, 0 },
};

/* 0x1CE200: also read by SelectRace and the race/mode choosefuncs. */
int drivinggames_selection;

// [0x1C4D04] [D]
// NOTE: frontend (pc): runs the Driving Games menu.
int SelectDrivingGames(void)
{
	int ret;

	drivinggames_selection = 0;
	FESetMenu(drivinggames_menufunc, 6, 0);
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
	FESetMenu(drivinggames_menufunc, 6, 0);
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
	FESetMenu(drivinggames_menufunc, 6, 1);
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
	FESetMenu(drivinggames_menufunc, 6, 2);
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
	FESetMenu(drivinggames_menufunc, 6, 3);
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
	FESetMenu(drivinggames_menufunc, 6, 4);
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
	FESetMenu(drivinggames_menufunc, 6, 5);
	FEOpenCloseScreen(0, drivinggames_textitems, 1);
	return 0;
}
