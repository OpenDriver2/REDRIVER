/*
 * Engine/3dfx/gfxinit.h - globals and functions of Engine/3dfx/gfxinit.c used by other files
 *
 * psx-pc: the copy of game6.4g; what gfxinit.c leaves out is left out here too.
 */

#ifndef ENGINE_3DFX_GFXINIT_H
#define ENGINE_3DFX_GFXINIT_H

#include "pc_types.h"		// [A] psx-pc: the PC types

// globals
extern int using_glide;
extern char glide_active;
extern int got_3d_hardware;
extern int got_3d_device;
extern int device_type;
extern int glide_origin;
extern float d3d_screen_xmid;
extern float DIST;
extern float ambient_light_level;
extern int first_error;
extern float clipxmin;
extern float clipxmax;
extern float clipymin;
extern float clipymax;
extern float true_screen_xmid;
extern int gPalettePresent[50];
extern int gCurrentPalette;
extern float screen_ymid;
extern float d3d_screen_ymid;
extern int LastPaletteNo;
extern int gPreviousAlpha;
extern float screen_xmid;
extern char shitfog[64];
extern int last_filter_state;
extern char gPalette[50][1024];
extern float screen_scale;
extern char last_trans_on;
extern float cell_recip;
extern int last_tset;
extern int display_height;
extern float true_screen_ymid;
extern float mirror_far_clip;
extern char highlight;
extern float true_screen_scale;
extern int current_vertex_computed_value;
extern float far_clip;
extern int display_width;
extern int last_state;
extern int gBilinearFiltering;	// [A] psx-pc: [render] bilinearFiltering (host_main.c): the textures are filtered
extern int viewport_reset;
extern int ooz_far_clip;
extern int gUseAlphaTests;
extern float wide_aspect;		// [A] game6.4g: how much wider than 4:3 the screen is

// [A] the PC's far_clip range (general.c CheckMiscKeys: F1 / F2 by 3000) and its default
// (InitEngineGlobals); psx-pc: [render] drawDistance (host_main.c)
#define FAR_CLIP_MIN		15000.0f
#define FAR_CLIP_MAX		45000.0f
#define FAR_CLIP_STEP		3000.0f
#define FAR_CLIP_DEFAULT	42000.0f
// [A] psx-pc: the range of mirror_far_clip, as the PC keys (general.c CheckMiscKeys) and menus;
// the step FAR_CLIP_STEP
#define MIRROR_FAR_CLIP_MIN		15000.0f
#define MIRROR_FAR_CLIP_MAX		42000.0f
#define MIRROR_FAR_CLIP_DEFAULT	30000.0f	// the PC detail level 2 (frontend/config.c; 3: 42000)

// functions
extern int Detect3dfx(void);
extern int EnableDepthMask(int enabled);
extern void EndOfFrame(void);
extern void ExpandViewport(void);
extern int InitDrawingSystem(int fullscreen, int keepViewport);
extern void InitEngineGlobals(void);
extern void ReduceViewport(void);
extern void ResetViewport(int x, int y, char clear);
extern void SetViewCentreX(float x);	// [A] psx-pc: the centre of the 3D, 0.5 the middle
extern void SetFogType(void);
extern void ShutdownDrawingSystem(void);
extern void StartOfFrame(void);
extern void SwapPalette(int PaletteNo);

#endif // ENGINE_3DFX_GFXINIT_H
