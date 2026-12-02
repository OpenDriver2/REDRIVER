/* font.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_OVERLAY_MCARD_FONT_H
#define DR_OVERLAY_MCARD_FONT_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct FE_TEXT_PARAMS FE_TEXT_PARAMS;
typedef struct FE_FONTRANGE FE_FONTRANGE;
typedef struct FE_FONTDEF FE_FONTDEF;

struct FE_TEXT_PARAMS
{
  unsigned char justify;
  unsigned char font;
  short x;
  short y;
  short startx;
  RGB colour;
};
DR_SIZE(FE_TEXT_PARAMS, 12);

struct FE_FONTRANGE
{
  unsigned char first;
  unsigned char last;
  unsigned char u;
  unsigned char v;
  unsigned short tpageid;
  unsigned short clutid;
};
DR_SIZE(FE_FONTRANGE, 8);

struct FE_FONTDEF
{
  FE_FONTRANGE ranges[2];
  short height;
  short spacing;
  FE_CHARDATA chars[256];
};
DR_SIZE(FE_FONTDEF, 1044);
/* ---- end of IDB types ---- */

extern FE_TEXT_PARAMS feTextParams;                                             /* 0xED530 */
extern FE_FONTDEF feFonts[4];                                                   /* 0xED8B0 */

void LoadFont2(char *filename, char *texname, unsigned char font, short spacing);/* 0xE6D60 */
void FESetTextParams(short x, short y, unsigned char font, unsigned char justify, RGB *colour);/* 0xE6F14 */
void FEResetTextParams(void);                                                   /* 0xE7350 */
void FEDrawChar(int x, short y, int width, short height, unsigned char u, unsigned char v, short tpage, int clut, RGB *colour);/* 0xE7398 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
