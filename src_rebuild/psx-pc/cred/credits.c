#include "driver.h"
/* Driver 1 PSX - end credits.
   IDA folder: CRED/CREDITS.C, addresses 0x1A06B8-0x1A1C0C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

// [A] psx-pc: no libpress (#include <libpress.h>)

#include "../dr_types.h"

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct CREDITS_INFO_PSX CREDITS_INFO_PSX;

typedef u_short DECDCTTAB[34816];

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
static int credits_mdec_mode = 512;
static int dword_1A1AC4 = 0;
static int credits_margins[5] = { 16, 32, 62, 80, 80 };
/* The table itself is emitted in CREDITS_DATA above, in address order. */
static int dword_1A1F44 = 0;
static RECT16 credits_photo_border[4] =
{
	{ -4, -4, 85, 4 },
	{ -5, -4, 5, 72 },
	{ 80, -4, 2, 72 },
	{ -4, 64, 85, 4 },
};
static RGB credits_pens[4] =
{
	{ 128, 128, 128, 0 },
	{ 156, 104, 0, 0 },
	{ 40, 40, 40, 0 },
	{ 0, 0, 0, 0 },
};
static RECT16 credits_load_rect = { 0, 0, 0, 0 };
static int dword_1A1F88 = 0;
static int credits_ypos[141];
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
static POLY_FT4 credits_photo_prims[2];
#endif
static int credits_current_texture_slot = 0;
static int credits_current_entry = 0;
static u_long *credits_mdec_decode_buffer = 0;
static DECDCTTAB credits_dct_vlc_table;	/* 0x1A27F8, NOTE: the IDB types it u_short; the PsyQ table is 0x11000 bytes */
static int credits_mdec_slice_index = 0;
static int dword_1B3800 = 0;
static int dword_1B3808 = 0;
static int credits_texture_slots[2] = { 0, 0 };
static unsigned char *credits_faces_data = 0;
static int credits_scrollpos = 0;
static TEXTURE_DETAILS credits_logo_textures[2];
static int credits_screen_width = 0;
static TEXTURE_DETAILS credits_background_texture;
static int credits_screen_width_step = 0;
static int credits_mdec_slices_left = 0;
static u_long *credits_mdec_output_buffer = 0;

/* Local functions (forward declarations). */

/* Data owned by this file: the IDB types and initial values, in address order. */
TEXTURE_DETAILS credits_reflec_tex;	/* 0x1A3828 */
TEXTURE_DETAILS credits_gt_tex;	/* 0x1A3836 */
TEXTURE_DETAILS credits_dlogo_tex;	/* 0x1A3850 */

// [0x1A06B8] [D]
void InitCredits(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int y_pos;
	CREDITS_INFO_PSX *entry;
	int *ypos_ptr;
	int type;

	gHudEnabled = 0;
	credits_photo_prims[0].clut = 28731;
	credits_photo_prims[0].u0 = 0x80;
	credits_photo_prims[0].v0 = 0x80;
	credits_photo_prims[0].v1 = 0x80;
	credits_photo_prims[0].u2 = 0x80;
	credits_photo_prims[0].v2 = -65;
	credits_photo_prims[0].v3 = -65;
	credits_photo_prims[0].tpage = 62;
	credits_photo_prims[0].u1 = -48;
	credits_photo_prims[0].u3 = -48;
	credits_photo_prims[1].tpage = 62;
	credits_photo_prims[1].clut = 28795;
	credits_photo_prims[1].v0 = -64;
	credits_photo_prims[1].v1 = -64;
	credits_photo_prims[1].u0 = 0;
	credits_photo_prims[1].u1 = 80;
	credits_photo_prims[1].u2 = 0;
	credits_photo_prims[1].v2 = -1;
	credits_photo_prims[1].u3 = 80;
	credits_photo_prims[1].v3 = -1;
	credits_mdec_decode_buffer = mallocptr;
	credits_mdec_output_buffer = mallocptr + 10240;
	mallocptr += 22528;
	credits_faces_data = mallocptr;
	mallocptr += Loadfile("GFX\\FACES.TEX", mallocptr);
	DecDCTReset(0);
	DecDCTvlcBuild(credits_dct_vlc_table);
	y_pos = 128;
	credits_mdec_active = 0;
	dword_1B3808 = 0;
	dword_1A1F88 = 0;
	dword_1B3800 = -1;
	dword_1A1AC4 = 0;
	credits_screen_width = 512;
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
#endif
}

