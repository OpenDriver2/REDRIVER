#include "driver.h"
/* IDA folder: GAME\TEXT.C, addresses 0x5C68C-0x5D8B4.
   Driver 1 PSX - language strings, font loading and text drawing.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */
#include "game/draw2d.h"		/* [A] psx-pc: the 2D through Glide */

#define SPACE_WIDTH			6		/* a space advances the pen this far */
#define FONT_PAGE_X			960		/* FONT2.FNT: the 64x53 font image at VRAM 960,459 */
#define FONT_PAGE_Y			459
#define FONT_PAGE_W			64
#define FONT_PAGE_H			53		/* fontinfo y is counted from 512 - 53 */
#define FONT_CLUT_COLOURS	16
#define MAX_LANG_STRINGS	164
#define LANG_BUFFER_SIZE	2500
#define NAME_ENTRY_CHARS	124
#define NAME_ENTRY_STEP		16

/* [A] psx-pc: the height of a texel of the text to its width, as on the PC (D2_SetTextLine). The PSX
   texels are 1.6 times higher than wide on a 4:3 screen. The PC font is the same one of the same width;
   its capitals are 14.3 of 480 lines high, here they were 22. */
#define FONT_ASPECT			1.04f
#define FONT_MIDDLE			5.5f	/* of the 11 lines of a capital */

/* [A] psx-pc: the text on the HUD space (D2_SetHud, 640 x 480): the sizes of a texel which give the
   PSX glyphs the size of the PC ones, and where the PC glyphs start in their cell, measured in the
   PC FONT and BIG textures and in FONT2.FNT and DIGIT. So a PC position puts the text where the PC
   has it. HUD_FONT_W, HUD_FONT_H, HUD_FONT_STEP and HUD_FONT_TOP are in text.h */
#define HUD_SCREEN_W		640
/* the big digits are narrower and smaller than the PC ones (36 x 37 for a '0', here 29 x 34): the
   width of the PSX screen, 1.17 times as high, the steps of the PSX */
#define HUD_DIGIT_W			1.25f
#define HUD_DIGIT_H			1.46f
#define HUD_DIGIT_TOP		3.0f
#define DIGIT_STEP			26
#define COLON_STEP			14

#define HUD_LINE_STEP		25.0f	/* the lines of the PC menus */

/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x8B6EC: u offset and width of the digits 0-9, '/' and ':' in the digit texture */
FONT_DIGIT fontDigit[12] =
{
	{ 4, 24 }, { 28, 22 }, { 52, 24 }, { 78, 24 }, { 104, 24 }, { 128, 22 },
	{ 6, 24 }, { 32, 24 }, { 58, 24 }, { 84, 24 }, { 112, 18 }, { 132, 12 },
};
char *LanguageFileName = "DATA\\LANG.ENG";	/* 0x96E30 */
int gFontOTIndex;						/* 0x96E34 */
/* int: LoadFont stores fontclutid and fonttpage with sw; the readers load the low half (lhu) */
int fontclutid;							/* 0x97684 */
int numLangStrings;						/* 0x97688 */
int fonttpage;							/* 0x97694 */
CVECTOR gFontColour;					/* 0x97698 */
// NOTE: guess, an unreferenced word between gFontColour and gLangStringBuffer
static int text_unused_9769C;			/* 0x9769C */
char *gLangStringBuffer;				/* 0x976A0 */
OUT_FONTINFO fontinfo[128];				/* 0xBF2EC */
unsigned char AsciiTable[256];			/* 0xBF6EC */
char *gLangBuffer[164];					/* 0xBF7EC */

// [A]
// A POLY_FT4 of a font glyph: the PSX setXY4 / setUV4 corners (0 top left, 1 top right,
// 2 bottom left, 3 bottom right) of the glyph rectangle.
static void FontGlyphQuad(D2_VERT *v, int x0, int y0, int x1, int y1, OUT_FONTINFO *fontInfo, unsigned char r, unsigned char g, unsigned char b)
{
	int i;

	for (i = 0; i < 4; i++)
	{
		v[i].x = (short)((i & 1) ? x1 : x0);
		v[i].y = (short)((i & 2) ? y1 : y0);
		v[i].u = (unsigned char)(fontInfo->x + ((i & 1) ? fontInfo->width : 0));
		v[i].v = (unsigned char)(fontInfo->y + ((i & 2) ? fontInfo->height : 0) - 53);
		v[i].r = r;
		v[i].g = g;
		v[i].b = b;
		v[i].pad = 0;
	}
}

