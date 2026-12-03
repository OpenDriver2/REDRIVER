#include "driver.h"
/* IDA folder: GAME\SHADOW.C, addresses 0x29980-0x2BDE0.
   Driver 1 PSX - tyre tracks, car shadows and the light pool clipping pipeline. */

#include "../dr_types.h"

#include <math.h>
#include <string.h>


/* tyre tracks */
#define TRACK_HALF_WIDTH		40		/* p1/p3 are offset this far sideways from p2/p4 */
#define TRACK_GROUND_LIFT		10		/* the quad sits this far above the wheel height */
#define TRACK_SMOKE_LIFT		50		/* tyre smoke starts this far above the wheel */
#define TRACK_SMOKE_PERIOD		3		/* smoke_count & 3 == 1: one puff every 4 tracks */
#define TRACK_DRAW_DIST			9000	/* tracks farther than this from the camera (x or z) are not drawn */
#define TRACK_DRAW_RANGE		(2 * TRACK_DRAW_DIST + 1)
#define TRACK_MIN_Z				51		/* nearer quads are not drawn */
#define TRACK_SURFACE_ROAD		1
#define TRACK_SURFACE_GRASS		2
#define TRACK_ROAD_GREY			26
#define TRACK_GRASS_R			17
#define TRACK_GRASS_GB			35
#define TRACK_REAR_WHEEL_X		25		/* the second rear wheel is moved out this far */

/* car shadows */
#define SHADOW_GREY				80
#define SHADOW_SUBDIV_POLYS		8		/* SubdivShadow splits a shadow into 8 quads */
#define SHADOW_Z_NEAR			29		/* subdivided shadow depths below this are drawn at SHADOW_Z_MIN */
#define SHADOW_Z_BIAS			20
#define SHADOW_Z_MIN			8
#define SHADOW_XY_BIAS			0x08008000	/* makes a packed screen x/y pair unsigned so it can be averaged */
#define SHADOW_UV_MASK			0xFEFF		/* clears the low bit of v so a packed u/v pair can be averaged */

/* light pools */
#define POOL_NEAR_Z				1001	/* pool quads with a nearer corner are clipped */
#define POOL_MIN_OT				64		/* clipped pool triangles nearer than this go to OT slot 8 */
#define POOL_NEAR_OT			8
#define NULL_TPAGE				0x20	/* the texture page the off-screen POLY_FT3 resets to */

#define TPAGE_SEMITRANS_SUB		0x40	/* tpage abr 2: subtractive blending */

/* NOTE: _numcv (0x97160) and _lastcv (0x97170) have no type in the IDB, so the data generator
   skips them; they are only used here. int as the decompile treats them. */
int numcv;							/* 0x97160 */
int lastcv;							/* 0x97170 */

/* [A] psx-pc: the 3D path helpers of debris.c (docs/psx_render.md, "The 3D path") */
extern void FxReadCamera(void);
extern void FxCamView(float x, float y, float z, PD_VIEW *out);
extern int FxRtpsCam(const SVECTOR *v, PD_VERT *out, PD_VIEW *view);

// [A] writes a packed 32-bit screen x/y pair (x low, y high) as the original's sw does
static void SetPackedXY(short *xy, unsigned int packed)
{
	xy[0] = (short)packed;
	xy[1] = (short)(packed >> 16);
}

// [A] reads a packed screen x/y pair as the original's lw does
static unsigned int GetPackedXY(short *xy)
{
	return (unsigned short)xy[0] | ((unsigned int)(unsigned short)xy[1] << 16);
}

// [A] writes a packed 16-bit u/v pair (u low, v high) as the original's sh does
static void SetPackedUV(unsigned char *uv, unsigned int packed)
{
	uv[0] = (unsigned char)packed;
	uv[1] = (unsigned char)(packed >> 8);
}

/* Data owned by this file: the IDB types and initial values, in address order. */
IVECTOR tyreGrassSmokePos = { 0, 50 };	/* 0x10420 */
UV shadowuv;	/* 0x97174 */
POLY_F3 *spolys;	/* 0x9717C */
int gShadowTexturePage;	/* 0x97184 */
int gShadowTextureNum;	/* 0x97188 */
short light_col;	/* 0x97484 */
int Cont[4];	/* 0xA1C08 */
SVECTOR cv[12];	/* 0xA1C58 */
int num_tyre_tracks[4];	/* 0xA1CCC */
IVECTOR tyre_save_positions[4];	/* 0xA20DC */
IVECTOR tyre_new_positions[4];	/* 0xA211C */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_FT4 shadowPolys[2][25];	/* 0xA216C */
#endif
/* [A] psx-pc: the car shadow quads (shadowPolys of the PSX, one per car; the PD commands copy the
   vertices, so the second buffer of the PSX is not needed): the PD vertices with the colour and
   u/v InitShadow sets, and the tpage / clut words of all of them. */
static PD_VERT shadowVerts[MAX_SHADOW_CARS][4];
static unsigned short shadowTPage;
static unsigned short shadowClut;
/* [A] psx-pc: the 3D path: the view vertices of the shadow quad PlaceShadowForCar made (in the
   order of shadowVerts), for SubdivShadow */
static PD_VIEW shadowView[4];
/* [A] psx-pc: the 3D path: the view vertices of the light pool points (sQuadSetViews) */
static const SVECTOR *poolBase;
static const PD_VIEW *poolViews;
static int poolCount;
int smoke_count[4];	/* 0xA294C */
TYRE_TRACK track_buffer[4][64];	/* 0xA295C */
int tyre_track_offset[4];	/* 0xA5D7C */
TEXTURE_DETAILS gTyreTexture;	/* 0xBBE44 */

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
#define PCTRACK_FAR_Z			45000.0f
#define PCTRACK_MAX_STEP		2000	/* a longer move (a new car, a camera cut) starts a new run */

