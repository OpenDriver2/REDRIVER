// [A]
/* pauseoptions.c - [A] psx-pc: the PC Sound Setup and Gfx Details screens of the pause menu
 *
 * Not an original file. The PSX pause menu has the two volumes as its own rows; the PC one has the rows
 * Sound Setup and Gfx Details, each with a screen (game6.4g pause.c: soundoptions_menu, graphics_menu).
 * These are the PC screens, with the PC texts, columns and row steps on 640 x 480, holding the settings
 * of the motel and frontend screens (flat/moteloptions.c says what of the PC is left out).
 * As on the PC a change is in use at once and there is no Accept; the settings are saved when a screen
 * is left (the PC: when the pause ends).
 * NOTE: the PSX game has no SLIDERBR texture: the sliders are those of the motel (DrawPCSlider).
 * NOTE: guess: Gfx Details has fewer rows than on the PC, so it starts lower (the PC title is at 40).
 */

#include "driver.h"
#include "frontend/pcoptions.h"
#include "game/draw2d.h"
#include "game/pauseoptions.h"
#include "config.h"
#include "shell.h"
#include "Engine/3dfx/gfxinit.h"
#include "eax/pcsound.h"

extern int gInterpolate;		// [A] psx-pc: game/interp.c

#define DISTANCE_REPEAT		3		// frames between the distance steps while left / right is held

// a row: its name, what cross does and the text of the value, or for a slider what left (-1) and right
// (1) do while held and the value, 0 - 1
typedef struct PAUSE_OPTION
{
	int name;						// GTXT_*
	int *on_off;					// a switch, or NULL
	void (*choose)(void);
	char *(*text)(void);
	void (*step)(int dir);
	float (*value)(void);
} PAUSE_OPTION;

typedef struct PAUSE_OPTIONS
{
	int title;						// GTXT_*
	int title_y;
	int x;							// the names
	int right;						// the end of the values and the sliders
	int y;							// the first row
	int step;
	const PAUSE_OPTION *options;
	int count;
} PAUSE_OPTIONS;

static int distance_delay;

static int onoff_texts[2] = { GTXT_Off, GTXT_On };

//------------------------------------------------------------------------------------------
// the screen

// [A]
static void DrawPauseOptions(const PAUSE_OPTIONS *menu, int selection)
{
	const PAUSE_OPTION *option;
	char *text;
	int y;
	int i;

	D2_SetOnTop(1);
	D2_SetHud(D2_HUD_CENTRE);

	SetTextColour(255, 255, 64);
	PrintStringCentred(gLanguageStrings[menu->title], (short)menu->title_y);

	for (i = 0; i < menu->count; i++)
	{
		option = &menu->options[i];
		y = menu->y + i * menu->step;

		if (i == selection)
			SetTextColour(255, 0, 0);
		else
			SetTextColour(255, 255, 255);

		PrintString(gLanguageStrings[option->name], menu->x, y);

		if (option->value)
		{
			DrawPCSlider(menu->right - PC_SLIDER_W, y, option->value(), i == selection);
			D2_SetHud(D2_HUD_CENTRE);
			continue;
		}

		text = option->on_off ? gLanguageStrings[onoff_texts[*option->on_off != 0]] : option->text();
		PrintStringRightAligned(text, menu->right, y);
	}

	SetTextColour(255, 255, 255);
	D2_SetHud(D2_HUD_OFF);
	D2_SetOnTop(0);
}

// [A]
// Runs a screen over the paused game until triangle (Escape). As in ShowPauseMenu, DrawGame reads the
// input and the text printed after it shows in the next frame, so the screen is drawn on leaving too.
static void RunPauseOptions(const PAUSE_OPTIONS *menu)
{
	const PAUSE_OPTION *option;
	int selection;

	selection = 0;
	distance_delay = 0;

	do
	{
		DrawGame();

		option = &menu->options[selection];

		if ((padd & (MPAD_D_LEFT | MPAD_D_RIGHT)) == 0)
			distance_delay = 0;

		if (paddp & MPAD_TRIANGLE)
		{
			// Escape is Start too
		}
		else if (paddp & MPAD_D_UP)
		{
			selection = selection > 0 ? selection - 1 : menu->count - 1;
		}
		else if (paddp & MPAD_D_DOWN)
		{
			selection = selection < menu->count - 1 ? selection + 1 : 0;
		}
		else if (option->step)
		{
			if (padd & MPAD_D_LEFT)
				option->step(-1);
			else if (padd & MPAD_D_RIGHT)
				option->step(1);
		}
		else if (paddp & (MPAD_CROSS | MPAD_START))
		{
			if (option->on_off)
				*option->on_off = *option->on_off == 0;

			if (option->choose)
				option->choose();
		}

		DrawPauseOptions(menu, selection);
	}
	while ((paddp & MPAD_TRIANGLE) == 0);

	SaveConfig();
}

//------------------------------------------------------------------------------------------
// Sound Setup

// [A]
static void ApplyDoppler(void)
{
	SetSoundSystemDoppler(gUseDoppler);
}

