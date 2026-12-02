/* mladder.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_MISSION_MLADDER_H
#define DR_MISSION_MLADDER_H

extern SAVE_DATA gSaveData;                                                     /* 0x868DC */
extern int gLadderState;                                                        /* 0x96814 */
extern int mladder_level;                                                       /* 0x96F90 */
extern MLADDER_ROOM_PSX *mladder_rooms;                                         /* 0x977E0 */
extern MLADDER_ROOM_PSX *mladder_room;                                          /* 0x977E4 */
extern int mladder_flags;                                                       /* 0x977E8 */
extern MLADDER_CMD *mladder_command;                                            /* 0x977EC */
extern MLADDER_CMD *mladder_commands;                                           /* 0x977F0 */

int LoadMissionLadder(void);                                                    /* 0x6EACC */
int InitMissionLadder(void);                                                    /* 0x6EB48 */
void RunMissionLadder(void);                                                    /* 0x6EB74 */
int TriggerFlag(int flagIndex);                                                 /* 0x6EE90 */
BOOL FlagTriggered(int flagIndex);                                              /* 0x6EEAC */
MLADDER_CMD *RunLadderRoom(MLADDER_ROOM_PSX *room);                             /* 0x6EEC4 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
