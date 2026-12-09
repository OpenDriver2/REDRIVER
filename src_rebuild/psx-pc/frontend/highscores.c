#include "driver.h"
/* Driver 1 PSX - high score tables and Hi-Score Options screen.
   IDA folder: FRONTEND\HIGHSCORES.C, addresses 0x1C7730-0x1C8018 (data 0x1C07C0-0x1D3058).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

/* Forward declarations for the menu callbacks in this file. */
static void highscores__prev_selfunc(int flag);
static void highscores__prev_unselfunc(int flag);
static int highscores__prev_choosefunc(void);
static void highscores__next_selfunc(int flag);
static void highscores__next_unselfunc(int flag);
static int highscores__next_choosefunc(void);
static void hiscoreoptions__viewtables_selfunc(int flag);
static void hiscoreoptions__viewtables_unselfunc(int flag);
static int hiscoreoptions__viewtables_choosefunc(void);
static void hiscoreoptions__loadhiscores_selfunc(int flag);
static void hiscoreoptions__loadhiscores_unselfunc(int flag);
static int hiscoreoptions__loadhiscores_choosefunc(void);
static void hiscoreoptions__savehiscores_selfunc(int flag);
static void hiscoreoptions__savehiscores_unselfunc(int flag);
static int hiscoreoptions__savehiscores_choosefunc(void);

/* Strings and formatted buffers (0x1C07C0..0x1C08BD), in address order.
   NOTE: the "1.".."5." / Left / Right / MISSION strings at 0x1C07C4..0x1C07FA
   sit in this object's data chunk and seed the highscore_textitems layout. */
static char highscore_empty_text[4] = "";
static char asc_1C07E8[] = "3.";
static char asc_1C07EC[] = "2.";
static char asc_1C07F0[] = "1.";

/* 0x1CEA60: NOTE: IDA types a single FE_POLY here; a second entry (the
   terminator) follows at 0x1CEA74 and is needed by FEOpenCloseScreen. */
static FE_POLY highscore_polyitems[2] =
{
	{  16, 195, highscore_empty_text, 0, 295, 180, { 16, 16, 16, 0 }, 8 },
	{   0,   0, highscore_empty_text, 4,   0,   0, {  0,  0,  0, 0 }, 1 },
};

/* 0x1CEA88: NOTE: IDA types one FE_TEXT, but SetOptionsHighScore writes up
   to index 23 and the next symbol starts at 0x1CEC38 (27 entries). */
