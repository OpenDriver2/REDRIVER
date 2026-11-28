#include "driver.h"
/* Driver 1 PSX - replay director: recorded camera changes, edit menu and icons.
   IDA folder: GAME\DIRECTOR.C, addresses 0x58A84-0x5C6A8.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   PLAYBACKCAMERA/REPLAY_ICON/TEXTURE_DETAILS to a shared PSX type header. */

/* 12 */











#define HIBYTE(x)	((unsigned char)(((unsigned short)(x)) >> 8))

/* Other-file data (addresses from the IDB). */

extern int OK_To_Zoom(void);
extern int CameraCollisionCheck(void);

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
	PLAYBACKCAMERA *oldNext;
	PLAYBACKCAMERA *scan;
	int found;
	int i;
	int best;

	oldNext = NextChange;
	best = 100000;
	found = 0;
	NextChange = PlaybackCamera;
	scan = PlaybackCamera;
	for (i = 0; i < 60; i++)
	{
		if (scan->FrameCnt >= frameCount && scan->FrameCnt < best)
		{
			best = scan->FrameCnt;
			NextChange = scan;
			found = 1;
		}
		++scan;
	}
	if (!found)
	{
		NextChange = oldNext;
		oldNext->next = -2;
	}
	return 254;
}

// [0x58DE0] [D]
int CheckCameraChange(int cameraCount)
{
	int result;
	int frameCount;
	int found;
	int scanCount;
	int limit;
	PLAYBACKCAMERA *oldNext;
	unsigned char view;

	if (cameraCount != -1)
	{
		DoAutoDirect();
		if (!gStopPadReads && InvalidCamera(CameraCar))
		{
			RecordCamera(cameraCount);
			return 0;
		}
	}
	frameCount = NextChange->FrameCnt;
	if (frameCount == cameraCount)
		goto apply_change;
	if (NextChange->next == 254)
		return 0;
	result = 0;
	if (cameraCount < frameCount)
		return result;
apply_change:
	cameraview = NextChange->cameraview & 7;
	view = (char)NextChange->cameraview;
	camera_position.vx = NextChange->position.vx;
	camera_position.vy = NextChange->position.vy;
	camera_position.vz = NextChange->position.vz;
	camera_angle.vx = NextChange->angle.vx;
	camera_angle.vy = NextChange->angle.vy;
	camera_angle.vz = NextChange->angle.vz;
	CameraCar = NextChange->angle.pad;
	gCameraDistance = NextChange->gCameraDistance;
	gCameraAngle = NextChange->gCameraAngle;
	gCameraMaxDistance = NextChange->gCameraMaxDistance;
	tracking_car = (view & 8) != 0;
	CameraPos.vy = NextChange->CameraPosvy;
	if (!InvalidCamera(CameraCar))
	{
		oldNext = NextChange;
		limit = 100001;
		found = 0;
		NextChange = PlaybackCamera;
		scanCount = 0;
		for (;;)
		{
			int fc = PlaybackCamera[scanCount].FrameCnt;
			if (fc >= cameraCount + 1 && fc < limit)
			{
				limit = fc;
				NextChange = &PlaybackCamera[scanCount];
				found = 1;
			}
			if (++scanCount >= 60)
				break;
		}
		if (!found)
		{
			NextChange = oldNext;
			oldNext->next = -2;
		}
	}
	CameraChanged = 1;
	result = 1;
	if (PlayMode == 1)
	{
		SetFastForward = 0;
		FastForward = 0;
		pauseflag = 1;
	}
	return result;
}

