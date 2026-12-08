/* pause.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_PAUSE_H
#define DR_GAME_PAUSE_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct PAUSE_TEXT PAUSE_TEXT;
typedef struct PAUSE_ITEM PAUSE_ITEM;

typedef enum PAUSEMODE_PSX
{
  PM_PAUSE = 0x0,
  PM_COMPLETE = 0x1,
  PM_GAMEOVER = 0x2,
} PAUSEMODE_PSX;

struct PAUSE_TEXT
{
  short x;
  short y;
  unsigned char justify;
  unsigned char pad[3];
  char *text;
  unsigned char r;
  unsigned char g;
  unsigned char b;
  unsigned char a;
};
DR_SIZE(PAUSE_TEXT, 16);

struct PAUSE_ITEM
{
  void (*selfunc)();
  void (*unselfunc)();
  int (*func)();
  unsigned char l;
  unsigned char r;
  unsigned char u;
  unsigned char d;
};
DR_SIZE(PAUSE_ITEM, 16);
/* ---- end of IDB types ---- */

extern PAUSE_TEXT pause_text[12];                                               /* 0x8C3B4 */
extern PAUSE_ITEM pause_items[11];                                              /* 0x8C474 */
extern PAUSE_TEXT pausetraining_text[9];                                        /* 0x8C524 */
extern PAUSE_ITEM pausetraining_items[8];                                       /* 0x8C5B4 */
extern PAUSE_TEXT pausenomap_text[11];                                          /* 0x8C634 */
extern PAUSE_ITEM pausenomap_items[10];                                         /* 0x8C6E4 */
extern PAUSE_TEXT gameover_text[7];                                             /* 0x8C784 */
extern PAUSE_ITEM gameover_items[6];                                            /* 0x8C7F4 */
extern PAUSE_TEXT gameoverscore_text[7];                                        /* 0x8C854 */
extern PAUSE_ITEM gameoverscore_items[6];                                       /* 0x8C8C4 */
extern PAUSE_TEXT practiceover_text[4];                                         /* 0x8C924 */
extern PAUSE_ITEM practiceover_items[3];                                        /* 0x8C964 */
extern PAUSE_TEXT missionover_text[8];                                          /* 0x8C994 */
extern PAUSE_ITEM missionover_items[7];                                         /* 0x8CA14 */
extern PAUSE_TEXT missionover_nogame_text[7];                                   /* 0x8CA84 */
extern PAUSE_ITEM missionover_nogame_items[6];                                  /* 0x8CAF4 */
extern PAUSE_TEXT missionover_nosave_text[6];                                   /* 0x8CB54 */
extern PAUSE_ITEM missionover_nosave_items[5];                                  /* 0x8CBB4 */
extern PAUSE_TEXT missionover_noreplay_text[7];                                 /* 0x8CC04 */
extern PAUSE_ITEM missionover_noreplay_items[6];                                /* 0x8CC74 */
extern PAUSE_TEXT missionfailed_text[7];                                        /* 0x8CCD4 */
extern PAUSE_ITEM missionfailed_items[6];                                       /* 0x8CD44 */
extern PAUSE_TEXT missionfailed_noreplay_text[6];                               /* 0x8CDA4 */
extern PAUSE_ITEM missionfailed_noreplay_items[5];                              /* 0x8CE04 */
extern PAUSE_TEXT demoover_text[5];                                             /* 0x8CE54 */
extern PAUSE_ITEM demoover_items[4];                                            /* 0x8CEA4 */
extern PAUSE_TEXT trainingover_text[6];                                         /* 0x8CEE4 */
extern PAUSE_ITEM trainingover_items[5];                                        /* 0x8CF44 */
extern PAUSE_TEXT garagetrainingover_text[5];                                   /* 0x8CF94 */
extern PAUSE_ITEM garagetrainingover_items[4];                                  /* 0x8CFE4 */
extern PAUSE_TEXT areyousure_text[4];                                           /* 0x8D024 */
extern PAUSE_ITEM areyousure_items[3];                                          /* 0x8D064 */
extern char NoReplaySaveMissions[12];                                           /* 0x8D094 */
extern char NoSaveGameMissions[12];                                             /* 0x8D0A0 */
extern unsigned char SfxVolumeItem;                                             /* 0x96EFC */
extern unsigned char MusicVolumeItem;                                           /* 0x96EFD */
extern int allownameentry;                                                      /* 0x96F00 */
extern int PauseMenuDone;                                                       /* 0x96F04 */
extern int ActiveMenuItem;                                                      /* 0x96F08 */
extern int BaseMenuItem;                                                        /* 0x96F0C */
extern int PauseReturnValue;                                                    /* 0x96F10 */
extern int VolumeSlider;                                                        /* 0x96F14 */
extern int PauseMode;                                                           /* 0x96F18 */
extern char gNoReplaySaveAllowed;                                               /* 0x96F1C */
extern char gNoSaveGameAllowed[3];                                              /* 0x96F1D */
extern char *RestartText;                                                       /* 0x96F20 */
extern char *TryItText;                                                         /* 0x96F24 */
extern int MenuChanged;                                                         /* 0x96F68 */
extern char EmptyText[4];                                                       /* 0x96F70 */
extern char SfxVolumeText[4];                                                   /* 0x977B4 */
extern char MusicVolumeText[4];                                                 /* 0x977B8 */
extern unsigned char gRaceIndex;                                                /* 0x977BC */
extern PAUSE_TEXT *ActiveMenuText;                                              /* 0x977C0 */
extern PAUSE_TEXT *BaseMenuText;                                                /* 0x977C4 */
extern int BaseMenuNumItems;                                                    /* 0x977C8 */
extern PAUSE_ITEM *ActiveMenu;                                                  /* 0x977CC */
extern PAUSE_ITEM *BaseMenu;                                                    /* 0x977D0 */

