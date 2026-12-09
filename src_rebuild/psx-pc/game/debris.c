#include "pc_types.h"		// [A] psx-pc: before driver.h, so asmmath.h declares the PC float math
#include "driver.h"
#include "config.h"
/* IDA folder: GAME\DEBRIS.C, addresses 0x40BAC-0x4A064.
   Driver 1 PSX - debris, smoke, sparks, leaves, birds, light pools, lamp and car light
   streaks, lens flare and rain drop spawning.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* [A] psx-pc: the PC drawing of the effects (Glide) */
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/polydraw.h"
#include "Engine/3dfx/tset.h"
#include "D3DGlide/glide_ptrs.h"
#include "game/testmath.h"

/* [A] psx-pc: shadow.c: the view vertices of the light pool points for sQuad */
extern void sQuadSetViews(const SVECTOR *base, const VECTOR4 *views, int count);

#define POOL_FRONT_POINTS		12		/* the front light pool: 12 ground points, 4 quads */
#define POOL_REAR_POINTS		4		/* the rear light pool: one quad */
#define POOL_FRONT_QUADS		4
#define POOL_MAX_STEP			500		/* a ground point more than this above/below the pool centre uses the centre height */
#define DAMAGED_LAMP_SLOTS		4		/* NOTE: damaged_lamp[5], but InitDebris/AddSmallStreetLight/damage_lamp scan 4 */
#define GROUND_LEAVES_LIMIT		40		/* AddGroundDebris adds leaves while next_leaf < 40 */
#define LIGHT_FAR_Z				10000	/* ShowLight: no streak tail beyond this depth */
#define LIGHT_MIN_Z				40		/* ShowLight/ShowLight1/ShowFlare: nearer lights are not drawn */
#define LIGHT_SORT_DEFAULT		(-10)	/* LightSortCorrect between light effects */
#define TRAFFIC_LIGHT_VIEW		1000	/* AddTrafficLight: max pitch + yaw away from the light to see it */
#define DEBRIS_VIEW_DIST		10000	/* DisplayDebris: farther debris dies */
#define DEBRIS_MIN_Z			224		/* DisplayDebris: nearer debris is not drawn */
#define SMOKE_MAX_W				800		/* smoke and water stop growing at this width */
#define BIRD_MIN_Z				150
#define BIRD_FRAMES				8		/* the wing flap cycle */
#define BIRD_LIFE				120		/* [A] psx-pc: frames, as REDRIVER2 (the PSX: 60) */
#define BIRD_NEAR_Z				225		/* nearer birds are not drawn */
#define BIRD_FAR				13500	/* farther birds go */
#define MAX_FLOCK				8		/* [A] psx-pc: birds in a flock (the PSX: MAX_BIRDS, the PC: 7) */
#define FLARE_SCREEN_CX			256		/* the lens flare axis: the screen centre */
#define FLARE_SCREEN_CY			120
#define FLARE_OT				10		/* the lens flare sprites' OT index */
#define FLARE_MOVE_OT			32		/* the DR_MOVE that grabs the sun pixels */
#define WETNESS_MAX				7000
#define WETNESS_REFLECT			10		/* ShowCarlight draws a reflection from this wetness on */

/* Data owned by this file: the IDB types and initial values, in address order. */
IVECTOR dummy;	/* 0x8909C */
char PoolPrimData[16] = { 0, 8, 2, 9, 8, 1, 9, 3, 4, 10, 6, 11, 10, 5, 11, 7 };	/* 0x8A73C */
static char debris_unused_8A74C[16] = { 0, 1, 8, 4, 10, 5, 0, 0, 2, 3, 9, 6, 11, 7, 0, 0 };	/* 0x8A74C: never read */
/* 0x8A75C */
TRI_POINT *debris_rot_table[5] =
{
	(TRI_POINT *)&debris_rot1, (TRI_POINT *)&leaf_rot, (TRI_POINT *)&litter_rot,
	(TRI_POINT *)&debris_rot2, (TRI_POINT *)&debris_rot3,
};
/* 0x8A770 */
CVECTOR debris_colour[16] =
{
	{ 100, 100, 100 },
	{ 20, 20, 40 },
	{ 94, 105, 159 },
	{ 127, 98, 144 },
	{ 90, 117, 117 },
	{ 159, 137, 94 },
	{ 186, 186, 127 },
};
TRI_POINT_LONG debris1_vert = { { -30, 30 }, { 0, -30 }, { 30, 30 } };	/* 0x8A7B0 */
TRI_POINT_LONG debris2_vert = { { -8, 8 }, { 0, -8 }, { 8, 8 } };	/* 0x8A7D4 */
TRI_POINT_LONG leaf_vert = { { -60, 10, 15 }, { 0, 0, 20 }, { 0, 0, -15 } };	/* 0x8A7F8 */
TRI_POINT_LONG litter_vert = { { -50, 0, 50 }, { 50, 0, 50 }, { -50, 0, -50 } };	/* 0x8A81C */
TRI_POINT_LONG debris3_vert = { { -160, 0, 30 }, { 0, 0, 30 }, { 160, 0, -30 } };	/* 0x8A840 */
/* 0x8A864 */
TRI_POINT_LONG *debris_data[5] =
{
	(TRI_POINT_LONG *)&debris1_vert, (TRI_POINT_LONG *)&leaf_vert, (TRI_POINT_LONG *)&litter_vert,
	(TRI_POINT_LONG *)&debris2_vert, (TRI_POINT_LONG *)&debris3_vert,
};
/* 0x8A878 */
FLAREREC flare_info[8] =
{
	{ { 0, 0, 90 }, 16, 48 },
	{ { 80, 40, 4 }, 48, 72 },
	{ { 90 }, 48, 96 },
	{ { 0, 90 }, 16, 144 },
	{ { 0, 0, 90 }, 64, 160 },
	{ { 90, 90 }, 32, 184 },
	{ { 90 }, 32, 208 },
	{ { 0, 0, 90 }, 48, 15 },
};
unsigned char xpos1[8] = { 112, 96, 80, 64, 64, 80, 96, 112 };	/* 0x8A8D8 */
// NOTE: guess; four unread words between xpos1 and camera_position (camera.c), kept here.
static int debris_unused_8A8E0[4] = { 0, 0, -1, 0 };	/* 0x8A8E0: never read */
int gNight;	/* 0x96850 */
unsigned char gRainCount;	/* 0x96AA8 */
unsigned char gSnowCount;	/* 0x96AA9 */
int variable_weather;	/* 0x96AB0 */
static int debris_unused_96AB4 = 1;	/* 0x96AB4: never read */
int SmokeCnt;	/* 0x96AB8 */
int gDoLeaves = 1;	/* 0x96AC0 */
CVECTOR streetLightColour = { 140, 140, 140 };	/* 0x96C04 */
CVECTOR streetLightColourDim = { 35, 35, 35 };	/* 0x96C08 */
static int debris_unused_96C0C = 0x463232;	/* 0x96C0C: never read; the bytes 50, 50, 70, 0 */
static int debris_unused_96C10 = 0x231919;	/* 0x96C10: never read; the bytes 25, 25, 35, 0 */
int SinTabIndex1 = 10;	/* 0x96C14 */
int SinTabIndex2;	/* 0x96C18 */
int SinTabIndex3 = 5;	/* 0x96C1C */
int WindMagnitude;	/* 0x96C20 */
SVECTOR sun_position = { -32000, -11000, -5000 };	/* 0x96C24 */
SVECTOR moon_position = { -32000, -6000, -5000 };	/* 0x96C2C */
RECT16 lensflare_source = { 1008, 449, 16, 10 };	/* 0x96C34 */
int weather_level;	/* 0x96C3C */
int texture_is_icon;	/* 0x96CD0 */
int SinX;	/* 0x973F0 */
int CosX;	/* 0x973F4 */
int rain_rand;	/* 0x973FC */
static int debris_unused_97400;	/* 0x97400: never read */
int carLightPitchAbs;	/* 0x97404 */
int carLightAngleAbs;	/* 0x97408 */
// NOTE: guess; the unread words at 0x97410, 0x97418, 0x97454 and 0x9747C lie between this
// file's variables and those of other files (cosmetic.c, smashable.c, cars.c), kept here.
static int debris_unused_97410;	/* 0x97410: never read */
int next_debris;	/* 0x97414 */
static int debris_unused_97418;	/* 0x97418: never read */
int numBirds;	/* 0x97420 */
int gNextRainDrop;	/* 0x97428 */
int next_smoke;	/* 0x9742C */
int next_leaf;	/* 0x97430 */
int carLightPitch;	/* 0x97434 */
int carLightAngle;	/* 0x97438 */
int CarLightFadeBack;	/* 0x97440 */
int next_debris_unused;	/* 0x97444 */
int StreakCount1;	/* 0x97448 */
SVECTOR debris_rotvec;	/* 0x9744C */
static int debris_unused_97454;	/* 0x97454: never read */
int LightIndex;	/* 0x97464 */
int CarLightFadeFront;	/* 0x97468 */
SVECTOR leaf_rotvec;	/* 0x9746C */
int NoRainIndoors;	/* 0x97474 */
static int debris_unused_9747C;	/* 0x9747C: never read */
int LightSortCorrect;	/* 0x97480 */
int main_cop_light_pos;	/* 0x97488 */
CELL_OBJECT *ground_debris[16];	/* 0xA5DCC */
short lensflare_buffer[160];	/* 0xB722C */
TEXTURE_DETAILS ok;	/* 0xB736C */
TEXTURE_DETAILS playcam;	/* 0xB737C */
LAMP_STREAK Known_Lamps[21];	/* 0xB738C */
LEAF leaf[50];	/* 0xB7584 */
BIRD birds[4];	/* 0xB7E1C, [A] psx-pc: not used, see flock */
TEXTURE_DETAILS restart;	/* 0xB7EA8 */
TEXTURE_DETAILS movecampos;	/* 0xB7EB8 */
unsigned short leaf_alloc[50];	/* 0xB7EC8 */
TEXTURE_DETAILS choosecar;	/* 0xB7F2C */
short gRainAlloc[180];	/* 0xB8028 */
TEXTURE_DETAILS frameadv;	/* 0xB81B8 */
RAIN_TYPE gRain[180];	/* 0xB81C8 */
TEXTURE_DETAILS incar;	/* 0xB8FD8 */
IMATRIX norot;	/* 0xB8FE8 */
IMATRIX debris_mat;	/* 0xB9008 */
TEXTURE_DETAILS clock;	/* 0xB9028 */
TEXTURE_DETAILS autocam;	/* 0xB9038 */
short debris_alloc[60];	/* 0xB9048 */
TEXTURE_DETAILS editcam;	/* 0xB90C0 */
TEXTURE_DETAILS litter_texture;	/* 0xB90D0 */
TEXTURE_DETAILS drop_texture;	/* 0xB90F0 */
TEXTURE_DETAILS lensflare_texture;	/* 0xB9110 */
TEXTURE_DETAILS head1_texture;	/* 0xB9120 */
TEXTURE_DETAILS flare_texture;	/* 0xB9130 */
TEXTURE_DETAILS digit_texture;	/* 0xB9140 */
TEXTURE_DETAILS jeans_texture;	/* 0xB9150 */
TEXTURE_DETAILS light_texture;	/* 0xB9170 */
TEXTURE_DETAILS debrisTextureInfo;	/* 0xB9180 */
TEXTURE_DETAILS forearm1_texture;	/* 0xB91A0 */
TEXTURE_DETAILS smoke_texture;	/* 0xB91B0 */
TEXTURE_DETAILS light_pool_texture;	/* 0xB91E0 */
TEXTURE_DETAILS sea_texture;	/* 0xB9200 */
TEXTURE_DETAILS cop_texture;	/* 0xB9210 */
TEXTURE_DETAILS chest1_texture;	/* 0xB9220 */
TEXTURE_DETAILS lightref_texture;	/* 0xB9230 */
TEXTURE_DETAILS sun_texture;	/* 0xB9240 */
TEXTURE_DETAILS arm1_texture;	/* 0xB9250 */
TEXTURE_DETAILS debris_texture;	/* 0xB9260 */
TEXTURE_DETAILS collon_texture;	/* 0xB9280 */
TEXTURE_DETAILS pause;	/* 0xB9290 */
SMOKE smoke[80];	/* 0xB92A0 */
TEXTURE_DETAILS lenschan;	/* 0xBABA0 */
TEXTURE_DETAILS delcam;	/* 0xBABB0 */
DEBRIS debris[60];	/* 0xBABC0 */
TEXTURE_DETAILS fixedcam;	/* 0xBB520 */
unsigned short smoke_alloc[80];	/* 0xBB530 */
TRI_POINT debris_rot1[32];	/* 0xBB5D0 */
TRI_POINT debris_rot2[32];	/* 0xBB750 */
TRI_POINT debris_rot3[32];	/* 0xBB8D0 */
TEXTURE_DETAILS save2card;	/* 0xBBA50 */
TEXTURE_DETAILS playpause;	/* 0xBBA60 */
TEXTURE_DETAILS addcam;	/* 0xBBA70 */
IMATRIX leaf_mat;	/* 0xBBA80 */
TRI_POINT leaf_rot[32];	/* 0xBBAA0 */
TEXTURE_DETAILS chasecar;	/* 0xBBC20 */
TRI_POINT litter_rot[32];	/* 0xBBC30 */
TEXTURE_DETAILS movecam;	/* 0xBBDB0 */
TEXTURE_DETAILS lookcar;	/* 0xBBDC0 */
int NewLamp[21];	/* 0xBBDD0 */
TEXTURE_DETAILS bird_texture1;	/* 0xBBE24 */
TEXTURE_DETAILS bird_texture2;	/* 0xBBE34 */

/* [A] psx-pc: the integer GTE operations of the PSX drawing code, with the matrix given. They give
   the PSX results without loading the step's GTE state (ISetRotMatrix, asmmath.c), so the drawing
   does not change the step (docs/psx_render.md). The projection itself is EfxRtps. */

/* the GTE MVMVA sum of one row: (tr << 12) + row * v, 64-bit, then >> 12 when sf is set */
static int FxMac(int tr, const short *row, int vx, int vy, int vz, int sf)
{
	long long mac;

	mac = ((long long)tr << 12) + (long long)row[0] * vx + (long long)row[1] * vy + (long long)row[2] * vz;
	return (int)(sf ? mac >> 12 : mac);
}

/* the GTE IR limit (lm = 0) */
static int FxLimit(int v)
{
	if (v > 0x7FFF)
		return 0x7FFF;
	if (v < -0x8000)
		return -0x8000;
	return v;
}

/* the PsyQ split of a long component, as ApplyRotMatrixLV (asmmath.c) */
static void FxSplitLV(int v, int *hi, int *lo)
{
	if (v < 0)
	{
		*lo = (short)-(-v >> 15);
		*hi = (short)-(-v & 0x7FFF);
	}
	else
	{
		*lo = (short)(v >> 15);
		*hi = (short)(v & 0x7FFF);
	}
}

// [A]
// SetRotMatrix(m) + MatrixRotate(pos) of a drawing function: pos = m * pos (ApplyRotMatrixLV).
void FxMatrixRotate(const IMATRIX *m, IVECTOR *pos)
{
	int hi[3], lo[3];
	int r[3];
	int i;

	FxSplitLV(pos->vx, &hi[0], &lo[0]);
	FxSplitLV(pos->vy, &hi[1], &lo[1]);
	FxSplitLV(pos->vz, &hi[2], &lo[2]);

	for (i = 0; i < 3; i++)
		r[i] = FxMac(0, m->m[i], hi[0], hi[1], hi[2], 1) + FxMac(0, m->m[i], lo[0], lo[1], lo[2], 0) * 8;

	pos->vx = r[0];
	pos->vy = r[1];
	pos->vz = r[2];
}

// [A]
// Apply_Inv_CameraMatrix (asmmath.c, 0x2C564) of a drawing function: gte_ldlvl (16 bits of each
// component), gte_lcir with inv_camera_matrix in the colour matrix (Set_Inv_CameraMatrix) and
// gte_stlvl (the IR registers, limited to a short).
void FxApplyInvCamera(IVECTOR *v)
{
	int x, y, z;

	x = (short)v->vx;
	y = (short)v->vy;
	z = (short)v->vz;

	v->vx = FxLimit(FxMac(0, inv_camera_matrix.m[0], x, y, z, 1));
	v->vy = FxLimit(FxMac(0, inv_camera_matrix.m[1], x, y, z, 1));
	v->vz = FxLimit(FxMac(0, inv_camera_matrix.m[2], x, y, z, 1));
}

// [A]
// gte_SetRotMatrix(m) + gte_ldtr(tx, ty, tz) + gte_ldv0(v) + gte_rt of a drawing function: the
// MAC registers (gte_stlvnl) to out, the IR registers (gte_stsv) to sout; either may be NULL.
void FxRotTrans(const IMATRIX *m, int tx, int ty, int tz, const SVECTOR *v, IVECTOR *out, SVECTOR *sout)
{
	int r[3];

	r[0] = FxMac(tx, m->m[0], v->vx, v->vy, v->vz, 1);
	r[1] = FxMac(ty, m->m[1], v->vx, v->vy, v->vz, 1);
	r[2] = FxMac(tz, m->m[2], v->vx, v->vy, v->vz, 1);

	if (out)
	{
		out->vx = r[0];
		out->vy = r[1];
		out->vz = r[2];
	}

	if (sout)
	{
		sout->vx = (short)FxLimit(r[0]);
		sout->vy = (short)FxLimit(r[1]);
		sout->vz = (short)FxLimit(r[2]);
	}
}

// [A]
// MulMatrix0 of a drawing function: m2 = m0 * m1 (each element limited to a short), without
// making m0 the step's current rotation. m2 may be m1.
void FxMulMatrix0(const IMATRIX *m0, const IMATRIX *m1, IMATRIX *m2)
{
	short r[3][3];
	int i, j;

	for (j = 0; j < 3; j++)
		for (i = 0; i < 3; i++)
			r[i][j] = (short)FxLimit(FxMac(0, m0->m[i], m1->m[0][j], m1->m[1][j], m1->m[2][j], 1));

	memcpy(m2->m, r, sizeof(r));
}

/* [A] psx-pc: the PC drawing of the effects (docs/psx_pc_render.md, wave 2, package E).
   The PSX effect functions keep their game logic (every rand(), the debris / smoke / light trail
   writes) and their integer projection (EfxRtps: the PSX screen xy and z, for the culling, the OT
   indices and the light trails); what they drew becomes a primitive of the frame's effects list
   (EfxAddPoly), its vertices in view space with the float camera of the PC drawing
   (inv_camera_matrix_f, game/testmath.h). The list is drawn through Glide as the PC draws its
   effects (debris.c DisplayEffects / DisplaySortedEffectsList: far fade off, no depth writes for
   the blended ones, the PC ProjectVertex / SetVertexTexCoord, guDrawTriangleWithClip), on the PSX
   textures (SetPsxTexture), after the world of the frame. Its order is the PSX ordering table's:
   the OT index from the highest, within one index the primitive added last first.
   The front light pool of PlacePoolForCar is drawn by sQuad (shadow.c) with view vertices of
   EfxCamView (sQuadSetViews). */

// a vertex of an effect primitive: the PSX screen xy (the integer projection), uv and colour
typedef struct EFX_VERT
{
	short x;
	short y;
	unsigned char u;
	unsigned char v;
	unsigned char r;
	unsigned char g;
	unsigned char b;
	unsigned char pad;
} EFX_VERT;

// EfxAddPoly flags (the PSX primitive's)
#define EFX_SEMITRANS		0x01	// setSemiTrans: the blend of the tpage's ABR
#define EFX_SHADETEX		0x02	// setShadeTex: the texel as it is
#define EFX_TEXTURED		0x04	// POLY_FT* / POLY_GT*: tpage, clut, uv
#define EFX_GOURAUD			0x08	// a colour per vertex, else vertex 0's
#define EFX_DECAL			0x20	// lies on (or at) a surface drawn before: moved towards the eye
#define EFX_NODEPTHTEST		0x40	// not depth tested, sorted by its OT index only
#define EFX_SCREEN			0x80	// a 2D primitive: the PSX screen xy of its vertices, at the depth of its OT index

#define EFX_MAX_PRIMS		2048	// the primitives of a frame (more are not drawn)
#define EFX_MAX_CLIP		8		// the points of a quad clipped by the near plane
#define EFX_NEAR_Z			50.0f	// the near plane of the PC drawing (polydraw.c NEAR_CLIP_Z)
// NOTE: guess: the depth bias of the decals, as polydraw.c DECAL_DEPTH_BIAS (the PC biases its
// lights -90 .. -250, its ground effects -90 .. -768)
#define EFX_DECAL_BIAS		(-256)
#define EFX_SUN_OOW			(1.0f / 65320.0f)	// the PC sun test square (DrawLensFlare)
#define EFX_SUN_TEST_SIZE	4					// half its side: 8 x 8 pixels
#define PSX_GEOM_OFX		256		// SetGeomOffset(256, 120) of the game
#define PSX_GEOM_OFY		120
#define PSX_FIXED_ONE		4096.0f

// the colour combine states of last_state (the PC dr_types.h POLY_TYPES, as polydraw.c)
#define EFX_STATE_FLAT3		0x0
#define EFX_STATE_TEXT3		0x4

// a primitive of the effects list
typedef struct EFX_PRIM
{
	int ot;					// the PSX OT index
	int seq;				// the order it was added in
	int n;					// 3 or 4 vertices, in the PSX order (a quad: 0 1 2 + 1 2 3)
	int flags;
	unsigned short tpage;
	unsigned short clut;
	EFX_VERT v[4];
	float x[4];				// in view space (EFX_SCREEN: unused)
	float y[4];
	float z[4];
	int bias;				// [A] the PC grDepthBiasLevel of the effect (efx_bias), 0 none
} EFX_PRIM;

// [A] psx-pc: the depth bias of the PC lights (its debris.c ShowLight / DisplayLightHaze): the
// street lamp and car light flares -200, the ground haze -250, in Glide w-buffer units
#define EFX_BIAS_LIGHT		(-200)
#define EFX_BIAS_GROUND		(-250)

static int efx_bias;		// [A] the bias of the primitives EfxAddPoly adds (EFX_BIAS_*, 0)

// a point of a primitive being drawn
typedef struct EFX_POINT
{
	float x;
	float y;
	float z;
	float s;
	float t;
	float r;
	float g;
	float b;
} EFX_POINT;

static EFX_PRIM efx_prims[EFX_MAX_PRIMS];
static EFX_PRIM *efx_order[EFX_MAX_PRIMS];
static int efx_count;
static int efx_frame;					// the FrameCnt of the primitives in the list

static IMATRIX efx_rot;					// the integer projection (EfxSetRotMatrix ...)
static int efx_trans[3];

static float efx_cam[3][3];				// the float camera (EfxReadCamera)
static float efx_aspect = 1.0f;			// the x scale of the PSX aspect matrix

static VECTOR4 efx_light_c;				// the light ShowLight drew last (see fx_light_c)
static IVECTOR *efx_light_vec;
static IVECTOR efx_light_ivec;

// [A]
// SetRotMatrix / gte_SetRotMatrix of a drawing function, for EfxRtps (no step GTE state).
void EfxSetRotMatrix(const IMATRIX *m)
{
	efx_rot = *m;
}

// [A]
// gte_ldtr / TransMatrix of a drawing function, for EfxRtps.
void EfxSetTransVector(int x, int y, int z)
{
	efx_trans[0] = x;
	efx_trans[1] = y;
	efx_trans[2] = z;
}

// [A]
// gte_ldv0(v) + gte_rtps + gte_stsxy(out) + gte_stsz: v by the matrix and translation set
// (EfxSetRotMatrix, EfxSetTransVector), projected as the GTE does (the IR limits, SZ 0..65535,
// the division at most 0x1FFFF when sz < scr_z / 2, the screen xy in -1024..1023); returns sz.
// NOTE: the division is H * 0x10000 / SZ rounded, not the GTE's table (unr) method: a result may
// differ from the PSX by one pixel.
int EfxRtps(const SVECTOR *v, EFX_VERT *out)
{
	int ir1;
	int ir2;
	int sz;
	int h;
	int q;
	long long sx;
	long long sy;

	ir1 = FxLimit(FxMac(efx_trans[0], efx_rot.m[0], v->vx, v->vy, v->vz, 1));
	ir2 = FxLimit(FxMac(efx_trans[1], efx_rot.m[1], v->vx, v->vy, v->vz, 1));
	sz = FxMac(efx_trans[2], efx_rot.m[2], v->vx, v->vy, v->vz, 1);

	if (sz < 0)
		sz = 0;
	else if (sz > 0xFFFF)
		sz = 0xFFFF;

	h = scr_z;

	if (sz * 2 > h)
	{
		q = ((h << 17) / sz + 1) >> 1;

		if (q > 0x1FFFF)
			q = 0x1FFFF;
	}
	else
	{
		q = 0x1FFFF;
	}

	sx = (((long long)PSX_GEOM_OFX << 16) + (long long)ir1 * q) >> 16;
	sy = (((long long)PSX_GEOM_OFY << 16) + (long long)ir2 * q) >> 16;

	if (sx < -1024)
		sx = -1024;
	else if (sx > 1023)
		sx = 1023;

	if (sy < -1024)
		sy = -1024;
	else if (sy > 1023)
		sy = 1023;

	out->x = (short)sx;
	out->y = (short)sy;

	return sz;
}

// [A]
// Reads the float camera of the frame (inv_camera_matrix_f, made by BuildWorldMatrix) and the
// x scale of the PSX aspect matrix, which the PSX sprites drawn without the camera (norot, a roll
// about the view axis, screen offsets) do not have.
void EfxReadCamera(void)
{
	int i;
	int j;

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			efx_cam[i][j] = inv_camera_matrix_f.m[j][i];

	efx_aspect = (float)aspect.m[0][0] / PSX_FIXED_ONE;

	if (efx_aspect <= 0.0f)
		efx_aspect = 1.0f;
}

