#include "driver.h"
/* Driver 1 PSX - player name entry.
   IDA folder: FRONTEND\NAME.C, functions 0x1C8330-0x1C84C8,
   data 0x1C0908-0x1D30EC.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"
#include "input.h"	/* [A] psx-pc: the characters typed */

/* 0x1CEE00: NOTE: IDA types this as one FE_TEXT (16 bytes) and calls the
   pointer at +0x18 "unk_1CEE18". It is in fact name_textitems[1].text, the
   "Name: %s" line SetupEnterPlayerName fills in; [2] is the terminator. */
static FE_TEXT name_textitems[3] =
{
	{ 40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 40, 380, 0, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },
	{ -1,  -1, 0, 0, 0, 0, NULL,          { 255, 255, 255, 255 } },
};

/* 0x1CEE30..0x1CEE61 and 0x1D30D8..0x1D30EB: the name-entry state is
   shared with GVARS.C's GetASCIIInput; it is defined here because the data
   block starts with name_textitems (PC name.c owns it). */
int name_length = 0;
char name_invalid_chars[3] = { '"', '\'', '`' };
char name_keyboard_layout[31] = "!o(p)q+r,s-t.u/v0w1x2y3z4l5m6n";
unsigned char name_navigation_pairs[5][2] =
{
	{ '!', '6' }, { '7', 'J' }, { 'K', 'Y' }, { 'Z', 'n' }, { 'o', 'z' },
};

int name_entry_char = 0;
char name_entry_buffer[8] = { 0 };
int name_repeat_timer = 0;

/* [A] psx-pc: the PC name screen (game6.4g/frontend/name.c) */
#define NAME_MAX_TYPED		7		/* HISCORE_ENTRY.name holds 7 and the end (the PC 10) */
#define NAME_FONT			2		/* the font of the high score tables, as the PC */
#define NAME_X				320
#define NAME_Y				200
#define NAME_KEYS_NAME_Y	380		/* the PSX "Name:" line, below the keys */
#define NAME_BLINK			10		/* frames of the cursor, the PC's blink_timer */
#define NAME_DEFAULT		gLanguageStrings[GTXT_Player]

/* [A] the title of the PC (lang.usa 120) */
static FE_TEXT name_pc_textitems[2] =
{
	{ 40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ -1,  -1, 0, 0, 0, 0, NULL,               { 255, 255, 255, 255 } },
};

/* [A] a character the font of the high score tables has */
static int NameCharTyped(int c)
{
	return c == ' ' || (c > ' ' && c < 127 && feFonts[NAME_FONT].chars[c].w != 0);
}

/* [0x1C8330] [D] [A]
   NOTE: [A] psx-pc: the name is typed on the keyboard as in the PC SetupEnterPlayerName (0x413680):
   the name centred with a blinking cursor ('-' as the PSX, the font has no '_'), Backspace
   deletes, Return accepts a name typed, Escape ends the entry, an empty name becomes the default
   one; a score is always entered (returns 1). The keyboard gives no buttons meanwhile
   (Input_SetTextMode). The name is up to 7 characters (the PC 10) and the default "Player" (the
   PC's "Anonymous" does not fit HISCORE_ENTRY). The PC cheat names (CheckCheatName) are left out.
   Kept for the game controller: its first button shows the PSX keys (GetASCIIInput,
   DrawEnterNameKeys), Accept accepts, triangle ends the entry as Escape. */
int SetupEnterPlayerName(char *nameBuffer)
{
	int blink;
	int cursor;
	int editing;
	int keys;
	int input;
	int ch;

	name_textitems[0].text = gLanguageStrings[GTXT_EnterNameTitle];
	name_pc_textitems[0].text = gLanguageStrings[GTXT_EnterYourNameTitle];

	blink = 0;
	cursor = 0;
	editing = 1;
	keys = 0;
	name_entry_char = 33;
	name_repeat_timer = 0;
	name_length = 0;
	memset(name_entry_buffer, 0, sizeof(name_entry_buffer));

	gFrontendScreen = 6;
	FEOpenCloseScreen(0, name_pc_textitems, 1);
	Input_SetTextMode(1);

	while (editing)
	{
		ReadInput();

		while (editing && (ch = Input_GetChar()) != 0)
		{
			if (ch == INPUT_CHAR_ESCAPE || (ch == INPUT_CHAR_RETURN && name_length > 0))
			{
				StartSound(0, 0, 2, gMasterVolume, 4096);
				editing = 0;
			}
			else if (ch == INPUT_CHAR_BACKSPACE)
			{
				if (name_length > 0)
				{
					StartSound(0, 0, 0, gMasterVolume, 4096);
					name_entry_buffer[--name_length] = 0;
				}
			}
			else if (ch > 0 && name_length < NAME_MAX_TYPED && NameCharTyped(ch))
			{
				StartSound(0, 0, 0, gMasterVolume, 4096);
				name_entry_buffer[name_length++] = (char)ch;
				name_entry_buffer[name_length] = 0;
			}
		}

		// the game controller
		if (editing && keys)
		{
			input = GetASCIIInput();
			name_entry_buffer[name_length] = 0;

			if (input != 0)
			{
				StartSound(0, 0, 2, gMasterVolume, 4096);
				editing = 0;
			}
		}
		else if (paddp != 0)
		{
			keys = 1;
		}

		if (--blink < 0)
		{
			blink = NAME_BLINK;
			cursor ^= 1;
		}

		DrawFrontend();
		DrawMenu(name_pc_textitems);

		FESetTextParams(NAME_X, keys ? NAME_KEYS_NAME_Y : NAME_Y, NAME_FONT, 2, 0);
		FEPrintString(name_entry_buffer);

		if (cursor)
		{
			// on from the end of the name
			feTextParams.justify = 0;
			FEPrintString("-");
		}

		if (keys)
			DrawEnterNameKeys(name_entry_char);

		EndFrame();
	}

	Input_SetTextMode(0);
	FEOpenCloseScreen(0, 0, 0);

	snprintf(nameBuffer, NAME_MAX_TYPED + 1, "%s", name_entry_buffer[0] != 0 ? name_entry_buffer : NAME_DEFAULT);

	return 1;
}
