// [A]
/* pcoptions.c - [A] psx-pc: the PC settings of the Options menu
 *
 * Not an original file. The PSX Options menu had "View Controls" (the pad picture) and "Center
 * Screen" (the TV picture offset); psx-pc shows the picture of its own window, so those two items
 * are the PC settings here instead:
 * - Detail: the settings of the PC engine that psx-pc has (config.ini [render]), those of the motel's
 *   Detail screen (flat/moteloptions.c);
 * - Controls: the keys and the game controller buttons of the game actions, chosen as the PC
 *   version chose them (config.ini [kbcontrols_game], [controls_game]).
 * The screens are made like the PSX ones (gameplay.c, soundoptions.c): FE_TEXT / FE_BUTTON tables
 * run by HandleMenu, the sliders from SLIDEPSX / BUTTPSX. Accept writes config.ini (SaveConfig);
 * leaving with triangle (Escape) puts the old values back.
 */

#include "driver.h"
#include <stddef.h>
#include <SDL.h>
#include "frontend.h"
#include "pcoptions.h"
#include "config.h"
#include "input.h"
#include "shell.h"
#include "Engine/3dfx/gfxinit.h"

extern int gDoRearViewMirror;		// game/mirror.c
extern int gInterpolate;			// game/interp.c

static char pc_empty_text[4] = "";
static int pc_onoff_texts[2] = { GTXT_Off, GTXT_On };
int pc_speaker_texts[PC_SPEAKER_MODES] = { GTXT_Stereo, GTXT_Quadraphonic, GTXT_Mono, GTXT_Headphone, GTXT_Surround };

#define PC_SLIDER_REPEAT	6		// frames between the slider steps while left / right is held

//------------------------------------------------------------------------------------------
// The sliders

#define PC_SLIDER_H			15
#define PC_SLIDER_TOP		4		// under the top of the text line

#define PC_VOLUME_MIN		(-10000)	// gMasterVolume, gMusicVolume: -10000 - 0
#define PC_VOLUME_STEP		100

// [A]
// A slider as a bar on the 640 x 480 of the HUD, in the line of the text at y, value (0 - 1) of it filled.
void DrawPCSlider(int x, int y, float value, int selected)
{
	int width;

	width = (int)(value * PC_SLIDER_W + 0.5f);

	if (width < 0)
		width = 0;
	if (width > PC_SLIDER_W)
		width = PC_SLIDER_W;

	y += PC_SLIDER_TOP;

	D2_SetHud(D2_HUD_CENTRE);

	// added last, drawn first: the empty bar, then the filled part and the frame
	D2_AddFrame(1, x, y, PC_SLIDER_W, PC_SLIDER_H, D2_RGB(0, 0, 0));

	if (width > 0)
		D2_AddTile(1, 0, x, y, width, PC_SLIDER_H, selected ? D2_RGB(255, 0, 0) : D2_RGB(220, 220, 220));

	D2_AddTile(1, 0, x, y, PC_SLIDER_W, PC_SLIDER_H, selected ? D2_RGB(90, 0, 0) : D2_RGB(90, 90, 90));
	D2_End();

	D2_SetHud(D2_HUD_OFF);
}

// [A]
int StepPCVolume(int volume, int dir)
{
	volume += dir * PC_VOLUME_STEP;

	if (volume < PC_VOLUME_MIN)
		volume = PC_VOLUME_MIN;
	if (volume > 0)
		volume = 0;

	return volume;
}

// [A]
// The volume as 0 - 1, for DrawPCSlider.
float PCVolumeValue(int volume)
{
	return (float)(volume - PC_VOLUME_MIN) / -PC_VOLUME_MIN;
}

// [A]
void StepPCDistance(float *value, float min, float max, int dir)
{
	*value += dir * FAR_CLIP_STEP;

	if (*value < min)
		*value = min;
	if (*value > max)
		*value = max;
}

//------------------------------------------------------------------------------------------
// Detail

