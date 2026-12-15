/*
 * Engine/3dfx/polydraw.c - polygon drawing and the conversion of level models
 *
 * Rebuilt from Driver_sym2.i64 (IDA folder "Engine\3dfx\polydraw.c").
 *
 * psx-pc: the PC polygon drawing made to draw the PSX polygons as they are, no conversion
 * (docs/psx_pc_render.md). Only the functions that are used are here; the whole
 * PC file is in game6.4g.
 *
 * [A] psx-pc, how the PSX polygons are drawn (package R):
 * - a draw function reads one PSX polygon at polyblock (its own layout: the generic models of
 *   draw.c PolygonDrawFunction, the buildings of DrawTile, the tiles of DrawTILES, the sprites of
 *   Asm_PlotSprite), fills a PSX_POLY (the vertices in perimeter order, colours, uvs, texture,
 *   transparency) and DrawPsxPoly draws it as the PC Glide draw functions do: the vertices
 *   rotated once per object into conv_points (GetVertex, VertexRotatePers / VertexRotate), the
 *   off screen test, the colour combine, SetPsxTexture, SetTransparency, a triangle (or two:
 *   v0 v2 v1, v0 v2 v3) straight to Glide; near / far clipped objects through the PC
 *   ClipTestScaleRGBUV / FarClipTestScaleRGBUV, ProjectClipPoly and DrawClipFan;
 * - no screen-space subdivision and no 2D clipping of the PSX rasteriser (the PC near / far
 *   clip does that); the PSX culling of the polygon kept (NormalClip as the sign of the
 *   triple product of the view vertices, the same sign for vertices in front);
 * - PSX colours: textured 128 = 1.0 (the PC multiplies the texture by the vertex colour, 255 =
 *   1.0), untextured as they are.
 */

#include <math.h>

#include "pc_types.h"		// [A] psx-pc: before driver.h, so asmmath.h declares the PC float math
#include "driver.h"
#include "config.h"
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/polydraw.h"
#include "Engine/3dfx/tset.h"
#include "D3DGlide/glide_ptrs.h"
#include "game/testmath.h"

// the colour combine states of last_state (the PC dr_types.h POLY_TYPES)
#define STATE_FLAT3			0x0
#define STATE_TEXT3			0x4

#define NEAR_CLIP_Z			50.0f

// the float's bits as an int
#define FLOAT_BITS(f)		(*(int *)&(f))

// [A] psx-pc: the depth bias of the polygons that lie on a surface drawn before (the tile decals:
// road marks, paths)
// NOTE: guess: the value, as the PC ground debris (debris.c -90 ... -768)
#define DECAL_DEPTH_BIAS	(-256)

// a point of the clipped polygon (ClipTestScale*)
// NOTE: IDA types clip_poly_info as TRI_POINT[5], of the same size
typedef struct VINF
{
	VECTOR4 point;
	float u;
	float v;
	float intensity;
	float r;
	float g;
	float b;
	float field_28;		// the car shine texture u, v (d3dDrawClippedPolyGT3_LIT ...)
	float field_2c;
} VINF;

// [A] psx-pc: a PSX polygon read for the PC drawing (the PC read its converted POLY* structures)
typedef struct PSX_POLY
{
	int n;					// 3 or 4
	VERTEX *v[4];			// the vertices, in perimeter order
	float s[4];				// texel u, v (0..255)
	float t[4];
	float r[4];				// the Glide colour (0..255)
	float g[4];
	float b[4];
	int textured;
	int tpage;				// the PSX tpage and CLUT words (SetPsxTexture)
	int clut;
	int trans;				// SetTransparency
	int decal;				// DECAL_DEPTH_BIAS
} PSX_POLY;

// flags of the clipped polygon drawing
// [A] psx-pc: a colour as the PSX packs it: r in the low byte (0x00BBGGRR)
#define PSX_RGB(r, g, b)	((unsigned int)(unsigned char)(r) | ((unsigned int)(unsigned char)(g) << 8) | ((unsigned int)(unsigned char)(b) << 16))
#define CLIP_RGB		0x1		// the colour of each point (clip_poly_info)
#define CLIP_UV			0x2		// the texture coordinates of each point

#define CLIP_QUAD		0x1		// up to 5 points

#define CLIP_GLIDE		0x8		// (both) a Glide draw function: its projection and triangles

//------------------------------------------------------------------------------------------
// initialised data

// the snapper of the Glide screen positions (VertexRotatePers)
const float VERTEX_SNAPPER = 1048576.0f;

// NOTE: no names in the database: the screen size of the off screen test (PolyOffScreen)
static float offscreen_x = 640.0f;
static float offscreen_y = 480.0f;

//------------------------------------------------------------------------------------------
// uninitialised data

char force_transparency;
VERTEX conv_points[4096];		// the vertices of the model being drawn
int polyblock;					// the polygon being drawn

GrVertex VertexA;
GrVertex VertexB;
GrVertex VertexC;

int JClipCheck;

// NOTE: [A] psx-pc: 8 points, not the PC's 5: a PSX quad need not be flat, and one whose corners
// lie in turn on both sides of the clip plane clips to 4 corners and 4 crossings
#define MAX_CLIP_POINTS	8

VINF clip_poly_info[MAX_CLIP_POINTS];
int num_clip_poly_points;
VINF *clip_ptr;

// [A] psx-pc: the light of the polygons drawn (object.c: a building's plane group; 1.0 none)
float poly_light_intensity = 1.0f;

// [A] psx-pc: the view is a mirror image (polydraw.h)
char poly_mirror_view;

// [A] psx-pc: the quads of the model are drawn without a fold in their texture (polydraw.h)
char poly_smooth_quads;

// [A] psx-pc: the tpage of the last textured building polygon, whose ABR an untextured
// semi-transparent one takes (the GPU's draw mode)
static int last_psx_tpage;

void ClipTestScaleRGBUV(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float r1, float g1, float b1, float u1, float v1);
void FarClipTestScaleRGBUV(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float r1, float g1, float b1, float u1, float v1);

//------------------------------------------------------------------------------------------
// [A] helpers for the polygon draw functions
// NOTE: not functions in the original: these blocks are written out (macros) in every draw
// function

// [A]
// The vertex of the model being drawn, rotated (and projected) once per object.
// NOTE: [A] psx-pc: the vertex is the PSX SVECTOR of input_vertices_ptr cast to float (the PC
// read a VECTOR4)
static VERTEX *GetVertex(int index, void (*rotate)(VERTEX *))
{
	VERTEX *cv;
	SVECTOR *iv;

	cv = &conv_points[index & 4095];

	if (cv->computed != current_vertex_computed_value)
	{
		iv = &input_vertices_ptr[index];

		cv->vx = (float)iv->vx;
		cv->vy = (float)iv->vy;
		cv->vz = (float)iv->vz;

		rotate(cv);
	}

	return cv;
}

// [A]
// NOTE: [A] psx-pc: the rotation of the clip mode: 0 rotated and projected (VertexRotatePers),
// 1 / 2 rotated only, the clipped points projected later (VertexRotate)
static void (*RotateFunction(int clip))(VERTEX *)
{
	return clip ? VertexRotate : VertexRotatePers;
}

// [A]
// Whether a polygon is entirely off screen: all its x (or y) negative, by the float sign bits.
// NOTE: the right and bottom tests were meant to be "all x - 640 (y - 480) positive", but they
// cull only when the differences OR to zero bits (all exactly 640 / 480), so they never cull in
// practice. The differences go to unnamed globals (0x11d903c ...) that nothing else reads.
static int PolyOffScreen(VERTEX **v, int count)
{
	float d;
	int bits;
	int i;

	bits = 0x80000000;

	for (i = 0; i < count; i++)
		bits &= FLOAT_BITS(v[i]->vx);

	JClipCheck = bits;

	if (JClipCheck)
		return 1;

	bits = 0x80000000;

	for (i = 0; i < count; i++)
		bits &= FLOAT_BITS(v[i]->vy);

	JClipCheck = bits;

	if (JClipCheck)
		return 1;

	bits = 0;

	for (i = 0; i < count; i++)
	{
		d = v[i]->vx - offscreen_x;
		bits |= FLOAT_BITS(d);
	}

	JClipCheck = bits;

	if (JClipCheck == 0)
		return 1;

	bits = 0;

	for (i = 0; i < count; i++)
	{
		d = v[i]->vy - offscreen_y;
		bits |= FLOAT_BITS(d);
	}

	JClipCheck = bits;

	if (JClipCheck == 0)
		return 1;

	return 0;
}

// [A]
// Projects point i of the clipped polygon (clip_poly_info) to the screen: vx, vy, vz, oow.
// NOTE: [A] psx-pc: Glide only; the exact z (GetOOZ), as VertexRotatePers
static void ProjectClipPoint(VERTEX *out, int i)
{
	VINF *p;
	float scale;

	p = &clip_poly_info[i];

	out->vz = p->point.vz;
	out->oow = GetOOZ(p->point.vz);

	scale = out->oow * DIST;

	out->vx = p->point.vx * scale + screen_xmid - VERTEX_SNAPPER;
	out->vy = p->point.vy * scale + screen_ymid - VERTEX_SNAPPER;
}

// [A]
// Colour combine for the untextured polygons: the iterated colour.
// NOTE: [A] psx-pc: the alpha test goes off with it (the alpha is the constant colour's)
static void SetFlatColorCombine(void)
{
	if (last_state != STATE_FLAT3)
	{
		grColorCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
		grAlphaCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
		last_state = STATE_FLAT3;
	}
}

