/* options.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FLAT_OPTIONS_H
#define DR_FLAT_OPTIONS_H

extern MOTEL_SLIDERFUNC moteloptions_sliderfuncs[4];                            /* 0x1CF810 */

int DoMotelControls(void);                                                      /* 0x1CCD58 */
void SetupMotelControls(void);                                                  /* 0x1CCDF4 */
void SetOptionsMotelControls(void);                                             /* 0x1CCE18 */
void FlashMotelControlsItem(void);                                              /* 0x1CCEDC */
int DoMotelOptions(void);                                                       /* 0x1CD5A8 */
void SetupMotelOptions(void);                                                   /* 0x1CD780 */
void SetOptionsMotelOptions(void);                                              /* 0x1CD7C0 */
void FlashMotelOptionsItem(void);                                               /* 0x1CD90C */
void ResetMotelMenuItem(int item);                                              /* 0x1CD9FC */
void MotelSfxVolumeUp(void);                                                    /* 0x1CDB98 */
void MotelSfxVolumeDown(void);                                                  /* 0x1CDBD0 */
void MotelMusicVolumeUp(void);                                                  /* 0x1CDC0C */
void MotelMusicVolumeDown(void);                                                /* 0x1CDC44 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
