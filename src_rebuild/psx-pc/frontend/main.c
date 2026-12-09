#include "driver.h"
/* Driver 1 PSX - frontend main menu.
   IDA folder: FRONTEND\MAIN.C, addresses 0x1C0000-0x1C3768.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"
#include "pcoptions.h"	/* [A] psx-pc: the PC Controls and Detail screens */
#include "shell.h"		/* [A] psx-pc: CloseGame */

static int frame_count = 0;		// IDB main._frame_count (0x1CFDB0)


/* Menu strings (0x1C0000..0x1C00DC), in address order. */
static char empty_text[] = "";			/* IDA: unk_1C005C */

/* 0x1CDC84: PC frontend/main.c textitems role (PSX has 3 entries, the last
   x = -1 ends the list). */
static FE_TEXT textitems[3] =
{
	{ 320, 395, 1, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 395, 1, 2, 0, 0, NULL,        { 255, 255, 255, 255 } },
	{ -1,  -1,  0, 0, 0, 0, NULL,        { 255, 255, 255, 255 } },
};

/* 0x1CDCB4: main menu item titles ("", High Scores, Undercover, Car Chases,
   Training, Driving Games, Cheats, Take A Ride, Options). */
static int itemnames[9] =
{
	GTXT_None, GTXT_HighScores, GTXT_Undercover, GTXT_CarChases, GTXT_Training,
	GTXT_DrivingGames, GTXT_Cheats, GTXT_TakeARide, GTXT_Options,
};

/* 0x1CDCD8: icons and BKGRND1A..D background parts; flags 4 ends the list. */
FE_POLY polyitems[13] =		/* used by femain.c */
{
	{ 223, 140, empty_text,  0, 192, 142, {   0,   0,   0, 255 },  9 },
	{  72, 107, "FLAGICO1",   0, 128, 192, { 255, 255, 255, 255 },  8 },
	{ 107,  69, "TANRICO1",   1, 208, 192, { 255, 255, 255, 255 },  7 },
	{ 183, 132, "RUSHICO1",   0,  92,  92, { 255, 255, 255, 255 },  6 },
	{ 201, 189, "CONEICO1",   0,  92,  96, { 255, 255, 255, 255 },  5 },
	{ 155, 260, "TYREICO1",   0, 256, 192, { 255, 255, 255, 255 },  4 },
	{ 152, 218, "PCARICO1",   0, 192, 136, { 255, 255, 255, 255 },  3 },
	{  54, 193, "MCARICO1",   0, 256, 224, { 255, 255, 255, 255 },  2 },
	{   0,  48, "BKGRND1A",   0, 256, 256, { 255, 255, 255, 255 }, 11 },
	{ 256,  48, "BKGRND1B",   0,  64, 256, { 255, 255, 255, 255 }, 11 },
	{   0, 304, "BKGRND1C",   0, 256, 128, { 255, 255, 255, 255 }, 11 },
	{ 256, 304, "BKGRND1D",   0,  64, 128, { 255, 255, 255, 255 }, 11 },
	{   0,   0, empty_text,  4,   0,   0, {   0,   0,   0,   0 },  0 },
};

/* Forward declarations for the menu callbacks in this file. */
static void newgame_selfunc(int flag);
static void newgame_unselfunc(int flag);
static int newgame_choosefunc(void);
static void replay_selfunc(int flag);
static void replay_unselfunc(int flag);
static int replay_choosefunc(void);
static void training_selfunc(int flag);
static void training_unselfunc(int flag);
static int training_choosefunc(void);
static void cheats_selfunc(int flag);
static void cheats_unselfunc(int flag);
static int cheats_choosefunc(void);
static void driving_selfunc(int flag);
static void driving_unselfunc(int flag);
static int driving_choosefunc(void);
static void takearide_selfunc(int flag);
static void takearide_unselfunc(int flag);
static int takearide_choosefunc(void);
static void options_selfunc(int flag);
static void options_unselfunc(int flag);
static int options_choosefunc(void);
static void scores_selfunc(int flag);
static void scores_unselfunc(int flag);
static int scores_choosefunc(void);

/* 0x1CDDDC: PSX order - newgame, replay, training, cheats, driving,
   takearide, options, scores. */
FE_BUTTON menufunc[8] =		/* used by femain.c */
{
	{ newgame_selfunc,   newgame_unselfunc,   newgame_choosefunc,   7, 1, 0, 0 },
	{ replay_selfunc,    replay_unselfunc,    replay_choosefunc,    0, 2, 1, 1 },
	{ training_selfunc,  training_unselfunc,  training_choosefunc,  1, 3, 2, 2 },
	{ cheats_selfunc,    cheats_unselfunc,    cheats_choosefunc,    2, 4, 3, 3 },
	{ driving_selfunc,   driving_unselfunc,   driving_choosefunc,   3, 5, 4, 4 },
	{ takearide_selfunc, takearide_unselfunc, takearide_choosefunc, 4, 6, 5, 5 },
	{ options_selfunc,   options_unselfunc,   options_choosefunc,   5, 7, 6, 6 },
	{ scores_selfunc,    scores_unselfunc,    scores_choosefunc,    6, 0, 7, 7 },
};

