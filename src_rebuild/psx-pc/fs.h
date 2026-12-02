#ifndef DR_FS_H
#define DR_FS_H

/* [A] Minimal host file-system helpers, taken from REDRIVER2's utils/fs.h.
   platform.h includes this on non-PSX builds. The full REDRIVER2 find API is
   not needed by Driver 1, so only the path fixup and data folder are here. */

#ifdef __cplusplus
extern "C" {
#endif

/* Convert '/' to '\\' in place (Windows host paths). */
void FS_FixPathSlashes(char *pathbuff);

/* Set by redriver2_psxpc.cpp from [fs] dataFolder in config.ini;
   defined in game/system.c for the USE_PC_FILESYSTEM build. */
extern char gDataFolder[64];

#ifdef __cplusplus
}
#endif

#endif // DR_FS_H
