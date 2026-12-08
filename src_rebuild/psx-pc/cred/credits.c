#include "driver.h"
/* Driver 1 PSX - end credits.
   IDA folder: CRED/CREDITS.C, addresses 0x1A06B8-0x1A1C0C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "Engine/3dfx/gfxinit.h"	/* [A] psx-pc: the view of the 3D */
#include "Engine/3dfx/tset.h"		/* [A] psx-pc: the texture store */
#include "game/draw2d.h"			/* [A] psx-pc: the 2D through Glide */
#include "Engine/mdec.h"				/* [A] psx-pc: the photos, in place of libpress */

/* [A] psx-pc: the PSX code of the functions marked [A] is in psx/cred/credits.c */

/* the PSX screen: the width of the game's picture (credits_screen_width) and the scrolling go by it */
#define CREDITS_SCREEN_W	512
#define CREDITS_VIEW_W		240		/* of the game's picture beside the list */
#define CREDITS_TOP			48		/* the list is hidden above, by the logo */

/* [A] psx-pc: the credits are drawn on the 640 x 480 of the PC HUD (D2_SetHud), the sizes and places of
   the PC credits (game6.4g/credits.c): the list in the middle of the right half. The entries keep the
   gaps and the speed of the PSX (2 of these lines a PSX one), which the length of the replay fits */
#define CREDITS_HUD_W		640
#define CREDITS_HUD_H		480
#define CREDITS_HEAD_H		96		/* black under the Driver logo */
#define CREDITS_HEAD_Y		10
#define CREDITS_FOOT_Y		456		/* black below */
#define CREDITS_EDGE_H		32		/* the list goes dark over these lines at both ends */
#define CREDITS_PHOTO_HUD_W	84
#define CREDITS_PHOTO_HUD_H	128
#define CREDITS_BORDER		6

#define CREDITS_PHOTO_W		80		/* texels */
#define CREDITS_PHOTO_H		64
#define CREDITS_STRIP_W		16		/* of the colour picture: 5 strips, 4 to a row of the page */
#define CREDITS_STRIPS		5
#define CREDITS_PHOTO_TPAGE	62		/* 4 bit, ABR 1, VRAM 896,256 */
#define CREDITS_MDEC_TPAGE	318		/* the same page, 15 bit */
#define CREDITS_DARK_TPAGE	64		/* ABR 2, subtractive */

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct CREDITS_INFO_PSX CREDITS_INFO_PSX;

struct CREDITS_INFO_PSX
{
  short type;
  unsigned char data;
  unsigned char slot;
  char *text;
};
DR_SIZE(CREDITS_INFO_PSX, 8);
/* ---- end of IDB types ---- */

/* Credit strings at 0x1A0000..0x1A1AB8, in address order. */
static char asc_1A05C4[] = "...";
static char credits_empty_text[] = "";

