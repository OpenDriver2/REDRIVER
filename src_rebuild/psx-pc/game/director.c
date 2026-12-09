#include "driver.h"
/* Driver 1 PSX - the replay director: recorded camera changes, the Film Director menu, the
   camera bar and the auto director. IDA folder: GAME\DIRECTOR.C, addresses 0x58A84-0x5C6A8.
   Laid out like the REDRIVER2 director.c. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
#include "game/draw2d.h"	/* [A] psx-pc: the 2D through Glide */
#include "../saves.h"		/* [A] psx-pc: the saves of the PC */

/* The camera bar: frames scroll past the current frame at x CAMERA_BAR_CENTRE.
   [A] psx-pc: on the 640 x 480 of the PC HUD (D2_SetHud), in the place of the PC bar (game6.4g
   DrawCameraBar), a frame a pixel as on both; the PSX has it at y 15..20 of 240, x 49..463, centre 256 */

#define CAMERA_BAR_CENTRE		320
#define CAMERA_BAR_LEFT			17		/* marks are drawn at x 17..623 */
#define CAMERA_BAR_WIDTH		607
#define CAMERA_BAR_MIN_X		16		/* the camera boxes are clipped to 16..624 */
#define CAMERA_BAR_MAX_X		624
#define CAMERA_BAR_TOP			432
#define CAMERA_BAR_BOTTOM		464
#define CAMERA_BAR_TICK_TOP		456
#define CAMERA_BAR_OVERHANG		6		/* the mark of the current frame above and below the bar */
#define CAMERA_BAR_TICK			32		/* a tick every 32 frames */
#define CAMERA_BAR_NO_END		200000	/* the end of the last camera */

/* ControlReplay menu moves. */
#define MOVE_RIGHT				1
#define MOVE_LEFT				2
#define MOVE_UP					3
#define MOVE_DOWN				4
#define MOVE_SELECT				5

/* ControlReplay EditMode. */
#define EDIT_CAMERA_START		1		/* move the frame the camera starts */
#define EDIT_CHASE_CAMERA		2		/* chase camera distance, angle and height */
#define EDIT_MOVE_TRIPOD		3		/* move the tripod camera */
#define EDIT_ROTATE_TRIPOD		4		/* turn the tripod camera */

#define EDIT_SPEED_FAST			8		/* R1 held */
#define EDIT_STEP				16
#define EDIT_ANGLE_STEP			4
#define CHASE_DISTANCE_MIN		1000
#define CHASE_DISTANCE_MAX		4000
#define CHASE_HEIGHT_MAX		(-1200)
#define CHASE_HEIGHT_MIN		(-80)
#define INDOOR_CAMERA_HEIGHT	450		/* level 2 and indoor roads keep the camera below this */
#define TRIPOD_MIN_CAR_DIST		500		/* a locked tripod does not move closer to the car */
#define TRIPOD_MAX_CAR_DIST		19000
#define TRIPOD_HEIGHT_MIN		250
#define TRIPOD_HEIGHT_MAX		1500
#define TRIPOD_PITCH_DOWN		300		/* camera_angle.vx limits */
#define TRIPOD_PITCH_UP			3900

/* The Film Director menu: menuactive and CursorX in menu1 (see the menu tables). */
#define MENU_NONE				0
#define MENU_MAIN				1
#define MENU_CAMERA				2
#define MENU_IN_CAR				3
#define MENU_CHASE				4
#define MENU_TRIPOD				5
#define EDIT_MENU_OFFSET		53		/* the Change Camera menu x offset: a column ([A] psx-pc: 40 on the PSX) */

#define CURSOR_PLAY				0
#define CURSOR_AUTO_DIRECTOR	1
#define CURSOR_FAST_FORWARD		2
#define CURSOR_FRAME_ADVANCE	3
#define CURSOR_REWIND			4
#define CURSOR_ADD_CAMERA		5
#define CURSOR_EDIT_CAMERA		6
#define CURSOR_SAVE				7
#define CURSOR_EXIT				8
#define FRAME_ADVANCE_DELAY		10

/* PlayMode */
#define PLAY_NORMAL				0
#define PLAY_FAST_FORWARD		1
#define PLAY_FRAME_ADVANCE		2
#define PLAY_FRAME_STEP			3

/* The auto director: a new camera halfway between the player waypoints. */
#define AUTO_CAMERA_FRAME		15		/* way_distance / 2 + 15 */
#define AUTO_CAMERA_DISTANCE	1000
#define AUTO_CAMERA_HEIGHT		100
#define AUTO_TRIPOD_HEIGHT		70
#define AUTO_LEVEL2_HEIGHT		(-200)
#define WAYPOINT_USED			0x7FFF
#define CAMERA_CAR_RANGE		8000
#define CAMERA_VALID_DISTANCE	22000
#define DEFAULT_CAMERA_HEIGHT	(-300)
#define MAPINFO_NO_TRIPOD		0x3C000000	/* road map bits where a tripod is not placed */

// [A] cameraview values (camera.c)
#define CAMERA_VIEW_CHASE		0
#define CAMERA_VIEW_TRIPOD		1
#define CAMERA_VIEW_IN_CAR		2
#define CAMERA_VIEW_ZOOM		5

/* [A] psx-pc: the icons on the 640 x 480 of the PC HUD, the squares of the PC menu (game6.4g Director.c
   ICON_POS, ICON_SIZE): 45 x 45 each, 53 apart; the text under an icon or beside it (DTF_TEXT_RIGHT) */
#define ICON_SIZE				45
#define ICON_POS(n)				(53 * (n) + 16)
#define ICON_AT(column, row)	ICON_POS(column), ICON_POS(row)
#define TEXT_UNDER(column, row)	ICON_POS(column), ICON_POS(row) + 49
#define TEXT_BESIDE(column, row)	ICON_POS(column) + 49, ICON_POS(row) + ICON_SIZE - 22	/* 22: the PC font */

/* The replay director icons: x, y, texture, text, text x, y.
   NOTE: [A] psx-pc: the places of the PC menu; the columns and rows are the PSX ones (40 x 28 apart
   from 40, 10). The PSX positions are below. */
