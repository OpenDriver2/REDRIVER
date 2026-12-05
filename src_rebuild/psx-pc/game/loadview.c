/* IDA folder: GAME\LOADVIEW.C, addresses 0x505E0-0x50E28.
   Driver 1 PSX - loading bar, screen fades, loading screen and shutters.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "driver.h"
#include "game/draw2d.h"	/* [A] psx-pc: the 2D through Glide */
#include "Engine/3dfx/tset.h"	/* [A] psx-pc: the texture store */


/* Global state owned by GAME\LOADVIEW.C, in address order. */
int screen_fade_value;					/* 0x96CB4 */
int screen_fade_start;					/* 0x96CB8 */
int screen_fade_end;					/* 0x96CBC */
int screen_fade_speed;					/* 0x96CC0 */
int FadingScreen;						/* 0x96CC4 */
/* NOTE: gap 0x96CC8..0x974FF holds globals owned by other folders. */
int loading_bar_pos;					/* 0x97504 */
int load_steps;							/* 0x97508 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_G4 fade_poly;						/* 0xBDEC0 */
#endif
// NOTE: guess: 12 bss bytes between fade_poly and fade_tpage_poly that nothing reads; kept here
// as the neighbours are LOADVIEW.C data.
static int loadview_unused_BDEE4[3];	/* 0xBDEE4 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_GT4 fade_tpage_poly;				/* 0xBDEF0 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
DRAWENV load_draw;						/* 0xBDF24 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
DISPENV load_disp;						/* 0xBDF80 */
#endif
/* [A] REDRIVER2: "fastLoadingScreens" in config.ini; loading screens and fades
   skip their VSync waits. */
int gFastLoadingScreens = 0;

// [0x505E0] [D] [A] [A]
// NOTE: [A] with gFastLoadingScreens the two VSync(0) waits are skipped (REDRIVER2
// fast loading); each call cost two frames, about 96 calls while the motel loads.
// NOTE: [A] psx-pc: the POLY_G4 through the 2D drawing (D2_DRAWPRIM), drawn over the last frame shown
// (ShowFrame2D keep: the loading screen stays in the PSX display buffer), shown twice as the PSX
// draws it into both buffers.
void ShowLoading(void)
{
	int value;
	int width;
	D2_VERT v[4];
	int i;

	if ( NewLevel != 0 || gInFrontend != 0 )
	{
		value = ++loading_bar_pos * load_steps;
		width = value >= 256 ? 255 : value;
		for ( i = 0; i < 4; i++ )
		{
			v[i].x = (short)((i & 1) ? width + 32 : 32);
			v[i].y = (short)((i & 2) ? 461 : 431);
			v[i].u = 0;
			v[i].v = 0;
			v[i].r = 255;
			v[i].g = (unsigned char)((i & 1) ? width : 0);
			v[i].b = 0;
			v[i].pad = 0;
		}
		for ( i = 0; i < 2; i++ )
		{
			D2_AddPoly(D2_DRAWPRIM, 4, D2_GOURAUD, 0, 0, v);
			ShowFrame2D(gFastLoadingScreens == 0, 1);
		}
	}
#if 0 // the PSX code
	int value;
	short width;
	POLY_G4 p;

	if ( NewLevel != 0 || gInFrontend != 0 )
	{
		value = ++loading_bar_pos * load_steps;
		width = value >= 256 ? 255 : (short)value;
		SetPolyG4(&p);
		p.r0 = 255;
		p.r2 = 255;
		p.r1 = 255;
		p.r3 = 255;
		p.y0 = 431;
		p.y1 = 431;
		p.g0 = 0;
		p.b0 = 0;
		p.g2 = 0;
		p.b2 = 0;
		p.g1 = (u_char)width;
		p.b1 = 0;
		p.g3 = (u_char)width;
		p.b3 = 0;
		p.x0 = 32;
		p.x1 = width + 32;
		p.x2 = 32;
		p.y2 = 461;
		p.x3 = width + 32;
		p.y3 = 461;
		DrawPrim(&p);
		if ( gFastLoadingScreens == 0 )
			VSync(0);
		DrawSync(0);
		PutDrawEnv(&load_draw);
		PutDispEnv(&load_disp);
		DrawPrim(&p);
		if ( gFastLoadingScreens == 0 )
			VSync(0);
		DrawSync(0);
		PutDrawEnv(&load_draw);
		PutDispEnv(&load_disp);
	}
#endif
}

// [0x5071C] [D]
void SetupScreenFade(int start, int end, int speed)
{
	screen_fade_value = start;
	screen_fade_start = start;
	screen_fade_end = end;
	screen_fade_speed = speed;
	FadingScreen = 1;
}