// [0x1A088C] [D]
void CreditsDCTOutCallback(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int next_slice;

	LoadImage(&credits_load_rect, &credits_mdec_decode_buffer[512 * credits_mdec_slice_index]);
	next_slice = (credits_mdec_slice_index + 1) & 7;
	credits_load_rect.x += 16;
	credits_mdec_slice_index = next_slice;
	if ( credits_load_rect.x == 960 )
	{
		credits_load_rect.x = 896;
		credits_load_rect.y += 64;
	}
	if ( --credits_mdec_slices_left != 0 )
		DecDCTout(&credits_mdec_decode_buffer[512 * next_slice], credits_mdec_mode);
	else
	{
		DecDCToutCallback(0);
		credits_mdec_active = 0;
	}
#endif
}

// [0x1A0974] [D]
int GetCreditsTexture(int photo_index, int texture_slot)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int *face_entry;
	unsigned char *image;
	u_long *compressed_data;
	short texture_y;

	/* FACES.TEX: per photo the offsets of its MDEC stream and of its clut/border image */
	face_entry = (int *)&credits_faces_data[8 * photo_index];
	compressed_data = (u_long *)&credits_faces_data[face_entry[0]];
	image = &credits_faces_data[face_entry[1]];

	credits_load_rect.x = 944;
	credits_load_rect.y = texture_slot + 448;
	credits_load_rect.w = 16;
	credits_load_rect.h = 1;
	LoadImage(&credits_load_rect, (u_long *)(image + 0x14));
	if ( texture_slot != 0 )
	{
		credits_load_rect.x = 896;
		texture_y = 448;
	}
	else
	{
		credits_load_rect.x = 928;
		texture_y = 384;
	}
	credits_load_rect.y = texture_y;
	credits_load_rect.w = 20;
	credits_load_rect.h = 64;
	LoadImage(&credits_load_rect, (u_long *)(image + 0x40));
	credits_load_rect.x = 16 * ((5 * texture_slot) & 3) + 896;
	credits_load_rect.y = (((5 * texture_slot) >> 2) << 6) + 256;
	credits_load_rect.w = 16;
	credits_mdec_slice_index = 0;
	credits_load_rect.h = 64;
	credits_mdec_slices_left = 5;
	DecDCToutCallback((void *)CreditsDCTOutCallback);
	DecDCTvlc2(compressed_data, credits_mdec_output_buffer, credits_dct_vlc_table);
	DecDCTin(credits_mdec_output_buffer, 2);
	DecDCTout(&credits_mdec_decode_buffer[512 * credits_mdec_slice_index], credits_mdec_mode);
	credits_mdec_active = 1;
	return dword_1A1F44;
#endif
	return 0;
}

// [0x1A0B0C] [D]
void DrawBorderBox(short x, short y)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int i;
	TILE *primptr;
	RECT16 *border;
	DB *db;

	/* four 250-grey tiles round the photo, from credits_photo_border */
	i = 0;
	primptr = (TILE *)current->primptr;
	border = credits_photo_border;
	do
	{
		setTile(primptr);
		primptr->r0 = 250;
		primptr->g0 = 250;
		primptr->b0 = 250;
		primptr->x0 = border->x + x;
		primptr->y0 = border->y + y;
		++i;
		primptr->w = border->w;
		primptr->h = border->h;
		db = current;
		++border;
		addPrim(&db->ot[4], primptr);
		++primptr;
	}
	while ( i < 4 );
	db->primptr = (char *)primptr;