// [A]
// Colour combine for the textured polygons: texture * iterated colour.
// NOTE: [A] psx-pc: with the PC alpha test (package T: the PSX texel 0x0000 has the alpha that
// is cut, GR_CMP_GREATER against the reference 0x82 of InitDrawingSystem)
static void SetTexturedColorCombine(void)
{
	if (last_state != STATE_TEXT3)
	{
		grColorCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE);
		grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXTRUE);
		grAlphaTestFunction(GR_CMP_GREATER);
		last_state = STATE_TEXT3;
	}
}

// [A]
// trans: 0 opaque, 1 alpha, 2 subtractive (1 - src colour), 3 additive; force_transparency
// overrides a transparent polygon's.
// NOTE: [A] psx-pc: and TRANS_HALF (the PSX ABR 0, B/2 + F/2: glide_gl blends it by a constant
// alpha 0.5; the vertex alpha of SetAlpha is not read) and TRANS_QUARTER (ABR 3, B + F/4: additive, the colour a quarter, see
// DrawPsxPoly). The PSX modes go to the PC ones by PsxTransparency.
static void SetTransparency(int trans)
{
	if (trans && force_transparency)
		trans = force_transparency;

	if (last_trans_on != trans)
	{
		switch (trans)
		{
			case 0:
				grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
			case 1:
				grAlphaBlendFunction(GR_BLEND_ZERO, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
			case 2:
				grAlphaBlendFunction(GR_BLEND_ZERO, GR_BLEND_ONE_MINUS_SRC_COLOR, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
			case 3:
			case TRANS_QUARTER:
				grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
			case TRANS_HALF:
				// NOTE: [A] psx-pc: glide_gl blends this half and half (a constant alpha)
				grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
		}

		last_trans_on = trans;
	}
}

// [A]
// NOTE: [A] psx-pc: the PC transparency of a PSX polygon: none unless the semi-transparency bit
// (bit 1) of its GPU code; then the ABR of the tpage (bits 5-6): 0 B/2 + F/2 -> TRANS_HALF,
// 1 B + F -> 3 (additive, exact), 2 B - F -> 2 (the PC subtractive B * (1 - F), not exact),
// 3 B + F/4 -> TRANS_QUARTER. The STP bit of the texels is not kept (package T): the blend is
// the whole polygon's.
static int PsxTransparency(unsigned int code, unsigned int tpage)
{
	if ((code & 2) == 0)
		return 0;

	switch ((tpage >> 5) & 3)
	{
		case 0:
			return TRANS_HALF;
		case 1:
			return 3;
		case 2:
			return 2;
	}

	return TRANS_QUARTER;
}

// [A]
// NOTE: [A] psx-pc: vertex i of p gets the PSX colour word c (0xBBGGRR, code in the top byte)
// times the light li: textured 128 = 1.0 (x 2, up to 255; the shade-tex code bit 0: the texel
// as it is), untextured as it is
static void SetPsxColour(PSX_POLY *p, int i, unsigned int c, float li)
{
	float scale;
	float r;
	float g;
	float b;

	scale = p->textured ? 2.0f : 1.0f;

	if (p->textured && ((c >> 24) & 1))
	{
		r = 255.0f;
		g = 255.0f;
		b = 255.0f;
	}
	else
	{
		r = (float)(c & 0xFF) * scale;
		g = (float)((c >> 8) & 0xFF) * scale;
		b = (float)((c >> 16) & 0xFF) * scale;
	}

	r *= li;
	g *= li;
	b *= li;

	p->r[i] = r > 255.0f ? 255.0f : r;
	p->g[i] = g > 255.0f ? 255.0f : g;
	p->b[i] = b > 255.0f ? 255.0f : b;
}

// [A]
// NOTE: [A] psx-pc: the texel u, v of vertex i from a PSX uv halfword (u low byte)
static void SetPsxUV(PSX_POLY *p, int i, unsigned int uv)
{
	p->s[i] = (float)(uv & 0xFF);
	p->t[i] = (float)((uv >> 8) & 0xFF);
}

// [A]
// NOTE: [A] psx-pc: the view space position of a vertex (VertexRotatePers keeps it in tx, ty, vz;
// VertexRotate in vx, vy, vz)
static void ViewPosition(VERTEX *v, int clip, float *out)
{
	if (clip)
	{
		out[0] = v->vx;
		out[1] = v->vy;
	}
	else
	{
		out[0] = v->tx;
		out[1] = v->ty;
	}

	out[2] = v->vz;
}

// [A]
// NOTE: [A] psx-pc: the PSX NormalClip (the screen cross product of v0 v1 v2) as the triple
// product of the view vertices: the same sign where they are in front, and right for the near
// clipped polygons too
// NOTE: [A] psx-pc: the sign turned in a mirror image view (poly_mirror_view)
static float PsxNormalClip(VERTEX *v0, VERTEX *v1, VERTEX *v2, int clip)
{
	float a[3];
	float b[3];
	float c[3];
	float sign;

	ViewPosition(v0, clip, a);
	ViewPosition(v1, clip, b);
	ViewPosition(v2, clip, c);

	sign = poly_mirror_view ? -1.0f : 1.0f;

	return sign * (a[0] * (b[1] * c[2] - b[2] * c[1])
		- a[1] * (b[0] * c[2] - b[2] * c[0])
		+ a[2] * (b[0] * c[1] - b[1] * c[0]));
}

// [A]
static void SetColor(GrVertex *out, float r, float g, float b)
{
	out->r = r;
	out->g = g;
	out->b = b;
}

// [A] psx-pc: OPENDRIVER_PIXEL_LIGHTS: the lamps light the polygon being drawn per pixel (DrawPsxPoly)
static int poly_pixel_lamps;

// [A]
// psx-pc: OPENDRIVER_PIXEL_LIGHTS: the point in camera space and the mark (PIXEL_LAMP_MARK) of a
// draw vertex the lamps light (poly_pixel_lamps), for the shader; else no mark
static void SetLampVertex(GrVertex *out, float x, float y, float z)
{
	if (poly_pixel_lamps)
	{
		out->tmuvtx[1].sow = x;
		out->tmuvtx[1].tow = y;
		out->z = z;
		out->tmuvtx[1].oow = PIXEL_LAMP_MARK;
	}
	else
	{
		out->tmuvtx[1].oow = 0.0f;
	}
}

// [A]
// The screen position of a vertex projected for Glide (no z).
static void SetGlidePosition(GrVertex *out, VERTEX *cv)
{
	out->x = cv->vx;
	out->y = cv->vy;
	out->oow = cv->oow;
}

// [A]
static void SetTexCoord(GrVertex *out, float s, float t)
{
	out->tmuvtx[0].sow = s * out->oow;
	out->tmuvtx[0].tow = t * out->oow;
}

// [A]
// DrawTriangleABC of the Glide draw functions.
static void DrawGlideTriangleABC(void)
{
	if (do_clipping)
		guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);
	else
		grDrawTriangle(&VertexA, &VertexB, &VertexC);
}

// [A]
// Projects the clipped polygon (clip_poly_info) to the screen and tests it off screen.
// Returns the number of points to draw: 3 to 5, 0 for none.
// NOTE: [A] psx-pc: Glide only; 5 points are always tested off screen (the PC left that to
// do_clipping for some types). More than 5 points (a twisted PSX quad, see MAX_CLIP_POINTS) are
// not drawn.
static int ProjectClipPoly(VERTEX *scr, int flags)
{
	VERTEX *v[5];
	int i;

	if (num_clip_poly_points < 3 || num_clip_poly_points > 5)
		return 0;

	if (num_clip_poly_points == 5 && (flags & CLIP_QUAD) == 0)
		return 0;

	for (i = 0; i < num_clip_poly_points; i++)
	{
		ProjectClipPoint(&scr[i], i);
		v[i] = &scr[i];
	}

	if (PolyOffScreen(v, num_clip_poly_points))
		return 0;

	return num_clip_poly_points;
}

// [A]
// NOTE: [A] psx-pc: the vertex alpha of TRANS_HALF (0.5)
static void SetAlpha(GrVertex *out, int trans)
{
	out->a = trans == TRANS_HALF ? 128.0f : 0.0f;
}

// [A]
static void SetClipColor(GrVertex *out, int i)
{
	out->r = clip_poly_info[i].r;
	out->g = clip_poly_info[i].g;
	out->b = clip_poly_info[i].b;
}

// [A]
// A draw vertex from point i of the clipped polygon: position and, per flags, colour and
// texture coordinates.
static void SetClipVertex(GrVertex *out, VERTEX *scr, int i, int flags)
{
	out->x = scr[i].vx;
	out->y = scr[i].vy;
	out->oow = scr[i].oow;

	if (flags & CLIP_RGB)
		SetClipColor(out, i);

	if (flags & CLIP_UV)
	{
		out->tmuvtx[0].sow = clip_poly_info[i].u * scr[i].oow;
		out->tmuvtx[0].tow = clip_poly_info[i].v * scr[i].oow;
	}

	/* [A] psx-pc: OPENDRIVER_PIXEL_LIGHTS */
	SetLampVertex(out, clip_poly_info[i].point.vx, clip_poly_info[i].point.vy, clip_poly_info[i].point.vz);
}

// [A]
// Draws the clipped polygon as triangles of its points: 0 1 2 (3 points); 0 2 1, 0 2 3 (4);
// 0 2 1, 0 2 3, 0 4 3 (5).
// NOTE: [A] psx-pc: Glide only; the colours of the points always from clip_poly_info (the PC
// G3 / GT3 colour slip, CLIP_RGB_BUG, is left out)
static void DrawClipFan(VERTEX *scr, int count, int flags)
{
	SetClipVertex(&VertexA, scr, 0, flags);

	if (count == 3)
	{
		SetClipVertex(&VertexB, scr, 1, flags);
		SetClipVertex(&VertexC, scr, 2, flags);
		guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);
		return;
	}

	SetClipVertex(&VertexB, scr, 2, flags);
	SetClipVertex(&VertexC, scr, 1, flags);
	guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	SetClipVertex(&VertexC, scr, 3, flags);
	guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	if (count == 5)
	{
		SetClipVertex(&VertexB, scr, 4, flags);
		guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);
	}
}

