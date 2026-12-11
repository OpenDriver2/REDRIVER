#include "driver.h"
/* Driver 1 PSX - motel frontend helpers (drawing, camera frame, menu input).
   IDA folder: FLAT/FRONTEND.C, addresses 0x1C977C-0x1CB9D0.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"
#include "../hosttime.h"
#include "../game/draw2d.h"
#include "../game/interp.h"	/* [A] psx-pc: the in-between frames */

#ifdef OPENDRIVER_INTERPOLATE
extern void D2_KeepStepStart(void);	/* game/draw2d.c */
static int motel_interp_drawn;		/* [A] psx-pc: InterpMotelFrame showed a frame */
#endif

/* Data at 0x1CEF64..0x1CEF6C and 0x1CF290..0x1CF2F8. */
int motel_arrow_flash_value = 50;
int motel_arrow_flash_direction = 20;

/* NOTE: verified per-level motel start positions. */
IVECTOR motel_start_positions[4] =
{
	{ 17491, -203, 15646, 0 },
	{ -21551, -328, -23126, 0 },
	{ -17577, -342, 14078, 0 },
	{ 39097, -369, -28645, 0 },
};

int motel_geom_screen = 255;

/* 0x1CF2D8 motel_base_matrix is defined in flat/flat.c. */

/* Textures at 0x1D30F0..0x1D310C, filled in flat/flat.c. */

/* Data owned by this file: the IDB types and initial values, in address order. */
int motel_camera_basis[9];	/* 0x1D3120 */
int motel_camera_basis_9;	/* 0x1D3144 */
int motel_camera_basis_10;	/* 0x1D3148 */

// [0x1C977C] [D] [A]
// NOTE: [A] psx-pc: the arrows are where the PC has them, (30, 420) and (580, 420) of 640 x 480; the PSX
// left arrow has one empty column more at its left. The PSX: (30, 194) and (452, 194) of 512 x 240.
void DrawMotelArrows(void)
{
	motel_arrow_flash_value += motel_arrow_flash_direction;
	if ( motel_arrow_flash_value >= 256 )
	{
		motel_arrow_flash_value = 255;
		motel_arrow_flash_direction = -motel_arrow_flash_direction;
	}
	if ( motel_arrow_flash_value < 0 )
	{
		motel_arrow_flash_value = 0;
		motel_arrow_flash_direction = -motel_arrow_flash_direction;
	}
	MyDrawIcon(29, 420, &motel_left_arrow_texture,
		motel_arrow_flash_value, motel_arrow_flash_value, motel_arrow_flash_value, 0, 1);
	MyDrawIcon(580, 420, &motel_right_arrow_texture,
		motel_arrow_flash_value, motel_arrow_flash_value, motel_arrow_flash_value, 0, 1);
}

// [0x1CB190] [D] [A]
// NOTE: [A] psx-pc: no in-between frame before the first one (InterpReset)
void InitFlat(void)
{
	long vy;
	long vz;

	StartPositions[4].vx = motel_start_positions[GameLevel].vx;
	vy = motel_start_positions[GameLevel].vy;
	gInMotel = 1;
	StartPositions[4].vy = vy;
	vz = motel_start_positions[GameLevel].vz;
	gNight = 0;
	StartPositions[4].vz = vz;
	FlatInit();
#ifdef OPENDRIVER_INTERPOLATE
	InterpReset();		/* [A] psx-pc: see the NOTE above */
#endif
	InitMotelCameras(GameLevel);
	ResetMotelCamera();
	fontclutpos.x = 0x3D0;
	fontclutpos.y = 259;
	fontclutpos.w = 0x10;
	fontclutpos.h = 1;
	LoadFont();
	SetTextColour(0, 0, 0);
	PrepareXA();
	answerphone_initialized = 0;
	InitAnswerphoneMessages();
}

// [0x1CB380] [D] [A]
// NOTE: [A] psx-pc: SetGeomScreen is scr_z (the PC projection takes it, BuildWorldMatrix); the fade of the
// motel models (motel_fade_intensity, DrawMotelModel) is drawn over the picture (DrawMotelFade).
// NOTE: [A] psx-pc: with OPENDRIVER_INTERPOLATE an in-between frame first (game/interp.c InterpMotelFrame), and
// the 2D after the fade (the menus, the arrows) kept for the next one (D2_KeepStepStart).
void StartOfMotelFrame(void)
{
	IMATRIX matrix;

	scr_z = motel_geom_screen;
	FollowCameraPath();
	if ( inv_camera_matrix.m[0][0] * inv_camera_matrix.m[0][0]
	   + inv_camera_matrix.m[0][1] * inv_camera_matrix.m[0][1]
	   + inv_camera_matrix.m[0][2] * inv_camera_matrix.m[0][2] <= 17639999 )
	{
		matrix = inv_camera_matrix;
		MulMatrix0(&motel_base_matrix, &matrix, &inv_camera_matrix);
	}
#ifdef OPENDRIVER_INTERPOLATE
	motel_interp_drawn = InterpMotelFrame();	/* [A] psx-pc: see the NOTE above */
#endif
	Set_Inv_CameraMatrix();
	InitFrustrumMatrix();
	SetFrustrumMatrix();
	DrawMap();
	DrawMotelFade();
#ifdef OPENDRIVER_INTERPOLATE
	D2_KeepStepStart();
#endif
	nullsub_12();
	++FrameCnt;
}

