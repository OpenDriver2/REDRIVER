#include "driver.h"
/* Driver 1 PSX - motel ("flat") main loop, model drawing and camera selection.
   IDA folder: FLAT/FLAT.C, addresses 0x1C9048-0x1CCD58.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"
#include "../hosttime.h"
#include "savegame.h"	/* [A] psx-pc: DoMotelSavegame */

/* NOTE: the two jump tables at 0x1C09E0 / 0x1C0A00 are compiler data and are not rebuilt. */

/* Data at 0x1CEF30..0x1CF364, in address order. */
// NOTE: [A] psx-pc: at the PC height, 430 of 480 (the PSX: 210 of 240)
FE_TEXT motel_textitems[2] =
{
	{ 50, 430, 0, 1, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ -1, -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};
/* NOTE: write-only in DoFlat (cleared), no reader found. */
int motel_unknown_flag = 0;
int motel_saved_music_volume = 0;
MLADDER_ROOM_PSX *motel_room = 0;
int motel_restore_music = 0;
int motel_last_vsync = 0;
unsigned char motel_cam_pairs[10][2] =
{
	{ 0, 1 }, { 1, 2 }, { 2, 3 }, { 3, 4 }, { 4, 0 },
	{ 0, 5 }, { 1, 6 }, { 2, 7 }, { 3, 8 }, { 4, 9 },
};
int motel_camera_option = 0;
int motel_camera_moving = 0;
int motel_result = -1;
IMATRIX motel_base_matrix =
{
	{ { 6553, 0, 0 }, { 0, 4096, 0 }, { 0, 0, 4096 } },
	{ 0, 0, 0 },
};
int motel_fade_active = 0;
int motel_fade_step = 2;
int motel_fade_intensity = 255;
int motel_model_flags = 0;
/* the plot tables of DrawMotelModel live in the scratchpad (MOTEL_PLOT) */
unsigned char *motel_polyidx = scratchpad.motel.polyidx;			/* 0x1F800010 */
unsigned char *motel_edgeidx = scratchpad.motel.edgeidx;			/* 0x1F800014 */
signed char *motel_subquadidx = scratchpad.motel.subquadidx;		/* 0x1F800024 */
MOTEL_VERTEX *motel_verts = scratchpad.motel.verts;				/* 0x1F800044 */
DVECTOR *motel_sxy = scratchpad.motel.sxy;						/* 0x1F800244 */
DVECTOR *motel_sxy_alias = scratchpad.motel.sxy;					/* 0x1F800244 */
unsigned int *motel_sz = scratchpad.motel.sz;						/* 0x1F800264 */
/* NOTE: the table is copied into the scratchpad on every DrawMotelModel call. */
MOTEL_POLYFUNC motel_polyfuncs[4] =
{
	DrawMotelPolyType0, DrawMotelPolyType1, DrawMotelPolyFT3, DrawMotelPolyFT4,
};
unsigned char motel_polyidx_init[4] = { 0, 1, 2, 3 };
unsigned char motel_edgeidx_init[12] = { 0, 3, 2, 1, 0, 2, 0, 1, 2, 0, 0, 0 };
/* only entries 0..15 (four sub-quads) are read by AddMotelQuad */
signed char motel_subquadidx_init[28] =
{
	0, -2, -1, -5, -5, -1, -4, 3, -2, 1, -3, -1, -1, -3,
	2, -4, 0, -3, -1, -3, -2, 1, -3, -1, -2, -1, -2, 2,
};

/* Second data block, 0x1D30F0..0x1D329C. */
TEXTURE_DETAILS motel_left_arrow_texture;	/* used by flat/frontend.c */
TEXTURE_DETAILS motel_right_arrow_texture;
int motel_music_target = 0;
int motel_music_step = 0;
unsigned int motel_poly_tpage = 0;
unsigned int motel_poly_clut = 0;
int motel_num_verts = 0;
unsigned char *motel_model_vertices = 0;
int motel_subdivision_depth = 0;
short motel_clip_counts[10] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

// [0x1C9048] [D] [A] [A]
// NOTE: [A] host build, as REDRIVER2 GameLoop: CloseShutters steps 16 lines a frame instead of 2,
// PsyCross presents each step, so 2 takes over 2 seconds.
// NOTE: MSVC division guards (`_break`) in FadeMotel/DoMotelAnswerphone are omitted.
// NOTE: [A] psx-pc: the frame ends with MotelEndFrame (two vertical blanks since the last one, as the
// VSync(-1) wait, then the PC frame); the shutters close 16 lines a frame, as the host build.
int DoFlat(MLADDER_ROOM_PSX *room)
{
	int was_moving;
	int camera_frames;
	int moving;

	was_moving = 0;
	motel_room = room;
	gNoReplaySaveAllowed = 0;
	NewLevel = 1;
	motel_saved_music_volume = gMusicVolume;
	SetReverbState(0);
	InitFlat();
	CloseShutters(16, 320, 512);
	motel_camera_option = 0;
	SetMotelCameraIndex(5);
	motel_camera_option = 0;
	motel_textitems[0].text = gLanguageStrings[GTXT_SaveGame];
	GetTextureDetails("LEFTARRO", &motel_left_arrow_texture);
	GetTextureDetails("RIGHTARR", &motel_right_arrow_texture);
	motel_result = -1;
	motel_unknown_flag = 0;
	camera_frames = DoMotelCamera(0);
	FadeMotel(1, camera_frames);
	motel_restore_music = 0;
	SetTextColour(255, 255, 255);
	motel_last_vsync = VBlankCount();
	for ( ;; )
	{
		ReadInput();
		if ( ControlMotel() == -1 )
			break;
		StartOfMotelFrame();
		if ( motel_restore_music == 1 )
		{
			gMusicVolume += motel_music_step;
			if ( gMusicVolume >= motel_music_target )
			{
				gMusicVolume = motel_music_target;
				motel_restore_music = 0;
			}
		}
		moving = motel_camera_moving;
		if ( motel_camera_moving == 0 )
		{
			if ( was_moving == 1 )
			{
				FadeInOptionName();
				moving = motel_camera_moving;
			}
			if ( moving == 0 )
				DrawMotelMenu(motel_textitems);
		}
		was_moving = motel_camera_moving;
		if ( motel_camera_moving == 0 )
			DrawMotelArrows();
		MotelEndFrame();
	}
	gInMotel = 0;
	gMusicVolume = motel_saved_music_volume;
	UnprepareXA();
	return motel_result;
#if 0 // the PSX code
	int was_moving;
	int camera_frames;
	int moving;

	was_moving = 0;
	motel_room = room;
	gNoReplaySaveAllowed = 0;
	NewLevel = 1;
	motel_saved_music_volume = gMusicVolume;
	SetReverbState(0);
	InitFlat();
#ifdef PSX
	CloseShutters(2, 320, 512);
#else
	CloseShutters(16, 320, 512);
#endif
	motel_camera_option = 0;
	SetMotelCameraIndex(5);
	motel_camera_option = 0;
	motel_textitems[0].text = gLanguageStrings[GTXT_SaveGame];
	GetTextureDetails("LEFTARRO", &motel_left_arrow_texture);
	GetTextureDetails("RIGHTARR", &motel_right_arrow_texture);
	motel_result = -1;
	motel_unknown_flag = 0;
	camera_frames = DoMotelCamera(0);
	FadeMotel(1, camera_frames);
	motel_restore_music = 0;
	SetTextColour(255, 255, 255);
	for ( ;; )
	{
		ReadInput();
		if ( ControlMotel() == -1 )
			break;
		StartOfMotelFrame();
		if ( motel_restore_music == 1 )
		{
			gMusicVolume += motel_music_step;
			if ( gMusicVolume >= motel_music_target )
			{
				gMusicVolume = motel_music_target;
				motel_restore_music = 0;
			}
		}
		moving = motel_camera_moving;
		if ( motel_camera_moving == 0 )
		{
			if ( was_moving == 1 )
			{
				FadeInOptionName();
				moving = motel_camera_moving;
			}
			if ( moving == 0 )
				DrawMotelMenu(motel_textitems);
		}
		was_moving = motel_camera_moving;
		if ( motel_camera_moving == 0 )
			DrawMotelArrows();
		while ( (VSync(-1) - motel_last_vsync) < 2 )
			;
		motel_last_vsync = VSync(-1);
		DrawSync(0);
		SwapDrawBuffers();
	}
	gInMotel = 0;
	gMusicVolume = motel_saved_music_volume;
	UnprepareXA();
	return motel_result;
#endif
	return 0;
}

// [0x1C9298] [D]
void FadeInOptionName(void)
{
	char *label;

	switch ( motel_camera_option )
	{
		case 0:
			label = gLanguageStrings[GTXT_SaveGame];
			break;
		case 1:
			label = gLanguageStrings[GTXT_QuitBackToTitleScreen];
			break;
		case 2:
			label = gLanguageStrings[GTXT_TakeADrive];
			break;
		case 3:
			label = gLanguageStrings[GTXT_Options];
			break;
		case 4:
			label = gLanguageStrings[GTXT_GetANewJob];
			break;
		default:
			label = NULL;	/* the original keeps the old text but still fades */
			break;
	}
	if ( label != NULL )
		motel_textitems[0].text = label;
	SetFade(255, 255, 255, 64);
}

// [0x1C9344] [D]
int ControlMotel(void)
{
	int result;
	int leave;
	int direction;

	if ( motel_camera_moving != 0 )
	{
		direction = 0;
		if ( paddp < 0 || (direction = 1, (paddp & 0x2000) != 0) )
			StartMotelCameraMove(direction);
		return 0;
	}
	result = 0;
	if ( (paddp & 0x10) != 0 )
		return result;
	if ( paddp < 0 )
	{
		DoMotelMoveLeft();
		return 0;
	}
	if ( (paddp & 0x2000) != 0 )
	{
		DoMotelMoveRight();
		return 0;
	}
	if ( (paddp & 0x40) != 0 )
	{
		leave = DoMotelSelect() == 0;
		result = -1;
		if ( leave )
			return 0;
	}
	return result;
}

// [0x1C9404] [D] [A]
// NOTE: [A] psx-pc: Save Game is the PC one: the camera moves to the save position and the slots
// of SAVES\\GAMEn.BIN are shown in the room (DoMotelSavegame, flat/savegame.c), then it moves back;
// the PSX faded out to the memory card screens (MCARD.BIN, CallMemoryCard 4) and loaded the motel
// again. The frames end with MotelEndFrame.
int DoMotelSelect(void)
{
	int leave;
	int result;
	int exit_frames;
	int drive_frames;
	int music_step;

	switch ( motel_camera_option )
	{
		case 0:
			SetFade(0, 0, 0, 64);
			DoMotelCamera(5);
			DoMotelSavegame();
			SetTextColour(0, 0, 0);
			SetFade(0, 0, 0, 64);
			DoMotelCamera(0);
			return 0;
		case 1:
			leave = DoMotelExit() != 1;
			result = 0;
			if ( !leave )
			{
				DoMotelCamera(6);
				exit_frames = DoMotelCamera(6);
				FadeMotel(0, exit_frames);
				while ( motel_camera_moving != 0 )
				{
					StartOfMotelFrame();
					FadeTextToFadeColour();
					DrawMotelMenu(motel_textitems);
					MotelEndFrame();
				}
				motel_result = -1;
				return 1;
			}
			return result;
		case 2:
			drive_frames = DoMotelCamera(7);
			FadeMotel(0, drive_frames);
			while ( motel_camera_moving != 0 )
			{
				StartOfMotelFrame();
				FadeTextToFadeColour();
				DrawMotelMenu(motel_textitems);
				MotelEndFrame();
			}
			motel_result = -2;
			return -1;
		case 3:
			DoMotelOptions();
			return 0;
		case 4:
			motel_music_target = gMusicVolume;
			leave = DoMotelAnswerphone() == 1;
			result = -1;
			if ( leave )
				return result;
			music_step = 10000 / DoMotelCamera(4);
			motel_restore_music = 1;
			motel_music_step = music_step;
			return 0;
		default:
			return 0;
	}
#if 0 // the PSX code
	int leave;
	int result;
	int exit_frames;
	int drive_frames;
	int music_step;
	int saved_level;
	int save_frames;
	int return_frames;

	switch ( motel_camera_option )
	{
		case 0:
			saved_level = GameLevel;
			save_frames = DoMotelCamera(5);
			FadeMotel(0, save_frames);
			SetDispMask(0);
			SpoolSYNC();
			SwapDrawBuffers();
			SwapDrawBuffers();
			DrawSync(0);
			LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
			SetupMemCardScreen(1);
			CallMemoryCard(4, &gSaveData, 0x1E00);
			SetDispMask(0);
			GameLevel = 4;
			current = MPBuff;
			last = &MPBuff[1];
			InitMap();
			SpoolSYNC();
			GameLevel = saved_level;
			InitMissionLadder();
			motel_camera_option = 0;
			SetMotelCameraIndex(5);
			return_frames = DoMotelCamera(0);
			FadeMotel(1, return_frames);
			PrepareXA();
			return 0;
		case 1:
			leave = DoMotelExit() != 1;
			result = 0;
			if ( !leave )
			{
				DoMotelCamera(6);
				exit_frames = DoMotelCamera(6);
				FadeMotel(0, exit_frames);
				while ( motel_camera_moving != 0 )
				{
					StartOfMotelFrame();
					FadeTextToFadeColour();
					DrawMotelMenu(motel_textitems);
					DrawSync(0);
					SwapDrawBuffers();
				}
				motel_result = -1;
				return 1;
			}
			return result;
		case 2:
			drive_frames = DoMotelCamera(7);
			FadeMotel(0, drive_frames);
			while ( motel_camera_moving != 0 )
			{
				StartOfMotelFrame();
				FadeTextToFadeColour();
				DrawMotelMenu(motel_textitems);
				DrawSync(0);
				SwapDrawBuffers();
			}
			motel_result = -2;
			return -1;
		case 3:
			DoMotelOptions();
			return 0;
		case 4:
			motel_music_target = gMusicVolume;
			leave = DoMotelAnswerphone() == 1;
			result = -1;
			if ( leave )
				return result;
			music_step = 10000 / DoMotelCamera(4);
			motel_restore_music = 1;
			motel_music_step = music_step;
			return 0;
		default:
			return 0;
	}
#endif
}

// [0x1C96C8] [D]
void DoMotelMoveRight(void)
{
	SetFade(0, 0, 0, 64);
	if ( ++motel_camera_option >= 5 )
		motel_camera_option = 0;
	DoMotelCamera(motel_camera_option);
}

// [0x1C9724] [D]
void DoMotelMoveLeft(void)
{
	SetFade(0, 0, 0, 64);
	if ( --motel_camera_option < 0 )
		motel_camera_option = 4;
	DoMotelCamera(motel_camera_option);
}

// [0x1C9A18] [D]
int DoMotelCamera(int camera)
{
	int found;
	int i;
	unsigned char *pair;
	int from_camera;
	MOTEL_CAM_PATH *path;
	unsigned char *fallback_pair;
	MOTEL_CAM_PATH *reverse_path;
	MOTEL_CAM_FRAME **frames;
	MOTEL_CAM_PATH *path2;

	found = 0;
	i = 0;
	pair = motel_cam_pairs[0];
	motel_camera_destination = camera;
	while ( 1 )
	{
		from_camera = *pair;
		if ( motel_camera_index == from_camera && camera == pair[1] )
			break;
		if ( motel_camera_index == pair[1] && camera == from_camera )
		{
			reverse_path = motel_cam_paths[i];
			motel_camera_direction = 0;
			motel_camera_frame_count = reverse_path->num_frames;
			motel_cam_frame = &motel_cam_frames[i][motel_camera_frame_count - 1];
			motel_camera_index = pair[1];
			found = 1;
			motel_camera_destination = *pair;
			goto path_ready;
		}
		++i;
		pair += 2;
		if ( i >= 10 )
			goto path_ready;
	}
	motel_camera_direction = 1;
	frames = &motel_cam_frames[i];
	path2 = motel_cam_paths[i];
	motel_cam_frame = *frames;
	motel_camera_frame_count = path2->num_frames;
	motel_camera_index = *pair;
	found = 1;
	motel_camera_destination = pair[1];
path_ready:
	if ( found != 0 )
	{
		motel_camera_moving = 1;
		motel_camera_frame_index = 0;
	}
	else
	{
		path = motel_cam_paths[motel_camera_destination];
		motel_camera_direction = 0;
		motel_camera_frame_count = path->num_frames;
		fallback_pair = motel_cam_pairs[motel_camera_destination];
		motel_cam_frame = &motel_cam_frames[motel_camera_destination][motel_camera_frame_count - 1];
		motel_camera_index = fallback_pair[1];
		motel_camera_destination = *fallback_pair;
	}
	return motel_camera_frame_count;
}

// [0x1CB4A0] [D] [A]
// NOTE: [A] psx-pc: the picture is darkened by DrawMotelFade (the PSX motel models by the intensity);
// no display mask for the first frames of a fade in (the first one is all dark); the frames end with
// MotelEndFrame; scr_z is the motel's (SetGeomScreen of StartOfMotelFrame).
void FadeMotel(int fade_in, int frames)
{
	int saved_music;
	int music_delta;
	int music_step;
	int new_music;
	IMATRIX matrix;

	motel_fade_active = 1;
	motel_fade_step = 255 / frames;
	if ( fade_in != 0 )
		motel_fade_intensity = 255;
	else
		motel_fade_intensity = 0;
	saved_music = gMusicVolume;
	if ( fade_in != 0 )
	{
		gMusicVolume = -10000;
		music_delta = saved_music - 10000;
	}
	else
	{
		music_delta = gMusicVolume - 10000;
	}
	music_step = music_delta / frames;
	motel_last_vsync = VBlankCount();
	while ( motel_fade_active != 0 )
	{
		if ( fade_in != 0 )
			new_music = gMusicVolume - music_step;
		else
			new_music = gMusicVolume + music_step;
		gMusicVolume = new_music;
		Set_Inv_CameraMatrix();
		SetCameraVector();
		FollowCameraPath();
		if ( inv_camera_matrix.m[0][0] * inv_camera_matrix.m[0][0]
		   + inv_camera_matrix.m[0][1] * inv_camera_matrix.m[0][1]
		   + inv_camera_matrix.m[0][2] * inv_camera_matrix.m[0][2] <= 17639999 )
		{
			matrix = inv_camera_matrix;
			MulMatrix0(&motel_base_matrix, &matrix, &inv_camera_matrix);
		}
		InitFrustrumMatrix();
		SetFrustrumMatrix();
		scr_z = motel_geom_screen;
		DrawMap();
		DrawMotelFade();
		++FrameCnt;
		MotelEndFrame();
		if ( fade_in != 0 )
		{
			motel_fade_intensity -= motel_fade_step;
			if ( motel_fade_intensity <= 0 )
			{
				motel_fade_active = 0;
				motel_fade_intensity = 0;
			}
		}
		else
		{
			motel_fade_intensity += motel_fade_step;
			if ( motel_fade_intensity >= 255 )
			{
				motel_fade_intensity = 255;
				motel_fade_active = 0;
			}
		}
	}
	gMusicVolume = saved_music;
#if 0 // the PSX code
	int saved_music;
	int music_delta;
	int music_step;
	int frame;
	int new_music;
	IMATRIX matrix;

	/* NOTE: MSVC division guards for `frames == 0` / INT_MIN / -1 omitted. */
	motel_fade_active = 1;
	motel_fade_step = 255 / frames;
	if ( fade_in != 0 )
		motel_fade_intensity = 255;
	else
		motel_fade_intensity = 0;
	saved_music = gMusicVolume;
	if ( fade_in != 0 )
	{
		gMusicVolume = -10000;
		music_delta = saved_music - 10000;
	}
	else
	{
		music_delta = gMusicVolume - 10000;
	}
	music_step = music_delta / frames;
	frame = 0;
	if ( fade_in != 0 )
		SetDispMask(0);
	while ( motel_fade_active != 0 )
	{
		if ( fade_in != 0 )
			new_music = gMusicVolume - music_step;
		else
			new_music = gMusicVolume + music_step;
		gMusicVolume = new_music;
		if ( frame == 3 )
			SetDispMask(1);
		Set_Inv_CameraMatrix();
		SetCameraVector();
		FollowCameraPath();
		if ( inv_camera_matrix.m[0][0] * inv_camera_matrix.m[0][0]
		   + inv_camera_matrix.m[0][1] * inv_camera_matrix.m[0][1]
		   + inv_camera_matrix.m[0][2] * inv_camera_matrix.m[0][2] <= 17639999 )
		{
			matrix = inv_camera_matrix;
			MulMatrix0(&motel_base_matrix, &matrix, &inv_camera_matrix);
		}
		InitFrustrumMatrix();
		SetFrustrumMatrix();
		DrawMap();
		++FrameCnt;
		DrawSync(0);
		VSync(0);
		SwapDrawBuffers();
		if ( fade_in != 0 )
		{
			motel_fade_intensity -= motel_fade_step;
			if ( motel_fade_intensity <= 0 )
			{
				motel_fade_active = 0;
				motel_fade_intensity = 0;
			}
		}
		else
		{
			motel_fade_intensity += motel_fade_step;
			if ( motel_fade_intensity >= 255 )
			{
				motel_fade_intensity = 255;
				motel_fade_active = 0;
			}
		}
		++frame;
	}
	gMusicVolume = saved_music;
#endif
}

// [0x1CBA94] [D]
void DrawMotelPolyType0(void)
{
}

// [0x1CBA9C] [D]
void DrawMotelPolyType1(void)
{
}

// [0x1CBAA4] [D]
// LIBGPU: setPolyFT3(primptr); addPrim(current->ot + (ot_index >> 1), primptr).
void AddMotelTri(unsigned char *indices)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	POLY_FT3 *primptr;
	int depth;
	unsigned int ot_index;
	DB *db;

	if ( TransformMotelTri(indices) == 0 && !MotelPolyOffscreen(3) )
	{
		primptr = (POLY_FT3 *)current->primptr;
		setPolyFT3(primptr);
		primptr->r0 = 0x80;
		primptr->g0 = 0x80;
		primptr->b0 = 0x80;
		primptr->x0 = motel_sxy[0].vx;
		primptr->y0 = motel_sxy[0].vy;
		primptr->x1 = motel_sxy[1].vx;
		primptr->y1 = motel_sxy[1].vy;
		primptr->x2 = motel_sxy[2].vx;
		primptr->y2 = motel_sxy[2].vy;
		/* NOTE: packed u/clut and u/tpage writes expanded to individual fields. */
		primptr->u0 = motel_verts[indices[0]].u;
		primptr->v0 = motel_verts[indices[0]].v;
		primptr->clut = motel_poly_clut >> 16;	/* the high half of the uv0 word */
		primptr->u1 = motel_verts[indices[1]].u;
		primptr->v1 = motel_verts[indices[1]].v;
		primptr->tpage = motel_poly_tpage >> 16;	/* the high half of the uv1 word */
		primptr->u2 = motel_verts[indices[2]].u;
		primptr->v2 = motel_verts[indices[2]].v;
		if ( motel_model_flags == 2 )
			depth = ((motel_sz[0] + motel_sz[1] + motel_sz[2] + motel_sz[3]) >> 2) + 90;
		else if ( motel_model_flags == 3 )
			depth = ((motel_sz[0] + motel_sz[1] + motel_sz[2] + motel_sz[3]) >> 2) + 40;
		else if ( motel_model_flags == 1 )
			depth = 4221;
		else
			depth = (motel_sz[0] + motel_sz[1] + motel_sz[2] + motel_sz[3]) >> 2;
		if ( depth >= 8 )
		{
			if ( depth >= 4096 )
				depth = 4095;
		}
		else
		{
			depth = 8;
		}
		ot_index = depth;
		db = current;
		addPrim(&db->ot[ot_index], primptr);
		db->primptr += sizeof(POLY_FT3);
	}
#endif
}