// [A]
// NOTE: [A] psx-pc: vertex i of the PSX polygon into a Glide vertex (DrawPOLY* of the PC)
static void SetPsxGlideVertex(GrVertex *out, PSX_POLY *p, int i, int trans)
{
	float view[3];

	SetGlidePosition(out, p->v[i]);

	/* [A] psx-pc: OPENDRIVER_PIXEL_LIGHTS */
	ViewPosition(p->v[i], 0, view);
	SetLampVertex(out, view[0], view[1], view[2]);

	SetColor(out, p->r[i], p->g[i], p->b[i]);
	SetAlpha(out, trans);

	if (p->textured)
		SetTexCoord(out, p->s[i], p->t[i]);
}

// [A]
// The colour r, g, b at a vertex plus the light of the lamps reaching the model
// (CalcVisibleLamps), each component up to 255. tx, ty, vz: the vertex in camera space.
// NOTE: [A] psx-pc: the PC function on the PSX_POLY colours of vertex i (view: its view position)
// NOTE: [A] psx-pc: the world of LA has the night in its textures and full vertex colours
// (lamps_on_night_textures), so there the light is larger by NIGHT_TEXTURE_SCALE (of an untextured polygon
// by its colour too) and goes up to 255 * it (gl_SetBrightColours)
// NOTE: [A] with OPENDRIVER_SMOOTH_LAMPS a lamp falls off as the inverse square of the distance,
// (1 - x^2)^2 / (1 + LAMP_INV_SQUARE * x) with x = d^2 / r^2 and r the range made larger in
// AddLamp, instead of the original 1 - d^2 / r^2 (as game6.4g polydraw.c)
// NOTE: the scale is chosen by eye: the road and path textures of the PC LA are about 3.5 times brighter than the
// PSX ones, many others are as bright
#define NIGHT_TEXTURE_SCALE	2.5f	/* up to GL_BRIGHT_SCALE */

static void AddLampLight(PSX_POLY *p, int i, float *view)
{
	GAMELAMP *lamp;
	float dx;
	float dy;
	float dz;
	float dist;
	float scale;
	float r;
	float g;
	float b;
	float kr;
	float kg;
	float kb;
	float limit;
	int k;

	r = p->r[i];
	g = p->g[i];
	b = p->b[i];

	kr = kg = kb = 1.0f;
	limit = 255.0f;

	if (lamps_on_night_textures)
	{
		kr = p->textured ? NIGHT_TEXTURE_SCALE : r * NIGHT_TEXTURE_SCALE / 255.0f;
		kg = p->textured ? NIGHT_TEXTURE_SCALE : g * NIGHT_TEXTURE_SCALE / 255.0f;
		kb = p->textured ? NIGHT_TEXTURE_SCALE : b * NIGHT_TEXTURE_SCALE / 255.0f;
		limit = 255.0f * NIGHT_TEXTURE_SCALE;
	}

	for (k = 0; k < num_potential_lamps; k++)
	{
		lamp = &lamps[potential_lamps[k]];

		dx = lamp->position.vx - view[0];
		dy = lamp->position.vy - view[1];
		dz = lamp->position.vz - view[2];

		dist = dx * dx + dy * dy + dz * dz;

		if (dist < lamp->sqradius)
		{
#ifdef OPENDRIVER_SMOOTH_LAMPS
			dist *= lamp->scale;
			scale = 1.0f - dist * dist;
			scale = scale * scale / (1.0f + (float)LAMP_INV_SQUARE * dist);
#else
			scale = (lamp->sqradius - dist) * lamp->scale;
#endif

			r += scale * lamp->color.vx * kr;

			if (r > limit)
				r = limit;

			g += scale * lamp->color.vy * kg;

			if (g > limit)
				g = limit;

			b += scale * lamp->color.vz * kb;

			if (b > limit)
				b = limit;
		}
	}

	p->r[i] = r;
	p->g[i] = g;
	p->b[i] = b;
}

// [A]
// NOTE: psx-pc: whether the texture of a quad is not a parallelogram on it: its two triangles then show a
// fold along the diagonal (the tree of Miami: 114 texels at the top, 94 at the bottom of a rectangle)
static int PsxUVFolds(PSX_POLY *p)
{
	float ds;
	float dt;

	ds = p->s[0] - p->s[1] + p->s[2] - p->s[3];
	dt = p->t[0] - p->t[1] + p->t[2] - p->t[3];

	return ds > 1.0f || ds < -1.0f || dt > 1.0f || dt < -1.0f;
}

static void DrawPsxPoly(PSX_POLY *p, int clip);

// [A]
// NOTE: psx-pc: a quad drawn as SMOOTH_QUAD x SMOOTH_QUAD ones in 3D, the texture coordinates
// interpolated between its 4 corners, so that there is no fold
#define SMOOTH_QUAD		8

static void DrawSmoothPsxQuad(PSX_POLY *p, int clip)
{
	static const int cx[4] = { 0, 1, 1, 0 };
	static const int cy[4] = { 0, 0, 1, 1 };
	VERTEX grid[(SMOOTH_QUAD + 1) * (SMOOTH_QUAD + 1)];
	float uv[(SMOOTH_QUAD + 1) * (SMOOTH_QUAD + 1)][2];
	float corner[4][3];
	float view[3];
	float k[4];
	float a;
	float b;
	float scale;
	PSX_POLY q;
	VERTEX *v;
	int x;
	int y;
	int i;
	int j;
	int n;

	for (i = 0; i < 4; i++)
		ViewPosition(p->v[i], clip, corner[i]);

	for (y = 0; y <= SMOOTH_QUAD; y++)
	{
		for (x = 0; x <= SMOOTH_QUAD; x++)
		{
			a = (float)x / SMOOTH_QUAD;
			b = (float)y / SMOOTH_QUAD;

			k[0] = (1.0f - a) * (1.0f - b);
			k[1] = a * (1.0f - b);
			k[2] = a * b;
			k[3] = (1.0f - a) * b;

			n = y * (SMOOTH_QUAD + 1) + x;
			v = &grid[n];

			for (j = 0; j < 3; j++)
				view[j] = k[0] * corner[0][j] + k[1] * corner[1][j] + k[2] * corner[2][j] + k[3] * corner[3][j];

			uv[n][0] = k[0] * p->s[0] + k[1] * p->s[1] + k[2] * p->s[2] + k[3] * p->s[3];
			uv[n][1] = k[0] * p->t[0] + k[1] * p->t[1] + k[2] * p->t[2] + k[3] * p->t[3];

			// as VertexRotate / VertexRotatePers leave a vertex
			v->vz = view[2];

			if (clip)
			{
				v->vx = view[0];
				v->vy = view[1];
			}
			else
			{
				v->tx = view[0];
				v->ty = view[1];
				v->oow = GetOOZ(view[2]);

				scale = v->oow * DIST;
				v->vx = view[0] * scale + screen_xmid - VERTEX_SNAPPER;
				v->vy = view[1] * scale + screen_ymid - VERTEX_SNAPPER;
			}
		}
	}

	for (y = 0; y < SMOOTH_QUAD; y++)
	{
		for (x = 0; x < SMOOTH_QUAD; x++)
		{
			q = *p;		// the colours are the same at the 4 corners (the lamps are added to each small quad)

			for (i = 0; i < 4; i++)
			{
				n = (y + cy[i]) * (SMOOTH_QUAD + 1) + x + cx[i];
				q.v[i] = &grid[n];
				q.s[i] = uv[n][0];
				q.t[i] = uv[n][1];
			}

			DrawPsxPoly(&q, clip);
		}
	}
}

