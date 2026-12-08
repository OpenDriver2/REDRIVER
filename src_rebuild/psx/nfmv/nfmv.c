#include "driver.h"
/* Driver 1 PSX - the FMV player, NFMV\NFMV.EXE.
   A program of its own on the CD, that PlayRender (game/fmv.c) loads over the game and runs.
   The PSX build still does so; the host build has its code here and calls NFMV_Main.
   Decompiled from NFMV.EXE (addresses 0x80100AD8-0x80101F54, not in the game's IDB).
   NOTE: the program has no symbols, all names here are ours. */

#ifndef PSX

#include <libpress.h>

#include "nfmv.h"

#define NFMV_NUM_RENDERS	75
#define NFMV_FRAMES_DEFAULT	4305
#define NFMV_LAST_DEFAULT	65			/* renders 0..65 get NFMV_FRAMES_DEFAULT first */
#define NFMV_FRAMES_SPARE	3			/* frames left out at the end */

/* the renders after which the last frame stays on the screen, while the game plays its XA speech */
#define NFMV_KEEP_FIRST		50
#define NFMV_KEEP_LAST		62

#define STR_WIDTH			320
#define STR_HEIGHT			176
#define STR_TOP				32
#define STR_SCREEN_HEIGHT	240
#define STR_SLICE_WIDTH		16
#define STR_VOLUME			127
#define STR_FADE_STEP		8
#define STR_VLC_SIZE		132096		/* a frame of run / level data, bytes */
#define STR_RING_SECTORS	64
#define STR_RING_SIZE		(STR_RING_SECTORS * 2048)
#define STR_RETRIES			5
#define STR_READ_RETRIES	6
#define STR_NEXT_TIMEOUT	30			/* [A] vblanks */

/* results of PlaySTR */
#define STR_PLAYED			1
#define STR_SKIPPED			2
#define STR_ERROR			3

#define DECDCT_16BIT_STP	2
#define DECDCT_24BIT_STP	3

#define NFMV_PAD_SIZE		34
#define NFMV_PAD_NONE		0xFF
#define NFMV_PAD_DIGITAL	4
#define NFMV_PAD_ANALOG		7
#define NFMV_PAD_INTERVAL	50			/* vblanks between two looks for pads */
#define NFMV_PAD_SELECT		0x0001
#define NFMV_PAD_CROSS		0x4000

/* 0x80112868 */
typedef struct STR_ARGS
{
	char *name;
	short rgb24;
	short clear;			/* clear the screens also in 16 bit */
	short screenWidth;
	short x, y, w, h;
	int lastFrame;
	int vlcSize;			/* 0: STR_VLC_SIZE */
	short volume;
} STR_ARGS;

/* 0x801268A8 */
typedef struct STR_STATE
{
	short rgb24;
	short screenWidth;
	short x, y, w, h;
	int lastFrame;
	short volume;
	int frameCount;			/* frames read */
	RECT16 rect[2];			/* the picture in VRAM, w and x in 16 bit pixels */
	RECT16 slice;
	short done;				/* the last frame came */
	volatile short isDecoded;
	short rectId;
	short vlcId;
	short imageId;
	u_long *vlc[2];
	u_long *image[2];
	DISPENV disp[2];
} STR_STATE;

static STR_ARGS strArgs = { NULL, 1, 0, STR_WIDTH, 0, STR_TOP, STR_WIDTH, STR_HEIGHT, 0, 0, STR_VOLUME };
static STR_STATE str;

static int renderFrames[NFMV_NUM_RENDERS];	/* 0x80126778 */
static int renderNumber;
static int vblankCount;

static unsigned char padBuffer[2][NFMV_PAD_SIZE];	/* 0x80126920 */
static short padsFound;					/* bit 0: pad 1, bit 1: pad 2 */
static short padUsed;

/* NOTE: the original uses the memory behind the program (0x801268E4 on) */
static u_long strMemory[(2 * STR_VLC_SIZE + 2 * STR_SLICE_WIDTH * STR_HEIGHT * 3 + STR_RING_SIZE) / sizeof(u_long)];
static u_long *strMemoryFree;