/* Credits table at 0x1A1ADC (140 entries plus the type-10 terminator). */
static CREDITS_INFO_PSX credits[141] =
{
	{ 4, 0, 0, credits_empty_text },
	{ 1, 1, 0, "Game Concepts and Design" },
	{ 3, 18, 0, credits_empty_text },
	{ 2, 0, 0, "Martin Edmondson" },
	{ 2, 1, 0, "Programmers" },
	{ 3, 9, 0, credits_empty_text },
	{ 2, 0, 0, "Derrick Owens" },
	{ 3, 26, 0, credits_empty_text },
	{ 2, 0, 0, "Tony Oakden" },
	{ 3, 5, 0, credits_empty_text },
	{ 2, 0, 0, "Christopher Phillips" },
	{ 3, 29, 0, credits_empty_text },
	{ 2, 0, 0, "Will Musson" },
	{ 3, 14, 0, credits_empty_text },
	{ 2, 0, 0, "James Fowlston" },
	{ 3, 15, 0, credits_empty_text },
	{ 2, 0, 0, "Jeanette Phillips" },
	{ 2, 1, 0, "PC Programmers" },
	{ 1, 0, 0, "Lead Programmer" },
	{ 3, 20, 0, credits_empty_text },
	{ 1, 0, 0, "Nathan Whitaker" },
	{ 3, 28, 0, credits_empty_text },
	{ 1, 0, 0, "Wayne Coles" },
	{ 0, 2, 0, asc_1A05C4 },
	{ 0, 0, 0, "Russell Lazzari" },
	{ 1, 2, 0, asc_1A05C4 },
	{ 3, 24, 0, credits_empty_text },
	{ 2, 0, 0, "Steve Burrows" },
	{ 2, 1, 0, "Artists" },
	{ 3, 7, 0, credits_empty_text },
	{ 2, 0, 0, "David Oxford" },
	{ 3, 2, 0, credits_empty_text },
	{ 2, 0, 0, "Andrew Sharrat" },
	{ 3, 19, 0, credits_empty_text },
	{ 2, 0, 0, "Mick McCallion" },
	{ 3, 6, 0, credits_empty_text },
	{ 2, 0, 0, "Daniel Oxford" },
	{ 3, 3, 0, credits_empty_text },
	{ 2, 0, 0, "Carl Jackson" },
	{ 3, 10, 0, credits_empty_text },
	{ 2, 0, 0, "Douglas Kalberg" },
	{ 3, 23, 0, credits_empty_text },
	{ 2, 0, 0, "Steven Adams" },
	{ 3, 4, 0, credits_empty_text },
	{ 2, 0, 0, "Christopher Willacy" },
	{ 3, 26, 0, credits_empty_text },
	{ 2, 0, 0, "Andrew Bales" },
	{ 3, 8, 0, credits_empty_text },
	{ 2, 0, 0, "David Oxford Jnr" },
	{ 3, 0, 0, credits_empty_text },
	{ 2, 0, 0, "Aidan Wilson" },
	{ 3, 12, 0, credits_empty_text },
	{ 2, 0, 0, "Jack Couvela" },
	{ 0, 2, 0, asc_1A05C4 },
	{ 0, 0, 0, "Phil Baxter" },
	{ 2, 2, 0, asc_1A05C4 },
	{ 2, 1, 0, "3D Artists" },
	{ 3, 22, 0, credits_empty_text },
	{ 2, 0, 0, "Simon McKeown" },
	{ 3, 21, 0, credits_empty_text },
	{ 2, 0, 0, "Shaun Stephenson" },
	{ 3, 17, 0, credits_empty_text },
	{ 2, 0, 0, "Marcus Hardy" },
	{ 3, 16, 0, credits_empty_text },
	{ 2, 0, 0, "Marcel Simons" },
	{ 3, 25, 0, credits_empty_text },
	{ 2, 0, 0, "Stuart Dobbs" },
	{ 2, 1, 0, "Mission Scripting" },
	{ 3, 27, 0, credits_empty_text },
	{ 2, 0, 0, "Tony Roberts" },
	{ 3, 1, 0, credits_empty_text },
	{ 2, 0, 0, "Andreas Tawn" },
	{ 1, 1, 0, "Project Manager" },
	{ 3, 11, 0, credits_empty_text },
	{ 2, 0, 0, "Gareth Edmondson" },
	{ 0, 1, 0, "Additional Work" },
	{ 0, 0, 0, "Mark Sample" },
	{ 0, 0, 0, "Matthew Gibson" },
	{ 0, 0, 0, "Mark Terry" },
	{ 0, 0, 0, "Guillermo Perez Laurrauri" },
	{ 1, 0, 0, "David Demoret" },
	{ 0, 1, 0, "Story & Screen Play" },
	{ 1, 0, 0, "Maurice Suckling" },
	{ 0, 1, 0, "In-game Music" },
	{ 1, 0, 0, "Allister Brimble" },
	{ 0, 1, 0, "Sound Effects" },
	{ 1, 0, 0, "Will Davis" },
	{ 0, 1, 0, "Cut Scene" },
	{ 0, 1, 0, "Sound Production" },
	{ 1, 0, 0, "The Sound House" },
	{ 0, 1, 0, "Digital Dubbing Mixer" },
	{ 1, 0, 0, "Mike Stewart" },
	{ 0, 1, 0, "Digital Dubbing Editor" },
	{ 1, 0, 0, "Phil Wood" },
	{ 0, 1, 0, "English Language" },
	{ 0, 1, 0, "Voice Recording" },
	{ 1, 0, 0, "Maverick Media" },
	{ 0, 1, 0, "Director" },
	{ 1, 0, 0, "Seamus Masterson" },
	{ 0, 1, 0, "Production Assistant" },
	{ 1, 0, 0, "Sarah Heywood" },
	{ 0, 1, 0, "English Language" },
	{ 0, 1, 0, "Voice Actors" },
	{ 0, 0, 0, "Brad Lavelle" },
	{ 0, 0, 0, "Enn Reitel" },
	{ 0, 0, 0, "Kenny Andrews" },
	{ 0, 0, 0, "John Sharian" },
	{ 0, 0, 0, "Jonnie Fiori" },
	{ 0, 0, 0, "Dan Russel" },
	{ 0, 0, 0, "Melanie Nicholson" },
	{ 1, 0, 0, "James Carol Jordan" },
	{ 4, 1, 0, credits_empty_text },
	{ 0, 1, 0, "Producer" },
	{ 1, 0, 0, "Pete Hawley" },
	{ 0, 1, 0, "Manual Written by" },
	{ 1, 0, 0, "Pete Hawley" },
	{ 0, 1, 0, "Assistant Producer" },
	{ 1, 0, 0, "Tim Mawson" },
	{ 0, 1, 0, "Quality Assurance" },
	{ 0, 0, 0, "Mark Smikle" },
	{ 0, 0, 0, "Will Carter" },
	{ 0, 0, 0, "Germaine Mendes" },
	{ 0, 0, 0, "Paul McGinniss" },
	{ 0, 0, 0, "Richard Pareja" },
	{ 0, 0, 0, "Dan McNeil" },
	{ 0, 0, 0, "Tim Wileman" },
	{ 0, 0, 0, "Andrew Azorbo" },
	{ 0, 0, 0, "Wayne Gatley" },
	{ 1, 0, 0, "Andrew Theodoulou" },
	{ 0, 1, 0, "Product Development" },
	{ 0, 1, 0, "Services Manager" },
	{ 1, 0, 0, "Kevin Turner" },
	{ 0, 1, 0, "QA Manager" },
	{ 1, 0, 0, "Graham Axford" },
	{ 0, 1, 0, "Localization Manager" },
	{ 1, 0, 0, "Neil McKenna" },
	{ 0, 1, 0, "Development Director" },
	{ 1, 0, 0, "Graeme Boxall" },
	{ 0, 1, 0, "Publishing Director" },
	{ 1, 0, 0, "Marc Swallow" },
	{ 10, 255, 0, credits_empty_text },
};

