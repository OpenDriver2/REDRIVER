/*
 * input.h - [A] psx-pc: the keyboard and the game controller as the PSX pad (input.c)
 */

#ifndef INPUT_H
#define INPUT_H

void Input_Init(void);
void Input_ReadPad(PADRAW *raw, int menu);

#endif // INPUT_H
