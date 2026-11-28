/* replays.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_REPLAYS_H
#define DR_GAME_REPLAYS_H

extern int gAttractReplay;                                                      /* 0x96DE4 */
extern char GreyIcons[24];                                                      /* 0xBEEBC */

void ControlCars(void);                                                         /* 0x1A94C */
int InitMissionReplay(void);                                                    /* 0x244B8 */
int InitTrainingReplay(void);                                                   /* 0x25F48 */
void InitPadRecording(void);                                                    /* 0x58814 */
int StorePingInfo(char carId, char cookie);                                     /* 0x589B4 */
int GetPingInfo(int pingPoint, int *cookie);                                    /* 0x58A00 */
void RecordCamera(int CameraCnt);                                               /* 0x58B2C */
int LoadAttractReplay(void);                                                    /* 0x595B0 */
int LoadChaseReplay(int missionId, int chaseNumber);                            /* 0x59638 */
void cjpPlay(int stream, unsigned int *ppad, char *psteer, char *ptype);        /* 0x5BF2C */
void cjpRecord(int stream, unsigned int *ppad, char *psteer, char *ptype);      /* 0x5BFF0 */
int LoadReplayFromBlock(int missionId, int chaseNumber);                        /* 0x5C318 */
int LoadIndexedFileBlock(char *filename, int blockIndex, char *buffer, int blockSize);/* 0x5C3D0 */
SXYPAIR *TrainingAutoDirect(void);                                              /* 0x5C4C8 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