REPLAY_ICON replay_icons[23] =
{
	{ ICON_AT(0, 0), &pause, GTXT_Pause, TEXT_UNDER(0, 0) },
	{ ICON_AT(0, 0), &playpause, GTXT_Play, TEXT_UNDER(0, 0) },
	{ ICON_AT(2, 0), &playcam, GTXT_FastForward, TEXT_UNDER(2, 0) },
	{ ICON_AT(3, 0), &frameadv, GTXT_FrameAdvance, TEXT_UNDER(3, 0) },
	{ ICON_AT(5, 0), &addcam, GTXT_AddCamera, TEXT_UNDER(5, 0) },
	{ ICON_AT(6, 0), &editcam, GTXT_ChangeCamera, TEXT_UNDER(6, 0) },
	{ ICON_AT(5, 5), &delcam, GTXT_DeleteCamera, TEXT_BESIDE(5, 5) },
	{ ICON_AT(7, 0), &save2card, GTXT_SaveReplay, TEXT_UNDER(7, 0) },
	{ ICON_AT(1, 0), &autocam, GTXT_AutoDirector, TEXT_UNDER(1, 0) },
	{ ICON_AT(8, 0), &ok, GTXT_ExitDirector, TEXT_UNDER(8, 0) },
	{ ICON_AT(5, 1), &incar, GTXT_InCar, TEXT_BESIDE(5, 1) },
	{ ICON_AT(5, 2), &chasecar, GTXT_ChaseCamera, TEXT_BESIDE(5, 2) },
	{ ICON_AT(5, 3), &fixedcam, GTXT_TripodCamera, TEXT_BESIDE(5, 3) },
	{ ICON_AT(5, 4), &ok, GTXT_OKToAddCamera, TEXT_BESIDE(5, 4) },
	{ ICON_AT(6, 1), &choosecar, GTXT_YouOrPursuer, TEXT_UNDER(6, 1) },
	{ ICON_AT(6, 3), &movecampos, GTXT_MoveCamera, TEXT_UNDER(6, 3) },
	{ ICON_AT(7, 3), &lookcar, GTXT_LockToCar, TEXT_UNDER(7, 3) },
	{ ICON_AT(8, 3), &movecam, GTXT_Rotate, TEXT_UNDER(8, 3) },
	{ ICON_AT(9, 3), &lenschan, GTXT_Zoom, TEXT_UNDER(9, 3) },
	{ ICON_AT(6, 2), &movecampos, GTXT_MoveCamera, TEXT_UNDER(6, 2) },
	{ ICON_AT(4, 0), &restart, GTXT_RewindToTheBeginning, TEXT_UNDER(4, 0) },
	{ ICON_AT(5, 4), &clock, GTXT_MoveCameraStart, TEXT_BESIDE(5, 4) },
	{ ICON_AT(5, 6), &ok, GTXT_Accept, TEXT_BESIDE(5, 6) },
};										/* 0x8B528 */
#if 0 // the PSX data
REPLAY_ICON replay_icons[23] =
{
	{ 40, 10, &pause, "Pause", 40, 55 },
	{ 40, 10, &playpause, "Play", 40, 55 },
	{ 120, 10, &playcam, "Fast Forward", 120, 55 },
	{ 160, 10, &frameadv, "Frame Advance", 160, 55 },
	{ 240, 10, &addcam, "Add Camera", 240, 55 },
	{ 280, 10, &editcam, "Change Camera", 280, 55 },
	{ 240, 150, &delcam, "Delete Camera", 280, 170 },
	{ 320, 10, &save2card, "Save Replay", 320, 55 },
	{ 80, 10, &autocam, "Auto Director", 80, 55 },
	{ 360, 10, &ok, "Exit Director", 360, 55 },
	{ 240, 38, &incar, "In Car", 280, 58 },
	{ 240, 66, &chasecar, "Chase Camera", 280, 86 },
	{ 240, 94, &fixedcam, "Tripod Camera", 280, 114 },
	{ 240, 122, &ok, "OK to Add Camera", 280, 142 },
	{ 280, 38, &choosecar, "You or pursuer", 280, 83 },
	{ 280, 94, &movecampos, "Move Camera", 280, 139 },
	{ 320, 94, &lookcar, "Lock to Car", 320, 139 },
	{ 360, 94, &movecam, "Rotate", 360, 139 },
	{ 400, 94, &lenschan, "Zoom", 400, 139 },
	{ 280, 66, &movecampos, "Move Camera", 280, 111 },
	{ 200, 10, &restart, "Rewind to the beginning", 200, 55 },
	{ 240, 122, &clock, "Move Camera Start", 280, 142 },
	{ 240, 178, &ok, "Accept", 280, 198 },
};										/* 0x8B528 */
#endif

/* The icon rows, replay_icons indices ended by 255. */
unsigned char menu0[4] = { 0, 255 };								/* 0x8B698: paused */
unsigned char menu1[12] = { 1, 8, 2, 3, 20, 4, 5, 7, 9, 255 };		/* 0x8B69C: CursorX 0..8 */
unsigned char menu2[8] = { 10, 11, 12, 13, 255 };					/* 0x8B6A8: add camera */
unsigned char menu3[4] = { 14, 255 };								/* 0x8B6B0: in car */
unsigned char menu4[4] = { 19, 255 };								/* 0x8B6B4: chase */
unsigned char menu5[8] = { 15, 16, 17, 18, 255 };					/* 0x8B6B8: tripod */
unsigned char menu6[8] = { 10, 11, 12, 21, 6, 22, 255 };			/* 0x8B6C0: change camera */

int *savemapinfo;						/* 0x967A0 */
int gCameraMaxDistance = 1600;			/* 0x96A64 */
int SetFastForward;						/* 0x96DA4 */
int EditMode;							/* 0x96DA8 */
PLAYBACKCAMERA *NextChange;				/* 0x96DAC */
PLAYBACKCAMERA *ThisChange;				/* 0x96DB0 */
PLAYBACKCAMERA *LastChange;				/* 0x96DB4 */
static int director_unused_96DB8;		/* 0x96DB8: never read */
static int director_unused_96DBC;		/* 0x96DBC: never read */
int editing_existing_camera;			/* 0x96DC0 */
int FastForward;						/* 0x96DC4 */
int time_taken;							/* 0x9760C */
// NOTE: guess; the unread words at 0x97610 and 0x97674 lie between this file's variables
// and those of replays.c, kept here.
static int director_unused_97610;		/* 0x97610: never read */
int PlayMode;							/* 0x97618 */
int CursorX;							/* 0x97624 */
int CursorY;							/* 0x97628 */
int cammapht2;							/* 0x97630 */
int frame_advance_count;				/* 0x9764C */
int MenuOffset;							/* 0x97650 */
static int director_unused_97674;		/* 0x97674: never read */
int ReplayContinue;						/* 0x97678 */
int mapstuff;							/* 0x9767C */
char GreyIcons[MAX_REPLAY_ICONS];		/* 0xBEEBC */

// [A]
// The camera of the next change after frameCount, or keeps NextChange and marks it the last.
static void FindChangeAfter(int frameCount, int limit)
{
	PLAYBACKCAMERA *old;
	int found;
	int i;

	old = NextChange;
	found = 0;
	NextChange = PlaybackCamera;
	for (i = 0; i < MAX_REPLAY_CAMERAS; i++)
	{
		if (PlaybackCamera[i].FrameCnt >= frameCount && PlaybackCamera[i].FrameCnt < limit)
		{
			limit = PlaybackCamera[i].FrameCnt;
			NextChange = &PlaybackCamera[i];
			found = 1;
		}
	}
	if (found == 0)
	{
		NextChange = old;
		old->next = CAMERA_LAST;
	}
}

// [A]
// The flashing red of the director messages, 0..128 over 32 frames.
static int StrobeColour(int count)
{
	int strobe;

	strobe = count & 0x1F;
	if (strobe >= 16)
		strobe = 32 - strobe;
	return strobe << 3;
}

// [A]
// The random chase camera of the auto director.
static void RandomChaseCamera(void)
{
	gCameraAngle = rand() & 0xFFF;
	CameraPos.vy = -((rand() & 0xFF) + AUTO_CAMERA_HEIGHT);
	gCameraDistance = (rand() & 0x7E7) + AUTO_CAMERA_DISTANCE;
	gCameraMaxDistance = gCameraDistance;
}



// [0x58A84] [D]
void setCamera(PLAYBACKCAMERA *Change)
{
	cameraview = Change->cameraview & 7;
	camera_position.vx = Change->position.vx;
	camera_position.vy = Change->position.vy;
	camera_position.vz = Change->position.vz;
	camera_angle.vx = Change->angle.vx;
	camera_angle.vy = Change->angle.vy;
	camera_angle.vz = Change->angle.vz;
	CameraCar = Change->angle.pad;
	gCameraDistance = Change->gCameraDistance;
	gCameraAngle = Change->gCameraAngle;
	gCameraMaxDistance = Change->gCameraMaxDistance;
	tracking_car = (Change->cameraview & 8) != 0;
	CameraPos.vy = Change->CameraPosvy;
}

// [0x58D70] [D]
int FindNextChange(int frameCount)
{
	FindChangeAfter(frameCount, CAMERA_FREE);
	// NOTE: the original returns the 254 it stores; callers ignore it.
	return CAMERA_LAST;
}

// [0x58DE0] [D]
// Plays the recorded camera changes; the auto director and an invalid camera record a change.
int CheckCameraChange(int frameCount)
{
	if (frameCount != -1)
	{
		DoAutoDirect();
		if (gStopPadReads == 0 && InvalidCamera(CameraCar) != 0)
		{
			RecordCamera(frameCount);
			return 0;
		}
	}
	if (NextChange->FrameCnt != frameCount)
	{
		if (NextChange->next == CAMERA_LAST || frameCount < NextChange->FrameCnt)
			return 0;
	}
	setCamera(NextChange);
	if (InvalidCamera(CameraCar) == 0)
	{
		LastChange = NextChange;
		FindChangeAfter(frameCount + 1, CAMERA_FREE + 1);
	}
	CameraChanged = 1;
	if (PlayMode == PLAY_FAST_FORWARD)
	{
		SetFastForward = 0;
		FastForward = 0;
		pauseflag = 1;
	}
	return 1;
}

