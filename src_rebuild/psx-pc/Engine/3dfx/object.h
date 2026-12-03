/*
 * Engine/3dfx/object.h - globals and functions of Engine/3dfx/object.c used by other files
 */

// TODO: psx-pc stage 4 - the PC drawing on the PC MODEL layout; the world / car drawing makes
// it draw the PSX models (docs/psx_platform_update.md, rule 2). The PC code is kept below,
// unchanged and not compiled: its types (PC MODEL, VECTOR4, ...) and several names
// (PolySizes, camera_position, ...) clash with the PSX game.
#if 0

#ifndef ENGINE_3DFX_OBJECT_H
#define ENGINE_3DFX_OBJECT_H

#include "dr_types.h"

// globals
extern VECTOR4 light_source;
extern float x_trans;
extern float y_trans;
extern float z_trans;
extern char FlipX;
extern MATRIX *CurrentRotationMatrix;
extern TEX_INFO *gShinyTexture;
extern float axis_light_intensity_down;
extern int num_pending_lamps;
extern int potential_lamps[20];
extern float axis_light_intensity_right;
extern GAMELAMP lamps[20];
extern int num_lamps;
extern float light_intensity[4096];
extern PENDING_LAMP plamps[20];
extern float axis_light_intensity_back;
extern VECTOR4 *input_vertices_ptr;
extern int num_potential_lamps;
extern float axis_light_intensity_front;
extern float axis_light_intensity_left;
extern float axis_light_intensity_up;
extern float conv_point_normals[2048];
extern char do_clipping;

// functions
extern void AddLamp(VECTOR4 *pos, int range, int red, int green, int blue);
extern void AddPendingLamp(VECTOR4 *position, int range, int red, int green, int blue);
extern BOX *CalcBoundingBox(BOX *box, int model);
extern void CalcBoundingSphere(MODEL *model, int non3D);
extern LONG CalcObjectRotationMatrices(int angular_step);
extern void DrawBoatModel(MODEL *model, int yang, VECTOR4 *pos, char clip_mode);
extern void DrawCarModel(MODEL *model, MATRIX *matrix, VECTOR4 *pos, char clip_mode, int id, int carmodel, int maxdamage, float shine);
extern void DrawObject(MODEL *model, MATRIX *matrix, VECTOR4 *position, char clip_mode);
extern void DrawObjectOS(MODEL *model, int yang, VECTOR4 *pos, char clip_mode);
extern void DrawObjectOSReuseMatrices(MODEL *model, int yang, VECTOR4 *pos, char clip_mode);
extern void DrawObjectOSUseAxisChecks(MODEL *model, int yang, VECTOR4 *pos, char clip_mode);
extern void FlushLamps(void);
extern int FrustrumCheck(VECTOR4 *pos, float bounding_sphere);
extern int FrustrumCheckFar(VECTOR4 *pos, float radius);
extern void GenerateAxisPrecalcs(void);
extern void InitWater(void);
extern void RelocateModel(MODEL *model);
extern void ScaleNormals(MODEL *model, float scale);
extern void ScaleVertices(MODEL *model, float x, float y, float z);
extern void SetFrustrumClip(int value);
extern void SetupFrustrum(void);
extern void sub_42BD3B(MODEL *model, MATRIX *matrix, VECTOR *position, char clip_mode);

// the rotation matrices about y (CalcObjectRotationMatrices)
extern MATRIX (*matrix_mem)[4096];

// adds the ambient light to a light intensity, clamped to 1 (the float bits compared as ints)
#define FAST_AMBIENT_LIGHT_ADDITION(p) \
	do \
	{ \
		if (*(int *)(p) < 0) \
		{ \
			*(p) = ambient_light_level; \
		} \
		else \
		{ \
			*(p) = ambient_light_level + *(p); \
			if (*(int *)(p) > 0x3F800000) \
				*(p) = 1.0f; \
		} \
	} while (0)

#endif // ENGINE_3DFX_OBJECT_H
#endif // stage 4
