// [A]
/*
 * game/draw2d.c - [A] psx-pc: the 2D drawing of the HUD, the maps and the text through Glide
 *
 * Not an original file; see draw2d.h. The PSX 2D primitives are kept as commands and drawn by the PC
 * Glide device at their place of the frame's order: the same calls the PC 2D makes (overlay.c
 * DrawMapTPage, the text of the PC): grDrawTriangle / grDrawPolygonVertexList at oow 1 with the
 * colour combine and blend of the PC polygon drawing (polydraw.c), the PSX texture pages by
 * SetPsxTexture.
 */

#include <stdint.h>
#include <stdlib.h>
#include <math.h>

#include "pc_types.h"		// before driver.h, as polydraw.c
#include "driver.h"
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/tset.h"
#include "D3DGlide/glide_ptrs.h"
#include "D3DGlide/glide_gl.h"
#include "game/draw2d.h"
#include "game/interp.h"	// OPENDRIVER_INTERPOLATE: the 2D of the step for the in-between frame

#define D2_MAX_COMMANDS		16384	// a ring; more than a frame of the full screen map and its text
#define D2_MAX_GROUPS		4096

#define D2_SCREEN_W			512		// the PSX draw area of the game (SetDefDrawEnv 512 x 240)
#define D2_SCREEN_H			240

// command types
#define D2_CMD_POLY			0
#define D2_CMD_LINE			1
#define D2_CMD_TILE			2
#define D2_CMD_SPRITE		3
#define D2_CMD_DRAWMODE		4
#define D2_CMD_DRAWAREA		5
#define D2_CMD_FRAME		7

#define D2_HUD_W			640		// the PC HUD (D2_SetHud)
#define D2_HUD_H			480
#define D2_HUD_LINE_WIDTH	2.0f	// of its lines (game6.4g HUD_LINE_WIDTH)

// the transparencies of the PC polygon drawing (polydraw.c SetTransparency, PsxTransparency)
#define D2_TRANS_OPAQUE		0
#define D2_TRANS_SUBTRACT	2		// ABR 2, B - F: the PC subtractive B * (1 - F)
#define D2_TRANS_ADD		3		// ABR 1, B + F
#define D2_TRANS_HALF		4		// ABR 0, B / 2 + F / 2 (polydraw.h TRANS_HALF)
#define D2_TRANS_QUARTER	5		// ABR 3, B + F / 4 (polydraw.h TRANS_QUARTER)

typedef struct D2_CMD
{
	unsigned char type;
	unsigned char flags;
	unsigned char count;		// vertices of a polygon
	unsigned char point;		// point sampled
	unsigned short tpage;
	unsigned short clut;
	D2_VERT v[4];				// a tile / sprite: v[0] x, y, u, v, colour; v[1] x, y = w, h
	signed char image;			// a polygon textured from an image slot (GetPsxImage), -1 a page
	unsigned char subpixel;		// a polygon at the positions xy, not those of v
	unsigned char hud;			// D2_HUD_*: on the PC HUD space
	float xy[8];				// a sprite (subpixel): x, y, w, h
	float text_y;				// D2_SetTextLine
	float text_aspect;			// 0: not a glyph
	unsigned char glyph_w;		// D2_SetGlyph, 0: not a glyph
	unsigned char glyph_h;
} D2_CMD;

typedef struct D2_GROUP
{
	unsigned int serial;		// which group this is (the slots are reused)
	unsigned int first;			// the serial of its first command
	unsigned int count;
	int ot;						// D2_DRAWPRIM: drawn in the order of the calls
	int top;					// D2_SetOnTop
} D2_GROUP;

static D2_CMD d2_cmds[D2_MAX_COMMANDS];
static unsigned int d2_cmd_serial;			// the commands added so far
static D2_GROUP d2_groups[D2_MAX_GROUPS];
static unsigned int d2_group_serial;		// the groups opened so far
static int d2_open;							// a group takes the calls
static unsigned int d2_open_group;			// its serial
static unsigned int d2_frame_first;		// the first group of the frame not drawn yet (D2_DrawFrame)
static int d2_point;						// D2_SetPointSampled
static int d2_hud;							// D2_SetHud
static int d2_top;							// D2_SetOnTop
static int d2_transform;					// D2_SetTransform: the positions added are scaled and moved
static float d2_tsx, d2_tsy, d2_tox, d2_toy;
static float d2_text_y;						// D2_SetTextLine
static float d2_text_aspect;				// 0: no text

// the GPU state as the drawing goes (kept from one group to the next, as the GPU keeps it)
static unsigned short d2_tpage;
static short d2_area[4] = { 0, 0, D2_SCREEN_W, D2_SCREEN_H };
static int d2_area_hud;						// the space of d2_area

// the PSX screen of the 2D (D2_SetScreenSize): the game's, or the frontend's 320 x 480
static int d2_screen_w = D2_SCREEN_W;
static int d2_screen_h = D2_SCREEN_H;
static int d2_window;						// D2_OVER_*
static int d2_filter;						// the filter set, -1 none yet in this group

// the PSX screen, or the HUD space, on the PC one (D2_SetSpace)
static int d2_space;
static float d2_x0;
static float d2_y0;
static float d2_sx;
static float d2_sy;

//------------------------------------------------------------------------------------------
// Adding

// [A]
static void D2_Replay(unsigned int serial);

// [A]
// A new command in the group of ot (a new group when the open one is of another ot); the groups
// are drawn in the order of the frame by D2_DrawFrame.
static D2_CMD *D2_NewCommand(int ot, int type)
{
	D2_GROUP *group;
	D2_CMD *cmd;

	if (!d2_open || d2_groups[d2_open_group % D2_MAX_GROUPS].ot != ot || d2_groups[d2_open_group % D2_MAX_GROUPS].top != d2_top)
	{
		d2_open_group = d2_group_serial++;
		d2_open = 1;

		group = &d2_groups[d2_open_group % D2_MAX_GROUPS];
		group->serial = d2_open_group;
		group->first = d2_cmd_serial;
		group->count = 0;
		group->ot = ot;
		group->top = d2_top;
	}

	group = &d2_groups[d2_open_group % D2_MAX_GROUPS];
	group->count++;

	cmd = &d2_cmds[d2_cmd_serial % D2_MAX_COMMANDS];
	d2_cmd_serial++;

	memset(cmd, 0, sizeof(D2_CMD));
	cmd->type = (unsigned char)type;
	cmd->point = (unsigned char)d2_point;
	cmd->hud = (unsigned char)d2_hud;
	cmd->image = -1;
	cmd->text_y = d2_text_y;
	cmd->text_aspect = d2_text_aspect;

	return cmd;
}