// [A]
// A black LINE_F2 of the camera bar.
// NOTE: [A] psx-pc: the LINE_F2 is a D2_AddLineF at OT index 0 (Glide, game/draw2d.c), y0 and y1 its
// ends on the HUD space.
static void CameraBarLine(int x, int y0, int y1)
{
	D2_VERT v[2];
	float xy[4];

	memset(v, 0, sizeof(v));
	/* the line goes half its width of 2 past its ends */
	xy[0] = xy[2] = (float)x;
	xy[1] = y0 + 1.0f;
	xy[3] = y1 - 1.0f;
	D2_AddLineF(0, 0, &v[0], &v[1], xy);
#if 0 // the PSX code
	LINE_F2 *bar;

	bar = (LINE_F2 *)current->primptr;
	setLineF2(bar);
	setRGB0(bar, 0, 0, 0);
	setXY2(bar, x, y0, x, y1);
	addPrim(current->ot, bar);
	current->primptr += sizeof(LINE_F2);
#endif
}

// [0x58FCC] [D] [A]
// NOTE: [A] psx-pc: the POLY_G4s are D2_AddPoly at OT index 0 (Glide, game/draw2d.c), the lines
// CameraBarLine; in the place and the size of the PC bar (CAMERA_BAR_*), with the PSX marks and colours.
// The camera bar: a coloured box for each camera change, the frame ticks and the start and
// end marks, scrolling past the current frame.
unsigned int CameraBar(int cameraCnt)
{
	PLAYBACKCAMERA *cam;
	D2_VERT v[4];
	int c;
	int red, green, blue;
	int first, last;
	int min_x, max_x, bar_x;
	int frame;
	int idx;
	int x;

	red = 0;
	green = 0;
	blue = 0;
	first = 1;
	last = 1;
	idx = 0;

	CameraBarLine(CAMERA_BAR_CENTRE, CAMERA_BAR_TOP - CAMERA_BAR_OVERHANG, CAMERA_BAR_BOTTOM + CAMERA_BAR_OVERHANG);
	if (PlaybackCamera->FrameCnt == CAMERA_FREE)
	{
		D2_End();
		return CAMERA_FREE;
	}

	do
	{
		cam = &PlaybackCamera[idx];
		if (cam->next < MAX_REPLAY_CAMERAS)
			frame = PlaybackCamera[cam->next].FrameCnt;
		else
			frame = CAMERA_BAR_NO_END;
		if (*ReplayParameterPtr + 1 < frame)
		{
			last = 2;
			frame = *ReplayParameterPtr + 1;
		}

		min_x = cam->FrameCnt + CAMERA_BAR_CENTRE - cameraCnt;
		bar_x = cam->FrameCnt + CAMERA_BAR_CENTRE - (cam->FrameCnt & (CAMERA_BAR_TICK - 1)) - cameraCnt;
		max_x = frame + CAMERA_BAR_CENTRE - cameraCnt;

		if (first && min_x >= CAMERA_BAR_LEFT && min_x < CAMERA_BAR_MAX_X)
			CameraBarLine(min_x, CAMERA_BAR_TOP, CAMERA_BAR_BOTTOM);

		for (x = 0; x < last; x++)
		{
			if ((unsigned)(max_x - CAMERA_BAR_LEFT) < CAMERA_BAR_WIDTH)
				CameraBarLine(max_x + x * 2, CAMERA_BAR_TOP, CAMERA_BAR_BOTTOM);
		}

		for (; bar_x < max_x; bar_x += CAMERA_BAR_TICK)
		{
			if ((unsigned)(bar_x - CAMERA_BAR_LEFT) < CAMERA_BAR_WIDTH)
				CameraBarLine(bar_x, CAMERA_BAR_TICK_TOP, CAMERA_BAR_BOTTOM);
		}

		switch (cam->cameraview & 7)
		{
			case CAMERA_VIEW_TRIPOD:
				red = 0;
				green = 255;
				blue = 0;
				break;
			case CAMERA_VIEW_CHASE:
				red = 255;
				green = 0;
				blue = 0;
				break;
			case CAMERA_VIEW_IN_CAR:
				red = 70;
				green = (cam->angle.pad != 0) ? 255 : 70;
				blue = 255;
				break;
			case CAMERA_VIEW_ZOOM:
				red = 255;
				green = 255;
				blue = 0;
				break;
		}

		for (c = 0; c < 4; c++)
		{
			int shift = c == 0 ? 0 : (c == 1 ? 1 : 2);

			v[c].u = 0;
			v[c].v = 0;
			v[c].r = (unsigned char)(red >> shift);
			v[c].g = (unsigned char)(green >> shift);
			v[c].b = (unsigned char)(blue >> shift);
			v[c].pad = 0;
		}

		idx = cam->next;

		if (min_x > CAMERA_BAR_MAX_X)
		{
			D2_End();
			return max_x <= CAMERA_BAR_MAX_X;
		}
		if (max_x > CAMERA_BAR_MAX_X)
			max_x = CAMERA_BAR_MAX_X;
		if (max_x >= CAMERA_BAR_MIN_X)
		{
			if (min_x < CAMERA_BAR_MIN_X)
				min_x = CAMERA_BAR_MIN_X;
			v[0].x = (short)min_x; v[0].y = CAMERA_BAR_TOP;
			v[1].x = (short)max_x; v[1].y = CAMERA_BAR_TOP;
			v[2].x = (short)min_x; v[2].y = CAMERA_BAR_BOTTOM;
			v[3].x = (short)max_x; v[3].y = CAMERA_BAR_BOTTOM;
			D2_AddPoly(0, 4, D2_GOURAUD, 0, 0, v);
			first = 0;
		}
	}
	while (idx < MAX_REPLAY_CAMERAS && PlaybackCamera[idx].FrameCnt != CAMERA_FREE);

	D2_End();

	// NOTE: the original returns its last compare; no caller uses it.
	return idx < MAX_REPLAY_CAMERAS;
#if 0 // the PSX code
	PLAYBACKCAMERA *cam;
	POLY_G4 *camera;
	int red, green, blue;
	int first, last;
	int min_x, max_x, bar_x;
	int frame;
	int idx;
	int x;

	red = 0;
	green = 0;
	blue = 0;
	first = 1;
	last = 1;
	idx = 0;

	CameraBarLine(CAMERA_BAR_CENTRE, 12, 22);
	if (PlaybackCamera->FrameCnt == CAMERA_FREE)
		return CAMERA_FREE;

	do
	{
		cam = &PlaybackCamera[idx];
		if (cam->next < MAX_REPLAY_CAMERAS)
			frame = PlaybackCamera[cam->next].FrameCnt;
		else
			frame = CAMERA_BAR_NO_END;
		if (*ReplayParameterPtr + 1 < frame)
		{
			last = 2;
			frame = *ReplayParameterPtr + 1;
		}

		min_x = cam->FrameCnt + CAMERA_BAR_CENTRE - cameraCnt;
		bar_x = cam->FrameCnt + CAMERA_BAR_CENTRE - (cam->FrameCnt & (CAMERA_BAR_TICK - 1)) - cameraCnt;
		max_x = frame + CAMERA_BAR_CENTRE - cameraCnt;

		if (first && min_x >= CAMERA_BAR_LEFT && min_x < CAMERA_BAR_MAX_X)
			CameraBarLine(min_x, 15, 19);

		for (x = 0; x < last; x++)
		{
			if ((unsigned)(max_x - CAMERA_BAR_LEFT) < CAMERA_BAR_WIDTH)
				CameraBarLine(max_x + x, 15, 19);
		}

		for (; bar_x < max_x; bar_x += CAMERA_BAR_TICK)
		{
			if ((unsigned)(bar_x - CAMERA_BAR_LEFT) < CAMERA_BAR_WIDTH)
				CameraBarLine(bar_x, 17, 19);
		}

		switch (cam->cameraview & 7)
		{
			case CAMERA_VIEW_TRIPOD:
				red = 0;
				green = 255;
				blue = 0;
				break;
			case CAMERA_VIEW_CHASE:
				red = 255;
				green = 0;
				blue = 0;
				break;
			case CAMERA_VIEW_IN_CAR:
				red = 70;
				green = (cam->angle.pad != 0) ? 255 : 70;
				blue = 255;
				break;
			case CAMERA_VIEW_ZOOM:
				red = 255;
				green = 255;
				blue = 0;
				break;
		}

		camera = (POLY_G4 *)current->primptr;
		setPolyG4(camera);
		setRGB0(camera, red, green, blue);
		setRGB1(camera, red >> 1, green >> 1, blue >> 1);
		setRGB2(camera, red >> 2, green >> 2, blue >> 2);
		setRGB3(camera, red >> 2, green >> 2, blue >> 2);

		idx = cam->next;

		if (min_x > CAMERA_BAR_MAX_X)
			return max_x <= CAMERA_BAR_MAX_X;
		if (max_x > CAMERA_BAR_MAX_X)
			max_x = CAMERA_BAR_MAX_X;
		if (max_x >= CAMERA_BAR_MIN_X)
		{
			if (min_x < CAMERA_BAR_MIN_X)
				min_x = CAMERA_BAR_MIN_X;
			setXY4(camera, min_x, 15, max_x, 15, min_x, 20, max_x, 20);
			addPrim(current->ot, camera);
			current->primptr += sizeof(POLY_G4);
			first = 0;
		}
	}
	while (idx < MAX_REPLAY_CAMERAS && PlaybackCamera[idx].FrameCnt != CAMERA_FREE);

	// NOTE: the original returns its last compare; no caller uses it.
	return idx < MAX_REPLAY_CAMERAS;
#endif
}

