#include "driver.h"
/* Driver 1 PSX - low-level SPU sound system.
   IDA folder: GAME/SOUND.C, addresses 0x4D3DC-0x4E908.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.

   [A] psx-pc: the SPU calls go to the sound of the PC engine (eax/pcsound.c over OpenAL); the
   bookkeeping of the channels (time, loop, locked, ...) stays as the PSX, the game step reads it
   (docs/psx_pc_sound.md). PSX channel n is PC channel n. The XM player is eax/xmplay.c on the SPU
   voices of eax/psxmusic.c; its XM_Update runs on the music stream thread, so the XM calls here
   take PSXMusic_Lock. */

#include "config.h"				/* [A] psx-pc: gUseReverb */
#include "eax/pcsound.h"		/* [A] psx-pc: the PC sound engine */
#include "eax/alstream.h"
#include "eax/psxmusic.h"
#include "eax/xmplay.h"

/* Data in address order. */
char banks[48];					/* 0xBC9DC */
unsigned int channel_lookup[16];		/* 0xBCA0C */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
SpuCommonAttr sound_attr;			/* 0xBCA4C */
#endif
SAMPLE_DATA samples[5][32];			/* 0xBCA74 */
IVECTOR lis_vel;						/* 0xBD474 */
int bankaddr[5];					/* 0xBD484 */
CHANNEL_DATA channels[16];			/* 0xBD498 */
IVECTOR lis_pos;						/* 0xBDCD8 */

/* NOTE: globals at 0x96C74-0x96C8C, owned here (SOUND.C is their only writer). */
int sound_paused;
int music_paused;
int master_volume;
int stop_sound_handler;
int *listenerPosition;

/* NOTE: constant banksize table at 0x8AA24, read-only data of this folder. */
static const int banksize[5] = { 163840, 1024, 102400, 65536, 137216 };

/* Data owned by this file: the IDB types and initial values, in address order. */
int Song_ID = -1;	/* 0x96C88 */
int VABID = -1;	/* 0x96C8C */
int gMusicVolume = -5000;	/* 0x96C90 */
int gMasterVolume;	/* 0x96C94 */
int musicSliderActive = 1;	/* 0x96C98 */
int effectsSliderActive = 1;	/* 0x96C9C */
int vblcounter;	/* 0x97540 */

// [A] psx-pc: the SPU address of the first bank. NOTE: a guess: the start of the SPU RAM after the
// system area (0x1010), where SpuMalloc gives the first block; the addresses only name the samples
// (the XM player finds a sample by its address).
#define SPU_BANK_START		0x1010

#define PC_BANK_SAMPLES		32		// [A] psx-pc: the PC sample of a PSX one: bank * 32 + sample

// [A]
// psx-pc: the PC sound once: the music stream with the XM ticker, the OpenAL device (the default
// one, with the reverb for SetReverbState).
static void InitHostSound(void)
{
	static int done;

	if (done)
		return;

	done = 1;

	PSXMusic_Init();

	if (!InitMusicStream())
		printWarning("InitHostSound: no music stream\n");

	InitSoundDevices();

	if (!InitSoundSystem(0, 0, 1))
		printWarning("InitHostSound: no sound device\n");

	MusicStream_PlayTicker(PSXMusic_Tick);
}

// [A]
// psx-pc: the SPU pitch (4096: 44100 Hz) in Hz for SetSoundFreq
static int SpuPitchToFreq(int pitch)
{
	return pitch * 44100 / 4096;
}

// [A]
// psx-pc: the squares of the GTE (gte_ldlvl, gte_sqr0, gte_stlvnl): IR1-3 hold the low 16 bits
static int GteSqrSum(const IVECTOR *d)
{
	int x = (short)d->vx;
	int y = (short)d->vy;
	int z = (short)d->vz;

	return x * x + y * y + z * z;
}

// [A]
// psx-pc: the location of the car the listener moves with (UpdateSound, eax/pcsound.c), NULL for
// none: car 0 in the cameras where SoundTasks takes the listener velocity (lis_vel) from it.
IVECTOR *GetListenerCarLocation(void)
{
	if (cameraview == 0 || cameraview == 2)
		return &car_data[0].location;
	return NULL;
}

/* [0x4D3DC] [D] [A] */
/* NOTE: [A] XM_OnceOffInit takes the video mode (PAL or NTSC) instead of the fixed 0 (NTSC),
   as REDRIVER2. */
