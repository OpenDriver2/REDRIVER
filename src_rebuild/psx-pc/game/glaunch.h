/* glaunch.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_GLAUNCH_H
#define DR_GAME_GLAUNCH_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct CHEATS CHEATS;

struct CHEATS
{
  int RearWheelSteer;
  int MiniCars;
  int Stilts;
  int LowGravity;
  int Australia;
  int MagicMirror;
};
DR_SIZE(CHEATS, 24);

typedef enum GAME_TYPE
{
  GT_NEWGAME = 0x0,
  GT_UNK1 = 0x1,
  GT_CHEATS = 0x2,
  GT_TRAINING = 0x3,
  GT_UNK4 = 0x4,
  GT_MISSION = 0x5,
  GT_DEMO = 0x7,
  GT_RENDER = 0x8,
  GT_LOADEDREPLAY = 0x10,
  GT_TRAILBLAZER = 0x11,
  GT_CHECKPOINT = 0x12,
  GT_SURVIVAL = 0x13,
  GT_PURSUIT = 0x14,
  GT_GETAWAY = 0x15,
  GT_DIRTTRACK = 0x16,
  GT_TAKEARIDE = 0x17,
  GT_AFTERMISSION = 0x20,
} GAME_TYPE;
/* ---- end of IDB types ---- */

extern int CheatCodes[8][14];                                                   /* 0x8671C */
extern char *DentingFiles[8];                                                   /* 0x86F00 */
extern IMATRIX aspect;                                                           /* 0x8AA38 */
extern int gTrainingMode;                                                       /* 0x96784 */
extern int gameinit;                                                            /* 0x967B8 */
extern unsigned char NewLevel;                                                  /* 0x967BC */
extern unsigned char LoadedLevel;                                               /* 0x967BD */
extern char IconsLoaded;                                                        /* 0x967BE */
extern int gExitLadder;                                                         /* 0x967C4 */
extern int gInFrontend;                                                         /* 0x967C8 */
extern int demo;                                                                /* 0x967D0 */
extern int gPracticeMode;                                                       /* 0x967D4 */
extern int NumCheats;                                                           /* 0x967D8 */
extern char gReplayEnded;                                                       /* 0x967DD */
extern int gNumCitiesOpen;                                                      /* 0x967E0 */
extern int gLoadedReplay;                                                       /* 0x967E4 */
extern int gCardLoadOk;                                                         /* 0x967F0 */
extern enum GAME_TYPE GameType;                                                 /* 0x967F4 */
extern int gRenderToPlay;                                                       /* 0x967F8 */
extern int gDoSkyDome;                                                          /* 0x967FC */
extern int gDoCredits;                                                          /* 0x96800 */
extern int gInMotel;                                                            /* 0x96804 */
extern int gCurrentMissionNumber;                                               /* 0x96808 */
extern int gTrainingLesson;                                                     /* 0x96810 */
extern int gMissionCompletionState;                                             /* 0x96818 */
extern int gInvincibleCar;                                                      /* 0x9681C */
extern int gPlayerImmune;                                                       /* 0x96820 */
extern int GameLevel;                                                           /* 0x96834 */
extern int gPlayerCarModelType;                                                 /* 0x9683C */
extern int AttractMode;                                                         /* 0x96844 */
extern int gDoInterview;                                                        /* 0x96854 */
extern int gDoTraining;                                                         /* 0x96858 */
extern int gDifficulty;                                                         /* 0x96870 */
extern int gStopPadReads;                                                       /* 0x96878 */
extern int PlayerCar;                                                           /* 0x96888 */
extern char gKeepReplayCameras;                                                 /* 0x96895 */
extern unsigned char NoPlayerControl;                                           /* 0x96899 */
extern int gLastChase;                                                          /* 0x96914 */
extern int saved_game_over;                                                     /* 0x96928 */
extern int lightning;                                                           /* 0x96980 */
extern short gCameraYawOffset;                                                  /* 0x96A68 */
extern int MaxPlayerDamage;                                                     /* 0x96E7C */
extern unsigned int gSavedSp;                                                   /* 0x97068 */
extern int gMissionCompleted;                                                   /* 0x970A8 */
extern int gSinkingTimer;                                                       /* 0x970DC */
extern int gTrainingDemoShown;                                                  /* 0x97110 */
extern int NightAmbient;                                                        /* 0x97128 */
extern int building_far_dist;                                                   /* 0x97144 */
extern int building_near_dist;                                                  /* 0x97148 */
extern CELL_OBJECT **tile_overflow_buffer;                                      /* 0x9715C */
extern int quick_replay;                                                        /* 0x9763C */
extern unsigned int gReplaySettings;                                            /* 0x97640 */
extern unsigned int gReplayCheats;                                              /* 0x97644 */
extern int ThisMotion;                                                          /* 0x976AC */
extern CHEATS gCheatFlags;                                                      /* 0x9D8DC */
extern SAVE_DATA gCardBuffer;                                                   /* 0xA083C */
extern PERCENTAGE_BAR PlayerDamageBar;                                          /* 0xBE9E0 */

void GameInit(void);                                                            /* 0x22818 */
void GameLoop(void);                                                            /* 0x2360C */
void GameStart(void);                                                           /* 0x24754 */
void LaunchGame(void);                                                          /* 0x24F1C */
int ReInitFrontend(void);                                                       /* 0x1C1B00 */
void FlatInit(void);                                                            /* 0x1CB290 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
