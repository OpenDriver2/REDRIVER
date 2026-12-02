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

extern int gTrainingLessonPassed;                                               /* 0x967CC */
extern int gShowMap;                                                            /* 0x967E8 */
extern int pauseflag;                                                           /* 0x9687C */
extern int ActiveMenuItem;                                                      /* 0x96F08 */
extern int VolumeSlider;                                                        /* 0x96F14 */
extern char gNoReplaySaveAllowed;                                               /* 0x96F1C */
extern unsigned char gRaceIndex;                                                /* 0x977BC */
extern PAUSE_TEXT *ActiveMenuText;                                              /* 0x977C0 */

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
/* ---- end of hand-written ---- */

#endif
