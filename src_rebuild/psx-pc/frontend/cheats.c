#include "driver.h"
/* Driver 1 PSX - frontend cheats menu.
   IDA folder: FRONTEND\CHEATS.C.
   Functions: 0x1C70F0-0x1C7728; data: 0x1C0748-0x1C07C0 (strings),
   0x1CEA40-0x1CEA60 (labels), 0x1D2E48-0x1D2E54 (menu state).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"
#include "../dr_types.h"

/* [A] psx-pc: the menu is laid out as the PC one (game6.4g frontend/cheats.c): the title, a line for each
   open cheat with its name at the left and its state at the right, run by HandleMenu. The PSX printed
   them in capitals in the large font, 36 lines apart from y 150. The PSX code is in
   psx/frontend/cheats.c */

/* the entries of CheatCodes */
#define CHEAT_CREDITS		0
#define CHEAT_INVINCIBILITY	1
#define CHEAT_IMMUNITY		2
#define CHEAT_REARWHEEL		3
#define CHEAT_MINIS			4
#define CHEAT_STILTS		5
/* [A] psx-pc: entry 6 ({3, -1}), which the PSX has no use for and SelectCheats closed, is Play Newcastle
   of the PC (playnewcastle_choosefunc): the city of the credits to drive in. MISSION.BLK has its Take a
   Ride, mission 127, which the PSX starts only for the credits */
#define CHEAT_NEWCASTLE		6
#define CHEAT_ANTIPODEAN	7
#define NUM_CHEATS			8

#define CHEAT_OPEN			-2		/* CheatCodes[i][0] of an open cheat */
#define CHEAT_CLOSED		-3		/* [A] of a closed one without a code: no button, nor the end of a code (-1) */

#define NEWCASTLE_LEVEL		7
#define NEWCASTLE_MISSION	127

/* the places of the PC */
#define CHEATS_NAME_X		45
#define CHEATS_STATE_X		595
#define CHEATS_FIRST_Y		190
#define CHEATS_LINE_STEP	24
#define CHEATS_FONT			2		/* 3: the selected line */

/* 0x1CEA40: labels per CheatCodes entry.
   NOTE: [A] psx-pc: not in capitals, as the PC; entry 6 was "0". */
static int cheats_names[NUM_CHEATS] =
{
	GTXT_Credits, GTXT_Invincibility, GTXT_Immunity, GTXT_RearWheel,
	GTXT_Minis, GTXT_Stilts, GTXT_PlayNewcastle, GTXT_Antipodean,
};

/* [A] the order of the lines: the switches, then Play Newcastle and Credits, as on the PC */
static const unsigned char cheats_order[NUM_CHEATS] =
{
	CHEAT_IMMUNITY, CHEAT_INVINCIBILITY, CHEAT_REARWHEEL, CHEAT_MINIS,
	CHEAT_STILTS, CHEAT_ANTIPODEAN, CHEAT_NEWCASTLE, CHEAT_CREDITS,
};

/* 0x1D2E48 / 0x1D2E50: highlighted line and number of open cheats. */
static int cheats_selection = 0;
static int cheats_num_open = 0;

/* [A] the cheat of each line; the title, a name and a state a line, the end; the buttons */
static int cheats_lines[NUM_CHEATS];
static FE_TEXT cheats_textitems[2 + 2 * NUM_CHEATS];
static FE_BUTTON cheats_menufunc[NUM_CHEATS];

static char cheats_empty_text[4] = "";

// [A]
// The flag of a cheat that is a switch, NULL of the others.
static int *GetCheatFlag(int cheat)
{
	switch (cheat)
	{
		case CHEAT_INVINCIBILITY:
			return &gInvincibleCar;
		case CHEAT_IMMUNITY:
			return &gPlayerImmune;
		case CHEAT_REARWHEEL:
			return &gCheatFlags.RearWheelSteer;
		case CHEAT_MINIS:
			return &gCheatFlags.MiniCars;
		case CHEAT_STILTS:
			return &gCheatFlags.Stilts;
		case CHEAT_ANTIPODEAN:
			return &gCheatFlags.Australia;
	}

	return NULL;
}

// [A]
// The state of every line (the PC SetOptionsCheats).
static void SetOptionsCheats(void)
{
	int *flag;
	int i;

	for (i = 0; i < cheats_num_open; i++)
	{
		flag = GetCheatFlag(cheats_lines[i]);

		if (flag == NULL)
			cheats_textitems[i * 2 + 2].text = cheats_empty_text;
		else
			cheats_textitems[i * 2 + 2].text = *flag != 0 ? gLanguageStrings[GTXT_On] : gLanguageStrings[GTXT_Off];
	}
}

// [A]
// HandleMenu has moved cheats_selection already: the fonts of all the lines.
static void cheat_selfunc(int flag)
{
	int i;

	for (i = 0; i < NUM_CHEATS; i++)
	{
		cheats_textitems[i * 2 + 1].font = i == cheats_selection ? CHEATS_FONT + 1 : CHEATS_FONT;
		cheats_textitems[i * 2 + 2].font = cheats_textitems[i * 2 + 1].font;
	}
}

