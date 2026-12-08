/* text.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_TEXT_H
#define DR_GAME_TEXT_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct OUT_FONTINFO OUT_FONTINFO;
typedef struct FONT_DIGIT FONT_DIGIT;

struct OUT_FONTINFO
{
  unsigned char x;
  unsigned char y;
  char offx;
  char offy;
  unsigned char width;
  unsigned char height;
  unsigned short pad;
};
DR_SIZE(OUT_FONTINFO, 8);

struct FONT_DIGIT
{
  unsigned char xOffset;
  unsigned char width;
};
DR_SIZE(FONT_DIGIT, 2);
/* ---- end of IDB types ---- */

extern FONT_DIGIT fontDigit[12];                                                /* 0x8B6EC */
extern char *LanguageFileName;                                                  /* 0x96E30 */
extern int gFontOTIndex;                                                        /* 0x96E34 */
extern int fontclutid;                                                          /* 0x97684 */
extern int numLangStrings;                                                      /* 0x97688 */
extern int fonttpage;                                                           /* 0x97694 */
extern CVECTOR gFontColour;                                                     /* 0x97698 */
extern char *gLangStringBuffer;                                                 /* 0x976A0 */
extern OUT_FONTINFO fontinfo[128];                                              /* 0xBF2EC */
extern unsigned char AsciiTable[256];                                           /* 0xBF6EC */
extern char *gLangBuffer[164];                                                  /* 0xBF7EC */

void InitStringLanguage(void);                                                  /* 0x5C68C */
void SetTextColour(unsigned char red, unsigned char green, unsigned char blue); /* 0x5C7D0 */
int StringWidth(unsigned char *string);                                         /* 0x5C7EC */
void PrintStringRightAligned(char *pString, int x, int y);                      /* 0x5C864 */
void PrintStringCentred(char *pString, short y);                                /* 0x5C8F4 */
void LoadFont(void);                                                            /* 0x5C99C */
int SetCLUT16Flags(unsigned short clutId, unsigned short mask, unsigned char transparent);/* 0x5CB68 */
int PrintString(char *string, int x, int y);                                    /* 0x5CC68 */
int PrintDigit(short x, short y, char *string);                                 /* 0x5CF10 */
int PrintStringFeature(char *string, int x, int y, int w, int h, int transparent);/* 0x5D164 */
void DrawNameEntryChars(int startX, short y, int maxX, int selectedChar, int flags);/* 0x5D4C0 */
int GetCharWidth(int glyphIndex);                                               /* 0x5D86C */
/* ---- hand-written, kept by gen_headers.py ---- */
/* [A] psx-pc: the text on the HUD space (D2_SetHud, 640 x 480), see text.c */
#define HUD_FONT_W			1.37f	/* the letters without their shadow: 'A' 17 wide on the PC, 12 here */
#define HUD_FONT_H			1.4f	/* a capital: 16 lines on the PC, 11 here */
#define HUD_FONT_STEP		1.18f	/* the PC letters are closer together: "Continue" 97, 82 here */
#define HUD_FONT_TOP		3.0f

int DigitWidth(char *string);	/* [A] psx-pc: of PrintDigit, in HUD pixels */
/* ---- end of hand-written ---- */

#endif
