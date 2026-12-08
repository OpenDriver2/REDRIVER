// [A]
/*
 * FMV/strplay.h - [A] psx-pc: the videos of the PSX, STR files (FMV/strplay.c)
 */

#ifndef FMV_STRPLAY_H
#define FMV_STRPLAY_H

// Plays an STR file until the frame last (counted from 1), the end of the file or a button. lines: the
// lines of the PSX screen the picture was made for. keep: the last picture stays on the window, else
// it goes black. 0: no such file, or not an STR.
extern int PlaySTR(const char *filename, int lines, int last, int keep);

#endif // FMV_STRPLAY_H
