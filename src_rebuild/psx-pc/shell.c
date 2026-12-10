/*
 * shell.c - shell: main, SDL window, event pump, global game flags
 *
 * Rebuilt from Driver_sym2_94.i64 (IDA folder "shell.c", 0x5242f0 - 0x524c62)
 *
 * psx-pc: the window part of game6.4g/shell.c (stage 4): the SDL window, the event pump, the
 * display set up and the close. main is host_main.c; the rest of the PC shell (WinMain's options,
 * the timers, the file system, the signals) comes with stage 6.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL.h>

// Glide is reached through function pointers, so only the types and GR_* constants are taken
// from glide.h; grSstControl() below is the engine wrapper from D3DGlide/system.c
#define FX_GLIDE_NO_FUNC_PROTO
#include <glide.h>

#include "pc_types.h"
#include "shell.h"
void Input_TextEvent(const SDL_Event *event);	/* [A] psx-pc: input.c (input.h needs the PSX types) */
#include "D3DGlide/glide_gl.h"
#include "D3DGlide/system.h"
#include "Engine/3dfx/gfxinit.h"
#include "config.h"		/* [A] SaveConfig: the window on exit */

static void RememberWindowSize(void);

#ifdef _WIN32
// NOTE: [A] from user32, without windows.h; SDL has nothing for it
__declspec(dllimport) void __stdcall DisableProcessWindowsGhosting(void);
#endif

static void ToggleFullscreen(void);

// NOTE: [A] the original title is "Driver V1.3"
#define WINDOW_TITLE		"Driver V1.3 (OpenDriver PSX-PC)"

// [A] windowed mode, the default; command line switch "/FULLSCREEN" turns it off. The game window
// gets a frame and a client area of display_width x display_height instead of a maximised popup.
// The window has the size from the config whatever the resolution, the user may resize it, and
// Alt-Enter changes this flag.
// NOTE: [A] psx-pc: 1, there is no switch yet
int gWindowed = 1;

// [A] the size of the framed window, kept in the config ([render] windowWidth / windowHeight); 0 for
// the size the display starts at (game6.4g gWindowWidth)
int gWindowWidth;
int gWindowHeight;

// [A] the SDL window
SDL_Window *gWindow;

// the real time lights of the detail options (the cop sirens and street lamps as lamps,
// game/effects.c DoNightSpecificStuff); on, the PC default
int gRealTimeLights = 1;

// [A] the player's headlight as a lamp (game/effects.c DoNightSpecificStuff) in place of the PSX
// light pool (game/debris.c PlacePoolForCar)
// NOTE: [A] psx-pc: a detail option here; the PC's gDoPlayerHeadlight (game6.4g effects.c) is on
// for every level but the recordings of the missions
int gDoPlayerHeadlight = 1;

// [A] the PC's Ultra real time lights (with gRealTimeLights): the street lamps reach farther
// (game/effects.c AddStreetLamps); the PC: the lamps of 21 x 21 map sectors, not 13 x 13
int gUltraLamps = 0;

// NOTE: moved here from the generated stubs; no IDA mark, the owner is a guess from the users
// and the neighbouring data
// NOTE: [A] psx-pc: SCREEN is two ints of the PC dr_types.h, kept here
static struct
{
	int fullscreen;
	int active;
} gScreen;
HARDWARE_SETTINGS hw_settings;

// [0x52471c] [D] [A]
// NOTE: [A] the SDL event pump; it does what WndProc (0x5248a1) did for each message. Keyboard
// messages were ignored there too, input still comes from DirectInput.
// NOTE: [A] psx-pc: no game controllers yet (input.c, stage 6)
void HandleWinMessages(void)
{
	SDL_Event event;

	while (SDL_PollEvent(&event))
	{
		if (event.type == SDL_QUIT)
			CloseGame();

		Input_TextEvent(&event);	/* [A] psx-pc: the names of the saves (saves.c) */

		if (event.type == SDL_KEYDOWN && !event.key.repeat &&
			event.key.keysym.scancode == SDL_SCANCODE_RETURN && (event.key.keysym.mod & KMOD_ALT))
		{
			ToggleFullscreen();
		}

		if (event.type != SDL_WINDOWEVENT)
			continue;

		switch (event.window.event)
		{
			case SDL_WINDOWEVENT_SIZE_CHANGED:
				RememberWindowSize();
				break;

			case SDL_WINDOWEVENT_MOVED:
				if (!grSstControl(GR_CONTROL_MOVE))
					CloseGame();
				break;

			case SDL_WINDOWEVENT_FOCUS_GAINED:
				SetWindowActive(1);
				break;

			case SDL_WINDOWEVENT_FOCUS_LOST:
			case SDL_WINDOWEVENT_MINIMIZED:
				SetWindowActive(0);
				break;

			case SDL_WINDOWEVENT_RESTORED:
				if (SDL_GetWindowFlags(gWindow) & SDL_WINDOW_INPUT_FOCUS)
					SetWindowActive(1);
				break;
		}
	}
}

// [A]
// The original's WM_ACTIVATE and WM_ACTIVATEAPP handlers in one, SDL gives one event for both.
// NOTE: [A] psx-pc: no thread priority switch (gHighPriority is a PC option)
void SetWindowActive(int active)
{
	if (active == gScreen.active)
		return;

	if (active)
	{
		grSstControl(GR_CONTROL_ACTIVATE);
		gScreen.active = 1;
	}
	else
	{
		gScreen.active = 0;
		grSstControl(GR_CONTROL_DEACTIVATE);
	}
}

