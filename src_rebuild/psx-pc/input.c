/*
 * input.c - the keyboard and the game controller as the PSX pad
 *
 * [A] psx-pc: no such file in the original. The PSX reads the pad through libpad into a PADRAW
 * buffer; here SDL fills the same PADRAW for MapPad (game/pad.c). The default bindings are those
 * of the psx-port config.ini (REDRIVER2 / PsyCross style): one set in the game, another in the
 * menus. The game set of the keyboard and the game controller buttons are read from config.ini
 * ([kbcontrols_game], [controls_game], the psx-port names) and changed in the frontend's Controls
 * screen (frontend/pcoptions.c), which saves them there.
 *
 * The keyboard state comes from the event pump (HandleWinMessages), which runs once a frame.
 */

#include <SDL.h>

#include "driver.h"
#include "input.h"
#include "utils/ini.h"

// keys of each bind (PSX_*, INPUT_LOOK_BEHIND), up to two; 0 is no key
typedef struct
{
	SDL_Scancode keys[INPUT_BINDS][2];
} KEY_MAPPING;

// the psx-port config.ini [kbcontrols_game]: the defaults of gameKeys; S is L3 there, which the
// game does not use
static const KEY_MAPPING defaultGameKeys =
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
		{ 0 },						// L3
		{ SDL_SCANCODE_RETURN },		// R3
		{ SDL_SCANCODE_ESCAPE },		// start
		{ 0 },						// up
		{ SDL_SCANCODE_RIGHT },		// right
		{ 0 },						// down
		{ SDL_SCANCODE_LEFT },		// left
		{ SDL_SCANCODE_S },			// look behind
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

// the game keys (Input_LoadConfig, the Controls screen)
static KEY_MAPPING gameKeys;