// [0x58FCC] [D]
// NOTE: LIBGPU setLineF2/setPolyG4 sequences are expanded with the primitive
// struct writes; the ot linking uses 24-bit addresses as in the original.
unsigned int CameraBar(int cameraCnt)
{
	unsigned char v2 = 0, v3 = 0, v4 = 0;
	int v5 = 1, v6 = 1;
	int next = 0;
	LINE_F2 *primptr;
	DB *db;
	PLAYBACKCAMERA *cam;
	unsigned int result;
	int frameCnt;
	int i;
	int startX, startMark, endMark, mark;
	PLAYBACKCAMERA *entry;
	int cameraView;
	unsigned int colourR, colourG;
	POLY_G4 *poly;
	int polyR, polyG, polyB;

#define ADD_LINE(x0_, y0_, x1_, y1_) do { \
	LINE_F2 *line = (LINE_F2 *)current->primptr; \
	setLineF2(line); \
	setRGB0(line, 0, 0, 0); \
	setXY2(line, x0_, y0_, x1_, y1_); \
	addPrim(current->ot, line); \
	current->primptr += sizeof(LINE_F2); \
} while (0)

	ADD_LINE(256, 12, 256, 22);
	cam = PlaybackCamera;
	result = cam->FrameCnt;
	if (result == 100000)
		return result;
	result = 1;
	while (1)
	{
		int done = result == 0;
		result = 8 * next;
		if (done)
			return result;
		entry = &cam[next];
		frameCnt = (entry->next >= 60) ? 200000 : cam[entry->next].FrameCnt;
		if (*ReplayParameterPtr + 1 < frameCnt)
		{
			v6 = 2;
			frameCnt = *ReplayParameterPtr + 1;
		}
		startMark = entry->FrameCnt + 256 - (entry->FrameCnt & 0x1F);
		mark = entry->FrameCnt + 256 - cameraCnt;
		endMark = frameCnt - cameraCnt + 256;
		startX = startMark - cameraCnt;
		if (v5 && mark >= 50 && mark < 463)
			ADD_LINE(mark, 15, mark, 19);
		for (i = 0; i < v6; i++)
		{
			if (endMark - 50 < 0x19D)
				ADD_LINE(endMark + i, 15, endMark + i, 19);
		}
		if (startX < endMark)
		{
			int pos = startX - 50;
			int x = startX;
			do
			{
				if (pos < 0x19D)
					ADD_LINE(x, 17, x, 19);
				x += 32;
				pos = x - 50;
			}
			while (x < endMark);
		}
		cameraView = ((int *)cam)[8 * next + 8 + next] & 7;
		if (cameraView == 1)
		{
			v2 = 0;
			v3 = -1;
			v4 = 0;
		}
		else if (cameraView < 2)
		{
			if (cameraView == 0)
			{
				v2 = -1;
				v3 = 0;
				v4 = 0;
			}
			else
			{
				polyR = v2; polyG = v3;
				goto build_poly;
			}
		}
		else if (cameraView == 2)
		{
			v2 = 70;
			v3 = ((int *)cam)[8 * next + 8 + next + 1] ? -1 : 70;
			v4 = -1;
		}
		else if (cameraView == 5)
		{
			v2 = -1;
			v3 = -1;
			v4 = 0;
		}
		else
		{
			polyR = v2; polyG = v3;
			goto build_poly;
		}
		polyR = v2; polyG = v3;
	build_poly:
		polyB = v4;
		poly = (POLY_G4 *)current->primptr;
		setPolyG4(poly);
		poly->r1 = (unsigned char)(polyR >> 1);
		poly->g1 = (unsigned char)(polyG >> 1);
		poly->b1 = (unsigned char)(polyB >> 1);
		colourR = polyR >> 2;
		colourG = polyG >> 2;
		polyB = polyB >> 2;
		poly->r0 = (unsigned char)polyR;
		poly->g0 = (unsigned char)polyG;
		poly->b0 = (unsigned char)v4;
		poly->r2 = poly->r3 = (unsigned char)colourR;
		poly->g2 = poly->g3 = (unsigned char)colourG;
		poly->b2 = poly->b3 = (unsigned char)polyB;
		next = cam[next].next;
		result = endMark < 464;
		if (mark < 464)
		{
			int draw = endMark >= 49;
			if (endMark >= 464)
				endMark = 463;
			if (mark < 49)
				mark = 49;
			if (draw)
			{
				poly->x0 = (short)mark;
				poly->y0 = 15;
				poly->x1 = (short)endMark;
				poly->y1 = 15;
				poly->x2 = (short)mark;
				poly->y2 = 20;
				poly->x3 = (short)endMark;
				poly->y3 = 20;
				db = current;
				addPrim(db->ot, poly);
				v5 = 0;
				db->primptr += sizeof(POLY_G4);
			}
			result = next < 60;
			if (cam[next].FrameCnt != 100000)
				continue;
			return result;
		}
		cam = PlaybackCamera;
	}
#undef ADD_LINE
}

// [0x59658] [D]
PLAYBACKCAMERA *FindFreeCamera(void)
{
	PLAYBACKCAMERA *cam;
	int i;

	cam = PlaybackCamera;
	for (i = 0; i < 60; i++, cam++)
	{
		if (cam->FrameCnt == 100000)
			return cam;
	}
	return 0;
}

// [0x59698] [D]
int DeleteAllCameras(void)
{
	int i;

	for (i = 0; i < 60; i++)
	{
		PlaybackCamera[i].idx = i;
		PlaybackCamera[i].FrameCnt = 100000;
		PlaybackCamera[i].next = 127;
		PlaybackCamera[i].prev = -1;
	}
	LastChange = 0;
	RecordCamera(0);
	CheckCameraChange(-1);
	LastChange->next = 127;
	LastChange->prev = -1;
	return 255;
}

