#include "pc_types.h"		// [A] psx-pc: before driver.h, so asmmath.h declares the PC float math
#include "driver.h"
/*
 * mirror.c - the rear view mirror
 *
 * Rebuilt from Driver_sym2.i64 (IDA folder "mirror.c", 0x4f4480 - 0x4f5240).
 *
 * The mirror is drawn after the main view, into a small viewport at the top of the screen.
 *
 * [A] psx-pc: the PC mirror on the PSX game (docs/psx_pc_render.md). The PSX has no mirror; the
 * PC one drew the frame a second time (DrawMap, the cars, the effects ...) with the camera in the
 * player's car turned round, with FlipX set for what differs. Here it is the same: the drawing
 * functions of the main view (DrawMap, DrawAllTheCars, DrawEvents, DrawAllPedestrians, HandleDebris ...)
 * are called again with poly_mirror_view set. The PSX ones also step the game, so the mirror is drawn
 * paused (pauseflag, which the PSX functions test before they move anything) and what they do in a
 * pause too (rand(), cop->pad, the light streaks, the hubcap) tests poly_mirror_view. No light streaks, as
 * the PC with FlipX; no rain and snow.
 * The view arcs of the PC (CalculateMirrorViewArc, CalculateNormalViewArc, PackViewArc,
 * DrawViewArc, KillMirrorViewArc) are not here: psx-pc makes its arcs in code every frame
 * (draw.c CalculateViewArc).
 */

#include "../dr_types.h"

#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/polydraw.h"
#include "D3DGlide/glide_ptrs.h"
#include "D3DGlide/glide_gl.h"
#include "game/testmath.h"

// the PC drawing helpers of shadow.c (sky.c declares them the same way)
extern void PcSetFlatState(void);
extern void PcSetTrans(int trans);
extern void PcScreenQuad(GrVertex *v);

// the PC asmmath.c float_to_int (as Engine/3dfx/gfxinit.c: psx-pc leaves the FPU rounding alone)
#define float_to_int(f)			((int)(f))

#define MIRROR_TRANS_NONE		0		// the PC transparencies (polydraw SetTransparency)
#define MIRROR_VIEWPORT_CLEAR	2		// ResetViewport: clip to the viewport and clear it (gfxinit.c)
#define MIRROR_VIEWPORT_CLIP	0		// ResetViewport: clip to the viewport only

// [A] psx-pc: the in-car camera of the PSX looking back (camera.c PlaceCameraInCar, both pad
// buttons): the eye 10 above the car's centre, then 60 up and 250 along the view; scr_z 256
#define MIRROR_EYE_Y			10
#define MIRROR_EYE_UP			(-60)
#define MIRROR_EYE_BACK			250
#define MIRROR_SCR_Z			256

#define MIRROR_BORDER_COLOUR	0x11	// the frame, 0x111111

// the size of the mirror on the screen
static float mirror_width_scale = 0.36363637f;		// 0x5659b0
static float mirror_height_scale = 0.13333334f;		// 0x5659b4

// NOTE: moved here from the generated stubs; no IDA mark, the owner is a guess from the users
// and the neighbouring data
// NOTE: [A] psx-pc: [render] rearViewMirror (host_main.c), on by default
int gDoRearViewMirror = 1;

// [A]
// NOTE: [A] psx-pc: a flat rectangle of the frame of the mirror, over everything (no depth test)
static void MirrorQuad(float x, float y, float w, float h)
{
	GrVertex v[4];
	int k;

	memset(v, 0, sizeof(v));

	for (k = 0; k < 4; k++)
	{
		v[k].x = (k & 1) ? x + w : x;
		v[k].y = (k & 2) ? y + h : y;
		v[k].oow = 1.0f;
		v[k].r = (float)MIRROR_BORDER_COLOUR;
		v[k].g = (float)MIRROR_BORDER_COLOUR;
		v[k].b = (float)MIRROR_BORDER_COLOUR;
	}

	PcScreenQuad(v);
}

