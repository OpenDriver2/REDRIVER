// [A]
/*
 * saves.c - [A] psx-pc: the saves of the PC version in place of the memory card
 *
 * Not an original file. The PSX saved the game, the replays and the high scores to the memory
 * card (MCARD.BIN, CallMemoryCard); psx-pc saves them as the PC version did (game6.4g
 * frontend/config.c, flat/savegame.c, pause.c):
 * - SAVES\GAMEn.BIN, 8 slots with a name: the progress of the mission ladder (numCitiesOpen and
 *   mladder_index / level / flags of gSaveData), saved in the motel and the pause menu, loaded by
 *   Load Game of the frontend;
 * - SAVES\REPLAYn.BIN, 8 slots with a name: the replay buffer (REPLAY_SAVE_SIZE bytes), saved in
 *   the pause menu and the film director, loaded by the Replay screen;
 * - SAVES\SCORES.HI: the high score tables of gSaveData, loaded at the start and saved when a
 *   score is entered (no Load / Save Hi-Scores);
 * - SAVES\CARNAGE.HI: the tables of Carnage (gCarnageScores), which the PSX save does not have.
 * A file is a header (its kind and a checksum), the name and the data; the files are not the
 * PC's (the PSX content), so the kinds are not the PC's idents.
 */

#include <stdio.h>
#include <stddef.h>
#include <direct.h>

#include "driver.h"
#include "saves.h"
#include "input.h"
#include "game/draw2d.h"
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

#define SAVES_FOLDER		"SAVES"

#define SAVE_IDENT_GAME		0x47585350		// 'PSXG'
#define SAVE_IDENT_REPLAY	0x52585350		// 'PSXR'
#define SAVE_IDENT_SCORES	0x53585350		// 'PSXS'
#define SAVE_IDENT_CARNAGE	0x43585350		// 'PSXC'

typedef struct SAVE_HEADER
{
	int ident;
	int checksum;			// of the name and the data
	int size;				// of the data
	char name[SAVE_NAME_LENGTH + 4];
} SAVE_HEADER;

// the game progress of SAVES\GAMEn.BIN
typedef struct SAVE_GAME
{
	int numCitiesOpen;
	int mladder_index;
	int mladder_level;
	int mladder_flags;
} SAVE_GAME;

// [A]
static void Saves_FileName(char *buf, int size, int kind, int slot)
{
	snprintf(buf, size, SAVES_FOLDER "\\%s%d.BIN", kind == SAVE_KIND_GAME ? "GAME" : "REPLAY", slot + 1);
}

// [A]
static int Saves_Hash(const SAVE_HEADER *header, const void *data, int size)
{
	const unsigned char *p;
	unsigned int hash;
	int i;

	hash = 0x12345678;

	p = (const unsigned char *)header->name;
	for (i = 0; i < (int)sizeof(header->name); i++)
		hash = hash * 33 + p[i];

	p = (const unsigned char *)data;
	for (i = 0; i < size; i++)
		hash = hash * 33 + p[i];

	return (int)hash;
}

// [A]
// Writes a file: the header with the name, then the data.
static int Saves_Write(const char *filename, int ident, const char *name, const void *data, int size)
{
	SAVE_HEADER header;
	FILE *fp;
	int ok;

	memset(&header, 0, sizeof(header));
	header.ident = ident;
	header.size = size;
	strncpy(header.name, name, SAVE_NAME_LENGTH);
	header.checksum = Saves_Hash(&header, data, size);

	_mkdir(SAVES_FOLDER);

	fp = fopen(filename, "wb");

	if (!fp)
		return 0;

	ok = fwrite(&header, sizeof(header), 1, fp) == 1 && fwrite(data, 1, size, fp) == (size_t)size;
	fclose(fp);

	if (!ok)
		remove(filename);

	return ok;
}

// [A]
// Reads a file into data (size bytes at most; the rest cleared); 1 when it is a valid one of
// ident. name (may be NULL) gets its name, data may be NULL for the name only.
static int Saves_Read(const char *filename, int ident, char *name, void *data, int size)
{
	SAVE_HEADER header;
	FILE *fp;
	char *buf;
	int ok;

	fp = fopen(filename, "rb");

	if (!fp)
		return 0;

	ok = fread(&header, sizeof(header), 1, fp) == 1 && header.ident == ident &&
		header.size > 0 && header.size <= 0x100000;

	buf = NULL;

	if (ok)
	{
		buf = (char *)malloc(header.size);
		ok = buf && fread(buf, 1, header.size, fp) == (size_t)header.size &&
			Saves_Hash(&header, buf, header.size) == header.checksum;
	}

	fclose(fp);

	if (ok)
	{
		header.name[SAVE_NAME_LENGTH] = '\0';

		if (name)
			strcpy(name, header.name);

		if (data)
		{
			memset(data, 0, size);
			memcpy(data, buf, header.size < size ? header.size : size);
		}
	}

	free(buf);
	return ok;
}