/* Data at 0x1A1AB8..0x1B3874, in address order. */
static int credits_mdec_active = 0;
static int credits_end_counter = 0;
static int dword_1A1AC4 = 0;
static int credits_margins[5] = { 16, 32, 62, 80, 80 };
/* The table itself is emitted in CREDITS_DATA above, in address order. */
/* NOTE: [A] psx-pc: the border of the PC photos, 6 pixels at each side; the PSX has -4, -4, 85, 4;
   -5, -4, 5, 72; 80, -4, 2, 72; -4, 64, 85, 4 on its screen */
static RECT16 credits_photo_border[4] =
{
	{ -CREDITS_BORDER, -CREDITS_BORDER, CREDITS_PHOTO_HUD_W + 2 * CREDITS_BORDER, CREDITS_BORDER },
	{ -CREDITS_BORDER, 0, CREDITS_BORDER, CREDITS_PHOTO_HUD_H },
	{ CREDITS_PHOTO_HUD_W, 0, CREDITS_BORDER, CREDITS_PHOTO_HUD_H },
	{ -CREDITS_BORDER, CREDITS_PHOTO_HUD_H, CREDITS_PHOTO_HUD_W + 2 * CREDITS_BORDER, CREDITS_BORDER },
};
static RGB credits_pens[4] =
{
	{ 128, 128, 128, 0 },
	{ 156, 104, 0, 0 },
	{ 40, 40, 40, 0 },
	{ 0, 0, 0, 0 },
};
static int dword_1A1F88 = 0;
static int credits_ypos[141];
static int credits_current_texture_slot = 0;
static int credits_current_entry = 0;
static int dword_1B3800 = 0;
static int dword_1B3808 = 0;
static int credits_texture_slots[2] = { 0, 0 };
static unsigned char *credits_faces_data = 0;
static int credits_scrollpos = 0;
static int credits_screen_width = 0;
static int credits_screen_width_step = 0;

