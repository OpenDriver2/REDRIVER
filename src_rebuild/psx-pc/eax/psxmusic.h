/*
 * eax/psxmusic.h - [A] the music of the PSX version in the game, eax/psxmusic.c
 *
 * [A] psx-pc: the SPU voices of the XM player for the PSX sound calls (sound/sound.c, gamesnd.c):
 * the bank comes from LoadSoundBank, the song from InitMusic, XM_Update runs on the stream thread.
 */

#ifndef EAX_PSXMUSIC_H
#define EAX_PSXMUSIC_H

#define PSXMUSIC_RATE		44100	// the rate of pitch 4096 on the SPU

// the header of a sample in a PSX bank (SAMPLE_DATA of sound/sound.h)
typedef struct PSXMUSIC_SAMPLE
{
	unsigned int address;	// in the SPU RAM
	unsigned int length;	// bytes of ADPCM
	unsigned int loop;
	unsigned int samplerate;
} PSXMUSIC_SAMPLE;

int PSXMusic_Init(void);
void PSXMusic_Shutdown(void);
void PSXMusic_Tick(int tick, float volume);

// [A] psx-pc
void PSXMusic_Lock(void);
void PSXMusic_Unlock(void);
int PSXMusic_LoadBank(const PSXMUSIC_SAMPLE *info, int count, const unsigned char *data, int length, unsigned int base);
int PSXMusic_DecodeSample(const unsigned char *data, int size, short *out, int *loopStart, int *loopLength);

// the SPU of eax/xmplay.c
void XMSpu_InitVoice(int channel);
void XMSpu_SetVoice(int channel, int addr, int pitch, int lvol, int rvol);
void XMSpu_SetVoiceVolume(int channel, int lvol, int rvol);
void XMSpu_SetVoicePitch(int channel, int pitch);
void XMSpu_SetKey(int on, unsigned int voices);
void XMSpu_GetAllKeysStatus(char *status);

#endif // EAX_PSXMUSIC_H
