// [A]
/* frontend/loadslot.c - [A] psx-pc: the slots of the saves to load in the frontend
 *
 * Not an original file. The PSX frontend loaded a saved game or replay from the memory card
 * (MCARD.BIN, CallMemoryCard 0 / 1); here the 8 slots of SAVES\GAMEn.BIN / REPLAYn.BIN are a menu
 * of the frontend, as the PC's Load Game screen lists its saves (frontend/config.c). */

#include "driver.h"
#include "frontend.h"
#include "../saves.h"
#include "loadslot.h"

#define LOADSLOT_TITLE_Y	160
#define LOADSLOT_TOP		205
#define LOADSLOT_STEP		28

static char loadslot_names[SAVE_SLOTS][SAVE_NAME_LENGTH + 8];
static int loadslot_saved[SAVE_SLOTS];
static int loadslot_selection;

// the title, the 8 slots, the end
static FE_TEXT loadslot_textitems[SAVE_SLOTS + 2];

static void loadslot_selfunc(int flag);
static void loadslot_unselfunc(int flag);
static int loadslot_choosefunc(void);

static FE_BUTTON loadslot_menufunc[SAVE_SLOTS];

// [A]
static void loadslot_selfunc(int flag)
{
	loadslot_textitems[1 + loadslot_selection].font = 1;
}

// [A]
static void loadslot_unselfunc(int flag)
{
	int i;

	for (i = 0; i < SAVE_SLOTS; i++)
		loadslot_textitems[1 + i].font = 0;
}

// [A]
// A slot with a save is chosen; an empty one does nothing.
static int loadslot_choosefunc(void)
{
	return loadslot_saved[loadslot_selection] ? 1 : 0;
}

// [A]
static void SetLoadSlotText(FE_TEXT *text, int y, char *string)
{
	text->x = 320;
	text->y = (short)y;
	text->font = 0;
	text->justify = 2;
	text->field_6 = 0;
	text->field_7 = 0;
	text->text = string;
	text->color.r = 255;
	text->color.g = 255;
	text->color.b = 255;
}

// [A]
// NOTE: [A] psx-pc: the slots of a kind of save (SAVE_KIND_*) as a frontend menu under the title:
// up / down choose, cross loads a saved slot, triangle goes back. The slot chosen, or -1.
int FE_SelectLoadSlot(int kind, char *title)
{
	char name[SAVE_NAME_LENGTH + 4];
	int ret;
	int i;

	SetLoadSlotText(&loadslot_textitems[0], LOADSLOT_TITLE_Y, title);

	for (i = 0; i < SAVE_SLOTS; i++)
	{
		loadslot_saved[i] = Saves_Check(kind, i, name);
		snprintf(loadslot_names[i], sizeof(loadslot_names[i]), "%d. %s", i + 1, loadslot_saved[i] ? name : gLanguageStrings[GTXT_Empty]);

		SetLoadSlotText(&loadslot_textitems[1 + i], LOADSLOT_TOP + i * LOADSLOT_STEP, loadslot_names[i]);

		loadslot_menufunc[i].selfunc = loadslot_selfunc;
		loadslot_menufunc[i].unselfunc = loadslot_unselfunc;
		loadslot_menufunc[i].choosefunc = loadslot_choosefunc;
		loadslot_menufunc[i].l = (unsigned char)i;
		loadslot_menufunc[i].r = (unsigned char)i;
		loadslot_menufunc[i].u = (unsigned char)(i == 0 ? SAVE_SLOTS - 1 : i - 1);
		loadslot_menufunc[i].d = (unsigned char)(i == SAVE_SLOTS - 1 ? 0 : i + 1);
	}

	SetLoadSlotText(&loadslot_textitems[SAVE_SLOTS + 1], -1, NULL);
	loadslot_textitems[SAVE_SLOTS + 1].x = -1;

	loadslot_selection = 0;
	FESetMenu(loadslot_menufunc, SAVE_SLOTS, 0);
	FEOpenCloseScreen(0, loadslot_textitems, 1);

	for (;;)
	{
		ReadInput();
		ret = HandleMenu(loadslot_menufunc, &loadslot_selection);

		if (ret != 0)
			break;

		DrawFrontend();
		DrawMenu(loadslot_textitems);
		EndFrame();
	}

	FEOpenCloseScreen(0, loadslot_textitems, 0);

	return ret == 1 ? loadslot_selection : -1;
}
