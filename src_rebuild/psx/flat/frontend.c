#include "driver.h"
/* Driver 1 PSX - motel frontend helpers (drawing, camera frame, menu input).
   IDA folder: FLAT/FRONTEND.C, addresses 0x1C977C-0x1CB9D0.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"

/* Extra types needed only by this file (proposed for a shared PSX type header). */


/* Data at 0x1CEF64..0x1CEF6C and 0x1CF290..0x1CF2F8. */
int motel_arrow_flash_value = 50;
int motel_arrow_flash_direction = 20;

/* NOTE: verified per-level motel start positions. */
VECTOR motel_start_positions[4] =
{
	{ 17491, -203, 15646, 0 },
	{ -21551, -328, -23126, 0 },
	{ -17577, -342, 14078, 0 },
	{ 39097, -369, -28645, 0 },
};

int motel_geom_screen = 255;

/* NOTE: guessed role - scale matrix conditionally multiplied into inv_camera_matrix.
   Owned by flat/flat.c (IDA data at 0x1CF2D8); declared extern here. */

/* Textures at 0x1D30F0..0x1D310C, filled in flat/flat.c. */

/* Data owned by this file: the IDB types and initial values, in address order. */
unsigned char *motel_subquad = (unsigned char *)((char *)&scratchpad + 32);	/* 0x1CF310 */
int motel_camera_basis[9];	/* 0x1D3120 */
int motel_camera_basis_9;	/* 0x1D3144 */
int motel_camera_basis_10;	/* 0x1D3148 */

// [0x1C977C] [D]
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
	MyDrawIcon(30, 194, &motel_left_arrow_texture,
		motel_arrow_flash_value, motel_arrow_flash_value, motel_arrow_flash_value, 0, 1);
	MyDrawIcon(452, 194, &motel_right_arrow_texture,
		motel_arrow_flash_value, motel_arrow_flash_value, motel_arrow_flash_value, 0, 1);
}

// [0x1CB18C] [D]
// NOTE: a four-byte alignment jump thunk; the IDB's "InitFlat_stub" name was wrong.
void motel_alignment_nop(void)
{
	InitFlat();
}

// [0x1CB190] [D]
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
	InitMotelCameras(GameLevel);
	ResetMotelCamera();
	fontclutpos.x = 0x3D0;
	fontclutpos.y = 259;
	fontclutpos.w = 0x10;
	fontclutpos.h = 1;
	LoadFont();
	SetTextColour(0, 0, 0);
	InitStringLanguage();
	PrepareXA();
	answerphone_initialized = 0;
	InitAnswerphoneMessages();
}

// [0x1CB380] [D]
void StartOfMotelFrame(void)
{
	MATRIX matrix;

	SetGeomScreen(motel_geom_screen);
	FollowCameraPath();
	if ( inv_camera_matrix.m[0][0] * inv_camera_matrix.m[0][0]
	   + inv_camera_matrix.m[0][1] * inv_camera_matrix.m[0][1]
	   + inv_camera_matrix.m[0][2] * inv_camera_matrix.m[0][2] <= 17639999 )
	{
		matrix = inv_camera_matrix;
		MulMatrix0(&motel_base_matrix, &matrix, &inv_camera_matrix);
	}
	Set_Inv_CameraMatrix();
	SetCameraVector();
	InitFrustrumMatrix();
	SetFrustrumMatrix();
	DrawMapPSX();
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

// [0x1CB95C] [D]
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
}