// NOTE: [A] psx-pc: the PC sound is set up the first time (InitHostSound). SpuInit, SpuInitMalloc
// and SpuSetMute are left out; the banks get fixed SPU addresses (SPU_BANK_START) instead of
// SpuMalloc. XM_OnceOffInit takes NTSC: eax/psxmusic.c updates 60 times a second. VsyncProc is no
// callback: GameLoop calls it twice a frame.
void InitSound(void)
{
	int i;
	unsigned int *lookup;
	int addr;

	InitHostSound();

	AllocateReverb(5, 0x4000);
	addr = SPU_BANK_START;
	for (i = 0; i < 5; i++)
	{
		bankaddr[i] = addr;
		addr += banksize[i];
	}
	lookup = channel_lookup;
	for (i = 0; i < 16; i++)
		*lookup++ = 1U << i;
	ResetSound();
	PSXMusic_Lock();
	XM_OnceOffInit(XM_NTSC);
	PSXMusic_Unlock();
	SetMasterVolume(gMasterVolume);
#if 0 // the PSX code
	SpuInit();
	SpuInitMalloc(5, banks);
	SpuSetMute(1);
	AllocateReverb(5, 0x4000);
	for (i = 0; i < 5; i++)
	{
		bankaddr[i] = SpuMalloc(banksize[i]);
		if (bankaddr[i] == -1)
			exit(-1);
	}
	lookup = channel_lookup;
	for (i = 0; i < 16; i++)
		*lookup++ = 1U << i;
	ResetSound();
	XM_OnceOffInit(GetVideoMode());	// [A] PAL or NTSC here
	SetMasterVolume(gMasterVolume);
	VSyncCallback(VsyncProc);
	SpuSetMute(0);
#endif
}

/* [0x4D4D4] [D] */
void ClearChannelFields(int channel)
{
	CHANNEL_DATA *ch = &channels[channel];

	ch->srcvolume = -10000;
	ch->srcpitch = 4096;
	ch->loop = 0;
	ch->locked = 0;
	ch->time = 0;
	ch->samplerate = 0;
	ch->volumeScale = 4096;
	ch->dopplerScale = 4096;
	ch->srcposition = 0;
	ch->position.vx = 0;
	ch->position.vy = 0;
	ch->position.vz = 0;
	ch->srcvelocity = channels[channel].velocity;
	ch->velocity[0] = 0;
	ch->velocity[1] = 0;
	ch->velocity[2] = 0;
}

/* [0x4D544] [D] [A] */
// NOTE: [A] psx-pc: the PC channels are stopped. The PSX leaves its voices on with their attributes
// cleared (volume 0), so they are silent from the next UnPauseSound. The master volume of the SPU
// (SpuSetCommonAttr) is left out.
void ResetSound(void)
{
	int i;
	CHANNEL_DATA *ch;

	stop_sound_handler = 1;
	sound_paused = 0;
	music_paused = 0;
	ch = channels;
	for (i = 0; i < 16; i++, ch++)
	{
		memset(ch, 0, sizeof(CHANNEL_DATA));
		StopSound(i);
		ClearChannelFields(i);
	}
	stop_sound_handler = 0;
#if 0 // the PSX code
	stop_sound_handler = 1;
	sound_attr.mvol.left = 0x3FFF;
	sound_attr.mvol.right = 0x3FFF;
	sound_paused = 0;
	music_paused = 0;
	sound_attr.mask = 3;
	SpuSetCommonAttr(&sound_attr);
	ch = channels;
	for (i = 0; i < 16; i++, ch++)
	{
		memset(ch, 0, sizeof(CHANNEL_DATA));
		ch->attr.volmode.left = 0;
		ch->attr.volmode.right = 0;
		ch->attr.voice = channel_lookup[i];
		ClearChannelFields(i);
	}
	stop_sound_handler = 0;
#endif
}

// [A]
// psx-pc: the reverb of the effects (SOUND_ENVIRONMENT_*, eax/pcsound.h), set only when it changes;
// none with gUseReverb off (the motel options).
void SetReverbEnvironment(int environment)
{
	static int last_environment = SOUND_ENVIRONMENT_NONE;

	if (!gUseReverb)
		environment = SOUND_ENVIRONMENT_NONE;

	if (environment == last_environment)
		return;

	last_environment = environment;
	SetSoundSystemEnvironment(environment);
}

