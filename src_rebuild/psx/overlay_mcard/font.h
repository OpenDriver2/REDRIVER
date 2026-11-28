/* font.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_OVERLAY_MCARD_FONT_H
#define DR_OVERLAY_MCARD_FONT_H

extern FE_TEXT_PARAMS feTextParams;                                             /* 0xED530 */
extern FE_FONTDEF feFonts[4];                                                   /* 0xED8B0 */

void LoadFont2(char *filename, char *texname, unsigned char font, short spacing);/* 0xE6D60 */
void FESetTextParams(short x, short y, unsigned char font, unsigned char justify, RGB *colour);/* 0xE6F14 */
void FEResetTextParams(void);                                                   /* 0xE7350 */
void FEDrawChar(int x, short y, int width, short height, unsigned char u, unsigned char v, short tpage, int clut, RGB *colour);/* 0xE7398 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