// [0x5073C] [D] [A]
// NOTE: [A] host build, as REDRIVER2: the fade is presented here (DrawSync, PsyX_EndScene) after
// the frame SwapDrawBuffers drew; SwapDrawBuffers does not present while FadingScreen is set,
// otherwise the fade lands under the next frame and the screen flickers.
// NOTE: [A] host build: when a fade out ends, the frame SwapDrawBuffers last drew (PsyCross draws
// it when the scene is presented) is covered at the end value and presented, then the frame
// buffers in VRAM are cleared (as LaunchGame does at its end). Without it that frame showed
// unfaded under CloseShutters of the next GameLoop; on the PlayStation the display is black then.
// NOTE: [A] psx-pc: the two DrawPrims (fade_tpage_poly, fade_poly) are a D2_AddDrawMode and a D2_AddPoly
// at D2_DRAWPRIM (Glide, game/draw2d.c), over the frame SwapDrawBuffers shows next; fade_poly and
// fade_tpage_poly themselves (PSX types) are not kept. The host build's present / ClearImage at the end
// of a fade out (PsyCross) is left out.
void FadeGameScreen(int flag, int speed)
{
	int doFade;
	int value;
	int i;
	D2_VERT v[4];

	doFade = flag ? screen_fade_end < screen_fade_value : screen_fade_value < screen_fade_end;
	if ( doFade )
	{
		/* fade_tpage_poly: the off-screen POLY_GT4 that sets semi-transparency mode 2 (B - F) */
		D2_AddDrawMode(D2_DRAWPRIM, GetTPage(0, 2, 0, 0));

		/* fade_poly: a semi-transparent POLY_G4 over the screen, screen_fade_value subtracted */
		for ( i = 0; i < 4; i++ )
		{
			v[i].x = (short)((i & 1) ? 512 : 0);
			v[i].y = (short)((i & 2) ? 256 : 0);
			v[i].u = 0;
			v[i].v = 0;
			v[i].r = (unsigned char)screen_fade_value;
			v[i].g = (unsigned char)screen_fade_value;
			v[i].b = (unsigned char)screen_fade_value;
			v[i].pad = 0;
		}

		value = flag ? screen_fade_value - speed : screen_fade_value + speed;
		screen_fade_value = value;
		D2_AddPoly(D2_DRAWPRIM, 4, D2_GOURAUD | D2_SEMITRANS, 0, 0, v);
		D2_End();
	}
	else
	{
		FadingScreen = 0;
	}
#if 0 // the PSX code
	int doFade;
	int value;
#ifndef PSX
	RECT16 rect;
#endif

	doFade = flag ? screen_fade_end < screen_fade_value : screen_fade_value < screen_fade_end;
	if ( doFade )
	{
		setPolyGT4(&fade_tpage_poly);
		setSemiTrans(&fade_tpage_poly, 1);
		setXY4(&fade_tpage_poly, -1, -1, 0, -1, -1, 0, 0, 0);
		fade_tpage_poly.tpage = GetTPage(0, 2, 0, 0);

		setPolyG4(&fade_poly);
		setSemiTrans(&fade_poly, 1);
		setXY4(&fade_poly, 0, 0, 512, 0, 0, 256, 512, 256);
		setRGB0(&fade_poly, screen_fade_value, screen_fade_value, screen_fade_value);
		setRGB1(&fade_poly, screen_fade_value, screen_fade_value, screen_fade_value);
		setRGB2(&fade_poly, screen_fade_value, screen_fade_value, screen_fade_value);
		setRGB3(&fade_poly, screen_fade_value, screen_fade_value, screen_fade_value);

		value = flag ? screen_fade_value - speed : screen_fade_value + speed;
		screen_fade_value = value;
		DrawPrim(&fade_tpage_poly);
		DrawPrim(&fade_poly);
#ifndef PSX
		DrawSync(0);
		PsyX_EndScene();
#endif
	}
	else
	{
#ifndef PSX
		if ( FadingScreen != 0 && flag == 0 )
		{
			setRGB0(&fade_poly, screen_fade_end, screen_fade_end, screen_fade_end);
			setRGB1(&fade_poly, screen_fade_end, screen_fade_end, screen_fade_end);
			setRGB2(&fade_poly, screen_fade_end, screen_fade_end, screen_fade_end);
			setRGB3(&fade_poly, screen_fade_end, screen_fade_end, screen_fade_end);
			DrawPrim(&fade_tpage_poly);
			DrawPrim(&fade_poly);
			DrawSync(0);
			PsyX_EndScene();

			setRECT(&rect, 0, 0, 512, 512);
			ClearImage(&rect, 0, 0, 0);
			DrawSync(0);
		}
#endif
		FadingScreen = 0;
	}
#endif
}

