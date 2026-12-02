/* interview.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_IVIEW_INTERVIEW_H
#define DR_IVIEW_INTERVIEW_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct INTERVIEW_TASK_PSX INTERVIEW_TASK_PSX;
typedef struct GHOST_TRAIL_PSX GHOST_TRAIL_PSX;
typedef struct JOYPAD_BUTTON_PSX JOYPAD_BUTTON_PSX;
typedef struct TRAINING_OBJECT_PSX TRAINING_OBJECT_PSX;

struct INTERVIEW_TASK_PSX
{
  unsigned char count;
  unsigned char score;
  unsigned char zones[13];
};
DR_SIZE(INTERVIEW_TASK_PSX, 15);

struct GHOST_TRAIL_PSX
{
  IVECTOR left;
  IVECTOR right;
  SVECTOR view_left;
  SVECTOR view_right;
  int depth;
  unsigned char r;
  unsigned char g;
  unsigned char b;
  unsigned char pad;
};
DR_SIZE(GHOST_TRAIL_PSX, 56);

struct JOYPAD_BUTTON_PSX
{
  int mask;
  short x;
  short y;
};
DR_SIZE(JOYPAD_BUTTON_PSX, 8);

struct TRAINING_OBJECT_PSX
{
  CELL_OBJECT *cop;
  int vx;
  int vy;
  int vz;
};
DR_SIZE(TRAINING_OBJECT_PSX, 16);
/* ---- end of IDB types ---- */

extern int gTrainingDemo;                                                       /* 0x96874 */
extern int TheRecordingCar;                                                     /* 0x96884 */
extern TEXTURE_DETAILS gLineTexture;                                            /* 0xB90E0 */
extern TEXTURE_DETAILS gStopwatchTexture;                                       /* 0xB9160 */
extern TEXTURE_DETAILS gGhostTexture;                                           /* 0xB9190 */
extern TEXTURE_DETAILS gCrossTexture;                                           /* 0xB91D0 */
extern TEXTURE_DETAILS gTasksTexture;                                           /* 0xB91F0 */
extern TEXTURE_DETAILS gJoypadTexture;                                          /* 0xB9270 */
extern int gCarCarCollision;                                                    /* 0x1E3358 */
extern int giInterviewState;                                                    /* 0x1E335C */
extern int BrakeCount;                                                          /* 0x1E3360 */
extern int ReverseCount;                                                        /* 0x1E3364 */
extern short CrossoutPositions[9][2];                                           /* 0x1E3374 */
extern unsigned char task_max[12];                                              /* 0x1E3398 */
extern JOYPAD_BUTTON_PSX JoypadButtons[8];                                      /* 0x1E33A4 */
extern unsigned char StopwatchFlash[16];                                        /* 0x1E33E4 */
extern INTERVIEW_TASK_PSX InterviewZoneTasks[6];                                /* 0x1E33F4 */
extern int InterviewTime;                                                       /* 0x1E3450 */
extern char *TrainingModelNames[8];                                             /* 0x1E3458 */
extern char *TrainingPoleNames[5];                                              /* 0x1E3478 */
extern char gszTrainingSpeechBuffer[104];                                       /* 0x1E3490 */
extern int Doing180;                                                            /* 0x1E34F8 */
extern int Doing360;                                                            /* 0x1E3500 */
extern char gszTrainingTextBuffer[80];                                          /* 0x1E3508 */
extern int gInterviewScore;                                                     /* 0x1E3558 */
extern int TimeTillFastSpin;                                                    /* 0x1E3570 */
extern int gInterviewFrames;                                                    /* 0x1E3588 */
extern int BrakeTest;                                                           /* 0x1E3590 */
extern int old_smashable_count;                                                 /* 0x1E3598 */
extern unsigned char TaskStatus[12];                                            /* 0x1E35A0 */
extern int gGhostWrap;                                                          /* 0x1E35B0 */
extern int giInterviewDamage;                                                   /* 0x1E35B8 */
extern CAR_DATA GhostStart;                                                     /* 0x1E35C0 */
extern int gCurrentGhostTrail;                                                  /* 0x1E3750 */
extern GHOST_TRAIL_PSX gGhostTrail[40];                                         /* 0x1E3758 */
extern int giTrainingScore;                                                     /* 0x1E4018 */
extern char gLastScoringPiece;                                                  /* 0x1E4020 */
extern int TimeTillSpeed;                                                       /* 0x1E4028 */
extern int TimeTillAverageSpin;                                                 /* 0x1E4030 */
extern int trainingObjectCount;                                                 /* 0x1E4038 */
extern int VisitedZones[14];                                                    /* 0x1E4048 */
extern int ReachedSpeed;                                                        /* 0x1E4080 */
extern int TurnCount180;                                                        /* 0x1E4088 */
extern int TurnCount360;                                                        /* 0x1E4090 */
extern int giTrainingSpeechCounter;                                             /* 0x1E4098 */
extern TRAINING_OBJECT_PSX *trainingObjects;                                    /* 0x1E40A0 */
extern int gGivenPraiseTimer;                                                   /* 0x1E40A8 */
extern CAR_DATA ThisCircuitRaceStart;                                           /* 0x1E40B0 */
extern int MaxAngVel;                                                           /* 0x1E4248 */
extern int TimeTillCarCollision;                                                /* 0x1E4268 */
extern int gStopwatchAngle;                                                     /* 0x1E4278 */
extern int ReverseTest;                                                         /* 0x1E4288 */
extern int gTrainingOffPath;                                                    /* 0x1E4298 */
extern int ReverseFlag;                                                         /* 0x1E42A0 */
extern int MaxWheelSpeed;                                                       /* 0x1E42A8 */
extern int gOffPathTimer;                                                       /* 0x1E42B0 */
extern char gClosestPiece;                                                      /* 0x1E42B8 */
extern int LastCarDam;                                                          /* 0x1E42C0 */
extern int gLastLapCount;                                                       /* 0x1E42C8 */
extern int gStopwatchStep;                                                      /* 0x1E42D0 */
extern int gInterviewSpeechPlayed;                                              /* 0x1E42D8 */

