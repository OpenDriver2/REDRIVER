/*
 * Engine/3dfx/object.c - model setup (relocation, bounds, rotation matrices) and object drawing
 *
 * Rebuilt from Driver_sym2.i64 (IDA folder "Engine\3dfx\object.c", 0x426e50-0x42c2f7).
 *
 * psx-pc: the PC object drawing made to draw the PSX models as they are (docs/psx_pc_render.md).
 * Only the functions that are used are here; the whole PC file is in game6.4g.
 *
 * [A] psx-pc, how the PSX models are drawn (package R): DrawObjectOS* set up the model as the PC
 * does (x_trans ..., the rotation of the object angle times the camera, cached per frame and
 * angle, FlipX, the camera position in model space) and draw it by its kind (DrawPsxObject):
 * - sprites (SHAPE_FLAG_SPRITE): the camera-facing matrix of the PSX (face_camera_work), the
 *   quads of Asm_PlotSprite (DrawSpriteModel);
 * - tiles (SHAPE_FLAG_WATER / SHAPE_FLAG_TILE, MODEL_FLAG_PATH / MODEL_FLAG_GRASS): the LOD of
 *   DrawTILES (Low2HighDetailTable / Low2LowerDetailTable, building_near_dist / far_dist), then
 *   the polygons of the model at any distance, no 3x3 grids (DrawTileModel, DrawTilePoly);
 * - buildings (the rest with a plane group table in point_normals): the plane groups of DrawTile
 *   as the PC's "first polygon of the normal" back-face test, each group lit as the PC lights a
 *   polygon (light_source in model space . the plane normal + ambient_light_level);
 * - generic models (no plane groups): the 56-entry tables of polydraw.c by the PSX type byte.
 */

#include <math.h>

#include "pc_types.h"		// [A] psx-pc: before driver.h, so asmmath.h declares the PC float math
#include "driver.h"
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/polydraw.h"
#include "Engine/3dfx/tset.h"
#include "D3DGlide/glide_ptrs.h"
#include "D3DGlide/glide_gl.h"
#include "game/testmath.h"
#include "game/glaunch.h"		// [A] psx-pc: gInMotel (DrawPsxObject)

// the number of object angles (the PSX cell object yang, matrixtable)
#define NUM_ANGLES			64

// a frustum plane: a x + b y + c z = d (world space)
typedef struct FPLANE
{
	float a;
	float b;
	float c;
	float d;
} FPLANE;

// the model being drawn (object.h)
float x_trans;
float y_trans;
float z_trans;
char FlipX;
MATRIX *CurrentRotationMatrix;
SVECTOR *input_vertices_ptr;
char do_clipping;

// the light: the direction to the light in the world (PC default) and its intensity per world
// axis (ChangeLightLevel)
// NOTE: [A] psx-pc: the PSX levels have no light vector; the PC default (0, 0, -1) is kept
VECTOR4 light_source = { 0.0f, 0.0f, -1.0f, 0.0f };

// the light source in model space of the four axis angles (GenerateAxisPrecalcs)
VECTOR4 prerot_light_source[4];

// [A] game6.4g shell.c: no far fade (the PC /NOFADE)
// NOTE: [A] psx-pc: no command line switch sets it (psx-pc has no shell.c); 0, the fade on
int gNoFarFade;

static FPLANE frustrum_left;
static FPLANE frustrum_right;
static FPLANE frustrum_top;

// [A] psx-pc: the frustum on the ground (FrustrumCheck2D, SetupFrustrum2D)
static float frustrum2d_fx, frustrum2d_fz;			/* the view direction on the ground, unit */
static float frustrum2d_tmin, frustrum2d_tmax;		/* the wedge edges: side / forward */
static float frustrum2d_nmin, frustrum2d_nmax;		/* 1 / the lengths of their normals */
static int frustrum2d_wide;							/* the wedge is half the ground or more */
static float frustrum2d_near;						/* the forward reach of the near rectangle */
static float frustrum2d_far_min, frustrum2d_far_max;	/* the forward range of the far one */

static void SetupFrustrum2D(void);
static FPLANE frustrum_bottom;
static FPLANE frustrum_near;
static FPLANE frustrum_far;

// [A] psx-pc: the float rotation of the 64 object angles (matrixtable, row form / 4096)
static MATRIX object_matrix_f[NUM_ANGLES];
static int object_matrices_made;

// the object rotation times the camera of each angle, made once a frame (the PC: 4096 angles)
MATRIX calculated_matrix[NUM_ANGLES];
int current_matrix_computed_val[NUM_ANGLES];
static char calculated_matrix_valid[NUM_ANGLES];		// [A] psx-pc: made at least once

// [A] psx-pc: the camera-facing rotation of the sprites (face_camera_work) and it times the camera
static MATRIX sprite_matrix_f;
static MATRIX sprite_draw_matrix;
static int sprite_matrix_computed_val;
static char sprite_matrix_valid;

static void SetModelLamps(VECTOR4 *pos, float radius);

// NOTE: [A] psx-pc: the bounding sphere of a car for its lamps (the PSX CAR_MODEL has none; the
// radius the PSX DrawCar tests the frustum with, cars.c CAR_FRUSTUM_RADIUS)
#define CAR_LAMP_RADIUS		800.0f

// [A]
// NOTE: [A] psx-pc: the PSX IMATRIX m (applied as m * v, 4096 = 1.0) as a float MATRIX of the PC
// row form (v * M): transposed / 4096 (object.h: the car and pedestrian drawing uses it too)
void PsxToFloatMatrix(IMATRIX *in, MATRIX *out)
{
	int j;
	int k;

	memset(out, 0, sizeof(MATRIX));

	for (j = 0; j < 3; j++)
		for (k = 0; k < 3; k++)
			out->m[j][k] = (float)in->m[k][j] / 4096.0f;
}

