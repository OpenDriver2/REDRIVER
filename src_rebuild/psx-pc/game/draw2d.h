// [A]
/*
 * game/draw2d.h - [A] psx-pc: the 2D drawing of the HUD, the maps and the text through Glide
 *
 * Not an original file (docs/psx_pc_render.md, wave 2 package H). The PSX 2D code (overlay.c,
 * overmap.c, text.c, director.c, loadview.c, mission.c) keeps its logic and its layout: each addPrim
 * / DrawPrim site is a D2_Add* call with what the PSX code puts into the primitive (the 512 x 240 PSX
 * screen xy, colours, u/v in texels, the tpage / clut words, the semi-transparency) and its OT index.
 * The primitives are drawn by the PC Glide device with the PSX textures (SetPsxTexture, tset.h), the
 * PSX layout scaled to the PC viewport (the clip window of ResetViewport, the 3D view), on top of the
 * 3D: no depth test, no depth written, oow 1 as the PC 2D (overlay.c DrawMapTPage).
 * The HUD and its text are placed on the 640 x 480 of the PC HUD instead (D2_SetHud).
 *
 * Order: the PSX order of the 2D primitives is the PC draw order. The commands are kept in groups,
 * one per run of calls at the same OT index (D2_End closes one); at the end of the frame, after its
 * 3D, D2_DrawFrame (SwapDrawBuffers) draws the groups in the order of the PSX ordering table: the OT
 * index from the highest, within one index the group added last first. Within a group the command
 * added last is drawn first (addPrim links at the head); the D2_DRAWPRIM groups (DrawPrim) are drawn
 * after all the others, in the order of the calls. The draw state goes in that order as on the GPU: a textured
 * polygon or a draw mode sets the current tpage, an untextured semi-transparent primitive takes the
 * ABR of the current one, a sprite its page and ABR; a draw area clips what is drawn after it.
 */

#ifndef GAME_DRAW2D_H
#define GAME_DRAW2D_H

// flags of D2_Add* (the PSX primitive bits)
#define D2_SEMITRANS		0x01	// setSemiTrans
#define D2_SHADETEX			0x02	// setShadeTex: the texel as it is, no colour modulation
#define D2_TEXTURED			0x04	// a textured polygon (POLY_FT*, POLY_GT*): tpage / clut / uv used
#define D2_GOURAUD			0x08	// colours per vertex (POLY_G*, POLY_GT*, LINE_G*); else vertex 0's

// the ot of a primitive the PSX draws at once (DrawPrim): after everything of the frame
#define D2_DRAWPRIM			(-1)

// a vertex: what the PSX primitive holds for it
typedef struct D2_VERT
{
	short x;
	short y;
	unsigned char u;
	unsigned char v;
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char pad;
} D2_VERT;

// colours as the PSX packs them: r in the low byte (0x00BBGGRR)
#define D2_RGB(r, g, b)		((unsigned int)(unsigned char)(r) | ((unsigned int)(unsigned char)(g) << 8) | ((unsigned int)(unsigned char)(b) << 16))