/* [0x4D5F8] [D] [A] */
// NOTE: [A] psx-pc: the reverb of the PC sound engine, the SPU one (AllocateReverb) is not kept; the
// speech (voice 9) has it too, as on the PC. The music has the reverb of eax/psxmusic.c.
void SetReverbState(int on)
{
	SetReverbEnvironment(on ? SOUND_ENVIRONMENT_GARAGE : SOUND_ENVIRONMENT_NONE);
#if 0 // the PSX code
	int v;

	if (on != 0)
	{
		SpuSetReverbVoice(1, 0xFFFDFFu);
		v = 1;
	}
	else
	{
		SpuSetReverbVoice(0, 0xFFFFFFu);
		v = 0;
	}
	SpuSetReverb(v);
#endif
}

/* [0x4D648] [D] [A] */
// NOTE: [A] psx-pc: the volume goes to the PC effects volume (0 - 1, linear as the PSX one)
void SetMasterVolume(int vol)
{
	int v = vol + 10000;
	int clamped;

	gMasterVolume = vol;
	if (v >= 0 && v < 10001)
		clamped = v;
	else if (v >= 10001)
		clamped = 10000;
	else
		clamped = 0;
	master_volume = clamped + (clamped >> 1) + (clamped >> 3) + (clamped >> 7);

	gEffectsVolume = (float)clamped / 10000.0f;
	SetEffectsVolume(gEffectsVolume);
}

/* [0x4D69C] [D] */
// NOTE: sound (guess): stores a listener position pointer; the global is
// write-only in the IDB.
void SetListenerPosition(IVECTOR *position)
{
	listenerPosition = (int *)&position->vx;
}

/* [0x4D6B0] [D] */
int StartSound(int channel, int bank, int sample, int volume, int pitch)
{
	int chan = channel;

	if (chan < 0)
		chan = GetFreeChannel();
	if ((unsigned int)chan >= 16)	/* sltiu: -1 (no free channel) fails too */
		return -1;
	channels[chan].srcvolume = volume;
	return CompleteSoundSetup(chan, bank, sample, pitch);
}

/* [0x4D740] [D] */
int Start3DTrackingSound(int channel, int bank, int sample, IVECTOR *position, int *velocity)
{
	int chan = channel;
	CHANNEL_DATA *ch;

	if (chan < 0)
		chan = GetFreeChannel();
	if ((unsigned int)chan >= 16)	/* sltiu: -1 (no free channel) fails too */
		return -1;
	ch = &channels[chan];
	ch->srcposition = position;
	ch->srcvolume = 0;
	ch->srcvelocity = velocity;
	ch->srcpitch = 4096;
	return CompleteSoundSetup(chan, bank, sample, 4096);
}

/* [0x4D7E4] [D] */
int Start3DSoundVolPitch(int channel, int bank, int sample, int x, int y, int z, int volume, int pitch)
{
	int chan = channel;
	CHANNEL_DATA *ch;

	if (chan < 0)
		chan = GetFreeChannel();
	if ((unsigned int)chan >= 16)	/* sltiu: -1 (no free channel) fails too */
		return -1;
	ch = &channels[chan];
	ch->srcposition = &ch->position;
	ch->position.vx = x;
	ch->position.vy = y;
	ch->position.vz = z;
	ch->srcpitch = (unsigned short)pitch;
	ch->srcvolume = volume;
	return CompleteSoundSetup(chan, bank, sample, pitch);
}

/* [0x4D8B0] [D] */
int Start3DSound(int channel, int bank, int sample, int x, int y, int z)
{
	int chan = channel;
	CHANNEL_DATA *ch;

	if (chan < 0)
		chan = GetFreeChannel();
	if ((unsigned int)chan >= 16)	/* sltiu: -1 (no free channel) fails too */
		return -1;
	ch = &channels[chan];
	ch->srcposition = &ch->position;
	ch->position.vx = x;
	ch->position.vy = y;
	ch->position.vz = z;
	ch->srcvolume = 0;
	return CompleteSoundSetup(chan, bank, sample, 4096);
}