// [0x427176] [D] [A]
// NOTE: [A] psx-pc: the float rotation matrices of the 64 PSX object angles from matrixtable
// (the PC made 4096 of its own from the sine table into matrix_mem); made once. Renamed _f: the
// PSX CalcObjectRotationMatrices (draw.c) makes the integer ones.
void CalcObjectRotationMatrices_f(void)
{
	int i;

	if (object_matrices_made)
		return;

	for (i = 0; i < NUM_ANGLES; i++)
		PsxToFloatMatrix(&matrixtable[i], &object_matrix_f[i]);

	object_matrices_made = 1;
}

// [A]
// NOTE: [A] psx-pc: the draw matrix of an angle: its rotation times the camera
// (inv_camera_matrix_f), made once a frame (DRAW_FRAME_TAG) as the PC's calculated_matrix. The PC
// multiplied with MulMatrixB(camera_matrix, ...) in its own layout; here the plain product (row
// form: model -> world -> view).
// NOTE: [A] psx-pc: the frame tag is FrameCnt, not the PC's current_object_computed_value: the PSX
// one (draw.c DrawMap) is FrameCnt & 0xFF and repeats every 256 frames, which would keep a matrix
// of an angle not drawn since then.
#define DRAW_FRAME_TAG	FrameCnt
static MATRIX *ObjectDrawMatrix(int yang)
{
	CalcObjectRotationMatrices_f();

	if (!calculated_matrix_valid[yang] || current_matrix_computed_val[yang] != DRAW_FRAME_TAG)
	{
		MulMatrix(&object_matrix_f[yang], &inv_camera_matrix_f, &calculated_matrix[yang]);
		current_matrix_computed_val[yang] = DRAW_FRAME_TAG;
		calculated_matrix_valid[yang] = 1;
	}

	return &calculated_matrix[yang];
}

// [A]
// NOTE: [A] psx-pc: the sprite rotation (the PC: the object angle -camera_angle.vy): the PSX
// face_camera_work (camera.c, made every frame) times the camera, once a frame
static MATRIX *SpriteDrawMatrix(void)
{
	if (!sprite_matrix_valid || sprite_matrix_computed_val != DRAW_FRAME_TAG)
	{
		PsxToFloatMatrix(&face_camera_work, &sprite_matrix_f);
		MulMatrix(&sprite_matrix_f, &inv_camera_matrix_f, &sprite_draw_matrix);
		sprite_matrix_computed_val = DRAW_FRAME_TAG;
		sprite_matrix_valid = 1;
	}

	return &sprite_draw_matrix;
}

// [A]
// a view space vector into the world (camera_matrix_f), as the PC SetupFrustrum rotates
static void ViewToWorld(VECTOR4 *v)
{
	CurrentRotationMatrix = &camera_matrix_f;
	MatrixRotate(v);
}

// [A]
// the plane of the view normal (nx, ny, nz) (normalised) through the view point (px, py, pz)
static void SetFrustrumPlane(FPLANE *plane, float nx, float ny, float nz, float px, float py, float pz)
{
	VECTOR4 in;
	float len;

	len = (float)sqrt(nx * nx + ny * ny + nz * nz);

	in.vx = nx / len;
	in.vy = ny / len;
	in.vz = nz / len;
	in.vw = 0.0f;
	ViewToWorld(&in);

	plane->a = in.vx;
	plane->b = in.vy;
	plane->c = in.vz;

	in.vx = px;
	in.vy = py;
	in.vz = pz;
	in.vw = 0.0f;
	ViewToWorld(&in);

	in.vx += camera_position_f.vx;
	in.vy += camera_position_f.vy;
	in.vz += camera_position_f.vz;

	plane->d = in.vx * plane->a + in.vy * plane->b + in.vz * plane->c;
}

// [0x42845a] [D] [A]
// The six frustum planes in world space from the camera matrix, DIST, far_clip.
// NOTE: [A] psx-pc: the float camera camera_matrix_f / camera_position_f. The side planes go
// through the camera and the screen edges the PC uses (x +-320 * wide_aspect, y +-240 at DIST,
// the PSX picture); their normals from those edges (the PC took fixed ones from fsintab, which
// psx-pc does not have).
void SetupFrustrum(void)
{
	float hx;

	hx = 320.0f * wide_aspect;

	SetFrustrumPlane(&frustrum_left, -DIST, 0.0f, -hx, -hx, 0.0f, DIST);
	SetFrustrumPlane(&frustrum_right, DIST, 0.0f, -hx, hx, 0.0f, DIST);
	SetFrustrumPlane(&frustrum_top, 0.0f, -DIST, -240.0f, 0.0f, -240.0f, DIST);
	SetFrustrumPlane(&frustrum_bottom, 0.0f, DIST, -240.0f, 0.0f, 240.0f, DIST);
	SetFrustrumPlane(&frustrum_near, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 50.0f);
	SetFrustrumPlane(&frustrum_far, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, far_clip);
	SetupFrustrum2D();

	CurrentRotationMatrix = &inv_camera_matrix_f;

	SetFarFade(1);
}

// [A] game6.4g
// The world's polygons fade out towards far_clip, which only they are cut at. What the game draws
// further away on purpose (effects up to ooz_far_clip, the sun, searchlights) turns it off.
void SetFarFade(int on)
{
	gl_SetFarFade(on && !gNoFarFade ? far_clip : 0.0f);
}

// [0x428868] [D] [A]
// Sets far_clip and the far plane.
// NOTE: [A] the OpenGL device fades polygons out towards far_clip
// NOTE: [A] psx-pc: the float camera (camera_matrix_f, camera_position_f)
void SetFrustrumClip(int value)
{
	far_clip = (float)value;
	ooz_far_clip = value / 4 + value;

	SetFrustrumPlane(&frustrum_far, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, far_clip);
	SetupFrustrum2D();

	CurrentRotationMatrix = &inv_camera_matrix_f;

	SetFarFade(1);
}

