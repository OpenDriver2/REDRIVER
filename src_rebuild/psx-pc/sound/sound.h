/* sound.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_SOUND_SOUND_H
#define DR_SOUND_SOUND_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct CHANNEL_DATA CHANNEL_DATA;
typedef struct SAMPLE_DATA SAMPLE_DATA;

struct CHANNEL_DATA
{
#if 0 // [A] psx-pc: the SPU voice attributes (stage 5)
  SpuVoiceAttr attr;
#endif
  unsigned char loop;
  unsigned char locked;
  unsigned short time;
  int samplerate;
  int srcvolume;
  int volumeScale;
  unsigned short srcpitch;
  unsigned short dopplerScale;
  int cameradist;
  int lastcameradist;
  IVECTOR *srcposition;
  IVECTOR position;
  int *srcvelocity;
  int velocity[4];
};
// DR_SIZE(CHANNEL_DATA, 132); // [A] psx-pc: without attr until stage 5

struct SAMPLE_DATA
{
  unsigned int address;
  unsigned int length;
  unsigned int loop;
  unsigned int samplerate;
};
DR_SIZE(SAMPLE_DATA, 16);
/* ---- end of IDB types ---- */

extern int music_paused;                                                        /* 0x96C78 */
extern int *listenerPosition;                                                   /* 0x96C84 */
extern int Song_ID;                                                             /* 0x96C88 */
extern int VABID;                                                               /* 0x96C8C */
extern int gMusicVolume;                                                        /* 0x96C90 */
extern int gMasterVolume;                                                       /* 0x96C94 */
extern int musicSliderActive;                                                   /* 0x96C98 */
extern int effectsSliderActive;                                                 /* 0x96C9C */
extern int vblcounter;                                                          /* 0x97540 */
extern char banks[48];                                                          /* 0xBC9DC */
extern unsigned int channel_lookup[16];                                         /* 0xBCA0C */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern SpuCommonAttr sound_attr;                                                /* 0xBCA4C */
#endif
extern SAMPLE_DATA samples[5][32];                                              /* 0xBCA74 */
extern IVECTOR lis_vel;                                                          /* 0xBD474 */
extern int bankaddr[5];                                                         /* 0xBD484 */
extern CHANNEL_DATA channels[16];                                               /* 0xBD498 */
extern IVECTOR lis_pos;                                                          /* 0xBDCD8 */

void InitSound(void);                                                           /* 0x4D3DC */
void ClearChannelFields(int channel);                                           /* 0x4D4D4 */
void ResetSound(void);                                                          /* 0x4D544 */
void SetReverbState(int on);                                                    /* 0x4D5F8 */
void SetMasterVolume(int vol);                                                  /* 0x4D648 */
void SetListenerPosition(IVECTOR *position);                                     /* 0x4D69C */
int StartSound(int channel, int bank, int sample, int volume, int pitch);       /* 0x4D6B0 */
int Start3DTrackingSound(int channel, int bank, int sample, IVECTOR *position, int *velocity);/* 0x4D740 */
int Start3DSoundVolPitch(int channel, int bank, int sample, int x, int y, int z, int volume, int pitch);/* 0x4D7E4 */
int Start3DSound(int channel, int bank, int sample, int x, int y, int z);       /* 0x4D8B0 */
int CompleteSoundSetup(int channel, int bank, int sample, int pitch);           /* 0x4D968 */
void SetChannelPitch(int channel, int pitch);                                   /* 0x4DACC */
void SetChannelVolume(int channel, int volume);                                 /* 0x4DB84 */
void ComputeDoppler(CHANNEL_DATA *ch);                                          /* 0x4DBF8 */
void SetChannelPosition3(int channel, IVECTOR *position, int *velocity, int volume, int pitch);/* 0x4DDA8 */
void PauseSFX(void);                                                            /* 0x4DE58 */
void PauseSound(void);                                                          /* 0x4DF28 */
void UnPauseSFX(void);                                                          /* 0x4E024 */
void UnPauseSound(void);                                                        /* 0x4E08C */
void StopChannel(int channel);                                                  /* 0x4E118 */
void StopAllChannels(void);                                                     /* 0x4E170 */
void LockChannel(int channel);                                                  /* 0x4E1DC */
int LoadSoundBank(char *address, int length, int bank);                         /* 0x4E214 */
void FreeXM(void);                                                              /* 0x4E348 */
void StartXM(int reverb);                                                       /* 0x4E398 */
void StopXM(void);                                                              /* 0x4E40C */
void PauseXM(void);                                                             /* 0x4E430 */
void SetXMVolume(int volume);                                                   /* 0x4E454 */
int GetFreeChannel(void);                                                       /* 0x4E4B0 */
void UpdateVolumeAttributesM(int channel);                                      /* 0x4E5E4 */
int CalculateVolume(int channel);                                               /* 0x4E67C */
void AllocateReverb(int mode, int depth);                                       /* 0x4E840 */
void VsyncProc(void);                                                           /* 0x4E8A8 */
/* ---- hand-written, kept by gen_headers.py ---- */
void SetReverbEnvironment(int environment);	/* [A] psx-pc */
/* ---- end of hand-written ---- */

#endif