// [0x5972C] [D]
void ShowIcons(unsigned char *menu, int selected, int x_offset)
{
	static int FlashCnt = 0;		// IDB _FlashCnt$42
	int count;
	int x;
	REPLAY_ICON *icon;
	TEXTURE_DETAILS *texture;
	SPRT *spr;
	POLY_FT3 *null;
	int flash;

	count = 0;
	x = x_offset + 1;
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
		if (!time_taken)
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
	GreyIcons[18] = tracking_car == 0 || !OK_To_Zoom();
	if (FirstCamera())
	{
		GreyIcons[21] = 1;
		GreyIcons[6] = 1;
	}
	else
	{
		GreyIcons[21] = 0;
		GreyIcons[6] = 0;
	}
	while (*menu != 255)
	{
		icon = &replay_icons[*menu];
		texture = icon->texture;
		if (selected == count)
		{
			SetTextColour(0xFF, 0xFF, 0x40);
			PrintString(icon->TextPtr, icon->tx + x, icon->ty);
		}
		spr = (SPRT *)current->primptr;
		setSprt(spr);
		if (GreyIcons[*menu])
		{
			setSemiTrans(spr, 1);
			spr->r0 = 32;
			spr->g0 = 32;
			spr->b0 = 32;
		}
		else if (selected == count)
		{
			flash = FlashCnt & 0xF;
			if ((FlashCnt & 0xF) >= 8)
				flash = flash - 7;
			else
				flash = 7 - flash;
			flash = 28 * flash;
			if (EditMode)
			{
				spr->r0 = (unsigned char)(flash + 30);
				spr->g0 = (unsigned char)(flash + 30);
				spr->b0 = (unsigned char)(flash + 30);
				++FlashCnt;
			}
			else
			{
				spr->r0 = spr->g0 = spr->b0 = 255;
				FlashCnt = 0;
			}
		}
		else
		{
			spr->r0 = 100;
			spr->g0 = 100;
			spr->b0 = 100;
		}
		spr->clut = texture->clutid;
		spr->u0 = texture->coords.u0;
		spr->v0 = texture->coords.v0;
		spr->x0 = icon->x + x;
		spr->y0 = icon->y + 16;
		spr->w = texture->coords.u1 - texture->coords.u0 + 1;
		spr->h = texture->coords.v2 - texture->coords.v0 + 1;
		addPrim(current->ot, spr);

		/* NOTE: the original reserves 40 bytes (two SPRTs) for the sprite */
		current->primptr += sizeof(SPRT) * 2;

		null = (POLY_FT3 *)current->primptr;
		setPolyFT3(null);
		setXY3(null, -1, -1, -1, -1, -1, -1);
		null->tpage = texture->tpageid;
		addPrim(current->ot, null);
		current->primptr += sizeof(POLY_FT3);

		++menu;
		++count;
	}
	if (SetFastForward)
	{
		int prev = SetFastForward - 1;
		--SetFastForward;
		if (!prev)
			FastForward = 1;
	}
}

// [0x59B84] [D]
void ShowReplayOptions(void)
{
	if (!quick_replay)
	{
		ShowReplayMenu();
		CameraBar(CameraCnt);
	}
}

// [0x59BBC] [D]
void ShowReplayMenu(void)
{
	unsigned char *menu;
	int selected;
	int flash;

	if (menuactive > 0 || PlayMode == 2 || PlayMode == 3)
	{
		PauseSound();
		menu = menu1;
		selected = (menuactive == 1) ? CursorX : 99;
	}
	else
	{
		UnPauseSound();
		menu = menu0;
		selected = 0;
	}
	ShowIcons(menu, selected, 0);
	if (menuactive >= 2)
	{
		int offset = MenuOffset;
		if (offset)
			ShowIcons(menu6, (menuactive == 2) ? CursorY - 1 : 99, offset);
		else
			ShowIcons(menu2, (menuactive == 2) ? CursorY - 1 : 99, 0);
	}
	if (menuactive == 3)
		ShowIcons(menu3, CursorX - 6, MenuOffset);
	if (menuactive == 4)
		ShowIcons(menu4, CursorX - 6, MenuOffset);
	if (menuactive == 5)
		ShowIcons(menu5, CursorX - 6, MenuOffset);
	if (AutoDirect && !pauseflag)
	{
		flash = CameraCnt & 0x1F;
		if ((CameraCnt & 0x1F) >= 0x10)
			flash = 32 - (CameraCnt & 0x1F);
		SetTextColour((unsigned char)(8 * flash), 0, 0);
		PrintString("Auto Director", 100, 30);
	}
}

