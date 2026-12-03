#include "driver.h"
/* IDA folder: GAME\TEXT.C, addresses 0x5C68C-0x5D8B4.
   Driver 1 PSX - language strings, font loading and text drawing.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */
#include "game/draw2d.h"		/* [A] psx-pc: the 2D through Glide */

unsigned short fontclutid;		/* 0x97684 */
unsigned short fonttpage;		/* 0x97694 */
CVECTOR gFontColour;				/* 0x97698 */
OUT_FONTINFO fontinfo[128];		/* 0xBF2EC */
unsigned char AsciiTable[256];	/* 0xBF6EC */


/* 0x8B6EC: u offset and width of the digits 0-9, '/' and ':' in the digit texture */
FONT_DIGIT fontDigit[12] =
{
	{ 4, 24 }, { 28, 22 }, { 52, 24 }, { 78, 24 }, { 104, 24 }, { 128, 22 },
	{ 6, 24 }, { 32, 24 }, { 58, 24 }, { 84, 24 }, { 112, 18 }, { 132, 12 },
};

/* Global state owned by GAME\TEXT.C, in address order. */
int numLangStrings;						/* 0x97688 */
char *gLangStringBuffer;				/* 0x976A0 */

/* Data owned by this file: the IDB types and initial values, in address order. */
char *LanguageFileName = "DATA\\LANG.ENG";	/* 0x96E30 */
int gFontOTIndex;	/* 0x96E34 */
char *gLangBuffer[164];	/* 0xBF7EC */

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
void InitStringLanguage(void)
{
	char *cursor;
	int chr;
	int i;
	char **line;
	unsigned int c;
	char *last;
	int plain;
	int next;

	gLangStringBuffer = mallocptr;
	Loadfile(LanguageFileName, mallocptr);
	numLangStrings = 164;
	mallocptr += 2500;
	cursor = gLangStringBuffer + 1;
	if ( *gLangStringBuffer != '\n' )
	{
		do
			chr = *cursor++;
		while ( chr != '\n' );
	}
	if ( numLangStrings >= 165 )
	{
		printf("too many lines!\n");
	}
	i = 0;
	if ( numLangStrings > 0 )
	{
		line = gLangBuffer;
		do
		{
			*line = cursor;
			c = *cursor;
			last = cursor;
			if ( c != '\n' )
			{
				plain = c < 0x15;
				do
				{
					if ( !plain )
						last = cursor;
					next = *++cursor;
					plain = next < 0x15;
				}
				while ( next != '\n' );
			}
			++cursor;
			last[1] = 0;
			++i;
			++line;
		}
		while ( i < numLangStrings );
	}
}

// [0x5C7D0] [D]
void SetTextColour(unsigned char red, unsigned char green, unsigned char blue)
{
	gFontColour.r = red;
	gFontColour.g = green;
	gFontColour.b = blue;
}

// [0x5C7EC] [D]
int StringWidth(unsigned char *string)
{
	int width;
	int chr;
	unsigned char *next;
	int glyph;

	width = 0;
	chr = *string;
	for ( next = string + 1; chr != 0; ++next )
	{
		if ( chr == 32 )
			width += 6;
		else if ( AsciiTable[chr] != 255 )
			width += fontinfo[AsciiTable[chr]].width;
		chr = *next;
	}
	return width;
}

// [0x5C864] [D]
void PrintStringRightAligned(char *pString, int x, int y)
{
	int width;
	int chr;
	char *next;

	width = 0;
	chr = *pString;
	next = pString + 1;
	if ( *pString != 0 )
	{
		do
		{
			if ( chr == 32 )
				width += 6;
			else if ( AsciiTable[chr] != 255 )
				width += fontinfo[AsciiTable[chr]].width;
			chr = *next++;
		}
		while ( chr != 0 );
	}
	PrintString(pString, x - width, y);
}

// [0x5C8F4] [D]
void PrintStringCentred(char *pString, short y)
{
	int width;
	int chr;
	char *next;

	width = 0;
	next = pString + 1;
	chr = *pString;
	if ( *pString != 0 )
	{
		do
		{
			if ( chr == 32 )
				width += 6;
			else if ( AsciiTable[chr] != 255 )
				width += fontinfo[AsciiTable[chr]].width;
			chr = *next++;
		}
		while ( chr != 0 );
	}
	PrintString(pString, (512 - width) >> 1, y);
}

