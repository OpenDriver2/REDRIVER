/*
 * Engine/3dfx/polydraw.h - globals and functions of Engine/3dfx/polydraw.c used by other files
 */

/* [A] psx-pc: the live part - the PC polygon drawing of the PSX polygons as they are
   (docs/psx_pc_render.md). Needs driver.h and pc_types.h before. */
#ifndef ENGINE_3DFX_POLYDRAW_PSX_H
#define ENGINE_3DFX_POLYDRAW_PSX_H

extern const float VERTEX_SNAPPER;
extern char force_transparency;
extern VERTEX conv_points[4096];
extern int polyblock;					// the polygon being drawn; each draw function steps past it

// the draw functions of the PSX polygon types of the generic models (poly_block, the type byte
// & 0x1F, PolySizes of draw.c); trans: PolyTrans (0 opaque, else see SetTransparency)
extern void (*PolygonDrawFunction_Glide[56])(int trans);
extern void (*ClipNearPolygonDrawFunction_Glide[56])(int trans);
extern void (*ClipFarPolygonDrawFunction_Glide[56])(int trans);

// [A] psx-pc: the PC transparencies added for the PSX ABR 0 (B/2 + F/2) and 3 (B + F/4)
// (SetTransparency; force_transparency can take them too)
#define TRANS_HALF		4
#define TRANS_QUARTER	5

// [A] psx-pc: the light of the polygons drawn (1.0 none; object.c sets a building plane group's)
extern float poly_light_intensity;
// [A] psx-pc: the next subdivision word of the tile being drawn (mode 5)
extern unsigned int *poly_tile_subdiv;

// [A] psx-pc: the draw functions of the other PSX layouts; clip 0, 1 near, 2 far (clip_mode)
void DrawBuildingPoly(int clip);						// a DrawTile polygon at polyblock
void DrawMotelModelPolys(MODEL *model, int clip);		// [A] the polygons of a motel model
void DrawTilePoly(int mode, int near_tile, int clip);	// a tile polygon at polyblock by its mode
void DrawTileFlatModel(MODEL *model, int clip);		// the 3x3 grid of a flat tile
void DrawTileFlatModelFT4(MODEL *model, int clip);		// a flat tile as one quad
void DrawSpriteModel(MODEL *model, int clip);			// a sprite under the camera-facing matrix
// [A] psx-pc (package A): the cars, wheels, low detail cars, the car shine and the polygons
// built in view space (the pedestrian body parts); clip from poly_clip_mode (set by object.c
// DrawCarModel, DrawWheelModel, DrawCarLowModel)
extern int poly_clip_mode;
void SetupCarShine(void);
void DrawCarShine(void);
void DrawCarPolys(int num, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny, int quad);
void DrawWheelPolys(MODEL *model, int transparent);
void DrawCarLowPolys(MODEL *model, int palette);
void DrawPsxViewPoly(int n, VECTOR4 *view, unsigned int *uv, unsigned int rgb, int tpage, int clut, int trans);
void ClipTestScaleRGBUV(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float r1, float g1, float b1, float u1, float v1);
void FarClipTestScaleRGBUV(VERTEX *from, VERTEX *to, float r0, float g0, float b0, float u0, float v0, float r1, float g1, float b1, float u1, float v1);
// [A] psx-pc: the camera is a mirror image (the rear view mirror, game/mirror.c): the polygons
// facing the camera turn the other way round in view space
extern char poly_mirror_view;

#endif // ENGINE_3DFX_POLYDRAW_PSX_H

// TODO: psx-pc stage 4 - the PC drawing on the PC MODEL layout; the world / car drawing makes
// it draw the PSX models (docs/psx_platform_update.md, rule 2). The PC code is kept below,
// unchanged and not compiled: its types (PC MODEL, VECTOR4, ...) and several names
// (PolySizes, camera_position, ...) clash with the PSX game.
#if 0

#ifndef ENGINE_3DFX_POLYDRAW_H
#define ENGINE_3DFX_POLYDRAW_H

#include "dr_types.h"

// globals
extern const float VERTEX_SNAPPER;
extern char gShinyType;
extern void (*PolygonDrawFunction_D3D[])(int);
extern void (*ClipNearPolygonDrawFunction_D3D[])(int);
extern void (*ClipFarPolygonDrawFunction_D3D[])(int);
extern int PolySizes[56];
extern char PolyLit[56];
extern char PolyTrans[56];
extern void (*PolygonDrawFunction_Glide[])(int);
extern void (*ClipNearPolygonDrawFunction_Glide[])(int);
extern void (*ClipFarPolygonDrawFunction_Glide[])(int);
extern SVECTOR camera_angle;
extern VECTOR4 camera_position;
extern char force_transparency;
// most references: Engine/3dfx/polydraw.c 118, Engine/3dfx/object.c 2
extern float lit_vertex_color;
extern VERTEX conv_points[4096];
// most references: Engine/3dfx/polydraw.c 267, Engine/3dfx/object.c 108, debris.c 2
extern int polyblock;

// functions
extern int CalcDuplicateNormals(MODEL *model);
extern int ConvertModelToInternalFormat(MODEL *in, MODEL *out);
extern void DrawCarShine(void);
extern void DrawClippedPOLYFT4(int trans);
extern void DrawPOLYFT4(int trans);
extern void SetAxisBits(MODEL *model);
extern void SetupCarShine(void);

#endif // ENGINE_3DFX_POLYDRAW_H
#endif // stage 4