// [0x59D94] [D]
// NOTE: the original's `if (FirstCamera != 0)` tests a function address (always
// true); kept as FirstCamera() != 0 here only where it changes menu state.
void ControlReplay(void)
{
	static int first_time = 0;		// IDB $_first_time
	static int debounce = 0;		// IDB $_debounce
	int press = 0;
	int speed;
	int frameCount;
	int dx, dz, forward, side, carDist;
	short angle;
	short *v15, *v16;
	int ground, ground2;
	int i;
	int v18, v21, v22, v23found, v25;
	PLAYBACKCAMERA *freeCam;
	int cameraView;
	short v34;
	int prev, next;
	ROUTE_DATA route, pRouteData;
	int vx, vy, vz;
	int savedVx, savedVy, savedVz;
	int adj;
	PLAYBACKCAMERA *change;

	if (quick_replay || AttractMode)
	{
		if ((padd || CameraCnt >= *ReplayParameterPtr) && CameraCnt >= 3)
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
	if (padd < 0 && !debounce) { press = 2; debounce = 1; }
	if ((padd & 0x2000) && !debounce) { press = 1; debounce = 1; }
	if ((padd & 0x1000) && !debounce) { press = 3; debounce = 1; }
	if ((padd & 0x4000) && !debounce) { press = 4; debounce = 1; }
	if ((padd & 0x40) && !debounce)
	{
		if (menuactive)
			press = 5;
		else
			pauseflag = 1;
		FastForward = 0;
		SetFastForward = 0;
		debounce = 1;
	}
	if (!(padd & 0x8000) && !(padd & 0x7040))
		debounce = 0;

	if (EditMode && press != 5)
	{
		speed = (padd & 8) ? 8 : 1;
		if (EditMode == 2)
		{
			if (padd & 0x1000)
			{
				if (gCameraDistance >= 1001)
				{
					gCameraDistance -= 16 * speed;
					gCameraMaxDistance -= 16 * speed;
				}
			}
			if (padd & 0x4000)
			{
				if (gCameraDistance < 4000)
				{
					gCameraDistance += 16 * speed;
					gCameraMaxDistance += 16 * speed;
				}
			}
			if (padd < 0)
				gCameraAngle += 16 * speed;
			if (padd & 0x2000)
				gCameraAngle -= 16 * speed;
			if ((padd & 4) && CameraPos.vy >= -1199)
				CameraPos.vy -= 16 * speed;
			if ((padd & 1) && CameraPos.vy < -80)
				CameraPos.vy += 16 * speed;
			ground = -MapHeight(&camera_position);
			ROADS_GetRouteData(camera_position.vx, camera_position.vz, &route);
			if (GameLevel == 2 || (modelpointers[route.type]->flags2 & 0x100))
			{
				camera_position.vy = CameraPos.vy - car_data[0].location.vy;
				if (camera_position.vy < ground - 450)
				{
					camera_position.vy = ground - 450;
					CameraPos.vy = ground - 450 + car_data[0].location.vy;
				}
			}
			press = 0;
			goto pressed;
		}
		if (EditMode < 3)
		{
			press = 0;
			if (EditMode == 1)
			{
				if (padd & 0x2000)
				{
					frameCount = LastChange->FrameCnt;
					if (frameCount < CameraCnt)
						LastChange->FrameCnt = frameCount + 1;
				}
				if (padd < 0)
				{
					frameCount = LastChange->FrameCnt;
					if (PlaybackCamera[LastChange->prev].FrameCnt < frameCount)
						LastChange->FrameCnt = frameCount - 1;
				}
			}
			goto pressed;
		}
		if (EditMode != 3)
		{
			press = 0;
			if (EditMode == 4)
			{
				if (padd & 0x1000)
				{
					camera_angle.vx += 4 * speed;
					if ((unsigned)(camera_angle.vx - 300) < 0x6D5)
						camera_angle.vx = 300;
				}
				if (padd & 0x4000)
				{
					camera_angle.vx -= 4 * speed;
					if ((unsigned)(camera_angle.vx - 2048) < 0x73D)
						camera_angle.vx = 3900;
				}
				if (padd < 0)
					camera_angle.vy += 4 * speed;
				if (padd & 0x2000)
					camera_angle.vy -= 4 * speed;
				camera_angle.vx &= 0xFFF;
				camera_angle.vz &= 0xFFF;
				camera_angle.vy &= 0xFFF;
			}
			goto pressed;
		}
		dx = car_data[0].location.vx - camera_position.vx;
		dz = car_data[0].location.vz - camera_position.vz;
		forward = 0;
		side = 0;
		savedVx = vx = camera_position.vx;
		savedVz = vz = camera_position.vz;
		savedVy = vy = camera_position.vy;
		carDist = SquareRoot0(dx * dx + dz * dz);
		angle = tracking_car ? (short)ratan2(dz, dx) : camera_angle.vy;
		if ((padd & 0x1000) && (!tracking_car || carDist >= 501))
			forward = -16 * speed;
		if (padd & 0x4000)
			forward = 16 * speed;
		if (padd < 0 && (!tracking_car || carDist >= 501))
			side = -16 * speed;
		if (padd & 0x2000)
			side = 16 * speed;
		if (!tracking_car)
		{
			adj = forward;
			forward = -side;
			side = adj;
		}
		v15 = &rcossin_tbl[2 * (angle & 0xFFF)];
		v16 = &rcossin_tbl[2 * (angle & 0xFFF) + 1];
		camera_position.vx += (side * rcossin_tbl[2 * (angle & 0xFFF)]) >> 12;
		camera_position.vz -= (side * rcossin_tbl[2 * (angle & 0xFFF) + 1]) >> 12;
		camera_position.vx -= (forward * rcossin_tbl[2 * (angle & 0xFFF) + 1]) >> 12;
		camera_position.vz -= (forward * rcossin_tbl[2 * (angle & 0xFFF)]) >> 12;
		if (dist(&car_data[0].location, &camera_position) < 19001)
		{
			if (CameraCollisionCheck())
			{
				camera_position.vy = vy;
				camera_position.vx = vx + ((20 * (side / speed) * *v15) >> 12);
				camera_position.vz = vz - ((20 * (side / speed) * *v16) >> 12);
				camera_position.vx -= (20 * (forward / speed) * *v16) >> 12;
				camera_position.vz -= (20 * (forward / speed) * *v15) >> 12;
				if (CameraCollisionCheck())
				{
					camera_position.vx = vx;
					camera_position.vz = vz;
				}
			}
		}
		else
		{
			camera_position.vx = vx;
			camera_position.vy = vy;
			camera_position.vz = vz;
		}
		ground2 = -MapHeight(&camera_position);
		if (padd & 4)
			camera_position.vy -= 16 * speed;
		if (padd & 1)
			camera_position.vy += 16 * speed;
		if (ground2 - 250 < camera_position.vy)
			camera_position.vy = ground2 - 250;
		if (camera_position.vy < ground2 - 1500)
			camera_position.vy = ground2 - 1500;
		ROADS_GetRouteData(camera_position.vx, camera_position.vz, &pRouteData);
		if ((GameLevel == 2 || (modelpointers[pRouteData.type]->flags2 & 0x100))
			&& camera_position.vy < ground2 - 450)
			camera_position.vy = ground2 - 450;
		press = 0;
		if (cameraview == 1 && !OK_To_Zoom())
			cameraview = 5;
	}
pressed:
	if (press == 2)
	{
		if (--CursorX == 7 && menuactive == 1 && gNoReplaySaveAllowed)
			CursorX = 6;
		v21 = 0;
		freeCam = 0;
		if (CameraCnt >= *ReplayParameterPtr && menuactive == 1 && CursorX == 6)
			goto limit_cursor_x;
		do
		{
			++v21;
			if (PlaybackCamera[v21 - 1].FrameCnt == 100000)
			{
				freeCam = &PlaybackCamera[v21 - 1];
				break;
			}
		}
		while (v21 < 60);
		if (!freeCam && menuactive == 1 && CursorX == 5)
		{
		limit_cursor_x:
			CursorX = 4;
		}
		goto after_navigation;
	}
	if (press >= 3)
	{
		if (press == 3)
		{
			--CursorY;
			if (FirstCamera() && menuactive == 2 && MenuOffset && CursorY == 5)
				CursorY = 3;
		}
		else if (press == 4)
		{
			++CursorY;
			if (FirstCamera() && menuactive == 2 && MenuOffset && CursorY == 4)
				CursorY = 6;
		}
		goto after_navigation;
	}
	if (press == 1)
	{
		v18 = *ReplayParameterPtr;
		++CursorX;
		v23found = 0;
		if (CameraCnt >= v18 && menuactive == 1 && CursorX == 5)
			goto clamp_cursor_x;
		v21 = 0;
		freeCam = 0;
		do
		{
			++v21;
			if (PlaybackCamera[v21 - 1].FrameCnt == 100000)
			{
				freeCam = &PlaybackCamera[v21 - 1];
				break;
			}
		}
		while (v21 < 60);
		if (!freeCam && menuactive == 1)
		{
			if (CursorX == 5)
			{
			clamp_cursor_x:
				CursorX = 6;
			}
		}
		if (CursorX == 7 && menuactive == 1 && gNoReplaySaveAllowed)
			CursorX = 8;
	}
after_navigation:
	if (!debounce && PlayMode == 3)
		pauseflag = 1;
	if (pauseflag)
	{
		if (first_time)
		{
			if (CameraCnt >= *ReplayParameterPtr && (CursorX < 4 || CursorX == 5))
				CursorX = 4;
			menuactive = 1;
		}
		first_time = 0;
		ReplayContinue = 0;
		switch (menuactive)
		{
		case 1:
			frameCount = *ReplayParameterPtr;
			CursorY = 0;
			if (CameraCnt >= frameCount)
			{
				if (CursorX < 4) CursorX = 8;
				if (CursorX >= 9) CursorX = 4;
			}
			else
			{
				if (CursorX < 0) CursorX = 8;
				else if (CursorX >= 9) CursorX = 0;
			}
			switch (CursorX)
			{
			case 0:
				if (press == 5 && CameraCnt < *ReplayParameterPtr)
				{
					pauseflag = 0; ReplayContinue = 1; PlayMode = 0;
					AutoDirect = 0; vblcounter = 0;
				}
				break;
			case 1:
				if (press == 5 && CameraCnt < *ReplayParameterPtr)
				{
					pauseflag = 0; ReplayContinue = 1; PlayMode = 0; AutoDirect = 1;
				}
				break;
			case 2:
				if (press == 5 && CameraCnt < *ReplayParameterPtr)
				{
					ReplayContinue = 1; PlayMode = 1; pauseflag = 0;
					SetFastForward = 3; AutoDirect = 0;
				}
				break;
			case 3:
				if (CameraCnt < *ReplayParameterPtr)
				{
					if (press == 5)
					{
						PlayMode = 2; pauseflag = 0; frame_advance_count = 10; AutoDirect = 0;
					}
					else if (padd & 0x40)
					{
						if (frame_advance_count)
							--frame_advance_count;
						else
						{
							ReplayContinue = 1; pauseflag = 0; PlayMode = 3;
						}
					}
				}
				break;
			case 4:
				if (press == 5)
				{
					game_over = 5;
					pauseflag = 0; PlayMode = 0;
				}
				break;
			case 5:
				if (CameraCnt < *ReplayParameterPtr && press == 5)
				{
					menuactive = 2; MenuOffset = 0; editing_existing_camera = 0; ++CursorY;
				}
				break;
			case 6:
				if (press == 5)
				{
					menuactive = 2; MenuOffset = 40; editing_existing_camera = 1; ++CursorY;
				}
				break;
			case 7:
				if (press == 5)
				{
					SetDispMask(0); SpoolSYNC(); SwapDrawBuffers(); SwapDrawBuffers();
					DrawSync(0);
					LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
					SetupMemCardScreen(1);
					current = MPBuff; last = &MPBuff[1];
					MPBuff[0].primptr = MPBuff[0].primtab;
					MPBuff[1].primptr = MPBuff[1].primtab;
					CallMemoryCard(5, replayBuffer, 0x3E00);
					current = MPBuff; last = &MPBuff[1];
					InitMap(); SpoolSYNC();
				}
				break;
			case 8:
				if (press == 5)
				{
					game_over = 4;
					pauseflag = 0; PlayMode = 0;
				}
				break;
			default:
				return;
			}
			break;
		case 2:
			CursorX = 5;
			switch (CursorY)
			{
			case 0:
				if (MenuOffset)
					CursorX = 6;
				menuactive = 1;
				if (LastChange)
				{
					PLAYBACKCAMERA *lc = LastChange;
					cameraview = lc->cameraview & 7;
					camera_position.vx = lc->position.vx;
					camera_position.vy = lc->position.vy;
					camera_position.vz = lc->position.vz;
					camera_angle.vx = lc->angle.vx;
					camera_angle.vy = lc->angle.vy;
					camera_angle.vz = lc->angle.vz;
					CameraCar = lc->angle.pad;
					gCameraDistance = lc->gCameraDistance;
					gCameraAngle = lc->gCameraAngle;
					gCameraMaxDistance = lc->gCameraMaxDistance;
					tracking_car = (lc->cameraview & 8) != 0;
					CameraPos.vy = lc->CameraPosvy;
				}
				break;
			case 1:
				if (press == 5)
				{
					menuactive = 3; cameraview = 2; CursorX = CursorX + 1;
				}
				break;
			case 2:
				if (press == 5)
				{
					menuactive = 4; gCameraDistance = 1600; gCameraMaxDistance = 1600;
					gCameraAngle = 2048;
					CameraPos.vx = -45; CameraPos.vy = -380; CameraPos.vz = -125;
					cameraview = 0; CursorX = CursorX + 1;
				}
				break;
			case 3:
				if (press == 5)
				{
					if (cameraview == 2)
					{
						camera_position.vy = -(car_data[0].location.vy + 500);
						camera_position.vx = car_data[0].location.vx;
						camera_position.vz = car_data[0].location.vz;
					}
					if (cameraview != 5 && cameraview != 1)
						cameraview = 1;
					menuactive = 5; CursorX = CursorX + 1;
				}
				break;
			case 4:
				if (MenuOffset)
				{
					if (LastChange->prev != 255 && press == 5)
					{
						if (EditMode)
						{
							prev = LastChange->prev;
							if (LastChange->FrameCnt == PlaybackCamera[prev].FrameCnt)
							{
								int before = PlaybackCamera[prev].prev;
								printf("delete\n");
								if (before != 255)
								{
									PlaybackCamera[before].next = PlaybackCamera[LastChange->prev].next;
									LastChange->prev = before;
									PlaybackCamera[prev].FrameCnt = 100000;
								}
							}
							EditMode = 0;
						}
						else
						{
							EditMode = 1;
						}
					}
				}
				else if (press == 5)
				{
					menuactive = 1;
					if (!editing_existing_camera)
					{
						RecordCamera(CameraCnt);
						if (NoMoreCamerasErrorMessage())
							CursorX = 6;
					}
					else
					{
						goto save_existing;
					}
				}
				break;
			case 5:
				if (press == 5)
				{
					CursorX = 6;
					prev = LastChange->prev;
					next = LastChange->next;
					if (prev != 255)
					{
						PlaybackCamera[prev].next = next;
						PlaybackCamera[next].prev = prev;
						LastChange->FrameCnt = 100000;
						setCamera(&PlaybackCamera[prev]);
						LastChange = &PlaybackCamera[prev];
					}
					if (FirstCamera)
						CursorY = 6;
				}
				break;
			case 6:
				if (press == 5)
				{
					CursorX = 6;
					menuactive = 1;
					if (!editing_existing_camera)
					{
						RecordCamera(CameraCnt);
					}
					else
					{
					save_existing:
						ThisChange = LastChange;
						LastChange->cameraview = cameraview & 7 | (8 * tracking_car);
						change = ThisChange;
						change->angle.pad = (char)CameraCar;
						change->gCameraMaxDistance = gCameraMaxDistance;
						change->gCameraAngle = gCameraAngle;
						change->gCameraDistance = gCameraDistance;
						change->position.vx = camera_position.vx;
						change->position.vy = camera_position.vy;
						change->position.vz = camera_position.vz;
						change->angle.vx = camera_angle.vx;
						change->angle.vy = camera_angle.vy;
						change->angle.vz = camera_angle.vz;
						change->CameraPosvy = CameraPos.vy;
					}
				}
				break;
			default:
				break;
			}
			if (MenuOffset)
			{
				if (CursorY >= 7) CursorY = 6;
			}
			else if (CursorY >= 5)
			{
				CursorY = 4;
			}
			break;
		case 3:
			CursorY = 1;
			if (CursorX == 5)
				menuactive = 2;
			else if (CursorX == 6 && press == 5)
				CameraCar = SelectCameraCar(CameraCar);
			if (CursorX >= 7) CursorX = 6;
			break;
		case 4:
			CursorY = 2;
			if (CursorX == 5)
				menuactive = 2;
			else if (CursorX == 6 && press == 5)
			{
				EditMode = EditMode ? 0 : 2;
			}
			if (CursorX >= 7) CursorX = 6;
			break;
		case 5:
			CursorY = 3;
			switch (CursorX)
			{
			case 5:
				menuactive = 2;
				break;
			case 6:
				if (press == 5)
				{
					if (EditMode)
						EditMode = 0;
					else
						EditMode = 3;
				}
				break;
			case 7:
				if (press == 5)
					tracking_car = 1;
				break;
			case 8:
				if (press == 5)
				{
					tracking_car = 0;
					if (EditMode)
						EditMode = 0;
					else
						EditMode = 4;
				}
				break;
			case 9:
				if (tracking_car && press == 5)
					cameraview = (cameraview == 1) ? 5 : 1;
				break;
			default:
				break;
			}
			if (tracking_car && OK_To_Zoom())
			{
				if (CursorX >= 9) CursorX = 9;
			}
			else if (CursorX >= 8)
			{
				CursorX = 8;
			}
			break;
		default:
			return;
		}
	}
	else
	{
		first_time = 1;
		menuactive = 0;
		pauseflag = PlayMode == 2;
	}
}

// [0x5B784] [D]
SXYPAIR *DoAutoDirect(void)
{
	unsigned char view;
	int car;
	int height;
	int ground;
	int mapValue;
	SXYPAIR *result;

	if ((quick_replay || AutoDirect) && !gStopPadReads)
	{
		tracking_car = 1;
		if (TimeToWay == way_distance / 2 + 15
			&& PlayerWayRecordPtr->x != 0x7FFF && PlayerWayRecordPtr->y != 0x7FFF)
		{
			switch (rand() & 7)
			{
			case 0:
				cameraview = 0;
				gCameraAngle = rand() & 0xFFF;
				CameraPos.vy = -(rand() + 100);
				gCameraDistance = (rand() & 0x7E7) + 1000;
				gCameraMaxDistance = gCameraDistance;
				break;
			case 1:
			case 2:
				view = 1;
				goto set_view;
			case 3:
			case 4:
				car = SelectCameraCar(0);
				if (car)
				{
					CameraCar = car;
					view = 2;
				}
				else
				{
					view = 1;
				}
				goto set_view;
			case 5:
				CameraCar = SelectCameraCar(CameraCar);
				view = 2;
				goto set_view;
			case 6:
			case 7:
				view = 5;
			set_view:
				cameraview = view;
				break;
			}
			if (*ReplayParameterPtr >= CameraCnt + way_distance)
			{
				camera_position.vx = PlayerWayRecordPtr->x << 10;
				camera_position.vz = PlayerWayRecordPtr->y << 10;
			}
			else
			{
				cameraview = 0;
				CameraCar = 0;
			}
			if (GameLevel == 2)
			{
				camera_position.vy = -200;
			}
			else
			{
				height = MapHeight(&camera_position);
				camera_position.vy = -70 - height - (rand() & 0x3FF);
			}
			ground = -MapHeight(&car_data[CameraCar].location);
			if (ground < camera_position.vy)
				camera_position.vy = ground - 100;
			cammapht2 = -MapHeight(&camera_position);
			if (cammapht2 < camera_position.vy)
				camera_position.vy = cammapht2 - 100;
			MapHeight(&camera_position);
			if (savemapinfo)
				mapstuff = *savemapinfo;
			if (!valid_region(PlayerWayRecordPtr->x << 10, PlayerWayRecordPtr->y << 10)
				|| (cameraview != 2 && cameraview != 0 && savemapinfo && (*savemapinfo & 0x3C000000) == 0x3C000000)
				|| CameraCollisionCheck())
			{
				view = rand() & 2;
				cameraview = view;
				if (!view)
				{
					gCameraAngle = rand() & 0xFFF;
					CameraPos.vy = -(rand() + 100);
					gCameraDistance = (rand() & 0x7E7) + 1000;
					gCameraMaxDistance = gCameraDistance;
				}
				CameraCar = 0;
			}
			if (NoMoreCamerasErrorMessage())
			{
				cameraview = 0;
				gCameraAngle = rand() & 0xFFF;
				CameraPos.vy = -(rand() + 100);
				gCameraDistance = (rand() & 0x7E7) + 1000;
				gCameraMaxDistance = gCameraDistance;
			}
			else
			{
				RecordCamera(CameraCnt);
			}
			PlayerWayRecordPtr->x = 0x7FFF;
			PlayerWayRecordPtr->y = 0x7FFF;
		}
	}
	result = TimeToWay - 1;
	if (TimeToWay)
		--TimeToWay;
	else
	{
		result = PlayerWayRecordPtr + 1;
		TimeToWay = way_distance;
		++PlayerWayRecordPtr;
	}
	return result;
}

// [0x5BC04] [D]
int SelectCameraCar(int current)
{
	int carIndex;
	int i;
	CAR_DATA *car;
	int v5;
	int dx, dz;

	carIndex = current + 1;
	if (current >= 25)
		return 0;
	car = &car_data[carIndex];
	v5 = 80 * carIndex - 80;
	for (i = 0; i < 24; i++)
	{
		if (*((unsigned char *)&civilian_ai_data[0].ctrlState + v5) == 4)
		{
			dx = car_data[0].location.vx - car->location.vx;
			dz = car_data[0].location.vz - car->location.vz;
			if (dx < 0) dx = -dx;
			if (dz < 0) dz = -dz;
			if (dx < 8000 && dz < 8000)
				return carIndex;
		}
		if (carIndex >= 25)
			return 0;
		++car;
		v5 += 80;
		++carIndex;
	}
	return 0;
}

// [0x5BCE0] [D]
int InvalidCamera(int carNum)
{
	int result;
	CAR_DATA *car;
	int close;

	result = 0;
	if (!cameraview)
		return result;
	if (cameraview == 2)
	{
		if (!carNum)
			return 0;
		if (!HIBYTE(felonyData.reoccurrenceDelay[20 * carNum + 3].current))
		{
			CameraCar = 0;
			CameraPos.vy = -300;
			return 1;
		}
	}
	car = (ReplayMode == 3) ? &car_data[23] : car_data;
	close = Long2DDistance(&car->location, &camera_position) < 22001;
	result = 1;
	if (close)
	{
		if (valid_region(camera_position.vx, camera_position.vz))
			return 0;
		result = 1;
		cameraview = 2;
	}
	else
	{
		cameraview = 0;
		CameraPos.vy = -300;
	}
	CameraCar = 0;
	return result;
}

// [0x5BDF8] [D]
int valid_region(int x, int z)
{
	int v2;
	int v3, v4, v6;
	int result;

	v2 = RoadMapUnitZMid + 750 - z;
	v3 = (x + RoadMapUnitXMid) / 1500;
	v4 = v2 / 1500;
	if (v3 < 0)
		return 0;
	result = 0;
	if (v3 < RoadMapWidth && v4 >= 0)
	{
		if (v4 < RoadMapHeight)
		{
			v6 = (regions_down - v4 / 60) * road_region_size + v3 / 60;
			if (v6 == regions_unpacked[0])
				return v6 + 1;
			result = v6 + 1;
			if (v6 != regions_unpacked[1] && v6 != regions_unpacked[2])
			{
				result = 0;
				if (v6 == regions_unpacked[3])
					return v6 + 1;
			}
		}
	}
	return result;
}

// [0x5C458] [D]
int dist(VECTOR *pos1, VECTOR *pos2)
{
	int dz = pos1->vz - pos2->vz;

	return 16 * SquareRoot0((pos1->vx - pos2->vx) / 16 * ((pos1->vx - pos2->vx) / 16)
		+ dz / 16 * (dz / 16));
}

// [0x5C5B0] [D]
int NoMoreCamerasErrorMessage(void)
{
	PLAYBACKCAMERA *cam;
	int i;
	int flash;

	cam = PlaybackCamera;
	for (i = 1; ; i++)
	{
		if (cam->FrameCnt == 100000)
			break;
		++cam;
		if (i >= 60)
			return 0;
	}
	flash = FrameCnt & 0x1F;
	if ((FrameCnt & 0x1F) >= 0x10)
		flash = 32 - (FrameCnt & 0x1F);
	SetTextColour((unsigned char)(8 * flash), 0, 0);
	return 1;
}

// [0x5C660] [D]
int FirstCamera(void)
{
	if (!LastChange)
		return 1;
	return LastChange->prev == 255;
}