// [0x5C99C] [D] [A]
// NOTE: [A] psx-pc: the CLUT and the font image go to the texture store (LoadClutImage,
// LoadTPageImage, Engine/3dfx/tset.c) instead of LoadImage; DrawSync left out.
void LoadFont(void)
{
	int infoBytes;
	char *asciiStart;
	unsigned short clut;
	unsigned short *clutData;
	int i;
	unsigned short *clutPtr;
	short clutFlag5, clutFlag13;
	RECT16 rect;

	Loadfile("GFX\\FONT2.FNT", font_buffer);
	infoBytes = 8 * (unsigned char)*font_buffer;
	memcpy(fontinfo, font_buffer + 4, infoBytes);
	asciiStart = font_buffer + 4 + infoBytes;
	memcpy(AsciiTable, asciiStart, 256);
	clutData = (unsigned short *)(asciiStart + 256);
	clut = GetClut(fontclutpos.x, fontclutpos.y);
	clutPtr = clutData;
	fontclutid = clut;
	for ( i = 0; i < 16; ++i )
		*clutPtr++ &= 0x7FFF;
	clutFlag5 = clutData[5];
	clutFlag13 = clutData[13];
	clutData[10] = 0;
	clutData[5] = clutFlag5 | 0x8000;
	clutData[13] = clutFlag13 | 0x8000;
	LoadClutImage(&fontclutpos, clutData);
	rect.x = 960;
	rect.y = 459;
	rect.w = 64;
	rect.h = 53;
	fonttpage = GetTPage(0, 0, 960, 459);
	LoadTPageImage(&rect, clutData + 16);	/* the image follows the 16-colour clut */
#if 0 // the PSX code
	int infoBytes;
	char *asciiStart;
	unsigned short clut;
	unsigned short *clutData;
	int i;
	unsigned short *clutPtr;
	short clutFlag5, clutFlag13;
	RECT16 rect;

	Loadfile("GFX\\FONT2.FNT", font_buffer);
	infoBytes = 8 * (unsigned char)*font_buffer;
	memcpy(fontinfo, font_buffer + 4, infoBytes);
	asciiStart = font_buffer + 4 + infoBytes;
	/* a 256-byte block copy (16 bytes per step); Hex-Rays shows only the first byte of each word */
	memcpy(AsciiTable, asciiStart, 256);
	clutData = (unsigned short *)(asciiStart + 256);
	clut = GetClut(fontclutpos.x, fontclutpos.y);
	clutPtr = clutData;
	fontclutid = clut;
	for ( i = 0; i < 16; ++i )
		*clutPtr++ &= 0x7FFF;
	clutFlag5 = clutData[5];
	clutFlag13 = clutData[13];
	clutData[10] = 0;
	clutData[5] = clutFlag5 | 0x8000;
	clutData[13] = clutFlag13 | 0x8000;
	LoadImage(&fontclutpos, clutData);
	rect.x = 960;
	rect.y = 459;
	rect.w = 64;
	rect.h = 53;
	fonttpage = GetTPage(0, 0, 960, 459);
	LoadImage(&rect, (u_long *)(clutData + 16));	/* the image follows the 16-colour clut */
	DrawSync(0);
#endif
}

// [0x5CB68] [D] [A]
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
	StoreImage2(&rect, clut);
	for ( i = 1; i <= 16; ++i )
	{
		if ( (mask >> i) & 1 )
			clut[i - 1] |= 0x8000;
		else
			clut[i - 1] &= 0x7FFF;
	}
	clut[transparent] = 0;
	return LoadClut2(clut, clutX, clutY);
#endif
}

