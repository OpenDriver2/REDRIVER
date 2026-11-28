#include "driver.h"
/* IDA folder: GAME\FMV.C, addresses 0x6D56C-0x6E3A8.
   Driver 1 PSX - render FMV, spline point evaluation and letterbox bars.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"





/* Global state owned by GAME\FMV.C, in address order. */
static int SplineMatrix[4][4] =
{
	{ -1, 3, -3, 1 },
	{ 2, -5, 4, -1 },
	{ -1, 0, 1, 0 },
	{ 0, 0, 2, 0 },
};										/* 0x8D0AC */
POLY_F4 flyby_bar_bottom[2];			/* 0xC746C */
POLY_F4 flyby_bar_top[2];				/* 0xC749C */
POLY_GT4 flyby_fade_tpage[2];			/* 0xC775C */
POLY_G4 flyby_fade[2];					/* 0xC77E4 */
static unsigned char flyby_fade_level;	/* 0x96F88 */
static unsigned char flyby_bar_height;	/* 0x96F8C */


// [0x6D56C] [D]
void ReInitSystem(void)
{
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
}

// [0x6D610] [D] [A]
// NOTE: D1 passes the render number itself as Exec's argv pointer (the PC
// build passes a RENDER_ARGS structure, and also reloads the system after).
void PlayRender(int render)
{
	StopAllChannels();
	FreeXM();
	SpuQuit();
#ifdef PSX
	/* NFMV.EXE goes to 0xFF800 (nfmv_load_addr), its EXEC header is at 0xFF810 (nfmv_exec) */
	Loadfile("NFMV\\NFMV.EXE", PSX_RAM(0xFF800));
	EnterCriticalSection();
	FlushCache();
	ExitCriticalSection();
	Exec((struct EXEC *)PSX_RAM(0xFF810), 1, (char **)render);
#else
	// [A] NFMV.EXE is a PlayStation program; the host build has no FMV player yet
	(void)render;
#endif
}

// [0x6D688] [D]
void CalcSplinePoint(VECTOR *points, VECTOR *out, int reverse, int frame)
{
	int t2;
	int n2;
	int t3;
	int n3;
	int c0, c1, c2, c3;
	int ax, ay, az;
	int bx, by, bz;
	int index;
	int divisor;
	int sum;

	t2 = frame * frame;
	n2 = FBsegmentFrames * FBsegmentFrames;
	t3 = frame * frame * frame;
	n3 = FBsegmentFrames * FBsegmentFrames * FBsegmentFrames;
	c0 = (t3 * SplineMatrix[0][0]
	    + frame * frame * SplineMatrix[1][0] * FBsegmentFrames
	    + frame * SplineMatrix[2][0] * n2
	    + SplineMatrix[3][0] * n3) / FBsegmentFrames;
	c1 = (t3 * SplineMatrix[0][1]
	    + t2 * SplineMatrix[1][1] * FBsegmentFrames
	    + frame * SplineMatrix[2][1] * n2
	    + SplineMatrix[3][1] * n3) / FBsegmentFrames;
	c2 = (t3 * SplineMatrix[0][2]
	    + t2 * SplineMatrix[1][2] * FBsegmentFrames
	    + frame * SplineMatrix[2][2] * n2
	    + SplineMatrix[3][2] * n3) / FBsegmentFrames;
	c3 = (t3 * SplineMatrix[0][3]
	    + t2 * SplineMatrix[1][3] * FBsegmentFrames
	    + frame * SplineMatrix[2][3] * n2
	    + SplineMatrix[3][3] * n3) / FBsegmentFrames;
	/* NOTE: the four _break() divide guards from the decompiler are omitted;
	   FBsegmentFrames is initialised to 20 and never set to zero by the game. */
	index = reverse ? -1 : 1;
	ax = c1 * points[index].vx;
	bx = c2 * points[2 * index].vx;
	index = reverse ? -3 : 3;
	az = c3 * points[index].vx;
	ay = c0 * points->vy
	   + c1 * points[reverse ? -1 : 1].vy
	   + c2 * points[reverse ? -2 : 2].vy
	   + c3 * points[reverse ? -3 : 3].vy;
	by = c0 * points->vz
	   + c1 * points[reverse ? -1 : 1].vz
	   + c2 * points[reverse ? -2 : 2].vz
	   + c3 * points[reverse ? -3 : 3].vz;
	bz = points[reverse ? -3 : 3].vz;
	divisor = FBsegmentFrames * FBsegmentFrames;
	sum = c0 * points->vx + ax + bx + az;
	out->vx = (sum >> 1) / divisor;
	out->vy = (ay >> 1) / divisor;
	out->vz = (by >> 1) / divisor;
	(void)bz;
}

// [0x6DEC0] [D]
void InitFlyByBars(void)
{
	POLY_F4 *top;
	POLY_F4 *bottom;
	POLY_G4 *fade;
	POLY_GT4 *fadeTpage;
	int i;

	top = flyby_bar_top;
	fade = flyby_fade;
	fadeTpage = flyby_fade_tpage;
	for ( i = 0; i < 2; i++ )
	{
		setPolyGT4(fadeTpage);
		setSemiTrans(fadeTpage, 1);
		setXY4(fadeTpage, -1, -1, 0, -1, -1, 0, 0, 0);
		fadeTpage->tpage = GetTPage(0, 2, 0, 0);

		setPolyG4(fade);

		bottom = &flyby_bar_bottom[i];
		setPolyF4(top);
		setPolyF4(bottom);
		setXY4(top, 0, 0, 512, 0, 0, 42, 512, 42);
		setXY4(bottom, 0, 214, 512, 214, 0, 256, 512, 256);
		setRGB0(top, 0, 0, 0);
		setRGB0(bottom, 0, 0, 0);

		top++;
		fade++;
		fadeTpage++;
	}
	flyby_fade_level = 255;
	flyby_bar_height = 0;
}

// [0x6E040] [D]
void DrawFlyByBars(void)
{
	int id;
	int height;
	POLY_G4 *fade;
	POLY_F4 *top;
	POLY_F4 *bottom;

	id = current->id;
	fade = &flyby_fade[id];
	top = &flyby_bar_top[id];
	bottom = &flyby_bar_bottom[id];

	if ( (unsigned int)(CurrentGameMode - 1) < 3 )
	{
		setRGB0(fade, flyby_fade_level, flyby_fade_level, flyby_fade_level);
		setRGB1(fade, flyby_fade_level, flyby_fade_level, flyby_fade_level);
		setRGB2(fade, flyby_fade_level, flyby_fade_level, flyby_fade_level);
		setRGB3(fade, flyby_fade_level, flyby_fade_level, flyby_fade_level);
		setXY4(fade, 0, 0, 512, 0, 0, 256, 512, 256);
		setSemiTrans(fade, 1);

		addPrim(current->ot, fade);
		addPrim(current->ot, &flyby_fade_tpage[current->id]);
	}
	else if ( CurrentGameMode == 4 )
	{
		flyby_bar_height += 4;
		if ( flyby_bar_height >= 42 )
		{
			flyby_bar_height = 42;
			cameraview = 0;
			CurrentGameMode = 5;
		}
		height = flyby_bar_height;
		setXY4(top, 0, 0, 512, 0, 0, 42 - height, 512, 42 - height);
		setXY4(bottom, 0, height + 214, 512, height + 214, 0, 256, 512, 256);
	}

	addPrim(current->ot, top);
	addPrim(current->ot, bottom);

	if ( CurrentGameMode == 3 )
		flyby_fade_level -= 4;
	if ( flyby_fade_level <= 0 )
		flyby_fade_level = 0;
}
