#include "driver.h"
/* IDA folder: GAME\SHADOW.C, addresses 0x29980-0x2BDE0.
   Driver 1 PSX - tyre tracks, car shadows and the light pool clipping pipeline. */

#include "../dr_types.h"

#include <math.h>
#include <string.h>

/* [A] psx-pc: the PC drawing (docs/psx_pc_render.md, wave 2 package S): the car shadows, tyre
   tracks and light pools through Glide as the PC shadow.c draws them */
#include "pc_types.h"
#include "config.h"
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/polydraw.h"
#include "Engine/3dfx/tset.h"
#include "game/testmath.h"
#include "D3DGlide/glide_ptrs.h"
#include "D3DGlide/glide_gl.h"	// [A] psx-pc: gl_SetSubtract

/* NOTE: [A] psx-pc: game/asmmath.h declares the PC float math only where pc_types.h came before it */
void MatrixRotate(VECTOR4 *v);


/* tyre tracks */
#define TRACK_HALF_WIDTH		40		/* p1/p3 are offset this far sideways from p2/p4 */
#define TRACK_GROUND_LIFT		10		/* the quad sits this far above the wheel height */
#define TRACK_SMOKE_LIFT		50		/* tyre smoke starts this far above the wheel */
#define TRACK_SMOKE_PERIOD		3		/* smoke_count & 3 == 1: one puff every 4 tracks */
#define TRACK_SURFACE_ROAD		1
#define TRACK_SURFACE_GRASS		2
#define TRACK_ROAD_GREY			26
#define TRACK_GRASS_R			17
#define TRACK_GRASS_GB			35
#define TRACK_REAR_WHEEL_X		25		/* the second rear wheel is moved out this far */

/* car shadows */
#define SHADOW_GREY				80

/* light pools */
#define POOL_NEAR_Z				1001	/* pool quads with a nearer corner are clipped */

#define TPAGE_SEMITRANS_SUB		0x40	/* tpage abr 2: subtractive blending */

/* Data owned by this file: the IDB types and initial values, in address order. */
IVECTOR tyreGrassSmokePos = { 0, 50 };	/* 0x10420 */
// NOTE: guess, the 7 words after the "CARSHAD" string of InitShadow (0x96954; the IDB shows them
// as the tail of a char[36]): scratchpad addresses nothing references. They lie between
// shadow.c's and draw.c's small data, so the owner file is ambiguous.
static unsigned int shadow_unused_9695C[7] =	/* 0x9695C */
{
	0x1F800020, 0x1F800080, 0x1F800100, 0x1F800000, 0x1F800040, 0x1F800040, 0
};
/* NOTE: _numcv (0x97160) and _lastcv (0x97170) have no type in the IDB, so the data generator
   skips them; they are only used here. int as the decompile treats them. */
int numcv;							/* 0x97160 */
static int shadow_unused_97164[3];	/* 0x97164 */
int lastcv;							/* 0x97170 */
UV shadowuv;	/* 0x97174 */
static int shadow_unused_97180;	/* 0x97180 */
int gShadowTexturePage;	/* 0x97184 */
int gShadowTextureNum;	/* 0x97188 */
short light_col;	/* 0x97484 */
int Cont[4];	/* 0xA1C08 */
// NOTE: guess, the shadow_unused_A* blocks are the unreferenced bss between this file's items
static int shadow_unused_A1C18[16];	/* 0xA1C18 */
SVECTOR cv[12];	/* 0xA1C58 */
static int shadow_unused_A1CB8[5];	/* 0xA1CB8 */
int num_tyre_tracks[4];	/* 0xA1CCC */
static int shadow_unused_A1CDC[256];	/* 0xA1CDC */
IVECTOR tyre_save_positions[4];	/* 0xA20DC */
IVECTOR tyre_new_positions[4];	/* 0xA211C */
static int shadow_unused_A215C[4];	/* 0xA215C */
static int shadow_unused_A293C[4];	/* 0xA293C */
int smoke_count[4];	/* 0xA294C */
TYRE_TRACK track_buffer[4][64];	/* 0xA295C */
static int shadow_unused_A5D5C[8];	/* 0xA5D5C */
int tyre_track_offset[4];	/* 0xA5D7C */
TEXTURE_DETAILS gTyreTexture;	/* 0xBBE44 */

/* [A] psx-pc: the Glide state of the PC drawing (polydraw.c: its last_state values and
   SetTransparency modes, set the same way so polydraw and these share last_state / last_trans_on) */
#define PC_STATE_FLAT3			0x0
#define PC_STATE_TEXT3			0x4
#define PC_TRANS_NONE			0
#define PC_TRANS_SUBTRACT		2		/* B * (1 - F): the PC shadows */
#define PC_TRANS_ADD			3		/* B + F */
#define PC_NEAR_Z				50.0f	/* the PC near plane (polydraw NEAR_CLIP_Z, DrawShadow, DrawTyreTracks) */
#define PC_FAR_Z				45000.0f	/* DrawShadow, DrawTyreTracks: nothing farther */
#define PC_MAX_POLY_POINTS		8
#define PSX_COLOUR_SCALE		2.0f	/* the PSX textured colour 128 = 1.0 (the Glide 255) */
#define SHADOW_DEPTH_BIAS		(-768)	/* DrawShadow: the detailed shadow grid */
/* NOTE: psx-pc: guess: the light pools lie on the ground as the detailed shadow does */
#define POOL_DEPTH_BIAS			(-768)

/* [A] psx-pc: the tpage / clut words of the car shadow quads (shadowPolys of the PSX), set by
   InitShadow; the colour and u/v are SHADOW_GREY and shadowuv (PlaceShadowForCar) */
static unsigned short shadowTPage;
static unsigned short shadowClut;
/* [A] psx-pc: the view vertices of the light pool points (sQuadSetViews, debris.c
   PlacePoolForCar): the PC view space (inv_camera_matrix_f, no PSX aspect) */
static const SVECTOR *poolBase;
static const VECTOR4 *poolViews;
static int poolCount;

/* [A] psx-pc: the tyre tracks of the PC version (game6.4g/shadow.c, handling.c CheckCarEffects /
   CheckOtherCarEffects): a ring of quads for each of the 4 wheels of the player (set 0) and of the
   tracked car (set 1), in float. They are drawing data only: the hooks in CheckCarEffects /
   CheckOtherCarEffects read the cars and write nothing the step reads (MapHeight's savemapinfo is
   put back), no rand, no GTE. The PSX tracks (track_buffer, the 2 rear wheels) are still made by
   the step, as they spawn the smoke and set gPlayerOnGrass; only their drawing is replaced. */