// [A]
// The positions xy of the n vertices of cmd (between the whole pixels), by D2_SetTransform when set.
static void D2_SetPositions(D2_CMD *cmd, int n, const float *xy)
{
	int i;

	for (i = 0; i < n; i++)
	{
		cmd->xy[i * 2] = d2_transform ? xy[i * 2] * d2_tsx + d2_tox : xy[i * 2];
		cmd->xy[i * 2 + 1] = d2_transform ? xy[i * 2 + 1] * d2_tsy + d2_toy : xy[i * 2 + 1];
	}

	cmd->subpixel = 1;
}

// [A]
void D2_AddPoly(int ot, int nverts, int flags, unsigned short tpage, unsigned short clut, const D2_VERT *v)
{
	D2_CMD *cmd;
	float xy[8];
	int i;

	cmd = D2_NewCommand(ot, D2_CMD_POLY);
	cmd->flags = (unsigned char)flags;
	cmd->count = (unsigned char)(nverts == 4 ? 4 : 3);
	cmd->tpage = tpage;
	cmd->clut = clut;

	for (i = 0; i < cmd->count; i++)
	{
		cmd->v[i] = v[i];
		xy[i * 2] = (float)v[i].x;
		xy[i * 2 + 1] = (float)v[i].y;
	}

	if (d2_transform)
		D2_SetPositions(cmd, cmd->count, xy);
}

// [A]
void D2_AddPolyImage(int ot, int nverts, int flags, unsigned short tpage, int image, const D2_VERT *v)
{
	D2_CMD *cmd;

	D2_AddPoly(ot, nverts, flags | D2_TEXTURED, tpage, 0, v);

	cmd = &d2_cmds[(d2_cmd_serial - 1) % D2_MAX_COMMANDS];
	cmd->image = (signed char)image;
}

// [A]
void D2_AddPolyF(int ot, int nverts, int flags, unsigned short tpage, unsigned short clut, const D2_VERT *v, const float *xy)
{
	D2_CMD *cmd;

	D2_AddPoly(ot, nverts, flags, tpage, clut, v);

	cmd = &d2_cmds[(d2_cmd_serial - 1) % D2_MAX_COMMANDS];
	D2_SetPositions(cmd, cmd->count, xy);
}

// [A]
void D2_AddLine(int ot, int flags, const D2_VERT *v0, const D2_VERT *v1)
{
	D2_CMD *cmd;
	float xy[4];

	cmd = D2_NewCommand(ot, D2_CMD_LINE);
	cmd->flags = (unsigned char)(flags & ~D2_TEXTURED);
	cmd->count = 2;
	cmd->v[0] = *v0;
	cmd->v[1] = *v1;

	// the centres of the end pixels
	if (d2_transform)
	{
		xy[0] = v0->x + 0.5f;
		xy[1] = v0->y + 0.5f;
		xy[2] = v1->x + 0.5f;
		xy[3] = v1->y + 0.5f;

		D2_SetPositions(cmd, 2, xy);
	}
}

// [A]
void D2_AddLineF(int ot, int flags, const D2_VERT *v0, const D2_VERT *v1, const float *xy)
{
	D2_CMD *cmd;

	D2_AddLine(ot, flags, v0, v1);

	cmd = &d2_cmds[(d2_cmd_serial - 1) % D2_MAX_COMMANDS];
	D2_SetPositions(cmd, 2, xy);
}

// [A]
void D2_AddTile(int ot, int flags, int x, int y, int w, int h, unsigned int rgb)
{
	D2_CMD *cmd;

	cmd = D2_NewCommand(ot, D2_CMD_TILE);
	cmd->flags = (unsigned char)(flags & ~(D2_TEXTURED | D2_GOURAUD));
	cmd->v[0].x = (short)x;
	cmd->v[0].y = (short)y;
	cmd->v[0].r = (unsigned char)rgb;
	cmd->v[0].g = (unsigned char)(rgb >> 8);
	cmd->v[0].b = (unsigned char)(rgb >> 16);
	cmd->v[1].x = (short)w;
	cmd->v[1].y = (short)h;
}

// [A]
void D2_AddSprite(int ot, int flags, int x, int y, int w, int h, int u, int v, unsigned short clut, unsigned int rgb)
{
	D2_CMD *cmd;

	cmd = D2_NewCommand(ot, D2_CMD_SPRITE);
	cmd->flags = (unsigned char)(flags & ~(D2_TEXTURED | D2_GOURAUD));
	cmd->clut = clut;
	cmd->v[0].x = (short)x;
	cmd->v[0].y = (short)y;
	cmd->v[0].u = (unsigned char)u;
	cmd->v[0].v = (unsigned char)v;
	cmd->v[0].r = (unsigned char)rgb;
	cmd->v[0].g = (unsigned char)(rgb >> 8);
	cmd->v[0].b = (unsigned char)(rgb >> 16);
	cmd->v[1].x = (short)w;
	cmd->v[1].y = (short)h;
}

// [A]
void D2_AddSpriteF(int ot, int flags, float x, float y, float w, float h, int u, int v, int tw, int th, unsigned short clut, unsigned int rgb)
{
	D2_CMD *cmd;

	D2_AddSprite(ot, flags, 0, 0, tw, th, u, v, clut, rgb);

	cmd = &d2_cmds[(d2_cmd_serial - 1) % D2_MAX_COMMANDS];
	cmd->subpixel = 1;
	cmd->xy[0] = x;
	cmd->xy[1] = y;
	cmd->xy[2] = w;
	cmd->xy[3] = h;
}

// [A]
void D2_AddFrame(int ot, int x, int y, int w, int h, unsigned int rgb)
{
	D2_AddTile(ot, 0, x, y, w, h, rgb);

	d2_cmds[(d2_cmd_serial - 1) % D2_MAX_COMMANDS].type = D2_CMD_FRAME;
}

// [A]
void D2_AddDrawMode(int ot, unsigned short tpage)
{
	D2_CMD *cmd;

	cmd = D2_NewCommand(ot, D2_CMD_DRAWMODE);
	cmd->tpage = tpage;
}

