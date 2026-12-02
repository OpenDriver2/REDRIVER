#include "driver.h"
/* Driver 1 PSX - low-level SPU sound system.
   IDA folder: GAME/SOUND.C, addresses 0x4D3DC-0x4E908.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

// [A] psx-pc: the XM player is eax/xmplay.c of the PC side (stage 5) (#include "xmplay.h")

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

/* [0x4D3DC] [D] [A] */
/* NOTE: [A] XM_OnceOffInit takes the video mode (PAL or NTSC) instead of the fixed 0 (NTSC),
   as REDRIVER2. */
void InitSound(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int i;
	unsigned int *lookup;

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

/* [0x4D544] [D] */
void ResetSound(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int i;
	CHANNEL_DATA *ch;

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

/* [0x4D5F8] [D] */
void SetReverbState(int on)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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

/* [0x4D648] [D] */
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

/* [0x4D968] [D] */
int CompleteSoundSetup(int channel, int bank, int sample, int pitch)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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
	return 0;
}

/* [0x4DACC] [D] */
void SetChannelPitch(int channel, int pitch)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	CHANNEL_DATA *ch;
	int v4;

	if ((unsigned int)channel >= 16 || sound_paused != 0)
		return;
	ch = &channels[channel];
	if (ch->time == 0 || pitch < 129)
		return;
	ch->srcpitch = (unsigned short)pitch;
	v4 = ch->samplerate * ((ch->dopplerScale * pitch) >> 12) / 44100;
	if (v4 >= 0x4000)
		v4 = 0x3FFF;
	ch->attr.mask = 16;
	ch->attr.pitch = (unsigned short)v4;
	SpuSetVoiceAttr(&ch->attr);
#endif
}

/* [0x4DB84] [D] */
void SetChannelVolume(int channel, int volume)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	CHANNEL_DATA *ch;

	if ((unsigned int)channel >= 16 || sound_paused != 0)
		return;
	ch = &channels[channel];
	if (ch->time != 0)
	{
		ch->srcvolume = volume;
		UpdateVolumeAttributesM(channel);
		ch->attr.mask = 15;
		SpuSetVoiceAttr(&ch->attr);
	}
#endif
}

/* [0x4DBF8] [D] */
// NOTE: sound: D2 ComputeDoppler. The squares are taken by the GTE (gte_sqr0 on IR1-3), so only
// the low 16 bits of each difference count, as in the original.
void ComputeDoppler(CHANNEL_DATA *ch)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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
	gte_ldlvl(&d);
	gte_sqr0();
	gte_stlvnl(&d);
	dist = ISquareRoot0(d.vx + d.vy + d.vz);

	d.vx = ch->srcposition->vx - lis_pos.vx + ch->srcvelocity[0] - lis_vel.vx;
	d.vy = ch->srcposition->vy + lis_pos.vy + ch->srcvelocity[1] - lis_vel.vy;
	d.vz = ch->srcposition->vz - lis_pos.vz + ch->srcvelocity[2] - lis_vel.vz;
	gte_ldlvl(&d);
	gte_sqr0();
	gte_stlvnl(&d);
	rel = ISquareRoot0(d.vx + d.vy + d.vz);

	ch->cameradist = dist;
	ch->dopplerScale = (unsigned short)(4096 - 2 * (rel - dist));
#endif
}

/* [0x4DDA8] [D] */
void SetChannelPosition3(int channel, IVECTOR *position, int *velocity, int volume, int pitch)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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
	ch->attr.mask = 15;
	SpuSetVoiceAttr(&ch->attr);
	ComputeDoppler(ch);
	SetChannelPitch(channel, pitch);
#endif
}

// [A] mutes one channel: a copy of its voice attributes with the volume 0 (inlined twice in
// PauseSFX and PauseSound); the channel keeps its own volume for UnPauseSFX.
static void MuteChannel(int channel)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	SpuVoiceAttr arg;

	arg = channels[channel].attr;
	arg.volume.left = 0;
	arg.volume.right = 0;
	arg.mask = 15;
	SpuSetVoiceAttr(&arg);
#endif
}

/* [0x4DE58] [D] */
void PauseSFX(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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
		MuteChannel(i);
#endif
}

