/*
 * input.c - the keyboard and the game controller as the PSX pad
 *
 * [A] psx-pc: no such file in the original. The PSX reads the pad through libpad into a PADRAW
 * buffer; here SDL fills the same PADRAW for MapPad (game/pad.c). The default bindings are those
 * of the psx-port config.ini (REDRIVER2 / PsyCross style): one set in the game, another in the
 * menus. There is no config for them yet.
 *
 * The keyboard state comes from the event pump (HandleWinMessages), which runs once a frame.
 */

#include <SDL.h>

#include "driver.h"
#include "input.h"

// the PSX pad buttons, active high, in the order of the mapped word (game/pad.h MPAD_*)
enum
{
	PSX_L2, PSX_R2, PSX_L1, PSX_R1, PSX_TRIANGLE, PSX_CIRCLE, PSX_CROSS, PSX_SQUARE,
	PSX_SELECT, PSX_L3, PSX_R3, PSX_START, PSX_UP, PSX_RIGHT, PSX_DOWN, PSX_LEFT,
	PSX_BUTTONS
};

// keys of each button, up to two; 0 is no key
typedef struct
{
	SDL_Scancode keys[PSX_BUTTONS][2];
} KEY_MAPPING;

// the psx-port config.ini [kbcontrols_game]
static const KEY_MAPPING gameKeys =
{
	{
		{ SDL_SCANCODE_A },			// L2
		{ SDL_SCANCODE_D },			// R2
		{ SDL_SCANCODE_RCTRL },		// L1
		{ SDL_SCANCODE_H },			// R1
		{ SDL_SCANCODE_SPACE },		// triangle
		{ SDL_SCANCODE_RSHIFT },		// circle
		{ SDL_SCANCODE_UP },			// cross
		{ SDL_SCANCODE_DOWN },		// square
		{ SDL_SCANCODE_C },			// select
		{ SDL_SCANCODE_S },			// L3
		{ SDL_SCANCODE_RETURN },		// R3
		{ SDL_SCANCODE_ESCAPE },		// start
		{ 0 },						// up
		{ SDL_SCANCODE_RIGHT },		// right
		{ 0 },						// down
		{ SDL_SCANCODE_LEFT },		// left
	}
};

// the psx-port config.ini [kbcontrols_menu]
static const KEY_MAPPING menuKeys =
{
	{
		{ 0 },						// L2
		{ 0 },						// R2
		{ 0 },						// L1
		{ 0 },						// R1
		{ SDL_SCANCODE_ESCAPE },		// triangle
		{ SDL_SCANCODE_RSHIFT },		// circle
		{ SDL_SCANCODE_RETURN, SDL_SCANCODE_KP_ENTER },	// cross
		{ SDL_SCANCODE_Q },			// square
		{ SDL_SCANCODE_H },			// select
		{ 0 },						// L3
		{ 0 },						// R3
		{ SDL_SCANCODE_ESCAPE },		// start
		{ SDL_SCANCODE_UP },			// up
		{ SDL_SCANCODE_RIGHT },		// right
		{ SDL_SCANCODE_DOWN },		// down
		{ SDL_SCANCODE_LEFT },		// left
	}
};

// the game controller buttons, the same in the game and the menus (config.ini [controls_game]);
// L2 and R2 are the triggers
static const SDL_GameControllerButton padButtons[PSX_BUTTONS] =
{
	SDL_CONTROLLER_BUTTON_INVALID,			// L2
	SDL_CONTROLLER_BUTTON_INVALID,			// R2
	SDL_CONTROLLER_BUTTON_LEFTSHOULDER,		// L1
	SDL_CONTROLLER_BUTTON_RIGHTSHOULDER,	// R1
	SDL_CONTROLLER_BUTTON_Y,				// triangle
	SDL_CONTROLLER_BUTTON_B,				// circle
	SDL_CONTROLLER_BUTTON_A,				// cross
	SDL_CONTROLLER_BUTTON_X,				// square
	SDL_CONTROLLER_BUTTON_BACK,				// select
	SDL_CONTROLLER_BUTTON_LEFTSTICK,		// L3
	SDL_CONTROLLER_BUTTON_RIGHTSTICK,		// R3
	SDL_CONTROLLER_BUTTON_START,			// start
	SDL_CONTROLLER_BUTTON_DPAD_UP,			// up
	SDL_CONTROLLER_BUTTON_DPAD_RIGHT,		// right
	SDL_CONTROLLER_BUTTON_DPAD_DOWN,		// down
	SDL_CONTROLLER_BUTTON_DPAD_LEFT,		// left
};

#define TRIGGER_THRESHOLD	16000
#define STICK_DEADZONE		8000

