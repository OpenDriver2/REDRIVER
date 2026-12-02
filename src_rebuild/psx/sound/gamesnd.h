/* gamesnd.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_SOUND_GAMESND_H
#define DR_SOUND_GAMESND_H

extern int revsvolDrop;                                                         /* 0x96C60 */
extern int revsvolIdleMin;                                                      /* 0x96C64 */
extern int maxrevdrop;                                                          /* 0x96C68 */
extern int maxrevrise;                                                          /* 0x96C6C */
extern int copmusic;                                                            /* 0x96C70 */
extern int current_music_id;                                                    /* 0x97298 */
extern char *address;                                                           /* 0x974BC */
extern int TimeSinceLastSpeech;                                                 /* 0x974C0 */
extern unsigned char *music_pt;                                                 /* 0x974C4 */
extern int gMissionSfxPitch;                                                    /* 0x97798 */
extern int gMissionSfxOn;                                                       /* 0x9779C */
extern int sndCopCar;                                                           /* 0xBC9AC */
extern SPEECH_QUEUE gSpeechQueue;                                               /* 0xBC9BC */

void LoadLevelSFX(int missionNum);                                              /* 0x4C29C */
void StartGameSounds(void);                                                     /* 0x4C438 */
int GetEngineRevs(CAR_DATA *car);                                               /* 0x4C610 */
void ControlCarRevs(CAR_DATA *cp);                                              /* 0x4C72C */
int IsSpeechQueueEmpty(SPEECH_QUEUE *pSpeechQueue);                             /* 0x4C934 */
int PlaySpeech(SPEECH_QUEUE *pSpeechQueue, int sound);                          /* 0x4C96C */
BOOL InitSpeechQueue(SPEECH_QUEUE *speechQueue);                                /* 0x4C9CC */
void DoDopplerSFX(void);                                                        /* 0x4CA5C */
void SoundTasks(void);                                                          /* 0x4CF50 */
void InitMusic(int musicnum);                                                   /* 0x4D208 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