// the game controller binds of the game (config.ini [controls_game]): an SDL_GameControllerButton,
// or INPUT_BIND_TRIGGER_LEFT / RIGHT, or INPUT_BIND_NONE; the defaults, which the menus always use
static const int defaultPadButtons[PSX_BUTTONS] =
{
	INPUT_BIND_TRIGGER_LEFT,				// L2
	INPUT_BIND_TRIGGER_RIGHT,				// R2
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

// look behind; taken from R3, which the game does not use
#define DEFAULT_PAD_LOOK_BEHIND		SDL_CONTROLLER_BUTTON_RIGHTSTICK

static int padButtons[INPUT_BINDS];

// the names of the binds in config.ini (the buttons the psx-port's)
static const char *buttonNames[INPUT_BINDS] =
{
	"l2", "r2", "l1", "r1", "triangle", "circle", "cross", "square",
	"select", "l3", "r3", "start", "up", "right", "down", "left",
	"lookbehind",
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
// A game controller bind held: a button, or a trigger pressed past TRIGGER_THRESHOLD.
static int PadBindDown(SDL_GameController *controller, int bind)
{
	if (bind == INPUT_BIND_TRIGGER_LEFT)
		return SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > TRIGGER_THRESHOLD;

	if (bind == INPUT_BIND_TRIGGER_RIGHT)
		return SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > TRIGGER_THRESHOLD;

	if (bind >= 0 && bind < SDL_CONTROLLER_BUTTON_MAX)
		return SDL_GameControllerGetButton(controller, (SDL_GameControllerButton)bind) != 0;

	return 0;
}

// [A]
// The PSX buttons of a bind, as bits of the pad word.
static int BindButtons(int bind)
{
	if (bind == INPUT_LOOK_BEHIND)
		return (1 << PSX_L2) | (1 << PSX_R2);

	return 1 << bind;
}

// 1 while a name is typed, 2 after it until the keyboard buttons are let go (Input_SetTextMode)
static int textMode;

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

	for (i = 0; i < INPUT_BINDS; i++)
	{
		for (k = 0; k < 2; k++)
		{
			if (keys->keys[i][k] && keyState[keys->keys[i][k]])
				word |= BindButtons(i);
		}
	}

	// while a name is typed the keyboard gives characters only, and after it no buttons until
	// they are let go (the Return that ended the name is no button press)
	if (textMode == 2 && word == 0)
		textMode = 0;

	if (textMode)
		word = 0;

	// Alt-Enter is the full screen switch, not a button
	if (SDL_GetModState() & KMOD_ALT)
	{
		for (i = 0; i < INPUT_BINDS; i++)
		{
			for (k = 0; k < 2; k++)
			{
				if (keys->keys[i][k] == SDL_SCANCODE_RETURN)
					word &= ~BindButtons(i);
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
			if (PadBindDown(controller, menu ? defaultPadButtons[i] : padButtons[i]))
				word |= 1 << i;
		}

		if (!menu && PadBindDown(controller, padButtons[INPUT_LOOK_BEHIND]))
			word |= BindButtons(INPUT_LOOK_BEHIND);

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

//------------------------------------------------------------------------------------------
// [A] the binds of the game: config.ini and the Controls screen (frontend/pcoptions.c)

// [A]
// The default keys of the game (the psx-port config.ini).
void Input_ResetKeyBinds(void)
{
	gameKeys = defaultGameKeys;
}

// [A]
// The default game controller binds of the game (the psx-port config.ini).
void Input_ResetPadBinds(void)
{
	int i;

	for (i = 0; i < PSX_BUTTONS; i++)
		padButtons[i] = defaultPadButtons[i];

	Input_SetPadBind(INPUT_LOOK_BEHIND, DEFAULT_PAD_LOOK_BEHIND);
}

// [A]
// The default keys and game controller binds.
void Input_ResetBinds(void)
{
	Input_ResetKeyBinds();
	Input_ResetPadBinds();
}

// [A]
// A value of config.ini without its comment (# or ;) and the blanks around it; NULL when there is
// none.
static const char *ConfigValue(ini_t *config, const char *section, const char *key, char *buf, int size)
{
	const char *value;
	int len;

	value = ini_get(config, section, key);

	if (!value)
		return NULL;

	len = (int)strcspn(value, "#;");

	if (len >= size)
		len = size - 1;

	memcpy(buf, value, len);

	while (len > 0 && (buf[len - 1] == ' ' || buf[len - 1] == '\t'))
		len--;

	buf[len] = '\0';

	return buf;
}

// [A]
// The game binds from config.ini: [kbcontrols_game] the SDL key names, [controls_game] the SDL
// game controller button names or lefttrigger / righttrigger (the psx-port format); an empty value
// is no bind, a missing one the default.
// NOTE: a config of before INPUT_LOOK_BEHIND (or the psx-port's) does not have it: its default is
// taken from L3 / R3, but not from a button the game uses.
void Input_LoadConfig(ini_t *config)
{
	char buf[64];
	const char *value;
	SDL_Scancode key;
	SDL_GameControllerButton button;
	int look_key;
	int look_pad;
	int i;

	Input_ResetBinds();

	if (!config)
		return;

	look_key = gameKeys.keys[INPUT_LOOK_BEHIND][0];
	look_pad = padButtons[INPUT_LOOK_BEHIND];

	for (i = 0; i < INPUT_BINDS; i++)
	{
		value = ConfigValue(config, "kbcontrols_game", buttonNames[i], buf, sizeof(buf));

		if (value)
		{
			key = value[0] ? SDL_GetScancodeFromName(value) : SDL_SCANCODE_UNKNOWN;
			gameKeys.keys[i][0] = key;
			gameKeys.keys[i][1] = SDL_SCANCODE_UNKNOWN;
		}

		value = ConfigValue(config, "controls_game", buttonNames[i], buf, sizeof(buf));

		if (value)
		{
			if (!_stricmp(value, "lefttrigger"))
				padButtons[i] = INPUT_BIND_TRIGGER_LEFT;
			else if (!_stricmp(value, "righttrigger"))
				padButtons[i] = INPUT_BIND_TRIGGER_RIGHT;
			else
			{
				button = value[0] ? SDL_GameControllerGetButtonFromString(value) : SDL_CONTROLLER_BUTTON_INVALID;
				padButtons[i] = button == SDL_CONTROLLER_BUTTON_INVALID ? INPUT_BIND_NONE : (int)button;
			}
		}
	}

	if (!ini_get(config, "kbcontrols_game", buttonNames[INPUT_LOOK_BEHIND]))
	{
		for (i = 0; i < PSX_BUTTONS; i++)
		{
			if (i != PSX_L3 && i != PSX_R3 && gameKeys.keys[i][0] == (SDL_Scancode)look_key)
				look_key = SDL_SCANCODE_UNKNOWN;
		}

		Input_SetKeyBind(INPUT_LOOK_BEHIND, look_key);
	}

	if (!ini_get(config, "controls_game", buttonNames[INPUT_LOOK_BEHIND]))
	{
		for (i = 0; i < PSX_BUTTONS; i++)
		{
			if (i != PSX_L3 && i != PSX_R3 && padButtons[i] == look_pad)
				look_pad = INPUT_BIND_NONE;
		}

		Input_SetPadBind(INPUT_LOOK_BEHIND, look_pad);
	}
}

// [A]
// The config.ini name of a bind (PSX_*, INPUT_LOOK_BEHIND).
const char *Input_ButtonName(int button)
{
	return buttonNames[button];
}

// [A]
// The key of a bind in the game (0 none).
int Input_GetKeyBind(int button)
{
	return gameKeys.keys[button][0];
}

// [A]
// The key of a bind in the game; a key bound to another one is taken from it.
void Input_SetKeyBind(int button, int key)
{
	int i;
	int k;

	for (i = 0; i < INPUT_BINDS; i++)
	{
		for (k = 0; k < 2; k++)
		{
			if (gameKeys.keys[i][k] == (SDL_Scancode)key)
				gameKeys.keys[i][k] = SDL_SCANCODE_UNKNOWN;
		}
	}

	gameKeys.keys[button][0] = (SDL_Scancode)key;
	gameKeys.keys[button][1] = SDL_SCANCODE_UNKNOWN;
}

// [A]
// The game controller button of a bind (INPUT_BIND_*, or an SDL_GameControllerButton).
int Input_GetPadBind(int button)
{
	return padButtons[button];
}

// [A]
// The game controller button of a bind; one bound to another is taken from it.
void Input_SetPadBind(int button, int bind)
{
	int i;

	for (i = 0; i < INPUT_BINDS; i++)
	{
		if (padButtons[i] == bind)
			padButtons[i] = INPUT_BIND_NONE;
	}

	padButtons[button] = bind;
}

// [A]
// The name of a key as the config and the Controls screen show it ("" none).
const char *Input_KeyName(int key)
{
	if (key == SDL_SCANCODE_UNKNOWN)
		return "";

	return SDL_GetScancodeName((SDL_Scancode)key);
}

// [A]
// The config.ini name of a game controller bind ("" none).
const char *Input_PadBindName(int bind)
{
	const char *name;

	if (bind == INPUT_BIND_TRIGGER_LEFT)
		return "lefttrigger";

	if (bind == INPUT_BIND_TRIGGER_RIGHT)
		return "righttrigger";

	if (bind < 0)
		return "";

	name = SDL_GameControllerGetStringForButton((SDL_GameControllerButton)bind);

	return name ? name : "";
}

// [A]
// The first key held (0 none), for the Controls screen.
int Input_KeyDown(void)
{
	const Uint8 *keyState;
	int numKeys;
	int i;

	keyState = SDL_GetKeyboardState(&numKeys);

	for (i = 1; i < numKeys; i++)
	{
		if (keyState[i])
			return i;
	}

	return 0;
}

// [A]
// The first game controller bind held (INPUT_BIND_NONE none), for the Controls screen.
int Input_PadBindDown(void)
{
	SDL_GameController *controller;
	int i;

	controller = GetController();

	if (!controller)
		return INPUT_BIND_NONE;

	if (PadBindDown(controller, INPUT_BIND_TRIGGER_LEFT))
		return INPUT_BIND_TRIGGER_LEFT;

	if (PadBindDown(controller, INPUT_BIND_TRIGGER_RIGHT))
		return INPUT_BIND_TRIGGER_RIGHT;

	for (i = 0; i < SDL_CONTROLLER_BUTTON_MAX; i++)
	{
		if (PadBindDown(controller, i))
			return i;
	}

	return INPUT_BIND_NONE;
}

//------------------------------------------------------------------------------------------
// [A] the characters typed, for the names of the saves (saves.c), as the PC's GetASCIIInput

#define TEXT_QUEUE_SIZE		32

static int textQueue[TEXT_QUEUE_SIZE];
static int textHead;
static int textTail;

// [A]
static void PushChar(int ch)
{
	int next;

	next = (textTail + 1) % TEXT_QUEUE_SIZE;

	if (next == textHead)
		return;

	textQueue[textTail] = ch;
	textTail = next;
}

// [A]
// An SDL event of the window (HandleWinMessages): the text typed and the editing keys.
void Input_TextEvent(const SDL_Event *event)
{
	const char *p;

	if (event->type == SDL_TEXTINPUT)
	{
		for (p = event->text.text; *p; p++)
		{
			if ((unsigned char)*p >= 32 && (unsigned char)*p < 127)
				PushChar(*p);
		}
	}
	else if (event->type == SDL_KEYDOWN && !(event->key.keysym.mod & KMOD_ALT))
	{
		switch (event->key.keysym.scancode)
		{
			case SDL_SCANCODE_BACKSPACE:
				PushChar(INPUT_CHAR_BACKSPACE);
				break;
			case SDL_SCANCODE_RETURN:
			case SDL_SCANCODE_KP_ENTER:
				if (!event->key.repeat)
					PushChar(INPUT_CHAR_RETURN);
				break;
			case SDL_SCANCODE_ESCAPE:
				if (!event->key.repeat)
					PushChar(INPUT_CHAR_ESCAPE);
				break;
			default:
				break;
		}
	}
}

// [A]
void Input_ClearChars(void)
{
	textHead = textTail;
}

// [A]
// While on, the keyboard gives no pad buttons (Input_ReadPad), only the characters and the editing
// keys: a letter bound to a button does not act on the menu while a name is typed.
void Input_SetTextMode(int on)
{
	textMode = on ? 1 : 2;
	Input_ClearChars();
}

// [A]
// The next character typed (INPUT_CHAR_* for the keys), 0 when there is none.
int Input_GetChar(void)
{
	int ch;

	if (textHead == textTail)
		return 0;

	ch = textQueue[textHead];
	textHead = (textHead + 1) % TEXT_QUEUE_SIZE;

	return ch;
}