// POLY_F3 / F4 / G3 / G4 / FT3 / FT4 / GT3 / GT4: nverts 3 or 4 in the PSX order (0, 1, 2 + 1, 2, 3)
extern void D2_AddPoly(int ot, int nverts, int flags, unsigned short tpage, unsigned short clut, const D2_VERT *v);
// [A] a textured polygon from the image slot image (tset.h GetPsxImage) in place of a page; tpage
// gives the ABR of a semi-transparent one
extern void D2_AddPolyImage(int ot, int nverts, int flags, unsigned short tpage, int image, const D2_VERT *v);
// [A] a polygon at the PSX screen positions xy (x, y a vertex) between the whole pixels, the rest of v
extern void D2_AddPolyF(int ot, int nverts, int flags, unsigned short tpage, unsigned short clut, const D2_VERT *v, const float *xy);
// LINE_F2 / G2
extern void D2_AddLine(int ot, int flags, const D2_VERT *v0, const D2_VERT *v1);
// [A] a line between the PSX screen positions xy (x, y an end: the centre of its end pixel, between
// the whole pixels), the rest of v0 / v1
extern void D2_AddLineF(int ot, int flags, const D2_VERT *v0, const D2_VERT *v1, const float *xy);
// TILE, TILE_1 / 8 / 16
extern void D2_AddTile(int ot, int flags, int x, int y, int w, int h, unsigned int rgb);
// SPRT, SPRT_8 / 16: the current tpage
extern void D2_AddSprite(int ot, int flags, int x, int y, int w, int h, int u, int v, unsigned short clut, unsigned int rgb);
// DR_TPAGE / DR_MODE (and the off-screen POLY_FT3 that only sets the tpage)
extern void D2_AddDrawMode(int ot, unsigned short tpage);
// DR_AREA: x, y, w, h of the PSX screen
extern void D2_AddDrawArea(int ot, int x, int y, int w, int h);
// a function called at this place of the order (a texture load between the primitives)
extern void D2_AddCallback(int ot, void (*func)(void *data), void *data);
// [A] the positions of the polygons and lines added from now on are x * sx + ox, y * sy + oy (a
// part of the screen drawn in another scale), until D2_ResetTransform
extern void D2_SetTransform(float sx, float sy, float ox, float oy);
extern void D2_ResetTransform(void);
// [A] the sprites and polygons added from now on are glyphs of a text line with its middle at y of the
// PSX screen: they are drawn lower, towards the middle, when their texels would be higher than aspect
// times their width on the window; until D2_ResetTextLine
extern void D2_SetTextLine(float y, float aspect);
extern void D2_ResetTextLine(void);
// [A] the sides of the HUD space (D2_SetHud): where the item goes on a window wider than 4:3
#define D2_HUD_OFF			0		// not the HUD space: the PSX screen
#define D2_HUD_LEFT			1
#define D2_HUD_CENTRE		2
#define D2_HUD_RIGHT		3

// [A] the positions added from now on are those of the PC HUD, 640 x 480 (game6.4g GetScaledXCoord /
// GetScaledYCoord): in proportion on a window wider than 4:3, the item at side of it (the PC
// wide_hud_edges); a line is 2 of these pixels wide. D2_HUD_OFF: the PSX screen again. The order, the
// colours and the semi-transparency are the PSX ones in both
extern void D2_SetHud(int side);
extern int D2_GetHud(void);
// [A] the side of an item at x of 640, as the PC WideHudShift
extern int D2_HudSide(int x);
// [A] the width of the view in HUD pixels: 640, more on a window wider than 4:3
extern float D2_HudViewWidth(void);
// [A] a frame around the rectangle x, y, w, h, outside of it, as wide as a line
extern void D2_AddFrame(int ot, int x, int y, int w, int h, unsigned int rgb);
// [A] a sprite of the tw x th texels from u, v drawn x, y, w, h large
extern void D2_AddSpriteF(int ot, int flags, float x, float y, float w, float h, int u, int v, int tw, int th, unsigned short clut, unsigned int rgb);
// [A] the sprite or polygon (its corners in the PSX order) added last is a glyph of tw x th texels: filtered,
// its texels keep their size and place and its edges are soft (D2_FindGlyph, draw2d.c)
extern void D2_SetGlyph(int tw, int th);
// [A] the primitives added from now on (1) are drawn over all the others of the frame but the D2_DRAWPRIM
// ones, in the order of the OT among themselves: the menus over the HUD, as on the PC
extern void D2_SetOnTop(int on);
// the primitives added from now on are point sampled (1) or filtered as the 3D (0)
extern void D2_SetPointSampled(int point);
// the run of calls ends: the next call starts a new group
extern void D2_End(void);
// the 2D of the frame, after its 3D (SwapDrawBuffers)
extern void D2_DrawFrame(void);
// [A] the 2D added since the last D2_DrawFrame is not drawn (an ordering table cleared undrawn)
extern void D2_DiscardFrame(void);
#define D2_OVER_VIEWPORT	0		// over the viewport of the 3D
#define D2_OVER_WINDOW		1		// over the whole window
#define D2_OVER_WINDOW_4_3	2		// 4:3 in the middle of the window, as the PC frontend, black at the sides

// the PSX screen of the primitives: w x h (the game's 512 x 240, the frontend's 320 x 480), where
// window (D2_OVER_*) tells
extern void D2_SetScreenSize(int w, int h, int window);

#endif // GAME_DRAW2D_H