// [0x1CBD08] [D]
void DrawMotelPolyFT3(unsigned char *poly)
{
	unsigned char *vertex_indices;
	int i;
	unsigned char *uvs;
	int index;
	MOTEL_VERTEX *vertex;
	int texture_page;

	vertex_indices = poly + 4;
	i = 0;
	uvs = poly + 8;
	do
	{
		index = i;
		vertex = &motel_verts[i];
		vertex->vx = *(short *)&motel_model_vertices[8 * vertex_indices[0]];
		vertex->vy = *(short *)&motel_model_vertices[8 * vertex_indices[0] + 2];
		++i;
		vertex->vz = *(short *)&motel_model_vertices[8 * vertex_indices[0] + 4];
		vertex->u = *uvs;
		vertex->v = uvs[1];
		uvs += 2;
		++vertex_indices;
	}
	while ( i < 3 );
	motel_poly_clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)] << 16;
	texture_page = poly[1];
	motel_num_verts = 3;
	motel_subdivision_depth = 0;
	motel_poly_tpage = texture_pages[texture_page] << 16;
	AddMotelTri(motel_polyidx);
}

// [0x1CBE30] [D]
// GTE: gte_ldv3, gte_rtpt, gte_stsxy3, gte_nclip, gte_stopz, gte_stsz3.
int TransformMotelTri(unsigned char *indices)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int normal;

	gte_ldv3(&motel_verts[indices[0]], &motel_verts[indices[1]], &motel_verts[indices[2]]);
	gte_rtpt();
	gte_stsxy3(&motel_sxy[0], &motel_sxy[1], &motel_sxy[2]);
	if ( motel_subdivision_depth == 0 )
	{
		gte_nclip();
		gte_stopz(&normal);
		if ( normal < 0 )
			return 1;
	}
	gte_stsz3(&motel_sz[0], &motel_sz[1], &motel_sz[2]);
	return 0;