// [0x5CC68] [D] [A]
// NOTE: [A] psx-pc: drawn through Glide (game/draw2d.c): each SPRT is a D2_AddSprite at OT index 0
// (DrawPrim with gShowMap: D2_DRAWPRIM), the off-screen POLY_FT3 that sets the font tpage a
// D2_AddDrawMode. The current == 0 test (no draw buffers yet) is left out: the PC drawing has no DB.
int PrintString(char *string, int x, int y)
{
	unsigned int index;
	unsigned int chr;
	int width;
	int showMap = gShowMap;

	width = x;

	while ( (chr = (unsigned char)*string++) != 0 )
	{
		if ( chr == 32 )
		{
			width += 6;
			continue;
		}

		index = AsciiTable[chr];
		if ( index == 255 )
			index = AsciiTable[63];

		D2_AddSprite(showMap != 0 ? D2_DRAWPRIM : 0, D2_SEMITRANS, width, fontinfo[index].offy + y,	/* DrawPrim / addPrim */
			fontinfo[index].width, fontinfo[index].height,
			fontinfo[index].x, (unsigned char)(fontinfo[index].y - 53), fontclutid,
			D2_RGB(gFontColour.r, gFontColour.g, gFontColour.b));

		width += fontinfo[index].width;
	}

	/* Invisible polygon that terminates the glyph list in the OT: it sets the font tpage. */
	D2_AddDrawMode(0, fonttpage);
	D2_End();

	return width;
#if 0 // the PSX code
	SPRT *font;
	POLY_FT3 *nullprim;
	unsigned int index;
	unsigned int chr;
	int width;
	int showMap = gShowMap;

	if ( current == 0 )
		return -1;

	font = (SPRT *)current->primptr;
	width = x;

	while ( (chr = (unsigned char)*string++) != 0 )
	{
		if ( chr == 32 )
		{
			width += 6;
			continue;
		}

		index = AsciiTable[chr];
		if ( index == 255 )
			index = AsciiTable[63];

		setSprt(font);
		setSemiTrans(font, 1);
		font->r0 = gFontColour.r;
		font->g0 = gFontColour.g;
		font->b0 = gFontColour.b;
		font->x0 = width;
		font->y0 = fontinfo[index].offy + y;
		font->u0 = fontinfo[index].x;
		font->v0 = fontinfo[index].y - 53;
		font->w = fontinfo[index].width;
		font->h = fontinfo[index].height;
		font->clut = fontclutid;

		if ( showMap == 0 )
			addPrim(current->ot, font);
		else
			DrawPrim(font);

		++font;
		width += fontinfo[index].width;
	}

	current->primptr = (char *)font;

	/* Invisible polygon that terminates the glyph list in the OT. */
	nullprim = (POLY_FT3 *)current->primptr;
	setPolyFT3(nullprim);
	setSemiTrans(nullprim, 1);
	nullprim->tpage = fonttpage;
	setXY3(nullprim, -1, -1, -1, -1, -1, -1);
	addPrim(current->ot, nullprim);

	current->primptr = (char *)nullprim + sizeof(POLY_FT3);
	return width;
#endif
}

// [0x5CF10] [D] [A]
// NOTE: [A] psx-pc: each SPRT is a D2_AddSprite at OT index 0, the null POLY_FT3 a D2_AddDrawMode
// (Glide, game/draw2d.c).
int PrintDigit(short x, short y, char *string)
{
	int chr;
	int digit;
	int width;
	int cellWidth;
	int vOffset;
	int height;
	FONT_DIGIT *pDigit;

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
		cellWidth = (chr == ':') ? 14 : 26;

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

		D2_AddSprite(0, D2_SEMITRANS, (short)(x + ((cellWidth - width) >> 1)), y, width, height,
			(unsigned char)(digit_texture.coords.u0 + pDigit->xOffset),
			(unsigned char)(digit_texture.coords.v0 + vOffset),
			digit_texture.clutid, D2_RGB(gFontColour.r, gFontColour.g, gFontColour.b));
		x += cellWidth;
	}

	/* null polygon setting the digit tpage for the sprites above */
	D2_AddDrawMode(0, digit_texture.tpageid);
	D2_End();

	return x;
#if 0 // the PSX code
	int chr;
	int digit;
	int width;
	int cellWidth;
	int vOffset;
	int height;
	FONT_DIGIT *pDigit;
	SPRT *font;
	POLY_FT3 *null;

	font = (SPRT *)current->primptr;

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
		cellWidth = (chr == ':') ? 14 : 26;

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

		setSprt(font);
		setRGB0(font, gFontColour.r, gFontColour.g, gFontColour.b);
		font->x0 = x + ((cellWidth - width) >> 1);
		font->y0 = y;
		font->u0 = digit_texture.coords.u0 + pDigit->xOffset;
		font->v0 = digit_texture.coords.v0 + vOffset;
		setSemiTrans(font, 1);
		font->w = width;
		font->h = height;
		font->clut = digit_texture.clutid;
		x += cellWidth;

		addPrim(current->ot, font);
		font++;
	}
	current->primptr = (char *)font;

	/* null polygon setting the digit tpage for the sprites above */
	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);
	setXY3(null, -1, -1, -1, -1, -1, -1);
	setSemiTrans(null, 1);
	null->tpage = digit_texture.tpageid;
	addPrim(current->ot, null);
	current->primptr += sizeof(POLY_FT3);

	return x;
#endif
}

// [0x5D164] [D] [A]
// NOTE: [A] psx-pc: each POLY_FT4 is a D2_AddPoly at OT index gFontOTIndex (Glide, game/draw2d.c). The
// current == 0 test is left out (no DB in the PC drawing).
int PrintStringFeature(char *string, int x, int y, int w, int h, int transparent)
{
	int chr;
	int penX;
	int penY;
	int top, bottom, right;
	OUT_FONTINFO *fontInfo;
	D2_VERT v[4];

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
			FontGlyphQuad(v, penX, top, right, bottom, fontInfo, gFontColour.r, gFontColour.g, gFontColour.b);
			D2_AddPoly(gFontOTIndex, 4, D2_TEXTURED | (transparent ? D2_SEMITRANS : 0), fonttpage, fontclutid, v);

			penX += (fontInfo->width * w) >> 12;
		}
	}

	D2_End();
	return penX;
