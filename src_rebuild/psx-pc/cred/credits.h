/* credits.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_CRED_CREDITS_H
#define DR_CRED_CREDITS_H

extern TEXTURE_DETAILS credits_reflec_tex;                                      /* 0x1A3828 */
extern TEXTURE_DETAILS credits_gt_tex;                                          /* 0x1A3836 */
extern TEXTURE_DETAILS credits_dlogo_tex;                                       /* 0x1A3850 */

void InitCredits(void);                                                         /* 0x1A06B8 */
void CreditsDCTOutCallback(void);                                               /* 0x1A088C */
int GetCreditsTexture(int photo_index, int texture_slot);                       /* 0x1A0974 */
void DrawBorderBox(short x, short y);                                           /* 0x1A0B0C */
void DrawCreditsPhotoOverlay(short x, short y, int textureSlot, unsigned char fade);/* 0x1A0BE8 */
void DrawCreditsBackground(void);                                               /* 0x1A0D40 */
int DrawCreditsTextWithTexture(int texture_slot, int y_pos);                    /* 0x1A0F1C */
void SetCreditsScreenWidth(void);                                               /* 0x1A10D4 */
int DrawCreditsText(char *text, int y_pos, int pen);                            /* 0x1A1294 */
int DrawCreditsLogo(int logo, int y_pos);                                       /* 0x1A14D8 */
void ScrollCredits(void);                                                       /* 0x1A1660 */
void DrawCreditsFade(int fade);                                                 /* 0x1A1830 */
int DrawCredits(void);                                                          /* 0x1A19B4 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
