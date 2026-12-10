/*
 * Engine/3dfx/gfxinit.c - graphics system initialisation
 *
 * Rebuilt from Driver_sym2_94.i64 (IDA folder "Engine\3dfx\gfxinit.c").
 *
 * psx-pc: a copy of game6.4g/Engine/3dfx/gfxinit.c. What reads PC game data psx-pc does not have
 * (the frontend and night flags, the fog switches, the polygon tables of polydraw.c) is left out,
 * [D] [A] with a NOTE each.
 */

#include <stdio.h>
#include <string.h>

#include "pc_types.h"		// [A] psx-pc: the PC types
#include "D3DGlide/system.h"
#include "Engine/3dfx/gfxinit.h"
#include "game/testmath.h"		// [A] psx-pc: PreCalculateOOZ
#include "shell.h"
#include "hosttime.h"		// [A] psx-pc: FrameSwapInterval

#include "D3DGlide/glide_ptrs.h"
#include "D3DGlide/d3dglide.h"
#include "D3DGlide/glide_gl.h"

#define VIEWPORT_CLEAR_FULL		1	// clear the whole screen, then clip to the viewport
#define VIEWPORT_CLEAR			2	// clip to the viewport and clear it

// [A] psx-pc: the value of the PC polydraw.c
#define VERTEX_SNAPPER			1048576.0f

// [A] psx-pc: the PC asmmath.c float_to_int (fistp under the chop rounding of FPUInit); psx-pc
// leaves the FPU alone, the conversions here are of whole screen sizes
#define float_to_int(f)			((int)(f))

// polygon draw function tables, D3D and Glide variants

void InitEngineGlobals(void);
void ResetViewport(int x, int y, char clear);
void SetFogType(void);
int EnableDepthMask(int enabled);

// uninitialised data (0xb9b314, start of the file's block per IDA mark)
int got_3d_hardware;
int got_3d_device;
int device_type;
int glide_origin;
// NOTE: hwconfig (0xb9b3d0) and bDepthBufferStatus (0xb9b464) follow later in the block;
// the slots between them are not known yet
GrHwConfiguration hwconfig;
int bDepthBufferStatus;

// NOTE: IDA names it gfxinit._glide_active (a static), but frontend.c StartGame reads it directly,
// so it must be a global
char glide_active;

// NOTE: moved here from the generated stubs; no IDA mark, the owner is a guess from the users
// and the neighbouring data
float d3d_screen_xmid;
float DIST;
float ambient_light_level;
int first_error;
float clipxmin;
float clipxmax;
float clipymin;
float clipymax;
float true_screen_xmid;
int gCurrentPalette;
float screen_ymid;
float d3d_screen_ymid;
int LastPaletteNo;
int gPreviousAlpha;
float screen_xmid;
char shitfog[64];
int last_filter_state;
float screen_scale;
char last_trans_on;
float cell_recip;
int last_tset;
int display_height;
float true_screen_ymid;
float mirror_far_clip;
char highlight;
float true_screen_scale;
int current_vertex_computed_value;
float far_clip;
int display_width;
int last_state;
int gBilinearFiltering = 1;	// [A] psx-pc: see gfxinit.h
int viewport_reset;
int ooz_far_clip;
int gUseAlphaTests;

// NOTE: [A] how much wider the screen is than 4:3, 1 at 4:3 and narrower. It only widens the view:
// the height of the picture stays as at 4:3. (game6.4g [A])
float wide_aspect = 1.0f;

// [0x425fc0] [D] [A]
// NOTE: [A] psx-pc: far_clip is kept when it is already in FAR_CLIP_MIN .. FAR_CLIP_MAX (the
// [render] drawDistance of host_main.c, F1 / F2), so a new device keeps it; the PC sets 42000 outside
// the frontend (gDoFrontend). DIST is made every frame from scr_z (BuildWorldMatrix).
void InitEngineGlobals(void)
{
	DIST = 1152.0f;
	ambient_light_level = 0.5f;
	cell_recip = 1.0f / 3000.0f;

	true_screen_xmid = (float)display_width / 2.0f;
	true_screen_ymid = (float)display_height / 2.0f;

	if (far_clip < FAR_CLIP_MIN || far_clip > FAR_CLIP_MAX)
		far_clip = FAR_CLIP_DEFAULT;

	true_screen_scale = 54321.0f;		// forces ResetViewport to recalculate
	ooz_far_clip = OOZ_TABLE_SIZE;

	LastPaletteNo = 0;
	first_error = 1;
	gPreviousAlpha = -1;
	gUseAlphaTests = 1;
	viewport_reset = 0;
	gCurrentPalette = 0;
	highlight = 0;
}

