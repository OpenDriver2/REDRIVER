#include "pc_types.h"		// [A] psx-pc: before driver.h, so asmmath.h declares the PC float math
#include "driver.h"
// [A]
/*
 * interp.c - [A] psx-pc: the frame drawn between two steps of the game (see interp.h)
 *
 * Not an original file. The camera of the in-between frame is blended here; the cars, the
 * pedestrians and events, the effects by their parts (InterpCars, InterpWorld, InterpEffects).
 */

#include <math.h>

#include "../dr_types.h"

#include "Engine/3dfx/gfxinit.h"
#include "D3DGlide/glide_gl.h"
#include "game/testmath.h"
#include "game/interp.h"
#include "hosttime.h"

#define INTERP_CARS			(sizeof(drawCarMat) / sizeof(drawCarMat[0]))

#define INTERP_MAX_MOVE		8192	// a camera moving more in a step jumped: not blended
#define INTERP_MAX_TURN		512		// the same for a turn (of 4096)

int gInterpolate = 1;
int interp_frame;
int interp_camera;
float interp_t = 0.5f;

// the camera of a frame: the integer one of the step (camera.c) and the float one of the PC drawing
typedef struct INTERP_CAMERA
{
	IVECTOR position;
	SVECTOR angle;
	int scr_z;
	int view;						// cameraview
	IMATRIX inv_matrix;
	IMATRIX matrix;
	IMATRIX face;
	IMATRIX face_work;
	MATRIX inv_matrix_f;
	MATRIX matrix_f;
	VECTOR4 position_f;
	float dist;
} INTERP_CAMERA;

static INTERP_CAMERA last_camera;	// of the frame before
static int last_camera_kept;
static int state_kept;				// the parts kept the state before the last step

static INTERP_CAMERA blend_camera;	// of the in-between frame (InterpBlendCamera)

static INTERP_CAMERA motel_camera;	// the motel: the camera and the fade of the frame before
static int motel_camera_kept;
static int motel_fade;

// flat/frontend.c, game/draw2d.c
extern int motel_fade_intensity;
extern void DrawMotelFade(void);
extern void D2_AddStepKept(void);

// [A]
int InterpInt(int a, int b)
{
	return a + (int)floorf((float)(b - a) * interp_t + 0.5f);
}

// [A]
int InterpAngle(int a, int b)
{
	int d;

	d = ((b - a + 2048) & 0xFFF) - 2048;

	return (a + (int)floorf((float)d * interp_t + 0.5f)) & 0xFFF;
}

// [A]
float InterpFloat(float a, float b)
{
	return a + (b - a) * interp_t;
}

// [A]
// The rows blended, then made orthonormal (Gram-Schmidt): the first row keeps its direction, the second is
// made square to it, the third is their cross product, turned as the blended third row (a mirrored matrix,
// the cheats, stays mirrored).
void InterpRotation(const float a[3][3], const float b[3][3], float out[3][3])
{
	float r[3][3];
	float c[3];
	float d;
	float len;
	int i;
	int j;

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			r[i][j] = a[i][j] + (b[i][j] - a[i][j]) * interp_t;

	len = sqrtf(r[0][0] * r[0][0] + r[0][1] * r[0][1] + r[0][2] * r[0][2]);
	if (len < 1e-6f)
	{
		memcpy(out, b, sizeof(r));
		return;
	}

	for (j = 0; j < 3; j++)
		r[0][j] /= len;

	d = r[1][0] * r[0][0] + r[1][1] * r[0][1] + r[1][2] * r[0][2];
	for (j = 0; j < 3; j++)
		r[1][j] -= d * r[0][j];

	len = sqrtf(r[1][0] * r[1][0] + r[1][1] * r[1][1] + r[1][2] * r[1][2]);
	if (len < 1e-6f)
	{
		memcpy(out, b, sizeof(r));
		return;
	}

	for (j = 0; j < 3; j++)
		r[1][j] /= len;

	c[0] = r[0][1] * r[1][2] - r[0][2] * r[1][1];
	c[1] = r[0][2] * r[1][0] - r[0][0] * r[1][2];
	c[2] = r[0][0] * r[1][1] - r[0][1] * r[1][0];

	if (c[0] * r[2][0] + c[1] * r[2][1] + c[2] * r[2][2] < 0.0f)
	{
		c[0] = -c[0];
		c[1] = -c[1];
		c[2] = -c[2];
	}

	for (j = 0; j < 3; j++)
		r[2][j] = c[j];

	memcpy(out, r, sizeof(r));
}

