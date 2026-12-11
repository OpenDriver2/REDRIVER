#include "driver.h"
/* IDA folder: GAME\SYSTEM.C, addresses 0x12498-0x5B7C0.
   Driver 1 PSX - CD file system, RNC unpacker and draw-buffer setup.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>
#include <SDL.h>

#include "../dr_types.h"
#include "../fs.h"       /* [A] REDRIVER2: FS_FixPathSlashes, gDataFolder */
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */
#include "Engine/3dfx/gfxinit.h"	/* [A] psx-pc: the frame on the PC device */
#include "D3DGlide/glide_gl.h"
#include "D3DGlide/glide_ptrs.h"
#include "../hosttime.h"	/* [A] psx-pc: WaitFrame */
#include "D3DGlide/system.h"
#include "game/draw2d.h"
#include "eax/pcsound.h"	/* [A] psx-pc: UpdateSound */
#include "shell.h"
#include <stdlib.h>

/* [A] Host file system, as in REDRIVER2's GAME/C/system.c */
char gDataFolder[64] = "DRIVER\\";
char g_CurrentLevelFileName[64];		/* [A] REDRIVER2: the level file loadsectorsPC reads */

/* The shared buffers (game/system.h). */
char *psx_ram;
char *_other_buffer;
char *_primTab1;
char *_primTab2;
SCRATCHPAD scratchpad;
#define MEMMAP_PTR(type, name, addr)	type name;
// [A] PsyQ startup variables (libsn, 0x943E8 and 0x943EC); main sets them, nothing reads them here.
unsigned int __stacksize;
unsigned int __ramsize;

#define MEMMAP_LIST \
	MEMMAP_PTR(char *, font_buffer, 0xF8600) \
	MEMMAP_PTR(char *, scratch_buffer_4k, 0x114600) \
	MEMMAP_PTR(char *, malloctab, 0x115600) \
	MEMMAP_PTR(char *, replay_buffer, 0x1AABBC) \
	MEMMAP_PTR(char *, denting_overlay_load_addr, 0x1F8BBC) \
	MEMMAP_PTR(char *, mladder_file, 0x1FE000)
MEMMAP_LIST
#undef MEMMAP_PTR

/* [A] psx-pc: the PSX RAM and the heap start on a 256-byte boundary, so the low byte of a pointer
   into them is the low byte of its PSX address (malloctab is 0x115600 on the PSX). FindSeated
   passes the low byte of seated_pedestrian (in the heap) to Random: without the alignment the
   pedestrians depended on where the linker put these buffers. */
#ifdef _MSC_VER
#define PSX_RAM_ALIGN	__declspec(align(256))
#else
#define PSX_RAM_ALIGN	__attribute__((aligned(256)))
#endif

// [A]
void InitMemoryMap(void)
{
	/* PSX RAM is 2 MiB; the buffers sit at their PSX offsets inside it. */
	static PSX_RAM_ALIGN char ram[0x200000];
	static char primtab1[PRIMTAB_SIZE], primtab2[PRIMTAB_SIZE];	/* LoadGameLevel loads a lump into primtab1 too */

	psx_ram = ram;
	_other_buffer = PSX_RAM(0xD0200);
	_primTab1 = primtab1;
	_primTab2 = primtab2;
#define MEMMAP_PTR(type, name, addr)	name = (type)PSX_RAM(addr);
	MEMMAP_LIST
#undef MEMMAP_PTR

	/* [A] as REDRIVER2: the heap is a buffer of its own, so a level that does not fit the PSX
	   heap (0x115600 - 0x1AABBC) does not overwrite replay_buffer and what is after it */
	{
		static PSX_RAM_ALIGN char heap[HOST_MALLOC_SIZE];

		malloctab = heap;
	}
}

/* Data owned by this file: the IDB types and initial values, in address order. */
/* the RNC unpacker's words, inside its code (UnpackRNC, Unpack) */
static int rncUnpackedSize;				/* 0x2613C */
static short rncBitBuffer;				/* 0x2678E */
static int rncOutputSize;				/* 0x26790 */
/* 0x86EC0 */
char *LevelFiles[8] =
{
	"LEVELS\\MIAMI.LEV", "LEVELS\\FRISCO.LEV", "LEVELS\\IVIEW.LEV", "LEVELS\\LA.LEV",
	"LEVELS\\FLAT.LEV", "LEVELS\\NEWYORK.LEV", "LEVELS\\TRAIN.LEV", "LEVELS\\CREDITS.LEV",
};
int DoNotSwap;							/* 0x96CB0 */
static int system_unused_97518;			/* 0x97518 */
// NOTE: guess, an unreferenced bss word between last and pad.c's padd (0x9752C); the owner file
// is ambiguous.
static int system_unused_97528;			/* 0x97528 */
XYPAIR citylumps[8][4];					/* 0xBE0A4 */