// [A]
void D2_AddDrawArea(int ot, int x, int y, int w, int h)
{
	D2_CMD *cmd;

	cmd = D2_NewCommand(ot, D2_CMD_DRAWAREA);
	cmd->v[0].x = (short)x;
	cmd->v[0].y = (short)y;
	cmd->v[1].x = (short)w;
	cmd->v[1].y = (short)h;
}

// [A]
void D2_SetTransform(float sx, float sy, float ox, float oy)
{
	d2_transform = 1;
	d2_tsx = sx;
	d2_tsy = sy;
	d2_tox = ox;
	d2_toy = oy;
}

// [A]
void D2_ResetTransform(void)
{
	d2_transform = 0;
}

// [A]
void D2_SetTextLine(float y, float aspect)
{
	d2_text_y = y;
	d2_text_aspect = aspect;
}

// [A]
void D2_ResetTextLine(void)
{
	d2_text_aspect = 0.0f;
}

// [A]
void D2_SetGlyph(int tw, int th)
{
	D2_CMD *cmd;

	cmd = &d2_cmds[(d2_cmd_serial - 1) % D2_MAX_COMMANDS];
	cmd->glyph_w = (unsigned char)tw;
	cmd->glyph_h = (unsigned char)th;
}

// [A]
void D2_SetHud(int side)
{
	d2_hud = side;
}

// [A]
int D2_GetHud(void)
{
	return d2_hud;
}

// [A]
int D2_HudSide(int x)
{
	if (x < 213)
		return D2_HUD_LEFT;

	return x > 426 ? D2_HUD_RIGHT : D2_HUD_CENTRE;
}

// [A]
float D2_HudViewWidth(void)
{
	return D2_HUD_W * wide_aspect;
}

// [A]
void D2_SetOnTop(int on)
{
	d2_top = on != 0;
}

// [A]
void D2_SetPointSampled(int point)
{
	d2_point = point != 0;
}

// [A]
void D2_End(void)
{
	d2_open = 0;
}

// [A]
// The PSX screen the coordinates of the primitives are on: w x h, window D2_OVER_*. The draw area is
// reset to the whole screen.
// NOTE: [A] psx-pc: a new screen drops the 2D added for the old one and not drawn yet
// (D2_DiscardFrame): its positions and draw areas are of the old screen (the game's last frame, its
// DR_AREA of 512 x 240, clipped the frontend's 320 x 480 to the top half).
void D2_SetScreenSize(int w, int h, int window)
{
	if (w != d2_screen_w || h != d2_screen_h || window != d2_window)
		D2_DiscardFrame();

	d2_screen_w = w;
	d2_screen_h = h;
	d2_window = window;

	d2_area[0] = 0;
	d2_area[1] = 0;
	d2_area[2] = (short)w;
	d2_area[3] = (short)h;
	d2_area_hud = D2_HUD_OFF;
}

//------------------------------------------------------------------------------------------
// Drawing

// [A]
// The columns of the window at each side of a 4:3 picture in its middle (D2_OVER_WINDOW_4_3).
static int D2_SideWidth(void)
{
	int side;

	if (d2_window != D2_OVER_WINDOW_4_3)
		return 0;

	side = (display_width - display_height * 4 / 3) / 2;

	return side > 0 ? side : 0;
}

// [A]
// The PSX screen on the PC one: the 512 x 240 of the PSX stretched over the viewport of the 3D (the
// clip window ResetViewport sets, screen_scale), as the PC 2D follows the viewport; the whole window
// when there is none yet.
// NOTE: [A] psx-pc: stretched as the PSX picture is on a 4:3 TV; a screen wider than 4:3 stretches
// it too; the HUD space (D2_SetHud) stays in proportion there
static void D2_SetScreen(void)
{
	d2_space = D2_HUD_OFF;

	if (d2_window == D2_OVER_VIEWPORT && clipxmax > clipxmin && clipymax > clipymin)
	{
		d2_x0 = clipxmin;
		d2_y0 = clipymin;
		d2_sx = (clipxmax - clipxmin) / (float)d2_screen_w;
		d2_sy = (clipymax - clipymin) / (float)d2_screen_h;
	}
	else
	{
		d2_x0 = (float)D2_SideWidth();
		d2_y0 = 0.0f;
		d2_sx = (float)(display_width - 2 * D2_SideWidth()) / (float)d2_screen_w;
		d2_sy = (float)display_height / (float)d2_screen_h;
	}
}

// [A]
// The space the next positions are on: the PSX screen, or the PC HUD at a side of the view.
static void D2_SetSpace(int hud)
{
	float w, h;

	if (hud == d2_space)
		return;

	D2_SetScreen();

	if (hud == D2_HUD_OFF)
		return;

	d2_space = hud;

	w = d2_sx * d2_screen_w;
	h = d2_sy * d2_screen_h;

	d2_sx = w / (d2_window == D2_OVER_WINDOW_4_3 ? (float)D2_HUD_W : D2_HudViewWidth());
	d2_sy = h / D2_HUD_H;

	if (hud == D2_HUD_CENTRE)
		d2_x0 += (w - D2_HUD_W * d2_sx) * 0.5f;
	else if (hud == D2_HUD_RIGHT)
		d2_x0 += w - D2_HUD_W * d2_sx;
}

// [A]
// The width of a line in whole pixels of the window: a PSX pixel, or D2_HUD_LINE_WIDTH of the HUD.
static float D2_LineWidth(void)
{
	float width;

	width = d2_sx < d2_sy ? d2_sx : d2_sy;

	if (d2_space != D2_HUD_OFF)
		width *= D2_HUD_LINE_WIDTH;

	width = (float)floor(width + 0.5f);

	return width < 1.0f ? 1.0f : width;
}

// [A]
// The clip window of the viewport, as ResetViewport sets it.
static void D2_ViewportClip(void)
{
	if (d2_window == D2_OVER_VIEWPORT && clipxmax > clipxmin && clipymax > clipymin)
		grClipWindow((FxU32)(int)clipxmin, (FxU32)(int)clipymin, (FxU32)(int)clipxmax, (FxU32)(int)clipymax);
	else
		grClipWindow(0, 0, display_width, display_height);
}