// [A]
// out = camera * (x, y, z): a camera-relative world vector (world - camera_position) in view
// space (MatrixRotate with inv_camera_matrix_f).
void EfxCamView(float x, float y, float z, VECTOR4 *out)
{
	out->vx = efx_cam[0][0] * x + efx_cam[0][1] * y + efx_cam[0][2] * z;
	out->vy = efx_cam[1][0] * x + efx_cam[1][1] * y + efx_cam[1][2] * z;
	out->vz = efx_cam[2][0] * x + efx_cam[2][1] * y + efx_cam[2][2] * z;
	out->vw = 0.0f;
}

// [A]
// out = c + camera * (obj * v): the vertex v of an object with the world matrix obj (NULL: none)
// around its view position c (the PSX matrix was camera x obj).
void EfxCamObjView(const VECTOR4 *c, const IMATRIX *obj, const SVECTOR *v, VECTOR4 *out)
{
	float x;
	float y;
	float z;
	VECTOR4 d;

	x = v->vx;
	y = v->vy;
	z = v->vz;

	if (obj)
	{
		x = (obj->m[0][0] * (float)v->vx + obj->m[0][1] * (float)v->vy + obj->m[0][2] * (float)v->vz) / PSX_FIXED_ONE;
		y = (obj->m[1][0] * (float)v->vx + obj->m[1][1] * (float)v->vy + obj->m[1][2] * (float)v->vz) / PSX_FIXED_ONE;
		z = (obj->m[2][0] * (float)v->vx + obj->m[2][1] * (float)v->vy + obj->m[2][2] * (float)v->vz) / PSX_FIXED_ONE;
	}

	EfxCamView(x, y, z, &d);

	out->vx = c->vx + d.vx;
	out->vy = c->vy + d.vy;
	out->vz = c->vz + d.vz;
	out->vw = 0.0f;
}

// [A]
// out = c + m * v: a corner the PSX offset in its view space by the matrix m (NULL: none) around
// the centre c, for the sprites it drew with norot or a roll about the view axis. That view space
// has the aspect matrix's x scale in the centre only, so the offset's x is taken out of it.
void EfxLocalView(const VECTOR4 *c, const IMATRIX *m, const SVECTOR *v, VECTOR4 *out)
{
	float x;
	float y;
	float z;

	x = v->vx;
	y = v->vy;
	z = v->vz;

	if (m)
	{
		x = (m->m[0][0] * (float)v->vx + m->m[0][1] * (float)v->vy + m->m[0][2] * (float)v->vz) / PSX_FIXED_ONE;
		y = (m->m[1][0] * (float)v->vx + m->m[1][1] * (float)v->vy + m->m[1][2] * (float)v->vz) / PSX_FIXED_ONE;
		z = (m->m[2][0] * (float)v->vx + m->m[2][1] * (float)v->vy + m->m[2][2] * (float)v->vz) / PSX_FIXED_ONE;
	}

	out->vx = c->vx + x / efx_aspect;
	out->vy = c->vy + y;
	out->vz = c->vz + z;
	out->vw = 0.0f;
}

// [A]
// A corner the PSX placed in screen space, dx / dy PSX pixels from the screen point of c: the
// same offset in view space at the depth of c, so the quad keeps its size on the screen.
void EfxScreenView(const VECTOR4 *c, float dx, float dy, VECTOR4 *out)
{
	float k;

	k = c->vz / (float)scr_z;

	out->vx = c->vx + dx * k / efx_aspect;
	out->vy = c->vy + dy * k;
	out->vz = c->vz;
	out->vw = 0.0f;
}

// [A]
// EfxRtps of a camera-relative vertex (the drawing set the camera, translation dummy), and the
// vertex in view space with the float camera.
int EfxRtpsCam(const SVECTOR *v, EFX_VERT *out, VECTOR4 *view)
{
	EfxCamView(v->vx, v->vy, v->vz, view);
	return EfxRtps(v, out);
}

// [A]
// The texture coordinates of a TEXTURE_DETAILS into the 4 vertices of a quad.
void EfxSetQuadUV(EFX_VERT *p, const TEXTURE_DETAILS *tex)
{
	p[0].u = tex->coords.u0;
	p[0].v = tex->coords.v0;
	p[1].u = tex->coords.u1;
	p[1].v = tex->coords.v1;
	p[2].u = tex->coords.u2;
	p[2].v = tex->coords.v2;
	p[3].u = tex->coords.u3;
	p[3].v = tex->coords.v3;
}

// [A]
// Adds a primitive to the effects list of the frame (in place of the PSX addPrim at the OT index
// ot): n 3 or 4 vertices in the PSX order, view their view space positions (NULL with
// EFX_SCREEN). A list left from a frame that was not drawn is dropped.
void EfxAddPoly(int ot, int n, int flags, unsigned short tpage, unsigned short clut, const EFX_VERT *v, const VECTOR4 *view)
{
	EFX_PRIM *p;
	int i;

	if (efx_frame != FrameCnt)
	{
		efx_count = 0;
		efx_frame = FrameCnt;
	}

	if (efx_count >= EFX_MAX_PRIMS)
		return;

	p = &efx_prims[efx_count];

	p->ot = ot;
	p->seq = efx_count;
	p->n = n;
	p->flags = flags;
	p->tpage = tpage;
	p->clut = clut;
	p->bias = efx_bias;

	for (i = 0; i < n; i++)
	{
		p->v[i] = v[i];

		if (view)
		{
			p->x[i] = view[i].vx;
			p->y[i] = view[i].vy;
			p->z[i] = view[i].vz;
		}
		else
		{
			p->x[i] = 0.0f;
			p->y[i] = 0.0f;
			p->z[i] = 0.0f;
		}
	}

	efx_count++;
}

// [A]
// The PC screen position of a PSX screen point (the PSX picture framed as the PC projection
// frames it: VertexRotatePers, DIST).
static void EfxScreenPoint(float px, float py, float *x, float *y)
{
	float scale;

	/* the scale of the PC projection: ooz_table[z] is its scale / z (the window size over 640 and
	   the user's screen_scale, ResetViewport), not screen_scale alone */
	scale = DIST * ooz_table[1] / (float)scr_z;

	*x = (screen_xmid - VERTEX_SNAPPER) + (px - (float)PSX_GEOM_OFX) * scale / efx_aspect;
	*y = (screen_ymid - VERTEX_SNAPPER) + (py - (float)PSX_GEOM_OFY) * scale;
}

// [A]
// Projects a view space point to the screen as the PC effects do (debris.c ProjectVertex): x, y,
// oow, and the texture coordinates over w (SetVertexTexCoord).
// NOTE: not a function in the original: the PC effect draw functions repeat it
static void EfxProjectVertex(GrVertex *out, EFX_POINT *p, int textured)
{
	float scale;

	out->oow = GetOOZ(p->z);
	scale = DIST * out->oow;

	out->x = p->x * scale + screen_xmid - VERTEX_SNAPPER;
	out->y = p->y * scale + screen_ymid - VERTEX_SNAPPER;

	if (textured)
	{
		out->tmuvtx[0].sow = p->s * out->oow;
		out->tmuvtx[0].tow = p->t * out->oow;
	}
}

// [A]
// The part of the polygon in[] (count points, in perimeter order) at or beyond the near plane,
// into out[]; returns its points (0: none).
static int EfxClipNear(EFX_POINT *in, int count, EFX_POINT *out)
{
	EFX_POINT *a;
	EFX_POINT *b;
	EFX_POINT *o;
	float t;
	int num;
	int i;

	num = 0;

	for (i = 0; i < count; i++)
	{
		a = &in[i];
		b = &in[i + 1 == count ? 0 : i + 1];

		if (a->z >= EFX_NEAR_Z)
			out[num++] = *a;

		if ((a->z >= EFX_NEAR_Z) != (b->z >= EFX_NEAR_Z))
		{
			t = (EFX_NEAR_Z - a->z) / (b->z - a->z);
			o = &out[num++];

			o->x = a->x + (b->x - a->x) * t;
			o->y = a->y + (b->y - a->y) * t;
			o->z = EFX_NEAR_Z;
			o->s = a->s + (b->s - a->s) * t;
			o->t = a->t + (b->t - a->t) * t;
			o->r = a->r + (b->r - a->r) * t;
			o->g = a->g + (b->g - a->g) * t;
			o->b = a->b + (b->b - a->b) * t;
		}
	}

	return num;
}

// [A]
// The colour combine of the effects, as polydraw.c sets it (the same last_state values): the
// iterated colour, or texture * iterated colour with the PC alpha test.
static void EfxSetColorCombine(int textured)
{
	if (textured)
	{
		if (last_state != EFX_STATE_TEXT3)
		{
			grColorCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE);
			grAlphaCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_ONE, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXTRUE);
			grAlphaTestFunction(GR_CMP_GREATER);
			last_state = EFX_STATE_TEXT3;
		}
	}
	else
	{
		if (last_state != EFX_STATE_FLAT3)
		{
			grColorCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
			grAlphaCombine(GR_COMBINE_FUNCTION_LOCAL, GR_COMBINE_FACTOR_ZERO, GR_COMBINE_LOCAL_CONSTANT, GR_COMBINE_OTHER_CONSTANT, FXFALSE);
			last_state = EFX_STATE_FLAT3;
		}
	}
}

// [A]
// The blend of a PSX primitive as polydraw.c SetTransparency sets it (the same last_trans_on
// values): none unless semi-transparent, then by the ABR of the tpage: 0 B/2 + F/2 (TRANS_HALF),
// 1 B + F (3, additive), 2 B - F (2, the PC subtractive B * (1 - F)), 3 B + F/4 (TRANS_QUARTER:
// additive, the colour a quarter). Returns the PC transparency.
static int EfxSetTransparency(int flags, int tpage)
{
	int trans;

	trans = 0;

	if (flags & EFX_SEMITRANS)
	{
		switch ((tpage >> 5) & 3)
		{
			case 0:
				trans = TRANS_HALF;
				break;
			case 1:
				trans = 3;
				break;
			case 2:
				trans = 2;
				break;
			default:
				trans = TRANS_QUARTER;
				break;
		}
	}

	if (last_trans_on != trans)
	{
		switch (trans)
		{
			case 0:
				grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
			case 2:
				grAlphaBlendFunction(GR_BLEND_ZERO, GR_BLEND_ONE_MINUS_SRC_COLOR, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
			case 3:
			case TRANS_QUARTER:
				grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
			case TRANS_HALF:
				grAlphaBlendFunction(GR_BLEND_SRC_ALPHA, GR_BLEND_ONE_MINUS_SRC_ALPHA, GR_BLEND_ONE, GR_BLEND_ZERO);
				break;
		}

		last_trans_on = trans;
	}

	return trans;
}

// [A]
// Draws a primitive of the effects list through Glide: the PSX colours (textured 128 = 1.0, as
// polydraw.c), the texture of its tpage and CLUT, its blend, the near clip, the PC projection,
// triangles as a fan. Depth: tested (but EFX_NODEPTHTEST; EFX_SCREEN at the depth of its OT
// index), written only by the opaque ones; EFX_DECAL biased towards the eye. Effects at or beyond ooz_far_clip are not drawn
// (the PC: DisplaySmoke ...).
static void EfxDrawPrim(EFX_PRIM *p)
{
	static const int quad_order[4] = { 0, 1, 3, 2 };

	EFX_POINT in[4];
	EFX_POINT pts[EFX_MAX_CLIP];
	GrVertex gv[EFX_MAX_CLIP];
	EFX_VERT *c;
	int textured;
	int trans;
	int count;
	int k;
	int i;
	int far_count;
	int iz;
	float scale;

	memset(gv, 0, sizeof(gv));

	textured = (p->flags & EFX_TEXTURED) != 0;
	scale = textured ? 2.0f : 1.0f;
	far_count = 0;

	for (i = 0; i < p->n; i++)
	{
		k = (p->n == 4) ? quad_order[i] : i;
		c = (p->flags & EFX_GOURAUD) ? &p->v[k] : &p->v[0];

		in[i].x = p->x[k];
		in[i].y = p->y[k];
		in[i].z = p->z[k];
		in[i].s = (float)p->v[k].u;
		in[i].t = (float)p->v[k].v;

		if (textured && (p->flags & EFX_SHADETEX))
		{
			in[i].r = 255.0f;
			in[i].g = 255.0f;
			in[i].b = 255.0f;
		}
		else
		{
			in[i].r = (float)c->r * scale;
			in[i].g = (float)c->g * scale;
			in[i].b = (float)c->b * scale;

			if (in[i].r > 255.0f)
				in[i].r = 255.0f;
			if (in[i].g > 255.0f)
				in[i].g = 255.0f;
			if (in[i].b > 255.0f)
				in[i].b = 255.0f;
		}

		if (in[i].z >= (float)ooz_far_clip)
			far_count++;
	}

	// NOTE: [A] psx-pc: with the bilinear filter the texture coordinates go half a texel in from the
	// edges of the primitive's texels, so the filter does not take the next picture of the page
	// (the lens flares, the lights: the PSX pages hold many)
	if (textured && gBilinearFiltering)
	{
		float smin, smax, tmin, tmax;

		smin = smax = in[0].s;
		tmin = tmax = in[0].t;

		for (i = 1; i < p->n; i++)
		{
			if (in[i].s < smin) smin = in[i].s;
			if (in[i].s > smax) smax = in[i].s;
			if (in[i].t < tmin) tmin = in[i].t;
			if (in[i].t > tmax) tmax = in[i].t;
		}

		for (i = 0; i < p->n; i++)
		{
			if (smax > smin)
				in[i].s += in[i].s == smin ? 0.5f : (in[i].s == smax ? -0.5f : 0.0f);

			if (tmax > tmin)
				in[i].t += in[i].t == tmin ? 0.5f : (in[i].t == tmax ? -0.5f : 0.0f);
		}
	}

	if (p->flags & EFX_SCREEN)
	{
		/* the depth of its OT index (the PSX OT index of a primitive is its screen z / 8), so the
		   world nearer than that covers it, as the PSX drew that over it: the haze of the
		   lightning (the far end of the OT) lights the sky only, the lens flare is over all */
		iz = p->ot * 8;

		if (iz < 1)
			iz = 1;
		else if (iz >= OOZ_TABLE_SIZE)
			iz = OOZ_TABLE_SIZE - 1;

		count = p->n;

		for (i = 0; i < count; i++)
		{
			k = (p->n == 4) ? quad_order[i] : i;
			pts[i] = in[i];
			EfxScreenPoint((float)p->v[k].x, (float)p->v[k].y, &gv[i].x, &gv[i].y);
			gv[i].oow = ooz_table[iz];

			if (textured)
			{
				gv[i].tmuvtx[0].sow = pts[i].s * gv[i].oow;
				gv[i].tmuvtx[0].tow = pts[i].t * gv[i].oow;
			}
		}
	}
	else
	{
		if (far_count == p->n)
			return;

		count = EfxClipNear(in, p->n, pts);

		if (count < 3)
			return;

		for (i = 0; i < count; i++)
			EfxProjectVertex(&gv[i], &pts[i], textured);
	}

	EfxSetColorCombine(textured);

	if (textured)
		SetPsxTexture(p->tpage, p->clut);

	trans = EfxSetTransparency(p->flags, p->tpage);

	for (i = 0; i < count; i++)
	{
		if (trans == TRANS_QUARTER)
		{
			pts[i].r *= 0.25f;
			pts[i].g *= 0.25f;
			pts[i].b *= 0.25f;
		}

		gv[i].r = pts[i].r;
		gv[i].g = pts[i].g;
		gv[i].b = pts[i].b;
		gv[i].a = (trans == TRANS_HALF) ? 128.0f : 0.0f;
	}

	EnableDepthMask(trans == 0 && (p->flags & (EFX_DECAL | EFX_NODEPTHTEST | EFX_SCREEN)) == 0);

	if (p->flags & EFX_NODEPTHTEST)
		grDepthBufferFunction(GR_CMP_ALWAYS);

	if (p->bias != 0 && (p->flags & EFX_SCREEN) == 0)
	{
		// NOTE: [A] psx-pc: the PC lights' bias as the 3dfx w-buffer took it: added to the 16 bit
		// floating point w (12 bit mantissa), so it moves the polygon a share of its distance
		// (bias / 4096 of the octave; / 6144 taken as the mean), not a fixed z as the PC's D3D path
		// and glide_gl (negative levels x 0.03846 in z units) do; the lamp post around a light
		// would cut it with a fixed few units
		float zmin;
		float level;

		zmin = pts[0].z;

		for (i = 1; i < count; i++)
			if (pts[i].z < zmin)
				zmin = pts[i].z;

		level = zmin * (float)p->bias / 6144.0f / 0.03846f;

		if (level < -32767.0f)
			level = -32767.0f;

		grDepthBiasLevel((FxI16)level);
	}
	else if (p->flags & EFX_DECAL)
		grDepthBiasLevel(EFX_DECAL_BIAS);

	for (i = 1; i + 1 < count; i++)
		guDrawTriangleWithClip(&gv[0], &gv[i], &gv[i + 1]);

	if (p->bias != 0 || (p->flags & EFX_DECAL))
		grDepthBiasLevel(0);

	if (p->flags & EFX_NODEPTHTEST)
		grDepthBufferFunction(GR_CMP_LEQUAL);
}

// [A]
// The order of the PSX ordering table: the highest OT index first; within one, the primitive
// added last first (addPrim links at the head).
static int EfxCompare(const void *a, const void *b)
{
	const EFX_PRIM *pa = *(const EFX_PRIM * const *)a;
	const EFX_PRIM *pb = *(const EFX_PRIM * const *)b;

	if (pa->ot != pb->ot)
		return pa->ot > pb->ot ? -1 : 1;

	return pa->seq > pb->seq ? -1 : (pa->seq < pb->seq ? 1 : 0);
}

// [0x4ac59f] [D] [A]
// Empties the lists of lights added each frame.
// NOTE: [A] psx-pc: the effects list of the PSX effects (EfxAddPoly); the PC lists of its own
// lights are not kept.
void StartOfEffectsFrame(void)
{
	efx_count = 0;
	efx_frame = FrameCnt;
#if 0 // the PC lists
	num_light_flares = 0;
	num_traffic_lights = 0;
	num_brake_lights = 0;
	smoke_table = NULL;
	lights = lights_array;
	tlights = tlights_array;
	brake_lights = brake_lights_array;
	light_flares = light_flares_array;
#endif
}

// [0x4ac6fa] [D] [A]
// Draws the depth sorted smoke and lights (smoke_table, see DrawSmokeEffects), additive.
// NOTE: [A] psx-pc: the effects list of the frame (EfxAddPoly) in the order of the PSX ordering
// table (EfxCompare), each primitive with its own PSX blend and texture (EfxDrawPrim) in place of
// the PC's additive smoke_table; the depth mask is put back after it. last_state /
// last_trans_on are left as polydraw.c reads them.
void DisplaySortedEffectsList(void)
{
	int depth_mask;
	int i;

	if (efx_frame != FrameCnt)
		efx_count = 0;

	if (efx_count == 0 || !glide_active)
		return;

	for (i = 0; i < efx_count; i++)
		efx_order[i] = &efx_prims[i];

	qsort(efx_order, efx_count, sizeof(efx_order[0]), EfxCompare);

	depth_mask = EnableDepthMask(0);

	for (i = 0; i < efx_count; i++)
		EfxDrawPrim(efx_order[i]);

	EnableDepthMask(depth_mask);
#if 0 // the PC smoke_table
	SMOKE *sm;
	int depth_mask;
	int flags;

	if (last_state != TEXT3)
	{
		grColorCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE);
		last_state = TEXT3;
	}

	if (last_trans_on != 3)
	{
		grAlphaBlendFunction(GR_BLEND_ONE, GR_BLEND_ONE, GR_BLEND_ZERO, GR_BLEND_ZERO);
		last_trans_on = 3;
	}

	depth_mask = EnableDepthMask(0);

	for (sm = smoke_table; sm; sm = sm->next)
	{
		flags = sm->flags;

		if (flags & SMOKE_SMOKE)
			DisplaySmoke(sm);
		else if (flags & SMOKE_LIGHTFLARE)
			DrawLightFlare((SMOKE_LIGHT *)sm);
		else if (flags & SMOKE_HAZE)
			DrawLightHaze((SMOKE_LIGHT *)sm);
		else if (flags & SMOKE_BACK_INDICATOR)
			DrawBackIndicatorLight((SMOKE_LIGHT *)sm);
		else if (flags & SMOKE_REVERSE_LIGHT)
			DrawReverseLight((SMOKE_LIGHT *)sm);
		else if (flags & SMOKE_BRAKE_LIGHT)
			DrawBrakeLight((SMOKE_LIGHT *)sm);
		else if (flags & SMOKE_FRONT_INDICATOR)
			DrawFrontIndicatorLight((SMOKE_LIGHT *)sm);
		else if (flags & SMOKE_SPARK)
			DisplaySpark(sm);
		else if (flags & SMOKE_WATER)
			DisplayWater(sm);
		else if (flags & SMOKE_FLAME)
			DisplayFlame(sm);
	}

	EnableDepthMask(depth_mask);

	lastcameraview = cameraview;
#endif
}

// [0x4ac666] [D] [A]
// NOTE: [A] no fade to far_clip: effects go on to ooz_far_clip and searchlights are at the sky's depth
// NOTE: [A] psx-pc: draws the effects list of the frame (DisplaySortedEffectsList) between
// SetFarFade(0) and SetFarFade(1), as the PC, and empties it (StartOfEffectsFrame). The PSX moves
// and draws its effects in HandleDebris, which calls this at its end; the leaves, birds, debris
// and smoke are in the list (the PSX draws them into the OT). No palette (SwapPalette), fog or
// spotlights (the PSX has none of these), no MoveHubcap (HandleDebris calls it).
void DisplayEffects(void)
{
	if (glide_active)
	{
		SetFarFade(0);
		DisplaySortedEffectsList();
		SetFarFade(1);
	}

	StartOfEffectsFrame();
#if 0 // the PC
	SwapPalette(0);

	if (last_state != TEXT3)
	{
		grColorCombine(GR_COMBINE_FUNCTION_SCALE_OTHER, GR_COMBINE_FACTOR_LOCAL, GR_COMBINE_LOCAL_ITERATED, GR_COMBINE_OTHER_TEXTURE, FXFALSE);
		last_state = TEXT3;
	}

	if (gDoDebris)
		MoveHubcap(1);

	CurrentRotationMatrix = &inv_camera_matrix;

	SetFarFade(0);

	DisplayLeaves();
	DisplayBirds();
	DisplayDebris();
	DisplaySmokeEffects();

	if (do_fogging)
		grFogMode(GR_FOG_DISABLE);

	DisplaySortedEffectsList();
	DrawSpotLights();

	if (do_fogging)
		grFogMode(GR_FOG_WITH_TABLE);

	SetFarFade(1);
#endif
}

// [A]
// The sun test of the PC DrawLensFlare: how many pixels of an 8 x 8 square at the sun (its PSX
// screen point px, py), at the far end of the depth buffer, pass the depth test of the world drawn
// so far (grSstPerfStats). Drawn black and additive, without writing the depth, far fade off.
static int EfxSunPixels(int px, int py)
{
	GrSstPerfStats_t stats;
	GrVertex a;
	GrVertex b;
	GrVertex c;
	float x;
	float y;
	int depth_mask;

	if (!glide_active)
		return 0;

	EfxScreenPoint((float)px, (float)py, &x, &y);

	SetFarFade(0);
	EfxSetColorCombine(0);
	EfxSetTransparency(EFX_SEMITRANS, 0x20);
	depth_mask = EnableDepthMask(0);

	memset(&a, 0, sizeof(a));
	memset(&b, 0, sizeof(b));
	memset(&c, 0, sizeof(c));

	a.x = x + EFX_SUN_TEST_SIZE;
	a.y = y - EFX_SUN_TEST_SIZE;
	b.x = x - EFX_SUN_TEST_SIZE;
	b.y = y + EFX_SUN_TEST_SIZE;
	c.x = b.x;
	c.y = a.y;
	a.oow = EFX_SUN_OOW;
	b.oow = EFX_SUN_OOW;
	c.oow = EFX_SUN_OOW;

	grSstResetPerfStats();

	guDrawTriangleWithClip(&a, &b, &c);

	c.x = x + EFX_SUN_TEST_SIZE;
	c.y = y + EFX_SUN_TEST_SIZE;

	guDrawTriangleWithClip(&a, &b, &c);

	grSstIdle();
	grSstPerfStats(&stats);

	EnableDepthMask(depth_mask);
	SetFarFade(1);

	return (int)stats.pixelsOut;
}