#endif
	return 0;
}

// [0x1CBEFC] [D]
int MotelPolyOffscreen(int count)
{
	int i;
	DVECTOR *screen;
	int vx;
	int outside;
	int far_outside;
	int result;
	int vy;
	int far_outside2;
	unsigned int *depth;

	for ( i = 0; i < 10; ++i )
		motel_clip_counts[i] = 0;
	if ( count > 0 )
	{
		screen = motel_sxy_alias;
		do
		{
			vx = screen->vx;
			outside = vx >= 0;
			far_outside = vx < -254;
			if ( !outside )
			{
				++motel_clip_counts[0];
				far_outside = screen->vx < -254;
			}
			if ( far_outside )
				++motel_clip_counts[1];
			++i;
			++screen;
		}
		while ( i < count );
	}
	result = 1;
	if ( motel_clip_counts[0] != count )
	{
		i = 0;
		if ( count > 0 )
		{
			screen = motel_sxy_alias;
			do
			{
				vy = screen->vy;
				outside = vy >= 0;
				far_outside2 = vy < -254;
				if ( !outside )
				{
					++motel_clip_counts[2];
					far_outside2 = screen->vy < -254;
				}
				if ( far_outside2 )
					++motel_clip_counts[3];
				++i;
				++screen;
			}
			while ( i < count );
		}
		result = 1;
		if ( motel_clip_counts[2] != count )
		{
			i = 0;
			if ( count > 0 )
			{
				screen = motel_sxy_alias;
				do
				{
					if ( screen->vx >= 513 )
						++motel_clip_counts[4];
					if ( screen->vx >= 767 )
						++motel_clip_counts[5];
					++i;
					++screen;
				}
				while ( i < count );
			}
			result = 1;
			if ( motel_clip_counts[4] != count )
			{
				i = 0;
				if ( count > 0 )
				{
					screen = motel_sxy_alias;
					do
					{
						if ( screen->vy >= 257 )
							++motel_clip_counts[6];
						if ( screen->vy >= 511 )
							++motel_clip_counts[7];
						++i;
						++screen;
					}
					while ( i < count );
				}
				result = 1;
				if ( motel_clip_counts[6] != count )
				{
					i = 0;
					if ( count > 0 )
					{
						depth = motel_sz;
						do
						{
							if ( *depth < 0xA )
								++motel_clip_counts[8];
							if ( *depth < 0xC8 )
								++motel_clip_counts[9];
							++i;
							++depth;
						}
						while ( i < count );
					}
					return motel_clip_counts[8] == count;
				}
			}
		}
	}
	return result;
}