// [A]
void InterpIMatrix(const IMATRIX *a, const IMATRIX *b, IMATRIX *out)
{
	float fa[3][3];
	float fb[3][3];
	float fo[3][3];
	int i;
	int j;

	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
		{
			fa[i][j] = (float)a->m[i][j] / 4096.0f;
			fb[i][j] = (float)b->m[i][j] / 4096.0f;
		}
	}

	InterpRotation(fa, fb, fo);

	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
			out->m[i][j] = (short)floorf(fo[i][j] * 4096.0f + 0.5f);

		out->t[i] = InterpInt(a->t[i], b->t[i]);
	}
}

// [A]
static void GetCamera(INTERP_CAMERA *c)
{
	c->position = camera_position;
	c->angle = camera_angle;
	c->scr_z = scr_z;
	c->view = cameraview;
	c->inv_matrix = inv_camera_matrix;
	c->matrix = camera_matrix;
	c->face = face_camera;
	c->face_work = face_camera_work;
	c->inv_matrix_f = inv_camera_matrix_f;
	c->matrix_f = camera_matrix_f;
	c->position_f = camera_position_f;
	c->dist = DIST;
}

// [A]
static void SetCamera(const INTERP_CAMERA *c)
{
	camera_position = c->position;
	camera_angle = c->angle;
	scr_z = c->scr_z;
	inv_camera_matrix = c->inv_matrix;
	camera_matrix = c->matrix;
	face_camera = c->face;
	face_camera_work = c->face_work;
	inv_camera_matrix_f = c->inv_matrix_f;
	camera_matrix_f = c->matrix_f;
	camera_position_f = c->position_f;
	DIST = c->dist;
}

// [A]
// The camera between a and b: the float rotation blended (InterpRotation), the integer matrices made from it
// as SetMirrorIntCamera (mirror.c) makes them (the x row with the aspect in it), the angles and the
// positions blended.
static void BlendCamera(const INTERP_CAMERA *a, const INTERP_CAMERA *b, INTERP_CAMERA *out)
{
	float ra[3][3];
	float rb[3][3];
	float ro[3][3];
	float scale;
	int i;
	int j;

	*out = *b;

	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
		{
			ra[i][j] = a->matrix_f.m[i][j];
			rb[i][j] = b->matrix_f.m[i][j];
		}
	}

	InterpRotation(ra, rb, ro);

	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
		{
			out->matrix_f.m[i][j] = ro[i][j];
			out->inv_matrix_f.m[j][i] = ro[i][j];
		}
	}

	out->position_f.vx = InterpFloat(a->position_f.vx, b->position_f.vx);
	out->position_f.vy = InterpFloat(a->position_f.vy, b->position_f.vy);
	out->position_f.vz = InterpFloat(a->position_f.vz, b->position_f.vz);
	out->dist = InterpFloat(a->dist, b->dist);

	out->position.vx = InterpInt(a->position.vx, b->position.vx);
	out->position.vy = InterpInt(a->position.vy, b->position.vy);
	out->position.vz = InterpInt(a->position.vz, b->position.vz);
	out->angle.vx = (short)InterpAngle(a->angle.vx, b->angle.vx);
	out->angle.vy = (short)InterpAngle(a->angle.vy, b->angle.vy);
	out->angle.vz = (short)InterpAngle(a->angle.vz, b->angle.vz);
	out->scr_z = InterpInt(a->scr_z, b->scr_z);

	// camera_matrix_f is the rotation of inv_camera_matrix without the aspect (testmath.c BuildWorldMatrix)
	for (i = 0; i < 3; i++)
	{
		scale = i == 0 ? (float)aspect.m[0][0] : 4096.0f;

		for (j = 0; j < 3; j++)
			out->inv_matrix.m[i][j] = (short)floorf(ro[i][j] * scale + 0.5f);
	}

	IInvertMatrix(&out->inv_matrix, &out->matrix);
	InterpIMatrix(&a->face_work, &b->face_work, &out->face_work);
	MulMatrix0(&out->inv_matrix, &out->face_work, &out->face);
}