/* [A] psx-pc: the two photo slots, what InitCredits puts into credits_photo_prims */
static const struct { unsigned char u, v; unsigned short clut; } credits_photo_slots[2] =
{
	{ 128, 128, 28731 },
	{ 0, 192, 28795 },
};

/* Data owned by this file: the IDB types and initial values, in address order. */
TEXTURE_DETAILS credits_reflec_tex;	/* 0x1A3828 */
TEXTURE_DETAILS credits_gt_tex;	/* 0x1A3836 */
TEXTURE_DETAILS credits_dlogo_tex;	/* 0x1A3850 */

// [A]
// The width of the game's picture on the 640 of the PC screen: 640, half of it beside the list.
static float CreditsPictureWidth(void)
{
	return CREDITS_HUD_W - (CREDITS_SCREEN_W - credits_screen_width) * (CREDITS_HUD_W / 2) / (float)(CREDITS_SCREEN_W - CREDITS_VIEW_W);
}

// [A]
// The left edge of the black part, in HUD pixels from the left of the view (wider than 640 on a window
// wider than 4:3, D2_HudViewWidth).
static int CreditsListLeft(void)
{
	return (int)(CreditsPictureWidth() * D2_HudViewWidth() / CREDITS_HUD_W + 0.5f);
}

// [A]
// The middle of the list: of the half of the view it is in.
static int CreditsMiddle(void)
{
	return CreditsListLeft() + (int)(D2_HudViewWidth() * 0.25f + 0.5f);
}

// [A]
// A texture of the credits, a texel a pixel as on the PC, centred on the list.
static void AddCreditsTexture(int ot, TEXTURE_DETAILS *texture, int y)
{
	int w;

	w = texture->coords.u3 - texture->coords.u0;

	D2_AddSprite(ot, 0, CreditsMiddle() - w / 2, y, w, texture->coords.v3 - texture->coords.v0,
		texture->coords.u0, texture->coords.v0, texture->clutid, D2_RGB(128, 128, 128));
	D2_AddDrawMode(ot, texture->tpageid);
}

// [A]
// A rectangle that darkens what is behind it, 255 to black, from top to bottom; a draw mode of ABR 2
// must be added after it.
static void AddCreditsGradient(int ot, int x, int y, int w, int h, int top, int bottom)
{
	D2_VERT v[4];
	int i;

	memset(v, 0, sizeof(v));
	for ( i = 0; i < 4; i++ )
	{
		v[i].x = (short)((i & 1) ? x + w : x);
		v[i].y = (short)((i & 2) ? y + h : y);
		v[i].r = v[i].g = v[i].b = (unsigned char)((i & 2) ? bottom : top);
	}

	D2_AddPoly(ot, 4, D2_SEMITRANS | D2_GOURAUD, 0, 0, v);
}

