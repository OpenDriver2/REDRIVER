// [A]
/* moteloptions.c - [A] psx-pc: the PC options menus of the motel
 *
 * Not an original file. The PSX motel has one Options screen (options.c DoMotelOptions: the volumes,
 * the auto handbrake, the vibration); the PC one has the menu Detail, Sound, Control, Gameplay with a
 * screen for each (game6.4g flat/options.c, and frontend/details.c, soundoptions.c, controller.c,
 * keymap.c in the motel). These are the PC screens, with the PC texts and places on 640 x 480, holding
 * the settings psx-pc has. Left out of the PC ones:
 * - what changes the PSX game step: the pedestrian and traffic density;
 * - what the PSX content or the engine here does not have: the detail level, light flares, colored
 *   cars, fog, transparent water, night brightness, the sound card, mixer and compatibility, CD audio,
 *   analog and dead zone, the frame rate.
 * Texture Filtering is added. The Detail and Sound screens of the frontend (frontend/pcoptions.c,
 * frontend/soundoptions.c) have the same settings.
 * As on the PC a change is in use at once, there is no Accept, and the settings are saved when the
 * menu is left.
 * NOTE: the PSX motel has no SLIDER texture: the sliders are plain bars as large as the PC ones.
 */

#include "driver.h"
#include "frontend/frontend.h"
#include "frontend/pcoptions.h"
#include "flat/moteloptions.h"
#include "game/draw2d.h"
#include "game/fmv.h"
#include "config.h"
#include "input.h"
#include "shell.h"
#include "Engine/3dfx/gfxinit.h"
#include "eax/pcsound.h"

#define NO_TEXT			(-1)
#define WHITE			{ 255, 255, 255, 255 }

// an item: its texts (the name, the value or NO_TEXT), the items at its left, right, up and down; choose
// is called by cross, step while left (-1) or right (1) is held: such an item is a slider
typedef struct MOTEL_ITEM
{
	signed char text;
	signed char value;
	unsigned char l;
	unsigned char r;
	unsigned char u;
	unsigned char d;
	void (*choose)(int item);
	void (*step)(int dir);
} MOTEL_ITEM;

typedef struct MOTEL_MENU
{
	FE_TEXT *texts;
	const MOTEL_ITEM *items;
	void (*setup)(void);				// the values into the texts
	void (*draw)(int selection);		// the sliders, or NULL
} MOTEL_MENU;

static const MOTEL_MENU *motel_menu;	// the menu on the screen
static int motel_selection;
static int slider_delay;

static char empty_text[] = "";
static int onoff_texts[2] = { GTXT_Off, GTXT_On };

//------------------------------------------------------------------------------------------
// the menu loop

// [A]
// One frame of the room with the menu over it, the item selected in red.
static void DrawMotelOptionsFrame(void)
{
	const MOTEL_ITEM *item;
	FE_TEXT *text;

	item = &motel_menu->items[motel_selection];

	for (text = motel_menu->texts; text->text != NULL; text++)
	{
		text->color.r = 255;
		text->color.g = 255;
		text->color.b = 255;
	}

	motel_menu->texts[item->text].color.g = 0;
	motel_menu->texts[item->text].color.b = 0;

	if (item->value != NO_TEXT)
	{
		motel_menu->texts[item->value].color.g = 0;
		motel_menu->texts[item->value].color.b = 0;
	}

	StartOfMotelFrame();
	FadeTextToFadeColour();
	DrawMotelMenu(motel_menu->texts);

	if (motel_menu->draw)
		motel_menu->draw(motel_selection);

	MotelEndFrame();
}