#define SHADOW_GRID_LIFT		10		/* the detailed shadow is this far above the ground */
#define SHADOW_GRID_UNEVEN		10		/* shadow points this far apart in height make the grid */
#define SHADOW_FAR_Z			45000.0f
#define VIEW_NEAR_Z				8.0f	/* the near plane of the device (PSXGL_NEAR) */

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
// The PC's DrawTyreTracks / DrawOtherTyreTracks: each ring as strips within PCTRACK_DRAW_DIST of
// the camera, a continuing quad reusing the far end of the one before; the first quad of a run
// fades in and the newest fades out (colour 0 at the open end). The PSX look: the SKID texture,
// subtractive, grey on the road and less red on grass (TRACK_ROAD_GREY, TRACK_GRASS_*), on the
// 3D path (PD_DECAL); the OT index is the depth of p3 as the PSX's.
static void DrawPcTyreTracks(void)
{
	int set;
	int w;
	int k;
	int i;
	int have_prev;
	int depth;
	PC_TRACK *tt;
	PD_VERT poly[4];
	PD_VIEW view[4];
	PD_VIEW prev[2];
	unsigned char r, gb;
	float x, z;

	FxReadCamera();

	for (set = 0; set < PCTRACK_SETS; set++)
	{
		for (w = 0; w < 4; w++)
		{
			have_prev = 0;

			for (k = 0; k < pcTrackCount[set][w]; k++)
			{
				i = pcTrackStart[set][w] + k;

				if (i >= PCTRACK_COUNT)
					i -= PCTRACK_COUNT;

				tt = &pcTracks[set][w][i];

				x = tt->p[2][0] - (float)camera_position.vx;
				z = tt->p[2][2] - (float)camera_position.vz;

				if (x > PCTRACK_DRAW_DIST || x < -PCTRACK_DRAW_DIST || z > PCTRACK_DRAW_DIST || z < -PCTRACK_DRAW_DIST)
				{
					have_prev = 0;
					continue;
				}

				if (tt->type && have_prev)
				{
					view[0] = prev[0];
					view[1] = prev[1];
				}
				else
				{
					FxCamView(tt->p[0][0] - camera_position.vx, tt->p[0][1] - camera_position.vy, tt->p[0][2] - camera_position.vz, &view[0]);
					FxCamView(tt->p[1][0] - camera_position.vx, tt->p[1][1] - camera_position.vy, tt->p[1][2] - camera_position.vz, &view[1]);
				}

				FxCamView(tt->p[2][0] - camera_position.vx, tt->p[2][1] - camera_position.vy, tt->p[2][2] - camera_position.vz, &view[2]);
				FxCamView(tt->p[3][0] - camera_position.vx, tt->p[3][1] - camera_position.vy, tt->p[3][2] - camera_position.vz, &view[3]);

				prev[0] = view[2];
				prev[1] = view[3];
				have_prev = 1;

				if ((view[0].z < VIEW_NEAR_Z && view[1].z < VIEW_NEAR_Z && view[2].z < VIEW_NEAR_Z && view[3].z < VIEW_NEAR_Z)
					|| view[2].z > PCTRACK_FAR_Z)
					continue;

				if (tt->shade)
				{
					r = TRACK_GRASS_R;
					gb = TRACK_GRASS_GB;
				}
				else
				{
					r = TRACK_ROAD_GREY;
					gb = TRACK_ROAD_GREY;
				}

				for (i = 0; i < 4; i++)
				{
					// surface 0 fades in from p1 p2, 2 out to p3 p4
					if ((tt->surface == 0 && i < 2) || (tt->surface == 2 && i >= 2))
					{
						poly[i].r = 0;
						poly[i].g = 0;
						poly[i].b = 0;
					}
					else
					{
						poly[i].r = r;
						poly[i].g = gb;
						poly[i].b = gb;
					}
				}

				FxSetQuadUV(poly, &gTyreTexture);

				depth = (int)view[2].z;

				if (depth < 0)
					depth = 0;

				depth >>= 3;

				if (depth >= PD_OT_SIZE)
					depth = PD_OT_SIZE - 1;

				PD_AddPoly3(depth, 4, PD_TEXTURED | PD_SEMITRANS | PD_GOURAUD | PD_DECAL, gTyreTexture.tpageid | TPAGE_SEMITRANS_SUB, gTyreTexture.clutid, poly, view);
			}
		}
	}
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

// [0x299b8] [D]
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

// [0x29b88] [D]
void SetTyreTrackOldPositions(int player_id)
{
	if (player_id != 0)
		player_id = 2;

	tyre_save_positions[player_id] = tyre_new_positions[player_id];
	tyre_save_positions[player_id + 1] = tyre_new_positions[player_id + 1];
}

// [0x29c00] [D]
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

	angle = 2 * (-ratan2(old->vz - new_pos->vz, old->vx - new_pos->vx) & 0xFFF);
	dz = TRACK_HALF_WIDTH * rcossin_tbl[angle + 1] / ONE;
	dx = TRACK_HALF_WIDTH * rcossin_tbl[angle] / ONE;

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

// [0x2a084] [D] [A]
// A continuing track (type 1) after a drawn quad reuses that quad's far edge (x2/x3) as its near
// edge (x0/x1) and transforms only p3/p4. All other tracks transform p1..p4.
// NOTE: [A] psx-pc: the GTE work is the PD projection (FxRtps), the POLY_FT4 a PD_AddPoly at the
// same OT index; the last drawn quad is kept as a copy of its vertices (last_poly).
// NOTE: [A] psx-pc: the 3D path: the points also in view space with the float camera
// (FxRtpsCam, last_view beside last_poly), the quad a PD_AddPoly3 on the road (PD_DECAL); the
// integer projection stays for the culling and the OT index.
// NOTE: [A] psx-pc: draws the PC tyre tracks of all 4 wheels (DrawPcTyreTracks) in place of
// the PSX ones; the PSX drawing is kept below.
void DrawTyreTracks(void)
{
	DrawPcTyreTracks();
#if 0 // [A] psx-pc: the PSX tracks (the 2 rear wheels) on the 3D path
	int wheel;
	int track_loop;
	int track_index;
	int broken;
	int depth;
	int have_last;
	TYRE_TRACK *tt_p;
	PD_VERT poly[4];
	PD_VERT last_poly[4];
	PD_VIEW view[4];
	PD_VIEW last_view[4];
	unsigned char gb;
	SVECTOR old_points[2];
	SVECTOR point3;
	SVECTOR point4;

	FxReadCamera();
	PD_SetRotMatrix(&inv_camera_matrix);
	PD_SetTransVector(dummy.vx, dummy.vy, dummy.vz);

	for (wheel = 0; wheel < NUM_TRACK_WHEELS; wheel++)
	{
		if (num_tyre_tracks[wheel] == 0)
			continue;

		have_last = 0;
		broken = 1;
		track_index = tyre_track_offset[wheel];

		for (track_loop = 0; track_loop < num_tyre_tracks[wheel]; track_loop++)
		{
			tt_p = &track_buffer[wheel][track_index];

			if (++track_index == MAX_TYRE_TRACKS)
				track_index = 0;

			if (have_last && tt_p->type != 0 && !broken)
			{
				broken = 1;

				if ((unsigned int)(tt_p->p3.vx - camera_position.vx + TRACK_DRAW_DIST) >= TRACK_DRAW_RANGE ||
					(unsigned int)(tt_p->p3.vz - camera_position.vz + TRACK_DRAW_DIST) >= TRACK_DRAW_RANGE)
					continue;

				point3.vx = tt_p->p3.vx - camera_position.vx;
				point3.vz = tt_p->p3.vz - camera_position.vz;
				point3.vy = -tt_p->p3.vy - camera_position.vy;

				depth = FxRtpsCam(&point3, &poly[2], &view[2]);

				point4.vx = tt_p->p4.vx - camera_position.vx;
				point4.vy = -tt_p->p4.vy - camera_position.vy;
				point4.vz = tt_p->p4.vz - camera_position.vz;

				if (depth < TRACK_MIN_Z)
					continue;

				poly[0].x = last_poly[2].x;
				poly[0].y = last_poly[2].y;
				broken = 0;
				poly[1].x = last_poly[3].x;
				poly[1].y = last_poly[3].y;
				view[0] = last_view[2];
				view[1] = last_view[3];

				FxRtpsCam(&point4, &poly[3], &view[3]);
			}
			else
			{
				broken = 1;

				if ((unsigned int)(tt_p->p1.vx - camera_position.vx + TRACK_DRAW_DIST) >= TRACK_DRAW_RANGE ||
					(unsigned int)(tt_p->p1.vz - camera_position.vz + TRACK_DRAW_DIST) >= TRACK_DRAW_RANGE)
					continue;

				old_points[0].vx = tt_p->p1.vx - camera_position.vx;
				old_points[0].vz = tt_p->p1.vz - camera_position.vz;
				old_points[0].vy = -tt_p->p1.vy - camera_position.vy;

				point3.vx = tt_p->p3.vx - camera_position.vx;
				point3.vz = tt_p->p3.vz - camera_position.vz;
				point3.vy = -tt_p->p3.vy - camera_position.vy;

				old_points[1].vx = tt_p->p2.vx - camera_position.vx;
				old_points[1].vy = -tt_p->p2.vy - camera_position.vy;
				old_points[1].vz = tt_p->p2.vz - camera_position.vz;

				FxRtpsCam(&old_points[0], &poly[0], &view[0]);
				FxRtpsCam(&old_points[1], &poly[1], &view[1]);
				depth = FxRtpsCam(&point3, &poly[2], &view[2]);

				point4.vx = tt_p->p4.vx - camera_position.vx;
				point4.vy = -tt_p->p4.vy - camera_position.vy;
				point4.vz = tt_p->p4.vz - camera_position.vz;

				FxRtpsCam(&point4, &poly[3], &view[3]);

				if (depth < TRACK_MIN_Z)
					continue;

				broken = 0;
			}

			if (tt_p->surface == TRACK_SURFACE_ROAD)
			{
				gb = TRACK_ROAD_GREY;
				poly[0].r = TRACK_ROAD_GREY;
			}
			else
			{
				poly[0].r = TRACK_GRASS_R;
				gb = TRACK_GRASS_GB;
			}

			poly[0].g = gb;
			poly[0].b = gb;

			FxSetQuadUV(poly, &gTyreTexture);

			PD_AddPoly3(depth >> 3, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, gTyreTexture.tpageid | TPAGE_SEMITRANS_SUB, gTyreTexture.clutid, poly, view);

			memcpy(last_poly, poly, sizeof(poly));
			memcpy(last_view, view, sizeof(view));
			have_last = 1;
		}
	}
#if 0 // the PSX primitives
	int wheel;
	int track_loop;
	int track_index;
	int broken;
	int depth;
	TYRE_TRACK *tt_p;
	POLY_FT4 *poly;
	POLY_FT4 *last_poly;
	unsigned char gb;
	DB *db;
	SVECTOR old_points[2];
	SVECTOR point3;
	SVECTOR point4;

	ISetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	for (wheel = 0; wheel < NUM_TRACK_WHEELS; wheel++)
	{
		if (num_tyre_tracks[wheel] == 0)
			continue;

		last_poly = NULL;
		broken = 1;
		track_index = tyre_track_offset[wheel];

		for (track_loop = 0; track_loop < num_tyre_tracks[wheel]; track_loop++)
		{
			tt_p = &track_buffer[wheel][track_index];

			if (++track_index == MAX_TYRE_TRACKS)
				track_index = 0;

			if (last_poly != NULL && tt_p->type != 0 && !broken)
			{
				poly = (POLY_FT4 *)current->primptr;
				broken = 1;

				if ((unsigned int)(tt_p->p3.vx - camera_position.vx + TRACK_DRAW_DIST) >= TRACK_DRAW_RANGE ||
					(unsigned int)(tt_p->p3.vz - camera_position.vz + TRACK_DRAW_DIST) >= TRACK_DRAW_RANGE)
					continue;

				point3.vx = tt_p->p3.vx - camera_position.vx;
				point3.vz = tt_p->p3.vz - camera_position.vz;
				point3.vy = -tt_p->p3.vy - camera_position.vy;

				gte_ldv0(&point3);
				gte_rtps();

				point4.vx = tt_p->p4.vx - camera_position.vx;
				point4.vy = -tt_p->p4.vy - camera_position.vy;
				point4.vz = tt_p->p4.vz - camera_position.vz;

				gte_stsxy(&poly->x2);
				gte_stsz(&depth);

				gte_ldv0(&point4);
				gte_rtps();

				if (depth < TRACK_MIN_Z)
					continue;

				poly->x0 = last_poly->x2;
				poly->y0 = last_poly->y2;
				broken = 0;
				poly->x1 = last_poly->x3;
				poly->y1 = last_poly->y3;

				gte_stsxy(&poly->x3);
			}
			else
			{
				broken = 1;

				if ((unsigned int)(tt_p->p1.vx - camera_position.vx + TRACK_DRAW_DIST) >= TRACK_DRAW_RANGE ||
					(unsigned int)(tt_p->p1.vz - camera_position.vz + TRACK_DRAW_DIST) >= TRACK_DRAW_RANGE)
					continue;

				old_points[0].vx = tt_p->p1.vx - camera_position.vx;
				old_points[0].vz = tt_p->p1.vz - camera_position.vz;
				old_points[0].vy = -tt_p->p1.vy - camera_position.vy;

				point3.vx = tt_p->p3.vx - camera_position.vx;
				point3.vz = tt_p->p3.vz - camera_position.vz;
				point3.vy = -tt_p->p3.vy - camera_position.vy;

				old_points[1].vx = tt_p->p2.vx - camera_position.vx;
				old_points[1].vy = -tt_p->p2.vy - camera_position.vy;
				old_points[1].vz = tt_p->p2.vz - camera_position.vz;

				poly = (POLY_FT4 *)current->primptr;

				// old_points[0], old_points[1] and point3 are adjacent on the stack in the original
				gte_ldv3(&old_points[0], &old_points[1], &point3);
				gte_rtpt();

				point4.vx = tt_p->p4.vx - camera_position.vx;
				point4.vy = -tt_p->p4.vy - camera_position.vy;
				point4.vz = tt_p->p4.vz - camera_position.vz;

				gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
				gte_stsz(&depth);

				gte_ldv0(&point4);
				gte_rtps();
				gte_stsxy(&poly->x3);

				if (depth < TRACK_MIN_Z)
					continue;

				broken = 0;
			}

			setPolyFT4(poly);

			if (tt_p->surface == TRACK_SURFACE_ROAD)
			{
				gb = TRACK_ROAD_GREY;
				poly->r0 = TRACK_ROAD_GREY;
			}
			else
			{
				poly->r0 = TRACK_GRASS_R;
				gb = TRACK_GRASS_GB;
			}

			poly->g0 = gb;
			poly->b0 = gb;

			poly->u0 = gTyreTexture.coords.u0;
			poly->v0 = gTyreTexture.coords.v0;
			poly->u1 = gTyreTexture.coords.u1;
			poly->v1 = gTyreTexture.coords.v1;
			poly->u2 = gTyreTexture.coords.u2;
			poly->v2 = gTyreTexture.coords.v2;
			poly->u3 = gTyreTexture.coords.u3;
			poly->v3 = gTyreTexture.coords.v3;

			poly->tpage = gTyreTexture.tpageid | TPAGE_SEMITRANS_SUB;
			setSemiTrans(poly, 1);
			poly->clut = gTyreTexture.clutid;

			db = current;
			addPrim(&db->ot[depth >> 3], poly);

			last_poly = poly;
			db->primptr += sizeof(POLY_FT4);
		}
	}
#endif
#endif
}

// [0x2a5cc] [D] [A]
// NOTE: [A] psx-pc: the shadow quads are the PD vertices shadowVerts (colour and u/v) and the
// words shadowTPage / shadowClut, one quad per car, in place of shadowPolys[2][25].
void InitShadow(void)
{
	TEXINF *texinf;
	PD_VERT *poly;
	int i;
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

	for (i = 0; i < MAX_SHADOW_CARS; i++)
	{
		poly = shadowVerts[i];

		poly[0].r = SHADOW_GREY;
		poly[0].g = SHADOW_GREY;
		poly[0].b = SHADOW_GREY;

		poly[0].u = shadowuv.u0;
		poly[0].v = shadowuv.v0;
		poly[1].u = shadowuv.u1;
		poly[1].v = shadowuv.v1;
		poly[2].u = shadowuv.u2;
		poly[2].v = shadowuv.v2;
		poly[3].u = shadowuv.u3;
		poly[3].v = shadowuv.v3;
	}
#if 0 // the PSX primitives
	TEXINF *texinf;
	POLY_FT4 *poly;
	int i, j;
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

	for (j = 0; j < 2; j++)
	{
		for (i = 0; i < MAX_SHADOW_CARS; i++)
		{
			poly = &shadowPolys[j][i];

			setPolyFT4(poly);

			poly->r0 = SHADOW_GREY;
			poly->g0 = SHADOW_GREY;
			poly->b0 = SHADOW_GREY;

			poly->tpage = texture_pages[gShadowTexturePage] | TPAGE_SEMITRANS_SUB;
			setSemiTrans(poly, 1);
			poly->clut = texture_cluts[gShadowTexturePage][gShadowTextureNum];

			poly->u0 = shadowuv.u0;
			poly->v0 = shadowuv.v0;
			poly->u1 = shadowuv.u1;
			poly->v1 = shadowuv.v1;
			poly->u2 = shadowuv.u2;
			poly->v2 = shadowuv.v2;
			poly->u3 = shadowuv.u3;
			poly->v3 = shadowuv.v3;
		}
	}
#endif
}

// [A]
// psx-pc: the 3D path: the midpoint of two view vertices
static PD_VIEW ShadowMid(const PD_VIEW *a, const PD_VIEW *b)
{
	PD_VIEW m;

	m.x = (a->x + b->x) * 0.5f;
	m.y = (a->y + b->y) * 0.5f;
	m.z = (a->z + b->z) * 0.5f;

	return m;
}

// [0x2a808] [D] [A]
// Splits the shadow quad sps into 2 x 4 quads (x0-x1 halved, x0-x2 quartered) and sorts each
// strip by its own depth. Screen x/y and u/v are averaged as packed pairs, as the original does.
// NOTE: the return value is a guess: v0 holds the 24-bit address of the last quad at the end.
// NOTE: [A] psx-pc: sps points to the 4 PD vertices of the shadow (shadowVerts, the prototype
// keeps the PSX type); the 8 POLY_FT4s are PD_AddPoly calls at the same OT indices, in the same
// order, with shadowTPage / shadowClut. Returns 0.
// NOTE: [A] psx-pc: the 3D path: the 8 quads are PD_AddPoly3 on the road (PD_DECAL), their view
// vertices split from shadowView as the screen x/y are (midpoints); the split stays for the
// sorting of the strips (OT indices), not for the rasteriser.
unsigned int SubdivShadow(int z0, int z1, int z2, int z3, POLY_FT4 *sps)
{
	PD_VERT *src;
	PD_VERT spd[SHADOW_SUBDIV_POLYS][4];
	PD_VIEW vmid01, vmid02, vmid13, vmid23;
	PD_VIEW vq02From0, vq02From2, vq13From1, vq13From3;
	PD_VIEW vinner01, vinner23, vcenter;
	PD_VIEW vw[SHADOW_SUBDIV_POLYS][4];
	int i;
	int k;
	unsigned int p0, p1, p2, p3;
	unsigned int mid01, mid02, mid13, mid23;
	unsigned int quarter02From0, quarter02From2, quarter13From1, quarter13From3;
	unsigned int inner01, inner23, center;
	unsigned int uv0, uv1, uv2, uv3;
	unsigned int uvMid01, uvMid02, uvMid13, uvMid23;
	unsigned int uvQuarter02From0, uvQuarter02From2, uvQuarter13From1, uvQuarter13From3;
	unsigned int uvInner01, uvInner23, uvCenter;
	unsigned int xy[SHADOW_SUBDIV_POLYS][4];
	unsigned int uv[SHADOW_SUBDIV_POLYS][4];

	src = (PD_VERT *)sps;

	// screen x/y
	p0 = GetPackedXY(&src[0].x) + SHADOW_XY_BIAS;
	p1 = GetPackedXY(&src[1].x) + SHADOW_XY_BIAS;
	p2 = GetPackedXY(&src[2].x) + SHADOW_XY_BIAS;
	p3 = GetPackedXY(&src[3].x) + SHADOW_XY_BIAS;

	mid01 = (p0 + p1) >> 1;
	mid02 = (p0 + p2) >> 1;
	mid13 = (p1 + p3) >> 1;
	mid23 = (p2 + p3) >> 1;
	quarter02From0 = (p0 + mid02) >> 1;
	quarter13From1 = (p1 + mid13) >> 1;
	quarter02From2 = (p2 + mid02) >> 1;
	quarter13From3 = (p3 + mid13) >> 1;
	inner01 = (quarter02From0 + quarter13From1) >> 1;
	center = (mid02 + mid13) >> 1;
	inner23 = (quarter02From2 + quarter13From3) >> 1;

	xy[0][0] = p0; xy[0][1] = mid01; xy[0][2] = quarter02From0; xy[0][3] = inner01;
	xy[1][0] = quarter02From0; xy[1][1] = inner01; xy[1][2] = mid02; xy[1][3] = center;
	xy[2][0] = mid02; xy[2][1] = center; xy[2][2] = quarter02From2; xy[2][3] = inner23;
	xy[3][0] = quarter02From2; xy[3][1] = inner23; xy[3][2] = p2; xy[3][3] = mid23;
	xy[4][0] = mid01; xy[4][1] = p1; xy[4][2] = inner01; xy[4][3] = quarter13From1;
	xy[5][0] = inner01; xy[5][1] = quarter13From1; xy[5][2] = center; xy[5][3] = mid13;
	xy[6][0] = center; xy[6][1] = mid13; xy[6][2] = inner23; xy[6][3] = quarter13From3;
	xy[7][0] = inner23; xy[7][1] = quarter13From3; xy[7][2] = mid23; xy[7][3] = p3;

	// [A] psx-pc: the same points in view space
	vmid01 = ShadowMid(&shadowView[0], &shadowView[1]);
	vmid02 = ShadowMid(&shadowView[0], &shadowView[2]);
	vmid13 = ShadowMid(&shadowView[1], &shadowView[3]);
	vmid23 = ShadowMid(&shadowView[2], &shadowView[3]);
	vq02From0 = ShadowMid(&shadowView[0], &vmid02);
	vq13From1 = ShadowMid(&shadowView[1], &vmid13);
	vq02From2 = ShadowMid(&shadowView[2], &vmid02);
	vq13From3 = ShadowMid(&shadowView[3], &vmid13);
	vinner01 = ShadowMid(&vq02From0, &vq13From1);
	vcenter = ShadowMid(&vmid02, &vmid13);
	vinner23 = ShadowMid(&vq02From2, &vq13From3);

	vw[0][0] = shadowView[0]; vw[0][1] = vmid01; vw[0][2] = vq02From0; vw[0][3] = vinner01;
	vw[1][0] = vq02From0; vw[1][1] = vinner01; vw[1][2] = vmid02; vw[1][3] = vcenter;
	vw[2][0] = vmid02; vw[2][1] = vcenter; vw[2][2] = vq02From2; vw[2][3] = vinner23;
	vw[3][0] = vq02From2; vw[3][1] = vinner23; vw[3][2] = shadowView[2]; vw[3][3] = vmid23;
	vw[4][0] = vmid01; vw[4][1] = shadowView[1]; vw[4][2] = vinner01; vw[4][3] = vq13From1;
	vw[5][0] = vinner01; vw[5][1] = vq13From1; vw[5][2] = vcenter; vw[5][3] = vmid13;
	vw[6][0] = vcenter; vw[6][1] = vmid13; vw[6][2] = vinner23; vw[6][3] = vq13From3;
	vw[7][0] = vinner23; vw[7][1] = vq13From3; vw[7][2] = vmid23; vw[7][3] = shadowView[3];

	// texture u/v
	uv0 = (src[0].u | (src[0].v << 8)) & SHADOW_UV_MASK;
	uv1 = (src[1].u | (src[1].v << 8)) & SHADOW_UV_MASK;
	uv2 = (src[2].u | (src[2].v << 8)) & SHADOW_UV_MASK;
	uv3 = (src[3].u | (src[3].v << 8)) & SHADOW_UV_MASK;

	uvMid01 = (uv0 + uv1) >> 1;
	uvMid02 = ((uv0 + uv2) >> 1) & SHADOW_UV_MASK;
	uvMid13 = ((uv1 + uv3) >> 1) & SHADOW_UV_MASK;
	uvMid23 = (uv2 + uv3) >> 1;
	uvQuarter02From0 = (uv0 + uvMid02) >> 1;
	uvQuarter13From1 = (uv1 + uvMid13) >> 1;
	uvQuarter02From2 = (uv2 + uvMid02) >> 1;
	uvQuarter13From3 = (uv3 + uvMid13) >> 1;
	uvInner01 = (uvQuarter02From0 + uvQuarter13From1) >> 1;
	uvCenter = (uvMid02 + uvMid13) >> 1;
	uvInner23 = (uvQuarter02From2 + uvQuarter13From3) >> 1;

	uv[0][0] = uv0; uv[0][1] = uvMid01; uv[0][2] = uvQuarter02From0; uv[0][3] = uvInner01;
	uv[1][0] = uvQuarter02From0; uv[1][1] = uvInner01; uv[1][2] = uvMid02; uv[1][3] = uvCenter;
	uv[2][0] = uvMid02; uv[2][1] = uvCenter; uv[2][2] = uvQuarter02From2; uv[2][3] = uvInner23;
	uv[3][0] = uvQuarter02From2; uv[3][1] = uvInner23; uv[3][2] = uv2; uv[3][3] = uvMid23;
	uv[4][0] = uvMid01; uv[4][1] = uv1; uv[4][2] = uvInner01; uv[4][3] = uvQuarter13From1;
	uv[5][0] = uvInner01; uv[5][1] = uvQuarter13From1; uv[5][2] = uvCenter; uv[5][3] = uvMid13;
	uv[6][0] = uvCenter; uv[6][1] = uvMid13; uv[6][2] = uvInner23; uv[6][3] = uvQuarter13From3;
	uv[7][0] = uvInner23; uv[7][1] = uvQuarter13From3; uv[7][2] = uvMid23; uv[7][3] = uv3;

	for (i = 0; i < SHADOW_SUBDIV_POLYS; i++)
	{
		for (k = 0; k < 4; k++)
		{
			SetPackedXY(&spd[i][k].x, xy[i][k] - SHADOW_XY_BIAS);
			SetPackedUV(&spd[i][k].u, uv[i][k]);
		}

		spd[i][0].r = src[0].r;
		spd[i][0].g = src[0].g;
		spd[i][0].b = src[0].b;
	}

	// the x0-x2 strip sorts by z0/z3, the x1-x3 strip by z1/z2
	PD_AddPoly3((7 * z0 + z3) >> 6, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, spd[0], vw[0]);
	PD_AddPoly3((5 * z0 + 3 * z3) >> 6, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, spd[1], vw[1]);
	PD_AddPoly3((3 * z0 + 5 * z3) >> 6, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, spd[2], vw[2]);
	PD_AddPoly3((z0 + 7 * z3) >> 6, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, spd[3], vw[3]);
	PD_AddPoly3((7 * z1 + z2) >> 6, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, spd[4], vw[4]);
	PD_AddPoly3((5 * z1 + 3 * z2) >> 6, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, spd[5], vw[5]);
	PD_AddPoly3((3 * z1 + 5 * z2) >> 6, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, spd[6], vw[6]);
	PD_AddPoly3((z1 + 7 * z2) >> 6, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, spd[7], vw[7]);

	return 0;
#if 0 // the PSX primitives
	POLY_FT4 *spd;
	DB *db;
	int i;
	unsigned int p0, p1, p2, p3;
	unsigned int mid01, mid02, mid13, mid23;
	unsigned int quarter02From0, quarter02From2, quarter13From1, quarter13From3;
	unsigned int inner01, inner23, center;
	unsigned int uv0, uv1, uv2, uv3;
	unsigned int uvMid01, uvMid02, uvMid13, uvMid23;
	unsigned int uvQuarter02From0, uvQuarter02From2, uvQuarter13From1, uvQuarter13From3;
	unsigned int uvInner01, uvInner23, uvCenter;

	spd = (POLY_FT4 *)current->primptr;
	current->primptr += SHADOW_SUBDIV_POLYS * sizeof(POLY_FT4);

	for (i = 0; i < SHADOW_SUBDIV_POLYS; i++)
	{
		// the tag (link and length) and the colour/code word
		setaddr(&spd[i], getaddr(sps));
		setlen(&spd[i], getlen(sps));
		spd[i].r0 = sps->r0;
		spd[i].g0 = sps->g0;
		spd[i].b0 = sps->b0;
		spd[i].code = sps->code;
	}

	for (i = 0; i < SHADOW_SUBDIV_POLYS; i++)
	{
		// the u/v words, with clut and tpage
		spd[i].u0 = sps->u0; spd[i].v0 = sps->v0; spd[i].clut = sps->clut;
		spd[i].u1 = sps->u1; spd[i].v1 = sps->v1; spd[i].tpage = sps->tpage;
		spd[i].u2 = sps->u2; spd[i].v2 = sps->v2; spd[i].pad1 = sps->pad1;
		spd[i].u3 = sps->u3; spd[i].v3 = sps->v3; spd[i].pad2 = sps->pad2;
	}

	// screen x/y
	p0 = GetPackedXY(&sps->x0) + SHADOW_XY_BIAS;
	p1 = GetPackedXY(&sps->x1) + SHADOW_XY_BIAS;
	p2 = GetPackedXY(&sps->x2) + SHADOW_XY_BIAS;
	p3 = GetPackedXY(&sps->x3) + SHADOW_XY_BIAS;

	mid01 = (p0 + p1) >> 1;
	mid02 = (p0 + p2) >> 1;
	mid13 = (p1 + p3) >> 1;
	mid23 = (p2 + p3) >> 1;
	quarter02From0 = (p0 + mid02) >> 1;
	quarter13From1 = (p1 + mid13) >> 1;
	quarter02From2 = (p2 + mid02) >> 1;
	quarter13From3 = (p3 + mid13) >> 1;
	inner01 = (quarter02From0 + quarter13From1) >> 1;
	center = (mid02 + mid13) >> 1;
	inner23 = (quarter02From2 + quarter13From3) >> 1;

	SetPackedXY(&spd[0].x0, p0 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[0].x1, mid01 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[0].x2, quarter02From0 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[0].x3, inner01 - SHADOW_XY_BIAS);

	SetPackedXY(&spd[1].x0, quarter02From0 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[1].x1, inner01 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[1].x2, mid02 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[1].x3, center - SHADOW_XY_BIAS);

	SetPackedXY(&spd[2].x0, mid02 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[2].x1, center - SHADOW_XY_BIAS);
	SetPackedXY(&spd[2].x2, quarter02From2 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[2].x3, inner23 - SHADOW_XY_BIAS);

	SetPackedXY(&spd[3].x0, quarter02From2 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[3].x1, inner23 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[3].x2, p2 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[3].x3, mid23 - SHADOW_XY_BIAS);

	SetPackedXY(&spd[4].x0, mid01 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[4].x1, p1 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[4].x2, inner01 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[4].x3, quarter13From1 - SHADOW_XY_BIAS);

	SetPackedXY(&spd[5].x0, inner01 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[5].x1, quarter13From1 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[5].x2, center - SHADOW_XY_BIAS);
	SetPackedXY(&spd[5].x3, mid13 - SHADOW_XY_BIAS);

	SetPackedXY(&spd[6].x0, center - SHADOW_XY_BIAS);
	SetPackedXY(&spd[6].x1, mid13 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[6].x2, inner23 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[6].x3, quarter13From3 - SHADOW_XY_BIAS);

	SetPackedXY(&spd[7].x0, inner23 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[7].x1, quarter13From3 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[7].x2, mid23 - SHADOW_XY_BIAS);
	SetPackedXY(&spd[7].x3, p3 - SHADOW_XY_BIAS);

	// texture u/v
	uv0 = (sps->u0 | (sps->v0 << 8)) & SHADOW_UV_MASK;
	uv1 = (sps->u1 | (sps->v1 << 8)) & SHADOW_UV_MASK;
	uv2 = (sps->u2 | (sps->v2 << 8)) & SHADOW_UV_MASK;
	uv3 = (sps->u3 | (sps->v3 << 8)) & SHADOW_UV_MASK;

	uvMid01 = (uv0 + uv1) >> 1;
	uvMid02 = ((uv0 + uv2) >> 1) & SHADOW_UV_MASK;
	uvMid13 = ((uv1 + uv3) >> 1) & SHADOW_UV_MASK;
	uvMid23 = (uv2 + uv3) >> 1;
	uvQuarter02From0 = (uv0 + uvMid02) >> 1;
	uvQuarter13From1 = (uv1 + uvMid13) >> 1;
	uvQuarter02From2 = (uv2 + uvMid02) >> 1;
	uvQuarter13From3 = (uv3 + uvMid13) >> 1;
	uvInner01 = (uvQuarter02From0 + uvQuarter13From1) >> 1;
	uvCenter = (uvMid02 + uvMid13) >> 1;
	uvInner23 = (uvQuarter02From2 + uvQuarter13From3) >> 1;

	SetPackedUV(&spd[0].u0, uv0);
	SetPackedUV(&spd[0].u1, uvMid01);
	SetPackedUV(&spd[0].u2, uvQuarter02From0);
	SetPackedUV(&spd[0].u3, uvInner01);

	SetPackedUV(&spd[1].u0, uvQuarter02From0);
	SetPackedUV(&spd[1].u1, uvInner01);
	SetPackedUV(&spd[1].u2, uvMid02);
	SetPackedUV(&spd[1].u3, uvCenter);

	SetPackedUV(&spd[2].u0, uvMid02);
	SetPackedUV(&spd[2].u1, uvCenter);
	SetPackedUV(&spd[2].u2, uvQuarter02From2);
	SetPackedUV(&spd[2].u3, uvInner23);

	SetPackedUV(&spd[3].u0, uvQuarter02From2);
	SetPackedUV(&spd[3].u1, uvInner23);
	SetPackedUV(&spd[3].u2, uv2);
	SetPackedUV(&spd[3].u3, uvMid23);

	SetPackedUV(&spd[4].u0, uvMid01);
	SetPackedUV(&spd[4].u1, uv1);
	SetPackedUV(&spd[4].u2, uvInner01);
	SetPackedUV(&spd[4].u3, uvQuarter13From1);

	SetPackedUV(&spd[5].u0, uvInner01);
	SetPackedUV(&spd[5].u1, uvQuarter13From1);
	SetPackedUV(&spd[5].u2, uvCenter);
	SetPackedUV(&spd[5].u3, uvMid13);

	SetPackedUV(&spd[6].u0, uvCenter);
	SetPackedUV(&spd[6].u1, uvMid13);
	SetPackedUV(&spd[6].u2, uvInner23);
	SetPackedUV(&spd[6].u3, uvQuarter13From3);

	SetPackedUV(&spd[7].u0, uvInner23);
	SetPackedUV(&spd[7].u1, uvQuarter13From3);
	SetPackedUV(&spd[7].u2, uvMid23);
	SetPackedUV(&spd[7].u3, uv3);

	// the x0-x2 strip sorts by z0/z3, the x1-x3 strip by z1/z2
	db = current;
	addPrim(&db->ot[(7 * z0 + z3) >> 6], &spd[0]);
	addPrim(&db->ot[(5 * z0 + 3 * z3) >> 6], &spd[1]);
	addPrim(&db->ot[(3 * z0 + 5 * z3) >> 6], &spd[2]);
	addPrim(&db->ot[(z0 + 7 * z3) >> 6], &spd[3]);
	addPrim(&db->ot[(7 * z1 + z2) >> 6], &spd[4]);
	addPrim(&db->ot[(5 * z1 + 3 * z2) >> 6], &spd[5]);
	addPrim(&db->ot[(3 * z1 + 5 * z2) >> 6], &spd[6]);
	addPrim(&db->ot[(z1 + 7 * z2) >> 6], &spd[7]);

	return (unsigned int)(uintptr_t)&spd[7] & 0xFFFFFF;
#endif
}

// [A]
// The detailed shadow of the PC's DrawShadow: a grid of cols x rows quads spanning shadowPoints
// 0 -> 1 (across) and 0 -> 2 (along), each grid point on the ground height (MapHeight, as the
// PC's MapHeightShadow), the CARSHAD texture spread over it. 8 x 10 for the player, 5 x 6 for the
// others. The PSX look: shadowuv, SHADOW_GREY, subtractive; on the 3D path (PD_DECAL), each quad
// at the OT index of its farthest corner.
// NOTE: the u/v of the PSX vertices are whole texels, so the inner grid points are rounded to
// the nearest texel.
static void PlaceShadowGrid(int id)
{
	CAR_DATA *cp;
	PD_VERT vert[11][9];
	PD_VIEW view[11][9];
	PD_VERT poly[4];
	PD_VIEW pv[4];
	float x0, z0;
	float ax, az, lx, lz;
	float fx, fz;
	float wx, wz;
	float maxZ;
	int cols, rows;
	int height;
	int i, j, k;
	int ot;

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

	FxReadCamera();

	for (j = 0; j <= rows; j++)
	{
		fz = (float)j / (float)rows;

		for (i = 0; i <= cols; i++)
		{
			fx = (float)i / (float)cols;

			wx = x0 + ax * fx + lx * fz;
			wz = z0 + az * fx + lz * fz;

			height = PcGroundHeight((int)wx, (int)wz);

			FxCamView(wx - (float)camera_position.vx, (float)(-height - SHADOW_GRID_LIFT - camera_position.vy),
				wz - (float)camera_position.vz, &view[j][i]);

			// the PC draws none of a shadow that reaches past its far plane
			if (view[j][i].z > SHADOW_FAR_Z)
				return;

			vert[j][i].r = SHADOW_GREY;
			vert[j][i].g = SHADOW_GREY;
			vert[j][i].b = SHADOW_GREY;
			vert[j][i].u = (unsigned char)(shadowuv.u0 + (shadowuv.u1 - shadowuv.u0) * fx + 0.5f);
			vert[j][i].v = (unsigned char)(shadowuv.v0 + (shadowuv.v2 - shadowuv.v0) * fz + 0.5f);
		}
	}

	for (j = 0; j < rows; j++)
	{
		for (i = 0; i < cols; i++)
		{
			// the PSX quad order: corner, across, along, the far corner
			poly[0] = vert[j][i];
			poly[1] = vert[j][i + 1];
			poly[2] = vert[j + 1][i];
			poly[3] = vert[j + 1][i + 1];
			pv[0] = view[j][i];
			pv[1] = view[j][i + 1];
			pv[2] = view[j + 1][i];
			pv[3] = view[j + 1][i + 1];

			maxZ = pv[0].z;

			for (k = 1; k < 4; k++)
			{
				if (pv[k].z > maxZ)
					maxZ = pv[k].z;
			}

			if (maxZ < VIEW_NEAR_Z)
				continue;

			ot = (int)maxZ >> 3;

			if (ot >= PD_OT_SIZE)
				ot = PD_OT_SIZE - 1;

			PD_AddPoly3(ot, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, poly, pv);
		}
	}
}

// [0x2adec] [D] [A]
// shadowPoints 0, 1, 3 go to x0, x1, x3 and shadowPoint 2 to x2
// NOTE: [A] psx-pc: the GTE work is the PD projection (FxRtps) into shadowVerts[id], the
// POLY_FT4 a PD_AddPoly at the same OT index (or SubdivShadow).
// NOTE: [A] psx-pc: the 3D path: the corners also in view space with the float camera
// (shadowView), the quad a PD_AddPoly3 on the road (PD_DECAL); the integer projection stays for
// the OT indices.
// NOTE: [A] psx-pc: the detailed shadow of the PC (PlaceShadowGrid) for the player and for a car
// on uneven ground (shadow point heights SHADOW_GRID_UNEVEN apart), not on water; the PSX quad
// for the rest.
void PlaceShadowForCar(int id)
{
	CAR_DATA *cp;
	PD_VERT *sps;
	int maxZ;
	int zSum;
	int grass;
	SVECTOR points[4];
	int depths[4];

	if (id == 0 && gTrainingDemo == 1)
		return;

	cp = &car_data[id];

	if ((id == 0
		|| ABS(cp->shadowPoints[0].vy - cp->shadowPoints[1].vy) >= SHADOW_GRID_UNEVEN
		|| ABS(cp->shadowPoints[1].vy - cp->shadowPoints[2].vy) >= SHADOW_GRID_UNEVEN
		|| ABS(cp->shadowPoints[2].vy - cp->shadowPoints[3].vy) >= SHADOW_GRID_UNEVEN)
		&& !PcGroundType(cp->location.vx, cp->location.vz, &grass))
	{
		PlaceShadowGrid(id);
		return;
	}

	points[0].vx = cp->shadowPoints[0].vx - camera_position.vx;
	points[0].vy = -cp->shadowPoints[0].vy - camera_position.vy;
	points[0].vz = cp->shadowPoints[0].vz - camera_position.vz;

	points[1].vx = cp->shadowPoints[1].vx - camera_position.vx;
	points[1].vy = -cp->shadowPoints[1].vy - camera_position.vy;
	points[1].vz = cp->shadowPoints[1].vz - camera_position.vz;

	points[2].vx = cp->shadowPoints[3].vx - camera_position.vx;
	points[2].vy = -cp->shadowPoints[3].vy - camera_position.vy;
	points[2].vz = cp->shadowPoints[3].vz - camera_position.vz;

	FxReadCamera();
	PD_SetTransVector(dummy.vx, dummy.vy, dummy.vz);
	PD_SetRotMatrix(&inv_camera_matrix);

	sps = shadowVerts[id];

	depths[0] = FxRtpsCam(&points[0], &sps[0], &shadowView[0]);
	depths[1] = FxRtpsCam(&points[1], &sps[1], &shadowView[1]);
	depths[2] = FxRtpsCam(&points[2], &sps[3], &shadowView[3]);

	points[3].vx = cp->shadowPoints[2].vx - camera_position.vx;
	points[3].vy = -cp->shadowPoints[2].vy - camera_position.vy;
	points[3].vz = cp->shadowPoints[2].vz - camera_position.vz;

	depths[3] = FxRtpsCam(&points[3], &sps[2], &shadowView[2]);

	maxZ = depths[0];

	if (depths[0] < depths[1])
		maxZ = depths[1];

	if (maxZ < depths[2])
		maxZ = depths[2];

	if (maxZ < depths[3])
		maxZ = depths[3];

	if ((GameLevel == 1 || GameLevel == 5) &&
		((cp->shadowPoints[0].vy | cp->shadowPoints[1].vy | cp->shadowPoints[2].vy | cp->shadowPoints[3].vy) & 1) != 0)
	{
		// pull the far depth of each edge halfway to the near one
		zSum = depths[0] + depths[1];

		if (depths[0] >= depths[1])
			depths[1] = zSum / 2;
		else
			depths[0] = zSum / 2;

		zSum = depths[2] + depths[3];

		if (depths[2] >= depths[3])
			depths[3] = zSum / 2;
		else
			depths[2] = zSum / 2;

		depths[0] = depths[0] >= SHADOW_Z_NEAR ? depths[0] - SHADOW_Z_BIAS : SHADOW_Z_MIN;
		depths[1] = depths[1] >= SHADOW_Z_NEAR ? depths[1] - SHADOW_Z_BIAS : SHADOW_Z_MIN;
		depths[2] = depths[2] >= SHADOW_Z_NEAR ? depths[2] - SHADOW_Z_BIAS : SHADOW_Z_MIN;
		depths[3] = depths[3] >= SHADOW_Z_NEAR ? depths[3] - SHADOW_Z_BIAS : SHADOW_Z_MIN;

		SubdivShadow(depths[0], depths[1], depths[2], depths[3], (POLY_FT4 *)sps);
	}
	else
	{
		PD_AddPoly3((unsigned int)maxZ >> 3, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, shadowTPage, shadowClut, sps, shadowView);
	}
#if 0 // the PSX primitives
	CAR_DATA *cp;
	POLY_FT4 *sps;
	DB *db;
	int maxZ;
	int zSum;
	SVECTOR points[4];
	int depths[4];

	if (id == 0 && gTrainingDemo == 1)
		return;

	cp = &car_data[id];

	points[0].vx = cp->shadowPoints[0].vx - camera_position.vx;
	points[0].vy = -cp->shadowPoints[0].vy - camera_position.vy;
	points[0].vz = cp->shadowPoints[0].vz - camera_position.vz;

	points[1].vx = cp->shadowPoints[1].vx - camera_position.vx;
	points[1].vy = -cp->shadowPoints[1].vy - camera_position.vy;
	points[1].vz = cp->shadowPoints[1].vz - camera_position.vz;

	points[2].vx = cp->shadowPoints[3].vx - camera_position.vx;
	points[2].vy = -cp->shadowPoints[3].vy - camera_position.vy;
	points[2].vz = cp->shadowPoints[3].vz - camera_position.vz;

	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);
	gte_SetRotMatrix(&inv_camera_matrix);

	sps = &shadowPolys[current->id][id];

	gte_ldv3(&points[0], &points[1], &points[2]);
	gte_rtpt();

	points[3].vx = cp->shadowPoints[2].vx - camera_position.vx;
	points[3].vy = -cp->shadowPoints[2].vy - camera_position.vy;
	points[3].vz = cp->shadowPoints[2].vz - camera_position.vz;

	gte_stsxy3(&sps->x0, &sps->x1, &sps->x3);
	gte_stsz3(&depths[0], &depths[1], &depths[2]);

	gte_ldv0(&points[3]);
	gte_rtps();

	maxZ = depths[0];

	if (depths[0] < depths[1])
		maxZ = depths[1];

	if (maxZ < depths[2])
		maxZ = depths[2];

	gte_stsz(&depths[3]);
	gte_stsxy(&sps->x2);

	if (maxZ < depths[3])
		maxZ = depths[3];

	if ((GameLevel == 1 || GameLevel == 5) &&
		((cp->shadowPoints[0].vy | cp->shadowPoints[1].vy | cp->shadowPoints[2].vy | cp->shadowPoints[3].vy) & 1) != 0)
	{
		// pull the far depth of each edge halfway to the near one
		zSum = depths[0] + depths[1];

		if (depths[0] >= depths[1])
			depths[1] = zSum / 2;
		else
			depths[0] = zSum / 2;

		zSum = depths[2] + depths[3];

		if (depths[2] >= depths[3])
			depths[3] = zSum / 2;
		else
			depths[2] = zSum / 2;

		depths[0] = depths[0] >= SHADOW_Z_NEAR ? depths[0] - SHADOW_Z_BIAS : SHADOW_Z_MIN;
		depths[1] = depths[1] >= SHADOW_Z_NEAR ? depths[1] - SHADOW_Z_BIAS : SHADOW_Z_MIN;
		depths[2] = depths[2] >= SHADOW_Z_NEAR ? depths[2] - SHADOW_Z_BIAS : SHADOW_Z_MIN;
		depths[3] = depths[3] >= SHADOW_Z_NEAR ? depths[3] - SHADOW_Z_BIAS : SHADOW_Z_MIN;

		SubdivShadow(depths[0], depths[1], depths[2], depths[3], sps);
	}
	else
	{
		db = current;
		addPrim(&db->ot[(unsigned int)maxZ >> 3], sps);
	}
#endif
}

