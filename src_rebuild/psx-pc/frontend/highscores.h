/* highscores.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FRONTEND_HIGHSCORES_H
#define DR_FRONTEND_HIGHSCORES_H

extern int highscore_selection;                                                 /* 0x1CEC58 */
extern int highscore_index;                                                     /* 0x1CEC5C */
extern int highscore_type;                                                      /* 0x1CECB8 */
extern HISCORE_ENTRY *highscore_table;                                          /* 0x1D2E58 */

int SelectShowHighscore(void);                                                  /* 0x1C7730 */
void SetOptionsHighScore(void);                                                 /* 0x1C7900 */
int SelectHiScoreOptions(void);                                                 /* 0x1C7CA8 */
/* ---- hand-written, kept by gen_headers.py ---- */
int ShowHighscoreTable(int index);		/* [A] SelectShowHighscore from a table */
/* ---- end of hand-written ---- */

#endif