// [A]
// Runs a menu until triangle (Escape); a menu may run another one.
static void RunMotelOptions(const MOTEL_MENU *menu)
{
	const MOTEL_MENU *last_menu;
	const MOTEL_ITEM *item;
	int last_selection;

	last_menu = motel_menu;
	last_selection = motel_selection;

	motel_menu = menu;
	motel_selection = 0;
	slider_delay = 0;

	if (menu->setup)
		menu->setup();

	for (;;)
	{
		ReadInput();

		if (motel_camera_moving == 0)
		{
			if (paddp & 0x10)
				break;

			item = &menu->items[motel_selection];

			if ((padd & 0xa000) == 0)
				slider_delay = 0;

			if (item->step && (padd & 0xa000))
				item->step((padd & 0x8000) ? -1 : 1);
			else if (paddp & 0x8000)
				motel_selection = item->l;
			else if (paddp & 0x2000)
				motel_selection = item->r;
			else if (paddp & 0x1000)
				motel_selection = item->u;
			else if (paddp & 0x4000)
				motel_selection = item->d;
			else if ((paddp & 0x40) && item->choose)
				item->choose(motel_selection);

			if (menu->setup)
				menu->setup();

			DrawMotelOptionsFrame();
		}
		else
		{
			StartOfMotelFrame();
			MotelEndFrame();
		}
	}

	motel_menu = last_menu;
	motel_selection = last_selection;
}

//------------------------------------------------------------------------------------------
// the sliders

#define SLIDER_X		467
#define SLIDER_REPEAT	3		// frames between the distance steps while left / right is held

//------------------------------------------------------------------------------------------
// Detail

static FE_TEXT detail_texts[] =
{
	{  45, 138, 0, 0, 0, 0, NULL, WHITE },
	{ 295, 138, 0, 2, 0, 0, empty_text, WHITE },
	{  45, 162, 0, 0, 0, 0, NULL, WHITE },
	{ 295, 162, 0, 2, 0, 0, empty_text, WHITE },
	{  45, 186, 0, 0, 0, 0, NULL, WHITE },
	{ 295, 186, 0, 2, 0, 0, empty_text, WHITE },
	{  45, 210, 0, 0, 0, 0, NULL, WHITE },
	{ 295, 210, 0, 2, 0, 0, empty_text, WHITE },
	{  45, 234, 0, 0, 0, 0, NULL, WHITE },
	{ 295, 234, 0, 2, 0, 0, empty_text, WHITE },
	{ 330, 138, 0, 0, 0, 0, NULL, WHITE },
	{ 595, 138, 0, 2, 0, 0, empty_text, WHITE },
	{ 330, 162, 0, 0, 0, 0, NULL, WHITE },
	{ 595, 162, 0, 2, 0, 0, empty_text, WHITE },
	{ 330, 186, 0, 0, 0, 0, NULL, WHITE },
	{ 595, 186, 0, 2, 0, 0, empty_text, WHITE },
	{ 330, 210, 0, 0, 0, 0, NULL, WHITE },
	{ 595, 210, 0, 2, 0, 0, empty_text, WHITE },
	{ 330, 234, 0, 0, 0, 0, NULL, WHITE },
	{ 595, 234, 0, 2, 0, 0, empty_text, WHITE },
	{  45, 258, 0, 0, 0, 0, NULL, WHITE },
	{ 295, 258, 0, 2, 0, 0, empty_text, WHITE },
	{ 330, 258, 0, 0, 0, 0, NULL, WHITE },
	{ 595, 258, 0, 2, 0, 0, empty_text, WHITE },
	{  45, 282, 0, 0, 0, 0, NULL, WHITE },
	{  45, 306, 0, 0, 0, 0, NULL, WHITE },
	{  -1,  -1, 0, 0, 0, 0, NULL, WHITE },
};

// the items after the switches (pc_detail_switches, in the order of the items)
#define DETAIL_MIRROR_DIST	PC_DETAIL_SWITCHES
#define DETAIL_VIEW_DIST	(PC_DETAIL_SWITCHES + 1)
#define DETAIL_SLIDER_TEXT	(PC_DETAIL_SWITCHES * 2)

