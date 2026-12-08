// [A]
/*
 * hosttime.c - [A] psx-pc: the vertical blank count (the PSX VSync(-1)) and the wait for a frame
 *
 * Not an original file. SDL_GetTicks as the PC time.c (the C clock() can not be used: the game
 * has a variable named clock).
 *
 * A frame is 1 or 2 vertical blanks of 60 Hz long. A timer alone drifts against the display, and
 * when the frames come close to its refresh they stay for 1 or 3 refreshes instead of 2. On a
 * display of 60 Hz or a multiple the timer follows the refreshes the desktop compositor (DWM) tells,
 * and the frames come between two of them. A swap interval of 2 is no way: the driver queues frames.
 */

#include <windows.h>
#include <dwmapi.h>
#include <SDL.h>

#include "hosttime.h"

#define VBLANK_RATE			60.0
#define RATE_TOLERANCE		0.01	// 59.94 Hz is 60
#define FRAME_PHASE			0.4		// where between two refreshes a frame comes; the drawing left and the GPU need some time

int gVSync = 1;						// config.ini [render] vsync

static int swap_interval;			// of the next buffer swap
static double frame_time;			// when the last frame was due, in performance counter ticks

// [A]
// NOTE: the count of 60 Hz vertical blanks since SDL started.
int VBlankCount(void)
{
	return (int)((unsigned long long)SDL_GetTicks() * 60 / 1000);
}

// [A]
// The time of a refresh of the display and the ticks between two. Returns the refreshes in a 60 Hz
// vertical blank, 0 when they do not fit or are not known.
// NOTE: the DWM tells them for the primary display only.
static int GetDisplayRefresh(double freq, double *time, double *period)
{
	DWM_TIMING_INFO info;
	double rate;
	int refreshes;

	memset(&info, 0, sizeof(info));
	info.cbSize = sizeof(info);

	if (FAILED(DwmGetCompositionTimingInfo(NULL, &info)) || info.qpcRefreshPeriod == 0)
		return 0;

	*time = (double)info.qpcVBlank;
	*period = (double)info.qpcRefreshPeriod;

	rate = freq / *period / VBLANK_RATE;
	refreshes = (int)(rate + 0.5);

	if (SDL_fabs(rate - refreshes) > refreshes * RATE_TOLERANCE)
		return 0;

	return refreshes;
}

// [A]
// Waits until the frame that follows the last one by vblanks 60 Hz vertical blanks is due (the PSX
// VSync(0): 1). Called right before the frame is shown.
void WaitFrame(int vblanks)
{
	double freq;
	double now;
	double length;
	double refresh;
	double period;
	double offset;
	int refreshes;

	freq = (double)SDL_GetPerformanceFrequency();
	now = (double)SDL_GetPerformanceCounter();
	length = freq * vblanks / VBLANK_RATE;
	refreshes = gVSync ? GetDisplayRefresh(freq, &refresh, &period) : 0;

	if (refreshes)
		length = period * refreshes * vblanks;

	frame_time += length;

	// the next frames make up for a late one, but not for a long stop (loading)
	if (frame_time + length < now)
		frame_time = now;

	// to the nearest FRAME_PHASE
	if (refreshes)
	{
		offset = (refresh - frame_time) / period + FRAME_PHASE;
		frame_time += (offset - SDL_floor(offset + 0.5)) * period;
	}

	while (now < frame_time)
	{
		// SDL_Delay may take a millisecond more
		if (frame_time - now > freq / 500.0)
			SDL_Delay(1);

		now = (double)SDL_GetPerformanceCounter();
	}

	swap_interval = gVSync;
}

// [A]
// The swap interval of this frame; 0 for a frame shown without WaitFrame.
int FrameSwapInterval(void)
{
	int interval;

	interval = swap_interval;
	swap_interval = 0;

	return interval;
}