// [A]
// 1 and the name (may be NULL) when the slot has a save of the kind.
int Saves_Check(int kind, int slot, char *name)
{
	char filename[64];

	Saves_FileName(filename, sizeof(filename), kind, slot);

	return Saves_Read(filename, kind == SAVE_KIND_GAME ? SAVE_IDENT_GAME : SAVE_IDENT_REPLAY, name, NULL, 0);
}

// [A]
// The progress of the mission ladder in gSaveData into SAVES\GAMEn.BIN.
int Saves_SaveGame(int slot, const char *name)
{
	SAVE_GAME game;
	char filename[64];

	memset(&game, 0, sizeof(game));
	game.numCitiesOpen = gSaveData.numCitiesOpen;
	game.mladder_index = gSaveData.mladder_index;
	game.mladder_level = gSaveData.mladder_level;
	game.mladder_flags = gSaveData.mladder_flags;

	Saves_FileName(filename, sizeof(filename), SAVE_KIND_GAME, slot);

	return Saves_Write(filename, SAVE_IDENT_GAME, name, &game, sizeof(game));
}

// [A]
// SAVES\GAMEn.BIN into the progress of data (gCardBuffer, as the memory card load filled it);
// its high scores are those of gSaveData.
int Saves_LoadGame(int slot, SAVE_DATA *data)
{
	SAVE_GAME game;
	char filename[64];

	Saves_FileName(filename, sizeof(filename), SAVE_KIND_GAME, slot);

	if (!Saves_Read(filename, SAVE_IDENT_GAME, NULL, &game, sizeof(game)))
		return 0;

	*data = gSaveData;
	data->numCitiesOpen = game.numCitiesOpen;
	data->mladder_index = game.mladder_index;
	data->mladder_level = game.mladder_level;
	data->mladder_flags = game.mladder_flags;

	return 1;
}

// [A]
int Saves_SaveReplay(int slot, const char *name, const void *data, int size)
{
	char filename[64];

	Saves_FileName(filename, sizeof(filename), SAVE_KIND_REPLAY, slot);

	return Saves_Write(filename, SAVE_IDENT_REPLAY, name, data, size);
}

// [A]
int Saves_LoadReplay(int slot, void *data, int size)
{
	char filename[64];

	Saves_FileName(filename, sizeof(filename), SAVE_KIND_REPLAY, slot);

	return Saves_Read(filename, SAVE_IDENT_REPLAY, NULL, data, size);
}

// the high score tables of gSaveData
#define SCORES_OFFSET	offsetof(SAVE_DATA, survival)
#define SCORES_SIZE		(offsetof(SAVE_DATA, checksum) - offsetof(SAVE_DATA, survival))

// [A]
// SAVES\SCORES.HI into the tables of gSaveData; they stay the defaults without it.
void Saves_LoadScores(void)
{
	char tables[SCORES_SIZE];

	if (Saves_Read(SAVES_FOLDER "\\SCORES.HI", SAVE_IDENT_SCORES, NULL, tables, SCORES_SIZE))
		memcpy((char *)&gSaveData + SCORES_OFFSET, tables, SCORES_SIZE);

	Saves_Read(SAVES_FOLDER "\\CARNAGE.HI", SAVE_IDENT_CARNAGE, NULL, gCarnageScores, sizeof(gCarnageScores));
}

// [A]
void Saves_SaveScores(void)
{
	Saves_Write(SAVES_FOLDER "\\SCORES.HI", SAVE_IDENT_SCORES, "", (char *)&gSaveData + SCORES_OFFSET, SCORES_SIZE);
	Saves_Write(SAVES_FOLDER "\\CARNAGE.HI", SAVE_IDENT_CARNAGE, "", gCarnageScores, sizeof(gCarnageScores));
}

//------------------------------------------------------------------------------------------
// the slots screen in the game font (the PSX 512 x 240 screen of the game text)

// on the 640 x 480 of the PC HUD (D2_SetHud): the PC positions (pause.c savereplay_menu, flat/savegame.c)
#define SLOTS_TITLE_Y		110
#define SLOTS_TOP			160
#define SLOTS_STEP			25
#define SLOTS_X				190
#define SLOTS_NAME_X		230
#define SAVE_NAME_TYPED		15		// the characters typed, as the PC's gamename_index < 15
#define SLOTS_BLINK			10		// frames of the cursor, as the PC's underscore_delay

// [A]
// A character of a name: the ones the game font has.
static int Saves_NameChar(int c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
		c == ' ' || c == '.' || c == '-' || c == '!' || c == '?';
}