#endif
}

// [0x1A0BE8] [D]
void DrawCreditsPhotoOverlay(short x, short y, int textureSlot, unsigned char fade)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int xpos;
	int texel;
	int i;
	short bottom;
	POLY_FT4 *primptr;
	unsigned char u;
	int v;
	DB *db;

	/* five 16x64 semi-transparent strips of the photo texture (tpage 318), then a DR_STP.
	   NOTE: the clut is not set, as in the original. */
	xpos = x;
	texel = 5 * textureSlot;
	i = 0;
	bottom = y + 64;
	primptr = (POLY_FT4 *)current->primptr;
	do
	{
		primptr->x0 = xpos;
		primptr->x2 = xpos;
		xpos += 16;
		u = texel & 3;
		v = texel++ >> 2;
		setPolyFT4(primptr);
		u *= 16;
		v = (v << 6) & 0xFF;
		primptr->v0 = v;
		primptr->v1 = v;
		v = (v + 64) & 0xFF;
		primptr->r0 = fade;
		primptr->g0 = fade;
		primptr->b0 = fade;
		primptr->u0 = u;
		primptr->u1 = u + 16;
		primptr->u2 = u;
		primptr->v2 = v;
		primptr->u3 = u + 16;
		primptr->v3 = v;
		setSemiTrans(primptr, 1);
		db = current;
		++i;
		primptr->tpage = 318;
		primptr->y0 = y;
		primptr->x1 = xpos;
		primptr->y1 = y;
		primptr->y2 = bottom;
		primptr->x3 = xpos;
		primptr->y3 = bottom;
		addPrim(&db->ot[3], primptr);
		++primptr;
	}
	while ( i < 5 );
	SetDrawStp((DR_STP *)primptr, 1);
	current->primptr = (char *)primptr + sizeof(DR_STP);
#endif
}

// [0x1A0D40] [D]
void DrawCreditsBackground(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	short width;
	SPRT *primptr;
	TILE *tile;
	DR_MODE *mode;
	DB *db;
	DB *db2;
	DB *db3;

	width = credits_screen_width;
	primptr = (SPRT *)current->primptr;
	setSprt(primptr);
	primptr->r0 = 0x80;
	primptr->g0 = 0x80;
	primptr->b0 = 0x80;
	primptr->x0 = width;
	primptr->y0 = 0;
	primptr->u0 = credits_background_texture.coords.u0;
	primptr->v0 = credits_background_texture.coords.v0;
	primptr->w = credits_background_texture.coords.u3 - credits_background_texture.coords.u0;
	db = current;
	primptr->h = credits_background_texture.coords.v3 - credits_background_texture.coords.v0;
	primptr->clut = credits_background_texture.clutid;
	addPrim(&db->ot[1], primptr);

	/* a black tile 64 lines high to the right of the panel */
	tile = (TILE *)(primptr + 1);
	setTile(tile);
	tile->r0 = 0;
	tile->g0 = 0;
	tile->b0 = 0;
	tile->x0 = width;
	db2 = current;
	tile->h = 64;
	tile->y0 = 0;
	tile->w = 512 - credits_screen_width;
	addPrim(&db2->ot[1], tile);

	/* the background texture page for the sprite, drawn before it */
	mode = (DR_MODE *)(tile + 1);
	SetDrawMode(mode, 0, 0, credits_background_texture.tpageid, 0);
	db3 = current;
	addPrim(&db3->ot[1], mode);
	db3->primptr = (char *)(mode + 1);
#endif
}

