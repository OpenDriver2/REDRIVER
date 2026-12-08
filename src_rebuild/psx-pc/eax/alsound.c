/*
 * eax/alsound.c - [A] OpenAL Soft back end of the sound system (SOUND_CALLBACKS), the replacement
 * of eax/directsound.c; the EAX reverb presets go through EFX
 *
 * Not in the original. The structure follows eax/directsound.c: one source per channel, one buffer
 * per sample. Differences from DirectSound worth remembering:
 * - DirectSound is left handed and OpenAL right handed, so z is negated on the way in. Without that
 *   left and right swap.
 * - the distance model of DirectSound is AL_INVERSE_DISTANCE_CLAMPED, with the minimum distance as
 *   the reference distance; distance factor becomes the speed of sound in world units.
 * - gSoundCompatibility (hardware buffers, voice manager) means nothing here and is ignored.
 *
 * The device and its context outlive the sound system: CloseAudio deletes only its own sources and
 * effects, and the next InitOpenALSystem takes the device again if it is the same card. The music
 * (eax/alstream.cpp) and the videos (FMV/mpeg.c) play in this context, and PlayRender shuts the
 * sound system down for a video. OpenAL_CloseDevice closes it: another card, no sound, the exit.
 *
 * [A] psx-pc: game6.4g/eax/alsound.c with the PSX samples: a buffer from 16 bit samples in memory
 * with a loop (OpenAL_LoadSoundBufferPCM), 160 buffers (the 5 PSX banks of 32). The world of the
 * sound is the PSX one (x, -location.vy, z), which the PSX camera turns into its view with no mirror:
 * it is right handed as OpenAL, so z goes in as it is (AL_Z). Negated, left and right swap.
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

#include "dr_types.h"
#include "eax/alstream.h"
#include "debuglog.h"
#include "eax/pcsound.h"
#include "eax/alsound.h"

// [A] psx-pc: the C heap for DebugMalloc / DebugFree of the PC (debug.c)
#define DebugMalloc(size, file, line)	malloc(size)
#define DebugFree(ptr)					free(ptr)

#define MAX_AL_CHANNELS		20
#define MAX_AL_BUFFERS		160		// [A] psx-pc: 80; MAX_SAMPLES of eax/pcsound.c
#define MAX_AL_DEVICES		8
#define NUM_REVERB_SLOTS	2		// [A] psx-pc

#define SPEED_OF_SOUND		343.3f	// m/s, what DirectSound assumes

// NOTE: a mono source in the middle comes out of OpenAL at -3 dB on each side, DirectSound plays it
// at full volume on both. The value is calculated, not measured against DirectSound.
#define MONO_CENTRE_GAIN	1.4142f

// Velocities are differences between frames, so a camera cut gives a huge one. At the speed of sound
// OpenAL silences the source or sends its pitch to infinity for that frame, so velocities stop at
// this part of it (about 600 km/h, well over what a car does).
#define MAX_SPEED_PART		0.5f

// [A] psx-pc: z into OpenAL; the PC negates it (-(z)), the PSX world is right handed
#define AL_Z(z)				(z)

typedef struct AL_SOUND_BUFFER
{
	ALuint buffer;
	int rate;		// of the wave data; AL_PITCH is relative to this
} AL_SOUND_BUFFER;

typedef struct AL_SOUND_CHANNEL
{
	ALuint source;
	int sample;		// -1: nothing attached, what a NULL lpDSBuffer is in eax/directsound.c
	float distance;	// [A] psx-pc: to the listener, 0 for a 2D sound (SetReverbSend)
} AL_SOUND_CHANNEL;

void InitOpenAL(void);
void OpenAL_CloseAudio(void);
void OpenAL_StartFrame(void);
void OpenAL_EndFrame(void);
void OpenAL_SetMasterVolume(int volume);
void OpenAL_SetSoundFormat(int bits, int frequency);
void OpenAL_SetSpeakerMode(int mode);
void OpenAL_SetWorldStats(float distanceFactor, float minDistance, float maxDistance, float rolloffFactor, float dopplerFactor);
void OpenAL_SetEnvironment(int environment);
int OpenAL_LoadSoundBuffer(int sample, char *filename);
int OpenAL_DuplicateSample(int sample, int channel);
void OpenAL_ReleaseSample(int sample);
void OpenAL_SetListenerPosition(float x, float y, float z);
void OpenAL_SetListenerOrientation(float frontX, float frontY, float frontZ, float topX, float topY, float topZ);
void OpenAL_SetListenerVelocity(float x, float y, float z);
int OpenAL_PlayChannel(int channel, int looping);
void OpenAL_StopChannel(int channel);
void OpenAL_RestartChannel(int channel);
void OpenAL_SetChannelVolume(int channel, int volume);
void OpenAL_SetChannelFrequency(int channel, int frequency);
void OpenAL_SetChannelPosition(int channel, float x, float y, float z);
void OpenAL_SetChannelVelocity(int channel, float x, float y, float z);
void OpenAL_SetChannelMode(int channel, int mode);
void OpenAL_GetChannelStatus(int channel, void *status);

static LPALDEFERUPDATESSOFT DeferUpdates;
static LPALPROCESSUPDATESSOFT ProcessUpdates;
static LPALCRESETDEVICESOFT ResetDevice;

static char device_names[MAX_AL_DEVICES][256];	// full names: SoundDevices[].name are cut short

static ALCdevice *al_device;
static ALCcontext *al_context;
static char al_device_name[256];		// of al_device
static ALCint al_output_mode;			// of al_device
static AL_SOUND_CHANNEL SoundChannels[MAX_AL_CHANNELS];
static AL_SOUND_BUFFER SoundBuffers[MAX_AL_BUFFERS];
static ALuint reverb_effect;

// [A] psx-pc: two slots: the sounds go to one, the other rings out with the environment before
static ALuint reverb_slots[NUM_REVERB_SLOTS];
static int reverb_environments[NUM_REVERB_SLOTS];	// in the slots
static int reverb_current;				// the slot of the sounds
static int reverb_on;					// 0: the sounds don't go there
static ALuint reverb_filter;			// [A] psx-pc: of the sends, SetReverbSend
static float listener_position[3];		// [A] psx-pc: in OpenAL coordinates

// [A] psx-pc: the speaker mode of the PC options (0 stereo)
int gAudioSpeakerMode;

static float al_speed_of_sound = SPEED_OF_SOUND;
static float al_min_distance = 100.0f;
static float al_max_distance = 10000.0f;
static float al_rolloff = 1.0f;

// The EFX forms of the EAX environments in the table of eax/directsound.c
static const EFXEAXREVERBPROPERTIES environments[7] = {
	EFX_REVERB_PRESET_AUDITORIUM,
	EFX_REVERB_PRESET_CITY,
	EFX_REVERB_PRESET_ALLEY,
	EFX_REVERB_PRESET_PARKINGLOT,
	EFX_REVERB_PRESET_UNDERWATER,
	EFX_REVERB_PRESET_ROOM,
	EFX_REVERB_PRESET_SEWERPIPE,
};

// volume, decay time, damping of that table
static const float environment_params[7][3] = {
	{ 0.403f, 4.279f, 0.5f },
	{ 0.111f, 2.767f, 0.224f },
	{ 0.25f, 1.752f, 0.776f },
	{ 0.208f, 1.652f, 1.5f },
	{ 1.0f, 1.499f, 0.0f },
	{ 0.417f, 0.4f, 0.666f },
	{ 0.652f, 2.886f, 0.25f },
};

// [A] psx-pc: the late reverb gain, the reflections gain and the HF decay ratio of the environments
// under a roof, in place of the values above and of the preset.
// NOTE: set by ear, not from the PC: with its volumes the tunnel is too quiet and the garage can't be
// heard over the engine. The tunnel has half the gains of the sewer pipe preset.
static const float garage_params[3] = { 1.5f, 0.9375f, 0.8f };
static const float tunnel_params[3] = { 1.6236f, 0.8194f, 0.25f };

// [A] psx-pc: the reverb carries this much further than the sound: at a distance it is as loud as it
// would be this many times nearer. A send can only take away, so the effect is this much louder and the
// send of a near sound that much quieter (SetReverbSend). The gain of the presets is 0.3162, with this
// it has to stay below 1.
// NOTE: our own value, not from the PC
#define REVERB_REACH	2.5f

// [A]
// Adds a device to SoundDevices, the name cut to 31 characters with "..." as in
// DirectSound_EnumerateDevice. Device names are UTF-8 and the frontend font has no such characters.
static void AddDevice(const char *name, const char *shown)
{
	char *out;
	int i;

	if (num_soundcards >= MAX_AL_DEVICES)
		return;

	strncpy(device_names[num_soundcards], name, sizeof(device_names[0]) - 1);

	out = SoundDevices[num_soundcards].name;

	for (i = 0; i < 31 && shown[i]; i++)
		out[i] = (shown[i] & 0x80) ? '?' : shown[i];

	out[i] = 0;

	if (shown[i])
		strcpy(&out[28], "...");

	num_soundcards++;
}

// [A]
// As with DirectSound the first device is the system's default one, which follows the system when
// that changes.
void OpenAL_EnumerateSoundCards(void)
{
	const ALCchar *devices;
	const char *name;

	AddDevice("", "Default");

	if (alcIsExtensionPresent(NULL, "ALC_ENUMERATE_ALL_EXT"))
		devices = alcGetString(NULL, ALC_ALL_DEVICES_SPECIFIER);
	else
		devices = alcGetString(NULL, ALC_DEVICE_SPECIFIER);

	// a list of strings ended by an empty one
	for (; devices && *devices; devices += strlen(devices) + 1)
	{
		name = devices;

		if (strncmp(name, "OpenAL Soft on ", 15) == 0)
			name += 15;

		AddDevice(devices, name);
	}
}

// [A]
// gAudioSpeakerMode as an OpenAL output mode: 0 stereo, 1 quad, 2 mono, 3 headphones, 4 surround.
static ALCint SpeakerModeToAL(int mode)
{
	switch (mode)
	{
		case 1:
			return ALC_QUAD_SOFT;
		case 2:
			return ALC_MONO_SOFT;
		case 3:
			return ALC_STEREO_HRTF_SOFT;
		case 4:
			return ALC_SURROUND_5_1_SOFT;
		default:
			return ALC_STEREO_SOFT;
	}
}

// [A]
// The reverb is optional: without it the game just sounds dry, as DirectSound does without EAX.
static void CreateReverb(void)
{
	alGetError();

	alGenEffects(1, &reverb_effect);
	alEffecti(reverb_effect, AL_EFFECT_TYPE, AL_EFFECT_EAXREVERB);
	alGenAuxiliaryEffectSlots(NUM_REVERB_SLOTS, reverb_slots);

	reverb_environments[0] = SOUND_ENVIRONMENT_NONE;
	reverb_environments[1] = SOUND_ENVIRONMENT_NONE;
	reverb_current = 0;
	reverb_on = 0;

	if (alGetError() == AL_NO_ERROR)
		return;

	LogQuick("OpenAL: no EFX reverb");

	if (reverb_slots[0])
		alDeleteAuxiliaryEffectSlots(NUM_REVERB_SLOTS, reverb_slots);

	if (reverb_effect)
		alDeleteEffects(1, &reverb_effect);

	reverb_slots[0] = 0;
	reverb_slots[1] = 0;
	reverb_effect = 0;
}

// [A]
// All sounds, 2D ones too: the frontend's are 2D and EAX reverberates them. The send leaves out
// MONO_CENTRE_GAIN, which makes up for panning that the reverb doesn't go through.
// [A] psx-pc: the level of the send follows the distance to the listener (0 for a 2D sound), see
// REVERB_REACH; nothing goes there with the reverb off.
static void SetReverbSend(int channel)
{
	float reach;

	if (reverb_slots[0] == 0)
		return;

	reach = SoundChannels[channel].distance / al_min_distance;

	if (reach < 1.0f)
		reach = 1.0f;
	else if (reach > REVERB_REACH)
		reach = REVERB_REACH;

	if (!reverb_on)
		reach = 0.0f;

	// a source keeps a copy of the filter
	alFilterf(reverb_filter, AL_LOWPASS_GAIN, reach / (REVERB_REACH * MONO_CENTRE_GAIN));
	alSource3i(SoundChannels[channel].source, AL_AUXILIARY_SEND_FILTER, reverb_slots[reverb_current], 0, reverb_filter);
}

// [A]
static void SendToReverb(void)
{
	int i;

	for (i = 0; i < MAX_AL_CHANNELS; i++)
		SetReverbSend(i);
}

// [A]
// The device of the options, the open one if it is that card already
static int OpenDevice(int device)
{
	ALCint attribs[3];
	ALCint mode;

	mode = SpeakerModeToAL(gAudioSpeakerMode);

	// a new device has to be told the speakers again, where DirectSound kept them in the system
	attribs[0] = ALC_OUTPUT_MODE_SOFT;
	attribs[1] = mode;
	attribs[2] = 0;

	if (al_device && strcmp(al_device_name, device_names[device]) == 0)
	{
		if (mode != al_output_mode && ResetDevice)
		{
			ResetDevice(al_device, attribs);
			al_output_mode = mode;
		}

		alcMakeContextCurrent(al_context);
		return 1;
	}

	OpenAL_CloseDevice();

	al_device = alcOpenDevice(device_names[device][0] ? device_names[device] : NULL);

	if (al_device == NULL)
		return 0;

	al_context = alcCreateContext(al_device, attribs);

	if (al_context == NULL || !alcMakeContextCurrent(al_context))
	{
		OpenAL_CloseDevice();
		return 0;
	}

	strcpy(al_device_name, device_names[device]);
	al_output_mode = mode;

	// not in the import library
	DeferUpdates = (LPALDEFERUPDATESSOFT)alGetProcAddress("alDeferUpdatesSOFT");
	ProcessUpdates = (LPALPROCESSUPDATESSOFT)alGetProcAddress("alProcessUpdatesSOFT");
	ResetDevice = (LPALCRESETDEVICESOFT)alcGetProcAddress(al_device, "alcResetDeviceSOFT");

	// the music plays in this context too
	MusicStream_SetContext(al_context);

	return 1;
}

// [A]
void OpenAL_CloseDevice(void)
{
	if (al_context)
		MusicStream_SetContext(NULL);

	alcMakeContextCurrent(NULL);

	if (al_context)
		alcDestroyContext(al_context);

	if (al_device)
		alcCloseDevice(al_device);

	al_context = NULL;
	al_device = NULL;
	al_device_name[0] = 0;

	DeferUpdates = NULL;
	ProcessUpdates = NULL;
	ResetDevice = NULL;
}

// [A]
// NULL: no device open
ALCcontext *OpenAL_GetContext(void)
{
	return al_context;
}

// [A]
int InitOpenALSystem(int device)
{
	ALuint sources[MAX_AL_CHANNELS];
	int i;

	if (device < 0 || device >= num_soundcards)
		return 0;

	if (!OpenDevice(device))
		return 0;

	alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);

	alGetError();
	alGenSources(MAX_AL_CHANNELS, sources);

	if (alGetError() != AL_NO_ERROR)
	{
		OpenAL_CloseAudio();
		OpenAL_CloseDevice();
		return 0;
	}

	for (i = 0; i < MAX_AL_CHANNELS; i++)
	{
		SoundChannels[i].source = sources[i];
		SoundChannels[i].sample = -1;

		SoundChannels[i].distance = 0.0f;

		alSourcef(sources[i], AL_MAX_GAIN, MONO_CENTRE_GAIN);
	}

	if (EnableEAX)
		CreateReverb();

	if (reverb_slots[0])
	{
		alGenFilters(1, &reverb_filter);
		alFilteri(reverb_filter, AL_FILTER_TYPE, AL_FILTER_LOWPASS);
		alFilterf(reverb_filter, AL_LOWPASS_GAINHF, 1.0f);

		SendToReverb();
	}

	InitOpenAL();

	return 1;
}

// [A]
void InitOpenAL(void)
{
	SoundCalls.CloseAudio = OpenAL_CloseAudio;
	SoundCalls.StartFrame = OpenAL_StartFrame;
	SoundCalls.EndFrame = OpenAL_EndFrame;
	SoundCalls.SetMasterVolume = OpenAL_SetMasterVolume;
	SoundCalls.SetSoundFormat = OpenAL_SetSoundFormat;
	SoundCalls.SetSpeakerMode = OpenAL_SetSpeakerMode;
	SoundCalls.SetWorldStats = OpenAL_SetWorldStats;
	SoundCalls.SetEnvironment = OpenAL_SetEnvironment;
	SoundCalls.LoadSoundBuffer = OpenAL_LoadSoundBuffer;
	SoundCalls.DuplicateSample = OpenAL_DuplicateSample;
	SoundCalls.ReleaseSample = OpenAL_ReleaseSample;
	SoundCalls.SetListenerPosition = OpenAL_SetListenerPosition;
	SoundCalls.SetListenerOrientation = OpenAL_SetListenerOrientation;
	SoundCalls.SetListenerVelocity = OpenAL_SetListenerVelocity;
	SoundCalls.PlayChannel = OpenAL_PlayChannel;
	SoundCalls.StopChannel = OpenAL_StopChannel;
	SoundCalls.RestartChannel = OpenAL_RestartChannel;
	SoundCalls.SetChannelVolume = OpenAL_SetChannelVolume;
	SoundCalls.SetChannelFrequency = OpenAL_SetChannelFrequency;
	SoundCalls.SetChannelPosition = OpenAL_SetChannelPosition;
	SoundCalls.SetChannelVelocity = OpenAL_SetChannelVelocity;
	SoundCalls.SetChannelMode = OpenAL_SetChannelMode;
	SoundCalls.GetChannelStatus = OpenAL_GetChannelStatus;
}

// [A]
void OpenAL_CloseAudio(void)
{
	int i;

	// may come between StartFrame and EndFrame: the music and the videos go on in this context
	if (ProcessUpdates)
		ProcessUpdates();

	for (i = 0; i < MAX_AL_CHANNELS; i++)
	{
		if (SoundChannels[i].source)
		{
			alSourceStop(SoundChannels[i].source);
			alSourcei(SoundChannels[i].source, AL_BUFFER, 0);
			alSource3i(SoundChannels[i].source, AL_AUXILIARY_SEND_FILTER, AL_EFFECTSLOT_NULL, 0, AL_FILTER_NULL);
			alDeleteSources(1, &SoundChannels[i].source);

			SoundChannels[i].source = 0;
		}
	}

	if (reverb_slots[0])
		alDeleteAuxiliaryEffectSlots(NUM_REVERB_SLOTS, reverb_slots);

	if (reverb_effect)
		alDeleteEffects(1, &reverb_effect);

	if (reverb_filter)
		alDeleteFilters(1, &reverb_filter);

	reverb_slots[0] = 0;
	reverb_slots[1] = 0;
	reverb_effect = 0;
	reverb_filter = 0;
}

// [A]
// Changes are held back until EndFrame, like the deferred 3D settings of DirectSound; here that takes
// in volume and pitch too, which sound.c only sends along with them in UpdateSound anyway.
void OpenAL_StartFrame(void)
{
	if (DeferUpdates)
		DeferUpdates();
}

// [A]
void OpenAL_EndFrame(void)
{
	if (ProcessUpdates)
		ProcessUpdates();
}

// [A]
// 0 - 0xffff. Nothing calls this, in the original either.
void OpenAL_SetMasterVolume(int volume)
{
	if (volume < 0)
		volume = 0;

	if (volume > 0xffff)
		volume = 0xffff;

	alListenerf(AL_GAIN, (float)volume / 65535.0f);
}

// [A]
// NOTE: does nothing: the mixer bits and frequency options set the format of the primary buffer,
// and OpenAL mixes at whatever suits the device
void OpenAL_SetSoundFormat(int bits, int frequency)
{
}

// [A]
// mode (gAudioSpeakerMode): 0 stereo, 1 quad, 2 mono, 3 headphones (HRTF), 4 surround (5.1).
void OpenAL_SetSpeakerMode(int mode)
{
	ALCint attribs[3];

	if (ResetDevice == NULL)
		return;

	attribs[0] = ALC_OUTPUT_MODE_SOFT;
	attribs[1] = SpeakerModeToAL(mode);
	attribs[2] = 0;

	ResetDevice(al_device, attribs);
	al_output_mode = attribs[1];
}

// [A]
// distanceFactor is metres per world unit, and velocities are in world units.
void OpenAL_SetWorldStats(float distanceFactor, float minDistance, float maxDistance, float rolloffFactor, float dopplerFactor)
{
	al_min_distance = minDistance;
	al_max_distance = maxDistance;
	al_rolloff = rolloffFactor;
	al_speed_of_sound = SPEED_OF_SOUND / distanceFactor;

	alSpeedOfSound(al_speed_of_sound);
	alDopplerFactor(dopplerFactor);

	// [A] psx-pc: the reverb loses level with the distance in metres; with a metre per unit (the default)
	// it fades much faster than the sound itself
	alListenerf(AL_METERS_PER_UNIT, distanceFactor);
}

// [A]
// The preset with the three values EAX 1.0 sets on top of it, translated as OpenAL Soft translates
// EAX 1.0: volume is the late reverb gain, damping the HF decay ratio.
// [A] psx-pc: the garage and the tunnel are louder (garage_params, tunnel_params). A new environment
// goes into the other slot and the old one rings out; so it does with SOUND_ENVIRONMENT_OUTSIDE, which
// only stops the sends. SOUND_ENVIRONMENT_NONE cuts the reverb off.
void OpenAL_SetEnvironment(int environment)
{
	const EFXEAXREVERBPROPERTIES *reverb;
	const float *params;
	const float *roof_params;
	float late_gain;
	float reflections_gain;
	float damping;
	int i;

	if (reverb_effect == 0)
		return;

	reverb_on = environment >= 0;

	if (environment == SOUND_ENVIRONMENT_NONE)
	{
		for (i = 0; i < NUM_REVERB_SLOTS; i++)
		{
			alAuxiliaryEffectSloti(reverb_slots[i], AL_EFFECTSLOT_EFFECT, AL_EFFECT_NULL);
			reverb_environments[i] = SOUND_ENVIRONMENT_NONE;
		}
	}

	if (reverb_on && reverb_environments[reverb_current] != environment)
		reverb_current ^= 1;

	SendToReverb();

	// off, or back in the environment the slot still has
	if (!reverb_on || reverb_environments[reverb_current] == environment)
		return;

	reverb_environments[reverb_current] = environment;

	reverb = &environments[environment];
	params = environment_params[environment];

	// 0 in the underwater environment, below what EFX takes: the effect would keep the last value
	damping = params[2] < AL_EAXREVERB_MIN_DECAY_HFRATIO ? AL_EAXREVERB_MIN_DECAY_HFRATIO : params[2];
	late_gain = params[0];
	reflections_gain = reverb->flReflectionsGain;

	if (environment == SOUND_ENVIRONMENT_GARAGE || environment == SOUND_ENVIRONMENT_TUNNEL)
	{
		roof_params = environment == SOUND_ENVIRONMENT_GARAGE ? garage_params : tunnel_params;
		late_gain = roof_params[0];
		reflections_gain = roof_params[1];
		damping = roof_params[2];
	}

	alEffectf(reverb_effect, AL_EAXREVERB_DENSITY, reverb->flDensity);
	alEffectf(reverb_effect, AL_EAXREVERB_DIFFUSION, reverb->flDiffusion);
	alEffectf(reverb_effect, AL_EAXREVERB_GAIN, reverb->flGain * REVERB_REACH);
	alEffectf(reverb_effect, AL_EAXREVERB_GAINHF, reverb->flGainHF);
	alEffectf(reverb_effect, AL_EAXREVERB_GAINLF, reverb->flGainLF);
	alEffectf(reverb_effect, AL_EAXREVERB_DECAY_TIME, params[1]);
	alEffectf(reverb_effect, AL_EAXREVERB_DECAY_HFRATIO, damping);
	alEffectf(reverb_effect, AL_EAXREVERB_DECAY_LFRATIO, reverb->flDecayLFRatio);
	alEffectf(reverb_effect, AL_EAXREVERB_REFLECTIONS_GAIN, reflections_gain);
	alEffectf(reverb_effect, AL_EAXREVERB_REFLECTIONS_DELAY, reverb->flReflectionsDelay);
	alEffectfv(reverb_effect, AL_EAXREVERB_REFLECTIONS_PAN, reverb->flReflectionsPan);
	alEffectf(reverb_effect, AL_EAXREVERB_LATE_REVERB_GAIN, late_gain);
	alEffectf(reverb_effect, AL_EAXREVERB_LATE_REVERB_DELAY, reverb->flLateReverbDelay);
	alEffectfv(reverb_effect, AL_EAXREVERB_LATE_REVERB_PAN, reverb->flLateReverbPan);
	alEffectf(reverb_effect, AL_EAXREVERB_ECHO_TIME, reverb->flEchoTime);
	alEffectf(reverb_effect, AL_EAXREVERB_ECHO_DEPTH, reverb->flEchoDepth);
	alEffectf(reverb_effect, AL_EAXREVERB_MODULATION_TIME, reverb->flModulationTime);
	alEffectf(reverb_effect, AL_EAXREVERB_MODULATION_DEPTH, reverb->flModulationDepth);
	alEffectf(reverb_effect, AL_EAXREVERB_AIR_ABSORPTION_GAINHF, reverb->flAirAbsorptionGainHF);
	alEffectf(reverb_effect, AL_EAXREVERB_HFREFERENCE, reverb->flHFReference);
	alEffectf(reverb_effect, AL_EAXREVERB_LFREFERENCE, reverb->flLFReference);
	alEffectf(reverb_effect, AL_EAXREVERB_ROOM_ROLLOFF_FACTOR, reverb->flRoomRolloffFactor);
	alEffecti(reverb_effect, AL_EAXREVERB_DECAY_HFLIMIT, reverb->iDecayHFLimit);

	// the slot takes a copy of the effect
	alAuxiliaryEffectSloti(reverb_slots[reverb_current], AL_EFFECTSLOT_EFFECT, reverb_effect);
}

// [A]
// Finds the "fmt " and "data" chunks of a RIFF WAVE file in memory.
static int ReadWaveData(const char *wave, int size, const char **fmt, const char **data, int *dataSize)
{
	int pos;
	int length;

	*fmt = NULL;
	*data = NULL;

	if (size < 12 || memcmp(wave, "RIFF", 4) != 0 || memcmp(wave + 8, "WAVE", 4) != 0)
		return 0;

	pos = 12;

	while (pos + 8 <= size)
	{
		length = *(const int *)(wave + pos + 4);
		pos += 8;

		if (length < 0 || length > size - pos)
			length = size - pos;

		if (memcmp(wave + pos - 8, "fmt ", 4) == 0 && length >= 16)
			*fmt = wave + pos;
		else if (memcmp(wave + pos - 8, "data", 4) == 0)
		{
			*data = wave + pos;
			*dataSize = length;
		}

		if (*fmt && *data)
			return 1;

		// chunks are 16 bit aligned
		pos += (length + 1) & ~1;
	}

	return 0;
}

// [A]
// Loads a wave file into the sample's buffer. Returns the frequency, -1 on failure.
// NOTE: like DirectSound_LoadSoundBuffer this returns the 4 bytes at file offset 28, which are
// nAvgBytesPerSec (= the frequency for the game's 8 bit mono files). Pitches are relative to the
// real rate, so any file of another format would play as wrongly as it does there.
// Only mono files: DirectSound can't make a 3D buffer of anything else either.
int OpenAL_LoadSoundBuffer(int sample, char *filename)
{
	const char *fmt;
	const char *data;
	char *buffer;
	FILE *f;
	long size;
	int dataSize;
	int frequency;
	int format;
	int channels;
	int bits;

	if (al_context == NULL)
		return -1;

	f = fopen(filename, "rb");

	if (f == NULL)
		return -1;

	fseek(f, 0, SEEK_END);
	size = ftell(f);
	fseek(f, 0, SEEK_SET);

	if (size < 32)
	{
		fclose(f);
		return -1;
	}

	buffer = DebugMalloc(size, __FILE__, __LINE__);

	if (buffer == NULL)
	{
		fclose(f);
		return -1;
	}

	fread(buffer, 1, size, f);
	fclose(f);

	frequency = *(int *)(buffer + 28);

	if (!ReadWaveData(buffer, size, &fmt, &data, &dataSize))
	{
		DebugFree(buffer);
		return -1;
	}

	channels = *(const unsigned short *)(fmt + 2);
	bits = *(const unsigned short *)(fmt + 14);

	if (*(const unsigned short *)fmt != 1 || channels != 1 || (bits != 8 && bits != 16))
	{
		DebugFree(buffer);
		return -1;
	}

	format = bits == 8 ? AL_FORMAT_MONO8 : AL_FORMAT_MONO16;

	SoundBuffers[sample].rate = *(const int *)(fmt + 4);

	alGetError();
	alGenBuffers(1, &SoundBuffers[sample].buffer);
	alBufferData(SoundBuffers[sample].buffer, format, data, dataSize, SoundBuffers[sample].rate);

	DebugFree(buffer);

	if (alGetError() != AL_NO_ERROR)
	{
		OpenAL_ReleaseSample(sample);
		return -1;
	}

	return frequency;
}

// [A]
// psx-pc: a sample of a PSX bank, 16 bit mono at rate, its loop (loopLength > 0) from loopStart.
// Returns 0 on failure.
int OpenAL_LoadSoundBufferPCM(int sample, const short *pcm, int count, int rate, int loopStart, int loopLength)
{
	ALint points[2];

	if (al_context == NULL || count <= 0 || rate <= 0)
		return 0;

	SoundBuffers[sample].rate = rate;

	alGetError();
	alGenBuffers(1, &SoundBuffers[sample].buffer);
	alBufferData(SoundBuffers[sample].buffer, AL_FORMAT_MONO16, pcm, count * (int)sizeof(short), rate);

	// the loop of the whole sample needs no points
	if (loopLength > 0 && loopStart > 0)
	{
		points[0] = loopStart;
		points[1] = loopStart + loopLength;
		alBufferiv(SoundBuffers[sample].buffer, AL_LOOP_POINTS_SOFT, points);
	}

	if (alGetError() != AL_NO_ERROR)
	{
		OpenAL_ReleaseSample(sample);
		return 0;
	}

	return 1;
}

// [A]
// Attaches the sample's buffer to the channel's source, and sets that as a new DirectSound buffer
// would be.
int OpenAL_DuplicateSample(int sample, int channel)
{
	ALuint source;

	if (SoundBuffers[sample].buffer == 0)
		return 0;

	source = SoundChannels[channel].source;
	SoundChannels[channel].sample = sample;

	alSourcei(source, AL_BUFFER, SoundBuffers[sample].buffer);
	alSourcei(source, AL_LOOPING, AL_FALSE);
	alSourcef(source, AL_PITCH, 1.0f);
	alSourcef(source, AL_GAIN, MONO_CENTRE_GAIN);
	alSource3f(source, AL_POSITION, 0.0f, 0.0f, 0.0f);
	alSource3f(source, AL_VELOCITY, 0.0f, 0.0f, 0.0f);
	alSourcef(source, AL_REFERENCE_DISTANCE, al_min_distance);
	alSourcef(source, AL_MAX_DISTANCE, al_max_distance);
	SoundChannels[channel].distance = 0.0f;
	SetReverbSend(channel);

	return 1;
}

// [A]
// sound.c has stopped the channels playing it.
void OpenAL_ReleaseSample(int sample)
{
	if (SoundBuffers[sample].buffer)
	{
		alDeleteBuffers(1, &SoundBuffers[sample].buffer);
		SoundBuffers[sample].buffer = 0;
	}
}

// [A]
// Scales a velocity given per frame to per second, see MAX_SPEED_PART.
static void ScaleVelocity(float *x, float *y, float *z)
{
	float speed;
	float max;

	*x *= 25.0f;
	*y *= 25.0f;
	*z *= 25.0f;

	speed = sqrtf(*x * *x + *y * *y + *z * *z);
	max = al_speed_of_sound * MAX_SPEED_PART;

	if (speed > max)
	{
		*x *= max / speed;
		*y *= max / speed;
		*z *= max / speed;
	}
}

// [A]
void OpenAL_SetListenerPosition(float x, float y, float z)
{
	listener_position[0] = x;
	listener_position[1] = y;
	listener_position[2] = AL_Z(z);

	alListenerfv(AL_POSITION, listener_position);
}

// [A]
void OpenAL_SetListenerOrientation(float frontX, float frontY, float frontZ, float topX, float topY, float topZ)
{
	float orientation[6];

	orientation[0] = frontX;
	orientation[1] = frontY;
	orientation[2] = AL_Z(frontZ);
	orientation[3] = topX;
	orientation[4] = topY;
	orientation[5] = AL_Z(topZ);

	alListenerfv(AL_ORIENTATION, orientation);
}

// [A]
void OpenAL_SetListenerVelocity(float x, float y, float z)
{
	ScaleVelocity(&x, &y, &z);

	alListener3f(AL_VELOCITY, x, y, AL_Z(z));
}

// [A]
int OpenAL_PlayChannel(int channel, int looping)
{
	if (SoundChannels[channel].sample == -1)
		return 0;

	alSourcei(SoundChannels[channel].source, AL_LOOPING, looping ? AL_TRUE : AL_FALSE);
	alSourcePlay(SoundChannels[channel].source);

	return 1;
}

// [A]
void OpenAL_StopChannel(int channel)
{
	if (SoundChannels[channel].sample == -1)
		return;

	alSourceStop(SoundChannels[channel].source);
	alSourcei(SoundChannels[channel].source, AL_BUFFER, 0);

	SoundChannels[channel].sample = -1;
}

// [A]
void OpenAL_RestartChannel(int channel)
{
	if (SoundChannels[channel].sample == -1)
		return;

	alSourceStop(SoundChannels[channel].source);
	alSourceRewind(SoundChannels[channel].source);
	alSourcef(SoundChannels[channel].source, AL_GAIN, MONO_CENTRE_GAIN);
	alSource3f(SoundChannels[channel].source, AL_VELOCITY, 0.0f, 0.0f, 0.0f);
}

// [A]
// volume in hundredths of a dB, -10000 (silence) - 0.
void OpenAL_SetChannelVolume(int channel, int volume)
{
	float gain;

	if (SoundChannels[channel].sample == -1)
		return;

	gain = volume <= -10000 ? 0.0f : powf(10.0f, (float)volume / 2000.0f);

	alSourcef(SoundChannels[channel].source, AL_GAIN, gain * MONO_CENTRE_GAIN);
}

// [A]
// frequency in Hz, 0 for the sample's own (DSBFREQUENCY_ORIGINAL).
void OpenAL_SetChannelFrequency(int channel, int frequency)
{
	int sample;

	sample = SoundChannels[channel].sample;

	if (sample == -1 || frequency < 0)
		return;

	alSourcef(SoundChannels[channel].source, AL_PITCH, frequency ? (float)frequency / (float)SoundBuffers[sample].rate : 1.0f);
}

// [A]
// A 2D source is head relative and stays at the listener, see OpenAL_SetChannelMode.
void OpenAL_SetChannelPosition(int channel, float x, float y, float z)
{
	ALint relative;
	float dx, dy, dz;

	if (SoundChannels[channel].sample == -1)
		return;

	alGetSourcei(SoundChannels[channel].source, AL_SOURCE_RELATIVE, &relative);

	if (relative)
		return;

	alSource3f(SoundChannels[channel].source, AL_POSITION, x, y, AL_Z(z));

	dx = x - listener_position[0];
	dy = y - listener_position[1];
	dz = AL_Z(z) - listener_position[2];
	SoundChannels[channel].distance = sqrtf(dx * dx + dy * dy + dz * dz);
	SetReverbSend(channel);
}

// [A]
void OpenAL_SetChannelVelocity(int channel, float x, float y, float z)
{
	ALint relative;

	if (SoundChannels[channel].sample == -1)
		return;

	alGetSourcei(SoundChannels[channel].source, AL_SOURCE_RELATIVE, &relative);

	if (relative)
		return;

	ScaleVelocity(&x, &y, &z);

	alSource3f(SoundChannels[channel].source, AL_VELOCITY, x, y, AL_Z(z));
}

// [A]
// mode: CHANNEL_MODE_NORMAL or CHANNEL_MODE_DISABLE, no 3D: at the listener, no distance or Doppler.
void OpenAL_SetChannelMode(int channel, int mode)
{
	ALuint source;

	if (SoundChannels[channel].sample == -1)
		return;

	source = SoundChannels[channel].source;

	if (mode == CHANNEL_MODE_DISABLE)
	{
		alSourcei(source, AL_SOURCE_RELATIVE, AL_TRUE);
		alSource3f(source, AL_POSITION, 0.0f, 0.0f, 0.0f);
		alSource3f(source, AL_VELOCITY, 0.0f, 0.0f, 0.0f);
		alSourcef(source, AL_ROLLOFF_FACTOR, 0.0f);
		alSourcef(source, AL_DOPPLER_FACTOR, 0.0f);
		SoundChannels[channel].distance = 0.0f;
		SetReverbSend(channel);
	}
	else
	{
		alSourcei(source, AL_SOURCE_RELATIVE, AL_FALSE);
		alSourcef(source, AL_ROLLOFF_FACTOR, al_rolloff);
		alSourcef(source, AL_DOPPLER_FACTOR, 1.0f);
	}
}

// [A]
void OpenAL_GetChannelStatus(int channel, void *status)
{
	ALint state;

	if (SoundChannels[channel].sample == -1)
		return;

	alGetSourcei(SoundChannels[channel].source, AL_SOURCE_STATE, &state);

	*(int *)status = state == AL_PLAYING ? CHANNEL_STATUS_PLAYING : 0;
}