// [A]
// DR_AREA: the clip window of the area on the PC screen.
static void D2_AreaClip(void)
{
	int x0, y0, x1, y1;

	D2_SetSpace(d2_area_hud);

	x0 = (int)floor(d2_x0 + d2_area[0] * d2_sx + 0.5f);
	y0 = (int)floor(d2_y0 + d2_area[1] * d2_sy + 0.5f);
	x1 = (int)floor(d2_x0 + (d2_area[0] + d2_area[2]) * d2_sx + 0.5f);
	y1 = (int)floor(d2_y0 + (d2_area[1] + d2_area[3]) * d2_sy + 0.5f);

	if (x0 < 0)
		x0 = 0;
	if (y0 < 0)
		y0 = 0;
	if (x1 > display_width)
		x1 = display_width;
	if (y1 > display_height)
		y1 = display_height;
	if (x1 < x0)
		x1 = x0;
	if (y1 < y0)
		y1 = y0;

	grClipWindow(x0, y0, x1, y1);
}

// [A]
// The PC transparency of a primitive: the PSX semi-transparency bit and the ABR of its tpage.
// NOTE: [A] psx-pc: a textured one blends only the texels with the STP bit (D2_DrawTextured: the
// texture in two parts), as the PSX.
static int D2_Transparency(int flags, int tpage)
{
	if ((flags & D2_SEMITRANS) == 0)
		return D2_TRANS_OPAQUE;

	switch ((tpage >> 5) & 3)
	{
		case 0:
			return D2_TRANS_HALF;
		case 1:
			return D2_TRANS_ADD;
		case 2:
			return D2_TRANS_SUBTRACT;
	}

	return D2_TRANS_QUARTER;
}

// [A]
// The colour combine, alpha and blend of a primitive, as polydraw.c sets them for its polygons
// (SetFlatColorCombine / SetTexturedColorCombine, SetTransparency), and its texture.
static void D2_SetState(int textured, int trans, int tpage, int clut, int point, int part, int image)
{
	int filter;

	if (textured)
	{
		grColorCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE);
		grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXTRUE);
		grAlphaTestFunction(GR_CMP_GREATER);

		// NOTE: [A] psx-pc: filtered as the 3D (gBilinearFiltering), as the PC filtered its own 2D
		// textures but the overhead map (point, D2_SetPointSampled). Filtered, the edges of the
		// drawn texels blend in by their coverage (gl_SetCoverage) in place of the alpha test at
		// half, which gave the font and the icons rough edges, and the semi-transparency blends by
		// it too.
		filter = gBilinearFiltering && !point;

		gl_SetCoverage(filter);

		if (filter != d2_filter)
		{
			if (filter)
				grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR);
			else
				grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_POINT_SAMPLED, GR_TEXTUREFILTER_POINT_SAMPLED);

			d2_filter = filter;
		}

		if (image >= 0)
			SetPsxImagePart(image, part);
		else
			SetPsxTexturePart(tpage, clut, part);
	}
	else
	{
		gl_SetCoverage(0);
		grColorCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
		grAlphaCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
	}

	switch (trans)
	{
		case D2_TRANS_OPAQUE:
			grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
			break;
		case D2_TRANS_SUBTRACT:
			grAlphaBlendFunction(GR_BLEND_ZERO, GR_BLEND_ONE_MINUS_SRC_COLOR, GR_BLEND_ONE, GR_BLEND_ZERO);
			break;
		case D2_TRANS_ADD:
		case D2_TRANS_QUARTER:
			grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ZERO);
			break;
		case D2_TRANS_HALF:
			// glide_gl.c blends it half and half (a constant alpha)
			grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO);
			break;
	}
}

// [A]
// A Glide vertex at x, y of the PSX screen (continuous: a pixel's corner at its whole numbers), the
// PSX colour of the primitive (textured: 128 is 1.0, as polydraw.c SetPsxColour) and u, v in texels.
static void D2_MakeVertex(GrVertex *out, float x, float y, const D2_VERT *c, int textured, int shadetex, int trans, float u, float v)
{
	float scale;
	float r, g, b;

	memset(out, 0, sizeof(GrVertex));

	out->x = d2_x0 + x * d2_sx;
	out->y = d2_y0 + y * d2_sy;
	out->oow = 1.0f;		// as the PC 2D with Glide (DrawMapTPage)

	if (textured && shadetex)
	{
		r = g = b = 255.0f;
	}
	else
	{
		scale = textured ? 2.0f : 1.0f;
		r = c->r * scale;
		g = c->g * scale;
		b = c->b * scale;

		if (r > 255.0f)
			r = 255.0f;
		if (g > 255.0f)
			g = 255.0f;
		if (b > 255.0f)
			b = 255.0f;
	}

	if (trans == D2_TRANS_QUARTER)
	{
		r *= 0.25f;
		g *= 0.25f;
		b *= 0.25f;
	}

	out->r = r;
	out->g = g;
	out->b = b;
	out->a = trans == D2_TRANS_HALF ? 128.0f : 0.0f;		// as polydraw.c SetAlpha
	out->tmuvtx[0].sow = u;
	out->tmuvtx[0].tow = v;
}

// [A]
// The u, v of the n vertices. Filtered, the texel centres are put on the whole u, v (+ 0.5), as the
// bilinear filter of REDRIVER2 (PsyCross bilinearTextureSample) samples the PSX texels: a polygon of
// u0 .. u0 + w - 1 shows those w texels, the first and the last at its edges, none of the next ones.
// NOTE: [A] psx-pc: in place of half a texel in from the edges of the u, v rectangle, which showed a
// texel less (the full screen map tiles one texel short)
static void D2_TexCoords(const D2_VERT *v, int n, int filtered, float *u, float *t)
{
	int i;

	for (i = 0; i < n; i++)
	{
		u[i] = (float)v[i].u + (filtered ? 0.5f : 0.0f);
		t[i] = (float)v[i].v + (filtered ? 0.5f : 0.0f);
	}
}