/* [A] psx-pc: the quit question of the PC main menu (game6.4g/frontend/main.c SetupQuit) */
static void quitno_selfunc(int flag);
static void quitno_unselfunc(int flag);
static int quitno_choosefunc(void);
static void quityes_selfunc(int flag);
static void quityes_unselfunc(int flag);
static int quityes_choosefunc(void);

static FE_TEXT quit_textitems[3] =
{
	{ 330, 235, 0, 1, 0, 0, NULL, { 255, 255, 255, 255 } },	/* ends at x */
	{ 345, 235, 0, 0, 0, 0, NULL,     { 255, 255, 255, 255 } },
	{ -1,  -1,  0, 0, 0, 0, NULL,       { 255, 255, 255, 255 } },
};

static FE_BUTTON quitmenufunc[2] =
{
	{ quitno_selfunc,  quitno_unselfunc,  quitno_choosefunc,  1, 1, 0, 0 },
	{ quityes_selfunc, quityes_unselfunc, quityes_choosefunc, 0, 0, 1, 1 },
};

static int quit_selection;
static int ask_quit;

/* 0x1CDE5C..0x1CDE68 */
int gFrontendScreen = 1;
int main__selection = 0;
int gCityMenuTitle = 0;
int demo_timer_count = 0;

// [A]
// Shows (on) or hides the quit question, the rest of the main menu dimmed behind it (the PC
// SetupQuit).
static void SetupQuit(int on)
{
	int colour;

	StartSound(0, 0, 0, gMasterVolume, 4096);

	ask_quit = on;
	fe_dimmed = on;

	colour = on ? FE_DIM_COLOUR : 255;
	textitems[0].color.r = colour;
	textitems[0].color.g = colour;
	textitems[0].color.b = colour;

	if (on)
	{
		quit_selection = 0;
		FESetMenu(quitmenufunc, 2, 0);
	}
}

// [A]
static void quitno_selfunc(int flag)
{
	quit_textitems[0].font = 1;
}

// [A]
static void quitno_unselfunc(int flag)
{
	quit_textitems[0].font = 0;
}

// [A]
static int quitno_choosefunc(void)
{
	return -1;
}

// [A]
static void quityes_selfunc(int flag)
{
	quit_textitems[1].font = 1;
}

// [A]
static void quityes_unselfunc(int flag)
{
	quit_textitems[1].font = 0;
}

// [A]
static int quityes_choosefunc(void)
{
	return 1;
}

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupMainMenu(void)
{
	textitems[0].text = gLanguageStrings[GTXT_Undercover];

	quit_textitems[0].text = gLanguageStrings[GTXT_Cancel];
	quit_textitems[1].text = gLanguageStrings[GTXT_Quit];
}