// [0x40BAC] [D] [A]
// NOTE: the rear pool colour is stored as (r, b, g) >> 1, as in the original.
// NOTE: [A] psx-pc: the GTE work is FxMatrixRotate / FxRotTrans and the integer projection
// (EfxRtps, no step GTE state); spolys and primptr (the primitive buffer) are not kept.
// NOTE: [A] psx-pc: the rear pool is drawn by the PC effects drawing: its ground points in view
// space with the float camera of the PC drawing (EfxRtpsCam), a decal of the effects list
// (EfxAddPoly, DisplayEffects); the integer projection (EfxRtps) stays for the culling and the
// OT index. The front pool is drawn by sQuad (shadow.c) with the view vertices of its points
// (EfxCamView, sQuadSetViews); the rotation and translation the PSX loaded for it (inv_camera_matrix,
// then fixedMeshMatrix per quad) are not loaded, sQuad works on the points already turned.
// NOTE: [A] psx-pc: the front pool is dimmer at dawn and dusk, as on the PC (DimCarPool).
int PlacePoolForCar(int id, CVECTOR *col, int front)
{
	int inCar;
	int poolMode;
	int numPoints;
	CAR_DATA *cp;
	int pointCount;
	IVECTOR *point;
	SVECTOR *outPoint;
	int midHeight;
	int groundHeight;
	int i;
	int quad;
	unsigned char *indices;
	short lightLevel;
	SVECTOR points[27];
	SVECTOR sout[27];
	IVECTOR s1[12];
	IVECTOR averagepos;
	IVECTOR mid_position;
	IVECTOR toss;
	EFX_VERT p[4];
	VECTOR4 view[4];
	VECTOR4 poolView[POOL_FRONT_POINTS];
	int z;

	inCar = 0;
	poolMode = 0;
	cp = &car_data[id];

	if (cameraview == 2)
		inCar = (id == CameraCar);

	if (front != 0)
	{
		s1[0].vx = 200;
		s1[1].vx = -600;
		s1[2].vx = -30;
		s1[3].vx = -210;
		s1[4].vx = 600;
		s1[5].vx = -200;
		s1[6].vx = 210;
		s1[7].vx = 30;
		s1[8].vx = -120;
		s1[9].vx = -120;
		s1[10].vx = 120;
		s1[11].vx = 120;

		s1[2].vz = -550;
		s1[3].vz = -550;
		s1[6].vz = -550;
		s1[7].vz = -550;

		if (inCar)
		{
			s1[0].vz = -1650;
			s1[1].vz = -1650;
			s1[4].vz = -1650;
			s1[5].vz = -1650;
			s1[8].vz = -2650;
			s1[10].vz = -2650;
			s1[9].vz = -540;
			s1[11].vz = -540;
			LightSortCorrect = -800;
		}
		else
		{
			s1[0].vz = -2150;
			s1[1].vz = -2150;
			s1[4].vz = -2150;
			s1[5].vz = -2150;
			s1[8].vz = -2250;
			s1[10].vz = -2250;
			s1[9].vz = -550;
			s1[11].vz = -550;
			LightSortCorrect = -90;
		}

		poolMode = 3;
	}
	else
	{
		s1[0].vx = -300;
		s1[0].vz = 750;
		s1[1].vx = 300;
		s1[1].vz = 750;
		s1[2].vx = -300;
		s1[2].vz = 450;
		s1[3].vx = 300;
		s1[3].vz = 450;
	}

	averagepos.vx = 0;
	averagepos.vz = 0;

	mid_position.vx = 0;
	mid_position.vy = 0;
	mid_position.vz = -500;
	FxMatrixRotate(&drawCarMat[id], &mid_position);
	mid_position.vx += cp->location.vx;
	mid_position.vz += cp->location.vz;
	midHeight = -MapHeight(&mid_position);

	/* the ground points; one far above or below the pool centre gets the centre height */
	numPoints = (poolMode == 3) ? POOL_FRONT_POINTS : POOL_REAR_POINTS;
	point = s1;
	outPoint = points;

	for (pointCount = 0; pointCount < numPoints; pointCount++, point++, outPoint++)
	{
		point->vy = 0;
		FxMatrixRotate(&drawCarMat[id], point);

		toss.vx = point->vx + cp->location.vx;
		toss.vz = point->vz + cp->location.vz;

		outPoint->vx = toss.vx - camera_position.vx;
		outPoint->vz = toss.vz - camera_position.vz;

		averagepos.vx += outPoint->vx;
		averagepos.vz += outPoint->vz;

		groundHeight = -MapHeight(&toss);

		if (groundHeight - midHeight > POOL_MAX_STEP || midHeight - groundHeight > POOL_MAX_STEP)
			groundHeight = midHeight;

		outPoint->vy = groundHeight - camera_position.vy;
	}

	EfxReadCamera();
	EfxSetRotMatrix(&inv_camera_matrix);
	EfxSetTransVector(dummy.vx, dummy.vy, dummy.vz);

	if (poolMode != 0)
	{
		for (i = 0; i < POOL_FRONT_POINTS; i++)
		{
			FxRotTrans(&inv_camera_matrix, dummy.vx, dummy.vy, dummy.vz, &points[i], NULL, &sout[i]);
			EfxCamView(points[i].vx, points[i].vy, points[i].vz, &poolView[i]);
		}

		/* [A] psx-pc: the float view vertices of sout[] for sQuad */
		sQuadSetViews(sout, poolView, POOL_FRONT_POINTS);

		indices = (unsigned char *)PoolPrimData;

		for (quad = 0; quad < POOL_FRONT_QUADS; quad++, indices += 4)
		{
			lightLevel = (quad & 2) ? (unsigned char)LeftLight : (unsigned char)RightLight;
			light_col = DimCarPool((lightLevel * 4 + lightLevel) * 16);	/* [A] psx-pc: dimmer at dawn and dusk */

			if (light_col == 0)
				continue;

			if (quad & 1)
				sQuad(&sout[indices[0]], &sout[indices[2]], &sout[indices[3]], &sout[indices[1]]);
			else
				sQuad(&sout[indices[1]], &sout[indices[3]], &sout[indices[2]], &sout[indices[0]]);
		}

		sQuadSetViews(NULL, NULL, 0);
	}
	else
	{
		EfxRtpsCam(&points[0], &p[0], &view[0]);
		EfxRtpsCam(&points[1], &p[1], &view[1]);
		z = EfxRtpsCam(&points[2], &p[2], &view[2]);

		EfxSetQuadUV(p, &light_pool_texture);

		p[0].r = col->r >> 1;
		p[0].g = col->b >> 1;
		p[0].b = col->g >> 1;

		if (z > 40)
			z -= 40;

		if (z >= 50)
		{
			EfxRtpsCam(&points[3], &p[3], &view[3]);
			EfxAddPoly(z >> 3, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_DECAL, light_pool_texture.tpageid | 0x20, light_pool_texture.clutid, p, view);
		}
	}

	LightSortCorrect = LIGHT_SORT_DEFAULT;
	return LIGHT_SORT_DEFAULT;
#if 0 // the PSX primitives
	int inCar;
	int poolMode;
	int numPoints;
	CAR_DATA *cp;
	int pointCount;
	IVECTOR *point;
	SVECTOR *outPoint;
	int midHeight;
	int groundHeight;
	POLY_FT4 *poly;
	int i;
	int quad;
	unsigned char *indices;
	short lightLevel;
	SVECTOR points[27];
	SVECTOR sout[27];
	IVECTOR s1[12];
	IVECTOR averagepos;
	IVECTOR mid_position;
	IVECTOR toss;
	int z;

	inCar = 0;
	poolMode = 0;
	cp = &car_data[id];

	if (cameraview == 2)
		inCar = (id == CameraCar);

	if (front != 0)
	{
		s1[0].vx = 200;
		s1[1].vx = -600;
		s1[2].vx = -30;
		s1[3].vx = -210;
		s1[4].vx = 600;
		s1[5].vx = -200;
		s1[6].vx = 210;
		s1[7].vx = 30;
		s1[8].vx = -120;
		s1[9].vx = -120;
		s1[10].vx = 120;
		s1[11].vx = 120;

		s1[2].vz = -550;
		s1[3].vz = -550;
		s1[6].vz = -550;
		s1[7].vz = -550;

		if (inCar)
		{
			s1[0].vz = -1650;
			s1[1].vz = -1650;
			s1[4].vz = -1650;
			s1[5].vz = -1650;
			s1[8].vz = -2650;
			s1[10].vz = -2650;
			s1[9].vz = -540;
			s1[11].vz = -540;
			LightSortCorrect = -800;
		}
		else
		{
			s1[0].vz = -2150;
			s1[1].vz = -2150;
			s1[4].vz = -2150;
			s1[5].vz = -2150;
			s1[8].vz = -2250;
			s1[10].vz = -2250;
			s1[9].vz = -550;
			s1[11].vz = -550;
			LightSortCorrect = -90;
		}

		poolMode = 3;
	}
	else
	{
		s1[0].vx = -300;
		s1[0].vz = 750;
		s1[1].vx = 300;
		s1[1].vz = 750;
		s1[2].vx = -300;
		s1[2].vz = 450;
		s1[3].vx = 300;
		s1[3].vz = 450;
	}

	ISetRotMatrix(&drawCarMat[id]);

	averagepos.vx = 0;
	averagepos.vz = 0;

	mid_position.vx = 0;
	mid_position.vy = 0;
	mid_position.vz = -500;
	IMatrixRotate(&mid_position);
	mid_position.vx += cp->location.vx;
	mid_position.vz += cp->location.vz;
	midHeight = -MapHeight(&mid_position);

	/* the ground points; one far above or below the pool centre gets the centre height */
	numPoints = (poolMode == 3) ? POOL_FRONT_POINTS : POOL_REAR_POINTS;
	point = s1;
	outPoint = points;

	for (pointCount = 0; pointCount < numPoints; pointCount++, point++, outPoint++)
	{
		point->vy = 0;
		IMatrixRotate(point);

		toss.vx = point->vx + cp->location.vx;
		toss.vz = point->vz + cp->location.vz;

		outPoint->vx = toss.vx - camera_position.vx;
		outPoint->vz = toss.vz - camera_position.vz;

		averagepos.vx += outPoint->vx;
		averagepos.vz += outPoint->vz;

		groundHeight = -MapHeight(&toss);

		if (groundHeight - midHeight > POOL_MAX_STEP || midHeight - groundHeight > POOL_MAX_STEP)
			groundHeight = midHeight;

		outPoint->vy = groundHeight - camera_position.vy;
	}

	ISetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	if (poolMode != 0)
	{
		for (i = 0; i < POOL_FRONT_POINTS; i++)
		{
			gte_ldv0(&points[i]);
			gte_rt();
			gte_stsv(&sout[i]);
		}

		indices = (unsigned char *)PoolPrimData;

		for (quad = 0; quad < POOL_FRONT_QUADS; quad++, indices += 4)
		{
			spolys = (POLY_F3 *)current->primptr;

			ISetRotMatrix(&fixedMeshMatrix);
			gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

			lightLevel = (quad & 2) ? (unsigned char)LeftLight : (unsigned char)RightLight;
			light_col = (lightLevel * 4 + lightLevel) * 16;

			if (light_col == 0)
				continue;

			if (quad & 1)
				sQuad(&sout[indices[0]], &sout[indices[2]], &sout[indices[3]], &sout[indices[1]]);
			else
				sQuad(&sout[indices[1]], &sout[indices[3]], &sout[indices[2]], &sout[indices[0]]);

			current->primptr = (char *)spolys;
		}
	}
	else
	{
		gte_ldv3(&points[0], &points[1], &points[2]);
		gte_rtpt();

		poly = (POLY_FT4 *)current->primptr;

		poly->u0 = light_pool_texture.coords.u0;
		poly->v0 = light_pool_texture.coords.v0;
		poly->u1 = light_pool_texture.coords.u1;
		poly->v1 = light_pool_texture.coords.v1;
		poly->u2 = light_pool_texture.coords.u2;
		poly->v2 = light_pool_texture.coords.v2;
		poly->u3 = light_pool_texture.coords.u3;
		poly->v3 = light_pool_texture.coords.v3;

		setPolyFT4(poly);
		setSemiTrans(poly, 1);

		poly->r0 = col->r >> 1;
		poly->g0 = col->b >> 1;
		poly->b0 = col->g >> 1;

		gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
		gte_stsz(&z);

		if (z > 40)
			z -= 40;

		if (z >= 50)
		{
			gte_ldv0(&points[3]);
			gte_rtps();

			poly->tpage = light_pool_texture.tpageid | 0x20;
			poly->clut = light_pool_texture.clutid;

			addPrim(&current->ot[z >> 3], poly);
			current->primptr += sizeof(POLY_FT4);

			gte_stsxy(&poly->x3);
		}
	}

	LightSortCorrect = LIGHT_SORT_DEFAULT;
	return LIGHT_SORT_DEFAULT;
#endif
	return 0;
}

// [0x412D4] [D]
// NOTE: the return value is a leftover register (callers ignore it): pauseflag when
// paused, the failed AllocateSmoke result, else -1.
int AddWater(int id, short height, int lastSplash)
{
	int count;
	int i;
	int num;
	CAR_DATA *cp;
	SMOKE *mysmoke;
	IVECTOR pos;
	ROUTE_DATA route;

	if (pauseflag != 0)
		return pauseflag;

	count = (lastSplash != 0) ? 20 : 15;

	for (i = count - 1; i != -1; i--)
	{
		pos.vx = (rand() & 0x1FF) - 256;

		if (lastSplash != 0)
			pos.vz = rand() % 1024 - 512;
		else
			pos.vz = (rand() & 0x400) - 512;

		ISetRotMatrix(&drawCarMat[id]);
		IMatrixRotate(&pos);

		cp = &car_data[id];
		pos.vy = -height;
		pos.vx += cp->location.vx;
		pos.vz += cp->location.vz;

		num = AllocateSmoke();
		if (num < 0)
			return num;

		if (lastSplash != 0)
		{
			/* the last splash spreads water only on the road */
			if (ROADS_GetRouteData(pos.vx, pos.vz, &route) == 0 || (modelpointers[route.type]->shape_flags & 0x80) == 0)
				continue;

			mysmoke = &smoke[num];
			mysmoke->position = pos;
			mysmoke->flags = SMOKE_FLAG_WATER | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
			mysmoke->transparency = 200;
			mysmoke->t_step = (rand() & 7) + 5;
			mysmoke->start_w = 300;
			mysmoke->final_w = 700;
			mysmoke->step = 10;
			mysmoke->life = 100;
		}
		else
		{
			mysmoke = &smoke[num];
			mysmoke->position = pos;
			mysmoke->flags = SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
			mysmoke->transparency = 200;
			mysmoke->t_step = (rand() & 0xF) + 10;
			mysmoke->start_w = 100;
			mysmoke->step = 10;
			mysmoke->life = 50;
			mysmoke->final_w = 200;
		}
	}

	return -1;
}

// [A]
// NOTE: psx-pc: the birds of the flock (the PSX birds[4], larger)
static BIRD flock[MAX_FLOCK];

// [0x4157C] [D] [A]
// NOTE: the return value is a leftover register (callers ignore it).
// NOTE: [A] psx-pc: as in REDRIVER2: up to 8 birds, they rise faster, live longer and do not flap together. No
// new flock while a bird of the last one is there (the PSX looked at the first bird only).
int CreateBirds(IVECTOR *position, int count)
{
	BIRD *bird;
	int i;

	count++;
	if (count >= MAX_FLOCK)
		count = MAX_FLOCK;

	for (i = 0; i < numBirds; i++)
	{
		if (flock[i].life > 0)
			return flock[i].life;
	}

	numBirds = count;

	bird = flock;
	for (i = count - 1; i != -1; i--, bird++)
	{
		bird->position.vx = position->vx - 32 + (rand() & 0x3F);
		bird->position.vy = position->vy - 32 + (rand() & 0x3F);
		bird->position.vz = position->vz - 32 + (rand() & 0x3F);
		bird->direction.vx = (rand() & 0x3F) - 32;
		bird->direction.vy = -10 - (rand() & 0xF);
		bird->direction.vz = (rand() & 0x3F) - 32;
		bird->life = BIRD_LIFE;
		bird->step = rand() & 7;
	}

	return (count != 0) ? -1 : 0;
}

// [0x41690] [D] [A]
// NOTE: [A] psx-pc: the PC effects drawing: the GTE work is FxApplyInvCamera and the integer
// projection (EfxRtps: the culling and the OT index); the POLY_FT4 is a quad of the effects list
// (EfxAddPoly, DisplayEffects) at the same OT index, around the bird's position in view space
// with the float camera (EfxCamView, EfxLocalView).
// NOTE: [A] psx-pc: the PSX ended the flock when a bird was nearer than BIRD_NEAR_Z or behind the camera (so at
// once in the in-car view), and a bird not drawn did not move. Here they fly on unseen, and each one goes
// alone when it is far. They do not move or go in a pause (the PSX did not test it) and in the rear view
// mirror (drawn paused), and are darker at night, as in REDRIVER2.
void DisplayBirds(void)
{
	BIRD *bird;
	int i;
	short w;
	short h;
	TEXTURE_DETAILS *tex;
	IVECTOR v;
	SVECTOR verts[4];
	EFX_VERT p[4];
	VECTOR4 c;
	VECTOR4 view[4];
	int k;
	int z;
	int step;

	EfxReadCamera();

	bird = flock;
	for (i = numBirds - 1; i != -1; i--, bird++)
	{
		if (bird->life <= 0)
			continue;

		v.vx = bird->position.vx - camera_position.vx;
		v.vy = bird->position.vy - camera_position.vy;
		v.vz = bird->position.vz - camera_position.vz;

		if (ABS(v.vx) > BIRD_FAR || ABS(v.vz) > BIRD_FAR)
		{
			if (pauseflag == 0)
				bird->life = 0;

			continue;
		}

		step = bird->step;

		EfxCamView((short)v.vx, (short)v.vy, (short)v.vz, &c);
		FxApplyInvCamera(&v);

		EfxSetTransVector(v.vx, v.vy, v.vz);
		EfxSetRotMatrix(&norot);

		if (pauseflag == 0)
		{
			bird->position.vx += bird->direction.vx;
			bird->position.vy += bird->direction.vy;
			bird->position.vz += bird->direction.vz;

			bird->step--;
			if (bird->step == -1)
				bird->step = BIRD_FRAMES;

			bird->life--;
		}

		if (v.vz < BIRD_NEAR_Z)
			continue;

		if (step < 4)
		{
			w = 40;
			h = 19;
		}
		else
		{
			w = 64;
			h = 24;
		}

		verts[0].vx = -w;
		verts[0].vy = -h;
		verts[0].vz = 0;
		verts[1].vx = w;
		verts[1].vy = -h;
		verts[1].vz = 0;
		verts[2].vx = -w;
		verts[2].vy = h;
		verts[2].vz = 0;
		verts[3].vx = w;
		verts[3].vy = h;
		verts[3].vz = 0;

		EfxRtps(&verts[0], &p[0]);
		EfxRtps(&verts[1], &p[1]);
		z = EfxRtps(&verts[2], &p[2]);

		tex = (step < 4) ? &bird_texture2 : &bird_texture1;
		EfxSetQuadUV(p, tex);

		p[0].r = p[0].g = p[0].b = (gNight != 0) ? 64 : 128;

		if (z < BIRD_MIN_Z)
			continue;

		EfxRtps(&verts[3], &p[3]);

		for (k = 0; k < 4; k++)
			EfxLocalView(&c, NULL, &verts[k], &view[k]);

		EfxAddPoly(z >> 3, 4, EFX_TEXTURED, tex->tpageid, tex->clutid, p, view);
	}
#if 0 // the PSX primitives
	BIRD *bird;
	int i;
	short w;
	short h;
	TEXTURE_DETAILS *tex;
	POLY_FT4 *poly;
	IVECTOR v;
	SVECTOR verts[4];
	int z;

	if (birds[0].life == 0)
		return;

	bird = birds;
	for (i = numBirds - 1; i != -1; i--, bird++)
	{
		if (bird->life <= 0)
			continue;

		v.vx = bird->position.vx - camera_position.vx;
		v.vy = bird->position.vy - camera_position.vy;
		v.vz = bird->position.vz - camera_position.vz;
		Apply_Inv_CameraMatrix(&v);

		gte_ldtr(v.vx, v.vy, v.vz);
		ISetRotMatrix(&norot);

		/* out of the 225..13499 depth range: all the birds go */
		if ((unsigned int)(v.vz - 225) >= 13275)
		{
			bird->life = 0;
			return;
		}

		if (bird->step < 4)
		{
			w = 40;
			h = 19;
		}
		else
		{
			w = 64;
			h = 24;
		}

		verts[0].vx = -w;
		verts[0].vy = -h;
		verts[0].vz = 0;
		verts[1].vx = w;
		verts[1].vy = -h;
		verts[1].vz = 0;
		verts[2].vx = -w;
		verts[2].vy = h;
		verts[2].vz = 0;
		verts[3].vx = w;
		verts[3].vy = h;
		verts[3].vz = 0;

		gte_ldv3(&verts[0], &verts[1], &verts[2]);
		gte_rtpt();

		poly = (POLY_FT4 *)current->primptr;

		tex = (bird->step < 4) ? &bird_texture2 : &bird_texture1;
		poly->u0 = tex->coords.u0;
		poly->v0 = tex->coords.v0;
		poly->u1 = tex->coords.u1;
		poly->v1 = tex->coords.v1;
		poly->u2 = tex->coords.u2;
		poly->v2 = tex->coords.v2;
		poly->u3 = tex->coords.u3;
		poly->v3 = tex->coords.v3;
		poly->tpage = tex->tpageid;
		poly->clut = tex->clutid;

		setPolyFT4(poly);
		poly->r0 = 128;
		poly->g0 = 128;
		poly->b0 = 128;

		gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
		gte_stsz(&z);

		if (z < BIRD_MIN_Z)
			return;

		gte_ldv0(&verts[3]);
		gte_rtps();

		addPrim(&current->ot[z >> 3], poly);
		current->primptr += sizeof(POLY_FT4);

		bird->position.vx += bird->direction.vx;
		bird->position.vy += bird->direction.vy;
		bird->position.vz += bird->direction.vz;

		gte_stsxy(&poly->x3);

		bird->step--;
		if (bird->step == -1)
			bird->step = BIRD_FRAMES;

		bird->life--;
	}
#endif
}

// [0x41AC4] [D]
// NOTE: the return value is a leftover register (callers ignore it).
int AddLeaf(IVECTOR *position, int numLeaves, int type)
{
	int i;
	int seed;
	int num;
	LEAF *lf;

	if (gDoLeaves == 0)
		return 0;

	for (i = 0; i < numLeaves; i++)
	{
		seed = rand();

		if (next_leaf >= MAX_LEAVES)
			return -1;

		num = (short)leaf_alloc[next_leaf++];

		if (num < 0)
			return num;

		lf = &leaf[num];
		lf->position.vx = position->vx + (seed & 0xFE);
		lf->position.vy = position->vy;
		lf->position.vz = position->vz + ((seed >> 8) & 0xFE);
		lf->life = 600;
		lf->flags = DEBRIS_FLAG_ACTIVE;
		lf->pos = (seed >> 7) & 0xFF;
		lf->step = (seed & 7) + 1;
		lf->direction.vx = 0;
		lf->direction.vy = 0;
		lf->direction.vz = 0;

		if (type == 1)
		{
			/* leaves: green, brown or dark yellow */
			switch (seed & 3)
			{
				case 0:
					lf->rgb.r = 110;
					lf->rgb.g = 112;
					lf->rgb.b = 15;
					break;
				case 1:
					lf->rgb.r = 20;
					lf->rgb.g = 44;
					lf->rgb.b = 0;
					break;
				default:
					lf->rgb.r = 60;
					lf->rgb.g = 50;
					lf->rgb.b = 30;
					break;
			}
		}
		else
		{
			/* paper litter: grey */
			lf->rgb.r = lf->rgb.g = lf->rgb.b = (seed & 0x3F) + 80;
		}

		/* the original shifts the packed RGB word and masks each byte (pad included) */
		if (gNight != 0)
		{
			lf->rgb.r >>= 2;
			lf->rgb.g >>= 2;
			lf->rgb.b >>= 2;
			lf->rgb.pad >>= 2;
		}
		else if (gRainCount != 0)
		{
			lf->rgb.r >>= 1;
			lf->rgb.g >>= 1;
			lf->rgb.b >>= 1;
			lf->rgb.pad >>= 1;
		}

		lf->sin_index1 = seed & 0xFFF;
		lf->sin_index2 = (seed >> 4) & 0xFFF;
		lf->sin_addition1 = -(seed & 3);
		lf->sin_addition2 = -((seed >> 8) & 7);
		lf->type = type;
	}

	return (numLeaves > 0) ? 0 : gDoLeaves;
}

// [0x41CE4] [D]
void SwirlLeaves(int id)
{
	CAR_DATA *cp;
	LEAF *lf;
	int count;
	int dx;
	int dz;

	cp = &car_data[id];

	/* the original tests wheel_speed > 79999 or < -39999 with one unsigned compare */
	if ((unsigned int)(cp->wheel_speed + 39999) <= 119998 || gDoLeaves == 0)
		return;

	if (pauseflag != 0)
		return;

	lf = leaf;
	for (count = 0; count < MAX_LEAVES; count++, lf++)
	{
		if ((lf->flags & DEBRIS_FLAG_ACTIVE) == 0 || lf->position.vy + cp->location.vy < -199)
			continue;

		dx = cp->location.vx - lf->position.vx;
		dz = cp->location.vz - lf->position.vz;

		if ((unsigned int)(dx + 359) < 719 && dz < 360 && dz > -360)
		{
			lf->direction.vy = -30 - (rand() & 0x3F);
			lf->position.vy--;
		}
	}
}

// [0x41E2C] [D]
void InitDebrisNames(void)
{
	GetTextureDetails("SMOKE", &smoke_texture);
	GetTextureDetails("DEBRIS", &debris_texture);

	if ( gDoInterview == 0 )
		GetTextureDetails("LITTER", &litter_texture);

	GetTextureDetails("SUN2", &cop_texture);
	GetTextureDetails("SUN2", &light_texture);
	GetTextureDetails("SKID", &gTyreTexture);
	GetTextureDetails("FLARE1", &flare_texture);
	GetTextureDetails("SPLASH", &sea_texture);
	GetTextureDetails("SWBIRD1", &bird_texture1);
	GetTextureDetails("SWBIRD2", &bird_texture2);
	GetTextureDetails("SUN2", &lensflare_texture);
	GetTextureDetails("SKYSUN", &sun_texture);
	GetTextureDetails("DROP", &drop_texture);
	GetTextureDetails("DIGIT", &digit_texture);
	SetCLUT16Flags(digit_texture.clutid, 6, 0);
	GetTextureDetails("COLLON", &collon_texture);
	GetTextureDetails("JEANS1", &jeans_texture);
	GetTextureDetails("ARM1", &arm1_texture);
	GetTextureDetails("FOREARM1", &forearm1_texture);
	GetTextureDetails("CHEST1", &chest1_texture);
	GetTextureDetails("LOWHEAD", &head1_texture);

	/* the film director icons */
	texture_is_icon = 1;
	GetTextureDetails("ADDCAM", &addcam);
	GetTextureDetails("FRAMEADV", &frameadv);
	GetTextureDetails("AUTO", &autocam);
	GetTextureDetails("CHASEC", &chasecar);
	GetTextureDetails("CHOOSECA", &choosecar);
	GetTextureDetails("CLOCK", &clock);
	GetTextureDetails("DELCAM", &delcam);
	GetTextureDetails("EDITCAM", &editcam);
	GetTextureDetails("FIXEDCA", &fixedcam);
	GetTextureDetails("INCAR", &incar);
	GetTextureDetails("LENSCHA", &lenschan);
	GetTextureDetails("LOOKCAR", &lookcar);
	GetTextureDetails("MOVECMP", &movecam);
	GetTextureDetails("MOVECAM", &movecampos);
	GetTextureDetails("OK", &ok);
	GetTextureDetails("PAUSE", &pause);
	GetTextureDetails("PLAYCAM", &playcam);
	GetTextureDetails("PLAYPAU", &playpause);
	GetTextureDetails("SAVE2CA", &save2card);
	GetTextureDetails("RESTREP", &restart);
	GetTextureDetails("SEA", &debrisTextureInfo);
	texture_is_icon = 0;

	head1_texture.coords.u3 = head1_texture.coords.u0 + 8;
	head1_texture.coords.u1 = head1_texture.coords.u0 + 8;

	if ( GameLevel == 2 || GameLevel == 6 )
	{
		GetTextureDetails("STOPWTCH", &gStopwatchTexture);
		GetTextureDetails("TRAIL", &gGhostTexture);
		GetTextureDetails("ELPAPEL", &gTasksTexture);
		GetTextureDetails("JOYPAD", &gJoypadTexture);
		GetTextureDetails("CROSS", &gCrossTexture);
		GetTextureDetails("LINE", &gLineTexture);
	}

	GetTextureDetails("LIGHTREF", &lightref_texture);
	GetTextureDetails("SUN2", &light_pool_texture);
}

