#ifndef DRIVER_H
#define DRIVER_H

/* Driver 1 PSX - common game header.
   [A] Adapted from REDRIVER2's Game/driver2.h (renamed driver2.h -> driver.h).
   It gathers the PsyQ/PsyCross SDK headers, the feature switches, the logging
   macros and the reverse-engineering helpers. Every host-only dependency is
   hidden in platform.h / psyx_compat.h under #ifndef PSX.
   dr_types.h (game types) and dr_game.h (module headers) are generated from
   the IDB by psx/tools/gen_types.py and psx/tools/gen_headers.py. */

#include <types.h>
#include <libcd.h>
#include <libgte.h>
#include <libgpu.h>
#include <libspu.h>
#include <libmcrd.h>
#include <libpad.h>
#include <libmath.h>
#include <libetc.h>
#include <libapi.h>

#ifdef PSX
#include <inline_n.h>		/* for Nugget PsyQ which doesn't use DMPSX */
#else
#include <inline_c.h>
#endif

#include <gtemac.h>

#include <strings.h>
#include <rand.h>

#include <stdio.h>
#include <limits.h>

#include "platform.h"

#ifndef USE_PC_FILESYSTEM
#ifdef PSX
#define USE_PC_FILESYSTEM		0
#else
#define USE_PC_FILESYSTEM		1   /* PC filesystem is prioritized over CD */
#endif
#endif
#define USE_CRT_MALLOC			0

#define USE_CD_FILESYSTEM		1	/* use always */
#define ENABLE_GAME_FIXES		1	/* [A] as REDRIVER2: the intentional changes of the original game behaviour (0: as the original) */

#ifdef PSX

/* TODO: Include PSX STUFF */
#define trap(code)

#define printMsg					printf
#define printInfo					printf
#define printWarning				printf
#define printError					printf

#define LOAD_OVERLAY(filename, addr) Loadfile(filename, (char *)addr)

#else

#include <stdbool.h>
#include <stdio.h>

#define printMsg				PsyX_Log
#define printInfo				PsyX_Log_Info
#define printWarning			PsyX_Log_Warning
#define printError				PsyX_Log_Error

#ifdef __EMSCRIPTEN__
#define trap(ode) {printError("EXCEPTION code: %x\n", ode);}
#elif _MSC_VER >= 1400
#define trap(ode) {printError("EXCEPTION code: %x\n", ode); __debugbreak();}
#elif defined(__GNUC__)
#define trap(ode) {__asm__("int3");}
#else
#define trap(ode) {_asm int 0x03}
#endif

#define LOAD_OVERLAY(filename, addr) 1

#endif /* PSX */

#define D_CHECK_ERROR(expr, message) if(expr){ printError("%s - %s\n", FUNCNAME, message); while (FrameCnt != 0x78654321) trap(0x400); }

#include "reversing.h"
#include "dr1limits.h"		/* [A] engine limits grounded in the IDB data sizes */

/* game types and module declarations, generated from the IDB */
#include "dr_types.h"
#include "dr_game.h"
#include "dr_data.h"		/* [A] data without an owner file yet, psx/tools/gen_data.py */


/* The FRONTEND, MCARD and FLAT overlays often pass the VALUE of an OT entry to addPrim,
   not its address (lw ot[n]; lw 0(that); then link): after ClearOTagR that value is
   &ot[n - 1], or the primitive added there last, so the draw order depends on it.
   Kept as in the original wherever the IDB shows that extra load. */
#define addPrimOT(ot, n, p)	addPrim((OTTYPE *)getaddr(&(ot)[n]), (p))

#endif // DRIVER_H