// the switches, in the order of the items here and in the motel
int *const pc_detail_switches[PC_DETAIL_SWITCHES] =
{
	&gDrawShadows, &gDrawSmoke, &gDrawDebris, &gDrawLensFlare, &gDoRearViewMirror,
	&gDrawShinyCars, &gDrawTyreTracks, &gRealTimeLights, &gDrawMap, &gBilinearFiltering,
	&gDoPlayerHeadlight, &gInterpolate,
};

// [A]
// NOTE: [A] psx-pc: Real Time Lights has three levels as on the PC (details.c
// realtimelights_choosefunc): Off, On, Ultra (gRealTimeLights, gUltraLamps); the text of the level.
static int PCLightsLevelText(void)
{
	if (!gRealTimeLights)
		return GTXT_Off;

	return gUltraLamps ? GTXT_Ultra : GTXT_On;
}

// [A]
// The text of the level of Real Time Lights, for the pause menu.
char *PCLightsText(void)
{
	return gLanguageStrings[PCLightsLevelText()];
}

// [A]
// The next level of Real Time Lights: Off, On, Ultra, Off (the PC's order).
void PCLightsChoose(void)
{
	if (gRealTimeLights)
	{
		if (gUltraLamps)
		{
			gRealTimeLights = 0;
			gUltraLamps = 0;
		}
		else
		{
			gUltraLamps = 1;
		}
	}
	else
	{
		gRealTimeLights = 1;
		gUltraLamps = 0;
	}
}

// [A]
// The GTXT_* of the value of switch i: On / Off, the level of Real Time Lights.
int PCDetailSwitchText(int i)
{
	if (pc_detail_switches[i] == &gRealTimeLights)
		return PCLightsLevelText();

	return pc_onoff_texts[*pc_detail_switches[i] != 0];
}

// [A]
// Switch i to its next value.
void PCDetailSwitchChoose(int i)
{
	if (pc_detail_switches[i] == &gRealTimeLights)
		PCLightsChoose();
	else
		*pc_detail_switches[i] = *pc_detail_switches[i] == 0;
}

// the menu items: the switches in two columns of 5 and a row of 2 under them, then these
#define DETAIL_HEADLIGHT	10
#define DETAIL_INTERPOLATE	11
#define DETAIL_MIRROR_DIST	PC_DETAIL_SWITCHES
#define DETAIL_VIEW_DIST	(PC_DETAIL_SWITCHES + 1)
#define DETAIL_ACCEPT		(PC_DETAIL_SWITCHES + 2)
#define DETAIL_ITEMS		(PC_DETAIL_SWITCHES + 3)

// the text items: the title, the name and the value of each switch, then one of each item after them
#define DETAIL_TEXT(item)	((item) < PC_DETAIL_SWITCHES ? 1 + (item) * 2 : 1 + PC_DETAIL_SWITCHES + (item))