// [0x5C68C] [D]
// Loads the language file and splits it into gLangBuffer: the first line is skipped, each line
// ends at '\n' and is cut after its last character >= 0x15 (drops a trailing '\r').
void InitStringLanguage(void)
{
	unsigned char *cursor;
	unsigned char *last;
	char **line;
	int i;

	gLangStringBuffer = mallocptr;
	Loadfile(LanguageFileName, mallocptr);
	numLangStrings = MAX_LANG_STRINGS;
	mallocptr += LANG_BUFFER_SIZE;

	cursor = (unsigned char *)gLangStringBuffer + 1;

	if (*gLangStringBuffer != '\n')
	{
		while (*cursor++ != '\n')
			;
	}

	if (numLangStrings > MAX_LANG_STRINGS)
		printf("too many lines!\n");

	for (i = 0, line = gLangBuffer; i < numLangStrings; i++, line++)
	{
		*line = (char *)cursor;
		last = cursor;

		if (*cursor != '\n')
		{
			do
			{
				if (*cursor >= 0x15)
					last = cursor;
			}
			while (*++cursor != '\n');
		}

		cursor++;
		last[1] = 0;
	}
}

// [0x5C7D0] [D]
void SetTextColour(unsigned char red, unsigned char green, unsigned char blue)
{
	gFontColour.r = red;
	gFontColour.g = green;
	gFontColour.b = blue;
}

// [A]
// width of the PSX text on the space it is drawn on (D2_SetHud).
static int TextWidth(int width)
{
	if (D2_GetHud() == D2_HUD_OFF)
		return width;

	return (int)(width * HUD_FONT_STEP + 0.5f);
}

// [0x5C7EC] [D] [A]
// NOTE: [A] psx-pc: in HUD pixels with D2_SetHud, as the two functions below
int StringWidth(unsigned char *string)
{
	int width;
	int chr;

	width = 0;

	while ((chr = *string++) != 0)
	{
		if (chr == ' ')
			width += SPACE_WIDTH;
		else if (AsciiTable[chr] != 255)
			width += fontinfo[AsciiTable[chr]].width;
	}

	return TextWidth(width);
}

// [0x5C864] [D] [A]
// StringWidth inlined
void PrintStringRightAligned(char *pString, int x, int y)
{
	unsigned char *next;
	int width;
	int chr;

	width = 0;
	next = (unsigned char *)pString;

	while ((chr = *next++) != 0)
	{
		if (chr == ' ')
			width += SPACE_WIDTH;
		else if (AsciiTable[chr] != 255)
			width += fontinfo[AsciiTable[chr]].width;
	}

	PrintString(pString, x - TextWidth(width), y);
}

// [0x5C8F4] [D] [A]
// StringWidth inlined; centred on the 512 pixels wide screen
// NOTE: [A] psx-pc: on the 640 of the HUD with D2_SetHud
void PrintStringCentred(char *pString, short y)
{
	unsigned char *next;
	int width;
	int chr;

	width = 0;
	next = (unsigned char *)pString;

	while ((chr = *next++) != 0)
	{
		if (chr == ' ')
			width += SPACE_WIDTH;
		else if (AsciiTable[chr] != 255)
			width += fontinfo[AsciiTable[chr]].width;
	}

	PrintString(pString, ((D2_GetHud() != D2_HUD_OFF ? HUD_SCREEN_W : 512) - TextWidth(width)) >> 1, y);
}

