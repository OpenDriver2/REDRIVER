/* overlay.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_OVERLAY_H
#define DR_GAME_OVERLAY_H

extern unsigned char OverlayFlashValue;                                         /* 0x975E0 */
extern unsigned short MapClut;                                                  /* 0x975FC */
extern PERCENTAGE_BAR FreakBar;                                                 /* 0xBE774 */
extern PERCENTAGE_BAR FelonyBar;                                                /* 0xBE998 */
extern PERCENTAGE_BAR DamageBar;                                                /* 0xBE9C4 */

BOOL DrawN(IVECTOR *position, int drawImmediate);                                /* 0x53C88 */
void DrawCompass(void);                                                         /* 0x53E54 */
void InitOverlays(void);                                                        /* 0x542CC */
void DisplayOverlays(void);                                                     /* 0x543D8 */
void FlashOverheadMap(int r, int g, int b);                                     /* 0x54618 */
void DrawMapDot(IVECTOR *pos, unsigned int colour);                              /* 0x55530 */
char *CopIndicator(short xpos, int strength);                                   /* 0x555F4 */
void InitPercentageBar(PERCENTAGE_BAR *bar, short size, COLOUR_BAND *pColourBand, char *tag);/* 0x56B5C */
void DrawPercentageBar(PERCENTAGE_BAR *bar);                                    /* 0x56BDC */
void DrawFullscreenMap(void);                                                   /* 0x57AE4 */
void SetColourByValue(COLOUR_BAND *pColourBand, int value, CVECTOR *pOut);      /* 0x6ADFC */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