// [0x59658] [D]
PLAYBACKCAMERA *FindFreeCamera(void)
{
	int count;

	for (count = 0; count < MAX_REPLAY_CAMERAS; count++)
	{
		if (PlaybackCamera[count].FrameCnt == CAMERA_FREE)
			return &PlaybackCamera[count];
	}
	return NULL;
}

// [0x59698] [D]
// Frees all cameras and records the current camera at frame 0.
int DeleteAllCameras(void)
{
	int count;

	for (count = 0; count < MAX_REPLAY_CAMERAS; count++)
	{
		PlaybackCamera[count].idx = count;
		PlaybackCamera[count].FrameCnt = CAMERA_FREE;
		PlaybackCamera[count].next = CAMERA_UNLINKED;
		PlaybackCamera[count].prev = CAMERA_NO_PREV;
	}
	LastChange = NULL;
	RecordCamera(0);
	CheckCameraChange(-1);
	LastChange->next = CAMERA_UNLINKED;
	LastChange->prev = CAMERA_NO_PREV;
	return 255;
}

// [0x5972C] [D] [A]
// NOTE: [A] psx-pc: each SPRT is a D2_AddSpriteF, the off-screen POLY_FT3 a D2_AddDrawMode, at OT index 0
// (Glide, game/draw2d.c); the icons are ICON_SIZE squares on the HUD space, as the PC draws them.
// Draws an icon row; greys the icons that cannot be used now.
void ShowIcons(unsigned char *menu, int selected, int x_offset)
{
	static int FlashCnt = 0;			/* 0x97604, IDB FlashCnt$42 */
	REPLAY_ICON *icon;
	TEXTURE_DETAILS *Icon_texture;
	int flags;
	unsigned int rgb;
	int count;
	int ramp;

	count = 0;
	if (CameraCnt < *ReplayParameterPtr)
	{
		GreyIcons[8] = 0;
		GreyIcons[5] = 0;
		GreyIcons[3] = 0;
		GreyIcons[2] = 0;
		GreyIcons[1] = 0;
		GreyIcons[4] = NoMoreCamerasErrorMessage() != 0;
	}
	else
	{
		if (time_taken == 0)
			time_taken = vblcounter;
		SetFastForward = 0;
		FastForward = 0;
		GreyIcons[8] = 1;
		GreyIcons[5] = 1;
		GreyIcons[4] = 1;
		GreyIcons[3] = 1;
		GreyIcons[2] = 1;
		GreyIcons[1] = 1;
	}
	GreyIcons[7] = gNoReplaySaveAllowed != 0;
	GreyIcons[18] = tracking_car == 0 || OK_To_Zoom() == 0;
	GreyIcons[21] = FirstCamera() != 0;
	GreyIcons[6] = GreyIcons[21];

	for (; *menu != 255; menu++, count++)
	{
		icon = &replay_icons[*menu];
		Icon_texture = icon->texture;
		if (selected == count)
		{
			SetTextColour(255, 255, 64);
			PrintString(gLanguageStrings[icon->text], icon->tx + x_offset, icon->ty);
		}

		flags = 0;
		if (GreyIcons[*menu] != 0)
		{
			flags = D2_SEMITRANS;
			rgb = D2_RGB(32, 32, 32);
		}
		else if (selected == count)
		{
			ramp = FlashCnt & 0xF;
			if (ramp < 8)
				ramp = 7 - ramp;
			else
				ramp -= 7;
			if (EditMode != 0)
			{
				rgb = D2_RGB(ramp * 28 + 30, ramp * 28 + 30, ramp * 28 + 30);
				FlashCnt++;
			}
			else
			{
				rgb = D2_RGB(255, 255, 255);
				FlashCnt = 0;
			}
		}
		else
		{
			rgb = D2_RGB(100, 100, 100);
		}
		D2_AddSpriteF(0, flags, (float)(icon->x + x_offset), (float)icon->y, (float)ICON_SIZE, (float)ICON_SIZE,
			Icon_texture->coords.u0, Icon_texture->coords.v0,
			Icon_texture->coords.u1 - Icon_texture->coords.u0 + 1,
			Icon_texture->coords.v2 - Icon_texture->coords.v0 + 1,
			Icon_texture->clutid, rgb);

		/* the off-screen POLY_FT3 that sets the icon tpage */
		D2_AddDrawMode(0, Icon_texture->tpageid);
	}

	D2_End();

	if (SetFastForward != 0)
	{
		SetFastForward--;
		if (SetFastForward == 0)
			FastForward = 1;
	}
#if 0 // the PSX code
	static int FlashCnt = 0;			/* 0x97604, IDB FlashCnt$42 */
	REPLAY_ICON *icon;
	TEXTURE_DETAILS *Icon_texture;
	SPRT *sprite;
	POLY_FT3 *null;
	int count;
	int ramp;

	count = 0;
	if (CameraCnt < *ReplayParameterPtr)
	{
		GreyIcons[8] = 0;
		GreyIcons[5] = 0;
		GreyIcons[3] = 0;
		GreyIcons[2] = 0;
		GreyIcons[1] = 0;
		GreyIcons[4] = NoMoreCamerasErrorMessage() != 0;
	}
	else
	{
		if (time_taken == 0)
			time_taken = vblcounter;
		SetFastForward = 0;
		FastForward = 0;
		GreyIcons[8] = 1;
		GreyIcons[5] = 1;
		GreyIcons[4] = 1;
		GreyIcons[3] = 1;
		GreyIcons[2] = 1;
		GreyIcons[1] = 1;
	}
	GreyIcons[7] = gNoReplaySaveAllowed != 0;
	GreyIcons[18] = tracking_car == 0 || OK_To_Zoom() == 0;
	GreyIcons[21] = FirstCamera() != 0;
	GreyIcons[6] = GreyIcons[21];

	for (; *menu != 255; menu++, count++)
	{
		icon = &replay_icons[*menu];
		Icon_texture = icon->texture;
		if (selected == count)
		{
			SetTextColour(255, 255, 64);
			PrintString(gLanguageStrings[icon->text], icon->tx + x_offset + 1, icon->ty);
		}

		sprite = (SPRT *)current->primptr;
		setSprt(sprite);
		if (GreyIcons[*menu] != 0)
		{
			setSemiTrans(sprite, 1);
			setRGB0(sprite, 32, 32, 32);
		}
		else if (selected == count)
		{
			ramp = FlashCnt & 0xF;
			if (ramp < 8)
				ramp = 7 - ramp;
			else
				ramp -= 7;
			if (EditMode != 0)
			{
				setRGB0(sprite, ramp * 28 + 30, ramp * 28 + 30, ramp * 28 + 30);
				FlashCnt++;
			}
			else
			{
				setRGB0(sprite, 255, 255, 255);
				FlashCnt = 0;
			}
		}
		else
		{
			setRGB0(sprite, 100, 100, 100);
		}
		sprite->clut = Icon_texture->clutid;
		sprite->u0 = Icon_texture->coords.u0;
		sprite->v0 = Icon_texture->coords.v0;
		sprite->x0 = icon->x + x_offset + 1;
		sprite->y0 = icon->y + 16;
		sprite->w = Icon_texture->coords.u1 - Icon_texture->coords.u0 + 1;
		sprite->h = Icon_texture->coords.v2 - Icon_texture->coords.v0 + 1;
		addPrim(current->ot, sprite);
		// NOTE: the original steps 40 bytes past the 20 byte SPRT before the tpage poly.
		current->primptr += 2 * sizeof(SPRT);

		null = (POLY_FT3 *)current->primptr;
		setPolyFT3(null);
		setXY3(null, -1, -1, -1, -1, -1, -1);
		null->tpage = Icon_texture->tpageid;
		addPrim(current->ot, null);
		current->primptr += sizeof(POLY_FT3);
	}

	if (SetFastForward != 0)
	{
		SetFastForward--;
		if (SetFastForward == 0)
			FastForward = 1;
	}
#endif
}

