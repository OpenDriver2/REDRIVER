#include "driver.h"
/* Driver 1 PSX - name-entry keyboard input (GetASCIIInput).
   IDA folder: FRONTEND\GVARS.C, function 0x1C8640-0x1C8CD8,
   data 0x1CEE30-0x1D30EC (owned by NAME.C).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"

/* [A]
   NOTE: added helper - Hex-Rays repeats the same "glyph has a width and is not
   excluded punctuation" test five times in GetASCIIInput. Factoring it out
   does not change the input handling. */
static int name_char_valid(int c)
{
	int i;

	if (GetCharWidth(AsciiTable[c]) == 0)
		return 0;
	for (i = 0; i < 3; ++i)
	{
		if (name_invalid_chars[i] == c)
			return 0;
	}
	return 1;
}

/* [0x1C8640] [D] */
int GetASCIIInput(void)
{
	int result;
	int timer;
	int found;
	int i;
	int keep_going;
	unsigned char *pair;

	result = 0;
	if ((padd & 0x2000) != 0)
	{
		if (name_repeat_timer > 0)
			goto dec_timer;
		found = 0;
		pair = (unsigned char *)name_navigation_pairs;
		for (i = 0; i < 5; ++i, pair += 2)
		{
			if (name_entry_char == pair[1])
			{
				found = 1;
				name_entry_char = pair[0];
			}
			name_repeat_timer = 8;
		}
		if (found)
			goto dec_timer;
		if (name_entry_char == 129)
		{
			name_entry_char = 128;
			goto reset_timer;
		}
		if (name_entry_char != 128)
		{
			int old_char = name_entry_char;

			++name_entry_char;
			if (old_char + 1 >= 130)
				name_entry_char = 0;
			if (name_entry_char < 128)
			{
				while (!name_char_valid(name_entry_char))
				{
					if (++name_entry_char >= 129)
					{
						name_entry_char = 129;
						goto reset_timer;
					}
				}
			}
			goto reset_timer;
		}
		name_entry_char = 129;
		goto reset_timer;
	}
	if (padd < 0)
	{
		if (name_repeat_timer > 0)
			goto dec_timer;
		found = 0;
		pair = (unsigned char *)name_navigation_pairs;
		for (i = 0; i < 5; ++i, pair += 2)
		{
			if (name_entry_char == pair[0])
			{
				found = 1;
				name_entry_char = pair[1];
			}
			name_repeat_timer = 8;
		}
		if (found)
			goto dec_timer;
		if (name_entry_char == 129)
		{
			name_entry_char = 128;
			goto reset_timer;
		}
		if (name_entry_char != 128)
		{
			int old_char = name_entry_char;

			--name_entry_char;
			if (old_char - 1 < 0)
				name_entry_char = 129;
			if (name_entry_char < 128)
			{
				while (!name_char_valid(name_entry_char))
				{
					if (--name_entry_char < 0)
					{
						name_entry_char = 129;
						goto reset_timer;
					}
				}
			}
			goto reset_timer;
		}
		name_entry_char = 129;
		goto reset_timer;
	}
	if ((padd & 0x4000) != 0)
	{
		if (name_repeat_timer > 0)
			goto dec_timer;
		found = 0;
		for (i = 0; i < 15; ++i)
		{
			if (name_entry_char == name_keyboard_layout[i * 2 + 1])
			{
				/* 'o'..'t' go to the space marker, 'l'..'n' to the row above,
				   'u'..'z' to the end marker (unsigned range test, sltiu). */
				if ((unsigned int)(name_entry_char - 111) >= 6)
					name_entry_char = name_entry_char < 112 ? name_keyboard_layout[i * 2] : 129;
				else
					name_entry_char = 128;
				found = 1;
			}
			name_repeat_timer = 8;
		}
		if (found)
			goto dec_timer;
		if (name_entry_char == 128)
			name_entry_char = 33;
		else if (name_entry_char == 129)
			name_entry_char = 54;
		else
		{
			keep_going = 1;
			i = 0;
			do
			{
				++i;
				++name_entry_char;
				for (;;)
				{
					if (name_char_valid(name_entry_char))
					{
						keep_going = i < 15;
						break;
					}
					if (++name_entry_char >= 129)
					{
						name_entry_char = 129;
						keep_going = i < 15;
						break;
					}
				}
			} while (keep_going);
		}
		goto reset_timer;
	}
	if ((padd & 0x1000) != 0)
	{
		if (name_repeat_timer > 0)
			goto dec_timer;
		found = 0;
		for (i = 0; i < 15; ++i)
		{
			if (name_entry_char == name_keyboard_layout[i * 2])
			{
				found = 1;
				name_entry_char = name_keyboard_layout[i * 2 + 1];
			}
			name_repeat_timer = 8;
		}
		if (!found)
		{
			i = 15;
			if (name_entry_char == 128)
				name_entry_char = 111;
			else if (name_entry_char == 129)
				name_entry_char = 122;
			else
			{
				do
				{
					--i;
					--name_entry_char;
					for (;;)
					{
						if (name_char_valid(name_entry_char))
							break;
						if (--name_entry_char < 0)
						{
							name_entry_char = 129;
							break;
						}
					}
				} while (i > 0);
			}
		}
		goto reset_timer;
	}
	if ((paddp & 0x10) != 0)
	{
		result = -1;
	}
	else if ((paddp & 0x40) != 0)
	{
		if (name_entry_char == 129)
		{
			result = 1;
		}
		else if (name_entry_char == 128)
		{
			if (name_length > 0)
				name_entry_buffer[name_length--] = 32;
		}
		else if (name_length < 6)
		{
			name_entry_buffer[name_length++] = name_entry_char;
		}
	}
	goto dec_timer;

reset_timer:
	name_repeat_timer = 8;
dec_timer:
	timer = name_repeat_timer - 1;
	name_repeat_timer = timer;
	if (timer < 0)
		name_repeat_timer = 0;
	return result;
}
