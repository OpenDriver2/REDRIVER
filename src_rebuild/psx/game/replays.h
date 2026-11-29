/* replays.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_REPLAYS_H
#define DR_GAME_REPLAYS_H

extern char replayBlockIndices[20];                                             /* 0x8B6D8 */
extern PLAYBACKCAMERA *ThisChange;                                              /* 0x96DB0 */
extern PLAYBACKCAMERA *LastChange;                                              /* 0x96DB4 */
extern void *PingBuffer;                                                        /* 0x96DC8 */
extern int PingBufferPos;                                                       /* 0x96DCC */
extern int gChaseStreamSize;                                                    /* 0x96DE0 */
extern int gAttractReplay;                                                      /* 0x96DE4 */
extern PLAYBACKCAMERA *PlaybackCamera;                                          /* 0x97608 */
extern int PlayMode;                                                            /* 0x97618 */
extern int menuactive;                                                          /* 0x9761C */
extern int way_distance;                                                        /* 0x97620 */
extern int CursorX;                                                             /* 0x97624 */
extern int TimeToWay;                                                           /* 0x9762C */
extern int AutoDirect;                                                          /* 0x97648 */
extern unsigned char playbackrun[3];                                            /* 0x97654 */
extern SXYPAIR *PlayerWayRecordPtr;                                             /* 0x9765C */
extern char CameraChanged;                                                      /* 0x97660 */
extern int maxpad;                                                              /* 0x97664 */
extern PADRECORD *gChaseStreamStart;                                            /* 0x9766C */
extern char GreyIcons[24];                                                      /* 0xBEEBC */
extern PADRECORD *PadRecordBufferEnd[3];                                        /* 0xBEEE0 */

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
extern char _ChaseCarType;														/* 0x967BF, the chase car model (DMS SETLEADCARMODEL) */
/* ---- end of hand-written ---- */

#endif
