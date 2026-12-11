/* xaplay.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_SOUND_XAPLAY_H
#define DR_SOUND_XAPLAY_H

void GetXAData(int flags, int index);                                           /* 0x6F2DC */
void SetXAVolume(int volume);                                                   /* 0x6F478 */
BOOL FadeOutXA(void);                                                           /* 0x6F4D8 */
void PrepareXA(void);                                                           /* 0x6F57C */
void PlayXA(int type, int num, int channel);                                    /* 0x6F5CC */
int XAPrepared(void);                                                           /* 0x6F6DC */
int UnprepareXA(void);                                                          /* 0x6F6E8 */
int StopXA(void);                                                               /* 0x6F728 */
/* ---- hand-written, kept by gen_headers.py ---- */
float XASpeechVolume(void);		/* [A] psx-pc: the effects volume (gMasterVolume) as 0 - 1 */
void ApplyXAVolume(void);		/* [A] psx-pc: the XA stream at the serial volume and the volume setting */
/* ---- end of hand-written ---- */

#endif