// [A]
// NOTE: [A] psx-pc: the PC frustum on the ground (x, z) for FrustrumCheck2D: the wedge from the
// camera the corner rays of the view make there (the ground image of the view pyramid), and the
// forward range of its near and far rectangles.
static void SetupFrustrum2D(void)
{
	VECTOR4 v;
	float hx;
	float len;
	float fwd, side, t;
	int i;

	hx = 320.0f * wide_aspect;

	v.vx = 0.0f;
	v.vy = 0.0f;
	v.vz = 1.0f;
	v.vw = 0.0f;
	ViewToWorld(&v);

	len = (float)sqrt(v.vx * v.vx + v.vz * v.vz);
	frustrum2d_wide = len < 0.001f;

	if (frustrum2d_wide)
	{
		frustrum2d_fx = 0.0f;
		frustrum2d_fz = 1.0f;
	}
	else
	{
		frustrum2d_fx = v.vx / len;
		frustrum2d_fz = v.vz / len;
	}

	frustrum2d_tmin = 0.0f;
	frustrum2d_tmax = 0.0f;
	frustrum2d_near = 0.0f;
	frustrum2d_far_min = far_clip;
	frustrum2d_far_max = 0.0f;

	for (i = 0; i < 4; i++)
	{
		v.vx = (i & 1) ? hx : -hx;
		v.vy = (i & 2) ? 240.0f : -240.0f;
		v.vz = DIST;
		v.vw = 0.0f;
		ViewToWorld(&v);

		/* the corner ray at depth 1 */
		v.vx /= DIST;
		v.vz /= DIST;

		fwd = v.vx * frustrum2d_fx + v.vz * frustrum2d_fz;
		side = v.vx * frustrum2d_fz - v.vz * frustrum2d_fx;

		if (fwd < 0.001f)
			frustrum2d_wide = 1;
		else
		{
			t = side / fwd;

			if (i == 0 || t < frustrum2d_tmin)
				frustrum2d_tmin = t;
			if (i == 0 || t > frustrum2d_tmax)
				frustrum2d_tmax = t;
		}

		if (fwd * 50.0f > frustrum2d_near)
			frustrum2d_near = fwd * 50.0f;
		if (fwd * far_clip < frustrum2d_far_min)
			frustrum2d_far_min = fwd * far_clip;
		if (fwd * far_clip > frustrum2d_far_max)
			frustrum2d_far_max = fwd * far_clip;
	}

	frustrum2d_nmin = 1.0f / (float)sqrt(1.0f + frustrum2d_tmin * frustrum2d_tmin);
	frustrum2d_nmax = 1.0f / (float)sqrt(1.0f + frustrum2d_tmax * frustrum2d_tmax);
}

// [A]
// As FrustrumCheckFar (0 outside, 1 inside, 2 across the near plane, 3 across the far one), on the
// ground: pos the world position, radius on the ground. do_clipping is always set (its height
// is not known; it only adds the off screen test of the polygons, the clipping is OpenGL's).
// NOTE: [A] psx-pc: the PSX FrustrumCheck is in x, z only (frustrum_matrix has no y) and the
// bounding_sphere of the PSX models is their radius on the ground without the height: in 3D a
// tall model with its origin high up (New York, model 89, a building in 4 turned quarters with
// the origin 12900 up) was out of the top and bottom planes while its lower part was in view.
int FrustrumCheck2D(VECTOR4 *pos, float radius)
{
	float dx, dz;
	float fwd, side;
	float dist;

	dx = pos->vx - camera_position_f.vx;
	dz = pos->vz - camera_position_f.vz;

	fwd = dx * frustrum2d_fx + dz * frustrum2d_fz;
	side = dx * frustrum2d_fz - dz * frustrum2d_fx;

	do_clipping = 1;

	if (fwd - radius > frustrum2d_far_max)
		return 0;

	if (frustrum2d_wide)
	{
		if (fwd + radius <= 0.0f)
			return 0;
	}
	else
	{
		dist = (side - frustrum2d_tmax * fwd) * frustrum2d_nmax;

		if (dist >= radius)
			return 0;

		dist = (frustrum2d_tmin * fwd - side) * frustrum2d_nmin;

		if (dist >= radius)
			return 0;
	}

	if (fwd - radius < frustrum2d_near)
		return 2;

	if (fwd + radius > frustrum2d_far_min)
		return 3;

	return 1;
}

