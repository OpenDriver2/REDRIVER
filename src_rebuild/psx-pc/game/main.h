/* main.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_MAIN_H
#define DR_GAME_MAIN_H

extern int gFirstFrontendLoad;                                                  /* 0x967C0 */
extern int gTrainingLessonPassed;                                               /* 0x967CC */
extern int gShowMap;                                                            /* 0x967E8 */
extern int gPlayerCopCar;                                                       /* 0x96840 */
extern int gPlayerDrove;                                                        /* 0x96848 */
extern int pauseflag;                                                           /* 0x9687C */
extern unsigned char gHideHud;                                                  /* 0x96896 */
extern int gPlayerUpsideDown;                                                   /* 0x96920 */
extern int gSirenSoundTimer;                                                    /* 0x96FE4 */
extern int num_active_cars;                                                     /* 0x97030 */
extern int gHudEnabled;                                                         /* 0x97074 */
extern int car_models_lump;                                                     /* 0x97078 */
extern int gPlayerSirenOn;                                                      /* 0x97080 */
extern int HitLeadCar;                                                          /* 0x97088 */
extern char *mallocptr;                                                         /* 0x97098 */
extern int game_over;                                                           /* 0x9709C */
extern char gPlayerSteer;                                                       /* 0x970A0 */
extern int gLoadedOverlay;                                                      /* 0x970A4 */
extern int gLoadedMotionCapture;                                                /* 0x970D0 */
extern int CameraCnt;                                                           /* 0x970D8 */
extern int scr_z;                                                               /* 0x970E4 */
extern int gDoCrates;                                                           /* 0x970EC */
extern char *palette_lump;                                                      /* 0x970F0 */
extern unsigned int gPlayerPad;                                                 /* 0x970F4 */
extern int gBobIndex;                                                           /* 0x970FC */
extern int DawnCount;                                                           /* 0x97118 */
extern int saved_leadcar_pos;                                                   /* 0x9711C */
extern unsigned short controller_bits;                                          /* 0x97124 */
extern int SpoolLumpOffset;                                                     /* 0x9722C */
extern int FrameCnt;                                                            /* 0x97534 */
extern char *texturename_buffer;                                                /* 0x97568 */
extern char *modelname_buffer;                                                  /* 0x975A8 */
extern int *ReplayParameterPtr;                                                 /* 0x97668 */
extern SEATED_PEDESTRIANS *seated_pedestrian;                                   /* 0x976CC */
extern int gDoDusk;                                                             /* 0x977A4 */
extern int gDoDawn;                                                             /* 0x977A8 */
extern IVECTOR leadcar_pos;                                                      /* 0xA1AF0 */

void ProcessLumps(char *lump_ptr);                                              /* 0x22344 */
void LoadGameLevel(void);                                                       /* 0x2258C */
void StepSim(void);                                                             /* 0x230B0 */
#ifdef PSX
int main(void);                                                                 /* 0x2452C */
#else
int driver_main(void);                                                          /* 0x2452C, [A] */
#endif
void RenderGame(void);                                                          /* 0x25748 */
int DrawGame(void);                                                             /* 0x25C04 */
void InitGameVariables(void);                                                   /* 0x26040 */
/* ---- hand-written, kept by gen_headers.py ---- */
void nullsub_12(void);
void nullsub_5(void);
extern int gStartPosX;		/* [A] -startpos <x> <z>, as REDRIVER2 (0, 0: not set) */
extern int gStartPosZ;
extern int gDisplayPosition;	/* [A] the player position on the screen, as REDRIVER2 (pause.c Debug Options) */
extern int gUnlockAll;		/* [A] -unlockall, as REDRIVER2 unlockAll */
extern int gStartInMotel;	/* [A] psx-pc: the command line of host_main.c */
extern int gStartMission;
extern int gStartGameType;
extern int gStartLevel;
extern int gStartReplay;
void StepDump(void);		/* [A] the step check (stepdump.c): -stepdump <file> [steps] */
extern char gStepDumpFile[260];
extern int gStepDumpMax;
/* ---- end of hand-written ---- */

#endif
