#include "driver.h"
/* Driver 1 PSX - race/track selection screens (and the overlay AddScore).
   IDA folder: FRONTEND\SELRACE.C, addresses 0x6E644 and 0x1C5268-0x1C5968
   (data 0x1C0428-0x1D2DCC).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"
#include "../saves.h"		/* [A] psx-pc: the saves of the PC */
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

/* NOTE: IDA places these in FRONTEND/SELRACE.C; dirttrack.c uses them extern.
   prev_selection = -1 is required by timetrial__mode_unselfunc's != -1 guard. */
int timetrial_prev_selection = -1;
int timetrial_selection = 0;


/* Forward declarations for the menu callbacks in this file. */
static void selectrace__city_selfunc(int flag);
static void selectrace__city_unselfunc(int flag);
static int selectrace__city_choosefunc(void);

/* Menu strings (0x1C0428..0x1C051D), in address order. IDA's jump table at
   0x1C04F0 is compiler-generated and is not rebuilt. */
static char unk_1C04E8[] = "";

/* 0x1CE204: item names per race type. [0] pursuit / [2] checkpoint,
   [1] getaway (entries 4..7, which nobody reads, are the strings "1" and "2" on the PSX), [3] trail blazer,
   [4] dirt track (Track 1..4, 3). */
static int selectrace_racenames[5][8] =
{
	{ GTXT_Miami1, GTXT_Miami2, GTXT_SanFrancisco1, GTXT_SanFrancisco2, GTXT_LosAngeles1, GTXT_LosAngeles2, GTXT_NewYork1, GTXT_NewYork2 },
	{ GTXT_Miami, GTXT_SanFrancisco, GTXT_LosAngeles, GTXT_NewYork, GTXT_None, GTXT_None, GTXT_None, GTXT_None },
	{ GTXT_Miami1, GTXT_Miami2, GTXT_SanFrancisco1, GTXT_SanFrancisco2, GTXT_LosAngeles1, GTXT_LosAngeles2, GTXT_NewYork1, GTXT_NewYork2 },
	{ GTXT_Miami1, GTXT_Miami2, GTXT_SanFrancisco1, GTXT_SanFrancisco2, GTXT_LosAngeles1, GTXT_LosAngeles2, GTXT_NewYork1, GTXT_NewYork2 },
	{ GTXT_Track1, GTXT_Track2, GTXT_Track3, GTXT_Track4, GTXT_Track3, GTXT_Track4, GTXT_Track3, GTXT_Track4 },
};

/* 0x1CE2A4, 0x1CE2A8: written by SelectRace but not read elsewhere. */
static int selectrace_top_y = 150;
static int selectrace_step_y = 30;

/* 0x1CE2AC: eight race items and a terminator (no title). */
static FE_TEXT selectrace_textitems[9] =
{
	{ 320, 0, 0, 2, 0, 0, unk_1C04E8, { 255, 255, 255, 255 } },
	{ 320, 1, 0, 2, 0, 0, unk_1C04E8, { 255, 255, 255, 255 } },
	{ 320, 2, 0, 2, 0, 0, unk_1C04E8, { 255, 255, 255, 255 } },
	{ 320, 3, 0, 2, 0, 0, unk_1C04E8, { 255, 255, 255, 255 } },
	{ 320, 4, 0, 2, 0, 0, unk_1C04E8, { 255, 255, 255, 255 } },
	{ 320, 5, 0, 2, 0, 0, unk_1C04E8, { 255, 255, 255, 255 } },
	{ 320, 6, 0, 2, 0, 0, unk_1C04E8, { 255, 255, 255, 255 } },
	{ 320, 7, 0, 2, 0, 0, unk_1C04E8, { 255, 255, 255, 255 } },
	{  -1, -1, 0, 0, 0, 0, NULL,      { 255, 255, 255, 255 } },
};

