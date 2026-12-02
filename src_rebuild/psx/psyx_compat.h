#ifndef PSYX_COMPAT_H
#define PSYX_COMPAT_H

/* Psy-Cross / PsyQ compatibility header.
   [A] Adapted from REDRIVER2's Game/psyx_compat.h. The PSX build uses the
   original PsyQ SDK; the host build uses PsyCross headers. Every host-only
   include is wrapped in #ifndef PSX so the same sources still build for
   the original PlayStation. */

/* Necessary includes */
#ifndef PSX
#include "PsyX/PsyX_public.h"
#include "PsyX/PsyX_globals.h"
#include "psx/libgte.h"
#include "psx/libgpu.h"
#endif

/* Necessary types
   It's size should match P_LEN*4 */
#ifdef PSX
typedef int intptr_t;
typedef u_long OTTYPE;

typedef short VERTTYPE;

#define RECT16 RECT16

/* for portability, mainly 64 bit platforms */
typedef int			intptr;
typedef u_int		u_intptr;

#else

/* NOTE: [A] PsyCross is built with USE_EXTENDED_PRIM_POINTERS=1, so an OT entry
   (OT_TAG) is 8 bytes on x86 (more on x64), not one u_long: index OTs as OTTYPE
   and cast to u_long * only for the PsyQ calls. */
typedef OT_TAG OTTYPE;

/* for portability, mainly 64 bit platforms */
typedef intptr_t	intptr;
typedef uintptr_t	u_intptr;

#endif

/* PsyQ LIBSND: libsnd.h is not included (the game has its own sound code); the only call
   used. [A] host: a no-op in sound/xaplay.c. */
void SsSetSerialVol(char s_num, short voll, short volr);

#endif // PSYX_COMPAT_H
