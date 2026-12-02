#ifndef PLATFORM_H
#define PLATFORM_H

/* [A] Adapted from REDRIVER2's Game/platform.h. All host-only dependencies
   are pulled in here so game sources can stay #ifdef PSX-clean. */

#if defined(__EMSCRIPTEN__)
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#endif

#include "psyx_compat.h"

#ifndef PSX
#include "fs.h"

/* redriver2_psxpc.cpp: the keyboard/controller menu or game mappings (ReadInput, game/pad.c) */
void SwitchMappings(int menu);
#endif

#ifdef __GNUC__
#define _stricmp(s1, s2) strcasecmp(s1, s2)
#endif

#endif // PLATFORM_H
