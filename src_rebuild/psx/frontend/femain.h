/* femain.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FRONTEND_FEMAIN_H
#define DR_FRONTEND_FEMAIN_H

extern int gMenuSelectionMoved;                                                 /* 0x1CDC80 */
extern int fe_offset_x;                                                         /* 0x1CDE88 */
extern int fe_offset_y;                                                         /* 0x1CDE8C */
extern DRAW_MODE fe_draw_mode_pal;                                              /* 0x1CDE98 */
extern DRAW_MODE fe_draw_mode_ntsc;                                             /* 0x1CDEA8 */
extern int fe_screen_w;                                                         /* 0x1CDEB8 */
extern int fe_screen_h;                                                         /* 0x1CDEBC */
extern int fe_frame_rate;                                                       /* 0x1CDEC0 */
extern int fe_line_count;                                                       /* 0x1CDEC4 */
extern int video_mode;                                                          /* 0x1CDEC8 */
extern int on_slider;                                                           /* 0x1CDECC */
extern int gFESettingMenu;                                                      /* 0x1CFDE8 */
extern FE_TPAGE fe_tpages[32];                                                  /* 0x1CFDF0 */

int InitFrontend(void);                                                         /* 0x25638 */
void FEPrintString(char *string);                                               /* 0xE6F98 */
void StartDemoGame(void);                                                       /* 0x1C1160 */
void EndFrame(void);                                                            /* 0x1C11E4 */
void SetupBackgroundPolys(void);                                                /* 0x1C1270 */
void DrawFrontendBackground(void);                                              /* 0x1C18AC */
void DrawFrontend(void);                                                        /* 0x1C19C4 */
void InitFrontendSound(void);                                                   /* 0x1C1B4C */
void DrawMenu(FE_TEXT *textitems);                                              /* 0x1C1BD4 */
int SetupSliders(void);                                                         /* 0x1C1C4C */
BOOL DrawSliders(int sliderCount);                                              /* 0x1C1F40 */
char *FlatPoly(int x, int y, unsigned char *rgb, int width, int height, int otIndex);/* 0x1C2014 */
void FEOpenCloseScreen(FE_POLY *polyitems, FE_TEXT *textitems, int open);       /* 0x1C2114 */
void FESetMenu(FE_BUTTON *buttons, int count, int selection);                   /* 0x1C2644 */
int HandleMenu(FE_BUTTON *buttons, int *selection);                             /* 0x1C26E4 */
void SetFEDrawMode(void);                                                       /* 0x1C2DAC */
void LoadFrontendScreens(void);                                                 /* 0x1C2F78 */
BOOL ReloadFrontendScreens(void);                                               /* 0x1C3FD0 */
int StartGameFromFrontend(int index);                                           /* 0x1C4BC8 */
/* ---- hand-written, kept by gen_headers.py ---- */
extern int frontend_move_sound;
/* ---- end of hand-written ---- */

#endif
