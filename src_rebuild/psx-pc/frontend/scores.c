#include "driver.h"
/* IDA folder: FRONTEND\SCORES.C, addresses 0x1C8018-0x1C8640 (SetupEnterPlayerName at
   0x1C8330-0x1C84C0 is in another folder).
   Driver 1 PSX - high score event menu and the name-entry keyboard drawing. */

#include "frontend.h"
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

#define SCORES_MENU_COUNT		5		/* [A] psx-pc: all the items; SelectScores passes 3 for four in the original */

#define NAME_KEY_DELETE			128		/* selectedChar of the Delete and Accept keys */
#define NAME_KEY_ACCEPT			129
#define NAME_KEYS_X				34
#define NAME_KEYS_Y				194
#define NAME_KEYS_MAX_X			268
#define NAME_KEYS_FLAGS			1
#define NAME_KEYS_TEXT_Y		286
#define NAME_KEYS_ACCEPT_X		274
#define NAME_KEYS_BOX_X0		32
#define NAME_KEYS_BOX_X1		292
#define NAME_KEYS_BOX_Y0		190
#define NAME_KEYS_BOX_Y1		310
#define NAME_KEYS_BOX_GREY		16
#define NAME_KEYS_BOX_OT		8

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
static void scores__carnage_selfunc(int flag);
static void scores__carnage_unselfunc(int flag);
static int scores__carnage_choosefunc(void);

/* Data owned by this file: the IDB types and initial values, in address order. */
/* The title and four event items whose text SetupScores fills, terminator.
   NOTE: [A] psx-pc: the Carnage item, the last one as on the PC */
