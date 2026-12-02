// [A]
/*
 * hosttime.c - [A] psx-pc: the vertical blank count the game step reads (the PSX VSync(-1))
 *
 * Not an original file. Separate from the game files: <time.h> clock clashes with the game
 * variable clock. TODO: psx-pc stage 3 - the PC frame timing (game6.4g time.c).
 */

#include <time.h>

#include "hosttime.h"

// [A]
// NOTE: the count of 60 Hz vertical blanks since the start, from the C clock.
int VBlankCount(void)
{
	return (int)((long long)clock() * 60 / CLOCKS_PER_SEC);
}
