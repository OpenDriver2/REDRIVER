// [A]
/* saves.h - [A] psx-pc: the saves of the PC version in place of the memory card (saves.c) */
#ifndef SAVES_H
#define SAVES_H

#define SAVE_SLOTS			8		// the slots of each kind, as the PC
#define SAVE_NAME_LENGTH	16		// the characters of a save's name

#define SAVE_KIND_GAME		0		// SAVES\GAMEn.BIN: the progress of the mission ladder
#define SAVE_KIND_REPLAY	1		// SAVES\REPLAYn.BIN: the replay buffer

// the files
int Saves_Check(int kind, int slot, char *name);
int Saves_SaveGame(int slot, const char *name);
int Saves_LoadGame(int slot, SAVE_DATA *data);
int Saves_SaveReplay(int slot, const char *name, const void *data, int size);
int Saves_LoadReplay(int slot, void *data, int size);
void Saves_LoadScores(void);
void Saves_SaveScores(void);

// the slots screen in the game font (the motel, the pause menu, the film director): frame_start
// reads the input and draws the 3D of a frame, frame_end shows it (may be NULL); 1 when a save
// was written
int Saves_SelectSaveSlot(int kind, const void *data, int size, void (*frame_start)(void), void (*frame_end)(void));

// frame_start of the slots screen over the game (the pause menu, the film director): DrawGame
void Saves_GameFrameStart(void);

#endif // SAVES_H