// [0x80101D60] [D]
static u_long *StrAlloc(int size)
{
	u_long *result;

	result = strMemoryFree;

	if ((size & 3) != 0)
		size = (size + 4) & ~3;

	strMemoryFree += size / sizeof(u_long);
	return result;
}

// [0x80101E00] [D]
static void FindPads(void)
{
	padsFound = 0;

	if (padBuffer[0][0] != NFMV_PAD_NONE && padBuffer[0][1] >> 4 == NFMV_PAD_DIGITAL)
		padsFound |= 1;

	if (padBuffer[0][0] != NFMV_PAD_NONE && padBuffer[0][1] >> 4 == NFMV_PAD_ANALOG)
		padsFound |= 1;

	if (padBuffer[1][0] != NFMV_PAD_NONE && padBuffer[1][1] >> 4 == NFMV_PAD_DIGITAL)
		padsFound |= 2;

	/* NOTE: 1 also in the original: an analog pad 2 alone does not work */
	if (padBuffer[1][0] != NFMV_PAD_NONE && padBuffer[1][1] >> 4 == NFMV_PAD_ANALOG)
		padsFound |= 1;

	if (padsFound == 3 || padsFound == 1)
		padUsed = 0;
	else if (padsFound == 2)
		padUsed = 1;
}

// [0x80101F54] [D]
static int IsPadPressed(int buttons)
{
	const unsigned char *pad;

	if (padsFound == 0)
		return 0;

	pad = padBuffer[padUsed];
	return ((pad[2] | (pad[3] << 8)) & buttons) == 0;
}

// [0x80101D88] [D] [A]
// NOTE: [A] PsyCross fills the pad buffers only when asked.
static void InitPads(void)
{
	PadInitDirect(padBuffer[0], padBuffer[1]);
	PadStartCom();
	VSync(0);
	PsyX_UpdateInput();
	FindPads();
}

// [0x80101DD8] [D]
static void StopPads(void)
{
	PadStopCom();
	padsFound = 0;
	padUsed = 0;
}

// [0x80100DF8] [D] [A]
// NOTE: [A] PsyCross fills the pad buffers only when asked.
static int IsSkipPressed(void)
{
	PsyX_UpdateInput();

	if (IsPadPressed(NFMV_PAD_CROSS))
		return 1;

	return IsPadPressed(NFMV_PAD_SELECT);
}

// [0x80101D0C] [D]
// the width of pixels of the movie in 16 bit pixels of VRAM
static int StrVramWidth(int width)
{
	if (str.rgb24)
		return (3 * width) >> 1;

	return width;
}

// [0x80101D40] [D]
static int StrDecodeMode(void)
{
	return str.rgb24 ? DECDCT_24BIT_STP : DECDCT_16BIT_STP;
}

// [0x80101CA0] [D]
// the size of a slice in words
static int StrSliceSize(void)
{
	int blocks;

	blocks = (str.h - 1) / 16 + 1;
	return str.rgb24 ? 192 * blocks : 128 * blocks;
}

// [0x801014C0] [D]
// DecDCTout callback: a slice of the frame is decoded
static void StrSliceDecoded(void)
{
	if (str.rgb24 && StCdIntrFlag)
	{
		StCdInterrupt();
		StCdIntrFlag = 0;
	}

	LoadImage(&str.slice, str.image[str.imageId]);
	str.slice.x += str.slice.w;
	str.imageId ^= 1;

	if (str.slice.x < str.rect[str.rectId].x + str.rect[str.rectId].w)
		DecDCTout(str.image[str.imageId], StrSliceSize());
	else
		str.isDecoded = 1;
}

// [0x80101958] [D]
static void StrClearScreens(void)
{
	RECT16 rect;

	rect.x = 0;
	rect.y = 0;
	rect.w = StrVramWidth(str.screenWidth);
	rect.h = STR_SCREEN_HEIGHT;
	ClearImage(&rect, 0, 0, 0);
	rect.y = STR_SCREEN_HEIGHT;
	ClearImage(&rect, 0, 0, 0);
}