// [A]
static void SetMotelDetail(void)
{
	int i;

	detail_texts[0].text = gLanguageStrings[GTXT_Shadows];
	detail_texts[2].text = gLanguageStrings[GTXT_Smoke];
	detail_texts[4].text = gLanguageStrings[GTXT_Debris];
	detail_texts[6].text = gLanguageStrings[GTXT_LensFlare];
	detail_texts[8].text = gLanguageStrings[GTXT_RearViewMirror];
	detail_texts[10].text = gLanguageStrings[GTXT_ShinyCars];
	detail_texts[12].text = gLanguageStrings[GTXT_TireTracks];
	detail_texts[14].text = gLanguageStrings[GTXT_RealTimeLights];
	detail_texts[16].text = gLanguageStrings[GTXT_OverlayMap];
	detail_texts[18].text = gLanguageStrings[GTXT_TextureFiltering];
	detail_texts[20].text = gLanguageStrings[GTXT_PlayerHeadlight];
	detail_texts[22].text = gLanguageStrings[GTXT_FrameInterpolation];
	detail_texts[DETAIL_SLIDER_TEXT].text = gLanguageStrings[GTXT_MirrorViewingDistance];
	detail_texts[DETAIL_SLIDER_TEXT + 1].text = gLanguageStrings[GTXT_ViewingDistance];

	for (i = 0; i < PC_DETAIL_SWITCHES; i++)
		detail_texts[i * 2 + 1].text = gLanguageStrings[PCDetailSwitchText(i)];
}

// [A]
static void ChooseDetail(int item)
{
	PCDetailSwitchChoose(item);
}

// [A]
static void StepDistance(float *value, float min, float max, int dir)
{
	if (slider_delay > 0)
	{
		slider_delay--;
		return;
	}

	slider_delay = SLIDER_REPEAT - 1;

	StepPCDistance(value, min, max, dir);
}

// [A]
static void StepMirrorDistance(int dir)
{
	StepDistance(&mirror_far_clip, MIRROR_FAR_CLIP_MIN, MIRROR_FAR_CLIP_MAX, dir);
}

// [A]
static void StepViewDistance(int dir)
{
	StepDistance(&far_clip, FAR_CLIP_MIN, FAR_CLIP_MAX, dir);
}

// [A]
static void DrawMotelDetail(int selection)
{
	DrawPCSlider(SLIDER_X, detail_texts[DETAIL_SLIDER_TEXT].y,
		(mirror_far_clip - MIRROR_FAR_CLIP_MIN) / (MIRROR_FAR_CLIP_MAX - MIRROR_FAR_CLIP_MIN), selection == DETAIL_MIRROR_DIST);
	DrawPCSlider(SLIDER_X, detail_texts[DETAIL_SLIDER_TEXT + 1].y,
		(far_clip - FAR_CLIP_MIN) / (FAR_CLIP_MAX - FAR_CLIP_MIN), selection == DETAIL_VIEW_DIST);
}

// the two columns, the row of two switches under them (gDoPlayerHeadlight, gInterpolate), then the
// sliders, as the PC menu goes through them
static const MOTEL_ITEM detail_items[] =
{
	{  0,  1, 5, 5, DETAIL_VIEW_DIST, 1, ChooseDetail, NULL },
	{  2,  3, 6, 6, 0, 2, ChooseDetail, NULL },
	{  4,  5, 7, 7, 1, 3, ChooseDetail, NULL },
	{  6,  7, 8, 8, 2, 4, ChooseDetail, NULL },
	{  8,  9, 9, 9, 3, 10, ChooseDetail, NULL },
	{ 10, 11, 0, 0, 9, 6, ChooseDetail, NULL },
	{ 12, 13, 1, 1, 5, 7, ChooseDetail, NULL },
	{ 14, 15, 2, 2, 6, 8, ChooseDetail, NULL },
	{ 16, 17, 3, 3, 7, 9, ChooseDetail, NULL },
	{ 18, 19, 4, 4, 8, 11, ChooseDetail, NULL },
	{ 20, 21, 11, 11, 4, DETAIL_MIRROR_DIST, ChooseDetail, NULL },
	{ 22, 23, 10, 10, 9, DETAIL_MIRROR_DIST, ChooseDetail, NULL },
	{ DETAIL_SLIDER_TEXT, NO_TEXT, 0, 0, 10, DETAIL_VIEW_DIST, NULL, StepMirrorDistance },
	{ DETAIL_SLIDER_TEXT + 1, NO_TEXT, 0, 0, DETAIL_MIRROR_DIST, 0, NULL, StepViewDistance },
};

static const MOTEL_MENU detail_menu = { detail_texts, detail_items, SetMotelDetail, DrawMotelDetail };

//------------------------------------------------------------------------------------------
// Sound