// [0x428be2] [D] [A]
// 0: outside; 1: inside; 2: crosses the near plane; 3: crosses the far plane (tested only when
// it does not cross the near one). Sets do_clipping when the sphere crosses a side plane.
// NOTE: [A] psx-pc: pos the world position (the cell object's, as float); no CamPerspectiveMode
// (psx-pc has no such camera mode: do_clipping only from the side planes)
int FrustrumCheckFar(VECTOR4 *pos, float radius)
{
	float dist;
	float neg_radius;
	float x;
	float y;
	float z;
	int zclip;

	zclip = 0;

	x = pos->vx;
	y = pos->vy;
	z = pos->vz;

	do_clipping = 0;

	dist = frustrum_left.a * x + frustrum_left.b * y + frustrum_left.c * z - frustrum_left.d;

	if (dist >= radius)
		return 0;

	neg_radius = -radius;

	if (dist < 0.0f && dist > neg_radius || dist >= 0.0f)
		do_clipping = 1;

	dist = frustrum_right.a * x + frustrum_right.b * y + frustrum_right.c * z - frustrum_right.d;

	if (dist >= radius)
		return 0;

	if (dist < 0.0f && dist > neg_radius || dist >= 0.0f)
		do_clipping = 1;

	dist = frustrum_near.a * x + frustrum_near.b * y + frustrum_near.c * z - frustrum_near.d;

	if (dist < 0.0f)
	{
		if (radius + dist >= 0.0f)
			zclip = 1;
	}
	else
	{
		dist -= radius;
		zclip = 1;
	}

	if (dist >= 0.0f)
		return 0;

	if (zclip == 0)
	{
		dist = frustrum_far.a * x + frustrum_far.b * y + frustrum_far.c * z - frustrum_far.d;

		if (dist > radius)
			return 0;

		if (dist > neg_radius)
			zclip = 2;
	}

	dist = frustrum_top.a * x + frustrum_top.b * y + frustrum_top.c * z - frustrum_top.d;

	if (dist >= radius)
		return 0;

	if (dist < 0.0f && dist > neg_radius || dist >= 0.0f)
		do_clipping = 1;

	dist = frustrum_bottom.a * x + frustrum_bottom.b * y + frustrum_bottom.c * z - frustrum_bottom.d;

	if (dist >= radius)
		return 0;

	if (dist < 0.0f && dist > neg_radius || dist >= 0.0f)
		do_clipping = 1;

	return zclip + 1;
}

// [0x428e98] [D] [A]
// The camera matrices of the four axis angles and the light source rotated into each, for the
// axis aligned models (DrawObjectOSUseAxisChecks).
// NOTE: [A] psx-pc: the axis angles are 0, 16, 32, 48 of the 64 PSX angles; the light into model
// space by MatrixRotateB of the row-form matrix (its inverse)
void GenerateAxisPrecalcs(void)
{
	int i;

	for (i = 0; i < 4; i++)
	{
		ObjectDrawMatrix(i * (NUM_ANGLES / 4));

		prerot_light_source[i] = light_source;
		CurrentRotationMatrix = &object_matrix_f[i * (NUM_ANGLES / 4)];
		MatrixRotateB(&prerot_light_source[i]);
	}

	CurrentRotationMatrix = &inv_camera_matrix_f;
}

//------------------------------------------------------------------------------------------
// [A] psx-pc: the kinds of the PSX models

// [A]
// NOTE: [A] psx-pc: the light of a building plane group as the PSX colours it (draw.c DrawTile,
// the planeColours of DrawMapPSX): the group header's colour index (bits 26-28, turned with the
// object angle unless bit 30 is set) is one of 8 directions; by day 0x80 .. 0x40 (facing 0 .. 4),
// at night and in the rain (the PSX: NightAmbient + 0 .. 0x40) see below; 0x80 is 1.0. The PSX models have no light
// vector for the PC light (light . normal): it lit the walls facing away from (0, 0, -1) black.
static float PlaneColourLight(unsigned int hi, int yang)
{
	int idx;
	int step;

	idx = hi >> 8;

	if ((hi & 0x4000) == 0)
		idx += (yang << 5) >> 6;

	idx = (idx & 0x1C) >> 2;
	step = idx <= 4 ? idx : 8 - idx;

	// NOTE: [A] psx-pc: at night and in the rain the PSX colours are NightAmbient + 0 .. 0x40, up to
	// 3.5 times the ground (NightAmbient alone): the walls look lit. As the PC darkens everything by
	// its ambient light, the walls here are the ground's light times the day share of their
	// direction (1.0 .. 0.5)
	if (gRainCount != 0 || gNight != 0)
		return (float)NightAmbient * (float)(0x80 - step * 0x10) / (128.0f * 128.0f);

	return (float)(0x80 - step * 0x10) / 128.0f;
}

// [A]
// NOTE: [A] psx-pc: a building (draw.c DrawTile): point_normals is its plane group table (word 0:
// bits 0-7 the group count, 16-31 the byte offset of the group headers after it; then light
// blocks of 6 words, 3 plane normals (4096 = 1) and distances, one block per 3 groups). A group
// facing away (bk + normal . cpos <= 0, cpos the object relative to the camera in model space,
// the PSX llv0bk) skips its polygons, as the PC skips the polygons of a back facing "first
// polygon of the normal"; in a group facing the camera the runs the camera is past are skipped
// (the PSX run list). The drawn polygons get the group's PSX light (PlaneColourLight,
// poly_light_intensity).
static void DrawBuildingGroups(MODEL *model, VECTOR4 *cpos, int yang, int clip)
{
	unsigned int *table;
	unsigned int *lights;
	unsigned int *gd;
	unsigned int hdr;
	unsigned int hi;
	unsigned int run;
	short lm[3][3];
	int bk[3];
	int dist[3];
	int campos[3];
	int groups;
	int count;
	int p;
	int i;

	table = (unsigned int *)model->point_normals;
	groups = table[0] & 0xFF;
	lights = table + 1;
	gd = (unsigned int *)((char *)lights + (table[0] >> 16));

	campos[0] = (int)floor(cpos->vx + 0.5f);
	campos[1] = (int)floor(cpos->vy + 0.5f);
	campos[2] = (int)floor(cpos->vz + 0.5f);

	polyblock = model->poly_block;

	while (groups > 0)
	{
		// Tile_SetLightMatrix: the next 3 plane normals and distances
		lm[0][0] = (short)lights[0];
		lm[0][1] = (short)(lights[0] >> 16);
		lm[0][2] = (short)lights[1];
		lm[1][0] = (short)(lights[1] >> 16);
		lm[1][1] = (short)lights[2];
		lm[1][2] = (short)(lights[2] >> 16);
		lm[2][0] = (short)lights[3];
		lm[2][1] = (short)(lights[3] >> 16);
		lm[2][2] = (short)lights[4];
		bk[0] = (int)lights[4] >> 16;
		bk[1] = (short)lights[5];
		bk[2] = (int)lights[5] >> 16;
		lights += 6;

		for (i = 0; i < 3; i++)
		{
			dist[i] = (int)((((long long)bk[i] << 12) + (long long)lm[i][0] * campos[0]
				+ (long long)lm[i][1] * campos[1] + (long long)lm[i][2] * campos[2]) >> 12);
		}

		for (p = 0; p < 3 && groups > 0; p++, groups--)
		{
			hdr = *gd++;
			hi = hdr >> 16;

			if (dist[p] <= 0)
			{
				// facing away: skip the run words and the polygons
				gd = (unsigned int *)((char *)gd + ((hdr >> 8) & 0xFF));
				polyblock += hi & 0x3FF;
				continue;
			}

			run = *gd;
			count = hdr & 0xFF;

			// the runs are sorted by distance: skip the ones the camera is past
			while (((int)(run << 16) >> 17) + dist[p] <= 0)
			{
				count -= run & 0x1F;
				polyblock += (run >> 14) & 0x3FC;
				run = *++gd;

				if (count <= 0)
				{
					// NOTE: the PSX loops on "break 1" here
					printError("DrawBuildingGroups: bad run list\n");
					poly_light_intensity = 1.0f;
					return;
				}
			}

			gd = (unsigned int *)((char *)gd + (run >> 24));

			poly_light_intensity = PlaneColourLight(hi, yang);

			do
				DrawBuildingPoly(clip);
			while (--count > 0);
		}
	}

	poly_light_intensity = 1.0f;
}

