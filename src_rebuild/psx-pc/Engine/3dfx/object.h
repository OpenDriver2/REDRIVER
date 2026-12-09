/*
 * Engine/3dfx/object.h - globals and functions of Engine/3dfx/object.c used by other files
 */

/* [A] psx-pc: the live part - the PC object drawing on the PSX models (docs/psx_pc_render.md).
   MODEL is the PSX one (dr_types.h), drawn as it is: no conversion, the vertices (SVECTOR) are
   cast to float when they are rotated. Needs driver.h and pc_types.h before. */
#ifndef ENGINE_3DFX_OBJECT_PSX_H
#define ENGINE_3DFX_OBJECT_PSX_H

// the model being drawn (set by the DrawObject* functions, read by polydraw.c)
extern float x_trans;
extern float y_trans;
extern float z_trans;
extern char FlipX;
extern MATRIX *CurrentRotationMatrix;
extern SVECTOR *input_vertices_ptr;		// [A] psx-pc: the PSX model vertices (the PC: VECTOR4)
extern char do_clipping;

// [A] psx-pc: the light (as the PC): the direction to the light in the world, the axis
// intensities (ChangeLightLevel, after light_source / ambient_light_level change), the light in
// model space of the four axis angles (GenerateAxisPrecalcs)
extern VECTOR4 light_source;
extern float axis_light_intensity_right;
extern float axis_light_intensity_left;
extern float axis_light_intensity_down;
extern float axis_light_intensity_up;
extern float axis_light_intensity_front;
extern float axis_light_intensity_back;
extern VECTOR4 prerot_light_source[4];
extern int gNoFarFade;

// the light of an intensity (light . normal) plus the ambient light, at most 1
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

// the frustum (world space, from the float camera; SetupFrustrum once a frame after
// BuildWorldMatrix, it turns the far fade on). FrustrumCheckFar: pos the world position, radius
// the bounding sphere; 0 outside, 1 inside, 2 across the near plane, 3 across the far plane;
// sets do_clipping.
extern int FrustrumCheckFar(VECTOR4 *pos, float radius);
extern void SetupFrustrum(void);
extern void SetFrustrumClip(int value);
extern void SetFarFade(int on);
extern void ChangeLightLevel(void);
extern void GenerateAxisPrecalcs(void);
extern void CalcObjectRotationMatrices_f(void);

// the object drawing; yang: the PSX cell object angle (cop->yang & 0x3F, 64 steps); pos: the
// model position relative to the camera, rotated by inv_camera_matrix_f (MatrixRotate);
// clip_mode: 0 none, 1 near clip, 2 far clip. The model kind (sprite, tile, building, generic)
// is found from the model itself; DrawGenericModelOS draws any model as a generic one.
extern void DrawObjectOS(MODEL *model, int yang, VECTOR4 *pos, char clip_mode);
extern void DrawObjectOSReuseMatrices(MODEL *model, int yang, VECTOR4 *pos, char clip_mode);
extern void DrawObjectOSUseAxisChecks(MODEL *model, int yang, VECTOR4 *pos, char clip_mode);
extern void DrawBoatModel(MODEL *model, int yang, VECTOR4 *pos, char clip_mode);
extern void DrawGenericModelOS(MODEL *model, int yang, VECTOR4 *pos, char clip_mode);

// [A] psx-pc (package A): the models with a rotation of their own; matrix: the model's rotation
// into the world in the PC row form (PsxToFloatMatrix of the PSX IMATRIX), pos as above.
// DrawObject: a generic PSX model (the pedestrian heads); DrawCarModel: a PSX car body (the
// CAR_MODEL lists, ghost the PSX transparent flag); DrawWheelModel: a PSX wheel (verts the spun
// rim); DrawCarLowModel: a PSX low detail car (palette gCarPalette).
extern void PsxToFloatMatrix(IMATRIX *in, MATRIX *out);
extern void DrawObject(MODEL *model, MATRIX *matrix, VECTOR4 *position, char clip_mode);
extern void DrawCarModel(CAR_MODEL *car, MATRIX *matrix, VECTOR4 *pos, char clip_mode, int ghost);
extern void DrawWheelModel(MODEL *model, SVECTOR *verts, MATRIX *matrix, VECTOR4 *pos, char clip_mode, int transparent);
extern void DrawCarLowModel(MODEL *model, MATRIX *matrix, VECTOR4 *pos, char clip_mode, int palette);

// the lamps (PC dynamic lights): FlushLamps at the start of the frame's drawing, AddLamp (pos a
// PSX world position) after SetupFrustrum and the PSX PVS, before the models they light; the
// lamps reaching the model being drawn (potential_lamps, set by the draw functions above) light
// its polygons (polydraw.c). AddPendingLamp keeps one for the next frame's DoNightSpecificStuff.
extern int num_lamps;
extern GAMELAMP lamps[MAX_LAMPS];
extern int num_potential_lamps;
extern int lamps_on_night_textures;		// [A] the model has the night in its textures (LA), polydraw.c AddLampLight
extern int potential_lamps[MAX_LAMPS];
extern int num_pending_lamps;
extern PENDING_LAMP plamps[MAX_LAMPS];
extern int gLampDawnScale;				// game/effects.c: the lamp colour scale, 256 = 1
extern int gDoRearViewMirror;			// game/mirror.c
extern void FlushLamps(void);
extern void AddLamp(VECTOR4 *pos, int range, int red, int green, int blue);
extern void AddPendingLamp(VECTOR4 *position, int range, int red, int green, int blue);
extern void CalcVisibleLampsRadius(VECTOR4 *pos, float radius);
extern void CalcVisibleLamps(VECTOR4 *pos, MODEL *model);

// [A] psx-pc: a second view of the frame (the rear view mirror, game/mirror.c): the matrix caches
// made again
extern void InvalidateObjectMatrices(void);

#endif // ENGINE_3DFX_OBJECT_PSX_H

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