// [0x801015CC] [D]
static void StrInit(STR_ARGS *args)
{
	int vlcSize;
	int imageSize;
	int i;

	str.rgb24 = args->rgb24;
	str.screenWidth = args->screenWidth;
	str.x = args->x;
	str.y = args->y;
	str.w = args->w;
	str.h = args->h;
	str.lastFrame = args->lastFrame;
	str.volume = args->volume;
	str.frameCount = 0;
	str.done = 0;
	str.isDecoded = 0;
	str.rectId = 0;
	str.vlcId = 0;
	str.imageId = 0;

	/* each one shows the buffer that is not drawn to */
	SetDefDispEnv(&str.disp[0], 0, STR_SCREEN_HEIGHT, args->screenWidth, STR_SCREEN_HEIGHT);
	SetDefDispEnv(&str.disp[1], 0, 0, args->screenWidth, STR_SCREEN_HEIGHT);

	for (i = 0; i < 2; i++)
	{
		str.disp[i].screen.x = 0;
		str.disp[i].screen.y = 0;
		str.disp[i].screen.w = 0;
		str.disp[i].screen.h = STR_SCREEN_HEIGHT;
		str.disp[i].isrgb24 = args->rgb24 == 1;
	}

	if (args->clear || str.rgb24)
		StrClearScreens();

	VSync(0);
	PutDispEnv(&str.disp[str.rectId]);

	for (i = 0; i < 2; i++)
	{
		str.rect[i].x = StrVramWidth(args->x);
		str.rect[i].y = args->y + i * STR_SCREEN_HEIGHT;
		str.rect[i].w = StrVramWidth(args->w);
		str.rect[i].h = args->h;
	}

	str.slice = str.rect[str.rectId];
	str.slice.w = StrVramWidth(STR_SLICE_WIDTH);

	vlcSize = args->vlcSize ? args->vlcSize : STR_VLC_SIZE;
	str.vlc[0] = StrAlloc(vlcSize);
	str.vlc[1] = StrAlloc(vlcSize);

	imageSize = STR_SLICE_WIDTH * args->h * (str.rgb24 ? 3 : 2);
	str.image[0] = StrAlloc(imageSize);
	str.image[1] = StrAlloc(imageSize);

	DecDCTReset(0);
	DecDCTvlcSize(0);
	DecDCToutCallback(StrSliceDecoded);

	StSetRing(StrAlloc(STR_RING_SIZE), STR_RING_SECTORS);
	StSetStream(str.rgb24, 0, 0xFFFFFFFF, 0, 0);
	SsSetSerialVol(0, str.volume, str.volume);
}

// [0x80101904] [D]
static void StrStop(void)
{
	StUnSetRing();
	CdControlB(CdlPause, 0, 0);
	DecDCToutCallback(0);
	SsSetSerialVol(0, 0, 0);
}

// [0x801019C8] [D]
// starts the read; 0: the CD does not answer
static int StrStartRead(CdlLOC *loc)
{
	int seeks;
	int reads;

	seeks = 0;
	reads = 0;

	for (;;)
	{
		while (CdControl(CdlSeekL, (u_char *)loc, 0) == 0)
		{
			if (++seeks == STR_RETRIES)
				return 0;
		}

		seeks = 0;

		if (++reads == STR_READ_RETRIES)
			return 0;

		if (CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT) != 0)
			return 1;
	}
}

// [0x80101A7C] [D] [A]
// waits for the next frame; NULL: none came
// NOTE: [A] the original tries 0x800000 times; the host build waits for a time, and sleeps meanwhile.
// Some movies have fewer frames than renderFrames says. The PSX then reads on into the next file, whose
// first frame number ends the movie; without a CD image the read ends with the file.
static u_long *StrNext(void)
{
	u_long *frame;
	u_long *headerData;
	StHEADER *header;
	int start;
	int isReading;

	start = VSync(-1);

	for (;;)
	{
		isReading = CdStatus() & CdlStatRead;		/* before StGetNext: the last frame may come between */

		if (StGetNext(&frame, &headerData) == 0)
			break;

		if (!isReading)
		{
			str.done = 1;
			return NULL;
		}

		if (VSync(-1) - start > STR_NEXT_TIMEOUT)
			return NULL;

		SDL_Delay(1);
	}

	header = (StHEADER *)headerData;
	str.frameCount++;

	/* unsigned, as the original: without a last frame (-3) the movie plays to its end */
	if (header->frameCount > (unsigned int)str.lastFrame ||
		header->frameCount < (unsigned int)str.frameCount ||
		header->width != str.w || header->height != str.h)
	{
		str.done = 1;
	}

	return frame;
}