// [0x5C99C] [D] [A]
// FONT2.FNT: the glyph count, fontinfo (8 bytes a glyph), AsciiTable, a 16-colour clut, the image.
// NOTE: [A] psx-pc: the CLUT and the font image go to the texture store (LoadClutImage,
// LoadTPageImage, Engine/3dfx/tset.c) instead of LoadImage; DrawSync left out.
void LoadFont(void)
{
	int infoBytes;
	char *asciiStart;
	unsigned short *clutData;
	int i;
	RECT16 rect;

	Loadfile("GFX\\FONT2.FNT", font_buffer);

	infoBytes = 8 * *(int *)font_buffer;
	memcpy(fontinfo, font_buffer + 4, infoBytes);

	asciiStart = font_buffer + 4 + infoBytes;
	memcpy(AsciiTable, asciiStart, sizeof(AsciiTable));

	clutData = (unsigned short *)(asciiStart + sizeof(AsciiTable));
	fontclutid = GetClut(fontclutpos.x, fontclutpos.y);

	// no semi-transparency, except in colours 5 and 13; colour 10 is transparent
	for (i = 0; i < FONT_CLUT_COLOURS; i++)
		clutData[i] &= 0x7FFF;

	clutData[10] = 0;
	clutData[5] |= 0x8000;
	clutData[13] |= 0x8000;

	LoadClutImage(&fontclutpos, clutData);

	rect.x = FONT_PAGE_X;
	rect.y = FONT_PAGE_Y;
	rect.w = FONT_PAGE_W;
	rect.h = FONT_PAGE_H;
	fonttpage = GetTPage(0, 0, FONT_PAGE_X, FONT_PAGE_Y);

	LoadTPageImage(&rect, clutData + FONT_CLUT_COLOURS);
#if 0 // the PSX code
	int infoBytes;
	char *asciiStart;
	unsigned short *clutData;
	int i;
	RECT16 rect;

	Loadfile("GFX\\FONT2.FNT", font_buffer);

	infoBytes = 8 * *(int *)font_buffer;
	memcpy(fontinfo, font_buffer + 4, infoBytes);

	asciiStart = font_buffer + 4 + infoBytes;
	memcpy(AsciiTable, asciiStart, sizeof(AsciiTable));

	clutData = (unsigned short *)(asciiStart + sizeof(AsciiTable));
	fontclutid = GetClut(fontclutpos.x, fontclutpos.y);

	// no semi-transparency, except in colours 5 and 13; colour 10 is transparent
	for (i = 0; i < FONT_CLUT_COLOURS; i++)
		clutData[i] &= 0x7FFF;

	clutData[10] = 0;
	clutData[5] |= 0x8000;
	clutData[13] |= 0x8000;

	LoadImage(&fontclutpos, (u_long *)clutData);

	rect.x = FONT_PAGE_X;
	rect.y = FONT_PAGE_Y;
	rect.w = FONT_PAGE_W;
	rect.h = FONT_PAGE_H;
	fonttpage = GetTPage(0, 0, FONT_PAGE_X, FONT_PAGE_Y);

	LoadImage(&rect, (u_long *)(clutData + FONT_CLUT_COLOURS));
	DrawSync(0);
#endif
}

// [0x5CB68] [D] [A]
// Sets the semi-transparency bit of colour i where bit i + 1 of mask is set, clears it in the
// others, and makes colour 'transparent' fully transparent.
// NOTE: [A] psx-pc: the CLUT is read from the texture store (GetClutData) instead of StoreImage2 and
// put back with LoadClutImage instead of LoadClut2; the result is the CLUT id LoadClut2 returns.
int SetCLUT16Flags(unsigned short clutId, unsigned short mask, unsigned char transparent)
{
	unsigned short clut[16];
	int clutX;
	int clutY;
	RECT16 rect;
	int i;

	clutX = 16 * (clutId & 0x3F);
	clutY = clutId >> 6;
	rect.x = clutX;
	rect.y = clutY;
	rect.w = 16;
	rect.h = 1;
	memcpy(clut, GetClutData(clutId), sizeof(clut));	/* StoreImage2(&rect, clut) */
	for ( i = 1; i <= 16; ++i )
	{
		if ( (mask >> i) & 1 )
			clut[i - 1] |= 0x8000;
		else
			clut[i - 1] &= 0x7FFF;
	}
	clut[transparent] = 0;
	LoadClutImage(&rect, clut);		/* LoadClut2(clut, clutX, clutY) */
	return GetClut(clutX, clutY);
#if 0 // the PSX code
	unsigned short clut[16];
	int clutX;
	int clutY;
	RECT16 rect;
	int i;

	clutX = 16 * (clutId & 0x3F);
	clutY = clutId >> 6;
	rect.x = clutX;
	rect.y = clutY;
	rect.w = 16;
	rect.h = 1;
	StoreImage2(&rect, (u_long *)clut);

	for (i = 1; i <= 16; i++)
	{
		if ((mask >> i) & 1)
			clut[i - 1] |= 0x8000;
		else
			clut[i - 1] &= 0x7FFF;
	}

	clut[transparent] = 0;
	return LoadClut2((u_long *)clut, clutX, clutY);
#endif
}

