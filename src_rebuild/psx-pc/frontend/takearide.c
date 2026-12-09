#include "driver.h"
/* Driver 1 PSX - City selection screen (Take A Ride / Survival) and its pictures.
   IDA folder: FRONTEND\TAKEARIDE.C, addresses 0x1C0320-0x1C4A2C (data 0x1C0320-0x1D2DB4).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "frontend.h"
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

/* Forward declarations for the menu callbacks and helpers below. */
static void cityselect__miami_selfunc(int flag);
static void cityselect__miami_unselfunc(int flag);
static int cityselect__miami_choosefunc(void);
static void cityselect__sanfran_selfunc(int flag);
static void cityselect__sanfran_unselfunc(int flag);
static int cityselect__sanfran_choosefunc(void);
static void cityselect__losang_selfunc(int flag);
static void cityselect__losang_unselfunc(int flag);
static int cityselect__losang_choosefunc(void);
static void cityselect__newyork_selfunc(int flag);
static void cityselect__newyork_unselfunc(int flag);
static int cityselect__newyork_choosefunc(void);

/* Menu strings (0x1C0320..0x1C03B1), in address order. */
static char unk_1C0320[] = "";

/* 0x1CDEDC: NOTE: write-only in this file and the city selfuncs; role unresolved. */
int cityselect_state;

/* 0x1CDFC0 and 0x1CDFE8: city name graphic and the menu labels. */
FE_POLY cityselect_polyitems[2] =
{
	{ 327, 182, unk_1C0320, 1, 0, 0, { 255, 255, 255, 255 }, 4 },
	{   0,   0, NULL,       4, 0, 0, {   0,   0,   0,   0 }, 0 },
};

FE_TEXT cityselect_textitems[6] =
{
	{  40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  26, 210, 0, 0, 0, 0, NULL,            { 255, 255, 255, 255 } },
	{  26, 250, 0, 0, 0, 0, NULL,            { 255, 255, 255, 255 } },
	{  26, 290, 0, 0, 0, 0, NULL,            { 255, 255, 255, 255 } },
	{  26, 330, 0, 0, 0, 0, NULL,            { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL,            { 255, 255, 255, 255 } },
};

/* 0x1CE048: Miami, San Francisco, Los Angeles, New York. */
static FE_BUTTON cityselect_menufunc[4] =
{
	{ cityselect__miami_selfunc,    cityselect__miami_unselfunc,    cityselect__miami_choosefunc,    0, 0, 3, 1 },
	{ cityselect__sanfran_selfunc,  cityselect__sanfran_unselfunc,  cityselect__sanfran_choosefunc,  1, 1, 0, 2 },
	{ cityselect__losang_selfunc,   cityselect__losang_unselfunc,   cityselect__losang_choosefunc,   2, 2, 1, 3 },
	{ cityselect__newyork_selfunc,  cityselect__newyork_unselfunc,  cityselect__newyork_choosefunc,  3, 3, 2, 0 },
};

/* 0x1CE088..0x1CE0BC. */
static int cityselect_selection;
static int cityselect_titles[5] = { GTXT_QuickRaceTitle, GTXT_QuickChaseTitle, GTXT_TakeARideTitle, GTXT_SurvivalTitle, GTXT_CarnageTitle };	/* [A] Carnage */
int cityselect_citynames[4] = { GTXT_Miami, GTXT_SanFrancisco, GTXT_LosAngeles, GTXT_NewYork };
static char *cityselect_picnames[4] = { "MIAMI", "SF2", "LA2", "NY2" };
static int cityselect_pic_y[4] = { 182, 168, 194, 156 };

/* 0x1D2D10 and 0x1D2DB0 (bss). */
/* NOTE: [A] psx-pc: FE_QUAD for the POLY_FT4 (femain.h) */
static FE_QUAD cityselect_citypics[4];
FE_QUAD *cityselect_curcitypic;

// [0x1C41D8] [D]
// NOTE: frontend (guess): runs the city menu (Take A Ride, Survival).
int SelectCity(void)
{
	int i;
	int ret;

	cityselect_state = 0;
	cityselect_selection = 0;
	FESetMenu(cityselect_menufunc, 4, 0);
	cityselect_textitems[0].text = gLanguageStrings[cityselect_titles[gCityMenuTitle]];
	for ( i = 0; i < 4; ++i )
		cityselect_textitems[i + 1].text = gLanguageStrings[cityselect_citynames[i]];
	if ( gNumCitiesOpen < 4 )
	{
		for ( i = gNumCitiesOpen + 1; i <= 4; ++i )
		{
			cityselect_textitems[i].color.r = 48;
			cityselect_textitems[i].color.g = 48;
			cityselect_textitems[i].color.b = 48;
		}
	}
	switch ( gNumCitiesOpen )
	{
		case 1:
			cityselect_menufunc[0].d = 0;
			cityselect_menufunc[0].u = 0;
			break;
		case 2:
			cityselect_menufunc[0].u = 1;
			cityselect_menufunc[0].d = 1;
			cityselect_menufunc[1].u = 0;
			cityselect_menufunc[1].d = 0;
			break;
		case 3:
			cityselect_menufunc[0].u = 2;
			cityselect_menufunc[0].d = 1;
			cityselect_menufunc[1].u = 0;
			cityselect_menufunc[1].d = 2;
			cityselect_menufunc[2].u = 1;
			cityselect_menufunc[2].d = 0;
			break;
		default:
			cityselect_menufunc[0].u = 3;
			cityselect_menufunc[0].d = 1;
			cityselect_menufunc[1].u = 0;
			cityselect_menufunc[1].d = 2;
			cityselect_menufunc[2].u = 1;
			cityselect_menufunc[2].d = 3;
			cityselect_menufunc[3].u = 2;
			cityselect_menufunc[3].d = 0;
			break;
	}
	SetupCityPictures();
	FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 1);
	for ( ;; )
	{
		ReadInput();
		ret = HandleMenu(cityselect_menufunc, &cityselect_selection);
		if ( ret != 0 )
			break;
		DrawFrontend();
		DrawCityPicture();
		DrawMenu(cityselect_textitems);
		EndFrame();
	}
	if ( ret == -1 )
		return 0;
	return ret;
}

