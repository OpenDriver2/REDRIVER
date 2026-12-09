/*
 * testmath.h - globals and functions of testmath.c used by other files
 *
 * psx-pc: the PC file's drawing part (the OOZ table, the float camera). Needs pc_types.h.
 */

#ifndef DR_GAME_TESTMATH_H
#define DR_GAME_TESTMATH_H

#include "pc_types.h"

#define OOZ_TABLE_SIZE		56250

extern float ooz_table[OOZ_TABLE_SIZE];
float GetOOZ(float z);		/* [A] psx-pc: ooz_table without the cut to a whole z */

// [A] psx-pc: the float camera of the PC drawing (game6.4g camera_matrix, inv_camera_matrix,
// camera_position): the PSX step has integer globals of these names (camera.c), so the PC ones
// carry _f. Made every frame from the PSX camera (BuildWorldMatrix, called by DrawMap).
// View space is the PSX one: x right, y down, z forward, without the PSX aspect matrix (the PC
// projection scales x and y alike: VertexRotatePers, DIST). With CurrentRotationMatrix =
// &inv_camera_matrix_f, MatrixRotate takes a world vector relative to camera_position_f into view
// space; with &camera_matrix_f it takes a view vector back into the world.
extern MATRIX camera_matrix_f;
extern MATRIX inv_camera_matrix_f;
extern VECTOR4 camera_position_f;

extern void BuildWorldMatrix(void);
extern void SetFloatCameraAngles(int ax, int ay, int az, int flip_y, int flip_x);	// [A] IBuildWorldMatrix (asmmath.c)
extern void PreCalculateOOZ(void);

#endif