// [0x80101B48] [D]
static void StrUnpack(u_long *frame)
{
	if (frame == NULL)
		return;

	str.vlcId ^= 1;
	DecDCTvlc(frame, str.vlc[str.vlcId]);
	StFreeRing(frame);
}

// [0x80101BB0] [D] [A]
// waits until the frame is decoded, and changes the buffers
// NOTE: [A] the original waits for the interrupts; PsyCross decodes in DecDCToutSync.
static void StrSync(void)
{
	DecDCToutSync(0);

	str.isDecoded = 0;
	str.rectId ^= 1;
	str.slice.x = str.rect[str.rectId].x;
	str.slice.y = str.rect[str.rectId].y;
}

// [0x80101C3C] [D]
static int StrFade(short *volume)
{
	*volume -= STR_FADE_STEP;

	if (*volume < 0)
		*volume = 0;

	SsSetSerialVol(0, *volume, *volume);
	return *volume == 0 ? STR_SKIPPED : 0;
}

// [0x8010127C] [D]
static int PlaySTR(STR_ARGS *args, int (*isSkipped)(void))
{
	CdlFILE file;
	u_long *frame;
	short fade;
	int failures;
	int result;

	fade = 0;
	result = 0;

	if (CdSearchFile(&file, args->name) == NULL)
		return STR_ERROR;

	StrInit(args);

	if (StrStartRead(&file.pos) == 0)
	{
		StrStop();
		return STR_ERROR;
	}

	failures = 0;

	while ((frame = StrNext()) == NULL)
	{
		if (++failures == STR_RETRIES || str.done)
		{
			StrStop();
			return STR_ERROR;
		}
	}

	StrUnpack(frame);
	failures = 0;

	while (!str.done && result == 0)
	{
		DecDCTin(str.vlc[str.vlcId], StrDecodeMode());
		DecDCTout(str.image[str.imageId], StrSliceSize());

		frame = StrNext();

		if (frame != NULL)
			failures = 0;
		else if (++failures == STR_RETRIES)
			result = STR_ERROR;

		StrUnpack(frame);

		if (fade == 0 && isSkipped())
			fade = str.volume;

		/* NOTE: as the original, this overwrites an error */
		if (fade != 0)
			result = StrFade(&fade);

		StrSync();
		DrawSync(0);
		VSync(0);
		PutDispEnv(&str.disp[str.rectId]);
	}

	StrStop();

	return str.done ? STR_PLAYED : result;
}

// [0x80100C80] [D]
static void InitRenderFrames(void)
{
	int i;

	for (i = NFMV_LAST_DEFAULT; i >= 0; i--)
		renderFrames[i] = NFMV_FRAMES_DEFAULT;

	renderFrames[0] = 5146;
	renderFrames[1] = 3200;
	renderFrames[5] = 1850;
	renderFrames[6] = 1740;
	renderFrames[7] = 2070;
	renderFrames[8] = 2200;
	renderFrames[9] = 450;
	renderFrames[10] = 1260;
	renderFrames[11] = 1950;
	renderFrames[14] = 2050;
	renderFrames[15] = 2220;
	renderFrames[16] = 1840;
	renderFrames[19] = 1300;
	renderFrames[20] = 817;
	renderFrames[21] = 2006;
	renderFrames[22] = 1875;
	renderFrames[24] = 499;
	renderFrames[25] = 510;
	renderFrames[30] = 735;
	renderFrames[31] = 419;
	renderFrames[33] = 560;
	renderFrames[35] = 320;
	renderFrames[37] = 690;
	renderFrames[39] = 552;
	renderFrames[43] = 360;
	renderFrames[44] = 602;
	renderFrames[45] = 350;
	renderFrames[51] = 185;
	renderFrames[2] = 1500;
	renderFrames[3] = 1500;
	renderFrames[17] = 938;
	renderFrames[18] = 938;
	renderFrames[36] = 938;
	renderFrames[55] = 200;
	renderFrames[57] = 200;
	renderFrames[58] = 200;
	renderFrames[59] = 475;
	renderFrames[60] = 475;
	renderFrames[62] = 475;
	renderFrames[64] = 160;
	renderFrames[65] = 660;
	renderFrames[73] = 2284;
	renderFrames[70] = 1500;
	renderFrames[71] = 1500;
	renderFrames[72] = 1500;
	renderFrames[74] = 2500;
}

