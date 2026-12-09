/*
 * Engine/3dfx/polydraw.c - polygon drawing and the conversion of level models
 *
 * Rebuilt from Driver_sym2.i64 (IDA folder "Engine\3dfx\polydraw.c").
 *
 * psx-pc: the PC polygon drawing made to draw the PSX polygons as they are, no conversion
 * (docs/psx_pc_render.md). The functions done so far are in the live part below; the rest of
 * the PC file stays under #if 0 until it is adapted.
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
	SetGlidePosition(out, p->v[i]);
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
			scale = (lamp->sqradius - dist) * lamp->scale;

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

	if (num_potential_lamps)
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
void DrawWheelPolys(MODEL *model, int transparent)
{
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

		if (i < 2 || PsxNormalClip(p.v[0], p.v[1], p.v[2], clip) < 0.0f)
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

			DrawPsxPoly(&q, clip);
		}
	}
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

// TODO: psx-pc stage 4 - the PC drawing on the PC MODEL layout; the world / car drawing makes
// it draw the PSX models (docs/psx_platform_update.md, rule 2). The PC code is kept below,
// unchanged and not compiled: its types (PC MODEL, VECTOR4, ...) and several names
// (PolySizes, camera_position, ...) clash with the PSX game.
#if 0

#include <math.h>

#include "dr_types.h"
#include "Engine/3dfx/polydraw.h"
#include "D3DGlide/glide_ptrs.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/tset.h"
#include "asmmath.h"
#include "dr_globals.h"
#include "testmath.h"
#include "Engine/3dfx/gfxinit.h"

// polygons in the level file

typedef struct UV_INFO
{
	unsigned char u;
	unsigned char v;
} UV_INFO;

typedef struct OUT_POLYF3
{
	char id;
	char pad;
	short v0;
	short v1;
	short v2;
	RGB color;
} OUT_POLYF3;

typedef struct OUT_POLYF3LIT
{
	char id;
	char pad1;
	short v0;
	short v1;
	short v2;
	short pad2;
	short normal;
	RGB color;
} OUT_POLYF3LIT;

typedef struct OUT_POLYF4
{
	char id;
	char pad1;
	short v0;
	short v1;
	short v2;
	short v3;
	short pad2;
	RGB color;
} OUT_POLYF4;

typedef struct OUT_POLYF4LIT
{
	char id;
	char pad;
	short v0;
	short v1;
	short v2;
	short v3;
	short normal;
	RGB color;
} OUT_POLYF4LIT;

typedef struct OUT_POLYG3
{
	char id;
	char pad;
	short v0;
	short v1;
	short v2;
	RGB c0;
	RGB c1;
	RGB c2;
} OUT_POLYG3;

typedef struct OUT_POLYG3LIT
{
	char id;
	char pad1;
	short v0;
	short v1;
	short v2;
	short pad2;
	short pn0;
	short pn1;
	short pn2;
	RGB color;
} OUT_POLYG3LIT;

typedef struct OUT_POLYG4
{
	char id;
	char pad1;
	short v0;
	short v1;
	short v2;
	short v3;
	short pad2;
	RGB c0;
	RGB c1;
	RGB c2;
	RGB c3;
} OUT_POLYG4;

typedef struct OUT_POLYG4LIT
{
	char id;
	char pad1;
	short v0;
	short v1;
	short v2;
	short v3;
	short pad2;
	short pn0;
	short pn1;
	short pn2;
	short pn3;
	RGB color;
} OUT_POLYG4LIT;

typedef struct OUT_POLYFT3
{
	char id;
	char texture_set;
	short v0;
	short v1;
	short v2;
	short pad;
	UV_INFO uv0;
	UV_INFO uv1;
	UV_INFO uv2;
	RGB color;
} OUT_POLYFT3;

typedef struct OUT_POLYFT3LIT
{
	char id;
	char texture_set;
	short v0;
	short v1;
	short v2;
	short normal;
	UV_INFO uv0;
	UV_INFO uv1;
	UV_INFO uv2;
	RGB color;
} OUT_POLYFT3LIT;

typedef struct OUT_POLYFT4
{
	char id;
	char texture_set;
	short v0;
	short v1;
	short v2;
	short v3;
	short pad;
	UV_INFO uv0;
	UV_INFO uv1;
	UV_INFO uv2;
	UV_INFO uv3;
	RGB color;
} OUT_POLYFT4;

typedef struct OUT_POLYFT4LIT
{
	char id;
	char texture_set;
	short v0;
	short v1;
	short v2;
	short v3;
	short normal;
	UV_INFO uv0;
	UV_INFO uv1;
	UV_INFO uv2;
	UV_INFO uv3;
	RGB color;
} OUT_POLYFT4LIT;

typedef struct OUT_POLYGT3
{
	unsigned char id;
	unsigned char texture_set;
	unsigned short v0;
	unsigned short v1;
	unsigned short v2;
	unsigned short pad;
	UV_INFO uv0;
	UV_INFO uv1;
	UV_INFO uv2;
	RGB c0;
	RGB c1;
	RGB c2;
} OUT_POLYGT3;

typedef struct OUT_POLYGT3LIT
{
	char id;
	char texture_set;
	short v0;
	short v1;
	short v2;
	short pn0;
	short pn1;
	short pn2;
	UV_INFO uv0;
	UV_INFO uv1;
	UV_INFO uv2;
	RGB color;
} OUT_POLYGT3LIT;

typedef struct OUT_POLYGT4
{
	unsigned char id;
	unsigned char texture_set;
	unsigned short v0;
	unsigned short v1;
	unsigned short v2;
	unsigned short v3;
	unsigned short pad;
	UV_INFO uv0;
	UV_INFO uv1;
	UV_INFO uv2;
	UV_INFO uv3;
	RGB c0;
	RGB c1;
	RGB c2;
	RGB c3;
} OUT_POLYGT4;

typedef struct OUT_POLYGT4LIT
{
	char id;
	char texture_set;
	short v0;
	short v1;
	short v2;
	short v3;
	short pad;
	short pn0;
	short pn1;
	short pn2;
	short pn3;
	UV_INFO uv0;
	UV_INFO uv1;
	UV_INFO uv2;
	UV_INFO uv3;
	RGB color;
} OUT_POLYGT4LIT;

// a polygon of either kind: the type byte comes first in both
typedef union POLY_PTR
{
	char *p;
	OUT_POLYF3 *f3;
	OUT_POLYF4 *f4;
	OUT_POLYG3 *g3;
	OUT_POLYG4 *g4;
	OUT_POLYFT3 *ft3;
	OUT_POLYFT4 *ft4;
	OUT_POLYGT3 *gt3;
	OUT_POLYGT4 *gt4;
	OUT_POLYF3LIT *f3l;
	OUT_POLYF4LIT *f4l;
	OUT_POLYG3LIT *g3l;
	OUT_POLYG4LIT *g4l;
	OUT_POLYFT3LIT *ft3l;
	OUT_POLYFT4LIT *ft4l;
	OUT_POLYGT3LIT *gt3l;
	OUT_POLYGT4LIT *gt4l;
} POLY_PTR;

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

// a queued car shine triangle (AddCarShine)
typedef struct CAR_SHINE
{
	int clipped;
	GrVertex v0;
	GrVertex v1;
	GrVertex v2;
} CAR_SHINE;

#define MAX_CAR_SHINES		2048

#define NEAR_CLIP_Z			50.0f

// the float's bits as an int
#define FLOAT_BITS(f)		(*(int *)&(f))

// the car shine texture u, v of a point normal (DrawCarModel)
#define SHINE_U(pn)			((float)stru_11D9060[pn].field_0)
#define SHINE_V(pn)			((float)stru_11D9060[pn].field_1)

// the start of every converted polygon: type (POLY_TYPES)
#define POLY_TYPE(p)		(*(unsigned char *)(p))

#define AXIS_EPSILON_LOW	0.999f
#define AXIS_EPSILON_HIGH	1.001f

//------------------------------------------------------------------------------------------
// initialised data (0x55299c)

// NOTE: no names in the database: the screen size of the off screen test (PolyOffScreen)
static float offscreen_x = 640.0f;
static float offscreen_y = 480.0f;

char gShinyType = 1;

// the draw function of each polygon type (POLY_TYPES), D3D and Glide; InitDrawingSystem selects
// the set
void SkipDrawPOLY(int trans);
void DrawClippedPOLYFT4(int trans);
void DrawPOLYFT4(int trans);
void DrawClippedPOLYF3(int trans);
void DrawClippedPOLYF3_LIT(int trans);
void DrawClippedPOLYF4(int trans);
void DrawClippedPOLYF4_LIT(int trans);
void DrawClippedPOLYFT3(int trans);
void DrawClippedPOLYFT3_LIT(int trans);
void DrawClippedPOLYFT4_LIT(int trans);
void DrawClippedPOLYG3(int trans);
void DrawClippedPOLYG3_LIT(int trans);
void DrawClippedPOLYG4(int trans);
void DrawClippedPOLYG4_LIT(int trans);
void DrawClippedPOLYGT3(int trans);
void DrawClippedPOLYGT3_LIT(int trans);
void DrawClippedPOLYGT4(int trans);
void DrawClippedPOLYGT4_LIT(int trans);
void DrawFarClippedPOLYF3(int trans);
void DrawFarClippedPOLYF3_LIT(int trans);
void DrawFarClippedPOLYF4(int trans);
void DrawFarClippedPOLYF4_LIT(int trans);
void DrawFarClippedPOLYFT3(int trans);
void DrawFarClippedPOLYFT3_LIT(int trans);
void DrawFarClippedPOLYFT4(int trans);
void DrawFarClippedPOLYFT4_LIT(int trans);
void DrawFarClippedPOLYGT3(int trans);
void DrawFarClippedPOLYGT3_LIT(int trans);
void DrawFarClippedPOLYGT4(int trans);
void DrawFarClippedPOLYGT4_LIT(int trans);
void DrawPOLYF3(int trans);
void DrawPOLYF3_LIT(int trans);
void DrawPOLYF4(int trans);
void DrawPOLYF4_LIT(int trans);
void DrawPOLYFT3(int trans);
void DrawPOLYFT3_LIT(int trans);
void DrawPOLYFT4_LIT(int trans);
void DrawPOLYG3(int trans);
void DrawPOLYG3_LIT(int trans);
void DrawPOLYG4(int trans);
void DrawPOLYG4_LIT(int trans);
void DrawPOLYGT3(int trans);
void DrawPOLYGT3_LIT(int trans);
void DrawPOLYGT4(int trans);
void DrawPOLYGT4_LIT(int trans);
void d3dDrawClippedPolyF3(int trans);
void d3dDrawClippedPolyF3_LIT(int trans);
void d3dDrawClippedPolyF4(int trans);
void d3dDrawClippedPolyF4_LIT(int trans);
void d3dDrawClippedPolyFT3(int trans);
void d3dDrawClippedPolyFT3_LIT(int trans);
void d3dDrawClippedPolyFT4(int trans);
void d3dDrawClippedPolyFT4_LIT(int trans);
void d3dDrawClippedPolyG3(int trans);
void d3dDrawClippedPolyG3_LIT(int trans);
void d3dDrawClippedPolyG4(int trans);
void d3dDrawClippedPolyG4_LIT(int trans);
void d3dDrawClippedPolyGT3(int trans);
void d3dDrawClippedPolyGT3_LIT(int trans);
void d3dDrawClippedPolyGT4(int trans);
void d3dDrawClippedPolyGT4_LIT(int trans);
void d3dDrawFarClippedPOLYF3(int trans);
void d3dDrawFarClippedPOLYF3_LIT(int trans);
void d3dDrawFarClippedPOLYF4(int trans);
void d3dDrawFarClippedPOLYF4_LIT(int trans);
void d3dDrawFarClippedPOLYFT3(int trans);
void d3dDrawFarClippedPOLYFT3_LIT(int trans);
void d3dDrawFarClippedPOLYFT4(int trans);
void d3dDrawFarClippedPOLYFT4_LIT(int trans);
void d3dDrawFarClippedPOLYGT3(int trans);
void d3dDrawFarClippedPOLYGT3_LIT(int trans);
void d3dDrawFarClippedPOLYGT4(int trans);
void d3dDrawFarClippedPOLYGT4_LIT(int trans);
void d3dDrawPolyF3(int trans);
void d3dDrawPolyF3_LIT(int trans);
void d3dDrawPolyF4(int trans);
void d3dDrawPolyF4_LIT(int trans);
void d3dDrawPolyFT3(int trans);
void d3dDrawPolyFT3_LIT(int trans);
void d3dDrawPolyFT4(int trans);
void d3dDrawPolyFT4_LIT(int trans);
void d3dDrawPolyG3(int trans);
void d3dDrawPolyG3_LIT(int trans);
void d3dDrawPolyG4(int trans);
void d3dDrawPolyG4_LIT(int trans);
void d3dDrawPolyGT3(int trans);
void d3dDrawPolyGT3_LIT(int trans);
void d3dDrawPolyGT4(int trans);
void d3dDrawPolyGT4_LIT(int trans);

void (*PolygonDrawFunction_D3D[56])(int) =
{
	d3dDrawPolyF3, d3dDrawPolyF4, d3dDrawPolyG3, d3dDrawPolyG4, d3dDrawPolyFT3, d3dDrawPolyFT4, d3dDrawPolyGT3, d3dDrawPolyGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	d3dDrawPolyF3_LIT, d3dDrawPolyF4_LIT, d3dDrawPolyG3_LIT, d3dDrawPolyG4_LIT, d3dDrawPolyFT3_LIT, d3dDrawPolyFT4_LIT, d3dDrawPolyGT3_LIT, d3dDrawPolyGT4_LIT,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	d3dDrawPolyF3, d3dDrawPolyF4, d3dDrawPolyG3, d3dDrawPolyG4, d3dDrawPolyFT3, d3dDrawPolyFT4, d3dDrawPolyGT3, d3dDrawPolyGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	d3dDrawPolyF3_LIT, d3dDrawPolyF4_LIT, d3dDrawPolyG3_LIT, d3dDrawPolyG4_LIT, d3dDrawPolyFT3_LIT, d3dDrawPolyFT4_LIT, d3dDrawPolyGT3_LIT, d3dDrawPolyGT4_LIT,
};

void (*ClipNearPolygonDrawFunction_D3D[56])(int) =
{
	d3dDrawClippedPolyF3, d3dDrawClippedPolyF4, d3dDrawClippedPolyG3, d3dDrawClippedPolyG4, d3dDrawClippedPolyFT3, d3dDrawClippedPolyFT4, d3dDrawClippedPolyGT3, d3dDrawClippedPolyGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	d3dDrawClippedPolyF3_LIT, d3dDrawClippedPolyF4_LIT, d3dDrawClippedPolyG3_LIT, d3dDrawClippedPolyG4_LIT, d3dDrawClippedPolyFT3_LIT, d3dDrawClippedPolyFT4_LIT, d3dDrawClippedPolyGT3_LIT, d3dDrawClippedPolyGT4_LIT,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	d3dDrawClippedPolyF3, d3dDrawClippedPolyF4, d3dDrawClippedPolyG3, d3dDrawClippedPolyG4, d3dDrawClippedPolyFT3, d3dDrawClippedPolyFT4, d3dDrawClippedPolyGT3, d3dDrawClippedPolyGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	d3dDrawClippedPolyF3_LIT, d3dDrawClippedPolyF4_LIT, d3dDrawClippedPolyG3_LIT, d3dDrawClippedPolyG4_LIT, d3dDrawClippedPolyFT3_LIT, d3dDrawClippedPolyFT4_LIT, d3dDrawClippedPolyGT3_LIT, d3dDrawClippedPolyGT4_LIT,
};

void (*ClipFarPolygonDrawFunction_D3D[56])(int) =
{
	d3dDrawFarClippedPOLYF3, d3dDrawFarClippedPOLYF4, SkipDrawPOLY, SkipDrawPOLY, d3dDrawFarClippedPOLYFT3, d3dDrawFarClippedPOLYFT4, d3dDrawFarClippedPOLYGT3, d3dDrawFarClippedPOLYGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	d3dDrawFarClippedPOLYF3_LIT, d3dDrawFarClippedPOLYF4_LIT, SkipDrawPOLY, SkipDrawPOLY, d3dDrawFarClippedPOLYFT3_LIT, d3dDrawFarClippedPOLYFT4_LIT, d3dDrawFarClippedPOLYGT3_LIT, d3dDrawFarClippedPOLYGT4_LIT,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	d3dDrawFarClippedPOLYF3, d3dDrawFarClippedPOLYF4, SkipDrawPOLY, SkipDrawPOLY, d3dDrawFarClippedPOLYFT3, d3dDrawFarClippedPOLYFT4, d3dDrawFarClippedPOLYGT3, d3dDrawFarClippedPOLYGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	d3dDrawFarClippedPOLYF3_LIT, d3dDrawFarClippedPOLYF4_LIT, SkipDrawPOLY, SkipDrawPOLY, d3dDrawFarClippedPOLYFT3_LIT, d3dDrawFarClippedPOLYFT4_LIT, d3dDrawFarClippedPOLYGT3_LIT, d3dDrawFarClippedPOLYGT4_LIT,
};

void (*PolygonDrawFunction_Glide[56])(int) =
{
	DrawPOLYF3, DrawPOLYF4, DrawPOLYG3, DrawPOLYG4, DrawPOLYFT3, DrawPOLYFT4, DrawPOLYGT3, DrawPOLYGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawPOLYF3_LIT, DrawPOLYF4_LIT, DrawPOLYG3_LIT, DrawPOLYG4_LIT, DrawPOLYFT3_LIT, DrawPOLYFT4_LIT, DrawPOLYGT3_LIT, DrawPOLYGT4_LIT,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawPOLYF3, DrawPOLYF4, DrawPOLYG3, DrawPOLYG4, DrawPOLYFT3, DrawPOLYFT4, DrawPOLYGT3, DrawPOLYGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawPOLYF3_LIT, DrawPOLYF4_LIT, DrawPOLYG3_LIT, DrawPOLYG4_LIT, DrawPOLYFT3_LIT, DrawPOLYFT4_LIT, DrawPOLYGT3_LIT, DrawPOLYGT4_LIT,
};

void (*ClipNearPolygonDrawFunction_Glide[56])(int) =
{
	DrawClippedPOLYF3, DrawClippedPOLYF4, DrawClippedPOLYG3, DrawClippedPOLYG4, DrawClippedPOLYFT3, DrawClippedPOLYFT4, DrawClippedPOLYGT3, DrawClippedPOLYGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawClippedPOLYF3_LIT, DrawClippedPOLYF4_LIT, DrawClippedPOLYG3_LIT, DrawClippedPOLYG4_LIT, DrawClippedPOLYFT3_LIT, DrawClippedPOLYFT4_LIT, DrawClippedPOLYGT3_LIT, DrawClippedPOLYGT4_LIT,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawClippedPOLYF3, DrawClippedPOLYF4, DrawClippedPOLYG3, DrawClippedPOLYG4, DrawClippedPOLYFT3, DrawClippedPOLYFT4, DrawClippedPOLYGT3, DrawClippedPOLYGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawClippedPOLYF3_LIT, DrawClippedPOLYF4_LIT, DrawClippedPOLYG3_LIT, DrawClippedPOLYG4_LIT, DrawClippedPOLYFT3_LIT, DrawClippedPOLYFT4_LIT, DrawClippedPOLYGT3_LIT, DrawClippedPOLYGT4_LIT,
};

void (*ClipFarPolygonDrawFunction_Glide[56])(int) =
{
	DrawFarClippedPOLYF3, DrawFarClippedPOLYF4, SkipDrawPOLY, SkipDrawPOLY, DrawFarClippedPOLYFT3, DrawFarClippedPOLYFT4, DrawFarClippedPOLYGT3, DrawFarClippedPOLYGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawFarClippedPOLYF3_LIT, DrawFarClippedPOLYF4_LIT, SkipDrawPOLY, SkipDrawPOLY, DrawFarClippedPOLYFT3_LIT, DrawFarClippedPOLYFT4_LIT, DrawFarClippedPOLYGT3_LIT, DrawFarClippedPOLYGT4_LIT,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawFarClippedPOLYF3, DrawFarClippedPOLYF4, SkipDrawPOLY, SkipDrawPOLY, DrawFarClippedPOLYFT3, DrawFarClippedPOLYFT4, DrawFarClippedPOLYGT3, DrawFarClippedPOLYGT4,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL,
	DrawFarClippedPOLYF3_LIT, DrawFarClippedPOLYF4_LIT, SkipDrawPOLY, SkipDrawPOLY, DrawFarClippedPOLYFT3_LIT, DrawFarClippedPOLYFT4_LIT, DrawFarClippedPOLYGT3_LIT, DrawFarClippedPOLYGT4_LIT,
};

// size of each polygon type in memory (POLY_TYPES)
int PolySizes[56] =
{
	32, 36, 56, 72, 56, 68, 80, 104, 0, 0, 0, 0, 0, 0, 0, 0,
	32, 36, 44, 52, 56, 68, 68, 84, 0, 0, 0, 0, 0, 0, 0, 0,
	32, 36, 56, 72, 56, 68, 80, 104, 0, 0, 0, 0, 0, 0, 0, 0,
	32, 36, 44, 52, 56, 68, 68, 84,
};

// size of each polygon type in the level file
int OUT_PolySizes[56] =
{
	12, 16, 20, 28, 20, 24, 28, 36, 0, 0, 0, 0, 0, 0, 0, 0,
	16, 16, 20, 24, 20, 24, 24, 32, 0, 0, 0, 0, 0, 0, 0, 0,
	12, 16, 20, 28, 20, 24, 28, 36, 0, 0, 0, 0, 0, 0, 0, 0,
	16, 16, 20, 24, 20, 24, 24, 32,
};

// the lit polygon types (their light intensity is computed when drawn)
char PolyLit[56] =
{
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	1, 1, 1, 1, 1, 1, 1, 1,
};

// the transparency of each polygon type (the draw functions' argument)
char PolyTrans[56] =
{
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0,
	1, 1, 1, 1, 1, 1, 1, 1,
};

//------------------------------------------------------------------------------------------
// uninitialised data
// NOTE: bss globals in the linker's common area; defined here as polydraw.c is their main user

GrVertex VertexA;
GrVertex VertexB;
GrVertex VertexC;

int total_axis_alligned;
int total_none_axis_alligned;
int total_axis_alligned_models;
int total_partial_axis_alligned_models;
int total_none_axis_alligned_models;
int num_axis_alligned;
int num_none_axis_alligned;

int JClipCheck;
float lit_vertex_color;		// the car shine colour (DrawCarModel)
struc_11D9060 stru_11D9060[256];	// the car shine texture u, v per point normal

VINF clip_poly_info[5];
int num_clip_poly_points;
VINF *clip_ptr;

// NOTE: no names in the database (stru_11D93A0, stru_11D93E0, stru_11D9360)
static GrVertex shine_vertex_c;
static GrVertex shine_vertex_a;
static GrVertex shine_vertex_b;

CAR_SHINE *car_shine_table;
int NumShinyPolys;
CAR_SHINE car_shines[MAX_CAR_SHINES];

VERTEX conv_points[4096];		// the vertices of the model being drawn
int polyblock;					// the polygon being drawn

void AddCarShine(GrVertex *v1, GrVertex *v2, GrVertex *v3, int clipped);
void ClipTestScale(VERTEX *from, VERTEX *to);
void ClipTestScaleIntensity(VERTEX *from, VERTEX *to, float i0, float i1);
void ClipTestScaleUV(VERTEX *from, VERTEX *to, float u0, float v0, float u1, float v1);
void ClipTestScaleRGB(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float r1, float g1, float b1);
void ClipTestScaleRGBUV(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float r1, float g1, float b1, float u1, float v1);
void ClipTestScaleRGBUVWHIntensity(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float w0, float h0, float r1, float g1, float b1, float u1, float v1, float w1, float h1);
void FarClipTestScale(VERTEX *from, VERTEX *to);
void FarClipTestScaleUV(VERTEX *from, VERTEX *to, float u0, float v0, float u1, float v1);
void FarClipTestScaleRGBUV(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float r1, float g1, float b1, float u1, float v1);

//------------------------------------------------------------------------------------------
// [A] helpers for the polygon draw functions
// NOTE: not functions in the original: these blocks are written out (macros) in every draw
// function

// [A]
// The vertex of the model being drawn, rotated (and projected) once per object.
static VERTEX *GetVertex(int index, void (*rotate)(VERTEX *))
{
	VERTEX *cv;
	VECTOR4 *iv;

	cv = &conv_points[index];

	if (cv->computed != current_vertex_computed_value)
	{
		iv = &input_vertices_ptr[index];

		cv->vx = iv->vx;
		cv->vy = iv->vy;
		cv->vz = iv->vz;

		rotate(cv);
	}

	return cv;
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
static int PolyOffScreen3(VERTEX *v0, VERTEX *v1, VERTEX *v2)
{
	VERTEX *v[3];

	v[0] = v0;
	v[1] = v1;
	v[2] = v2;

	return PolyOffScreen(v, 3);
}

// [A]
static int PolyOffScreen4(VERTEX *v0, VERTEX *v1, VERTEX *v2, VERTEX *v3)
{
	VERTEX *v[4];

	v[0] = v0;
	v[1] = v1;
	v[2] = v2;
	v[3] = v3;

	return PolyOffScreen(v, 4);
}

// [A]
static int PolyOffScreen5(VERTEX *v0, VERTEX *v1, VERTEX *v2, VERTEX *v3, VERTEX *v4)
{
	VERTEX *v[5];

	v[0] = v0;
	v[1] = v1;
	v[2] = v2;
	v[3] = v3;
	v[4] = v4;

	return PolyOffScreen(v, 5);
}

// [A]
// Projects point i of the clipped polygon (clip_poly_info) to the screen: vx, vy, vz, oow.
// glide: the Glide draw functions' screen (screen_xmid / ymid less the snapper).
static void ProjectClipPoint(VERTEX *out, int i, int glide)
{
	VINF *p;
	float scale;

	p = &clip_poly_info[i];

	out->vz = p->point.vz;
	out->oow = ooz_table[float_to_int(p->point.vz)];

	scale = out->oow * DIST;

	if (glide)
	{
		out->vx = p->point.vx * scale + screen_xmid - VERTEX_SNAPPER;
		out->vy = p->point.vy * scale + screen_ymid - VERTEX_SNAPPER;
	}
	else
	{
		out->vx = p->point.vx * scale + d3d_screen_xmid;
		out->vy = p->point.vy * scale + d3d_screen_ymid;
	}
}

// [A]
// Colour combine for the untextured polygons: the iterated colour.
static void SetFlatColorCombine(void)
{
	if (last_state != FLAT3)
	{
		grColorCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
		last_state = FLAT3;
	}
}

// [A]
// Colour combine for the textured polygons: texture * iterated colour.
static void SetTexturedColorCombine(void)
{
	if (last_state != TEXT3)
	{
		grColorCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE);
		last_state = TEXT3;
	}
}

// [A]
static void SetTextureSet(int tset)
{
	if (tset != last_tset)
	{
		last_tset = tset;
		grTexSource(GR_TMU0, TextureSlots[last_tset].texture_ram_address, GR_MIPMAPLEVELMASK_BOTH, TextureSlots[last_tset].TInfo);
	}
}

// [A]
// trans: 0 opaque, 1 alpha, 2 subtractive (1 - src colour), 3 additive; force_transparency
// overrides a transparent polygon's.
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
				grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
		}

		last_trans_on = trans;
	}
}

// [A]
static void SetColor(GrVertex *out, float r, float g, float b)
{
	out->r = r;
	out->g = g;
	out->b = b;
}

// [A]
// The screen position of a projected vertex.
static void SetPosition(GrVertex *out, VERTEX *cv)
{
	out->x = cv->vx;
	out->y = cv->vy;
	out->z = cv->vz;
	out->oow = cv->oow;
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
static void DrawTriangleABC(void)
{
	if (do_clipping)
		gDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);
	else
		gDrawTriangle(&VertexA, &VertexB, &VertexC);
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
// The colour r, g, b at a vertex plus the light of the lamps reaching the model
// (CalcVisibleLamps), each component up to 255. tx, ty, vz: the vertex in camera space.
static void AddLampLight(GrVertex *out, float tx, float ty, float tz, float r, float g, float b)
{
	GAMELAMP *lamp;
	float dx;
	float dy;
	float dz;
	float dist;
	float scale;
	int i;

	for (i = 0; i < num_potential_lamps; i++)
	{
		lamp = &lamps[potential_lamps[i]];

		dx = lamp->position.vx - tx;
		dy = lamp->position.vy - ty;
		dz = lamp->position.vz - tz;

		dist = dx * dx + dy * dy + dz * dz;

		if (dist < lamp->sqradius)
		{
			scale = (lamp->sqradius - dist) * lamp->scale;

			r += scale * lamp->color.vx;

			if (r > 255.0f)
				r = 255.0f;

			g += scale * lamp->color.vy;

			if (g > 255.0f)
				g = 255.0f;

			b += scale * lamp->color.vz;

			if (b > 255.0f)
				b = 255.0f;
		}
	}

	out->r = r;
	out->g = g;
	out->b = b;
}

// [A]
// The car shine texture at a vertex (DrawCarModel).
static void SetShine(GrVertex *out, int point_normal)
{
	out->r = lit_vertex_color;
	out->g = lit_vertex_color;
	out->b = lit_vertex_color;

	SetTexCoord(out, (float)stru_11D9060[point_normal].field_0, (float)stru_11D9060[point_normal].field_1);
}

// flags of the clipped polygon drawing
#define CLIP_RGB		0x1		// the colour of each point (clip_poly_info)
#define CLIP_UV			0x2		// the texture coordinates of each point
#define CLIP_RGB_BUG	0x4		// see DrawClipFan

#define CLIP_QUAD		0x1		// up to 5 points
#define CLIP_TEST5		0x2		// 5 points are tested off screen only when do_clipping is set

#define CLIP_GLIDE		0x8		// (both) a Glide draw function: its projection and triangles

// [A]
// Projects the clipped polygon (clip_poly_info) to the screen and tests it off screen.
// Returns the number of points to draw: 3 to 5, 0 for none.
static int ProjectClipPoly(VERTEX *scr, int flags)
{
	if (num_clip_poly_points == 0)
		return 0;

	ProjectClipPoint(&scr[0], 0, flags & CLIP_GLIDE);
	ProjectClipPoint(&scr[1], 1, flags & CLIP_GLIDE);
	ProjectClipPoint(&scr[2], 2, flags & CLIP_GLIDE);

	switch (num_clip_poly_points)
	{
		case 3:
			if (PolyOffScreen3(&scr[0], &scr[1], &scr[2]))
				return 0;

			return 3;
		case 4:
			ProjectClipPoint(&scr[3], 3, flags & CLIP_GLIDE);

			if (PolyOffScreen4(&scr[0], &scr[1], &scr[2], &scr[3]))
				return 0;

			return 4;
		case 5:
			if ((flags & CLIP_QUAD) == 0)
				return 0;

			ProjectClipPoint(&scr[3], 3, flags & CLIP_GLIDE);
			ProjectClipPoint(&scr[4], 4, flags & CLIP_GLIDE);

			if (((flags & CLIP_TEST5) == 0 || do_clipping) && PolyOffScreen5(&scr[0], &scr[1], &scr[2], &scr[3], &scr[4]))
				return 0;

			return 5;
	}

	return 0;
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

	if ((flags & CLIP_GLIDE) == 0)
		out->z = scr[i].vz;

	out->oow = scr[i].oow;

	if (flags & CLIP_RGB)
		SetClipColor(out, i);

	if (flags & CLIP_UV)
	{
		out->tmuvtx[0].sow = clip_poly_info[i].u * scr[i].oow;
		out->tmuvtx[0].tow = clip_poly_info[i].v * scr[i].oow;
	}
}

// [A]
static void DrawClipTriangle(int flags)
{
	if (flags & CLIP_GLIDE)
		guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);
	else
		gDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);
}

// [A]
// Draws the clipped polygon as triangles of its points: 0 1 2 (3 points); 0 2 1, 0 2 3 (4);
// 0 2 1, 0 2 3, 0 4 3 (5).
// NOTE: with CLIP_RGB_BUG (the triangles G3, GT3) 4 points take the colours of the original:
// VertexA gets point 2's, VertexB keeps the previous polygon's
static void DrawClipFan(VERTEX *scr, int count, int flags)
{
	SetClipVertex(&VertexA, scr, 0, flags);

	if (count == 3)
	{
		SetClipVertex(&VertexB, scr, 1, flags);
		SetClipVertex(&VertexC, scr, 2, flags);
		DrawClipTriangle(flags);
		return;
	}

	if (flags & CLIP_RGB_BUG)
	{
		SetClipColor(&VertexA, 2);
		SetClipVertex(&VertexB, scr, 2, flags & ~CLIP_RGB);
	}
	else
	{
		SetClipVertex(&VertexB, scr, 2, flags);
	}

	SetClipVertex(&VertexC, scr, 1, flags);
	DrawClipTriangle(flags);

	SetClipVertex(&VertexC, scr, 3, flags);
	DrawClipTriangle(flags);

	if (count == 5)
	{
		SetClipVertex(&VertexB, scr, 4, flags);
		DrawClipTriangle(flags);
	}
}

// [A]
// The car shine copy of a clipped draw vertex (GT3_LIT, GT4_LIT): the shine texture u, v went
// through the clipping as field_28, field_2c.
static void SetClipShine(GrVertex *out, GrVertex *from, VERTEX *scr, int i)
{
	*out = *from;

	out->r = lit_vertex_color;
	out->g = lit_vertex_color;
	out->b = lit_vertex_color;

	out->tmuvtx[0].sow = clip_poly_info[i].field_28 * scr[i].oow;
	out->tmuvtx[0].tow = clip_poly_info[i].field_2c * scr[i].oow;
}

// NOTE: data only, moved here from the generated stubs: camera_angle starts the file's block
// in IDA, the rest follows the main user
const float VERTEX_SNAPPER = 1048576.0f;
SVECTOR camera_angle;
VECTOR4 camera_position;
char force_transparency;

// [0x42d820] [D]
void SetupCarShine(void)
{
	NumShinyPolys = 0;
	car_shine_table = car_shines;
}

// [0x42d839] [D]
// Queues a car shine triangle; DrawCarShine draws them after the cars.
void AddCarShine(GrVertex *v1, GrVertex *v2, GrVertex *v3, int clipped)
{
	car_shine_table->v0 = *v1;
	car_shine_table->v1 = *v2;
	car_shine_table->v2 = *v3;

	car_shine_table->clipped = clipped;

	NumShinyPolys++;
	car_shine_table++;
}

// [0x42d8f4] [D]
void DrawCarShine(void)
{
	int i;

	if (NumShinyPolys == 0)
		return;

	if (last_state != TEXT3)
	{
		grColorCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE);
		last_state = TEXT3;
	}

	if (gShinyTexture->tset != last_tset)
	{
		last_tset = gShinyTexture->tset;
		grTexSource(GR_TMU0, TextureSlots[gShinyTexture->tset].texture_ram_address, GR_MIPMAPLEVELMASK_BOTH, TextureSlots[gShinyTexture->tset].TInfo);
	}

	if (last_trans_on != 3)
	{
		grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ZERO);
		last_trans_on = 3;
	}

	car_shine_table = car_shines;

	if (using_glide)
	{
		for (i = 0; i < NumShinyPolys; i++)
		{
			if (car_shine_table->clipped)
				guDrawTriangleWithClip(&car_shine_table->v0, &car_shine_table->v1, &car_shine_table->v2);
			else
				grDrawTriangle(&car_shine_table->v0, &car_shine_table->v1, &car_shine_table->v2);

			car_shine_table++;
		}
	}
	else
	{
		for (i = 0; i < NumShinyPolys; i++)
		{
			if (car_shine_table->clipped)
				gDrawTriangleWithClip(&car_shine_table->v0, &car_shine_table->v1, &car_shine_table->v2);
			else
				gDrawTriangle(&car_shine_table->v0, &car_shine_table->v1, &car_shine_table->v2);

			car_shine_table++;
		}
	}
}

// [0x42dac4] [D]
// Clips the polygon edge from -> to against the near plane (z = NEAR_CLIP_Z): adds the edge's
// intersection and / or its end to clip_poly_info.
void ClipTestScale(VERTEX *from, VERTEX *to)
{
	float dx;
	float dy;
	float dz;
	float t;

	if (from->vz < NEAR_CLIP_Z && to->vz < NEAR_CLIP_Z)
		return;

	if (from->vz >= NEAR_CLIP_Z && to->vz >= NEAR_CLIP_Z)
	{
		// both in front
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points++;
		clip_ptr++;
	}
	else if (from->vz >= NEAR_CLIP_Z)
	{
		// leaving: the intersection
		dx = from->vx - to->vx;
		dy = from->vy - to->vy;
		dz = from->vz - to->vz;

		t = (from->vz - NEAR_CLIP_Z) / dz;

		clip_ptr->point.vx = from->vx - dx * t;
		clip_ptr->point.vy = from->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;

		num_clip_poly_points++;
		clip_ptr++;
	}
	else
	{
		// entering: the intersection and the end
		dx = to->vx - from->vx;
		dy = to->vy - from->vy;
		dz = (float)fabs(to->vz - from->vz);

		t = (to->vz - NEAR_CLIP_Z) / dz;

		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;
		clip_ptr++;

		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;
		clip_ptr++;

		num_clip_poly_points += 2;
	}
}

// [0x42dd07] [D]
// ClipTestScale with an intensity per end.
void ClipTestScaleIntensity(VERTEX *from, VERTEX *to, float i0, float i1)
{
	float dx;
	float dy;
	float dz;
	float t;

	if (from->vz < NEAR_CLIP_Z && to->vz < NEAR_CLIP_Z)
		return;

	if (from->vz >= NEAR_CLIP_Z && to->vz >= NEAR_CLIP_Z)
	{
		clip_ptr->intensity = i1;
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

		clip_ptr->point.vx = from->vx - dx * t;
		clip_ptr->point.vy = from->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;
		clip_ptr->intensity = i0 - (i0 - i1) * t;

		num_clip_poly_points++;
		clip_ptr++;
	}
	else
	{
		dx = to->vx - from->vx;
		dy = to->vy - from->vy;
		dz = to->vz - from->vz;

		t = (to->vz - NEAR_CLIP_Z) / dz;

		clip_ptr->intensity = i1 - (i1 - i0) * t;
		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;
		clip_ptr++;

		clip_ptr->intensity = i1;
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points += 2;
		clip_ptr++;
	}
}

// [0x42df86] [D]
// ClipTestScale with texture coordinates per end.
void ClipTestScaleUV(VERTEX *from, VERTEX *to, float u0, float v0, float u1, float v1)
{
	float dx;
	float dy;
	float dz;
	float t;

	if (from->vz < NEAR_CLIP_Z && to->vz < NEAR_CLIP_Z)
		return;

	if (from->vz >= NEAR_CLIP_Z && to->vz >= NEAR_CLIP_Z)
	{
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

		clip_ptr->u = u1 - (u1 - u0) * t;
		clip_ptr->v = v1 - (v1 - v0) * t;
		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;
		clip_ptr++;

		clip_ptr->u = u1;
		clip_ptr->v = v1;
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points += 2;
		clip_ptr++;
	}
}

// [0x42e258] [D]
// ClipTestScale with texture coordinates and an intensity per end.
void ClipTestScaleUVIntensity(VERTEX *from, VERTEX *to, float u0, float v0, float i0, float u1, float v1, float i1)
{
	float dx;
	float dy;
	float dz;
	float t;

	if (from->vz < NEAR_CLIP_Z && to->vz < NEAR_CLIP_Z)
		return;

	if (from->vz >= NEAR_CLIP_Z && to->vz >= NEAR_CLIP_Z)
	{
		clip_ptr->u = u1;
		clip_ptr->v = v1;
		clip_ptr->intensity = i1;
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

		clip_ptr->u = u0 - (u0 - u1) * t;
		clip_ptr->v = v0 - (v0 - v1) * t;
		clip_ptr->intensity = i0 - (i0 - i1) * t;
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

		clip_ptr->u = u1 - (u1 - u0) * t;
		clip_ptr->v = v1 - (v1 - v0) * t;
		clip_ptr->intensity = i1 - (i1 - i0) * t;
		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;
		clip_ptr++;

		clip_ptr->u = u1;
		clip_ptr->v = v1;
		clip_ptr->intensity = i1;
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points += 2;
		clip_ptr++;
	}
}

// [0x42e577] [D]
// ClipTestScale with texture coordinates, two more values (field_28, field_2c) and an
// intensity per end.
void ClipTestScaleUVWHIntensity(VERTEX *from, VERTEX *to, float u0, float v0, float w0, float h0, float i0, float u1, float v1, float w1, float h1, float i1)
{
	float dx;
	float dy;
	float dz;
	float t;

	if (from->vz < NEAR_CLIP_Z && to->vz < NEAR_CLIP_Z)
		return;

	if (from->vz >= NEAR_CLIP_Z && to->vz >= NEAR_CLIP_Z)
	{
		clip_ptr->u = u1;
		clip_ptr->v = v1;
		clip_ptr->field_28 = w1;
		clip_ptr->field_2c = h1;
		clip_ptr->intensity = i1;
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

		clip_ptr->u = u0 - (u0 - u1) * t;
		clip_ptr->v = v0 - (v0 - v1) * t;
		clip_ptr->field_28 = w0 - (w0 - w1) * t;
		clip_ptr->field_2c = h0 - (h0 - h1) * t;
		clip_ptr->intensity = i0 - (i0 - i1) * t;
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

		clip_ptr->u = u1 - (u1 - u0) * t;
		clip_ptr->v = v1 - (v1 - v0) * t;
		clip_ptr->field_28 = w1 - (w1 - w0) * t;
		clip_ptr->field_2c = h1 - (h1 - h0) * t;
		clip_ptr->intensity = i1 - (i1 - i0) * t;
		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;
		clip_ptr++;

		clip_ptr->u = u1;
		clip_ptr->v = v1;
		clip_ptr->field_28 = w1;
		clip_ptr->field_2c = h1;
		clip_ptr->intensity = i1;
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points += 2;
		clip_ptr++;
	}
}

// [0x42e937] [D]
// ClipTestScale with a colour per end.
void ClipTestScaleRGB(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float r1, float g1, float b1)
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
		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;
		clip_ptr++;

		clip_ptr->r = r1;
		clip_ptr->g = g1;
		clip_ptr->b = b1;
		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points += 2;
		clip_ptr++;
	}
}

// [0x42ec56] [D]
// ClipTestScale with a colour and texture coordinates per end.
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

// [0x42f016] [D]
// ClipTestScale with a colour, texture coordinates and two more values (field_28, field_2c)
// per end.
void ClipTestScaleRGBUVWHIntensity(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float w0, float h0, float r1, float g1, float b1, float u1, float v1, float w1, float h1)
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
		clip_ptr->field_28 = w1;
		clip_ptr->field_2c = h1;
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
		clip_ptr->field_28 = w0 - (w0 - w1) * t;
		clip_ptr->field_2c = h0 - (h0 - h1) * t;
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
		clip_ptr->field_28 = w1 - (w1 - w0) * t;
		clip_ptr->field_2c = h1 - (h1 - h0) * t;
		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = NEAR_CLIP_Z;
		clip_ptr++;

		// NOTE: field_28 and field_2c of the end point are not set (the original's)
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

// [0x42f456] [D]
// Clips the polygon edge from -> to against the far plane (z = far_clip), as ClipTestScale.
void FarClipTestScale(VERTEX *from, VERTEX *to)
{
	float dx;
	float dy;
	float dz;
	float t;

	if (from->vz > far_clip && to->vz > far_clip)
		return;

	if (from->vz <= far_clip && to->vz <= far_clip)
	{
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

		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = far_clip;
		clip_ptr++;

		clip_ptr->point.vx = to->vx;
		clip_ptr->point.vy = to->vy;
		clip_ptr->point.vz = to->vz;

		num_clip_poly_points += 2;
		clip_ptr++;
	}
}

// [0x42f694] [D]
void FarClipTestScaleUV(VERTEX *from, VERTEX *to, float u0, float v0, float u1, float v1)
{
	float dx;
	float dy;
	float dz;
	float t;

	if (from->vz > far_clip && to->vz > far_clip)
		return;

	if (from->vz <= far_clip && to->vz <= far_clip)
	{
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

		clip_ptr->u = u1 - (u1 - u0) * t;
		clip_ptr->v = v1 - (v1 - v0) * t;
		clip_ptr->point.vx = to->vx - dx * t;
		clip_ptr->point.vy = to->vy - dy * t;
		clip_ptr->point.vz = far_clip;
		clip_ptr++;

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

// [0x42fd28] [D]
// The draw function of the polygon types not drawn: skips the polygon.
// NOTE: IDA shows an int return (polyblock's old value left in eax); nothing uses it
void SkipDrawPOLY(int trans)
{
	polyblock += PolySizes[POLY_TYPE(polyblock)];
}

// [0x42fd49] [D]
void DrawPOLYF3(int trans)
{
	POLYF3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;

	poly = (POLYF3 *)polyblock;
	polyblock += sizeof(POLYF3);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v1);
	SetGlidePosition(&VertexC, v2);

	DrawGlideTriangleABC();
}

// [0x430199] [D]
// Quads are drawn as the triangles v0 v2 v1 and v0 v2 v3.
void DrawPOLYF4(int trans)
{
	POLYF4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;

	poly = (POLYF4 *)polyblock;
	polyblock += sizeof(POLYF4);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);
	v3 = GetVertex(poly->v3, VertexRotatePers);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v2);
	SetGlidePosition(&VertexC, v1);
	DrawGlideTriangleABC();

	SetGlidePosition(&VertexC, v3);
	DrawGlideTriangleABC();
}

// [0x4306e4] [D]
void DrawPOLYG3(int trans)
{
	POLYG3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;

	poly = (POLYG3 *)polyblock;
	polyblock += sizeof(POLYG3);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	SetColor(&VertexA, poly->r0, poly->g0, poly->b0);
	SetColor(&VertexB, poly->r1, poly->g1, poly->b1);
	SetColor(&VertexC, poly->r2, poly->g2, poly->b2);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v1);
	SetGlidePosition(&VertexC, v2);

	DrawGlideTriangleABC();
}

// [0x430b36] [D]
void DrawPOLYG4(int trans)
{
	POLYG4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;

	poly = (POLYG4 *)polyblock;
	polyblock += sizeof(POLYG4);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);
	v3 = GetVertex(poly->v3, VertexRotatePers);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	// NOTE: the colours of v1 and v2 are swapped and v3's is not used (the original's)
	SetColor(&VertexA, poly->r0, poly->g0, poly->b0);
	SetColor(&VertexB, poly->r1, poly->g1, poly->b1);
	SetColor(&VertexC, poly->r2, poly->g2, poly->b2);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v2);
	SetGlidePosition(&VertexC, v1);
	DrawGlideTriangleABC();

	SetGlidePosition(&VertexC, v3);
	DrawGlideTriangleABC();
}

// [0x431083] [D]
void DrawPOLYFT3(int trans)
{
	POLYFT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;

	poly = (POLYFT3 *)polyblock;
	polyblock += sizeof(POLYFT3);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v1);
	SetGlidePosition(&VertexC, v2);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s1, poly->t1);
	SetTexCoord(&VertexC, poly->s2, poly->t2);

	DrawGlideTriangleABC();
}

// [0x431586] [D]
void DrawPOLYFT4(int trans)
{
	POLYFT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;

	poly = (POLYFT4 *)polyblock;
	polyblock += sizeof(POLYFT4);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);
	v3 = GetVertex(poly->v3, VertexRotatePers);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v2);
	SetGlidePosition(&VertexC, v1);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s2, poly->t2);
	SetTexCoord(&VertexC, poly->s1, poly->t1);
	DrawGlideTriangleABC();

	SetGlidePosition(&VertexC, v3);
	SetTexCoord(&VertexC, poly->s3, poly->t3);
	DrawGlideTriangleABC();
}

// [0x431ba9] [D]
void DrawPOLYGT3(int trans)
{
	POLYGT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;

	poly = (POLYGT3 *)polyblock;
	polyblock += sizeof(POLYGT3);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	SetColor(&VertexA, poly->r0, poly->g0, poly->b0);
	SetColor(&VertexB, poly->r1, poly->g1, poly->b1);
	SetColor(&VertexC, poly->r2, poly->g2, poly->b2);

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v1);
	SetGlidePosition(&VertexC, v2);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s1, poly->t1);
	SetTexCoord(&VertexC, poly->s2, poly->t2);

	DrawGlideTriangleABC();
}

// [0x4320ae] [D]
void DrawPOLYGT4(int trans)
{
	POLYGT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;

	poly = (POLYGT4 *)polyblock;
	polyblock += sizeof(POLYGT4);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);
	v3 = GetVertex(poly->v3, VertexRotatePers);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	SetColor(&VertexA, poly->r0, poly->g0, poly->b0);
	SetColor(&VertexB, poly->r2, poly->g2, poly->b2);
	SetColor(&VertexC, poly->r1, poly->g1, poly->b1);

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v2);
	SetGlidePosition(&VertexC, v1);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s2, poly->t2);
	SetTexCoord(&VertexC, poly->s1, poly->t1);
	DrawGlideTriangleABC();

	SetGlidePosition(&VertexC, v3);
	SetTexCoord(&VertexC, poly->s3, poly->t3);
	SetColor(&VertexC, poly->r3, poly->g3, poly->b3);
	DrawGlideTriangleABC();
}

// [0x4326f6] [D]
// The _LIT polygons scale their colour by the light intensity of their normal (DrawObject)
// or of each point normal (G, GT), plus the lamps (FT, GT).
void DrawPOLYF3_LIT(int trans)
{
	POLYF3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	float li;

	poly = (POLYF3LIT *)polyblock;
	polyblock += sizeof(POLYF3LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v1);
	SetGlidePosition(&VertexC, v2);

	DrawGlideTriangleABC();
}

// [0x432b71] [D]
void DrawPOLYF4_LIT(int trans)
{
	POLYF4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	float li;

	poly = (POLYF4LIT *)polyblock;
	polyblock += sizeof(POLYF4LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);
	v3 = GetVertex(poly->v3, VertexRotatePers);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v2);
	SetGlidePosition(&VertexC, v1);
	DrawGlideTriangleABC();

	SetGlidePosition(&VertexC, v3);
	DrawGlideTriangleABC();
}

// [0x4330e7] [D]
void DrawPOLYG3_LIT(int trans)
{
	POLYG3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	float li;

	poly = (POLYG3LIT *)polyblock;
	polyblock += sizeof(POLYG3LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	li = conv_point_normals[poly->pn0];
	SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

	li = conv_point_normals[poly->pn1];
	SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

	li = conv_point_normals[poly->pn2];
	SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v1);
	SetGlidePosition(&VertexC, v2);

	DrawGlideTriangleABC();
}

// [0x433587] [D]
void DrawPOLYG4_LIT(int trans)
{
	POLYG4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	float li;

	poly = (POLYG4LIT *)polyblock;
	polyblock += sizeof(POLYG4LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);
	v3 = GetVertex(poly->v3, VertexRotatePers);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	li = conv_point_normals[poly->pn0];
	SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

	li = conv_point_normals[poly->pn2];
	SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

	li = conv_point_normals[poly->pn1];
	SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v2);
	SetGlidePosition(&VertexC, v1);
	DrawGlideTriangleABC();

	SetGlidePosition(&VertexC, v3);

	li = conv_point_normals[poly->pn3];
	SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

	DrawGlideTriangleABC();
}

// [0x433b56] [D]
void DrawPOLYFT3_LIT(int trans)
{
	POLYFT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	float li;
	float r;
	float g;
	float b;

	poly = (POLYFT3LIT *)polyblock;
	polyblock += sizeof(POLYFT3LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	li = light_intensity[poly->normal];

	r = li * poly->r;
	g = li * poly->g;
	b = li * poly->b;

	if (num_potential_lamps)
	{
		AddLampLight(&VertexA, v0->tx, v0->ty, v0->vz, r, g, b);
		AddLampLight(&VertexB, v1->tx, v1->ty, v1->vz, r, g, b);
		AddLampLight(&VertexC, v2->tx, v2->ty, v2->vz, r, g, b);
	}
	else
	{
		SetColor(&VertexA, r, g, b);
		SetColor(&VertexB, r, g, b);
		SetColor(&VertexC, r, g, b);
	}

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v1);
	SetGlidePosition(&VertexC, v2);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s1, poly->t1);
	SetTexCoord(&VertexC, poly->s2, poly->t2);

	DrawGlideTriangleABC();
}

// [0x4344bc] [D]
void DrawPOLYFT4_LIT(int trans)
{
	POLYFT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	float li;
	float r;
	float g;
	float b;

	poly = (POLYFT4LIT *)polyblock;
	polyblock += sizeof(POLYFT4LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);
	v3 = GetVertex(poly->v3, VertexRotatePers);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	li = light_intensity[poly->normal];

	r = li * poly->r;
	g = li * poly->g;
	b = li * poly->b;

	if (num_potential_lamps)
	{
		AddLampLight(&VertexA, v0->tx, v0->ty, v0->vz, r, g, b);
		AddLampLight(&VertexB, v2->tx, v2->ty, v2->vz, r, g, b);
		AddLampLight(&VertexC, v1->tx, v1->ty, v1->vz, r, g, b);
	}
	else
	{
		SetColor(&VertexA, r, g, b);
		SetColor(&VertexB, r, g, b);
		SetColor(&VertexC, r, g, b);
	}

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v2);
	SetGlidePosition(&VertexC, v1);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s2, poly->t2);
	SetTexCoord(&VertexC, poly->s1, poly->t1);
	DrawGlideTriangleABC();

	if (num_potential_lamps)
		AddLampLight(&VertexC, v3->tx, v3->ty, v3->vz, r, g, b);

	SetGlidePosition(&VertexC, v3);
	SetTexCoord(&VertexC, poly->s3, poly->t3);
	DrawGlideTriangleABC();
}

// [0x4351c8] [D]
// With gShinyType (DrawCarModel) also queues the car shine of the polygon; type 2 draws only
// the shine.
void DrawPOLYGT3_LIT(int trans)
{
	POLYGT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	float li;

	poly = (POLYGT3LIT *)polyblock;
	polyblock += sizeof(POLYGT3LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->tx, v0->ty, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->tx, v1->ty, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->tx, v2->ty, v2->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);
	}

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v1);
	SetGlidePosition(&VertexC, v2);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s1, poly->t1);
	SetTexCoord(&VertexC, poly->s2, poly->t2);

	if (gShinyType != 2)
		DrawGlideTriangleABC();

	if (gShinyType)
	{
		SetShine(&VertexA, poly->pn0);
		SetShine(&VertexB, poly->pn1);
		SetShine(&VertexC, poly->pn2);

		AddCarShine(&VertexA, &VertexB, &VertexC, do_clipping ? 1 : 0);
	}
}

// [0x435eae] [D]
void DrawPOLYGT4_LIT(int trans)
{
	POLYGT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	float li;

	poly = (POLYGT4LIT *)polyblock;
	polyblock += sizeof(POLYGT4LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers);
	v1 = GetVertex(poly->v1, VertexRotatePers);
	v2 = GetVertex(poly->v2, VertexRotatePers);
	v3 = GetVertex(poly->v3, VertexRotatePers);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->tx, v0->ty, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexB, v2->tx, v2->ty, v2->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexC, v1->tx, v1->ty, v1->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);
	}

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetGlidePosition(&VertexA, v0);
	SetGlidePosition(&VertexB, v2);
	SetGlidePosition(&VertexC, v1);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s2, poly->t2);
	SetTexCoord(&VertexC, poly->s1, poly->t1);

	if (gShinyType != 2)
		DrawGlideTriangleABC();

	SetGlidePosition(&VertexC, v3);
	SetTexCoord(&VertexC, poly->s3, poly->t3);

	li = conv_point_normals[poly->pn3];

	if (num_potential_lamps)
		AddLampLight(&VertexC, v3->tx, v3->ty, v3->vz, li * poly->r, li * poly->g, li * poly->b);
	else
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

	if (gShinyType != 2)
		DrawGlideTriangleABC();

	if (gShinyType)
	{
		// NOTE: VertexC keeps v3's z for the first shine triangle (the original's)
		VertexC.x = v1->vx;
		VertexC.y = v1->vy;
		VertexC.oow = v1->oow;

		SetShine(&VertexA, poly->pn0);
		SetShine(&VertexB, poly->pn2);
		SetShine(&VertexC, poly->pn1);

		AddCarShine(&VertexA, &VertexB, &VertexC, do_clipping ? 1 : 0);

		VertexC.x = v3->vx;
		VertexC.y = v3->vy;
		VertexC.oow = v3->oow;

		SetTexCoord(&VertexC, (float)stru_11D9060[poly->pn3].field_0, (float)stru_11D9060[poly->pn3].field_1);

		AddCarShine(&VertexA, &VertexB, &VertexC, do_clipping ? 1 : 0);
	}
}

// [0x437020] [D]
// The near clipped polygons (the object crosses z = NEAR_CLIP_Z): the vertices are rotated
// only, the polygon clipped (ClipTestScale*) and the points projected here.
void DrawClippedPOLYF3(int trans)
{
	POLYF3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYF3 *)polyblock;
	polyblock += sizeof(POLYF3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScale(v0, v1);
	ClipTestScale(v1, v2);
	ClipTestScale(v2, v0);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_GLIDE);
}

// [0x4378e9] [D]
void DrawClippedPOLYF4(int trans)
{
	POLYF4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYF4 *)polyblock;
	polyblock += sizeof(POLYF4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScale(v0, v1);
	ClipTestScale(v1, v2);
	ClipTestScale(v2, v3);
	ClipTestScale(v3, v0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5 | CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_GLIDE);
}

// [0x438694] [D]
void DrawClippedPOLYG3(int trans)
{
	POLYG3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYG3 *)polyblock;
	polyblock += sizeof(POLYG3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleRGB(v1, v2, poly->r1, poly->g1, poly->b1, poly->r2, poly->g2, poly->b2);
	ClipTestScaleRGB(v2, v0, poly->r2, poly->g2, poly->b2, poly->r0, poly->g0, poly->b0);
	ClipTestScaleRGB(v0, v1, poly->r0, poly->g0, poly->b0, poly->r1, poly->g1, poly->b1);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_RGB_BUG | CLIP_GLIDE);
}

// [0x439097] [D]
void DrawClippedPOLYG4(int trans)
{
	POLYG4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYG4 *)polyblock;
	polyblock += sizeof(POLYG4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleRGB(v3, v0, poly->r3, poly->g3, poly->b3, poly->r0, poly->g0, poly->b0);
	ClipTestScaleRGB(v0, v1, poly->r0, poly->g0, poly->b0, poly->r1, poly->g1, poly->b1);
	ClipTestScaleRGB(v1, v2, poly->r1, poly->g1, poly->b1, poly->r2, poly->g2, poly->b2);
	ClipTestScaleRGB(v2, v3, poly->r2, poly->g2, poly->b2, poly->r3, poly->g3, poly->b3);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5 | CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_GLIDE);
}

// [0x43a0b2] [D]
void DrawClippedPOLYFT3(int trans)
{
	POLYFT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYFT3 *)polyblock;
	polyblock += sizeof(POLYFT3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	ClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	ClipTestScaleUV(v2, v0, poly->s2, poly->t2, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_UV | CLIP_GLIDE);
}

// [0x43ab2e] [D]
void DrawClippedPOLYFT4(int trans)
{
	POLYFT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYFT4 *)polyblock;
	polyblock += sizeof(POLYFT4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	ClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	ClipTestScaleUV(v2, v3, poly->s2, poly->t2, poly->s3, poly->t3);
	ClipTestScaleUV(v3, v0, poly->s3, poly->t3, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5 | CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_UV | CLIP_GLIDE);
}

// [0x43bb8b] [D]
void DrawClippedPOLYGT3(int trans)
{
	POLYGT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYGT3 *)polyblock;
	polyblock += sizeof(POLYGT3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleRGBUV(v1, v2, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2);
	ClipTestScaleRGBUV(v2, v0, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0);
	ClipTestScaleRGBUV(v0, v1, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV | CLIP_RGB_BUG | CLIP_GLIDE);
}

// [0x43c741] [D]
void DrawClippedPOLYGT4(int trans)
{
	POLYGT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYGT4 *)polyblock;
	polyblock += sizeof(POLYGT4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleRGBUV(v3, v0, poly->r3, poly->g3, poly->b3, poly->s3, poly->t3, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0);
	ClipTestScaleRGBUV(v0, v1, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1);
	ClipTestScaleRGBUV(v1, v2, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2);
	ClipTestScaleRGBUV(v2, v3, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2, poly->r3, poly->g3, poly->b3, poly->s3, poly->t3);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5 | CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV | CLIP_GLIDE);
}

// [0x43da20] [D]
void DrawClippedPOLYF3_LIT(int trans)
{
	POLYF3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYF3LIT *)polyblock;
	polyblock += sizeof(POLYF3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScale(v0, v1);
	ClipTestScale(v1, v2);
	ClipTestScale(v2, v0);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, CLIP_GLIDE);
}

// [0x43e34b] [D]
void DrawClippedPOLYF4_LIT(int trans)
{
	POLYF4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYF4LIT *)polyblock;
	polyblock += sizeof(POLYF4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScale(v0, v1);
	ClipTestScale(v1, v2);
	ClipTestScale(v2, v3);
	ClipTestScale(v3, v0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, CLIP_GLIDE);
}

// [0x43f1a5] [D]
void DrawClippedPOLYG3_LIT(int trans)
{
	POLYG3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;
	int i;

	poly = (POLYG3LIT *)polyblock;
	polyblock += sizeof(POLYG3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleIntensity(v1, v2, conv_point_normals[poly->pn1], conv_point_normals[poly->pn2]);
	ClipTestScaleIntensity(v2, v0, conv_point_normals[poly->pn2], conv_point_normals[poly->pn0]);
	ClipTestScaleIntensity(v0, v1, conv_point_normals[poly->pn0], conv_point_normals[poly->pn1]);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	// NOTE: the original computes each draw vertex's colour from the point's intensity
	// directly; the colours go through clip_poly_info here
	for (i = 0; i < count; i++)
	{
		clip_poly_info[i].r = poly->r * clip_poly_info[i].intensity;
		clip_poly_info[i].g = poly->g * clip_poly_info[i].intensity;
		clip_poly_info[i].b = poly->b * clip_poly_info[i].intensity;
	}

	DrawClipFan(scr, count, CLIP_RGB | CLIP_GLIDE);
}

// [0x43fb77] [D]
void DrawClippedPOLYG4_LIT(int trans)
{
	POLYG4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;
	int i;

	poly = (POLYG4LIT *)polyblock;
	polyblock += sizeof(POLYG4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleIntensity(v3, v0, conv_point_normals[poly->pn3], conv_point_normals[poly->pn0]);
	ClipTestScaleIntensity(v0, v1, conv_point_normals[poly->pn0], conv_point_normals[poly->pn1]);
	ClipTestScaleIntensity(v1, v2, conv_point_normals[poly->pn1], conv_point_normals[poly->pn2]);
	ClipTestScaleIntensity(v2, v3, conv_point_normals[poly->pn2], conv_point_normals[poly->pn3]);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	// NOTE: as in DrawClippedPOLYG3_LIT
	for (i = 0; i < count; i++)
	{
		clip_poly_info[i].r = poly->r * clip_poly_info[i].intensity;
		clip_poly_info[i].g = poly->g * clip_poly_info[i].intensity;
		clip_poly_info[i].b = poly->b * clip_poly_info[i].intensity;
	}

	DrawClipFan(scr, count, CLIP_RGB | CLIP_GLIDE);
}

// [0x440af5] [D]
// With lamps the colour of each vertex goes through the clipping, else all are the same.
void DrawClippedPOLYFT3_LIT(int trans)
{
	POLYFT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	float r;
	float g;
	float b;
	int count;

	poly = (POLYFT3LIT *)polyblock;
	polyblock += sizeof(POLYFT3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	li = light_intensity[poly->normal];

	r = li * poly->r;
	g = li * poly->g;
	b = li * poly->b;

	if (num_potential_lamps)
	{
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, r, g, b);
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, r, g, b);
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, r, g, b);

		ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
		ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
		ClipTestScaleRGBUV(v2, v0, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
	}
	else
	{
		SetColor(&VertexA, r, g, b);
		SetColor(&VertexB, r, g, b);
		SetColor(&VertexC, r, g, b);

		ClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
		ClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
		ClipTestScaleUV(v2, v0, poly->s2, poly->t2, poly->s0, poly->t0);
	}

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, (num_potential_lamps ? CLIP_RGB | CLIP_UV : CLIP_UV) | CLIP_GLIDE);
}

// [0x441d25] [D]
void DrawClippedPOLYFT4_LIT(int trans)
{
	POLYFT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	GrVertex light3;
	float li;
	float r;
	float g;
	float b;
	int count;

	poly = (POLYFT4LIT *)polyblock;
	polyblock += sizeof(POLYFT4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	li = light_intensity[poly->normal];

	r = li * poly->r;
	g = li * poly->g;
	b = li * poly->b;

	if (num_potential_lamps)
	{
		// NOTE: the original keeps v3's colour in unnamed globals (0xb9b59c ...)
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, r, g, b);
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, r, g, b);
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, r, g, b);
		AddLampLight(&light3, v3->vx, v3->vy, v3->vz, r, g, b);

		ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
		ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
		ClipTestScaleRGBUV(v2, v3, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, light3.r, light3.g, light3.b, poly->s3, poly->t3);
		ClipTestScaleRGBUV(v3, v0, light3.r, light3.g, light3.b, poly->s3, poly->t3, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
	}
	else
	{
		SetColor(&VertexA, r, g, b);
		SetColor(&VertexB, r, g, b);
		SetColor(&VertexC, r, g, b);

		ClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
		ClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
		ClipTestScaleUV(v2, v3, poly->s2, poly->t2, poly->s3, poly->t3);
		ClipTestScaleUV(v3, v0, poly->s3, poly->t3, poly->s0, poly->t0);
	}

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, (num_potential_lamps ? CLIP_RGB | CLIP_UV : CLIP_UV) | CLIP_GLIDE);
}

// [0x44382b] [D]
// The colour of each vertex goes through the clipping, and with gShinyType the shine texture
// u, v too (as field_28, field_2c).
void DrawClippedPOLYGT3_LIT(int trans)
{
	POLYGT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYGT3LIT *)polyblock;
	polyblock += sizeof(POLYGT3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);
	}

	if (gShinyType)
	{
		ClipTestScaleRGBUVWHIntensity(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, SHINE_U(poly->pn1), SHINE_V(poly->pn1),
			VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, SHINE_U(poly->pn2), SHINE_V(poly->pn2));
		ClipTestScaleRGBUVWHIntensity(v2, v0, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, SHINE_U(poly->pn2), SHINE_V(poly->pn2),
			VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, SHINE_U(poly->pn0), SHINE_V(poly->pn0));
		ClipTestScaleRGBUVWHIntensity(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, SHINE_U(poly->pn0), SHINE_V(poly->pn0),
			VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, SHINE_U(poly->pn1), SHINE_V(poly->pn1));
	}
	else
	{
		ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
		ClipTestScaleRGBUV(v2, v0, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
		ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
	}

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetClipVertex(&VertexA, scr, 0, CLIP_RGB | CLIP_UV | CLIP_GLIDE);

	if (count == 3)
	{
		SetClipVertex(&VertexB, scr, 1, CLIP_RGB | CLIP_UV | CLIP_GLIDE);
		SetClipVertex(&VertexC, scr, 2, CLIP_RGB | CLIP_UV | CLIP_GLIDE);

		if (gShinyType != 2)
			guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

		if (gShinyType)
		{
			SetClipShine(&shine_vertex_a, &VertexA, scr, 0);
			SetClipShine(&shine_vertex_b, &VertexB, scr, 1);
			SetClipShine(&shine_vertex_c, &VertexC, scr, 2);

			AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
		}

		return;
	}

	SetClipVertex(&VertexB, scr, 2, CLIP_RGB | CLIP_UV | CLIP_GLIDE);
	SetClipVertex(&VertexC, scr, 1, CLIP_RGB | CLIP_UV | CLIP_GLIDE);

	if (gShinyType != 2)
		guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	if (gShinyType)
	{
		SetClipShine(&shine_vertex_a, &VertexA, scr, 0);
		SetClipShine(&shine_vertex_b, &VertexB, scr, 2);
		SetClipShine(&shine_vertex_c, &VertexC, scr, 1);

		AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
	}

	SetClipVertex(&VertexC, scr, 3, CLIP_RGB | CLIP_UV | CLIP_GLIDE);

	if (gShinyType != 2)
		guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	if (gShinyType)
	{
		SetClipShine(&shine_vertex_c, &VertexC, scr, 3);
		AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
	}
}

// [0x445030] [D]
void DrawClippedPOLYGT4_LIT(int trans)
{
	POLYGT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	GrVertex light3;
	float li;
	int count;

	poly = (POLYGT4LIT *)polyblock;
	polyblock += sizeof(POLYGT4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	// NOTE: the original keeps v3's colour in unnamed globals (0xb9b59c ...)
	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn3];
		AddLampLight(&light3, v3->vx, v3->vy, v3->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn3];
		SetColor(&light3, poly->r * li, poly->g * li, poly->b * li);
	}

	if (gShinyType)
	{
		ClipTestScaleRGBUVWHIntensity(v3, v0, light3.r, light3.g, light3.b, poly->s3, poly->t3, SHINE_U(poly->pn3), SHINE_V(poly->pn3),
			VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, SHINE_U(poly->pn0), SHINE_V(poly->pn0));
		ClipTestScaleRGBUVWHIntensity(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, SHINE_U(poly->pn0), SHINE_V(poly->pn0),
			VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, SHINE_U(poly->pn1), SHINE_V(poly->pn1));
		ClipTestScaleRGBUVWHIntensity(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, SHINE_U(poly->pn1), SHINE_V(poly->pn1),
			VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, SHINE_U(poly->pn2), SHINE_V(poly->pn2));
		ClipTestScaleRGBUVWHIntensity(v2, v3, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, SHINE_U(poly->pn2), SHINE_V(poly->pn2),
			light3.r, light3.g, light3.b, poly->s3, poly->t3, SHINE_U(poly->pn3), SHINE_V(poly->pn3));
	}
	else
	{
		ClipTestScaleRGBUV(v3, v0, light3.r, light3.g, light3.b, poly->s3, poly->t3, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
		ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
		ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
		ClipTestScaleRGBUV(v2, v3, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, light3.r, light3.g, light3.b, poly->s3, poly->t3);
	}

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetClipVertex(&VertexA, scr, 0, CLIP_RGB | CLIP_UV | CLIP_GLIDE);

	if (count == 3)
	{
		SetClipVertex(&VertexB, scr, 1, CLIP_RGB | CLIP_UV | CLIP_GLIDE);
		SetClipVertex(&VertexC, scr, 2, CLIP_RGB | CLIP_UV | CLIP_GLIDE);

		if (gShinyType != 2)
			guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

		if (gShinyType)
		{
			SetClipShine(&shine_vertex_a, &VertexA, scr, 0);
			SetClipShine(&shine_vertex_b, &VertexB, scr, 1);
			SetClipShine(&shine_vertex_c, &VertexC, scr, 2);

			AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
		}

		return;
	}

	SetClipVertex(&VertexB, scr, 2, CLIP_RGB | CLIP_UV | CLIP_GLIDE);
	SetClipVertex(&VertexC, scr, 1, CLIP_RGB | CLIP_UV | CLIP_GLIDE);

	if (gShinyType != 2)
		guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	if (gShinyType)
	{
		SetClipShine(&shine_vertex_a, &VertexA, scr, 0);
		SetClipShine(&shine_vertex_b, &VertexB, scr, 2);
		SetClipShine(&shine_vertex_c, &VertexC, scr, 1);

		AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
	}

	SetClipVertex(&VertexC, scr, 3, CLIP_RGB | CLIP_UV | CLIP_GLIDE);

	if (gShinyType != 2)
		guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	if (gShinyType)
	{
		SetClipShine(&shine_vertex_c, &VertexC, scr, 3);
		AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
	}

	if (count == 5)
	{
		SetClipVertex(&VertexB, scr, 4, CLIP_RGB | CLIP_UV | CLIP_GLIDE);

		if (gShinyType != 2)
			guDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

		if (gShinyType)
		{
			SetClipShine(&shine_vertex_b, &VertexB, scr, 4);
			AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
		}
	}
}

// [0x4473fa] [D]
// The far clipped polygons (the object crosses far_clip), as the near clipped ones.
void DrawFarClippedPOLYF3(int trans)
{
	POLYF3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYF3 *)polyblock;
	polyblock += sizeof(POLYF3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScale(v0, v1);
	FarClipTestScale(v1, v2);
	FarClipTestScale(v2, v0);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_GLIDE);
}

// [0x447cc3] [D]
void DrawFarClippedPOLYF4(int trans)
{
	POLYF4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYF4 *)polyblock;
	polyblock += sizeof(POLYF4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScale(v0, v1);
	FarClipTestScale(v1, v2);
	FarClipTestScale(v2, v3);
	FarClipTestScale(v3, v0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5 | CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_GLIDE);
}

// [0x448a6e] [D]
void DrawFarClippedPOLYF3_LIT(int trans)
{
	POLYF3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYF3LIT *)polyblock;
	polyblock += sizeof(POLYF3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScale(v0, v1);
	FarClipTestScale(v1, v2);
	FarClipTestScale(v2, v0);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, CLIP_GLIDE);
}

// [0x449399] [D]
void DrawFarClippedPOLYF4_LIT(int trans)
{
	POLYF4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYF4LIT *)polyblock;
	polyblock += sizeof(POLYF4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScale(v0, v1);
	FarClipTestScale(v1, v2);
	FarClipTestScale(v2, v3);
	FarClipTestScale(v3, v0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_GLIDE);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, CLIP_GLIDE);
}

// [0x44a1f3] [D]
void DrawFarClippedPOLYFT3(int trans)
{
	POLYFT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYFT3 *)polyblock;
	polyblock += sizeof(POLYFT3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	FarClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	FarClipTestScaleUV(v2, v0, poly->s2, poly->t2, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_UV | CLIP_GLIDE);
}

// [0x44ac6f] [D]
void DrawFarClippedPOLYFT4(int trans)
{
	POLYFT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYFT4 *)polyblock;
	polyblock += sizeof(POLYFT4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	FarClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	FarClipTestScaleUV(v2, v3, poly->s2, poly->t2, poly->s3, poly->t3);
	FarClipTestScaleUV(v3, v0, poly->s3, poly->t3, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_UV | CLIP_GLIDE);
}

// [0x44bcbd] [D]
void DrawFarClippedPOLYGT3(int trans)
{
	POLYGT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYGT3 *)polyblock;
	polyblock += sizeof(POLYGT3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleRGBUV(v1, v2, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2);
	FarClipTestScaleRGBUV(v2, v0, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0);
	FarClipTestScaleRGBUV(v0, v1, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV | CLIP_RGB_BUG | CLIP_GLIDE);
}

// [0x44c873] [D]
void DrawFarClippedPOLYGT4(int trans)
{
	POLYGT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYGT4 *)polyblock;
	polyblock += sizeof(POLYGT4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleRGBUV(v3, v0, poly->r3, poly->g3, poly->b3, poly->s3, poly->t3, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0);
	FarClipTestScaleRGBUV(v0, v1, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1);
	FarClipTestScaleRGBUV(v1, v2, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2);
	FarClipTestScaleRGBUV(v2, v3, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2, poly->r3, poly->g3, poly->b3, poly->s3, poly->t3);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5 | CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV | CLIP_GLIDE);
}

// [0x44db52] [D]
void DrawFarClippedPOLYFT3_LIT(int trans)
{
	POLYFT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYFT3LIT *)polyblock;
	polyblock += sizeof(POLYFT3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	FarClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	FarClipTestScaleUV(v2, v0, poly->s2, poly->t2, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, CLIP_UV | CLIP_GLIDE);
}

// [0x44e630] [D]
void DrawFarClippedPOLYFT4_LIT(int trans)
{
	POLYFT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYFT4LIT *)polyblock;
	polyblock += sizeof(POLYFT4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	FarClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	FarClipTestScaleUV(v2, v3, poly->s2, poly->t2, poly->s3, poly->t3);
	FarClipTestScaleUV(v3, v0, poly->s3, poly->t3, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, CLIP_UV | CLIP_GLIDE);
}

// [0x44f741] [D]
void DrawFarClippedPOLYGT3_LIT(int trans)
{
	POLYGT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYGT3LIT *)polyblock;
	polyblock += sizeof(POLYGT3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);
	}

	FarClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
	FarClipTestScaleRGBUV(v2, v0, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
	FarClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);

	count = ProjectClipPoly(scr, CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV | CLIP_GLIDE);
}

// [0x450a78] [D]
void DrawFarClippedPOLYGT4_LIT(int trans)
{
	POLYGT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	GrVertex light3;
	float li;
	int count;

	poly = (POLYGT4LIT *)polyblock;
	polyblock += sizeof(POLYGT4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	// NOTE: the original keeps v3's colour in unnamed globals (0xb9b59c ...)
	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn3];
		AddLampLight(&light3, v3->vx, v3->vy, v3->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn3];
		SetColor(&light3, poly->r * li, poly->g * li, poly->b * li);
	}

	// NOTE: clipped against the near plane, not the far one (the original's)
	ClipTestScaleRGBUV(v3, v0, light3.r, light3.g, light3.b, poly->s3, poly->t3, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
	ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
	ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
	ClipTestScaleRGBUV(v2, v3, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, light3.r, light3.g, light3.b, poly->s3, poly->t3);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_GLIDE);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV | CLIP_GLIDE);
}

// [0x452897] [D]
void d3dDrawPolyF3(int trans)
{
	POLYF3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;

	poly = (POLYF3 *)polyblock;
	polyblock += sizeof(POLYF3);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v1);
	SetPosition(&VertexC, v2);

	DrawTriangleABC();
}

// [0x452d1c] [D]
// Quads are drawn as the triangles v0 v2 v1 and v0 v2 v3.
void d3dDrawPolyF4(int trans)
{
	POLYF4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;

	poly = (POLYF4 *)polyblock;
	polyblock += sizeof(POLYF4);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);
	v3 = GetVertex(poly->v3, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v2);
	SetPosition(&VertexC, v1);
	DrawTriangleABC();

	SetPosition(&VertexC, v3);
	DrawTriangleABC();
}

// [0x4532ae] [D]
void d3dDrawPolyG3(int trans)
{
	POLYG3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;

	poly = (POLYG3 *)polyblock;
	polyblock += sizeof(POLYG3);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	SetColor(&VertexA, poly->r0, poly->g0, poly->b0);
	SetColor(&VertexB, poly->r1, poly->g1, poly->b1);
	SetColor(&VertexC, poly->r2, poly->g2, poly->b2);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v1);
	SetPosition(&VertexC, v2);

	DrawTriangleABC();
}

// [0x453735] [D]
void d3dDrawPolyG4(int trans)
{
	POLYG4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;

	poly = (POLYG4 *)polyblock;
	polyblock += sizeof(POLYG4);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);
	v3 = GetVertex(poly->v3, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	// NOTE: the colours of v1 and v2 are swapped and v3's is not used (the original's)
	SetColor(&VertexA, poly->r0, poly->g0, poly->b0);
	SetColor(&VertexB, poly->r1, poly->g1, poly->b1);
	SetColor(&VertexC, poly->r2, poly->g2, poly->b2);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v2);
	SetPosition(&VertexC, v1);
	DrawTriangleABC();

	SetPosition(&VertexC, v3);
	DrawTriangleABC();
}

// [0x453cc9] [D]
void d3dDrawPolyFT3(int trans)
{
	POLYFT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;

	poly = (POLYFT3 *)polyblock;
	polyblock += sizeof(POLYFT3);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v1);
	SetPosition(&VertexC, v2);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s1, poly->t1);
	SetTexCoord(&VertexC, poly->s2, poly->t2);

	DrawTriangleABC();
}

// [0x454201] [D]
void d3dDrawPolyFT4(int trans)
{
	POLYFT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;

	poly = (POLYFT4 *)polyblock;
	polyblock += sizeof(POLYFT4);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);
	v3 = GetVertex(poly->v3, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v2);
	SetPosition(&VertexC, v1);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s2, poly->t2);
	SetTexCoord(&VertexC, poly->s1, poly->t1);
	DrawTriangleABC();

	SetPosition(&VertexC, v3);
	SetTexCoord(&VertexC, poly->s3, poly->t3);
	DrawTriangleABC();
}

// [0x45486c] [D]
void d3dDrawPolyGT3(int trans)
{
	POLYGT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;

	poly = (POLYGT3 *)polyblock;
	polyblock += sizeof(POLYGT3);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	SetColor(&VertexA, poly->r0, poly->g0, poly->b0);
	SetColor(&VertexB, poly->r1, poly->g1, poly->b1);
	SetColor(&VertexC, poly->r2, poly->g2, poly->b2);

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v1);
	SetPosition(&VertexC, v2);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s1, poly->t1);
	SetTexCoord(&VertexC, poly->s2, poly->t2);

	DrawTriangleABC();
}

// [0x454da6] [D]
void d3dDrawPolyGT4(int trans)
{
	POLYGT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;

	poly = (POLYGT4 *)polyblock;
	polyblock += sizeof(POLYGT4);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);
	v3 = GetVertex(poly->v3, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	SetColor(&VertexA, poly->r0, poly->g0, poly->b0);
	SetColor(&VertexB, poly->r2, poly->g2, poly->b2);
	SetColor(&VertexC, poly->r1, poly->g1, poly->b1);

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v2);
	SetPosition(&VertexC, v1);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s2, poly->t2);
	SetTexCoord(&VertexC, poly->s1, poly->t1);
	DrawTriangleABC();

	SetPosition(&VertexC, v3);
	SetTexCoord(&VertexC, poly->s3, poly->t3);
	SetColor(&VertexC, poly->r3, poly->g3, poly->b3);
	DrawTriangleABC();
}

// [0x455436] [D]
// The _LIT polygons scale their colour by the light intensity of their normal (DrawObject)
// or of each point normal (G, GT), plus the lamps (FT, GT).
void d3dDrawPolyF3_LIT(int trans)
{
	POLYF3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	float li;

	poly = (POLYF3LIT *)polyblock;
	polyblock += sizeof(POLYF3LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v1);
	SetPosition(&VertexC, v2);

	DrawTriangleABC();
}

// [0x4558e6] [D]
void d3dDrawPolyF4_LIT(int trans)
{
	POLYF4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	float li;

	poly = (POLYF4LIT *)polyblock;
	polyblock += sizeof(POLYF4LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);
	v3 = GetVertex(poly->v3, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v2);
	SetPosition(&VertexC, v1);
	DrawTriangleABC();

	SetPosition(&VertexC, v3);
	DrawTriangleABC();
}

// [0x455ea3] [D]
void d3dDrawPolyG3_LIT(int trans)
{
	POLYG3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	float li;

	poly = (POLYG3LIT *)polyblock;
	polyblock += sizeof(POLYG3LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	li = conv_point_normals[poly->pn0];
	SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

	li = conv_point_normals[poly->pn1];
	SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

	li = conv_point_normals[poly->pn2];
	SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v1);
	SetPosition(&VertexC, v2);

	DrawTriangleABC();
}

// [0x456378] [D]
void d3dDrawPolyG4_LIT(int trans)
{
	POLYG4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	float li;

	poly = (POLYG4LIT *)polyblock;
	polyblock += sizeof(POLYG4LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);
	v3 = GetVertex(poly->v3, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	li = conv_point_normals[poly->pn0];
	SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

	li = conv_point_normals[poly->pn2];
	SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

	li = conv_point_normals[poly->pn1];
	SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

	SetFlatColorCombine();
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v2);
	SetPosition(&VertexC, v1);
	DrawTriangleABC();

	SetPosition(&VertexC, v3);

	li = conv_point_normals[poly->pn3];
	SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

	DrawTriangleABC();
}

// [0x45698e] [D]
void d3dDrawPolyFT3_LIT(int trans)
{
	POLYFT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	float li;
	float r;
	float g;
	float b;

	poly = (POLYFT3LIT *)polyblock;
	polyblock += sizeof(POLYFT3LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	li = light_intensity[poly->normal];

	r = li * poly->r;
	g = li * poly->g;
	b = li * poly->b;

	if (num_potential_lamps)
	{
		AddLampLight(&VertexA, v0->tx, v0->ty, v0->vz, r, g, b);
		AddLampLight(&VertexB, v1->tx, v1->ty, v1->vz, r, g, b);
		AddLampLight(&VertexC, v2->tx, v2->ty, v2->vz, r, g, b);
	}
	else
	{
		SetColor(&VertexA, r, g, b);
		SetColor(&VertexB, r, g, b);
		SetColor(&VertexC, r, g, b);
	}

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v1);
	SetPosition(&VertexC, v2);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s1, poly->t1);
	SetTexCoord(&VertexC, poly->s2, poly->t2);

	DrawTriangleABC();
}

// [0x45737a] [D]
void d3dDrawPolyFT4_LIT(int trans)
{
	POLYFT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	float li;
	float r;
	float g;
	float b;

	poly = (POLYFT4LIT *)polyblock;
	polyblock += sizeof(POLYFT4LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);
	v3 = GetVertex(poly->v3, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	li = light_intensity[poly->normal];

	r = li * poly->r;
	g = li * poly->g;
	b = li * poly->b;

	if (num_potential_lamps)
	{
		AddLampLight(&VertexA, v0->tx, v0->ty, v0->vz, r, g, b);
		AddLampLight(&VertexB, v2->tx, v2->ty, v2->vz, r, g, b);
		AddLampLight(&VertexC, v1->tx, v1->ty, v1->vz, r, g, b);
	}
	else
	{
		SetColor(&VertexA, r, g, b);
		SetColor(&VertexB, r, g, b);
		SetColor(&VertexC, r, g, b);
	}

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v2);
	SetPosition(&VertexC, v1);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s2, poly->t2);
	SetTexCoord(&VertexC, poly->s1, poly->t1);
	DrawTriangleABC();

	if (num_potential_lamps)
		AddLampLight(&VertexC, v3->tx, v3->ty, v3->vz, r, g, b);

	SetPosition(&VertexC, v3);
	SetTexCoord(&VertexC, poly->s3, poly->t3);
	DrawTriangleABC();
}

// [0x458149] [D]
// With gShinyType (DrawCarModel) also queues the car shine of the polygon; type 2 draws only
// the shine.
void d3dDrawPolyGT3_LIT(int trans)
{
	POLYGT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	float li;

	poly = (POLYGT3LIT *)polyblock;
	polyblock += sizeof(POLYGT3LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen3(v0, v1, v2))
		return;

	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->tx, v0->ty, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->tx, v1->ty, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->tx, v2->ty, v2->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);
	}

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v1);
	SetPosition(&VertexC, v2);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s1, poly->t1);
	SetTexCoord(&VertexC, poly->s2, poly->t2);

	if (gShinyType != 2)
		DrawTriangleABC();

	if (gShinyType)
	{
		SetShine(&VertexA, poly->pn0);
		SetShine(&VertexB, poly->pn1);
		SetShine(&VertexC, poly->pn2);

		AddCarShine(&VertexA, &VertexB, &VertexC, do_clipping ? 1 : 0);
	}
}

// [0x458e7f] [D]
void d3dDrawPolyGT4_LIT(int trans)
{
	POLYGT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	float li;

	poly = (POLYGT4LIT *)polyblock;
	polyblock += sizeof(POLYGT4LIT);

	v0 = GetVertex(poly->v0, VertexRotatePers_D3D);
	v1 = GetVertex(poly->v1, VertexRotatePers_D3D);
	v2 = GetVertex(poly->v2, VertexRotatePers_D3D);
	v3 = GetVertex(poly->v3, VertexRotatePers_D3D);

	if (do_clipping && PolyOffScreen4(v0, v1, v2, v3))
		return;

	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->tx, v0->ty, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexB, v2->tx, v2->ty, v2->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexC, v1->tx, v1->ty, v1->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);
	}

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetPosition(&VertexA, v0);
	SetPosition(&VertexB, v2);
	SetPosition(&VertexC, v1);

	SetTexCoord(&VertexA, poly->s0, poly->t0);
	SetTexCoord(&VertexB, poly->s2, poly->t2);
	SetTexCoord(&VertexC, poly->s1, poly->t1);

	if (gShinyType != 2)
		DrawTriangleABC();

	SetPosition(&VertexC, v3);
	SetTexCoord(&VertexC, poly->s3, poly->t3);

	li = conv_point_normals[poly->pn3];

	if (num_potential_lamps)
		AddLampLight(&VertexC, v3->tx, v3->ty, v3->vz, li * poly->r, li * poly->g, li * poly->b);
	else
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

	if (gShinyType != 2)
		DrawTriangleABC();

	if (gShinyType)
	{
		// NOTE: VertexC keeps v3's z for the first shine triangle (the original's)
		VertexC.x = v1->vx;
		VertexC.y = v1->vy;
		VertexC.oow = v1->oow;

		SetShine(&VertexA, poly->pn0);
		SetShine(&VertexB, poly->pn2);
		SetShine(&VertexC, poly->pn1);

		AddCarShine(&VertexA, &VertexB, &VertexC, do_clipping ? 1 : 0);

		VertexC.x = v3->vx;
		VertexC.y = v3->vy;
		VertexC.z = v3->vz;
		VertexC.oow = v3->oow;

		SetTexCoord(&VertexC, (float)stru_11D9060[poly->pn3].field_0, (float)stru_11D9060[poly->pn3].field_1);

		AddCarShine(&VertexA, &VertexB, &VertexC, do_clipping ? 1 : 0);
	}
}

// [0x45a091] [D]
// The near clipped polygons (the object crosses z = NEAR_CLIP_Z): the vertices are rotated
// only, the polygon clipped (ClipTestScale*) and the points projected here.
void d3dDrawClippedPolyF3(int trans)
{
	POLYF3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYF3 *)polyblock;
	polyblock += sizeof(POLYF3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScale(v0, v1);
	ClipTestScale(v1, v2);
	ClipTestScale(v2, v0);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, 0);
}

// [0x45a966] [D]
void d3dDrawClippedPolyF4(int trans)
{
	POLYF4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYF4 *)polyblock;
	polyblock += sizeof(POLYF4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScale(v0, v1);
	ClipTestScale(v1, v2);
	ClipTestScale(v2, v3);
	ClipTestScale(v3, v0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, 0);
}

// [0x45b731] [D]
void d3dDrawClippedPolyG3(int trans)
{
	POLYG3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYG3 *)polyblock;
	polyblock += sizeof(POLYG3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleRGB(v1, v2, poly->r1, poly->g1, poly->b1, poly->r2, poly->g2, poly->b2);
	ClipTestScaleRGB(v2, v0, poly->r2, poly->g2, poly->b2, poly->r0, poly->g0, poly->b0);
	ClipTestScaleRGB(v0, v1, poly->r0, poly->g0, poly->b0, poly->r1, poly->g1, poly->b1);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_RGB_BUG);
}

// [0x45c146] [D]
void d3dDrawClippedPolyG4(int trans)
{
	POLYG4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYG4 *)polyblock;
	polyblock += sizeof(POLYG4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleRGB(v3, v0, poly->r3, poly->g3, poly->b3, poly->r0, poly->g0, poly->b0);
	ClipTestScaleRGB(v0, v1, poly->r0, poly->g0, poly->b0, poly->r1, poly->g1, poly->b1);
	ClipTestScaleRGB(v1, v2, poly->r1, poly->g1, poly->b1, poly->r2, poly->g2, poly->b2);
	ClipTestScaleRGB(v2, v3, poly->r2, poly->g2, poly->b2, poly->r3, poly->g3, poly->b3);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB);
}

// [0x45d18a] [D]
void d3dDrawClippedPolyFT3(int trans)
{
	POLYFT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYFT3 *)polyblock;
	polyblock += sizeof(POLYFT3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	ClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	ClipTestScaleUV(v2, v0, poly->s2, poly->t2, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_UV);
}

// [0x45dc13] [D]
void d3dDrawClippedPolyFT4(int trans)
{
	POLYFT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYFT4 *)polyblock;
	polyblock += sizeof(POLYFT4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	ClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	ClipTestScaleUV(v2, v3, poly->s2, poly->t2, poly->s3, poly->t3);
	ClipTestScaleUV(v3, v0, poly->s3, poly->t3, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_UV);
}

// [0x45ec8e] [D]
void d3dDrawClippedPolyGT3(int trans)
{
	POLYGT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYGT3 *)polyblock;
	polyblock += sizeof(POLYGT3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleRGBUV(v1, v2, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2);
	ClipTestScaleRGBUV(v2, v0, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0);
	ClipTestScaleRGBUV(v0, v1, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV | CLIP_RGB_BUG);
}

// [0x45f857] [D]
void d3dDrawClippedPolyGT4(int trans)
{
	POLYGT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYGT4 *)polyblock;
	polyblock += sizeof(POLYGT4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleRGBUV(v3, v0, poly->r3, poly->g3, poly->b3, poly->s3, poly->t3, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0);
	ClipTestScaleRGBUV(v0, v1, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1);
	ClipTestScaleRGBUV(v1, v2, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2);
	ClipTestScaleRGBUV(v2, v3, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2, poly->r3, poly->g3, poly->b3, poly->s3, poly->t3);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV);
}

// [0x460b5d] [D]
void d3dDrawClippedPolyF3_LIT(int trans)
{
	POLYF3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYF3LIT *)polyblock;
	polyblock += sizeof(POLYF3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScale(v0, v1);
	ClipTestScale(v1, v2);
	ClipTestScale(v2, v0);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, 0);
}

// [0x461494] [D]
void d3dDrawClippedPolyF4_LIT(int trans)
{
	POLYF4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYF4LIT *)polyblock;
	polyblock += sizeof(POLYF4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScale(v0, v1);
	ClipTestScale(v1, v2);
	ClipTestScale(v2, v3);
	ClipTestScale(v3, v0);

	count = ProjectClipPoly(scr, CLIP_QUAD);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, 0);
}

// [0x46230e] [D]
void d3dDrawClippedPolyG3_LIT(int trans)
{
	POLYG3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;
	int i;

	poly = (POLYG3LIT *)polyblock;
	polyblock += sizeof(POLYG3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleIntensity(v1, v2, conv_point_normals[poly->pn1], conv_point_normals[poly->pn2]);
	ClipTestScaleIntensity(v2, v0, conv_point_normals[poly->pn2], conv_point_normals[poly->pn0]);
	ClipTestScaleIntensity(v0, v1, conv_point_normals[poly->pn0], conv_point_normals[poly->pn1]);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	// NOTE: the original computes each draw vertex's colour from the point's intensity
	// directly; the colours go through clip_poly_info here
	for (i = 0; i < count; i++)
	{
		clip_poly_info[i].r = poly->r * clip_poly_info[i].intensity;
		clip_poly_info[i].g = poly->g * clip_poly_info[i].intensity;
		clip_poly_info[i].b = poly->b * clip_poly_info[i].intensity;
	}

	DrawClipFan(scr, count, CLIP_RGB);
}

// [0x462ced] [D]
void d3dDrawClippedPolyG4_LIT(int trans)
{
	POLYG4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;
	int i;

	poly = (POLYG4LIT *)polyblock;
	polyblock += sizeof(POLYG4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	ClipTestScaleIntensity(v3, v0, conv_point_normals[poly->pn3], conv_point_normals[poly->pn0]);
	ClipTestScaleIntensity(v0, v1, conv_point_normals[poly->pn0], conv_point_normals[poly->pn1]);
	ClipTestScaleIntensity(v1, v2, conv_point_normals[poly->pn1], conv_point_normals[poly->pn2]);
	ClipTestScaleIntensity(v2, v3, conv_point_normals[poly->pn2], conv_point_normals[poly->pn3]);

	count = ProjectClipPoly(scr, CLIP_QUAD);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	// NOTE: as in d3dDrawClippedPolyG3_LIT
	for (i = 0; i < count; i++)
	{
		clip_poly_info[i].r = poly->r * clip_poly_info[i].intensity;
		clip_poly_info[i].g = poly->g * clip_poly_info[i].intensity;
		clip_poly_info[i].b = poly->b * clip_poly_info[i].intensity;
	}

	DrawClipFan(scr, count, CLIP_RGB);
}

// [0x463c93] [D]
// With lamps the colour of each vertex goes through the clipping, else all are the same.
void d3dDrawClippedPolyFT3_LIT(int trans)
{
	POLYFT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	float r;
	float g;
	float b;
	int count;

	poly = (POLYFT3LIT *)polyblock;
	polyblock += sizeof(POLYFT3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	li = light_intensity[poly->normal];

	r = li * poly->r;
	g = li * poly->g;
	b = li * poly->b;

	if (num_potential_lamps)
	{
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, r, g, b);
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, r, g, b);
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, r, g, b);

		ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
		ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
		ClipTestScaleRGBUV(v2, v0, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
	}
	else
	{
		SetColor(&VertexA, r, g, b);
		SetColor(&VertexB, r, g, b);
		SetColor(&VertexC, r, g, b);

		ClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
		ClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
		ClipTestScaleUV(v2, v0, poly->s2, poly->t2, poly->s0, poly->t0);
	}

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, num_potential_lamps ? CLIP_RGB | CLIP_UV : CLIP_UV);
}

// [0x464ed0] [D]
void d3dDrawClippedPolyFT4_LIT(int trans)
{
	POLYFT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	GrVertex light3;
	float li;
	float r;
	float g;
	float b;
	int count;

	poly = (POLYFT4LIT *)polyblock;
	polyblock += sizeof(POLYFT4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	li = light_intensity[poly->normal];

	r = li * poly->r;
	g = li * poly->g;
	b = li * poly->b;

	if (num_potential_lamps)
	{
		// NOTE: the original keeps v3's colour in unnamed globals (0xb9b59c ...)
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, r, g, b);
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, r, g, b);
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, r, g, b);
		AddLampLight(&light3, v3->vx, v3->vy, v3->vz, r, g, b);

		ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
		ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
		ClipTestScaleRGBUV(v2, v3, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, light3.r, light3.g, light3.b, poly->s3, poly->t3);
		ClipTestScaleRGBUV(v3, v0, light3.r, light3.g, light3.b, poly->s3, poly->t3, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
	}
	else
	{
		SetColor(&VertexA, r, g, b);
		SetColor(&VertexB, r, g, b);
		SetColor(&VertexC, r, g, b);

		ClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
		ClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
		ClipTestScaleUV(v2, v3, poly->s2, poly->t2, poly->s3, poly->t3);
		ClipTestScaleUV(v3, v0, poly->s3, poly->t3, poly->s0, poly->t0);
	}

	count = ProjectClipPoly(scr, CLIP_QUAD);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, num_potential_lamps ? CLIP_RGB | CLIP_UV : CLIP_UV);
}

// [0x4669f8] [D]
// The colour of each vertex goes through the clipping, and with gShinyType the shine texture
// u, v too (as field_28, field_2c).
void d3dDrawClippedPolyGT3_LIT(int trans)
{
	POLYGT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYGT3LIT *)polyblock;
	polyblock += sizeof(POLYGT3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);
	}

	if (gShinyType)
	{
		ClipTestScaleRGBUVWHIntensity(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, SHINE_U(poly->pn1), SHINE_V(poly->pn1),
			VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, SHINE_U(poly->pn2), SHINE_V(poly->pn2));
		ClipTestScaleRGBUVWHIntensity(v2, v0, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, SHINE_U(poly->pn2), SHINE_V(poly->pn2),
			VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, SHINE_U(poly->pn0), SHINE_V(poly->pn0));
		ClipTestScaleRGBUVWHIntensity(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, SHINE_U(poly->pn0), SHINE_V(poly->pn0),
			VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, SHINE_U(poly->pn1), SHINE_V(poly->pn1));
	}
	else
	{
		ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
		ClipTestScaleRGBUV(v2, v0, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
		ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
	}

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetClipVertex(&VertexA, scr, 0, CLIP_RGB | CLIP_UV);

	if (count == 3)
	{
		SetClipVertex(&VertexB, scr, 1, CLIP_RGB | CLIP_UV);
		SetClipVertex(&VertexC, scr, 2, CLIP_RGB | CLIP_UV);

		if (gShinyType != 2)
			gDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

		if (gShinyType)
		{
			SetClipShine(&shine_vertex_a, &VertexA, scr, 0);
			SetClipShine(&shine_vertex_b, &VertexB, scr, 1);
			SetClipShine(&shine_vertex_c, &VertexC, scr, 2);

			AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
		}

		return;
	}

	SetClipVertex(&VertexB, scr, 2, CLIP_RGB | CLIP_UV);
	SetClipVertex(&VertexC, scr, 1, CLIP_RGB | CLIP_UV);

	if (gShinyType != 2)
		gDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	if (gShinyType)
	{
		SetClipShine(&shine_vertex_a, &VertexA, scr, 0);
		SetClipShine(&shine_vertex_b, &VertexB, scr, 2);
		SetClipShine(&shine_vertex_c, &VertexC, scr, 1);

		AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
	}

	SetClipVertex(&VertexC, scr, 3, CLIP_RGB | CLIP_UV);

	if (gShinyType != 2)
		gDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	if (gShinyType)
	{
		SetClipShine(&shine_vertex_c, &VertexC, scr, 3);
		AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
	}
}

// [0x4681e0] [D]
void d3dDrawClippedPolyGT4_LIT(int trans)
{
	POLYGT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	GrVertex light3;
	float li;
	int count;

	poly = (POLYGT4LIT *)polyblock;
	polyblock += sizeof(POLYGT4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	// NOTE: the original keeps v3's colour in unnamed globals (0xb9b59c ...)
	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn3];
		AddLampLight(&light3, v3->vx, v3->vy, v3->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn3];
		SetColor(&light3, poly->r * li, poly->g * li, poly->b * li);
	}

	if (gShinyType)
	{
		ClipTestScaleRGBUVWHIntensity(v3, v0, light3.r, light3.g, light3.b, poly->s3, poly->t3, SHINE_U(poly->pn3), SHINE_V(poly->pn3),
			VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, SHINE_U(poly->pn0), SHINE_V(poly->pn0));
		ClipTestScaleRGBUVWHIntensity(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, SHINE_U(poly->pn0), SHINE_V(poly->pn0),
			VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, SHINE_U(poly->pn1), SHINE_V(poly->pn1));
		ClipTestScaleRGBUVWHIntensity(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, SHINE_U(poly->pn1), SHINE_V(poly->pn1),
			VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, SHINE_U(poly->pn2), SHINE_V(poly->pn2));
		ClipTestScaleRGBUVWHIntensity(v2, v3, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, SHINE_U(poly->pn2), SHINE_V(poly->pn2),
			light3.r, light3.g, light3.b, poly->s3, poly->t3, SHINE_U(poly->pn3), SHINE_V(poly->pn3));
	}
	else
	{
		ClipTestScaleRGBUV(v3, v0, light3.r, light3.g, light3.b, poly->s3, poly->t3, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
		ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
		ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
		ClipTestScaleRGBUV(v2, v3, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, light3.r, light3.g, light3.b, poly->s3, poly->t3);
	}

	count = ProjectClipPoly(scr, CLIP_QUAD);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetClipVertex(&VertexA, scr, 0, CLIP_RGB | CLIP_UV);

	if (count == 3)
	{
		SetClipVertex(&VertexB, scr, 1, CLIP_RGB | CLIP_UV);
		SetClipVertex(&VertexC, scr, 2, CLIP_RGB | CLIP_UV);

		if (gShinyType != 2)
			gDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

		if (gShinyType)
		{
			SetClipShine(&shine_vertex_a, &VertexA, scr, 0);
			SetClipShine(&shine_vertex_b, &VertexB, scr, 1);
			SetClipShine(&shine_vertex_c, &VertexC, scr, 2);

			AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
		}

		return;
	}

	SetClipVertex(&VertexB, scr, 2, CLIP_RGB | CLIP_UV);
	SetClipVertex(&VertexC, scr, 1, CLIP_RGB | CLIP_UV);

	if (gShinyType != 2)
		gDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	if (gShinyType)
	{
		SetClipShine(&shine_vertex_a, &VertexA, scr, 0);
		SetClipShine(&shine_vertex_b, &VertexB, scr, 2);
		SetClipShine(&shine_vertex_c, &VertexC, scr, 1);

		AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
	}

	SetClipVertex(&VertexC, scr, 3, CLIP_RGB | CLIP_UV);

	if (gShinyType != 2)
		gDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

	if (gShinyType)
	{
		SetClipShine(&shine_vertex_c, &VertexC, scr, 3);
		AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
	}

	if (count == 5)
	{
		SetClipVertex(&VertexB, scr, 4, CLIP_RGB | CLIP_UV);

		if (gShinyType != 2)
			gDrawTriangleWithClip(&VertexA, &VertexB, &VertexC);

		if (gShinyType)
		{
			SetClipShine(&shine_vertex_b, &VertexB, scr, 4);
			AddCarShine(&shine_vertex_a, &shine_vertex_b, &shine_vertex_c, 1);
		}
	}
}

// [0x46a5c0] [D]
// The far clipped polygons (the object crosses far_clip), as the near clipped ones.
void d3dDrawFarClippedPOLYF3(int trans)
{
	POLYF3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYF3 *)polyblock;
	polyblock += sizeof(POLYF3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScale(v0, v1);
	FarClipTestScale(v1, v2);
	FarClipTestScale(v2, v0);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, 0);
}

// [0x46ae95] [D]
void d3dDrawFarClippedPOLYF4(int trans)
{
	POLYF4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYF4 *)polyblock;
	polyblock += sizeof(POLYF4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScale(v0, v1);
	FarClipTestScale(v1, v2);
	FarClipTestScale(v2, v3);
	FarClipTestScale(v3, v0);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, 0);
}

// [0x46bc60] [D]
void d3dDrawFarClippedPOLYF3_LIT(int trans)
{
	POLYF3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYF3LIT *)polyblock;
	polyblock += sizeof(POLYF3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScale(v0, v1);
	FarClipTestScale(v1, v2);
	FarClipTestScale(v2, v0);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, 0);
}

// [0x46c597] [D]
void d3dDrawFarClippedPOLYF4_LIT(int trans)
{
	POLYF4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYF4LIT *)polyblock;
	polyblock += sizeof(POLYF4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScale(v0, v1);
	FarClipTestScale(v1, v2);
	FarClipTestScale(v2, v3);
	FarClipTestScale(v3, v0);

	count = ProjectClipPoly(scr, CLIP_QUAD);

	if (count == 0)
		return;

	SetFlatColorCombine();
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, 0);
}

// [0x46d411] [D]
void d3dDrawFarClippedPOLYFT3(int trans)
{
	POLYFT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYFT3 *)polyblock;
	polyblock += sizeof(POLYFT3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	FarClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	FarClipTestScaleUV(v2, v0, poly->s2, poly->t2, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_UV);
}

// [0x46de9a] [D]
void d3dDrawFarClippedPOLYFT4(int trans)
{
	POLYFT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYFT4 *)polyblock;
	polyblock += sizeof(POLYFT4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	FarClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	FarClipTestScaleUV(v2, v3, poly->s2, poly->t2, poly->s3, poly->t3);
	FarClipTestScaleUV(v3, v0, poly->s3, poly->t3, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, CLIP_QUAD);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	SetColor(&VertexA, poly->r, poly->g, poly->b);
	SetColor(&VertexB, poly->r, poly->g, poly->b);
	SetColor(&VertexC, poly->r, poly->g, poly->b);

	DrawClipFan(scr, count, CLIP_UV);
}

// [0x46ef07] [D]
void d3dDrawFarClippedPOLYGT3(int trans)
{
	POLYGT3 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	int count;

	poly = (POLYGT3 *)polyblock;
	polyblock += sizeof(POLYGT3);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleRGBUV(v1, v2, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2);
	FarClipTestScaleRGBUV(v2, v0, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0);
	FarClipTestScaleRGBUV(v0, v1, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV | CLIP_RGB_BUG);
}

// [0x46fad0] [D]
void d3dDrawFarClippedPOLYGT4(int trans)
{
	POLYGT4 *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	int count;

	poly = (POLYGT4 *)polyblock;
	polyblock += sizeof(POLYGT4);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleRGBUV(v3, v0, poly->r3, poly->g3, poly->b3, poly->s3, poly->t3, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0);
	FarClipTestScaleRGBUV(v0, v1, poly->r0, poly->g0, poly->b0, poly->s0, poly->t0, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1);
	FarClipTestScaleRGBUV(v1, v2, poly->r1, poly->g1, poly->b1, poly->s1, poly->t1, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2);
	FarClipTestScaleRGBUV(v2, v3, poly->r2, poly->g2, poly->b2, poly->s2, poly->t2, poly->r3, poly->g3, poly->b3, poly->s3, poly->t3);

	count = ProjectClipPoly(scr, CLIP_QUAD | CLIP_TEST5);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV);
}

// [0x470dd6] [D]
void d3dDrawFarClippedPOLYFT3_LIT(int trans)
{
	POLYFT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYFT3LIT *)polyblock;
	polyblock += sizeof(POLYFT3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	FarClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	FarClipTestScaleUV(v2, v0, poly->s2, poly->t2, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, CLIP_UV);
}

// [0x4718c1] [D]
void d3dDrawFarClippedPOLYFT4_LIT(int trans)
{
	POLYFT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYFT4LIT *)polyblock;
	polyblock += sizeof(POLYFT4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	FarClipTestScaleUV(v0, v1, poly->s0, poly->t0, poly->s1, poly->t1);
	FarClipTestScaleUV(v1, v2, poly->s1, poly->t1, poly->s2, poly->t2);
	FarClipTestScaleUV(v2, v3, poly->s2, poly->t2, poly->s3, poly->t3);
	FarClipTestScaleUV(v3, v0, poly->s3, poly->t3, poly->s0, poly->t0);

	count = ProjectClipPoly(scr, CLIP_QUAD);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	li = light_intensity[poly->normal];

	SetColor(&VertexA, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexB, li * poly->r, li * poly->g, li * poly->b);
	SetColor(&VertexC, li * poly->r, li * poly->g, li * poly->b);

	DrawClipFan(scr, count, CLIP_UV);
}

// [0x4729f1] [D]
void d3dDrawFarClippedPOLYGT3_LIT(int trans)
{
	POLYGT3LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX scr[5];
	float li;
	int count;

	poly = (POLYGT3LIT *)polyblock;
	polyblock += sizeof(POLYGT3LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);
	}

	FarClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
	FarClipTestScaleRGBUV(v2, v0, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
	FarClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);

	count = ProjectClipPoly(scr, 0);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV);
}

// [0x473d34] [D]
void d3dDrawFarClippedPOLYGT4_LIT(int trans)
{
	POLYGT4LIT *poly;
	VERTEX *v0;
	VERTEX *v1;
	VERTEX *v2;
	VERTEX *v3;
	VERTEX scr[5];
	GrVertex light3;
	float li;
	int count;

	poly = (POLYGT4LIT *)polyblock;
	polyblock += sizeof(POLYGT4LIT);

	v0 = GetVertex(poly->v0, VertexRotate);
	v1 = GetVertex(poly->v1, VertexRotate);
	v2 = GetVertex(poly->v2, VertexRotate);
	v3 = GetVertex(poly->v3, VertexRotate);

	num_clip_poly_points = 0;
	clip_ptr = clip_poly_info;

	// NOTE: the original keeps v3's colour in unnamed globals (0xb9b59c ...)
	if (num_potential_lamps)
	{
		li = conv_point_normals[poly->pn0];
		AddLampLight(&VertexA, v0->vx, v0->vy, v0->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn1];
		AddLampLight(&VertexB, v1->vx, v1->vy, v1->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn2];
		AddLampLight(&VertexC, v2->vx, v2->vy, v2->vz, li * poly->r, li * poly->g, li * poly->b);

		li = conv_point_normals[poly->pn3];
		AddLampLight(&light3, v3->vx, v3->vy, v3->vz, li * poly->r, li * poly->g, li * poly->b);
	}
	else
	{
		li = conv_point_normals[poly->pn0];
		SetColor(&VertexA, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn1];
		SetColor(&VertexB, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn2];
		SetColor(&VertexC, poly->r * li, poly->g * li, poly->b * li);

		li = conv_point_normals[poly->pn3];
		SetColor(&light3, poly->r * li, poly->g * li, poly->b * li);
	}

	// NOTE: clipped against the near plane, not the far one (the original's)
	ClipTestScaleRGBUV(v3, v0, light3.r, light3.g, light3.b, poly->s3, poly->t3, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0);
	ClipTestScaleRGBUV(v0, v1, VertexA.r, VertexA.g, VertexA.b, poly->s0, poly->t0, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1);
	ClipTestScaleRGBUV(v1, v2, VertexB.r, VertexB.g, VertexB.b, poly->s1, poly->t1, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2);
	ClipTestScaleRGBUV(v2, v3, VertexC.r, VertexC.g, VertexC.b, poly->s2, poly->t2, light3.r, light3.g, light3.b, poly->s3, poly->t3);

	count = ProjectClipPoly(scr, CLIP_QUAD);

	if (count == 0)
		return;

	SetTexturedColorCombine();
	SetTextureSet(poly->texture_set);
	SetTransparency(trans);

	DrawClipFan(scr, count, CLIP_RGB | CLIP_UV);
}

// [0x475b7b] [D]
// NOTE: no name in the database. The axis a polygon normal points along: 1 / 2 -x / +x,
// 5 / 6 -y / +y, 4 / 3 -z / +z; 0 when it is not axis aligned.
int sub_475B7B(VECTOR4 *normal)
{
	float v;

	num_axis_alligned++;

	if (normal->vx < 0.0f)
	{
		v = (float)fabs(normal->vx);

		if (v > AXIS_EPSILON_LOW && v < AXIS_EPSILON_HIGH)
			return 1;
	}
	else if (normal->vx > AXIS_EPSILON_LOW && normal->vx < AXIS_EPSILON_HIGH)
	{
		return 2;
	}

	if (normal->vy < 0.0f)
	{
		v = (float)fabs(normal->vy);

		if (v > AXIS_EPSILON_LOW && v < AXIS_EPSILON_HIGH)
			return 5;
	}
	else
	{
		v = normal->vy;

		if (v > AXIS_EPSILON_LOW && v < AXIS_EPSILON_HIGH)
			return 6;
	}

	if (normal->vz < 0.0f)
	{
		v = (float)fabs(normal->vz);

		if (v > AXIS_EPSILON_LOW && v < AXIS_EPSILON_HIGH)
			return 4;
	}
	else
	{
		v = normal->vz;

		if (v > AXIS_EPSILON_LOW && v < AXIS_EPSILON_HIGH)
			return 3;
	}

	num_axis_alligned--;
	num_none_axis_alligned++;

	return 0;
}

// [0x475d42] [D]
// Stores the axis of each polygon normal in the polygon's flags byte; a model whose polygons
// are all axis aligned gets both axis flags (DrawObjectOSUseAxisChecks), partly aligned AXIS2.
void SetAxisBits(MODEL *model)
{
	unsigned char *poly_block;
	VECTOR4 *normals;
	int i;
	unsigned char type;

	normals = (VECTOR4 *)model->normals;

	num_none_axis_alligned = 0;
	num_axis_alligned = 0;

	poly_block = (unsigned char *)model->poly_block;

	for (i = 0; i < (unsigned short)model->num_polys; i++)
	{
		type = *poly_block;

		poly_block[1] = sub_475B7B(normals);
		poly_block += PolySizes[type];

		normals++;
	}

	if ((unsigned short)model->num_polys == num_axis_alligned)
	{
		model->shape_flags |= SHAPE_FLAG_AXIS2 | SHAPE_FLAG_AXIS1;
		total_axis_alligned_models++;
	}
	else if ((unsigned short)model->num_polys == num_none_axis_alligned)
	{
		total_none_axis_alligned_models++;
	}
	else
	{
		model->shape_flags |= SHAPE_FLAG_AXIS2;
		total_partial_axis_alligned_models++;
	}

	total_axis_alligned += num_axis_alligned;
	total_none_axis_alligned += num_none_axis_alligned;
}

// [0x475e76] [D]
// Points each polygon at the first polygon with the same normal (the int at +4); the first one
// of each normal gets flag 8. Returns the number of duplicates.
int CalcDuplicateNormals(MODEL *model)
{
	VECTOR4 *normal;
	int duplicates;
	char *poly_block;
	int i;
	VECTOR4 *normals;
	int j;

	duplicates = 0;

	poly_block = (char *)model->poly_block;

	for (i = 0; i < (unsigned short)model->num_polys; i++)
	{
		normals = (VECTOR4 *)model->normals;
		normal = &normals[i];

		for (j = 0; j < (unsigned short)model->num_polys; j++)
		{
			if (normals->vx == normal->vx && normals->vy == normal->vy && normals->vz == normal->vz && normals->vw == normal->vw)
			{
				*(int *)(poly_block + 4) = j;

				if (j == i)
					poly_block[1] |= 8;
				else
					duplicates++;

				break;
			}

			normals++;
		}

		poly_block += PolySizes[*(unsigned char *)poly_block];
	}

	return duplicates;
}

// [0x475fad] [D]
// Converts a model of the level file (short indices, byte colours and uvs) into the drawing
// format (int indices, float colours and uvs) in out; returns its size. Offsets are relative
// to the model until RelocateModel. The pointers of in are relocated in place.
// NOTE: Hex-Rays output is broken here (marked [FUCKED] in the database); GT3 and GT4 are
// written from the byte offsets it shows, which match OUT_POLYGT3 / OUT_POLYGT4.
int ConvertModelToInternalFormat(MODEL *in, MODEL *out)
{
	POLYF3 *f3;
	POLYF4 *f4;
	POLYG3 *g3;
	POLYG4 *g4;
	POLYFT3 *ft3;
	POLYFT4 *ft4;
	POLYGT3 *gt3;
	POLYGT4 *gt4;
	POLYF3LIT *f3_l;
	POLYF4LIT *f4_l;
	POLYG3LIT *g3_l;
	POLYG4LIT *g4_l;
	POLYFT3LIT *ft3_l;
	POLYFT4LIT *ft4_l;
	POLYGT3LIT *gt3_l;
	POLYGT4LIT *gt4_l;
	int numcb;
	VECTOR *point_normals;
	VECTOR4 *point_normals_out;
	VECTOR *vertices;
	VECTOR4 *vertices_out;
	int size;
	POLY_PTR poly;
	char *dst;
	int i;
	unsigned char polytype;

	size = sizeof(MODEL);

	CopyMem(out, in, sizeof(MODEL));

	in->vertices += (int)in;
	in->normals += (int)in;
	in->point_normals += (int)in;
	in->poly_block += (int)in;
	in->texture_set_info += (int)in;

	if (in->collision_block)
		in->collision_block += (int)in;

	// 1. vertex data (an instance uses its parent's vertices and normals)
	if (in->instance_number == -1)
	{
		if (in->num_vertices)
		{
			vertices = (VECTOR *)in->vertices;
			vertices_out = (VECTOR4 *)(out + 1);

			for (i = 0; i < (unsigned short)in->num_vertices; i++)
			{
				vertices_out->vx = vertices->vx;
				vertices_out->vy = vertices->vy;
				vertices_out->vz = vertices->vz;
				vertices_out->vw = 1.0f;

				vertices++;
				vertices_out++;
			}
		}

		out->vertices = sizeof(MODEL);
		size = sizeof(MODEL) + (unsigned short)in->num_vertices * sizeof(VECTOR4);
	}

	// 2. normals
	if (in->instance_number == -1)
	{
		if (in->num_polys)
			CopyMem((char *)out + size, (void *)in->normals, (unsigned short)in->num_polys * sizeof(VECTOR4));

		out->normals = size;
		size += (unsigned short)in->num_polys * sizeof(VECTOR4);
	}

	// 3. vertex normals
	if (in->num_point_normals)
	{
		point_normals = (VECTOR *)in->point_normals;
		point_normals_out = (VECTOR4 *)((char *)out + size);

		for (i = 0; i < (unsigned short)in->num_point_normals; i++)
		{
			point_normals_out->vx = point_normals->vx;
			point_normals_out->vy = point_normals->vy;
			point_normals_out->vz = point_normals->vz;
			point_normals_out->vw = 1.0f;

			point_normals++;
			point_normals_out++;
		}
	}

	out->point_normals = size;
	size += (unsigned short)in->num_point_normals * sizeof(VECTOR4);

	// 4. textures
	if (in->num_texture_sets)
		CopyMem((char *)out + size, (void *)in->texture_set_info, (unsigned short)in->num_texture_sets);

	out->texture_set_info = size;
	size += ((unsigned short)in->num_texture_sets + 3) & ~3;

	// 5. collision box
	if (in->instance_number == -1)
	{
		if (in->collision_block)
		{
			numcb = *(int *)in->collision_block;
			CopyMem((char *)out + size, (void *)in->collision_block, numcb * sizeof(COLLISION_PACKET) + 4);

			out->collision_block = size;
			size += numcb * sizeof(COLLISION_PACKET) + 4;
		}
		else
		{
			// no collision data!
			out->collision_block = 0;
		}
	}

	// 6. polys
	poly.p = (char *)in->poly_block;
	out->poly_block = size;

	for (i = 0; i < (unsigned short)in->num_polys; i++)
	{
		polytype = *poly.p;
		dst = (char *)out + size;

		// only the type byte is written (by each case in the binary: the types with a size); the
		// flags byte is filled by SetAxisBits
		if (PolySizes[polytype])
			*dst = polytype;

		switch (polytype)
		{
			case FLAT3:
			case FLAT3_T:
				f3 = (POLYF3 *)dst;
				f3->v0 = (unsigned short)poly.f3->v0;
				f3->v1 = (unsigned short)poly.f3->v1;
				f3->v2 = (unsigned short)poly.f3->v2;
				f3->r = (float)poly.f3->color.r;
				f3->g = (float)poly.f3->color.g;
				f3->b = (float)poly.f3->color.b;
				break;
			case FLAT4:
			case FLAT4_T:
				f4 = (POLYF4 *)dst;
				f4->v0 = (unsigned short)poly.f4->v0;
				f4->v1 = (unsigned short)poly.f4->v1;
				f4->v2 = (unsigned short)poly.f4->v2;
				f4->v3 = (unsigned short)poly.f4->v3;
				f4->r = (float)poly.f4->color.r;
				f4->g = (float)poly.f4->color.g;
				f4->b = (float)poly.f4->color.b;
				break;
			case GOUR3:
			case GOUR3_T:
				g3 = (POLYG3 *)dst;
				g3->v0 = (unsigned short)poly.g3->v0;
				g3->v1 = (unsigned short)poly.g3->v1;
				g3->v2 = (unsigned short)poly.g3->v2;
				g3->r0 = (float)poly.g3->c0.r;
				g3->g0 = (float)poly.g3->c0.g;
				g3->b0 = (float)poly.g3->c0.b;
				g3->r1 = (float)poly.g3->c1.r;
				g3->g1 = (float)poly.g3->c1.g;
				g3->b1 = (float)poly.g3->c1.b;
				g3->r2 = (float)poly.g3->c2.r;
				g3->g2 = (float)poly.g3->c2.g;
				g3->b2 = (float)poly.g3->c2.b;
				break;
			case GOUR4:
			case GOUR4_T:
				g4 = (POLYG4 *)dst;
				g4->v0 = (unsigned short)poly.g4->v0;
				g4->v1 = (unsigned short)poly.g4->v1;
				g4->v2 = (unsigned short)poly.g4->v2;
				g4->v3 = (unsigned short)poly.g4->v3;
				g4->r0 = (float)poly.g4->c0.r;
				g4->g0 = (float)poly.g4->c0.g;
				g4->b0 = (float)poly.g4->c0.b;
				g4->r1 = (float)poly.g4->c1.r;
				g4->g1 = (float)poly.g4->c1.g;
				g4->b1 = (float)poly.g4->c1.b;
				g4->r2 = (float)poly.g4->c2.r;
				g4->g2 = (float)poly.g4->c2.g;
				g4->b2 = (float)poly.g4->c2.b;
				g4->r3 = (float)poly.g4->c3.r;
				g4->g3 = (float)poly.g4->c3.g;
				g4->b3 = (float)poly.g4->c3.b;
				break;
			case TEXT3:
			case TEXT3_T:
				ft3 = (POLYFT3 *)dst;
				ft3->texture_set = poly.ft3->texture_set;
				ft3->v0 = (unsigned short)poly.ft3->v0;
				ft3->v1 = (unsigned short)poly.ft3->v1;
				ft3->v2 = (unsigned short)poly.ft3->v2;
				ft3->s0 = (float)poly.ft3->uv0.u;
				ft3->t0 = (float)poly.ft3->uv0.v;
				ft3->s1 = (float)poly.ft3->uv1.u;
				ft3->t1 = (float)poly.ft3->uv1.v;
				ft3->s2 = (float)poly.ft3->uv2.u;
				ft3->t2 = (float)poly.ft3->uv2.v;
				ft3->r = (float)poly.ft3->color.r;
				ft3->g = (float)poly.ft3->color.g;
				ft3->b = (float)poly.ft3->color.b;
				break;
			case TEXT4:
			case TEXT4_T:
				ft4 = (POLYFT4 *)dst;
				ft4->texture_set = poly.ft4->texture_set;
				ft4->v0 = (unsigned short)poly.ft4->v0;
				ft4->v1 = (unsigned short)poly.ft4->v1;
				ft4->v2 = (unsigned short)poly.ft4->v2;
				ft4->v3 = (unsigned short)poly.ft4->v3;
				ft4->s0 = (float)poly.ft4->uv0.u;
				ft4->t0 = (float)poly.ft4->uv0.v;
				ft4->s1 = (float)poly.ft4->uv1.u;
				ft4->t1 = (float)poly.ft4->uv1.v;
				ft4->s2 = (float)poly.ft4->uv2.u;
				ft4->t2 = (float)poly.ft4->uv2.v;
				ft4->s3 = (float)poly.ft4->uv3.u;
				ft4->t3 = (float)poly.ft4->uv3.v;
				ft4->r = (float)poly.ft4->color.r;
				ft4->g = (float)poly.ft4->color.g;
				ft4->b = (float)poly.ft4->color.b;
				break;
			case GOURTEXT3:
			case GOURTEXT3_T:
				gt3 = (POLYGT3 *)dst;
				gt3->texture_set = poly.gt3->texture_set;
				gt3->v0 = poly.gt3->v0;
				gt3->v1 = poly.gt3->v1;
				gt3->v2 = poly.gt3->v2;
				gt3->s0 = (float)poly.gt3->uv0.u;
				gt3->t0 = (float)poly.gt3->uv0.v;
				gt3->s1 = (float)poly.gt3->uv1.u;
				gt3->t1 = (float)poly.gt3->uv1.v;
				gt3->s2 = (float)poly.gt3->uv2.u;
				gt3->t2 = (float)poly.gt3->uv2.v;
				gt3->r0 = (float)poly.gt3->c0.r;
				gt3->g0 = (float)poly.gt3->c0.g;
				gt3->b0 = (float)poly.gt3->c0.b;
				gt3->r1 = (float)poly.gt3->c1.r;
				gt3->g1 = (float)poly.gt3->c1.g;
				gt3->b1 = (float)poly.gt3->c1.b;
				gt3->r2 = (float)poly.gt3->c2.r;
				gt3->g2 = (float)poly.gt3->c2.g;
				gt3->b2 = (float)poly.gt3->c2.b;
				break;
			case GOURTEXT4:
			case GOURTEXT4_T:
				gt4 = (POLYGT4 *)dst;
				gt4->texture_set = poly.gt4->texture_set;
				gt4->v0 = poly.gt4->v0;
				gt4->v1 = poly.gt4->v1;
				gt4->v2 = poly.gt4->v2;
				gt4->v3 = poly.gt4->v3;
				gt4->s0 = (float)poly.gt4->uv0.u;
				gt4->t0 = (float)poly.gt4->uv0.v;
				gt4->s1 = (float)poly.gt4->uv1.u;
				gt4->t1 = (float)poly.gt4->uv1.v;
				gt4->s2 = (float)poly.gt4->uv2.u;
				gt4->t2 = (float)poly.gt4->uv2.v;
				gt4->s3 = (float)poly.gt4->uv3.u;
				gt4->t3 = (float)poly.gt4->uv3.v;
				gt4->r0 = (float)poly.gt4->c0.r;
				gt4->g0 = (float)poly.gt4->c0.g;
				gt4->b0 = (float)poly.gt4->c0.b;
				gt4->r1 = (float)poly.gt4->c1.r;
				gt4->g1 = (float)poly.gt4->c1.g;
				gt4->b1 = (float)poly.gt4->c1.b;
				gt4->r2 = (float)poly.gt4->c2.r;
				gt4->g2 = (float)poly.gt4->c2.g;
				gt4->b2 = (float)poly.gt4->c2.b;
				gt4->r3 = (float)poly.gt4->c3.r;
				gt4->g3 = (float)poly.gt4->c3.g;
				gt4->b3 = (float)poly.gt4->c3.b;
				break;
			case FLAT3LIT:
			case FLAT3LIT_T:
				f3_l = (POLYF3LIT *)dst;
				f3_l->v0 = (unsigned short)poly.f3l->v0;
				f3_l->v1 = (unsigned short)poly.f3l->v1;
				f3_l->v2 = (unsigned short)poly.f3l->v2;
				f3_l->normal = (unsigned short)poly.f3l->normal;
				f3_l->r = (float)poly.f3l->color.r;
				f3_l->g = (float)poly.f3l->color.g;
				f3_l->b = (float)poly.f3l->color.b;
				break;
			case FLAT4LIT:
			case FLAT4LIT_T:
				f4_l = (POLYF4LIT *)dst;
				f4_l->v0 = (unsigned short)poly.f4l->v0;
				f4_l->v1 = (unsigned short)poly.f4l->v1;
				f4_l->v2 = (unsigned short)poly.f4l->v2;
				f4_l->v3 = (unsigned short)poly.f4l->v3;
				f4_l->normal = (unsigned short)poly.f4l->normal;
				f4_l->r = (float)poly.f4l->color.r;
				f4_l->g = (float)poly.f4l->color.g;
				f4_l->b = (float)poly.f4l->color.b;
				break;
			case GOUR3LIT:
			case GOUR3LIT_T:
				g3_l = (POLYG3LIT *)dst;
				g3_l->v0 = (unsigned short)poly.g3l->v0;
				g3_l->v1 = (unsigned short)poly.g3l->v1;
				g3_l->v2 = (unsigned short)poly.g3l->v2;
				g3_l->pn0 = (unsigned short)poly.g3l->pn0;
				g3_l->pn1 = (unsigned short)poly.g3l->pn1;
				g3_l->pn2 = (unsigned short)poly.g3l->pn2;
				g3_l->r = (float)poly.g3l->color.r;
				g3_l->g = (float)poly.g3l->color.g;
				g3_l->b = (float)poly.g3l->color.b;
				break;
			case GOUR4LIT:
			case GOUR4LIT_T:
				g4_l = (POLYG4LIT *)dst;
				g4_l->v0 = (unsigned short)poly.g4l->v0;
				g4_l->v1 = (unsigned short)poly.g4l->v1;
				g4_l->v2 = (unsigned short)poly.g4l->v2;
				g4_l->v3 = (unsigned short)poly.g4l->v3;
				g4_l->pn0 = (unsigned short)poly.g4l->pn0;
				g4_l->pn1 = (unsigned short)poly.g4l->pn1;
				g4_l->pn2 = (unsigned short)poly.g4l->pn2;
				g4_l->pn3 = (unsigned short)poly.g4l->pn3;
				g4_l->r = (float)poly.g4l->color.r;
				g4_l->g = (float)poly.g4l->color.g;
				g4_l->b = (float)poly.g4l->color.b;
				break;
			case TEXT3LIT:
			case TEXT3LIT_T:
				ft3_l = (POLYFT3LIT *)dst;
				ft3_l->texture_set = poly.ft3l->texture_set;
				ft3_l->v0 = (unsigned short)poly.ft3l->v0;
				ft3_l->v1 = (unsigned short)poly.ft3l->v1;
				ft3_l->v2 = (unsigned short)poly.ft3l->v2;
				ft3_l->normal = (unsigned short)poly.ft3l->normal;
				ft3_l->s0 = (float)poly.ft3l->uv0.u;
				ft3_l->t0 = (float)poly.ft3l->uv0.v;
				ft3_l->s1 = (float)poly.ft3l->uv1.u;
				ft3_l->t1 = (float)poly.ft3l->uv1.v;
				ft3_l->s2 = (float)poly.ft3l->uv2.u;
				ft3_l->t2 = (float)poly.ft3l->uv2.v;
				ft3_l->r = (float)poly.ft3l->color.r;
				ft3_l->g = (float)poly.ft3l->color.g;
				ft3_l->b = (float)poly.ft3l->color.b;
				break;
			case TEXT4LIT:
			case TEXT4LIT_T:
				ft4_l = (POLYFT4LIT *)dst;
				ft4_l->texture_set = poly.ft4l->texture_set;
				ft4_l->v0 = (unsigned short)poly.ft4l->v0;
				ft4_l->v1 = (unsigned short)poly.ft4l->v1;
				ft4_l->v2 = (unsigned short)poly.ft4l->v2;
				ft4_l->v3 = (unsigned short)poly.ft4l->v3;
				ft4_l->normal = (unsigned short)poly.ft4l->normal;
				ft4_l->s0 = (float)poly.ft4l->uv0.u;
				ft4_l->t0 = (float)poly.ft4l->uv0.v;
				ft4_l->s1 = (float)poly.ft4l->uv1.u;
				ft4_l->t1 = (float)poly.ft4l->uv1.v;
				ft4_l->s2 = (float)poly.ft4l->uv2.u;
				ft4_l->t2 = (float)poly.ft4l->uv2.v;
				ft4_l->s3 = (float)poly.ft4l->uv3.u;
				ft4_l->t3 = (float)poly.ft4l->uv3.v;
				ft4_l->r = (float)poly.ft4l->color.r;
				ft4_l->g = (float)poly.ft4l->color.g;
				ft4_l->b = (float)poly.ft4l->color.b;
				break;
			case GOURTEXT3LIT:
			case GOURTEXT3LIT_T:
				gt3_l = (POLYGT3LIT *)dst;
				gt3_l->texture_set = poly.gt3l->texture_set;
				gt3_l->v0 = (unsigned short)poly.gt3l->v0;
				gt3_l->v1 = (unsigned short)poly.gt3l->v1;
				gt3_l->v2 = (unsigned short)poly.gt3l->v2;
				gt3_l->pn0 = (unsigned short)poly.gt3l->pn0;
				gt3_l->pn1 = (unsigned short)poly.gt3l->pn1;
				gt3_l->pn2 = (unsigned short)poly.gt3l->pn2;
				gt3_l->s0 = (float)poly.gt3l->uv0.u;
				gt3_l->t0 = (float)poly.gt3l->uv0.v;
				gt3_l->s1 = (float)poly.gt3l->uv1.u;
				gt3_l->t1 = (float)poly.gt3l->uv1.v;
				gt3_l->s2 = (float)poly.gt3l->uv2.u;
				gt3_l->t2 = (float)poly.gt3l->uv2.v;
				gt3_l->r = (float)poly.gt3l->color.r;
				gt3_l->g = (float)poly.gt3l->color.g;
				gt3_l->b = (float)poly.gt3l->color.b;
				break;
			case GOURTEXT4LIT:
			case GOURTEXT4LIT_T:
				gt4_l = (POLYGT4LIT *)dst;
				gt4_l->texture_set = poly.gt4l->texture_set;
				gt4_l->v0 = (unsigned short)poly.gt4l->v0;
				gt4_l->v1 = (unsigned short)poly.gt4l->v1;
				gt4_l->v2 = (unsigned short)poly.gt4l->v2;
				gt4_l->v3 = (unsigned short)poly.gt4l->v3;
				gt4_l->pn0 = (unsigned short)poly.gt4l->pn0;
				gt4_l->pn1 = (unsigned short)poly.gt4l->pn1;
				gt4_l->pn2 = (unsigned short)poly.gt4l->pn2;
				gt4_l->pn3 = (unsigned short)poly.gt4l->pn3;
				gt4_l->s0 = (float)poly.gt4l->uv0.u;
				gt4_l->t0 = (float)poly.gt4l->uv0.v;
				gt4_l->s1 = (float)poly.gt4l->uv1.u;
				gt4_l->t1 = (float)poly.gt4l->uv1.v;
				gt4_l->s2 = (float)poly.gt4l->uv2.u;
				gt4_l->t2 = (float)poly.gt4l->uv2.v;
				gt4_l->s3 = (float)poly.gt4l->uv3.u;
				gt4_l->t3 = (float)poly.gt4l->uv3.v;
				gt4_l->r = (float)poly.gt4l->color.r;
				gt4_l->g = (float)poly.gt4l->color.g;
				gt4_l->b = (float)poly.gt4l->color.b;
				break;
		}

		size += PolySizes[polytype];
		poly.p += OUT_PolySizes[polytype];
	}

	return size;
}
#endif // stage 4