// [0x2b20c] [D]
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
// psx-pc: the 3D path: the view vertices of the light pool points that PlacePoolForCar passes to
// sQuad (base[0 .. count - 1] -> views[]); NULL: none.
void sQuadSetViews(const SVECTOR *base, const PD_VIEW *views, int count)
{
	poolBase = base;
	poolViews = views;
	poolCount = count;
}

// [A]
// psx-pc: the view vertex of a light pool point: from sQuadSetViews, else the point itself (it is
// in view space already, with the integer camera).
static void PoolView(const SVECTOR *v, PD_VIEW *out)
{
	if (poolViews != NULL && v >= poolBase && v < poolBase + poolCount)
	{
		*out = poolViews[v - poolBase];
		return;
	}

	out->x = v->vx;
	out->y = v->vy;
	out->z = v->vz;
}

/* [A] psx-pc: the 3D path: the light pool triangle sQuad gives clippedPoly, unclipped: its view
   vertices and colours (cv[0..2] and their pads before the clipping) */
static PD_VIEW poolTriView[3];
static unsigned char poolTriCol[3];

// [0x2b560] [D] [A]
// Clips the light pool polygon in cv[] against the four view frustum planes (each one turned
// into z > 0 for clipAgainstZ, then turned back) and draws it as a fan of POLY_G3s at spolys.
// NOTE: [A] psx-pc: the projection the caller set (PD), each POLY_G3 a PD_AddPoly and its null
// POLY_FT3 a PD_AddDrawMode at the same OT index, in the same order; spolys and primptr (the
// primitive buffer) are not kept.
// NOTE: [A] psx-pc: the 3D path: the clipping stays (it decides whether the triangle is seen and
// gives the sort depth), but the fan is not drawn: the unclipped triangle sQuad gave
// (poolTriView) is one PD_AddPoly3 on the ground (PD_DECAL) and the device clips it. Its OT index
// is the mean of the fan triangles' depths (the PSX formula per triangle).
// NOTE: psx-pc: the mean of the fan depths for the one triangle is a guess of the best single
// sort depth.
void clippedPoly(void)
{
	PD_VERT p[3];
	SVECTOR *v;
	int i;
	int count;
	int index;
	int depth;
	int depthSum;
	int tris;
	unsigned int otIndex;
	int z[3];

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

	index = lastcv;
	depthSum = 0;
	tris = 0;

	for (count = numcv - 3; count >= 0; count--)
	{
		z[0] = FxRtps(&cv[lastcv], &p[0]);
		z[1] = FxRtps(&cv[index - 1], &p[1]);
		z[2] = FxRtps(&cv[index - 2], &p[2]);

		depth = (z[0] + z[1] + z[2]) / 3 + LightSortCorrect;
		depthSum += depth;
		tris++;

		index--;
	}

	if (tris == 0)
		return;

	depth = depthSum / tris;
	otIndex = depth >= POOL_MIN_OT ? depth >> 3 : POOL_NEAR_OT;

	for (i = 0; i < 3; i++)
	{
		p[i].r = poolTriCol[i];
		p[i].g = poolTriCol[i];
		p[i].b = poolTriCol[i];
	}

	PD_AddPoly3(otIndex, 3, PD_GOURAUD | PD_SEMITRANS | PD_DECAL, 0, 0, p, poolTriView);

	// an off-screen POLY_FT3 that only resets the texture page after the semi-transparent light
	PD_AddDrawMode(otIndex, NULL_TPAGE);
#if 0 // the 2D path: the clipped fan
	index = lastcv;

	for (count = numcv - 3; count >= 0; count--)
	{
		z[0] = FxRtps(&cv[lastcv], &p[0]);
		z[1] = FxRtps(&cv[index - 1], &p[1]);
		z[2] = FxRtps(&cv[index - 2], &p[2]);

		p[0].r = cv[lastcv].pad;
		p[0].g = cv[lastcv].pad;
		p[0].b = cv[lastcv].pad;
		p[1].r = cv[index - 1].pad;
		p[1].g = cv[index - 1].pad;
		p[1].b = cv[index - 1].pad;
		p[2].r = cv[index - 2].pad;
		p[2].g = cv[index - 2].pad;
		p[2].b = cv[index - 2].pad;

		depth = (z[0] + z[1] + z[2]) / 3 + LightSortCorrect;
		otIndex = depth >= POOL_MIN_OT ? depth >> 3 : POOL_NEAR_OT;

		index--;

		PD_AddPoly(otIndex, 3, PD_GOURAUD | PD_SEMITRANS, 0, 0, p);

		// an off-screen POLY_FT3 that only resets the texture page after the semi-transparent light
		PD_AddDrawMode(otIndex, NULL_TPAGE);
	}
#endif
#if 0 // the PSX primitives
	POLY_G3 *poly;
	POLY_FT3 *null;
	DB *db;
	SVECTOR *v;
	int i;
	int count;
	int index;
	int depth;
	unsigned int otIndex;
	int z[3];

	poly = (POLY_G3 *)spolys;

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

	index = lastcv;

	for (count = numcv - 3; count >= 0; count--)
	{
		gte_ldv3(&cv[lastcv], &cv[index - 1], &cv[index - 2]);
		gte_rtpt();

		setPolyG3(poly);
		setSemiTrans(poly, 1);

		poly->r0 = cv[lastcv].pad;
		poly->g0 = cv[lastcv].pad;
		poly->b0 = cv[lastcv].pad;
		poly->r1 = cv[index - 1].pad;
		poly->g1 = cv[index - 1].pad;
		poly->b1 = cv[index - 1].pad;
		poly->r2 = cv[index - 2].pad;
		poly->g2 = cv[index - 2].pad;
		poly->b2 = cv[index - 2].pad;

		gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
		gte_stsz3(&z[0], &z[1], &z[2]);

		depth = (z[0] + z[1] + z[2]) / 3 + LightSortCorrect;
		otIndex = depth >= POOL_MIN_OT ? depth >> 3 : POOL_NEAR_OT;

		index--;

		db = current;
		addPrim(&db->ot[otIndex], poly);

		// an off-screen POLY_FT3 that only resets the texture page after the semi-transparent light
		null = (POLY_FT3 *)(poly + 1);
		setPolyFT3(null);

		null->x0 = -1;
		null->y0 = -1;
		null->x1 = -1;
		null->y1 = -1;
		null->x2 = -1;
		null->y2 = -1;
		null->tpage = NULL_TPAGE;

		addPrim(&db->ot[otIndex], null);

		// NOTE: as in the original, the next POLY_G3 starts one POLY_G3 after the null prim, so its
		// tag overlaps the null prim's unused u2/v2/pad word. primptr is moved as in the original
		// although the prims live at spolys; the caller sets primptr from spolys afterwards.
		poly = (POLY_G3 *)((char *)null + sizeof(POLY_G3));
		db->primptr += sizeof(POLY_FT3);
	}

	spolys = (POLY_F3 *)poly;
#endif
}