// [0x1CB790] [D]
// NOTE: the callback calls pass paddp in $a0 at each jalr in the original
// (old-style function pointers); Hex-Rays dropped that argument.
int MotelMenuKeyControl(FE_BUTTON *buttons, int selection)
{
	int new_selection;
	int slider_button;
	int index;
	int index2;

	new_selection = selection;
	if ( (paddp & 0x10) != 0 )
		return -1;
	if ( on_slider == 0 )
	{
		if ( paddp < 0 )
		{
			new_selection = buttons[selection].l;
			goto selection_changed;
		}
		if ( (paddp & 0x2000) != 0 )
		{
			new_selection = buttons[selection].r;
			goto selection_changed;
		}
		index = selection;
		if ( (paddp & 0x1000) == 0 )
		{
			index2 = selection;
			if ( (paddp & 0x4000) == 0 )
			{
				if ( (paddp & 0x40) != 0 )
					buttons[selection].choosefunc();
				goto selection_changed;
			}
			new_selection = buttons[index2].d;
			goto selection_changed;
		}
		new_selection = buttons[index].u;
		goto selection_changed;
	}
	if ( (padd & 0x8000) == 0 )
	{
		if ( (padd & 0x2000) != 0 )
		{
			slider_button = buttons[selection].r;
			buttons[slider_button].selfunc(paddp);
			goto selection_changed;
		}
		index = selection;
		if ( (paddp & 0x1000) == 0 )
		{
			index2 = selection;
			if ( (paddp & 0x4000) == 0 )
			{
				if ( (paddp & 0x40) != 0 )
					new_selection = buttons[selection].choosefunc();
				goto selection_changed;
			}
			new_selection = buttons[index2].d;
			goto selection_changed;
		}
		new_selection = buttons[index].u;
		goto selection_changed;
	}
	slider_button = buttons[selection].l;
	buttons[slider_button].selfunc(paddp);
selection_changed:
	if ( selection != new_selection )
	{
		buttons[selection].unselfunc(paddp);
		buttons[new_selection].selfunc(paddp);
	}
	return new_selection;
}

// [0x1CB95C] [D] [A]
// NOTE: [A] psx-pc: the texts are on the 640 x 480 of the PC motel (D2_SetHud), in the PC text size.
void DrawMotelMenu(FE_TEXT *texts)
{
	FE_TEXT *item;
	int justify;
	char *text;
	short y;
	char *text_right;
	char *text_left;
	int x;
	int y_left;

	D2_SetHud(D2_HUD_CENTRE);

	item = texts;
	while ( item->text != 0 )
	{
		SetTextColour(item->color.r, item->color.g, item->color.b);
		justify = item->justify;
		if ( justify == 1 )
		{
			text = item->text;
			y = item->y;
			++item;
			PrintStringCentred(text, y);
		}
		else if ( justify == 2 )
		{
			text_right = item->text;
			x = item->x;
			y_left = item->y;
			++item;
			PrintStringRightAligned(text_right, x, y_left);
		}
		else
		{
			text_left = item->text;
			x = item->x;
			y_left = item->y;
			++item;
			PrintString(text_left, x, y_left);
		}
	}

	D2_SetHud(D2_HUD_OFF);
}

// [A]
// NOTE: [A] psx-pc: the fade of the motel (FadeMotel): the PSX darkened the motel models by
// motel_fade_intensity as DrawMotelModel drew them; the PC drawing draws them itself, so the
// picture is darkened by a subtractive quad of that grey over the whole 3D, under the 2D.
void DrawMotelFade(void)
{
	D2_VERT v[4];
	int i;

	if (motel_fade_intensity <= 0)
		return;

	for (i = 0; i < 4; i++)
	{
		memset(&v[i], 0, sizeof(v[i]));
		v[i].x = (short)((i & 1) ? 512 : 0);
		v[i].y = (short)((i & 2) ? 240 : 0);
		v[i].r = (unsigned char)motel_fade_intensity;
		v[i].g = (unsigned char)motel_fade_intensity;
		v[i].b = (unsigned char)motel_fade_intensity;
	}

	D2_AddPoly(MOTEL_FADE_OT, 4, D2_SEMITRANS, 0, 0, v);
	D2_AddDrawMode(MOTEL_FADE_OT, getTPage(0, 2, 0, 0));	/* drawn first: the subtractive ABR */
	D2_End();
}

// [A]
// NOTE: [A] psx-pc: the end of a motel frame: DoFlat waits for two vertical blanks since the last
// frame (30 frames a second: the camera paths are counted in frames), then the PC frame is shown
// (SwapDrawBuffers). The menus of the motel (DrawSync, VSync(0), SwapDrawBuffers) take the same.
// NOTE: [A] psx-pc: one vertical blank after an in-between frame (InterpMotelFrame, MotelInterpShown)
void MotelEndFrame(void)
{
#ifdef OPENDRIVER_INTERPOLATE
	WaitFrame(motel_interp_drawn ? 1 : 2);
	motel_interp_drawn = 0;
#else
	WaitFrame(2);
#endif
	motel_last_vsync = VBlankCount();
	SwapDrawBuffers();
}

#ifdef OPENDRIVER_INTERPOLATE
// [A]
// NOTE: [A] psx-pc: the frames that draw the motel without StartOfMotelFrame (flat.c FadeMotel) tell
// MotelEndFrame of their in-between frame
void MotelInterpShown(int drawn)
{
	motel_interp_drawn = drawn;
}
#endif
