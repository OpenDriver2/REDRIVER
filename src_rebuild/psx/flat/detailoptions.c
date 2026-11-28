#include "driver.h"
/* Driver 1 PSX - motel Detail options (menu data and callbacks).
   IDA folder: FLAT/DETAILOPTIONS.C, addresses 0x1CD0F8-0x1CD59C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"

/* NOTE: file-local copy of the IDB callback type MOTEL_SLIDERFUNC
   (psx/types/game.h). Propose adding it to dr_types.h when shared; options.c
   uses the same layout for moteloptions_sliderfuncs. */
typedef void (*MOTEL_SLIDERFUNC)(void);

/* Data owned by other files. */

/* Forward declarations for the menu callbacks below (referenced by the
   FE_BUTTON / slider tables in this file). */
static void moteldetail__shadows_selfunc(int flag);
static void moteldetail__shadows_unselfunc(int flag);
static int moteldetail__shadows_choosefunc(void);
static void moteldetail__smoke_selfunc(int flag);
static void moteldetail__smoke_unselfunc(int flag);
static int moteldetail__smoke_choosefunc(void);
static void moteldetail__leaves_selfunc(int flag);
static void moteldetail__leaves_unselfunc(int flag);
static int moteldetail__leaves_choosefunc(void);
static void moteldetail__rearviewmirror_selfunc(int flag);
static void moteldetail__rearviewmirror_unselfunc(int flag);
static int moteldetail__rearviewmirror_choosefunc(void);
static void moteldetail__tyretracks_selfunc(int flag);
static void moteldetail__tyretracks_unselfunc(int flag);
static int moteldetail__tyretracks_choosefunc(void);
static void moteldetail__shinycars_selfunc(int flag);
static void moteldetail__shinycars_unselfunc(int flag);
static int moteldetail__shinycars_choosefunc(void);
static void moteldetail__lensflare_selfunc(int flag);
static void moteldetail__lensflare_unselfunc(int flag);
static int moteldetail__lensflare_choosefunc(void);
static void moteldetail__transparentwater_selfunc(int flag);
static void moteldetail__transparentwater_unselfunc(int flag);
static int moteldetail__transparentwater_choosefunc(void);
static void moteldetail__overlaymap_selfunc(int flag);
static void moteldetail__overlaymap_unselfunc(int flag);
static int moteldetail__overlaymap_choosefunc(void);
static void moteldetail__peddensity_selfunc(int flag);
static void moteldetail__peddensity_unselfunc(int flag);
static int moteldetail__peddensity_choosefunc(void);
static void moteldetail__viewdistance_selfunc(int flag);
static void moteldetail__viewdistance_unselfunc(int flag);
static int moteldetail__viewdistance_choosefunc(void);
static void MotelDetailSliderNull0(void);
static void MotelDetailSliderNull1(void);
static void MotelDetailSliderNull2(void);
static void MotelDetailSliderNull3(void);

static void SetOptionsMotelDetail(void);