// [0x1A0F1C] [D]
int DrawCreditsTextWithTexture(int texture_slot, int y_pos)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	short y;
	unsigned char fade;
	POLY_FT4 *primptr;
	DB *db;

	y = y_pos;
	if ( y_pos + 72 < 48 )
		return 0;
	/* 176 - y_pos, kept in 0..40 */
	if (176 - y_pos < 0)
		fade = 0;
	else if (176 - y_pos > 40)
		fade = 40;
	else
		fade = 176 - y_pos;

	if ( credits_texture_slots[texture_slot] == 9 )
		DrawCreditsPhotoOverlay(350, y_pos, texture_slot, fade);
	/* the original copies the 10 words of the prepared POLY_FT4 in 16-byte blocks */
	primptr = (POLY_FT4 *)current->primptr;
	*primptr = credits_photo_prims[texture_slot];
	setPolyFT4(primptr);
	setSemiTrans(primptr, 1);
	primptr->y2 = y + 64;
	primptr->y3 = y + 64;
	primptr->r0 = 0x80;
	primptr->g0 = 0x80;
	primptr->b0 = 0x80;
	db = current;
	primptr->x0 = 350;
	primptr->y0 = y;
	primptr->x1 = 430;
	primptr->y1 = y;
	primptr->x2 = 350;
	primptr->x3 = 430;
	addPrim(&db->ot[3], primptr);
	db->primptr += sizeof(POLY_FT4);
	DrawBorderBox(350, y);
	return 1;
#endif
	return 0;
}

// [0x1A10D4] [D]
void SetCreditsScreenWidth(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int new_width;
	short width;
	TILE *primptr;
	DB *db;
	int width2;
	DB *db2;

	new_width = credits_screen_width + credits_screen_width_step;
	credits_screen_width += credits_screen_width_step;
	if ( credits_screen_width < 240 )
		credits_screen_width = 240;
	else if ( new_width >= 513 )
		credits_screen_width = 512;
	aspect.m[0][0] = (credits_screen_width << 12) / 320;
	SetGeomOffset(((512 - credits_screen_width) >> 3) + credits_screen_width / 2, 120);
	primptr = (TILE *)current->primptr;
	setTile(primptr);
	primptr->r0 = 0;
	primptr->g0 = 0;
	primptr->b0 = 0;
	width = credits_screen_width;
	db = current;
	primptr->y0 = 0;
	primptr->h = 240;
	primptr->x0 = width;
	primptr->w = 512 - width;
	addPrim(&db->ot[6], primptr);
	++primptr;
	setTile(primptr);
	primptr->r0 = 0;
	primptr->g0 = 0;
	primptr->b0 = 0;
	width2 = credits_screen_width;
	db2 = current;
	primptr->x0 = 0;
	primptr->y0 = 0;
	primptr->h = 240;
	primptr->w = (512 - width2) >> 3;
	addPrim(&db2->ot[6], primptr);
	db2->primptr += sizeof(TILE) * 2;
#endif
}

// [0x1A1294] [D]
int DrawCreditsText(char *text, int y_pos, int pen)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	short y;
	SPRT *primptr;
	RGB *pen_colour;
	unsigned char r, g, b;
	int x;
	int ch;
	char *text_ptr;
	int ascii_index;
	int font_index;
	OUT_FONTINFO *font;
	int width;
	unsigned short clut;
	DB *db;
	DR_MODE *mode;
	DB *db2;

	y = y_pos;
	if ( y_pos + 16 < 48 )
		return 0;
	primptr = (SPRT *)current->primptr;
	pen_colour = &credits_pens[pen];
	r = pen_colour->r;
	g = pen_colour->g;
	b = pen_colour->b;
	x = StringWidth(text) / -2 + 385;
	ch = *text;
	text_ptr = text + 1;
	if ( ch != 0 )
	{
		do
		{
			if ( ch == 32 )
			{
				x += 6;
			}
			else
			{
				ascii_index = AsciiTable[ch];
				if ( ascii_index != 255 )
				{
					font_index = ascii_index;
					font = &fontinfo[font_index];
					width = font->width;
					setSprt(primptr);
					primptr->r0 = r;
					primptr->g0 = g;
					primptr->b0 = b;
					primptr->x0 = x;
					primptr->y0 = font->offy + y;
					primptr->u0 = font->x;
					primptr->v0 = font->y - 53;
					clut = fontclutid;
					x += width;
					primptr->w = width;
					primptr->clut = clut;
					primptr->h = font->height;
					setSemiTrans(primptr, 1);
					db = current;
					addPrim(&db->ot[4], primptr);
					++primptr;
				}
			}
			ch = *text_ptr++;
		}
		while ( ch != 0 );
	}
	mode = (DR_MODE *)primptr;
	SetDrawMode(mode, 1, 1, fonttpage, 0);
	db2 = current;
	addPrim(&db2->ot[4], mode);
	db2->primptr = (char *)(mode + 1);
	return 1;