// [0x59B84] [D] [A]
// NOTE: [A] psx-pc: on the 640 x 480 of the PC HUD (D2_SetHud), as the PC menu and bar.
void ShowReplayOptions(void)
{
	if (quick_replay != 0)
		return;
	D2_SetHud(D2_HUD_CENTRE);
	ShowReplayMenu();
	CameraBar(CameraCnt);
	D2_SetHud(D2_HUD_OFF);
}

// [0x59BBC] [D] [A]
// NOTE: [A] psx-pc: "Auto Director" is beside the pause icon of the PC menu (DIRECTOR_STATUS_X / Y).
void ShowReplayMenu(void)
{
	if (menuactive > MENU_NONE || PlayMode == PLAY_FRAME_ADVANCE || PlayMode == PLAY_FRAME_STEP)
	{
		PauseSound();
		ShowIcons(menu1, (menuactive == MENU_MAIN) ? CursorX : 99, 0);
	}
	else
	{
		UnPauseSound();
		ShowIcons(menu0, 0, 0);
	}

	if (menuactive >= MENU_CAMERA)
	{
		if (MenuOffset != 0)
			ShowIcons(menu6, (menuactive == MENU_CAMERA) ? CursorY - 1 : 99, MenuOffset);
		else
			ShowIcons(menu2, (menuactive == MENU_CAMERA) ? CursorY - 1 : 99, 0);
	}

	if (menuactive == MENU_IN_CAR)
		ShowIcons(menu3, CursorX - CURSOR_EDIT_CAMERA, MenuOffset);
	if (menuactive == MENU_CHASE)
		ShowIcons(menu4, CursorX - CURSOR_EDIT_CAMERA, MenuOffset);
	if (menuactive == MENU_TRIPOD)
		ShowIcons(menu5, CursorX - CURSOR_EDIT_CAMERA, MenuOffset);

	if (AutoDirect != 0 && pauseflag == 0)
	{
		SetTextColour(StrobeColour(CameraCnt), 0, 0);
		PrintString(gLanguageStrings[GTXT_AutoDirector], DIRECTOR_STATUS_X, DIRECTOR_STATUS_Y);
	}
}

// [A]
// ControlReplay EditMode 3: moves the tripod camera, along the view or around the player car
// when it is locked to it.
static void MoveTripodCamera(int speed)
{
	ROUTE_DATA routeData;
	IVECTOR old_camera;
	int dx, dz, d;
	int dir;
	int x, z;
	int height;

	dx = car_data[0].location.vx - camera_position.vx;
	dz = car_data[0].location.vz - camera_position.vz;
	x = 0;
	z = 0;
	old_camera.vx = camera_position.vx;
	old_camera.vz = camera_position.vz;
	old_camera.vy = camera_position.vy;
	d = ISquareRoot0(dx * dx + dz * dz);

	if (tracking_car != 0)
		dir = ratan2(dz, dx);
	else
		dir = camera_angle.vy;

	if ((padd & MPAD_D_UP) && (tracking_car == 0 || d > TRIPOD_MIN_CAR_DIST))
		x = -EDIT_STEP * speed;
	if (padd & MPAD_D_DOWN)
		x = EDIT_STEP * speed;
	if ((padd & MPAD_D_LEFT) && (tracking_car == 0 || d > TRIPOD_MIN_CAR_DIST))
		z = -EDIT_STEP * speed;
	if (padd & MPAD_D_RIGHT)
		z = EDIT_STEP * speed;
	if (tracking_car == 0)
	{
		d = z;
		z = x;
		x = -d;
	}

	camera_position.vx += FIXEDH(z * RSIN(dir));
	camera_position.vz -= FIXEDH(z * RCOS(dir));
	camera_position.vx -= FIXEDH(x * RCOS(dir));
	camera_position.vz -= FIXEDH(x * RSIN(dir));

	if (dist(&car_data[0].location, &camera_position) <= TRIPOD_MAX_CAR_DIST)
	{
		if (CameraCollisionCheck() != 0)
		{
			// try a short step (20 units per speed step) instead
			camera_position.vy = old_camera.vy;
			camera_position.vx = old_camera.vx + FIXEDH(20 * (z / speed) * RSIN(dir));
			camera_position.vz = old_camera.vz - FIXEDH(20 * (z / speed) * RCOS(dir));
			camera_position.vx -= FIXEDH(20 * (x / speed) * RCOS(dir));
			camera_position.vz -= FIXEDH(20 * (x / speed) * RSIN(dir));
			if (CameraCollisionCheck() != 0)
			{
				camera_position.vx = old_camera.vx;
				camera_position.vz = old_camera.vz;
			}
		}
	}
	else
	{
		camera_position.vx = old_camera.vx;
		camera_position.vy = old_camera.vy;
		camera_position.vz = old_camera.vz;
	}

	height = -MapHeight(&camera_position);
	if (padd & MPAD_L1)
		camera_position.vy -= EDIT_STEP * speed;
	if (padd & MPAD_L2)
		camera_position.vy += EDIT_STEP * speed;
	if (camera_position.vy > height - TRIPOD_HEIGHT_MIN)
		camera_position.vy = height - TRIPOD_HEIGHT_MIN;
	if (camera_position.vy < height - TRIPOD_HEIGHT_MAX)
		camera_position.vy = height - TRIPOD_HEIGHT_MAX;

	ROADS_GetRouteData(camera_position.vx, camera_position.vz, &routeData);
	if ((GameLevel == 2 || (modelpointers[routeData.type]->flags2 & MODEL_FLAG_INDOORS))
		&& camera_position.vy < height - INDOOR_CAMERA_HEIGHT)
		camera_position.vy = height - INDOOR_CAMERA_HEIGHT;

	if (cameraview == CAMERA_VIEW_TRIPOD && OK_To_Zoom() == 0)
		cameraview = CAMERA_VIEW_ZOOM;
}

// [A]
// ControlReplay: stores the edited camera in the camera being changed.
static void SaveEditedCamera(void)
{
	ThisChange = LastChange;
	LastChange->cameraview = (cameraview & 7) | (tracking_car << 3);
	ThisChange->position.vx = camera_position.vx;
	ThisChange->position.vy = camera_position.vy;
	ThisChange->position.vz = camera_position.vz;
	ThisChange->angle.vx = camera_angle.vx;
	ThisChange->angle.vy = camera_angle.vy;
	ThisChange->angle.vz = camera_angle.vz;
	ThisChange->angle.pad = CameraCar;
	ThisChange->gCameraDistance = gCameraDistance;
	ThisChange->gCameraMaxDistance = gCameraMaxDistance;
	ThisChange->gCameraAngle = gCameraAngle;
	ThisChange->CameraPosvy = CameraPos.vy;
}