// [0x80101160] [D]
static void NfmvVSyncProc(void)
{
	vblankCount++;

	if (vblankCount % NFMV_PAD_INTERVAL == 0)
		FindPads();
}

// [0x80100E4C] [D] [A]
// NOTE: [A] of the sound setup (0x80100FB8, LIBSND) the host build needs only SpuInit. The frames are
// shown without the swap interval, VSync keeps their time: the two waits together could be longer
// than a frame. The keys are those of the menus.
static void NfmvInit(void)
{
	ResetCallback();
	ResetGraph(0);
	SetGraphDebug(0);
	CdInit();
	InitGeom();
	SwitchMappings(1);
	InitPads();
	SpuInit();
	PsyX_EnableSwapInterval(0);
	VSyncCallback(NfmvVSyncProc);
}

// [0x801011C4] [D]
static void NfmvClearVram(void)
{
	RECT16 rect;
	int i;

	for (i = 0; i < 4; i++)
	{
		rect.x = (i & 1) * 512;
		rect.y = (i >> 1) * 256;
		rect.w = 512;
		rect.h = 256;
		ClearImage(&rect, 0, 0, 0);
	}

	DrawSync(0);
}

// [0x801010B4] [D] [A]
// NOTE: [A] SpuQuit in place of the LIBSND shutdown.
static void NfmvShutdown(void)
{
	const int keepPicture = renderNumber >= NFMV_KEEP_FIRST && renderNumber <= NFMV_KEEP_LAST;

	if (!keepPicture)
		SetDispMask(0);

	VSyncCallback(0);
	SpuQuit();
	PsyX_EnableSwapInterval(1);
	StopCallback();
	StopPads();

	if (!keepPicture)
		ResetGraph(3);
}

// [0x80100B14] [D] [A]
// NOTE: [A] the 16 bit screens with the debug font (0x80100EA8) are left out, nothing is printed.
void NFMV_Main(int render)
{
	char name[40];

	if (render < 0 || render >= NFMV_NUM_RENDERS)
		return;

	strMemoryFree = strMemory;		/* [A] the original is loaded anew each time */
	vblankCount = 0;

	NfmvInit();
	NfmvClearVram();
	InitRenderFrames();
	SetDispMask(1);

	renderNumber = render;
	sprintf(name, "\\DRIVER\\NFMV\\%d\\RENDER%d.STR;1", render / 10, render);
	strArgs.name = name;
	strArgs.rgb24 = 1;
	strArgs.clear = 0;
	strArgs.volume = STR_VOLUME;
	strArgs.lastFrame = renderFrames[render] - NFMV_FRAMES_SPARE;

	if (render == 70 || render == 71)
	{
		sprintf(name, "\\DRIVER\\NFMV\\7\\RENDER73.STR;1");
		strArgs.lastFrame = renderFrames[73] - NFMV_FRAMES_SPARE;
	}

	if (PlaySTR(&strArgs, IsSkipPressed) == STR_ERROR)
		printWarning("FMV: can't play %s\n", name);		/* [A] */

	DrawSync(0);
	NfmvShutdown();
}

#endif // PSX