void HandleInterviewTasks(void);                                                /* 0x1E0290 */
void InitInterview(void);                                                       /* 0x1E1008 */
void DrawStopwatch(void);                                                       /* 0x1E1248 */
void DrawTasks(void);                                                           /* 0x1E14D4 */
void DrawJoypad(int x);                                                         /* 0x1E16D8 */
int CompleteInterviewTask(int task);                                            /* 0x1E19E4 */
void DrawScaledLine(int task);                                                  /* 0x1E1A14 */
int HandleCrossouts(int task);                                                  /* 0x1E1B70 */
void DrawCrossout(void);                                                        /* 0x1E1BCC */
void InitTrainingMode(void);                                                    /* 0x1E1D30 */
void TrainingHandler(void);                                                     /* 0x1E1E08 */
void InitInterviewTasks(void);                                                  /* 0x1E22CC */
void InitInterviewGhost(void);                                                  /* 0x1E22F4 */
void DrawGhostTrail(void);                                                      /* 0x1E232C */
void AddToGhostTrail(void);                                                     /* 0x1E282C */
void CloseToTrail(void);                                                        /* 0x1E2AB4 */
void DrawTrainingScore(void);                                                   /* 0x1E2CC8 */
void SetTrainingModels(int lesson);                                             /* 0x1E2D70 */
void ControlTrainingReplay(void);                                               /* 0x1E2E70 */
void InitTrainingCar(void);                                                     /* 0x1E320C */
void RestoreTrainingObjects(void);                                              /* 0x1E32A0 */
void InterviewPlaySpeech(SPEECH_QUEUE *pSpeechQueue, int sound);                /* 0x1E3310 */
void EndOfTrainingReplay(void);                                                 /* 0x1E333C */
/* ---- hand-written, kept by gen_headers.py ---- */
/* giInterviewState (the training laps use 0-3 too) */
#define INTERVIEW_START		0
#define INTERVIEW_RUNNING	1
#define INTERVIEW_PASSED	2	/* all tasks done, or the training lap ended */
#define INTERVIEW_OVER		3	/* the time is up, or the car is wrecked */
#define INTERVIEW_INTRO		4	/* "Show us what you can do..." */
/* ---- end of hand-written ---- */

#endif