// [0x1C43EC] [D]
// NOTE: frontend menu handler, name in the PC scheme; item not in Driver PC or shared by several items.
static void cityselect__miami_selfunc(int flag)
{
	cityselect_polyitems[0].text = "MIAMI";	/* 0x1C03AC, the picture name, not "Miami" */
	cityselect_polyitems[0].x = 327;
	cityselect_polyitems[0].y = 182;
	cityselect_textitems[1].font = 1;
	cityselect_state = 0;
	GameLevel = 0;
	cityselect_curcitypic = cityselect_citypics;
}

// [0x1C4440] [D]
// NOTE: frontend menu handler; see above for the name.
static void cityselect__miami_unselfunc(int flag)
{
	cityselect_textitems[1].font = 0;
}

// [0x1C444C] [D] [A]
// NOTE: frontend menu handler; see above for the name.
// NOTE: [A] psx-pc: the city of Carnage too, as Survival.
static int cityselect__miami_choosefunc(void)
{
	int result;

	if ( GameType == GT_SURVIVAL || GameType == GT_CARNAGE )	/* [A] Carnage */
	{
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
		return 1;
	}
	FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
	gCurrentMissionNumber = 120;
	result = SelectDayNight();
	if ( result == 0 )
	{
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 1);
		return 0;
	}
	return result;
}

// [0x1C44FC] [D]
// NOTE: frontend menu handler, name in the PC scheme; see above.
static void cityselect__sanfran_selfunc(int flag)
{
	cityselect_polyitems[0].text = "San Francisco";
	cityselect_polyitems[0].x = 328;
	cityselect_polyitems[0].y = 154;
	cityselect_textitems[2].font = 1;
	cityselect_state = 0;
	GameLevel = 1;
	cityselect_curcitypic = &cityselect_citypics[1];
}

// [0x1C4554] [D]
// NOTE: frontend menu handler; see above for the name.
static void cityselect__sanfran_unselfunc(int flag)
{
	cityselect_textitems[2].font = 0;
}

// [0x1C4560] [D] [A]
// NOTE: frontend menu handler; see above for the name.
// NOTE: [A] psx-pc: the city of Carnage too, as Survival.
static int cityselect__sanfran_choosefunc(void)
{
	int result;

	if ( GameType == GT_SURVIVAL || GameType == GT_CARNAGE )	/* [A] Carnage */
	{
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
		return 1;
	}
	FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
	gCurrentMissionNumber = 122;
	result = SelectDayNight();
	if ( result == 0 )
	{
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 1);
		return 0;
	}
	return result;
}

// [0x1C4610] [D]
// NOTE: frontend menu handler, name in the PC scheme; see above.
static void cityselect__losang_selfunc(int flag)
{
	cityselect_polyitems[0].text = "Los Angeles";
	cityselect_polyitems[0].x = 328;
	cityselect_polyitems[0].y = 200;
	cityselect_textitems[3].font = 1;
	cityselect_state = 0;
	GameLevel = 3;
	cityselect_curcitypic = &cityselect_citypics[2];
}

// [0x1C4668] [D]
// NOTE: frontend menu handler; see above for the name.
static void cityselect__losang_unselfunc(int flag)
{
	cityselect_textitems[3].font = 0;
}