// [A]
// The size of the framed window for the config: neither full screen nor maximised, those have the
// size of the screen. (game6.4g)
static void RememberWindowSize(void)
{
	int width;
	int height;

	if (SDL_GetWindowFlags(gWindow) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_MINIMIZED))
		return;

	SDL_GetWindowSize(gWindow, &width, &height);

	if (width >= WINDOW_MIN_WIDTH && height >= WINDOW_MIN_HEIGHT)
	{
		gWindowWidth = width;
		gWindowHeight = height;
	}
}

// [A]
// The size of the window's picture, rounded down to even. 0 when the window has none to speak of
// (minimised). (game6.4g)
static int GetWindowDisplaySize(int *width, int *height)
{
	SDL_GL_GetDrawableSize(gWindow, width, height);

	*width &= ~1;
	*height &= ~1;

	return *width >= WINDOW_MIN_WIDTH / 2 && *height >= WINDOW_MIN_HEIGHT / 2;
}

// [A]
// The game display keeps the size of the window: after the frame was dragged, a maximise,
// Alt-Enter. Called between frames (SwapDrawBuffers). (game6.4g, which follows it in the game only)
// NOTE: [A] psx-pc: everywhere, the frontend and the loading screens too: their 2D stays 4:3 in the
// middle (D2_OVER_WINDOW_4_3), the game's HUD goes to the sides (D2_SetHud). Not after a frame drawn
// over the last one (keep, the splash screens, Fast Forward): the new buffers are black, the picture
// would be lost; the window is followed when such frames end.
void FollowWindowSize(int keep)
{
	int width;
	int height;

	if (keep || gWindow == NULL || !GetWindowDisplaySize(&width, &height))
		return;

	if (width != display_width || height != display_height)
		ResizeDisplay(width, height);
}

// [A]
// Alt-Enter. The window stays and so does the context; the game display takes the new size of the
// window (FollowWindowSize).
static void ToggleFullscreen(void)
{
	if (SDL_SetWindowFullscreen(gWindow, gWindowed ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0) != 0)
		return;

	gWindowed = !gWindowed;

	SDL_ShowCursor(gWindowed ? SDL_ENABLE : SDL_DISABLE);
}

// [A]
// Dragging the frame runs a loop of its own inside the event pump, so the game stands still and
// draws nothing until it ends. A watch sees the events as they come, the queue would give them out
// only afterwards. It may be called from other threads, for events of other kinds.
static int SDLCALL WindowEventWatch(void *userdata, SDL_Event *event)
{
	if (event->type == SDL_WINDOWEVENT && (event->window.event == SDL_WINDOWEVENT_SIZE_CHANGED ||
		event->window.event == SDL_WINDOWEVENT_EXPOSED))
	{
		gl_RepaintWindow();
	}

	return 0;
}

// [A]
// The window was closed. In the original WM_CLOSE only destroyed the window and the game went on
// without it.
// NOTE: [A] psx-pc: the drawing only; the timers, the sound and MainExit come with stages 5-6
// NOTE: [A] the window goes to the config (SaveConfig: its size and full screen), as game6.4g
void CloseGame(void)
{
	SaveConfig();

	ShutdownDrawingSystem();
	grGlideReallyShutdown();

	exit(0);
}

// [0x5247d5] [D] [A]
// NOTE: [A] an SDL window instead of RegisterClass and CreateWindowEx
// NOTE: [A] the window always has a frame and the size from the config: full screen is a state of
// it, so Alt-Enter has that size to go back to
// NOTE: [A] psx-pc: the size is display_width x display_height (wanted_display_width is a PC
// option); Windows ghosting is disabled here (the PC WinMain does it)
int InitWindow(void)
{
	Uint32 flags;

#ifdef _WIN32
	DisableProcessWindowsGhosting();
#endif

	if (SDL_Init(SDL_INIT_VIDEO) != 0)
		return 0;

	atexit(SDL_Quit);

	flags = SDL_WINDOW_SHOWN | SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE;

	if (!gWindowed)
		flags |= SDL_WINDOW_FULLSCREEN_DESKTOP;

	gWindow = SDL_CreateWindow(WINDOW_TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		gWindowWidth ? gWindowWidth : display_width, gWindowHeight ? gWindowHeight : display_height, flags);

	if (!gWindow)
		return 0;

	SDL_AddEventWatch(WindowEventWatch, NULL);

	// the original got WM_ACTIVATE from ShowWindow
	HandleWinMessages();

	return 1;
}

// [A]
// The window doesn't follow the display resolution, the OpenGL device scales the picture
void SetGameWindowSize(int width, int height)
{
}

// [A]
// Replaces MessageBox(window, ...). Returns 1, IDOK, the only button.
int ShowMessageBox(const char *text, const char *caption, int type)
{
	Uint32 flags;

	if (type == MESSAGE_ERROR)
		flags = SDL_MESSAGEBOX_ERROR;
	else if (type == MESSAGE_WARNING)
		flags = SDL_MESSAGEBOX_WARNING;
	else
		flags = SDL_MESSAGEBOX_INFORMATION;

	SDL_ShowSimpleMessageBox(flags, caption, text, gWindow);
	return 1;
}

// [0x524b57] [D] [A]
// NOTE: [A] psx-pc: the OpenGL device (wanted_display_device and the 8 bit / triple buffering
// options are PC config data)
int InitDisplay(int window_mode)
{
	gScreen.fullscreen = (window_mode != 1);

	grSetDevice(0, 0, 0);

	if (Detect3dfx())
	{
		if (InitDrawingSystem(gScreen.fullscreen, 0))
		{
			GetHWSettings(&hw_settings);
			return 1;
		}

		ShutdownDrawingSystem();
	}

	return 0;
}