// [0x1CC1D0] [D]
// GTE: gte_ldv3/gte_rtpt/gte_stsxy3/gte_nclip/gte_stopz/gte_stsz3/gte_ldv0/gte_rtps/
// gte_stsxy/gte_stsz; LIBGPU: setPolyFT4, addPrim.
void AddMotelQuad(unsigned char *indices)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int backface;
	int i;
	MOTEL_VERTEX *vertex1;
	int index1;
	MOTEL_VERTEX *midpoint;
	unsigned int index2;
	int subquad_index;
	int table_index;
	int vertex_index;
	int source_index;
	unsigned char resolved_index;
	unsigned char *output;
	POLY_FT4 *primptr;
	int depth;
	unsigned int ot_index;
	DB *db;
	int normal;

	gte_ldv3(&motel_verts[indices[0]], &motel_verts[indices[1]], &motel_verts[indices[2]]);
	gte_rtpt();
	gte_stsxy3(&motel_sxy[0], &motel_sxy[1], &motel_sxy[2]);
	if ( motel_subdivision_depth != 0 )
		goto transform_done;
	gte_nclip();
	gte_stopz(&normal);
	if ( normal < 0 )
	{
		backface = 1;
		goto drawing;
	}
transform_done:
	gte_stsz3(&motel_sz[0], &motel_sz[1], &motel_sz[2]);
	backface = 0;
