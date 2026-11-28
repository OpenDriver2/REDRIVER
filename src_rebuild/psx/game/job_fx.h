/* job_fx.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_JOB_FX_H
#define DR_GAME_JOB_FX_H

extern MODEL *gBoxModelPtr;                                                     /* 0x970C8 */
extern int ExBoxDamage;                                                         /* 0x97768 */
extern int TriggerBomb;                                                         /* 0x9776C */
extern int ex_time;                                                             /* 0x97778 */
extern int last_vel_z;                                                          /* 0x9777C */
extern int last_vel_x;                                                          /* 0x97780 */
extern VECTOR x;                                                                /* 0xC6CD8 */
extern VECTOR ex_centre;                                                        /* 0xC6CE8 */

void InitCrate(void);                                                           /* 0x661A8 */
void ControlCrate(void);                                                        /* 0x66224 */
void DrawCrate(void);                                                           /* 0x669B8 */
BOOL initExplosion(void);                                                       /* 0x66CCC */
BOOL DrawExplosion(int angle);                                                  /* 0x66FF0 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
