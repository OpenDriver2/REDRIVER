#include "driver.h"
/* Driver 1 PSX memory-card overlay - frontend font printing.
   IDA folder: MCARD/FONT.C, addresses 0xE6D60-0xE73FC.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"

/* Data at 0xED530 and 0xED8B0. */
FE_TEXT_PARAMS feTextParams = { 0, 0, 0, 0, 0, { 255, 255, 255, 255 } };
FE_FONTDEF feFonts[4];

// [0xE6D60] [D] [A]
// NOTE: [A] psx-pc: the capitals E .. Q of the small font (2, 3) are a line higher in the texture than
// its other letters: they are taken from the line above (empty), so they stand on the same line.
void LoadFont2(char *filename, char *texname, unsigned char font, short spacing)
{
	FE_FONTDEF *def;
	unsigned short clutid;
	int i;
	int font3;
	TEXTURE_DETAILS info;
	char buffer[8];

	/* [A] by the texture: the saved games screen has it as font 1 */
	font3 = strcmp(texname, "DRFONT3") == 0 || strcmp(texname, "DRFONT4") == 0;

	Loadfile(filename, (char *)_other_buffer);
	frontend__GetTextureDetails(texname, &info);
	def = &feFonts[font];
	def->ranges[0].u = info.coords.u0;
	def->ranges[0].v = info.coords.v0;
	def->ranges[0].tpageid = info.tpageid;
	clutid = info.clutid;
	def->spacing = spacing;
	def->ranges[0].clutid = clutid;
	if ( font >= 2 )
	{
		def->ranges[0].first = 0;
		def->ranges[0].last = 255;
	}
	else
	{
		def->ranges[0].last = 127;
		def->ranges[1].first = 0x80;
		def->ranges[0].first = 0;
		def->ranges[1].last = 255;
		sprintf(buffer, "F%d", font + 1);
		frontend__GetTextureDetails(buffer, &info);
		def->ranges[1].u = info.coords.u0;
		def->ranges[1].v = info.coords.v0;
		def->ranges[1].tpageid = info.tpageid;
		def->ranges[1].clutid = info.clutid;
	}
	/* the .BNK file: the height (a short, spacing is not read), then 256 FE_CHARDATA from byte 4 */
	def->height = *(short *)_other_buffer;
	for (i = 0; i < 256; i++)
		def->chars[i] = *(FE_CHARDATA *)(_other_buffer + 4 + 4 * i);
	if ( font3 )	/* [A] */
	{
		for (i = 'E'; i <= 'Q'; i++)
			def->chars[i].v--;
	}
}

// [0xE6F14] [D]
void FESetTextParams(short x, short y, unsigned char font, unsigned char justify, RGB *colour)
{
	feTextParams.startx = x;
	feTextParams.x = x;
	feTextParams.y = y;
	feTextParams.font = font;
	feTextParams.justify = justify;
	if ( colour != 0 )
		feTextParams.colour = *colour;
	else
	{
		feTextParams.colour.r = 255;
		feTextParams.colour.g = 255;
		feTextParams.colour.b = 255;
		feTextParams.colour.pad = 255;
	}
}

// [0xE7350] [D]
void FEResetTextParams(void)
{
	feTextParams.justify = 0;
	feTextParams.font = 0;
	feTextParams.colour.r = 255;
	feTextParams.colour.g = 255;
	feTextParams.colour.b = 255;
	feTextParams.colour.pad = 255;
	feTextParams.x = 0;
	feTextParams.y = 0;
	feTextParams.startx = 0;
}

// [0xE7398] [D] [A]
// LIBGPU: setPolyFT4(primptr); addPrimOT(current->ot, 1, primptr).
// NOTE: [A] psx-pc: the POLY_FT4 through the 2D drawing (D2_AddPolyF at OT 1), opaque and colour modulated.
// NOTE: [A] psx-pc: at its x and width of 640, not cut to whole pixels of 320 (x >> 1, width >> 1): the
// letters keep their width and distance, as on the PC.
void FEDrawChar(int x, short y, int width, short height,
	unsigned char u, unsigned char v, short tpage, int clut, RGB *colour)
{
	D2_VERT vert[4];
	int r;
	int g;
	int b;
	float xy[8];
	int i;

	r = colour->r;
	if (r == 255)
	{
		r = 0x80;
		g = 0x80;
		b = 0x80;
	}
	else
	{
		g = colour->g;
		b = colour->b;
	}
	for (i = 0; i < 4; i++)
	{
		xy[i * 2] = ((i & 1) ? x + width : x) * 0.5f;
		xy[i * 2 + 1] = (float)((i & 2) ? y + height : y);
		vert[i].x = (short)xy[i * 2];
		vert[i].y = (short)xy[i * 2 + 1];
		vert[i].u = (unsigned char)((i & 1) ? u + width - 1 : u);
		vert[i].v = (unsigned char)((i & 2) ? v + height - 1 : v);
		vert[i].r = (unsigned char)r;
		vert[i].g = (unsigned char)g;
		vert[i].b = (unsigned char)b;
		vert[i].pad = 0;
	}
	D2_AddPolyF(1, 4, D2_TEXTURED, tpage, FE_CLUT(clut), vert, xy);
	D2_SetGlyph(width, height);
#if 0 // the PSX code
	POLY_FT4 *primptr;
	int r;
	unsigned char b;
	short right;
	unsigned char u_end;
	unsigned char code;
	u_short clut_value;
	DB *db;

	primptr = (POLY_FT4 *)current->primptr;
	setPolyFT4(primptr);
	r = colour->r;
	b = 0x80;
	if ( r == 255 )
	{
		primptr->r0 = 0x80;
		primptr->g0 = 0x80;
	}
	else
	{
		primptr->r0 = r;
		primptr->g0 = colour->g;
		b = colour->b;
	}
	primptr->b0 = b;
	right = (x >> 1) + (width >> 1);
	primptr->x0 = x >> 1;
	primptr->x2 = x >> 1;
	primptr->y2 = y + height;
	primptr->y3 = y + height;
	u_end = u + width - 1;
	primptr->x1 = right;
	primptr->x3 = right;
	code = primptr->code;
	primptr->y0 = y;
	primptr->y1 = y;
	primptr->u0 = u;
	primptr->v0 = v;
	primptr->u1 = u_end;
	primptr->v1 = v;
	primptr->u2 = u;
	primptr->v2 = (unsigned char)(v + height - 1);
	primptr->u3 = u_end;
	primptr->v3 = (unsigned char)(v + height - 1);
	primptr->tpage = tpage;
	primptr->code = code & 0xFC;
	clut_value = GetClut(960, clut + 256);
	db = current;
	primptr->clut = clut_value;
	addPrimOT(db->ot, 1, primptr);
	db->primptr += sizeof(POLY_FT4);
#endif
}