drawing:
	if ( backface == 0 )
	{
		gte_ldv0(&motel_verts[indices[3]]);
		gte_rtps();
		gte_stsxy(&motel_sxy[3]);
		gte_stsz(&motel_sz[3]);
		if ( !MotelPolyOffscreen(4) )
		{
			if ( (motel_clip_counts[1] != 0 || motel_clip_counts[3] != 0
			   || motel_clip_counts[5] != 0 || motel_clip_counts[7] != 0)
			  && motel_subdivision_depth <= 0 )
			{
				for ( i = 0; i < 5; ++i )
				{
					index1 = indices[motel_edgeidx[i]];
					vertex1 = &motel_verts[index1];
					index2 = indices[motel_edgeidx[i + 1]];
					midpoint = &motel_verts[motel_num_verts];
					midpoint->vx = (vertex1->vx + motel_verts[index2].vx) >> 1;
					midpoint->vy = (vertex1->vy + motel_verts[index2].vy) >> 1;
					midpoint->vz = (vertex1->vz + motel_verts[index2].vz) >> 1;
					midpoint->u = (vertex1->u + motel_verts[index2].u) >> 1;
					midpoint->v = (vertex1->v + motel_verts[index2].v) >> 1;
					++motel_num_verts;
				}
				subquad_index = 0;
				table_index = 0;
				++motel_subdivision_depth;
				vertex_index = 0;
				for ( ;; )
				{
					source_index = motel_subquadidx[table_index];
					if ( source_index < 0 )
						resolved_index = source_index + motel_num_verts;
					else
						resolved_index = indices[source_index];
					motel_subquad[vertex_index] = resolved_index;
					++vertex_index;
					++table_index;
					if ( vertex_index >= 4 )
					{
						++subquad_index;
						AddMotelQuad(motel_subquad);
						vertex_index = 0;
						if ( subquad_index >= 4 )
							break;
					}
				}
				motel_num_verts -= 5;
				--motel_subdivision_depth;
				return;
			}
			primptr = (POLY_FT4 *)current->primptr;
			setPolyFT4(primptr);
			primptr->r0 = 0x80;
			primptr->g0 = 0x80;
			primptr->b0 = 0x80;
			primptr->x0 = motel_sxy[0].vx;
			primptr->y0 = motel_sxy[0].vy;
			primptr->x1 = motel_sxy[1].vx;
			primptr->y1 = motel_sxy[1].vy;
			primptr->x2 = motel_sxy[3].vx;
			primptr->y2 = motel_sxy[3].vy;
			primptr->x3 = motel_sxy[2].vx;
			primptr->y3 = motel_sxy[2].vy;
			primptr->u0 = motel_verts[indices[0]].u;
			primptr->v0 = motel_verts[indices[0]].v;
			primptr->clut = motel_poly_clut >> 16;	/* the high half of the uv0 word */
			primptr->u1 = motel_verts[indices[1]].u;
			primptr->v1 = motel_verts[indices[1]].v;
			primptr->tpage = motel_poly_tpage >> 16;	/* the high half of the uv1 word */
			primptr->u2 = motel_verts[indices[3]].u;
			primptr->v2 = motel_verts[indices[3]].v;
			primptr->u3 = motel_verts[indices[2]].u;
			primptr->v3 = motel_verts[indices[2]].v;
			if ( motel_model_flags == 2 )
				depth = ((motel_sz[0] + motel_sz[1] + motel_sz[2] + motel_sz[3]) >> 2) + 90;
			else if ( motel_model_flags == 3 )
				depth = ((motel_sz[0] + motel_sz[1] + motel_sz[2] + motel_sz[3]) >> 2) + 40;
			else if ( motel_model_flags == 1 )
				depth = 4221;
			else
				depth = (motel_sz[0] + motel_sz[1] + motel_sz[2] + motel_sz[3]) >> 2;
			ot_index = depth;
			db = current;
			addPrim(&db->ot[ot_index], primptr);
			db->primptr += sizeof(POLY_FT4);
		}
	}