/* [0x4DF28] [D] */
void PauseSound(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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
			MuteChannel(i);
	}
#endif
}

/* [0x4E024] [D] */
void UnPauseSFX(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int i;

	if (sound_paused == 0)
		return;
	for (i = 0; i < 16; i++)
	{
		channels[i].attr.mask = 15;
		SpuSetVoiceAttr(&channels[i].attr);
	}
	sound_paused = 0;
#endif
}

/* [0x4E08C] [D] */
void UnPauseSound(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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

/* [0x4E118] [D] */
// NOTE: D1 StopChannel - no VSync/SpuGetKeyStatus wait as in D2.
void StopChannel(int channel)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	if ((unsigned int)channel < 16)
	{
		SpuSetKey(0, channels[channel].attr.voice);
		ClearChannelFields(channel);
	}
#endif
}

/* [0x4E170] [D] */
void StopAllChannels(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int i;

	for (i = 0; i < 16; i++)
	{
		if (i < 16)
		{
			SpuSetKey(0, channels[i].attr.voice);
			ClearChannelFields(i);
		}
		VSync(0);
	}
#endif
}

/* [0x4E1DC] [D] */
void LockChannel(int channel)
{
	if ((unsigned int)channel < 16)
		channels[channel].locked = 1;
}

/* [0x4E214] [D] */
// NOTE: sound: matches D2 LoadSoundBank (fixed SPU address bankaddr[bank]);
// D1 has no LoadSoundBankDynamic; UpdateXMSamples is inlined.
int LoadSoundBank(char *address, int length, int bank)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int numSamples = *(int *)address;	/* the bank header word (lw) */
	int v6 = bank << 9;
	int i;
	int base = bankaddr[bank];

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
	return 0;
}

/* [0x4E348] [D] */
void FreeXM(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	if (Song_ID != -1)
	{
		XM_Exit();
		XM_FreeAllSongIDs();
		XM_CloseVAB2(VABID);
		Song_ID = -1;
		VABID = -1;
	}
#endif
}

/* [0x4E398] [D] */
void StartXM(int reverb)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int v;

	XM_PlayStart(Song_ID, -1);
	SpuSetReverb(1);
	for (v = 16; v < 24; v++)
		SpuSetReverbVoice(reverb != 0, 1U << v);
#endif
}

/* [0x4E40C] [D] */
void StopXM(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	XM_PlayStop(Song_ID);
#endif
}

/* [0x4E430] [D] */
// NOTE: sound (guess): D2 PauseXM, simpler - only XM_Pause(Song_ID).
void PauseXM(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	XM_Pause(Song_ID);
#endif
}

/* [0x4E454] [D] */
void SetXMVolume(int volume)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int v = volume + 10000;

	gMusicVolume = volume;
	if (v > 10000)
		v = 10000;
	else if (v < 0)
		v = 0;
	XM_SetMasterVol(Song_ID, (unsigned char)((v >> 7) + ((v >> 8) & 0xFF)));
#endif
}

/* [0x4E4B0] [D] */
int GetFreeChannel(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int time = 0;
	int best = -1;
	int i;

	for (i = 0; i < 16; i++)
	{
		if (channels[i].locked == 0 && channels[i].time == 0)
		{
			SpuSetKey(0, channels[i].attr.voice);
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
		SpuSetKey(0, channels[best].attr.voice);
		ClearChannelFields(best);
	}
	return best;
#endif
	return 0;
}

/* [0x4E5E4] [D] */
void UpdateVolumeAttributesM(int channel)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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

/* [0x4E67C] [D] */
// NOTE: the squares are taken by the GTE (gte_sqr0), see ComputeDoppler.
int CalculateVolume(int channel)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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
		gte_ldlvl(&d);
		gte_sqr0();
		gte_stlvnl(&d);
		v5 = ISquareRoot0(d.vx + d.vy + d.vz);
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
#endif
	return 0;
}

/* [0x4E840] [D] */
void AllocateReverb(int mode, int depth)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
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

/* [0x4E8A8] [D] */
void VsyncProc(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int i;
	CHANNEL_DATA *ch;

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