// [A]
// testmath.c BuildWorldMatrix: the float camera of the in-between frame, in place of the one made from the
// integer camera.
void InterpBlendCamera(void)
{
	inv_camera_matrix_f = blend_camera.inv_matrix_f;
	camera_matrix_f = blend_camera.matrix_f;
	camera_position_f = blend_camera.position_f;
	DIST = blend_camera.dist;
}

// [A]
// What the drawing functions write and the step or the next frame reads, kept over the in-between frame
// (restore 0) and put back (1): as KeepMirrorState (mirror.c), the clocks of the lights as they are, and
// the rand seed (the drawing calls rand: AddGroundDebris, AddWater, DrawEvents ...; docs/psx_inventory.md).
static void KeepDrawState(int restore)
{
	static IMATRIX save_mat[INTERP_CARS];
	static char save_life[INTERP_CARS];
	static char save_life2[INTERP_CARS];
	static char save_coplife[INTERP_CARS];
	static IMATRIX save_gte;
	static DENTUVS *save_uvs;
	static int *save_mapinfo;
	static int save_palette;
	static int save_transparent;
	static int save_flag;
	static int save_pause;
	static int save_lightning;
	static unsigned int save_seed;
	CAR_DATA *cp;
	int i;

	if (!restore)
	{
		memcpy(save_mat, drawCarMat, sizeof(save_mat));
		ISaveGteMatrix(&save_gte);
		save_uvs = gTempCarUVPtr;
		save_mapinfo = savemapinfo;
		save_palette = gCarPalette;
		save_transparent = transparent;
		save_flag = model_draw_flag;
		save_pause = pauseflag;
		save_lightning = lightning;
		save_seed = GetPsxRandSeed();

		for (i = 0, cp = car_data; i < INTERP_CARS; i++, cp++)
		{
			save_life[i] = cp->life;
			save_life2[i] = cp->life2;
			save_coplife[i] = cp->coplife;
		}

		return;
	}

	memcpy(drawCarMat, save_mat, sizeof(save_mat));
	IRestoreGteMatrix(&save_gte);
	gTempCarUVPtr = save_uvs;
	savemapinfo = save_mapinfo;
	gCarPalette = save_palette;
	transparent = save_transparent;
	model_draw_flag = save_flag;
	pauseflag = save_pause;
	lightning = save_lightning;
	SetPsxRandSeed(save_seed);

	for (i = 0, cp = car_data; i < INTERP_CARS; i++, cp++)
	{
		cp->life = save_life[i];
		cp->life2 = save_life2[i];
		cp->coplife = save_coplife[i];
	}
}

// [A]
void InterpReset(void)
{
	last_camera_kept = 0;
	state_kept = 0;
	motel_camera_kept = 0;

	InterpCars(INTERP_RESET);
	InterpWorld(INTERP_RESET);
	InterpEffects(INTERP_RESET);
}

// [A]
// Right before the step (GameLoop): the parts keep the state the step is going to change.
void InterpKeepState(void)
{
	if (!gInterpolate || FastForward != 0)
	{
		state_kept = 0;
		return;
	}

	InterpCars(INTERP_KEEP);
	InterpWorld(INTERP_KEEP);
	InterpEffects(INTERP_KEEP);

	state_kept = 1;
}