// [0x12498] [D]
int ClearMem(void *mem, int size)
{
	char *end;
	char *p;
	int *word;

	end = (char *)mem + size;
	p = (char *)mem;
	while ( ((unsigned int)p & 3) != 0 && p < end )
		*p++ = 0;
	word = (int *)p;
	while ( (char *)word <= end - 4 )
		*word++ = 0;
	p = (char *)word;
	while ( p < end )
		*p++ = 0;
	return p < end;
}

// [0x26140] [D]
int UnpackRNC(const char *src, char *dst)
{
	/* the RNC header's unpacked size word, read as is (lw 4($a0)) */
	rncUnpackedSize = *(int *)(src + 4);
	Unpack(src, dst);
	return rncUnpackedSize;
}

/* RNC method 2 bit stream: 8 bits, most significant first, refilled a byte at a time */
static unsigned char rncBitStream;	// [A]

// [A]
static int RncGetBits(const unsigned char **src, int count)
{
	int bits;
	int bit;

	bits = 0;
	while ( count-- )
	{
		bit = (rncBitStream & 0x80) != 0;
		rncBitStream <<= 1;
		if ( rncBitStream == 0 )
		{
			rncBitStream = *(*src)++;
			bit = (rncBitStream & 0x80) != 0;
			rncBitStream = (rncBitStream << 1) | 1;	/* sentinel */
		}
		bits = (bits << 1) + bit;
	}
	return bits;
}

// [A]
static int RncGetOffset(const unsigned char **src)
{
	int value;

	value = 0;
	if ( RncGetBits(src, 1) )
	{
		value = RncGetBits(src, 1);
		if ( RncGetBits(src, 1) )
		{
			value = value * 2 + 4 + RncGetBits(src, 1);
			if ( !RncGetBits(src, 1) )
				value = value * 2 + RncGetBits(src, 1);
		}
		else if ( value == 0 )
			value = RncGetBits(src, 1) + 2;
	}
	return (value << 8) + *(*src)++ + 1;
}

// [0x26194] [D] [A]
// NOTE: the original is hand-written MIPS asm (RNC method 2: packed data from src + 18,
// the first two bits skipped, ends on a zero-length match with a 0 bit). This is the
// REDRIVER2 RNCunpack2 decoder (ASM/rnc_2.c) with the same stream format; like the
// asm it has no size limits and stops on the end marker.
void Unpack(const char *src, char *dst)
{
	const unsigned char *in;
	unsigned char *out;
	int length;
	int offset;
	int i;

	rncOutputSize = *(int *)(src + 4);
	rncBitBuffer = 0;

	in = (const unsigned char *)src + 18;
	out = (unsigned char *)dst;

	rncBitStream = 0;
	RncGetBits(&in, 2);

	for ( ;; )
	{
		if ( !RncGetBits(&in, 1) )
		{
			/* literal byte */
			*out++ = *in++;
			continue;
		}

		length = 2;
		if ( !RncGetBits(&in, 1) )
		{
			length = 4 + RncGetBits(&in, 1);
			if ( RncGetBits(&in, 1) )
			{
				length = (length - 1) * 2 + RncGetBits(&in, 1);
				if ( length == 9 )
				{
					/* literal run of 12..72 bytes */
					length = (RncGetBits(&in, 4) + 3) * 4;
					for ( i = 0; i < length; i++ )
						*out++ = *in++;
					continue;
				}
			}
			offset = RncGetOffset(&in);
		}
		else if ( RncGetBits(&in, 1) )
		{
			if ( RncGetBits(&in, 1) )
			{
				length = *in++ + 8;
				if ( length == 8 )
				{
					/* zero length: end of the stream unless the next bit is set */
					if ( !RncGetBits(&in, 1) )
						break;
					continue;
				}
			}
			else
			{
				length = 3;
			}
			offset = RncGetOffset(&in);
		}
		else
		{
			offset = *in++ + 1;
		}

		/* copy the match byte by byte (it may overlap the output) */
		for ( i = 0; i < length; i++ )
		{
			*out = *(out - offset);
			out++;
		}
	}
}

// [0x503F4] [D] [A]
// NOTE: psx-pc: the host path of the psx-port build (the lump tables from the level files in
// gDataFolder) in place of the CD.
void Init_FileSystem(void)
{
	int i;

	// [A] PC: the lump tables come straight from the level files (as REDRIVER2 SetCityType);
	// the lump offsets stay relative to the file, loadsectorsPC reads g_CurrentLevelFileName.
	{
		char namebuffer[64];
		FILE *levFp;
		int found = 0;

		for ( i = 0; i < 8; i++ )
		{
			sprintf(namebuffer, "%s%s", gDataFolder, LevelFiles[i]);
			FS_FixPathSlashes(namebuffer);

			levFp = fopen(namebuffer, "rb");
			if ( levFp )
			{
				// skip LUMP type and size
				fseek(levFp, 8, SEEK_CUR);
				fread(citylumps[i], 1, sizeof(citylumps[i]), levFp);
				fclose(levFp);
				found++;
			}
		}

		if ( found == 8 )
			return;
	}
}

