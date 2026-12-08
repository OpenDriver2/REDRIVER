/* mission.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_MISSION_MISSION_H
#define DR_MISSION_MISSION_H

extern SVECTOR targetArrowVerts[43];                                            /* 0x8B348 */
extern char normalTargetArrowTris[9];                                           /* 0x8B4A0 */
extern char loseTailTargetArrowTris[24];                                        /* 0x8B4AC */
extern char windowTargetArrowTris[30];                                          /* 0x8B4C4 */
extern TARGET_ARROW_MODEL targetArrowModel[4];                                  /* 0x8B4F8 */
extern MISSION_TEXT_PSX CheckpointTexts[2];                                     /* 0x8C228 */
extern MISSION_TEXT_PSX TrailblazerTexts[4];                                    /* 0x8C248 */
extern MISSION_TEXT_PSX DirtTrackTexts[6];                                      /* 0x8C288 */
extern COLOUR_BAND flagsColour[5];                                              /* 0x8C2E8 */
extern int overheadMapScale;                                                    /* 0x96D58 */
extern int CurrentGameMode;                                                     /* 0x96F80 */
extern MISSION_PSX mission;                                                     /* 0xC6F04 */

char *DrawOverheadTarget(IVECTOR *target);                                       /* 0x55CA0 */
void DrawWorldTarget(MISSION_TARGET_PSX *target);                               /* 0x56A18 */
void DrawOverheadTargets(MISSION_PSX *mission);                                 /* 0x57458 */
void GetTargetPosition(MISSION_TARGET_PSX *target, IVECTOR *pos);                /* 0x67E58 */
int DrawTimer(int *missionCounts, short x, short y);                            /* 0x6AF48 */
void DrawMission(MISSION_PSX *mission);                                         /* 0x6B4AC */
/* ---- hand-written, kept by gen_headers.py ---- */

#define MAX_MISSION_TARGETS			6			/* MISSION_PSX.targets[6] */
#define MAX_MISSION_SOUNDS			3			/* MISSION_PSX.sounds[3] */

/* MISSION_TARGET_PSX.flags */
#define TARGET_FLAG_ACTIVE			0x01
#define TARGET_FLAG_WINDOW			0x02		/* NOTE: guess from the IDB note ("window"); DrawMission shows DmsVars[7] */
#define TARGET_FLAG_LOSE_TAIL		0x04		/* "Lose the tail!" */
#define TARGET_FLAG_MAX_SPEED		0x08		/* "Slow down" */
#define TARGET_FLAG_DONE			0x10		/* NOTE: guess: DrawOverheadTargets skips the active targets that have it */
#define TARGET_FLAG_HIDDEN			0x20		/* DrawWorldTarget draws no arrow */
#define TARGET_FLAG_NEGATE_Y		0x40		/* GetTargetPosition negates the height */
#define TARGET_FLAG_NO_STOP_ZONE	0x80		/* passed to DrawTargetArrowModel */

#define TARGET_Y_GROUND				0x7FFFFFFF	/* the target height is the ground height (MapHeight) */
#define MISSION_NO_LIMIT			0x7FFFFFFF	/* a total or lap count without limit, drawn as "~" */
#define MISSION_TIME_SECOND		0x4000		/* mission times are 18.14 fixed point seconds */

/* MISSION_TEXT_PSX.type */
/* [A] psx-pc: the values of the HUD texts after the x of their text, the PC has them in a column */
#define HUD_VALUE_COLUMN		70

#define MISSION_TEXT_LEFT		0		/* text at x, y */
#define MISSION_TEXT_RIGHT		1		/* text right aligned at x */
#define MISSION_TEXT_CENTRED	2		/* text centred on the screen at y */
#define MISSION_TEXT_TIME		3		/* text, then *value as MM:SS:hh */
#define MISSION_TEXT_FORMAT		4		/* text is a printf format for *value */

/* MISSION_PSX.timer_flags */
#define MISSION_TIMER_SHOW			0x04		/* DrawMission draws the timer */
#define MISSION_TIMER_RUNNING		0x08		/* MissionHandler counts the timer */
#define MISSION_TIMER_COUNT_UP		0x80		/* counts up (DMS_COM_TIMEPLAYER), else down to 0 */

/* MISSION_PSX.flags */
#define MISSION_FLAG_WINDOW			0x01		/* DMS_COM_ENABLEWINDOW: the window is open while window < timer */
#define MISSION_FLAG_PLAYER_DAMAGE	0x04		/* the mission fails when the player car is wrecked */
#define MISSION_FLAG_NO_TARGET_PULSE	0x10	/* DMS_COM_DISABLETARGETPULSE; CheckMissionBuildingHit counts while set */

/* MISSION_PSX.target_mode */
#define MISSION_TARGETS_SCRIPT		0			/* ExecuteMissionScript runs the script */
#define MISSION_TARGETS_LIST_START	1			/* the script is a target list from the next word */
#define MISSION_TARGETS_LIST		2			/* x, z pairs up to MISSION_NO_LIMIT, MAX_MISSION_TARGETS at a time */

/* the MISSION_TARGET_PSX defaults (InitialiseMissionDefaults, DMS_COM_SETTARGET and the others) */
#define TARGET_DEFAULT_RADIUS		750
#define TARGET_DEFAULT_OUTER_RADIUS	24000
#define TARGET_DEFAULT_TIMEOUT		450			/* frames, counted with mission.target_timeout */
#define TARGET_DEFAULT_FIELD_14		10
#define TARGET_DEFAULT_ARROW_HEIGHT	1000

/* MISSION_PSX.objective */
#define MISSION_OBJ_FAILED			4080
#define MISSION_OBJ_COMPLETE		0x7FFF		/* MissionHandler: any objective with 0x8000 set */
#define MISSION_OBJ_TARGET			2			/* drive to the targets (HandleMissionTarget) */
#define MISSION_OBJ_SCARE			4			/* scare the passenger (FreakBar, HandleTaxiSounds) */
#define MISSION_OBJ_CHASE			5			/* the chase target (HandleChaseHQTarget) */
#define MISSION_OBJ_TARGET_CAR		6			/* wreck mission.targetCar */
#define MISSION_OBJ_TIMED_OUT		7			/* a target ran out of time (mission.target_timeout) */

/* MISSION_PSX.failed_reason (the message DrawMission shows) */
#define MISSION_FAIL_TIME_UP		1			/* MissionHandler: the timer ran out */
#define MISSION_FAIL_WRECKED		2			/* the player car damage reached MaxPlayerDamage */
#define MISSION_FAIL_LOST_TARGET	3			/* the target got beyond its outer radius */
#define MISSION_CHASE_HIT_DELAYED	5			/* NOTE: guess: HandleChaseHQTarget, the lead car is hit while ChaseHitDelay runs */
#define MISSION_CHASE_HIT			6			/* NOTE: guess: HandleChaseHQTarget, the lead car is hit */
/* ---- end of hand-written ---- */

#endif