/* [0x4D968] [D] [A] */
// NOTE: [A] psx-pc: the PC channel plays the sample (bank * 32 + sample) at the SPU pitch; with a
// position it is a 3D sound following it (SetTrackingSound, y up as the PC), else at the listener.
// The volume is set after the start (UpdateVolumeAttributesM), the PC sets none on a free channel.
// While paused the PC effects volume is 0 (PauseSounds), as the PSX starts it at volume 0.
int CompleteSoundSetup(int channel, int bank, int sample, int pitch)
{
	SAMPLE_DATA *s = &samples[bank][sample];
	int v6 = s->samplerate * pitch;	/* 32 bit (mflo) */
	int v7 = v6 / 44100;
	int v8;
	int v10;
	CHANNEL_DATA *ch;
	IVECTOR *pos;

	if (v7 >= 0x4000)
		v7 = 0x3FFF;
	v8 = (v6 >> 12) / 60;
	if (v8 == 0)
		return -1;	/* too low a pitch: no sound */
	v10 = (int)((unsigned int)s->length / (unsigned int)v8);	/* divu */
	ch = &channels[channel];
	stop_sound_handler = 1;
	ch->loop = (unsigned char)s->loop;
	ch->time = (unsigned short)(2 * v10);
	ch->samplerate = (int)s->samplerate;

	pos = ch->srcposition;
	if (pos != 0)
		PcStartSound(channel, bank * PC_BANK_SAMPLES + sample, (float)pos->vx, (float)-pos->vy, (float)pos->vz);
	else
		PcStartSound(channel, bank * PC_BANK_SAMPLES + sample, 0.0f, 0.0f, 0.0f);
	SetSound3D(channel, pos != 0);
	SetTrackingSound(channel, pos);
	SetSoundFreq(channel, SpuPitchToFreq(v7));
	UpdateVolumeAttributesM(channel);

	stop_sound_handler = 0;
	return channel;
#if 0 // the PSX code
	SAMPLE_DATA *s = &samples[bank][sample];
	int v6 = s->samplerate * pitch;	/* 32 bit (mflo) */
	int v7 = v6 / 44100;
	int v8;
	int v10;
	CHANNEL_DATA *ch;

	if (v7 >= 0x4000)
		v7 = 0x3FFF;
	v8 = (v6 >> 12) / 60;
	if (v8 == 0)
		return -1;	/* too low a pitch: no sound */
	v10 = (int)((unsigned int)s->length / (unsigned int)v8);	/* divu */
	UpdateVolumeAttributesM(channel);
	ch = &channels[channel];
	ch->attr.mask = 159;
	stop_sound_handler = 1;
	ch->attr.pitch = (unsigned short)v7;
	ch->attr.addr = s->address;
	ch->loop = (unsigned char)s->loop;
	ch->time = (unsigned short)(2 * v10);
	ch->samplerate = (int)s->samplerate;
	if (sound_paused != 0)
	{
		ch->attr.volume.left = 0;
		ch->attr.volume.right = 0;
	}
	SpuSetVoiceAttr(&ch->attr);
	SpuSetKey(1, ch->attr.voice);
	stop_sound_handler = 0;
	return channel;
#endif
}

/* [0x4DACC] [D] [A] */
// NOTE: [A] psx-pc: the pitch goes to the PC channel without dopplerScale: the PC sound has the
// Doppler of OpenAL (ComputeDoppler still writes dopplerScale).
void SetChannelPitch(int channel, int pitch)
{
	CHANNEL_DATA *ch;
	int v4;

	if ((unsigned int)channel >= 16 || sound_paused != 0)
		return;
	ch = &channels[channel];
	if (ch->time == 0 || pitch < 129)
		return;
	ch->srcpitch = (unsigned short)pitch;
	v4 = ch->samplerate * pitch / 44100;
	if (v4 >= 0x4000)
		v4 = 0x3FFF;
	SetSoundFreq(channel, SpuPitchToFreq(v4));
#if 0 // the PSX code
	v4 = ch->samplerate * ((ch->dopplerScale * pitch) >> 12) / 44100;
	if (v4 >= 0x4000)
		v4 = 0x3FFF;
	ch->attr.mask = 16;
	ch->attr.pitch = (unsigned short)v4;
	SpuSetVoiceAttr(&ch->attr);
#endif
}

/* [0x4DB84] [D] [A] */
// NOTE: [A] psx-pc: UpdateVolumeAttributesM sets the PC channel
void SetChannelVolume(int channel, int volume)
{
	CHANNEL_DATA *ch;

	if ((unsigned int)channel >= 16 || sound_paused != 0)
		return;
	ch = &channels[channel];
	if (ch->time != 0)
	{
		ch->srcvolume = volume;
		UpdateVolumeAttributesM(channel);
#if 0 // the PSX code
		ch->attr.mask = 15;
		SpuSetVoiceAttr(&ch->attr);
#endif
	}
}