// [A]
// The u, v of a polygon of an image slot (D2_AddPolyImage): a bitmap drawn as the PC draws its map
// pages (DrawMapTPage), a texel to a pixel: the corners on the edges of the texels, the highest u, v
// one past its texel, so the filter takes the true neighbours of the bitmap across the polygon
// edges; filtered half a texel in only at the edges of the image (the next image is not there).
// NOTE: [A] psx-pc: the PSX draws a 32 pixel map tile from the 32 texels u0 .. u0 + 31 stretched
// over it (the last one shown only in part), which a filter shows as a seam at each tile edge
static void D2_ImageTexCoords(const D2_VERT *v, int n, int filtered, float *u, float *t)
{
	int umax, vmax;
	int i;

	umax = v[0].u;
	vmax = v[0].v;

	for (i = 1; i < n; i++)
	{
		if (v[i].u > umax)
			umax = v[i].u;
		if (v[i].v > vmax)
			vmax = v[i].v;
	}

	for (i = 0; i < n; i++)
	{
		u[i] = (float)(v[i].u == umax ? v[i].u + 1 : v[i].u);
		t[i] = (float)(v[i].v == vmax ? v[i].v + 1 : v[i].v);

		if (!filtered)
			continue;

		if (u[i] == 0.0f)
			u[i] = 0.5f;
		else if (u[i] == (float)PSX_IMAGE_SIZE)
			u[i] -= 0.5f;

		if (t[i] == 0.0f)
			t[i] = 0.5f;
		else if (t[i] == (float)PSX_IMAGE_SIZE)
			t[i] -= 0.5f;
	}
}

// [A]
// y of a vertex of cmd; a glyph is drawn lower (D2_SetTextLine). Never higher: the texels of the
// 320 x 480 screens are wide ones.
static float D2_TextY(D2_CMD *cmd, float y)
{
	float scale;

	if (cmd->text_aspect == 0.0f)
		return y;

	scale = cmd->text_aspect * d2_sx / d2_sy;

	if (scale >= 1.0f)
		return y;

	return cmd->text_y + (y - cmd->text_y) * scale;
}

// [A]
// The image slot of a glyph (D2_SetGlyph) when it is filtered, and its place there; else -1.
// NOTE: [A] psx-pc: the other filtered 2D takes its texture from half a texel in from the edges and stretches
// that over the whole rectangle. Of a glyph this made the edges hard, and the texels of a narrow or low one
// larger than those of a wide one. So a glyph is drawn from a copy with undrawn texels around it
// (GetPsxGlyph; in the PSX fonts the next glyph is there).
static int D2_FindGlyph(D2_CMD *cmd, int tpage, int *gu, int *gv)
{
	if (cmd->glyph_w == 0 || cmd->glyph_h == 0 || cmd->point || !gBilinearFiltering)
		return -1;

	return GetPsxGlyph(tpage, cmd->clut, cmd->v[0].u, cmd->v[0].v, cmd->glyph_w, cmd->glyph_h, gu, gv);
}

// [A]
// The four corners (x, y a corner) of a glyph at gu, gv of its slot, half a texel out from its edges, where
// the filter has faded them out; the texels are where the point sampled ones are.
static void D2_GlyphCorners(D2_CMD *cmd, int gu, int gv, float *xy, float *u, float *t)
{
	float in[8];
	float fx, fy;
	int i;

	memcpy(in, xy, sizeof(in));

	for (i = 0; i < 4; i++)
	{
		fx = ((i & 1) ? cmd->glyph_w + 0.5f : -0.5f) / cmd->glyph_w;
		fy = ((i & 2) ? cmd->glyph_h + 0.5f : -0.5f) / cmd->glyph_h;

		xy[i * 2] = in[0] + (in[2] - in[0]) * fx + (in[4] - in[0]) * fy;
		xy[i * 2 + 1] = in[1] + (in[3] - in[1]) * fx + (in[5] - in[1]) * fy;
		u[i] = gu + cmd->glyph_w * fx;
		t[i] = gv + cmd->glyph_h * fy;
	}
}

// [A]
// A polygon in the transparency trans with the part of its texture (PSX_TEX_*).
static void D2_DrawPolyPass(D2_CMD *cmd, int textured, int trans, int tpage, int part)
{
	GrVertex gv[4];
	float xy[8];
	float u[4];
	float t[4];
	int glyph;
	int tu, tv;
	int i;

	glyph = textured && cmd->count == 4 && cmd->image < 0 ? D2_FindGlyph(cmd, tpage, &tu, &tv) : -1;

	D2_SetState(textured, trans, tpage, cmd->clut, cmd->point, part, glyph >= 0 ? glyph : cmd->image);

	if (textured && cmd->image >= 0)
		D2_ImageTexCoords(cmd->v, cmd->count, d2_filter == 1, u, t);
	else if (textured)
		D2_TexCoords(cmd->v, cmd->count, d2_filter == 1, u, t);

	for (i = 0; i < cmd->count; i++)
	{
		xy[i * 2] = cmd->subpixel ? cmd->xy[i * 2] : (float)cmd->v[i].x;
		xy[i * 2 + 1] = cmd->subpixel ? cmd->xy[i * 2 + 1] : (float)cmd->v[i].y;
	}

	if (glyph >= 0)
		D2_GlyphCorners(cmd, tu, tv, xy, u, t);

	for (i = 0; i < cmd->count; i++)
	{
		D2_MakeVertex(&gv[i], xy[i * 2], D2_TextY(cmd, xy[i * 2 + 1]), (cmd->flags & D2_GOURAUD) ? &cmd->v[i] : &cmd->v[0],
			textured, cmd->flags & D2_SHADETEX, trans, textured ? u[i] : 0.0f, textured ? t[i] : 0.0f);
	}

	grDrawTriangle(&gv[0], &gv[1], &gv[2]);

	if (cmd->count == 4)
		grDrawTriangle(&gv[1], &gv[3], &gv[2]);
}

// [A]
// A polygon: 3 vertices, or 4 in the PSX order (0, 1, 2 and 1, 3, 2).
static void D2_DrawPoly(D2_CMD *cmd)
{
	int textured;
	int trans;
	int tpage;

	textured = (cmd->flags & D2_TEXTURED) != 0;

	if (textured)
	{
		d2_tpage = cmd->tpage;		// a textured polygon sets the texture page of the GPU
		tpage = cmd->tpage;
	}
	else
	{
		tpage = d2_tpage;
	}

	trans = D2_Transparency(cmd->flags, tpage);

	if (textured && trans != D2_TRANS_OPAQUE)
	{
		// the texels without STP opaque, those with it blended
		D2_DrawPolyPass(cmd, textured, D2_TRANS_OPAQUE, tpage, PSX_TEX_OPAQUE);
		D2_DrawPolyPass(cmd, textured, trans, tpage, PSX_TEX_STP);
	}
	else
	{
		D2_DrawPolyPass(cmd, textured, trans, tpage, PSX_TEX_ALL);
	}
}

