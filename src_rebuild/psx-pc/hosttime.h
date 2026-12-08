// [A]
/* hosttime.h - [A] psx-pc: the vertical blank count and the wait for a frame (hosttime.c) */
#ifndef HOSTTIME_H
#define HOSTTIME_H

extern int gVSync;

int VBlankCount(void);
void WaitFrame(int vblanks);
int FrameSwapInterval(void);

#endif // HOSTTIME_H