/* [0x4DBF8] [D] [A] */
// NOTE: sound: D2 ComputeDoppler. The squares are taken by the GTE (gte_sqr0 on IR1-3), so only
// the low 16 bits of each difference count, as in the original.
// NOTE: [A] psx-pc: the GTE squares in C (GteSqrSum)
void ComputeDoppler(CHANNEL_DATA *ch)
{
	IVECTOR *src = ch->srcposition;
	IVECTOR d;
	int dist;
	int rel;

	if (src == 0)
	{
		ch->dopplerScale = 4096;
		return;
	}
	d.vx = src->vx - lis_pos.vx;
	d.vy = src->vy + lis_pos.vy;
	d.vz = src->vz - lis_pos.vz;
	dist = ISquareRoot0(GteSqrSum(&d));

	d.vx = ch->srcposition->vx - lis_pos.vx + ch->srcvelocity[0] - lis_vel.vx;
	d.vy = ch->srcposition->vy + lis_pos.vy + ch->srcvelocity[1] - lis_vel.vy;
	d.vz = ch->srcposition->vz - lis_pos.vz + ch->srcvelocity[2] - lis_vel.vz;
	rel = ISquareRoot0(GteSqrSum(&d));

	ch->cameradist = dist;
	ch->dopplerScale = (unsigned short)(4096 - 2 * (rel - dist));
}

/* [0x4DDA8] [D] [A] */
// NOTE: [A] psx-pc: the PC channel follows the position (SetTrackingSound); its velocity is the
// PC one, from the positions of the frames.
void SetChannelPosition3(int channel, IVECTOR *position, int *velocity, int volume, int pitch)
{
	CHANNEL_DATA *ch;

	if ((unsigned int)channel >= 16 || sound_paused != 0)
		return;
	if (velocity == 0)
		velocity = channels[channel].velocity;
	ch = &channels[channel];
	ch->srcposition = position;
	ch->srcvelocity = velocity;
	ch->srcvolume = volume;
	UpdateVolumeAttributesM(channel);
	SetTrackingSound(channel, position);
	ComputeDoppler(ch);
	SetChannelPitch(channel, pitch);
#if 0 // the PSX code
	UpdateVolumeAttributesM(channel);
	ch->attr.mask = 15;
	SpuSetVoiceAttr(&ch->attr);
	ComputeDoppler(ch);
	SetChannelPitch(channel, pitch);
#endif
}

/* [0x4DE58] [D] [A] */
// NOTE: [A] psx-pc: the PC effects fade out (PauseSounds) for the muted voices
void PauseSFX(void)
{
	if (sound_paused != 0)
		return;
	sound_paused = 1;
	PauseSounds();
#if 0 // the PSX code
	SpuVoiceAttr arg;
	int i;

	if (sound_paused != 0)
		return;
	sound_paused = 1;
	arg.voice = 0xFFFFFF;
	arg.mask = 3;
	arg.volume.left = 0;
	arg.volume.right = 0;
	SpuSetVoiceAttr(&arg);
	for (i = 0; i < 16; i++)
		MuteChannel(i);	/* a copy of the channel attributes with the volume 0 */
#endif
}

/* [0x4DF28] [D] [A] */
// NOTE: [A] psx-pc: XM_Pause with the lock and only with a song set up (xmplay.c would index its
// tables with -1); SpuSetMute left out; the effects as PauseSFX.
void PauseSound(void)
{
	if (music_paused == 0)
	{
		PSXMusic_Lock();
		if (Song_ID != -1)
			XM_Pause(Song_ID);
		PSXMusic_Unlock();
		music_paused = 1;
	}
	if (sound_paused == 0)
	{
		sound_paused = 1;
		PauseSounds();
	}
#if 0 // the PSX code
	SpuVoiceAttr arg;
	int i;

	if (music_paused == 0)
	{
		XM_Pause(Song_ID);
		music_paused = 1;
		SpuSetMute(1);
	}
	if (sound_paused == 0)
	{
		sound_paused = 1;
		arg.voice = 0xFFFFFF;
		arg.mask = 3;
		arg.volume.left = 0;
		arg.volume.right = 0;
		SpuSetVoiceAttr(&arg);
		for (i = 0; i < 16; i++)
			MuteChannel(i);	/* a copy of the channel attributes with the volume 0 */
	}
#endif
}