// [A]
static void NextSpeakers(void)
{
	if (++gAudioSpeakerMode == PC_SPEAKER_MODES)
		gAudioSpeakerMode = 0;

	SetSoundSystemMode(gAudioSpeakerMode);
}

// [A]
static char *SpeakersText(void)
{
	return gLanguageStrings[pc_speaker_texts[gAudioSpeakerMode]];
}

// [A]
static void StepEffectsVolume(int dir)
{
	SetMasterVolume(StepPCVolume(gMasterVolume, dir));
}

// [A]
static void StepMusicVolume(int dir)
{
	SetXMVolume(StepPCVolume(gMusicVolume, dir));
}

// [A]
static float EffectsVolumeValue(void)
{
	return PCVolumeValue(gMasterVolume);
}

// [A]
static float MusicVolumeValue(void)
{
	return PCVolumeValue(gMusicVolume);
}

// (the next SetReverbEnvironment of the game takes gUseReverb)
static const PAUSE_OPTION sound_options[] =
{
	{ GTXT_EnvironmentalAudio, &gUseReverb, NULL, NULL, NULL, NULL },
	{ GTXT_DopplerEffect, &gUseDoppler, ApplyDoppler, NULL, NULL, NULL },
	{ GTXT_Speakers, NULL, NextSpeakers, SpeakersText, NULL, NULL },
	{ GTXT_EffectsVolume, NULL, NULL, NULL, StepEffectsVolume, EffectsVolumeValue },
	{ GTXT_MusicVolume, NULL, NULL, NULL, StepMusicVolume, MusicVolumeValue },
};

static const PAUSE_OPTIONS sound_menu =
{
	GTXT_PauseSoundTitle, 150, 122, 528, 200, 25, sound_options, sizeof(sound_options) / sizeof(sound_options[0])
};

// [A]
void SelectPauseSound(void)
{
	RunPauseOptions(&sound_menu);
}

//------------------------------------------------------------------------------------------
// Gfx Details

extern int gDoRearViewMirror;		// game/mirror.c

// [A]
// 1: the distance steps now, every DISTANCE_REPEAT frames
static int DistanceStepDue(void)
{
	if (distance_delay > 0)
	{
		distance_delay--;
		return 0;
	}

	distance_delay = DISTANCE_REPEAT - 1;
	return 1;
}

// [A]
static void StepMirrorDistance(int dir)
{
	if (DistanceStepDue())
		StepPCDistance(&mirror_far_clip, MIRROR_FAR_CLIP_MIN, MIRROR_FAR_CLIP_MAX, dir);
}

// [A]
static void StepViewDistance(int dir)
{
	if (DistanceStepDue())
		StepPCDistance(&far_clip, FAR_CLIP_MIN, FAR_CLIP_MAX, dir);
}

// [A]
static float MirrorDistanceValue(void)
{
	return (mirror_far_clip - MIRROR_FAR_CLIP_MIN) / (MIRROR_FAR_CLIP_MAX - MIRROR_FAR_CLIP_MIN);
}

// [A]
static float ViewDistanceValue(void)
{
	return (far_clip - FAR_CLIP_MIN) / (FAR_CLIP_MAX - FAR_CLIP_MIN);
}

// in the PC order; Texture Filtering and Frame Interpolation are added
static const PAUSE_OPTION graphics_options[] =
{
	{ GTXT_Shadows, &gDrawShadows, NULL, NULL, NULL, NULL },
	{ GTXT_Smoke, &gDrawSmoke, NULL, NULL, NULL, NULL },
	{ GTXT_Debris, &gDrawDebris, NULL, NULL, NULL, NULL },
	{ GTXT_LensFlare, &gDrawLensFlare, NULL, NULL, NULL, NULL },
	{ GTXT_ShinyCars, &gDrawShinyCars, NULL, NULL, NULL, NULL },
	{ GTXT_TireTracks, &gDrawTyreTracks, NULL, NULL, NULL, NULL },
	{ GTXT_RealTimeLights, NULL, PCLightsChoose, PCLightsText, NULL, NULL },	/* Off / On / Ultra */
	{ GTXT_PlayerHeadlight, &gDoPlayerHeadlight, NULL, NULL, NULL, NULL },
	{ GTXT_OverlayMap, &gDrawMap, NULL, NULL, NULL, NULL },
	{ GTXT_TextureFiltering, &gBilinearFiltering, NULL, NULL, NULL, NULL },
	{ GTXT_FrameInterpolation, &gInterpolate, NULL, NULL, NULL, NULL },
	{ GTXT_RearViewMirror, &gDoRearViewMirror, NULL, NULL, NULL, NULL },
	{ GTXT_MirrorViewingDistance, NULL, NULL, NULL, StepMirrorDistance, MirrorDistanceValue },
	{ GTXT_ViewingDistance, NULL, NULL, NULL, StepViewDistance, ViewDistanceValue },
};

static const PAUSE_OPTIONS graphics_menu =
{
	GTXT_PauseDetailsTitle, 80, 92, 548, 120, 23, graphics_options, sizeof(graphics_options) / sizeof(graphics_options[0])
};

// [A]
void SelectPauseGraphics(void)
{
	RunPauseOptions(&graphics_menu);
}
