/*
 * eax/pcsound.h - globals and functions of eax/pcsound.c used by other files
 *
 * [A] psx-pc: game6.4g/sound.h with the names of eax/pcsound.c (PcStartSound,
 * PcSetListenerPosition, gEffectsVolume) and the functions for the PSX banks.
 */

#ifndef EAX_PCSOUND_H
#define EAX_PCSOUND_H

#include "sdk_types.h"
#include "pc_types.h"

// globals
extern SOUND_CALLBACKS SoundCalls;
extern DSOUND_CARD_INFO SoundDevices[];
extern int num_soundcards;
extern int EnableEAX;

// [A] psx-pc: SetSoundSystemEnvironment, the ones used of the table in eax/alsound.c
#define SOUND_ENVIRONMENT_OUTSIDE	(-2)	// dry, the reverb rings out
#define SOUND_ENVIRONMENT_NONE		(-1)	// dry at once
#define SOUND_ENVIRONMENT_GARAGE	3		// EAX parking lot; the PC does not use it
#define SOUND_ENVIRONMENT_TUNNEL	6		// EAX sewer pipe, the PC's under any roof (SoundTasks)
extern float gEffectsVolume;	// [A] psx-pc: the PC gMasterVolume

// functions
extern int ChangeSample(char *filename, int sample);
extern int ChannelInUse(int channel);
extern void InitSoundDevices(void);
extern int InitSoundSystem(int device, int mode, int useEAX);
extern int LoadSounds(char *filename, unsigned short bank);
extern void LockSoundChannel(int channel);
extern void PauseSounds(void);
extern int Play3DSound(int sample, int channel, float x, float y, float z);
extern void ReallyUpdateSound(void);
extern void ReleaseSample(int sample);
extern void ReleaseSounds(void);
extern void SetEffectsVolume(float volume);
extern void PcSetListenerPosition(float x, float y, float z);
extern void SetSoundFreq(int channel, int frequency);
extern void SetSoundPos(int channel, float x, float y, float z);
extern void SetSoundSystemDoppler(int enabled);
extern void SetSoundSystemEnvironment(int environment);
extern void SetSoundSystemFormat(int bits, int freq);
extern void SetSoundSystemMode(int mode);
extern void SetSoundVol(int channel, int volume);
extern void SetTrackingSound(int channel, IVECTOR *position);
extern void ShutdownSoundSystem(void);
extern void SimplePlaySound(int sample, int channel, int frequency);
extern void PcStartSound(int channel, int sample, float x, float y, float z);
extern void StopSound(int channel);
extern void StopSounds(void);
extern void UnPauseSounds(void);
extern void UnlockAllSoundChannels(void);
extern void UpdateSound(void);

// [A] psx-pc: the PSX banks
extern int LoadPsxSample(int sample, const short *pcm, int count, int rate, int loopStart, int loopLength);
extern void SetSound3D(int channel, int on);
extern IVECTOR *GetListenerCarLocation(void);	// sound/sound.c

// [A] what SetChannelMode takes and GetChannelStatus gives: the DirectSound values (DS3DMODE_NORMAL,
// DS3DMODE_DISABLE, DSBSTATUS_PLAYING), which eax/directsound.c passes straight through
#define CHANNEL_MODE_NORMAL		0
#define CHANNEL_MODE_DISABLE	2
#define CHANNEL_STATUS_PLAYING	1

#endif // EAX_PCSOUND_H
