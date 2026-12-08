#include "driver.h"
/* IDA folder: GAME\FMV.C, addresses 0x6D56C-0x6D688.
   Driver 1 PSX - render FMV.
   NOTE: the fly-by inside this address range (0x6D688-0x6E3A8) is in GAME\CAMERA.C, as in
   Driver PC (camera.c).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../fs.h"
#include "../config.h"	/* [A] psx-pc: gAllowFMV */
#include "FMV/strplay.h"	/* [A] psx-pc: the STR player */

#define NFMV_LOAD_ADDR		0xFF800					/* NFMV.EXE is loaded here (IDB nfmv_load_addr) ... */
#define NFMV_EXEC_ADDR		(NFMV_LOAD_ADDR + 0x10)	/* ... its EXEC header follows (IDB nfmv_exec) */

#define NUM_RENDERS			75
#define RENDER_LINES_NTSC	240			/* the screen lines of the discs' players */
#define RENDER_LINES_PAL	256

// 1: no videos (-nofmv, host_main.c), as the PC gNoFMV
int gNoFMV = 0;

// [A]
// NOTE: from NFMV.EXE (0x80100C80, the SLUS-00842 v1.1 disc): the frames of each video; 4305 where it
// sets none. It stops at 3 before.
static const int render_frames[NUM_RENDERS] =
{
	5146, 3200, 1500, 1500, 4305, 1850, 1740, 2070, 2200, 450,
	1260, 1950, 4305, 4305, 2050, 2220, 1840, 938, 938, 1300,
	817, 2006, 1875, 4305, 499, 510, 4305, 4305, 4305, 4305,
	735, 419, 4305, 560, 4305, 320, 938, 690, 4305, 552,
	4305, 4305, 4305, 360, 602, 350, 4305, 4305, 4305, 4305,
	4305, 185, 4305, 4305, 4305, 200, 4305, 200, 200, 475,
	475, 4305, 475, 4305, 160, 660, 0, 0, 0, 0,
	1500, 1500, 1500, 2284, 2500,
};

// [0x6D56C] [D]
void ReInitSystem(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	StopCallback();
	ResetCallback();
	SetVideoMode(0);
	InitGeom();
	SetGeomOffset(256, 120);
	scr_z = 256;
	SetGeomScreen(256);
	MemCardInit(1);
	InitControllers();
	CdInit();
	InitSound();
	SetMasterVolume(gMasterVolume);
	SetXMVolume(gMusicVolume);
	InitMissionLadder();
#endif
}

// [0x6D610] [D] [A]
// NOTE: D1 passes the render number itself as Exec's argv pointer (the PC
// build passes a RENDER_ARGS structure, and also reloads the system after).
// NOTE: [A] psx-pc: what NFMV.EXE does with the number is done here, the player is FMV/strplay.c: the
// videos 70 and 71 are 73, and 50 - 62 leave their last picture on the screen for the speech that
// follows (PlayLadderRender, mission/mladder.c). The files of the PAL disc are in FMV; a video that is
// not there is left out. SpuQuit left out. No videos with gAllowFMV off (the motel options).
void PlayRender(int render)
{
	char filename[128];
	int keep;
	int last;

	StopAllChannels();
	FreeXM();

	if (gNoFMV || !gAllowFMV || render < 0 || render >= NUM_RENDERS)
		return;

	keep = render >= 50 && render <= 62;

	if (render == 70 || render == 71)
		render = 73;

	last = render_frames[render] - 3;

	snprintf(filename, sizeof(filename), "%sNFMV\\%d\\RENDER%d.STR", gDataFolder, render / 10, render);
	FS_FixPathSlashes(filename);

	if (PlaySTR(filename, RENDER_LINES_NTSC, last, keep))
		return;

	snprintf(filename, sizeof(filename), "%sFMV\\%d\\RENDER%d.STR", gDataFolder, render / 10, render);
	FS_FixPathSlashes(filename);

	PlaySTR(filename, RENDER_LINES_PAL, last, keep);
#if 0 // the PSX code
	StopAllChannels();
	FreeXM();
	SpuQuit();
#ifdef PSX
	Loadfile("NFMV\\NFMV.EXE", PSX_RAM(NFMV_LOAD_ADDR));
	EnterCriticalSection();
	FlushCache();
	ExitCriticalSection();
	Exec((struct EXEC *)PSX_RAM(NFMV_EXEC_ADDR), 1, (char **)render);
#else
	// [A] NFMV.EXE is a PlayStation program; the host build has no FMV player yet
	(void)render;
#endif
#endif
}
