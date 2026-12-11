/*
 * testmath.c - the perspective divide table and the float camera of the drawing
 *
 * Rebuilt from Driver_sym2.i64 (the PC game6.4g/testmath.c). psx-pc: only its drawing part.
 */

#include "driver.h"
#include "pc_types.h"
#include "Engine/3dfx/gfxinit.h"
#include "testmath.h"
#include "interp.h"		/* [A] psx-pc: the in-between frame (InterpBlendCamera) */

#include <math.h>
#include <string.h>

// [A] psx-pc: the PSX picture is 320 x 240 at the distance scr_z (the 512 pixels of its screen are
// the aspect matrix, x * 6553 / 4096); the PC's is 640 x 480 at DIST
#define PSX_VIEW_WIDTH		320.0f
#define PC_VIEW_WIDTH		640.0f
#define PSX_ONE				4096.0f		// 1.0 of the PSX matrices

float ooz_table[OOZ_TABLE_SIZE];

// [A] psx-pc: see testmath.h
MATRIX camera_matrix_f;
MATRIX inv_camera_matrix_f;
VECTOR4 camera_position_f;

// [A] psx-pc: the float camera rotation (SetFloatCameraAngles) and the integer one it stands for
static float cam_rot[3][3];
static IMATRIX cam_rot_int;
static int cam_rot_made;

#define CAM_ANGLE_TO_RAD	(3.14159265358979323846 / 2048.0)

// [A]
// psx-pc: the float camera rotation as IBuildWorldMatrix makes inv_camera_matrix: the identity
// turned about y, z and x (IRotMatrixY / Z / X), then the aspect matrix (x * 6553 / 4096); the
// cheats flip rows 1 (Australia) and 0. Kept with the integer matrix it stands for.
void SetFloatCameraAngles(int ax, int ay, int az, int flip_y, int flip_x)
{
	double m[3][3];
	double s;
	double c;
	double t1;
	double t2;
	int i;
	int j;

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			m[i][j] = i == j ? 1.0 : 0.0;

	// IRotMatrixY
	s = sin(ay * CAM_ANGLE_TO_RAD);
	c = cos(ay * CAM_ANGLE_TO_RAD);
	for (i = 0; i < 3; i++)
	{
		t1 = m[0][i];
		t2 = m[2][i];
		m[0][i] = t1 * c + t2 * s;
		m[2][i] = -t1 * s + t2 * c;
	}

	// IRotMatrixZ
	s = sin(az * CAM_ANGLE_TO_RAD);
	c = cos(az * CAM_ANGLE_TO_RAD);
	for (i = 0; i < 3; i++)
	{
		t1 = m[0][i];
		t2 = m[1][i];
		m[0][i] = t1 * c - t2 * s;
		m[1][i] = t1 * s + t2 * c;
	}

	// IRotMatrixX
	s = sin(ax * CAM_ANGLE_TO_RAD);
	c = cos(ax * CAM_ANGLE_TO_RAD);
	for (i = 0; i < 3; i++)
	{
		t1 = m[1][i];
		t2 = m[2][i];
		m[1][i] = t1 * c - t2 * s;
		m[2][i] = t1 * s + t2 * c;
	}

	// the aspect matrix: the PSX screen is 512 pixels wide for 320 of a 4:3 picture
	for (i = 0; i < 3; i++)
		m[0][i] *= 6553.0 / 4096.0;

	if (flip_y)
	{
		for (i = 0; i < 3; i++)
			m[1][i] = -m[1][i];
	}

	if (flip_x)
	{
		for (i = 0; i < 3; i++)
			m[0][i] = -m[0][i];
	}

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			cam_rot[i][j] = (float)m[i][j];

	cam_rot_int = inv_camera_matrix;
	cam_rot_made = 1;
}

// [A]
// psx-pc: the float camera rotation (rows as inv_camera_matrix, the aspect matrix in): the one of
// SetFloatCameraAngles, else made from inv_camera_matrix when that is not the matrix it was made
// with (the motel and the look-at cameras set it themselves).
static void GetFloatCameraRotation(float m[3][3])
{
	int i;
	int j;

	if (!cam_rot_made || memcmp(cam_rot_int.m, inv_camera_matrix.m, sizeof(cam_rot_int.m)) != 0)
	{
		for (i = 0; i < 3; i++)
			for (j = 0; j < 3; j++)
				cam_rot[i][j] = (float)inv_camera_matrix.m[i][j] / PSX_ONE;

		cam_rot_int = inv_camera_matrix;
		cam_rot_made = 1;
	}

	memcpy(m, cam_rot, sizeof(cam_rot));
}

// [0x52824e] [D] [A]
// The camera matrix and its inverse for the drawing of the frame.
// NOTE: [A] psx-pc: the PC makes camera_matrix from camera_angle (CalcMatrixXYZ) and inverts it.
// Here the float camera is the PSX camera of the frame: the rotation of inv_camera_matrix (in
// float from the angles when IBuildWorldMatrix made it, else from the integer matrix: the motel,
// the look-at cameras; GetFloatCameraRotation), transposed for
// MatrixRotate (rows): inv_camera_matrix_f.m[j][i] = inv_camera_matrix.m[i][j] / 4096, with the
// aspect matrix taken out of the x row (the PSX 512 pixel wide screen, which the PC projection
// does not have); camera_matrix_f is its transpose (InvertMatrix). The cheat flips (Australia,
// MagicMirror) stay in it. camera_position_f is camera_position; DIST follows scr_z (the camera
// zoom of the PSX), so the PC projection frames the picture as the PSX one.
void BuildWorldMatrix(void)
{
	float m[3][3];
	float aspect_x;
	int i;
	int j;

	GetFloatCameraRotation(m);

	aspect_x = (float)aspect.m[0][0] / PSX_ONE;

	for (j = 0; j < 3; j++)
		m[0][j] /= aspect_x;

	memset(&inv_camera_matrix_f, 0, sizeof(inv_camera_matrix_f));
	memset(&camera_matrix_f, 0, sizeof(camera_matrix_f));

	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
		{
			inv_camera_matrix_f.m[j][i] = m[i][j];
			camera_matrix_f.m[i][j] = m[i][j];
		}
	}

	camera_position_f.vx = (float)camera_position.vx;
	camera_position_f.vy = (float)camera_position.vy;
	camera_position_f.vz = (float)camera_position.vz;
	camera_position_f.vw = 0.0f;

	DIST = (float)scr_z * (PC_VIEW_WIDTH / PSX_VIEW_WIDTH);

#ifdef OPENDRIVER_INTERPOLATE
	/* [A] psx-pc: the blended camera of the in-between frame (game/interp.c) */
	if (interp_camera)
		InterpBlendCamera();
#endif
}

// [0x528277] [D]
// ooz_table[z] = screen_scale / z (perspective divide lookup).
void PreCalculateOOZ(void)
{
	int i;

	for (i = 0; i < OOZ_TABLE_SIZE; i++)
	{
		if (i)
			ooz_table[i] = screen_scale / (float)i;
		else
			ooz_table[0] = 0.0f;
	}
}

// [A]
// NOTE: psx-pc: ooz_table at a z that is not whole. The table (the z cut to a whole number) moved the vertices
// near the camera by up to 1 / z: 2% at the near plane, many pixels on a large polygon,
// another way for each vertex and each frame.
float GetOOZ(float z)
{
	if (z < 1.0f)
		return ooz_table[0];

	if (z >= (float)(OOZ_TABLE_SIZE - 1))
		return ooz_table[OOZ_TABLE_SIZE - 1];

	return ooz_table[1] / z;
}