// [A]
// NOTE: [A] psx-pc: draws a PSX polygon as the PC Glide draw functions do (DrawPOLYFT4,
// DrawClippedPOLYGT4, DrawFarClippedPOLYGT4, ...): clip 0 the projected vertices, off screen
// test when do_clipping, triangles v0 v1 v2 or v1 v3 v2 + v1 v3 v0; clip 1 / 2 the rotated
// vertices clipped against the near / far plane with their colours and uvs, projected and drawn
// as a fan. The state: the colour combine, SetPsxTexture, SetTransparency, the decal depth bias.
// The lamps reaching the model (num_potential_lamps) add their light to the vertex colours first,
// as the PC lit draw functions do (AddLampLight).
// NOTE: [A] psx-pc: a quad is split along its points 1 - 3, as the PSX does (its prim order 0 1 3 2) and as
// DrawClipFan splits an uncut one; the PC split along 0 - 2 moved the fold when the clipping began. The
// folded quads of the trees are drawn by DrawSmoothPsxQuad (poly_smooth_quads).
// NOTE: [A] with OPENDRIVER_PIXEL_LIGHTS the lamps light an opaque polygon per pixel: its draw
// vertices are marked (SetLampVertex) and the OpenGL device adds the lamps (glide_gl.c); the
// semi-transparent ones keep the light per vertex (TRANS_QUARTER scales the colours after it).
static void DrawPsxPoly(PSX_POLY *p, int clip)
{
	VERTEX scr[5];
	float view[3];
	int count;
	int trans;
	int flags;
	int i;
	int j;

	if (poly_smooth_quads && p->n == 4 && p->textured && PsxUVFolds(p))
	{
		poly_smooth_quads = 0;
		DrawSmoothPsxQuad(p, clip);
		poly_smooth_quads = 1;
		return;
	}

#ifdef OPENDRIVER_PIXEL_LIGHTS
	poly_pixel_lamps = num_potential_lamps != 0 && p->trans == 0;
#else
	poly_pixel_lamps = 0;
#endif

	if (num_potential_lamps && !poly_pixel_lamps)
	{
		for (i = 0; i < p->n; i++)
		{
			ViewPosition(p->v[i], clip, view);
			AddLampLight(p, i, view);
		}
	}

	if (clip == 0)
	{
		if (do_clipping && PolyOffScreen(p->v, p->n))
			return;

		count = p->n;
	}
	else
	{
		num_clip_poly_points = 0;
		clip_ptr = clip_poly_info;

		for (i = 0; i < p->n; i++)
		{
			j = i + 1 == p->n ? 0 : i + 1;

			if (clip == 1)
				ClipTestScaleRGBUV(p->v[i], p->v[j], p->r[i], p->g[i], p->b[i], p->s[i], p->t[i], p->r[j], p->g[j], p->b[j], p->s[j], p->t[j]);
			else
				FarClipTestScaleRGBUV(p->v[i], p->v[j], p->r[i], p->g[i], p->b[i], p->s[i], p->t[i], p->r[j], p->g[j], p->b[j], p->s[j], p->t[j]);
		}

		count = ProjectClipPoly(scr, (p->n == 4 ? CLIP_QUAD : 0) | CLIP_GLIDE);

		if (count == 0)
			return;
	}

	if (p->textured)
	{
		SetTexturedColorCombine();
		SetPsxTexture(p->tpage, p->clut);
	}
	else
	{
		SetFlatColorCombine();
	}

	SetTransparency(p->trans);
	trans = last_trans_on;

	if (trans == TRANS_QUARTER)
	{
		for (i = 0; i < p->n; i++)
		{
			p->r[i] *= 0.25f;
			p->g[i] *= 0.25f;
			p->b[i] *= 0.25f;
		}

		for (i = 0; i < count && clip; i++)
		{
			clip_poly_info[i].r *= 0.25f;
			clip_poly_info[i].g *= 0.25f;
			clip_poly_info[i].b *= 0.25f;
		}
	}

	if (p->decal)
		grDepthBiasLevel(DECAL_DEPTH_BIAS);

	if (clip == 0)
	{
		if (p->n == 3)
		{
			SetPsxGlideVertex(&VertexA, p, 0, trans);
			SetPsxGlideVertex(&VertexB, p, 1, trans);
			SetPsxGlideVertex(&VertexC, p, 2, trans);
			DrawGlideTriangleABC();
		}
		else
		{
			SetPsxGlideVertex(&VertexA, p, 1, trans);
			SetPsxGlideVertex(&VertexB, p, 3, trans);
			SetPsxGlideVertex(&VertexC, p, 2, trans);
			DrawGlideTriangleABC();

			SetPsxGlideVertex(&VertexC, p, 0, trans);
			DrawGlideTriangleABC();
		}
	}
	else
	{
		flags = CLIP_RGB | CLIP_GLIDE;

		if (p->textured)
			flags |= CLIP_UV;

		SetAlpha(&VertexA, trans);
		SetAlpha(&VertexB, trans);
		SetAlpha(&VertexC, trans);

		DrawClipFan(scr, count, flags);
	}

	if (p->decal)
		grDepthBiasLevel(0);
}

// [0x42ec56] [D]
// ClipTestScale with a colour and texture coordinates per end: clips the polygon edge
// from -> to against the near plane (z = NEAR_CLIP_Z), adds the edge's intersection and / or its
// end to clip_poly_info.
void ClipTestScaleRGBUV(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float r1, float g1, float b1, float u1, float v1)
{
	float dx;
	float dy;
	float dz;
	float t;

	if (from->vz < NEAR_CLIP_Z && to->vz < NEAR_CLIP_Z)
		return;

	if (from->vz >= NEAR_CLIP_Z && to->vz >= NEAR_CLIP_Z)
	{
		clip_ptr->r = r1;
		clip_ptr->g = g1;
		clip_ptr->b = b1;
		clip_ptr->u = u1;
		clip_ptr->v = v1;
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points++;
		clip_ptr++;
	}
	else if (from->vz >= NEAR_CLIP_Z)
	{
		dx = from->vx - to->vx;
		dy = from->vy - to->vy;
		dz = from->vz - to->vz;

		t = (from->vz - NEAR_CLIP_Z) / dz;

		clip_ptr->r = r0 - (r0 - r1) * t;
		clip_ptr->g = g0 - (g0 - g1) * t;
		clip_ptr->b = b0 - (b0 - b1) * t;
		clip_ptr->u = u0 - (u0 - u1) * t;
		clip_ptr->v = v0 - (v0 - v1) * t;
		clip_ptr->point.vx = from->vx - dx * t;
		clip_ptr->point.vy = from->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;

		num_clip_poly_points++;
		clip_ptr++;
	}
	else
	{
		dx = to->vx - from->vx;
		dy = to->vy - from->vy;
		dz = to->vz - from->vz;

		t = (to->vz - NEAR_CLIP_Z) / dz;

		clip_ptr->r = r1 - (r1 - r0) * t;
		clip_ptr->g = g1 - (g1 - g0) * t;
		clip_ptr->b = b1 - (b1 - b0) * t;
		clip_ptr->u = u1 - (u1 - u0) * t;
		clip_ptr->v = v1 - (v1 - v0) * t;
		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;
		clip_ptr++;

		clip_ptr->r = r1;
		clip_ptr->g = g1;
		clip_ptr->b = b1;
		clip_ptr->u = u1;
		clip_ptr->v = v1;
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points += 2;
		clip_ptr++;
	}
}

// [0x42f967] [D]
// FarClipTestScale with a colour and texture coordinates per end (the far plane z = far_clip).
void FarClipTestScaleRGBUV(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float r1, float g1, float b1, float u1, float v1)
{
	float dx;
	float dy;
	float dz;
	float t;

	if (from->vz > far_clip && to->vz > far_clip)
		return;

	if (from->vz <= far_clip && to->vz <= far_clip)
	{
		clip_ptr->r = r1;
		clip_ptr->g = g1;
		clip_ptr->b = b1;
		clip_ptr->u = u1;
		clip_ptr->v = v1;
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points++;
		clip_ptr++;
	}
	else if (from->vz <= far_clip)
	{
		dx = from->vx - to->vx;
		dy = from->vy - to->vy;
		dz = from->vz - to->vz;

		t = (from->vz - far_clip) / dz;

		clip_ptr->r = r0 - (r0 - r1) * t;
		clip_ptr->g = g0 - (g0 - g1) * t;
		clip_ptr->b = b0 - (b0 - b1) * t;
		clip_ptr->u = u0 - (u0 - u1) * t;
		clip_ptr->v = v0 - (v0 - v1) * t;
		clip_ptr->point.vx = from->vx - dx * t;
		clip_ptr->point.vy = from->vy - dy * t;
		clip_ptr->point.vz = far_clip;

		num_clip_poly_points++;
		clip_ptr++;
	}
	else
	{
		dx = to->vx - from->vx;
		dy = to->vy - from->vy;
		dz = to->vz - from->vz;

		t = (to->vz - far_clip) / dz;

		clip_ptr->r = r1 - (r1 - r0) * t;
		clip_ptr->g = g1 - (g1 - g0) * t;
		clip_ptr->b = b1 - (b1 - b0) * t;
		clip_ptr->u = u1 - (u1 - u0) * t;
		clip_ptr->v = v1 - (v1 - v0) * t;
		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = far_clip;
		clip_ptr++;

		clip_ptr->r = r1;
		clip_ptr->g = g1;
		clip_ptr->b = b1;
		clip_ptr->u = u1;
		clip_ptr->v = v1;
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points += 2;
		clip_ptr++;
	}
}

//------------------------------------------------------------------------------------------
// [A] psx-pc: the generic models (cars, smashables, events, ...): the PSX polygon types of the
// draw.c handlers DrawPOLY*_1 / _2 (PolygonDrawFunction 0x89FFC), sizes PolySizes (draw.c)