// [A]
// NOTE: [A] psx-pc: the modelpointers index of a model (the LOD tables are by type; the PC draw
// functions get the MODEL only): a small cache over a search of modelpointers; -1 none
static int ModelType(MODEL *model)
{
	static MODEL *cache_model[256];
	static short cache_type[256];
	int h;
	int i;

	h = ((unsigned int)(size_t)model >> 4) & 255;

	if (cache_model[h] == model && modelpointers[cache_type[h]] == model)
		return cache_type[h];

	for (i = 0; i < 804; i++)
	{
		if (modelpointers[i] == model)
		{
			cache_model[h] = model;
			cache_type[h] = (short)i;
			return i;
		}
	}

	return -1;
}

// [A]
// NOTE: [A] psx-pc: the polygons of a tile model by their 3-bit modes: the first one's mode 0,
// then 3 bits each of modes
static void DrawTileModes(MODEL *model, unsigned int modes, int near_tile, int clip)
{
	int mode;
	int i;

	polyblock = model->poly_block;
	mode = 0;

	for (i = 0; i < model->num_polys; i++)
	{
		DrawTilePoly(mode, near_tile, clip);

		mode = modes & 7;
		modes >>= 3;
	}
}

// [A]
// NOTE: [A] psx-pc: a tile (tile.c DrawTILES): the LOD by the view depth z (building_near_dist,
// building_far_dist, Low2LowerDetailTable / Low2HighDetailTable), then far: a flat model as one
// quad or Tile1x1 (modes of word 0x24); near: the polygons of the model (PlotBuildingModel). The
// distances are set so that the far ones are not used (glaunch.c TILE_DETAIL_DISTANCE)
// NOTE: [A] psx-pc: the PSX drew the near model past 2000 as 3x3 grids of SubDivisionArrays (TileNxN,
// Tiles_DrawFlatModel), against its affine textures. The grids end up to 45 units inside the model's
// vertices, which the kerbs keep: a gap between the pavement and its kerb.
static void DrawTileModel(MODEL *model, float depth, int clip)
{
	unsigned int *words;
	int type;
	int z;

	z = (int)depth;
	type = ModelType(model);

	if (z > building_near_dist)
	{
		if (type >= 0 && z > building_far_dist && Low2LowerDetailTable[type] != 0xFFFF)
			model = modelpointers[Low2LowerDetailTable[type]];

		input_vertices_ptr = (SVECTOR *)model->vertices;
		words = (unsigned int *)(model + 1);

		if (model->shape_flags & 0x20)
			DrawTileFlatModelFT4(model, clip);
		else
			DrawTileModes(model, words[0] >> 2, 0, clip);
	}
	else
	{
		if (type >= 0 && Low2HighDetailTable[type] != 0xFFFF)
			model = modelpointers[Low2HighDetailTable[type]];

		input_vertices_ptr = (SVECTOR *)model->vertices;
		words = (unsigned int *)(model + 1);

		DrawTileModes(model, words[0] >> 2, 1, clip);
	}
}

// [A]
// NOTE: [A] psx-pc: a generic model: its polygons through the PSX type tables of polydraw.c,
// stopping at a type without a handler (PlotMDL_less_than_128 has none of them)
static void DrawGenericPolys(MODEL *model, int clip)
{
	void (**DrawFunction)(int);
	int type;
	int i;

	if (clip == 1)
		DrawFunction = ClipNearPolygonDrawFunction_Glide;
	else if (clip)
		DrawFunction = ClipFarPolygonDrawFunction_Glide;
	else
		DrawFunction = PolygonDrawFunction_Glide;

	polyblock = model->poly_block;

	for (i = 0; i < model->num_polys; i++)
	{
		type = *(unsigned char *)polyblock & 0x1F;

		if (DrawFunction[type] == NULL || PolySizes[type] == 0)
			break;

		DrawFunction[type](0);
	}
}

// [A]
// NOTE: [A] psx-pc: whether a model is a tile (docs/psx_pc_render.md)
static int IsTileModel(MODEL *model)
{
	return (model->shape_flags & (SHAPE_FLAG_WATER | SHAPE_FLAG_TILE)) || (model->flags2 & (MODEL_FLAG_PATH | MODEL_FLAG_GRASS));
}

