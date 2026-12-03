#ifndef DRIVER_H
#define DRIVER_H

/* Driver 1 PSX - common game header, psx-pc version.
   [A] Adapted from REDRIVER2's Game/driver2.h (renamed driver2.h -> driver.h).
   [A] psx-pc: no PsyQ / PsyCross headers. The basic SDK types come from sdk_types.h, the integer
   math of the step from game/asmmath.h, rand / srand are the PSX BIOS generator (psx_rand).
   dr_types.h (game types) and dr_game.h (module headers) come from psx/. */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>
#include <stdbool.h>

#include "sdk_types.h"
#include "psx_prim_types.h"	/* [A] stages 2-4: the PSX drawing types without members */

/* [A] the PSX BIOS rand / srand (game/asmmath.c); after stdlib.h so its own declarations stay */
#define rand	psx_rand
#define srand	psx_srand
int psx_rand(void);
void psx_srand(unsigned int seed);

#define USE_PC_FILESYSTEM		1	/* the host files (gDataFolder) */
#define USE_CRT_MALLOC			0
#define USE_CD_FILESYSTEM		0	/* [A] psx-pc: no CD */
#define ENABLE_GAME_FIXES		1	/* [A] as REDRIVER2: the intentional changes of the original game behaviour (0: as the original) */

/* [A] psx-pc: the console and debug.log, as the PC version logs (debuglog.c) */
#include "debuglog.h"
#define printMsg				DebugLogPrintf
#define printInfo				DebugLogPrintf
#define printWarning			DebugLogPrintf
#define printError				DebugLogPrintf

#if _MSC_VER >= 1400
#define trap(ode) {printError("EXCEPTION code: %x\n", ode); __debugbreak();}
#elif defined(__GNUC__)
#define trap(ode) {__asm__("int3");}
#else
#define trap(ode) {_asm int 0x03}
#endif

#define LOAD_OVERLAY(filename, addr) 1

#define D_CHECK_ERROR(expr, message) if(expr){ printError("%s - %s\n", FUNCNAME, message); while (FrameCnt != 0x78654321) trap(0x400); }

#include "reversing.h"
#include "dr1limits.h"		/* [A] engine limits grounded in the IDB data sizes */

/* game types and module declarations, generated from the IDB */
#include "dr_types.h"
#include "dr_game.h"

#include "fs.h"			/* [A] REDRIVER2 host files: gDataFolder, FS_FixPathSlashes */

/* [A] psx-pc stage 4: the PC drawing of the PSX primitives (docs/psx_render.md) */
#include "Engine/psxdraw.h"

/* [A] the PsyQ tpage / clut words (libgpu getTPage / getClut; GetTPage / GetClut give the same) */
#define getTPage(tp, abr, x, y)	((unsigned short)((((tp) & 3) << 7) | (((abr) & 3) << 5) | (((y) & 0x100) >> 4) | (((x) & 0x3FF) >> 6) | (((y) & 0x200) << 2)))
#define getClut(x, y)			((unsigned short)(((y) << 6) | (((x) >> 4) & 0x3F)))
#define GetTPage				getTPage
#define GetClut					getClut

#endif // DRIVER_H
