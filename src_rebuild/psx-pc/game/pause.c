#include "driver.h"
/* Driver 1 PSX - the pause menu and the menus shown when a game ends: the item handlers,
   the menu input and ShowPauseMenu.
   IDA folder: GAME\PAUSE.C, addresses 0x6BD58-0x6D56C (musicvolume_selfunc/unselfunc at
   0x6C020-0x6C078 are in frontend/soundoptions.c, nullsub_5 at 0x6C8CC in main.c).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
#include "../saves.h"		/* [A] psx-pc: the saves of the PC */
#include "game/draw2d.h"	/* [A] psx-pc: D2_SetHud */
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */
#include "game/pauseoptions.h"	/* [A] psx-pc: Sound Setup, Gfx Details */

#define PT(x, y, just, text, r, g, b, a) { (x), (y), (just), { 0, 0, 0 }, (text), NULL, (r), (g), (b), (a) }
#define PT_STRING(x, y, just, string, r, g, b, a) { (x), (y), (just), { 0, 0, 0 }, GTXT_None, (string), (r), (g), (b), (a) }
#define PI(self, unself, handler, l, r, u, d) { (self), (unself), (handler), (l), (r), (u), (d) }

#define VOLUME_MIN				(-10000)	/* gMasterVolume / gMusicVolume: -10000..0 ... */
#define VOLUME_STEP				100			/* ... changed by this per frame, shown as 0..100 */
#define VOLUME_SLIDER_SFX		1			/* VolumeSlider: the Sfx Volume row is selected */
#define VOLUME_SLIDER_MUSIC		2			/* VolumeSlider: the Music Volume row is selected */
#define PAUSE_RETURN_NONE		(-1)		/* PauseReturnValue */
#define PAUSE_RETURN_RESTART	1
#define PAUSE_RETURN_QUIT		2
#define PAUSE_RETURN_REPLAY		3
#define PAUSE_SHOWMAP_RESULT	7			/* HandlePauseMenu: the row selected when the map is closed */
/* [A] psx-pc: the menus are on the 640 x 480 of the PC HUD (D2_SetHud), with the title and the rows
   where the PC menus have them (game6.4g pause.c) */
#define PAUSE_MESSAGE_Y			240			/* the controller messages */
#define PAUSE_TITLE_Y			120
#define PAUSE_ROW_Y(row)		(170 + 30 * (row))
#define PAUSE_SURE_TITLE_Y		150			/* Are You Sure? */
#define PAUSE_SURE_Y			200
#define PAUSE_YES_X				272			/* ends at 310, where the PC right aligns it */
#define PAUSE_NO_X				330
#define PAUSE_ITEMS				9			/* the title and the rows of pause_items ... */
#define PAUSETRAINING_ITEMS		6			/* ... pausetraining_items ... */
#define PAUSENOMAP_ITEMS		8			/* ... and pausenomap_items */
#define PAUSE_GREY				127			/* Show Map without a map, as the PC bGrayShowMap */

#define REPLAY_BUFFER_SIZE		0x3E00		/* SaveReplay: the replay buffer passed to the memory card */
#define SAVE_GAME_SIZE			0x1E00		/* SaveGame: the size passed with gSaveData (SAVE_DATA is smaller) */

// [A] psx-pc: 0: Exit was chosen instead of Enter Score, the score is not entered (the PC want_score)
int gWantScore = 1;

static int soundsetup_func(void);
static int gfxdetails_func(void);
static int enterscore_func(void);
static int exitnoscore_func(void);
static void showmap_unselfunc(void);

/* Data in address order. */

/* NOTE: the name is ours; the IDB names only [2] (off_8C388), the one entry the PSX code reads
   (ShowPauseMenu: "Show Map"; not read here). Whether 0x8C380-0x8C3B0 is one table is a guess. */