// [0x2b9bc] [D] [A]
// a light pool quad: v0 dark, v1 lit, v2/v3 dark. Quads too near the camera are clipped as two
// triangles (v0 v1 v3, v2 v1 v3).
// NOTE: [A] psx-pc: the projection the caller set (PD), the POLY_G4 a PD_AddPoly and the null
// POLY_FT3 a PD_AddDrawMode at the same OT index, in the same order; spolys and primptr are not
// kept.
// NOTE: [A] psx-pc: the 3D path: the view vertices of the points come from PlacePoolForCar
// (sQuadSetViews, the float camera); the quad is a PD_AddPoly3 on the ground (PD_DECAL), a near
// one two triangles that clippedPoly draws unclipped (poolTriView).
void sQuad(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3)
{
	PD_VERT p[4];
	PD_VIEW view[4];
	int depth;
	unsigned int otIndex;
	int z[4];
	int i;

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

	z[0] = FxRtps(v0, &p[0]);
	z[1] = FxRtps(v1, &p[1]);
	z[2] = FxRtps(v3, &p[2]);
	z[3] = FxRtps(v2, &p[3]);

	PoolView(v0, &view[0]);
	PoolView(v1, &view[1]);
	PoolView(v3, &view[2]);
	PoolView(v2, &view[3]);

	for (i = 0; i < 4; i++)
	{
		p[i].r = 0;
		p[i].g = 0;
		p[i].b = 0;
	}

	p[1].r = (unsigned char)light_col;
	p[1].g = (unsigned char)light_col;
	p[1].b = (unsigned char)light_col;

	depth = ((z[0] + z[1] + z[2] + z[3]) >> 2) + LightSortCorrect;

	if (depth < 0)
		depth = 0;

	otIndex = depth >> 3;

	PD_AddPoly3(otIndex, 4, PD_GOURAUD | PD_SEMITRANS | PD_DECAL, 0, 0, p, view);

	// an off-screen POLY_FT3 that only resets the texture page after the semi-transparent light
	PD_AddDrawMode(otIndex, NULL_TPAGE);
#if 0 // the PSX primitives
	POLY_G4 *poly;
	POLY_FT3 *null;
	DB *db;
	int depth;
	unsigned int otIndex;
	int z[4];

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

			clippedPoly();

			cv[0] = *v2;
			cv[1] = *v1;
			cv[2] = *v3;
			cv[0].pad = 0;
			cv[2].pad = 0;
			numcv = 3;
			lastcv = 2;
			cv[1].pad = light_col;

			clippedPoly();
		}

		return;
	}

	poly = (POLY_G4 *)spolys;

	gte_ldv3(v0, v1, v3);
	gte_rtpt();

	setPolyG4(poly);
	setSemiTrans(poly, 1);

	poly->r0 = 0;
	poly->g0 = 0;
	poly->b0 = 0;
	poly->r1 = light_col;
	poly->g1 = light_col;
	poly->b1 = light_col;
	poly->r2 = 0;
	poly->g2 = 0;
	poly->b2 = 0;
	poly->r3 = 0;
	poly->g3 = 0;
	poly->b3 = 0;

	gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
	gte_stsz3(&z[0], &z[1], &z[2]);

	gte_ldv0(v2);
	gte_rtps();

	gte_stsxy(&poly->x3);
	gte_stsz(&z[3]);

	depth = ((z[0] + z[1] + z[2] + z[3]) >> 2) + LightSortCorrect;

	if (depth < 0)
		depth = 0;

	otIndex = depth >> 3;

	db = current;
	addPrim(&db->ot[otIndex], poly);

	// an off-screen POLY_FT3 that only resets the texture page after the semi-transparent light
	null = (POLY_FT3 *)(poly + 1);
	setPolyFT3(null);

	null->x0 = -1;
	null->y0 = -1;
	null->x1 = -1;
	null->y1 = -1;
	null->x2 = -1;
	null->y2 = -1;
	null->tpage = NULL_TPAGE;

	db = current;
	addPrim(&db->ot[otIndex], null);

	// NOTE: as in the original, the next prim starts one POLY_G4 (not POLY_FT3) after the null
	// prim, and primptr is moved although the prims live at spolys.
	spolys = (POLY_F3 *)((char *)null + sizeof(POLY_G4));
	db->primptr += sizeof(POLY_FT3);
#endif
}