// [A]
// A rectangle in the transparency trans with the part of its texture (PSX_TEX_*).
static void D2_DrawRectPass(D2_CMD *cmd, int sprite, int trans, int part)
{
	GrVertex gv[4];
	float x, y;
	float dw, dh;
	float xy[8];
	float u[4];
	float t[4];
	int w, h;
	int glyph;
	int tu, tv;
	int i;

	w = cmd->v[1].x;
	h = cmd->v[1].y;

	glyph = sprite ? D2_FindGlyph(cmd, d2_tpage, &tu, &tv) : -1;

	D2_SetState(sprite, trans, d2_tpage, cmd->clut, cmd->point, part, glyph);

	x = cmd->subpixel ? cmd->xy[0] : (float)cmd->v[0].x;
	y = cmd->subpixel ? cmd->xy[1] : (float)cmd->v[0].y;
	dw = cmd->subpixel ? cmd->xy[2] : (float)w;
	dh = cmd->subpixel ? cmd->xy[3] : (float)h;

	// the texels u .. u + w - 1, v .. v + h - 1 (u + w may be 256, past the byte); filtered half a
	// texel in from the edges (the texel centres of the first and the last at the corners, as
	// D2_TexCoords puts them)
	for (i = 0; i < 4; i++)
	{
		u[i] = (i & 1) ? cmd->v[0].u + w - (d2_filter == 1 ? 0.5f : 0.0f) : cmd->v[0].u + (d2_filter == 1 ? 0.5f : 0.0f);
		t[i] = (i & 2) ? cmd->v[0].v + h - (d2_filter == 1 ? 0.5f : 0.0f) : cmd->v[0].v + (d2_filter == 1 ? 0.5f : 0.0f);

		xy[i * 2] = (i & 1) ? x + dw : x;
		xy[i * 2 + 1] = (i & 2) ? y + dh : y;
	}

	if (glyph >= 0)
		D2_GlyphCorners(cmd, tu, tv, xy, u, t);

	// the corners as a POLY_FT4: 0 top left, 1 top right, 2 bottom left, 3 bottom right
	for (i = 0; i < 4; i++)
	{
		D2_MakeVertex(&gv[i], xy[i * 2], D2_TextY(cmd, xy[i * 2 + 1]), &cmd->v[0], sprite, cmd->flags & D2_SHADETEX, trans,
			sprite ? u[i] : 0.0f, sprite ? t[i] : 0.0f);
	}

	grDrawTriangle(&gv[0], &gv[1], &gv[2]);
	grDrawTriangle(&gv[1], &gv[3], &gv[2]);
}

// [A]
// A rectangle: a tile, or a sprite of the current texture page.
static void D2_DrawRect(D2_CMD *cmd, int sprite)
{
	int trans;

	if (cmd->v[1].x <= 0 || cmd->v[1].y <= 0)
		return;

	trans = D2_Transparency(cmd->flags, d2_tpage);

	if (sprite && trans != D2_TRANS_OPAQUE)
	{
		// the texels without STP opaque, those with it blended
		D2_DrawRectPass(cmd, sprite, D2_TRANS_OPAQUE, PSX_TEX_OPAQUE);
		D2_DrawRectPass(cmd, sprite, trans, PSX_TEX_STP);
	}
	else
	{
		D2_DrawRectPass(cmd, sprite, trans, PSX_TEX_ALL);
	}
}

// [A]
// A line: a quad one PSX pixel (the HUD: D2_HUD_LINE_WIDTH) wide on the PC screen, through the centres of the end pixels and
// half a width past them (the PSX draws both end pixels), as the PC HUD draws its lines of a width
// (grDrawLine is one pixel, and not in the order of the batched polygons).
static void D2_DrawLine(D2_CMD *cmd)
{
	GrVertex a, b;
	GrVertex gv[4];
	float dx, dy;
	float len;
	float width;
	int trans;

	trans = D2_Transparency(cmd->flags, d2_tpage);
	D2_SetState(0, trans, d2_tpage, 0, cmd->point, PSX_TEX_ALL, -1);

	D2_MakeVertex(&a, cmd->subpixel ? cmd->xy[0] : cmd->v[0].x + 0.5f, cmd->subpixel ? cmd->xy[1] : cmd->v[0].y + 0.5f, &cmd->v[0], 0, 0, trans, 0.0f, 0.0f);
	D2_MakeVertex(&b, cmd->subpixel ? cmd->xy[2] : cmd->v[1].x + 0.5f, cmd->subpixel ? cmd->xy[3] : cmd->v[1].y + 0.5f, (cmd->flags & D2_GOURAUD) ? &cmd->v[1] : &cmd->v[0], 0, 0, trans, 0.0f, 0.0f);

	width = D2_LineWidth();

	dx = b.x - a.x;
	dy = b.y - a.y;
	len = (float)sqrt(dx * dx + dy * dy);

	if (len == 0.0f)
	{
		dx = width * 0.5f;
		dy = 0.0f;
	}
	else
	{
		dx = dx / len * width * 0.5f;
		dy = dy / len * width * 0.5f;
	}

	gv[0] = a;
	gv[1] = b;
	gv[2] = b;
	gv[3] = a;

	gv[0].x = a.x - dx + dy;
	gv[0].y = a.y - dy - dx;
	gv[1].x = b.x + dx + dy;
	gv[1].y = b.y + dy - dx;
	gv[2].x = b.x + dx - dy;
	gv[2].y = b.y + dy + dx;
	gv[3].x = a.x - dx - dy;
	gv[3].y = a.y - dy + dx;

	grDrawTriangle(&gv[0], &gv[1], &gv[2]);
	grDrawTriangle(&gv[0], &gv[2], &gv[3]);
}

// [A]
// A rectangle of one colour on whole pixels of the window.
static void D2_DrawPixelRect(GrVertex *gv, float x0, float y0, float x1, float y1)
{
	gv[0].x = gv[2].x = x0;
	gv[1].x = gv[3].x = x1;
	gv[0].y = gv[1].y = y0;
	gv[2].y = gv[3].y = y1;

	grDrawTriangle(&gv[0], &gv[1], &gv[2]);
	grDrawTriangle(&gv[1], &gv[3], &gv[2]);
}

