/*
 * shell.h - globals and functions of shell.c used by other files
 *
 * psx-pc: the window part of game6.4g/shell.c (shell.c).
 */

#ifndef SHELL_H
#define SHELL_H

#include "pc_types.h"

// functions
extern void HandleWinMessages(void);
extern int InitWindow(void);
extern int InitDisplay(int window_mode);
extern void SetWindowActive(int active);
extern void CloseGame(void);
extern void SetGameWindowSize(int width, int height);
extern int ShowMessageBox(const char *text, const char *caption, int type);

// ShowMessageBox types
#define MESSAGE_INFO		0
#define MESSAGE_WARNING		1
#define MESSAGE_ERROR		2

// globals
extern int gWindowed;
extern struct SDL_Window *gWindow;
extern int gRealTimeLights;
extern int gUltraLamps;
extern int gDoPlayerHeadlight;
extern HARDWARE_SETTINGS hw_settings;

#endif // SHELL_H