#endif
}

// [0x1CC76C] [D]
void DrawMotelPolyFT4(unsigned char *poly)
{
	unsigned char *vertex_indices;
	int i;
	unsigned char *uvs;
	int index;
	MOTEL_VERTEX *vertex;
	int texture_page;

	vertex_indices = poly + 4;
	i = 0;
	uvs = poly + 8;
	do
	{
		index = i;
		vertex = &motel_verts[i];
		vertex->vx = *(short *)&motel_model_vertices[8 * vertex_indices[0]];
		vertex->vy = *(short *)&motel_model_vertices[8 * vertex_indices[0] + 2];
		++i;
		vertex->vz = *(short *)&motel_model_vertices[8 * vertex_indices[0] + 4];
		vertex->u = *uvs;
		vertex->v = uvs[1];
		uvs += 2;
		++vertex_indices;
	}
	while ( i < 4 );
	motel_poly_clut = texture_cluts[poly[1]][*(unsigned short *)(poly + 2)] << 16;
	texture_page = poly[1];
	motel_num_verts = 4;
	motel_subdivision_depth = 0;
	motel_poly_tpage = texture_pages[texture_page] << 16;
	AddMotelQuad(motel_polyidx);
}

// [0x1CC894] [D]
// NOTE: `motel_subquad` lives in the scratchpad at 0x1F800020; the model plot
// tables are copied there on each call, as in the original.
// LIBGPU: setPolyG4, setPolyGT4, setSemiTrans, addPrim.
void DrawMotelModel(CELL_OBJECT **list, int count)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int last_yang;
	int i;
	CELL_OBJECT *object;
	int yang;
	MATRIX2 *matrix;
	MODEL *model;
	unsigned char *poly_block;
	int flags;
	int poly_index;
	int poly_size;
	POLY_G4 *primptr;
	DB *db1;
	POLY_GT4 *draw_mode;
	DB *db2;
	IVECTOR position;

	last_yang = -1;
	/* the tables are copied word by word into the scratchpad */
	for ( i = 0; i < 4; ++i )
		motel_polyidx[i] = motel_polyidx_init[i];
	for ( i = 0; i < 4; ++i )
		scratchpad.motel.polyfunc[i] = motel_polyfuncs[i];
	for ( i = 0; i < 12; ++i )
		motel_edgeidx[i] = motel_edgeidx_init[i];
	for ( i = 0; i < 28; ++i )
		motel_subquadidx[i] = motel_subquadidx_init[i];
	for ( i = 0; i < count; ++i )
	{
		object = *list++;
		yang = object->yang;
		if ( last_yang != yang )
		{
			last_yang = yang;
			matrix = &CompoundMatrix[yang];
			// NOTE: the original ctc2 0..4 sequence is the PsyQ SetRotMatrix macro;
			// MATRIX2 and IMATRIX share the same 3x3 rotation words.
			ISetRotMatrix((IMATRIX *)matrix);
		}
		position.vx = object->pos.vx - camera_position.vx;
		position.vy = object->pos.vy - camera_position.vy;
		position.vz = object->pos.vz - camera_position.vz;
		Apply_Inv_CameraMatrix(&position);
		gte_ldtr(position.vx, position.vy, position.vz);
		model = modelpointers[object->type];
		poly_block = (unsigned char *)model->poly_block;
		flags = model->flags2 & MODEL_FLAG_BARRIER;
		motel_model_vertices = (unsigned char *)model->vertices;
		motel_model_flags = flags != 0;
		if ( (model->flags2 & MODEL_FLAG_INDOORS) != 0 )
			motel_model_flags |= 2;
		poly_index = 0;
		if ( model->num_polys != 0 )
		{
			do
			{
				++poly_index;
				poly_size = *poly_block & 0x1F;
				scratchpad.motel.polyfunc[*poly_block & 3](poly_block);
				poly_block += PolySizes[poly_size];
			}
			while ( poly_index < model->num_polys );
		}
	}
	if ( motel_fade_active != 0 )
	{
		/* a full-screen semi-transparent G4 in motel_fade_intensity, and before it (ot[2]) an
		   off-screen GT4 that only selects semi-transparency mode 2 (subtractive) */
		primptr = (POLY_G4 *)current->primptr;
		setPolyG4(primptr);
		db1 = current;
		primptr->x0 = 0;
		primptr->y0 = 0;
		primptr->x1 = 512;
		primptr->y1 = 0;
		primptr->x2 = 0;
		primptr->y2 = 256;
		primptr->x3 = 512;
		primptr->y3 = 256;
		draw_mode = (POLY_GT4 *)(primptr + 1);
		db1->primptr += sizeof(POLY_G4) + sizeof(POLY_GT4);
		setPolyGT4(draw_mode);
		setSemiTrans(draw_mode, 1);
		draw_mode->x0 = -1;
		draw_mode->y0 = -1;
		draw_mode->x1 = 0;
		draw_mode->y1 = -1;
		draw_mode->x2 = -1;
		draw_mode->y2 = 0;
		draw_mode->x3 = 0;
		draw_mode->y3 = 0;
		draw_mode->tpage = GetTPage(0, 2, 0, 0);
		primptr->r0 = primptr->g0 = primptr->b0 = motel_fade_intensity;
		primptr->r1 = primptr->g1 = primptr->b1 = motel_fade_intensity;
		primptr->r2 = primptr->g2 = primptr->b2 = motel_fade_intensity;
		primptr->r3 = primptr->g3 = primptr->b3 = motel_fade_intensity;
		setSemiTrans(primptr, 1);
		db2 = current;
		addPrimOT(db2->ot, 1, primptr);
		addPrimOT(db2->ot, 2, draw_mode);
	}
#endif
}