static FE_TEXT sound_texts[] =
{
	{  45, 152, 0, 0, 0, 0, NULL, WHITE },
	{ 595, 152, 0, 2, 0, 0, empty_text, WHITE },
	{  45, 177, 0, 0, 0, 0, NULL, WHITE },
	{ 595, 177, 0, 2, 0, 0, empty_text, WHITE },
	{  45, 202, 0, 0, 0, 0, NULL, WHITE },
	{ 595, 202, 0, 2, 0, 0, empty_text, WHITE },
	{  45, 227, 0, 0, 0, 0, NULL, WHITE },
	{  45, 252, 0, 0, 0, 0, NULL, WHITE },
	{  -1,  -1, 0, 0, 0, 0, NULL, WHITE },
};

// [A]
static void SetMotelSound(void)
{
	sound_texts[0].text = gLanguageStrings[GTXT_EnvironmentalAudio];
	sound_texts[2].text = gLanguageStrings[GTXT_DopplerEffect];
	sound_texts[4].text = gLanguageStrings[GTXT_Speakers];
	sound_texts[6].text = gLanguageStrings[GTXT_EffectsVolume];
	sound_texts[7].text = gLanguageStrings[GTXT_MusicVolume];

	sound_texts[1].text = gLanguageStrings[onoff_texts[gUseReverb != 0]];
	sound_texts[3].text = gLanguageStrings[onoff_texts[gUseDoppler != 0]];
	sound_texts[5].text = gLanguageStrings[pc_speaker_texts[gAudioSpeakerMode]];
}

// [A]
// The motel has no reverb: the next SetReverbEnvironment takes it.
static void ChooseReverb(int item)
{
	gUseReverb = gUseReverb == 0;
}

// [A]
static void ChooseDoppler(int item)
{
	gUseDoppler = gUseDoppler == 0;
	SetSoundSystemDoppler(gUseDoppler);
}

// [A]
static void ChooseSpeakers(int item)
{
	if (++gAudioSpeakerMode == PC_SPEAKER_MODES)
		gAudioSpeakerMode = 0;

	SetSoundSystemMode(gAudioSpeakerMode);
}

// [A]
static void StepEffectsVolume(int dir)
{
	gMasterVolume = StepPCVolume(gMasterVolume, dir);
	SetMasterVolume(gMasterVolume);
}

// [A]
static void StepMusicVolume(int dir)
{
	gMusicVolume = StepPCVolume(gMusicVolume, dir);
	SetXMVolume(gMusicVolume);
}

// [A]
static void DrawMotelSound(int selection)
{
	DrawPCSlider(SLIDER_X, sound_texts[6].y, PCVolumeValue(gMasterVolume), selection == 3);
	DrawPCSlider(SLIDER_X, sound_texts[7].y, PCVolumeValue(gMusicVolume), selection == 4);
}

static const MOTEL_ITEM sound_items[] =
{
	{ 0, 1, 0, 0, 4, 1, ChooseReverb, NULL },
	{ 2, 3, 1, 1, 0, 2, ChooseDoppler, NULL },
	{ 4, 5, 2, 2, 1, 3, ChooseSpeakers, NULL },
	{ 6, NO_TEXT, 3, 3, 2, 4, NULL, StepEffectsVolume },
	{ 7, NO_TEXT, 4, 4, 3, 0, NULL, StepMusicVolume },
};

static const MOTEL_MENU sound_menu = { sound_texts, sound_items, SetMotelSound, DrawMotelSound };

//------------------------------------------------------------------------------------------
// Redefine: the keys or the game controller buttons of the actions

#define BIND_ACTIONS	13
#define BIND_ROWS		7
#define BIND_RESET		BIND_ACTIONS				// the item after the actions
#define BIND_RESET_TEXT	(BIND_ACTIONS * 2 + 1)

// NOTE: the PC Cruise Control and Drop Camera are not in the PSX game; Pause is the PSX start button
static const int bind_buttons[BIND_ACTIONS] =
{
	PSX_LEFT, PSX_RIGHT, PSX_L1, PSX_CROSS, PSX_SQUARE, PSX_R1, PSX_START,
	PSX_CIRCLE, PSX_TRIANGLE, PSX_SELECT, PSX_L2, PSX_R2, INPUT_LOOK_BEHIND,
};