// [0x508B0] [D] [A] [A]
// NOTE: [A] with gFastLoadingScreens the fade runs without VSync and with the swap
// interval off (REDRIVER2); the swap interval is restored at the end.
// NOTE: D2 ShowLoadingScreen. D1 takes no loading_steps argument: load_steps is
// derived from gInFrontend/gInMotel at the end.
// NOTE: [A] psx-pc: the picture goes to the texture store (LoadClutImage, LoadTPageImage at the
// VRAM places of LoadClut / LoadImage) and is drawn on the 320 x 480 screen of the 2D drawing
// (D2_SetScreenSize, the whole window; SetupDrawBuffer sets the game's back) by the sprites and
// the null polygons of their tpage (D2_DRAWPRIM), a frame each fade step (ShowFrame2D, without
// the vertical blank with gFastLoadingScreens); SetDispMask and the swap interval are left out.
void ShowLoadingScreen(char *screen_name, int effect)
{
	int done;
	int fade;
	int fade_step;
	int i, j;
	unsigned int tp;
	unsigned short clut;
	RECT16 dest;

	fade = 255;
	fade_step = -4;

	D2_SetScreenSize(320, 480, 1);

	Loadfile(screen_name, _other_buffer);
	dest.x = 320;
	dest.y = 511;
	dest.w = 256;
	dest.h = 1;
	LoadClutImage(&dest, &_other_buffer[20]);
	dest.x = 320;
	dest.y = 0;
	dest.w = 160;
	dest.h = 511;
	LoadTPageImage(&dest, &_other_buffer[544]);
	clut = getClut(320, 511);

	if ( effect == 1 )
	{
		fade = 0;
		fade_step = 2;
	}
	else if ( effect == 2 )
	{
		fade = 128;
		fade_step = -2;
	}

	done = 0;
	i = 0;
	do
	{
		/* the two halves, each two 256 x 256 sprites of an 8 bit page set by a null polygon */
		for ( j = 0; j < 4; j++ )
		{
			tp = 320 + (j & 1) * 128;
			D2_AddDrawMode(D2_DRAWPRIM, getTPage(1, 0, tp, (j & 2) ? 256 : 0));
			D2_AddSprite(D2_DRAWPRIM, 0, (j & 1) << 8, (j & 2) ? 256 : 0, 256, 256, 0, 0, clut, D2_RGB(fade, fade, fade));
		}

		ShowFrame2D(gFastLoadingScreens == 0, 0);

		fade += fade_step;
		i++;

		if ( effect == 1 )
		{
			if ( fade >= 128 )
				done = 1;
		}
		else if ( effect == 2 && fade < 0 )
		{
			done = 1;
		}
	}
	while ( done == 0 );

	/* the original then switches on GameLevel (cases 0-7); every case gives 32 */
	loading_bar_pos = 0;
	if ( gInFrontend != 0 )
		load_steps = 32;
	else if ( gInMotel != 0 )
		load_steps = 42;
	else
		load_steps = 32;
#if 0 // the PSX code
	int done;
	int fade;
	int fade_step;
	int i, j;
	unsigned int tp;
	SPRT *sprt;
	POLY_FT3 *null;
	RECT16 dest;
	SPRT prims[4];
	POLY_FT3 nulls[4];

	fade = 255;
	fade_step = -4;

	if ( effect == 1 )
		SetDispMask(0);

#ifndef PSX
	PsyX_EnableSwapInterval(gFastLoadingScreens == 0);
#endif

	SetDefDrawEnv(&load_draw, 0, 0, 320, 480);
	SetDefDispEnv(&load_disp, 0, 0, 320, 480);
	load_disp.screen.y = 0;
	load_disp.isrgb24 = 0;
	load_disp.isinter = 1;
	PutDispEnv(&load_disp);
	PutDrawEnv(&load_draw);

	Loadfile(screen_name, _other_buffer);
	LoadClut((u_long *)&_other_buffer[20], 320, 511);
	DrawSync(0);

	setRECT(&dest, 320, 0, 160, 511);
	LoadImage(&dest, (u_long *)&_other_buffer[544]);
	DrawSync(0);

	done = 0;

	/* top half: two 256x256 sprites, each after a null polygon that sets the tpage */
	tp = 320;
	sprt = prims;
	null = nulls;
	for ( i = 0; i < 2; i++ )
	{
		setSprt(sprt);
		sprt->x0 = i << 8;
		sprt->y0 = 0;
		sprt->u0 = 0;
		sprt->v0 = 0;
		sprt->w = 256;
		sprt->h = 256;
		sprt->clut = GetClut(320, 511);

		setPolyFT3(null);
		setXY3(null, -1, -1, -1, -1, -1, -1);
		null->tpage = GetTPage(1, 0, tp, 0);

		sprt++;
		null++;
		tp += 128;
	}

	/* bottom half */
	tp = 320;
	for ( i = 0; i < 2; i++ )
	{
		setSprt(sprt);
		sprt->x0 = i << 8;
		sprt->y0 = 256;
		sprt->u0 = 0;
		sprt->v0 = 0;
		sprt->w = 256;
		sprt->h = 256;
		sprt->clut = GetClut(320, 511);

		setPolyFT3(null);
		setXY3(null, -1, -1, -1, -1, -1, -1);
		null->tpage = GetTPage(1, 0, tp, 256);

		sprt++;
		null++;
		tp += 128;
	}

	if ( effect == 1 )
	{
		fade = 0;
		fade_step = 2;
	}
	else if ( effect == 2 )
	{
		fade = 128;
		fade_step = -2;
	}

	i = 0;
	do
	{
		if ( i == 2 )
			SetDispMask(1);

		for ( j = 0; j < 4; j++ )
			setRGB0(&prims[j], fade, fade, fade);

		for ( j = 0; j < 4; j++ )
		{
			DrawPrim(&nulls[j]);
			DrawPrim(&prims[j]);
		}

		DrawSync(0);
		if ( gFastLoadingScreens == 0 )
			VSync(0);
		PutDispEnv(&load_disp);
		PutDrawEnv(&load_draw);
#ifndef PSX
		PsyX_EndScene();	// [A] PsyCross presents the frame here
#endif
		fade += fade_step;
		i++;

		if ( effect == 1 )
		{
			if ( fade >= 128 )
				done = 1;
		}
		else if ( effect == 2 && fade < 0 )
		{
			done = 1;
		}
	}
	while ( done == 0 );

#ifndef PSX
	PsyX_EnableSwapInterval(1);
#endif

	/* the original then switches on GameLevel (cases 0-7); every case gives 32 */
	loading_bar_pos = 0;
	if ( gInFrontend != 0 )
		load_steps = 32;
	else if ( gInMotel != 0 )
		load_steps = 42;
	else
		load_steps = 32;
#endif
}