// [A]
static void cheat_unselfunc(int flag)
{
}

// [A]
// Starts the game set up by the caller; the menu again when it ends.
static void StartCheatGame(void)
{
	FEOpenCloseScreen(0, cheats_textitems, 0);
	GameStart();
	gFrontendScreen = 6;
	SetOptionsCheats();
	FEOpenCloseScreen(0, cheats_textitems, 1);
}

// [A]
// The switch of the PSX SelectCheats.
static int cheat_choosefunc(void)
{
	int *flag;

	if (cheats_num_open == 0)
		return -1;

	switch (cheats_lines[cheats_selection])
	{
		case CHEAT_CREDITS:
			gPlayerImmune = 0;
			gInvincibleCar = 0;
			GameLevel = 7;
			gDoCredits = 1;
			gCurrentMissionNumber = 5;
			gCheatFlags.RearWheelSteer = 0;
			gCheatFlags.MiniCars = 0;
			gCheatFlags.Stilts = 0;
			gCheatFlags.LowGravity = 0;
			gCheatFlags.Australia = 0;
			GameType = GT_DEMO;
			StartCheatGame();
			break;
		case CHEAT_NEWCASTLE:
			GameLevel = NEWCASTLE_LEVEL;
			gCurrentMissionNumber = NEWCASTLE_MISSION;
			GameType = GT_TAKEARIDE;
			StartCheatGame();
			break;
		default:
			flag = GetCheatFlag(cheats_lines[cheats_selection]);
			*flag ^= 1;
			SetOptionsCheats();
			break;
	}

	return 0;
}

/* [0x1C70F0] [D] [A]
   NOTE: frontend (pc): runs the Cheats menu. */
// NOTE: [A] psx-pc: as the PC function, the menu by HandleMenu (with its sounds). Always -1: the caller
// starts a game for any other result.
int SelectCheats(void)
{
	SetupCheats();
	cheats_selection = 0;
	FESetMenu(cheats_menufunc, cheats_num_open > 0 ? cheats_num_open : 1, 0);
	gFrontendScreen = 6;
	FEOpenCloseScreen(0, cheats_textitems, 1);

	for ( ;; )
	{
		ReadInput();

		if (HandleMenu(cheats_menufunc, &cheats_selection) != 0)
			break;

		DrawFrontend();
		DrawMenu(cheats_textitems);
		EndFrame();
	}

	FEOpenCloseScreen(0, cheats_textitems, 0);
	gFrontendScreen = 1;
	return -1;
}

// [A]
static void SetCheatText(int item, int x, int y, int font, int justify, char *text)
{
	FE_TEXT *t;

	t = &cheats_textitems[item];
	memset(t, 0, sizeof(*t));
	t->x = x;
	t->y = y;
	t->font = font;
	t->justify = justify;
	t->text = text;
	t->color.r = 255;
	t->color.g = 255;
	t->color.b = 255;
	t->color.pad = 255;
}

/* [0x1C753C] [D] [A]
   NOTE: frontend (pc): PC SetupCheats role - lists the open cheats. */
// NOTE: [A] psx-pc: as the PC function, builds the lines of the menu once; the PSX one printed them every
// frame, "Sorry - No Cheats Activated" without any (here the line of the PC). Play Newcastle is open when
// the credits are; the PSX closed its entry in SelectCheats.
void SetupCheats(void)
{
	int count;
	int lines;
	int y;
	int i;

	CheatCodes[CHEAT_NEWCASTLE][0] = CheatCodes[CHEAT_CREDITS][0] == CHEAT_OPEN ? CHEAT_OPEN : CHEAT_CLOSED;

	SetCheatText(0, 40, 150, 0, 0, gLanguageStrings[GTXT_CheatsTitle]);

	count = 0;

	for (i = 0; i < NUM_CHEATS; i++)
	{
		if (CheatCodes[cheats_order[i]][0] == CHEAT_OPEN)
			cheats_lines[count++] = cheats_order[i];
	}

	cheats_num_open = count;
	lines = count > 0 ? count : 1;

	for (i = 0; i < lines; i++)
	{
		y = CHEATS_FIRST_Y + i * CHEATS_LINE_STEP;
		SetCheatText(i * 2 + 1, CHEATS_NAME_X, y, CHEATS_FONT, 0, count > 0 ? gLanguageStrings[cheats_names[cheats_lines[i]]] : gLanguageStrings[GTXT_NoneAvailable]);
		SetCheatText(i * 2 + 2, CHEATS_STATE_X, y, CHEATS_FONT, 1, cheats_empty_text);

		cheats_menufunc[i].selfunc = cheat_selfunc;
		cheats_menufunc[i].unselfunc = cheat_unselfunc;
		cheats_menufunc[i].choosefunc = cheat_choosefunc;
		cheats_menufunc[i].l = i;
		cheats_menufunc[i].r = i;
		cheats_menufunc[i].u = i > 0 ? i - 1 : lines - 1;
		cheats_menufunc[i].d = i < lines - 1 ? i + 1 : 0;
	}

	cheats_textitems[lines * 2 + 1].text = NULL;

	SetOptionsCheats();
}