static char bind_values[BIND_ACTIONS][32];
static int bind_device;			// 0 the keyboard, 1 the game controller

static FE_TEXT bind_texts[] =
{
	{  40, 150, 0, 0, 0, 0, NULL, WHITE },
	{  40, 210, 0, 0, 0, 0, NULL, WHITE },
	{ 305, 210, 0, 2, 0, 0, bind_values[0], WHITE },
	{  40, 235, 0, 0, 0, 0, NULL, WHITE },
	{ 305, 235, 0, 2, 0, 0, bind_values[1], WHITE },
	{  40, 260, 0, 0, 0, 0, NULL, WHITE },
	{ 305, 260, 0, 2, 0, 0, bind_values[2], WHITE },
	{  40, 285, 0, 0, 0, 0, NULL, WHITE },
	{ 305, 285, 0, 2, 0, 0, bind_values[3], WHITE },
	{  40, 310, 0, 0, 0, 0, NULL, WHITE },
	{ 305, 310, 0, 2, 0, 0, bind_values[4], WHITE },
	{  40, 335, 0, 0, 0, 0, NULL, WHITE },
	{ 305, 335, 0, 2, 0, 0, bind_values[5], WHITE },
	{  40, 360, 0, 0, 0, 0, NULL, WHITE },
	{ 305, 360, 0, 2, 0, 0, bind_values[6], WHITE },
	{ 325, 210, 0, 0, 0, 0, NULL, WHITE },
	{ 600, 210, 0, 2, 0, 0, bind_values[7], WHITE },
	{ 325, 235, 0, 0, 0, 0, NULL, WHITE },
	{ 600, 235, 0, 2, 0, 0, bind_values[8], WHITE },
	{ 325, 260, 0, 0, 0, 0, NULL, WHITE },
	{ 600, 260, 0, 2, 0, 0, bind_values[9], WHITE },
	{ 325, 285, 0, 0, 0, 0, NULL, WHITE },
	{ 600, 285, 0, 2, 0, 0, bind_values[10], WHITE },
	{ 325, 310, 0, 0, 0, 0, NULL, WHITE },
	{ 600, 310, 0, 2, 0, 0, bind_values[11], WHITE },
	{ 325, 335, 0, 0, 0, 0, NULL, WHITE },
	{ 600, 335, 0, 2, 0, 0, bind_values[12], WHITE },
	{  40, 395, 0, 0, 0, 0, NULL, WHITE },
	{  -1,  -1, 0, 0, 0, 0, NULL, WHITE },
};

// [A]
static void SetMotelBinds(void)
{
	int i;

	bind_texts[0].text = gLanguageStrings[GTXT_RedefineTitle];
	bind_texts[1].text = gLanguageStrings[GTXT_SteerLeft];
	bind_texts[3].text = gLanguageStrings[GTXT_SteerRight];
	bind_texts[5].text = gLanguageStrings[GTXT_FastSteer];
	bind_texts[7].text = gLanguageStrings[GTXT_Accelerate];
	bind_texts[9].text = gLanguageStrings[GTXT_Brake];
	bind_texts[11].text = gLanguageStrings[GTXT_Horn];
	bind_texts[13].text = gLanguageStrings[GTXT_Pause];
	bind_texts[15].text = gLanguageStrings[GTXT_BurnOutMotel];
	bind_texts[17].text = gLanguageStrings[GTXT_Handbrake];
	bind_texts[19].text = gLanguageStrings[GTXT_ViewToggle];
	bind_texts[21].text = gLanguageStrings[GTXT_LookLeft];
	bind_texts[23].text = gLanguageStrings[GTXT_LookRight];
	bind_texts[25].text = gLanguageStrings[GTXT_LookBehind];
	bind_texts[27].text = gLanguageStrings[GTXT_ResetToDefaults];

	for (i = 0; i < BIND_ACTIONS; i++)
		snprintf(bind_values[i], sizeof(bind_values[i]), "%s", PCBindLabel(bind_device, bind_buttons[i]));
}