/* [0x4E024] [D] [A] */
// NOTE: [A] psx-pc: the PC effects volume back (UnPauseSounds)
void UnPauseSFX(void)
{
	if (sound_paused == 0)
		return;
	UnPauseSounds();
	sound_paused = 0;
#if 0 // the PSX code
	int i;

	for (i = 0; i < 16; i++)
	{
		channels[i].attr.mask = 15;
		SpuSetVoiceAttr(&channels[i].attr);
	}
	sound_paused = 0;
#endif
}

/* [0x4E08C] [D] [A] */
// NOTE: [A] psx-pc: XM_Restart with the lock and only with a song set up; SpuSetMute left out;
// the effects as UnPauseSFX.
void UnPauseSound(void)
{
	if (music_paused != 0)
	{
		PSXMusic_Lock();
		if (Song_ID != -1)
			XM_Restart(Song_ID);
		PSXMusic_Unlock();
		music_paused = 0;
	}
	if (sound_paused != 0)
	{
		UnPauseSounds();
		sound_paused = 0;
	}
#if 0 // the PSX code
	int i;

	if (music_paused != 0)
	{
		SpuSetMute(0);
		XM_Restart(Song_ID);
		music_paused = 0;
	}
	if (sound_paused != 0)
	{
		for (i = 0; i < 16; i++)
		{
			channels[i].attr.mask = 15;
			SpuSetVoiceAttr(&channels[i].attr);
		}
		sound_paused = 0;
	}
#endif
}

/* [0x4E118] [D] [A] */
// NOTE: D1 StopChannel - no VSync/SpuGetKeyStatus wait as in D2.
// NOTE: [A] psx-pc: StopSound for the key off
void StopChannel(int channel)
{
	if ((unsigned int)channel < 16)
	{
		StopSound(channel);
		ClearChannelFields(channel);
	}
}

/* [0x4E170] [D] [A] */
// NOTE: [A] psx-pc: StopSound for the key off; the VSync(0) after each channel left out
void StopAllChannels(void)
{
	int i;

	for (i = 0; i < 16; i++)
	{
		if (i < 16)
		{
			StopSound(i);
			ClearChannelFields(i);
		}
	}
}

/* [0x4E1DC] [D] */
void LockChannel(int channel)
{
	if ((unsigned int)channel < 16)
		channels[channel].locked = 1;
}

// [A]
// psx-pc: the samples of a bank to the PC sound (bank 2, the music, to eax/psxmusic.c): each one
// decoded from its ADPCM (relative addresses, before LoadSoundBank adds bankaddr).
static void LoadBankSamples(int bank, int numSamples, const unsigned char *data, int length)
{
	SAMPLE_DATA *s;
	short *pcm;
	int loopStart;
	int loopLength;
	int count;
	int size;
	int i;

	if (numSamples > PC_BANK_SAMPLES)
		numSamples = PC_BANK_SAMPLES;
	if (numSamples <= 0 || length <= 0)
		return;

	pcm = (short *)malloc((length / 16 + 1) * 28 * sizeof(short));
	if (pcm == NULL)
		return;

	for (i = 0; i < numSamples; i++)
	{
		s = &samples[bank][i];
		count = 0;
		loopStart = 0;
		loopLength = 0;

		if (s->address < (unsigned int)length)
		{
			size = (int)s->length;
			if (size > length - (int)s->address)
				size = length - (int)s->address;
			count = PSXMusic_DecodeSample(data + s->address, size, pcm, &loopStart, &loopLength);
		}

		if (count > 0)
			LoadPsxSample(bank * PC_BANK_SAMPLES + i, pcm, count, (int)s->samplerate, loopStart, loopLength);
	}

	free(pcm);
}