// [A]
// NOTE: [A] psx-pc: the generic polygon at poly in the layout of its type (type & 0x1F) into p,
// the vertices through GetVertex; 0 when not drawn (back facing, as the PSX NormalClip <= 0).
// The layouts (the handlers of draw.c):
// - F3 (0, 8, 16) vertex bytes 1-3, black; F4 (1, 9, 17) bytes 4-7, black; type 16 (F3_2)
//   semi-transparent ABR 1 when transparent (cars.h) is set;
// - G3 (2) bytes 1-3, colour words 1-3; G4 (3) bytes 4-7, colour words 2-5 (prim order 4 5 7 6);
// - G3_2 (18) bytes 1-3, one colour bytes 8-10; G4_2 (19) bytes 4-7, one colour bytes 12-14;
// - FT3 (4, 10, 20) / GT3 (6) bytes 4-6, uv at 8 10 12; FT4 (5, 11, 21) / GT4 (7) bytes 4-7, uv at
//   8 10 12 14 (prim order 4 5 7 6, uv 8 10 14 12); GT3_2 (22) uv at 12 14 16; GT4_2 (23) uv at
//   12 14 16 18; the texture set byte 1 (texture_pages), the texture id u16 at 2
//   (texture_cluts), the colour combointensity.
// The quads are read in perimeter order (vertex bytes 4 5 6 7).
// NOTE: [A] psx-pc (package A): the type is a parameter (ReadModelPoly: the polygon's own); the
// low detail cars read some types in the layout of another (DrawCarLowPolys).
static int ReadModelPolyType(unsigned char *poly, int type, PSX_POLY *p, int clip)
{
	void (*rotate)(VERTEX *);
	unsigned int *w;
	int vbyte;
	int uvat;
	int i;

	rotate = RotateFunction(clip);
	w = (unsigned int *)poly;

	p->textured = 0;
	p->trans = 0;
	p->decal = 0;
	p->tpage = 0;
	p->clut = 0;

	switch (type)
	{
		case 0: case 8: case 16: case 2: case 18:
			p->n = 3;
			vbyte = 1;
			break;
		case 1: case 9: case 17: case 3: case 19:
			p->n = 4;
			vbyte = 4;
			break;
		case 4: case 10: case 20: case 6: case 22:
			p->n = 3;
			vbyte = 4;
			p->textured = 1;
			break;
		case 5: case 11: case 21: case 7: case 23:
			p->n = 4;
			vbyte = 4;
			p->textured = 1;
			break;
		default:
			return 0;
	}

	for (i = 0; i < p->n; i++)
		p->v[i] = GetVertex(poly[vbyte + i], rotate);

	if (PsxNormalClip(p->v[0], p->v[1], p->v[2], clip) <= 0.0f)
		return 0;

	if (p->textured)
	{
		uvat = (type == 22 || type == 23) ? 12 : 8;

		for (i = 0; i < p->n; i++)
		{
			SetPsxUV(p, i, *(unsigned short *)(poly + uvat + i * 2));
			SetPsxColour(p, i, combointensity & 0xFFFFFF, 1.0f);
		}

		p->tpage = texture_pages[poly[1]];
		p->clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)];
		return 1;
	}

	for (i = 0; i < p->n; i++)
	{
		switch (type)
		{
			case 2:
				SetPsxColour(p, i, w[1 + i], 1.0f);
				break;
			case 3:
				// the colour words 2-5 are in the prim order 4 5 7 6
				SetPsxColour(p, i, w[2 + (i < 2 ? i : 5 - i)], 1.0f);
				break;
			case 18:
				SetPsxColour(p, i, PSX_RGB(poly[8], poly[9], poly[10]), 1.0f);
				break;
			case 19:
				SetPsxColour(p, i, PSX_RGB(poly[12], poly[13], poly[14]), 1.0f);
				break;
			default:
				SetPsxColour(p, i, 0, 1.0f);
				break;
		}
	}

	// the off screen FT3 of DrawPOLYF3_2 sets tpage 0x20: ABR 1
	if (type == 16 && transparent != 0)
		p->trans = PsxTransparency(2, 0x20);

	return 1;
}

// [A]
// NOTE: [A] psx-pc: the generic polygon at poly in the layout of its own type (ReadModelPolyType)
static int ReadModelPoly(unsigned char *poly, PSX_POLY *p, int clip)
{
	return ReadModelPolyType(poly, poly[0] & 0x1F, p, clip);
}

// [A]
// NOTE: [A] psx-pc: the generic polygon at polyblock (steps past it, PolySizes of draw.c) drawn
// in the clip mode; trans: the caller's transparency (0: the polygon's own)
static void DrawModelPoly(int trans, int clip)
{
	unsigned char *poly;
	PSX_POLY p;

	poly = (unsigned char *)polyblock;
	polyblock += PolySizes[poly[0] & 0x1F];

	if (ReadModelPoly(poly, &p, clip) == 0)
		return;

	if (trans)
		p.trans = trans;

	DrawPsxPoly(&p, clip);
}

// [A]
// NOTE: [A] psx-pc: a motel model (flat.c DrawMotelModel): its polygons by the type & 3 (the
// motel_polyfuncs): 2 FT3, 3 FT4 in the layouts of the generic FT3 / FT4 (texture set byte 1,
// texture id u16 at 2, vertex bytes 4-7, uv at 8), 0 and 1 nothing; stepped past by PolySizes of
// the type & 0x1F. Back facing ones skipped (nclip, as TransformMotelTri), the colour 0x808080.
// The PSX subdivided them (AddMotelTri / AddMotelQuad) for its affine texturing and pushed the
// barrier models to the back of the OT (4221) and the indoor ones by 90 / 40: the PC drawing
// is perspective correct and Z buffered.
void DrawMotelModelPolys(MODEL *model, int clip)
{
	unsigned char *poly;
	PSX_POLY p;
	int type;
	int i;

	polyblock = model->poly_block;

	for (i = 0; i < model->num_polys; i++)
	{
		poly = (unsigned char *)polyblock;
		polyblock += PolySizes[poly[0] & 0x1F];

		type = poly[0] & 3;

		if (type < 2)
			continue;

		if (ReadModelPolyType(poly, type == 2 ? 4 : 5, &p, clip) == 0)
			continue;

		for (type = 0; type < p.n; type++)
			SetPsxColour(&p, type, 0x808080, 1.0f);

		DrawPsxPoly(&p, clip);
	}
}

// [A]
// NOTE: [A] psx-pc: the generic polygon draw functions of the three tables (the PC DrawPOLY*,
// DrawClippedPOLY*, DrawFarClippedPOLY* families read the converted layouts)
void DrawPsxModelPoly(int trans)
{
	DrawModelPoly(trans, 0);
}

// [A]
void DrawClippedPsxModelPoly(int trans)
{
	DrawModelPoly(trans, 1);
}

// [A]
void DrawFarClippedPsxModelPoly(int trans)
{
	DrawModelPoly(trans, 2);
}

// NOTE: [A] psx-pc: the tables of the PC (0x55299c ...) by the PSX type byte (& 0x1F, as
// PlotMDL_less_than_128): the types the draw.c table 0x89FFC has a handler for; NULL elsewhere
#define PSX_DRAW(f)		f, f, f, f, f, f, f, f
void (*PolygonDrawFunction_Glide[56])(int) =
{
	PSX_DRAW(DrawPsxModelPoly),
	DrawPsxModelPoly, DrawPsxModelPoly, DrawPsxModelPoly, DrawPsxModelPoly, NULL, NULL, NULL, NULL,
	PSX_DRAW(DrawPsxModelPoly),
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	PSX_DRAW(DrawPsxModelPoly),
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	PSX_DRAW(DrawPsxModelPoly),
};

void (*ClipNearPolygonDrawFunction_Glide[56])(int) =
{
	PSX_DRAW(DrawClippedPsxModelPoly),
	DrawClippedPsxModelPoly, DrawClippedPsxModelPoly, DrawClippedPsxModelPoly, DrawClippedPsxModelPoly, NULL, NULL, NULL, NULL,
	PSX_DRAW(DrawClippedPsxModelPoly),
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	PSX_DRAW(DrawClippedPsxModelPoly),
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	PSX_DRAW(DrawClippedPsxModelPoly),
};

void (*ClipFarPolygonDrawFunction_Glide[56])(int) =
{
	PSX_DRAW(DrawFarClippedPsxModelPoly),
	DrawFarClippedPsxModelPoly, DrawFarClippedPsxModelPoly, DrawFarClippedPsxModelPoly, DrawFarClippedPsxModelPoly, NULL, NULL, NULL, NULL,
	PSX_DRAW(DrawFarClippedPsxModelPoly),
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	PSX_DRAW(DrawFarClippedPsxModelPoly),
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	PSX_DRAW(DrawFarClippedPsxModelPoly),
};
#undef PSX_DRAW

//------------------------------------------------------------------------------------------
// [A] psx-pc: the buildings (draw.c DrawTile, TilePolyF3 / F4 / FT3 / FT4)

// [A]
// NOTE: [A] psx-pc: the tpage and CLUT of a building / tile / sprite polygon word: bits 8-15 the
// texture set, 16-22 the texture of the set (Tile_GetPolyTPage, Tiles_GetTPageClut, SPR_TPAGE)
static void PsxPolyTexture(PSX_POLY *p, unsigned int w0)
{
	int page;

	page = (w0 >> 8) & 0xFF;

	p->textured = 1;
	p->tpage = texture_pages[page];
	p->clut = texture_cluts[0][page * 32 + ((w0 >> 16) & 0x7F)];
}

