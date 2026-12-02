/*
 * dr_globals.h - [A] globals whose owner file is not known yet
 *
 * Not an original file: globals in the linker's common area with several users and no IDA
 * @file mark. Move each to its owner's header once known.
 */

#ifndef DR_GLOBALS_H
#define DR_GLOBALS_H

#include "dr_types.h"

// [A] the XM songs of the PSX version (Music\MUSIC.BIN) during the game instead of the CD tracks,
// eax/psxmusic.c; comment out for the original music
#define OPENDRIVER_PSX_MUSIC

#endif // DR_GLOBALS_H