// [0x5CC68] [D] [A]
// One semi-transparent SPRT a glyph; unknown characters are drawn as '?'. With gShowMap the
// glyphs are drawn at once (DrawPrim), else added to OT entry 0.
// NOTE: [A] psx-pc: drawn through Glide (game/draw2d.c): each SPRT is a D2_AddSprite at OT index 0
// (DrawPrim with gShowMap: D2_DRAWPRIM), the off-screen POLY_FT3 that sets the font tpage a
// D2_AddDrawMode. The current == 0 test (no draw buffers yet) is left out: the PC drawing has no DB.
// NOTE: [A] psx-pc: the glyphs are as high as the PC ones (FONT_ASPECT), in the middle of their line;
// so in PrintStringFeature and DrawNameEntryChars. With D2_SetHud x, y and the result are those of the
// PC HUD (640 x 480), the glyphs as large as the PC ones.
int PrintString(char *string, int x, int y)
{
	unsigned int index;
	unsigned int chr;
	int width;
	int total;
	int advance;
	int length;
	int i;
	int showMap = gShowMap;
	char *next;
	float scaleX, scaleY;
	float step;
	float top;

	if ( D2_GetHud() != D2_HUD_OFF )
	{
		scaleX = HUD_FONT_W;
		scaleY = HUD_FONT_H;
		step = HUD_FONT_STEP;
		top = y + HUD_FONT_TOP;
	}
	else
	{
		scaleX = 1.0f;
		scaleY = 1.0f;
		step = 1.0f;
		top = (float)y;
		D2_SetTextLine(y + FONT_MIDDLE, FONT_ASPECT);
	}

	total = 0;

	for ( next = string; (chr = (unsigned char)*next) != 0; next++ )
	{
		index = AsciiTable[chr];
		if ( index == 255 )
			index = AsciiTable[63];

		total += chr == 32 ? 6 : fontinfo[index].width;
	}

	/* [A] each glyph is drawn over the shadow of the one before it, which it overlaps on the HUD space:
	   from the last glyph, as the command added last is drawn first; from the first one with gShowMap,
	   where the commands are drawn in the order of the calls */
	length = (int)(next - string);
	width = showMap != 0 ? 0 : total;

	for ( i = 0; i < length; i++ )
	{
		chr = (unsigned char)string[showMap != 0 ? i : length - 1 - i];

		index = AsciiTable[chr];
		if ( index == 255 )
			index = AsciiTable[63];

		advance = chr == 32 ? 6 : fontinfo[index].width;

		if ( showMap == 0 )
			width -= advance;

		if ( chr != 32 )
		{
			D2_AddSpriteF(showMap != 0 ? D2_DRAWPRIM : 0, D2_SEMITRANS, x + width * step, top + fontinfo[index].offy * scaleY,	/* DrawPrim / addPrim */
				fontinfo[index].width * scaleX, fontinfo[index].height * scaleY,
				fontinfo[index].x, (unsigned char)(fontinfo[index].y - 53), fontinfo[index].width, fontinfo[index].height, fontclutid,
				D2_RGB(gFontColour.r, gFontColour.g, gFontColour.b));
			D2_SetGlyph(fontinfo[index].width, fontinfo[index].height);
		}

		if ( showMap != 0 )
			width += advance;
	}

	/* Invisible polygon that terminates the glyph list in the OT: it sets the font tpage. */
	D2_AddDrawMode(0, fonttpage);
	D2_End();
	D2_ResetTextLine();

	return x + TextWidth(total);
#if 0 // the PSX code
	SPRT *font;
	POLY_FT3 *null;
	OUT_FONTINFO *fontInfo;
	unsigned char *next;
	int index;
	int chr;
	DB *db;

	if (current == NULL)
		return -1;

	font = (SPRT *)current->primptr;
	next = (unsigned char *)string;

	while ((chr = *next++) != 0)
	{
		if (chr == ' ')
		{
			x += SPACE_WIDTH;
			continue;
		}

		index = AsciiTable[chr];

		if (index == 255)
			index = AsciiTable['?'];

		fontInfo = &fontinfo[index];

		setSprt(font);
		font->r0 = gFontColour.r;
		font->g0 = gFontColour.g;
		font->b0 = gFontColour.b;
		font->x0 = x;
		font->y0 = fontInfo->offy + y;
		font->u0 = fontInfo->x;
		font->v0 = fontInfo->y - FONT_PAGE_H;
		font->w = fontInfo->width;
		font->clut = fontclutid;
		setSemiTrans(font, 1);
		font->h = fontInfo->height;

		if (gShowMap == 0)
		{
			db = current;
			addPrim(db->ot, font);
		}
		else
		{
			DrawPrim(font);
		}

		font++;
		x += fontInfo->width;
	}

	current->primptr = (char *)font;

	// an off-screen POLY_FT3 that sets the font texture page for the sprites above
	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);
	setSemiTrans(null, 1);
	null->tpage = fonttpage;
	db = current;
	setXY3(null, -1, -1, -1, -1, -1, -1);
	addPrim(db->ot, null);
	db->primptr += sizeof(POLY_FT3);

	return x;