// [0x59D94] [D] [A]
// The Film Director: the pad edits the camera (EditMode) and moves the menu cursors; the menu
// runs while the replay is paused.
// NOTE: psx-pc: the replay save to the memory card waits for the PC save (stage 6, #if 0).
void ControlReplay(void)
{
	static int debounce = 0;			/* 0x96E18 */
	static int first_time = 0;			/* 0x96E1C */
	ROUTE_DATA routeData;
	int move;
	int speed;
	int height;
	int prev, next;

	move = 0;

	if (quick_replay != 0 || AttractMode != 0)
	{
		if ((padd != 0 || CameraCnt >= *ReplayParameterPtr) && CameraCnt > 2)
		{
			game_over = 4;
			pauseflag = 1;
			time_taken = vblcounter;
		}
		else
		{
			pauseflag = 0;
		}
		return;
	}

	// register pads
	if ((padd & MPAD_D_LEFT) && debounce == 0)
	{
		move = MOVE_LEFT;
		debounce = 1;
	}
	if ((padd & MPAD_D_RIGHT) && debounce == 0)
	{
		move = MOVE_RIGHT;
		debounce = 1;
	}
	if ((padd & MPAD_D_UP) && debounce == 0)
	{
		move = MOVE_UP;
		debounce = 1;
	}
	if ((padd & MPAD_D_DOWN) && debounce == 0)
	{
		move = MOVE_DOWN;
		debounce = 1;
	}
	if ((padd & MPAD_CROSS) && debounce == 0)
	{
		if (menuactive != MENU_NONE)
			move = MOVE_SELECT;
		else
			pauseflag = 1;
		FastForward = 0;
		SetFastForward = 0;
		debounce = 1;
	}
	if ((padd & (MPAD_D_LEFT | MPAD_D_DOWN | MPAD_D_RIGHT | MPAD_D_UP | MPAD_CROSS)) == 0)
		debounce = 0;

	// apply editing
	if (EditMode != 0 && move != MOVE_SELECT)
	{
		move = 0;
		speed = (padd & MPAD_R1) ? EDIT_SPEED_FAST : 1;

		if (EditMode == EDIT_CAMERA_START)
		{
			if ((padd & MPAD_D_RIGHT) && LastChange->FrameCnt < CameraCnt)
				LastChange->FrameCnt++;
			if ((padd & MPAD_D_LEFT) && PlaybackCamera[LastChange->prev].FrameCnt < LastChange->FrameCnt)
				LastChange->FrameCnt--;
		}
		else if (EditMode == EDIT_CHASE_CAMERA)
		{
			if ((padd & MPAD_D_UP) && gCameraDistance > CHASE_DISTANCE_MIN)
			{
				gCameraDistance -= EDIT_STEP * speed;
				gCameraMaxDistance -= EDIT_STEP * speed;
			}
			if ((padd & MPAD_D_DOWN) && gCameraDistance < CHASE_DISTANCE_MAX)
			{
				gCameraDistance += EDIT_STEP * speed;
				gCameraMaxDistance += EDIT_STEP * speed;
			}
			if (padd & MPAD_D_LEFT)
				gCameraAngle += EDIT_STEP * speed;
			if (padd & MPAD_D_RIGHT)
				gCameraAngle -= EDIT_STEP * speed;
			if ((padd & MPAD_L1) && CameraPos.vy > CHASE_HEIGHT_MAX)
				CameraPos.vy -= EDIT_STEP * speed;
			if ((padd & MPAD_L2) && CameraPos.vy < CHASE_HEIGHT_MIN)
				CameraPos.vy += EDIT_STEP * speed;

			height = -MapHeight(&camera_position);
			ROADS_GetRouteData(camera_position.vx, camera_position.vz, &routeData);
			if (GameLevel == 2 || (modelpointers[routeData.type]->flags2 & MODEL_FLAG_INDOORS))
			{
				camera_position.vy = CameraPos.vy - car_data[0].location.vy;
				if (camera_position.vy < height - INDOOR_CAMERA_HEIGHT)
				{
					camera_position.vy = height - INDOOR_CAMERA_HEIGHT;
					CameraPos.vy = height - INDOOR_CAMERA_HEIGHT + car_data[0].location.vy;
				}
			}
		}
		else if (EditMode == EDIT_MOVE_TRIPOD)
		{
			MoveTripodCamera(speed);
		}
		else if (EditMode == EDIT_ROTATE_TRIPOD)
		{
			if (padd & MPAD_D_UP)
			{
				camera_angle.vx += EDIT_ANGLE_STEP * speed;
				if ((unsigned short)(camera_angle.vx - TRIPOD_PITCH_DOWN) < 1749)
					camera_angle.vx = TRIPOD_PITCH_DOWN;
			}
			if (padd & MPAD_D_DOWN)
			{
				camera_angle.vx -= EDIT_ANGLE_STEP * speed;
				if ((unsigned short)(camera_angle.vx - 2048) < 1853)
					camera_angle.vx = TRIPOD_PITCH_UP;
			}
			if (padd & MPAD_D_LEFT)
				camera_angle.vy += EDIT_ANGLE_STEP * speed;
			if (padd & MPAD_D_RIGHT)
				camera_angle.vy -= EDIT_ANGLE_STEP * speed;
			camera_angle.vx &= 0xFFF;
			camera_angle.vz &= 0xFFF;
			camera_angle.vy &= 0xFFF;
		}
	}

	// move the director menu cursor
	if (move == MOVE_LEFT)
	{
		CursorX--;
		if (CursorX == CURSOR_SAVE && menuactive == MENU_MAIN && gNoReplaySaveAllowed != 0)
			CursorX = CURSOR_EDIT_CAMERA;
		if ((CameraCnt >= *ReplayParameterPtr && menuactive == MENU_MAIN && CursorX == CURSOR_EDIT_CAMERA)
			|| (FindFreeCamera() == NULL && menuactive == MENU_MAIN && CursorX == CURSOR_ADD_CAMERA))
			CursorX = CURSOR_REWIND;
	}
	else if (move == MOVE_UP)
	{
		CursorY--;
		if (FirstCamera() != 0 && menuactive == MENU_CAMERA && MenuOffset != 0 && CursorY == 5)
			CursorY = 3;
	}
	else if (move == MOVE_DOWN)
	{
		CursorY++;
		if (FirstCamera() != 0 && menuactive == MENU_CAMERA && MenuOffset != 0 && CursorY == 4)
			CursorY = 6;
	}
	else if (move == MOVE_RIGHT)
	{
		CursorX++;
		if (CameraCnt >= *ReplayParameterPtr && menuactive == MENU_MAIN && CursorX == CURSOR_ADD_CAMERA)
			CursorX = CURSOR_SAVE;
		else if (FindFreeCamera() == NULL && menuactive == MENU_MAIN && CursorX == CURSOR_ADD_CAMERA)
			CursorX = CURSOR_EDIT_CAMERA;
		if (CursorX == CURSOR_SAVE && menuactive == MENU_MAIN && gNoReplaySaveAllowed != 0)
			CursorX = CURSOR_EXIT;
	}

	if (debounce == 0 && PlayMode == PLAY_FRAME_STEP)
		pauseflag = 1;

	if (pauseflag == 0)
	{
		first_time = 1;
		menuactive = MENU_NONE;
		pauseflag = PlayMode == PLAY_FRAME_ADVANCE;
		return;
	}

	if (first_time != 0)
	{
		if (CameraCnt >= *ReplayParameterPtr && (CursorX < CURSOR_REWIND || CursorX == CURSOR_ADD_CAMERA))
			CursorX = CURSOR_REWIND;
		menuactive = MENU_MAIN;
	}
	first_time = 0;
	ReplayContinue = 0;

	switch (menuactive)
	{
		case MENU_MAIN:
			CursorY = 0;
			if (CameraCnt >= *ReplayParameterPtr)
			{
				if (CursorX < CURSOR_REWIND)
					CursorX = CURSOR_EXIT;
				if (CursorX > CURSOR_EXIT)
					CursorX = CURSOR_REWIND;
			}
			else if (CursorX < 0)
			{
				CursorX = CURSOR_EXIT;
			}
			else if (CursorX > CURSOR_EXIT)
			{
				CursorX = CURSOR_PLAY;
			}

			switch (CursorX)
			{
				case CURSOR_PLAY:
					if (move == MOVE_SELECT && CameraCnt < *ReplayParameterPtr)
					{
						pauseflag = 0;
						ReplayContinue = 1;
						PlayMode = PLAY_NORMAL;
						AutoDirect = 0;
						vblcounter = 0;
					}
					break;
				case CURSOR_AUTO_DIRECTOR:
					if (move == MOVE_SELECT && CameraCnt < *ReplayParameterPtr)
					{
						pauseflag = 0;
						ReplayContinue = 1;
						PlayMode = PLAY_NORMAL;
						AutoDirect = 1;
					}
					break;
				case CURSOR_FAST_FORWARD:
					if (move == MOVE_SELECT && CameraCnt < *ReplayParameterPtr)
					{
						ReplayContinue = 1;
						PlayMode = PLAY_FAST_FORWARD;
						pauseflag = 0;
						SetFastForward = 3;
						AutoDirect = 0;
					}
					break;
				case CURSOR_FRAME_ADVANCE:
					if (CameraCnt < *ReplayParameterPtr)
					{
						if (move == MOVE_SELECT)
						{
							PlayMode = PLAY_FRAME_ADVANCE;
							pauseflag = 0;
							frame_advance_count = FRAME_ADVANCE_DELAY;
							AutoDirect = 0;
						}
						else if (padd & MPAD_CROSS)
						{
							// held: step a frame at a time after the delay
							if (frame_advance_count != 0)
							{
								frame_advance_count--;
							}
							else
							{
								ReplayContinue = 1;
								pauseflag = 0;
								PlayMode = PLAY_FRAME_STEP;
							}
						}
					}
					break;
				case CURSOR_REWIND:
					if (move == MOVE_SELECT)
					{
						game_over = 5;
						pauseflag = 0;
						PlayMode = PLAY_NORMAL;
					}
					break;
				case CURSOR_ADD_CAMERA:
					if (CameraCnt < *ReplayParameterPtr && move == MOVE_SELECT)
					{
						menuactive = MENU_CAMERA;
						MenuOffset = 0;
						editing_existing_camera = 0;
						CursorY++;
					}
					break;
				case CURSOR_EDIT_CAMERA:
					if (move == MOVE_SELECT)
					{
						menuactive = MENU_CAMERA;
						MenuOffset = EDIT_MENU_OFFSET;
						editing_existing_camera = 1;
						CursorY++;
					}
					break;
				case CURSOR_SAVE:
					if (move == MOVE_SELECT)
					{
						/* [A] psx-pc: no memory card: the replay into one of the 8 named slots of
						   SAVES\REPLAYn.BIN (saves.c) over the game; the menu keys meanwhile */
						{
							int saved_pauseflag;

							saved_pauseflag = pauseflag;
							pauseflag = 1;
							Saves_SelectSaveSlot(SAVE_KIND_REPLAY, replayBuffer, REPLAY_SAVE_SIZE, Saves_GameFrameStart, NULL);
							pauseflag = saved_pauseflag;
						}
#if 0 // the PSX code
						SetDispMask(0);
						SpoolSYNC();
						SwapDrawBuffers();
						SwapDrawBuffers();
						DrawSync(0);
						LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
						SetupMemCardScreen(1);
						current = &MPBuff[0];
						last = &MPBuff[1];
						MPBuff[0].primptr = MPBuff[0].primtab;
						MPBuff[1].primptr = MPBuff[1].primtab;
						CallMemoryCard(5, replayBuffer, REPLAY_SAVE_SIZE);
						current = &MPBuff[0];
						last = &MPBuff[1];
						InitMap();
						SpoolSYNC();
#endif
					}
					break;
				case CURSOR_EXIT:
					if (move == MOVE_SELECT)
					{
						game_over = 4;
						pauseflag = 0;
						PlayMode = PLAY_NORMAL;
					}
					break;
			}
			break;

		case MENU_CAMERA:
			CursorX = CURSOR_ADD_CAMERA;
			switch (CursorY)
			{
				case 0:
					// back to the main menu with the camera being changed
					if (MenuOffset != 0)
						CursorX = CURSOR_EDIT_CAMERA;
					menuactive = MENU_MAIN;
					if (LastChange != NULL)
						setCamera(LastChange);
					break;
				case 1:
					if (move == MOVE_SELECT)
					{
						menuactive = MENU_IN_CAR;
						cameraview = CAMERA_VIEW_IN_CAR;
						CursorX++;
					}
					break;
				case 2:
					if (move == MOVE_SELECT)
					{
						menuactive = MENU_CHASE;
						gCameraDistance = 1600;
						gCameraMaxDistance = 1600;
						gCameraAngle = 2048;
						CameraPos.vx = -45;
						CameraPos.vy = -380;
						CameraPos.vz = -125;
						cameraview = CAMERA_VIEW_CHASE;
						CursorX++;
					}
					break;
				case 3:
					if (move == MOVE_SELECT)
					{
						if (cameraview == CAMERA_VIEW_IN_CAR)
						{
							camera_position.vy = -(car_data[0].location.vy + 500);
							camera_position.vx = car_data[0].location.vx;
							camera_position.vz = car_data[0].location.vz;
						}
						if (cameraview != CAMERA_VIEW_ZOOM && cameraview != CAMERA_VIEW_TRIPOD)
							cameraview = CAMERA_VIEW_TRIPOD;
						menuactive = MENU_TRIPOD;
						CursorX++;
					}
					break;
				case 4:
					if (MenuOffset != 0)
					{
						// Move Camera Start; a second press deletes a camera starting on the
						// same frame as the one before it
						if (LastChange->prev != CAMERA_NO_PREV && move == MOVE_SELECT)
						{
							if (EditMode != 0)
							{
								prev = LastChange->prev;
								if (LastChange->FrameCnt == PlaybackCamera[prev].FrameCnt)
								{
									next = PlaybackCamera[prev].prev;
									printf("delete\n");
									if (next != CAMERA_NO_PREV)
									{
										PlaybackCamera[next].next = PlaybackCamera[LastChange->prev].next;
										LastChange->prev = next;
										PlaybackCamera[prev].FrameCnt = CAMERA_FREE;
									}
								}
								EditMode = 0;
							}
							else
							{
								EditMode = EDIT_CAMERA_START;
							}
						}
					}
					else if (move == MOVE_SELECT)
					{
						// OK to Add Camera
						menuactive = MENU_MAIN;
						if (editing_existing_camera != 0)
						{
							SaveEditedCamera();
						}
						else
						{
							RecordCamera(CameraCnt);
							if (NoMoreCamerasErrorMessage() != 0)
								CursorX = CURSOR_EDIT_CAMERA;
						}
					}
					break;
				case 5:
					if (move == MOVE_SELECT)
					{
						// Delete Camera
						CursorX = CURSOR_EDIT_CAMERA;
						prev = LastChange->prev;
						next = LastChange->next;
						if (prev != CAMERA_NO_PREV)
						{
							// NOTE: next may be CAMERA_LAST; the original writes the prev past the
							// cameras then, as here.
							PlaybackCamera[prev].next = next;
							PlaybackCamera[next].prev = prev;
							LastChange->FrameCnt = CAMERA_FREE;
							setCamera(&PlaybackCamera[prev]);
							LastChange = &PlaybackCamera[prev];
						}
						// NOTE: the original tests the address of FirstCamera, so this always
						// moves the cursor to Accept.
						CursorY = 6;
					}
					break;
				case 6:
					if (move == MOVE_SELECT)
					{
						// Accept
						CursorX = CURSOR_EDIT_CAMERA;
						menuactive = MENU_MAIN;
						if (editing_existing_camera != 0)
							SaveEditedCamera();
						else
							RecordCamera(CameraCnt);
					}
					break;
			}
			if (MenuOffset != 0)
			{
				if (CursorY > 6)
					CursorY = 6;
			}
			else if (CursorY > 4)
			{
				CursorY = 4;
			}
			break;

		case MENU_IN_CAR:
			CursorY = 1;
			if (CursorX == CURSOR_ADD_CAMERA)
				menuactive = MENU_CAMERA;
			else if (CursorX == CURSOR_EDIT_CAMERA && move == MOVE_SELECT)
				CameraCar = SelectCameraCar(CameraCar);
			if (CursorX > CURSOR_EDIT_CAMERA)
				CursorX = CURSOR_EDIT_CAMERA;
			break;

		case MENU_CHASE:
			CursorY = 2;
			if (CursorX == CURSOR_ADD_CAMERA)
				menuactive = MENU_CAMERA;
			else if (CursorX == CURSOR_EDIT_CAMERA && move == MOVE_SELECT)
				EditMode = (EditMode != 0) ? 0 : EDIT_CHASE_CAMERA;
			if (CursorX > CURSOR_EDIT_CAMERA)
				CursorX = CURSOR_EDIT_CAMERA;
			break;

		case MENU_TRIPOD:
			CursorY = 3;
			switch (CursorX)
			{
				case 5:
					menuactive = MENU_CAMERA;
					break;
				case 6:
					// Move Camera
					if (move == MOVE_SELECT)
						EditMode = (EditMode != 0) ? 0 : EDIT_MOVE_TRIPOD;
					break;
				case 7:
					// Lock to Car
					if (move == MOVE_SELECT)
						tracking_car = 1;
					break;
				case 8:
					// Rotate
					if (move == MOVE_SELECT)
					{
						tracking_car = 0;
						EditMode = (EditMode != 0) ? 0 : EDIT_ROTATE_TRIPOD;
					}
					break;
				case 9:
					// Zoom
					if (tracking_car != 0 && move == MOVE_SELECT)
						cameraview = (cameraview == CAMERA_VIEW_TRIPOD) ? CAMERA_VIEW_ZOOM : CAMERA_VIEW_TRIPOD;
					break;
			}
			if (tracking_car != 0 && OK_To_Zoom() != 0)
			{
				if (CursorX > 9)
					CursorX = 9;
			}
			else if (CursorX > 8)
			{
				CursorX = 8;
			}
			break;
	}
}