static FE_TEXT highscore_textitems[27] =
{
	{  40, 150, 0, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [0] */
	{ 110, 210, 2, 0, 0, 0, asc_1C07F0,    { 255, 255, 255, 255 } },	/* [1] "1." */
	{ 130, 210, 2, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [2] */
	{ 490, 210, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [3] */
	{ 340, 210, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [4] */
	{ 130, 240, 2, 0, 0, 0, asc_1C07EC,    { 255, 255, 255, 255 } },	/* [5] "2." */
	{ 150, 240, 2, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [6] */
	{ 510, 240, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [7] */
	{ 360, 240, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [8] */
	{ 150, 270, 2, 0, 0, 0, asc_1C07E8,    { 255, 255, 255, 255 } },	/* [9] "3." */
	{ 170, 270, 2, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [10] */
	{ 530, 270, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [11] */
	{ 380, 270, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [12] */
	{ 170, 300, 2, 0, 0, 0, "4.",            { 255, 255, 255, 255 } },	/* [13] "4." */
	{ 190, 300, 2, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [14] */
	{ 550, 300, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [15] */
	{ 400, 300, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [16] */
	{ 190, 330, 2, 0, 0, 0, "5.",            { 255, 255, 255, 255 } },	/* [17] "5." */
	{ 210, 330, 2, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [18] */
	{ 570, 330, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [19] */
	{ 420, 330, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [20] */
	{ 230, 380, 2, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [21] */
	{ 329, 380, 2, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [22] */
	{ 610, 380, 2, 1, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [23] */
	{  20, 350, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },	/* [24] */
	{  40, 380, 2, 0, 0, 0, NULL,    { 255, 255, 255, 255 } },	/* [25] */
	{  -1,  -1, 0, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },	/* [26] */
};

/* 0x1CEC38: Next / Prev; highscore_selection at 0x1CEC58 doubles as the
   0 selfunc of a terminating entry. */
static FE_BUTTON highscore_menuitems[2] =
{
	{ highscores__next_selfunc, highscores__next_unselfunc, highscores__next_choosefunc, 1, 0, 1, 0 },
	{ highscores__prev_selfunc, highscores__prev_unselfunc, highscores__prev_choosefunc, 1, 0, 1, 0 },
};

int highscore_selection;
int highscore_index;
static int highscore_table_names[5] = { GTXT_TableTrailblazer, GTXT_TableCheckpoint, GTXT_TableSurvival, GTXT_TableDirtTrack, GTXT_TableCarnage };	/* [A] Carnage */

/* 0x1CEC80: five 9-byte time slots plus a best-lap slot; the initial bytes
   put "1".."5" at the start of each slot. */
static char highscore_times[56] =
{
	'1', 0, 0, 0, 0, 0, 0, 0, 0,
	'2', 0, 0, 0, 0, 0, 0, 0, 0,
	'3', 0, 0, 0, 0, 0, 0, 0, 0,
	'4', 0, 0, 0, 0, 0, 0, 0, 0,
	'5', 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

/* 0x1CECB8: also written by frontend/scores.c. */
int highscore_type = 17;

/* 0x1CED34 and 0x1CEDC4: Hi-Score Options: title, View Tables,
   Load Hi-Scores, Save Hi-Scores, terminator. */
static FE_TEXT hiscoreoptions_textitems[5] =
{
	{  40, 150, 0, 0, 0, 0, NULL,  { 255, 255, 255, 255 } },
	{ 320, 195, 0, 2, 0, 0, NULL,      { 255, 255, 255, 255 } },
	{ 320, 230, 0, 2, 0, 0, NULL,    { 255, 255, 255, 255 } },
	{ 320, 265, 0, 2, 0, 0, NULL,  { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL,             { 255, 255, 255, 255 } },
};

static FE_BUTTON hiscoreoptions_menufunc[3] =
{
	{ hiscoreoptions__viewtables_selfunc,   hiscoreoptions__viewtables_unselfunc,   hiscoreoptions__viewtables_choosefunc,   0, 0, 2, 1 },
	{ hiscoreoptions__loadhiscores_selfunc, hiscoreoptions__loadhiscores_unselfunc, hiscoreoptions__loadhiscores_choosefunc, 1, 1, 0, 2 },
	{ hiscoreoptions__savehiscores_selfunc, hiscoreoptions__savehiscores_unselfunc, hiscoreoptions__savehiscores_choosefunc, 2, 2, 1, 0 },
};

static int hiscoreoptions_selection;

/* 0x1D2E58..0x1D3038 (bss). NOTE: unk_1D3038 is the 5x32 name buffer used by
   SetOptionsHighScore; IDA gives it no name or size. */
HISCORE_ENTRY *highscore_table;
static char highscore_caption[192];
static int max_tables;
static char highscore_names[5][32];

// [0x1C7730] [D] [A]
// NOTE: frontend (pc): PC SelectShowHighscore - table screen with Left: previous /
// Right: next (table index 0x1CEC5C).
// NOTE: [A] psx-pc: the screen is ShowHighscoreTable, which AddScore opens at the table of the race.
int SelectShowHighscore(void)
{
	return ShowHighscoreTable(0);
}

// [A]
// SelectShowHighscore from the table index of highscore_type.
// NOTE: [A] psx-pc: a frame each pass, not only after a move: the input comes with the frames (the PSX
// pads with the vertical blank), without one no key was seen and the screen could not be left.
int ShowHighscoreTable(int index)
{
	int ret;
	int old_index;

	gFrontendScreen = 5;
	highscore_index = index;
	SetOptionsHighScore();
	highscore_selection = 0;
	FEOpenCloseScreen(highscore_polyitems, highscore_textitems, 1);
	for ( ;; )
	{
		old_index = highscore_index;
		ReadInput();
		ret = HandleMenu(highscore_menuitems, &highscore_selection);
		if ( ret != 0 )
			break;
		if ( old_index != highscore_index )
			SetOptionsHighScore();
		DrawFrontend();
		DrawMenu(highscore_textitems);
		EndFrame();
	}
	gFrontendScreen = 6;
	FEOpenCloseScreen(highscore_polyitems, highscore_textitems, 0);
	if ( ret == -1 )
		return 0;
	return ret;
}

// [0x1C786C] [D]
// NOTE: frontend: decrements the table index (previous); the work is in the
// selfunc slot, unlike PC.
static void highscores__prev_selfunc(int flag)
{
	if ( --highscore_index >= 0 )
		frontend_move_sound = 1;
	else
		highscore_index = 0;
}

// [0x1C78A0] [D]
static void highscores__prev_unselfunc(int flag)
{
}

// [0x1C78A8] [D]
static int highscores__prev_choosefunc(void)
{
	return 0;
}

// [0x1C78B0] [D]
// NOTE: frontend: increments the table index (next); the work is in the selfunc slot.
static void highscores__next_selfunc(int flag)
{
	if ( ++highscore_index < max_tables )
		frontend_move_sound = 1;
	else
		highscore_index = max_tables - 1;
}

// [0x1C78F0] [D]
static void highscores__next_unselfunc(int flag)
{
}

// [0x1C78F8] [D]
static int highscores__next_choosefunc(void)
{
	return 0;
}

// [0x1C7900] [D] [A]
// NOTE: frontend (pc): PC SetOptionsHighScore - formats the five rows (+ Best Lap
// for Dirt Track, flags for Trail Blazer) via GetHighScoreTable. Hex-Rays showed
// a bogus pointer return that no caller uses, so this is declared void.
// NOTE: [A] psx-pc: the tables of Carnage, the scores in place of the times ("-" for an empty entry,
// as the PC; without its "$", which the PSX fonts do not have).
void SetOptionsHighScore(void)
{
	char buffer[256];
	int kind;
	int max;
	int i;

	highscore_textitems[24].text = gLanguageStrings[GTXT_LeftPrevious];
	highscore_textitems[25].text = gLanguageStrings[GTXT_RightNext];

	switch ( highscore_type )
	{
		case 18:
			kind = 1;
			max = 8;
			break;
		case 17:
			kind = 0;
			max = 8;
			break;
		case 19:
			kind = 2;
			max = 4;
			break;
		case 22:
			kind = 3;
			max = 4;
			break;
		case GT_CARNAGE:	/* [A] */
			kind = 4;
			max = NUM_CARNAGE_MISSIONS;
			break;
		default:
			return;
	}
	max_tables = max;
	if ( kind >= 2 )
	{
		if ( kind == 2 || kind == 4 )	/* [A] Carnage */
			sprintf(buffer, "%s", gLanguageStrings[cityselect_citynames[highscore_index]]);
		else
			sprintf(buffer, "%d", highscore_index + 1);
	}
	else
	{
		sprintf(buffer, "%s %d", gLanguageStrings[cityselect_citynames[highscore_index >> 1]], (highscore_index & 1) + 1);
	}
	sprintf(highscore_caption, "%s %s: ", gLanguageStrings[highscore_table_names[kind]], buffer);
	highscore_textitems[0].text = highscore_caption;
	highscore_table = GetHighScoreTable(highscore_type, highscore_index);
	for ( i = 0; i < 5; ++i )
	{
		if ( highscore_type == 17 )
		{
			snprintf(highscore_names[i], sizeof(highscore_names[i]), "%d %s", highscore_table[i].score >> 25, gLanguageStrings[GTXT_NumFlags]);
			FormatTimeString(&highscore_times[i * 9], highscore_table[i].score & 0x1FFFFFF, 1);
		}
		else if ( highscore_type == GT_CARNAGE )	/* [A] */
		{
			if ( highscore_table[i].score != 0 )
				sprintf(&highscore_times[i * 9], "%d", highscore_table[i].score);
			else
				strcpy(&highscore_times[i * 9], "-");
			strcpy(highscore_names[i], highscore_empty_text);
		}
		else
		{
			FormatTimeString(&highscore_times[i * 9], highscore_table[i].score, 1);
			sprintf(highscore_names[i], highscore_empty_text);
		}
		highscore_textitems[2 + i * 4].text = highscore_table[i].name;
		highscore_textitems[3 + i * 4].text = &highscore_times[i * 9];
		highscore_textitems[4 + i * 4].text = highscore_names[i];
	}
	if ( highscore_type == 22 )
	{
		FormatTimeString(&highscore_times[45], highscore_table[5].score, 1);
		highscore_textitems[21].text = gLanguageStrings[GTXT_BestLap];
		highscore_textitems[22].text = highscore_table[5].name;
		highscore_textitems[23].text = &highscore_times[45];
	}
	else
	{
		highscore_textitems[21].text = highscore_empty_text;
		highscore_textitems[22].text = highscore_empty_text;
		highscore_textitems[23].text = highscore_empty_text;
	}
}

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupHiScoreOptions(void)
{
	hiscoreoptions_textitems[0].text = gLanguageStrings[GTXT_HiScoreOptionsTitle];
	hiscoreoptions_textitems[1].text = gLanguageStrings[GTXT_ViewTables];
	hiscoreoptions_textitems[2].text = gLanguageStrings[GTXT_LoadHiScores];
	hiscoreoptions_textitems[3].text = gLanguageStrings[GTXT_SaveHiScores];
}

// [0x1C7CA8] [D]
// NOTE: frontend (guess): runs the Hi-Score Options menu (View Tables / Load
// Hi-Scores / Save Hi-Scores); no PC counterpart.
int SelectHiScoreOptions(void)
{
	int ret;

	hiscoreoptions_selection = 0;
	FESetMenu(hiscoreoptions_menufunc, 3, 0);
	SetupHiScoreOptions();
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 1);
	for ( ;; )
	{
		ReadInput();
		ret = HandleMenu(hiscoreoptions_menufunc, &hiscoreoptions_selection);
		if ( ret != 0 )
			break;
		DrawFrontend();
		DrawMenu(hiscoreoptions_textitems);
		EndFrame();
	}
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 0);
	if ( ret == -1 )
		return 0;
	return ret;
}

// [0x1C7D78] [D]
static void hiscoreoptions__viewtables_selfunc(int flag)
{
	hiscoreoptions_textitems[1].font = 1;
}

// [0x1C7D88] [D]
static void hiscoreoptions__viewtables_unselfunc(int flag)
{
	hiscoreoptions_textitems[1].font = 0;
}

// [0x1C7D94] [D]
// NOTE: frontend (guess): menu prefix hiscoreoptions is ours; item order checked
// by the label flag bytes set in the selfuncs.
static int hiscoreoptions__viewtables_choosefunc(void)
{
	int ret;

	FEOpenCloseScreen(0, hiscoreoptions_textitems, 0);
	ret = SelectScores();
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 1);
	return ret;
}

// [0x1C7DEC] [D]
static void hiscoreoptions__loadhiscores_selfunc(int flag)
{
	hiscoreoptions_textitems[2].font = 1;
}

// [0x1C7DFC] [D]
static void hiscoreoptions__loadhiscores_unselfunc(int flag)
{
	hiscoreoptions_textitems[2].font = 0;
}

// [0x1C7E08] [D] [A]
// NOTE: frontend: loads hi-scores from the memory card via the MCARD overlay
// entry (mode 2) and copies the whole save area into gSaveData.
// NOTE: [A] psx-pc: no memory card yet (the saves, stage 6): the load fails as with no card
// (gCardLoadOk 0); the frontend screens stay loaded.
static int hiscoreoptions__loadhiscores_choosefunc(void)
{
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 0);
	gCardLoadOk = 0;
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 1);
	return 0;
#if 0 // the PSX code
	int *src;
	int *dst;
	int *end;

	FEOpenCloseScreen(0, hiscoreoptions_textitems, 0);
	ClearOTagR(MPBuff[0].ot, 4224);
	ClearOTagR(MPBuff[1].ot, 4224);
	UnprepareXA();
	SetupMemCardScreen(0);
	CallMemoryCard(2, &gCardBuffer, 0x1E00u);
	if ( gCardLoadOk != 0 )
	{
		src = (int *)&gCardBuffer;
		dst = (int *)&gSaveData;
		end = (int *)&gCardBuffer.checksum;
		do
		{
			dst[0] = src[0];
			dst[1] = src[1];
			dst[2] = src[2];
			dst[3] = src[3];
			src += 4;
			dst += 4;
		}
		while ( src != end );
		*dst = *src;		/* checksum */
	}
	SetFEDrawMode();
	LoadFrontendScreens();
	InitFrontendSound();
	ClearOTagR(MPBuff[0].ot, 4224);
	ClearOTagR(MPBuff[1].ot, 4224);
	SetDispMask(1);
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 1);
	return 0;
#endif
}

// [0x1C7F2C] [D]
static void hiscoreoptions__savehiscores_selfunc(int flag)
{
	hiscoreoptions_textitems[3].font = 1;
}

// [0x1C7F3C] [D]
static void hiscoreoptions__savehiscores_unselfunc(int flag)
{
	hiscoreoptions_textitems[3].font = 0;
}

// [0x1C7F48] [D] [A]
// NOTE: frontend: saves hi-scores to the memory card via the MCARD overlay
// entry (mode 6, 0x1E00 bytes from gSaveData).
// NOTE: [A] psx-pc: no memory card yet (the saves, stage 6): nothing is saved.
static int hiscoreoptions__savehiscores_choosefunc(void)
{
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 0);
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 1);
	return 0;
#if 0 // the PSX code
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 0);
	ClearOTagR(MPBuff[0].ot, 4224);
	ClearOTagR(MPBuff[1].ot, 4224);
	UnprepareXA();
	SetupMemCardScreen(0);
	CallMemoryCard(6, &gSaveData, 0x1E00u);
	SetFEDrawMode();
	LoadFrontendScreens();
	InitFrontendSound();
	ClearOTagR(MPBuff[0].ot, 4224);
	ClearOTagR(MPBuff[1].ot, 4224);
	SetDispMask(1);
	FEOpenCloseScreen(0, hiscoreoptions_textitems, 1);
	return 0;
#endif
}