/* [0x1C0AE8] [D] [A] */
// NOTE: [A] psx-pc: ResetGraph and SetDispMask are left out.
// NOTE: [A] psx-pc: Escape (triangle) asks to quit, as the PC DoFrontend; the PSX menu ignored it. No
// demo starts meanwhile.
void DoFrontEnd(void)
{
	int selection;

	gInFrontend = 1;
	demo_timer_count = 0;
	if ( ReInitFrontend() != 0 )
	{
		SetupMainMenu();
		FESetMenu(menufunc, 8, main__selection);
		for ( ;; )
		{
			if ( frame_count == 2 )
			{
				PlayXA(8, 4, 7);
				SetXAVolume(gMusicVolume);
			}
			ReadInput();
			if ( ask_quit != 0 )	/* [A] */
			{
				demo_timer_count = 0;
				selection = HandleMenu(quitmenufunc, &quit_selection);
				if ( selection == 1 )
				{
					FEOpenCloseScreen(0, 0, 0);
					CloseGame();
				}
				if ( selection == -1 )
				{
					SetupQuit(0);
					FESetMenu(menufunc, 8, main__selection);
				}
				selection = 0;
			}
			else
				selection = HandleMenu(menufunc, &main__selection);
			if ( selection == -1 )
			{
				demo_timer_count = 0;
				FESetMenu(menufunc, 8, main__selection);
				SetupQuit(1);		/* [A] */
			}
			else if ( selection <= 0 )
			{
				if ( selection == -2 )
				{
					demo_timer_count = 0;
					frame_count = 0;
				}
			}
			else
			{
				main__selection = selection - 1;
				FESetMenu(menufunc, 8, selection - 1);
				FEOpenCloseScreen(polyitems, 0, 1);
				PlayXA(8, 4, 7);
				SetXAVolume(gMusicVolume);
			}
			DrawFrontendBackground();
			DrawMenu(textitems);
			if ( ask_quit != 0 )	/* [A] */
				DrawMenu(quit_textitems);
			EndFrame();
			DrawFrontendBackground();
			DrawMenu(textitems);
			if ( ask_quit != 0 )	/* [A] */
				DrawMenu(quit_textitems);
			EndFrame();
			if ( demo_timer_count >= 1500 )
				StartDemoGame();
			++demo_timer_count;
			++frame_count;
		}
	}
#if 0 // the PSX code
	int selection;

	gInFrontend = 1;
	ResetGraph(0);
	demo_timer_count = 0;
	SetDispMask(0);
	if ( ReInitFrontend() != 0 )
	{
		FESetMenu(menufunc, 8, main__selection);
		SetDispMask(0);
		for ( ;; )
		{
			if ( frame_count == 2 )
			{
				PlayXA(8, 4, 7);
				SetXAVolume(gMusicVolume);
				SetDispMask(1);
			}
			ReadInput();
			selection = HandleMenu(menufunc, &main__selection);
			if ( selection == -1 )
			{
				demo_timer_count = 0;
				FESetMenu(menufunc, 8, main__selection);
			}
			else if ( selection <= 0 )
			{
				if ( selection == -2 )
				{
					demo_timer_count = 0;
					frame_count = 0;
				}
			}
			else
			{
				main__selection = selection - 1;
				FESetMenu(menufunc, 8, selection - 1);
				FEOpenCloseScreen(polyitems, 0, 1);
				PlayXA(8, 4, 7);
				SetXAVolume(gMusicVolume);
			}
			DrawFrontendBackground();
			DrawMenu(textitems);
			EndFrame();
			DrawFrontendBackground();
			DrawMenu(textitems);
			EndFrame();
			if ( demo_timer_count >= 1500 )
				StartDemoGame();
			++demo_timer_count;
			++frame_count;
		}
	}
#endif
}