static FE_TEXT detail_textitems[] =
{
	{  40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  40, 190, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 305, 190, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{  40, 212, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 305, 212, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{  40, 234, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 305, 234, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{  40, 256, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 305, 256, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{  40, 278, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 305, 278, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{ 335, 190, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 600, 190, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{ 335, 212, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 600, 212, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{ 335, 234, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 600, 234, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{ 335, 256, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 600, 256, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{ 335, 278, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 600, 278, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{  40, 300, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 305, 300, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{ 335, 300, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 600, 300, 2, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{  40, 325, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  40, 350, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 385, 2, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

static void detail__item_selfunc(int flag);
static void detail__item_unselfunc(int flag);
static int detail__switch_choosefunc(void);
static int detail__slider_choosefunc(void);
static int detail__accept_choosefunc(void);
static void detail__mirrordist_down(int flag);
static void detail__mirrordist_up(int flag);
static void detail__viewdist_down(int flag);
static void detail__viewdist_up(int flag);

// the menu items, then the left / right steps of the two sliders, as sound_menufunc
static FE_BUTTON detail_menufunc[DETAIL_ITEMS + 4] =
{
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 5, 5, DETAIL_ACCEPT, 1 },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 6, 6, 0, 2 },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 7, 7, 1, 3 },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 8, 8, 2, 4 },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 9, 9, 3, DETAIL_HEADLIGHT },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 0, 0, DETAIL_ACCEPT, 6 },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 1, 1, 5, 7 },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 2, 2, 6, 8 },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 3, 3, 7, 9 },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, 4, 4, 8, DETAIL_INTERPOLATE },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, DETAIL_INTERPOLATE, DETAIL_INTERPOLATE, 4, DETAIL_MIRROR_DIST },
	{ detail__item_selfunc, detail__item_unselfunc, detail__switch_choosefunc, DETAIL_HEADLIGHT, DETAIL_HEADLIGHT, 9, DETAIL_MIRROR_DIST },
	{ detail__item_selfunc, detail__item_unselfunc, detail__slider_choosefunc, DETAIL_ITEMS, DETAIL_ITEMS + 1, DETAIL_HEADLIGHT, DETAIL_VIEW_DIST },
	{ detail__item_selfunc, detail__item_unselfunc, detail__slider_choosefunc, DETAIL_ITEMS + 2, DETAIL_ITEMS + 3, DETAIL_MIRROR_DIST, DETAIL_ACCEPT },
	{ detail__item_selfunc, detail__item_unselfunc, detail__accept_choosefunc, DETAIL_ACCEPT, DETAIL_ACCEPT, DETAIL_VIEW_DIST, 0 },
	{ detail__mirrordist_down, 0, 0, 0, 0, 0, 0 },
	{ detail__mirrordist_up, 0, 0, 0, 0, 0, 0 },
	{ detail__viewdist_down, 0, 0, 0, 0, 0, 0 },
	{ detail__viewdist_up, 0, 0, 0, 0, 0, 0 },
};

static int detail_selection = 0;
static int detail_slider_delay = 0;

// the sliders: [0] mirror draw distance, [1] draw distance
static FE_QUAD detail_bar[2];
static FE_QUAD detail_knob[2];

// the values put back when the screen is left with triangle
static int detail_saved[PC_DETAIL_SWITCHES];
static float detail_saved_far_clip;
static float detail_saved_mirror_far_clip;
static int detail_saved_ultra_lamps;

// [A]
// The On / Off values and the knobs of the sliders.
static void SetPCDetailOptions(void)
{
	static const float slider_min[2] = { MIRROR_FAR_CLIP_MIN, FAR_CLIP_MIN };
	static const float slider_max[2] = { MIRROR_FAR_CLIP_MAX, FAR_CLIP_MAX };
	float value[2];
	TEXTURE_DETAILS info;
	FE_QUAD *bar;
	int offset;
	int y;
	int i;

	for (i = 0; i < PC_DETAIL_SWITCHES; i++)
		detail_textitems[DETAIL_TEXT(i) + 1].text = gLanguageStrings[PCDetailSwitchText(i)];

	value[0] = mirror_far_clip;
	value[1] = far_clip;

	for (i = 0; i < 2; i++)
	{
		bar = &detail_bar[i];
		y = detail_textitems[DETAIL_TEXT(DETAIL_MIRROR_DIST + i)].y;

		frontend__GetTextureDetails("SLIDEPSX", &info);
		FE_SetQuad(bar, 226, y, &info, D2_SEMITRANS);

		// the knob as UpdateVolumeSliders places it: the value's part of the bar width
		offset = (int)((value[i] - slider_min[i]) * (bar->v[1].u - bar->v[0].u) / (slider_max[i] - slider_min[i]));

		frontend__GetTextureDetails("BUTTPSX", &info);
		FE_SetQuad(&detail_knob[i], 227 + offset, y, &info, D2_SEMITRANS);
	}
}

// [A]
// One slider step while left / right is held, every PC_SLIDER_REPEAT frames.
static void DetailSliderStep(float *value, float min, float max, int dir)
{
	if (detail_slider_delay > 0)
	{
		detail_slider_delay--;
		return;
	}

	detail_slider_delay = PC_SLIDER_REPEAT;

	StepPCDistance(value, min, max, dir);
	SetPCDetailOptions();
}

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupPCDetail(void)
{
	detail_textitems[0].text = gLanguageStrings[GTXT_DetailTitle];
	detail_textitems[1].text = gLanguageStrings[GTXT_Shadows];
	detail_textitems[3].text = gLanguageStrings[GTXT_Smoke];
	detail_textitems[5].text = gLanguageStrings[GTXT_Debris];
	detail_textitems[7].text = gLanguageStrings[GTXT_LensFlare];
	detail_textitems[9].text = gLanguageStrings[GTXT_RearViewMirror];
	detail_textitems[11].text = gLanguageStrings[GTXT_ShinyCars];
	detail_textitems[13].text = gLanguageStrings[GTXT_TireTracks];
	detail_textitems[15].text = gLanguageStrings[GTXT_RealTimeLights];
	detail_textitems[17].text = gLanguageStrings[GTXT_OverlayMap];
	detail_textitems[19].text = gLanguageStrings[GTXT_TextureFiltering];
	detail_textitems[21].text = gLanguageStrings[GTXT_PlayerHeadlight];
	detail_textitems[23].text = gLanguageStrings[GTXT_FrameInterpolation];
	detail_textitems[DETAIL_TEXT(DETAIL_MIRROR_DIST)].text = gLanguageStrings[GTXT_MirrorViewingDistance];
	detail_textitems[DETAIL_TEXT(DETAIL_VIEW_DIST)].text = gLanguageStrings[GTXT_ViewingDistance];
	detail_textitems[DETAIL_TEXT(DETAIL_ACCEPT)].text = gLanguageStrings[GTXT_AcceptChanges];
}

// [A]
// NOTE: [A] psx-pc: the Detail screen in place of the PSX Center Screen (options__centerscreen_choosefunc).
int SelectPCDetail(void)
{
	int result;
	int i;

	for (i = 0; i < PC_DETAIL_SWITCHES; i++)
		detail_saved[i] = *pc_detail_switches[i];

	detail_saved_far_clip = far_clip;
	detail_saved_mirror_far_clip = mirror_far_clip;
	detail_saved_ultra_lamps = gUltraLamps;

	SetPCDetailOptions();
	detail_selection = 0;
	detail_slider_delay = 0;
	FESetMenu(detail_menufunc, DETAIL_ITEMS, 0);
	SetupPCDetail();
	FEOpenCloseScreen(0, detail_textitems, 1);

	for (;;)
	{
		ReadInput();

		if ((padd & 0xa000) == 0)
			detail_slider_delay = 0;

		result = HandleMenu(detail_menufunc, &detail_selection);

		if (result != 0)
			break;

		DrawFrontend();

		for (i = 0; i < 2; i++)
		{
			FE_AddQuad(5, &detail_bar[i]);
			FE_AddQuad(4, &detail_knob[i]);
		}

		DrawMenu(detail_textitems);
		EndFrame();
	}

	FEOpenCloseScreen(0, detail_textitems, 0);
	on_slider = 0;

	if (result == -1)
	{
		for (i = 0; i < PC_DETAIL_SWITCHES; i++)
			*pc_detail_switches[i] = detail_saved[i];

		far_clip = detail_saved_far_clip;
		mirror_far_clip = detail_saved_mirror_far_clip;
		gUltraLamps = detail_saved_ultra_lamps;
	}
	else
	{
		SaveConfig();
	}

	return 0;
}

// [A]
// The items share their handlers: detail_selection is the new item here.
static void detail__item_selfunc(int flag)
{
	int text;

	text = DETAIL_TEXT(detail_selection);
	detail_textitems[text].font = 3;

	if (detail_selection < PC_DETAIL_SWITCHES)
		detail_textitems[text + 1].font = 3;

	on_slider = detail_selection == DETAIL_MIRROR_DIST || detail_selection == DETAIL_VIEW_DIST;
}

// [A]
// Every item is unselected (HandleMenu and FESetMenu select the new one after it).
static void detail__item_unselfunc(int flag)
{
	FE_TEXT *item;

	for (item = detail_textitems + 1; item->text != NULL; item++)
		item->font = 2;

	on_slider = 0;
}

// [A]
static int detail__switch_choosefunc(void)
{
	PCDetailSwitchChoose(detail_selection);
	SetPCDetailOptions();
	return 0;
}

// [A]
static int detail__slider_choosefunc(void)
{
	return 0;
}

// [A]
static int detail__accept_choosefunc(void)
{
	return 1;
}

// [A]
static void detail__mirrordist_down(int flag)
{
	DetailSliderStep(&mirror_far_clip, MIRROR_FAR_CLIP_MIN, MIRROR_FAR_CLIP_MAX, -1);
}

// [A]
static void detail__mirrordist_up(int flag)
{
	DetailSliderStep(&mirror_far_clip, MIRROR_FAR_CLIP_MIN, MIRROR_FAR_CLIP_MAX, 1);
}

// [A]
static void detail__viewdist_down(int flag)
{
	DetailSliderStep(&far_clip, FAR_CLIP_MIN, FAR_CLIP_MAX, -1);
}

// [A]
static void detail__viewdist_up(int flag)
{
	DetailSliderStep(&far_clip, FAR_CLIP_MIN, FAR_CLIP_MAX, 1);
}

//------------------------------------------------------------------------------------------
// Controls: the device, then its binds

static FE_TEXT controls_textitems[4] =
{
	{  40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 200, 200, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 200, 240, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

static void controls__keyboard_selfunc(int flag);
static void controls__keyboard_unselfunc(int flag);
static int controls__keyboard_choosefunc(void);
static void controls__pad_selfunc(int flag);
static void controls__pad_unselfunc(int flag);
static int controls__pad_choosefunc(void);

static FE_BUTTON controls_menufunc[2] =
{
	{ controls__keyboard_selfunc, controls__keyboard_unselfunc, controls__keyboard_choosefunc, 0, 0, 1, 1 },
	{ controls__pad_selfunc, controls__pad_unselfunc, controls__pad_choosefunc, 1, 1, 0, 0 },
};

static int controls_selection = 0;

// the game actions and their binds (input.h PSX_*, INPUT_LOOK_BEHIND), in the order of the screen
#define PC_ACTIONS		13

typedef struct PC_ACTION
{
	int name;		// GTXT_*
	int button;
} PC_ACTION;

static PC_ACTION pc_actions[PC_ACTIONS] =
{
	{ GTXT_Accelerate, PSX_CROSS },
	{ GTXT_Brake, PSX_SQUARE },
	{ GTXT_SteerLeft, PSX_LEFT },
	{ GTXT_SteerRight, PSX_RIGHT },
	{ GTXT_FastSteer, PSX_L1 },
	{ GTXT_Handbrake, PSX_TRIANGLE },
	{ GTXT_Burnout, PSX_CIRCLE },
	{ GTXT_Horn, PSX_R1 },
	{ GTXT_LookLeft, PSX_L2 },
	{ GTXT_LookRight, PSX_R2 },
	{ GTXT_LookBehind, INPUT_LOOK_BEHIND },
	{ GTXT_ChangeView, PSX_SELECT },
	{ GTXT_Pause, PSX_START },
};

// two columns of PC_ROWS actions (the PC keymap screen; the second may be shorter), Reset and Accept
// under them
#define PC_ROWS			((PC_ACTIONS + 1) / 2)
#define BINDS_TOP		190
#define BINDS_STEP		22
#define BINDS_RESET		(PC_ACTIONS * 2 + 1)	// the text items after the title and the actions
#define BINDS_ACCEPT	(PC_ACTIONS * 2 + 2)

// title, an action label and its bind per action, Reset, Accept, terminator (filled by SelectPCBinds)
static FE_TEXT binds_textitems[PC_ACTIONS * 2 + 4];
static FE_BUTTON binds_menufunc[PC_ACTIONS + 2];
static char binds_values[PC_ACTIONS][32];
static int binds_selection = 0;
static int binds_device = 0;		// 0 the keyboard, 1 the game controller

// the binds put back when the screen is left with triangle
static int binds_saved[INPUT_BINDS];

// [A]
// The name of a game controller bind on the screen.
static const char *PadBindLabel(int bind)
{
	switch (bind)
	{
		case INPUT_BIND_TRIGGER_LEFT:				return "LT";
		case INPUT_BIND_TRIGGER_RIGHT:				return "RT";
		case SDL_CONTROLLER_BUTTON_A:				return "A";
		case SDL_CONTROLLER_BUTTON_B:				return "B";
		case SDL_CONTROLLER_BUTTON_X:				return "X";
		case SDL_CONTROLLER_BUTTON_Y:				return "Y";
		case SDL_CONTROLLER_BUTTON_BACK:			return gLanguageStrings[GTXT_Back];
		case SDL_CONTROLLER_BUTTON_GUIDE:			return gLanguageStrings[GTXT_Guide];
		case SDL_CONTROLLER_BUTTON_START:			return gLanguageStrings[GTXT_Start];
		case SDL_CONTROLLER_BUTTON_LEFTSTICK:		return gLanguageStrings[GTXT_LeftStick];
		case SDL_CONTROLLER_BUTTON_RIGHTSTICK:		return gLanguageStrings[GTXT_RightStick];
		case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:	return "LB";
		case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:	return "RB";
		case SDL_CONTROLLER_BUTTON_DPAD_UP:			return gLanguageStrings[GTXT_DPadUp];
		case SDL_CONTROLLER_BUTTON_DPAD_DOWN:		return gLanguageStrings[GTXT_DPadDown];
		case SDL_CONTROLLER_BUTTON_DPAD_LEFT:		return gLanguageStrings[GTXT_DPadLeft];
		case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:		return gLanguageStrings[GTXT_DPadRight];
		default:
			break;
	}

	return bind < 0 ? "-" : Input_PadBindName(bind);
}

// [A]
// The name of the bind of a button (PSX_*, INPUT_LOOK_BEHIND) on the screen.
const char *PCBindLabel(int device, int button)
{
	const char *name;

	if (device != 0)
		return PadBindLabel(Input_GetPadBind(button));

	name = Input_KeyName(Input_GetKeyBind(button));

	return name[0] ? name : "-";
}

// [A]
// The bind texts of the actions.
static void SetPCBindOptions(void)
{
	int i;

	for (i = 0; i < PC_ACTIONS; i++)
	{
		snprintf(binds_values[i], sizeof(binds_values[i]), "%s", PCBindLabel(binds_device, pc_actions[i].button));
		binds_textitems[2 + i * 2].text = binds_values[i];
	}
}

// [A]
// Draws the binds screen for one frame.
static void DrawBindsFrame(void)
{
	DrawFrontend();
	DrawMenu(binds_textitems);
	EndFrame();
}

// [A]
// Takes the next key (or game controller button) as the bind of button: first everything held is
// let go (the button that chose it), then the first one pressed is the bind; Escape keeps the old
// one. draw shows a frame of the screen.
void WaitPCBind(int device, int button, void (*draw)(void))
{
	int key;
	int pad;
	int released;

	released = 0;

	for (;;)
	{
		ReadInput();

		key = Input_KeyDown();
		pad = Input_PadBindDown();

		if (!released)
		{
			released = key == 0 && pad == INPUT_BIND_NONE;
		}
		else if (key == SDL_SCANCODE_ESCAPE)
		{
			break;
		}
		else if (device == 0 && key != 0)
		{
			Input_SetKeyBind(button, key);
			break;
		}
		else if (device != 0 && pad != INPUT_BIND_NONE)
		{
			Input_SetPadBind(button, pad);
			break;
		}

		draw();
	}
}

// [A]
// Waits for the new bind to be let go, so the menu does not take it.
void WaitPCBindReleased(void (*draw)(void))
{
	do
	{
		draw();
		ReadInput();
	} while (Input_KeyDown() != 0 || Input_PadBindDown() != INPUT_BIND_NONE);
}

// [A]
static int binds__action_choosefunc(void)
{
	snprintf(binds_values[binds_selection], sizeof(binds_values[binds_selection]), "%s",
		binds_device == 0 ? gLanguageStrings[GTXT_PressAKey] : gLanguageStrings[GTXT_PressAButton]);
	WaitPCBind(binds_device, pc_actions[binds_selection].button, DrawBindsFrame);

	SetPCBindOptions();
	WaitPCBindReleased(DrawBindsFrame);

	return 0;
}

// [A]
static void binds__item_selfunc(int flag)
{
	binds_textitems[1 + binds_selection * 2].font = 3;
	binds_textitems[2 + binds_selection * 2].font = 3;
}

// [A]
// The actions share their handlers: every action is unselected (HandleMenu and FESetMenu select
// the new one after it).
static void binds__item_unselfunc(int flag)
{
	int i;

	for (i = 0; i < PC_ACTIONS; i++)
	{
		binds_textitems[1 + i * 2].font = 2;
		binds_textitems[2 + i * 2].font = 2;
	}
}

// [A]
static void binds__reset_selfunc(int flag)
{
	binds_textitems[BINDS_RESET].font = 3;
}

// [A]
static void binds__reset_unselfunc(int flag)
{
	binds_textitems[BINDS_RESET].font = 2;
}

// [A]
static int binds__reset_choosefunc(void)
{
	if (binds_device == 0)
		Input_ResetKeyBinds();
	else
		Input_ResetPadBinds();

	SetPCBindOptions();
	return 0;
}

// [A]
static void binds__accept_selfunc(int flag)
{
	binds_textitems[BINDS_ACCEPT].font = 3;
}

// [A]
static void binds__accept_unselfunc(int flag)
{
	binds_textitems[BINDS_ACCEPT].font = 2;
}

// [A]
static int binds__accept_choosefunc(void)
{
	return 1;
}

// [A]
// The binds screen of a device (0 the keyboard, 1 the game controller).
static int SelectPCBinds(int device)
{
	static const RGB white = { 255, 255, 255 };
	FE_TEXT *item;
	FE_BUTTON *button;
	int result;
	int count;
	int i;

	binds_device = device;

	// the tables: the actions in two columns (label, bind right aligned), Reset and Accept under them
	item = binds_textitems;
	memset(binds_textitems, 0, sizeof(binds_textitems));

	item->x = 40;
	item->y = 150;
	item->text = device == 0 ? gLanguageStrings[GTXT_KeyboardTitle] : gLanguageStrings[GTXT_GameControllerTitle];
	item++;

	for (i = 0; i < PC_ACTIONS; i++)
	{
		item->x = (short)(i < PC_ROWS ? 40 : 335);
		item->y = (short)(BINDS_TOP + (i % PC_ROWS) * BINDS_STEP);
		item->text = gLanguageStrings[pc_actions[i].name];
		item++;

		item->x = (short)(i < PC_ROWS ? 305 : 600);
		item->y = (short)(BINDS_TOP + (i % PC_ROWS) * BINDS_STEP);
		item->justify = 1;
		item->text = binds_values[i];
		item++;
	}

	item->x = 320;
	item->y = (short)(BINDS_TOP + PC_ROWS * BINDS_STEP + 15);
	item->justify = 2;
	item->text = gLanguageStrings[GTXT_ResetToDefaultsMenu];
	item++;

	item->x = 320;
	item->y = (short)(BINDS_TOP + PC_ROWS * BINDS_STEP + 40);
	item->justify = 2;
	item->text = gLanguageStrings[GTXT_AcceptChanges];
	item++;

	item->x = -1;
	item->y = -1;
	item->text = NULL;

	for (item = binds_textitems; item < binds_textitems + PC_ACTIONS * 2 + 4; item++)
		item->color = white;

	count = PC_ACTIONS + 2;

	for (i = 0; i < count; i++)
	{
		button = &binds_menufunc[i];

		if (i < PC_ACTIONS)
		{
			button->selfunc = binds__item_selfunc;
			button->unselfunc = binds__item_unselfunc;
			button->choosefunc = binds__action_choosefunc;
		}
		else if (i == PC_ACTIONS)
		{
			button->selfunc = binds__reset_selfunc;
			button->unselfunc = binds__reset_unselfunc;
			button->choosefunc = binds__reset_choosefunc;
		}
		else
		{
			button->selfunc = binds__accept_selfunc;
			button->unselfunc = binds__accept_unselfunc;
			button->choosefunc = binds__accept_choosefunc;
		}

		if (i < PC_ACTIONS)
		{
			// left / right to the other column, up / down in the column, then Reset / Accept
			button->l = (unsigned char)(i < PC_ROWS ? MIN(i + PC_ROWS, PC_ACTIONS - 1) : i - PC_ROWS);
			button->r = button->l;
			button->u = (unsigned char)(i % PC_ROWS == 0 ? PC_ACTIONS + 1 : i - 1);
			button->d = (unsigned char)(i == PC_ROWS - 1 || i == PC_ACTIONS - 1 ? PC_ACTIONS : i + 1);
		}
		else
		{
			button->l = (unsigned char)i;
			button->r = (unsigned char)i;
			button->u = (unsigned char)(i == PC_ACTIONS ? PC_ROWS - 1 : PC_ACTIONS);
			button->d = (unsigned char)(i == PC_ACTIONS ? PC_ACTIONS + 1 : 0);
		}
	}

	for (i = 0; i < INPUT_BINDS; i++)
		binds_saved[i] = device == 0 ? Input_GetKeyBind(i) : Input_GetPadBind(i);

	SetPCBindOptions();
	binds_selection = 0;
	FESetMenu(binds_menufunc, count, 0);
	FEOpenCloseScreen(0, binds_textitems, 1);

	for (;;)
	{
		ReadInput();
		result = HandleMenu(binds_menufunc, &binds_selection);

		if (result != 0)
			break;

		DrawBindsFrame();
	}

	FEOpenCloseScreen(0, binds_textitems, 0);

	if (result == -1)
	{
		// each saved bind is its button's only one, so setting them in turn takes nothing from the others
		for (i = 0; i < INPUT_BINDS; i++)
		{
			if (device == 0)
				Input_SetKeyBind(i, binds_saved[i]);
			else
				Input_SetPadBind(i, binds_saved[i]);
		}
	}
	else
	{
		SaveConfig();
	}

	return 0;
}

// [A]
static void controls__keyboard_selfunc(int flag)
{
	controls_textitems[1].font = 1;
}

// [A]
static void controls__keyboard_unselfunc(int flag)
{
	controls_textitems[1].font = 0;
}

// [A]
static int controls__keyboard_choosefunc(void)
{
	FEOpenCloseScreen(0, controls_textitems, 0);
	SelectPCBinds(0);
	FEOpenCloseScreen(0, controls_textitems, 1);
	return 0;
}

// [A]
static void controls__pad_selfunc(int flag)
{
	controls_textitems[2].font = 1;
}

// [A]
static void controls__pad_unselfunc(int flag)
{
	controls_textitems[2].font = 0;
}

// [A]
static int controls__pad_choosefunc(void)
{
	FEOpenCloseScreen(0, controls_textitems, 0);
	SelectPCBinds(1);
	FEOpenCloseScreen(0, controls_textitems, 1);
	return 0;
}

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupPCControls(void)
{
	controls_textitems[0].text = gLanguageStrings[GTXT_ControlsTitle];
	controls_textitems[1].text = gLanguageStrings[GTXT_Keyboard];
	controls_textitems[2].text = gLanguageStrings[GTXT_GameController];
}

// [A]
// NOTE: [A] psx-pc: the Controls screen in place of the PSX View Controls (options__control_choosefunc).
int SelectPCControls(void)
{
	int result;

	controls_selection = 0;
	FESetMenu(controls_menufunc, 2, 0);
	SetupPCControls();
	FEOpenCloseScreen(0, controls_textitems, 1);

	for (;;)
	{
		ReadInput();
		result = HandleMenu(controls_menufunc, &controls_selection);

		if (result != 0)
			break;

		DrawFrontend();
		DrawMenu(controls_textitems);
		EndFrame();
	}

	FEOpenCloseScreen(0, controls_textitems, 0);
	return 0;
}
