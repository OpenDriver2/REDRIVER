/* dms.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_MISSION_DMS_H
#define DR_MISSION_DMS_H

extern DMSVariable DmsVars[73];                                                 /* 0x8BD58 */
extern char gWaitForTargetCar;                                                  /* 0x96FBC */
extern int mission_target_set;                                                  /* 0x975DC */
extern int showMissionTarget;                                                   /* 0x975EC */
extern int zone_check_frame;                                                    /* 0x97784 */
extern int zone_check_result;                                                   /* 0x97788 */
extern char *MissionMallocPtr;                                                  /* 0x9778C */
extern int gMusicType;                                                          /* 0x977A0 */
extern MISSION_TARGET_PSX *mission_target;                                      /* 0x977AC */
extern VECTOR mission_target_pos;                                               /* 0xBE9B4 */

void AddMissionHitPenalty(MISSION_PSX *mission, int seconds, char quiet);       /* 0x68020 */
int IsCarInMissionZone(MISSION_PSX *mission, VECTOR *position);                 /* 0x68054 */
void CheckMissionBuildingHit(MISSION_PSX *mission);                             /* 0x6821C */
void RestoreCarState(CAR_DATA *cp, SAVED_PLAYER_POS_PSX *data);                 /* 0x682C0 */
void SetupMissionMalloc(void);                                                  /* 0x68360 */
void InitialiseMissionDefaults(MISSION_PSX *mission);                           /* 0x68384 */
void LoadMission(int missionnum);                                               /* 0x686BC */
int *GetNextMissionCommand(int *cmd);                                           /* 0x687D4 */
void CompileMissionCommand(int *script, int *end);                              /* 0x68928 */
void InitMissionVariables(void);                                                /* 0x68B88 */
void ExecuteMissionScript(MISSION_PSX *mission);                                /* 0x68C6C */
int HandleMissionTarget(MISSION_PSX *mission, MISSION_TARGET_PSX *target);      /* 0x69D08 */
void HandleChaseHQTarget(MISSION_PSX *mission, MISSION_TARGET_PSX *target);     /* 0x6A178 */
void HandleMissionObjective(MISSION_PSX *mission);                              /* 0x6A318 */
int AddMissionZone(MISSION_PSX *mission, int radius, int x, int z);             /* 0x6A60C */
void UpdateMissionSounds(MISSION_PSX *mission);                                 /* 0x6A6C8 */
void MissionHandler(MISSION_PSX *mission);                                      /* 0x6A934 */
int FormatTimeString(char *buffer, int time, char hundredths);                  /* 0x6ACC8 */
int DrawMissionTextItem(MISSION_TEXT_PSX *text);                                /* 0x6B320 */
int DrawMissionTexts(MISSION_TEXT_PSX *texts, int count);                       /* 0x6B450 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
