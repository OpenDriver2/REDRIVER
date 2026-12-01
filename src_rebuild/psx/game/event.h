/* event.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_EVENT_H
#define DR_GAME_EVENT_H

extern PATH_EVENT *EventsLevel0[15];                                            /* 0x89E08 */
extern PATH_EVENT *EventsLevel1[8];                                             /* 0x89E44 */
extern PATH_EVENT *EventsLevel2[1];                                             /* 0x89E64 */
extern PATH_EVENT *EventsLevel3[3];                                             /* 0x89E68 */
extern PATH_EVENT *EventsLevel4[1];                                             /* 0x89E74 */
extern PATH_EVENT *EventsLevel5[1];                                             /* 0x89E78 */
extern PATH_EVENT *EventsLevel6[1];                                             /* 0x89E7C */
extern PATH_EVENT *EventsLevel7[1];                                             /* 0x89E80 */
extern PATH_EVENT **LevelEvents[8];                                             /* 0x89E84 */
extern unsigned char EventBobTable[32];                                         /* 0x89EA4 */
extern SVECTOR TramSparkOffsets[4];                                             /* 0x89EC4 */
extern int EventStarted;                                                        /* 0x971CC */
extern int EventFinished;                                                       /* 0x971D4 */
extern int EventAtSpeed;                                                        /* 0x971D8 */
extern int EventTrigger;                                                        /* 0x971DC */
extern VECTOR EventTargetPosition;                                              /* 0xA7AAC */

void SetUpEvents(int level, int loadModels);                                    /* 0x3181C */
void DrawEvents(int level);                                                     /* 0x31AE0 */
void StepEvents(int level);                                                     /* 0x32088 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