// kinds for DrawPsxObject
#define KIND_AUTO			0
#define KIND_GENERIC		1

// the distance past the bounding sphere the vertices are tested at: the highest model (17000) at a camera
// pitch of about 30 degrees
#define NEAR_TEST_DIST		8500.0f
#define NEAR_PLANE_Z		50.0f		// polydraw.c NEAR_CLIP_Z

// [A]
// NOTE: psx-pc: whether a vertex of the model is nearer than the near plane, with the rotation
// (CurrentRotationMatrix) and z_trans set for the drawing
static int ModelCrossesNear(MODEL *model)
{
	MATRIX *m;
	SVECTOR *v;
	int i;

	m = CurrentRotationMatrix;
	v = (SVECTOR *)model->vertices;

	for (i = 0; i < model->num_vertices; i++, v++)
	{
		if (v->vx * m->m[0][2] + v->vy * m->m[1][2] + v->vz * m->m[2][2] + z_trans < NEAR_PLANE_Z)
			return 1;
	}

	return 0;
}

// [A]
// NOTE: [A] psx-pc: the body of the DrawObjectOS* functions (the PC set up each the same way):
// the model, the draw matrix of yang (or the sprite's), the translation (FlipX), the camera
// position and the light in model space, then the drawing by the model kind
// NOTE: [A] psx-pc: the bounding sphere of most PSX models is their radius on the ground (no height), so
// FrustrumCheckFar can miss that a high vertex is behind the camera: near the camera the vertices are tested
// (ModelCrossesNear), else such a polygon was drawn over the screen
static void DrawPsxObject(MODEL *model, int yang, VECTOR4 *pos, int clip, int kind)
{
	MATRIX flipmat;
	MATRIX *drawmat;
	VECTOR4 cpos;
	VECTOR4 light;
	int sprite;

	sprite = kind == KIND_AUTO && (model->shape_flags & SHAPE_FLAG_SPRITE);

	// Asm_PlotSprite: not drawn near or behind the camera
	if (sprite && pos->vz <= 100.0f)
		return;

	yang &= NUM_ANGLES - 1;

	if (FlipX)
		x_trans = -pos->vx;
	else
		x_trans = pos->vx;

	y_trans = pos->vy;
	z_trans = pos->vz;

	input_vertices_ptr = (SVECTOR *)model->vertices;

	SetModelLamps(pos, (float)model->bounding_sphere);

	// [A] psx-pc: the world of LA is drawn at full light with dark textures
	lamps_on_night_textures = num_potential_lamps != 0 && GameLevel == 3 && gNight == 0;
	gl_SetBrightColours(lamps_on_night_textures);

	drawmat = sprite ? SpriteDrawMatrix() : ObjectDrawMatrix(yang);

	// the light in model space
	light = light_source;
	CurrentRotationMatrix = &object_matrix_f[yang];
	MatrixRotateB(&light);

	// the object relative to the camera in model space
	CurrentRotationMatrix = drawmat;

	cpos = *pos;
	MatrixRotateB(&cpos);

	if (FlipX)
	{
		flipmat = *drawmat;
		flipmat.m[0][0] = -flipmat.m[0][0];
		flipmat.m[1][0] = -flipmat.m[1][0];
		flipmat.m[2][0] = -flipmat.m[2][0];

		CurrentRotationMatrix = &flipmat;
	}

	if (clip == 0 && pos->vz < (float)model->bounding_sphere + NEAR_TEST_DIST && ModelCrossesNear(model))
		clip = 1;

	poly_smooth_quads = sprite || (model->flags2 & MODEL_FLAG_TREE) != 0;

	if (sprite)
		DrawSpriteModel(model, clip);
	else if (kind == KIND_AUTO && gInMotel == 1 && !IsTileModel(model))
		DrawMotelModelPolys(model, clip);	/* the PSX DrawMotelModel: the other models of the motel */
	else if (kind == KIND_GENERIC || model->point_normals == 0 && !IsTileModel(model))
		DrawGenericPolys(model, clip);
	else if (IsTileModel(model))
		DrawTileModel(model, pos->vz, clip);
	else
		DrawBuildingGroups(model, &cpos, yang, clip);

	poly_smooth_quads = 0;

	current_vertex_computed_value++;
	num_potential_lamps = 0;
	lamps_on_night_textures = 0;
	gl_SetBrightColours(0);
}

// [0x42a993] [D] [A]
// Draws a model at an object angle without the matrix cache of the PC.
// NOTE: [A] psx-pc: the PSX model by its kind (DrawPsxObject); the draw matrix is the cached one
// (the PC made it again each time, the result is the same)
void DrawObjectOS(MODEL *model, int yang, VECTOR4 *pos, char clip_mode)
{
	DrawPsxObject(model, yang, pos, clip_mode, KIND_AUTO);
}

// [0x4296b3] [D] [A]
// Draws a model at an object angle, the draw matrix made once a frame per angle.
// NOTE: [A] psx-pc: the PSX model by its kind (DrawPsxObject)
void DrawObjectOSReuseMatrices(MODEL *model, int yang, VECTOR4 *pos, char clip_mode)
{
	DrawPsxObject(model, yang, pos, clip_mode, KIND_AUTO);
}

// [0x42ab4e] [D] [A]
// Draws water.
// NOTE: [A] psx-pc: the PSX water is a tile (SHAPE_FLAG_WATER, DrawTILES), drawn as one with its
// own textures; the PC wave sway and gWaterTexture are not used
void DrawBoatModel(MODEL *model, int yang, VECTOR4 *pos, char clip_mode)
{
	DrawPsxObject(model, yang, pos, clip_mode, KIND_AUTO);
}

