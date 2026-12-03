// [A]
/*
 * eax/dr_types.h - [A] psx-pc: what the PC sound files of this folder take from game6.4g/dr_types.h
 *
 * Not an original file. The files of eax/ are those of game6.4g/eax (eax/xmplay.c untouched); their
 * #include "dr_types.h" finds this file first (the folder of the including file), not the PSX game
 * types of psx-pc/dr_types.h.
 */

#ifndef EAX_DR_TYPES_H
#define EAX_DR_TYPES_H

#include "sdk_types.h"
#include "pc_types.h"

#ifndef min
#define min(a, b)	(((a) < (b)) ? (a) : (b))
#endif
#ifndef max
#define max(a, b)	(((a) > (b)) ? (a) : (b))
#endif

#endif // EAX_DR_TYPES_H