// [A]
// The ends of the list go dark, as on the PC (game6.4g DrawCredits: FlatPoly2, FlatPoly); over the
// list (OT 3 - 5), under the logo (OT 1).
static void DrawCreditsEdges(void)
{
	int left;
	int width;

	if ( credits_screen_width == CREDITS_SCREEN_W )
		return;

	left = CreditsListLeft();
	width = (int)D2_HudViewWidth() + 1 - left;

	AddCreditsGradient(2, left, CREDITS_HEAD_H, width, CREDITS_EDGE_H, 255, 0);
	AddCreditsGradient(2, left, CREDITS_FOOT_Y - CREDITS_EDGE_H, width, CREDITS_EDGE_H, 0, 255);
	D2_AddTile(2, 0, left, CREDITS_FOOT_Y, width, CREDITS_HUD_H - CREDITS_FOOT_Y, D2_RGB(0, 0, 0));
	D2_AddDrawMode(2, CREDITS_DARK_TPAGE);
}

// [0x1A06B8] [D] [A]
// NOTE: [A] psx-pc: no MDEC buffers and tables (Engine/mdec.c); the photo prims are credits_photo_slots.
void InitCredits(void)
{
	int y_pos;
	CREDITS_INFO_PSX *entry;
	int *ypos_ptr;
	int type;

	gHudEnabled = 0;
	credits_faces_data = (unsigned char *)mallocptr;
	mallocptr += Loadfile("GFX\\FACES.TEX", mallocptr);
	y_pos = 128;
	credits_mdec_active = 0;
	dword_1B3808 = 0;
	dword_1A1F88 = 0;
	dword_1B3800 = -1;
	dword_1A1AC4 = 0;
	credits_screen_width = CREDITS_SCREEN_W;
	credits_scrollpos = -256;
	credits_current_entry = 0;
	credits_end_counter = 0;
	credits_texture_slots[1] = -1;
	credits_texture_slots[0] = -1;
	credits_current_texture_slot = 0;
	credits_screen_width_step = -2;
	if ( credits[0].type != 10 )
	{
		entry = credits;
		ypos_ptr = credits_ypos;
		do
		{
			*ypos_ptr = y_pos;
			type = entry->type;
			++entry;
			++ypos_ptr;
			y_pos += credits_margins[type];
		}
		while ( entry->type != 10 );
	}
}

// [0x1A0974] [D] [A]
// FACES.TEX: per photo the offsets of its MDEC stream (the colour picture) and of its 4 bit image.
// NOTE: [A] psx-pc: the images go to the texture store. The colour picture is decoded at once, so
// CreditsDCTOutCallback (0x1A088C), which loaded its strips as the MDEC gave them, is left out and
// credits_mdec_active stays 0. The result is not used (the PSX returns 0 too).
int GetCreditsTexture(int photo_index, int texture_slot)
{
	unsigned short picture[CREDITS_PHOTO_W * CREDITS_PHOTO_H];
	unsigned short strip[CREDITS_STRIP_W * CREDITS_PHOTO_H];
	int *face_entry;
	unsigned char *image;
	RECT16 rect;
	int i;
	int y;

	face_entry = (int *)&credits_faces_data[8 * photo_index];
	image = &credits_faces_data[face_entry[1]];

	rect.x = 944;
	rect.y = texture_slot + 448;
	rect.w = 16;
	rect.h = 1;
	LoadClutImage(&rect, image + 0x14);

	if ( texture_slot != 0 )
	{
		rect.x = 896;
		rect.y = 448;
	}
	else
	{
		rect.x = 928;
		rect.y = 384;
	}
	rect.w = 20;
	rect.h = CREDITS_PHOTO_H;
	LoadTPageImage(&rect, image + 0x40);

	memset(picture, 0, sizeof(picture));
	if ( !DecodeMdecPicture(&credits_faces_data[face_entry[0]], face_entry[1] - face_entry[0],
			CREDITS_PHOTO_W, CREDITS_PHOTO_H, 1, picture) )
		printInfo("GetCreditsTexture: bad picture %d\n", photo_index);

	rect.x = 16 * ((5 * texture_slot) & 3) + 896;
	rect.y = (((5 * texture_slot) >> 2) << 6) + 256;
	rect.w = CREDITS_STRIP_W;
	for ( i = 0; i < CREDITS_STRIPS; i++ )
	{
		for ( y = 0; y < CREDITS_PHOTO_H; y++ )
			memcpy(&strip[y * CREDITS_STRIP_W], &picture[y * CREDITS_PHOTO_W + i * CREDITS_STRIP_W], CREDITS_STRIP_W * sizeof(strip[0]));

		LoadTPageImage(&rect, strip);

		rect.x += CREDITS_STRIP_W;
		if ( rect.x == 960 )
		{
			rect.x = 896;
			rect.y += 64;
		}
	}
	return 0;
}