// [0x42290] [D]
void InitDebris(void)
{
	int i;
	int j;
	SMOKE *sm;
	TRI_POINT_LONG temptri;
	TRI_POINT *tp;

	for (i = 0; i < MAX_LAMP_STREAKS; i++)
		Known_Lamps[i].set = 0;

	texture_is_icon = 0;
	StreakCount1 = 0;

	if (gInMotel == 1)
		return;

	main_cop_light_pos = rand() % 7;

	for (i = 0; i < MAX_DEBRIS; i++)
	{
		debris_alloc[i] = i;
		debris[i].num = i;
		debris[i].pos = 0;
	}

	debris_rotvec.vx = 0;
	debris_rotvec.vy = 0;
	debris_rotvec.vz = 0;
	leaf_rotvec.vx = 0;
	leaf_rotvec.vy = 0;
	leaf_rotvec.vz = 0;

	/* the spin frames of each debris shape */
	for (next_debris = 0; next_debris < DEBRIS_ROT_STEPS; next_debris++)
	{
		RotMatrixXYZ(&debris_mat, &debris_rotvec);
		RotMatrixXYZ(&leaf_mat, &leaf_rotvec);

		for (j = 0; j < NUM_DEBRIS_SHAPES; j++)
		{
			if (j == 1)
				ISetRotMatrix(&leaf_mat);
			else
				ISetRotMatrix(&debris_mat);

			temptri = *debris_data[j];

			/* NOTE: TRI_POINT_LONG vertices have no pad; MatrixRotate only touches vx..vz */
			IMatrixRotate((IVECTOR *)&temptri.v0);
			IMatrixRotate((IVECTOR *)&temptri.v1);
			IMatrixRotate((IVECTOR *)&temptri.v2);

			tp = &debris_rot_table[j][next_debris];
			tp->v0.vx = temptri.v0.vx;
			tp->v0.vy = temptri.v0.vy;
			tp->v0.vz = temptri.v0.vz;
			tp->v1.vx = temptri.v1.vx;
			tp->v1.vy = temptri.v1.vy;
			tp->v1.vz = temptri.v1.vz;
			tp->v2.vx = temptri.v2.vx;
			tp->v2.vy = temptri.v2.vy;
			tp->v2.vz = temptri.v2.vz;
		}

		debris_rotvec.vx += 128;
		debris_rotvec.vy += 256;
		debris_rotvec.vz += 128;
		leaf_rotvec.vy += 128;
	}

	next_debris = 0;
	next_smoke = 0;

	sm = smoke;
	for (i = 0; i < MAX_SMOKE; i++, sm++)
	{
		smoke_alloc[i] = i;
		sm->num = i;
		/* NOTE: the original clears an unnamed short right after SMOKE.num (offset 78) */
		((short *)&sm->num)[1] = 0;
		sm->flags = 0;
	}

	next_smoke = 0;
	next_debris_unused = 0;
	next_leaf = 0;

	for (i = 0; i < MAX_LEAVES; i++)
	{
		leaf_alloc[i] = i;
		leaf[i].num = i;
		leaf[i].pos = 0;
	}

	next_leaf = 0;
	numBirds = 0;		/* [A] psx-pc: the flock */
	damagedLampIndex = 0;

	for (i = 0; i < DAMAGED_LAMP_SLOTS; i++)
		damaged_lamp[i].cop = NULL;

	for (i = 0; i < MAX_DAMAGED_OBJECTS; i++)
		damaged_object[i].cop = NULL;

	LightSortCorrect = LIGHT_SORT_DEFAULT;
	giSmashablesHit = 0;
}

// [0x42678] [D]
int AllocateSmoke(void)
{
	if (next_smoke >= MAX_SMOKE)
		return -1;

	return (short)smoke_alloc[next_smoke++];
}

// [0x426B4] [D]
void AddGroundDebris(void)
{
	int seed;
	int dx;
	int dz;
	int count;
	CELL_OBJECT *cop;
	MODEL *model;
	IVECTOR Position;
	ROUTE_DATA routeData;

	/* only while the player car is fast: |wheel_speed| > 99999 */
	if ((unsigned int)(car_data[0].wheel_speed + 99999) <= 199998)
		return;

	groundDebrisPtr = ground_debris;

	for (count = 0; count < MAX_GROUND_DEBRIS; count++, groundDebrisPtr++)
	{
		cop = *groundDebrisPtr;

		if (cop == NULL)
			break;

		dx = cop->pos.vx - camera_position.vx;
		dz = cop->pos.vz - camera_position.vz;

		if (dx < 0)
			dx = -dx;
		if (dz < 0)
			dz = -dz;

		/* leaves are spawned in a ring 7000..9000 around the camera */
		if (dx > 9000 || dz > 9000)
			break;

		if (dx < 7000 && dz < 7000)
			break;

		if (next_leaf >= GROUND_LEAVES_LIMIT)
			break;

		seed = rand();
		Position.vx = cop->pos.vx + (seed & 0x3FF) - 512;
		Position.vz = cop->pos.vz + (rand() & 0x3FF) - 512;

		ROADS_GetRouteData(Position.vx, Position.vz, &routeData);
		Position.vy = -routeData.height;

		model = modelpointers[cop->type];

		if (model->flags2 & 0x2000)
			AddLeaf(&Position, (seed & 7) + 1, 1);
		else
			AddLeaf(&Position, (seed & 3) + 1, 2);
	}
}

// [A]
// NOTE: [A] psx-pc: the lamp of a lamp post at night, for objanim.c AddAnimObjectLamps: at cop->pos + y, of the
// range and colour the PC has for the same lamp post, to effects.c
// AddStreetLampCandidate. small: a lamp that breaks (AddSmallStreetLight): a damaged one is as bright as
// the middle of its flicker, a broken one has no light. Writes no game state (no rand(), no MapHeight).
#define STREET_LAMP_FLICKER	121		/* the middle of the flicker of a damaged lamp, before damage * 32 */

void AddCellStreetLamp(CELL_OBJECT *cop, int y, int range, int r, int g, int b, int small)
{
	CVECTOR colour;
	int level;
	int i;

	level = 255;

	if (small)
	{
		for (i = 0; i < DAMAGED_LAMP_SLOTS; i++)
		{
			if (damaged_lamp[i].cop != cop)
				continue;

			if (damaged_lamp[i].damage >= 3)
				return;

			level = (STREET_LAMP_FLICKER - damaged_lamp[i].damage * 32) * 255 / streetLightColour.r;
			break;
		}

		if (level < 0)
			level = 0;
		else if (level > 255)
			level = 255;
	}

	colour.r = r * level / 255;
	colour.g = g * level / 255;
	colour.b = b * level / 255;
	colour.cd = 0;

	AddStreetLampCandidate((float)cop->pos.vx, (float)(cop->pos.vy + y), (float)cop->pos.vz, range, &colour);
}

// [0x42C8C] [D] [A]
// NOTE: the reflection height is MapHeight of the camera-relative lamp position, as in the original.
// NOTE: [A] psx-pc: in the rear view mirror (poly_mirror_view) a damaged lamp does not flicker: no rand() of the game.
int AddSmallStreetLight(CELL_OBJECT *cop, int x, int y, int z, int type)
{
	short size;
	int i;
	unsigned char damage;
	IVECTOR pos;
	IVECTOR position;
	IVECTOR lightPos;
	CVECTOR colour;
	CVECTOR colour1;

	colour = streetLightColour;
	colour1 = streetLightColourDim;

	size = (type != 0) ? 100 : 50;

	pos.vx = cop->pos.vx - camera_position.vx + x;
	pos.vz = cop->pos.vz - camera_position.vz + z;

	/* a damaged lamp flickers; a broken one is dark */
	for (i = 0; i < DAMAGED_LAMP_SLOTS; i++)
	{
		if (damaged_lamp[i].cop != cop)
			continue;

		damage = damaged_lamp[i].damage;

		if (damage >= 3)
			return 0;

		colour.r = colour.g = colour.b = (poly_mirror_view ? STREET_LAMP_FLICKER - 90 : rand() & 0x3F) - (damage * 32 - 90);
		colour1.r = colour1.g = colour1.b = colour.b >> 1;
		break;
	}

	pos.vy = cop->pos.vy - camera_position.vy + y;

	position.vx = pos.vx;
	position.vz = pos.vz;
	position.vy = -MapHeight(&pos) - camera_position.vy;

	colour.cd = 0;
	LightSortCorrect = -30;

	lightPos = pos;

	LightIndex = find_lamp_streak((int)(intptr_t)cop + x);
	if (LightIndex >= 0)
		colour.cd = LIGHT_CD_LAMP | LIGHT_CD_NARROW;

	ShowLight(&lightPos, &colour, size, &light_texture);
	ShowLight1(&lightPos, &colour1, size * 3, &light_texture);
	DisplayLightReflections(&position, &colour1, size * 2, &lightref_texture.coords.u0);

	LightSortCorrect = LIGHT_SORT_DEFAULT;
	return LIGHT_SORT_DEFAULT;
}

// [0x42EBC] [D]
// NOTE: a yang outside 0..63 leaves pos.vx/vz unset, as in the original.
char *AddLightEffect(CELL_OBJECT *cop, int x, int y, int z)
{
	IVECTOR pos;
	IVECTOR position;
	IVECTOR lightPos;
	CVECTOR colour;
	CVECTOR colour1;

	switch (cop->yang >> 4)
	{
		case 0:
			pos.vx = cop->pos.vx - camera_position.vx + x;
			pos.vz = cop->pos.vz - camera_position.vz + z;
			break;
		case 1:
			pos.vx = cop->pos.vx - camera_position.vx + z;
			pos.vz = cop->pos.vz - camera_position.vz - x;
			break;
		case 2:
			pos.vx = cop->pos.vx - camera_position.vx - x;
			pos.vz = cop->pos.vz - camera_position.vz - z;
			break;
		case 3:
			pos.vx = cop->pos.vx - camera_position.vx - z;
			pos.vz = cop->pos.vz - camera_position.vz + x;
			break;
	}

	colour.r = 25;
	colour.g = 25;
	colour.b = 25;

	pos.vy = cop->pos.vy - camera_position.vy + y;

	position.vx = pos.vx;
	position.vz = pos.vz;
	position.vy = -MapHeight(&pos) - camera_position.vy;

	colour.cd = 0;
	LightSortCorrect = LIGHT_SORT_DEFAULT;

	lightPos = pos;
	ShowLight(&lightPos, &colour, 400, &light_texture);

	colour1.r = 140;
	colour1.g = 140;
	colour1.b = 140;

	return DisplayLightReflections(&position, &colour1, 80, &lightref_texture.coords.u0);
}

// [0x430B8] [D]
void PreLampStreak(void)
{
	int count;

	/* the lamps not seen last frame give their slots to the new ones */
	for (count = 0; count < MAX_LAMP_STREAKS && StreakCount1 != 0; count++)
	{
		if (Known_Lamps[count].set == 0)
		{
			Known_Lamps[count].id = NewLamp[--StreakCount1];
			Known_Lamps[count].clock = FrameCnt - 2;
		}
	}

	for (count = 0; count < MAX_LAMP_STREAKS; count++)
	{
		NewLamp[count] = 0;
		Known_Lamps[count].set = 0;
	}

	StreakCount1 = 0;
}

// [0x4315C] [D] [A]
// NOTE: [A] psx-pc: none in the rear view mirror (poly_mirror_view): its lights have no streaks, and the lamps
// known are those of the main view
int find_lamp_streak(int LampId)
{
	int count;

	if (poly_mirror_view)
		return -1;

	for (count = 0; count < MAX_LAMP_STREAKS; count++)
	{
		if (Known_Lamps[count].id == LampId)
		{
			Known_Lamps[count].set = 1;
			return count;
		}
	}

	if (StreakCount1 < MAX_LAMP_STREAKS)
		NewLamp[StreakCount1++] = LampId;

	return -1;
}

// [0x4343C] [D]
// NOTE: the original inlines find_lamp_streak here. The ground light height is MapHeight
// of pos after ShowLight moved it to camera space, as in the original. Flags without a
// colour bit leave the colour unset, as in the original.
int AddTrafficLight(CELL_OBJECT *cop, int x, int y, int z, short flags)
{
	int pitch;
	int pitchAbs;
	unsigned int yawWrapped;
	int yaw;
	int yawAbs;
	int fade;
	CVECTOR colour;
	CVECTOR colour1;
	IVECTOR pos;
	IVECTOR position;

	if (flags & 0x200)
	{
		colour.r = 255;
		colour.g = 25;
		colour.b = 25;
	}
	else if (flags & 0x400)
	{
		colour.r = 255;
		colour.g = 100;
		colour.b = 35;
	}
	else if (flags & 0x800)
	{
		colour.r = 25;
		colour.g = 255;
		colour.b = 25;
	}

	colour.cd = 0;

	switch ((cop->yang + 8) >> 4)
	{
		case 0:
			pos.vx = cop->pos.vx - camera_position.vx + x;
			pos.vz = cop->pos.vz - camera_position.vz + z;
			break;
		case 1:
			pos.vx = cop->pos.vx - camera_position.vx + z;
			pos.vz = cop->pos.vz - camera_position.vz - x;
			break;
		case 2:
			pos.vx = cop->pos.vx - camera_position.vx - x;
			pos.vz = cop->pos.vz - camera_position.vz - z;
			break;
		case 3:
			pos.vx = cop->pos.vx - camera_position.vx - z;
			pos.vz = cop->pos.vz - camera_position.vz + x;
			break;
	}

	pitch = ((camera_angle.vx + 2048) & 0xFFF) - 2048;
	pitchAbs = (pitch < 0) ? -pitch : pitch;

	pos.vy = cop->pos.vy - camera_position.vy + y;

	/* the camera yaw relative to the way the light faces */
	yawWrapped = ((-camera_angle.vy & 0xFFF) - (cop->yang << 6) + 2048) & 0xFFF;
	yaw = yawWrapped - 2048;
	yawAbs = (yaw < 0) ? -yaw : yaw;

	if (yawAbs > TRAFFIC_LIGHT_VIEW)
		return 0;

	colour1.r = colour.r >> 4;
	colour1.g = colour.g >> 4;
	colour1.b = colour.b >> 4;

	position.vx = pos.vx;
	position.vz = pos.vz;

	if (pitchAbs + yawAbs < TRAFFIC_LIGHT_VIEW)
	{
		fade = TRAFFIC_LIGHT_VIEW - (pitchAbs + yawAbs);
		if (fade < 0)
			fade = 0;

		colour.r = (colour.r * fade) >> 10;
		colour.g = (colour.g * fade) >> 10;
		colour.b = (colour.b * fade) >> 10;

		LightSortCorrect = -140;

		LightIndex = find_lamp_streak((int)(intptr_t)cop + x + y);

		if (LightIndex < 0)
			colour.cd = 0;
		else
			colour.cd = LIGHT_CD_LAMP;

		ShowLight(&pos, &colour, 50, &light_texture);

		colour.r >>= 1;
		colour.g >>= 1;
		colour.b >>= 1;

		if (gNight != 0 || GameLevel == 3)
			ShowFlare(&pos, &colour, 300, ((pitch + yaw + pos.vx + pos.vz) >> 3) & 0x1FFE);
	}

	position.vy = -MapHeight(&pos) - camera_position.vy;

	if (gNight != 0)
		ShowGroundLight(&position, &colour1, 400);

	DisplayLightReflections(&position, &colour, 100, &lightref_texture.coords.u0);

	LightSortCorrect = LIGHT_SORT_DEFAULT;
	return LIGHT_SORT_DEFAULT;
}

// [0x43E8C] [D]
// NOTE: the original stores the back fade (900 - front angle) in CarLightFadeBack and the
// front fade (900 - back angle) in CarLightFadeFront; carLightAngle ends as the back angle.
void FindCarLightFade(int id)
{
	CAR_DATA *cp;
	short carPitch;
	short frontDirection;
	short backDirection;
	short cameraDirection;
	int wrapped;
	int angleAbs;

	cp = &car_data[id];

	carPitch = cp->rotation.vx;
	frontDirection = cp->direction & 0xFFF;
	backDirection = (cp->direction + 2048) & 0xFFF;

	cameraDirection = ratan2(cp->location.vx - camera_position.vx, cp->location.vz - camera_position.vz);

	wrapped = (camera_angle.vx - carPitch + 2048) & 0xFFF;
	carLightPitch = wrapped - 2048;
	carLightPitchAbs = (wrapped >= 2048) ? wrapped - 2048 : 2048 - wrapped;

	wrapped = ((cameraDirection & 0xFFF) - frontDirection + 2048) & 0xFFF;
	angleAbs = wrapped - 2048;
	carLightAngle = angleAbs;
	if (angleAbs < 0)
		angleAbs = 2048 - wrapped;
	carLightAngleAbs = angleAbs;

	wrapped = ((cameraDirection & 0xFFF) - backDirection + 2048) & 0xFFF;
	carLightAngle = wrapped - 2048;
	CarLightFadeBack = 900 - (angleAbs + carLightPitchAbs);

	if (carLightAngle >= 0)
		carLightAngleAbs = wrapped - 2048;
	else
		carLightAngleAbs = 2048 - wrapped;

	CarLightFadeFront = 900 - (carLightAngleAbs + carLightPitchAbs);
}

// [0x43FDC] [D] [A]
// NOTE: reflectionPos is left unset when wetness < 10, as in the original (DisplayLightReflections
// does not read it then); [A] psx-pc: zeroed here so the host compiler sees it set.
// NOTE: [A] psx-pc: the gte_rt with the car matrix is FxRotTrans (no step GTE state).
void ShowCarlight(SVECTOR *v1, int carId, CVECTOR *colour, short size, TEXTURE_DETAILS *texture, int flag)
{
	int CarLightFade;
	unsigned char lightFlag;
	CAR_DATA *cp;
	IVECTOR reflectionPos;
	IVECTOR position;
	SVECTOR localPosition;

	memset(&reflectionPos, 0, sizeof(reflectionPos));
	lightFlag = flag;

	if ((flag & 0xFF) == 255)
	{
		CarLightFade = 255;
		lightFlag = 0;
	}
	else
	{
		CarLightFade = (flag & 1) ? CarLightFadeFront : CarLightFadeBack;

		if (CarLightFade < 0)
			return;
	}

	colour->r = (colour->r * CarLightFade) >> 10;
	colour->b = (colour->b * CarLightFade) >> 10;
	colour->g = (colour->g * CarLightFade) >> 10;

	cp = &car_data[carId];

	memset(&position, 0, 12);
	position.vx = cp->location.vx - camera_position.vx;
	position.vy = -cp->location.vy - camera_position.vy;
	position.vz = cp->location.vz - camera_position.vz;

	localPosition = *v1;

	FxRotTrans(&drawCarMat[carId], position.vx, position.vy, position.vz, &localPosition, &position, NULL);

	if (wetness >= WETNESS_REFLECT)
	{
		reflectionPos.vx = position.vx;
		reflectionPos.vz = position.vz;
		reflectionPos.pad = position.pad;
		reflectionPos.vy = -MapHeight(&car_data[carId].location) - camera_position.vy;
	}

	colour->cd = lightFlag;

	ShowLight(&position, colour, size, texture);
	ShowFlare(&position, colour, size * 3, ((v1->vx + v1->vz) >> 2) + ((carLightPitch + carLightAngle) & 0xFFF) * 2);
	DisplayLightReflections(&reflectionPos, colour, size, &lightref_texture.coords.u0);
#if 0 // the PSX primitives
	int CarLightFade;
	unsigned char lightFlag;
	CAR_DATA *cp;
	VECTOR reflectionPos;
	VECTOR position;
	SVECTOR localPosition;

	lightFlag = flag;

	if ((flag & 0xFF) == 255)
	{
		CarLightFade = 255;
		lightFlag = 0;
	}
	else
	{
		CarLightFade = (flag & 1) ? CarLightFadeFront : CarLightFadeBack;

		if (CarLightFade < 0)
			return;
	}

	colour->r = (colour->r * CarLightFade) >> 10;
	colour->b = (colour->b * CarLightFade) >> 10;
	colour->g = (colour->g * CarLightFade) >> 10;

	SetRotMatrix(&drawCarMat[carId]);

	cp = &car_data[carId];

	memset(&position, 0, 12);
	position.vx = cp->location.vx - camera_position.vx;
	position.vy = -cp->location.vy - camera_position.vy;
	position.vz = cp->location.vz - camera_position.vz;

	localPosition = *v1;

	gte_ldtr(position.vx, position.vy, position.vz);
	gte_ldv0(&localPosition);
	gte_rt();
	gte_stlvnl(&position);

	if (wetness >= WETNESS_REFLECT)
	{
		reflectionPos.vx = position.vx;
		reflectionPos.vz = position.vz;
		reflectionPos.pad = position.pad;
		reflectionPos.vy = -MapHeight(&car_data[carId].location) - camera_position.vy;
	}

	colour->cd = lightFlag;

	ShowLight(&position, colour, size, texture);
	ShowFlare(&position, colour, size * 3, ((v1->vx + v1->vz) >> 2) + ((carLightPitch + carLightAngle) & 0xFFF) * 2);
	DisplayLightReflections(&reflectionPos, colour, size, &lightref_texture.coords.u0);
#endif
}

// [0x4428C] [D] [A]
// NOTE: uses the GTE translation and rotation left by the previous ShowLight call;
// v1 is not read. The return value is a leftover register (callers ignore it).
// NOTE: [A] psx-pc: the PC effects drawing: the integer projection left by ShowLight (EfxRtps:
// the culling and the OT index); the POLY_FT4 is a quad of the effects list (EfxAddPoly, a decal)
// at the same OT index, around the view position ShowLight left (efx_light_c); returns NULL
// (the original: primptr).
char *ShowLight1(IVECTOR *v1, CVECTOR *colour, short size, TEXTURE_DETAILS *texture)
{
	SVECTOR vert[4];
	EFX_VERT p[4];
	VECTOR4 view[4];
	int i;
	int z;

	vert[0].vx = (-3 * size) >> 1;
	vert[0].vy = -size;
	vert[0].vz = 0;
	vert[1].vx = (3 * size) >> 1;
	vert[1].vy = -size;
	vert[1].vz = 0;
	vert[2].vx = (-3 * size) >> 1;
	vert[2].vy = size;
	vert[2].vz = 0;
	vert[3].vx = (3 * size) >> 1;
	vert[3].vy = size;
	vert[3].vz = 0;

	EfxRtps(&vert[0], &p[0]);
	EfxRtps(&vert[1], &p[1]);
	z = EfxRtps(&vert[2], &p[2]);

	EfxSetQuadUV(p, texture);

	p[0].r = colour->r;
	p[0].g = colour->g;
	p[0].b = colour->b;

	if (z < LIGHT_MIN_Z)
		return NULL;

	EfxRtps(&vert[3], &p[3]);

	z = (z >> 3) + LightSortCorrect;
	if (z < 0)
		z = 0;

	for (i = 0; i < 4; i++)
		EfxLocalView(&efx_light_c, NULL, &vert[i], &view[i]);

	efx_bias = EFX_BIAS_LIGHT;	/* [A] psx-pc: the PC light bias */
	EfxAddPoly(z, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_DECAL, texture->tpageid | 0x20, texture->clutid, p, view);
	efx_bias = 0;
	return NULL;
#if 0 // the PSX primitives
	POLY_FT4 *poly;
	SVECTOR vert[4];
	int z;

	vert[0].vx = (-3 * size) >> 1;
	vert[0].vy = -size;
	vert[0].vz = 0;
	vert[1].vx = (3 * size) >> 1;
	vert[1].vy = -size;
	vert[1].vz = 0;
	vert[2].vx = (-3 * size) >> 1;
	vert[2].vy = size;
	vert[2].vz = 0;
	vert[3].vx = (3 * size) >> 1;
	vert[3].vy = size;
	vert[3].vz = 0;

	gte_ldv3(&vert[0], &vert[1], &vert[2]);
	gte_rtpt();

	poly = (POLY_FT4 *)current->primptr;

	poly->u0 = texture->coords.u0;
	poly->v0 = texture->coords.v0;
	poly->u1 = texture->coords.u1;
	poly->v1 = texture->coords.v1;
	poly->u2 = texture->coords.u2;
	poly->v2 = texture->coords.v2;
	poly->u3 = texture->coords.u3;
	poly->v3 = texture->coords.v3;

	setPolyFT4(poly);
	setSemiTrans(poly, 1);

	poly->r0 = colour->r;
	poly->g0 = colour->g;
	poly->b0 = colour->b;

	gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
	gte_stsz(&z);

	if (z < LIGHT_MIN_Z)
		return NULL;

	gte_ldv0(&vert[3]);
	gte_rtps();

	poly->tpage = texture->tpageid | 0x20;
	poly->clut = texture->clutid;

	z = (z >> 3) + LightSortCorrect;
	if (z < 0)
		z = 0;

	addPrim(&current->ot[z], poly);

	gte_stsxy(&poly->x3);

	current->primptr += sizeof(POLY_FT4);
	return current->primptr;
#endif
	return 0;
}