static FE_TEXT scores_textitems[7] =
{
	{  40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 195, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 230, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 265, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 300, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 335, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },	/* [A] */
	{  -1,  -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};										/* 0x1CECD4 */

/* Checkpoint, Trail Blazer, Survival, Dirt Track, [A] Carnage. */
static FE_BUTTON scores_menufunc[5] =
{
	{ scores__checkpoint_selfunc,  scores__checkpoint_unselfunc,  scores__checkpoint_choosefunc,  0, 0, 4, 1 },
	{ scores__trailblazer_selfunc, scores__trailblazer_unselfunc, scores__trailblazer_choosefunc, 1, 1, 0, 2 },
	{ scores__survival_selfunc,    scores__survival_unselfunc,    scores__survival_choosefunc,    2, 2, 1, 3 },
	{ scores__dirttrack_selfunc,   scores__dirttrack_unselfunc,   scores__dirttrack_choosefunc,   3, 3, 2, 4 },
	{ scores__carnage_selfunc,     scores__carnage_unselfunc,     scores__carnage_choosefunc,     4, 4, 3, 0 },
};										/* 0x1CED84 */

int scores_selection = 0;				/* 0x1CEDF4 */

// [0x1C8018] [D]
// The high score event menu; each item runs SelectShowHighscore for its game type.
int SelectScores(void)
{
	int ret;

	SetupScores();
	scores_selection = 0;
	FESetMenu(scores_menufunc, SCORES_MENU_COUNT, 0);
	FEOpenCloseScreen(NULL, scores_textitems, 1);
	for (;;)
	{
		ReadInput();
		ret = HandleMenu(scores_menufunc, &scores_selection);
		if (ret != 0)
			break;
		DrawFrontend();
		DrawMenu(scores_textitems);
		EndFrame();
	}
	FEOpenCloseScreen(NULL, scores_textitems, 0);
	if (ret == -1)
		return 0;
	return ret;
}

// [0x1C80EC] [D] [A]
// Fills the menu labels.
// NOTE: [A] psx-pc: Carnage
void SetupScores(void)
{
	scores_textitems[0].text = gLanguageStrings[GTXT_HighScoresTitle];
	scores_textitems[1].text = gLanguageStrings[GTXT_Checkpoint];
	scores_textitems[2].text = gLanguageStrings[GTXT_TrailBlazer];
	scores_textitems[3].text = gLanguageStrings[GTXT_Survival];
	scores_textitems[4].text = gLanguageStrings[GTXT_DirtTrack];
	scores_textitems[5].text = gLanguageStrings[GTXT_Carnage];	/* [A] */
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
static int scores__checkpoint_choosefunc(void)
{
	int ret;

	FEOpenCloseScreen(NULL, scores_textitems, 0);
	highscore_type = GT_CHECKPOINT;
	ret = SelectShowHighscore();
	FEOpenCloseScreen(NULL, scores_textitems, 1);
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

	FEOpenCloseScreen(NULL, scores_textitems, 0);
	highscore_type = GT_TRAILBLAZER;
	ret = SelectShowHighscore();
	FEOpenCloseScreen(NULL, scores_textitems, 1);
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

	highscore_type = GT_SURVIVAL;
	FEOpenCloseScreen(NULL, scores_textitems, 0);
	ret = SelectShowHighscore();
	FEOpenCloseScreen(NULL, scores_textitems, 1);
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

	highscore_type = GT_DIRTTRACK;
	FEOpenCloseScreen(NULL, scores_textitems, 0);
	ret = SelectShowHighscore();
	FEOpenCloseScreen(NULL, scores_textitems, 1);
	return ret;
}

// [A]
static void scores__carnage_selfunc(int flag)
{
	scores_textitems[5].font = 1;
}

// [A]
static void scores__carnage_unselfunc(int flag)
{
	scores_textitems[5].font = 0;
}

// [A]
static int scores__carnage_choosefunc(void)
{
	int ret;

	highscore_type = GT_CARNAGE;
	FEOpenCloseScreen(NULL, scores_textitems, 0);
	ret = SelectShowHighscore();
	FEOpenCloseScreen(NULL, scores_textitems, 1);
	return ret;
}

// [0x1C832C] [D]
// NOTE: frontend (guess): unreferenced jump to SetupEnterPlayerName (AddScore
// calls the function directly); kept as the original one-instruction stub.
int SetupEnterPlayerName_stub(char *nameBuffer)
{
	return SetupEnterPlayerName(nameBuffer);
}

// [0x1C84C0] [D] [A]
// Draws the name entry characters with the Delete and Accept keys on a dark box.
// NOTE: [A] psx-pc: the POLY_F4 through the 2D drawing (FE_AddQuad); the primptr is not returned (no
// caller reads it).
char *DrawEnterNameKeys(int selectedChar)
{
	FE_QUAD q;

	DrawNameEntryChars(NAME_KEYS_X, NAME_KEYS_Y, NAME_KEYS_MAX_X, selectedChar, NAME_KEYS_FLAGS);
	if (selectedChar == NAME_KEY_DELETE)
		SetTextColour(255, 0, 0);
	PrintString(gLanguageStrings[GTXT_Delete], NAME_KEYS_X, NAME_KEYS_TEXT_Y);
	SetTextColour(255, 255, 255);
	if (selectedChar == NAME_KEY_ACCEPT)
		SetTextColour(255, 0, 0);
	PrintStringRightAligned(gLanguageStrings[GTXT_Accept], NAME_KEYS_ACCEPT_X, NAME_KEYS_TEXT_Y);
	SetTextColour(255, 255, 255);

	memset(&q, 0, sizeof(q));
	FE_SetQuadRect(&q, NAME_KEYS_BOX_X0, NAME_KEYS_BOX_Y0, NAME_KEYS_BOX_X1, NAME_KEYS_BOX_Y1);
	q.v[0].r = NAME_KEYS_BOX_GREY;
	q.v[0].g = NAME_KEYS_BOX_GREY;
	q.v[0].b = NAME_KEYS_BOX_GREY;
	q.flags = D2_SEMITRANS;
	FE_AddQuad(NAME_KEYS_BOX_OT, &q);
	return 0;
#if 0 // the PSX code
	POLY_F4 *poly;

	DrawNameEntryChars(NAME_KEYS_X, NAME_KEYS_Y, NAME_KEYS_MAX_X, selectedChar, NAME_KEYS_FLAGS);
	if (selectedChar == NAME_KEY_DELETE)
		SetTextColour(255, 0, 0);
	PrintString("Delete", NAME_KEYS_X, NAME_KEYS_TEXT_Y);
	SetTextColour(255, 255, 255);
	if (selectedChar == NAME_KEY_ACCEPT)
		SetTextColour(255, 0, 0);
	PrintStringRightAligned("Accept", NAME_KEYS_ACCEPT_X, NAME_KEYS_TEXT_Y);
	SetTextColour(255, 255, 255);

	poly = (POLY_F4 *)current->primptr;
	setPolyF4(poly);
	setSemiTrans(poly, 1);
	setRGB0(poly, NAME_KEYS_BOX_GREY, NAME_KEYS_BOX_GREY, NAME_KEYS_BOX_GREY);
	setXY4(poly, NAME_KEYS_BOX_X0, NAME_KEYS_BOX_Y0, NAME_KEYS_BOX_X1, NAME_KEYS_BOX_Y0,
		NAME_KEYS_BOX_X0, NAME_KEYS_BOX_Y1, NAME_KEYS_BOX_X1, NAME_KEYS_BOX_Y1);
	addPrimOT(current->ot, NAME_KEYS_BOX_OT, poly);
	current->primptr += sizeof(POLY_F4);
	return current->primptr;
#endif
}
