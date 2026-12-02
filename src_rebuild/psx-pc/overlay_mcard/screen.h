/* screen.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_OVERLAY_MCARD_SCREEN_H
#define DR_OVERLAY_MCARD_SCREEN_H

extern int CardSaveSuffix;                                                      /* 0xED7D4 */
extern int CardLastSaveSuffix;                                                  /* 0xED7D8 */
extern unsigned char CardHighlightDown;                                         /* 0xED87A */
extern char SaveNameKeysUpDown[31];                                             /* 0xED880 */
extern char SaveNameKeysLeftRight[11];                                          /* 0xED8A0 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_FT4 CardIconPolys[2][15];                                           /* 0xEF150 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_F4 CardBlockPolys[2][15];                                           /* 0xEF600 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_F4 CardMessageBox;                                                  /* 0xEF9A0 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_F4 CardStatusBoxes[2];                                              /* 0xEF9C0 */
#endif
extern CVECTOR CardHighlightColour;                                             /* 0xEF9F0 */

void CardFlipBuffers(void);                                                     /* 0xE90D8 */
void DrawCardScreen(void);                                                      /* 0xE91B8 */
void UpdateCardHighlight(void);                                                 /* 0xE950C */
int DoCardLoad(short pad, unsigned int *buffer, unsigned int size);             /* 0xE96F8 */
int DoCardSave(short pad, unsigned char *buffer, unsigned int size);            /* 0xE9CE0 */
void InitCardScreenPrims(void);                                                 /* 0xEA484 */
void DrawCardIcons(int card);                                                   /* 0xEABBC */
void ShowCardMessage(char *text, int wait);                                     /* 0xEAE3C */
void DrawCardStatus(int card);                                                  /* 0xEB104 */
int CardYesNoPrompt(int card, char *question);                                  /* 0xEB1F8 */
void DrawDeleteAcceptButtons(int selected);                                     /* 0xEB5B8 */
int EnterSaveName(int card, char *name);                                        /* 0xEB728 */
void CardSlotInput(short pad);                                                  /* 0xEC02C */
void ResetCardHighlight(void);                                                  /* 0xEC260 */
void SetupMemCardScreen(int noEnvSetup);                                        /* 0xEC280 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