void default_selfunc(void);                                                     /* 0x6BD58 */
void default_unselfunc(void);                                                   /* 0x6BD60 */
int default_func(void);                                                         /* 0x6BDA4 */
int viewagain_func(void);                                                       /* 0x6BDAC */
int tryit_func(void);                                                           /* 0x6BDD8 */
int next_func(void);                                                            /* 0x6BE14 */
int continue_func(void);                                                        /* 0x6BE3C */
int restart_func(void);                                                         /* 0x6BE58 */
int exit_func(void);                                                            /* 0x6BF24 */
void sfxvolume_selfunc(void);                                                   /* 0x6BFC8 */
void sfxvolume_unselfunc(void);                                                 /* 0x6BFD8 */
int filmdirector_func(void);                                                    /* 0x6C078 */
int quickreplay_func(void);                                                     /* 0x6C12C */
int SaveReplay(void);                                                           /* 0x6C1E4 */
int SaveGame(void);                                                             /* 0x6C2BC */
int yes_func(void);                                                             /* 0x6C3FC */
int no_func(void);                                                              /* 0x6C438 */
int showmap_func(void);                                                         /* 0x6C490 */
int title_func(void);                                                           /* 0x6C4A4 */
void title_selfunc(void);                                                       /* 0x6C4AC */
void title_unselfunc(void);                                                     /* 0x6C4B4 */
int HandlePauseMenu(PAUSE_ITEM *menu, int selection);                           /* 0x6C4BC */
void SetupMenu(PAUSE_ITEM *menu, int numItems, int selection);                  /* 0x6C8D4 */
int ShowPauseMenu(enum PAUSEMODE_PSX mode);                                     /* 0x6C964 */
/* ---- hand-written, kept by gen_headers.py ---- */
extern int gWantScore;	/* [A] psx-pc: 0: Exit was chosen instead of Enter Score */
/* ---- end of hand-written ---- */

#endif
