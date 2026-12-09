#include "driver.h"
/* Driver 1 PSX - frontend detail options.
   IDA folder: FRONTEND\DETAILS.C.
   Functions: 0x1C5F48-0x1C6438; data: 0x1C0558-0x1C0624 (strings),
   0x1CE4D0-0x1CE7A4 (menu tables, slider values).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"

/* Menu strings (0x1C0558..0x1C0624), in address order.
   NOTE: unk_1C0558 / 0x1C0624 are four zero bytes (empty strings); the
   "BUTTPSX" / "SLIDEPSX" strings just after them are separate literals. */
static char detail_empty_text[4] = "";		/* 0x1C0558 */

/* 0x1CE4D0: slider bar/button pictures; the x of [1] and [3] is the
   pedestrian / view-distance slider knob (IDA detail_*_slider_x). */
static FE_POLY detail_polyitems[5] =
{
	{ 452, 330, "SLIDEPSX", 1, 0, 0, { 255, 255, 255, 255 }, 5 },
	{ 454, 330, "BUTTPSX", 1, 0, 0, { 255, 255, 255, 255 }, 4 },
	{ 452, 355, "SLIDEPSX", 1, 0, 0, { 255, 255, 255, 255 }, 5 },
	{ 454, 355, "BUTTPSX", 1, 0, 0, { 255, 255, 255, 255 }, 4 },
	{   0,   0, detail_empty_text, 4, 0, 0, { 0, 0, 0, 0 }, 2 },
};

/* 0x1CE534: title, label/value pairs, then the two sliders and terminator.
   The *_font / *_value_text names in IDA are fields of these rows;
   [1]/[2] shadows, [3]/[4] smoke, [5]/[6] leaves, [7]/[8] rear view mirror,
   [9]/[10] tire tracks, [11]/[12] shiny cars, [13]/[14] lens flare,
   [15]/[16] transparent water, [17]/[18] overlay map, [19] pedestrian
   density, [20] viewing distance. */