// [A] stores a packed 32-bit screen position into a primitive's x/y pair.
static void SetPackedXY(short *xy, int packed)
{
	xy[0] = (short)packed;
	xy[1] = (short)(packed >> 16);
}

// [A] the light streak behind a moving lamp or car light: a POLY_G4 from the light's
// current screen centre back to where it was two frames ago, then a null POLY_FT3 that
// resets the texture page. Part of ShowLight in the original.
// NOTE: psx-pc: the PC effects drawing: light is the light's vertices (EfxRtps); the streak is a
// quad of the effects list (EfxAddPoly) at the same OT index, at the depth of the light (c, its
// float view position): each corner is its PSX screen offset from the light's screen centre,
// scaled by z / scr_z (EfxScreenView). Additive: the tpage 0x20 of the null POLY_FT3, which the
// list does not need. The trails stay PSX screen positions.
static void AddLightStreak(EFX_VERT *light, const VECTOR4 *c, CVECTOR *colour, short size, SXYPAIR *trails, short *clock, int otz, int tail, int shift, int halve)
{
	EFX_VERT t[4];
	VECTOR4 view[4];
	int oldX;
	int oldY;
	int centreX;
	int centreY;
	int width;
	int dist;
	int angle;
	int dx;
	int dy;
	int absX;
	int absY;
	int i;

	oldX = trails[(FrameCnt - 3) & 3].x;
	oldY = trails[(FrameCnt - 3) & 3].y;

	centreX = (light[0].x + light[3].x) >> 1;
	centreY = (light[0].y + light[3].y) >> 1;

	*clock = FrameCnt;
	trails[FrameCnt & 3].x = centreX;
	trails[FrameCnt & 3].y = centreY;

	width = light[0].x - light[3].x;
	if (width < 0)
		width = -width;

	absX = oldX - centreX;
	if (absX < 0)
		absX = -absX;
	absY = oldY - centreY;
	if (absY < 0)
		absY = -absY;
	dist = absX + absY;

	/* no streak for a tiny light or one that hardly moved */
	if (size < 2 || dist < 2)
		return;

	angle = -ratan2(oldX - centreX, oldY - centreY) & 0xFFF;

	dx = (3 * RCOS(angle) * width) >> shift;
	dy = (3 * RSIN(angle) * width) >> shift;

	/* the original writes each x/y pair as one word: a negative x borrows from y */
	SetPackedXY(&t[0].x, ((centreY + dy) << 16) + centreX + dx);
	SetPackedXY(&t[1].x, ((centreY - dy) << 16) + centreX - dx);
	SetPackedXY(&t[2].x, ((oldY - tail) << 16) + oldX);
	SetPackedXY(&t[3].x, ((oldY + tail) << 16) + oldX);

	for (i = 0; i < 2; i++)
	{
		if (halve)
		{
			t[i].r = colour->r >> 1;
			t[i].g = colour->g >> 1;
			t[i].b = colour->b >> 1;
		}
		else
		{
			t[i].r = colour->r;
			t[i].g = colour->g;
			t[i].b = colour->b;
		}
	}

	t[2].r = 0;
	t[2].g = 0;
	t[2].b = 0;
	t[3].r = 0;
	t[3].g = 0;
	t[3].b = 0;

	for (i = 0; i < 4; i++)
		EfxScreenView(c, (float)(t[i].x - centreX), (float)(t[i].y - centreY), &view[i]);

	/* [A] psx-pc: the null POLY_FT3 after it (drawn before it) gives the streak the additive
	   tpage 0x20 */
	EfxAddPoly(otz, 4, EFX_GOURAUD | EFX_SEMITRANS, 0x20, 0, t, view);
#if 0 // the PSX primitives
	POLY_G4 *trail;
	POLY_FT3 *null;
	int oldX;
	int oldY;
	int centreX;
	int centreY;
	int width;
	int dist;
	int angle;
	int dx;
	int dy;
	int absX;
	int absY;

	oldX = trails[(FrameCnt - 3) & 3].x;
	oldY = trails[(FrameCnt - 3) & 3].y;

	centreX = (light->x0 + light->x3) >> 1;
	centreY = (light->y0 + light->y3) >> 1;

	*clock = FrameCnt;
	trails[FrameCnt & 3].x = centreX;
	trails[FrameCnt & 3].y = centreY;

	width = light->x0 - light->x3;
	if (width < 0)
		width = -width;

	absX = oldX - centreX;
	if (absX < 0)
		absX = -absX;
	absY = oldY - centreY;
	if (absY < 0)
		absY = -absY;
	dist = absX + absY;

	/* no streak for a tiny light or one that hardly moved */
	if (size < 2 || dist < 2)
		return;

	trail = (POLY_G4 *)current->primptr;

	angle = -ratan2(oldX - centreX, oldY - centreY) & 0xFFF;

	dx = (3 * RCOS(angle) * width) >> shift;
	dy = (3 * RSIN(angle) * width) >> shift;

	/* the original writes each x/y pair as one word: a negative x borrows from y */
	SetPackedXY(&trail->x0, ((centreY + dy) << 16) + centreX + dx);
	SetPackedXY(&trail->x1, ((centreY - dy) << 16) + centreX - dx);
	SetPackedXY(&trail->x2, ((oldY - tail) << 16) + oldX);
	SetPackedXY(&trail->x3, ((oldY + tail) << 16) + oldX);

	setPolyG4(trail);
	setSemiTrans(trail, 1);

	if (halve)
	{
		trail->r0 = colour->r >> 1;
		trail->g0 = colour->g >> 1;
		trail->b0 = colour->b >> 1;
		trail->r1 = colour->r >> 1;
		trail->g1 = colour->g >> 1;
		trail->b1 = colour->b >> 1;
	}
	else
	{
		trail->r0 = colour->r;
		trail->g0 = colour->g;
		trail->b0 = colour->b;
		trail->r1 = colour->r;
		trail->g1 = colour->g;
		trail->b1 = colour->b;
	}

	trail->r2 = 0;
	trail->g2 = 0;
	trail->b2 = 0;
	trail->r3 = 0;
	trail->g3 = 0;
	trail->b3 = 0;

	addPrim(&current->ot[otz], trail);
	current->primptr += sizeof(POLY_G4);

	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);
	null->x0 = -1;
	null->y0 = -1;
	null->x1 = -1;
	null->y1 = -1;
	null->x2 = -1;
	null->y2 = -1;
	null->tpage = 0x20;

	addPrim(&current->ot[otz], null);
	current->primptr += sizeof(POLY_FT3);
#endif
}

// [A] a light that did not move on screen last frame: all its trail points to the centre.
// NOTE: psx-pc: light is the light's PD vertices (x0/x3: light[0], light[3]).
static void ResetLightTrails(EFX_VERT *light, SXYPAIR *trails, short *clock)
{
	int i;

	for (i = 0; i < 4; i++)
	{
		trails[i].x = (light[0].x + light[3].x) >> 1;
		trails[i].y = (light[0].y + light[3].y) >> 1;
	}

	*clock = FrameCnt;
}

// [0x4449C] [D] [A]
// NOTE: returns 0; the original returns a leftover register (callers ignore it).
// NOTE: [A] psx-pc: the PC effects drawing: Apply_Inv_CameraMatrix is FxApplyInvCamera, the GTE
// matrix and translation the integer projection (EfxRtps, left for ShowLight1: the culling, the
// OT index and the light trails of Known_Lamps / car_data). The POLY_FT4 is a quad of the effects
// list (EfxAddPoly) at the same OT index, around v1 in view space with the float camera (kept in
// efx_light_c for ShowLight1 and ShowFlare); its streak a quad at its depth (AddLightStreak).
// The light quads of ShowLight, ShowLight1 and ShowFlare take the PC light bias (efx_bias
// EFX_BIAS_LIGHT, -200; the ground light EFX_BIAS_GROUND, -250), as the 3dfx w-buffer took it (a
// share of the distance, EfxDrawPrim), so the lamp model around them does not cut them.
// NOTE: [A] psx-pc: in the rear view mirror (poly_mirror_view) the light only, no streak, as the PC with FlipX: the
// trails are screen positions of the main view.
int ShowLight(IVECTOR *v1, CVECTOR *colour, short size, TEXTURE_DETAILS *texture)
{
	SVECTOR vert[4];
	EFX_VERT p[4];
	VECTOR4 view[4];
	int i;
	int z;
	int tail;
	int index;
	LAMP_STREAK *lamp;
	CAR_DATA *cp;

	EfxReadCamera();
	EfxCamView((short)v1->vx, (short)v1->vy, (short)v1->vz, &efx_light_c);

	FxApplyInvCamera(v1);
	EfxSetTransVector(v1->vx, v1->vy, v1->vz);
	EfxSetRotMatrix(&norot);

	efx_light_vec = v1;
	efx_light_ivec = *v1;

	vert[0].vx = (-3 * size) >> 1;
	vert[0].vy = -size;
	vert[0].vz = 0;
	vert[1].vx = (3 * size) >> 1;
	vert[1].vy = -size;
	vert[1].vz = 0;
	vert[2].vx = (-3 * size) >> 1;
	vert[2].vy = size;
	vert[2].vz = 0;
	vert[3].vx = (3 * size) >> 1;
	vert[3].vy = size;
	vert[3].vz = 0;

	EfxRtps(&vert[0], &p[0]);
	EfxRtps(&vert[1], &p[1]);
	z = EfxRtps(&vert[2], &p[2]);

	EfxSetQuadUV(p, texture);

	p[0].r = colour->r;
	p[0].g = colour->g;
	p[0].b = colour->b;

	if (z < LIGHT_MIN_Z)
		return 0;

	EfxRtps(&vert[3], &p[3]);

	z = (z >> 3) + LightSortCorrect;
	if (z < 0)
		z = 0;

	tail = (z >= LIGHT_FAR_Z) ? 0 : (LIGHT_FAR_Z - z) >> 13;

	for (i = 0; i < 4; i++)
		EfxLocalView(&efx_light_c, NULL, &vert[i], &view[i]);

	efx_bias = EFX_BIAS_LIGHT;	/* [A] psx-pc: the PC light bias */
	EfxAddPoly(z, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_DECAL, texture->tpageid | 0x20, texture->clutid, p, view);
	efx_bias = 0;

	if (poly_mirror_view)
		return 0;

	if ((colour->cd & LIGHT_CD_LAMP) && gLightsOn != 0)
	{
		/* a street or traffic lamp */
		lamp = &Known_Lamps[LightIndex];

		/* the original compares the signed 16-bit clock with the low word of FrameCnt */
		if (CameraChanged == 0 && lamp->clock == (FrameCnt & 0xFFFF) - 1)
			AddLightStreak(p, &efx_light_c, colour, size, lamp->light_trails, &lamp->clock, z, tail, (colour->cd & LIGHT_CD_NARROW) ? 16 : 15, 1);
		else
			ResetLightTrails(p, lamp->light_trails, &lamp->clock);

		return 0;
	}

	/* a car light */
	if (colour->cd & LIGHT_CD_TRAIL0)
		index = 0;
	else if (colour->cd & LIGHT_CD_TRAIL1)
		index = 1;
	else if (colour->cd & LIGHT_CD_TRAIL2)
		index = 2;
	else if (colour->cd & LIGHT_CD_TRAIL3)
		index = 3;
	else
		return 0;

	cp = &car_data[gcar_num];

	if (CameraChanged == 0 && cp->old_clock[index] == (FrameCnt & 0xFFFF) - 1)
		AddLightStreak(p, &efx_light_c, colour, size, cp->light_trails[index], &cp->old_clock[index], z, tail, 15, colour->cd & (LIGHT_CD_TRAIL2 | LIGHT_CD_TRAIL3));
	else
		ResetLightTrails(p, cp->light_trails[index], &cp->old_clock[index]);

	return 0;
#if 0 // the PSX primitives
	POLY_FT4 *poly;
	SVECTOR vert[4];
	int z;
	int tail;
	int index;
	LAMP_STREAK *lamp;
	CAR_DATA *cp;

	Apply_Inv_CameraMatrix(v1);
	gte_ldtr(v1->vx, v1->vy, v1->vz);
	ISetRotMatrix(&norot);

	vert[0].vx = (-3 * size) >> 1;
	vert[0].vy = -size;
	vert[0].vz = 0;
	vert[1].vx = (3 * size) >> 1;
	vert[1].vy = -size;
	vert[1].vz = 0;
	vert[2].vx = (-3 * size) >> 1;
	vert[2].vy = size;
	vert[2].vz = 0;
	vert[3].vx = (3 * size) >> 1;
	vert[3].vy = size;
	vert[3].vz = 0;

	gte_ldv3(&vert[0], &vert[1], &vert[2]);
	gte_rtpt();

	poly = (POLY_FT4 *)current->primptr;

	poly->u0 = texture->coords.u0;
	poly->v0 = texture->coords.v0;
	poly->u1 = texture->coords.u1;
	poly->v1 = texture->coords.v1;
	poly->u2 = texture->coords.u2;
	poly->v2 = texture->coords.v2;
	poly->u3 = texture->coords.u3;
	poly->v3 = texture->coords.v3;

	setPolyFT4(poly);
	setSemiTrans(poly, 1);

	poly->r0 = colour->r;
	poly->g0 = colour->g;
	poly->b0 = colour->b;

	gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
	gte_stsz(&z);

	if (z < LIGHT_MIN_Z)
		return 0;

	gte_ldv0(&vert[3]);
	gte_rtps();
	gte_stsxy(&poly->x3);

	poly->tpage = texture->tpageid | 0x20;
	poly->clut = texture->clutid;

	z = (z >> 3) + LightSortCorrect;
	if (z < 0)
		z = 0;

	tail = (z >= LIGHT_FAR_Z) ? 0 : (LIGHT_FAR_Z - z) >> 13;

	addPrim(&current->ot[z], poly);
	current->primptr += sizeof(POLY_FT4);

	if ((colour->cd & LIGHT_CD_LAMP) && gLightsOn != 0)
	{
		/* a street or traffic lamp */
		lamp = &Known_Lamps[LightIndex];

		/* the original compares the signed 16-bit clock with the low word of FrameCnt */
		if (CameraChanged == 0 && lamp->clock == (FrameCnt & 0xFFFF) - 1)
			AddLightStreak(poly, colour, size, lamp->light_trails, &lamp->clock, z, tail, (colour->cd & LIGHT_CD_NARROW) ? 16 : 15, 1);
		else
			ResetLightTrails(poly, lamp->light_trails, &lamp->clock);

		return 0;
	}

	/* a car light */
	if (colour->cd & LIGHT_CD_TRAIL0)
		index = 0;
	else if (colour->cd & LIGHT_CD_TRAIL1)
		index = 1;
	else if (colour->cd & LIGHT_CD_TRAIL2)
		index = 2;
	else if (colour->cd & LIGHT_CD_TRAIL3)
		index = 3;
	else
		return 0;

	cp = &car_data[gcar_num];

	if (CameraChanged == 0 && cp->old_clock[index] == (FrameCnt & 0xFFFF) - 1)
		AddLightStreak(poly, colour, size, cp->light_trails[index], &cp->old_clock[index], z, tail, 15, colour->cd & (LIGHT_CD_TRAIL2 | LIGHT_CD_TRAIL3));
	else
		ResetLightTrails(poly, cp->light_trails[index], &cp->old_clock[index]);

	return 0;
#endif
	return 0;
}

// [0x451A8] [D] [A]
// NOTE: returns NULL; the original returns a leftover register (callers ignore it).
// NOTE: [A] psx-pc: the PC effects drawing: the integer projection (EfxRtps: the culling and the
// OT index); the POLY_FT4 is a quad of the effects list (EfxAddPoly) on the ground (a decal) at the
// same OT index, its corners in view space with the float camera (EfxRtpsCam).
char *ShowGroundLight(IVECTOR *v1, CVECTOR *colour, short size)
{
	SVECTOR vert[4];
	EFX_VERT p[4];
	VECTOR4 view[4];
	int z;

	EfxReadCamera();
	EfxSetRotMatrix(&inv_camera_matrix);
	EfxSetTransVector(dummy.vx, dummy.vy, dummy.vz);

	vert[0].vx = v1->vx - size;
	vert[0].vy = v1->vy;
	vert[0].vz = v1->vz + size;
	vert[1].vx = v1->vx + size;
	vert[1].vy = v1->vy;
	vert[1].vz = v1->vz + size;
	vert[2].vx = v1->vx - size;
	vert[2].vy = v1->vy;
	vert[2].vz = v1->vz - size;
	vert[3].vx = v1->vx + size;
	vert[3].vy = v1->vy;
	vert[3].vz = v1->vz - size;

	EfxRtpsCam(&vert[0], &p[0], &view[0]);
	EfxRtpsCam(&vert[1], &p[1], &view[1]);
	z = EfxRtpsCam(&vert[2], &p[2], &view[2]);

	/* the light texture's u/v with the lens flare's page and CLUT, as in the original */
	EfxSetQuadUV(p, &light_texture);

	p[0].r = colour->r;
	p[0].g = colour->g;
	p[0].b = colour->b;

	/* only 150..10000 deep */
	if ((unsigned int)(z - 150) < 9851)
	{
		EfxRtpsCam(&vert[3], &p[3], &view[3]);
		efx_bias = EFX_BIAS_GROUND;	/* [A] psx-pc: the PC light bias */
		EfxAddPoly(z >> 3, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_DECAL, lensflare_texture.tpageid | 0x20, lensflare_texture.clutid, p, view);
		efx_bias = 0;
	}

	return NULL;
#if 0 // the PSX primitives
	POLY_FT4 *poly;
	SVECTOR vert[4];
	int z;

	ISetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	vert[0].vx = v1->vx - size;
	vert[0].vy = v1->vy;
	vert[0].vz = v1->vz + size;
	vert[1].vx = v1->vx + size;
	vert[1].vy = v1->vy;
	vert[1].vz = v1->vz + size;
	vert[2].vx = v1->vx - size;
	vert[2].vy = v1->vy;
	vert[2].vz = v1->vz - size;
	vert[3].vx = v1->vx + size;
	vert[3].vy = v1->vy;
	vert[3].vz = v1->vz - size;

	gte_ldv3(&vert[0], &vert[1], &vert[2]);
	gte_rtpt();

	poly = (POLY_FT4 *)current->primptr;

	poly->u0 = light_texture.coords.u0;
	poly->v0 = light_texture.coords.v0;
	poly->u1 = light_texture.coords.u1;
	poly->v1 = light_texture.coords.v1;
	poly->u2 = light_texture.coords.u2;
	poly->v2 = light_texture.coords.v2;
	poly->u3 = light_texture.coords.u3;
	poly->v3 = light_texture.coords.v3;
	poly->tpage = lensflare_texture.tpageid | 0x20;
	poly->clut = lensflare_texture.clutid;

	setPolyFT4(poly);
	setSemiTrans(poly, 1);

	poly->r0 = colour->r;
	poly->g0 = colour->g;
	poly->b0 = colour->b;

	gte_stsz(&z);

	/* only 150..10000 deep */
	if ((unsigned int)(z - 150) < 9851)
	{
		gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);

		gte_ldv0(&vert[3]);
		gte_rtps();

		addPrim(&current->ot[z >> 3], poly);
		current->primptr += sizeof(POLY_FT4);

		gte_stsxy(&poly->x3);
	}

	return NULL;
#endif
	return 0;
}

// [0x45460] [D] [A]
// NOTE: [A] psx-pc: the PC effects drawing: the integer projection (EfxRtps: the culling and the
// OT index); the POLY_FT4 is a quad of the effects list (EfxAddPoly) on the ground (a decal,
// subtractive by its tpage) at the same OT index, its corners in view space with the float camera
// (EfxRtpsCam).
void RoundShadow(IVECTOR *v1, CVECTOR *colour, short size)
{
	SVECTOR vert[4];
	EFX_VERT p[4];
	VECTOR4 view[4];
	int z;

	EfxReadCamera();
	EfxSetRotMatrix(&inv_camera_matrix);
	EfxSetTransVector(dummy.vx, dummy.vy, dummy.vz);

	vert[0].vx = v1->vx - size;
	vert[0].vy = v1->vy;
	vert[0].vz = v1->vz + size;
	vert[1].vx = v1->vx + size;
	vert[1].vy = v1->vy;
	vert[1].vz = v1->vz + size;
	vert[2].vx = v1->vx - size;
	vert[2].vy = v1->vy;
	vert[2].vz = v1->vz - size;
	vert[3].vx = v1->vx + size;
	vert[3].vy = v1->vy;
	vert[3].vz = v1->vz - size;

	EfxRtpsCam(&vert[0], &p[0], &view[0]);
	EfxRtpsCam(&vert[1], &p[1], &view[1]);
	z = EfxRtpsCam(&vert[2], &p[2], &view[2]);

	/* the lens flare's u/v with the light's page (subtractive) and CLUT, as in the original */
	EfxSetQuadUV(p, &lensflare_texture);

	p[0].r = colour->r;
	p[0].g = colour->g;
	p[0].b = colour->b;

	if ((unsigned int)(z - 150) < 9851)
	{
		EfxRtpsCam(&vert[3], &p[3], &view[3]);
		EfxAddPoly(z >> 3, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_DECAL, light_texture.tpageid | 0x40, light_texture.clutid, p, view);
	}
#if 0 // the PSX primitives
	POLY_FT4 *poly;
	SVECTOR vert[4];
	int z;

	ISetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	vert[0].vx = v1->vx - size;
	vert[0].vy = v1->vy;
	vert[0].vz = v1->vz + size;
	vert[1].vx = v1->vx + size;
	vert[1].vy = v1->vy;
	vert[1].vz = v1->vz + size;
	vert[2].vx = v1->vx - size;
	vert[2].vy = v1->vy;
	vert[2].vz = v1->vz - size;
	vert[3].vx = v1->vx + size;
	vert[3].vy = v1->vy;
	vert[3].vz = v1->vz - size;

	gte_ldv3(&vert[0], &vert[1], &vert[2]);
	gte_rtpt();

	poly = (POLY_FT4 *)current->primptr;

	poly->u0 = lensflare_texture.coords.u0;
	poly->v0 = lensflare_texture.coords.v0;
	poly->u1 = lensflare_texture.coords.u1;
	poly->v1 = lensflare_texture.coords.v1;
	poly->u2 = lensflare_texture.coords.u2;
	poly->v2 = lensflare_texture.coords.v2;
	poly->u3 = lensflare_texture.coords.u3;
	poly->v3 = lensflare_texture.coords.v3;
	poly->tpage = light_texture.tpageid | 0x40;
	poly->clut = light_texture.clutid;

	setPolyFT4(poly);
	setSemiTrans(poly, 1);

	poly->r0 = colour->r;
	poly->g0 = colour->g;
	poly->b0 = colour->b;

	gte_stsz(&z);

	if ((unsigned int)(z - 150) < 9851)
	{
		gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);

		gte_ldv0(&vert[3]);
		gte_rtps();

		addPrim(&current->ot[z >> 3], poly);
		current->primptr += sizeof(POLY_FT4);

		gte_stsxy(&poly->x3);
	}
#endif
}