#endif
	return 0;
}

// [0x1A14D8] [D]
int DrawCreditsLogo(int logo, int y_pos)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	SPRT *primptr;
	TEXTURE_DETAILS *texture;
	DB *db;
	DB *db2;

	if ( y_pos + 64 < 48 )
		return 0;
	primptr = (SPRT *)current->primptr;
	setSprt(primptr);
	primptr->r0 = 0x80;
	primptr->g0 = 0x80;
	primptr->b0 = 0x80;
	primptr->x0 = 360;
	texture = &credits_logo_textures[logo];
	primptr->y0 = y_pos;
	primptr->u0 = texture->coords.u0;
	primptr->v0 = texture->coords.v0;
	primptr->w = texture->coords.u3 - texture->coords.u0;
	db = current;
	primptr->h = texture->coords.v3 - texture->coords.v0;
	primptr->clut = texture->clutid;
	addPrim(&db->ot[5], primptr);
	SetDrawMode((DR_MODE *)&primptr[1], 0, 0, texture->tpageid, 0);
	db2 = current;
	addPrim(&db2->ot[5], &primptr[1]);
	db2->primptr = (char *)((DR_MODE *)&primptr[1] + 1);
	return 1;
#endif
	return 0;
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

// [0x1A1830] [D]
void DrawCreditsFade(int fade)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int fade2;
	POLY_G4 *primptr;
	DB *db;
	DB *db2;

	fade2 = fade - 190;
	if ( fade >= 256 )
		fade = 255;
	if ( fade2 >= 0 )
	{
		if ( fade2 >= 256 )
			fade2 = 255;
	}
	else
	{
		fade2 = 0;
	}
	primptr = (POLY_G4 *)current->primptr;
	setPolyG4(primptr);
	setSemiTrans(primptr, 1);
	primptr->r2 = fade2;
	primptr->g2 = fade2;
	primptr->b2 = fade2;
	primptr->r3 = fade2;
	primptr->g3 = fade2;
	primptr->b3 = fade2;
	primptr->r0 = fade;
	primptr->g0 = fade;
	primptr->b0 = fade;
	primptr->r1 = fade;
	primptr->g1 = fade;
	primptr->b1 = fade;
	db = current;
	primptr->x0 = 0;
	primptr->y0 = 0;
	primptr->x1 = 512;
	primptr->y1 = 0;
	primptr->x2 = 0;
	primptr->y2 = 256;
	primptr->x3 = 512;
	primptr->y3 = 256;
	addPrim(&db->ot[1], primptr);
	SetDrawMode((DR_MODE *)&primptr[1], 0, 0, 64, 0);
	db2 = current;
	addPrim(&db2->ot[1], &primptr[1]);
	db2->primptr = (char *)((DR_MODE *)&primptr[1] + 1);
#endif
}

// [0x1A19B4] [D]
int DrawCredits(void)
{
	int result;

	if ( FrameCnt >= 61 )
		SetCreditsScreenWidth();
	DrawCreditsBackground();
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
		{
			++credits_end_counter;
			return 0;
		}
		return 1;
	}
	return result;
}