#endif
}

// [0x5CF10] [D] [A]
// The digits 0-9, '/' and ':' of the digit texture: 0-5 in the upper row, the rest below.
// NOTE: [A] psx-pc: each SPRT is a D2_AddSprite at OT index 0, the null POLY_FT3 a D2_AddDrawMode
// (Glide, game/draw2d.c). x, y and the result are those of the PC HUD (D2_SetHud, 640 x 480), the
// digits HUD_DIGIT_W x HUD_DIGIT_H a texel.
int PrintDigit(short x, short y, char *string)
{
	unsigned char *next;
	int chr;
	unsigned char digit;
	int width;
	int cellWidth;
	int vOffset;
	int height;
	FONT_DIGIT *pDigit;
	int pen;		/* [A] in texels from x */

	pen = 0;

	while ( (chr = *string++) != 0 )
	{
		if ( chr == ':' )
			digit = 11;
		else if ( chr == '/' )
			digit = 10;
		else
			digit = chr - '0';

		pDigit = &fontDigit[digit];
		width = pDigit->width;
		cellWidth = (chr == ':') ? COLON_STEP : DIGIT_STEP;

		if ( (unsigned char)digit >= 6 )
		{
			vOffset = 28;
			height = 31;
		}
		else
		{
			vOffset = 0;
			height = 28;
		}

		D2_AddSpriteF(0, D2_SEMITRANS, x + (pen + ((cellWidth - width) >> 1)) * HUD_DIGIT_W, y + HUD_DIGIT_TOP,
			width * HUD_DIGIT_W, height * HUD_DIGIT_H,
			(unsigned char)(digit_texture.coords.u0 + pDigit->xOffset),
			(unsigned char)(digit_texture.coords.v0 + vOffset), width, height,
			digit_texture.clutid, D2_RGB(gFontColour.r, gFontColour.g, gFontColour.b));
		D2_SetGlyph(width, height);
		pen += cellWidth;
	}

	/* null polygon setting the digit tpage for the sprites above */
	D2_AddDrawMode(0, digit_texture.tpageid);
	D2_End();

	return x + (int)(pen * HUD_DIGIT_W + 0.5f);
#if 0 // the PSX code
	unsigned char *next;
	int chr;
	unsigned char digit;
	int width;
	int cellWidth;
	int vOffset;
	int height;
	FONT_DIGIT *pDigit;
	SPRT *font;
	POLY_FT3 *null;
	DB *db;

	font = (SPRT *)current->primptr;
	next = (unsigned char *)string;

	while ((chr = *next++) != 0)
	{
		if (chr == ':')
			digit = 11;
		else if (chr == '/')
			digit = 10;
		else
			digit = chr - '0';

		pDigit = &fontDigit[digit];
		width = pDigit->width;
		cellWidth = (chr == ':') ? 14 : 26;

		if (digit >= 6)
		{
			vOffset = 28;
			height = 31;
		}
		else
		{
			vOffset = 0;
			height = 28;
		}

		setSprt(font);
		setRGB0(font, gFontColour.r, gFontColour.g, gFontColour.b);
		font->x0 = x + ((cellWidth - width) >> 1);
		font->y0 = y;
		font->u0 = digit_texture.coords.u0 + pDigit->xOffset;
		font->v0 = digit_texture.coords.v0 + vOffset;
		setSemiTrans(font, 1);
		x += cellWidth;
		font->w = width;
		font->h = height;
		font->clut = digit_texture.clutid;

		db = current;
		addPrim(db->ot, font);
		font++;
	}

	current->primptr = (char *)font;

	// an off-screen POLY_FT3 that sets the digit texture page for the sprites above
	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);
	setXY3(null, -1, -1, -1, -1, -1, -1);
	setSemiTrans(null, 1);
	db = current;
	null->tpage = digit_texture.tpageid;
	addPrim(db->ot, null);
	db->primptr += sizeof(POLY_FT3);

	return x;