// [0x45718] [D] [A]
// NOTE: returns NULL; the original returns a leftover register (callers ignore it).
// NOTE: [A] psx-pc: the PC effects drawing: the matrix and translation go to the integer
// projection (EfxRtps: the culling and the OT index); the POLY_FT4 is a quad of the effects list
// (EfxAddPoly, a decal as the PC biases its flares) turned by temp_matrix around the light's view
// position with the float camera (efx_light_c of the ShowLight that turned v1 into view space;
// else v1 itself).
char *ShowFlare(IVECTOR *v1, CVECTOR *colour, short size, int rotation)
{
	SVECTOR vert[4];
	SVECTOR direction;
	IMATRIX temp_matrix;
	EFX_VERT p[4];
	VECTOR4 c;
	VECTOR4 view[4];
	int i;
	int z;

	/* v1 is in view space (ShowLight turned it) */
	if (v1 == efx_light_vec && v1->vx == efx_light_ivec.vx && v1->vy == efx_light_ivec.vy && v1->vz == efx_light_ivec.vz)
	{
		c = efx_light_c;
	}
	else
	{
		/* the PSX view space has the aspect matrix's x scale */
		c.vx = (float)v1->vx / efx_aspect;
		c.vy = (float)v1->vy;
		c.vz = (float)v1->vz;
		c.vw = 0.0f;
	}

	EfxSetTransVector(v1->vx, v1->vy, v1->vz);

	direction.vx = 0;
	direction.vy = 0;
	direction.vz = rotation;
	RotMatrixXYZ(&temp_matrix, &direction);

	/* the flare is 1.5 times wider than high */
	temp_matrix.m[0][0] = (3 * temp_matrix.m[0][0]) >> 1;
	temp_matrix.m[0][1] = (3 * temp_matrix.m[0][1]) >> 1;
	temp_matrix.m[0][2] = (3 * temp_matrix.m[0][2]) >> 1;
	EfxSetRotMatrix(&temp_matrix);

	vert[0].vx = -size;
	vert[0].vy = -size;
	vert[0].vz = 0;
	vert[1].vx = size;
	vert[1].vy = -size;
	vert[1].vz = 0;
	vert[2].vx = -size;
	vert[2].vy = size;
	vert[2].vz = 0;
	vert[3].vx = size;
	vert[3].vy = size;
	vert[3].vz = 0;

	EfxRtps(&vert[0], &p[0]);
	EfxRtps(&vert[1], &p[1]);
	z = EfxRtps(&vert[2], &p[2]);

	EfxSetQuadUV(p, &flare_texture);
	p[2].v = flare_texture.coords.v2 - 1;
	p[3].v = flare_texture.coords.v3 - 1;

	p[0].r = colour->r >> 1;
	p[0].g = colour->g >> 1;
	p[0].b = colour->b >> 1;

	z >>= 3;

	if (z < LIGHT_MIN_Z)
		return NULL;

	z += LightSortCorrect;
	if (z <= 0)
		z = 1;

	EfxRtps(&vert[3], &p[3]);

	for (i = 0; i < 4; i++)
		EfxLocalView(&c, &temp_matrix, &vert[i], &view[i]);

	efx_bias = EFX_BIAS_LIGHT;	/* [A] psx-pc: the PC light bias */
	EfxAddPoly(z, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_DECAL, flare_texture.tpageid | 0x20, flare_texture.clutid, p, view);
	efx_bias = 0;

	return NULL;
#if 0 // the PSX primitives
	POLY_FT4 *poly;
	SVECTOR vert[4];
	SVECTOR direction;
	IMATRIX temp_matrix;
	int z;

	gte_ldtr(v1->vx, v1->vy, v1->vz);

	direction.vx = 0;
	direction.vy = 0;
	direction.vz = rotation;
	RotMatrixXYZ(&temp_matrix, &direction);

	/* the flare is 1.5 times wider than high */
	temp_matrix.m[0][0] = (3 * temp_matrix.m[0][0]) >> 1;
	temp_matrix.m[0][1] = (3 * temp_matrix.m[0][1]) >> 1;
	temp_matrix.m[0][2] = (3 * temp_matrix.m[0][2]) >> 1;
	ISetRotMatrix(&temp_matrix);

	vert[0].vx = -size;
	vert[0].vy = -size;
	vert[0].vz = 0;
	vert[1].vx = size;
	vert[1].vy = -size;
	vert[1].vz = 0;
	vert[2].vx = -size;
	vert[2].vy = size;
	vert[2].vz = 0;
	vert[3].vx = size;
	vert[3].vy = size;
	vert[3].vz = 0;

	gte_ldv3(&vert[0], &vert[1], &vert[2]);
	gte_rtpt();

	poly = (POLY_FT4 *)current->primptr;

	poly->u0 = flare_texture.coords.u0;
	poly->v0 = flare_texture.coords.v0;
	poly->u1 = flare_texture.coords.u1;
	poly->v1 = flare_texture.coords.v1;
	poly->u2 = flare_texture.coords.u2;
	poly->v2 = flare_texture.coords.v2 - 1;
	poly->u3 = flare_texture.coords.u3;
	poly->v3 = flare_texture.coords.v3 - 1;

	setPolyFT4(poly);
	setSemiTrans(poly, 1);

	poly->r0 = colour->r >> 1;
	poly->g0 = colour->g >> 1;
	poly->b0 = colour->b >> 1;

	gte_stsz(&z);
	z >>= 3;

	if (z < LIGHT_MIN_Z)
		return NULL;

	z += LightSortCorrect;
	if (z <= 0)
		z = 1;

	gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);

	gte_ldv0(&vert[3]);
	gte_rtps();

	poly->tpage = flare_texture.tpageid | 0x20;
	poly->clut = flare_texture.clutid;

	addPrim(&current->ot[z], poly);
	current->primptr += sizeof(POLY_FT4);

	gte_stsxy(&poly->x3);

	return NULL;
#endif
	return 0;
}

// [0x45A04] [D] [A]
// NOTE: the splash is drawn at height 50 (just below the road), not at smoke->position.vy.
// NOTE: [A] psx-pc: the PC effects drawing: the integer projection (EfxRtps: the OT index); the
// POLY_FT4 is a quad of the effects list (EfxAddPoly) on the ground (a decal) at the same OT
// index, its corners in view space with the float camera (EfxRtpsCam).
void DisplayWater(SMOKE *smoke)
{
	SVECTOR vert[4];
	EFX_VERT p[4];
	VECTOR4 view[4];
	int size;
	int z;
	int z1;
	int z2;
	int z3;
	int z4;

	EfxReadCamera();
	EfxSetRotMatrix(&inv_camera_matrix);
	EfxSetTransVector(dummy.vx, dummy.vy, dummy.vz);

	size = smoke->start_w;

	vert[0].vx = smoke->position.vx - size - camera_position.vx;
	vert[0].vy = 50 - camera_position.vy;
	vert[0].vz = smoke->position.vz + size - camera_position.vz;
	vert[1].vx = smoke->position.vx + size - camera_position.vx;
	vert[1].vy = 50 - camera_position.vy;
	vert[1].vz = smoke->position.vz + size - camera_position.vz;
	vert[2].vx = smoke->position.vx - size - camera_position.vx;
	vert[2].vy = 50 - camera_position.vy;
	vert[2].vz = smoke->position.vz - size - camera_position.vz;
	vert[3].vx = smoke->position.vx + size - camera_position.vx;
	vert[3].vy = 50 - camera_position.vy;
	vert[3].vz = smoke->position.vz - size - camera_position.vz;

	z1 = EfxRtpsCam(&vert[0], &p[0], &view[0]);
	z2 = EfxRtpsCam(&vert[1], &p[1], &view[1]);
	z3 = EfxRtpsCam(&vert[2], &p[2], &view[2]);
	z4 = EfxRtpsCam(&vert[3], &p[3], &view[3]);

	p[0].r = NightAmbient;
	p[0].g = NightAmbient;
	p[0].b = NightAmbient;
	EfxSetQuadUV(p, &sea_texture);

	z = (z1 + z2 + z3 + z4) >> 5;

	EfxAddPoly(z, 4, EFX_TEXTURED | EFX_DECAL, sea_texture.tpageid, sea_texture.clutid, p, view);
#if 0 // the PSX primitives
	POLY_FT4 *poly;
	SVECTOR vert[4];
	int size;
	int z;
	int z1;
	int z2;
	int z3;
	int z4;

	ISetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	size = smoke->start_w;

	vert[0].vx = smoke->position.vx - size - camera_position.vx;
	vert[0].vy = 50 - camera_position.vy;
	vert[0].vz = smoke->position.vz + size - camera_position.vz;
	vert[1].vx = smoke->position.vx + size - camera_position.vx;
	vert[1].vy = 50 - camera_position.vy;
	vert[1].vz = smoke->position.vz + size - camera_position.vz;
	vert[2].vx = smoke->position.vx - size - camera_position.vx;
	vert[2].vy = 50 - camera_position.vy;
	vert[2].vz = smoke->position.vz - size - camera_position.vz;
	vert[3].vx = smoke->position.vx + size - camera_position.vx;
	vert[3].vy = 50 - camera_position.vy;
	vert[3].vz = smoke->position.vz - size - camera_position.vz;

	gte_ldv3(&vert[0], &vert[1], &vert[2]);
	gte_rtpt();

	poly = (POLY_FT4 *)current->primptr;

	setPolyFT4(poly);
	poly->r0 = NightAmbient;
	poly->g0 = NightAmbient;
	poly->b0 = NightAmbient;
	poly->tpage = sea_texture.tpageid;

	gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
	gte_stsz3(&z1, &z2, &z3);

	gte_ldv0(&vert[3]);
	gte_rtps();

	poly->u0 = sea_texture.coords.u0;
	poly->v0 = sea_texture.coords.v0;
	poly->u1 = sea_texture.coords.u1;
	poly->v1 = sea_texture.coords.v1;
	poly->u2 = sea_texture.coords.u2;
	poly->v2 = sea_texture.coords.v2;
	poly->u3 = sea_texture.coords.u3;
	poly->v3 = sea_texture.coords.v3;
	poly->clut = sea_texture.clutid;

	gte_stsz(&z4);

	z = (z1 + z2 + z3 + z4) >> 5;

	addPrim(&current->ot[z], poly);

	gte_stsxy(&poly->x3);

	current->primptr += sizeof(POLY_FT4);
#endif
}

// [0x45CEC] [D] [A]
// NOTE: [A] psx-pc: the PC effects drawing: the integer projection (EfxRtps: the culling and the
// OT index); the POLY_G3 is a triangle of the effects list (EfxAddPoly) at the same OT index, its
// vertices in view space with the float camera (EfxRtpsCam).
void DisplaySpark(SMOKE *spark)
{
	SVECTOR v[3];
	EFX_VERT p[3];
	VECTOR4 view[3];
	int z;
	int i;
	short trans;

	EfxReadCamera();
	EfxSetRotMatrix(&inv_camera_matrix);
	EfxSetTransVector(dummy.vx, dummy.vy, dummy.vz);

	v[0].vx = spark->position.vx - camera_position.vx;
	v[0].vy = spark->position.vy - camera_position.vy;
	v[0].vz = spark->position.vz - camera_position.vz;

	v[1].vx = v[0].vx + 5;
	v[1].vy = v[0].vy;
	v[1].vz = v[0].vz + 5;

	v[2].vx = spark->final_tail_pos.vx - camera_position.vx;
	v[2].vy = spark->final_tail_pos.vy - camera_position.vy;
	v[2].vz = spark->final_tail_pos.vz - camera_position.vz;

	EfxRtpsCam(&v[0], &p[0], &view[0]);
	EfxRtpsCam(&v[1], &p[1], &view[1]);
	z = EfxRtpsCam(&v[2], &p[2], &view[2]);

	/* the original shifts the unsigned 16-bit transparency and stores the low byte */
	trans = spark->transparency;

	if (spark->start_w == 2)
	{
		/* a green glass shard spark (red-brown in the level 6 desert) */
		if (GameLevel == 6)
		{
			for (i = 0; i < 3; i++)
			{
				p[i].r = 160;
				p[i].g = 60;
				p[i].b = 50;
			}
		}
		else
		{
			p[0].r = 0;
			p[0].g = (unsigned short)trans >> 2;
			p[0].b = 0;
			p[1].r = 0;
			p[1].g = (unsigned short)trans >> 2;
			p[1].b = 0;

			if (gNight != 0)
			{
				p[2].r = 20;
				p[2].g = 10;
				p[2].b = 0;
			}
			else
			{
				p[2].r = (128 - trans) >> 2;
				p[2].g = 32;
				p[2].b = 0;
			}
		}
	}
	else
	{
		p[0].r = (unsigned char)trans;
		p[0].g = (unsigned char)trans;
		p[0].b = (unsigned short)trans >> 1;
		p[1].r = (unsigned char)trans;
		p[1].g = (unsigned char)trans;
		p[1].b = (unsigned short)trans >> 1;
		p[2].r = (unsigned char)trans;
		p[2].g = 0;
		p[2].b = 0;
	}

	if (z > 50)
		EfxAddPoly(z >> 3, 3, EFX_GOURAUD, 0, 0, p, view);
#if 0 // the PSX primitives
	POLY_G3 *poly;
	SVECTOR v[3];
	int z;
	short trans;

	SetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	v[0].vx = spark->position.vx - camera_position.vx;
	v[0].vy = spark->position.vy - camera_position.vy;
	v[0].vz = spark->position.vz - camera_position.vz;

	v[1].vx = v[0].vx + 5;
	v[1].vy = v[0].vy;
	v[1].vz = v[0].vz + 5;

	v[2].vx = spark->final_tail_pos.vx - camera_position.vx;
	v[2].vy = spark->final_tail_pos.vy - camera_position.vy;
	v[2].vz = spark->final_tail_pos.vz - camera_position.vz;

	gte_ldv3(&v[0], &v[1], &v[2]);
	gte_rtpt();

	poly = (POLY_G3 *)current->primptr;
	setPolyG3(poly);

	/* the original shifts the unsigned 16-bit transparency and stores the low byte */
	trans = spark->transparency;

	if (spark->start_w == 2)
	{
		/* a green glass shard spark (red-brown in the level 6 desert) */
		if (GameLevel == 6)
		{
			poly->r0 = 160;
			poly->g0 = 60;
			poly->b0 = 50;
			poly->r1 = 160;
			poly->g1 = 60;
			poly->b1 = 50;
			poly->r2 = 160;
			poly->g2 = 60;
			poly->b2 = 50;
		}
		else
		{
			poly->r0 = 0;
			poly->g0 = (unsigned short)trans >> 2;
			poly->b0 = 0;
			poly->r1 = 0;
			poly->g1 = (unsigned short)trans >> 2;
			poly->b1 = 0;

			if (gNight != 0)
			{
				poly->r2 = 20;
				poly->g2 = 10;
				poly->b2 = 0;
			}
			else
			{
				poly->r2 = (128 - trans) >> 2;
				poly->g2 = 32;
				poly->b2 = 0;
			}
		}
	}
	else
	{
		poly->r0 = (unsigned char)trans;
		poly->g0 = (unsigned char)trans;
		poly->b0 = (unsigned short)trans >> 1;
		poly->r1 = (unsigned char)trans;
		poly->g1 = (unsigned char)trans;
		poly->b1 = (unsigned short)trans >> 1;
		poly->r2 = (unsigned char)trans;
		poly->g2 = 0;
		poly->b2 = 0;
	}

	gte_stsz(&z);

	if (z > 50)
	{
		gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);

		addPrim(&current->ot[z >> 3], poly);
		current->primptr += sizeof(POLY_G3);
	}
#endif
}

// [0x466D4] [D]
void GetSmokeDrift(IVECTOR *Wind)
{
	if (SmokeCnt != CameraCnt)
	{
		SmokeCnt = CameraCnt;

		SinTabIndex1 = (SinTabIndex1 + 3) & 0xFFF;
		SinTabIndex2 = (SinTabIndex2 + 5) & 0xFFF;
		SinTabIndex3 = (SinTabIndex3 + 7) & 0xFFF;

		SinX = RSIN(SinTabIndex1) + RSIN(SinTabIndex2);
		CosX = RSIN(SinTabIndex1 + 1024) + RSIN(SinTabIndex2 + 1024);

		WindMagnitude = RSIN(SinTabIndex3) >> 10;
	}

	Wind->vy = 0;
	Wind->vx = (WindMagnitude * CosX) >> 12;
	Wind->vz = (-WindMagnitude * SinX) >> 12;
}

// [A] psx-pc: the pixels of the sun that the PC sun test (EfxSunPixels) found last frame, in place of
// the 16 x 10 pixels around the sun that the PSX copied (DR_MOVE) and read back (StoreImage)
static int lensflare_sun_pixels;

// [0x46E44] [D] [A]
// NOTE: [A] on the host the pixel count stops at the end of lensflare_buffer[160]; the
// original reads 12 rows of 14 (168) shorts, 8 past the end.
// NOTE: [A] psx-pc: the PC effects drawing: the sun is projected by the integer projection
// (EfxRtps); the POLY_FT4s are 2D quads of the effects list (EfxAddPoly, EFX_SCREEN) at the same
// OT index. The DR_MOVE that grabbed the pixels around the sun, and their count next frame, is
// the sun test of the PC DrawLensFlare (EfxSunPixels: an 8 x 8 square at the far end of the depth
// buffer, the pixels of it the world drawn so far does not cover), at the same place and with the
// same screen bounds; lensflare_buffer is not read.
// NOTE: guess: flare_col = the pixels of the test * 116 / 64: an uncovered sun counts as a grab
// all white (the 116 shorts the count reads on the host).
// NOTE: [A] psx-pc: no flare where the sun is not drawn (rain, GameLevel 3): the PSX had no white
// pixels to count there, the sun test only tells that nothing is in front of it.
void DrawLensFlare(void)
{
	static char last_attempt_failed;

	int flare_col;
	int i;
	int dx;
	int dy;
	int distance;
	int intensity;
	int gap;
	int fsize;
	int x;
	int y;
	FLAREREC *pFlareInfo;
	EFX_VERT p[4];
	EFX_VERT sun;
	RECT16 rect;
	CVECTOR col;
	DVECTOR pos;
	int flarez;

	rect = lensflare_source;

	col.r = col.g = col.b = (gNight != 0) ? 96 : 255;

	EfxReadCamera();
	EfxSetRotMatrix(&inv_camera_matrix);
	EfxSetTransVector(dummy.vx, dummy.vy, dummy.vz);

	if (gNight != 0)
		flarez = EfxRtps(&moon_position, &sun);
	else
		flarez = EfxRtps(&sun_position, &sun);

	pos.vx = sun.x;
	pos.vy = sun.y;

	/* how much of the sun was visible: the sun test of last frame */
	flare_col = 0;

	if (last_attempt_failed == 0 && gRainCount == 0 && GameLevel != 3)
		flare_col = lensflare_sun_pixels * 116 / 64;

	dx = pos.vx - FLARE_SCREEN_CX;
	dy = pos.vy - FLARE_SCREEN_CY;
	distance = ISquareRoot0(dx * dx + dy * dy);

	if (flarez > 0 && distance < 500)
	{
		if (gNight == 0 && gRainCount == 0 && GameLevel != 3)
		{
			DisplaySun(&pos, &col, 11, flare_col);
			add_haze(((60 - (distance >> 1)) * flare_col) >> 5, ((60 - (distance >> 1)) * flare_col) >> 6, 7);
		}

		intensity = flare_col / 3 - 80 * distance / 500;

		if (gNight != 0)
			intensity >>= 1;

		if (intensity >= 0 && flare_col != 0)
		{
			pFlareInfo = flare_info;

			for (i = 0; i < NUM_FLARES; i++, pFlareInfo++)
			{
				gap = 2 * (128 - pFlareInfo->gapmod);
				fsize = pFlareInfo->size;

				y = dy * gap / 256 + FLARE_SCREEN_CY - (fsize >> 1);
				x = dx * gap / 256 + FLARE_SCREEN_CX - ((fsize * 3) >> 2);

				p[0].x = x;
				p[0].y = y;
				p[1].x = x + ((fsize * 3) >> 1);
				p[1].y = y;
				p[2].x = x;
				p[2].y = y + fsize;
				p[3].x = x + ((fsize * 3) >> 1);
				p[3].y = y + fsize;

				p[0].r = (pFlareInfo->transparency.r * intensity) >> 6;
				p[0].g = (pFlareInfo->transparency.g * intensity) >> 6;
				p[0].b = (pFlareInfo->transparency.b * intensity) >> 6;

				EfxSetQuadUV(p, &lensflare_texture);
				p[2].v = lensflare_texture.coords.v2 - 4;
				p[3].v = lensflare_texture.coords.v3 - 4;

				EfxAddPoly(FLARE_OT, 4, EFX_TEXTURED | EFX_SEMITRANS | EFX_SCREEN, lensflare_texture.tpageid | 0x20, lensflare_texture.clutid, p, NULL);
			}
		}
	}

	/* grab the pixels around the sun for the next frame */
	rect.x = pos.vx - 8;
	rect.y = pos.vy - 4;

	if (rect.x >= 0 && rect.y >= 0 && rect.x + 16 < 513 && rect.y + 10 < 241)
	{
		last_attempt_failed = 0;

		lensflare_sun_pixels = EfxSunPixels(pos.vx, pos.vy);
	}
	else
	{
		last_attempt_failed = 1;
	}
#if 0 // the PSX primitives
	static char last_attempt_failed;

	int flare_col;
	int i;
	int j;
	short *pbuffer;
	int dx;
	int dy;
	int distance;
	int intensity;
	int gap;
	int fsize;
	int x;
	int y;
	FLAREREC *pFlareInfo;
	POLY_FT4 *poly;
	DR_MOVE *sample;
	RECT16 rect;
	CVECTOR col;
	DVECTOR pos;
	int flarez;

	rect = lensflare_source;

	col.r = col.g = col.b = (gNight != 0) ? 96 : 255;

	ISetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	if (gNight != 0)
	{
		gte_ldv0(&moon_position);
	}
	else
	{
		gte_ldv0(&sun_position);
	}

	gte_rtps();
	gte_stsxy(&pos);
	gte_stsz(&flarez);

	/* how much of the sun was visible: white pixels around it, grabbed last frame */
	flare_col = 0;

	if (last_attempt_failed == 0)
	{
		pbuffer = lensflare_buffer;
		StoreImage(&rect, (u_long *)lensflare_buffer);

		for (i = 2; i < 14; i++)
		{
			for (j = 9; j >= 0; j--)
			{
#ifndef PSX
				if (pbuffer >= lensflare_buffer + 160)
					break;
#endif
				if (*pbuffer == -1 || *pbuffer == 0x7FFF)
					flare_col++;

				pbuffer++;
			}

			pbuffer += 4;
		}
	}

	dx = pos.vx - FLARE_SCREEN_CX;
	dy = pos.vy - FLARE_SCREEN_CY;
	distance = ISquareRoot0(dx * dx + dy * dy);

	if (flarez > 0 && distance < 500)
	{
		if (gNight == 0 && gRainCount == 0 && GameLevel != 3)
		{
			DisplaySun(&pos, &col, 11, flare_col);
			add_haze(((60 - (distance >> 1)) * flare_col) >> 5, ((60 - (distance >> 1)) * flare_col) >> 6, 7);
		}

		intensity = flare_col / 3 - 80 * distance / 500;

		if (gNight != 0)
			intensity >>= 1;

		if (intensity >= 0 && flare_col != 0)
		{
			pFlareInfo = flare_info;

			for (i = 0; i < NUM_FLARES; i++, pFlareInfo++)
			{
				gap = 2 * (128 - pFlareInfo->gapmod);
				fsize = pFlareInfo->size;

				poly = (POLY_FT4 *)current->primptr;

				setPolyFT4(poly);
				setSemiTrans(poly, 1);

				y = dy * gap / 256 + FLARE_SCREEN_CY - (fsize >> 1);
				x = dx * gap / 256 + FLARE_SCREEN_CX - ((fsize * 3) >> 2);

				poly->x0 = x;
				poly->y0 = y;
				poly->x1 = x + ((fsize * 3) >> 1);
				poly->y1 = y;
				poly->x2 = x;
				poly->y2 = y + fsize;
				poly->x3 = x + ((fsize * 3) >> 1);
				poly->y3 = y + fsize;

				poly->r0 = (pFlareInfo->transparency.r * intensity) >> 6;
				poly->g0 = (pFlareInfo->transparency.g * intensity) >> 6;
				poly->b0 = (pFlareInfo->transparency.b * intensity) >> 6;

				poly->u0 = lensflare_texture.coords.u0;
				poly->v0 = lensflare_texture.coords.v0;
				poly->u1 = lensflare_texture.coords.u1;
				poly->v1 = lensflare_texture.coords.v1;
				poly->u2 = lensflare_texture.coords.u2;
				poly->v2 = lensflare_texture.coords.v2 - 4;
				poly->u3 = lensflare_texture.coords.u3;
				poly->v3 = lensflare_texture.coords.v3 - 4;
				poly->clut = lensflare_texture.clutid;
				poly->tpage = lensflare_texture.tpageid | 0x20;

				addPrim(&current->ot[FLARE_OT], poly);
				current->primptr += sizeof(POLY_FT4);
			}
		}
	}

	/* grab the pixels around the sun for the next frame */
	rect.x = pos.vx - 8;
	rect.y = pos.vy - 4;

	if (rect.x >= 0 && rect.y >= 0 && rect.x + 16 < 513 && rect.y + 10 < 241)
	{
		last_attempt_failed = 0;

		rect.y += current->disp.disp.y;

		sample = (DR_MOVE *)current->primptr;
		SetDrawMove(sample, &rect, lensflare_source.x, lensflare_source.y);

		addPrim(&current->ot[FLARE_MOVE_OT], sample);
		current->primptr += sizeof(DR_MOVE);
	}
	else
	{
		last_attempt_failed = 1;
	}
#endif
}

// [0x47824] [D]
// NOTE: type is (palette << 16) | kind: kind >= 8 uses ispeed as is and grey debris.
void Setup_Debris(IVECTOR *ipos, IVECTOR *ispeed, int num_debris, int type)
{
	int i;
	int num;
	int seed;
	int kind;
	int pal;
	int vx;
	int vy;
	int vz;
	DEBRIS *mydebris;

	pal = type >> 16;
	kind = type & 0xFFFF;

	for (i = 0; i < num_debris; i++)
	{
		if (next_debris >= MAX_DEBRIS)
			num = -1;
		else
			num = debris_alloc[next_debris++];

		if (num == -1)
			break;

		mydebris = &debris[num];
		mydebris->position.vx = ipos->vx;
		mydebris->position.vy = ipos->vy;
		mydebris->position.vz = ipos->vz;

		if (kind >= 8)
		{
			vx = ispeed->vx;
			vy = ispeed->vy;
			vz = ispeed->vz;

			mydebris->step = 2;
			mydebris->rgb.r = 60;
			mydebris->rgb.g = 60;
			mydebris->rgb.b = 60;
		}
		else
		{
			seed = (short)rand();

			vy = 2 * (seed & 0x7F00) * num_debris;
			vx = (ispeed->vx + ((seed & 0x7F) - 64) * num_debris) << 10;
			vz = ispeed->vz + 2 * ((rand() & 0x7FFF) - 0x4000) * num_debris;

			mydebris->step = seed;

			/* a car's palette colour */
			if (pal >= 2)
				pal = (unsigned char)civilian_ai_data[pal - 2].palette + 1;

			mydebris->rgb.r = debris_colour[pal].r;
			mydebris->rgb.g = debris_colour[pal].g;
			mydebris->rgb.b = debris_colour[pal].b;

			if (gNight != 0)
			{
				mydebris->rgb.r >>= 1;
				mydebris->rgb.g >>= 1;
				mydebris->rgb.b >>= 1;
			}
		}

		mydebris->type = kind & 7;
		mydebris->direction.vx = vx >> 12;
		mydebris->direction.vy = -(vy >> 12);
		mydebris->direction.vz = vz >> 12;
		mydebris->life = 128;
		mydebris->flags = DEBRIS_FLAG_ACTIVE;
		mydebris->pos = i & 0x1F;
	}
}

