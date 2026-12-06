#include "driver.h"
/* IDA folder: GAME\FMV.C, addresses 0x6D56C-0x6D688.
   Driver 1 PSX - render FMV.
   NOTE: the fly-by inside this address range (0x6D688-0x6E3A8) is in GAME\CAMERA.C, as in
   Driver PC (camera.c).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

#define NFMV_LOAD_ADDR		0xFF800					/* NFMV.EXE is loaded here (IDB nfmv_load_addr) ... */
#define NFMV_EXEC_ADDR		(NFMV_LOAD_ADDR + 0x10)	/* ... its EXEC header follows (IDB nfmv_exec) */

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
// NOTE: [A] psx-pc: no FMV player yet; the sound is stopped as before the PSX one (the channels and
// the XM song: without it the song of the last game played on into the frontend); SpuQuit left out.
void PlayRender(int render)
{
	(void)render;
	StopAllChannels();
	FreeXM();
	// [A] psx-pc: SpuQuit(); left out
	// TODO: psx-pc stage 4 - the FMV player; the PSX code is kept below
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