// [0x5B784] [D]
// Quick replay and the Auto Director: a random camera at the next player waypoint, set up
// half way between the waypoints.
SXYPAIR *DoAutoDirect(void)
{
	SXYPAIR *result;
	int height;
	int car;

	if ((quick_replay != 0 || AutoDirect != 0) && gStopPadReads == 0)
	{
		tracking_car = 1;
		if (TimeToWay == way_distance / 2 + AUTO_CAMERA_FRAME
			&& PlayerWayRecordPtr->x != WAYPOINT_USED && PlayerWayRecordPtr->y != WAYPOINT_USED)
		{
			switch (rand() & 7)
			{
				case 0:
					cameraview = CAMERA_VIEW_CHASE;
					RandomChaseCamera();
					break;
				case 1:
				case 2:
					cameraview = CAMERA_VIEW_TRIPOD;
					break;
				case 3:
				case 4:
					// no pursuer near: a tripod, CameraCar stays as it is
					car = SelectCameraCar(0);
					if (car != 0)
					{
						CameraCar = car;
						cameraview = CAMERA_VIEW_IN_CAR;
					}
					else
					{
						cameraview = CAMERA_VIEW_TRIPOD;
					}
					break;
				case 5:
					CameraCar = SelectCameraCar(CameraCar);
					cameraview = CAMERA_VIEW_IN_CAR;
					break;
				case 6:
				case 7:
					cameraview = CAMERA_VIEW_ZOOM;
					break;
			}

			if (*ReplayParameterPtr >= CameraCnt + way_distance)
			{
				camera_position.vx = PlayerWayRecordPtr->x << 10;
				camera_position.vz = PlayerWayRecordPtr->y << 10;
			}
			else
			{
				cameraview = CAMERA_VIEW_CHASE;
				CameraCar = 0;
			}

			if (GameLevel == 2)
			{
				camera_position.vy = AUTO_LEVEL2_HEIGHT;
			}
			else
			{
				height = MapHeight(&camera_position);
				camera_position.vy = -AUTO_TRIPOD_HEIGHT - height - (rand() & 0x3FF);
			}

			height = -MapHeight(&car_data[CameraCar].location);
			if (height < camera_position.vy)
				camera_position.vy = height - 100;
			cammapht2 = -MapHeight(&camera_position);
			if (cammapht2 < camera_position.vy)
				camera_position.vy = cammapht2 - 100;
			MapHeight(&camera_position);
			if (savemapinfo != NULL)
				mapstuff = *savemapinfo;

			if (valid_region(PlayerWayRecordPtr->x << 10, PlayerWayRecordPtr->y << 10) == 0
				|| (cameraview != CAMERA_VIEW_IN_CAR && cameraview != CAMERA_VIEW_CHASE && savemapinfo != NULL
					&& (*savemapinfo & MAPINFO_NO_TRIPOD) == MAPINFO_NO_TRIPOD)
				|| CameraCollisionCheck() != 0)
			{
				cameraview = rand() & 2;
				if (cameraview == CAMERA_VIEW_CHASE)
					RandomChaseCamera();
				CameraCar = 0;
			}

			if (NoMoreCamerasErrorMessage() != 0)
			{
				cameraview = CAMERA_VIEW_CHASE;
				RandomChaseCamera();
			}
			else
			{
				RecordCamera(CameraCnt);
			}
			PlayerWayRecordPtr->x = WAYPOINT_USED;
			PlayerWayRecordPtr->y = WAYPOINT_USED;
		}
	}

	// NOTE: the original returns its scratch register; no caller uses it.
	result = NULL;
	if (TimeToWay != 0)
	{
		TimeToWay--;
	}
	else
	{
		TimeToWay = way_distance;
		PlayerWayRecordPtr++;
		result = PlayerWayRecordPtr;
	}
	return result;
}