// [0x47A90] [D]
// NOTE: SmokeType 1 black smoke, 2 white, 4 flame, 5 slow white, 6 object smoke, else dust.
void Setup_Smoke(IVECTOR *ipos, int start_w, int end_w, int SmokeType, int WheelSpeed, IVECTOR *Drift, int Exhaust)
{
	int num;
	SMOKE *mysmoke;

	num = AllocateSmoke();
	if (num == -1)
		return;

	mysmoke = &smoke[num];

	if (SmokeType == 4)
	{
		mysmoke->position.vx = ipos->vx;
		mysmoke->position.vy = ipos->vy;
		mysmoke->position.vz = ipos->vz;
		mysmoke->start_w = start_w;
		mysmoke->final_w = end_w;
		mysmoke->step = ((end_w - start_w) / 128) * 4;
		mysmoke->flags = SMOKE_FLAG_FLAME | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
		mysmoke->life = 20;
		mysmoke->halflife = 10;

		if (WheelSpeed > 200000)
			mysmoke->transparency = (800000 - WheelSpeed) >> 11;
		else
			mysmoke->transparency = 255;

		mysmoke->t_step = (end_w - start_w) >> 2;
	}
	else if (SmokeType == 1)
	{
		if (Exhaust != 0)
		{
			mysmoke->position.vx = ipos->vx + (rand() & 0x3F);
			mysmoke->position.vy = ipos->vy;
			mysmoke->position.vz = ipos->vz + (rand() & 0x3F);
			mysmoke->flags = SMOKE_FLAG_BLACK | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
			mysmoke->transparency = 140;
			mysmoke->t_step = 2;
		}
		else
		{
			mysmoke->position.vx = ipos->vx;
			mysmoke->position.vy = ipos->vy;
			mysmoke->position.vz = ipos->vz;

			if (WheelSpeed > 200000)
				mysmoke->transparency = (800000 - WheelSpeed) >> 11;
			else
				mysmoke->transparency = 255;

			mysmoke->t_step = (end_w - start_w) >> 5;
		}

		mysmoke->start_w = start_w;
		mysmoke->final_w = end_w;
		mysmoke->step = ((end_w - start_w) / 128) * 4;
		mysmoke->flags = SMOKE_FLAG_BLACK | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
		mysmoke->life = 40;
		mysmoke->halflife = 20;
	}
	else if (SmokeType == 2 || SmokeType == 5)
	{
		if (Exhaust != 0)
		{
			mysmoke->position.vx = ipos->vx + (rand() & 7);
			mysmoke->position.vy = ipos->vy;
			mysmoke->position.vz = ipos->vz + (rand() & 7);
			mysmoke->flags = SMOKE_FLAG_EXHAUST | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
			mysmoke->transparency = 70;
			mysmoke->t_step = 2;
		}
		else
		{
			mysmoke->position.vx = ipos->vx + (rand() & 0x3F);
			mysmoke->position.vy = ipos->vy;
			mysmoke->position.vz = ipos->vz + (rand() & 0x3F);
			mysmoke->flags = SMOKE_FLAG_WHITE | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
		}

		mysmoke->start_w = start_w;
		mysmoke->final_w = end_w;

		if (SmokeType == 5)
		{
			mysmoke->life = 32;
			mysmoke->step = ((end_w - start_w) / 32) * 4;
			mysmoke->t_step = (end_w - start_w) >> 5;
			mysmoke->transparency = WheelSpeed;
		}
		else
		{
			mysmoke->t_step = (end_w - start_w) >> 6;
			mysmoke->life = 128;
			mysmoke->transparency = 80;
			mysmoke->step = ((end_w - start_w) / 128) * 8;
		}

		mysmoke->halflife = 64;
	}
	else if (SmokeType == 6)
	{
		mysmoke->position.vx = ipos->vx;
		mysmoke->position.vy = ipos->vy;
		mysmoke->position.vz = ipos->vz;
		mysmoke->transparency = 160;
		mysmoke->step = 20;
		mysmoke->life = 178;
		mysmoke->flags = SMOKE_FLAG_OBJECT | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
		mysmoke->t_step = 5;
		mysmoke->start_w = start_w;
		mysmoke->final_w = end_w;
		mysmoke->halflife = 32;
	}
	else
	{
		mysmoke->position.vx = ipos->vx + (rand() & 0x3F);
		mysmoke->position.vy = ipos->vy;
		mysmoke->position.vz = ipos->vz + (rand() & 0x3F);
		mysmoke->flags = SMOKE_FLAG_DUST | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
		mysmoke->transparency = 60;
		mysmoke->t_step = 5;
		mysmoke->start_w = start_w;
		mysmoke->final_w = end_w;
		mysmoke->step = ((end_w - start_w) / 128) * 8;
		mysmoke->life = 128;
		mysmoke->halflife = 64;
	}

	if (Exhaust != 0)
	{
		mysmoke->drift.vx = Drift->vx;
		mysmoke->drift.vy = Drift->vy;
		mysmoke->drift.vz = Drift->vz;
		mysmoke->drift_change.vx = 0;
		mysmoke->drift_change.vy = 0;
		mysmoke->drift_change.vz = 0;
	}
	else
	{
		mysmoke->drift.vx = 0;
		mysmoke->drift.vy = 0;
		mysmoke->drift.vz = 0;

		/* short-lived smoke and flames rise */
		if ((unsigned char)mysmoke->life < 40 || SmokeType == 4)
		{
			mysmoke->drift_change.vx = 0;
			mysmoke->drift_change.vy = 1;
			mysmoke->drift_change.vz = 0;
		}
		else
		{
			mysmoke->drift_change.vx = Drift->vx;
			mysmoke->drift_change.vy = Drift->vy;
			mysmoke->drift_change.vz = Drift->vz;
		}
	}
}

/* [A] psx-pc: the tyre smoke of the front wheels for the PC tyre tracks of all 4 wheels
   (shadow.c PcTyreTracks_Update; the PSX smokes the rear wheels in AddTyreTrack). A pool of its
   own with its own random numbers, so the smoke table, next_smoke and rand() of the step do not
   change; HandleDebris moves and draws it as its smoke. */
#define PC_SMOKE_COUNT			32

static SMOKE pcSmoke[PC_SMOKE_COUNT];
static unsigned int pcSmokeSeed = 1;

// [A]
static int PcSmokeRand(void)
{
	pcSmokeSeed = pcSmokeSeed * 0x41C64E6Du + 0x3039u;
	return (pcSmokeSeed >> 16) & 0x7FFF;
}

// [A]
// Setup_Smoke(ipos, 100, 500, 2 (3 on grass), 0, Wind, 0) into pcSmoke; the wind of the frame
// as GetSmokeDrift gives it, read without advancing it.
void PcSmoke_AddTyre(IVECTOR *ipos, int grass)
{
	SMOKE *sm;
	int i;
	int start_w = 100;
	int end_w = 500;

	sm = NULL;
	for (i = 0; i < PC_SMOKE_COUNT; i++)
	{
		if ((pcSmoke[i].flags & SMOKE_FLAG_ACTIVE) == 0)
		{
			sm = &pcSmoke[i];
			break;
		}
	}

	if (sm == NULL)
		return;

	sm->position.vx = ipos->vx + (PcSmokeRand() & 0x3F);
	sm->position.vy = ipos->vy;
	sm->position.vz = ipos->vz + (PcSmokeRand() & 0x3F);
	sm->start_w = start_w;
	sm->final_w = end_w;
	sm->life = 128;
	sm->halflife = 64;

	if (grass)
	{
		sm->flags = SMOKE_FLAG_DUST | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
		sm->transparency = 60;
		sm->t_step = 5;
		sm->step = ((end_w - start_w) / 128) * 8;
	}
	else
	{
		sm->flags = SMOKE_FLAG_WHITE | SMOKE_FLAG_SMOKE | SMOKE_FLAG_ACTIVE;
		sm->transparency = 80;
		sm->t_step = (end_w - start_w) >> 6;
		sm->step = ((end_w - start_w) / 128) * 8;
	}

	sm->drift.vx = 0;
	sm->drift.vy = 0;
	sm->drift.vz = 0;
	sm->drift_change.vx = (WindMagnitude * CosX) >> 12;
	sm->drift_change.vy = 0;
	sm->drift_change.vz = (-WindMagnitude * SinX) >> 12;
}

// [A]
// The smoke part of HandleDebris for pcSmoke: draw, grow, drift, fade.
static void PcSmoke_Handle(void)
{
	SMOKE *sm;
	int i;

	for (i = 0, sm = pcSmoke; i < PC_SMOKE_COUNT; i++, sm++)
	{
		if ((sm->flags & SMOKE_FLAG_ACTIVE) == 0)
			continue;

		DisplaySmoke(sm);

		if (pauseflag != 0)
			continue;

		if (sm->start_w < SMOKE_MAX_W)
			sm->start_w += sm->step;

		sm->position.vx += sm->drift.vx;
		sm->position.vy += sm->drift.vy;
		sm->position.vz += sm->drift.vz;

		if ((unsigned char)sm->halflife < (unsigned char)sm->life)
		{
			sm->drift.vx -= sm->drift_change.vx;
			sm->drift.vy -= sm->drift_change.vy;
			sm->drift.vz -= sm->drift_change.vz;
		}

		sm->transparency -= sm->t_step;

		if (sm->transparency <= 0)
		{
			sm->transparency = 0;
			sm->life = 1;
		}

		if (--sm->life == 0)
			sm->flags = 0;
	}
}

// [0x47FA4] [D]
// NOTE: SparkType 1 white, 2 glass, else long-lived sparks.
void Setup_Sparks(IVECTOR *ipos, IVECTOR *ispeed, int num_sparks, char SparkType)
{
	int i;
	int num;
	int seed;
	int vx;
	int vy;
	SMOKE *mysmoke;

	if (pauseflag != 0)
		return;

	for (i = 0; i < num_sparks; i++)
	{
		num = AllocateSmoke();
		if (num < 0)
			break;

		seed = (short)rand();

		mysmoke = &smoke[num];
		mysmoke->position.vx = ipos->vx;
		mysmoke->position.vy = ipos->vy;
		mysmoke->position.vz = ipos->vz;
		mysmoke->drift = mysmoke->position;
		mysmoke->final_tail_pos = mysmoke->position;

		/* NOTE: the original writes an unnamed short right after SMOKE.num (offset 78) */
		((short *)&mysmoke->num)[1] = (i * 4) & 0xFF;

		mysmoke->step = seed & 0x3F;
		mysmoke->flags = SMOKE_FLAG_SPARK | SMOKE_FLAG_ACTIVE;

		vx = (ispeed->vx - 0x4000 + (seed & 0x7F00)) * 4;
		vy = (ispeed->vy + (seed & 0x7F)) << 10;

		mysmoke->drift_change.vx = vx >> 12;
		mysmoke->drift_change.vy = -(vy >> 12);
		mysmoke->drift_change.vz = (ispeed->vz - 64 + (rand() & 0x7F)) >> 2;

		if (SparkType == 1)
		{
			mysmoke->transparency = 200;
			mysmoke->life = 10;
			mysmoke->t_step = 2;
			mysmoke->start_w = 0;
		}
		else if (SparkType == 2)
		{
			mysmoke->life = 10;
			mysmoke->transparency = 255;
			mysmoke->t_step = 2;
			mysmoke->start_w = 2;
		}
		else
		{
			mysmoke->life = 40;
			mysmoke->transparency = 255;
			mysmoke->t_step = 10;
			mysmoke->start_w = 1;
		}
	}
}

// [0x481C8] [D] [A]
// NOTE: leaves are passed as DEBRIS (LEAF starts with the same fields); type 1 (leaf) and
// 2 (litter) are drawn as gouraud quads, the rest as triangles.
// NOTE: [A] psx-pc: the PC effects drawing: the integer projection HandleDebris set (EfxRtps: the
// culling and the OT index); the POLY_FT3 / POLY_GT4 are primitives of the effects list
// (EfxAddPoly) at the same OT index, their vertices in view space with the float camera
// HandleDebris read (EfxReadCamera, EfxRtpsCam); the life write of far debris is kept (but in the
// rear view mirror, poly_mirror_view). Nothing is drawn with gDrawDebris off (the motel options).
void DisplayDebris(DEBRIS *debris, char type)
{
	int pos;
	int z;
	unsigned int rgb;
	unsigned int rgb1;
	unsigned int rgb3;
	TRI_POINT *tv;
	IVECTOR debrisvec;
	SVECTOR v[4];
	EFX_VERT p[4];
	VECTOR4 view[4];

	pos = debris->pos;

	debrisvec.vx = debris->position.vx - camera_position.vx;
	debrisvec.vy = debris->position.vy - camera_position.vy;
	debrisvec.vz = debris->position.vz - camera_position.vz;

	if (debrisvec.vx < -DEBRIS_VIEW_DIST || debrisvec.vz < -DEBRIS_VIEW_DIST || debrisvec.vx > DEBRIS_VIEW_DIST || debrisvec.vz > DEBRIS_VIEW_DIST)
	{
		if (!poly_mirror_view)
			debris->life = 1;

		return;
	}

	if (!gDrawDebris)
		return;

	tv = &debris_rot_table[(unsigned char)debris->type][(pos >> 3) & (DEBRIS_ROT_STEPS - 1)];

	v[0].vx = tv->v0.vx + debrisvec.vx;
	v[0].vy = tv->v0.vy + debrisvec.vy;
	v[0].vz = tv->v0.vz + debrisvec.vz;
	v[1].vx = tv->v1.vx + debrisvec.vx;
	v[1].vy = tv->v1.vy + debrisvec.vy;
	v[1].vz = tv->v1.vz + debrisvec.vz;
	v[2].vx = tv->v2.vx + debrisvec.vx;
	v[2].vy = tv->v2.vy + debrisvec.vy;
	v[2].vz = tv->v2.vz + debrisvec.vz;

	EfxRtpsCam(&v[0], &p[0], &view[0]);
	EfxRtpsCam(&v[1], &p[1], &view[1]);
	z = EfxRtpsCam(&v[2], &p[2], &view[2]);

	if ((unsigned char)(type - 1) >= 2)
	{
		p[0].u = debris_texture.coords.u0;
		p[0].v = debris_texture.coords.v0;
		p[1].u = debris_texture.coords.u1;
		p[1].v = debris_texture.coords.v1;
		p[2].u = debris_texture.coords.u2;
		p[2].v = debris_texture.coords.v2;

		p[0].r = debris->rgb.r;
		p[0].g = debris->rgb.g;
		p[0].b = debris->rgb.b;

		if (z >= DEBRIS_MIN_Z)
			EfxAddPoly(z >> 3, 3, EFX_TEXTURED, debris_texture.tpageid, debris_texture.clutid, p, view);
	}
	else
	{
		/* the fourth corner mirrors the first through the centre */
		v[3].vx = debrisvec.vx - tv->v0.vx;
		v[3].vy = debrisvec.vy - tv->v0.vy;
		v[3].vz = debrisvec.vz - tv->v0.vz;

		EfxSetQuadUV(p, &litter_texture);

		if (z >= DEBRIS_MIN_Z)
		{
			EfxRtpsCam(&v[3], &p[3], &view[3]);

			/* the original adds to the packed colour word: a channel overflow carries */
			rgb = (debris->rgb.b << 16) | (debris->rgb.g << 8) | debris->rgb.r;
			rgb1 = rgb + 0x202020;
			rgb3 = rgb + 0x606060;

			p[0].r = rgb;
			p[0].g = rgb >> 8;
			p[0].b = rgb >> 16;
			p[2].r = rgb;
			p[2].g = rgb >> 8;
			p[2].b = rgb >> 16;
			p[1].r = rgb1;
			p[1].g = rgb1 >> 8;
			p[1].b = rgb1 >> 16;
			p[3].r = rgb3;
			p[3].g = rgb3 >> 8;
			p[3].b = rgb3 >> 16;

			EfxAddPoly(z >> 3, 4, EFX_TEXTURED | EFX_GOURAUD, litter_texture.tpageid, litter_texture.clutid, p, view);
		}
	}
#if 0 // the PSX primitives
	int pos;
	int z;
	unsigned int rgb;
	unsigned int rgb1;
	unsigned int rgb3;
	TRI_POINT *tv;
	POLY_FT3 *poly;
	POLY_GT4 *poly1;
	VECTOR debrisvec;
	SVECTOR v[4];

	pos = debris->pos;

	debrisvec.vx = debris->position.vx - camera_position.vx;
	debrisvec.vy = debris->position.vy - camera_position.vy;
	debrisvec.vz = debris->position.vz - camera_position.vz;

	if (debrisvec.vx < -DEBRIS_VIEW_DIST || debrisvec.vz < -DEBRIS_VIEW_DIST || debrisvec.vx > DEBRIS_VIEW_DIST || debrisvec.vz > DEBRIS_VIEW_DIST)
	{
		debris->life = 1;
		return;
	}

	tv = &debris_rot_table[(unsigned char)debris->type][(pos >> 3) & (DEBRIS_ROT_STEPS - 1)];

	v[0].vx = tv->v0.vx + debrisvec.vx;
	v[0].vy = tv->v0.vy + debrisvec.vy;
	v[0].vz = tv->v0.vz + debrisvec.vz;
	v[1].vx = tv->v1.vx + debrisvec.vx;
	v[1].vy = tv->v1.vy + debrisvec.vy;
	v[1].vz = tv->v1.vz + debrisvec.vz;
	v[2].vx = tv->v2.vx + debrisvec.vx;
	v[2].vy = tv->v2.vy + debrisvec.vy;
	v[2].vz = tv->v2.vz + debrisvec.vz;

	gte_ldv3(&v[0], &v[1], &v[2]);
	gte_rtpt();

	if ((unsigned char)(type - 1) >= 2)
	{
		poly = (POLY_FT3 *)current->primptr;

		setPolyFT3(poly);

		poly->u0 = debris_texture.coords.u0;
		poly->v0 = debris_texture.coords.v0;
		poly->u1 = debris_texture.coords.u1;
		poly->v1 = debris_texture.coords.v1;
		poly->u2 = debris_texture.coords.u2;
		poly->v2 = debris_texture.coords.v2;

		gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
		gte_stsz(&z);

		poly->r0 = debris->rgb.r;
		poly->g0 = debris->rgb.g;
		poly->b0 = debris->rgb.b;
		poly->tpage = debris_texture.tpageid;
		poly->clut = debris_texture.clutid;

		if (z >= DEBRIS_MIN_Z)
		{
			addPrim(&current->ot[z >> 3], poly);
			current->primptr += sizeof(POLY_FT3);
		}
	}
	else
	{
		poly1 = (POLY_GT4 *)current->primptr;

		/* the fourth corner mirrors the first through the centre */
		v[3].vx = debrisvec.vx - tv->v0.vx;
		v[3].vy = debrisvec.vy - tv->v0.vy;
		v[3].vz = debrisvec.vz - tv->v0.vz;

		poly1->u0 = litter_texture.coords.u0;
		poly1->v0 = litter_texture.coords.v0;
		poly1->clut = litter_texture.clutid;
		poly1->u1 = litter_texture.coords.u1;
		poly1->v1 = litter_texture.coords.v1;
		poly1->tpage = litter_texture.tpageid;
		poly1->u2 = litter_texture.coords.u2;
		poly1->v2 = litter_texture.coords.v2;
		poly1->u3 = litter_texture.coords.u3;
		poly1->v3 = litter_texture.coords.v3;

		gte_stsxy3(&poly1->x0, &poly1->x1, &poly1->x2);
		gte_stsz(&z);

		if (z >= DEBRIS_MIN_Z)
		{
			gte_ldv0(&v[3]);
			gte_rtps();

			setPolyGT4(poly1);

			/* the original adds to the packed colour word: a channel overflow carries */
			rgb = (debris->rgb.b << 16) | (debris->rgb.g << 8) | debris->rgb.r;
			rgb1 = rgb + 0x202020;
			rgb3 = rgb + 0x606060;

			poly1->r0 = rgb;
			poly1->g0 = rgb >> 8;
			poly1->b0 = rgb >> 16;
			poly1->r2 = rgb;
			poly1->g2 = rgb >> 8;
			poly1->b2 = rgb >> 16;
			poly1->r1 = rgb1;
			poly1->g1 = rgb1 >> 8;
			poly1->b1 = rgb1 >> 16;
			poly1->r3 = rgb3;
			poly1->g3 = rgb3 >> 8;
			poly1->b3 = rgb3 >> 16;

			addPrim(&current->ot[z >> 3], poly1);

			gte_stsxy(&poly1->x3);

			current->primptr += sizeof(POLY_GT4);
		}
	}
#endif
}