//------------------------------------------------------------------------------------------
// [A] psx-pc (package A): the models drawn with a rotation of their own (cars, wheels, the
// pedestrian heads)

// [A]
// NOTE: [A] psx-pc: the set up the PC DrawObject / DrawCarModel do for a model with its own
// rotation: the translation (x negated with FlipX), the draw matrix = matrix (model -> world, the
// row form) times the camera (inv_camera_matrix_f; the PC: MulMatrixB(camera_matrix, matrix)), its
// x column negated with FlipX, made the current rotation
static void SetupObjectMatrix(MATRIX *matrix, VECTOR4 *pos, MATRIX *drawmat)
{
	if (FlipX)
		x_trans = -pos->vx;
	else
		x_trans = pos->vx;

	y_trans = pos->vy;
	z_trans = pos->vz;

	MulMatrix(matrix, &inv_camera_matrix_f, drawmat);

	if (FlipX)
	{
		drawmat->m[0][0] = -drawmat->m[0][0];
		drawmat->m[1][0] = -drawmat->m[1][0];
		drawmat->m[2][0] = -drawmat->m[2][0];
	}

	CurrentRotationMatrix = drawmat;
}

// [0x4290d9] [D] [A]
// Draws a model with an arbitrary rotation. clip_mode: 0 none, 1 near plane, else far plane.
// NOTE: [A] psx-pc: the PSX MODEL (matrix: its rotation into the world, the PC row form; position:
// relative to the camera in view space) drawn as a generic model, polygon by polygon through the
// PSX type tables of polydraw.c (PolygonDrawFunction_Glide ...): the PSX back-face test of each
// polygon (NormalClip) in place of the PC's per normal one, the PSX colours (combointensity) in
// place of the PC light (the PSX models have no PC planes / lit normals); a sprite model is not turned to the camera (no caller draws one)
void DrawObject(MODEL *model, MATRIX *matrix, VECTOR4 *position, char clip_mode)
{
	MATRIX drawmat;

	input_vertices_ptr = (SVECTOR *)model->vertices;

	SetModelLamps(position, (float)model->bounding_sphere);

	SetupObjectMatrix(matrix, position, &drawmat);
	DrawGenericPolys(model, clip_mode);

	current_vertex_computed_value++;
	num_potential_lamps = 0;

	CurrentRotationMatrix = &inv_camera_matrix_f;
}

// [0x42af61] [D] [A]
// Draws a car body.
// NOTE: [A] psx-pc: the PSX car (cars.c): car is the CAR_MODEL of its model slot (the polygon
// lists buildNewCarFromModel made from the PSX model, vlist the dented vertices of the car), ghost
// the PSX transparent flag; the polygons are drawn by plotNewCarModel (cars.c, the PSX order of
// the lists and their words: palette, damage uvs, shine) whose plotters draw through polydraw.c
// DrawCarPolys in clip_mode (poly_clip_mode). In place of the PC's arguments (id, carmodel,
// maxdamage, shine): the PSX shine is the PSX polygons of the shiny lists (the player's model),
// queued and drawn after the car (SetupCarShine / DrawCarShine, the PC once a frame); no PC light
// (the PSX cars take combointensity), no back-face planes (the PSX NormalClip of each polygon), the
// lamps within CAR_LAMP_RADIUS, no bilinear filter switch (the texture filter is glide_gl's setting).
void DrawCarModel(CAR_MODEL *car, MATRIX *matrix, VECTOR4 *pos, char clip_mode, int ghost)
{
	MATRIX drawmat;

	poly_clip_mode = clip_mode;
	input_vertices_ptr = car->vlist;

	SetModelLamps(pos, CAR_LAMP_RADIUS);

	SetupObjectMatrix(matrix, pos, &drawmat);

	SetupCarShine();
	plotNewCarModel(car, ghost);
	num_potential_lamps = 0;	// the shine is not lit (the PC SetShine)
	DrawCarShine();

	current_vertex_computed_value++;

	poly_clip_mode = 0;
	CurrentRotationMatrix = &inv_camera_matrix_f;
}

// [A]
// NOTE: [A] psx-pc: a car wheel as the PC DrawCarWheels draws one (DrawObject of the wheel model
// with the car's, or the steered, matrix), the polygons as the PSX DrawWheelObject colours them
// (polydraw.c DrawWheelPolys); verts the spun rim vertices the PSX passes (those of the clean or
// fast model, also for the damaged one)
void DrawWheelModel(MODEL *model, SVECTOR *verts, MATRIX *matrix, VECTOR4 *pos, char clip_mode, int transparent)
{
	MATRIX drawmat;

	poly_clip_mode = clip_mode;
	input_vertices_ptr = verts;

	SetModelLamps(pos, (float)model->bounding_sphere);

	SetupObjectMatrix(matrix, pos, &drawmat);
	DrawWheelPolys(model, transparent);

	current_vertex_computed_value++;
	num_potential_lamps = 0;

	poly_clip_mode = 0;
	CurrentRotationMatrix = &inv_camera_matrix_f;
}

// [A]
// NOTE: [A] psx-pc: a low detail car (the PC DrawCar draws it with DrawCarModel): the PSX low
// detail MODEL drawn as draw.c RenderModel draws it for the car (the polygon handlers of the car
// palette, the dent uvs: polydraw.c DrawCarLowPolys)
void DrawCarLowModel(MODEL *model, MATRIX *matrix, VECTOR4 *pos, char clip_mode, int palette)
{
	MATRIX drawmat;

	poly_clip_mode = clip_mode;
	input_vertices_ptr = (SVECTOR *)model->vertices;

	SetModelLamps(pos, CAR_LAMP_RADIUS);

	SetupObjectMatrix(matrix, pos, &drawmat);
	DrawCarLowPolys(model, palette);

	current_vertex_computed_value++;
	num_potential_lamps = 0;

	poly_clip_mode = 0;
	CurrentRotationMatrix = &inv_camera_matrix_f;
}

