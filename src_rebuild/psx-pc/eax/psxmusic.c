/*
 * eax/psxmusic.c - [A] the music of the PSX version: the XM songs of MUSIC.BIN played by eax/xmplay.c
 * through OpenAL, on the thread of the music stream (eax/alstream.cpp)
 *
 * [A] psx-pc: game6.4g/eax/psxmusic.c under the PSX sound calls (docs/psx_pc_sound.md). The game
 * loads the song itself as the PSX: InitMusic (sound/gamesnd.c) reads MUSIC.BIN, LoadSoundBank
 * (sound/sound.c) gives bank 2 to PSXMusic_LoadBank and the XM_ calls of the game set the song up.
 * So the song table, PSXMusic_Load and FunkUpDaBGMTunez of the PC file are gone (SoundTasks sets the
 * pursuit position). What stays: the SPU of the player (a source per voice, a buffer per sample of
 * the bank, found by its address), the reverb, and XM_Update 60 times a second on the stream thread
 * while a song is set up (Song_ID != -1), which the PSX did in VsyncProc. The XM_ calls of the game
 * and the stream thread take turns by PSXMusic_Lock; the music goes on while the game loads.
 *
 * A bank is a count of samples, a header per sample and the samples in PSX ADPCM, as they are
 * written to the SPU RAM. The SPU is the basics of the OpenAL one of PsyCross (PsyX_SPUAL.cpp): a
 * source per voice, its pitch, gain and pan. Unlike there, the bank is converted once when it is
 * loaded, a buffer per sample with the loop of its ADPCM flags, and a voice finds its sample by the
 * address.
 *
 * The reverb of the SPU is an EFX reverb on an effect slot of the music context; every voice sends
 * to it (REVERB_PRESET, REVERB_GAIN).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define AL_ALEXT_PROTOTYPES
#include <AL/al.h>
#include <AL/alc.h>
#include <AL/alext.h>
#include <AL/efx.h>
#include <AL/efx-presets.h>

#include <SDL.h>

#include "dr_types.h"
#include "debuglog.h"
#include "eax/alstream.h"
#include "eax/xmplay.h"
#include "eax/psxmusic.h"

#define MAX_SAMPLES			128

#define XM_UPDATE_RATE		60		// XM_Update per second (XM_NTSC)

#define SPU_VOICES			24
#define BLOCK_SIZE			16		// bytes of ADPCM
#define BLOCK_SAMPLES		28

// the flags of an ADPCM block
#define ADPCM_LOOP_END		0x1		// jump to the repeat address after this block
#define ADPCM_REPEAT		0x2		// with ADPCM_LOOP_END: loop; without: the voice stops
#define ADPCM_LOOP_START	0x4		// this block is the repeat address

#define STEREO_FACTOR		3.0f	// as PsyCross

// NOTE: the reverb of the SPU (AllocateReverb of REDRIVER2: mode 3, ROOM | STUDIO_A, depth 0x4000 of
// 0x7FFF) as an EFX preset; a guess by ear, not the SPU one. ROOM (0.4 s) was not heard at all
#define REVERB_PRESET		EFX_REVERB_PRESET_QUARRY
#define REVERB_GAIN			1.0f

extern int Song_ID;					// [A] psx-pc: sound/sound.c, -1: no song set up

typedef struct XMSPU_VOICE
{
	ALuint source;
	int addr;			// for the next key on
	int pitch;			// 4096: PSXMUSIC_RATE
	int lvol;			// -0x4000 - 0x3FFF
	int rvol;
	int paused;			// by PSXMusic_Tick
} XMSPU_VOICE;

static SDL_mutex *music_lock;		// the XM player and the bank: the game thread and the stream thread

// the stream thread
static float music_volume = 1.0f;
static int music_paused;
static Uint64 music_next;			// the time of the next XM_Update

static PSXMUSIC_SAMPLE spu_info[MAX_SAMPLES];
static ALuint spu_buffers[MAX_SAMPLES];
static int spu_samples;

static XMSPU_VOICE spu_voices[SPU_VOICES];

static ALuint reverb_slot;			// 0: no EFX, the music plays dry
static ALuint reverb_effect;

static LPALGENEFFECTS palGenEffects;
static LPALDELETEEFFECTS palDeleteEffects;
static LPALEFFECTI palEffecti;
static LPALEFFECTF palEffectf;
static LPALEFFECTFV palEffectfv;
static LPALGENAUXILIARYEFFECTSLOTS palGenAuxiliaryEffectSlots;
static LPALDELETEAUXILIARYEFFECTSLOTS palDeleteAuxiliaryEffectSlots;
static LPALAUXILIARYEFFECTSLOTI palAuxiliaryEffectSloti;
static LPALAUXILIARYEFFECTSLOTF palAuxiliaryEffectSlotf;

//------------------------------------------------------------------------------------------
// The reverb

// [A]
// Makes the reverb slot in the current (music) context; without EFX the music plays dry
static void InitReverb(void)
{
	EFXEAXREVERBPROPERTIES r = REVERB_PRESET;
	ALCdevice *device;

	device = alcGetContextsDevice(alcGetCurrentContext());

	if (device == NULL || !alcIsExtensionPresent(device, "ALC_EXT_EFX"))
	{
		LogQuick("InitReverb: no EFX");
		return;
	}

	palGenEffects = (LPALGENEFFECTS)alGetProcAddress("alGenEffects");
	palDeleteEffects = (LPALDELETEEFFECTS)alGetProcAddress("alDeleteEffects");
	palEffecti = (LPALEFFECTI)alGetProcAddress("alEffecti");
	palEffectf = (LPALEFFECTF)alGetProcAddress("alEffectf");
	palEffectfv = (LPALEFFECTFV)alGetProcAddress("alEffectfv");
	palGenAuxiliaryEffectSlots = (LPALGENAUXILIARYEFFECTSLOTS)alGetProcAddress("alGenAuxiliaryEffectSlots");
	palDeleteAuxiliaryEffectSlots = (LPALDELETEAUXILIARYEFFECTSLOTS)alGetProcAddress("alDeleteAuxiliaryEffectSlots");
	palAuxiliaryEffectSloti = (LPALAUXILIARYEFFECTSLOTI)alGetProcAddress("alAuxiliaryEffectSloti");
	palAuxiliaryEffectSlotf = (LPALAUXILIARYEFFECTSLOTF)alGetProcAddress("alAuxiliaryEffectSlotf");

	if (!palGenEffects || !palDeleteEffects || !palEffecti || !palEffectf || !palEffectfv ||
		!palGenAuxiliaryEffectSlots || !palDeleteAuxiliaryEffectSlots || !palAuxiliaryEffectSloti ||
		!palAuxiliaryEffectSlotf)
	{
		LogQuick("InitReverb: no EFX functions");
		return;
	}

	alGetError();

	palGenEffects(1, &reverb_effect);

	if (alGetError() != AL_NO_ERROR)
	{
		reverb_effect = 0;
		return;
	}

	palEffecti(reverb_effect, AL_EFFECT_TYPE, AL_EFFECT_EAXREVERB);

	if (alGetError() == AL_NO_ERROR)
	{
		palEffectf(reverb_effect, AL_EAXREVERB_DENSITY, r.flDensity);
		palEffectf(reverb_effect, AL_EAXREVERB_DIFFUSION, r.flDiffusion);
		palEffectf(reverb_effect, AL_EAXREVERB_GAIN, r.flGain);
		palEffectf(reverb_effect, AL_EAXREVERB_GAINHF, r.flGainHF);
		palEffectf(reverb_effect, AL_EAXREVERB_GAINLF, r.flGainLF);
		palEffectf(reverb_effect, AL_EAXREVERB_DECAY_TIME, r.flDecayTime);
		palEffectf(reverb_effect, AL_EAXREVERB_DECAY_HFRATIO, r.flDecayHFRatio);
		palEffectf(reverb_effect, AL_EAXREVERB_DECAY_LFRATIO, r.flDecayLFRatio);
		palEffectf(reverb_effect, AL_EAXREVERB_REFLECTIONS_GAIN, r.flReflectionsGain);
		palEffectf(reverb_effect, AL_EAXREVERB_REFLECTIONS_DELAY, r.flReflectionsDelay);
		palEffectfv(reverb_effect, AL_EAXREVERB_REFLECTIONS_PAN, r.flReflectionsPan);
		palEffectf(reverb_effect, AL_EAXREVERB_LATE_REVERB_GAIN, r.flLateReverbGain);
		palEffectf(reverb_effect, AL_EAXREVERB_LATE_REVERB_DELAY, r.flLateReverbDelay);
		palEffectfv(reverb_effect, AL_EAXREVERB_LATE_REVERB_PAN, r.flLateReverbPan);
		palEffectf(reverb_effect, AL_EAXREVERB_ECHO_TIME, r.flEchoTime);
		palEffectf(reverb_effect, AL_EAXREVERB_ECHO_DEPTH, r.flEchoDepth);
		palEffectf(reverb_effect, AL_EAXREVERB_MODULATION_TIME, r.flModulationTime);
		palEffectf(reverb_effect, AL_EAXREVERB_MODULATION_DEPTH, r.flModulationDepth);
		palEffectf(reverb_effect, AL_EAXREVERB_AIR_ABSORPTION_GAINHF, r.flAirAbsorptionGainHF);
		palEffectf(reverb_effect, AL_EAXREVERB_HFREFERENCE, r.flHFReference);
		palEffectf(reverb_effect, AL_EAXREVERB_LFREFERENCE, r.flLFReference);
		palEffectf(reverb_effect, AL_EAXREVERB_ROOM_ROLLOFF_FACTOR, r.flRoomRolloffFactor);
		palEffecti(reverb_effect, AL_EAXREVERB_DECAY_HFLIMIT, r.iDecayHFLimit);
	}
	else
	{
		// no EAX reverb: the standard one
		alGetError();
		palEffecti(reverb_effect, AL_EFFECT_TYPE, AL_EFFECT_REVERB);
		palEffectf(reverb_effect, AL_REVERB_DENSITY, r.flDensity);
		palEffectf(reverb_effect, AL_REVERB_DIFFUSION, r.flDiffusion);
		palEffectf(reverb_effect, AL_REVERB_GAIN, r.flGain);
		palEffectf(reverb_effect, AL_REVERB_GAINHF, r.flGainHF);
		palEffectf(reverb_effect, AL_REVERB_DECAY_TIME, r.flDecayTime);
		palEffectf(reverb_effect, AL_REVERB_DECAY_HFRATIO, r.flDecayHFRatio);
		palEffectf(reverb_effect, AL_REVERB_REFLECTIONS_GAIN, r.flReflectionsGain);
		palEffectf(reverb_effect, AL_REVERB_REFLECTIONS_DELAY, r.flReflectionsDelay);
		palEffectf(reverb_effect, AL_REVERB_LATE_REVERB_GAIN, r.flLateReverbGain);
		palEffectf(reverb_effect, AL_REVERB_LATE_REVERB_DELAY, r.flLateReverbDelay);
		palEffectf(reverb_effect, AL_REVERB_AIR_ABSORPTION_GAINHF, r.flAirAbsorptionGainHF);
		palEffectf(reverb_effect, AL_REVERB_ROOM_ROLLOFF_FACTOR, r.flRoomRolloffFactor);
		palEffecti(reverb_effect, AL_REVERB_DECAY_HFLIMIT, r.iDecayHFLimit);
	}

	palGenAuxiliaryEffectSlots(1, &reverb_slot);

	if (alGetError() != AL_NO_ERROR)
	{
		palDeleteEffects(1, &reverb_effect);
		reverb_effect = 0;
		reverb_slot = 0;
		return;
	}

	palAuxiliaryEffectSloti(reverb_slot, AL_EFFECTSLOT_EFFECT, reverb_effect);
	palAuxiliaryEffectSlotf(reverb_slot, AL_EFFECTSLOT_GAIN, REVERB_GAIN);

	if (alGetError() != AL_NO_ERROR)
		LogQuick("InitReverb: the reverb slot failed");
	else
		LogQuick("InitReverb: the music reverb is on");
}

// [A]
static void FreeReverb(void)
{
	if (reverb_slot)
		palDeleteAuxiliaryEffectSlots(1, &reverb_slot);

	if (reverb_effect)
		palDeleteEffects(1, &reverb_effect);

	reverb_slot = 0;
	reverb_effect = 0;
}

//------------------------------------------------------------------------------------------
// The bank (vagToPcm and decodeSound of PsyCross)

static const float adpcm_k0[5] = { 0.0f, 0.9375f, 1.796875f, 1.53125f, 1.90625f };
static const float adpcm_k1[5] = { 0.0f, 0.0f, -0.8125f, -0.859375f, -0.9375f };

// [A]
// One sample of 4 bits
static short VagToPcm(unsigned char param, int data, float *prev1, float *prev2)
{
	float value;
	int filter;
	int result;

	if (data > 7)
		data -= 16;

	filter = (param >> 4) & 0xF;

	if (filter > 4)
		filter = 4;

	value = (float)data * (float)(1 << (12 - min(param & 0xF, 12)));
	value += *prev1 * adpcm_k0[filter] + *prev2 * adpcm_k1[filter];

	*prev2 = *prev1;
	*prev1 = value;

	result = (int)floorf(value + 0.5f);

	if (result > 32767)
		result = 32767;
	else if (result < -32768)
		result = -32768;

	return (short)result;
}

// [A]
// A sample up to the block that ends it (ADPCM_LOOP_END), and its loop in samples. Returns the
// samples written; loopLength is 0 for a sample that doesn't loop.
// NOTE: [A] psx-pc: not static, the sound effects of LoadSoundBank (sound/sound.c) decode with it
int PSXMusic_DecodeSample(const unsigned char *data, int size, short *out, int *loopStart, int *loopLength)
{
	float prev1;
	float prev2;
	int flags;
	int start;
	int count;
	int i;

	prev1 = 0.0f;
	prev2 = 0.0f;
	start = 0;
	count = 0;

	*loopStart = 0;
	*loopLength = 0;

	for (; size >= BLOCK_SIZE; size -= BLOCK_SIZE, data += BLOCK_SIZE)
	{
		flags = data[1];

		if (flags & ADPCM_LOOP_START)
			start = count;

		for (i = 0; i < BLOCK_SAMPLES; i++)
			out[count++] = VagToPcm(data[0], (data[2 + i / 2] >> ((i & 1) * 4)) & 0xF, &prev1, &prev2);

		if (flags & ADPCM_LOOP_END)
		{
			if (flags & ADPCM_REPEAT)
			{
				*loopStart = start;
				*loopLength = count - start;
			}

			break;
		}
	}

	return count;
}

// [A]
// psx-pc: stops the voices and frees the buffers of the bank
static void FreeBank(void)
{
	int i;

	for (i = 0; i < SPU_VOICES; i++)
	{
		if (spu_voices[i].source)
		{
			alSourceStop(spu_voices[i].source);
			alSourcei(spu_voices[i].source, AL_BUFFER, 0);
		}

		spu_voices[i].paused = 0;
	}

	if (spu_samples)
		alDeleteBuffers(spu_samples, spu_buffers);

	spu_samples = 0;
}

// [A]
// psx-pc: a buffer per sample of the music bank (LoadSoundBank, bank 2). info: the headers with the
// SPU addresses (base added, as the XM player has them); data: the ADPCM of the bank, which starts
// at the SPU address base. On the game thread, where the context is current too.
int PSXMusic_LoadBank(const PSXMUSIC_SAMPLE *info, int count, const unsigned char *data, int length, unsigned int base)
{
	short *pcm;
	unsigned int offset;
	int loopStart;
	int loopLength;
	int samples;
	int size;
	int i;

	if (count < 0 || count > MAX_SAMPLES || length <= 0)
		return 0;

	pcm = (short *)malloc((length / BLOCK_SIZE + 1) * BLOCK_SAMPLES * sizeof(short));

	if (pcm == NULL)
		return 0;

	PSXMusic_Lock();

	FreeBank();

	memcpy(spu_info, info, count * sizeof(PSXMUSIC_SAMPLE));

	alGenBuffers(count, spu_buffers);
	spu_samples = count;

	for (i = 0; i < count; i++)
	{
		samples = 0;
		offset = spu_info[i].address - base;

		if (spu_info[i].address >= base && offset < (unsigned int)length)
		{
			size = min((int)spu_info[i].length, length - (int)offset);
			samples = PSXMusic_DecodeSample(data + offset, size, pcm, &loopStart, &loopLength);
		}

		if (samples == 0)
		{
			pcm[0] = 0;
			samples = 1;
			loopLength = 0;
		}

		alBufferData(spu_buffers[i], AL_FORMAT_MONO16, pcm, samples * sizeof(short), PSXMUSIC_RATE);

		// the loop of the whole sample needs no points
		if (loopLength > 0 && loopStart > 0)
		{
			int points[2] = { loopStart, loopStart + loopLength };
			alBufferiv(spu_buffers[i], AL_LOOP_POINTS_SOFT, points);
		}

		spu_info[i].loop = loopLength > 0;
	}

	PSXMusic_Unlock();

	free(pcm);

	return 1;
}

//------------------------------------------------------------------------------------------
// The interface for the game

// [A]
// psx-pc: the lock of the XM player, for the XM_ calls of the game (sound/sound.c, gamesnd.c)
void PSXMusic_Lock(void)
{
	if (music_lock)
		SDL_LockMutex(music_lock);
}

// [A]
void PSXMusic_Unlock(void)
{
	if (music_lock)
		SDL_UnlockMutex(music_lock);
}

// [A]
// psx-pc: the lock; the XM player is set up by InitSound (sound/sound.c). Before the stream ticks.
int PSXMusic_Init(void)
{
	if (music_lock == NULL)
		music_lock = SDL_CreateMutex();

	return music_lock != NULL;
}

// [A]
// psx-pc: makes the voices in the current (music) context
static void InitVoices(void)
{
	int i;

	InitReverb();

	for (i = 0; i < SPU_VOICES; i++)
	{
		alGenSources(1, &spu_voices[i].source);
		alSourcei(spu_voices[i].source, AL_SOURCE_RELATIVE, AL_TRUE);
		alSourcef(spu_voices[i].source, AL_ROLLOFF_FACTOR, 0.0f);

		if (reverb_slot)
			alSource3i(spu_voices[i].source, AL_AUXILIARY_SEND_FILTER, reverb_slot, 0, AL_FILTER_NULL);

		// what the player set before there was a source
		XMSpu_SetVoicePitch(i, spu_voices[i].pitch);
		XMSpu_SetVoiceVolume(i, spu_voices[i].lvol, spu_voices[i].rvol);
	}

	music_next = SDL_GetPerformanceCounter();
}

// [A]
// The ticker of the music stream (MusicStream_PlayTicker)
// NOTE: [A] psx-pc: XM_Update while a song is set up, with the lock; the voices are made at the
// first tick and live until the stream stops
void PSXMusic_Tick(int tick, float volume)
{
	Uint64 period;
	Uint64 now;
	int i;

	if (tick == MUSIC_TICK_STOP)
	{
		PSXMusic_Lock();

		FreeBank();

		for (i = 0; i < SPU_VOICES; i++)
		{
			if (spu_voices[i].source)
				alDeleteSources(1, &spu_voices[i].source);

			spu_voices[i].source = 0;
		}

		FreeReverb();

		music_paused = 0;

		PSXMusic_Unlock();
		return;
	}

	PSXMusic_Lock();

	if (spu_voices[0].source == 0)
		InitVoices();

	if (volume != music_volume)
	{
		music_volume = volume;

		for (i = 0; i < SPU_VOICES; i++)
			XMSpu_SetVoiceVolume(i, spu_voices[i].lvol, spu_voices[i].rvol);
	}

	if (tick == MUSIC_TICK_PAUSE)
	{
		if (!music_paused)
		{
			for (i = 0; i < SPU_VOICES; i++)
			{
				ALint state;
				alGetSourcei(spu_voices[i].source, AL_SOURCE_STATE, &state);

				spu_voices[i].paused = state == AL_PLAYING;

				if (spu_voices[i].paused)
					alSourcePause(spu_voices[i].source);
			}

			music_paused = 1;
		}

		PSXMusic_Unlock();
		return;
	}

	now = SDL_GetPerformanceCounter();
	period = SDL_GetPerformanceFrequency() / XM_UPDATE_RATE;

	if (music_paused)
	{
		for (i = 0; i < SPU_VOICES; i++)
		{
			if (spu_voices[i].paused)
				alSourcePlay(spu_voices[i].source);

			spu_voices[i].paused = 0;
		}

		music_paused = 0;
		music_next = now;
	}

	// catches up a few, not the time the thread stood still
	if (now > music_next + period * 6)
		music_next = now;

	while (now >= music_next)
	{
		if (Song_ID != -1)
			XM_Update();

		music_next += period;
	}

	PSXMusic_Unlock();
}

// [A]
// After the music stream: nothing ticks any more.
void PSXMusic_Shutdown(void)
{
	if (music_lock)
		SDL_DestroyMutex(music_lock);

	music_lock = NULL;
}

//------------------------------------------------------------------------------------------
// The SPU, only what the player uses (PsyX_SPUAL.cpp of PsyCross)

// [A]
void XMSpu_InitVoice(int channel)
{
	if (channel >= 0 && channel < SPU_VOICES && spu_voices[channel].source)
		alSourceStop(spu_voices[channel].source);
}

// [A]
// The sample, its pitch and volume for the next key on
void XMSpu_SetVoice(int channel, int addr, int pitch, int lvol, int rvol)
{
	if (channel < 0 || channel >= SPU_VOICES)
		return;

	spu_voices[channel].addr = addr;

	XMSpu_SetVoicePitch(channel, pitch);
	XMSpu_SetVoiceVolume(channel, lvol, rvol);
}

// [A]
// The volume as a gain and a pan, as PsyCross. A negative volume (the Dolby surround of the
// player) is the same here.
void XMSpu_SetVoiceVolume(int channel, int lvol, int rvol)
{
	XMSPU_VOICE *voice;
	float left;
	float right;
	float pan;

	if (channel < 0 || channel >= SPU_VOICES)
		return;

	voice = &spu_voices[channel];
	voice->lvol = lvol;
	voice->rvol = rvol;

	if (voice->source == 0)
		return;

	left = min((float)abs(lvol) / 16384.0f, 1.0f);
	right = min((float)abs(rvol) / 16384.0f, 1.0f);

	pan = (acosf(left) + asinf(right)) / 3.14159265f;	// [0, 1]
	pan = (2.0f * pan - 1.0f) * 0.5f;					// a +/- 30 degree arc

	alSource3f(voice->source, AL_POSITION, pan * STEREO_FACTOR, 0.0f, -sqrtf(1.0f - pan * pan));
	alSourcef(voice->source, AL_GAIN, (left + right) * 0.5f * music_volume);
}

// [A]
// Pitch 0 holds the voice where it is (XM_Pause)
void XMSpu_SetVoicePitch(int channel, int pitch)
{
	XMSPU_VOICE *voice;
	ALint state;

	if (channel < 0 || channel >= SPU_VOICES)
		return;

	voice = &spu_voices[channel];

	if (voice->source == 0)
		return;

	alGetSourcei(voice->source, AL_SOURCE_STATE, &state);

	if (pitch == 0 && state == AL_PLAYING)
		alSourcePause(voice->source);
	else if (pitch != 0 && voice->pitch == 0 && state == AL_PAUSED)
		alSourcePlay(voice->source);

	voice->pitch = pitch;

	if (pitch != 0)
		alSourcef(voice->source, AL_PITCH, (float)pitch / 4096.0f);
}

// [A]
// Key on: the sample whose bank holds the address, from that point of it
void XMSpu_SetKey(int on, unsigned int voices)
{
	XMSPU_VOICE *voice;
	unsigned int offset;
	int sample;
	int i;
	int j;

	for (i = 0; i < SPU_VOICES; i++)
	{
		if ((voices & (1u << i)) == 0)
			continue;

		voice = &spu_voices[i];

		if (voice->source == 0)
			continue;

		alSourceStop(voice->source);

		if (!on)
			continue;

		sample = -1;

		for (j = 0; j < spu_samples; j++)
		{
			if ((unsigned int)voice->addr >= spu_info[j].address &&
				(unsigned int)voice->addr < spu_info[j].address + spu_info[j].length)
			{
				sample = j;
				break;
			}
		}

		if (sample < 0)
			continue;

		offset = ((unsigned int)voice->addr - spu_info[sample].address) / BLOCK_SIZE * BLOCK_SAMPLES;

		alSourcei(voice->source, AL_BUFFER, spu_buffers[sample]);
		alSourcei(voice->source, AL_LOOPING, spu_info[sample].loop ? AL_TRUE : AL_FALSE);
		alSourcei(voice->source, AL_SAMPLE_OFFSET, offset);

		if (voice->pitch != 0)
			alSourcePlay(voice->source);
	}
}

// [A]
// As SpuGetAllKeysStatus: 1 while the voice plays (or is held by pitch 0), 0 once it has stopped
void XMSpu_GetAllKeysStatus(char *status)
{
	ALint state;
	int i;

	for (i = 0; i < SPU_VOICES; i++)
	{
		status[i] = 0;

		if (spu_voices[i].source)
		{
			alGetSourcei(spu_voices[i].source, AL_SOURCE_STATE, &state);
			status[i] = state == AL_PLAYING || state == AL_PAUSED;
		}
	}
}
