/* dms.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_MISSION_DMS_H
#define DR_MISSION_DMS_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct DMSVariable DMSVariable;
typedef struct MISSION_LOOKUP MISSION_LOOKUP;

struct DMSVariable
{
  int type;
  void *data;
  char *default_str;
  int default_val;
};
DR_SIZE(DMSVariable, 16);

struct MISSION_LOOKUP
{
  short last;
  short end;
};
DR_SIZE(MISSION_LOOKUP, 4);
/* ---- end of IDB types ---- */

extern IVECTOR *mcsLookTargets[4];                                               /* 0x8B9E8 */
extern DMSVariable DmsVars[73];                                                 /* 0x8BD58 */
extern MISSION_LOOKUP MissionLookup[12];                                        /* 0x8C1E8 */
extern char gHaveStoredData;                                                    /* 0x967DC */
extern int gChaseHQMode;                                                        /* 0x9686C */
extern short gChaseModeHitsRequired;                                            /* 0x96E78 */
extern char gWaitForTargetCar;                                                  /* 0x96FBC */
extern int mission_target_set;                                                  /* 0x975DC */
extern int showMissionTarget;                                                   /* 0x975EC */
extern int zone_check_frame;                                                    /* 0x97784 */
extern int zone_check_result;                                                   /* 0x97788 */
extern char *MissionMallocPtr;                                                  /* 0x9778C */
extern int scare_target;                                                        /* 0x97790 */
extern int gNeedToLoseTail;                                                     /* 0x97794 */
extern int gMusicType;                                                          /* 0x977A0 */
extern MISSION_TARGET_PSX *mission_target;                                      /* 0x977AC */
extern IVECTOR mission_target_pos;                                               /* 0xBE9B4 */
extern MCS_DATA mcsData;                                                        /* 0xC017C */

void AddMissionHitPenalty(MISSION_PSX *mission, int seconds, char quiet);       /* 0x68020 */
int IsCarInMissionZone(MISSION_PSX *mission, IVECTOR *position);                 /* 0x68054 */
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

/* DmsVars entries with side effects (InitMissionVariables, DMS_COM_SET) */
#define DMSV_MAX_PLAYER_DAMAGE			10		/* MaxPlayerDamage, PlayerDamageBar.max follows it */
#define DMSV_CHASE_HITS					31		/* gChaseModeHitsRequired (a short), DamageBar.max follows it */

/* DmsVars entries of the mission messages (type 1, text) */
#define DMSV_TIME_UP_MESSAGE			5
#define DMSV_WINDOW_MESSAGE				7		/* NOTE: guess: shown for TARGET_FLAG_WINDOW */
#define DMSV_LOSE_TAIL_MESSAGE			20		/* "Lose the tail!" */
#define DMSV_WRECKED_MESSAGE			21		/* "You`ve wrecked your car!" */
#define DMSV_LOST_TARGET_MESSAGE		22		/* "You lost your target!" */
#define DMSV_SLOW_DOWN_MESSAGE			36		/* "Slow down" */
#define DMSV_CHASE_HIT_DELAYED_MESSAGE	64
#define DMSV_CHASE_HIT_MESSAGE			65

/* DMSVariable.type */
#define DMSVAR_TEXT						1		/* data points at the text (default_str or the script) */
#define DMSVAR_INT						3		/* data points at the variable */

#define NUM_DMS_VARS					73		/* DmsVars[73] */
#define MISSION_LOOKUP_END				0x7FFF	/* MISSION_LOOKUP.last of the last entry */
/* ---- end of hand-written ---- */

#endif
