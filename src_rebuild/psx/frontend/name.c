#include "driver.h"
/* Driver 1 PSX - player name entry.
   IDA folder: FRONTEND\NAME.C, functions 0x1C8330-0x1C84C8,
   data 0x1C0908-0x1D30EC.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"

/* Other-file symbols. */

/* Strings (0x1C0908..0x1C091D), in address order. */

/* 0x1CEE00: NOTE: IDA types this as one FE_TEXT (16 bytes) and calls the
   pointer at +0x18 "unk_1CEE18". It is in fact name_textitems[1].text; the
   second (zeroed) item terminates the DrawMenu loop below. */
static FE_TEXT name_textitems[2] =
{
	{ 40, 150, 0, 0, 0, 0, "Enter Name:", { 255, 255, 255, 255 } },
	{  0,   0, 0, 0, 0, 0, NULL,       { 255, 255, 255, 255 } },
};

/* 0x1CEE30..0x1CEE61 and 0x1D30D8..0x1D30EB: the name-entry state is
   shared with GVARS.C's GetASCIIInput; it is defined here because the data
   block starts with name_textitems (PC name.c owns it). */
int name_length = 0;
char name_invalid_chars[3] = { '"', '`', '\'' };
unsigned char name_cursor_blink = 0;
char name_keyboard_layout[31] = "!o(p)q+r,s-t.u/v0w1x2y3z4l5m6n";
unsigned char name_navigation_pairs[5][2] =
{
	{ '!', '6' }, { '7', 'J' }, { 'K', 'Y' }, { 'Z', 'n' }, { 'o', 'z' },
};

int name_entry_char = 0;
char name_entry_buffer[8] = { 0 };
int name_repeat_timer = 0;

/* NOTE: IDA calls the seven bytes after name_entry_buffer[0]
   "name_entry_buffer_tail" (0x1D30E1); in the binary they are simply
   &name_entry_buffer[1], so keep that alias rather than a second array. */
#define name_entry_buffer_tail (name_entry_buffer + 1)

/* [0x1C8330] [D] */
int SetupEnterPlayerName(char *nameBuffer)
{
	int blink_counter;
	int input;
	int next_counter;
	char buffer[128];

	blink_counter = 0;
	name_entry_char = 33;
	name_repeat_timer = 0;
	for (;;)
	{
		ReadInput();
		input = GetASCIIInput();
		if (input != 0)
			break;
		sprintf(buffer, "Name: %s ", name_entry_buffer);
		next_counter = blink_counter + 1;
		if (next_counter >= 33)
		{
			next_counter = 0;
			name_cursor_blink ^= 1;
		}
		if (name_length < 6)
		{
			name_entry_buffer[name_length] = name_cursor_blink == 1 ? 45 : 0;
			name_entry_buffer_tail[name_length] = 0;
		}
		name_textitems[1].text = buffer;
		DrawMenu(name_textitems);
		blink_counter = next_counter + 1;
		DrawEnterNameKeys(name_entry_char);
		DrawFrontend();
		EndFrame();
	}
	if (input == -1)
		return 0;
	name_entry_buffer[name_length] = 0;
	strcpy(nameBuffer, name_entry_buffer);
	return input;
}
