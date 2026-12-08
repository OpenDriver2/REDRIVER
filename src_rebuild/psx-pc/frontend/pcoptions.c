// [A]
/* pcoptions.c - [A] psx-pc: the PC settings of the Options menu
 *
 * Not an original file. The PSX Options menu had "View Controls" (the pad picture) and "Center
 * Screen" (the TV picture offset); psx-pc shows the picture of its own window, so those two items
 * are the PC settings here instead:
 * - Detail: the settings of the PC engine that psx-pc has (config.ini [render]): rear view mirror,
 *   real time lights, texture filtering, draw distance and mirror draw distance;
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

static char pc_empty_text[4] = "";
static char *pc_onoff_texts[2] = { "Off", "On" };

#define PC_SLIDER_REPEAT	6		// frames between the slider steps while left / right is held

//------------------------------------------------------------------------------------------
// Detail

// title, the On / Off pairs, the slider labels, Accept, terminator
static FE_TEXT detail_textitems[11] =
{
	{  40, 150, 0, 0, 0, 0, "Detail:", { 255, 255, 255, 255 } },
	{  60, 200, 0, 0, 0, 0, "Rear View Mirror", { 255, 255, 255, 255 } },
	{ 580, 200, 0, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{  60, 225, 0, 0, 0, 0, "Real Time Lights", { 255, 255, 255, 255 } },
	{ 580, 225, 0, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{  60, 250, 0, 0, 0, 0, "Texture Filtering", { 255, 255, 255, 255 } },
	{ 580, 250, 0, 1, 0, 0, pc_empty_text, { 255, 255, 255, 255 } },
	{  60, 275, 0, 0, 0, 0, "Draw Distance", { 255, 255, 255, 255 } },
	{  60, 300, 0, 0, 0, 0, "Mirror Distance", { 255, 255, 255, 255 } },
	{ 320, 345, 2, 2, 0, 0, "Accept Changes", { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

static void detail__mirror_selfunc(int flag);
static void detail__mirror_unselfunc(int flag);
static int detail__mirror_choosefunc(void);
static void detail__lights_selfunc(int flag);
static void detail__lights_unselfunc(int flag);
static int detail__lights_choosefunc(void);
static void detail__filter_selfunc(int flag);
static void detail__filter_unselfunc(int flag);
static int detail__filter_choosefunc(void);
static void detail__drawdist_selfunc(int flag);
static void detail__drawdist_unselfunc(int flag);
static void detail__mirrordist_selfunc(int flag);
static void detail__mirrordist_unselfunc(int flag);
static int detail__slider_choosefunc(void);
static void detail__accept_selfunc(int flag);
static void detail__accept_unselfunc(int flag);
static int detail__accept_choosefunc(void);
static void detail__drawdist_down(int flag);
static void detail__drawdist_up(int flag);
static void detail__mirrordist_down(int flag);
static void detail__mirrordist_up(int flag);

// 6 menu items, then the left / right steps of the two sliders (indices 6-9), as sound_menufunc
static FE_BUTTON detail_menufunc[10] =
{
	{ detail__mirror_selfunc, detail__mirror_unselfunc, detail__mirror_choosefunc, 0, 0, 5, 1 },
	{ detail__lights_selfunc, detail__lights_unselfunc, detail__lights_choosefunc, 1, 1, 0, 2 },
	{ detail__filter_selfunc, detail__filter_unselfunc, detail__filter_choosefunc, 2, 2, 1, 3 },
	{ detail__drawdist_selfunc, detail__drawdist_unselfunc, detail__slider_choosefunc, 6, 7, 2, 4 },
	{ detail__mirrordist_selfunc, detail__mirrordist_unselfunc, detail__slider_choosefunc, 8, 9, 3, 5 },
	{ detail__accept_selfunc, detail__accept_unselfunc, detail__accept_choosefunc, 5, 5, 4, 0 },
	{ detail__drawdist_down, 0, 0, 0, 0, 0, 0 },
	{ detail__drawdist_up, 0, 0, 0, 0, 0, 0 },
	{ detail__mirrordist_down, 0, 0, 0, 0, 0, 0 },
	{ detail__mirrordist_up, 0, 0, 0, 0, 0, 0 },
};

static int detail_selection = 0;
static int detail_slider_delay = 0;

// the sliders: [0] draw distance, [1] mirror draw distance
static FE_QUAD detail_bar[2];
static FE_QUAD detail_knob[2];

// the values put back when the screen is left with triangle
static int detail_saved_mirror;
static int detail_saved_lights;
static int detail_saved_filter;
static float detail_saved_far_clip;
static float detail_saved_mirror_far_clip;

// [A]
// The On / Off values and the knobs of the sliders.
static void SetPCDetailOptions(void)
{
	static const float slider_min[2] = { FAR_CLIP_MIN, MIRROR_FAR_CLIP_MIN };
	static const float slider_max[2] = { FAR_CLIP_MAX, MIRROR_FAR_CLIP_MAX };
	float value[2];
	TEXTURE_DETAILS info;
	FE_QUAD *bar;
	int offset;
	int i;

	detail_textitems[2].text = pc_onoff_texts[gDoRearViewMirror != 0];
	detail_textitems[4].text = pc_onoff_texts[gRealTimeLights != 0];
	detail_textitems[6].text = pc_onoff_texts[gBilinearFiltering != 0];

	value[0] = far_clip;
	value[1] = mirror_far_clip;

	for (i = 0; i < 2; i++)
	{
		bar = &detail_bar[i];

		frontend__GetTextureDetails("SLIDEPSX", &info);
		FE_SetQuad(bar, 226, detail_textitems[7 + i].y, &info, D2_SEMITRANS);

		// the knob as UpdateVolumeSliders places it: the value's part of the bar width
		offset = (int)((value[i] - slider_min[i]) * (bar->v[1].u - bar->v[0].u) / (slider_max[i] - slider_min[i]));

		frontend__GetTextureDetails("BUTTPSX", &info);
		FE_SetQuad(&detail_knob[i], 227 + offset, detail_textitems[7 + i].y, &info, D2_SEMITRANS);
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

	*value += dir * FAR_CLIP_STEP;

	if (*value < min)
		*value = min;
	if (*value > max)
		*value = max;

	SetPCDetailOptions();
}

// [A]
// NOTE: [A] psx-pc: the Detail screen in place of the PSX Center Screen (options__centerscreen_choosefunc).
int SelectPCDetail(void)
{
	int result;
	int i;

	detail_saved_mirror = gDoRearViewMirror;
	detail_saved_lights = gRealTimeLights;
	detail_saved_filter = gBilinearFiltering;
	detail_saved_far_clip = far_clip;
	detail_saved_mirror_far_clip = mirror_far_clip;

	SetPCDetailOptions();
	detail_selection = 0;
	detail_slider_delay = 0;
	FESetMenu(detail_menufunc, 6, 0);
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
		gDoRearViewMirror = detail_saved_mirror;
		gRealTimeLights = detail_saved_lights;
		gBilinearFiltering = detail_saved_filter;
		far_clip = detail_saved_far_clip;
		mirror_far_clip = detail_saved_mirror_far_clip;
	}
	else
	{
		SaveConfig();
	}

	return 0;
}

// [A]
static void DetailItemFont(int item, int font)
{
	detail_textitems[item].font = (unsigned char)font;
	detail_textitems[item + 1].font = (unsigned char)font;
}

// [A]
static void detail__mirror_selfunc(int flag)
{
	DetailItemFont(1, 3);
}

// [A]
static void detail__mirror_unselfunc(int flag)
{
	DetailItemFont(1, 2);
}

// [A]
static int detail__mirror_choosefunc(void)
{
	gDoRearViewMirror = !gDoRearViewMirror;
	SetPCDetailOptions();
	return 0;
}

// [A]
static void detail__lights_selfunc(int flag)
{
	DetailItemFont(3, 3);
}

// [A]
static void detail__lights_unselfunc(int flag)
{
	DetailItemFont(3, 2);
}

// [A]
static int detail__lights_choosefunc(void)
{
	gRealTimeLights = !gRealTimeLights;
	SetPCDetailOptions();
	return 0;
}

// [A]
static void detail__filter_selfunc(int flag)
{
	DetailItemFont(5, 3);
}

// [A]
static void detail__filter_unselfunc(int flag)
{
	DetailItemFont(5, 2);
}

// [A]
static int detail__filter_choosefunc(void)
{
	gBilinearFiltering = !gBilinearFiltering;
	SetPCDetailOptions();
	return 0;
}

// [A]
static void detail__drawdist_selfunc(int flag)
{
	detail_textitems[7].font = 3;
	on_slider = 1;
}

// [A]
static void detail__drawdist_unselfunc(int flag)
{
	detail_textitems[7].font = 2;
	on_slider = 0;
}

// [A]
static void detail__mirrordist_selfunc(int flag)
{
	detail_textitems[8].font = 3;
	on_slider = 1;
}

// [A]
static void detail__mirrordist_unselfunc(int flag)
{
	detail_textitems[8].font = 2;
	on_slider = 0;
}

// [A]
static int detail__slider_choosefunc(void)
{
	return 0;
}

// [A]
static void detail__accept_selfunc(int flag)
{
	detail_textitems[9].font = 3;
}

// [A]
static void detail__accept_unselfunc(int flag)
{
	detail_textitems[9].font = 2;
}

// [A]
static int detail__accept_choosefunc(void)
{
	return 1;
}

// [A]
static void detail__drawdist_down(int flag)
{
	DetailSliderStep(&far_clip, FAR_CLIP_MIN, FAR_CLIP_MAX, -1);
}

// [A]
static void detail__drawdist_up(int flag)
{
	DetailSliderStep(&far_clip, FAR_CLIP_MIN, FAR_CLIP_MAX, 1);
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

//------------------------------------------------------------------------------------------
// Controls: the device, then its binds

static FE_TEXT controls_textitems[4] =
{
	{  40, 150, 0, 0, 0, 0, "Controls:", { 255, 255, 255, 255 } },
	{ 200, 200, 0, 0, 0, 0, "Keyboard", { 255, 255, 255, 255 } },
	{ 200, 240, 0, 0, 0, 0, "Game Controller", { 255, 255, 255, 255 } },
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
	char *name;
	int button;
} PC_ACTION;

static PC_ACTION pc_actions[PC_ACTIONS] =
{
	{ "Accelerate", PSX_CROSS },
	{ "Brake", PSX_SQUARE },
	{ "Steer Left", PSX_LEFT },
	{ "Steer Right", PSX_RIGHT },
	{ "Fast Steer", PSX_L1 },
	{ "Handbrake", PSX_TRIANGLE },
	{ "Burnout", PSX_CIRCLE },
	{ "Horn", PSX_R1 },
	{ "Look Left", PSX_L2 },
	{ "Look Right", PSX_R2 },
	{ "Look Behind", INPUT_LOOK_BEHIND },
	{ "Change View", PSX_SELECT },
	{ "Pause", PSX_START },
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
		case SDL_CONTROLLER_BUTTON_BACK:			return "Back";
		case SDL_CONTROLLER_BUTTON_GUIDE:			return "Guide";
		case SDL_CONTROLLER_BUTTON_START:			return "Start";
		case SDL_CONTROLLER_BUTTON_LEFTSTICK:		return "Left Stick";
		case SDL_CONTROLLER_BUTTON_RIGHTSTICK:		return "Right Stick";
		case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:	return "LB";
		case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:	return "RB";
		case SDL_CONTROLLER_BUTTON_DPAD_UP:			return "D-Pad Up";
		case SDL_CONTROLLER_BUTTON_DPAD_DOWN:		return "D-Pad Down";
		case SDL_CONTROLLER_BUTTON_DPAD_LEFT:		return "D-Pad Left";
		case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:		return "D-Pad Right";
		default:
			break;
	}

	return bind < 0 ? "-" : Input_PadBindName(bind);
}

// [A]
// The bind texts of the actions.
static void SetPCBindOptions(void)
{
	const char *name;
	int i;

	for (i = 0; i < PC_ACTIONS; i++)
	{
		if (binds_device == 0)
		{
			name = Input_KeyName(Input_GetKeyBind(pc_actions[i].button));

			if (!name[0])
				name = "-";
		}
		else
		{
			name = PadBindLabel(Input_GetPadBind(pc_actions[i].button));
		}

		snprintf(binds_values[i], sizeof(binds_values[i]), "%s", name);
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
// Takes the next key (or game controller button) for the chosen action: first everything held is
// let go (the button that chose it), then the first one pressed is the bind; Escape keeps the old
// one. Waits for the new one to be let go, so the menu does not take it.
static int binds__action_choosefunc(void)
{
	PC_ACTION *action;
	int key;
	int pad;
	int released;

	action = &pc_actions[binds_selection];

	snprintf(binds_values[binds_selection], sizeof(binds_values[binds_selection]), "%s",
		binds_device == 0 ? "Press a key" : "Press a button");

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
		else if (binds_device == 0 && key != 0)
		{
			Input_SetKeyBind(action->button, key);
			break;
		}
		else if (binds_device != 0 && pad != INPUT_BIND_NONE)
		{
			Input_SetPadBind(action->button, pad);
			break;
		}

		DrawBindsFrame();
	}

	SetPCBindOptions();

	do
	{
		DrawBindsFrame();
		ReadInput();
	} while (Input_KeyDown() != 0 || Input_PadBindDown() != INPUT_BIND_NONE);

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
	item->text = device == 0 ? "Keyboard:" : "Game Controller:";
	item++;

	for (i = 0; i < PC_ACTIONS; i++)
	{
		item->x = (short)(i < PC_ROWS ? 40 : 335);
		item->y = (short)(BINDS_TOP + (i % PC_ROWS) * BINDS_STEP);
		item->text = pc_actions[i].name;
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
	item->text = "Reset to Defaults";
	item++;

	item->x = 320;
	item->y = (short)(BINDS_TOP + PC_ROWS * BINDS_STEP + 40);
	item->justify = 2;
	item->text = "Accept Changes";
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
// NOTE: [A] psx-pc: the Controls screen in place of the PSX View Controls (options__control_choosefunc).
int SelectPCControls(void)
{
	int result;

	controls_selection = 0;
	FESetMenu(controls_menufunc, 2, 0);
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