// [A]
// NOTE: [A] psx-pc: the float camera of the mirror: the PSX in-car camera looking back (camera.c
// PlaceCameraInCar with both pad buttons: inv_camera_matrix the inverse of drawCarMat, made here
// from car_data[0].where as SetDrawCarMatrix makes it, without the mini cars scale), its x turned
// round (the mirror image: the PC sets FlipX, the PSX MagicMirror cheat turns the same row);
// camera_position the eye. Returns the y angle of the view for the view arc and the sky, made
// from the view axis of the matrix.
// NOTE: [A] psx-pc: PlaceCameraInCar takes the angle from rotation.vy (2048 - rotation.vy); in play
// that angle did not follow the car's heading (the mirror's view arc and sky were turned), so it is
// made from the matrix here
static int SetMirrorCamera(void)
{
	CAR_DATA *cp;
	float d[3][3];
	int i;
	int j;

	cp = &car_data[0];

	// drawCarMat (SetDrawCarMatrix): rows 0 and 2 of where, bit inverted
	for (j = 0; j < 3; j++)
	{
		d[0][j] = (float)~cp->where.m[0][j] / 4096.0f;
		d[1][j] = (float)cp->where.m[1][j] / 4096.0f;
		d[2][j] = (float)~cp->where.m[2][j] / 4096.0f;
	}

	// inv_camera_matrix = the inverse (transpose) of drawCarMat: inv_camera_matrix_f.m[j][i] =
	// inv_camera_matrix.m[i][j] = drawCarMat.m[j][i]; the x row of inv_camera_matrix turned round
	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
			inv_camera_matrix_f.m[i][j] = j == 0 ? -d[i][j] : d[i][j];
	}

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			camera_matrix_f.m[i][j] = inv_camera_matrix_f.m[j][i];

	// the eye: the car's position, then 60 up and 250 along the view (camera_matrix x (0, -60, 250),
	// camera_matrix = drawCarMat)
	camera_position.vx = cp->where.t[0] + (int)(d[0][1] * MIRROR_EYE_UP + d[0][2] * MIRROR_EYE_BACK);
	camera_position.vy = MIRROR_EYE_Y - cp->where.t[1] + (int)(d[1][1] * MIRROR_EYE_UP + d[1][2] * MIRROR_EYE_BACK);
	camera_position.vz = cp->where.t[2] + (int)(d[2][1] * MIRROR_EYE_UP + d[2][2] * MIRROR_EYE_BACK);

	camera_position_f.vx = (float)camera_position.vx;
	camera_position_f.vy = (float)camera_position.vy;
	camera_position_f.vz = (float)camera_position.vz;
	camera_position_f.vw = 0.0f;

	// the y angle of the view (as PlaceCameraInCar sets camera_angle.vy, -ratan2 of the view
	// direction): from the view axis of the matrix (its z column, d[.][2]), not from
	// rotation.vy, which is not the car's heading here
	return -ratan2((int)(d[0][2] * 4096.0f), (int)(d[2][2] * 4096.0f)) & 0xFFF;
}

// [A]
// NOTE: [A] psx-pc: the integer camera of the mirror from its float one, for the integer projection of the effects
// (debris.c EfxRtps, FxApplyInvCamera: the culling and the OT index) and the sprites and reflections
// that face the camera (face_camera_work, as IBuildWorldMatrix makes it). The step's GTE is not loaded.
static void SetMirrorIntCamera(int view_angle)
{
	float scale;
	int i;
	int j;

	for (i = 0; i < 3; i++)
	{
		// the x row has the aspect in it
		scale = i == 0 ? (float)aspect.m[0][0] : 4096.0f;

		for (j = 0; j < 3; j++)
			inv_camera_matrix.m[i][j] = (short)(inv_camera_matrix_f.m[j][i] * scale);
	}

	memset(face_camera_work.m, 0, sizeof(face_camera_work.m));
	face_camera_work.m[0][0] = 4096;
	face_camera_work.m[1][1] = 4096;
	face_camera_work.m[2][2] = 4096;
	IRotMatrixY(-view_angle & 0xFFF, &face_camera_work);

	FxMulMatrix0(&inv_camera_matrix, &face_camera_work, &face_camera);
}

// [A]
// NOTE: [A] psx-pc: the lamps of the frame (view space of the main camera: main_cam, main_pos)
// into the view space of the mirror's camera (the PC InvertLamps mirrored them in z for its FlipX
// view)
static void MirrorLamps(MATRIX *main_cam, VECTOR4 *main_pos)
{
	VECTOR4 v;
	int i;

	for (i = 0; i < num_lamps; i++)
	{
		v.vx = lamps[i].position.vx;
		v.vy = lamps[i].position.vy;
		v.vz = lamps[i].position.vz;
		v.vw = 0.0f;

		CurrentRotationMatrix = main_cam;
		MatrixRotate(&v);

		v.vx += main_pos->vx - camera_position_f.vx;
		v.vy += main_pos->vy - camera_position_f.vy;
		v.vz += main_pos->vz - camera_position_f.vz;

		CurrentRotationMatrix = &inv_camera_matrix_f;
		MatrixRotate(&v);

		lamps[i].position.vx = v.vx;
		lamps[i].position.vy = v.vy;
		lamps[i].position.vz = v.vz;
	}
}