// [A]
// NOTE: [A] psx-pc: a building polygon at polyblock (a DrawTile poly; steps past it) drawn in the
// clip mode with the light poly_light_intensity (object.c, the plane group's). Word 0 bits 0-2 the
// type:
// - 0 F3 (2 words): vertex indices word 0 bits 8, 16, 24 (& 0x7F); word 1 colour and GPU code;
// - 1 F4 (3 words): word 1 the vertex indices (& 0x7F, prim order 0 1 3 2); word 2 colour, code;
// - 2, 6 FT3 (4 words): word 0 the texture; word 1 vertex indices 0-2; word 2 uv0 uv1, word 3 uv2;
// - 3, 7 FT4 (4 words): word 1 vertex indices 0-3 (prim order 0 1 3 2); word 2 uv0 uv1, word 3 uv3
//   uv2 (in prim order uv0 uv1 then uv3 low uv2 high: perimeter uv2 = word 3 low);
// - 4, 5 nothing (Tile_NullPoly: not stepped past, as the original).
// The textured ones take the group's light (the PSX: the plane colour planeColours), code 0x24 /
// 0x2C: opaque. The untextured ones keep their own colour (not lit, as the PSX); their
// semi-transparency takes the ABR of the last textured building polygon (the GPU draw mode).
void DrawBuildingPoly(int clip)
{
	void (*rotate)(VERTEX *);
	unsigned int *w;
	unsigned int colour;
	PSX_POLY p;
	int i;

	rotate = RotateFunction(clip);
	w = (unsigned int *)polyblock;

	p.trans = 0;
	p.decal = 0;
	p.textured = 0;

	switch (w[0] & 7)
	{
		case 0:
			polyblock += 2 * 4;
			p.n = 3;
			p.v[0] = GetVertex((w[0] >> 8) & 0x7F, rotate);
			p.v[1] = GetVertex((w[0] >> 16) & 0x7F, rotate);
			p.v[2] = GetVertex((w[0] >> 24) & 0x7F, rotate);
			colour = w[1];
			break;
		case 1:
			polyblock += 3 * 4;
			p.n = 4;

			for (i = 0; i < 4; i++)
				p.v[i] = GetVertex((w[1] >> (i * 8)) & 0x7F, rotate);

			colour = w[2];
			break;
		case 2:
		case 6:
			polyblock += 4 * 4;
			p.n = 3;

			for (i = 0; i < 3; i++)
				p.v[i] = GetVertex((w[1] >> (i * 8)) & 0xFF, rotate);

			PsxPolyTexture(&p, w[0]);
			SetPsxUV(&p, 0, w[2]);
			SetPsxUV(&p, 1, w[2] >> 16);
			SetPsxUV(&p, 2, w[3]);
			break;
		case 3:
		case 7:
			polyblock += 4 * 4;
			p.n = 4;

			for (i = 0; i < 4; i++)
				p.v[i] = GetVertex((w[1] >> (i * 8)) & 0xFF, rotate);

			PsxPolyTexture(&p, w[0]);
			SetPsxUV(&p, 0, w[2]);
			SetPsxUV(&p, 1, w[2] >> 16);
			SetPsxUV(&p, 2, w[3]);
			SetPsxUV(&p, 3, w[3] >> 16);
			break;
		default:
			return;
	}

	if (p.textured)
	{
		last_psx_tpage = p.tpage;

		for (i = 0; i < p.n; i++)
			SetPsxColour(&p, i, 0x808080, poly_light_intensity);
	}
	else
	{
		for (i = 0; i < p.n; i++)
			SetPsxColour(&p, i, colour & 0xFFFFFF, 1.0f);

		p.trans = PsxTransparency(colour >> 24, last_psx_tpage);
	}

	DrawPsxPoly(&p, clip);
}

//------------------------------------------------------------------------------------------
// [A] psx-pc: the road and ground tiles (tile.c DrawTILES, Tile1x1, TilesPolyMode0-4,
// Tiles_DrawFlatModelFT4, PlotBuildingModel)

// [A]
// NOTE: [A] psx-pc: the tile colours of DrawTILES (scratchpad.plot.colours 0-2): 0 the textured
// polygons (0x808080 by day, NightAmbient at night or in the rain), 1 and 2 the untextured ones
// (LowDetailColour, LowDetailColour2, darkened at night as the PSX). The PSX colours are kept
// (not the PC light): the PSX ground has no plane normals.
static unsigned int TileColour(int index)
{
	unsigned int na;
	int c;

	if (index == 0)
	{
		if (gRainCount != 0 || gNight != 0)
		{
			na = NightAmbient;
			return (na << 16) | (na << 8) | na;
		}

		return 0x808080;
	}

	c = index == 1 ? LowDetailColour : LowDetailColour2;

	if (gRainCount != 0 || gNight != 0)
	{
		na = NightAmbient;
		return ((((na * ((c >> 16) & 0xFF)) >> 7) & 0xFF) << 16)
			| ((2 * na * ((c >> 8) & 0xFF)) & 0xFF00)
			| (((na * (c & 0xFF)) >> 7) & 0xFF);
	}

	return c & 0xFFFFFF;
}

// [A]
// NOTE: [A] psx-pc: a tile polygon at polyblock drawn by its 3-bit mode (steps past it): near 0
// the Tile1x1 polys (5 words, mode 2: 3), near 1 the PlotBuildingModel polys
// (PolySizes of the type byte). Word 0 the texture (mode 2: byte 1 bit 0 the colour 1 or 2),
// word 1 the vertex indices (prim order 0 3 1 2 for the FT4s: perimeter 0 1 2 3), word 2 uv0
// uv1, word 3 uv2 uv3 (perimeter order):
// - 0 FT4, the ground;
// - 1, 3 FT4 drawn over the ground (tiles_ot[2]: a decal);
// - 2 F4 in colour 1 / 2, a decal;
// - 4 FT4 back-face culled (NormalClip of vertices 0 1 2 >= 0; PlotBuildingModel tests the 4x1
//   mesh points 0 1 2, here the same corners).
// The 3x3 grids (mode 5, TileNxN) are not drawn: see object.c DrawTileModel.
void DrawTilePoly(int mode, int near_tile, int clip)
{
	void (*rotate)(VERTEX *);
	unsigned char *poly;
	unsigned int *w;
	PSX_POLY p;
	int i;

	rotate = RotateFunction(clip);
	poly = (unsigned char *)polyblock;
	w = (unsigned int *)poly;

	if (near_tile)
		polyblock += PolySizes[poly[0]];
	else if (mode == 2)
		polyblock += 3 * 4;
	else
		polyblock += 5 * 4;

	if (mode > 4)
		return;

	p.n = 4;
	p.trans = 0;
	p.decal = mode >= 1 && mode <= 3;
	p.textured = 0;

	for (i = 0; i < 4; i++)
		p.v[i] = GetVertex((w[1] >> (i * 8)) & 0xFF, rotate);

	if (mode == 4 && PsxNormalClip(p.v[0], p.v[1], p.v[2], clip) < 0.0f)
		return;

	if (mode == 2)
	{
		for (i = 0; i < 4; i++)
			SetPsxColour(&p, i, TileColour(1 + (poly[1] & 1)), 1.0f);
	}
	else
	{
		PsxPolyTexture(&p, w[0]);

		SetPsxUV(&p, 0, w[2]);
		SetPsxUV(&p, 1, w[2] >> 16);
		SetPsxUV(&p, 2, w[3]);
		SetPsxUV(&p, 3, w[3] >> 16);

		for (i = 0; i < 4; i++)
			SetPsxColour(&p, i, TileColour(0), 1.0f);
	}

	DrawPsxPoly(&p, clip);
}

// [A]
// NOTE: [A] psx-pc: a flat tile model far: one textured quad of vertices 0-3 (Tiles_DrawFlatModelFT4:
// prim order 0 3 1 2, uv word 2 low / high to vertices 0 / 1, word 3 low / high to 2 / 3)
void DrawTileFlatModelFT4(MODEL *model, int clip)
{
	void (*rotate)(VERTEX *);
	unsigned int *w;
	PSX_POLY p;
	int i;

	rotate = RotateFunction(clip);
	w = (unsigned int *)model->poly_block;

	p.n = 4;
	p.trans = 0;
	p.decal = 0;
	PsxPolyTexture(&p, w[0]);

	for (i = 0; i < 4; i++)
	{
		p.v[i] = GetVertex(i, rotate);
		SetPsxColour(&p, i, TileColour(0), 1.0f);
	}

	SetPsxUV(&p, 0, w[2]);
	SetPsxUV(&p, 1, w[2] >> 16);
	SetPsxUV(&p, 2, w[3]);
	SetPsxUV(&p, 3, w[3] >> 16);

	DrawPsxPoly(&p, clip);
}

//------------------------------------------------------------------------------------------
// [A] psx-pc: the sprites (draw.c Asm_PlotSprite)