// [A]
static void ChooseBind(int item)
{
	snprintf(bind_values[item], sizeof(bind_values[item]), "%s", bind_device == 0 ? gLanguageStrings[GTXT_PressAKey] : gLanguageStrings[GTXT_PressAButton]);
	WaitPCBind(bind_device, bind_buttons[item], DrawMotelOptionsFrame);

	SetMotelBinds();
	WaitPCBindReleased(DrawMotelOptionsFrame);
}

// [A]
static void ChooseBindReset(int item)
{
	if (bind_device == 0)
		Input_ResetKeyBinds();
	else
		Input_ResetPadBinds();
}

// the columns of 7 and 6 actions, then Reset
static const MOTEL_ITEM bind_items[] =
{
	{  1,  2,  7,  7, BIND_RESET, 1, ChooseBind, NULL },
	{  3,  4,  8,  8, 0, 2, ChooseBind, NULL },
	{  5,  6,  9,  9, 1, 3, ChooseBind, NULL },
	{  7,  8, 10, 10, 2, 4, ChooseBind, NULL },
	{  9, 10, 11, 11, 3, 5, ChooseBind, NULL },
	{ 11, 12, 12, 12, 4, 6, ChooseBind, NULL },
	{ 13, 14, 12, 12, 5, BIND_RESET, ChooseBind, NULL },
	{ 15, 16,  0,  0, 12, 8, ChooseBind, NULL },
	{ 17, 18,  1,  1, 7, 9, ChooseBind, NULL },
	{ 19, 20,  2,  2, 8, 10, ChooseBind, NULL },
	{ 21, 22,  3,  3, 9, 11, ChooseBind, NULL },
	{ 23, 24,  4,  4, 10, 12, ChooseBind, NULL },
	{ 25, 26,  5,  5, 11, 7, ChooseBind, NULL },
	{ BIND_RESET_TEXT, NO_TEXT, BIND_RESET, BIND_RESET, BIND_ROWS - 1, 0, ChooseBindReset, NULL },
};

static const MOTEL_MENU bind_menu = { bind_texts, bind_items, SetMotelBinds, NULL };

//------------------------------------------------------------------------------------------
// Control

static FE_TEXT control_texts[] =
{
	{  40, 150, 0, 0, 0, 0, NULL, WHITE },
	{  60, 200, 0, 0, 0, 0, NULL, WHITE },
	{  60, 225, 0, 0, 0, 0, NULL, WHITE },
	{  60, 250, 0, 0, 0, 0, NULL, WHITE },
	{ 580, 250, 0, 2, 0, 0, empty_text, WHITE },
	{  -1,  -1, 0, 0, 0, 0, NULL, WHITE },
};

// [A]
// The force feedback is the PSX vibration: it needs a pad with motors, as in the PSX Options menu.
static void SetMotelControl(void)
{
	control_texts[0].text = gLanguageStrings[GTXT_ControlTitle];
	control_texts[1].text = gLanguageStrings[GTXT_KeyboardRedefine];
	control_texts[2].text = gLanguageStrings[GTXT_JoystickRedefine];
	control_texts[3].text = gLanguageStrings[GTXT_ForceFeedback];

	if ((Pads[0].type & 4) != 0)
		control_texts[4].text = gLanguageStrings[onoff_texts[gVibration != 0]];
	else
		control_texts[4].text = gLanguageStrings[GTXT_NotAvailable];
}

// [A]
static void ChooseRedefine(int item)
{
	bind_device = item;
	RunMotelOptions(&bind_menu);
}

// [A]
static void ChooseForceFeedback(int item)
{
	if ((Pads[0].type & 4) != 0)
		gVibration ^= 1;
}

static const MOTEL_ITEM control_items[] =
{
	{ 1, NO_TEXT, 0, 0, 2, 1, ChooseRedefine, NULL },
	{ 2, NO_TEXT, 1, 1, 0, 2, ChooseRedefine, NULL },
	{ 3, 4, 2, 2, 1, 0, ChooseForceFeedback, NULL },
};

static const MOTEL_MENU control_menu = { control_texts, control_items, SetMotelControl, NULL };

//------------------------------------------------------------------------------------------
// Gameplay