// [0x1A0B0C] [D] [A]
// Four 250-grey tiles round the photo, from credits_photo_border.
// NOTE: [A] psx-pc: drawn through Glide (game/draw2d.c) on the 640 x 480 of the PC HUD, as the
// functions below.
void DrawBorderBox(short x, short y)
{
	RECT16 *border;
	int i;

	for ( i = 0; i < 4; i++ )
	{
		border = &credits_photo_border[i];
		D2_AddTile(4, 0, border->x + x, border->y + y, border->w, border->h, D2_RGB(250, 250, 250));
	}
}

// [0x1A0BE8] [D] [A]
// The colour picture of the photo in its five 16 x 64 strips, added to the 4 bit one.
// NOTE: [A] psx-pc: sprites with a draw mode in place of the POLY_FT4s, whose u, v one past the strip
// would filter in the next one.
void DrawCreditsPhotoOverlay(short x, short y, int textureSlot, unsigned char fade)
{
	float w;
	int texel;
	int i;

	w = (float)CREDITS_PHOTO_HUD_W / CREDITS_STRIPS;
	texel = 5 * textureSlot;

	for ( i = 0; i < CREDITS_STRIPS; i++, texel++ )
	{
		D2_AddSpriteF(3, D2_SEMITRANS, x + i * w, y, w, CREDITS_PHOTO_HUD_H,
			(texel & 3) * CREDITS_STRIP_W, (texel >> 2) << 6, CREDITS_STRIP_W, CREDITS_PHOTO_H, 0, D2_RGB(fade, fade, fade));
	}

	D2_AddDrawMode(3, CREDITS_MDEC_TPAGE);
}

// [0x1A0D40] [D] [A]
// The Driver logo above the list, on a black tile that hides what scrolls out.
// NOTE: [A] fixes a bug of the game: the texture is read at 0x1B3850, which nothing fills;
// InitTextureNames writes it to 0x1A3850 (credits_dlogo_tex), 0x10000 lower.
void DrawCreditsBackground(void)
{
	int left;

	left = CreditsListLeft();

	/* drawn in the reverse order: the tile, the logo */
	AddCreditsTexture(1, &credits_dlogo_tex, CREDITS_HEAD_Y);
	D2_AddTile(1, 0, left, 0, (int)D2_HudViewWidth() + 1 - left, CREDITS_HEAD_H, D2_RGB(0, 0, 0));
}