/* [0x1C0CCC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void replay_selfunc(int flag)
{
	polyitems[3].flags = 1;
	textitems[0].text = gLanguageStrings[itemnames[3]];
}

/* [0x1C0CEC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void replay_unselfunc(int flag)
{
	polyitems[3].flags = 0;
}

/* [0x1C0CF8] [D] [A]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
// NOTE: [A] psx-pc: DrawSync, VSync and SetDispMask are left out (EndFrame waits for the vertical blank).
static int replay_choosefunc(void)
{
	FEOpenCloseScreen(polyitems, 0, 0);
	gFrontendScreen = 6;
	SelectReplay();
	if ( gCardLoadOk != 0 )
	{
		EndFrame();
		GameType = GT_LOADEDREPLAY;
		FEOpenCloseScreen(0, textitems, 0);
		GameStart();
	}
	gFrontendScreen = 1;
	return 2;
#if 0 // the PSX code
	FEOpenCloseScreen(polyitems, 0, 0);
	gFrontendScreen = 6;
	SelectReplay();
	if ( gCardLoadOk != 0 )
	{
		DrawSync(0);
		VSync(0);
		EndFrame();
		GameType = GT_LOADEDREPLAY;
		FEOpenCloseScreen(0, textitems, 0);
		SetDispMask(0);
		GameStart();
	}
	gFrontendScreen = 1;
	return 2;
#endif
}

/* [0x1C0DA4] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void training_selfunc(int flag)
{
	polyitems[4].flags = 1;
	GameType = GT_TRAINING;
	textitems[0].text = gLanguageStrings[itemnames[4]];
}

/* [0x1C0DD0] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void training_unselfunc(int flag)
{
	polyitems[4].flags = 0;
}

/* [0x1C0DDC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int training_choosefunc(void)
{
	FEOpenCloseScreen(polyitems, 0, 0);
	gFrontendScreen = 3;
	SelectTraining();
	gFrontendScreen = 1;
	return 3;
}

/* [0x1C0E2C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void takearide_selfunc(int flag)
{
	polyitems[7].flags = 1;
	GameType = GT_UNK4;
	textitems[0].text = gLanguageStrings[itemnames[7]];
}

/* [0x1C0E58] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void takearide_unselfunc(int flag)
{
	polyitems[7].flags = 0;
}

/* [0x1C0E64] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int takearide_choosefunc(void)
{
	FEOpenCloseScreen(polyitems, 0, 0);
	gFrontendScreen = 2;
	gCityMenuTitle = 2;
	GameType = GT_TAKEARIDE;
	if ( SelectCity() != 0 )
	{
		GameType = GT_TAKEARIDE;
		GameStart();
	}
	gFrontendScreen = 1;
	return 6;
}

/* [0x1C0EE8] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void newgame_selfunc(int flag)
{
	polyitems[2].flags = 1;
	GameType = GT_NEWGAME;
	textitems[0].text = gLanguageStrings[itemnames[2]];
}

/* [0x1C0F10] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void newgame_unselfunc(int flag)
{
	polyitems[2].flags = 0;
}

/* [0x1C0F1C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int newgame_choosefunc(void)
{
	FEOpenCloseScreen(polyitems, 0, 0);
	gFrontendScreen = 6;
	SelectNewGame();
	gFrontendScreen = 1;
	return 1;
}

/* [0x1C0F6C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void options_selfunc(int flag)
{
	polyitems[7].flags = 2;
	textitems[0].text = gLanguageStrings[itemnames[8]];
}

/* [0x1C0F8C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void options_unselfunc(int flag)
{
	polyitems[7].flags = 0;
}

/* [0x1C0F98] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int options_choosefunc(void)
{
	FEOpenCloseScreen(polyitems, 0, 0);
	gFrontendScreen = 6;
	SelectOptions();
	gFrontendScreen = 1;
	return 7;
}

/* [0x1C0FE8] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void driving_selfunc(int flag)
{
	polyitems[5].flags = 1;
	textitems[0].text = gLanguageStrings[itemnames[5]];
}

/* [0x1C1008] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void driving_unselfunc(int flag)
{
	polyitems[5].flags = 0;
}

/* [0x1C1014] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int driving_choosefunc(void)
{
	FEOpenCloseScreen(polyitems, 0, 0);
	gFrontendScreen = 4;
	gCityMenuTitle = 0;
	SelectDrivingGames();
	gFrontendScreen = 1;
	return 5;
}

/* [0x1C106C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void cheats_selfunc(int flag)
{
	polyitems[6].flags = 1;
	textitems[0].text = gLanguageStrings[itemnames[6]];
}

/* [0x1C108C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void cheats_unselfunc(int flag)
{
	polyitems[6].flags = 0;
}

/* [0x1C1098] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int cheats_choosefunc(void)
{
	FEOpenCloseScreen(polyitems, 0, 0);
	if ( SelectCheats() != -1 )
	{
		GameType = GT_CHEATS;
		GameStart();
	}
	return 4;
}

/* [0x1C10E4] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void scores_selfunc(int flag)
{
	polyitems[1].flags = 1;
	textitems[0].text = gLanguageStrings[itemnames[1]];
}

/* [0x1C1104] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void scores_unselfunc(int flag)
{
	polyitems[1].flags = 0;
}

/* [0x1C1110] [D] [A]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
// NOTE: [A] psx-pc: the tables at once (SelectScores), as the PC: the high scores are saved to
// SAVES\SCORES.HI when one is entered (AddScore) and loaded at the start, so the PSX Hi-Score
// Options (View Tables / Load / Save Hi-Scores on the memory card) are not shown.
static int scores_choosefunc(void)
{
	FEOpenCloseScreen(polyitems, 0, 0);
	gFrontendScreen = 6;
	SelectScores();
	gFrontendScreen = 1;
	return 8;
#if 0 // the PSX code
	FEOpenCloseScreen(polyitems, 0, 0);
	gFrontendScreen = 6;
	SelectHiScoreOptions();
	gFrontendScreen = 1;
	return 8;
#endif
}

/* NOTE: the PSX IDB places these options handlers in FRONTEND\MAIN.C; they are
   called from options.c's menu table, so they are not static. */
/* [0x1C374C] [D]
   NOTE: frontend menu handler, name in the PC scheme from the PSX menu table;
   item not in Driver PC or shared by several items. */
void options__centerscreen_selfunc(int flag)
{
	options_textitems[4].font = 1;
}

/* [0x1C375C] [D]
   NOTE: frontend menu handler, name in the PC scheme from the PSX menu table;
   item not in Driver PC or shared by several items. */
void options__centerscreen_unselfunc(int flag)
{
	options_textitems[4].font = 0;
}

/* [0x1C3768] [D] [A]
   NOTE: frontend menu handler, name in the PC scheme from the PSX menu table;
   item not in Driver PC or shared by several items. */
// NOTE: [A] psx-pc: the PC Detail screen (frontend/pcoptions.c) in place of the PSX Center Screen:
// the picture is the window's, there is no TV picture to move.
int options__centerscreen_choosefunc(void)
{
	FEOpenCloseScreen(0, options_textitems, 0);
	SelectPCDetail();
	FEOpenCloseScreen(0, options_textitems, 1);
	return 0;
}