static FE_TEXT gameplay_texts[] =
{
	{  40, 150, 0, 0, 0, 0, NULL, WHITE },
	{ 120, 200, 0, 0, 0, 0, NULL, WHITE },
	{ 520, 200, 0, 2, 0, 0, empty_text, WHITE },
	{ 120, 225, 0, 0, 0, 0, NULL, WHITE },
	{ 520, 225, 0, 2, 0, 0, empty_text, WHITE },
	{ 120, 250, 0, 0, 0, 0, NULL, WHITE },
	{ 520, 250, 0, 2, 0, 0, empty_text, WHITE },
	{  -1,  -1, 0, 0, 0, 0, NULL, WHITE },
};

static int difficulty_texts[3] = { GTXT_Easy, GTXT_Medium, GTXT_Hard };

// [A]
// As on the PC the difficulty is shown but has no item here.
static void SetMotelGameplay(void)
{
	gameplay_texts[0].text = gLanguageStrings[GTXT_GameplayTitle];
	gameplay_texts[1].text = gLanguageStrings[GTXT_CopDifficulty];
	gameplay_texts[3].text = gLanguageStrings[GTXT_AutoHandbrake];
	gameplay_texts[5].text = gLanguageStrings[GTXT_FMV];

	gameplay_texts[2].text = gLanguageStrings[difficulty_texts[gDifficulty]];
	gameplay_texts[4].text = gLanguageStrings[onoff_texts[gTrainingMode != 0]];
	gameplay_texts[6].text = gLanguageStrings[onoff_texts[gAllowFMV != 0]];
}

// [A]
static void ChooseAutoBrake(int item)
{
	gTrainingMode ^= 1;
}

// [A]
static void ChooseFMV(int item)
{
	gAllowFMV = gAllowFMV == 0;
}

static const MOTEL_ITEM gameplay_items[] =
{
	{ 3, 4, 0, 0, 1, 1, ChooseAutoBrake, NULL },
	{ 5, 6, 1, 1, 0, 0, ChooseFMV, NULL },
};

static const MOTEL_MENU gameplay_menu = { gameplay_texts, gameplay_items, SetMotelGameplay, NULL };

//------------------------------------------------------------------------------------------
// Options

static FE_TEXT options_texts[] =
{
	{  40, 150, 0, 0, 0, 0, NULL, WHITE },
	{ 320, 200, 0, 1, 0, 0, NULL, WHITE },
	{ 320, 240, 0, 1, 0, 0, NULL, WHITE },
	{ 320, 280, 0, 1, 0, 0, NULL, WHITE },
	{ 320, 320, 0, 1, 0, 0, NULL, WHITE },
	{  -1,  -1, 0, 0, 0, 0, NULL, WHITE },
};

// [A]
static void SetMotelOptions(void)
{
	options_texts[0].text = gLanguageStrings[GTXT_OptionsTitle];
	options_texts[1].text = gLanguageStrings[GTXT_Detail];
	options_texts[2].text = gLanguageStrings[GTXT_Sound];
	options_texts[3].text = gLanguageStrings[GTXT_Control];
	options_texts[4].text = gLanguageStrings[GTXT_Gameplay];
}

// [A]
static void ChooseOptions(int item)
{
	static const MOTEL_MENU *const menus[4] = { &detail_menu, &sound_menu, &control_menu, &gameplay_menu };

	RunMotelOptions(menus[item]);
}

static const MOTEL_ITEM options_items[] =
{
	{ 1, NO_TEXT, 0, 0, 3, 1, ChooseOptions, NULL },
	{ 2, NO_TEXT, 1, 1, 0, 2, ChooseOptions, NULL },
	{ 3, NO_TEXT, 2, 2, 1, 3, ChooseOptions, NULL },
	{ 4, NO_TEXT, 3, 3, 2, 0, ChooseOptions, NULL },
};

static const MOTEL_MENU options_menu = { options_texts, options_items, SetMotelOptions, NULL };

// [A]
// The options menu of the motel (DoMotelOptions); the settings are saved when it is left, as on the PC.
void SelectMotelOptions(void)
{
	RunMotelOptions(&options_menu);
	SaveConfig();
}