// [0x50CF8] [D] [A] [A]
// NOTE: [A] host build, as REDRIVER2: each step is synced and presented (DrawSync, VSync,
// PsyX_EndScene); PsyCross only draws DrawPrim batches into VRAM when a scene is presented,
// so without it the shutters never cover the loading screen.
// NOTE: [A] psx-pc: the two POLY_F4 (DrawPrim) over the last frame shown (ShowFrame2D), on the
// width x height screen of the caller; then the game's 2D screen again (SetupDrawBuffer).
void CloseShutters(int speed, int width, int height)
{
	D2_VERT v[4];
	int grow;
	int done;
	int i;

	grow = 0;
	done = 0;
	D2_SetScreenSize(width, height, 1);
	memset(v, 0, sizeof(v));
	do
	{
		for (i = 0; i < 4; i++)
		{
			v[i].x = (short)((i & 1) ? width : 0);
			v[i].y = (short)((i & 2) ? grow : 0);
		}
		D2_AddPoly(D2_DRAWPRIM, 4, 0, 0, 0, v);
		for (i = 0; i < 4; i++)
			v[i].y = (short)((i & 2) ? height : height - grow);
		D2_AddPoly(D2_DRAWPRIM, 4, 0, 0, 0, v);
		ShowFrame2D(1, 1);
		grow += speed;
		if ( grow >= 256 )
			done = 1;
	}
	while ( done == 0 );
	D2_SetScreenSize(512, 240, 0);
#if 0 // the PSX code
	POLY_F4 top;
	POLY_F4 bottom;
	int grow;
	int done;

	grow = 0;
	done = 0;
	setPolyF4(&top);
	setPolyF4(&bottom);
	setRGB0(&top, 0, 0, 0);
	setRGB0(&bottom, 0, 0, 0);
	do
	{
		setXY4(&top, 0, 0, width, 0, 0, grow, width, grow);
		setXY4(&bottom, 0, height - grow, width, height - grow, 0, height, width, height);
		DrawPrim(&top);
		DrawPrim(&bottom);
#ifndef PSX
		DrawSync(0);
		VSync(0);
		PsyX_EndScene();
#endif
		grow += speed;
		if ( grow >= 256 )
			done = 1;
	}
	while ( done == 0 );
	ClearOTagR((u_long *)current->ot, OTSIZE);
	ClearOTagR((u_long *)last->ot, OTSIZE);
	SetDispMask(0);
#endif
}