// [A]
// NOTE: [A] psx-pc: a sprite (Asm_PlotSprite data) under the camera-facing matrix object.c set:
// a quad of vertices 0-3 (poly words 0 the texture, 2 uv2 uv3, 3 uv1 uv0; prim order 3 2 0 1 with
// uv 3 high, 3 low, 2 low, 2 high), and when the model has 8 vertices (num_vertices & 4 clear)
// first the quad of vertices 4-7 (words 5, 7, 8; prim order 5 4 6 7 with uv 7 high, 7 low, 8 low,
// 8 high). The colour scratchpad colours[0] (TileColour 0), opaque (code 0x2C).
void DrawSpriteModel(MODEL *model, int clip)
{
	void (*rotate)(VERTEX *);
	unsigned int *w;
	PSX_POLY p;
	int i;

	rotate = RotateFunction(clip);
	w = (unsigned int *)model->poly_block;

	p.n = 4;
	p.trans = 0;
	p.decal = 0;

	if ((model->num_vertices & 4) == 0)
	{
		// perimeter 5 4 7 6
		PsxPolyTexture(&p, w[5]);
		p.v[0] = GetVertex(5, rotate);
		p.v[1] = GetVertex(4, rotate);
		p.v[2] = GetVertex(7, rotate);
		p.v[3] = GetVertex(6, rotate);
		SetPsxUV(&p, 0, w[7] >> 16);
		SetPsxUV(&p, 1, w[7]);
		SetPsxUV(&p, 2, w[8] >> 16);
		SetPsxUV(&p, 3, w[8]);

		for (i = 0; i < 4; i++)
			SetPsxColour(&p, i, TileColour(0), 1.0f);

		DrawPsxPoly(&p, clip);
	}

	// perimeter 3 2 1 0
	PsxPolyTexture(&p, w[0]);
	p.v[0] = GetVertex(3, rotate);
	p.v[1] = GetVertex(2, rotate);
	p.v[2] = GetVertex(1, rotate);
	p.v[3] = GetVertex(0, rotate);
	SetPsxUV(&p, 0, w[3] >> 16);
	SetPsxUV(&p, 1, w[3]);
	SetPsxUV(&p, 2, w[2] >> 16);
	SetPsxUV(&p, 3, w[2]);

	for (i = 0; i < 4; i++)
		SetPsxColour(&p, i, TileColour(0), 1.0f);

	DrawPsxPoly(&p, clip);
}

//------------------------------------------------------------------------------------------
// [A] psx-pc (package A): the cars (cars.c plotNewCarModel, plotCarPolyFT3 / FT4), their wheels
// (DrawWheelObject), the low detail cars (draw.c RenderModel with gCarPalette), the car shine
// (the PC SetupCarShine / AddCarShine / DrawCarShine) and the polygons built in view space (the
// pedestrian body parts of motion_c.c DrawCiv)

// [A] psx-pc: the clip mode of the car / wheel polygons (0, 1 near, 2 far; DrawCarModel,
// DrawWheelModel, DrawCarLowModel)
int poly_clip_mode;

// the car shine polygons of the car being drawn (AddCarShine; the PC: car_shines of Glide
// triangles, here the PSX polygons, their vertices the car's conv_points)
#define MAX_CAR_SHINES		667		// carPolyBuffer (cars.c)

static PSX_POLY car_shines[MAX_CAR_SHINES];
static int NumShinyPolys;

// [0x42d820] [D] [A]
// NOTE: [A] psx-pc: the queue holds PSX_POLYs (DrawCarModel calls it for each car)
void SetupCarShine(void)
{
	NumShinyPolys = 0;
}

// [0x42d839] [D] [A]
// Queues a car shine polygon; DrawCarShine draws them after the car.
// NOTE: [A] psx-pc: the PSX shine polygon (plotCarPolyFT3 / FT4 shiny), not three Glide
// vertices; no more than MAX_CAR_SHINES, none with gDrawShinyCars off (the PC gDoShinyCars)
static void AddCarShine(PSX_POLY *p)
{
	if (NumShinyPolys >= MAX_CAR_SHINES || !gDrawShinyCars)
		return;

	car_shines[NumShinyPolys] = *p;
	NumShinyPolys++;
}

// [0x42d8f4] [D] [A]
// Draws the queued car shine.
// NOTE: [A] psx-pc: called by DrawCarModel after each car (the PC: once after all the cars,
// glaunch.c), while conv_points still hold that car's vertices; each polygon with its PSX shine
// texture (ShinyTexturePage, CLUT 0) and transparency (the tpage's ABR 1: additive, the PC's 3)
// through DrawPsxPoly in the car's clip mode
void DrawCarShine(void)
{
	int i;

	for (i = 0; i < NumShinyPolys; i++)
		DrawPsxPoly(&car_shines[i], poly_clip_mode);

	NumShinyPolys = 0;
}

// [A]
// NOTE: [A] psx-pc: a CAR_POLY list of plotNewCarModel (cars.c builds them from the PSX car
// models, buildNewCarFromModel) drawn as the PC DrawPOLYGT3_LIT / DrawPOLYGT4_LIT draw a car
// body polygon under DrawCarModel (gShinyType): the vertices of vlist (the dented ones,
// gTempCarVertDump) through GetVertex; the back-face test of plotCarPolyFT3 / FT4 (gte_nclip of
// the prim vertices 0 1 2, drawn when >= 0) as PsxNormalClip; the words of the PSX code: the
// civilian palette CLUT (palette 1: civ_clut + 8, else + (palette - 2) * 2), the damage uv
// offset (damageLevel[originalindex] added to the uv words), the colour pg->intensity; the
// shine polygon (shiny: the uvs ComputeCarLightingLevels put in scratchpad.model.lighting by
// the point normal indices, the colour shineyTable[originalindex]) queued by AddCarShine; the
// body not drawn for a ghost (pg->ghost). The prim order of the words is v0 v1 v2 (v3), the quad
// perimeter 0 1 3 2. No PC light (the PSX cars are not lit: combointensity).
void DrawCarPolys(int num, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny, int quad)
{
	static const int perimeter[2][4] = { { 0, 1, 2, 2 }, { 0, 1, 3, 2 } };
	void (*rotate)(VERTEX *);
	VERTEX *pv[4];
	PSX_POLY body;
	PSX_POLY shine;
	unsigned int clut_uv0;
	unsigned int tpage_uv1;
	unsigned int uv3_uv2;
	unsigned int uv[4];
	unsigned int nidx;
	unsigned int col;
	unsigned short *palClut;
	unsigned char *normalUVs;
	int clip;
	int ofse;
	int n;
	int i;
	int k;

	clip = poly_clip_mode;
	rotate = RotateFunction(clip);
	input_vertices_ptr = vlist;
	n = quad ? 4 : 3;

	if (palette == 1)
		palClut = pg->pciv_clut + 8;
	else
		palClut = pg->pciv_clut + (palette - 2) * 2;

	normalUVs = scratchpad.model.lighting;

	for (; num > 0; num--, src++)
	{
		for (i = 0; i < n; i++)
			pv[i] = GetVertex(((unsigned int)src->vindices >> (i * 8)) & 0xFF, rotate);

		// gte_nclip of the prim vertices 0 1 2: drawn when Z > -1
		if (PsxNormalClip(pv[0], pv[1], pv[2], clip) < 0.0f)
			continue;

		clut_uv0 = src->clut_uv0;
		tpage_uv1 = src->tpage_uv1;
		uv3_uv2 = src->uv3_uv2;

		if (palette != 0)
			clut_uv0 = palClut[(clut_uv0 >> 16) * 2] << 16 | (clut_uv0 & 0xFFFF);

		ofse = pg->damageLevel[src->originalindex];
		clut_uv0 += ofse;
		tpage_uv1 += ofse;

		if (quad)
			uv3_uv2 += ofse | ofse << 16;
		else
			uv3_uv2 += ofse;

		// the uv of the prim vertices
		uv[0] = clut_uv0;
		uv[1] = tpage_uv1;
		uv[2] = uv3_uv2;
		uv[3] = uv3_uv2 >> 16;

		if (shiny != 0)
		{
			nidx = (unsigned int)src->nindices;
			col = pg->shineyTable[src->originalindex];
			col = col << 16 | col << 8 | col;

			shine.n = n;
			shine.textured = 1;
			shine.tpage = pg->ShineyTPageASL16 >> 16;
			shine.clut = pg->ShineyClutASL16 >> 16;
			shine.trans = PsxTransparency(2, shine.tpage);
			shine.decal = 0;

			for (i = 0; i < n; i++)
			{
				k = perimeter[quad ? 1 : 0][i];
				shine.v[i] = pv[k];
				SetPsxUV(&shine, i, *(unsigned short *)&normalUVs[((nidx >> (k * 8)) & 0xFF) * 2]);
				SetPsxColour(&shine, i, col, 1.0f);
			}

			AddCarShine(&shine);
		}

		if (pg->ghost != 0)
			continue;

		body.n = n;
		body.textured = 1;
		body.tpage = tpage_uv1 >> 16;
		body.clut = clut_uv0 >> 16;
		body.trans = 0;
		body.decal = 0;

		for (i = 0; i < n; i++)
		{
			k = perimeter[quad ? 1 : 0][i];
			body.v[i] = pv[k];
			SetPsxUV(&body, i, uv[k]);
			SetPsxColour(&body, i, pg->intensity & 0xFFFFFF, 1.0f);
		}

		DrawPsxPoly(&body, clip);
	}
}

