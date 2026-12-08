/*
 * input.h - [A] psx-pc: the keyboard and the game controller as the PSX pad (input.c)
 */

#ifndef INPUT_H
#define INPUT_H

// the PSX pad buttons, active high, in the order of the mapped word (game/pad.h MPAD_*)
enum
{
	PSX_L2, PSX_R2, PSX_L1, PSX_R1, PSX_TRIANGLE, PSX_CIRCLE, PSX_CROSS, PSX_SQUARE,
	PSX_SELECT, PSX_L3, PSX_R3, PSX_START, PSX_UP, PSX_RIGHT, PSX_DOWN, PSX_LEFT,
	PSX_BUTTONS
};

// the binds of the game: the PSX buttons, then those of the PC that are several of them
#define INPUT_LOOK_BEHIND	PSX_BUTTONS			// L2 and R2, as the PC LookBehind
#define INPUT_BINDS			(PSX_BUTTONS + 1)

// the game controller binds that are not buttons
#define INPUT_BIND_NONE				(-1)
#define INPUT_BIND_TRIGGER_LEFT		(-2)
#define INPUT_BIND_TRIGGER_RIGHT	(-3)

void Input_Init(void);
void Input_ReadPad(PADRAW *raw, int menu);

// the game binds: config.ini ([kbcontrols_game], [controls_game]) and the Controls screen
struct ini_t;
void Input_LoadConfig(struct ini_t *config);
void Input_ResetBinds(void);
void Input_ResetKeyBinds(void);
void Input_ResetPadBinds(void);
const char *Input_ButtonName(int button);
int Input_GetKeyBind(int button);
void Input_SetKeyBind(int button, int key);
int Input_GetPadBind(int button);
void Input_SetPadBind(int button, int bind);
const char *Input_KeyName(int key);
const char *Input_PadBindName(int bind);
int Input_KeyDown(void);
int Input_PadBindDown(void);

// the characters typed (the names of the saves): a character, or one of these keys; 0 none
#define INPUT_CHAR_BACKSPACE	(-1)
#define INPUT_CHAR_RETURN		(-2)
#define INPUT_CHAR_ESCAPE		(-3)
union SDL_Event;
void Input_TextEvent(const union SDL_Event *event);
void Input_ClearChars(void);
void Input_SetTextMode(int on);
int Input_GetChar(void);
// the far clip keys held (Input_FarClipKeys)
#define INPUT_LESS_FAR_CLIP		1		// F1
#define INPUT_MORE_FAR_CLIP		2		// F2
#define INPUT_LESS_MIRROR_FAR_CLIP	4		// F3
#define INPUT_MORE_MIRROR_FAR_CLIP	8		// F4
int Input_FarClipKeys(void);

#endif // INPUT_H