#endif
}

// [A]
// The width of string drawn by PrintDigit.
int DigitWidth(char *string)
{
	int width;

	width = 0;

	while (*string)
		width += (*string++ == ':') ? COLON_STEP : DIGIT_STEP;

	return (int)(width * HUD_DIGIT_W + 0.5f);
}

// [A]
// PrintStringFeature on the HUD space: the string from pen x, y (in a line from left), the glyphs of
// the size of PrintString's there, w and h times. The last one is added first, as in PrintString.
// Returns the pen after the string.
static float PrintFeatureHud(const char *string, float left, float x, float y, float w, float h, int transparent)
{
	OUT_FONTINFO *fontInfo;
	D2_VERT v[4];
	float xy[8];
	float end;
	int chr;
	int i;

	chr = (unsigned char)*string;

	if ( chr == 0 )
		return x;

	if ( chr == '\n' )
		return PrintFeatureHud(string + 1, left, left, y + HUD_LINE_STEP * h, w, h, transparent);

	if ( chr == ' ' )
		return PrintFeatureHud(string + 1, left, x + SPACE_WIDTH * HUD_FONT_STEP * w, y, w, h, transparent);

	if ( AsciiTable[chr] == 255 )
		return PrintFeatureHud(string + 1, left, x, y, w, h, transparent);

	fontInfo = &fontinfo[AsciiTable[chr]];
	end = PrintFeatureHud(string + 1, left, x + fontInfo->width * HUD_FONT_STEP * w, y, w, h, transparent);

	for ( i = 0; i < 4; i++ )
	{
		xy[i * 2] = x + ((i & 1) ? fontInfo->width * HUD_FONT_W * w : 0.0f);
		xy[i * 2 + 1] = y + (HUD_FONT_TOP + (fontInfo->offy + ((i & 2) ? fontInfo->height : 0)) * HUD_FONT_H) * h;
	}

	FontGlyphQuad(v, 0, 0, 0, 0, fontInfo, gFontColour.r, gFontColour.g, gFontColour.b);
	D2_AddPolyF(gFontOTIndex, 4, D2_TEXTURED | (transparent ? D2_SEMITRANS : 0), fonttpage, fontclutid, v, xy);
	D2_SetGlyph(fontInfo->width, fontInfo->height);

	return end;
}