//------------------------------------------------------------------------------------------
// the lamps: the dynamic lights of the PC (headlights, sirens, street lamps, explosions) that
// light the models drawn after them (polydraw.c DrawPsxPoly)

int num_lamps;
GAMELAMP lamps[MAX_LAMPS];
int num_potential_lamps;
int lamps_on_night_textures;
int potential_lamps[MAX_LAMPS];		// indices into lamps reaching the model being drawn
int num_pending_lamps;
PENDING_LAMP plamps[MAX_LAMPS];

// [0x426e50] [D]
void FlushLamps(void)
{
	num_lamps = 0;
}

// [A]
// NOTE: [A] psx-pc: PositionVisible within the PSX window, visible past it
static int LampInPvs(IVECTOR *pos)
{
	int dx;
	int dz;

	dx = (pos->vx + units_across_halved) / CELL_SIZE - current_cell_x;
	dz = (pos->vz + units_down_halved) / CELL_SIZE - current_cell_z;

	if (ABS(dx) > view_dist || ABS(dz) > view_dist)
		return 1;

	return PositionVisible(pos);
}

// [0x426e5f] [D] [A]
// Adds a lamp lighting the models this frame when it is in the PVS and the view (or the rear
// view mirror's); stored in camera space.
// NOTE: [A] psx-pc: pos is a PSX world position (y down, as the float camera); the PVS is the
// PSX one (PositionVisible: CurrentPVS of the PSX window, made by SetupDrawMapPSX; a lamp past the
// window is visible, as DrawMap draws the cells there: LampInPvs), the view the float frustum
// (FrustrumCheckFar, whose do_clipping is put back); camera_position_f and inv_camera_matrix_f
// are the PC camera_position and inv_camera_matrix
// NOTE: [A] with OPENDRIVER_SMOOTH_LAMPS the range is LAMP_RANGE_SCALE times larger: the inverse
// square falloff (AddLampLight) is dim at the original range, the light goes on past it
void AddLamp(VECTOR4 *pos, int range, int red, int green, int blue)
{
	GAMELAMP *lamp;
	IVECTOR ipos;
	VECTOR4 v;
	char clipping;
	int visible;

	if (num_lamps == MAX_LAMPS)
		return;

#ifdef OPENDRIVER_SMOOTH_LAMPS
	range *= LAMP_RANGE_SCALE;
#endif

	ipos.vx = (int)pos->vx;
	ipos.vy = (int)pos->vy;
	ipos.vz = (int)pos->vz;

	if (!LampInPvs(&ipos))
		return;

	clipping = do_clipping;

	visible = FrustrumCheckFar(pos, (float)range);

	if (visible == 0 && gDoRearViewMirror == 1)
	{
		// the position mirrored through the camera
		v.vx = camera_position_f.vx - pos->vx;
		v.vy = camera_position_f.vy - pos->vy;
		v.vz = camera_position_f.vz - pos->vz;

		v.vx += camera_position_f.vx;
		v.vy += camera_position_f.vy;
		v.vz += camera_position_f.vz;

		visible = FrustrumCheckFar(&v, (float)range);
	}

	do_clipping = clipping;

	if (visible == 0)
		return;

	v.vx = pos->vx - camera_position_f.vx;
	v.vy = pos->vy - camera_position_f.vy;
	v.vz = pos->vz - camera_position_f.vz;

	CurrentRotationMatrix = &inv_camera_matrix_f;
	MatrixRotate(&v);

	lamp = &lamps[num_lamps++];

	lamp->position.vx = v.vx;
	lamp->position.vy = v.vy;
	lamp->position.vz = v.vz;

	lamp->radius = range;
	lamp->sqradius = (float)(range * range);
	lamp->scale = 1.0f / lamp->sqradius;

	lamp->color.vx = (float)((gLampDawnScale * red) >> 8);
	lamp->color.vy = (float)((gLampDawnScale * green) >> 8);
	lamp->color.vz = (float)((gLampDawnScale * blue) >> 8);
}

// [0x4270a4] [D] [A]
// The lamps whose range reaches the model's bounding sphere, into potential_lamps.
// NOTE: [A] psx-pc: the bounding sphere given (CalcVisibleLamps of the models below: the PSX
// MODEL's); pos the model in view space
void CalcVisibleLampsRadius(VECTOR4 *pos, float radius)
{
	GAMELAMP *lamp;
	float dist;
	float dx;
	float dy;
	float dz;
	int i;

	lamp = lamps;
	num_potential_lamps = 0;

	for (i = 0; i < num_lamps; i++)
	{
		dist = (float)lamp->radius + radius;
		dist = dist * dist;

		dx = pos->vx - lamp->position.vx;
		dy = pos->vy - lamp->position.vy;
		dz = pos->vz - lamp->position.vz;

		if (dx * dx + dy * dy + dz * dz < dist)
			potential_lamps[num_potential_lamps++] = i;

		lamp++;
	}
}

// [A]
// NOTE: [A] psx-pc: the lamps of a model about to be drawn, as the PC draw functions begin: those
// reaching it when there are any, else none
static void SetModelLamps(VECTOR4 *pos, float radius)
{
	if (num_lamps)
		CalcVisibleLampsRadius(pos, radius);
	else
		num_potential_lamps = 0;
}

// [A]
// NOTE: [A] psx-pc: the matrices of the object angles and of the sprites made again at their next
// use (a second view of the frame: the rear view mirror)
void InvalidateObjectMatrices(void)
{
	memset(calculated_matrix_valid, 0, sizeof(calculated_matrix_valid));
	sprite_matrix_valid = 0;
}
