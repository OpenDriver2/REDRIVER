/* soundoptions.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FRONTEND_SOUNDOPTIONS_H
#define DR_FRONTEND_SOUNDOPTIONS_H

void musicvolume_selfunc(void);                                                 /* 0x6C020 */
void musicvolume_unselfunc(void);                                               /* 0x6C030 */
int SelectAudioOptions(void);                                                   /* 0x1C6748 */
int UpdateVolumeSliders(void);                                                  /* 0x1C6990 */
int EffectsVolumeUp(void);                                                      /* 0x1C6C3C */
int EffectsVolumeDown(void);                                                    /* 0x1C6CA8 */
int MusicVolumeUp(void);                                                        /* 0x1C6D20 */
int MusicVolumeDown(void);                                                      /* 0x1C6D78 */
/* ---- hand-written, kept by gen_headers.py ---- */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_FT4 slider_bar[2];
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_FT4 slider_knob[2];
#endif
void options__audio_selfunc(int flag);
void options__audio_unselfunc(int flag);
int options__audio_choosefunc(void);
/* ---- end of hand-written ---- */

#endif
