/* xmcompat.c - the loader helper of the original XMPLAY.C that is not in the REDRIVER2 XM library. [A] */
#ifndef DR_SOUND_XMCOMPAT_H
#define DR_SOUND_XMCOMPAT_H

int Getlong(char *dest, char *source);	/* XMPLAY.C: copies 4 unaligned bytes */

/* the REDRIVER2 xmplay.c: the next free XM_HeaderAddress slot of XM_SetFileHeaderAddress */
extern int XM_HA;

#endif