// [A]
// NOTE: [A] psx-pc: the rear view mirror is drawn this frame (DrawRearViewMirror; DrawMission
// moves the timer then): on, the player drives (not in the replays, the attract mode, the
// credits, the map, the fast forward; the PC left it out in the interview (states 2, 3), the cut
// scenes, the director and the fly-by, which the PSX has as these), a display. As the PC: not while
// the game ends (exit_flag: the fade out, FadingScreen) or the bomb goes off (TriggerBomb). Not in the
// interview (the car park, gDoInterview) and the training laps (the desert, gDoTraining): their HUD
// (the joypad, the stopwatch, the task list) takes the top of the screen.
int RearViewMirrorShown(void)
{
	if (!gDoRearViewMirror || NoPlayerControl != 0 || AttractMode != 0 || gDoCredits != 0 || gShowMap != 0 || FastForward != 0 ||
		FadingScreen != 0 || TriggerBomb != 0)
		return 0;

	if (gDoInterview != 0 || gDoTraining != 0)
		return 0;

	return CurrentGameMode == 5 && gl_IsActive() != 0;
}

// [A]
// NOTE: [A] psx-pc: what the drawing functions write and the game or the main view reads: kept before the mirror is
// drawn (restore 0) and put back after it (1). The clocks of the indicators and cop lights run in the main
// view's drawing, which does not draw the cars behind, so in the mirror they run by CameraCnt.
#define MIRROR_CARS		(sizeof(drawCarMat) / sizeof(drawCarMat[0]))

