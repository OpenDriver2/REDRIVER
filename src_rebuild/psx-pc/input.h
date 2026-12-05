/*
 * input.h - [A] psx-pc: the keyboard and the game controller as the PSX pad (input.c)
 */

#ifndef INPUT_H
#define INPUT_H

void Input_Init(void);
void Input_ReadPad(PADRAW *raw, int menu);
// the far clip keys held (Input_FarClipKeys)
#define INPUT_LESS_FAR_CLIP		1		// F1
#define INPUT_MORE_FAR_CLIP		2		// F2
#define INPUT_LESS_MIRROR_FAR_CLIP	4		// F3
#define INPUT_MORE_MIRROR_FAR_CLIP	8		// F4
int Input_FarClipKeys(void);

#endif // INPUT_H