#if 0 // the PSX code
	int chr;
	int penX;
	int penY;
	int top, bottom, right;
	OUT_FONTINFO *fontInfo;
	POLY_FT4 *prim;

	penX = x;
	penY = y;

	if ( current == 0 )
		return -1;

	prim = (POLY_FT4 *)current->primptr;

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

			setPolyFT4(prim);
			setRGB0(prim, gFontColour.r, gFontColour.g, gFontColour.b);
			setSemiTrans(prim, transparent);
			prim->clut = fontclutid;
			prim->tpage = fonttpage;
			setUV4(prim,
				fontInfo->x, fontInfo->y - 53,
				fontInfo->x + fontInfo->width, fontInfo->y - 53,
				fontInfo->x, fontInfo->y + fontInfo->height - 53,
				fontInfo->x + fontInfo->width, fontInfo->y + fontInfo->height - 53);

			top = ((fontInfo->offy * h) >> 12) + penY;
			bottom = top + ((fontInfo->height * h) >> 12);
			right = penX + ((fontInfo->width * w) >> 12);
			setXY4(prim, penX, top, right, top, penX, bottom, right, bottom);

			addPrim(current->ot + gFontOTIndex, prim);
			prim++;

			penX += (fontInfo->width * w) >> 12;
		}
	}
	current->primptr = (char *)prim;

	return penX;
#endif
}

// [0x5D4C0] [D] [A]
// NOTE: [A] psx-pc: each POLY_FT4 is a D2_AddPoly at OT index gFontOTIndex, the null POLY_FT3 at OT 6 a
// D2_AddDrawMode (Glide, game/draw2d.c). The current == 0 test is left out (no DB in the PC drawing).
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

		/* NOTE: the original indexes fontinfo with the signed AsciiTable entry */
		fontInfo = &fontinfo[(char)AsciiTable[i]];

		top = fontInfo->offy + y;
		bottom = top + fontInfo->height;
		right = x + fontInfo->width;
		if ( selectedChar == i )
			FontGlyphQuad(v, x, top, right, bottom, fontInfo, 255, 0, 0);
		else
			FontGlyphQuad(v, x, top, right, bottom, fontInfo, 255, 255, 255);

		D2_AddPoly(gFontOTIndex, 4, D2_TEXTURED, fonttpage | 0x20, fontclutid, v);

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
#if 0 // the PSX code
	int x;
	int i;
	int top, bottom, right;
	OUT_FONTINFO *fontInfo;
	POLY_FT4 *prim;
	POLY_FT3 *null;

	x = startX;

	if ( current == 0 )
		return;

	prim = (POLY_FT4 *)current->primptr;

	for ( i = 0; i < 124; i++ )
	{
		/* flags 1: the high score name entry has no '"', '\'' and '`' */
		if ( flags != 0 && (flags != 1 || i == '"' || i == '\'' || i == '`') )
			continue;

		/* NOTE: the original indexes fontinfo with the signed AsciiTable entry */
		fontInfo = &fontinfo[(char)AsciiTable[i]];

		setPolyFT4(prim);
		if ( selectedChar == i )
			setRGB0(prim, 255, 0, 0);
		else
			setRGB0(prim, 255, 255, 255);

		prim->clut = fontclutid;
		prim->tpage = fonttpage | 0x20;
		setUV4(prim,
			fontInfo->x, fontInfo->y - 53,
			fontInfo->x + fontInfo->width, fontInfo->y - 53,
			fontInfo->x, fontInfo->y + fontInfo->height - 53,
			fontInfo->x + fontInfo->width, fontInfo->y + fontInfo->height - 53);

		top = fontInfo->offy + y;
		bottom = top + fontInfo->height;
		right = x + fontInfo->width;
		setXY4(prim, x, top, right, top, x, bottom, right, bottom);

		addPrim(current->ot + gFontOTIndex, prim);
		prim++;

		if ( fontInfo->width != 0 )
			x += 16;
		if ( maxX < x )
		{
			x = startX;
			y += 16;
		}
	}
	current->primptr = (char *)prim;

	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);
	setXY3(null, -1, -1, -1, -1, -1, -1);
	null->tpage = fonttpage;
	addPrim(current->ot + 6, null);
	current->primptr += sizeof(POLY_FT3);
#endif
}

// [0x5D86C] [D]
int GetCharWidth(int glyphIndex)
{
	if ( glyphIndex == 255 )
		return 0;
	return fontinfo[glyphIndex].width;
}