// [0x426082] [D] [A]
// NOTE: IDA shows an int return (d3d_SetScreenScale's leftover); nothing uses it
// NOTE: [A] tells the OpenGL device the scale
// NOTE: [A] the OOZ scale is divided by wide_aspect (game6.4g [A]: a wider screen widens the view)
// NOTE: [A] psx-pc: no gGameLoading: the viewport is the one of a game frame
void ResetViewport(int x, int y, char clear)
{
	if (true_screen_scale != screen_scale)
	{
		true_screen_scale = screen_scale;

		screen_scale = (float)display_width / 640.0f / wide_aspect * screen_scale;
		PreCalculateOOZ();

		screen_scale = true_screen_scale;
	}

	clipxmin = (float)display_width / 2.0f + (float)x - (float)display_width * screen_scale / 2.0f;
	clipymin = (float)display_height / 2.0f + (float)y - (float)display_height * screen_scale / 2.0f;
	clipxmax = (float)display_width * screen_scale + clipxmin;
	clipymax = (float)display_height * screen_scale + clipymin;

	screen_xmid = (float)(display_width / 2);
	screen_ymid = (float)(display_height / 2);

	d3d_screen_xmid = screen_xmid + (float)x;
	d3d_screen_ymid = screen_ymid + (float)y;

	screen_xmid = (float)x + VERTEX_SNAPPER + screen_xmid;
	screen_ymid = (float)y + VERTEX_SNAPPER + screen_ymid;

	true_screen_xmid = (float)(display_width / 2);
	true_screen_ymid = (float)(display_height / 2);

	if (clear == VIEWPORT_CLEAR_FULL)
	{
		grClipWindow(0, 0, display_width, display_height);
		grBufferClear(0, 0, GR_WDEPTHVALUE_FARTHEST);
		grClipWindow(float_to_int(clipxmin), float_to_int(clipymin), float_to_int(clipxmax), float_to_int(clipymax));
	}
	else if (clear == VIEWPORT_CLEAR)
	{
		// NOTE: this branch converts with plain casts (_ftol) in the binary, the others with float_to_int
		grClipWindow((FxU32)clipxmin, (FxU32)clipymin, (FxU32)clipxmax, (FxU32)clipymax);
		grBufferClear(0, 0, GR_WDEPTHVALUE_FARTHEST);
	}
	else
	{
		grClipWindow(float_to_int(clipxmin), float_to_int(clipymin), float_to_int(clipxmax), float_to_int(clipymax));
	}

	gl_SetScreenScale(screen_scale);
}

// [A]
// Moves the centre of the 3D to x of the view, 0 its left edge, 1 the right one: what the PSX
// SetGeomOffset does for the credits. The clip window stays; ResetViewport puts the centre back.
void SetViewCentreX(float x)
{
	float shift;

	shift = (x - 0.5f) * (clipxmax - clipxmin);

	d3d_screen_xmid = (float)(display_width / 2) + shift;
	screen_xmid = d3d_screen_xmid + VERTEX_SNAPPER;
}

// [0x4264c2] [D]
int Detect3dfx(void)
{
	grGlideInit();
	return grSstQueryHardware(&hwconfig) == FXTRUE;
}

// [A]
// How much wider than 4:3 display_width x display_height is, 1 when it is not. (game6.4g [A])
static void SetWideAspect(void)
{
	wide_aspect = 1.0f;

	if (display_width * 3 > display_height * 4)
		wide_aspect = (float)(display_width * 3) / (float)(display_height * 4);
}