static FE_TEXT detail_textitems[22] =
{
	{  40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  50, 200, 3, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 295, 200, 2, 1, 0, 0, detail_empty_text, { 255, 255, 255, 255 } },
	{  50, 225, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 295, 225, 2, 1, 0, 0, detail_empty_text, { 255, 255, 255, 255 } },
	{  50, 250, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 295, 250, 2, 1, 0, 0, detail_empty_text, { 255, 255, 255, 255 } },
	{  50, 275, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 295, 275, 2, 1, 0, 0, detail_empty_text, { 255, 255, 255, 255 } },
	{  50, 300, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 295, 300, 2, 1, 0, 0, detail_empty_text, { 255, 255, 255, 255 } },
	{ 330, 200, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 590, 200, 2, 1, 0, 0, detail_empty_text, { 255, 255, 255, 255 } },
	{ 330, 225, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 590, 225, 2, 1, 0, 0, detail_empty_text, { 255, 255, 255, 255 } },
	{ 330, 250, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 590, 250, 2, 1, 0, 0, detail_empty_text, { 255, 255, 255, 255 } },
	{ 330, 275, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 590, 275, 2, 1, 0, 0, detail_empty_text, { 255, 255, 255, 255 } },
	{  50, 325, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  50, 350, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

/* Forward declarations for the handlers in the menu table. */
static void detail__shadows_selfunc(int flag);
static void detail__shadows_unselfunc(int flag);
static int detail__shadows_choosefunc(void);
static void detail__smoke_selfunc(int flag);
static void detail__smoke_unselfunc(int flag);
static int detail__smoke_choosefunc(void);
static void detail__debris_selfunc(int flag);
static void detail__debris_unselfunc(int flag);
static int detail__debris_choosefunc(void);
static void detail__rearviewmirror_selfunc(int flag);
static void detail__rearviewmirror_unselfunc(int flag);
static int detail__rearviewmirror_choosefunc(void);
static void detail__tiretracks_selfunc(int flag);
static void detail__tiretracks_unselfunc(int flag);
static int detail__tiretracks_choosefunc(void);
static void detail__shinycars_selfunc(int flag);
static void detail__shinycars_unselfunc(int flag);
static int detail__shinycars_choosefunc(void);
static void detail__lensflare_selfunc(int flag);
static void detail__lensflare_unselfunc(int flag);
static int detail__lensflare_choosefunc(void);
static void detail__transparentwater_selfunc(int flag);
static void detail__transparentwater_unselfunc(int flag);
static int detail__transparentwater_choosefunc(void);
static void detail__overlaymap_selfunc(int flag);
static void detail__overlaymap_unselfunc(int flag);
static int detail__overlaymap_choosefunc(void);
static void detail__pedestriandensity_selfunc(int flag);
static void detail__pedestriandensity_unselfunc(int flag);
static int detail__pedestriandensity_choosefunc(void);
static void detail__viewdistance_selfunc(int flag);
static void detail__viewdistance_unselfunc(int flag);
static int detail__viewdistance_choosefunc(void);


/* 0x1CE694: 11 menu items, then 4 left/right slider callbacks (indices 11-14).

   NOTE: the four slider callbacks return int in IDA while FE_BUTTON.selfunc is
   void (*)(int); HandleMenu ignores their result, so cast the pointers here. */
static FE_BUTTON detail_menufunc[15] =
{
	{ detail__shadows_selfunc, detail__shadows_unselfunc, detail__shadows_choosefunc, 7, 7, 6, 1 },
	{ detail__smoke_selfunc, detail__smoke_unselfunc, detail__smoke_choosefunc, 8, 8, 0, 2 },
	{ detail__debris_selfunc, detail__debris_unselfunc, detail__debris_choosefunc, 9, 9, 1, 3 },
	{ detail__rearviewmirror_selfunc, detail__rearviewmirror_unselfunc, detail__rearviewmirror_choosefunc, 10, 10, 2, 4 },
	{ detail__tiretracks_selfunc, detail__tiretracks_unselfunc, detail__tiretracks_choosefunc, 4, 4, 3, 5 },
	{ detail__pedestriandensity_selfunc, detail__pedestriandensity_unselfunc, detail__pedestriandensity_choosefunc, 11, 12, 4, 6 },
	{ detail__viewdistance_selfunc, detail__viewdistance_unselfunc, detail__viewdistance_choosefunc, 13, 14, 5, 0 },
	{ detail__shinycars_selfunc, detail__shinycars_unselfunc, detail__shinycars_choosefunc, 0, 0, 10, 8 },
	{ detail__lensflare_selfunc, detail__lensflare_unselfunc, detail__lensflare_choosefunc, 1, 1, 7, 9 },
	{ detail__transparentwater_selfunc, detail__transparentwater_unselfunc, detail__transparentwater_choosefunc, 2, 2, 8, 10 },
	{ detail__overlaymap_selfunc, detail__overlaymap_unselfunc, detail__overlaymap_choosefunc, 3, 3, 9, 7 },
	{ (void (*)(int))PedDensityDown, 0, 0, 0, 0, 0, 0 },
	{ (void (*)(int))PedDensityUp, 0, 0, 0, 0, 0, 0 },
	{ (void (*)(int))ViewDistanceDown, 0, 0, 0, 0, 0, 0 },
	{ (void (*)(int))ViewDistanceUp, 0, 0, 0, 0, 0, 0 },
};

/* 0x1CE784 / 0x1CE788: indexed with an On/Off option value, Off first. */
static int detail_onoff_texts[2] = { GTXT_Off, GTXT_On };
/* 0x1CE78C..0x1CE798: Off / Flat / Full and a NULL end; only "Full" (0x1CE794) is read. */
static int detail_fullflat_texts[4] = { GTXT_Off, GTXT_Flat, GTXT_Full, GTXT_None };

/* 0x1CE79C / 0x1CE7A0: slider values, 0..116. */
static int detail_pedestrian_slider = 0;
static int detail_view_slider = 0;

/* [0x1C5F48] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__shadows_selfunc(int flag)
{
	detail_textitems[1].font = 3;
	detail_textitems[2].font = 3;
}

/* [0x1C5F60] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__shadows_unselfunc(int flag)
{
	detail_textitems[1].font = 2;
	detail_textitems[2].font = 2;
}

/* [0x1C5F78] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__shadows_choosefunc(void)
{
	SetOptionsDetail();
	return 0;
}

/* [0x1C5F98] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__smoke_selfunc(int flag)
{
	detail_textitems[3].font = 3;
	detail_textitems[4].font = 3;
}

/* [0x1C5FB0] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__smoke_unselfunc(int flag)
{
	detail_textitems[3].font = 2;
	detail_textitems[4].font = 2;
}

/* [0x1C5FC8] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__smoke_choosefunc(void)
{
	gSmokeDetail ^= 1;
	SetOptionsDetail();
	return 0;
}

/* [0x1C5FF4] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__debris_selfunc(int flag)
{
	detail_textitems[5].font = 3;
	detail_textitems[6].font = 3;
}

/* [0x1C600C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__debris_unselfunc(int flag)
{
	detail_textitems[5].font = 2;
	detail_textitems[6].font = 2;
}

/* [0x1C6024] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__debris_choosefunc(void)
{
	gDoLeaves ^= 1;
	SetOptionsDetail();
	return 0;
}

/* [0x1C6050] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__rearviewmirror_selfunc(int flag)
{
	detail_textitems[7].font = 3;
	detail_textitems[8].font = 3;
}

/* [0x1C6068] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__rearviewmirror_unselfunc(int flag)
{
	detail_textitems[7].font = 2;
	detail_textitems[8].font = 2;
}

/* [0x1C6080] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__rearviewmirror_choosefunc(void)
{
	SetOptionsDetail();
	return 0;
}

/* [0x1C60A0] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__tiretracks_selfunc(int flag)
{
	detail_textitems[9].font = 3;
	detail_textitems[10].font = 3;
}

/* [0x1C60B8] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__tiretracks_unselfunc(int flag)
{
	detail_textitems[9].font = 2;
	detail_textitems[10].font = 2;
}

/* [0x1C60D0] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__tiretracks_choosefunc(void)
{
	return 0;
}

/* [0x1C60D8] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__shinycars_selfunc(int flag)
{
	detail_textitems[11].font = 3;
	detail_textitems[12].font = 3;
}

/* [0x1C60F0] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__shinycars_unselfunc(int flag)
{
	detail_textitems[11].font = 2;
	detail_textitems[12].font = 2;
}

/* [0x1C6108] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__shinycars_choosefunc(void)
{
	shinyCarsOption ^= 1;
	SetOptionsDetail();
	return 0;
}

/* [0x1C6134] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__lensflare_selfunc(int flag)
{
	detail_textitems[13].font = 3;
	detail_textitems[14].font = 3;
}

/* [0x1C614C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__lensflare_unselfunc(int flag)
{
	detail_textitems[13].font = 2;
	detail_textitems[14].font = 2;
}

/* [0x1C6164] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__lensflare_choosefunc(void)
{
	SetOptionsDetail();
	return 0;
}

/* [0x1C6184] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__transparentwater_selfunc(int flag)
{
	detail_textitems[15].font = 3;
	detail_textitems[16].font = 3;
}

/* [0x1C619C] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__transparentwater_unselfunc(int flag)
{
	detail_textitems[15].font = 2;
	detail_textitems[16].font = 2;
}

/* [0x1C61B4] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__transparentwater_choosefunc(void)
{
	SetOptionsDetail();
	return 0;
}

/* [0x1C61D4] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__overlaymap_selfunc(int flag)
{
	detail_textitems[17].font = 3;
	detail_textitems[18].font = 3;
}

/* [0x1C61EC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__overlaymap_unselfunc(int flag)
{
	detail_textitems[17].font = 2;
	detail_textitems[18].font = 2;
}

/* [0x1C6204] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__overlaymap_choosefunc(void)
{
	SetOptionsDetail();
	return 0;
}

/* [0x1C6224] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__pedestriandensity_selfunc(int flag)
{
	detail_textitems[19].font = 3;
	on_slider = 1;
}

/* [0x1C6240] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__pedestriandensity_unselfunc(int flag)
{
	detail_textitems[19].font = 2;
	on_slider = 0;
}

/* [0x1C6258] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__pedestriandensity_choosefunc(void)
{
	SetOptionsDetail();
	return 0;
}

/* [0x1C6278] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__viewdistance_selfunc(int flag)
{
	detail_textitems[20].font = 3;
	on_slider = 1;
}

/* [0x1C6294] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static void detail__viewdistance_unselfunc(int flag)
{
	detail_textitems[20].font = 2;
	on_slider = 0;
}

/* [0x1C62AC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
static int detail__viewdistance_choosefunc(void)
{
	SetOptionsDetail();
	return 0;
}

/* [0x1C62CC] [D]
   NOTE: frontend (guess): fills the Detail menu On/Off value labels and slider
   knob positions; PC SetOptions* naming. The two slider_x names in IDA are
   the x coordinates of detail_polyitems[1] and [3]. */
int SetOptionsDetail(void)
{
	char *text;

	detail_textitems[0].text = gLanguageStrings[GTXT_DetailTitle];
	detail_textitems[1].text = gLanguageStrings[GTXT_Shadows];
	detail_textitems[3].text = gLanguageStrings[GTXT_Smoke];
	detail_textitems[5].text = gLanguageStrings[GTXT_Leaves];
	detail_textitems[7].text = gLanguageStrings[GTXT_RearViewMirror];
	detail_textitems[9].text = gLanguageStrings[GTXT_TireTracks];
	detail_textitems[11].text = gLanguageStrings[GTXT_ShinyCars];
	detail_textitems[13].text = gLanguageStrings[GTXT_LensFlare];
	detail_textitems[15].text = gLanguageStrings[GTXT_TransparentWater];
	detail_textitems[17].text = gLanguageStrings[GTXT_OverlayMap];
	detail_textitems[19].text = gLanguageStrings[GTXT_PedestrianDensity];
	detail_textitems[20].text = gLanguageStrings[GTXT_ViewingDistance];

	detail_textitems[2].text = gLanguageStrings[detail_onoff_texts[1]];
	detail_textitems[4].text = gLanguageStrings[detail_onoff_texts[gSmokeDetail]];
	text = gLanguageStrings[detail_onoff_texts[gDoLeaves]];
	detail_textitems[8].text = gLanguageStrings[detail_onoff_texts[1]];
	detail_textitems[10].text = gLanguageStrings[detail_fullflat_texts[2]];
	detail_textitems[6].text = text;
	text = gLanguageStrings[detail_onoff_texts[shinyCarsOption]];
	detail_textitems[16].text = gLanguageStrings[detail_onoff_texts[1]];
	detail_textitems[18].text = gLanguageStrings[detail_onoff_texts[1]];
	detail_polyitems[1].x = detail_pedestrian_slider + 454;
	detail_polyitems[3].x = detail_view_slider + 454;
	detail_textitems[12].text = text;
	return detail_pedestrian_slider + 454;
}

/* [0x1C6370] [D]
   NOTE: frontend (guess): pedestrian density slider up (0x1CE79C, upper detail slider, max 116). */
int PedDensityUp(void)
{
	int result = detail_pedestrian_slider < 116;

	if (result)
	{
		++detail_pedestrian_slider;
		return SetOptionsDetail();
	}
	return result;
}

/* [0x1C63A4] [D]
   NOTE: frontend (guess): pedestrian density slider down (0x1CE79C, upper detail slider). */
int PedDensityDown(void)
{
	int result = detail_pedestrian_slider;

	if (detail_pedestrian_slider > 0)
	{
		--detail_pedestrian_slider;
		return SetOptionsDetail();
	}
	return result;
}

/* [0x1C63D4] [D]
   NOTE: frontend (guess): viewing distance slider up (0x1CE7A0, lower detail slider, max 116). */
int ViewDistanceUp(void)
{
	int result = detail_view_slider < 116;

	if (result)
	{
		++detail_view_slider;
		return SetOptionsDetail();
	}
	return result;
}

/* [0x1C6408] [D]
   NOTE: frontend (guess): viewing distance slider down (0x1CE7A0, lower detail slider);
   was wrongly named __putchar_flash by a fuzzy match. */
int ViewDistanceDown(void)
{
	int result = detail_view_slider;

	if (detail_view_slider > 0)
	{
		--detail_view_slider;
		return SetOptionsDetail();
	}
	return result;
}
