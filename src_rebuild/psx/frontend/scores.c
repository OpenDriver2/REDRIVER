#include "driver.h"
/* Driver 1 PSX - high score event menu and the name-entry keyboard drawing.
   IDA folder: FRONTEND\SCORES.C, addresses 0x1C8018-0x1C863C (data 0x1C08C4-0x1CEDF4).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"

/* NOTE: file-local copies of IDA primitive types. Propose shared DB and
   POLY_F4 types in dr_types.h. */


/* Externs owned by other files (IDA has no @file marks on the PSX database). */



/* Forward declarations for the menu callbacks in this file. */
static void scores__checkpoint_selfunc(int flag);
static void scores__checkpoint_unselfunc(int flag);
static int scores__checkpoint_choosefunc(void);
static void scores__trailblazer_selfunc(int flag);
static void scores__trailblazer_unselfunc(int flag);
static int scores__trailblazer_choosefunc(void);
static void scores__survival_selfunc(int flag);
static void scores__survival_unselfunc(int flag);
static int scores__survival_choosefunc(void);
static void scores__dirttrack_selfunc(int flag);
static void scores__dirttrack_unselfunc(int flag);
static int scores__dirttrack_choosefunc(void);

/* Menu strings (0x1C08C4..0x1C092E), in address order. */

