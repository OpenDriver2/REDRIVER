// [A]
/*
 * hosttime.c - [A] psx-pc: the vertical blank count the game step reads (the PSX VSync(-1))
 *
 * Not an original file. SDL_GetTicks as the PC time.c (the C clock() can not be used: the game
 * has a variable named clock). TODO: psx-pc stage 4 - the PC frame timing (game6.4g time.c).
 */

#include <SDL.h>

#include "hosttime.h"

// [A]
// NOTE: the count of 60 Hz vertical blanks since SDL started.
int VBlankCount(void)
{
	return (int)((unsigned long long)SDL_GetTicks() * 60 / 1000);
}