/* [0x4E214] [D] [A] */
// NOTE: sound: matches D2 LoadSoundBank (fixed SPU address bankaddr[bank]);
// D1 has no LoadSoundBankDynamic; UpdateXMSamples is inlined.
// NOTE: [A] psx-pc: in place of SpuWrite the samples go to the PC sound (LoadBankSamples), those of
// bank 2 (the music) to the voices of the XM player (PSXMusic_LoadBank); XM_SetVAGAddress with the
// lock.
int LoadSoundBank(char *address, int length, int bank)
{
	int numSamples = *(int *)address;	/* the bank header word (lw) */
	int v6 = bank << 9;
	int i;
	int base = bankaddr[bank];
	unsigned char *data = (unsigned char *)address + 16 * numSamples + 4;
	int dataLength = length - (16 * numSamples + 4);

	memcpy(samples[bank], address + 4, 16 * numSamples);
	if (bank != 2)
		LoadBankSamples(bank, numSamples, data, dataLength);
	if (numSamples <= 0)
		return numSamples;
	PSXMusic_Lock();
	for (i = 0; i < numSamples; i++)
	{
		((unsigned int *)samples[0])[(v6 >> 2) + 4 * i] += (unsigned int)base;
		if (bank == 2)
			XM_SetVAGAddress(VABID, i, samples[2][i].address);
	}
	if (bank == 2)
		PSXMusic_LoadBank((const PSXMUSIC_SAMPLE *)samples[2], numSamples, data, dataLength, (unsigned int)base);
	PSXMusic_Unlock();
	return numSamples;
#if 0 // the PSX code
	memcpy(samples[bank], address + 4, 16 * numSamples);
	SpuSetTransferMode(0);
	SpuSetTransferStartAddr((unsigned int)base);
	SpuWrite((unsigned char *)address + 16 * numSamples + 4, length - (16 * numSamples + 4));
	SpuIsTransferCompleted(1);
	if (numSamples <= 0)
		return numSamples;
	for (i = 0; i < numSamples; i++)
	{
		((unsigned int *)samples[0])[(v6 >> 2) + 4 * i] += (unsigned int)base;
		if (bank == 2)
			XM_SetVAGAddress(VABID, i, samples[2][i].address);
	}
	return numSamples;
#endif
}

/* [0x4E348] [D] [A] */
// NOTE: [A] psx-pc: with the lock (the stream thread updates the song)
void FreeXM(void)
{
	PSXMusic_Lock();
	if (Song_ID != -1)
	{
		XM_Exit();
		XM_FreeAllSongIDs();
		XM_CloseVAB2(VABID);
		Song_ID = -1;
		VABID = -1;
	}
	PSXMusic_Unlock();
}

/* [0x4E398] [D] [A] */
// NOTE: [A] psx-pc: with the lock and only with a song set up; the reverb of the voices left out
// (the music always has the reverb of eax/psxmusic.c)
void StartXM(int reverb)
{
	PSXMusic_Lock();
	if (Song_ID != -1)
		XM_PlayStart(Song_ID, -1);
	PSXMusic_Unlock();
#if 0 // the PSX code
	int v;

	XM_PlayStart(Song_ID, -1);
	SpuSetReverb(1);
	for (v = 16; v < 24; v++)
		SpuSetReverbVoice(reverb != 0, 1U << v);
#endif
}

/* [0x4E40C] [D] [A] */
// NOTE: [A] psx-pc: with the lock and only with a song set up
void StopXM(void)
{
	PSXMusic_Lock();
	if (Song_ID != -1)
		XM_PlayStop(Song_ID);
	PSXMusic_Unlock();
}

/* [0x4E430] [D] [A] */
// NOTE: sound (guess): D2 PauseXM, simpler - only XM_Pause(Song_ID).
// NOTE: [A] psx-pc: with the lock and only with a song set up
void PauseXM(void)
{
	PSXMusic_Lock();
	if (Song_ID != -1)
		XM_Pause(Song_ID);
	PSXMusic_Unlock();
}

/* [0x4E454] [D] [A] */
// NOTE: [A] psx-pc: XM_SetMasterVol with the lock and only with a song set up
void SetXMVolume(int volume)
{
	int v = volume + 10000;

	gMusicVolume = volume;
	if (v > 10000)
		v = 10000;
	else if (v < 0)
		v = 0;
	PSXMusic_Lock();
	if (Song_ID != -1)
		XM_SetMasterVol(Song_ID, (unsigned char)((v >> 7) + ((v >> 8) & 0xFF)));
	PSXMusic_Unlock();
}

/* [0x4E4B0] [D] [A] */
// NOTE: [A] psx-pc: StopSound for the key off
int GetFreeChannel(void)
{
	int time = 0;
	int best = -1;
	int i;

	for (i = 0; i < 16; i++)
	{
		if (channels[i].locked == 0 && channels[i].time == 0)
		{
			StopSound(i);
			ClearChannelFields(i);
			return i;
		}
	}
	for (i = 0; i < 16; i++)
	{
		if (channels[i].locked == 0 && channels[i].loop == 0
			&& (best == -1 || channels[i].time < time))
		{
			best = i;
			time = channels[i].time;
		}
	}
	if ((unsigned int)best < 16)	/* sltiu: not for -1 */
	{
		StopSound(best);
		ClearChannelFields(best);
	}
	return best;
}