/* 0x8C380 */
char *pauseStrings[13] =
{
	"Continue",
	"Try Again",
	"Show Map",
	"MISSION OVER",
	"DEMO COMPLETE",
	"TRAINING FINISHED",
	"Try It",
	"View Demo",
	"Try Again",
	"Repeat Demo",
	"-INTERVIEW FINISHED-",
	"Are You Sure?",
	"This will end your game.\nAre you Sure?",
};
// NOTE: [A] psx-pc: the rows of the PC pause menus (game6.4g pause.c: pause1_menu, pause2_menu / pause3_menu,
// pause4_menu): Sound Setup and Gfx Details with screens of their own (pauseoptions.c) in place of the
// PSX rows Sfx Volume and Music Volume. The arrays keep the PSX sizes, the entries after the rows are empty.
PAUSE_TEXT pause_text[12] =				/* 0x8C3B4 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_PauseTitle, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_Continue, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_Restart, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SoundSetup, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_GfxDetails, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(5), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(6), 1, GTXT_ShowMap, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(7), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM pause_items[11] =			/* 0x8C474 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, continue_func, 1, 1, 8, 2),
	PI(default_selfunc, default_unselfunc, restart_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, soundsetup_func, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, gfxdetails_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 5, 5, 4, 6),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 6, 6, 5, 7),
	PI(default_selfunc, showmap_unselfunc, showmap_func, 7, 7, 6, 8),
	PI(default_selfunc, default_unselfunc, exit_func, 8, 8, 7, 1),
};
PAUSE_TEXT pausetraining_text[9] =		/* 0x8C524 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_PauseTitle, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_Continue, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_Restart, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SoundSetup, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_GfxDetails, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM pausetraining_items[8] =		/* 0x8C5B4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, continue_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, tryit_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, soundsetup_func, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, gfxdetails_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
// (not read on the PSX; here the menu of the interview, as the PC pause4_menu)
PAUSE_TEXT pausenomap_text[11] =			/* 0x8C634 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_PauseTitle, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_Continue, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_Restart, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SoundSetup, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_GfxDetails, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(5), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(6), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM pausenomap_items[10] =			/* 0x8C6E4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, continue_func, 1, 1, 7, 2),
	PI(default_selfunc, default_unselfunc, restart_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, soundsetup_func, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, gfxdetails_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 5, 5, 4, 6),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 6, 6, 5, 7),
	PI(default_selfunc, default_unselfunc, exit_func, 7, 7, 6, 1),
};
PAUSE_TEXT gameover_text[7] =			/* 0x8C784 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_GameOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SaveReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_PlayAgain, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM gameover_items[6] =			/* 0x8C7F4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, restart_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
PAUSE_TEXT gameoverscore_text[7] =		/* 0x8C854 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_GameOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SaveReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_PlayAgain, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_EnterScore, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM gameoverscore_items[6] =		/* 0x8C8C4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, restart_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
// [A]
// psx-pc: the PC menu of a game that made the score table (gameover1b_menu): Exit under Enter Score
// leaves without entering it. On the PSX Enter Score is the exit (gameoverscore_text, not read here).
static PAUSE_TEXT gameoverexit_text[8] =
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_GameOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SaveReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_PlayAgain, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_EnterScore, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(5), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
static PAUSE_ITEM gameoverexit_items[7] =
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 6, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, restart_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, enterscore_func, 5, 5, 4, 6),
	PI(default_selfunc, default_unselfunc, exitnoscore_func, 6, 6, 5, 1),
};
PAUSE_TEXT practiceover_text[4] =		/* 0x8C924 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_GameOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_PlayAgain, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM practiceover_items[3] =		/* 0x8C964 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, restart_func, 1, 1, 2, 2),
	PI(default_selfunc, default_unselfunc, exit_func, 2, 2, 1, 1),
};
PAUSE_TEXT missionover_text[8] =			/* 0x8C994 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_MissionOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SaveReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_SaveGame, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_Continue, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(5), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM missionover_items[7] =		/* 0x8CA14 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 6, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, SaveGame, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, continue_func, 5, 5, 4, 6),
	PI(default_selfunc, default_unselfunc, exit_func, 6, 6, 5, 1),
};
PAUSE_TEXT missionover_nogame_text[7] =	/* 0x8CA84 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_MissionOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SaveReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_Continue, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM missionover_nogame_items[6] =	/* 0x8CAF4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, continue_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
PAUSE_TEXT missionover_nosave_text[6] =	/* 0x8CB54 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_MissionOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_Continue, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM missionover_nosave_items[5] =	/* 0x8CBB4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 4, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, continue_func, 3, 4, 2, 4),
	PI(default_selfunc, default_unselfunc, exit_func, 4, 4, 3, 1),
};
PAUSE_TEXT missionover_noreplay_text[7] =	/* 0x8CC04 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_MissionOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SaveGame, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_Continue, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM missionover_noreplay_items[6] =/* 0x8CC74 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveGame, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, continue_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
PAUSE_TEXT missionfailed_text[7] =		/* 0x8CCD4 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_MissionFailed, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_SaveReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_TryAgain, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(4), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM missionfailed_items[6] =		/* 0x8CD44 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 5, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, SaveReplay, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, restart_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, exit_func, 5, 5, 4, 1),
};
PAUSE_TEXT missionfailed_noreplay_text[6] =/* 0x8CDA4 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_MissionFailed, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_FilmDirector, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_QuickReplay, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_TryAgain, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM missionfailed_noreplay_items[5] =/* 0x8CE04 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, filmdirector_func, 1, 1, 4, 2),
	PI(default_selfunc, default_unselfunc, quickreplay_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, restart_func, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, exit_func, 4, 4, 3, 1),
};
PAUSE_TEXT demoover_text[5] =			/* 0x8CE54 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_DemoOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_SeeItAgain, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_TryItPause, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM demoover_items[4] =			/* 0x8CEA4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, viewagain_func, 1, 1, 3, 2),
	PI(default_selfunc, default_unselfunc, tryit_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, exit_func, 3, 3, 2, 1),
};
PAUSE_TEXT trainingover_text[6] =		/* 0x8CEE4 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_TrainingOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_SeeItAgain, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_Retry, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_Next, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(3), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM trainingover_items[5] =		/* 0x8CF44 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, viewagain_func, 1, 1, 4, 2),
	PI(default_selfunc, default_unselfunc, tryit_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, next_func, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, exit_func, 4, 4, 3, 1),
};
PAUSE_TEXT garagetrainingover_text[5] =	/* 0x8CF94 */
{
	PT(320, PAUSE_TITLE_Y, 1, GTXT_GarageTrainingOver, 255, 255, 64, 255),
	PT(320, PAUSE_ROW_Y(0), 1, GTXT_SeeItAgain, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(1), 1, GTXT_Retry, 255, 255, 255, 255),
	PT(320, PAUSE_ROW_Y(2), 1, GTXT_Exit, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM garagetrainingover_items[4] =	/* 0x8CFE4 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, viewagain_func, 1, 1, 3, 2),
	PI(default_selfunc, default_unselfunc, tryit_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, exit_func, 3, 3, 2, 1),
};
PAUSE_TEXT areyousure_text[4] =			/* 0x8D024 */
{
	PT(320, PAUSE_SURE_TITLE_Y, 1, GTXT_AreYouSure, 255, 255, 64, 255),
	PT(PAUSE_YES_X, PAUSE_SURE_Y, 0, GTXT_Yes, 255, 255, 255, 255),
	PT(PAUSE_NO_X, PAUSE_SURE_Y, 0, GTXT_No, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};
PAUSE_ITEM areyousure_items[3] =			/* 0x8D064 */
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, yes_func, 2, 2, 1, 1),
	PI(default_selfunc, default_unselfunc, no_func, 1, 1, 2, 2),
};
/* the missions that end without the Save Replay item / without the Save Game item */
char NoReplaySaveMissions[12] =				/* 0x8D094 */
{
	54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, -1
};
char NoSaveGameMissions[12] =				/* 0x8D0A0 */
{
	4, 7, 55, 15, 16, 22, 59, 60, 30, 34, 51, -1
};
unsigned char SfxVolumeItem = 4;			/* 0x96EFC */
unsigned char MusicVolumeItem = 6;			/* 0x96EFD */
int allownameentry = 0;						/* 0x96F00 */
int PauseMenuDone = 0;						/* 0x96F04 */
int ActiveMenuItem = 1;						/* 0x96F08 */
int BaseMenuItem = 1;						/* 0x96F0C */
int PauseReturnValue = 0;					/* 0x96F10 */
int VolumeSlider = 0;						/* 0x96F14 */
int PauseMode = 0;							/* 0x96F18 */
char gNoReplaySaveAllowed = 0;				/* 0x96F1C */
char gNoSaveGameAllowed[3] = { 0, 0, 0 };	/* 0x96F1D */
int MenuChanged = 0;						/* 0x96F68 */
char EmptyText[4] = { 0, 0, 0, 0 };			/* 0x96F70 */
char SfxVolumeText[4];						/* 0x977B4 */
char MusicVolumeText[4];					/* 0x977B8 */
unsigned char gRaceIndex;					/* 0x977BC */
PAUSE_TEXT *ActiveMenuText;					/* 0x977C0 */
PAUSE_TEXT *BaseMenuText;					/* 0x977C4 */
int BaseMenuNumItems;						/* 0x977C8 */
PAUSE_ITEM *ActiveMenu;						/* 0x977CC */
PAUSE_ITEM *BaseMenu;						/* 0x977D0 */

// [A]
// NOTE: ShowPauseMenu repeats this block for every end menu: the menu becomes the base and
// the active one, every row is unselected and row 1 selected (the same calls in the same
// order, with the same ActiveMenuItem writes).
static void SelectMenu(PAUSE_ITEM *items, PAUSE_TEXT *text, int count)
{
	int i;

	BaseMenuNumItems = count;
	ActiveMenu = items;
	BaseMenu = items;
	ActiveMenuText = text;
	BaseMenuText = text;

	for (i = 0; i < count; i++)
	{
		ActiveMenuItem = i;
		items[i].unselfunc();
	}

	ActiveMenuItem = 1;
	items[1].selfunc();
}

//------------------------------------------------------------------------------------------
// [A] psx-pc: Debug Options of the pause, as the Driver 2 review code's (REDRIVER2 pause.c
// DebugOptionsItems): a row above Exit of the game's pause menu opens it, triangle goes back.
// Only in the debug build (or with DEBUG_OPTIONS), as in REDRIVER2.
#if defined(_DEBUG) || defined(DEBUG_OPTIONS)

#define DEBUG_ITEMS			7		// the title and 6 rows

static int debugoptions_func(void);
static int debug_complete_func(void);
static int debug_fail_func(void);
static int debug_invincible_func(void);
static int debug_immune_func(void);
static int debug_ghost_func(void);
static int debug_position_func(void);

static char DebugInvincibleText[32];
static char DebugImmuneText[32];
static char DebugGhostText[32];
static char DebugPositionText[32];

// the game's pause menu (pause_text / pause_items, or the interview's pausenomap_*) with the Debug
// Options row above Exit
static PAUSE_TEXT pausedebug_text[PAUSE_ITEMS + 2];
static PAUSE_ITEM pausedebug_items[PAUSE_ITEMS + 1];

static PAUSE_TEXT debug_text[DEBUG_ITEMS + 1] =
{
	PT_STRING(320, PAUSE_TITLE_Y, 1, "Debug Options", 255, 255, 64, 255),
	PT_STRING(320, PAUSE_ROW_Y(0), 1, "Complete Mission", 255, 255, 255, 255),
	PT_STRING(320, PAUSE_ROW_Y(1), 1, "Fail Mission", 255, 255, 255, 255),
	PT_STRING(320, PAUSE_ROW_Y(2), 1, DebugInvincibleText, 255, 255, 255, 255),
	PT_STRING(320, PAUSE_ROW_Y(3), 1, DebugImmuneText, 255, 255, 255, 255),
	PT_STRING(320, PAUSE_ROW_Y(4), 1, DebugGhostText, 255, 255, 255, 255),
	PT_STRING(320, PAUSE_ROW_Y(5), 1, DebugPositionText, 255, 255, 255, 255),
	PT(-1, -1, 0, 0, 255, 255, 255, 255),
};

static PAUSE_ITEM debug_items[DEBUG_ITEMS] =
{
	PI(title_selfunc, title_unselfunc, title_func, 1, 1, 1, 1),
	PI(default_selfunc, default_unselfunc, debug_complete_func, 1, 1, 6, 2),
	PI(default_selfunc, default_unselfunc, debug_fail_func, 2, 2, 1, 3),
	PI(default_selfunc, default_unselfunc, debug_invincible_func, 3, 3, 2, 4),
	PI(default_selfunc, default_unselfunc, debug_immune_func, 4, 4, 3, 5),
	PI(default_selfunc, default_unselfunc, debug_ghost_func, 5, 5, 4, 6),
	PI(default_selfunc, default_unselfunc, debug_position_func, 6, 6, 5, 1),
};

// [A]
static void DebugOptionsText(void)
{
	sprintf(DebugInvincibleText, "Invincibility %s", gInvincibleCar ? "On" : "Off");
	sprintf(DebugImmuneText, "Immunity %s", gPlayerImmune ? "On" : "Off");
	sprintf(DebugGhostText, "Player Ghost %s", playerghost ? "On" : "Off");
	sprintf(DebugPositionText, "Display Position %s", gDisplayPosition ? "On" : "Off");
}

// [A]
// A pause menu of count items (ShowPauseMenu) with the Debug Options row above its last one, Exit, which
// goes one line lower, into ActiveMenu / BaseMenu.
static void PauseAddDebugOptions(PAUSE_ITEM *items, PAUSE_TEXT *text, int count)
{
	int row;

	row = count - 1;

	memcpy(pausedebug_text, text, count * sizeof(PAUSE_TEXT));
	memcpy(pausedebug_items, items, count * sizeof(PAUSE_ITEM));

	/* Exit one row down */
	pausedebug_text[row + 1] = text[row];
	pausedebug_text[row + 1].y = text[row].y + PAUSE_ROW_Y(1) - PAUSE_ROW_Y(0);
	pausedebug_text[row + 2] = text[row + 1];

	pausedebug_items[row + 1] = items[row];
	pausedebug_items[row + 1].l = row + 1;
	pausedebug_items[row + 1].r = row + 1;
	pausedebug_items[row + 1].u = row;
	pausedebug_items[row + 1].d = 1;
	pausedebug_items[1].u = row + 1;

	/* Debug Options in its place: the rows above lead to it */
	pausedebug_text[row].text = GTXT_None;
	pausedebug_text[row].string = "Debug Options";
	pausedebug_items[row].func = debugoptions_func;
	pausedebug_items[row].d = row + 1;

	BaseMenuNumItems = count + 1;
	ActiveMenu = pausedebug_items;
	BaseMenu = pausedebug_items;
	ActiveMenuText = pausedebug_text;
	BaseMenuText = pausedebug_text;
}

// [A]
static int debugoptions_func(void)
{
	int prev;

	prev = ActiveMenuItem;
	MenuChanged = 1;
	ActiveMenu = debug_items;
	ActiveMenuText = debug_text;
	BaseMenuItem = prev;
	DebugOptionsText();
	SetupMenu(debug_items, DEBUG_ITEMS, 1);
	return ActiveMenuItem;
}

// [A]
// Back to the game once the buttons are let go: the end of the mission opens its menu at once
// (the menu keys again), where the Cross that chose the row would choose its first row.
static int DebugContinue(void)
{
	do
		DrawGame();
	while ( padd != 0 );

	return continue_func();
}

// [A]
// The mission ends as the script's DMS_COM_MISSIONEND ends it (dms.c ExecuteMissionScript); the
// interview as when the job is got (interview.c INTERVIEW_PASSED).
static int debug_complete_func(void)
{
	if ( gDoInterview != 0 )
	{
		gMissionCompleted = 1;
		game_over = 1;
	}
	else if ( mission.active != 0 && mission.objective != MISSION_OBJ_FAILED )
	{
		game_over = 1;
		mission.active = 0;
	}

	return DebugContinue();
}

// [A]
// The mission fails as when its time runs out (dms.c MissionHandler); the interview as when it is
// over without the job (interview.c INTERVIEW_OVER).
static int debug_fail_func(void)
{
	if ( gDoInterview != 0 )
	{
		gMissionCompleted = 0;
		game_over = 1;
	}
	else if ( mission.active != 0 )
	{
		mission.objective = MISSION_OBJ_FAILED;
		mission.failed_reason = MISSION_FAIL_TIME_UP;
		mission.timer_flags &= ~MISSION_TIMER_RUNNING;
	}

	return DebugContinue();
}

// [A]
static int debug_invincible_func(void)
{
	gInvincibleCar ^= 1;
	DebugOptionsText();
	return ActiveMenuItem;
}

// [A]
static int debug_immune_func(void)
{
	gPlayerImmune ^= 1;
	DebugOptionsText();
	return ActiveMenuItem;
}

// [A]
static int debug_ghost_func(void)
{
	playerghost ^= 1;
	DebugOptionsText();
	return ActiveMenuItem;
}

// [A]
static int debug_position_func(void)
{
	gDisplayPosition ^= 1;
	DebugOptionsText();
	return ActiveMenuItem;
}
#endif // _DEBUG || DEBUG_OPTIONS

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
// NOTE: the original is an empty function: the caller (HandlePauseMenu) takes whatever $v0
// holds as the new row. It is never called: the volume rows do not act on Cross or Start.
int default_func(void)
{
	return 0;
}

// [0x6BDAC] [D]
int viewagain_func(void)
{
	game_over = 3;
	PauseReturnValue = PAUSE_RETURN_RESTART;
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
	PauseReturnValue = PAUSE_RETURN_RESTART;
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
	if ( GameType < GT_TRAILBLAZER )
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
		PauseReturnValue = PAUSE_RETURN_RESTART;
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
	PauseReturnValue = PAUSE_RETURN_RESTART;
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
	PauseReturnValue = PAUSE_RETURN_QUIT;
	ActiveMenuText[ActiveMenuItem].r = 255;
	ActiveMenuText[ActiveMenuItem].g = 255;
	ActiveMenuText[ActiveMenuItem].b = 255;
	return ActiveMenuItem;
}

// [0x6BFC8] [D]
void sfxvolume_selfunc(void)
{
	VolumeSlider = VOLUME_SLIDER_SFX;
}

// [0x6BFD8] [D]
void sfxvolume_unselfunc(void)
{
	VolumeSlider = 0;
	ActiveMenuText[ActiveMenuItem].r = 255;
	ActiveMenuText[ActiveMenuItem].g = 255;
	ActiveMenuText[ActiveMenuItem].b = 255;
}

// [0x6C078] [D]
int filmdirector_func(void)
{
	int prev;

	prev = ActiveMenuItem;
	ActiveMenuItem = 2;
	MenuChanged = 1;
	quick_replay = 0;
	PauseReturnValue = PAUSE_RETURN_REPLAY;
	ActiveMenu = areyousure_items;
	ActiveMenuText = areyousure_text;
	BaseMenuItem = prev;
	SetupMenu(areyousure_items, 2, 2);
	PauseReturnValue = PAUSE_RETURN_REPLAY;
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
	PauseReturnValue = PAUSE_RETURN_REPLAY;
	ActiveMenuItem = 3;
	MenuChanged = 1;
	ActiveMenu = areyousure_items;
	ActiveMenuText = areyousure_text;
	BaseMenuItem = prev;
	SetupMenu(areyousure_items, 2, 2);
	PauseReturnValue = PAUSE_RETURN_REPLAY;
	ActiveMenuText[ActiveMenuItem].r = 255;
	ActiveMenuText[ActiveMenuItem].g = 255;
	ActiveMenuText[ActiveMenuItem].b = 255;
	quick_replay = 1;
	return ActiveMenuItem;
}

// [0x6C1E4] [D] [A]
// NOTE: [A] psx-pc: no memory card: the replay into one of the 8 named slots of SAVES\REPLAYn.BIN
// (saves.c), as the PC's Save Replay; the screen over the paused game.
int SaveReplay(void)
{
	Saves_SelectSaveSlot(SAVE_KIND_REPLAY, replayBuffer, REPLAY_BUFFER_SIZE, Saves_GameFrameStart, NULL);
	return ActiveMenuItem;
#if 0 // the PSX code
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
	CallMemoryCard(5, replayBuffer, REPLAY_BUFFER_SIZE);
	current = MPBuff;
	last = &MPBuff[1];
	InitMap();
	SpoolSYNC();
	SetDispMask(1);
	return ActiveMenuItem;
#endif
}

// [0x6C2BC] [D] [A]
// NOTE: [A] psx-pc: no memory card: the progress of the mission ladder (gSaveData, set as the PSX
// set it) into one of the 8 named slots of SAVES\GAMEn.BIN (saves.c), as the PC's motel save;
// the screen over the paused game.
int SaveGame(void)
{
	InitMissionLadder();

	if ( GameLevel == 2 )
		gSaveData.mladder_index = 0;
	else
		gSaveData.mladder_index = (16 * mladder_command->next_cmd) >> 4;

	gSaveData.numCitiesOpen = gNumCitiesOpen;
	gSaveData.mladder_flags = mladder_flags;
	gSaveData.mladder_level = mladder_level;

	Saves_SelectSaveSlot(SAVE_KIND_GAME, NULL, 0, Saves_GameFrameStart, NULL);
	return ActiveMenuItem;
#if 0 // the PSX code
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
	current->primptr = current->primtab;
	last->primptr = last->primtab;
	CallMemoryCard(4, &gSaveData, SAVE_GAME_SIZE);
	current = MPBuff;
	last = &MPBuff[1];
	InitMap();
	SpoolSYNC();
	SetDispMask(1);
	return ActiveMenuItem;
#endif
}

// [0x6C3FC] [D]
int yes_func(void)
{
	int result;

	result = 1;
	if ( PauseReturnValue == PAUSE_RETURN_QUIT )
		game_over = 2;
	else if ( PauseReturnValue == PAUSE_RETURN_RESTART )
		game_over = 0;
	PauseMenuDone = 1;
	return result;
}

// [0x6C438] [D]
int no_func(void)
{
	MenuChanged = 1;
	PauseReturnValue = PAUSE_RETURN_NONE;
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

// [A]
// Show Map is grey without a map (the PC bGrayShowMap); the rows around it skip it (ShowPauseMenu).
static void showmap_unselfunc(void)
{
	unsigned char colour;

	colour = gLoadedOverlay != 0 ? 255 : PAUSE_GREY;

	ActiveMenuText[ActiveMenuItem].r = colour;
	ActiveMenuText[ActiveMenuItem].g = colour;
	ActiveMenuText[ActiveMenuItem].b = colour;
}

// [A]
static int soundsetup_func(void)
{
	SelectPauseSound();
	return ActiveMenuItem;
}

// [A]
static int gfxdetails_func(void)
{
	SelectPauseGraphics();
	return ActiveMenuItem;
}

// [A]
static int enterscore_func(void)
{
	gWantScore = 1;
	return exit_func();
}

// [A]
static int exitnoscore_func(void)
{
	gWantScore = 0;
	return exit_func();
}

// [0x6C4A4] [D]
// NOTE: an empty function as default_func; row 0 is never the selected one.
int title_func(void)
{
	return 0;
}

// [0x6C4AC] [D]
void title_selfunc(void)
{
}

// [0x6C4B4] [D]
void title_unselfunc(void)
{
}

// [0x6C4BC] [D] [A]
// NOTE: [A] psx-pc: triangle also goes back from Debug Options (debug_items, debug build).
// NOTE: [A] psx-pc: Start with triangle (the keyboard's Esc) goes back from a submenu or continues,
// instead of acting on the selected row as well.
// NOTE: [A] psx-pc: no volume rows, they are in Sound Setup as on the PC (pauseoptions.c).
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
		return PAUSE_SHOWMAP_RESULT;
	}
#if 0 // the PSX code: the volume rows
	if ( VolumeSlider != 0 )
	{
		if ( VolumeSlider == VOLUME_SLIDER_SFX )
		{
			if ( (padd & MPAD_D_RIGHT) != 0 )
			{
				if ( gMasterVolume < 0 )
				{
					gMasterVolume += VOLUME_STEP;
					SetMasterVolume(gMasterVolume);
					sprintf(SfxVolumeText, "%d", gMasterVolume / VOLUME_STEP + 100);
					ActiveMenuText[SfxVolumeItem].text = SfxVolumeText;
				}
			}
			else if ( (padd & MPAD_D_LEFT) != 0 )
			{
				if ( gMasterVolume > VOLUME_MIN )
				{
					gMasterVolume -= VOLUME_STEP;
					SetMasterVolume(gMasterVolume);
					sprintf(SfxVolumeText, "%d", gMasterVolume / VOLUME_STEP + 100);
					ActiveMenuText[SfxVolumeItem].text = SfxVolumeText;
				}
			}
		}
		else if ( VolumeSlider == VOLUME_SLIDER_MUSIC )
		{
			value = gMusicVolume;
			if ( (padd & MPAD_D_RIGHT) != 0 )
			{
				if ( gMusicVolume < 0 )
					value = gMusicVolume + VOLUME_STEP;
			}
			else if ( (padd & MPAD_D_LEFT) != 0 )
			{
				if ( gMusicVolume > VOLUME_MIN )
					value = gMusicVolume - VOLUME_STEP;
			}
			if ( value != gMusicVolume )
			{
				gMusicVolume = value;
				SetXMVolume(value);
				sprintf(MusicVolumeText, "%d", gMusicVolume / VOLUME_STEP + 100);
				ActiveMenuText[MusicVolumeItem].text = MusicVolumeText;
			}
		}
	}
#endif
	// [A] psx-pc: the keyboard's Esc is both Start and triangle of the menus (input.c menuKeys), and
	// Start acts on the row: Esc goes back from a submenu, continues a menu with a Continue row and
	// does nothing in another
	if ( (paddp & (MPAD_START | MPAD_TRIANGLE)) == (MPAD_START | MPAD_TRIANGLE) )
	{
		paddp &= ~MPAD_START;

		if ( ActiveMenu == BaseMenu )
		{
			paddp &= ~MPAD_TRIANGLE;

			for ( value = 0; value < BaseMenuNumItems; ++value )
			{
				if ( BaseMenu[value].func == continue_func )
					return continue_func();
			}
		}
	}
	// Start acts on the row, but not while a volume row is selected
	if ( VolumeSlider == 0 && (paddp & MPAD_START) != 0 )
		newsel = items[newsel].func();
	if ( (paddp & MPAD_TRIANGLE) != 0 )
	{
		// back from Are You Sure, as no_func
#if defined(_DEBUG) || defined(DEBUG_OPTIONS)
		// [A] psx-pc: and from Debug Options
		if ( ActiveMenu == areyousure_items || ActiveMenu == debug_items )
#else
		if ( ActiveMenu == areyousure_items )
#endif
		{
			MenuChanged = 1;
			PauseReturnValue = PAUSE_RETURN_NONE;
			ActiveMenu = BaseMenu;
			ActiveMenuText = BaseMenuText;
			ActiveMenuItem = BaseMenuItem;
			SetupMenu(BaseMenu, BaseMenuNumItems, BaseMenuItem);
			quick_replay = 0;
			return ActiveMenuItem;
		}
	}
	else if ( (paddp & MPAD_D_UP) != 0 )
	{
		newsel = items[newsel].u;
	}
	else if ( (paddp & MPAD_D_DOWN) != 0 )
	{
		newsel = items[newsel].d;
	}
	else if ( VolumeSlider == 0 )
	{
		if ( (paddp & MPAD_CROSS) != 0 )
			newsel = items[newsel].func();
		else if ( (paddp & MPAD_D_LEFT) != 0 )
			newsel = items[newsel].l;
		else if ( (paddp & MPAD_D_RIGHT) != 0 )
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

	for ( i = 0; i < numItems; ++i )
	{
		ActiveMenuItem = i;
		menu[i].unselfunc();
	}
	ActiveMenuItem = selection;
	menu[selection].selfunc();
}

// [0x6C964] [D] [A]
// NOTE: [A] psx-pc: the game's pause menu gets the Debug Options row (PauseAddDebugOptions,
// debug build).
// NOTE: [A] psx-pc: the menu is on the 640 x 480 of the PC HUD (D2_SetHud, PAUSE_ROW_Y).
// NOTE: [A] psx-pc: the result of Carnage is carnage_score.
// NOTE: [A] psx-pc: the rows are those of the PC menus (pause_text, gameoverexit_text). Without a map Show
// Map is grey (the PSX takes the row out); the interview has the menu without it (pausenomap_text).
int ShowPauseMenu(enum PAUSEMODE_PSX mode)
{
	char skipframe;
	int i;
	PAUSE_TEXT *t;
	char *string;
	char *cursor;
	int score[2];

	PauseSound();
	skipframe = 1;
	gWantScore = 1;	/* [A] */

	// the score may be entered when it makes the table and no cheat helped
	allownameentry = 0;
	if ( mission.active == 0
		&& (gPracticeMode == 0 || GameType != GT_DIRTTRACK)
		&& ((GameType != GT_CHECKPOINT && GameType != GT_DIRTTRACK) || mission.objective != MISSION_OBJ_FAILED)
		&& gCheatFlags.RearWheelSteer == 0
		&& gCheatFlags.MiniCars == 0
		&& gCheatFlags.Stilts == 0
		&& gCheatFlags.LowGravity == 0 )
	{
		// NOTE: the second word is the address of mission.count, as in the original
		score[1] = (int)&mission.count;
		score[0] = GameType == GT_CARNAGE ? carnage_score : mission.timer;	/* [A] Carnage */
		allownameentry = FindPlayerScorePosition(score, GameType, gRaceIndex) == 1;
	}
	gNoSaveGameAllowed[0] = 0;
	gNoReplaySaveAllowed = 0;
	if ( GameType == GT_MISSION )
	{
		if ( NoSaveGameMissions[0] != -1 )
		{
			cursor = NoSaveGameMissions;
			do
				gNoSaveGameAllowed[0] = gCurrentMissionNumber == *cursor++;
			while ( *cursor != -1 && gNoSaveGameAllowed[0] == 0 );
		}
		if ( NoReplaySaveMissions[0] != -1 && gNoReplaySaveAllowed == 0 )
		{
			cursor = NoReplaySaveMissions;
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
	PauseReturnValue = PAUSE_RETURN_NONE;
	PauseMenuDone = 0;
	for ( i = 0; i < 3; ++i )
	{
		ActiveMenuItem = i;
		areyousure_items[i].unselfunc();
	}
	ActiveMenuItem = 1;
	areyousure_items[1].selfunc();
	if ( mode != PM_PAUSE )
	{
		if ( GameType == GT_TRAINING )
		{
			if ( gTrainingDemo == 1 )
				SelectMenu(demoover_items, demoover_text, 4);
			else if ( GameLevel == 6 )
				SelectMenu(trainingover_items, trainingover_text, 5);
			else
				SelectMenu(garagetrainingover_items, garagetrainingover_text, 4);
		}
		else if ( GameType == GT_MISSION )
		{
			if ( mode == PM_GAMEOVER )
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
			SelectMenu(gameoverexit_items, gameoverexit_text, 7);	/* [A] */
		else
			SelectMenu(gameover_items, gameover_text, 6);
		skipframe = 0;
		pauseflag = 1;
	}
	else
	{
		if ( GameType == GT_DIRTTRACK )
		{
			BaseMenuNumItems = PAUSETRAINING_ITEMS;
			ActiveMenu = pausetraining_items;
			BaseMenu = pausetraining_items;
			ActiveMenuText = pausetraining_text;
			BaseMenuText = pausetraining_text;
			pausetraining_text[2].text = GTXT_Restart;
		}
		else if ( GameType == GT_TRAINING )
		{
			BaseMenuNumItems = PAUSETRAINING_ITEMS;
			ActiveMenu = pausetraining_items;
			BaseMenu = pausetraining_items;
			ActiveMenuText = pausetraining_text;
			BaseMenuText = pausetraining_text;
			pausetraining_text[2].text = gTrainingDemo == 1 ? GTXT_TryIt : GTXT_Restart;
		}
		else
		{
			if ( gDoInterview != 0 )
			{
				BaseMenuNumItems = PAUSENOMAP_ITEMS;
				ActiveMenu = pausenomap_items;
				ActiveMenuText = pausenomap_text;
			}
			else
			{
				/* without a map the rows around Show Map skip it */
				pause_items[6].d = gLoadedOverlay != 0 ? 7 : 8;
				pause_items[8].u = gLoadedOverlay != 0 ? 7 : 6;

				BaseMenuNumItems = PAUSE_ITEMS;
				ActiveMenu = pause_items;
				ActiveMenuText = pause_text;
			}
			BaseMenu = ActiveMenu;
			BaseMenuText = ActiveMenuText;
#if defined(_DEBUG) || defined(DEBUG_OPTIONS)
			/* [A] psx-pc: Debug Options, as the Driver 2 review code */
			PauseAddDebugOptions(ActiveMenu, ActiveMenuText, BaseMenuNumItems);
#endif
		}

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
		D2_SetOnTop(1);	/* [A] over the HUD, as on the PC */
		D2_SetHud(D2_HUD_CENTRE);	/* [A] */
		if ( pad_connected != 0 )
		{
			if ( pad_connected != -1 )
			{
				/* [A] psx-pc: the text is a line of the language file */
				for ( t = ActiveMenuText; t->text != GTXT_None || t->string != NULL; ++t )
				{
					string = t->string != NULL ? t->string : gLanguageStrings[t->text];

					SetTextColour(t->r, t->g, t->b);
					if ( t->justify == 1 )
						PrintStringCentred(string, t->y);
					else
						PrintString(string, t->x, t->y);
				}
				SetTextColour(255, 255, 255);
			}
			else
			{
				SetTextColour(255, 255, 255);
				PrintStringCentred(gLanguageStrings[GTXT_UnsupportedControllerConnected], PAUSE_MESSAGE_Y);
			}
		}
		else
		{
			SetTextColour(255, 255, 255);
			PrintStringCentred(gLanguageStrings[GTXT_NoControllerConnected], PAUSE_MESSAGE_Y);
		}
		D2_SetHud(D2_HUD_OFF);
		D2_SetOnTop(0);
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
