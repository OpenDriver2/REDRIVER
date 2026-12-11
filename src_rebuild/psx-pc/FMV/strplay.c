#include "driver.h"
/*
 * FMV/strplay.c - [A] psx-pc: the videos of the PSX, STR files
 *
 * Not an original file. In place of the player of the PSX, the program NFMV.EXE (PFMV.EXE on the PAL
 * disc) that PlayRender (game/fmv.c) loads and runs: its loop, with the CD, the MDEC and the display
 * replaced. The pictures are decoded by Engine/mdec.c, the sound is the XA stream (eax/alstream.cpp)
 * on the same file.
 *
 * The file is one of raw CD sectors (RIFF CDXA), as the XA files. The CD reads 150 of them a second, and
 * that is the clock of both: the sound sectors are spread so that each comes when the last one has
 * played, and a frame is shown when the CD has got to it. A frame is a few sectors of 2016 bytes of its
 * bitstream, each after a header of 32.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL.h>

#include "D3DGlide/glide_gl.h"
#include "Engine/mdec.h"
#include "FMV/strplay.h"
#include "eax/alstream.h"
#include "hosttime.h"
#include "input.h"
#include "shell.h"

#define RIFF_HEADER_SIZE	44
#define SECTOR_SIZE			2352
#define SECTOR_SUBMODE		18			// the sub-header byte
#define SUBMODE_AUDIO		0x04
#define SECTOR_DATA			24
#define SECTOR_RATE			150.0		// a second, the CD at double speed

#define STR_ID				0x0160
#define STR_TYPE_MDEC		0x8001
#define STR_HEADER_SIZE		32
#define STR_CHUNK_SIZE		2016
#define STR_MAX_CHUNKS		32
#define STR_MAX_WIDTH		640
#define STR_MAX_HEIGHT		512

#define STR_AUDIO_CHANNEL	1			// of all the videos

#define VOLUME_MAX			127
#define VOLUME_FADE			8			// a frame, after a button was pressed

// a frame this late (seconds) is not decoded, the next one is due as well
#define MAX_LATE			0.05

// NOTE: the PSX player takes cross and select; start and triangle (Escape) are added, as the PC player
// takes Escape and any button of the controller
#define SKIP_BUTTONS		(MPAD_CROSS | MPAD_SELECT | MPAD_START | MPAD_TRIANGLE)

typedef struct STR_VIDEO
{
	FILE *file;
	int sector;					// the next one
	int start;					// the first sector of the frame
	int frame;					// its number, from 1
	int size;					// its bytes in data
	int width;
	int height;
	unsigned char data[STR_MAX_CHUNKS * STR_CHUNK_SIZE];
} STR_VIDEO;

static STR_VIDEO str_video;

// [A]
static int Get16(const unsigned char *data)
{
	return data[0] | (data[1] << 8);
}

// [A]
// The sectors up to the end of the next whole frame; 0: the end of the file.
static int ReadFrame(STR_VIDEO *video)
{
	unsigned char sector[SECTOR_SIZE];
	const unsigned char *header;
	int chunk;
	int chunks;
	int next;

	next = 0;

	while (fread(sector, SECTOR_SIZE, 1, video->file) == 1)
	{
		video->sector++;
		header = sector + SECTOR_DATA;

		if ((sector[SECTOR_SUBMODE] & SUBMODE_AUDIO) || Get16(header) != STR_ID || Get16(header + 2) != STR_TYPE_MDEC)
			continue;

		chunk = Get16(header + 4);
		chunks = Get16(header + 6);

		if (chunk == 0)
		{
			video->start = video->sector - 1;
			video->frame = Get16(header + 8) | (Get16(header + 10) << 16);
			video->width = Get16(header + 16);
			video->height = Get16(header + 18);
			next = 0;
		}

		// the rest of a frame with a sector missing is passed over
		if (chunk != next || chunks > STR_MAX_CHUNKS)
		{
			next = -1;
			continue;
		}

		memcpy(video->data + chunk * STR_CHUNK_SIZE, header + STR_HEADER_SIZE, STR_CHUNK_SIZE);
		next++;

		if (next == chunks)
		{
			video->size = chunks * STR_CHUNK_SIZE;
			return 1;
		}
	}

	return 0;
}

// [A]
// The buttons of the menus that are down.
static int ReadButtons(void)
{
	PADRAW raw;

	HandleWinMessages();
	Input_ReadPad(&raw, 1);

	return (unsigned short)~((raw.buttons[0] << 8) | raw.buttons[1]);
}

// [A]
static int OpenVideo(STR_VIDEO *video, const char *filename)
{
	unsigned char header[RIFF_HEADER_SIZE];

	video->sector = 0;
	video->file = fopen(filename, "rb");

	if (video->file == NULL)
		return 0;

	if (fread(header, sizeof(header), 1, video->file) == 1 && memcmp(header, "RIFF", 4) == 0 &&
		memcmp(header + 8, "CDXA", 4) == 0 && ReadFrame(video))
	{
		if (video->width > 0 && video->width <= STR_MAX_WIDTH && (video->width & 15) == 0 &&
			video->height > 0 && video->height <= STR_MAX_HEIGHT && (video->height & 15) == 0)
		{
			return 1;
		}
	}

	printWarning("PlaySTR: %s is not an STR file of raw sectors\n", filename);

	fclose(video->file);
	return 0;
}

// [A]
int PlaySTR(const char *filename, int lines, int last, int keep)
{
	STR_VIDEO *video;
	unsigned char *picture;
	Uint64 start;
	double freq;
	double late;
	int width, height;
	int buttons, oldButtons;
	int skipped;
	int volume;

	video = &str_video;

	if (!gl_IsActive() || !OpenVideo(video, filename))
		return 0;

	width = video->width;
	height = video->height;
	picture = (unsigned char *)malloc(width * height * 4);

	if (picture == NULL || !gl_StartVideo(width, height))
	{
		free(picture);
		fclose(video->file);
		return 0;
	}

	memset(picture, 0, width * height * 4);

	volume = VOLUME_MAX;
	skipped = 0;
	oldButtons = ReadButtons();		// one that is still down from the menu does not count

	// the sound of the video at the effects volume, as the speech of the XA stream (XASpeechVolume)
	XAStream_SetVolume(XASpeechVolume());
	XAStream_Play(filename, STR_AUDIO_CHANNEL);

	freq = (double)SDL_GetPerformanceFrequency();
	start = SDL_GetPerformanceCounter();

	do
	{
		if (video->frame > last || video->width != width || video->height != height)
			break;

		for (;;)
		{
			buttons = ReadButtons();

			if (buttons & ~oldButtons & SKIP_BUTTONS)
				skipped = 1;

			oldButtons = buttons;

			late = (double)(SDL_GetPerformanceCounter() - start) / freq - video->start / SECTOR_RATE;

			if (late >= 0.0)
				break;

			SDL_Delay(1);
		}

		// the video goes on while the sound fades out, as on the PSX
		if (skipped)
		{
			volume -= VOLUME_FADE;

			if (volume <= 0)
				break;

			XAStream_SetVolume(volume / (float)VOLUME_MAX * XASpeechVolume());
		}

		if (late < MAX_LATE)
		{
			DecodeMdecFrame(video->data, video->size, width, height, picture);
			gl_ShowVideoFrame(picture, lines, gVSync);
		}
	} while (ReadFrame(video));

	XAStream_SetVolume(0.0f);
	XAStream_Stop();

	gl_StopVideo(keep);

	free(picture);
	fclose(video->file);

	ReadInput();		// the button that ended the video is no new one for the game

	return 1;
}