// loads whole file into buffer
// [0x50E28] [D] [A]
// NOTE: psx-pc: the host path of the psx-port build (gDataFolder) in place of
// the CD.
int Loadfile(char *name, char *addr)
{
	char namebuffer[64];
	int fileSize;

	sprintf(namebuffer, "%s%s", gDataFolder, name);
	FS_FixPathSlashes(namebuffer);

	FILE* fptr = fopen(namebuffer, "rb");
	if (fptr)
	{
		fseek(fptr, 0, SEEK_END);
		fileSize = ftell(fptr);

		fseek(fptr, 0, SEEK_SET);
		int numRead = fread(addr, 1, fileSize, fptr);

		fclose(fptr);

		return numRead;
	}

	return 0;
}

// loads file partially into buffer
// [0x50EC4] [D] [A]
// NOTE: psx-pc: the host path of the psx-port build (gDataFolder) in place of
// the CD.
int LoadfileSeg(char *name, char *addr, int offset, int loadsize)
{
	char namebuffer[64];
	int fileSize;

	sprintf(namebuffer, "%s%s", gDataFolder, name);
	FS_FixPathSlashes(namebuffer);

	FILE* fptr = fopen(namebuffer, "rb");
	if (fptr)
	{
		fseek(fptr, 0, SEEK_END);
		fileSize = ftell(fptr);

		if (loadsize == -1 || loadsize > fileSize)
			loadsize = fileSize;

		fseek(fptr, offset, SEEK_SET);
		int numRead = fread(addr, 1, loadsize, fptr);

		fclose(fptr);

		return numRead;
	}

	{
		char errPrint[1024];
		sprintf(errPrint, "Cannot open '%s'\n", namebuffer);
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "ERROR", errPrint, NULL);
	}
	return 0;
}


// [A] REDRIVER2: reads the sectors from the current level file
// NOTE: ShowLoading is in loadsectors: the spooler reads during the game, where the PSX one shows nothing.
int loadsectorsPC(char* addr, int sector, int nsectors)
{
	char namebuffer[64];

	if (g_CurrentLevelFileName[0] == 0)
		return 0;

	strcpy(namebuffer, g_CurrentLevelFileName);
	FS_FixPathSlashes(namebuffer);

	FILE* fp = fopen(namebuffer, "rb");

	if (fp)
	{
		// constrain nsectors to the maximum that can be read from the file
		int maxSectors;
		fseek(fp, 0, SEEK_END);
		maxSectors = (ftell(fp) - (sector * CDSECTOR_SIZE)) / CDSECTOR_SIZE;
		nsectors = MIN(nsectors, maxSectors);

		fseek(fp, sector * CDSECTOR_SIZE, SEEK_SET);
		fread(addr, CDSECTOR_SIZE, nsectors, fp);

		fclose(fp);
		return 1;
	}

	char errPrint[512];
	sprintf(errPrint, "loadsectorsPC: failed to open '%s'\n", namebuffer);
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "ERROR", errPrint, NULL);
	return 0;
}

// [0x512FC] [D] [A]
// NOTE: psx-pc: the sectors come from the level file (loadsectorsPC) in place of the CD.
void loadsectors(char *addr, int sector, int nsectors)
{
	loadsectorsPC(addr, sector, nsectors);
	ShowLoading();
}


// [A]
// psx-pc: -screenshot <file> <frame> (host_main.c): the frame shown as number <frame> into a 24 bit
// BMP, for checks without looking.
char gScreenshotFile[128];
int gScreenshotFrame = -1;
static int frames_shown;
static int keep_last_frame;		// CopyFrameBuffer: the next frame starts from the last one shown