// [A]
// NOTE: [A] psx-pc: the wheel polygons of cars.c DrawWheelObject (the MangleWheelModels POLYFT4s)
// drawn with the PC draw path: the vertices of input_vertices_ptr (DrawWheelModel: the spun rim
// of the front / back wheel model) through GetVertex, the texture of the first polygon with ABR 1
// (TPAGE_SEMITRANS_ADD), additive when transparent; not culled (the PSX draws every wheel polygon:
// the back facing ones (gte_nclip < 0) and the last two (the hubs) black, the others
// combointensity); left out when the gte_avsz4 depth (the view z sum / 16) is not above 2. The
// perimeter is v0 v1 v2 v3 with uv0 .. uv3 (the PSX prim x0 x1 x2 x3 = v0 v1 v3 v2).
// NOTE: [A] psx-pc: each quad is drawn as the two triangles of the PSX GPU (v0 v1 v3, v1 v2 v3),
// not as a fan from v0: the rim of the San Francisco wheels has uv0 = uv2 (a triangle of the page
// on both halves), which a fan draws as lines of texels (the stripes of the wheels).
// NOTE: [A] psx-pc: the hub is the 4 faces of a diamond after the 2 of the rim (cars.c MangleWheelModels), all black
// as the 2 crossed planes of the PSX hub.
// NOTE: [A] psx-pc: the black polygons (the hubs, the back faces) take no light of the lamps: the PSX has no lamps
// and leaves them black; lit, the still hubs showed the colours of the lamps around (the headlights).
void DrawWheelPolys(MODEL *model, int transparent)
{
	int lamps;
	static const int wheel_tri[2][3] = { { 0, 1, 3 }, { 1, 2, 3 } };
	void (*rotate)(VERTEX *);
	unsigned char *src;
	PSX_POLY p;
	PSX_POLY q;
	int t;
	unsigned int rgb;
	int tpage;
	int clut;
	int clip;
	int sum;
	int z;
	int i;
	int k;

	clip = poly_clip_mode;
	rotate = RotateFunction(clip);
	src = (unsigned char *)model->poly_block;

	tpage = texture_pages[src[1]] | TPAGE_SEMITRANS_ADD;
	clut = texture_cluts[src[1]][*(unsigned short *)(src + 2)];

	lamps = num_potential_lamps;	/* [A] */

	for (i = model->num_polys - 1; i != -1; i--, src += 20)
	{
		for (k = 0; k < 4; k++)
			p.v[k] = GetVertex(src[4 + k], rotate);

		sum = 0;

		for (k = 0; k < 4; k++)
		{
			z = (int)p.v[k]->vz;

			if (z < 0)
				z = 0;
			else if (z > 0xFFFF)
				z = 0xFFFF;

			sum += z;
		}

		// gte_avsz4 (ZSF4 0x100) + gte_stotz
		if (((0x100 * sum) >> 12) <= 2)
			continue;

		if (i < model->num_polys - 2 || PsxNormalClip(p.v[0], p.v[1], p.v[2], clip) < 0.0f)	/* [A] all the hub faces */
			rgb = 0;
		else
			rgb = combointensity & 0xFFFFFF;

		p.n = 3;
		p.textured = 1;
		p.tpage = tpage;
		p.clut = clut;
		p.trans = transparent ? PsxTransparency(2, tpage) : 0;
		p.decal = 0;

		// the two triangles of the PSX quad: v0 v1 v3 and v1 v2 v3 (prim x0 x1 x2, x1 x3 x2)
		for (t = 0; t < 2; t++)
		{
			for (k = 0; k < 3; k++)
			{
				q.v[k] = p.v[wheel_tri[t][k]];
				SetPsxUV(&q, k, *(unsigned short *)(src + 8 + wheel_tri[t][k] * 2));
				SetPsxColour(&q, k, rgb, 1.0f);
			}

			q.n = p.n;
			q.textured = p.textured;
			q.tpage = p.tpage;
			q.clut = p.clut;
			q.trans = p.trans;
			q.decal = p.decal;

			num_potential_lamps = rgb != 0 ? lamps : 0;	/* [A] */
			DrawPsxPoly(&q, clip);
		}
	}

	num_potential_lamps = lamps;	/* [A] */
}

// [A]
// NOTE: [A] psx-pc: the CLUT of a low detail car polygon (texture set poly[1], texture id u16 at
// poly + 2) in a car palette, as draw.c CarPolyClut: texture_cluts for palette 1, else the
// civ_clut entry of the palette; a polygon without a texture (texture set 255, the cars of the
// training level) takes civ_clut entry 0, as buildNewCarFromModel (cars.c)
static unsigned short CarLowPolyClut(unsigned char *poly, int palette)
{
	int texture;

	texture = *(unsigned short *)(poly + 2);

	if (poly[1] >= MAX_TPAGES)
		return civ_clut[palette == 1 ? 8 : (palette - 2) * 2];

	if (palette == 1)
		return texture_cluts[poly[1]][texture];

	return civ_clut[(poly[1] - first_paletised_page) * CIV_CLUT_PER_PAGE + texture * CIV_CLUT_PER_TEXTURE + (palette - 2) * 2];
}

// [A]
// NOTE: [A] psx-pc: draw.c DrawPOLYGT3_CAR / DrawPOLYGT4_CAR (types 6 / 7 of modelPolyDrawFuncs):
// the vertex bytes 4-6 (7), the uvs at 12 (14 16 18) with the u moved by the dent offset
// (gTempCarUVPtr->u3, a byte), the car palette CLUT, combointensity; culled as the PSX
// (NormalClip <= 0)
static int ReadCarLowPoly(unsigned char *poly, int quad, int palette, PSX_POLY *p, int clip)
{
	void (*rotate)(VERTEX *);
	unsigned char du;
	int i;

	rotate = RotateFunction(clip);

	p->n = quad ? 4 : 3;

	for (i = 0; i < p->n; i++)
		p->v[i] = GetVertex(poly[4 + i], rotate);

	if (PsxNormalClip(p->v[0], p->v[1], p->v[2], clip) <= 0.0f)
		return 0;

	du = gTempCarUVPtr->u3;

	p->textured = 1;
	p->trans = 0;
	p->decal = 0;
	p->tpage = texture_pages[poly[1]];
	p->clut = CarLowPolyClut(poly, palette);

	for (i = 0; i < p->n; i++)
	{
		SetPsxUV(p, i, (unsigned char)(poly[12 + i * 2] + du) | (poly[13 + i * 2] << 8));
		SetPsxColour(p, i, combointensity & 0xFFFFFF, 1.0f);
	}

	return 1;
}

// [A]
// NOTE: [A] psx-pc: the polygons of a low detail car model as draw.c RenderModel draws them: with
// a car palette (gCarPalette) by modelPolyDrawFuncs (poly[0] & 7: F3_2, F4_2, G3_2, G4_2, FT3_2,
// FT4_2, GT3_CAR, GT4_CAR), else by the generic type table (poly[0]); gTempCarUVPtr steps once
// per polygon, as RenderModel does (a write of the PSX drawing kept)
void DrawCarLowPolys(MODEL *model, int palette)
{
	static const int low_types[8] = { 16, 17, 18, 19, 4, 5, -1, -1 };
	unsigned char *poly;
	PSX_POLY p;
	int clip;
	int type;
	int ok;
	int i;

	clip = poly_clip_mode;
	polyblock = model->poly_block;

	for (i = 0; i < model->num_polys; i++)
	{
		poly = (unsigned char *)polyblock;
		polyblock += PolySizes[poly[0]];

		ok = 0;

		if (palette != 0)
		{
			type = poly[0] & 7;

			if (low_types[type] < 0)
				ok = ReadCarLowPoly(poly, type == 7, palette, &p, clip);
			else
				ok = ReadModelPolyType(poly, low_types[type], &p, clip);
		}
		else if (poly[0] < 56 && PolygonDrawFunction_Glide[poly[0]] != NULL)
		{
			ok = ReadModelPoly(poly, &p, clip);
		}

		if (ok)
			DrawPsxPoly(&p, clip);

		gTempCarUVPtr++;
	}
}

// [A]
// NOTE: [A] psx-pc: a textured polygon whose corners are given in view space (n 3 or 4, perimeter
// order; the pedestrian body parts the PSX built in screen space, DrawCiv): projected as
// VertexRotatePers does, near clipped when a corner is in front of the near plane, far clipped
// when one is past far_clip, otherwise tested off screen; not culled. rgb the PSX colour word.
void DrawPsxViewPoly(int n, VECTOR4 *view, unsigned int *uv, unsigned int rgb, int tpage, int clut, int trans)
{
	VERTEX vt[4];
	PSX_POLY p;
	float scale;
	char old_clipping;
	int clip;
	int i;

	clip = 0;

	for (i = 0; i < n; i++)
	{
		if (view[i].vz < NEAR_CLIP_Z)
			clip = 1;
	}

	if (clip == 0)
	{
		for (i = 0; i < n; i++)
		{
			if (view[i].vz > far_clip)
				clip = 2;
		}
	}

	p.n = n;
	p.textured = 1;
	p.tpage = tpage;
	p.clut = clut;
	p.trans = trans;
	p.decal = 0;

	for (i = 0; i < n; i++)
	{
		vt[i].computed = current_vertex_computed_value;

		if (clip)
		{
			vt[i].vx = view[i].vx;
			vt[i].vy = view[i].vy;
			vt[i].vz = view[i].vz;
		}
		else
		{
			vt[i].tx = view[i].vx;
			vt[i].ty = view[i].vy;
			vt[i].vz = view[i].vz;

			vt[i].oow = GetOOZ(view[i].vz);

			scale = vt[i].oow * DIST;
			vt[i].vx = vt[i].tx * scale + screen_xmid - VERTEX_SNAPPER;
			vt[i].vy = vt[i].ty * scale + screen_ymid - VERTEX_SNAPPER;
		}

		p.v[i] = &vt[i];
		SetPsxUV(&p, i, uv[i]);
		SetPsxColour(&p, i, rgb, 1.0f);
	}

	old_clipping = do_clipping;
	do_clipping = 1;

	DrawPsxPoly(&p, clip);

	do_clipping = old_clipping;
}