#define PCTRACK_COUNT			256		/* num_tracks of the PC */
#define PCTRACK_SETS			2		/* the player, the tracked car */
#define PCTRACK_WHEEL_X			25		/* the track is this far outside the wheel */
#define PCTRACK_HALF_WIDTH		50.0f	/* p1 / p3 are this far across from p2 / p4 */
#define PCTRACK_LIFT			20		/* the quad is this far above the ground */
#define PCTRACK_SKID_VEL		15000	/* a wheel velocity above this lays down tracks */
#define PCTRACK_DRAW_DIST		6000.0f	/* tracks farther than this from the camera (x or z) are not drawn */
#define PCTRACK_MAX_STEP		2000	/* a longer move (a new car, a camera cut) starts a new run */

#define SHADOW_GRID_LIFT		10		/* the detailed shadow is this far above the ground */
#define SHADOW_GRID_UNEVEN		10		/* shadow points this far apart in height make the grid */

// [A] a tyre track quad of the PC: p1 p2 the old end (p1 across), p3 p4 the new one, in world
// x / drawn y (down, as -height) / z
typedef struct PC_TRACK
{
	char type;					/* 1: continues the quad before */
	char surface;				/* 0 the first quad of a run (fades in), 1 a middle one, 2 the newest (fades out) */
	char shade;					/* 1 on grass */
	float p[4][3];
} PC_TRACK;

static PC_TRACK pcTracks[PCTRACK_SETS][4][PCTRACK_COUNT];
static int pcTrackStart[PCTRACK_SETS][4];
static int pcTrackCount[PCTRACK_SETS][4];
static PC_TRACK *pcTrackLast[PCTRACK_SETS][4];
static float pcTrackOld[PCTRACK_SETS][4][3];	/* the wheel positions of the last step: x, height, z */
static int pcTrackOldValid[PCTRACK_SETS];
static int pcTrackState[PCTRACK_SETS][4];		/* -1: the wheel laid no track last step */
static int pcSmokeCount[PCTRACK_SETS][4];		/* smoke_count of the PSX for the front wheels */

//------------------------------------------------------------------------------------------
// [A] psx-pc: the Glide drawing of sky.c and shadow.c
// NOTE: not functions in the PC: its draw functions write these blocks out (DrawTyreTracks,
// DrawShadow, DrawLensFlare, DisplayFlare)

// [A]
// The colour combine of the textured polygons (polydraw.c SetTexturedColorCombine: texture x
// iterated colour, the texel 0x0000 cut by the alpha test) and the texture of the PSX page tpage
// with the CLUT clut (SetPsxTexture).
void PcSetTexturedState(int tpage, int clut)
{
	if (last_state != PC_STATE_TEXT3)
	{
		grColorCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE);
		grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXTRUE);
		grAlphaTestFunction(GR_CMP_GREATER);
		last_state = PC_STATE_TEXT3;
	}

	SetPsxTexture(tpage, clut);
}

// [A]
// The colour combine of the untextured polygons (polydraw.c SetFlatColorCombine).
void PcSetFlatState(void)
{
	if (last_state != PC_STATE_FLAT3)
	{
		grColorCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
		grAlphaCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
		last_state = PC_STATE_FLAT3;
	}
}

