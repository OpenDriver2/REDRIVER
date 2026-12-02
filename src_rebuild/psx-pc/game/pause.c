#include "driver.h"
/* IDA folder: GAME\PAUSE.C, addresses 0x6BD58-0x6D4BC.
   Driver 1 PSX - pause menus, item handlers and score-position lookup.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   NOTE: the repeated `unselfunc() for every row` blocks in ShowPauseMenu are
   folded into the SelectMenu helper; them there are the same calls in the same
   order, with the same ActiveMenuItem writes. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"

#define PT(x, y, just, text, r, g, b, a) { (x), (y), (just), { 0, 0, 0 }, (text), (r), (g), (b), (a) }
#define PI(self, unself, handler, l, r, u, d) { (self), (unself), (handler), (l), (r), (u), (d) }



/* Forward declarations of the menu callbacks (defined below). */

/* ---- strings, in address order ---- */

/* ---- menu tables, in address order ---- */
static PAUSE_TEXT pause_text[12] =				/* 0x8C3B4 */
{
	PT(240, 83, 1, "PAUSE", 255, 255, 64, 255),
	PT(0, 98, 1, "Continue", 255, 255, 255, 255),
	PT(0, 113, 1, "Restart", 255, 255, 255, 255),
	PT(0, 128, 1, "Sfx Volume", 255, 255, 255, 255),
	PT(334, 128, 0, 0, 255, 255, 255, 255),
	PT(0, 143, 1, "Music Volume", 255, 255, 255, 255),
	PT(334, 143, 0, 0, 255, 255, 255, 255),
	PT(190, 158, 1, "Film Director", 255, 255, 255, 255),
	PT(190, 173, 1, "Quick Replay", 255, 255, 255, 255),
	PT(0, 188, 1, "Show Map", 255, 255, 255, 255),
	PT(0, 203, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM pause_items[11] =			/* 0x8C474 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, continue_func, 1, 1, 10, 2),
	PI(default_selfunc, default_unselfunc, restart_func, 2, 2, 1, 3),
	PI(sfxvolume_selfunc, sfxvolume_unselfunc, default_func, 3, 3, 2, 5),
	PI(default_selfunc, default_unselfunc, default_func, 4, 4, 2, 5),
	PI(musicvolume_selfunc, musicvolume_unselfunc, default_func, 5, 5, 3, 7),
	PI(default_selfunc, default_unselfunc, default_func, 6, 6, 3, 7),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 7, 7, 5, 8),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 8, 8, 7, 9),
	PI(default_selfunc, default_unselfunc, showmap_func, 9, 9, 8, 10),
	PI(default_selfunc, default_unselfunc, exit_func, 10, 10, 9, 1),
};
static PAUSE_TEXT pausetraining_text[9] =		/* 0x8C524 */
{
	PT(240, 83, 1, "PAUSE", 255, 255, 64, 255),
	PT(0, 98, 1, "Continue", 255, 255, 255, 255),
	PT(0, 113, 1, "Restart", 255, 255, 255, 255),
	PT(0, 128, 1, "Sfx Volume", 255, 255, 255, 255),
	PT(324, 128, 0, 0, 255, 255, 255, 255),
	PT(0, 143, 1, "Music Volume", 255, 255, 255, 255),
	PT(324, 143, 0, 0, 255, 255, 255, 255),
	PT(0, 158, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM pausetraining_items[8] =		/* 0x8C5B4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, continue_func, 1, 1, 7, 2),
	PI(default_selfunc, default_unselfunc, tryit_func, 2, 2, 1, 3),
	PI(sfxvolume_selfunc, sfxvolume_unselfunc, default_func, 3, 3, 2, 5),
	PI(default_selfunc, default_unselfunc, default_func, 4, 4, 2, 5),
	PI(musicvolume_selfunc, musicvolume_unselfunc, default_func, 5, 5, 3, 7),
	PI(default_selfunc, default_unselfunc, default_func, 6, 6, 3, 7),
	PI(default_selfunc, default_unselfunc, exit_func, 7, 7, 5, 1),
};
static PAUSE_TEXT gameover_text[7] =			/* 0x8C784 */
{
	PT(240, 98, 1, "Game Over", 255, 255, 64, 255),
	PT(0, 113, 1, "Film Director", 255, 255, 255, 255),
	PT(0, 128, 1, "Quick Replay", 255, 255, 255, 255),
	PT(0, 143, 1, "Save Replay", 255, 255, 255, 255),
	PT(0, 158, 1, "Play Again", 255, 255, 255, 255),
	PT(0, 173, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM gameover_items[6] =			/* 0x8C7F4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, restart_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
static PAUSE_TEXT gameoverscore_text[7] =		/* 0x8C854 */
{
	PT(240, 98, 1, "Game Over", 255, 255, 64, 255),
	PT(0, 113, 1, "Film Director", 255, 255, 255, 255),
	PT(0, 128, 1, "Quick Replay", 255, 255, 255, 255),
	PT(0, 143, 1, "Save Replay", 255, 255, 255, 255),
	PT(0, 158, 1, "Play Again", 255, 255, 255, 255),
	PT(0, 173, 1, "Enter Score", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM gameoverscore_items[6] =		/* 0x8C8C4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, restart_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
static PAUSE_TEXT practiceover_text[4] =		/* 0x8C924 */
{
	PT(240, 98, 1, "Game Over", 255, 255, 64, 255),
	PT(0, 113, 1, "Play Again", 255, 255, 255, 255),
	PT(0, 128, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM practiceover_items[3] =		/* 0x8C964 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, restart_func, 1, 1, 2, 2),
	PI(default_selfunc, default_unselfunc, exit_func, 2, 2, 1, 1),
};
static PAUSE_TEXT missionover_text[8] =			/* 0x8C994 */
{
	PT(240, 98, 1, "Mission Over", 255, 255, 64, 255),
	PT(0, 113, 1, "Film Director", 255, 255, 255, 255),
	PT(0, 128, 1, "Quick Replay", 255, 255, 255, 255),
	PT(0, 143, 1, "Save Replay", 255, 255, 255, 255),
	PT(0, 158, 1, "Save Game", 255, 255, 255, 255),
	PT(0, 173, 1, "Continue", 255, 255, 255, 255),
	PT(0, 188, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM missionover_items[7] =		/* 0x8CA14 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 6, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, SaveGame, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, continue_func, 5, 5, 4, 6),
	PI(default_selfunc, default_unselfunc, exit_func, 6, 6, 5, 1),
};
static PAUSE_TEXT missionover_nogame_text[7] =	/* 0x8CA84 */
{
	PT(240, 98, 1, "Mission Over", 255, 255, 64, 255),
	PT(0, 113, 1, "Film Director", 255, 255, 255, 255),
	PT(0, 128, 1, "Quick Replay", 255, 255, 255, 255),
	PT(0, 143, 1, "Save Replay", 255, 255, 255, 255),
	PT(0, 158, 1, "Continue", 255, 255, 255, 255),
	PT(0, 173, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM missionover_nogame_items[6] =	/* 0x8CAF4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, continue_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
static PAUSE_TEXT missionover_nosave_text[6] =	/* 0x8CB54 */
{
	PT(240, 98, 1, "Mission Over", 255, 255, 64, 255),
	PT(0, 113, 1, "Film Director", 255, 255, 255, 255),
	PT(0, 128, 1, "Quick Replay", 255, 255, 255, 255),
	PT(0, 143, 1, "Continue", 255, 255, 255, 255),
	PT(0, 158, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM missionover_nosave_items[5] =	/* 0x8CBB4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 4, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, continue_func, 3, 4, 2, 4),
	PI(default_selfunc, default_unselfunc, exit_func, 4, 4, 3, 1),
};
static PAUSE_TEXT missionover_noreplay_text[7] =	/* 0x8CC04 */
{
	PT(240, 98, 1, "Mission Over", 255, 255, 64, 255),
	PT(0, 113, 1, "Film Director", 255, 255, 255, 255),
	PT(0, 128, 1, "Quick Replay", 255, 255, 255, 255),
	PT(0, 143, 1, "Save Game", 255, 255, 255, 255),
	PT(0, 158, 1, "Continue", 255, 255, 255, 255),
	PT(0, 173, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM missionover_noreplay_items[6] =/* 0x8CC74 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveGame, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, continue_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
static PAUSE_TEXT missionfailed_text[7] =		/* 0x8CCD4 */
{
	PT(240, 98, 1, "Mission Failed", 255, 255, 64, 255),
	PT(0, 113, 1, "Film Director", 255, 255, 255, 255),
	PT(0, 128, 1, "Quick Replay", 255, 255, 255, 255),
	PT(0, 143, 1, "Save Replay", 255, 255, 255, 255),
	PT(0, 158, 1, "Try Again", 255, 255, 255, 255),
	PT(0, 173, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM missionfailed_items[6] =		/* 0x8CD44 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, restart_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
static PAUSE_TEXT missionfailed_noreplay_text[6] =/* 0x8CDA4 */
{
	PT(240, 98, 1, "Mission Failed", 255, 255, 64, 255),
	PT(0, 113, 1, "Film Director", 255, 255, 255, 255),
	PT(0, 128, 1, "Quick Replay", 255, 255, 255, 255),
	PT(0, 143, 1, "Try Again", 255, 255, 255, 255),
	PT(0, 158, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM missionfailed_noreplay_items[5] =/* 0x8CE04 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 4, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, restart_func, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, exit_func, 4, 4, 3, 1),
};
static PAUSE_TEXT demoover_text[5] =			/* 0x8CE54 */
{
	PT(240, 98, 1, "Demo Over", 255, 255, 64, 255),
	PT(0, 113, 1, "See it again", 255, 255, 255, 255),
	PT(0, 128, 1, "Try it", 255, 255, 255, 255),
	PT(0, 143, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM demoover_items[4] =			/* 0x8CEA4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, viewagain_func, 1, 1, 3, 2),
	PI(default_selfunc, default_unselfunc, tryit_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, exit_func, 3, 3, 2, 1),
};
static PAUSE_TEXT trainingover_text[6] =		/* 0x8CEE4 */
{
	PT(240, 98, 1, "Training Over", 255, 255, 64, 255),
	PT(0, 113, 1, "See it again", 255, 255, 255, 255),
	PT(0, 128, 1, "Retry", 255, 255, 255, 255),
	PT(0, 143, 1, "Next", 255, 255, 255, 255),
	PT(0, 158, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM trainingover_items[5] =		/* 0x8CF44 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, viewagain_func, 1, 1, 4, 2),
	PI(default_selfunc, default_unselfunc, tryit_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, next_func, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, exit_func, 4, 4, 3, 1),
};
static PAUSE_TEXT garagetrainingover_text[5] =	/* 0x8CF94 */
{
	PT(240, 98, 1, "Garage Training Over", 255, 255, 64, 255),
	PT(0, 113, 1, "See it again", 255, 255, 255, 255),
	PT(0, 128, 1, "Retry", 255, 255, 255, 255),
	PT(0, 143, 1, "Exit", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM garagetrainingover_items[4] =	/* 0x8CFE4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, viewagain_func, 1, 1, 3, 2),
	PI(default_selfunc, default_unselfunc, tryit_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, exit_func, 3, 3, 2, 1),
};
static PAUSE_TEXT areyousure_text[4] =			/* 0x8D024 */
{
	PT(240, 98, 1, "Are You Sure?", 255, 255, 64, 255),
	PT(220, 113, 0, "Yes", 255, 255, 255, 255),
	PT(260, 113, 0, "No", 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM areyousure_items[3] =			/* 0x8D064 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, yes_func, 2, 2, 1, 1),
	PI(default_selfunc, default_unselfunc, no_func, 1, 1, 2, 2),
};
static char aNoReplaySaveMissions[12] =			/* 0x8D094 */
{
	54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, -1
};
static char aNoSaveGameMissions[12] =			/* 0x8D0A0 */
{
	4, 7, 55, 15, 16, 22, 59, 60, 30, 34, 51, -1
};

/* ---- globals, in address order ---- */
static unsigned char SfxVolumeItem = 4;			/* 0x96EFC */
static unsigned char MusicVolumeItem = 6;		/* 0x96EFD */
static char gNoSaveGameAllowed[3];				/* 0x96F1D */
char gNoReplaySaveAllowed;				/* 0x96F1C */
static char EmptyText[4] = { 0, 0, 0, 0 };		/* 0x96F70 */
static char *off_8C388 = "Show Map";			/* 0x8C388 */
static char SfxVolumeText[4];					/* 0x977B4 */
static char MusicVolumeText[4];					/* 0x977B8 */
PAUSE_TEXT *ActiveMenuText;				/* 0x977C0 */
static PAUSE_TEXT *BaseMenuText;				/* 0x977C4 */
static int BaseMenuNumItems;					/* 0x977C8 */
static PAUSE_ITEM *ActiveMenu;					/* 0x977CC */
static PAUSE_ITEM *BaseMenu;					/* 0x977D0 */
static int PauseMode;							/* 0x? */
static int PauseReturnValue;					/* 0x? */
static int PauseMenuDone;						/* 0x? */
static int allownameentry;						/* 0x? */
static int MenuChanged;							/* 0x96F68 */
int VolumeSlider;						/* 0x96F14 */
int gTrainingLessonPassed;				/* 0x? */
static char *RestartText = "Restart";			/* 0x96F20 */
static char *TryItText = "Try It";				/* 0x96F24 */
static int BaseMenuItem;						/* 0x? */


/* helper used by ShowPauseMenu (see NOTE in the file header) */
static void SelectMenu(PAUSE_ITEM *items, PAUSE_TEXT *text, int count)
{
	int i;

	BaseMenuNumItems = count;
	ActiveMenu = items;
	BaseMenu = items;
	ActiveMenuText = text;
	BaseMenuText = text;
	for ( i = 0; i < count; ++i )
	{
		PAUSE_ITEM *item = &items[i];
		ActiveMenuItem = i;
		item->unselfunc();
	}
	if ( count > 0 )
	{
		ActiveMenuItem = 1;
		items[1].selfunc();
	}
}

/* Data owned by this file: the IDB types and initial values, in address order. */
int gShowMap;	/* 0x967E8 */
int pauseflag;	/* 0x9687C */
int ActiveMenuItem = 1;	/* 0x96F08 */
unsigned char gRaceIndex;	/* 0x977BC */

// [0x6BD58] [D]
void default_selfunc(void)
{
}

// [0x6BD60] [D] [A]
// NOTE: [A] ShowPauseMenu calls the areyousure_items unselfuncs before any menu text is
// active; on the first pause ActiveMenuText is NULL and the PSX writes into low RAM.
// The PC build skips that write.
void default_unselfunc(void)
{
	if ( ActiveMenuText == NULL )
		return;
	ActiveMenuText[ActiveMenuItem].r = 255;
	ActiveMenuText[ActiveMenuItem].g = 255;
	ActiveMenuText[ActiveMenuItem].b = 255;
}

// [0x6BDA4] [D]
int default_func(void)
{
	/* NOTE: the IDB returns an uninitialised register here (an empty handler
	   that is only used for the volume rows); keep that shape. */
	int result;
	return result;
}

// [0x6BDAC] [D]
int viewagain_func(void)
{
	game_over = 3;
	PauseReturnValue = 1;
	pauseflag = 0;
	PauseMenuDone = 1;
	return ActiveMenuItem;
}

// [0x6BDD8] [D]
int tryit_func(void)
{
	game_over = gTrainingDemo == 0 ? 3 : 6;
	PauseMenuDone = 1;
	pauseflag = 0;
	return ActiveMenuItem;
}

// [0x6BE14] [D]
int next_func(void)
{
	PauseMenuDone = 1;
	gTrainingLessonPassed = 1;
	PauseReturnValue = 1;
	pauseflag = 0;
	return ActiveMenuItem;
}

// [0x6BE3C] [D]
int continue_func(void)
{
	PauseMenuDone = 1;
	pauseflag = 0;
	return ActiveMenuItem;
}

// [0x6BE58] [D]
int restart_func(void)
{
	int prev;
	int result;

	prev = ActiveMenuItem;
	if ( GameType < 17 )
	{
		result = PauseMode;
		if ( PauseMode != 1 )
			goto confirm;
		PauseMenuDone = result;
		return ActiveMenuItem;
	}
	result = 1;
	if ( game_over != 0 )
	{
		PauseReturnValue = 1;
		PauseMenuDone = result;
		return ActiveMenuItem;
	}
confirm:
	ActiveMenuItem = 2;
	MenuChanged = 1;
	ActiveMenu = areyousure_items;
	ActiveMenuText = areyousure_text;
	BaseMenuItem = prev;
	SetupMenu(areyousure_items, 2, 2);
	PauseReturnValue = 1;
	return ActiveMenuItem;
}

// [0x6BF24] [D]
int exit_func(void)
{
	int prev;

	MenuChanged = 1;
	prev = ActiveMenuItem;
	ActiveMenuItem = 2;
	ActiveMenu = areyousure_items;
	ActiveMenuText = areyousure_text;
	BaseMenuItem = prev;
	SetupMenu(areyousure_items, 2, 2);
	PauseReturnValue = 2;
	ActiveMenuText[ActiveMenuItem].r = 255;
	ActiveMenuText[ActiveMenuItem].g = 255;
	ActiveMenuText[ActiveMenuItem].b = 255;
	return ActiveMenuItem;
}

// [0x6BFC8] [D]
void sfxvolume_selfunc(void)
{
	VolumeSlider = 1;
}

// [0x6BFD8] [D]
void sfxvolume_unselfunc(void)
{
	VolumeSlider = 0;
	ActiveMenuText[ActiveMenuItem].r = 255;
	ActiveMenuText[ActiveMenuItem].g = 255;
	ActiveMenuText[ActiveMenuItem].b = 255;
}

/* NOTE: musicvolume_selfunc/unselfunc (0x6C020/0x6C030) are owned by
   FRONTEND/SOUNDOPTIONS.C per the IDB folder; declared extern above. */

// [0x6C078] [D]
int filmdirector_func(void)
{
	int prev;

	prev = ActiveMenuItem;
	ActiveMenuItem = 2;
	MenuChanged = 1;
	quick_replay = 0;
	PauseReturnValue = 3;
	ActiveMenu = areyousure_items;
	ActiveMenuText = areyousure_text;
	BaseMenuItem = prev;
	SetupMenu(areyousure_items, 2, 2);
	ActiveMenuText[ActiveMenuItem].r = 255;
	ActiveMenuText[ActiveMenuItem].g = 255;
	ActiveMenuText[ActiveMenuItem].b = 255;
	return ActiveMenuItem;
}

// [0x6C12C] [D]
int quickreplay_func(void)
{
	int prev;

	prev = ActiveMenuItem;
	PauseReturnValue = 3;
	ActiveMenuItem = 3;
	MenuChanged = 1;
	ActiveMenu = areyousure_items;
	ActiveMenuText = areyousure_text;
	BaseMenuItem = prev;
	SetupMenu(areyousure_items, 2, 2);
	ActiveMenuText[ActiveMenuItem].r = 255;
	ActiveMenuText[ActiveMenuItem].g = 255;
	ActiveMenuText[ActiveMenuItem].b = 255;
	quick_replay = 1;
	return ActiveMenuItem;
}

// [0x6C1E4] [D]
int SaveReplay(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	SetDispMask(0);
	SpoolSYNC();
	SwapDrawBuffers();
	SwapDrawBuffers();
	DrawSync(0);
	LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
	SetupMemCardScreen(1);
	current = MPBuff;
	last = &MPBuff[1];
	MPBuff[0].primptr = MPBuff[0].primtab;
	MPBuff[1].primptr = MPBuff[1].primtab;
	CallMemoryCard(5, replayBuffer, 0x3E00u);
	current = MPBuff;
	last = &MPBuff[1];
	InitMap();
	SpoolSYNC();
	SetDispMask(1);
	return ActiveMenuItem;
#endif
	return 0;
}

// [0x6C2BC] [D]
int SaveGame(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	SetDispMask(0);
	SpoolSYNC();
	SwapDrawBuffers();
	SwapDrawBuffers();
	DrawSync(0);
	InitMissionLadder();
	if ( GameLevel == 2 )
		gSaveData.mladder_index = 0;
	else
		gSaveData.mladder_index = (16 * mladder_command->next_cmd) >> 4;
	gSaveData.numCitiesOpen = gNumCitiesOpen;
	gSaveData.mladder_flags = mladder_flags;
	gSaveData.mladder_level = mladder_level;
	LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
	SetupMemCardScreen(1);
	last->primptr = last->primtab;
	current->primptr = current->primtab;
	CallMemoryCard(4, &gSaveData, 0x1E00u);
	current = MPBuff;
	last = &MPBuff[1];
	InitMap();
	SpoolSYNC();
	SetDispMask(1);
	return ActiveMenuItem;
#endif
	return 0;
}

// [0x6C3FC] [D]
int yes_func(void)
{
	int result;

	result = 1;
	if ( PauseReturnValue == 2 )
		game_over = 2;
	else if ( PauseReturnValue == 1 )
		game_over = 0;
	PauseMenuDone = 1;
	return result;
}

// [0x6C438] [D]
int no_func(void)
{
	MenuChanged = 1;
	PauseReturnValue = -1;
	ActiveMenu = BaseMenu;
	ActiveMenuText = BaseMenuText;
	ActiveMenuItem = BaseMenuItem;
	SetupMenu(BaseMenu, BaseMenuNumItems, BaseMenuItem);
	quick_replay = 0;
	return ActiveMenuItem;
}

// [0x6C490] [D]
int showmap_func(void)
{
	gShowMap = 1;
	return 1;
}

// [0x6C4A4] [D]
int title_func(void)
{
	int result;
	return result;
}

// [0x6C4AC] [D]
void title_selfunc(void)
{
}

// [0x6C4B4] [D]
void title_unselfunc(void)
{
}

// [0x6C4BC] [D]
int HandlePauseMenu(PAUSE_ITEM *menu, int selection)
{
	PAUSE_ITEM *items;
	int newsel;
	int result;
	int value;

	items = menu;
	newsel = selection;
	if ( gShowMap != 0 && paddp != 0 )
	{
		gShowMap = 0;
		DoNotSwap = 1;
		return 9;
	}
	if ( VolumeSlider != 0 )
	{
		if ( VolumeSlider == 1 )
		{
			if ( (padd & 0x2000) != 0 )
			{
				value = gMasterVolume + 100;
				if ( gMasterVolume < 0 )
				{
					gMasterVolume += 100;
					SetMasterVolume(value);
					sprintf(SfxVolumeText, "%d", gMasterVolume / 100 + 100);
					ActiveMenuText[SfxVolumeItem].text = SfxVolumeText;
				}
			}
			else if ( padd < 0 )
			{
				value = gMasterVolume - 100;
				if ( gMasterVolume >= -9999 )
				{
					gMasterVolume -= 100;
					SetMasterVolume(value);
					sprintf(SfxVolumeText, "%d", gMasterVolume / 100 + 100);
					ActiveMenuText[SfxVolumeItem].text = SfxVolumeText;
				}
			}
			goto sliderDone;
		}
		if ( VolumeSlider != 2 )
			goto sliderDone;
		if ( (padd & 0x2000) != 0 )
		{
			value = gMusicVolume + 100;
			if ( gMusicVolume >= 0 )
				goto sliderDone;
		}
		else if ( (padd & 0x8000) == 0 )
			goto sliderDone;
		else
		{
			value = gMusicVolume - 100;
			if ( gMusicVolume < -9999 )
				goto sliderDone;
		}
		gMusicVolume = value;
		SetXMVolume(value);
		sprintf(MusicVolumeText, "%d", gMusicVolume / 100 + 100);
		ActiveMenuText[MusicVolumeItem].text = MusicVolumeText;
sliderDone:
		if ( VolumeSlider != 0 )
			goto navigation;
	}
	if ( (paddp & 0x800) != 0 )
		newsel = items[newsel].func();
navigation:
	if ( (paddp & 0x10) != 0 )
	{
		if ( ActiveMenu == areyousure_items )
		{
			MenuChanged = 1;
			PauseReturnValue = -1;
			ActiveMenu = BaseMenu;
			ActiveMenuText = BaseMenuText;
			ActiveMenuItem = BaseMenuItem;
			SetupMenu(BaseMenu, BaseMenuNumItems, BaseMenuItem);
			quick_replay = 0;
			return ActiveMenuItem;
		}
	}
	else if ( (paddp & 0x1000) != 0 )
	{
		newsel = items[newsel].u;
	}
	else if ( (paddp & 0x4000) != 0 )
	{
		newsel = items[newsel].d;
	}
	else if ( VolumeSlider == 0 )
	{
		if ( (paddp & 0x40) != 0 )
			newsel = items[newsel].func();
		else if ( paddp < 0 )
			newsel = items[newsel].l;
		else if ( (paddp & 0x2000) != 0 )
			newsel = items[newsel].r;
	}
	result = newsel;
	if ( MenuChanged != 0 )
	{
		MenuChanged = 0;
	}
	else
	{
		if ( selection != newsel )
		{
			(items[selection].unselfunc)();
			items[newsel].selfunc();
		}
		return newsel;
	}
	return result;
}

// [0x6C8D4] [D]
void SetupMenu(PAUSE_ITEM *menu, int numItems, int selection)
{
	int i;
	void (*unselfunc)(void);
	void (*selfunc)(void);

	for ( i = 0; i < numItems; ++i )
	{
		unselfunc = menu[i].unselfunc;
		ActiveMenuItem = i;
		unselfunc();
	}
	selfunc = menu[selection].selfunc;
	ActiveMenuItem = selection;
	selfunc();
}

// [0x6C964] [D]
int ShowPauseMenu(int mode)
{
	char skipframe;
	int result;
	int i;
	PAUSE_ITEM *menu;
	PAUSE_TEXT *t;
	char *msg;
	int score[2];

	PauseSound();
	skipframe = 1;
	{
		int scorePosition;
		score[1] = (int)&mission.count;
		score[0] = mission.timer;
		scorePosition = FindPlayerScorePosition(score, GameType, gRaceIndex);
		allownameentry = mission.active == 0
			&& (gPracticeMode == 0 || GameType != 22)
			&& (GameType != 18 && GameType != 22 || mission.objective != 4080)
			&& gCheatFlags.RearWheelSteer == 0
			&& gCheatFlags.MiniCars == 0
			&& gCheatFlags.Stilts == 0
			&& gCheatFlags.LowGravity == 0
			&& scorePosition == 1;
	}
	gNoSaveGameAllowed[0] = 0;
	gNoReplaySaveAllowed = 0;
	if ( GameType == 5 )
	{
		char *cursor;
		if ( aNoSaveGameMissions[0] != -1 )
		{
			cursor = aNoSaveGameMissions;
			do
				gNoSaveGameAllowed[0] = gCurrentMissionNumber == *cursor++;
			while ( *cursor != -1 && gNoSaveGameAllowed[0] == 0 );
		}
		if ( aNoReplaySaveMissions[0] != -1 && gNoReplaySaveAllowed == 0 )
		{
			cursor = aNoReplaySaveMissions;
			do
				gNoReplaySaveAllowed = gCurrentMissionNumber == *cursor++;
			while ( *cursor != -1 && gNoReplaySaveAllowed == 0 );
		}
	}
	else
	{
		gNoSaveGameAllowed[0] = 0;
		gNoReplaySaveAllowed = 0;
	}
	StopPadVibration();
	ReadInput();
	PauseMode = mode;
	PauseReturnValue = -1;
	PauseMenuDone = 0;
	for ( i = 0; i < 3; ++i )
	{
		ActiveMenuItem = i;
		areyousure_items[i].unselfunc();
	}
	ActiveMenuItem = 1;
	areyousure_items[1].selfunc();
	if ( mode != 0 )
	{
		if ( GameType == 3 )
		{
			if ( gTrainingDemo == 1 )
				SelectMenu(demoover_items, demoover_text, 4);
			else if ( GameLevel == 6 )
				SelectMenu(trainingover_items, trainingover_text, 5);
			else
				SelectMenu(garagetrainingover_items, garagetrainingover_text, 4);
		}
		else if ( GameType == 5 )
		{
			if ( mode == 2 )
			{
				if ( gNoReplaySaveAllowed != 0 )
					SelectMenu(missionfailed_noreplay_items, missionfailed_noreplay_text, 5);
				else
					SelectMenu(missionfailed_items, missionfailed_text, 6);
			}
			else if ( gNoSaveGameAllowed[0] != 0 )
			{
				if ( gNoReplaySaveAllowed != 0 )
					SelectMenu(missionover_nosave_items, missionover_nosave_text, 5);
				else
					SelectMenu(missionover_nogame_items, missionover_nogame_text, 6);
			}
			else if ( gNoReplaySaveAllowed != 0 )
				SelectMenu(missionover_noreplay_items, missionover_noreplay_text, 6);
			else
				SelectMenu(missionover_items, missionover_text, 7);
		}
		else if ( gPracticeMode != 0 )
			SelectMenu(practiceover_items, practiceover_text, 3);
		else if ( allownameentry != 0 )
			SelectMenu(gameoverscore_items, gameoverscore_text, 6);
		else
			SelectMenu(gameover_items, gameover_text, 6);
		skipframe = 0;
		pauseflag = 1;
	}
	else
	{
		sprintf(SfxVolumeText, "%d", gMasterVolume / 100 + 100);
		sprintf(MusicVolumeText, "%d", gMusicVolume / 100 + 100);
		if ( GameType == 22 )
		{
			BaseMenuNumItems = 8;
			ActiveMenu = pausetraining_items;
			BaseMenu = pausetraining_items;
			ActiveMenuText = pausetraining_text;
			BaseMenuText = pausetraining_text;
			pausetraining_text[2].text = RestartText;
		}
		else if ( GameType == 3 )
		{
			BaseMenuNumItems = 8;
			ActiveMenu = pausetraining_items;
			BaseMenu = pausetraining_items;
			ActiveMenuText = pausetraining_text;
			BaseMenuText = pausetraining_text;
			pausetraining_text[2].text = gTrainingDemo == 1 ? TryItText : RestartText;
		}
		else
		{
			BaseMenuNumItems = 11;
			if ( gLoadedOverlay != 0 )
			{
				pause_items[8].d = 9;
				pause_items[10].u = 9;
				pause_text[10].y = 203;
				pause_text[9].text = off_8C388;
			}
			else
			{
				pause_items[8].d = 10;
				pause_items[10].u = 8;
				pause_text[10].y = 188;
				pause_text[9].text = EmptyText;
			}
			ActiveMenu = pause_items;
			BaseMenu = pause_items;
			ActiveMenuText = pause_text;
			BaseMenuText = pause_text;
		}

		/* the volume values are drawn as their own (left-justified) rows */
		ActiveMenuText[SfxVolumeItem].text = SfxVolumeText;
		ActiveMenuText[MusicVolumeItem].text = MusicVolumeText;
		for ( i = 0; i < BaseMenuNumItems; ++i )
		{
			ActiveMenuItem = i;
			ActiveMenu[i].unselfunc();
		}
		ActiveMenuItem = 0;
		ActiveMenu[0].selfunc();
	}
	ActiveMenuItem = 1;
	while ( PauseMenuDone == 0 )
	{
		if ( skipframe != 0 )
			++FrameCnt;
		else
		{
			if ( pad_connected == 1 )
				ActiveMenuItem = HandlePauseMenu(ActiveMenu, ActiveMenuItem);
			DrawGame();
		}
		if ( gShowMap != 0 )
		{
			skipframe = 0;
			continue;
		}
		if ( pad_connected != 0 )
		{
			if ( pad_connected != -1 )
			{
				if ( ActiveMenuText->text != 0 )
				{
					t = ActiveMenuText;
					do
					{
						SetTextColour(t->r, t->g, t->b);
						if ( t->justify == 1 )
							PrintStringCentred(t->text, t->y);
						else
							PrintString(t->text, t->x, t->y);
						++t;
					}
					while ( t->text != 0 );
				}
				SetTextColour(255, 255, 255);
			}
			else
			{
				SetTextColour(255, 255, 255);
				PrintStringCentred("Unsupported Controller Connected", 120);
			}
		}
		else
		{
			SetTextColour(255, 255, 255);
			PrintStringCentred("No Controller Connected", 120);
		}
		if ( ActiveMenuItem != -1 )
		{
			ActiveMenuText[ActiveMenuItem].r = 255;
			ActiveMenuText[ActiveMenuItem].g = 0;
			ActiveMenuText[ActiveMenuItem].b = 0;
		}
		skipframe = 0;
	}
	if ( game_over != 0 || PauseReturnValue > 0 )
		pauseflag = 1;
	return PauseReturnValue;
}