/* 0x1CE33C: all items share the city handlers; SelectRace trims the u/d links. */
static FE_BUTTON selectrace_menufunc[8] =
{
	{ selectrace__city_selfunc, selectrace__city_unselfunc, selectrace__city_choosefunc, 0, 0, 7, 1 },
	{ selectrace__city_selfunc, selectrace__city_unselfunc, selectrace__city_choosefunc, 1, 1, 0, 2 },
	{ selectrace__city_selfunc, selectrace__city_unselfunc, selectrace__city_choosefunc, 2, 2, 1, 3 },
	{ selectrace__city_selfunc, selectrace__city_unselfunc, selectrace__city_choosefunc, 3, 3, 2, 4 },
	{ selectrace__city_selfunc, selectrace__city_unselfunc, selectrace__city_choosefunc, 4, 4, 3, 5 },
	{ selectrace__city_selfunc, selectrace__city_unselfunc, selectrace__city_choosefunc, 5, 5, 4, 6 },
	{ selectrace__city_selfunc, selectrace__city_unselfunc, selectrace__city_choosefunc, 6, 6, 5, 7 },
	{ selectrace__city_selfunc, selectrace__city_unselfunc, selectrace__city_choosefunc, 7, 7, 6, 0 },
};

/* 0x1CE3BC, 0x1CE3C0, 0x1CE3C4. */
static int selectrace_selection;
static int selectrace_prev_selection = -1;
static int selectrace_typeenabled[4] = { 3, 7, 5, 7 };

/* 0x1CE3D4..0x1CE428. Shared with FRONTEND/DIRTTRACK.C (declared extern there). */
FE_TEXT timetrial_textitems[3] =
{
	{ 320, 200, 0, 2, 0, 0, NULL,  { 255, 255, 255, 255 } },
	{ 320, 280, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL,       { 255, 255, 255, 255 } },
};

FE_BUTTON timetrial_menufunc[2] =
{
	{ timetrial__mode_selfunc, timetrial__mode_unselfunc, timetrial__mode_choosefunc, 0, 0, 1, 1 },
	{ timetrial__mode_selfunc, timetrial__mode_unselfunc, timetrial__mode_choosefunc, 1, 1, 0, 0 },
};

// [0x6E644] [D] [A]
// NOTE: [A] psx-pc: the tables are saved to SAVES\SCORES.HI after a name is entered
// (Saves_SaveScores), as the PC; the best lap insert falls through to it. Then the table of the
// race is shown (ShowHighscoreTable), as the PC AddScore (0x414bdb) does.
// NOTE: [A] psx-pc: Carnage (GT_CARNAGE), its tables are gCarnageScores.
// NOTE: hiscore (pc): PC AddScore - CheckForRecord/FindPlayerScorePosition inlined,
// then SetupEnterPlayerName and InsertHighScore. NOTE: score[0] is the result
// value, score[1] points at more result data (trailblazer: its first dword;
// dirt track: best lap at +28). entry is the three words GetTimeTrialScorePosition fills:
// the score, its position and the best lap (-1: no lap record).
int AddScore(int *score, int type, int index)
{
	HISCORE_TABLE *table = 0;
	int result = -1;
	int position = -1;
	int entry[3] = { -1, -1, -1 };
	char name[8];

	switch ( type )
	{
		case 18:
			table = &gSaveData.checkpoint[index];
			break;
		case 17:
			table = &gSaveData.trailblazer[index];
			break;
		case 19:
			table = &gSaveData.survival[index];
			break;
		case GT_CARNAGE:	/* [A] */
			table = &gCarnageScores[index];
			break;
		case 22:
			table = (HISCORE_TABLE *)&gSaveData.dirttrack[index];
			break;
		default:
			break;
	}
	if ( table == 0 )
		return result;
	switch ( type )
	{
		case 18:
			entry[0] = *score;
			position = GetCheckpointScorePosition(entry[0], table);
			break;
		case 19:
		case GT_CARNAGE:	/* [A] */
			entry[0] = *score;
			position = GetSurvivalScorePosition(entry[0], table);
			break;
		case 22:
			position = GetTimeTrialScorePosition(*score, *(int *)(score[1] + 28), table, entry);
			break;
		case 17:
			entry[0] = MakeTrailblazerScore(*score, *(int *)score[1]);
			position = GetTrailblazerScorePosition(entry[0], table);
			break;
		default:
			break;
	}
	if ( position == -1 && entry[2] == -1 )
		return result;
	result = SetupEnterPlayerName(name);
	if ( result != 0 )
	{
		if ( position != -1 )
			result = InsertHighScore(table, position, name, entry[0]);
		if ( entry[2] != -1 )
			result = InsertHighScore(table, 5, name, entry[2]);
		Saves_SaveScores();	/* [A] psx-pc: the tables into SAVES\SCORES.HI, as the PC */

		highscore_type = type;
		ShowHighscoreTable(index);
	}
	return result;
}