// [A]
// The blend of polydraw.c SetTransparency: 0 opaque, 2 subtractive (1 - src colour), 3 additive.
void PcSetTrans(int trans)
{
	if (last_trans_on != trans)
	{
		switch (trans)
		{
			case PC_TRANS_NONE:
				grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
			case PC_TRANS_SUBTRACT:
				grAlphaBlendFunction(GR_BLEND_ZERO, GR_BLEND_ONE_MINUS_SRC_COLOR, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
			case PC_TRANS_ADD:
				grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
		}

		last_trans_on = trans;
	}
}

// [A]
// A screen quad in the PSX vertex order (0 1 2 3: two triangles 0 1 2 and 1 3 2), as the PC
// draws its screen quads (DisplayFlare: guDrawTriangleWithClip).
void PcScreenQuad(GrVertex *v)
{
	guDrawTriangleWithClip(&v[0], &v[1], &v[2]);
	guDrawTriangleWithClip(&v[1], &v[3], &v[2]);
}

// [A]
// A polygon of n view space points p[] (perimeter order; a fan from p[0]) with the texel u, v
// s[] / t[] and the Glide colours rgb[n * 3]: clipped at the PC near plane (as ClipTestScale*),
// projected as VertexRotatePers does (DIST, ooz_table, screen_xmid / screen_ymid,
// VERTEX_SNAPPER) and drawn as Glide triangles (guDrawTriangleWithClip) in the state set before.
// s / t NULL: untextured.
void PcViewPoly(int n, const VECTOR4 *p, const float *s, const float *t, const float *rgb)
{
	VECTOR4 cp[PC_MAX_POLY_POINTS];
	float cs[PC_MAX_POLY_POINTS];
	float ct[PC_MAX_POLY_POINTS];
	float cc[PC_MAX_POLY_POINTS][3];
	GrVertex gv[PC_MAX_POLY_POINTS];
	float f;
	float scale;
	int in_i, in_j;
	int count;
	int i, j, k;

	count = 0;

	for (i = 0; i < n; i++)
	{
		j = i + 1 == n ? 0 : i + 1;

		in_i = p[i].vz >= PC_NEAR_Z;
		in_j = p[j].vz >= PC_NEAR_Z;

		if (in_i)
		{
			cp[count] = p[i];
			cs[count] = s ? s[i] : 0.0f;
			ct[count] = t ? t[i] : 0.0f;

			for (k = 0; k < 3; k++)
				cc[count][k] = rgb[i * 3 + k];

			count++;
		}

		if (in_i != in_j && count < PC_MAX_POLY_POINTS)
		{
			// the edge crosses the near plane
			f = (PC_NEAR_Z - p[i].vz) / (p[j].vz - p[i].vz);

			cp[count].vx = p[i].vx + (p[j].vx - p[i].vx) * f;
			cp[count].vy = p[i].vy + (p[j].vy - p[i].vy) * f;
			cp[count].vz = PC_NEAR_Z;
			cp[count].vw = 0.0f;
			cs[count] = s ? s[i] + (s[j] - s[i]) * f : 0.0f;
			ct[count] = t ? t[i] + (t[j] - t[i]) * f : 0.0f;

			for (k = 0; k < 3; k++)
				cc[count][k] = rgb[i * 3 + k] + (rgb[j * 3 + k] - rgb[i * 3 + k]) * f;

			count++;
		}

		if (count >= PC_MAX_POLY_POINTS)
			break;
	}

	if (count < 3)
		return;

	memset(gv, 0, sizeof(gv));

	for (i = 0; i < count; i++)
	{
		gv[i].oow = GetOOZ(cp[i].vz);

		scale = gv[i].oow * DIST;

		gv[i].x = cp[i].vx * scale + screen_xmid - VERTEX_SNAPPER;
		gv[i].y = cp[i].vy * scale + screen_ymid - VERTEX_SNAPPER;
		gv[i].r = cc[i][0];
		gv[i].g = cc[i][1];
		gv[i].b = cc[i][2];
		gv[i].tmuvtx[0].sow = cs[i] * gv[i].oow;
		gv[i].tmuvtx[0].tow = ct[i] * gv[i].oow;
	}

	for (i = 1; i + 1 < count; i++)
		guDrawTriangleWithClip(&gv[0], &gv[i], &gv[i + 1]);
}

// [A]
// psx-pc: a world point (x, the drawn y: -height, z) relative to the camera in view space
// (CurrentRotationMatrix = &inv_camera_matrix_f), as the PC's "- camera_position; MatrixRotate"
static void PcCamView(float x, float y, float z, VECTOR4 *out)
{
	out->vx = x - camera_position_f.vx;
	out->vy = y - camera_position_f.vy;
	out->vz = z - camera_position_f.vz;
	out->vw = 0.0f;

	MatrixRotate(out);
}

// [A]
// psx-pc: a PSX colour component in Glide (textured 128 = 1.0)
static float PcColour(int c)
{
	float f = (float)c * PSX_COLOUR_SCALE;

	return f > 255.0f ? 255.0f : f;
}

// [A]
// MapHeight for the drawing: MapHeight also sets savemapinfo, which the director reads; it is
// put back so the step does not see the call.
static int PcGroundHeight(int x, int z)
{
	int *save;
	int height;
	IVECTOR pos;

	pos.vx = x;
	pos.vy = 0;
	pos.vz = z;

	save = savemapinfo;
	height = MapHeight(&pos);
	savemapinfo = save;

	return height;
}

// [A]
// 1 if the road map cell at x, z is water (ROADS_GetRouteData only reads the map); grass sets
// *grass.
static int PcGroundType(int x, int z, int *grass)
{
	ROUTE_DATA route;
	MODEL *model;

	*grass = 0;

	if (ROADS_GetRouteData(x, z, &route) == 0)
		return 0;

	model = modelpointers[route.type];

	if (model == NULL)
		return 0;

	if (model->flags2 & MODEL_FLAG_GRASS)
		*grass = 1;

	return (model->shape_flags & SHAPE_FLAG_WATER) != 0;
}

// [A]
static void PcTyreTracks_Reset(void)
{
	int set;
	int w;

	for (set = 0; set < PCTRACK_SETS; set++)
	{
		pcTrackOldValid[set] = 0;

		for (w = 0; w < 4; w++)
		{
			pcTrackStart[set][w] = 0;
			pcTrackCount[set][w] = 0;
			pcTrackLast[set][w] = NULL;
			pcTrackState[set][w] = -1;
		}
	}
}

// [A]
// The ground positions of the 4 wheels of car id, PCTRACK_WHEEL_X outside them, as the PC's
// GetCarTyreTrackPositions (wheels 0 and 2 the rear ones): the car matrix and cosmetics the PSX
// GetTyreTrackPositions uses, rotated in float.
static void PcTrackWheels(int id, float pos[4][3])
{
	CAR_DATA *cp;
	CAR_COSMETICS *car_cos;
	IMATRIX *m;
	float x, z;
	int i;

	cp = &car_data[id];
	m = &drawCarMat[id];

	if (id != 0)
		car_cos = &car_cosmetics[civilian_ai_data[id - 1].model];
	else
		car_cos = &car_cosmetics[1];

	for (i = 0; i < 4; i++)
	{
		if (i & 2)
			x = (float)(car_cos->wheelDisp[i].vx + PCTRACK_WHEEL_X);
		else
			x = (float)(car_cos->wheelDisp[i].vx - PCTRACK_WHEEL_X);

		z = (float)-car_cos->wheelDisp[(i + 1) & 3].vz;

		pos[i][0] = (m->m[0][0] * x + m->m[0][2] * z) / (float)ONE + (float)cp->location.vx;
		pos[i][2] = (m->m[2][0] * x + m->m[2][2] * z) / (float)ONE + (float)cp->location.vz;
		pos[i][1] = (float)PcGroundHeight((int)pos[i][0], (int)pos[i][2]);
	}
}

// [A]
// AddTyreTrack / AddOtherTyreTrack of the PC: a quad from the wheel's old position to the new one.
static void PcAddTrack(int set, int w, const float *old, const float *pos, int cont)
{
	PC_TRACK *tt;
	float dx, dz, len;
	float ax, az;
	int index;
	int grass;

	dx = old[0] - pos[0];
	dz = old[2] - pos[2];
	len = sqrtf(dx * dx + dz * dz);

	if (len < 1.0f)
		return;

	// across the direction of travel
	ax = -dz / len * PCTRACK_HALF_WIDTH;
	az = dx / len * PCTRACK_HALF_WIDTH;

	index = pcTrackStart[set][w] + pcTrackCount[set][w];

	if (index >= PCTRACK_COUNT)
		index -= PCTRACK_COUNT;

	tt = &pcTracks[set][w][index];

	// a full ring drops its oldest track
	if (pcTrackCount[set][w] == PCTRACK_COUNT)
	{
		if (++pcTrackStart[set][w] >= PCTRACK_COUNT)
			pcTrackStart[set][w] = 0;
	}
	else
	{
		pcTrackCount[set][w]++;
	}

	if (cont)
	{
		tt->type = 1;
		tt->surface = 2;

		if (pcTrackLast[set][w] && pcTrackLast[set][w]->surface == 2)
			pcTrackLast[set][w]->surface = 1;
	}
	else
	{
		tt->type = 0;
		tt->surface = 0;
	}

	PcGroundType((int)pos[0], (int)pos[2], &grass);
	tt->shade = grass;

	tt->p[0][0] = old[0] + ax;
	tt->p[0][1] = -old[1] - PCTRACK_LIFT;
	tt->p[0][2] = old[2] + az;

	tt->p[1][0] = old[0];
	tt->p[1][1] = -old[1] - PCTRACK_LIFT;
	tt->p[1][2] = old[2];

	tt->p[2][0] = pos[0] + ax;
	tt->p[2][1] = -pos[1] - PCTRACK_LIFT;
	tt->p[2][2] = pos[2] + az;

	tt->p[3][0] = pos[0];
	tt->p[3][1] = -pos[1] - PCTRACK_LIFT;
	tt->p[3][2] = pos[2];

	pcTrackLast[set][w] = tt;
}

// [A]
// The PC's CheckCarEffects / CheckOtherCarEffects track part for car id into set: a skid of the
// rear wheels (wheelspin or the rear velocity) lays tracks from the rear wheels 0 and 2, one of
// the front wheels (the front velocity) from all 4; a wheel off the ground or a car on water lays
// none; the front wheels also smoke. Called by the step next to the PSX tracks; writes only the
// drawing data above.
// NOTE: the PC's CheckOtherCarEffects pairs the wheels the other way round (even wheels with the
// front velocity); both sets use the player's rule here.
void PcTyreTracks_Update(int set, int id)
{
	CAR_DATA *cp;
	float pos[4][3];
	float dx, dz;
	int onGround;
	int rear;
	int front;
	int vel;
	int grass;
	int w;
	IVECTOR smoke_pos;

	cp = &car_data[id];

	PcTrackWheels(id, pos);

	onGround = 0;
	for (w = 0; w < 4; w++)
	{
		if (cp->wheel[w].susCompression != 0)
			onGround = 1;
	}

	vel = cp->rear_vel < 0 ? -cp->rear_vel : cp->rear_vel;
	rear = onGround && (cp->wheelspin != 0 || vel > PCTRACK_SKID_VEL);

	vel = cp->front_vel < 0 ? -cp->front_vel : cp->front_vel;
	front = vel > PCTRACK_SKID_VEL;

	if ((rear || front) && pcTrackOldValid[set]
		&& !PcGroundType(cp->location.vx, cp->location.vz, &grass))
	{
		for (w = 0; w < 4; w++)
		{
			dx = pos[w][0] - pcTrackOld[set][w][0];
			dz = pos[w][2] - pcTrackOld[set][w][2];

			if (cp->wheel[w].susCompression != 0 && ((w & 1) == 0 || front)
				&& dx * dx + dz * dz < (float)PCTRACK_MAX_STEP * PCTRACK_MAX_STEP)
			{
				PcAddTrack(set, w, pcTrackOld[set][w], pos[w], pcTrackState[set][w] != -1);
				pcTrackState[set][w] = 1;

				// the front wheels smoke as the PSX smokes the rear ones in AddTyreTrack: a puff every
				// 4 tracks, dust on grass, none in the wet (a pool of its own, PcSmoke_AddTyre)
				if ((w & 1) != 0 && (pcSmokeCount[set][w]++ & TRACK_SMOKE_PERIOD) == 1)
				{
					PcGroundType((int)pos[w][0], (int)pos[w][2], &grass);

					if (grass || wetness == 0)
					{
						smoke_pos.vx = (int)pos[w][0];
						smoke_pos.vy = -(int)pos[w][1] - TRACK_SMOKE_LIFT;
						smoke_pos.vz = (int)pos[w][2];
						PcSmoke_AddTyre(&smoke_pos, grass);
					}
				}
			}
			else
			{
				pcTrackState[set][w] = -1;
			}
		}
	}
	else
	{
		for (w = 0; w < 4; w++)
			pcTrackState[set][w] = -1;
	}

	memcpy(pcTrackOld[set], pos, sizeof(pos));
	pcTrackOldValid[set] = 1;
}

// [A]
// psx-pc: whether a track point is within PCTRACK_DRAW_DIST of the camera in x and z (the PC's
// 6000 box)
static int PcTrackNear(const float *p)
{
	float x, z;

	x = p[0] - camera_position_f.vx;
	z = p[2] - camera_position_f.vz;

	return x <= PCTRACK_DRAW_DIST && x >= -PCTRACK_DRAW_DIST && z <= PCTRACK_DRAW_DIST && z >= -PCTRACK_DRAW_DIST;
}

// [A]
// The PC's DrawTyreTracks (0x520a0a) / DrawOtherTyreTracks (0x52172e) for the PC tracks of both
// sets: the camera rotation (CurrentRotationMatrix = &inv_camera_matrix_f), no depth write, the
// SKID texture with the subtractive blend; each ring as
// strips: a quad within 6000 of the camera (x, z) with no corner nearer than 50 or farther than
// 45000 is drawn, a continuing quad after a drawn one reuses its far end (the PC "broken"); the
// first quad of a run fades in and the newest fades out (colour 0 at the open end). Two
// triangles p1 p2 p3 and p2 p3 p4 (a fan from p2: p2 p1 p3 p4), the texture corners as the PC
// (p4 left top, p3 right top, p1 right bottom, p2 left bottom, one texel in at the top and the
// bottom).
// NOTE: [A] psx-pc: the PSX data: the SKID texture of the PSX (gTyreTexture coords, tpage | 0x40,
// clut, SetPsxTexture) and the PSX track colours (grey on the road, less red on grass:
// TRACK_ROAD_GREY, TRACK_GRASS_*) x 2 (textured 128 = 1.0), in place of the PC's 25 / (54, 76, 93)
// for its own texture.
// NOTE: [A] psx-pc: the blend is the PSX one, B - F (gl_SetSubtract), not the B * (1 - F) of the PC: on a
// bright road the two look the same, on the nearly black roads of LA and at night nothing was seen.
static void DrawPcTyreTracks(void)
{
	int set;
	int w;
	int k;
	int i;
	int broken;
	int depth_mask;
	PC_TRACK *tt;
	VECTOR4 view[4];
	VECTOR4 fan[4];
	float s[4], t[4];
	float rgb[12];
	float col[3];
	float u_left, u_right, v_top, v_bottom;

	u_left = (float)gTyreTexture.coords.u0;
	u_right = (float)gTyreTexture.coords.u1;
	v_top = (float)gTyreTexture.coords.v0 + 1.0f;
	v_bottom = (float)gTyreTexture.coords.v2 - 1.0f;

	// the fan p2 p1 p3 p4: u, v of p2 (left bottom), p1 (right bottom), p3 (right top), p4 (left top)
	s[0] = u_left;	t[0] = v_bottom;
	s[1] = u_right;	t[1] = v_bottom;
	s[2] = u_right;	t[2] = v_top;
	s[3] = u_left;	t[3] = v_top;

	CurrentRotationMatrix = &inv_camera_matrix_f;

	depth_mask = EnableDepthMask(0);

	PcSetTexturedState(gTyreTexture.tpageid | TPAGE_SEMITRANS_SUB, gTyreTexture.clutid);
	PcSetTrans(PC_TRANS_ADD);
	gl_SetSubtract(1);

	for (set = 0; set < PCTRACK_SETS; set++)
	{
		for (w = 0; w < 4; w++)
		{
			// broken: the quad before was not drawn, so a continuing quad can not reuse its end
			broken = 1;

			for (k = 0; k < pcTrackCount[set][w]; k++)
			{
				i = pcTrackStart[set][w] + k;

				if (i >= PCTRACK_COUNT)
					i -= PCTRACK_COUNT;

				tt = &pcTracks[set][w][i];

				if (tt->type && !broken)
				{
					// continues the quad before: its end is this one's start
					broken = 1;

					view[0] = view[2];
					view[1] = view[3];

					if (!PcTrackNear(tt->p[2]))
						continue;

					PcCamView(tt->p[2][0], tt->p[2][1], tt->p[2][2], &view[2]);

					if (view[2].vz <= PC_NEAR_Z)
						continue;

					PcCamView(tt->p[3][0], tt->p[3][1], tt->p[3][2], &view[3]);

					if (view[3].vz <= PC_NEAR_Z)
						continue;

					broken = 0;
				}
				else
				{
					broken = 1;

					if (!PcTrackNear(tt->p[0]))
						continue;

					PcCamView(tt->p[0][0], tt->p[0][1], tt->p[0][2], &view[0]);

					if (view[0].vz <= PC_NEAR_Z || view[0].vz > PC_FAR_Z)
						continue;

					if (!PcTrackNear(tt->p[2]))
						continue;

					PcCamView(tt->p[2][0], tt->p[2][1], tt->p[2][2], &view[2]);

					if (view[2].vz <= PC_NEAR_Z || view[2].vz > PC_FAR_Z)
						continue;

					PcCamView(tt->p[1][0], tt->p[1][1], tt->p[1][2], &view[1]);

					if (view[1].vz <= PC_NEAR_Z || view[1].vz > PC_FAR_Z)
						continue;

					PcCamView(tt->p[3][0], tt->p[3][1], tt->p[3][2], &view[3]);

					if (view[3].vz <= PC_NEAR_Z || view[3].vz > PC_FAR_Z)
						continue;

					broken = 0;
				}

				if (tt->shade)
				{
					col[0] = PcColour(TRACK_GRASS_R);
					col[1] = PcColour(TRACK_GRASS_GB);
					col[2] = PcColour(TRACK_GRASS_GB);
				}
				else
				{
					col[0] = col[1] = col[2] = PcColour(TRACK_ROAD_GREY);
				}

				// the fan p2 p1 p3 p4; surface 0 fades in from p1 p2, 2 out to p3 p4
				fan[0] = view[1];
				fan[1] = view[0];
				fan[2] = view[2];
				fan[3] = view[3];

				for (i = 0; i < 4; i++)
				{
					if ((tt->surface == 0 && i < 2) || (tt->surface == 2 && i >= 2))
						rgb[i * 3 + 0] = rgb[i * 3 + 1] = rgb[i * 3 + 2] = 0.0f;
					else
					{
						rgb[i * 3 + 0] = col[0];
						rgb[i * 3 + 1] = col[1];
						rgb[i * 3 + 2] = col[2];
					}
				}

				PcViewPoly(4, fan, s, t, rgb);
			}
		}
	}

	gl_SetSubtract(0);
	EnableDepthMask(depth_mask);
}

// [0x29980] [D] [A]
// NOTE: [A] psx-pc: also empties the PC tyre tracks (PcTyreTracks_Reset).
void InitTyreTracks(void)
{
	int i;

	for (i = 0; i < NUM_TRACK_WHEELS; i++)
	{
		tyre_track_offset[i] = 0;
		num_tyre_tracks[i] = 0;
	}

	PcTyreTracks_Reset();
}

// [0x299B8] [D]
// the rear wheel positions of the player (tracks 0, 1) or the tracked civilian car (tracks 2, 3)
void GetTyreTrackPositions(int player_id)
{
	CAR_DATA *cp;
	CAR_COSMETICS *car_cos;
	int base;
	int i;
	IVECTOR pos;

	cp = car_data;
	base = player_id;

	if (player_id != 0)
	{
		cp = &car_data[player_id];
		car_cos = &car_cosmetics[civilian_ai_data[player_id - 1].model];
		ISetRotMatrix(&drawCarMat[player_id]);
		base = 2;
	}
	else
	{
		ISetRotMatrix(drawCarMat);
		car_cos = &car_cosmetics[1];
	}

	for (i = 0; i < 4; i += 2)
	{
		if (i & 2)
			pos.vx = car_cos->wheelDisp[i].vx + TRACK_REAR_WHEEL_X;
		else
			pos.vx = car_cos->wheelDisp[i].vx;

		pos.vy = 0;
		pos.vz = -car_cos->wheelDisp[(i + 1) & 3].vz;

		IMatrixRotate(&pos);

		pos.vx += cp->location.vx;
		pos.vz += cp->location.vz;

		tyre_new_positions[(i >> 1) + base].vx = pos.vx;
		tyre_new_positions[(i >> 1) + base].vz = pos.vz;

		if (base != 0)
			tyre_new_positions[(i >> 1) + base].vy = MapHeight(&pos);
		else
			tyre_new_positions[i >> 1].vy = wheelheight[i];
	}
}

// [0x29B88] [D]
void SetTyreTrackOldPositions(int player_id)
{
	if (player_id != 0)
		player_id = 2;

	tyre_save_positions[player_id] = tyre_new_positions[player_id];
	tyre_save_positions[player_id + 1] = tyre_new_positions[player_id + 1];
}

// [0x29C00] [D]
void AddTyreTrack(int wheel)
{
	IVECTOR *old;
	IVECTOR *new_pos;
	TYRE_TRACK *tt_p;
	MODEL *model;
	int index;
	int angle;
	int dx, dz;
	IVECTOR ipos;
	IVECTOR Wind;
	ROUTE_DATA route;
	IVECTOR grass_vector;

	index = tyre_track_offset[wheel] + num_tyre_tracks[wheel];
	old = &tyre_save_positions[wheel];
	new_pos = &tyre_new_positions[wheel];

	if (index >= MAX_TYRE_TRACKS)
		index -= MAX_TYRE_TRACKS;

	tt_p = &track_buffer[wheel][index];

	if (ROADS_GetRouteData(new_pos->vx, new_pos->vz, &route) == 0)
	{
		tt_p->surface = TRACK_SURFACE_ROAD;
	}
	else
	{
		model = modelpointers[route.type];

		if (model->shape_flags & SHAPE_FLAG_WATER)
			return;

		if (model->flags2 & MODEL_FLAG_GRASS)
		{
			tt_p->surface = TRACK_SURFACE_GRASS;
			gPlayerOnGrass = 1;
		}
		else
		{
			tt_p->surface = TRACK_SURFACE_ROAD;
		}
	}

	ipos.vx = new_pos->vx;
	ipos.vy = -new_pos->vy - TRACK_SMOKE_LIFT;
	ipos.vz = new_pos->vz;

	if ((smoke_count[wheel]++ & TRACK_SMOKE_PERIOD) == 1)
	{
		GetSmokeDrift(&Wind);

		if (tt_p->surface == TRACK_SURFACE_GRASS)
		{
			grass_vector = tyreGrassSmokePos;
			Setup_Smoke(&ipos, 100, 500, 3, 0, &Wind, 0);
			Setup_Sparks(&ipos, &grass_vector, 5, 2);
		}
		else if (wetness == 0)
		{
			Setup_Smoke(&ipos, 100, 500, 2, 0, &Wind, 0);
		}
	}

	angle = -ratan2(old->vz - new_pos->vz, old->vx - new_pos->vx);
	dz = TRACK_HALF_WIDTH * RCOS(angle) / ONE;
	dx = TRACK_HALF_WIDTH * RSIN(angle) / ONE;

	if (num_tyre_tracks[wheel] == MAX_TYRE_TRACKS)
	{
		index = tyre_track_offset[wheel];
		tyre_track_offset[wheel] = index + 1;

		if (index + 1 >= MAX_TYRE_TRACKS)
			tyre_track_offset[wheel] = index - (MAX_TYRE_TRACKS - 1);
	}
	else
	{
		num_tyre_tracks[wheel]++;
	}

	tt_p->type = Cont[wheel] == 1 && continuous_track == 1;

	tt_p->p1.vx = old->vx + dx;
	tt_p->p1.vy = old->vy - TRACK_GROUND_LIFT;
	tt_p->p1.vz = old->vz + dz;

	tt_p->p2.vx = old->vx;
	tt_p->p2.vy = old->vy - TRACK_GROUND_LIFT;
	tt_p->p2.vz = old->vz;

	tt_p->p3.vx = new_pos->vx + dx;
	tt_p->p3.vy = new_pos->vy - TRACK_GROUND_LIFT;
	tt_p->p3.vz = new_pos->vz + dz;

	tt_p->p4.vx = new_pos->vx;
	tt_p->p4.vy = new_pos->vy - TRACK_GROUND_LIFT;
	tt_p->p4.vz = new_pos->vz;

	Cont[wheel] = 1;
}

// [0x2A084] [D] [A]
// A continuing track (type 1) after a drawn quad reuses that quad's far edge (x2/x3) as its near
// edge (x0/x1) and transforms only p3/p4. All other tracks transform p1..p4.
// NOTE: [A] psx-pc: draws the PC tyre tracks of all 4 wheels through Glide (DrawPcTyreTracks: the
// PC DrawTyreTracks / DrawOtherTyreTracks) in place of the PSX ones; the PSX tracks (track_buffer)
// are still made by the step (AddTyreTrack) but not drawn. Nothing of the step is read or written
// here (no rand, no GTE). None with gDrawTyreTracks off (the motel
// options).
void DrawTyreTracks(void)
{
	if (gDrawTyreTracks)
		DrawPcTyreTracks();
}

// [0x2A5CC] [D] [A]
// NOTE: [A] psx-pc: the shadow quads are drawn through Glide (PlaceShadowForCar): only the words
// shadowTPage / shadowClut are kept, in place of shadowPolys[2][25].
void InitShadow(void)
{
	TEXINF *texinf;
	TPAN tpan;

	if (gInMotel == 1)
		return;

	texinf = GetTEXINFName("CARSHAD", &tpan);

	gShadowTexturePage = tpan.texture_page;
	gShadowTextureNum = tpan.texture_number;

	shadowuv.u0 = texinf->x;
	shadowuv.v0 = texinf->y;
	shadowuv.u1 = texinf->x + texinf->width - 1;
	shadowuv.v1 = texinf->y;
	shadowuv.u2 = texinf->x;
	shadowuv.v2 = texinf->y + texinf->height - 1;
	shadowuv.u3 = texinf->x + texinf->width - 1;
	shadowuv.v3 = texinf->y + texinf->height - 1;

	if (GameLevel == 1)
	{
		shadowuv.u1 = texinf->x + texinf->width - 2;
		shadowuv.u3 = texinf->x + texinf->width - 2;
	}

	shadowTPage = texture_pages[gShadowTexturePage] | TPAGE_SEMITRANS_SUB;
	shadowClut = texture_cluts[gShadowTexturePage][gShadowTextureNum];
}

// [A]
// The texel u, v of the CARSHAD corners (shadowuv: u0 / v0 the first texel, u1 / v2 the last).
// NOTE: [A] psx-pc: with the bilinear filter half a texel in from the edges (as sky.c, debris.c,
// draw2d.c), so the filter does not take the next picture of the page (the bleeding of the shadow).
static void ShadowTexRange(float *s0, float *s1, float *t0, float *t1)
{
	*s0 = (float)shadowuv.u0;
	*s1 = (float)shadowuv.u1;
	*t0 = (float)shadowuv.v0;
	*t1 = (float)shadowuv.v2;

	if (gBilinearFiltering)
	{
		*s0 += 0.5f;
		*s1 -= 0.5f;
		*t0 += 0.5f;
		*t1 -= 0.5f;
	}
}

// [A]
// The detailed shadow of the PC's DrawShadow (0x52263c): a grid of cols x rows quads spanning
// shadowPoints 0 -> 1 (across) and 0 -> 2 (along), 8 x 10 for the player, 5 x 6 for the others,
// each grid point SHADOW_GRID_LIFT above the ground height, the texture spread over the grid;
// none of it when a point is past 45000, a quad only with all its corners past 50; drawn with
// grDepthBiasLevel(-768) and no depth write, subtractive, in the camera rotation
// (CurrentRotationMatrix, set by the caller).
// NOTE: [A] psx-pc: the PSX data: the ground height is MapHeight (PcGroundHeight, savemapinfo kept)
// in place of the PC's MapHeightShadow; the texture the PSX CARSHAD (shadowuv, shadowTPage /
// shadowClut of InitShadow, SetPsxTexture), the colour the PSX SHADOW_GREY x 2 (textured
// 128 = 1.0) in place of the PC's 255 for its own texture.
static void PlaceShadowGrid(int id)
{
	CAR_DATA *cp;
	VECTOR4 view[11][9];
	VECTOR4 p[4];
	float s[4], t[4];
	float rgb[12];
	float x0, z0;
	float ax, az, lx, lz;
	float fx, fz;
	float wx, wz;
	float su, tv;
	float s0, s1, t0, t1;
	float col;
	int cols, rows;
	int height;
	int depth_mask;
	int i, j, k;

	cp = &car_data[id];

	if (id == 0)
	{
		cols = 8;
		rows = 10;
	}
	else
	{
		cols = 5;
		rows = 6;
	}

	x0 = (float)cp->shadowPoints[0].vx;
	z0 = (float)cp->shadowPoints[0].vz;
	ax = (float)cp->shadowPoints[1].vx - x0;
	az = (float)cp->shadowPoints[1].vz - z0;
	lx = (float)cp->shadowPoints[2].vx - x0;
	lz = (float)cp->shadowPoints[2].vz - z0;

	for (j = 0; j <= rows; j++)
	{
		fz = (float)j / (float)rows;

		for (i = 0; i <= cols; i++)
		{
			fx = (float)i / (float)cols;

			wx = x0 + ax * fx + lx * fz;
			wz = z0 + az * fx + lz * fz;

			height = PcGroundHeight((int)wx, (int)wz);

			PcCamView(wx, (float)(-height - SHADOW_GRID_LIFT), wz, &view[j][i]);

			// the PC draws none of a shadow that reaches past its far plane
			if (view[j][i].vz > PC_FAR_Z)
				return;
		}
	}

	ShadowTexRange(&s0, &s1, &t0, &t1);

	su = (s1 - s0) / (float)cols;
	tv = (t1 - t0) / (float)rows;

	col = PcColour(SHADOW_GREY);

	for (k = 0; k < 12; k++)
		rgb[k] = col;

	depth_mask = EnableDepthMask(0);
	grDepthBiasLevel(SHADOW_DEPTH_BIAS);

	PcSetTexturedState(shadowTPage, shadowClut);
	PcSetTrans(PC_TRANS_SUBTRACT);

	for (j = 0; j < rows; j++)
	{
		for (i = 0; i < cols; i++)
		{
			// v0 the corner, v1 across, v2 the far corner, v3 along (the PC's index, index + 1,
			// index + stride + 1, index + stride)
			p[0] = view[j][i];
			p[1] = view[j][i + 1];
			p[2] = view[j + 1][i + 1];
			p[3] = view[j + 1][i];

			if (p[0].vz <= PC_NEAR_Z || p[1].vz <= PC_NEAR_Z || p[2].vz <= PC_NEAR_Z || p[3].vz <= PC_NEAR_Z)
				continue;

			s[0] = s0 + su * (float)i;
			s[1] = s[0] + su;
			s[2] = s[1];
			s[3] = s[0];
			t[0] = t0 + tv * (float)j;
			t[1] = t[0];
			t[2] = t[0] + tv;
			t[3] = t[2];

			PcViewPoly(4, p, s, t, rgb);
		}
	}

	grDepthBiasLevel(0);
	EnableDepthMask(depth_mask);
}

// [0x2ADEC] [D] [A]
// shadowPoints 0, 1, 3 go to x0, x1, x3 and shadowPoint 2 to x2
// NOTE: [A] psx-pc: draws the car shadow through Glide as the PC's DrawShadow (0x52263c): none on
// water (ROADS_GetRouteData, as the PC's ROADS_GetRoadInfo); the detailed grid (PlaceShadowGrid)
// for the player and for a car on uneven ground (shadow point heights SHADOW_GRID_UNEVEN apart),
// else one quad of the 4 shadow points (corners 0 1 3 2, SHADOW_GRID_LIFT above them as the PC's
// -10) in the camera rotation (inv_camera_matrix_f), none if a corner is past 45000, clipped at
// the near plane, no depth write, subtractive (the PC's DrawPOLYFT4(2) / DrawClippedPOLYFT4(2)).
// The PSX data: the CARSHAD texture (shadowuv, shadowTPage / shadowClut, SetPsxTexture) and
// SHADOW_GREY x 2. The PSX subdivision of the quad (SubdivShadow, GameLevel 1 / 5) only sorted
// it into the OT and is left out; nothing of the step is read or written here (no rand, no GTE).
// NOTE: psx-pc: the PC also draws the detailed shadow for its truck (cp->model == 1); the PSX car
// models are numbered otherwise, so that test is left out. None with gDrawShadows off (the motel
// options).
void PlaceShadowForCar(int id)
{
	CAR_DATA *cp;
	VECTOR4 p[4];
	float s[4], t[4];
	float rgb[12];
	float col;
	int depth_mask;
	int grass;
	int i;
	static const int corner[4] = { 0, 1, 3, 2 };

	if (!gDrawShadows || (id == 0 && gTrainingDemo == 1))
		return;

	cp = &car_data[id];

	// none on water
	if (PcGroundType(cp->location.vx, cp->location.vz, &grass))
		return;

	CurrentRotationMatrix = &inv_camera_matrix_f;

	if (id == 0
		|| ABS(cp->shadowPoints[0].vy - cp->shadowPoints[1].vy) >= SHADOW_GRID_UNEVEN
		|| ABS(cp->shadowPoints[1].vy - cp->shadowPoints[2].vy) >= SHADOW_GRID_UNEVEN
		|| ABS(cp->shadowPoints[2].vy - cp->shadowPoints[3].vy) >= SHADOW_GRID_UNEVEN)
	{
		PlaceShadowGrid(id);
		return;
	}

	// the corners 0 1 3 2 (around the quad), above the ground
	for (i = 0; i < 4; i++)
	{
		PcCamView((float)cp->shadowPoints[corner[i]].vx, (float)(-cp->shadowPoints[corner[i]].vy - SHADOW_GRID_LIFT),
			(float)cp->shadowPoints[corner[i]].vz, &p[i]);

		if (p[i].vz > PC_FAR_Z)
			return;
	}

	// the PSX u/v of shadowPoints 0, 1, 3, 2 (shadowuv is a rectangle: u0 = u2, u1 = u3, v0 = v1,
	// v2 = v3)
	ShadowTexRange(&s[0], &s[1], &t[0], &t[2]);
	s[2] = s[1]; t[1] = t[0];
	s[3] = s[0]; t[3] = t[2];

	col = PcColour(SHADOW_GREY);

	for (i = 0; i < 12; i++)
		rgb[i] = col;

	depth_mask = EnableDepthMask(0);

	PcSetTexturedState(shadowTPage, shadowClut);
	PcSetTrans(PC_TRANS_SUBTRACT);
	PcViewPoly(4, p, s, t, rgb);

	EnableDepthMask(depth_mask);
}

// [0x2B20C] [D]
// Clips the polygon cv[lastcv - numcv + 1 .. lastcv] against z > 0 (Sutherland-Hodgman).
// The vertices are walked down from lastcv; the result is written down from lastcv + 2, so it
// overlaps the input it has already read. The colour in .pad is interpolated with x and y.
int clipAgainstZ(void)
{
	SVECTOR *cur;
	SVECTOR *prev;
	SVECTOR *out;
	int count;
	int i;
	int code;
	int cz, pz, dz;

	count = 0;
	cur = &cv[lastcv];
	prev = &cv[lastcv - numcv + 1];
	out = &cv[lastcv + 2];

	code = 2 * (prev->vz > 0);

	for (i = numcv - 1; i >= 0; i--, cur--)
	{
		cz = cur->vz;

		code >>= 1;

		if (cz > 0)
			code |= 2;

		if (code == 1 || code == 2)
		{
			// the edge crosses z = 0: add the crossing point
			pz = prev->vz;
			dz = pz - cz;

			out->vx = (cur->vx * pz - prev->vx * cz) / dz;
			out->vy = (cur->vy * pz - prev->vy * cz) / dz;
			out->vz = 0;
			out->pad = (cur->pad * pz - prev->pad * cz) / dz;
			out--;
			count++;
		}

		if (code >= 2)
		{
			// the vertex is in front
			*out-- = *cur;
			count++;
		}

		prev = cur;
	}

	numcv = count;
	lastcv += 2;

	return lastcv;
}

// [A]
// psx-pc: the view vertices (the PC float camera, EfxCamView) of the light pool points that
// PlacePoolForCar passes to sQuad (base[0 .. count - 1] -> views[]); NULL: none.
void sQuadSetViews(const SVECTOR *base, const VECTOR4 *views, int count)
{
	poolBase = base;
	poolViews = views;
	poolCount = count;
}

// [A]
// psx-pc: the PC view vertex (inv_camera_matrix_f space) of a light pool point: from
// sQuadSetViews, else the point itself (in the PSX view space already, with the integer camera),
// which has the PSX aspect matrix in x that the PC view space does not (testmath.c
// BuildWorldMatrix), so x is divided by it.
static void PoolView(const SVECTOR *v, VECTOR4 *out)
{
	float aspect_x;

	if (poolViews != NULL && v >= poolBase && v < poolBase + poolCount)
	{
		*out = poolViews[v - poolBase];
		out->vw = 0.0f;
		return;
	}

	out->vx = (float)v->vx;
	out->vy = (float)v->vy;
	out->vz = (float)v->vz;
	out->vw = 0.0f;

	aspect_x = (float)aspect.m[0][0] / (float)ONE;

	if (aspect_x != 0.0f)
		out->vx /= aspect_x;
}

/* [A] psx-pc: the light pool triangle sQuad gives clippedPoly, unclipped: its PC view vertices and
   colours (cv[0..2] and their pads before the clipping) */
static VECTOR4 poolTriView[3];
static unsigned char poolTriCol[3];

// [A]
// psx-pc: a light pool polygon (PoolView vertices, perimeter order) through Glide: untextured,
// additive (the PSX semi-transparent POLY_G3 / G4 after the null POLY_FT3 that sets ABR 1), the
// colours as they are (untextured), no depth write, on the ground by the depth bias.
static void PoolDraw(int n, const VECTOR4 *p, const unsigned char *c)
{
	float rgb[12];
	int depth_mask;
	int i;

	for (i = 0; i < n; i++)
		rgb[i * 3 + 0] = rgb[i * 3 + 1] = rgb[i * 3 + 2] = (float)c[i];

	depth_mask = EnableDepthMask(0);
	grDepthBiasLevel(POOL_DEPTH_BIAS);

	PcSetFlatState();
	PcSetTrans(PC_TRANS_ADD);
	PcViewPoly(n, p, NULL, NULL, rgb);

	grDepthBiasLevel(0);
	EnableDepthMask(depth_mask);
}

// [0x2B560] [D] [A]
// Clips the light pool polygon in cv[] against the four view frustum planes (each one turned
// into z > 0 for clipAgainstZ, then turned back) and draws it as a fan of POLY_G3s at spolys.
// NOTE: [A] psx-pc: the clipping stays (it decides whether the triangle is seen; cv, numcv and
// lastcv as the PSX leaves them), but the fan is not drawn: the unclipped triangle sQuad gave
// (poolTriView, poolTriCol) is drawn through Glide (PoolDraw), clipped at the near plane and by
// the device. The null POLY_FT3s (the draw mode), the OT indices and spolys / primptr (the
// primitive buffer) are left out.
void clippedPoly(void)
{
	SVECTOR *v;
	int i;

	// left plane: z - x > 0
	for (i = numcv - 1, v = &cv[lastcv]; i != -1; i--, v--)
		v->vz -= v->vx;

	clipAgainstZ();

	if (numcv < 3)
		return;

	// right plane: z + x > 0
	for (i = numcv - 1, v = &cv[lastcv]; i != -1; i--, v--)
		v->vz += 2 * v->vx;

	clipAgainstZ();

	if (numcv < 3)
		return;

	// top plane: z - 2y > 0
	for (i = numcv - 1, v = &cv[lastcv]; i != -1; i--, v--)
		v->vz -= v->vx + 2 * v->vy;

	clipAgainstZ();

	if (numcv < 3)
		return;

	// bottom plane: z + 2y > 0
	for (i = numcv - 1, v = &cv[lastcv]; i != -1; i--, v--)
		v->vz += 4 * v->vy;

	clipAgainstZ();

	if (numcv < 3)
		return;

	// back to z
	for (i = numcv - 1, v = &cv[lastcv]; i != -1; i--, v--)
		v->vz -= 2 * v->vy;

	PoolDraw(3, poolTriView, poolTriCol);
}

// [0x2B9BC] [D] [A]
// a light pool quad: v0 dark, v1 lit, v2/v3 dark. Quads too near the camera are clipped as two
// triangles (v0 v1 v3, v2 v1 v3).
// NOTE: [A] psx-pc: drawn through Glide (PoolDraw: additive, on the ground), the view vertices
// from PoolView (sQuadSetViews of PlacePoolForCar, else the PSX view points); the quad from its
// vertex v1 (v1 v2 v3 v0), so the fan splits it along v1-v3 as the PSX POLY_G4 (v0 v1 v3 v2) is
// split. A near quad goes to clippedPoly as two triangles, as the PSX. The null POLY_FT3, the OT
// index and spolys / primptr are left out.
void sQuad(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3)
{
	VECTOR4 view[4];
	unsigned char col[4];

	if (v0->vz < POOL_NEAR_Z || v1->vz < POOL_NEAR_Z || v2->vz < POOL_NEAR_Z || v3->vz < POOL_NEAR_Z)
	{
		if (v0->vz > 0 || v1->vz > 0 || v2->vz > 0 || v3->vz > 0)
		{
			cv[0] = *v0;
			cv[1] = *v1;
			cv[2] = *v3;
			cv[0].pad = 0;
			cv[2].pad = 0;
			numcv = 3;
			lastcv = 2;
			cv[1].pad = light_col;

			PoolView(v0, &poolTriView[0]);
			PoolView(v1, &poolTriView[1]);
			PoolView(v3, &poolTriView[2]);
			poolTriCol[0] = 0;
			poolTriCol[1] = (unsigned char)light_col;
			poolTriCol[2] = 0;

			clippedPoly();

			cv[0] = *v2;
			cv[1] = *v1;
			cv[2] = *v3;
			cv[0].pad = 0;
			cv[2].pad = 0;
			numcv = 3;
			lastcv = 2;
			cv[1].pad = light_col;

			PoolView(v2, &poolTriView[0]);
			PoolView(v1, &poolTriView[1]);
			PoolView(v3, &poolTriView[2]);
			poolTriCol[0] = 0;
			poolTriCol[1] = (unsigned char)light_col;
			poolTriCol[2] = 0;

			clippedPoly();
		}

		return;
	}

	PoolView(v1, &view[0]);
	PoolView(v2, &view[1]);
	PoolView(v3, &view[2]);
	PoolView(v0, &view[3]);

	col[0] = (unsigned char)light_col;
	col[1] = 0;
	col[2] = 0;
	col[3] = 0;

	PoolDraw(4, view, col);
}
