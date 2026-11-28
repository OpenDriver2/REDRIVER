/* scores.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_SCORES_H
#define DR_GAME_SCORES_H

void SetGameTargetFromHighScore(unsigned int *target, int type, HISCORE_ENTRY *table);/* 0x6E39C */
HISCORE_ENTRY *GetHighScoreTable(int type, int index);                          /* 0x6E418 */
int MakeTrailblazerScore(int time, int flags);                                  /* 0x6E4C0 */
int GetTrailblazerScorePosition(int packedScore, HISCORE_TABLE *scoreTable);    /* 0x6E4CC */
int GetSurvivalScorePosition(int time, HISCORE_TABLE *scoreTable);              /* 0x6E558 */
int GetTimeTrialScorePosition(int time, int bestLap, HISCORE_TABLE *scoreTable, int *result);/* 0x6E598 */
int GetCheckpointScorePosition(int time, HISCORE_TABLE *scoreTable);            /* 0x6E604 */
int FindPlayerScorePosition(int *score, int gameType, int raceIndex);           /* 0x6E854 */
int InsertHighScore(HISCORE_TABLE *scoreTable, int position, char *name, int score);/* 0x6EA0C */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