// [0x1C5268] [D]
// NOTE: frontend (pc): city/track select for race modes (PC SelectRace).
// Hex-Rays emitted two out-of-range stores to selectrace_menufunc; the
// disassembly shows menufunc[gNumCitiesOpen-1].d = 0 and
// menufunc[2*gNumCitiesOpen-1].d = 0 respectively.
int SelectRace(void)
{
	int i;
	int ret;

	selectrace_selection = 0;
	for ( i = 0; i < 8; ++i )
	{
		selectrace_textitems[i].color.r = 0x80;
		selectrace_textitems[i].color.g = 0x80;
		selectrace_textitems[i].color.b = 0x80;
	}
	for ( i = 0; i < 8; ++i )
	{
		selectrace_menufunc[i].u = (unsigned char)(i - 1);
		selectrace_menufunc[i].d = (unsigned char)(i + 1);
	}
	selectrace_menufunc[0].u = 7;
	selectrace_menufunc[7].d = 0;
	if ( drivinggames_selection == 1 )
	{
		for ( i = 0; i < 4; ++i )
			selectrace_textitems[3 - i].y = 288 - 36 * i;
		selectrace_top_y = 180;
		selectrace_step_y = 36;
		for ( i = 0; i < 4; ++i )
			selectrace_textitems[i].text = gLanguageStrings[selectrace_racenames[1][i]];
		selectrace_textitems[4].text = NULL;
		selectrace_menufunc[3].d = 0;
		selectrace_menufunc[gNumCitiesOpen - 1].d = 0;
		selectrace_menufunc[0].u = (unsigned char)(gNumCitiesOpen - 1);
		for ( i = gNumCitiesOpen; i < 4; ++i )
		{
			selectrace_textitems[i].color.r = 48;
			selectrace_textitems[i].color.g = 48;
			selectrace_textitems[i].color.b = 48;
		}
	}
	else if ( drivinggames_selection == 5 )
	{
		for ( i = 0; i < 4; ++i )
			selectrace_textitems[3 - i].y = 282 - 34 * i;
		selectrace_top_y = 180;
		selectrace_step_y = 34;
		for ( i = 0; i < 5; ++i )
			selectrace_textitems[i].text = gLanguageStrings[selectrace_racenames[4][i]];
		selectrace_textitems[4].text = NULL;
		selectrace_menufunc[0].u = 3;
		selectrace_menufunc[3].d = 0;
	}
	else
	{
		for ( i = 0; i < 8; ++i )
			selectrace_textitems[7 - i].y = 360 - 30 * i;
		selectrace_top_y = 150;
		selectrace_step_y = 30;
		for ( i = 0; i < 8; ++i )
			selectrace_textitems[i].text = gLanguageStrings[selectrace_racenames[drivinggames_selection][i]];
		for ( i = 2 * gNumCitiesOpen; i < 8; ++i )
		{
			selectrace_textitems[i].color.r = 48;
			selectrace_textitems[i].color.g = 48;
			selectrace_textitems[i].color.b = 48;
		}
		selectrace_menufunc[2 * gNumCitiesOpen - 1].d = 0;
		selectrace_menufunc[0].u = (unsigned char)(2 * gNumCitiesOpen - 1);
	}
	FESetMenu(selectrace_menufunc, 4, selectrace_selection);
	FEOpenCloseScreen(0, selectrace_textitems, 1);
	for ( ;; )
	{
		ReadInput();
		selectrace_prev_selection = selectrace_selection;
		ret = HandleMenu(selectrace_menufunc, &selectrace_selection);
		if ( ret != 0 )
			break;
		DrawFrontend();
		DrawMenu(selectrace_textitems);
		EndFrame();
	}
	if ( ret == -1 )
		return 0;
	return ret;
}

// [0x1C5650] [D]
// NOTE: frontend menu handler, name in the PC scheme; item not in Driver PC or shared by several items.
static void selectrace__city_selfunc(int flag)
{
	selectrace_textitems[selectrace_selection].font = 1;
}

// [0x1C5674] [D]
// NOTE: frontend menu handler; see above for the name.
static void selectrace__city_unselfunc(int flag)
{
	if ( selectrace_prev_selection != -1 )
		selectrace_textitems[selectrace_prev_selection].font = 0;
}