// [A]
// D2_AddFrame: the four sides outside the rectangle, all as wide as a line, as the PC bars and map
// have them (game6.4g DrawPercentageBar, DisplayOverheadMap).
static void D2_DrawFrameRect(D2_CMD *cmd)
{
	GrVertex gv[4];
	float x0, y0, x1, y1;
	float width;
	int i;

	D2_SetState(0, D2_TRANS_OPAQUE, d2_tpage, 0, cmd->point, PSX_TEX_ALL, -1);

	for (i = 0; i < 4; i++)
		D2_MakeVertex(&gv[i], 0.0f, 0.0f, &cmd->v[0], 0, 0, D2_TRANS_OPAQUE, 0.0f, 0.0f);

	width = D2_LineWidth();

	// rounded as the clip window of a draw area (D2_AreaClip)
	x0 = (float)floor(d2_x0 + cmd->v[0].x * d2_sx + 0.5f);
	y0 = (float)floor(d2_y0 + cmd->v[0].y * d2_sy + 0.5f);
	x1 = (float)floor(d2_x0 + (cmd->v[0].x + cmd->v[1].x) * d2_sx + 0.5f);
	y1 = (float)floor(d2_y0 + (cmd->v[0].y + cmd->v[1].y) * d2_sy + 0.5f);

	D2_DrawPixelRect(gv, x0 - width, y0 - width, x1 + width, y0);
	D2_DrawPixelRect(gv, x0 - width, y1, x1 + width, y1 + width);
	D2_DrawPixelRect(gv, x0 - width, y0, x0, y1);
	D2_DrawPixelRect(gv, x1, y0, x1 + width, y1);
}

// [A]
static void D2_DrawCommand(D2_CMD *cmd)
{
	D2_SetSpace(cmd->hud);

	switch (cmd->type)
	{
		case D2_CMD_POLY:
			D2_DrawPoly(cmd);
			break;
		case D2_CMD_LINE:
			D2_DrawLine(cmd);
			break;
		case D2_CMD_TILE:
			D2_DrawRect(cmd, 0);
			break;
		case D2_CMD_SPRITE:
			D2_DrawRect(cmd, 1);
			break;
		case D2_CMD_DRAWMODE:
			d2_tpage = cmd->tpage;
			break;
		case D2_CMD_DRAWAREA:
			d2_area[0] = cmd->v[0].x;
			d2_area[1] = cmd->v[0].y;
			d2_area[2] = cmd->v[1].x;
			d2_area[3] = cmd->v[1].y;
			d2_area_hud = cmd->hud;
			D2_AreaClip();
			break;
		case D2_CMD_FRAME:
			D2_DrawFrameRect(cmd);
			break;
	}
}

// [A]
// A group at its place of the order (D2_DrawFrame): the Glide 2D state for it, its commands in
// the PSX order, the state back.
// NOTE: [A] psx-pc: last_state / last_trans_on (shared with polydraw.c) and last_filter_state are
// left -1, so the next drawing sets its own again; the filter goes back to the one of the 3D
// (DrawMap), the clip window to the viewport, the depth to its test (GR_CMP_LEQUAL, InitDrawingSystem)
// and its mask as it was.
static void D2_Replay(unsigned int serial)
{
	D2_GROUP *group;
	unsigned int first;
	unsigned int count;
	unsigned int i;
	int depth_mask;

	group = &d2_groups[serial % D2_MAX_GROUPS];

	if (group->serial != serial)
		return;		// the slot was taken by a later group (the frame was never drawn)

	// a group drawn takes no more calls
	if (d2_open && d2_open_group == serial)
		d2_open = 0;

	count = group->count;
	first = group->first;
	group->count = 0;

	// the commands the ring wrote over since
	if (d2_cmd_serial - first > D2_MAX_COMMANDS)
		return;

	if (!gl_IsActive() || count == 0)
		return;

	D2_SetScreen();

	depth_mask = EnableDepthMask(0);
	grDepthBufferFunction(GR_CMP_ALWAYS);
	d2_filter = -1;

	if (d2_area_hud != D2_HUD_OFF || d2_area[0] != 0 || d2_area[1] != 0 || d2_area[2] != d2_screen_w || d2_area[3] != d2_screen_h)
		D2_AreaClip();
	else if (D2_SideWidth() != 0)
		grClipWindow(D2_SideWidth(), 0, display_width - D2_SideWidth(), display_height);
	else
		D2_ViewportClip();

	if (group->ot == D2_DRAWPRIM)
	{
		for (i = 0; i < count; i++)
			D2_DrawCommand(&d2_cmds[(first + i) % D2_MAX_COMMANDS]);
	}
	else
	{
		for (i = count; i > 0; i--)
			D2_DrawCommand(&d2_cmds[(first + i - 1) % D2_MAX_COMMANDS]);
	}

	gl_SetCoverage(0);
	grDepthBufferFunction(GR_CMP_LEQUAL);
	EnableDepthMask(depth_mask);
	D2_ViewportClip();

	if (gBilinearFiltering)
		grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_BILINEAR, GR_TEXTUREFILTER_BILINEAR);
	else
		grTexFilterMode(GR_TMU0, GR_TEXTUREFILTER_POINT_SAMPLED, GR_TEXTUREFILTER_POINT_SAMPLED);

	last_filter_state = -1;
	last_state = -1;
	last_trans_on = -1;
}

// [A]
// qsort order of the groups of a frame: the OT index from the highest (DrawOTag of a ClearOTagR
// table), within one index the group added last first (addPrim links at the head); those of
// D2_SetOnTop after the others.
static int D2_CompareGroups(const void *a, const void *b)
{
	unsigned int sa;
	unsigned int sb;
	int ota;
	int otb;
	int topa;
	int topb;

	sa = *(const unsigned int *)a;
	sb = *(const unsigned int *)b;
	ota = d2_groups[sa % D2_MAX_GROUPS].ot;
	otb = d2_groups[sb % D2_MAX_GROUPS].ot;

	topa = d2_groups[sa % D2_MAX_GROUPS].top;
	topb = d2_groups[sb % D2_MAX_GROUPS].top;

	if (topa != topb)
		return topa - topb;

	if (ota != otb)
		return ota > otb ? -1 : 1;

	return sa > sb ? -1 : (sa < sb ? 1 : 0);
}

#ifdef OPENDRIVER_INTERPOLATE
//------------------------------------------------------------------------------------------
// The 2D of the step for the in-between frame (game/interp.h, interp_fx.c)
//
// The step of glaunch.c GameLoop draws 2D too (DrawFlyByBars, the texts of MissionHandler, the
// interview ...), after the frame of the game is drawn: it is in that frame only, the in-between
// frame (drawn before the next RenderGame) would not have it and it would flicker at 30 Hz. So the
// groups added from INTERP_KEEP (right before the step) to the next D2_DrawFrame are kept as they
// were drawn, and added again, as they are, at the end of the in-between frame (INTERP_RESTORE).