// [0x5BC04] [D]
// The next pursuing cop after car current within CAMERA_CAR_RANGE of the player, or 0.
int SelectCameraCar(int current)
{
	CAR_DATA *cp;
	int carId;
	int count;
	int dx, dz;

	carId = current + 1;
	if (current >= MAX_CIV_AI_DATA)
		return 0;
	cp = &car_data[carId];
	for (count = 0; count < MAX_CIV_AI_DATA - 1; count++, carId++, cp++)
	{
		if (civilian_ai_data[carId - 1].ctrlState == CIVSTATE_PURSUIT)
		{
			dx = ABS(car_data[0].location.vx - cp->location.vx);
			dz = ABS(car_data[0].location.vz - cp->location.vz);
			if (dx < CAMERA_CAR_RANGE && dz < CAMERA_CAR_RANGE)
				return carId;
		}
		if (carId >= MAX_CIV_AI_DATA)
			return 0;
	}
	return 0;
}

// [0x5BCE0] [D]
// Moves a camera too far from the player (the chase car in ReplayMode 3) or out of the loaded
// map back to the chase or in car view; 1 when it did.
int InvalidCamera(int carNum)
{
	CAR_DATA *cp;

	if (cameraview == CAMERA_VIEW_CHASE)
		return 0;
	if (cameraview == CAMERA_VIEW_IN_CAR)
	{
		if (carNum == 0)
			return 0;
		if (civilian_ai_data[carNum - 1].ctrlState == CIVSTATE_EMPTY)
		{
			CameraCar = 0;
			CameraPos.vy = DEFAULT_CAMERA_HEIGHT;
			return 1;
		}
	}
	cp = (ReplayMode == 3) ? &car_data[MISSION_CAR_ID] : &car_data[0];
	if (Long2DDistance(&cp->location, &camera_position) <= CAMERA_VALID_DISTANCE)
	{
		if (valid_region(camera_position.vx, camera_position.vz) != 0)
			return 0;
		cameraview = CAMERA_VIEW_IN_CAR;
	}
	else
	{
		cameraview = CAMERA_VIEW_CHASE;
		CameraPos.vy = DEFAULT_CAMERA_HEIGHT;
	}
	CameraCar = 0;
	return 1;
}

// [0x5BDF8] [D]
// The road map region number + 1 of a position when that region is unpacked, else 0.
int valid_region(int x, int z)
{
	int cellX, cellZ;
	int region;

	cellX = (x + RoadMapUnitXMid) / MAP_CELL_SIZE;
	cellZ = (RoadMapUnitZMid + MAP_HALF_CELL - z) / MAP_CELL_SIZE;
	if (cellX < 0 || cellX >= RoadMapWidth || cellZ < 0 || cellZ >= RoadMapHeight)
		return 0;
	region = (regions_down - cellZ / MAP_REGION_CELLS) * road_region_size + cellX / MAP_REGION_CELLS;
	if (region == regions_unpacked[0] || region == regions_unpacked[1]
		|| region == regions_unpacked[2] || region == regions_unpacked[3])
		return region + 1;
	return 0;
}

// [0x5C458] [D]
int dist(IVECTOR *pos1, IVECTOR *pos2)
{
	int dx, dz;

	dx = (pos1->vx - pos2->vx) / 16;
	dz = (pos1->vz - pos2->vz) / 16;
	return ISquareRoot0(dx * dx + dz * dz) * 16;
}

// [0x5C5B0] [D]
// 1 (and the flashing red text colour) when no camera is free.
int NoMoreCamerasErrorMessage(void)
{
	if (FindFreeCamera() != NULL)
		return 0;
	SetTextColour(StrobeColour(FrameCnt), 0, 0);
	return 1;
}

// [0x5C660] [D]
int FirstCamera(void)
{
	if (LastChange == NULL)
		return 1;
	return LastChange->prev == CAMERA_NO_PREV;
}