// [0x1A0F1C] [D] [A]
// A photo with its border; 0 when it is above the list.
// NOTE: the colour picture is added for photo 9 only, as in the original.
// NOTE: [A] psx-pc: a sprite in place of the POLY_FT4, see DrawCreditsPhotoOverlay.
int DrawCreditsTextWithTexture(int texture_slot, int y_pos)
{
	int fade;
	int x;
	int y;

	if ( y_pos + 72 < CREDITS_TOP )
		return 0;

	fade = 176 - y_pos;
	if ( fade < 0 )
		fade = 0;
	else if ( fade > 40 )
		fade = 40;

	x = CreditsMiddle() - CREDITS_PHOTO_HUD_W / 2;
	y = y_pos * 2;

	if ( credits_texture_slots[texture_slot] == 9 )
		DrawCreditsPhotoOverlay(x, y, texture_slot, fade);

	D2_AddSpriteF(3, D2_SEMITRANS, (float)x, (float)y, CREDITS_PHOTO_HUD_W, CREDITS_PHOTO_HUD_H,
		credits_photo_slots[texture_slot].u, credits_photo_slots[texture_slot].v, CREDITS_PHOTO_W, CREDITS_PHOTO_H,
		credits_photo_slots[texture_slot].clut, D2_RGB(128, 128, 128));
	D2_AddDrawMode(3, CREDITS_PHOTO_TPAGE);

	DrawBorderBox(x, y);
	return 1;
}

// [0x1A10D4] [D] [A]
// Moves the game's picture to the left to make room for the list, and back at the end.
// NOTE: [A] psx-pc: the picture takes the left half, as on the PC. Only the centre of the view moves
// (SetGeomOffset): the PSX also squeezes the picture to the width left (aspect.m[0][0]); here it keeps
// its proportions and the black tile cuts it.
// NOTE: [A] psx-pc: the picture starts at the edge of the window. The PSX leaves (512 - width) / 8
// black at the left, by a second tile, and has the centre that much to the right (guess: for the
// edges a TV hides).
void SetCreditsScreenWidth(void)
{
	int left;

	credits_screen_width += credits_screen_width_step;
	if ( credits_screen_width < CREDITS_VIEW_W )
		credits_screen_width = CREDITS_VIEW_W;
	else if ( credits_screen_width > CREDITS_SCREEN_W )
		credits_screen_width = CREDITS_SCREEN_W;

	SetViewCentreX(CreditsPictureWidth() * 0.5f / CREDITS_HUD_W);

	if ( credits_screen_width < CREDITS_SCREEN_W )
	{
		left = CreditsListLeft();
		D2_AddTile(6, 0, left, 0, (int)D2_HudViewWidth() + 1 - left, CREDITS_HUD_H, D2_RGB(0, 0, 0));
	}
}

// [0x1A1294] [D] [A]
// A line of the list, centred; 0 when it is above the list. Unknown characters are left out.
// NOTE: [A] psx-pc: the glyphs as large as the PC ones, from the last one, as PrintString has them on
// the HUD space (each over the shadow of the one before it).
int DrawCreditsText(char *text, int y_pos, int pen)
{
	RGB *colour;
	OUT_FONTINFO *font;
	float right;
	int ch;
	int i;

	if ( y_pos + 16 < CREDITS_TOP )
		return 0;

	colour = &credits_pens[pen];
	right = CreditsMiddle() + StringWidth((unsigned char *)text) * 0.5f;

	for ( i = (int)strlen(text) - 1; i >= 0; i-- )
	{
		ch = (unsigned char)text[i];

		if ( ch == ' ' )
		{
			right -= 6 * HUD_FONT_STEP;
		}
		else if ( AsciiTable[ch] != 255 )
		{
			font = &fontinfo[AsciiTable[ch]];
			right -= font->width * HUD_FONT_STEP;
			D2_AddSpriteF(4, D2_SEMITRANS, right, y_pos * 2 + HUD_FONT_TOP + font->offy * HUD_FONT_H,
				font->width * HUD_FONT_W, font->height * HUD_FONT_H,
				font->x, (unsigned char)(font->y - 53), font->width, font->height, fontclutid,
				D2_RGB(colour->r, colour->g, colour->b));
			D2_SetGlyph(font->width, font->height);
		}
	}

	D2_AddDrawMode(4, fonttpage);
	return 1;
}