#define D2_STEP_COMMANDS	2048
#define D2_STEP_GROUPS		256

static int d2_step_marked;					// D2_KeepStepStart: the groups from d2_step_first are the step's
static unsigned int d2_step_first;
static D2_CMD d2_step_cmds[D2_STEP_COMMANDS];
static D2_GROUP d2_step_groups[D2_STEP_GROUPS];	// first: the index in d2_step_cmds
static int d2_step_group_count;
static int d2_step_kept;
static unsigned int d2_frames_drawn;			// D2_DrawFrame calls
static unsigned int d2_step_frame;				// the one the kept 2D was drawn in

// [A]
// INTERP_KEEP (interp_fx.c), right before the step: the 2D from here on is the step's.
void D2_KeepStepStart(void)
{
	d2_open = 0;		// the step's calls in a group of their own
	d2_step_first = d2_group_serial;
	d2_step_marked = 1;
}

// [A]
// D2_DrawFrame, before the groups are drawn (and emptied): the step's groups of the frame kept.
static void D2_KeepStepGroups(void)
{
	D2_GROUP *group;
	D2_GROUP *kept;
	unsigned int serial;
	unsigned int i;
	int commands;

	d2_step_kept = 0;
	d2_step_group_count = 0;

	if (!d2_step_marked)
		return;

	d2_step_marked = 0;

	if (d2_group_serial - d2_step_first > D2_MAX_GROUPS)
		return;

	commands = 0;

	for (serial = d2_step_first; serial != d2_group_serial; serial++)
	{
		group = &d2_groups[serial % D2_MAX_GROUPS];

		if (group->serial != serial || group->count == 0 || d2_cmd_serial - group->first > D2_MAX_COMMANDS)
			continue;

		if (d2_step_group_count == D2_STEP_GROUPS || commands + (int)group->count > D2_STEP_COMMANDS)
			break;

		kept = &d2_step_groups[d2_step_group_count++];
		*kept = *group;
		kept->first = commands;

		for (i = 0; i < group->count; i++)
			d2_step_cmds[commands++] = d2_cmds[(group->first + i) % D2_MAX_COMMANDS];
	}

	d2_step_kept = 1;
	d2_step_frame = d2_frames_drawn;
}

// [A]
// INTERP_RESTORE (interp_fx.c), at the end of the in-between frame: the step's 2D of the frame shown last
// added again, in its order (nothing when another frame was drawn since: the pause menu, a loading screen).
void D2_AddStepKept(void)
{
	D2_GROUP *kept;
	D2_GROUP *group;
	int i;
	unsigned int j;

	if (!d2_step_kept || d2_step_frame != d2_frames_drawn)
		return;

	for (i = 0; i < d2_step_group_count; i++)
	{
		kept = &d2_step_groups[i];

		d2_open_group = d2_group_serial++;
		d2_open = 1;

		group = &d2_groups[d2_open_group % D2_MAX_GROUPS];
		*group = *kept;
		group->serial = d2_open_group;
		group->first = d2_cmd_serial;

		for (j = 0; j < kept->count; j++)
		{
			d2_cmds[d2_cmd_serial % D2_MAX_COMMANDS] = d2_step_cmds[kept->first + j];
			d2_cmd_serial++;
		}

		d2_open = 0;
	}
}
#endif

// [A]
// The 2D of the frame, after its 3D (SwapDrawBuffers, game/system.c): the groups in the order of
// the PSX ordering table, then the D2_DRAWPRIM groups in the order of the calls.
// NOTE: [A] psx-pc: the 3D (the world, the effects, the sky) is drawn before through the depth
// buffer, so a 2D primitive is over all of it, whatever its OT index: the PSX could put one behind
// 3D primitives of a higher index (none of the game's 2D is placed so).
// NOTE: [A] psx-pc: with OPENDRIVER_INTERPOLATE the step's 2D of the frame is kept first (D2_KeepStepGroups).
void D2_DrawFrame(void)
{
	static unsigned int order[D2_MAX_GROUPS];
	unsigned int first;
	unsigned int count;
	unsigned int serial;
	unsigned int n;
	unsigned int i;

#ifdef OPENDRIVER_INTERPOLATE
	d2_frames_drawn++;
	D2_KeepStepGroups();
#endif

	// nothing is drawn at the sides of a 4:3 picture: what an earlier frame left there goes
	if (D2_SideWidth() != 0)
	{
		grClipWindow(0, 0, D2_SideWidth(), display_height);
		grBufferClear(0, 0, GR_WDEPTHVALUE_FARTHEST);
		grClipWindow(display_width - D2_SideWidth(), 0, display_width, display_height);
		grBufferClear(0, 0, GR_WDEPTHVALUE_FARTHEST);
		D2_ViewportClip();
	}

	first = d2_frame_first;
	count = d2_group_serial - first;

	if (count > D2_MAX_GROUPS)
	{
		first = d2_group_serial - D2_MAX_GROUPS;
		count = D2_MAX_GROUPS;
	}

	n = 0;

	for (i = 0; i < count; i++)
	{
		serial = first + i;

		if (d2_groups[serial % D2_MAX_GROUPS].ot != D2_DRAWPRIM)
			order[n++] = serial;
	}

	qsort(order, n, sizeof(order[0]), D2_CompareGroups);

	for (i = 0; i < n; i++)
		D2_Replay(order[i]);

	for (i = 0; i < count; i++)
	{
		serial = first + i;

		if (d2_groups[serial % D2_MAX_GROUPS].ot == D2_DRAWPRIM)
			D2_Replay(serial);
	}

	d2_frame_first = d2_group_serial;
	d2_open = 0;
}

// [A]
// The 2D added since the last D2_DrawFrame is not drawn: the PSX ordering table of a frame that is
// never drawn (cleared by ClearOTagR, as CloseShutters does).
void D2_DiscardFrame(void)
{
	d2_frame_first = d2_group_serial;
	d2_open = 0;

#ifdef OPENDRIVER_INTERPOLATE
	d2_step_marked = 0;		// the step's 2D was not drawn: none for the in-between frame
	d2_step_kept = 0;
#endif
}