// PADRAW ids: the high nibble is the type (4 digital, 7 analog), the low one the data size
#define PAD_ID_DIGITAL		0x41
#define PAD_ID_ANALOG		0x73

static SDL_GameController *gController;

// [A]
void Input_Init(void)
{
	SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER);
}

// [A]
// The first game controller there is, opened again after it was taken out.
static SDL_GameController *GetController(void)
{
	int i;

	if (gController && SDL_GameControllerGetAttached(gController))
		return gController;

	if (gController)
	{
		SDL_GameControllerClose(gController);
		gController = NULL;
	}

	for (i = 0; i < SDL_NumJoysticks(); i++)
	{
		if (SDL_IsGameController(i))
		{
			gController = SDL_GameControllerOpen(i);
			if (gController)
				break;
		}
	}

	return gController;
}

// [A]
// Fills raw as libpad would: the buttons active low, buttons[0] the high byte of the word.
// The pad is analog (id 7) while the left stick of the game controller is out of the dead zone,
// so its D-pad and the keyboard still steer as a digital pad.
void Input_ReadPad(PADRAW *raw, int menu)
{
	const Uint8 *keyState;
	const KEY_MAPPING *keys;
	SDL_GameController *controller;
	unsigned short word;
	int i, k;
	int stickX, stickY;

	keys = menu ? &menuKeys : &gameKeys;
	keyState = SDL_GetKeyboardState(NULL);
	word = 0;

	for (i = 0; i < PSX_BUTTONS; i++)
	{
		for (k = 0; k < 2; k++)
		{
			if (keys->keys[i][k] && keyState[keys->keys[i][k]])
				word |= 1 << i;
		}
	}

	// Alt-Enter is the full screen switch, not a button
	if (SDL_GetModState() & KMOD_ALT)
	{
		for (i = 0; i < PSX_BUTTONS; i++)
		{
			for (k = 0; k < 2; k++)
			{
				if (keys->keys[i][k] == SDL_SCANCODE_RETURN)
					word &= ~(1 << i);
			}
		}
	}

	raw->status = 0;
	raw->id = PAD_ID_DIGITAL;
	raw->analog[0] = raw->analog[1] = raw->analog[2] = raw->analog[3] = 0x80;

	controller = GetController();

	if (controller)
	{
		for (i = 0; i < PSX_BUTTONS; i++)
		{
			if (padButtons[i] != SDL_CONTROLLER_BUTTON_INVALID &&
				SDL_GameControllerGetButton(controller, padButtons[i]))
			{
				word |= 1 << i;
			}
		}

		if (SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > TRIGGER_THRESHOLD)
			word |= 1 << PSX_L2;

		if (SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > TRIGGER_THRESHOLD)
			word |= 1 << PSX_R2;

		stickX = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX);

		if (menu)
		{
			// the stick moves through the menus as the D-pad
			if (stickX < -STICK_DEADZONE * 2)
				word |= 1 << PSX_LEFT;
			else if (stickX > STICK_DEADZONE * 2)
				word |= 1 << PSX_RIGHT;

			stickY = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY);

			if (stickY < -STICK_DEADZONE * 2)
				word |= 1 << PSX_UP;
			else if (stickY > STICK_DEADZONE * 2)
				word |= 1 << PSX_DOWN;
		}
		else if (stickX < -STICK_DEADZONE || stickX > STICK_DEADZONE)
		{
			// analog[2] is the left stick X, 0x80 the centre
			raw->id = PAD_ID_ANALOG;
			raw->analog[2] = (unsigned char)((stickX + 32768) >> 8);
		}
	}

	raw->buttons[0] = (unsigned char)~(word >> 8);
	raw->buttons[1] = (unsigned char)~word;
}

// [A]
// The far clip keys of the PC held (KeySet.LessFarClip / MoreFarClip: F1, F2; LessMirrorFarClip /
// MoreMirrorFarClip: F3, F4): the INPUT_*_FAR_CLIP bits, as the PC's KeyMap tests them one by one
// (CheckMiscKeys).
int Input_FarClipKeys(void)
{
	const Uint8 *keyState;
	int keys;

	keyState = SDL_GetKeyboardState(NULL);
	keys = 0;

	if (keyState[SDL_SCANCODE_F1])
		keys |= INPUT_LESS_FAR_CLIP;

	if (keyState[SDL_SCANCODE_F2])
		keys |= INPUT_MORE_FAR_CLIP;

	if (keyState[SDL_SCANCODE_F3])
		keys |= INPUT_LESS_MIRROR_FAR_CLIP;

	if (keyState[SDL_SCANCODE_F4])
		keys |= INPUT_MORE_MIRROR_FAR_CLIP;

	return keys;
}
