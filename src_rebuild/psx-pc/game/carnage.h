// [A]
/* carnage.h - [A] psx-pc: the Carnage driving game of the PC version (carnage.c) */
#ifndef CARNAGE_H
#define CARNAGE_H

#define GT_CARNAGE				0x18		// GameType, after GT_TAKEARIDE (the PSX enum has no such game)

// the missions of the four cities: numbers the PSX does not use, after Survival (100 - 103).
// They fit the byte of gReplaySettings
#define CARNAGE_MISSION			104
#define NUM_CARNAGE_MISSIONS	4

#define IS_CARNAGE_MISSION(n)	((n) >= CARNAGE_MISSION && (n) < CARNAGE_MISSION + NUM_CARNAGE_MISSIONS)

extern int carnage_score;
extern int carnage_flags;					// 1: the carnage game is on
extern HISCORE_TABLE gCarnageScores[NUM_CARNAGE_MISSIONS];	// SAVES\CARNAGE.HI (saves.c)

void InitCarnage(void);
void ReportCarnage(int type);
void ReportCarnageCarHit(CAR_DATA *cp, LONGVECTOR *delta, int strikeVel);

int GetCarnageLevel(int missionnum);
int BuildCarnageMission(int missionnum, int *script);

#endif // CARNAGE_H
