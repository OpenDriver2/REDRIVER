#include "driver.h"
/* Driver 1 PSX - Training selection screen and its two pictures.
   IDA folder: FRONTEND\TRAINING.C, addresses 0x1C5A30-0x1C5F44 (data 0x1C0520-0x1D2E24).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"

/* Forward declarations for functions below. */
static void training__carpark_selfunc(int flag);
static void training__carpark_unselfunc(int flag);
static int training__carpark_choosefunc(void);
static void training__desert_selfunc(int flag);
static void training__desert_unselfunc(int flag);
static int training__desert_choosefunc(void);

/* Menu strings (0x1C0520..0x1C0552), in address order. */
static char unk_1C0520[] = "";

/* 0x1CE430: picture caption graphic (GARAGE/DESERT), terminator. */
static FE_POLY training_polyitems[2] =
{
	{ 327, 201, unk_1C0520, 1, 0, 0, { 255, 255, 255, 255 }, 4 },
	{   0,   0, NULL,       4, 0, 0, {   0,   0,   0,   0 }, 0 },
};

/* 0x1CE458: title, Car park, Desert, terminator. */
static FE_TEXT training_textitems[4] =
{
	{  40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  26, 210, 0, 0, 0, 0, NULL,   { 255, 255, 255, 255 } },
	{  26, 250, 0, 0, 0, 0, NULL,  { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL,       { 255, 255, 255, 255 } },
};

/* 0x1CE498. */
static FE_BUTTON training_menufunc[2] =
{
	{ training__carpark_selfunc, training__carpark_unselfunc, training__carpark_choosefunc, 0, 0, 1, 1 },
	{ training__desert_selfunc,  training__desert_unselfunc,  training__desert_choosefunc,  1, 1, 0, 0 },
};

/* 0x1CE4B8, 0x1CE4BC, 0x1CE4C4. */
static int training_selection;
static char *training_picnames[2] = { "GARAGE", "DESERT" };
static int training_pic_y[2] = { 201, 201 };

/* 0x1D2DD0, 0x1D2E20 (bss). */
/* NOTE: [A] psx-pc: FE_QUAD for the POLY_FT4 (femain.h) */
static FE_QUAD training_pics[2];
FE_QUAD *training_curpic;

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupTraining(void)
{
	training_textitems[0].text = gLanguageStrings[GTXT_TrainingTitle];
	training_textitems[1].text = gLanguageStrings[GTXT_CarPark];
	training_textitems[2].text = gLanguageStrings[GTXT_Desert];
}

// [0x1C5A30] [D]
// NOTE: frontend (pc): runs the Training menu.
int SelectTraining(void)
{
	int ret;

	training_selection = 0;
	FESetMenu(training_menufunc, 2, 0);
	SetupTrainingPictures();
	SetupTraining();
	FEOpenCloseScreen(training_polyitems, training_textitems, 1);
	for ( ;; )
	{
		ReadInput();
		ret = HandleMenu(training_menufunc, &training_selection);
		if ( ret != 0 )
			break;
		DrawFrontend();
		DrawTrainingPicture();
		DrawMenu(training_textitems);
		EndFrame();
	}
	if ( ret == -1 )
		return 0;
	return ret;
}

// [0x1C5AEC] [D]
// NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order.
static void training__carpark_selfunc(int flag)
{
	training_polyitems[0].text = "GARAGE";
	training_textitems[1].font = 1;
	training_curpic = training_pics;
}

// [0x1C5B1C] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void training__carpark_unselfunc(int flag)
{
	training_textitems[1].font = 0;
}

// [0x1C5B28] [D] [A]
// NOTE: frontend menu handler; name from Driver PC.
// NOTE: [A] psx-pc: SetDispMask is left out.
static int training__carpark_choosefunc(void)
{
	GameLevel = 2;
	gDoTraining = 1;
	GameType = GT_TRAINING;
	FEOpenCloseScreen(training_polyitems, training_textitems, 0);
	GameStart();
	training_selection = 1;
	SetupTrainingPictures();
	FESetMenu(training_menufunc, 2, 0);
	gFrontendScreen = 3;
	training_selection = 0;
	training_polyitems[0].text = "GARAGE";
	FEOpenCloseScreen(training_polyitems, training_textitems, 1);
	gDoTraining = 0;
	return 0;
}

// [0x1C5C10] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void training__desert_selfunc(int flag)
{
	training_polyitems[0].text = "DESERT";
	training_textitems[2].font = 1;
	training_curpic = &training_pics[1];
}

// [0x1C5C40] [D]
// NOTE: frontend menu handler; name from Driver PC.
static void training__desert_unselfunc(int flag)
{
	training_textitems[2].font = 0;
}

// [0x1C5C4C] [D] [A]
// NOTE: frontend menu handler; name from Driver PC.
// NOTE: [A] psx-pc: SetDispMask is left out.
static int training__desert_choosefunc(void)
{
	GameLevel = 6;
	GameType = GT_TRAINING;
	FEOpenCloseScreen(training_polyitems, training_textitems, 0);
	GameStart();
	training_selection = 1;
	SetupTrainingPictures();
	FESetMenu(training_menufunc, 2, 1);
	training_polyitems[0].text = "DESERT";
	training_selection = 1;
	gFrontendScreen = 3;
	FEOpenCloseScreen(training_polyitems, training_textitems, 1);
	gDoTraining = 0;
	return 0;
}

// [0x1C5D28] [D] [A]
// NOTE: frontend (guess): builds the training picture polys (GARAGE/DESERT).
// The LIBGPU setPolyFT4 macro is expanded here, as in the IDA pseudocode.
// NOTE: [A] psx-pc: the pictures are FE_QUAD (FE_SetQuad: the same corners, UVs, colour, tpage and CLUT).
void SetupTrainingPictures(void)
{
	int i;
	TEXTURE_DETAILS info;

	for (i = 0; i < 2; ++i)
	{
		frontend__GetTextureDetails(training_picnames[i], &info);
		FE_SetQuad(&training_pics[i], 160, training_pic_y[i], &info, 0);
	}
	training_curpic = training_pics;
}

// [0x1C5EE0] [D] [A]
// NOTE: frontend (guess): adds the training picture poly to OT order 2.
// NOTE: [A] psx-pc: the quad through the 2D drawing (FE_AddQuad).
void DrawTrainingPicture(void)
{
	FE_AddQuad(2, training_curpic);
}