// [0x5D164] [D] [A]
// A scaled string (w and h are 12-bit fixed point scales) as POLY_FT4s at gFontOTIndex; '\n'
// starts a new line. Unknown characters are skipped.
// NOTE: [A] psx-pc: each POLY_FT4 is a D2_AddPoly at OT index gFontOTIndex (Glide, game/draw2d.c). The
// current == 0 test is left out (no DB in the PC drawing). With D2_SetHud x, y and the result are those
// of the PC HUD, as PrintString's (PrintFeatureHud).
int PrintStringFeature(char *string, int x, int y, int w, int h, int transparent)
{
	unsigned char *next;
	int chr;
	int penX;
	int penY;
	int top, bottom, right;
	OUT_FONTINFO *fontInfo;
	D2_VERT v[4];

	if ( D2_GetHud() != D2_HUD_OFF )
	{
		penX = (int)(PrintFeatureHud(string, (float)x, (float)x, (float)y, w / 4096.0f, h / 4096.0f, transparent) + 0.5f);
		D2_End();
		return penX;
	}

	penX = x;
	penY = y;

	while ( (chr = *string++) != 0 )
	{
		if ( chr == '\n' )
		{
			penY += (12 * h) >> 12;
			penX = x;
		}
		else if ( chr == ' ' )
		{
			penX += (6 * w) >> 12;
		}
		else if ( AsciiTable[chr] != 255 )
		{
			fontInfo = &fontinfo[AsciiTable[chr]];

			top = ((fontInfo->offy * h) >> 12) + penY;
			bottom = top + ((fontInfo->height * h) >> 12);
			right = penX + ((fontInfo->width * w) >> 12);
			D2_SetTextLine(penY + FONT_MIDDLE * h / 4096.0f, FONT_ASPECT * w / h);
			FontGlyphQuad(v, penX, top, right, bottom, fontInfo, gFontColour.r, gFontColour.g, gFontColour.b);
			D2_AddPoly(gFontOTIndex, 4, D2_TEXTURED | (transparent ? D2_SEMITRANS : 0), fonttpage, fontclutid, v);
			D2_SetGlyph(fontInfo->width, fontInfo->height);

			penX += (fontInfo->width * w) >> 12;
		}
	}

	D2_End();
	D2_ResetTextLine();
	return penX;
#if 0 // the PSX code
	unsigned char *next;
	int chr;
	int penX;
	int penY;
	int top, bottom, right;
	OUT_FONTINFO *fontInfo;
	POLY_FT4 *prim;
	DB *db;

	penX = x;
	penY = y;

	if (current == NULL)
		return -1;

	prim = (POLY_FT4 *)current->primptr;
	next = (unsigned char *)string;

	while ((chr = *next++) != 0)
	{
		if (chr == '\n')
		{
			penY += (12 * h) >> 12;
			penX = x;
		}
		else if (chr == ' ')
		{
			penX += (SPACE_WIDTH * w) >> 12;
		}
		else if (AsciiTable[chr] != 255)
		{
			fontInfo = &fontinfo[AsciiTable[chr]];

			setPolyFT4(prim);
			setRGB0(prim, gFontColour.r, gFontColour.g, gFontColour.b);
			setSemiTrans(prim, transparent);
			prim->clut = fontclutid;
			prim->tpage = fonttpage;
			setUV4(prim,
				fontInfo->x, fontInfo->y - FONT_PAGE_H,
				fontInfo->x + fontInfo->width, fontInfo->y - FONT_PAGE_H,
				fontInfo->x, fontInfo->y + fontInfo->height - FONT_PAGE_H,
				fontInfo->x + fontInfo->width, fontInfo->y + fontInfo->height - FONT_PAGE_H);

			top = ((fontInfo->offy * h) >> 12) + penY;
			bottom = top + ((fontInfo->height * h) >> 12);
			right = penX + ((fontInfo->width * w) >> 12);
			setXY4(prim, penX, top, right, top, penX, bottom, right, bottom);

			db = current;
			addPrim(db->ot + gFontOTIndex, prim);
			prim++;

			penX += (fontInfo->width * w) >> 12;
		}
	}

	current->primptr = (char *)prim;

	return penX;
#endif
}

