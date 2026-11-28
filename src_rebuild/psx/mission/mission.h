/* mission.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_MISSION_MISSION_H
#define DR_MISSION_MISSION_H

extern MISSION_PSX mission;                                                     /* 0xC6F04 */

char *DrawOverheadTarget(VECTOR *target);                                       /* 0x55CA0 */
void DrawWorldTarget(MISSION_TARGET_PSX *target);                               /* 0x56A18 */
void DrawOverheadTargets(MISSION_PSX *mission);                                 /* 0x57458 */
void GetTargetPosition(MISSION_TARGET_PSX *target, VECTOR *pos);                /* 0x67E58 */
void InitialiseMissionDefaults(MISSION_PSX *mission);                           /* 0x68384 */
int DrawTimer(int *missionCounts, short x, short y);                            /* 0x6AF48 */
void DrawMission(MISSION_PSX *mission);                                         /* 0x6B4AC */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
