#include "driver.h"
/* Driver 1 PSX - motel ("flat") main loop, model drawing and camera selection.
   IDA folder: FLAT/FLAT.C, addresses 0x1C9048-0x1CCD58.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"
#include "../hosttime.h"
#include "../game/interp.h"	/* [A] psx-pc: the in-between frames */

#ifdef OPENDRIVER_INTERPOLATE
extern void MotelInterpShown(int drawn);	/* flat/frontend.c */
#endif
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
/* the plot tables of DrawMotelModel live in the scratchpad (MOTEL_PLOT) */
/* NOTE: the table is copied into the scratchpad on every DrawMotelModel call. */

/* Second data block, 0x1D30F0..0x1D329C. */
TEXTURE_DETAILS motel_left_arrow_texture;	/* used by flat/frontend.c */
TEXTURE_DETAILS motel_right_arrow_texture;
int motel_music_target = 0;
int motel_music_step = 0;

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
// NOTE: [A] psx-pc: with OPENDRIVER_INTERPOLATE an in-between frame first (game/interp.c InterpMotelFrame).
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
		FollowCameraPath();
		if ( inv_camera_matrix.m[0][0] * inv_camera_matrix.m[0][0]
		   + inv_camera_matrix.m[0][1] * inv_camera_matrix.m[0][1]
		   + inv_camera_matrix.m[0][2] * inv_camera_matrix.m[0][2] <= 17639999 )
		{
			matrix = inv_camera_matrix;
			MulMatrix0(&motel_base_matrix, &matrix, &inv_camera_matrix);
		}
#ifdef OPENDRIVER_INTERPOLATE
		scr_z = motel_geom_screen;	/* [A] psx-pc: the in-between frame's projection too */
		MotelInterpShown(InterpMotelFrame());
#endif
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
}