// [0x5D4C0] [D] [A]
// The name entry keyboard: characters 0..123 in rows from startX to maxX, the selected one red.
// flags 1 (the high score name entry) leaves out '"', '\'' and '`'; other non-zero flags draw
// nothing but the texture page packet.
// NOTE: [A] psx-pc: each POLY_FT4 is a D2_AddPoly at OT index gFontOTIndex, the null POLY_FT3 at OT 6 a
// D2_AddDrawMode (Glide, game/draw2d.c). The current == 0 test is left out (no DB in the PC drawing).
// NOTE: [A] characters without a glyph (AsciiTable 255) are skipped: the original reads fontinfo[-1]
// for them, unused zero memory on the PlayStation (zero size, nothing to see), but other data here,
// which drew white boxes over the keyboard.
void DrawNameEntryChars(int startX, short y, int maxX, int selectedChar, int flags)
{
	int x;
	int i;
	int top, bottom, right;
	OUT_FONTINFO *fontInfo;
	D2_VERT v[4];

	x = startX;

	for ( i = 0; i < 124; i++ )
	{
		/* flags 1: the high score name entry has no '"', '\'' and '`' */
		if ( flags != 0 && (flags != 1 || i == '"' || i == '\'' || i == '`') )
			continue;

		if ( AsciiTable[i] == 255 )
			continue;

		/* NOTE: the original indexes fontinfo with the signed AsciiTable entry */
		fontInfo = &fontinfo[(char)AsciiTable[i]];

		D2_SetTextLine(y + FONT_MIDDLE, FONT_ASPECT);
		top = fontInfo->offy + y;
		bottom = top + fontInfo->height;
		right = x + fontInfo->width;
		if ( selectedChar == i )
			FontGlyphQuad(v, x, top, right, bottom, fontInfo, 255, 0, 0);
		else
			FontGlyphQuad(v, x, top, right, bottom, fontInfo, 255, 255, 255);

		D2_AddPoly(gFontOTIndex, 4, D2_TEXTURED, fonttpage | 0x20, fontclutid, v);
		D2_SetGlyph(fontInfo->width, fontInfo->height);

		if ( fontInfo->width != 0 )
			x += 16;
		if ( maxX < x )
		{
			x = startX;
			y += 16;
		}
	}

	D2_AddDrawMode(6, fonttpage);
	D2_End();
	D2_ResetTextLine();
#if 0 // the PSX code
	int x;
	int i;
	int top, bottom, right;
	OUT_FONTINFO *fontInfo;
	POLY_FT4 *prim;
	POLY_FT3 *null;
	DB *db;

	x = startX;

	if (current == NULL)
		return;

	prim = (POLY_FT4 *)current->primptr;

	for (i = 0; i < NAME_ENTRY_CHARS; i++)
	{
		if (flags != 0 && (flags != 1 || i == '"' || i == '\'' || i == '`'))
			continue;

		// NOTE: the original indexes fontinfo with the signed AsciiTable entry
		fontInfo = &fontinfo[(signed char)AsciiTable[i]];

		setPolyFT4(prim);

		if (selectedChar == i)
			setRGB0(prim, 255, 0, 0);
		else
			setRGB0(prim, 255, 255, 255);

		prim->clut = fontclutid;
		prim->tpage = fonttpage | 0x20;
		setUV4(prim,
			fontInfo->x, fontInfo->y - FONT_PAGE_H,
			fontInfo->x + fontInfo->width, fontInfo->y - FONT_PAGE_H,
			fontInfo->x, fontInfo->y + fontInfo->height - FONT_PAGE_H,
			fontInfo->x + fontInfo->width, fontInfo->y + fontInfo->height - FONT_PAGE_H);

		top = fontInfo->offy + y;
		bottom = top + fontInfo->height;
		right = x + fontInfo->width;
		setXY4(prim, x, top, right, top, x, bottom, right, bottom);

		db = current;
		addPrim(db->ot + gFontOTIndex, prim);
		prim++;

		if (fontInfo->width != 0)
			x += NAME_ENTRY_STEP;

		if (maxX < x)
		{
			x = startX;
			y += NAME_ENTRY_STEP;
		}
	}

	current->primptr = (char *)prim;

	// an off-screen POLY_FT3 that sets the font texture page
	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);
	setXY3(null, -1, -1, -1, -1, -1, -1);
	null->tpage = fonttpage;
	db = current;
	addPrim(db->ot + 6, null);
	db->primptr += sizeof(POLY_FT3);
#endif
}

// [0x5D86C] [D]
int GetCharWidth(int glyphIndex)
{
	if (glyphIndex == 255)
		return 0;

	return fontinfo[glyphIndex].width;
}
