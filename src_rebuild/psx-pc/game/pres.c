#include "driver.h"
/* IDA folder: GAME\PRES.C, addresses 0x1CA270-0x1CA298.
   Driver 1 PSX - text colour fade (pres.c in the PC build).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include <SDL.h>		/* [A] SDL_GetBasePath */

/* Data in address order. */
char gFontFadeR;						/* 0x97680 */
char gFontFadeG;						/* 0x97681 */
char gFontFadeB;						/* 0x97682 */
/* fontclutid (0x97684) lies between, defined in text.c, and numLangStrings (0x97688), not here. */
int gFontFadeTick;						/* 0x9768C */
int gFontFadeTarget;					/* 0x97690 */

/* [A] psx-pc: the texts of the player as in the PC pres.c, one text a line, read by the numbers of language.h.
   The files are in the LANG folder next to the exe (psx-pc/LANG, copied there by the build). */
int gUserLanguage = LANGUAGE_USA;

char *GameLanguageNames[NUM_LANGUAGES] = { "ENG", "FRE", "GER", "SPA", "ITA", "USA" };

char *gLanguageStrings[MAX_LANGUAGE_TEXT];
char *gMissionStrings[MAX_LANGUAGE_TEXT];

static char *gLangStringBuffer = NULL;
static char *gMissionStringBuffer = NULL;

// [0x1CA270] [D]
void SetFade(char r, char g, char b, int frames)
{
	gFontFadeR = r;
	gFontFadeG = g;
	gFontFadeB = b;
	gFontFadeTarget = frames;
	gFontFadeTick = 0;
}

// [0x1CA298] [D]
int FadeTextToFadeColour(void)
{
	int r_delta;
	char r_step;
	int g_delta;
	int g_step;
	int b_delta;

	if ( gFontFadeTick == gFontFadeTarget )
	{
		SetTextColour(0, 0, 0);
		return 0;
	}

	r_delta = (gFontFadeR - gFontColour.r) * gFontFadeTick;
	r_step = (char)(r_delta / gFontFadeTarget);
	g_delta = (gFontFadeG - gFontColour.g) * gFontFadeTick;
	g_step = g_delta / gFontFadeTarget;
	b_delta = (gFontFadeB - gFontColour.b) * gFontFadeTick;
	SetTextColour(gFontColour.r + r_step, gFontColour.g + g_step, gFontColour.b + b_delta / gFontFadeTarget);
	++gFontFadeTick;
	return 1;
}

// [A]
// The name of a file of the LANG folder; kind is LANG or MISSION.
static void GetLanguageFileName(char *filename, int size, char *kind, int language)
{
	char *path;

	path = SDL_GetBasePath();
	snprintf(filename, size, "%sLANG\\%s.%s", path != NULL ? path : "", kind, GameLanguageNames[language]);
	SDL_free(path);
}

// [A]
// NOTE: as the PC one (game6.4g pres.c): the first language of GameLanguageNames which has a LANG file, USA
// when none has.
int DetectGameLanguage(void)
{
	char filename[512];
	FILE *fp;
	int i;

	for (i = 0; i < NUM_LANGUAGES; i++)
	{
		GetLanguageFileName(filename, sizeof(filename), "LANG", i);
		fp = fopen(filename, "rb");

		if (fp != NULL)
		{
			fclose(fp);
			return i;
		}
	}

	return LANGUAGE_USA;
}

// [A]
// Loads the texts of gUserLanguage.
void InitStringMng(void)
{
	char filename[512];
	int count;

	if (gUserLanguage < 0 || gUserLanguage >= NUM_LANGUAGES)
		gUserLanguage = LANGUAGE_USA;

	DeinitStringMng();

	GetLanguageFileName(filename, sizeof(filename), "LANG", gUserLanguage);
	count = InitStringLanguage(filename, 0);

	if (count != GTXT_COUNT)
		printWarning("%s: %d lines, the game has %d\n", filename, count, GTXT_COUNT);

	GetLanguageFileName(filename, sizeof(filename), "MISSION", gUserLanguage);
	count = InitStringLanguage(filename, 1);

	if (count != MTXT_COUNT)
		printWarning("%s: %d lines, the game has %d\n", filename, count, MTXT_COUNT);
}

// [A]
void DeinitStringMng(void)
{
	free(gLangStringBuffer);
	free(gMissionStringBuffer);

	gLangStringBuffer = NULL;
	gMissionStringBuffer = NULL;
}

// [0x5C68C] [D] [A]
// NOTE: [A] psx-pc: the PC function, for both files, in place of the PSX one, which reads DATA\LANG.ENG: no
// count in the first line, a text for each missing line. Gives the number of lines read.
int InitStringLanguage(char *filename, int mission)
{
	char **table;
	char *buffer;
	char *line;
	char *end;
	FILE *fp;
	long size;
	int count;
	int i;

	table = mission ? gMissionStrings : gLanguageStrings;

	for (i = 0; i < MAX_LANGUAGE_TEXT; i++)
		table[i] = mission ? "Mission.? missing!" : "Lang.? missing!";

	fp = fopen(filename, "rb");

	if (fp == NULL)
	{
		printError("Cannot open language file '%s'\n", filename);
		return 0;
	}

	fseek(fp, 0, SEEK_END);
	size = ftell(fp);
	fseek(fp, 0, SEEK_SET);

	buffer = (char *)malloc(size + 1);

	if (buffer == NULL)
	{
		fclose(fp);
		return 0;
	}

	size = (long)fread(buffer, 1, size, fp);
	buffer[size] = '\0';
	fclose(fp);

	if (mission)
		gMissionStringBuffer = buffer;
	else
		gLangStringBuffer = buffer;

	line = buffer;

	for (count = 0; count < MAX_LANGUAGE_TEXT && *line != '\0'; count++)
	{
		table[count] = line;

		end = line + strcspn(line, "\r\n");
		line = end;

		if (*line == '\r')
			line++;
		if (*line == '\n')
			line++;

		*end = '\0';
	}

	return count;
}