// [A]
// NOTE: [A] psx-pc: the PC slots screen (flat/savegame.c DoMotelSavegame, pause.c Save Replay) in
// the game font: up / down choose a slot (red), cross (Return) starts its name (a saved one's name
// is kept to edit; the slot turns white, a blinking '.' is the cursor, up to 15 characters), typed
// on the keyboard, which gives no buttons meanwhile (Input_SetTextMode); Return saves a name typed,
// Escape stops the name and reads the names again, as the PC. Added for the game controller:
// cross saves too, an empty name as "Game n" / "Replay n", triangle stops the name. Triangle
// (Escape) leaves. The PC's click sound (PlayMotelClickSound) has no PSX sample.
int Saves_SelectSaveSlot(int kind, const void *data, int size, void (*frame_start)(void), void (*frame_end)(void))
{
	char names[SAVE_SLOTS][SAVE_NAME_LENGTH + 4];
	int saved[SAVE_SLOTS];
	char line[64];
	int selection;
	int editing;
	int length;
	int blink;
	int cursor;
	int written;
	int ch;
	int i;

	for (i = 0; i < SAVE_SLOTS; i++)
	{
		saved[i] = Saves_Check(kind, i, names[i]);

		if (!saved[i])
			snprintf(names[i], sizeof(names[i]), "%s", gLanguageStrings[GTXT_Empty]);
	}

	selection = 0;
	editing = 0;
	length = 0;
	blink = SLOTS_BLINK;
	cursor = 0;
	written = 0;

	for (;;)
	{
		frame_start();

		if (editing)
		{
			ch = Input_GetChar();

			// the PC: Return saves a name typed (an empty one stays to type); the game controller,
			// which cannot type, saves on cross with "Game n" / "Replay n" for an empty name
			if ((paddp & 0x40) != 0 && length == 0)
			{
				length = snprintf(names[selection], SAVE_NAME_TYPED + 1, "%.12s %d", kind == SAVE_KIND_GAME ? gLanguageStrings[GTXT_Game] : gLanguageStrings[GTXT_Replay], selection + 1);
			}

			if ((ch == INPUT_CHAR_RETURN || (paddp & 0x40) != 0) && length > 0)
			{
				if (kind == SAVE_KIND_GAME)
					saved[selection] = Saves_SaveGame(selection, names[selection]);
				else
					saved[selection] = Saves_SaveReplay(selection, names[selection], data, size);

				written |= saved[selection];
				editing = 0;
				Input_SetTextMode(0);

				if (!saved[selection])
					snprintf(names[selection], sizeof(names[selection]), "%s", gLanguageStrings[GTXT_Empty]);
			}
			else if (ch == INPUT_CHAR_ESCAPE || (paddp & 0x10) != 0)
			{
				// the PC: the names are read again (GetSaveGameNames)
				editing = 0;
				Input_SetTextMode(0);

				for (i = 0; i < SAVE_SLOTS; i++)
				{
					saved[i] = Saves_Check(kind, i, names[i]);

					if (!saved[i])
						snprintf(names[i], sizeof(names[i]), "%s", gLanguageStrings[GTXT_Empty]);
				}
			}
			else if (ch == INPUT_CHAR_BACKSPACE)
			{
				if (length > 0)
					names[selection][--length] = '\0';
			}
			else if (ch > 0 && Saves_NameChar(ch) && length < SAVE_NAME_TYPED)
			{
				names[selection][length++] = (char)ch;
				names[selection][length] = '\0';
			}
		}
		else if ((paddp & 0x10) != 0)
		{
			break;
		}
		else if ((paddp & 0x1000) != 0)
		{
			selection = selection == 0 ? SAVE_SLOTS - 1 : selection - 1;
		}
		else if ((paddp & 0x4000) != 0)
		{
			selection = selection == SAVE_SLOTS - 1 ? 0 : selection + 1;
		}
		else if ((paddp & 0x40) != 0)
		{
			editing = 1;
			length = saved[selection] ? (int)strlen(names[selection]) : 0;

			if (!saved[selection])
				names[selection][0] = '\0';

			Input_SetTextMode(1);
		}

		if (--blink < 0)
		{
			blink = SLOTS_BLINK;
			cursor ^= 1;
		}

		D2_SetHud(D2_HUD_CENTRE);

		SetTextColour(255, 255, 255);
		PrintStringCentred(kind == SAVE_KIND_GAME ? gLanguageStrings[GTXT_SaveGame] : gLanguageStrings[GTXT_SaveReplay], SLOTS_TITLE_Y);

		for (i = 0; i < SAVE_SLOTS; i++)
		{
			// the PC: the slot is red under the cursor, white while its name is typed
			if (i == selection && !editing)
				SetTextColour(255, 0, 0);
			else
				SetTextColour(255, 255, 255);

			sprintf(line, "%d.", i + 1);
			PrintString(line, SLOTS_X, SLOTS_TOP + i * SLOTS_STEP);

			if (editing && i == selection && cursor)
				sprintf(line, "%s.", names[i]);
			else
				sprintf(line, "%s", names[i]);

			PrintString(line, SLOTS_NAME_X, SLOTS_TOP + i * SLOTS_STEP);
		}

		D2_SetHud(D2_HUD_OFF);

		if (frame_end)
			frame_end();
	}

	return written;
}

// [A]
// The frame of the slots screen over the paused game, as the pause menu's (ShowPauseMenu: the
// game drawn by DrawGame, the text printed after it shows in the next frame).
void Saves_GameFrameStart(void)
{
	DrawGame();
}