// [0x4264eb] [D] [A]
// Opens the 3D window (fullscreen at display_width or windowed) and sets the default render state.
// NOTE: [A] no window handle, the OpenGL device has the SDL window
// NOTE: [A] psx-pc: never upside down (gDoAussie is a PC switch); no FPUInit (the PSX step is
// integer); no polygon tables (polydraw.c has none here)
int InitDrawingSystem(int fullscreen, int keepViewport)
{
	int flipped;
	GrScreenResolution_t res;

	// NOTE: [A] windowed mode keeps the frame and the window position
	SetGameWindowSize(display_width, display_height);
	SetWideAspect();		// [A] game6.4g

	flipped = 0;

	InitEngineGlobals();

	grSstSelect(0);

	if (!fullscreen)
	{
		if (!grSstWinOpen(0, GR_RESOLUTION_NONE, GR_REFRESH_60Hz, GR_COLORFORMAT_ARGB, flipped, 2, 1))
			return 0;
	}
	else if (fullscreen == 1)
	{
		switch (display_width)
		{
			case 320:
				res = GR_RESOLUTION_320x240;
				break;
			case 512:
				res = GR_RESOLUTION_512x384;
				break;
			case 640:
				res = GR_RESOLUTION_640x480;
				break;
			case 800:
				res = GR_RESOLUTION_800x600;
				break;
			case 1024:
				res = GR_RESOLUTION_1024x768;
				break;
			case 1280:
				res = GR_RESOLUTION_1280x1024;
				break;
			case 1600:
				res = GR_RESOLUTION_1600x1200;
				break;
			default:
				return 0;
		}

		if (!grSstWinOpen(0, res, GR_REFRESH_60Hz, GR_COLORFORMAT_ARGB, flipped, 2, 1))
			return 0;
	}

	grDepthBufferMode(GR_DEPTHBUFFER_WBUFFER);
	EnableDepthMask(1);
	grDepthBufferFunction(GR_CMP_LEQUAL);
	grCullMode(GR_CULL_DISABLE);

	if (!keepViewport)
	{
		screen_scale = 1.0f;
		ResetViewport(0, 0, VIEWPORT_CLEAR_FULL);

		current_vertex_computed_value = 28011972;	// January 28th, 1972 - someone's birthday?!
	}

	last_tset = -1;
	last_state = -1;

	grAlphaTestReferenceValue(0x82);
	grConstantColorValue(0xBB000000);

	SetFogType();

	grTexCombineFunction(GR_TMU0, GR_TEXTURECOMBINE_DECAL);

	glide_active = 1;
	last_filter_state = -1;

	return 1;
}

// [A]
// The game display takes the size of the window (FollowWindowSize, shell.c). The device keeps its
// textures and state, only its buffers change; the view is set up again as ExpandViewport does,
// the OOZ table too. 0 when the device can't take the size. (game6.4g)
int ResizeDisplay(int width, int height)
{
	if (!gl_ResizeDevice(width, height))
		return 0;

	display_width = width;
	display_height = height;

	SetWideAspect();

	true_screen_xmid = (float)display_width / 2.0f;
	true_screen_ymid = (float)display_height / 2.0f;

	true_screen_scale = 54321.0f;		// forces ResetViewport to recalculate

	ResetViewport(0, 0, VIEWPORT_CLEAR_FULL);
	viewport_reset = 2;

	return 1;
}

// [0x4267de] [D] [A]
// NOTE: [A] psx-pc: the day fog only (gDarkNight and do_fogging are PC game data); StartOfFrame
// leaves the fog off
void SetFogType(void)
{
	grFogColorValue(0xAAAAAA);
	guFogGenerateExp(shitfog, 0.00012f);

	grFogTable(shitfog);
}

// [0x426a17] [D] [A]
// NOTE: [A] psx-pc: no FPURestore (no FPUInit)
void ShutdownDrawingSystem(void)
{
	glide_active = 0;
	grGlideShutdown();
}

// [0x426a2d] [D] [A]
// NOTE: [A] psx-pc: no fog and the colour is always cleared (do_fogging and do_clear are PC game
// data; the PSX clears nothing, it draws the sky and the world over the whole screen)
void StartOfFrame(void)
{
	grFogMode(GR_FOG_DISABLE);

	grBufferClear(0, 0, GR_WDEPTHVALUE_FARTHEST);
}

// [0x426a8a] [D] [A]
// NOTE: [A] psx-pc: current_object_computed_value is the PSX one (draw.c), not counted here; the
// swap interval is the frame's (FrameSwapInterval, hosttime.c)
void EndOfFrame(void)
{
	grBufferSwap(FrameSwapInterval());

	if (viewport_reset)
	{
		ResetViewport(0, 0, 1);
		viewport_reset--;
	}
}

// [0x426aca] [D]
int EnableDepthMask(int enabled)
{
	int old_status;

	old_status = bDepthBufferStatus;
	bDepthBufferStatus = enabled;

	grDepthMask(enabled);

	return old_status;
}