/* 0x1CECD4: title and four event items whose text SetupScores fills, terminator. */
static FE_TEXT scores_textitems[6] =
{
	{  40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 195, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 230, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 265, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 300, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

/* 0x1CED84: Checkpoint, Trail Blazer, Survival, Dirt Track; SelectScores
   passes count 3 to FESetMenu (as in the original). */
static FE_BUTTON scores_menufunc[4] =
{
	{ scores__checkpoint_selfunc,  scores__checkpoint_unselfunc,  scores__checkpoint_choosefunc,  0, 0, 3, 1 },
	{ scores__trailblazer_selfunc, scores__trailblazer_unselfunc, scores__trailblazer_choosefunc, 1, 1, 0, 2 },
	{ scores__survival_selfunc,    scores__survival_unselfunc,    scores__survival_choosefunc,    2, 2, 1, 3 },
	{ scores__dirttrack_selfunc,   scores__dirttrack_unselfunc,   scores__dirttrack_choosefunc,   3, 3, 2, 0 },
};

/* 0x1CEDF4. */
int scores_selection;

// [0x1C8018] [D]
// NOTE: frontend (pc): PC SelectScores structure - SetupScores, then event menu
// (Checkpoint / Trail Blazer / Survival / Dirt Track), each item runs SelectShowHighscore.
int SelectScores(void)
{
	int ret;

	SetupScores();
	scores_selection = 0;
	FESetMenu(scores_menufunc, 3, 0);
	FEOpenCloseScreen(0, scores_textitems, 1);
	for ( ;; )
	{
		ReadInput();
		ret = HandleMenu(scores_menufunc, &scores_selection);
		if ( ret != 0 )
			break;
		DrawFrontend();
		DrawMenu(scores_textitems);
		EndFrame();
	}
	FEOpenCloseScreen(0, scores_textitems, 0);
	if ( ret == -1 )
		return 0;
	return ret;
}

// [0x1C80EC] [D]
// NOTE: frontend (pc): PC SetupScores - fills the event item labels. Hex-Rays
// returned the last label pointer; no caller uses it, so this is void.
void SetupScores(void)
{
	scores_textitems[0].text = "<High Scores>";
	scores_textitems[1].text = "Checkpoint";
	scores_textitems[2].text = "Trail Blazer";
	scores_textitems[3].text = "Survival";
	scores_textitems[4].text = "Dirt Track";
}

// [0x1C8134] [D]
static void scores__checkpoint_selfunc(int flag)
{
	scores_textitems[1].font = 1;
}

// [0x1C8144] [D]
static void scores__checkpoint_unselfunc(int flag)
{
	scores_textitems[1].font = 0;
}

// [0x1C8150] [D]
// NOTE: frontend: item labels and flags checked; table ids: Checkpoint 18,
// Trail Blazer 17, Survival 19, Dirt Track 22.
static int scores__checkpoint_choosefunc(void)
{
	int ret;

	FEOpenCloseScreen(0, scores_textitems, 0);
	highscore_type = 18;
	ret = SelectShowHighscore();
	FEOpenCloseScreen(0, scores_textitems, 1);
	return ret;
}

// [0x1C81B0] [D]
static void scores__trailblazer_selfunc(int flag)
{
	scores_textitems[2].font = 1;
}

// [0x1C81C0] [D]
static void scores__trailblazer_unselfunc(int flag)
{
	scores_textitems[2].font = 0;
}

// [0x1C81CC] [D]
static int scores__trailblazer_choosefunc(void)
{
	int ret;

	FEOpenCloseScreen(0, scores_textitems, 0);
	highscore_type = 17;
	ret = SelectShowHighscore();
	FEOpenCloseScreen(0, scores_textitems, 1);
	return ret;
}

// [0x1C822C] [D]
static void scores__survival_selfunc(int flag)
{
	scores_textitems[3].font = 1;
}

// [0x1C823C] [D]
static void scores__survival_unselfunc(int flag)
{
	scores_textitems[3].font = 0;
}

// [0x1C8248] [D]
static int scores__survival_choosefunc(void)
{
	int ret;

	highscore_type = 19;
	FEOpenCloseScreen(0, scores_textitems, 0);
	ret = SelectShowHighscore();
	FEOpenCloseScreen(0, scores_textitems, 1);
	return ret;
}

// [0x1C82AC] [D]
static void scores__dirttrack_selfunc(int flag)
{
	scores_textitems[4].font = 1;
}

// [0x1C82BC] [D]
static void scores__dirttrack_unselfunc(int flag)
{
	scores_textitems[4].font = 0;
}

// [0x1C82C8] [D]
static int scores__dirttrack_choosefunc(void)
{
	int ret;

	highscore_type = 22;
	FEOpenCloseScreen(0, scores_textitems, 0);
	ret = SelectShowHighscore();
	FEOpenCloseScreen(0, scores_textitems, 1);
	return ret;
}

// [0x1C832C] [D]
// NOTE: frontend (guess): unreferenced jump to SetupEnterPlayerName (AddScore
// calls the function directly); kept as the original one-instruction stub.
int SetupEnterPlayerName_stub(char *nameBuffer)
{
	return SetupEnterPlayerName(nameBuffer);
}

// [0x1C84C0] [D]
// NOTE: frontend (guess): draws the name entry character set with Delete /
// Accept. The LIBGPU setPolyF4 macro is expanded as IDA shows it.
char *DrawEnterNameKeys(int selectedChar)
{
	POLY_F4 *primptr;

	DrawNameEntryChars(34, 194, 268, selectedChar, 1);
	if ( selectedChar == 128 )
		SetTextColour(0xFF, 0, 0);
	PrintString("Delete", 34, 286);
	SetTextColour(0xFF, 0xFF, 0xFF);
	if ( selectedChar == 129 )
		SetTextColour(0xFF, 0, 0);
	PrintStringRightAligned("Accept", 274, 286);
	SetTextColour(0xFF, 0xFF, 0xFF);
	primptr = (POLY_F4 *)current->primptr;
	setPolyF4(primptr);
	setSemiTrans(primptr, 1);
	primptr->r0 = 16;
	primptr->g0 = 16;
	primptr->b0 = 16;
	primptr->x0 = 32;
	primptr->y0 = 190;
	primptr->x1 = 292;
	primptr->y1 = 190;
	primptr->x2 = 32;
	primptr->y2 = 310;
	primptr->x3 = 292;
	primptr->y3 = 310;
	addPrimOT(current->ot, 8, primptr);
	current->primptr = (char *)(primptr + 1);
	return current->primptr;
}