// [0x48660] [D] [A]
// NOTE: [A] psx-pc: the GTE matrix and translation of the debris and leaves go to the integer
// projection of the PC effects drawing (EfxSetRotMatrix / EfxSetTransVector), after the float
// camera is read (EfxReadCamera) for DisplayDebris; all the moves and table writes are kept.
// NOTE: [A] psx-pc: also moves and draws the front wheel tyre smoke (PcSmoke_Handle).
// NOTE: [A] psx-pc: at its end the effects list of the frame is drawn (DisplayEffects, the PC
// function): the PSX drew it with the OT at the next SwapDrawBuffers, after this.
// NOTE: [A] psx-pc: the pause menu (DrawGame) and the rear view mirror call it too, paused (pauseflag):
// everything is drawn, nothing moves, the cop light pattern neither.
void HandleDebris(void)
{
	int count;
	int i;
	int sinA;
	int cosA;
	int ground;
	int onRoad;
	DEBRIS *db;
	LEAF *lf;
	SMOKE *sm;
	IVECTOR zero;
	IVECTOR Wind;
	ROUTE_DATA routeData;

	memset(&zero, 0, sizeof(zero));
	sinA = 0;

	GetSmokeDrift(&Wind);
	MoveHubcap();
	DisplayBirds();

	EfxReadCamera();
	EfxSetRotMatrix(&inv_camera_matrix);
	EfxSetTransVector(zero.vx, zero.vy, zero.vz);

	/* debris: fall and spin until it hits the ground */
	count = next_debris;

	if (count != 0)
	{
		db = debris;

		do {
			if (db->flags & DEBRIS_FLAG_ACTIVE)
			{
				DisplayDebris(db, 0);

				if (pauseflag == 0)
				{
					if (--db->life != 0 && db->position.vy <= 0)
					{
						db->position.vx += db->direction.vx;
						db->position.vy += db->direction.vy;
						db->position.vz += db->direction.vz;
						db->pos += (unsigned char)db->step;

						if (db->type == 3)
							db->direction.vy += 1;
						else
							db->direction.vy += 6;
					}
					else
					{
						db->flags = 0;
						debris_alloc[--next_debris] = db->num;
					}
				}

				count--;
			}

			db++;
		} while (count != 0);
	}

	/* leaves: sway down, blown by the wind */
	count = next_leaf;

	if (count != 0)
	{
		lf = leaf;

		do {
			if (lf->flags & DEBRIS_FLAG_ACTIVE)
			{
				if (pauseflag == 0)
				{
					if (lf->life == 1)
					{
						lf->flags = 0;
						leaf_alloc[--next_leaf] = lf->num;
					}
					else
					{
						/* the additions (0, -1..-7 as set by AddLeaf) are read unsigned */
						lf->sin_index1 = (lf->sin_index1 + (unsigned char)lf->sin_addition1) & 0xFFF;
						lf->sin_index2 = (lf->sin_index2 + (unsigned char)lf->sin_addition2) & 0xFFF;

						sinA = RSIN(lf->sin_index1) + RSIN(lf->sin_index2);
						cosA = RCOS(lf->sin_index1) + RCOS(lf->sin_index2);

						lf->direction.vx = (sinA * 5) >> 11;
						lf->direction.vz = (cosA * 5) >> 11;

						GetSmokeDrift(&Wind);

						ground = (gDoInterview != 0) ? 0 : -50;

						if (lf->position.vy < ground)
						{
							lf->position.vx += lf->direction.vx + Wind.vx;
							lf->position.vy += lf->direction.vy + Wind.vy;
							lf->position.vz += lf->direction.vz + Wind.vz;
							lf->pos = (lf->pos + (unsigned char)lf->step) & 0xFF;
						}
						else
						{
							lf->position.vy = ground;
						}

						lf->direction.vy = (sinA >> 11) + 4;
					}
				}

				count--;
				DisplayDebris((DEBRIS *)lf, lf->type);
			}

			lf++;
		} while (count != 0);
	}

	/* the identity rotation the sprites are drawn with */
	norot.m[0][0] = ONE;
	norot.m[0][1] = 0;
	norot.m[0][2] = 0;
	norot.m[1][0] = 0;
	norot.m[1][1] = ONE;
	norot.m[1][2] = 0;
	norot.m[2][0] = 0;
	norot.m[2][1] = 0;
	norot.m[2][2] = ONE;

	sm = smoke;

	for (i = 0; i < MAX_SMOKE; i++, sm++)
	{
		if ((sm->flags & SMOKE_FLAG_ACTIVE) == 0)
			continue;

		if (sm->flags & SMOKE_FLAG_SMOKE)
		{
			if (sm->flags & SMOKE_FLAG_WATER)
				DisplayWater(sm);
			else
				DisplaySmoke(sm);

			if (pauseflag == 0)
			{
				if (sm->flags & SMOKE_FLAG_WATER)
				{
					/* water spreads while both corners are on the road */
					ROADS_GetRouteData(sm->position.vx - sm->start_w, sm->position.vz - sm->start_w, &routeData);
					onRoad = modelpointers[routeData.type]->shape_flags & 0x80;

					ROADS_GetRouteData(sm->position.vx + sm->start_w, sm->position.vz + sm->start_w, &routeData);
					onRoad &= modelpointers[routeData.type]->shape_flags & 0x80;

					if (sm->start_w < SMOKE_MAX_W && onRoad != 0)
						sm->start_w += sm->step;
					else
						sm->start_w -= sm->step;
				}
				else
				{
					if (sm->start_w < SMOKE_MAX_W)
						sm->start_w += sm->step;

					sm->position.vx += sm->drift.vx;
					sm->position.vy += sm->drift.vy;
					sm->position.vz += sm->drift.vz;

					if ((unsigned char)sm->halflife < (unsigned char)sm->life)
					{
						sm->drift.vx -= sm->drift_change.vx;
						sm->drift.vy -= sm->drift_change.vy;
						sm->drift.vz -= sm->drift_change.vz;
					}
				}
			}
		}
		else if (sm->flags & SMOKE_FLAG_SPARK)
		{
			DisplaySpark(sm);

			if (pauseflag == 0)
			{
				/* drift holds the last position, final_tail_pos the one before */
				sm->final_tail_pos = sm->drift;
				sm->drift = sm->position;

				sm->position.vx += sm->drift_change.vx;
				sm->position.vy += sm->drift_change.vy;
				sm->position.vz += sm->drift_change.vz;

				sm->drift_change.vy += 6;

				if (sm->position.vy > 0)
				{
					sm->flags = 0;
					smoke_alloc[--next_smoke] = sm->num;
				}
			}
		}

		if ((sm->flags & SMOKE_FLAG_FADES) && pauseflag == 0)
		{
			sm->transparency -= sm->t_step;

			if (sm->transparency <= 0)
			{
				sm->transparency = 0;
				sm->life = 1;
			}

			if (--sm->life == 0)
			{
				sm->flags = 0;
				smoke_alloc[--next_smoke] = sm->num;
			}
		}
	}

	PcSmoke_Handle();	/* [A] psx-pc */

	if (pauseflag == 0)
		main_cop_light_pos = (main_cop_light_pos + 1) & 7;

	if (variable_weather != 0)
	{
		weather_level = RSIN(CameraCnt) + RSIN(CameraCnt >> 2);

		if (weather_level > 0)
		{
			gRainCount = weather_level >> 8;
			gSnowCount = 0;

			if (gRainCount > MAX_RAIN_DROPS)
				gRainCount = MAX_RAIN_DROPS;
		}
		else
		{
			gSnowCount = -weather_level >> 8;

			if (gSnowCount > MAX_RAIN_DROPS)
				gSnowCount = MAX_RAIN_DROPS;

			gRainCount = 0;
		}
	}

	/* [A] psx-pc: the effects of the frame drawn by the PC drawing (the PSX OT is drawn at the
	   next SwapDrawBuffers) */
	DisplayEffects();
#if 0 // the PSX primitives
	int count;
	int i;
	int sinA;
	int cosA;
	int ground;
	int onRoad;
	DEBRIS *db;
	LEAF *lf;
	SMOKE *sm;
	VECTOR zero;
	VECTOR Wind;
	ROUTE_DATA routeData;

	memset(&zero, 0, sizeof(zero));
	sinA = 0;

	GetSmokeDrift(&Wind);
	MoveHubcap();
	DisplayBirds();

	SetRotMatrix(&inv_camera_matrix);
	gte_ldtr(zero.vx, zero.vy, zero.vz);

	/* debris: fall and spin until it hits the ground */
	count = next_debris;

	if (count != 0)
	{
		db = debris;

		do {
			if (db->flags & DEBRIS_FLAG_ACTIVE)
			{
				DisplayDebris(db, 0);

				if (pauseflag == 0)
				{
					if (--db->life != 0 && db->position.vy <= 0)
					{
						db->position.vx += db->direction.vx;
						db->position.vy += db->direction.vy;
						db->position.vz += db->direction.vz;
						db->pos += (unsigned char)db->step;

						if (db->type == 3)
							db->direction.vy += 1;
						else
							db->direction.vy += 6;
					}
					else
					{
						db->flags = 0;
						debris_alloc[--next_debris] = db->num;
					}
				}

				count--;
			}

			db++;
		} while (count != 0);
	}

	/* leaves: sway down, blown by the wind */
	count = next_leaf;

	if (count != 0)
	{
		lf = leaf;

		do {
			if (lf->flags & DEBRIS_FLAG_ACTIVE)
			{
				if (pauseflag == 0)
				{
					if (lf->life == 1)
					{
						lf->flags = 0;
						leaf_alloc[--next_leaf] = lf->num;
					}
					else
					{
						/* the additions (0, -1..-7 as set by AddLeaf) are read unsigned */
						lf->sin_index1 = (lf->sin_index1 + (unsigned char)lf->sin_addition1) & 0xFFF;
						lf->sin_index2 = (lf->sin_index2 + (unsigned char)lf->sin_addition2) & 0xFFF;

						sinA = RSIN(lf->sin_index1) + RSIN(lf->sin_index2);
						cosA = RCOS(lf->sin_index1) + RCOS(lf->sin_index2);

						lf->direction.vx = (sinA * 5) >> 11;
						lf->direction.vz = (cosA * 5) >> 11;

						GetSmokeDrift(&Wind);

						ground = (gDoInterview != 0) ? 0 : -50;

						if (lf->position.vy < ground)
						{
							lf->position.vx += lf->direction.vx + Wind.vx;
							lf->position.vy += lf->direction.vy + Wind.vy;
							lf->position.vz += lf->direction.vz + Wind.vz;
							lf->pos = (lf->pos + (unsigned char)lf->step) & 0xFF;
						}
						else
						{
							lf->position.vy = ground;
						}

						lf->direction.vy = (sinA >> 11) + 4;
					}
				}

				count--;
				DisplayDebris((DEBRIS *)lf, lf->type);
			}

			lf++;
		} while (count != 0);
	}

	/* the identity rotation the sprites are drawn with */
	norot.m[0][0] = ONE;
	norot.m[0][1] = 0;
	norot.m[0][2] = 0;
	norot.m[1][0] = 0;
	norot.m[1][1] = ONE;
	norot.m[1][2] = 0;
	norot.m[2][0] = 0;
	norot.m[2][1] = 0;
	norot.m[2][2] = ONE;

	sm = smoke;

	for (i = 0; i < MAX_SMOKE; i++, sm++)
	{
		if ((sm->flags & SMOKE_FLAG_ACTIVE) == 0)
			continue;

		if (sm->flags & SMOKE_FLAG_SMOKE)
		{
			if (sm->flags & SMOKE_FLAG_WATER)
				DisplayWater(sm);
			else
				DisplaySmoke(sm);

			if (pauseflag == 0)
			{
				if (sm->flags & SMOKE_FLAG_WATER)
				{
					/* water spreads while both corners are on the road */
					ROADS_GetRouteData(sm->position.vx - sm->start_w, sm->position.vz - sm->start_w, &routeData);
					onRoad = modelpointers[routeData.type]->shape_flags & 0x80;

					ROADS_GetRouteData(sm->position.vx + sm->start_w, sm->position.vz + sm->start_w, &routeData);
					onRoad &= modelpointers[routeData.type]->shape_flags & 0x80;

					if (sm->start_w < SMOKE_MAX_W && onRoad != 0)
						sm->start_w += sm->step;
					else
						sm->start_w -= sm->step;
				}
				else
				{
					if (sm->start_w < SMOKE_MAX_W)
						sm->start_w += sm->step;

					sm->position.vx += sm->drift.vx;
					sm->position.vy += sm->drift.vy;
					sm->position.vz += sm->drift.vz;

					if ((unsigned char)sm->halflife < (unsigned char)sm->life)
					{
						sm->drift.vx -= sm->drift_change.vx;
						sm->drift.vy -= sm->drift_change.vy;
						sm->drift.vz -= sm->drift_change.vz;
					}
				}
			}
		}
		else if (sm->flags & SMOKE_FLAG_SPARK)
		{
			DisplaySpark(sm);

			if (pauseflag == 0)
			{
				/* drift holds the last position, final_tail_pos the one before */
				sm->final_tail_pos = sm->drift;
				sm->drift = sm->position;

				sm->position.vx += sm->drift_change.vx;
				sm->position.vy += sm->drift_change.vy;
				sm->position.vz += sm->drift_change.vz;

				sm->drift_change.vy += 6;

				if (sm->position.vy > 0)
				{
					sm->flags = 0;
					smoke_alloc[--next_smoke] = sm->num;
				}
			}
		}

		if ((sm->flags & SMOKE_FLAG_FADES) && pauseflag == 0)
		{
			sm->transparency -= sm->t_step;

			if (sm->transparency <= 0)
			{
				sm->transparency = 0;
				sm->life = 1;
			}

			if (--sm->life == 0)
			{
				sm->flags = 0;
				smoke_alloc[--next_smoke] = sm->num;
			}
		}
	}

	main_cop_light_pos = (main_cop_light_pos + 1) & 7;

	if (variable_weather != 0)
	{
		weather_level = RSIN(CameraCnt) + RSIN(CameraCnt >> 2);

		if (weather_level > 0)
		{
			gRainCount = weather_level >> 8;
			gSnowCount = 0;

			if (gRainCount > MAX_RAIN_DROPS)
				gRainCount = MAX_RAIN_DROPS;
		}
		else
		{
			gSnowCount = -weather_level >> 8;

			if (gSnowCount > MAX_RAIN_DROPS)
				gSnowCount = MAX_RAIN_DROPS;

			gRainCount = 0;
		}
	}
#endif
}

// [0x48E88] [D] [A]
// NOTE: [A] on the host the OT index is clamped at 0; near smoke ((SZ >> 3) below the
// sort offset) links before the OT in the original.
// NOTE: [A] psx-pc: the PC effects drawing: Apply_Inv_CameraMatrix is FxApplyInvCamera, the GTE
// matrix and translation the integer projection (EfxRtps: the shrink test and the OT index); the
// POLY_FT4 is a quad of the effects list (EfxAddPoly) at the same OT index around the smoke's
// position in view space with the float camera; a sprite the PSX shrank to 100x100 pixels keeps
// that size at its depth (EfxScreenView). Not drawn with gDrawSmoke off (the motel options).
void DisplaySmoke(SMOKE *smoke)
{
	IVECTOR v;
	SVECTOR smokemesh[4];
	EFX_VERT p[4];
	VECTOR4 c;
	VECTOR4 view[4];
	int i;
	int size;
	int tmode;
	int otSub;
	int z;
	int cx;
	int cy;
	unsigned char trans;
	unsigned char b;

	otSub = 0;
	size = smoke->start_w;

	v.vx = smoke->position.vx - camera_position.vx;
	v.vy = smoke->position.vy - camera_position.vy;
	v.vz = smoke->position.vz - camera_position.vz;

	EfxReadCamera();
	EfxCamView((short)v.vx, (short)v.vy, (short)v.vz, &c);

	FxApplyInvCamera(&v);

	EfxSetTransVector(v.vx, v.vy, v.vz);
	EfxSetRotMatrix(&norot);

	smokemesh[0].vx = -((size * 3) >> 1);
	smokemesh[0].vy = -size;
	smokemesh[0].vz = 0;
	smokemesh[1].vx = (size * 3) >> 1;
	smokemesh[1].vy = -size;
	smokemesh[1].vz = 0;
	smokemesh[2].vx = -((size * 3) >> 1);
	smokemesh[2].vy = size;
	smokemesh[2].vz = 0;
	smokemesh[3].vx = (size * 3) >> 1;
	smokemesh[3].vy = size;
	smokemesh[3].vz = 0;

	EfxRtps(&smokemesh[0], &p[0]);
	EfxRtps(&smokemesh[1], &p[1]);
	z = EfxRtps(&smokemesh[2], &p[2]);

	tmode = 0x20;
	trans = smoke->transparency;

	if (smoke->flags & SMOKE_FLAG_EXHAUST)
	{
		p[0].r = trans;
		p[0].g = trans;
		p[0].b = trans;
	}
	else if (smoke->flags & SMOKE_FLAG_BLACK)
	{
		if (gNight != 0)
		{
			p[0].r = smoke->transparency >> 1;
			p[0].g = smoke->transparency >> 1;
			p[0].b = smoke->transparency >> 1;
		}
		else
		{
			p[0].r = smoke->transparency >> 2;
			p[0].g = smoke->transparency >> 2;
			p[0].b = smoke->transparency >> 2;
		}

		tmode = 0x40;
		otSub = 17;
	}
	else if (smoke->flags & SMOKE_FLAG_FLAME)
	{
		b = smoke->transparency >> 3;
		otSub = 18;

		p[0].r = trans;
		p[0].g = ((unsigned char)(b + 50) < 60) ? (unsigned char)(smoke->transparency >> 2) : (unsigned char)(b + 50);
		p[0].b = b;
	}
	else if (smoke->flags & SMOKE_FLAG_DUST)
	{
		if (GameLevel == 6)
		{
			p[0].r = trans;
			p[0].g = trans + 10;
		}
		else
		{
			p[0].r = smoke->transparency >> 1;
			p[0].g = trans;
		}

		p[0].b = trans + 10;
		tmode = 0x40;
	}
	else if (smoke->flags & SMOKE_FLAG_OBJECT)
	{
		if (gNight != 0)
		{
			p[0].r = smoke->transparency >> 3;
			p[0].g = smoke->transparency >> 3;
			p[0].b = (smoke->transparency + 10) >> 3;
		}
		else
		{
			p[0].r = smoke->transparency >> 2;
			p[0].g = smoke->transparency >> 2;
			p[0].b = smoke->transparency >> 2;
		}
	}
	else
	{
		if (gNight != 0)
		{
			p[0].r = smoke->transparency >> 1;
			p[0].g = smoke->transparency >> 1;
			p[0].b = (smoke->transparency + 10) >> 1;
		}
		else
		{
			p[0].r = trans;
			p[0].g = trans;
			p[0].b = trans + 10;
		}

		otSub = 25;
	}

	EfxRtps(&smokemesh[3], &p[3]);

	EfxSetQuadUV(p, &smoke_texture);
	p[2].v = smoke_texture.coords.v2 - 4;
	p[3].v = smoke_texture.coords.v3 - 4;

	z = (z >> 3) - otSub;
	if (z < 0)
		z = 0;

	/* a sprite wider than 200 pixels is shrunk to 100x100 around its centre */
	if ((p[1].x - p[0].x) >> 1 > 100)
	{
		cx = (p[0].x + p[3].x) >> 1;
		cy = (p[0].y + p[3].y) >> 1;

		SetPackedXY(&p[0].x, ((cy - 50) << 16) + cx - 50);
		SetPackedXY(&p[1].x, ((cy - 50) << 16) + cx + 50);
		SetPackedXY(&p[2].x, ((cy + 50) << 16) + cx - 50);
		SetPackedXY(&p[3].x, ((cy + 50) << 16) + cx + 50);

		for (i = 0; i < 4; i++)
			EfxScreenView(&c, (float)(p[i].x - cx), (float)(p[i].y - cy), &view[i]);
	}
	else
	{
		for (i = 0; i < 4; i++)
			EfxLocalView(&c, NULL, &smokemesh[i], &view[i]);
	}

	if (gDrawSmoke)
		EfxAddPoly(z, 4, EFX_TEXTURED | EFX_SEMITRANS, smoke_texture.tpageid | tmode, smoke_texture.clutid, p, view);
#if 0 // the PSX primitives
	POLY_FT4 *poly;
	IVECTOR v;
	SVECTOR smokemesh[4];
	int size;
	int tmode;
	int otSub;
	int z;
	int cx;
	int cy;
	unsigned char trans;
	unsigned char b;

	otSub = 0;
	size = smoke->start_w;

	v.vx = smoke->position.vx - camera_position.vx;
	v.vy = smoke->position.vy - camera_position.vy;
	v.vz = smoke->position.vz - camera_position.vz;
	Apply_Inv_CameraMatrix(&v);

	gte_ldtr(v.vx, v.vy, v.vz);
	ISetRotMatrix(&norot);

	smokemesh[0].vx = -((size * 3) >> 1);
	smokemesh[0].vy = -size;
	smokemesh[0].vz = 0;
	smokemesh[1].vx = (size * 3) >> 1;
	smokemesh[1].vy = -size;
	smokemesh[1].vz = 0;
	smokemesh[2].vx = -((size * 3) >> 1);
	smokemesh[2].vy = size;
	smokemesh[2].vz = 0;
	smokemesh[3].vx = (size * 3) >> 1;
	smokemesh[3].vy = size;
	smokemesh[3].vz = 0;

	gte_ldv3(&smokemesh[0], &smokemesh[1], &smokemesh[2]);
	gte_rtpt();

	poly = (POLY_FT4 *)current->primptr;

	tmode = 0x20;
	trans = smoke->transparency;

	if (smoke->flags & SMOKE_FLAG_EXHAUST)
	{
		poly->r0 = trans;
		poly->g0 = trans;
		poly->b0 = trans;
	}
	else if (smoke->flags & SMOKE_FLAG_BLACK)
	{
		if (gNight != 0)
		{
			poly->r0 = smoke->transparency >> 1;
			poly->g0 = smoke->transparency >> 1;
			poly->b0 = smoke->transparency >> 1;
		}
		else
		{
			poly->r0 = smoke->transparency >> 2;
			poly->g0 = smoke->transparency >> 2;
			poly->b0 = smoke->transparency >> 2;
		}

		tmode = 0x40;
		otSub = 17;
	}
	else if (smoke->flags & SMOKE_FLAG_FLAME)
	{
		b = smoke->transparency >> 3;
		otSub = 18;

		poly->r0 = trans;
		poly->g0 = ((unsigned char)(b + 50) < 60) ? (unsigned char)(smoke->transparency >> 2) : (unsigned char)(b + 50);
		poly->b0 = b;
	}
	else if (smoke->flags & SMOKE_FLAG_DUST)
	{
		if (GameLevel == 6)
		{
			poly->r0 = trans;
			poly->g0 = trans + 10;
		}
		else
		{
			poly->r0 = smoke->transparency >> 1;
			poly->g0 = trans;
		}

		poly->b0 = trans + 10;
		tmode = 0x40;
	}
	else if (smoke->flags & SMOKE_FLAG_OBJECT)
	{
		if (gNight != 0)
		{
			poly->r0 = smoke->transparency >> 3;
			poly->g0 = smoke->transparency >> 3;
			poly->b0 = (smoke->transparency + 10) >> 3;
		}
		else
		{
			poly->r0 = smoke->transparency >> 2;
			poly->g0 = smoke->transparency >> 2;
			poly->b0 = smoke->transparency >> 2;
		}
	}
	else
	{
		if (gNight != 0)
		{
			poly->r0 = smoke->transparency >> 1;
			poly->g0 = smoke->transparency >> 1;
			poly->b0 = (smoke->transparency + 10) >> 1;
		}
		else
		{
			poly->r0 = trans;
			poly->g0 = trans;
			poly->b0 = trans + 10;
		}

		otSub = 25;
	}

	gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
	gte_stsz(&z);

	gte_ldv0(&smokemesh[3]);
	gte_rtps();

	poly->u0 = smoke_texture.coords.u0;
	poly->v0 = smoke_texture.coords.v0;
	poly->clut = smoke_texture.clutid;
	poly->u1 = smoke_texture.coords.u1;
	poly->v1 = smoke_texture.coords.v1;
	poly->tpage = smoke_texture.tpageid | tmode;
	poly->u2 = smoke_texture.coords.u2;
	poly->v2 = smoke_texture.coords.v2 - 4;
	poly->u3 = smoke_texture.coords.u3;
	poly->v3 = smoke_texture.coords.v3 - 4;

	setPolyFT4(poly);
	setSemiTrans(poly, 1);

	z = (z >> 3) - otSub;
#ifndef PSX
	if (z < 0)
		z = 0;
#endif

	addPrim(&current->ot[z], poly);

	gte_stsxy(&poly->x3);

	/* a sprite wider than 200 pixels is shrunk to 100x100 around its centre */
	if ((poly->x1 - poly->x0) >> 1 > 100)
	{
		cx = (poly->x0 + poly->x3) >> 1;
		cy = (poly->y0 + poly->y3) >> 1;

		SetPackedXY(&poly->x0, ((cy - 50) << 16) + cx - 50);
		SetPackedXY(&poly->x1, ((cy - 50) << 16) + cx + 50);
		SetPackedXY(&poly->x2, ((cy + 50) << 16) + cx - 50);
		SetPackedXY(&poly->x3, ((cy + 50) << 16) + cx + 50);
	}

	current->primptr += sizeof(POLY_FT4);
#endif
}

// [0x493CC] [D] [A]
// NOTE: bot_col is not used.
// NOTE: [A] psx-pc: the PC effects drawing: the TILE is a 2D quad of the effects list
// (EfxAddPoly, EFX_SCREEN) over the PSX screen at the same OT index; the null POLY_FT3 that the
// PSX draws before it gives it the additive tpage 0x20.
void add_haze(int top_col, int bot_col, short ot_pos)
{
	EFX_VERT p[4];
	int i;

	if (top_col < 10 || FastForward != 0)
		return;

	memset(p, 0, sizeof(p));

	p[1].x = 512;
	p[2].y = 240;
	p[3].x = 512;
	p[3].y = 240;

	for (i = 0; i < 4; i++)
	{
		p[i].r = top_col;
		p[i].g = top_col;
		p[i].b = top_col;
	}

	/* a null triangle sets the additive texture page for the tile */
	EfxAddPoly(ot_pos, 4, EFX_SEMITRANS | EFX_SCREEN, 0x20, 0, p, NULL);
#if 0 // the PSX primitives
	TILE *polys;
	POLY_FT3 *null;

	if (top_col < 10 || FastForward != 0)
		return;

	polys = (TILE *)current->primptr;

	setTile(polys);
	setSemiTrans(polys, 1);

	polys->r0 = top_col;
	polys->g0 = top_col;
	polys->b0 = top_col;
	polys->x0 = 0;
	polys->y0 = 0;
	polys->w = 512;
	polys->h = 240;

	addPrim(&current->ot[ot_pos], polys);
	current->primptr += sizeof(TILE);

	/* a null triangle sets the additive texture page for the tile */
	null = (POLY_FT3 *)current->primptr;
	setPolyFT3(null);

	null->x0 = -1;
	null->y0 = -1;
	null->x1 = -1;
	null->y1 = -1;
	null->x2 = -1;
	null->y2 = -1;
	null->tpage = 0x20;

	addPrim(&current->ot[ot_pos], null);
	current->primptr += sizeof(POLY_FT3);
#endif
}

// [0x49DB8] [D] [A]
// NOTE: [A] psx-pc: the gte_rt with camera_matrix and camera_position is FxRotTrans (no step GTE
// state); the drop positions, wetness and the allocation are written as in the original.
void DoWeather(void)
{
	int first;
	int count;
	int RainIndex;
	int rand1;
	int rand2;
	int mult;
	RAIN_TYPE *RainPtr;
	SVECTOR pos;
	IVECTOR dropPos;
	ROUTE_DATA routeData;

	first = 1;

	if (pauseflag != 0)
		return;

	NoRainIndoors = 0;

	count = (gRainCount != 0) ? gRainCount : gSnowCount;

	wetness += 5;
	if (wetness > WETNESS_MAX)
		wetness = WETNESS_MAX;

	for (count--; count != -1; count--)
	{
		if (gNextRainDrop >= MAX_RAIN_DROPS)
			RainIndex = -1;
		else
			RainIndex = gRainAlloc[gNextRainDrop++];

		if (RainIndex < 0)
			break;

		/* a drop at a random spot in front of the camera, spread wider further away */
		rand1 = 1664525 * rain_rand + 1013904223;
		rand2 = 1664525 * rand1 + 1013904223;
		rain_rand = 1664525 * rand2 + 1013904223;

		pos.vz = ((rand1 >> 20) & 0x1FF) + 200;
		pos.vy = -((rand2 >> 20) & 0x1FF);
		pos.vx = ((rain_rand >> 20) & 0x1FF) - 256;

		if (pos.vz >= 256)
		{
			mult = (pos.vz >> 8) + 1;
			pos.vy *= mult;
			pos.vx *= mult;
		}

		RainPtr = &gRain[RainIndex];

		RainPtr->oldposition.vx = 0;
		RainPtr->oldposition.vy = 0;
		RainPtr->oldposition.pad = RainIndex;

		FxRotTrans(&camera_matrix, camera_position.vx, camera_position.vy, camera_position.vz, &pos, &dropPos, NULL);
		RainPtr->position.vx = dropPos.vx;
		RainPtr->position.vy = dropPos.vy;
		RainPtr->position.vz = dropPos.vz;

		/* no rain inside: the first drop decides */
		if (first != 0)
		{
			ROADS_GetRouteData(RainPtr->position.vx, RainPtr->position.vz, &routeData);

			if (modelpointers[routeData.type]->flags2 & 0x100)
			{
				NoRainIndoors = 1;
				gRainAlloc[--gNextRainDrop] = RainIndex;
				return;
			}
		}

		first = 0;
	}
#if 0 // the PSX primitives
	int first;
	int count;
	int RainIndex;
	int rand1;
	int rand2;
	int mult;
	RAIN_TYPE *RainPtr;
	SVECTOR pos;
	ROUTE_DATA routeData;

	first = 1;

	if (pauseflag != 0)
		return;

	NoRainIndoors = 0;

	count = (gRainCount != 0) ? gRainCount : gSnowCount;

	wetness += 5;
	if (wetness > WETNESS_MAX)
		wetness = WETNESS_MAX;

	ISetRotMatrix(&camera_matrix);
	gte_ldtr(camera_position.vx, camera_position.vy, camera_position.vz);

	for (count--; count != -1; count--)
	{
		if (gNextRainDrop >= MAX_RAIN_DROPS)
			RainIndex = -1;
		else
			RainIndex = gRainAlloc[gNextRainDrop++];

		if (RainIndex < 0)
			break;

		/* a drop at a random spot in front of the camera, spread wider further away */
		rand1 = 1664525 * rain_rand + 1013904223;
		rand2 = 1664525 * rand1 + 1013904223;
		rain_rand = 1664525 * rand2 + 1013904223;

		pos.vz = ((rand1 >> 20) & 0x1FF) + 200;
		pos.vy = -((rand2 >> 20) & 0x1FF);
		pos.vx = ((rain_rand >> 20) & 0x1FF) - 256;

		if (pos.vz >= 256)
		{
			mult = (pos.vz >> 8) + 1;
			pos.vy *= mult;
			pos.vx *= mult;
		}

		RainPtr = &gRain[RainIndex];

		gte_ldv0(&pos);
		gte_rt();

		RainPtr->oldposition.vx = 0;
		RainPtr->oldposition.vy = 0;
		RainPtr->oldposition.pad = RainIndex;

		gte_stlvnl(&RainPtr->position);

		/* no rain inside: the first drop decides */
		if (first != 0)
		{
			ROADS_GetRouteData(RainPtr->position.vx, RainPtr->position.vz, &routeData);

			if (modelpointers[routeData.type]->flags2 & 0x100)
			{
				NoRainIndoors = 1;
				gRainAlloc[--gNextRainDrop] = RainIndex;
				return;
			}
		}

		first = 0;
	}
#endif
}