static void KeepMirrorState(int restore)
{
	static IMATRIX save_mat[MIRROR_CARS];
	static char save_life[MIRROR_CARS];
	static char save_life2[MIRROR_CARS];
	static char save_coplife[MIRROR_CARS];
	static IMATRIX save_gte;
	static DENTUVS *save_uvs;
	static int *save_mapinfo;
	static int save_palette;
	static int save_transparent;
	static int save_flag;
	static int save_pause;
	CAR_DATA *cp;
	int i;

	if (!restore)
	{
		memcpy(save_mat, drawCarMat, sizeof(save_mat));
		ISaveGteMatrix(&save_gte);
		save_uvs = gTempCarUVPtr;
		save_mapinfo = savemapinfo;		// MapHeight, read by the director
		save_palette = gCarPalette;
		save_transparent = transparent;
		save_flag = model_draw_flag;
		save_pause = pauseflag;

		for (i = 0, cp = car_data; i < MIRROR_CARS; i++, cp++)
		{
			save_life[i] = cp->life;
			save_life2[i] = cp->life2;
			save_coplife[i] = cp->coplife;

			cp->life = (char)(CameraCnt * 8);		// AddIndicatorLight: + 8 a frame
			cp->coplife = (char)(CameraCnt * 96);	// AddCopCarLight: + 16 for each of 6 lights a frame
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

	for (i = 0, cp = car_data; i < MIRROR_CARS; i++, cp++)
	{
		cp->life = save_life[i];
		cp->life2 = save_life2[i];
		cp->coplife = save_coplife[i];
	}
}

// [0x4f4480] [D] [A]
// NOTE: [A] psx-pc: the PC DrawRearViewMirror on the PSX game: drawn at the end of the frame's 3D
// (glaunch.c GameLoop after HandleDebris, main.c DrawGame after its effects) when
// RearViewMirrorShown. The camera is the PSX in-car camera looking back, mirrored
// (SetMirrorCamera), at mirror_far_clip (F3 / F4, game/pad.c); the viewport the PC's (0.36 x 0.13
// of the screen, 9 pixels from the top), cleared; then the drawing functions of the main view with
// poly_mirror_view and pauseflag set (the sky with camera_angle.vy of the view), the effects last
// (HandleDebris: the list is empty after the main view's), then the frame.
// The PSX camera (camera_position, camera_angle, inv_camera_matrix, face_camera) is the mirror's only
// meanwhile and put back, as the float camera, DIST, far_clip, the lamps, the viewport and what the
// drawing functions write (KeepMirrorState).
void DrawRearViewMirror(void)
{
	float old_clip;
	float old_dist;
	int width;
	int height;
	IVECTOR cam_pos;
	short cam_angle;
	short cam_pitch;
	IMATRIX inv_cam_int;
	IMATRIX face_cam;
	IMATRIX face_cam_work;
	MATRIX cam_mat;
	MATRIX inv_cam_mat;
	VECTOR4 cam_pos_f;
	GAMELAMP saved_lamps[MAX_LAMPS];
	float mirror_w;
	float mirror_h;
	float mirror_x;
	float mirror_y;
	float half_height;
	int clip_x;
	int clip_y;
	int clip_w;
	int clip_h;
	int border;
	int view_angle;

	if (!RearViewMirrorShown())
		return;

	old_clip = far_clip;
	old_dist = DIST;
	width = display_width;
	height = display_height;
	cam_pos = camera_position;
	cam_angle = camera_angle.vy;
	cam_pitch = camera_angle.vx;
	inv_cam_int = inv_camera_matrix;
	face_cam = face_camera;
	face_cam_work = face_camera_work;
	cam_mat = camera_matrix_f;
	inv_cam_mat = inv_camera_matrix_f;
	cam_pos_f = camera_position_f;
	memcpy(saved_lamps, lamps, sizeof(saved_lamps));

	// the camera
	view_angle = SetMirrorCamera();
	camera_angle.vy = (short)view_angle;
	camera_angle.vx = -car_data[0].rotation.vx & 0xFFF;		// the fades of the lights, as the PC
	SetMirrorIntCamera(view_angle);

	if (scr_z > 0)
		DIST = old_dist * (float)MIRROR_SCR_Z / (float)scr_z;

	MirrorLamps(&cam_mat, &cam_pos_f);

	// the viewport
	mirror_w = (float)display_width * mirror_width_scale;
	mirror_h = (float)display_height * mirror_height_scale;
	mirror_x = (float)(display_width >> 1) - mirror_w * 0.5f;
	half_height = (float)(display_height >> 1);
	mirror_y = half_height - mirror_h * 0.5f + (mirror_h * 0.5f + 9.0f - half_height) * screen_scale;

	display_width = float_to_int(mirror_w);
	display_height = float_to_int(mirror_h);

	ResetViewport(float_to_int(mirror_x), float_to_int(mirror_y), MIRROR_VIEWPORT_CLEAR);

	SetupFrustrum();
	SetFrustrumClip(float_to_int(mirror_far_clip));

	InvalidateObjectMatrices();
	current_vertex_computed_value++;
	poly_mirror_view = 1;

	KeepMirrorState(0);
	pauseflag = 1;

	StartOfEffectsFrame();

	DrawMap();
	DrawSmashable_sprites();
	draw_garage_door();

	if (GameLevel == 0)
		draw_guitar();

	DrawWater();
	DrawTransparentObjects();
	DrawTyreTracks();
	DrawAllTheCars();
	DrawEvents(GameLevel);

	if (gLoadedMotionCapture)
		DrawAllPedestrians();

	if (!gDoInterview)
		DrawSkyDome();

	HandleDebris();

	KeepMirrorState(1);
	poly_mirror_view = 0;

	clip_x = float_to_int(clipxmin);
	clip_y = float_to_int(clipymin);
	clip_w = float_to_int(clipxmax - clipxmin);
	clip_h = float_to_int(clipymax - clipymin);

	// back to the main view
	display_width = width;
	display_height = height;

	camera_position = cam_pos;
	camera_angle.vy = cam_angle;
	camera_angle.vx = cam_pitch;
	inv_camera_matrix = inv_cam_int;
	face_camera = face_cam;
	face_camera_work = face_cam_work;
	camera_matrix_f = cam_mat;
	inv_camera_matrix_f = inv_cam_mat;
	camera_position_f = cam_pos_f;
	DIST = old_dist;
	memcpy(lamps, saved_lamps, sizeof(saved_lamps));

	ResetViewport(0, 0, MIRROR_VIEWPORT_CLIP);

	SetupFrustrum();
	SetFrustrumClip(float_to_int(old_clip));

	InvalidateObjectMatrices();
	current_vertex_computed_value++;
	CurrentRotationMatrix = &inv_camera_matrix_f;

	// the frame
	if (screen_scale >= 0.5f)
		border = 2;
	else
		border = 1;

	PcSetFlatState();
	PcSetTrans(MIRROR_TRANS_NONE);
	grDepthBufferFunction(GR_CMP_ALWAYS);

	MirrorQuad((float)(clip_x - border), (float)(clip_y - border), (float)(clip_w + 2 * border), (float)border);
	MirrorQuad((float)(clip_x - border), (float)(clip_h + clip_y), (float)(clip_w + 2 * border), (float)border);
	MirrorQuad((float)(clip_x - border), (float)clip_y, (float)border, (float)clip_h);
	MirrorQuad((float)(clip_w + clip_x), (float)clip_y, (float)border, (float)clip_h);

	grDepthBufferFunction(GR_CMP_LEQUAL);
}