// [A]
// Whether the in-between frame is drawn: not in Fast Forward, a pause, after a cut of the camera (a
// replay's, CameraChanged of the last step; another view; a jump) and without a frame before.
static int InterpWanted(const INTERP_CAMERA *now)
{
	int d;

	if (!gInterpolate || !gl_IsActive() || !last_camera_kept || !state_kept)
		return 0;

	if (FastForward != 0 || pauseflag != 0 || CameraChanged != 0 || now->view != last_camera.view)
		return 0;

	if (abs(now->position.vx - last_camera.position.vx) > INTERP_MAX_MOVE ||
		abs(now->position.vy - last_camera.position.vy) > INTERP_MAX_MOVE ||
		abs(now->position.vz - last_camera.position.vz) > INTERP_MAX_MOVE)
		return 0;

	d = ((now->angle.vy - last_camera.angle.vy + 2048) & 0xFFF) - 2048;

	return abs(d) <= INTERP_MAX_TURN;
}

// [A]
// After the camera of the turn (GameLoop, before RenderGame): the in-between frame, drawn as GameLoop draws
// the game (RenderGame, the replay menu, HandleDebris, the mirror) with the blended camera and state, paused,
// and shown after one vertical blank. The camera of the turn is kept for the next one.
int InterpDrawFrame(void)
{
	INTERP_CAMERA now;
	int drawn;

	drawn = 0;

	// the float camera of this turn, as RenderGame is going to make it
	BuildWorldMatrix();
	GetCamera(&now);

	if (InterpWanted(&now))
	{
		BlendCamera(&last_camera, &now, &blend_camera);
		SetCamera(&blend_camera);

		KeepDrawState(0);
		pauseflag = 1;
		interp_frame = 1;
		interp_camera = 1;

		InterpCars(INTERP_BLEND);
		InterpWorld(INTERP_BLEND);
		InterpEffects(INTERP_BLEND);

		RenderGame();

		if (NoPlayerControl != 0 && AttractMode == 0)
			ShowReplayOptions();

		HandleDebris();
		DrawRearViewMirror();

		InterpEffects(INTERP_RESTORE);
		InterpWorld(INTERP_RESTORE);
		InterpCars(INTERP_RESTORE);

		interp_frame = 0;
		interp_camera = 0;
		KeepDrawState(1);
		SetCamera(&now);

		WaitFrame(1);
		ShowInterpFrame();

		drawn = 1;
	}

	last_camera = now;
	last_camera_kept = 1;

	return drawn;
}

// [A]
// The motel (flat/): after the camera of a frame (FollowCameraPath), before its DrawMap: the in-between frame with
// the camera and the fade (motel_fade_intensity) half way from the frame before, and the 2D of the frame before
// (the menus, the arrows: kept from StartOfMotelFrame on, D2_KeepStepStart), shown after one vertical blank.
// The motel has no step to keep: DrawMap is the main view's (interp_frame 0), the camera only is blended
// (interp_camera). Not after a jump of the camera (a new path).
int InterpMotelFrame(void)
{
	INTERP_CAMERA now;
	int fade;
	int drawn;

	drawn = 0;

	BuildWorldMatrix();
	GetCamera(&now);

	if (gInterpolate && gl_IsActive() && motel_camera_kept &&
		abs(now.position.vx - motel_camera.position.vx) <= INTERP_MAX_MOVE &&
		abs(now.position.vy - motel_camera.position.vy) <= INTERP_MAX_MOVE &&
		abs(now.position.vz - motel_camera.position.vz) <= INTERP_MAX_MOVE)
	{
		BlendCamera(&motel_camera, &now, &blend_camera);
		SetCamera(&blend_camera);
		interp_camera = 1;

		fade = motel_fade_intensity;
		motel_fade_intensity = InterpInt(motel_fade, fade);

		Set_Inv_CameraMatrix();
		InitFrustrumMatrix();
		SetFrustrumMatrix();
		DrawMap();
		DrawMotelFade();
		D2_AddStepKept();

		motel_fade_intensity = fade;
		interp_camera = 0;
		SetCamera(&now);

		WaitFrame(1);
		ShowInterpFrame();

		drawn = 1;
	}

	motel_camera = now;
	motel_camera_kept = 1;
	motel_fade = motel_fade_intensity;

	return drawn;
}