// [0x1C56A0] [D] [A]
// NOTE: frontend menu handler; see above for the name.
// NOTE: [A] psx-pc: SetDispMask is left out.
static int selectrace__city_choosefunc(void)
{
	int enabled;

	if ( drivinggames_selection < 4 )
		enabled = selectrace_typeenabled[drivinggames_selection];
	else
		enabled = 1;

	FEOpenCloseScreen(0, 0, 0);
	if ( enabled != 0 )
	{
		gCityMenuTitle = 0;
		if ( drivinggames_selection != 0 )
			gCurrentMissionNumber = 10 * drivinggames_selection + selectrace_selection + 60;
		else
			gCurrentMissionNumber = selectrace_selection + 110;
		switch ( drivinggames_selection )
		{
			case 0:
				GameType = GT_PURSUIT;
				gCurrentMissionNumber = selectrace_selection + 110;
				break;
			case 1:
				GameType = GT_GETAWAY;
				gCurrentMissionNumber = selectrace_selection + 70;
				break;
			case 2:
				GameType = GT_CHECKPOINT;
				break;
			case 3:
				GameType = GT_TRAILBLAZER;
				break;
			case 5:
				GameType = GT_DIRTTRACK;
				gCurrentMissionNumber = selectrace_selection + (gPracticeMode != 0 ? 155 : 151);
				break;
			default:
				break;
		}
		StartGameFromFrontend(selectrace_selection);
		gFrontendScreen = 6;
	}
	return 1;
#if 0 // the PSX code
	int enabled;

	/* NOTE: IDA reads selectrace_typeenabled[drivinggames_selection] beyond its
	   4 entries for the dirt track item (5): that word is the x/y of
	   timetrial_textitems[0] (320, 200), non-zero. Survival (4) never comes
	   here (it uses SelectCity); [4] would be timetrial_prev_selection. */
	if ( drivinggames_selection < 4 )
		enabled = selectrace_typeenabled[drivinggames_selection];
	else
		enabled = 1;

	FEOpenCloseScreen(0, 0, 0);
	SetDispMask(0);
	if ( enabled != 0 )
	{
		gCityMenuTitle = 0;
		if ( drivinggames_selection != 0 )
			gCurrentMissionNumber = 10 * drivinggames_selection + selectrace_selection + 60;
		else
			gCurrentMissionNumber = selectrace_selection + 110;
		switch ( drivinggames_selection )
		{
			case 0:
				GameType = GT_PURSUIT;
				gCurrentMissionNumber = selectrace_selection + 110;
				break;
			case 1:
				GameType = GT_GETAWAY;
				gCurrentMissionNumber = selectrace_selection + 70;
				break;
			case 2:
				GameType = GT_CHECKPOINT;
				break;
			case 3:
				GameType = GT_TRAILBLAZER;
				break;
			case 5:
				GameType = GT_DIRTTRACK;
				gCurrentMissionNumber = selectrace_selection + (gPracticeMode != 0 ? 155 : 151);
				break;
			default:
				break;
		}
		StartGameFromFrontend(selectrace_selection);
		gFrontendScreen = 6;
	}
	return 1;
#endif
}

// [0x1C57FC] [D]
// NOTE: frontend menu handler, name in the PC scheme; item not in Driver PC or shared by several items.
void timetrial__mode_selfunc(int flag)
{
	timetrial_textitems[timetrial_selection].font = 1;
}

// [0x1C5820] [D]
// NOTE: frontend menu handler; see above for the name.
void timetrial__mode_unselfunc(int flag)
{
	if ( timetrial_prev_selection != -1 )
		timetrial_textitems[timetrial_prev_selection].font = 0;
}

// [0x1C584C] [D]
// NOTE: frontend menu handler; see above for the name.
int timetrial__mode_choosefunc(void)
{
	int sel;

	if ( timetrial_selection == 0 )
	{
		gPracticeMode = 1;
		gFrontendScreen = 6;
		FEOpenCloseScreen(0, 0, 0);
		gCityMenuTitle = 0;
		gFrontendScreen = 6;
		SelectRace();
		sel = 0;
		gFrontendScreen = 6;
		timetrial_selection = 0;
	}
	else if ( timetrial_selection == 1 )
	{
		gPracticeMode = 0;
		FEOpenCloseScreen(0, 0, 0);
		gCityMenuTitle = 0;
		gFrontendScreen = 6;
		SelectRace();
		sel = 1;
		gFrontendScreen = 6;
		timetrial_selection = 1;
	}
	else
	{
		return 0;
	}
	drivinggames_selection = 5;
	FESetMenu(timetrial_menufunc, 2, sel);
	FEOpenCloseScreen(0, timetrial_textitems, 1);
	return 0;
}