/* [0x4E5E4] [D] [A] */
// NOTE: [A] psx-pc: the PC channel gets the volume of the source (srcvolume): the distance is the
// PC one (OpenAL), not CalculateVolume, and the master volume is the PC effects volume
// (SetMasterVolume).
void UpdateVolumeAttributesM(int channel)
{
	SetSoundVol(channel, channels[channel].srcvolume);
#if 0 // the PSX code
	int v = CalculateVolume(channel) + 10000;
	int clamped;
	int v4;
	CHANNEL_DATA *ch;

	if (v >= 0 && v < 10001)
		clamped = v;
	else if (v >= 10001)
		clamped = 10000;
	else
		clamped = 0;
	v4 = (clamped + (clamped >> 1) + (clamped >> 3) + (clamped >> 7)) * master_volume;
	ch = &channels[channel];
	ch->attr.volume.left = (short)(v4 >> 14);
	ch->attr.volume.right = (short)(v4 >> 14);
#endif
}

/* [0x4E67C] [D] [A] */
// NOTE: the squares are taken by the GTE (gte_sqr0), see ComputeDoppler.
// NOTE: [A] psx-pc: the GTE squares in C (GteSqrSum); not called (UpdateVolumeAttributesM)
int CalculateVolume(int channel)
{
	CHANNEL_DATA *ch = &channels[channel];
	IVECTOR *src = ch->srcposition;
	int v3 = ch->srcvolume + 10000;
	int v5, v6, v7, v8;
	IVECTOR d;

	if (src != 0)
	{
		d.vx = src->vx - lis_pos.vx;
		d.vy = src->vy + lis_pos.vy;
		d.vz = src->vz - lis_pos.vz;
		v5 = ISquareRoot0(GteSqrSum(&d));
		if (v5 < 1024)
			v5 = 1024;
		v6 = v5 - 9000;
		if (GameLevel == 2)
		{
			v7 = 5734400 / (v5 + 1300) * v3;
		}
		else
		{
			if (v6 < 0)
				v6 = 0;
			else if (v6 >= 4097)
				v6 = 4096;
			v8 = 9519104 / (v5 + 1300);
			if (v6 != 0)
				v8 = (v8 * (4096 - v6)) >> 12;
			v7 = v8 * v3;
		}
		v3 = v7 >> 12;
		if (v7 < 0)
			v3 = (v7 + 4095) >> 12;
	}
	return v3 - 10000;
}

/* [0x4E840] [D] [A] */
// NOTE: [A] psx-pc: left out, the music has the EFX reverb of eax/psxmusic.c
void AllocateReverb(int mode, int depth)
{
#if 0 // the PSX code
	SpuReverbAttr attr;
	short d = (short)depth;

	if (SpuReserveReverbWorkArea(1) == 1)
	{
		attr.mask = 7;
		attr.mode = mode | 0x100;
		attr.depth.left = d;
		attr.depth.right = d;
		SpuSetReverbModeParam(&attr);
		SpuSetReverbDepth(&attr);
	}
#endif
}

/* [0x4E8A8] [D] [A] */
// NOTE: [A] psx-pc: no vertical blank callback; GameLoop calls it twice a game frame (the PSX game
// runs at 30 frames a second), so the time of the channels is the same in every run. XM_Update is
// done by the music stream thread (PSXMusic_Tick) while Song_ID != -1.
void VsyncProc(void)
{
	int i;
	CHANNEL_DATA *ch;

	++vblcounter;
	if (stop_sound_handler == 0 && sound_paused == 0)
	{
		ch = channels;
		for (i = 0; i < 16; i++, ch++)
		{
			if (ch->loop == 0 && ch->time != 0)
				--ch->time;
		}
	}
#if 0 // the PSX code
	++vblcounter;
	if (Song_ID != -1)
		XM_Update();
	if (stop_sound_handler == 0 && sound_paused == 0)
	{
		ch = channels;
		for (i = 0; i < 16; i++, ch++)
		{
			if (ch->loop == 0 && ch->time != 0)
				--ch->time;
		}
	}
#endif
}