// [0x1C4674] [D] [A]
// NOTE: frontend menu handler; see above for the name. Los Angeles does not
// run the day/night menu in the original.
// NOTE: [A] psx-pc: DrawSync, VSync and SetDispMask are left out (EndFrame waits for the vertical blank).
// NOTE: [A] psx-pc: the city of Carnage too, as Survival.
static int cityselect__losang_choosefunc(void)
{
	if ( GameType == GT_SURVIVAL || GameType == GT_CARNAGE )	/* [A] Carnage */
	{
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
	}
	else
	{
		EndFrame();
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
		gCurrentMissionNumber = 124;
	}
	return 1;
#if 0 // the PSX code
	if ( GameType == GT_SURVIVAL )
	{
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
	}
	else
	{
		EndFrame();
		DrawSync(0);
		VSync(0);
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
		SetDispMask(0);
		gCurrentMissionNumber = 124;
	}
	return 1;
#endif
}

// [0x1C46FC] [D]
// NOTE: frontend menu handler, name in the PC scheme; see above.
static void cityselect__newyork_selfunc(int flag)
{
	cityselect_polyitems[0].text = "New York";
	cityselect_polyitems[0].x = 327;
	cityselect_polyitems[0].y = 138;
	cityselect_textitems[4].font = 1;
	cityselect_state = 0;
	GameLevel = 5;
	cityselect_curcitypic = &cityselect_citypics[3];
}

// [0x1C4754] [D]
// NOTE: frontend menu handler; see above for the name.
static void cityselect__newyork_unselfunc(int flag)
{
	cityselect_textitems[4].font = 0;
}

// [0x1C4760] [D] [A]
// NOTE: frontend menu handler; see above for the name.
// NOTE: [A] psx-pc: the city of Carnage too, as Survival.
static int cityselect__newyork_choosefunc(void)
{
	int result;

	if ( GameType == GT_SURVIVAL || GameType == GT_CARNAGE )	/* [A] Carnage */
	{
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
		return 1;
	}
	FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 0);
	gCurrentMissionNumber = 125;
	result = SelectDayNight();
	if ( result == 0 )
	{
		FEOpenCloseScreen(cityselect_polyitems, cityselect_textitems, 1);
		return 0;
	}
	return result;
}

// [0x1C4810] [D] [A]
// NOTE: frontend (guess): builds the four city picture polys.
// The LIBGPU setPolyFT4 macro is expanded here, as in the IDA pseudocode.
// NOTE: [A] psx-pc: the pictures are FE_QUAD (FE_SetQuad: the same corners, UVs, colour, tpage and CLUT).
void SetupCityPictures(void)
{
	int i;
	TEXTURE_DETAILS info;

	for (i = 0; i < 4; ++i)
	{
		frontend__GetTextureDetails(cityselect_picnames[i], &info);
		FE_SetQuad(&cityselect_citypics[i], 160, cityselect_pic_y[i], &info, 0);
	}
	cityselect_curcitypic = cityselect_citypics;
#if 0 // the PSX code
	int i;
	POLY_FT4 *poly;
	char **name;
	TEXTURE_DETAILS info;

	i = 0;
	poly = cityselect_citypics;
	name = cityselect_picnames;
	do
	{
		frontend__GetTextureDetails(*name, &info);
		setPolyFT4(poly);
		poly->r0 = 0x80;
		poly->g0 = 0x80;
		poly->b0 = 0x80;
		poly->x0 = 160;
		poly->y0 = cityselect_pic_y[i];
		poly->x1 = info.coords.u1 - info.coords.u0 + 161;
		poly->x2 = 160;
		poly->y1 = cityselect_pic_y[i];
		poly->y2 = cityselect_pic_y[i] + 1 + info.coords.v2 - info.coords.v0;
		poly->x3 = info.coords.u1 - info.coords.u0 + 161;
		poly->y3 = cityselect_pic_y[i] + 1 + info.coords.v2 - info.coords.v0;
		poly->tpage = info.tpageid;
		poly->clut = GetClut(960, info.clutid + 256);
		poly->u0 = info.coords.u0;
		poly->v0 = info.coords.v0;
		poly->u1 = info.coords.u1;
		poly->v1 = info.coords.v1;
		poly->u2 = info.coords.u2;
		poly->v2 = info.coords.v2;
		poly->u3 = info.coords.u3;
		poly->v3 = info.coords.v3;
		++name;
		++i;
		++poly;
	}
	while ( i < 4 );
	cityselect_curcitypic = cityselect_citypics;
#endif
}

// [0x1C49C8] [D] [A]
// NOTE: frontend (guess): adds the selected city picture poly to OT order 2.
// NOTE: [A] psx-pc: the quad through the 2D drawing (FE_AddQuad).
void DrawCityPicture(void)
{
	FE_AddQuad(2, cityselect_curcitypic);
#if 0 // the PSX code
	addPrimOT(current->ot, 2, cityselect_curcitypic);
#endif
}