// [A]
static void SaveScreenshot(const char *filename)
{
	LFB_INFO info;
	FILE *fp;
	unsigned char header[54];
	unsigned char *row;
	unsigned char *src;
	int width;
	int height;
	int stride;
	int x;
	int y;

	if (!grLfbLock(GR_BUFFER_BACKBUFFER, &info))
		return;

	width = display_width;
	height = display_height;
	stride = (width * 3 + 3) & ~3;

	fp = fopen(filename, "wb");
	row = (unsigned char *)malloc(stride);

	if (fp && row)
	{
		memset(header, 0, sizeof(header));
		header[0] = 'B';
		header[1] = 'M';
		*(int *)&header[2] = 54 + stride * height;
		*(int *)&header[10] = 54;
		*(int *)&header[14] = 40;
		*(int *)&header[18] = width;
		*(int *)&header[22] = height;
		*(short *)&header[26] = 1;
		*(short *)&header[28] = 24;
		*(int *)&header[34] = stride * height;
		fwrite(header, 1, sizeof(header), fp);

		memset(row, 0, stride);

		// the lock gives B, G, R, 0 with the top row first; a BMP starts at the bottom
		for (y = height - 1; y >= 0; y--)
		{
			src = (unsigned char *)info.info.lfbPtr + y * info.info.strideInBytes;

			for (x = 0; x < width; x++)
			{
				row[x * 3 + 0] = src[x * 4 + 0];
				row[x * 3 + 1] = src[x * 4 + 1];
				row[x * 3 + 2] = src[x * 4 + 2];
			}

			fwrite(row, 1, stride, fp);
		}

		printInfo("screenshot: %s (frame %d)\n", filename, frames_shown);
	}

	if (fp)
		fclose(fp);

	free(row);

	gr_LfbUnlock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER);
}

// [A]
// NOTE: [A] psx-pc: frame: the sound of the frame too (UpdateSound); the in-between frame
// (game/interp.c ShowInterpFrame) leaves it out.
static void ShowGameFrame(int frame)
{
	int kept;

	if (frame)
		UpdateSound();

	kept = keep_last_frame;

	if (gl_IsActive())
	{
		if (keep_last_frame)
		{
			keep_last_frame = 0;
			gl_CopyFrontToBack();
		}

		D2_DrawFrame();

		if (gScreenshotFile[0] && frames_shown == gScreenshotFrame)
			SaveScreenshot(gScreenshotFile);

		frames_shown++;
		EndOfFrame();
	}

	if (gWindow)
		HandleWinMessages();

	/* [A] psx-pc: the game display takes the size of the window (shell.c) */
	if (gl_IsActive())
		FollowWindowSize(kept);

	if (gl_IsActive())
		StartOfFrame();
}

// [0x513D4] [D] [A]
// NOTE: [A] psx-pc: the frame is finished and shown on the PC device: the world, the effects and
// the sky went to Glide as they were drawn (depth buffer); the last frame shown is copied back
// first when CopyFrameBuffer asked (Fast Forward), then the 2D of the frame (game/draw2d.c
// D2_DrawFrame, in the order of the PSX ordering table) is drawn, the frame is shown
// (EndOfFrame), the window events are read and the next frame is cleared (StartOfFrame). The PSX
// double buffer and ordering table (MPBuff, current, last, PutDispEnv / PutDrawEnv, DrawOTag /
// ClearOTagR) are left out; the PC device has its own.
// NOTE: [A] psx-pc: no FadingScreen / gSkipPresent test yet (FadeGameScreen waits for the PC
// drawing of the fades)
// NOTE: [A] psx-pc: the PC sound once a frame (UpdateSound, eax/pcsound.c: the listener at the
// camera, the channel settings of the frame)
// NOTE: [A] psx-pc: the body is ShowGameFrame, shared with the in-between frame (ShowInterpFrame)
void SwapDrawBuffers(void)
{
	ShowGameFrame(1);
}

// [A]
// NOTE: [A] psx-pc: the in-between frame of game/interp.c, shown as SwapDrawBuffers shows the game's
// but without the sound of a frame of the game
void ShowInterpFrame(void)
{
	ShowGameFrame(0);
}

// [A]
// NOTE: [A] psx-pc: a frame of the 2D only (the frontend, the loading screens: the PSX VSync(0),
// PutDispEnv / PutDrawEnv and DrawOTag of their loops) shown as SwapDrawBuffers shows the game's;
// vsync: after the next vertical blank, with the vertical blank callback of the PSX sound
// (VsyncProc); keep: drawn over the last frame shown (the PSX buffer was not cleared).
void ShowFrame2D(int vsync, int keep)
{
	D2_End();

	if (keep)
		keep_last_frame = 1;

	if (vsync)
	{
		WaitFrame(1);
		VsyncProc();
	}

	SwapDrawBuffers();
}

// [0x51540] [D] [A]
// NOTE: [A] psx-pc: the 2D drawing is on the game's 512 x 240 screen (D2_SetScreenSize), over the
// viewport of the 3D; the PSX draw and display envs are left out.
void SetupDrawBuffer(void)
{
	D2_SetScreenSize(512, 240, D2_OVER_VIEWPORT);
}

// [0x5B70C] [D] [A]
// NOTE: [A] psx-pc: the next frame starts from the last one shown (keep_last_frame: copied back
// by SwapDrawBuffers before the 2D), as the MoveImage of the display buffer into the draw buffer
// did; Fast Forward draws only its text.
void CopyFrameBuffer(void)
{
	keep_last_frame = 1;
}