// [0x1A14D8] [D] [A]
// Logo 0 Reflections, 1 GT; 0 when it is above the list.
// NOTE: [A] fixes a bug of the game, as in DrawCreditsBackground: the textures are read at 0x1B3828,
// InitTextureNames writes them to 0x1A3828 (credits_reflec_tex, credits_gt_tex).
int DrawCreditsLogo(int logo, int y_pos)
{
	if ( y_pos + 64 < CREDITS_TOP )
		return 0;

	AddCreditsTexture(5, logo != 0 ? &credits_gt_tex : &credits_reflec_tex, y_pos * 2);
	return 1;
}

// [0x1A1660] [D]
void ScrollCredits(void)
{
	CREDITS_INFO_PSX *entry;
	int *ypos_ptr;
	CREDITS_INFO_PSX *cur;
	int y;
	int type;
	int visible;
	int data;
	int next_slot;

	credits_scrollpos += 2;
	if ( credits[credits_current_entry].type != 10 )
	{
		entry = &credits[credits_current_entry];
		ypos_ptr = &credits_ypos[credits_current_entry];
		cur = entry;
		do
		{
			++entry;
			y = *ypos_ptr++ - credits_scrollpos;
			if ( y >= 273 )
				break;
			type = cur->type;
			visible = 1;
			if ( type == 3 )
			{
				data = cur->data;
				if ( credits_texture_slots[0] == data || credits_texture_slots[1] == data
				  || credits_mdec_active != 0 || y < 251 )
				{
					visible = DrawCreditsTextWithTexture(cur->slot, y);
				}
				else
				{
					GetCreditsTexture(data, credits_current_texture_slot);
					cur->slot = credits_current_texture_slot;
					next_slot = (credits_current_texture_slot + 1) & 1;
					credits_texture_slots[credits_current_texture_slot] = cur->data;
					credits_current_texture_slot = next_slot;
				}
			}
			else if ( type < 4 )
			{
				visible = DrawCreditsText(cur->text, y, cur->data);
			}
			else if ( type == 4 )
			{
				visible = DrawCreditsLogo(cur->data, y);
			}
			if ( visible == 0 )
				++credits_current_entry;
			cur = entry;
		}
		while ( entry->type != 10 );
	}
}

// [0x1A1830] [D] [A]
// The picture goes dark from the top: a subtractive gradient over the screen.
void DrawCreditsFade(int fade)
{
	int bottom;

	bottom = fade - 190;
	if ( fade > 255 )
		fade = 255;
	if ( bottom < 0 )
		bottom = 0;
	else if ( bottom > 255 )
		bottom = 255;

	/* 256 lines of the PSX */
	AddCreditsGradient(1, 0, 0, (int)D2_HudViewWidth() + 1, 512, fade, bottom);
	D2_AddDrawMode(1, CREDITS_DARK_TPAGE);
}

// [0x1A19B4] [D] [A]
// NOTE: [A] psx-pc: drawn on the 640 x 480 of the PC HUD, from the left of the view; the ends of the
// list go dark as on the PC.
int DrawCredits(void)
{
	int result;

	D2_SetHud(D2_HUD_LEFT);
	if ( FrameCnt >= 61 )
		SetCreditsScreenWidth();
	DrawCreditsBackground();
	DrawCreditsEdges();		/* [A] psx-pc */
	if ( credits_screen_width_step != 2 && credits_scrollpos >= 6441 )
	{
		credits_end_counter = 0;
		credits_screen_width_step = 2;
	}
	if ( credits_screen_width == 240 )
		ScrollCredits();
	result = 0;
	if ( credits_scrollpos >= 6441 && credits_screen_width == 512 )
	{
		if ( credits_end_counter >= 61 )
			DrawCreditsFade(4 * (credits_end_counter - 60));
		if ( credits_end_counter < 201 )
			++credits_end_counter;
		else
			result = 1;
	}
	D2_SetHud(D2_HUD_OFF);
	return result;
}