/* 0x1cf468..0x1cf6C0: verified unused Detail menu records and state. */
static FE_TEXT moteldetail_textitems[22] =
{
	{ 40, 40, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 55, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 67, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 80, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 92, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 105, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 117, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 130, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 142, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 155, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 167, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 150, 180, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 490, 55, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 490, 67, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 490, 80, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 490, 92, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 490, 105, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 490, 117, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 490, 130, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 490, 142, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 490, 155, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ -1, -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

static FE_BUTTON moteldetail_buttons[11] =
{
	{ moteldetail__shadows_selfunc, moteldetail__shadows_unselfunc, moteldetail__shadows_choosefunc, 0, 0, 10, 1 },
	{ moteldetail__smoke_selfunc, moteldetail__smoke_unselfunc, moteldetail__smoke_choosefunc, 1, 1, 0, 2 },
	{ moteldetail__leaves_selfunc, moteldetail__leaves_unselfunc, moteldetail__leaves_choosefunc, 2, 2, 1, 3 },
	{ moteldetail__rearviewmirror_selfunc, moteldetail__rearviewmirror_unselfunc, moteldetail__rearviewmirror_choosefunc, 3, 3, 2, 4 },
	{ moteldetail__tyretracks_selfunc, moteldetail__tyretracks_unselfunc, moteldetail__tyretracks_choosefunc, 4, 4, 3, 5 },
	{ moteldetail__shinycars_selfunc, moteldetail__shinycars_unselfunc, moteldetail__shinycars_choosefunc, 5, 5, 4, 6 },
	{ moteldetail__lensflare_selfunc, moteldetail__lensflare_unselfunc, moteldetail__lensflare_choosefunc, 6, 6, 5, 7 },
	{ moteldetail__transparentwater_selfunc, moteldetail__transparentwater_unselfunc, moteldetail__transparentwater_choosefunc, 7, 7, 6, 8 },
	{ moteldetail__overlaymap_selfunc, moteldetail__overlaymap_unselfunc, moteldetail__overlaymap_choosefunc, 8, 8, 7, 9 },
	{ moteldetail__peddensity_selfunc, moteldetail__peddensity_unselfunc, moteldetail__peddensity_choosefunc, 11, 12, 8, 10 },
	{ moteldetail__viewdistance_selfunc, moteldetail__viewdistance_unselfunc, moteldetail__viewdistance_choosefunc, 13, 14, 9, 0 },
};

/* NOTE: the IDB names this MOTEL_SLIDERFUNC[4] (16 bytes), but the four
   callbacks are 16 bytes apart (0x1cf678/88/98/A8). Kept as four rows of
   four pointers to preserve the observed 64-byte layout. */
static MOTEL_SLIDERFUNC moteldetail_sliderfuncs[4][4] =
{
	{ MotelDetailSliderNull0, 0, 0, 0 },
	{ MotelDetailSliderNull1, 0, 0, 0 },
	{ MotelDetailSliderNull2, 0, 0, 0 },
	{ MotelDetailSliderNull3, 0, 0, 0 },
};

static int moteldetail_tyretracks = 0;
static int moteldetail_indices[16] =
{
	107, 106, 107, 104, 105,
	1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
};

// [0x1CD0F8] [D]
// NOTE: frontend (guess): fills the motel Detail menu labels (gLangBuffer
// 92..103) and On/Off values; no loop for this menu was found, likely unused
// (PC DoMotelDetailOptions).
static void SetOptionsMotelDetail(void)
{
	char *off_label = gLangBuffer[moteldetail_indices[0]];	// Off

	moteldetail_textitems[0].text = gLangBuffer[92];	// Detail:
	moteldetail_textitems[1].text = gLangBuffer[93];	// Shadows
	moteldetail_textitems[2].text = gLangBuffer[94];	// Smoke
	moteldetail_textitems[3].text = gLangBuffer[95];	// Leaves
	moteldetail_textitems[4].text = gLangBuffer[96];	// Rear View Mirror
	moteldetail_textitems[5].text = gLangBuffer[97];	// Tyre Tracks
	moteldetail_textitems[6].text = gLangBuffer[98];	// Shiny Cars
	moteldetail_textitems[7].text = gLangBuffer[99];	// Lens Flare
	moteldetail_textitems[8].text = gLangBuffer[100];	// Transparent Water
	moteldetail_textitems[9].text = gLangBuffer[101];	// Overlay Map
	moteldetail_textitems[10].text = gLangBuffer[102];	// Pedestrian Density
	moteldetail_textitems[11].text = gLangBuffer[103];	// Viewing Distance
	moteldetail_textitems[12].text = off_label;
	moteldetail_textitems[13].text = off_label;
	moteldetail_textitems[14].text = off_label;
	moteldetail_textitems[15].text = off_label;
	moteldetail_textitems[16].text = gLangBuffer[moteldetail_indices[moteldetail_tyretracks + 2]];	// Off/Flat/Full
	moteldetail_textitems[17].text = off_label;
	moteldetail_textitems[18].text = off_label;
	moteldetail_textitems[19].text = off_label;
	moteldetail_textitems[20].text = off_label;
}

// [0x1CD228] [D]
// NOTE: guess empty FE_BUTTON self callback for Detail Shadows.
static void moteldetail__shadows_selfunc(int flag)
{
}

// [0x1CD230] [D]
// NOTE: guess restores the Detail Shadows item colour.
static void moteldetail__shadows_unselfunc(int flag)
{
	moteldetail_textitems[1].color.r = -1;
	moteldetail_textitems[1].color.g = -1;
	moteldetail_textitems[1].color.b = -1;
}

// [0x1CD250] [D]
// NOTE: guess Detail Shadows callback; refreshes the labels.
static int moteldetail__shadows_choosefunc(void)
{
	SetOptionsMotelDetail();
	return 0;
}

// [0x1CD270] [D]
// NOTE: guess empty FE_BUTTON self callback for Detail Smoke.
static void moteldetail__smoke_selfunc(int flag)
{
}

// [0x1CD278] [D]
// NOTE: guess restores the Detail Smoke item colour.
static void moteldetail__smoke_unselfunc(int flag)
{
	moteldetail_textitems[2].color.r = -1;
	moteldetail_textitems[2].color.g = -1;
	moteldetail_textitems[2].color.b = -1;
}

// [0x1CD298] [D]
// NOTE: guess toggles the global smoke option.
static int moteldetail__smoke_choosefunc(void)
{
	gSmokeDetail ^= 1;
	SetOptionsMotelDetail();
	return 0;
}

// [0x1CD2C4] [D]
// NOTE: guess empty FE_BUTTON self callback for Detail Leaves.
static void moteldetail__leaves_selfunc(int flag)
{
}

// [0x1CD2CC] [D]
// NOTE: guess restores the Detail Leaves item colour.
static void moteldetail__leaves_unselfunc(int flag)
{
	moteldetail_textitems[3].color.r = -1;
	moteldetail_textitems[3].color.g = -1;
	moteldetail_textitems[3].color.b = -1;
}

// [0x1CD2EC] [D]
// NOTE: guess toggles gDoLeaves.
static int moteldetail__leaves_choosefunc(void)
{
	gDoLeaves ^= 1;
	SetOptionsMotelDetail();
	return 0;
}

// [0x1CD318] [D]
// NOTE: guess empty FE_BUTTON self callback for Detail Rear View Mirror.
static void moteldetail__rearviewmirror_selfunc(int flag)
{
}

// [0x1CD320] [D]
// NOTE: guess restores the Detail Rear View Mirror item colour.
static void moteldetail__rearviewmirror_unselfunc(int flag)
{
	moteldetail_textitems[4].color.r = -1;
	moteldetail_textitems[4].color.g = -1;
	moteldetail_textitems[4].color.b = -1;
}

// [0x1CD340] [D]
// NOTE: guess Detail Rear View Mirror callback; refreshes the labels.
static int moteldetail__rearviewmirror_choosefunc(void)
{
	SetOptionsMotelDetail();
	return 0;
}

// [0x1CD360] [D]
// NOTE: guess empty FE_BUTTON self callback for Detail Tyre Tracks.
static void moteldetail__tyretracks_selfunc(int flag)
{
}

// [0x1CD368] [D]
// NOTE: guess restores the Detail Tyre Tracks item colour.
static void moteldetail__tyretracks_unselfunc(int flag)
{
	moteldetail_textitems[5].color.r = -1;
	moteldetail_textitems[5].color.g = -1;
	moteldetail_textitems[5].color.b = -1;
}

// [0x1CD388] [D]
// NOTE: guess cycles the tyre-track mode through three values.
static int moteldetail__tyretracks_choosefunc(void)
{
	moteldetail_tyretracks = (moteldetail_tyretracks + 1) % 3;
	SetOptionsMotelDetail();
	return 0;
}

// [0x1CD3D8] [D]
// NOTE: guess empty FE_BUTTON self callback for Detail Shiny Cars.
static void moteldetail__shinycars_selfunc(int flag)
{
}

// [0x1CD3E0] [D]
// NOTE: guess restores the Detail Shiny Cars item colour.
static void moteldetail__shinycars_unselfunc(int flag)
{
	moteldetail_textitems[6].color.r = -1;
	moteldetail_textitems[6].color.g = -1;
	moteldetail_textitems[6].color.b = -1;
}

// [0x1CD400] [D]
// NOTE: guess toggles the global shiny-car option.
static int moteldetail__shinycars_choosefunc(void)
{
	shinyCarsOption ^= 1;
	SetOptionsMotelDetail();
	return 0;
}

// [0x1CD42C] [D]
// NOTE: guess empty FE_BUTTON self callback for Detail Lens Flare.
static void moteldetail__lensflare_selfunc(int flag)
{
}

// [0x1CD434] [D]
// NOTE: guess restores the Detail Lens Flare item colour.
static void moteldetail__lensflare_unselfunc(int flag)
{
	moteldetail_textitems[7].color.r = -1;
	moteldetail_textitems[7].color.g = -1;
	moteldetail_textitems[7].color.b = -1;
}

// [0x1CD454] [D]
// NOTE: guess Detail Lens Flare callback; refreshes the labels.
static int moteldetail__lensflare_choosefunc(void)
{
	SetOptionsMotelDetail();
	return 0;
}

// [0x1CD474] [D]
// NOTE: guess empty FE_BUTTON self callback for Detail Transparent Water.
static void moteldetail__transparentwater_selfunc(int flag)
{
}

// [0x1CD47C] [D]
// NOTE: guess restores the Detail Transparent Water item colour.
static void moteldetail__transparentwater_unselfunc(int flag)
{
	moteldetail_textitems[8].color.r = -1;
	moteldetail_textitems[8].color.g = -1;
	moteldetail_textitems[8].color.b = -1;
}

// [0x1CD49C] [D]
// NOTE: guess Detail Transparent Water callback; refreshes the labels.
static int moteldetail__transparentwater_choosefunc(void)
{
	SetOptionsMotelDetail();
	return 0;
}

// [0x1CD4BC] [D]
// NOTE: guess empty FE_BUTTON self callback for Detail Overlay Map.
static void moteldetail__overlaymap_selfunc(int flag)
{
}

// [0x1CD4C4] [D]
// NOTE: guess restores the Detail Overlay Map item colour.
static void moteldetail__overlaymap_unselfunc(int flag)
{
	moteldetail_textitems[9].color.r = -1;
	moteldetail_textitems[9].color.g = -1;
	moteldetail_textitems[9].color.b = -1;
}

// [0x1CD4E4] [D]
// NOTE: guess Detail Overlay Map callback; refreshes the labels.
static int moteldetail__overlaymap_choosefunc(void)
{
	SetOptionsMotelDetail();
	return 0;
}

// [0x1CD504] [D]
// NOTE: guess enables slider handling for Pedestrian Density.
static void moteldetail__peddensity_selfunc(int flag)
{
	on_slider = 1;
}

// [0x1CD514] [D]
// NOTE: guess disables slider handling and restores the Pedestrian Density
// item colour.
static void moteldetail__peddensity_unselfunc(int flag)
{
	on_slider = 0;
	moteldetail_textitems[10].color.r = -1;
	moteldetail_textitems[10].color.g = -1;
	moteldetail_textitems[10].color.b = -1;
}

// [0x1CD53C] [D]
// NOTE: guess Detail Pedestrian Density callback; body is empty.
static int moteldetail__peddensity_choosefunc(void)
{
	return 0;
}

// [0x1CD544] [D]
// NOTE: guess enables slider handling for Viewing Distance.
static void moteldetail__viewdistance_selfunc(int flag)
{
	on_slider = 1;
}

// [0x1CD554] [D]
// NOTE: guess disables slider handling and restores the Viewing Distance item
// colour.
static void moteldetail__viewdistance_unselfunc(int flag)
{
	on_slider = 0;
	moteldetail_textitems[11].color.r = -1;
	moteldetail_textitems[11].color.g = -1;
	moteldetail_textitems[11].color.b = -1;
}

// [0x1CD57C] [D]
// NOTE: guess Detail Viewing Distance callback; body is empty.
static int moteldetail__viewdistance_choosefunc(void)
{
	return 0;
}

// [0x1CD584] [D]
// NOTE: frontend (guess): empty left/right handlers of the motel Detail
// sliders (table 0x1CF678..0x1CF6A8); the motel Options table shows the pair
// order does not follow the item order, so 0..3 are by table slot.
static void MotelDetailSliderNull1(void)
{
}

// [0x1CD58C] [D]
// NOTE: guess no-op Detail slider callback in table slot 0.
static void MotelDetailSliderNull0(void)
{
}

// [0x1CD594] [D]
// NOTE: guess no-op Detail slider callback in table slot 3.
static void MotelDetailSliderNull3(void)
{
}

// [0x1CD59C] [D]
// NOTE: guess no-op Detail slider callback in table slot 2.
static void MotelDetailSliderNull2(void)
{
}
