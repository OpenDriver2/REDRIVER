#include "driver.h"
/* IDA folder: GAME\REPLAYS.C, addresses 0x1A94C-0x5C5B0.
   Driver 1 PSX - pad recording and playback, pings, camera recording and replay loading.
   The camera playback and the replay menu are in director.c. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
#include "game/draw2d.h"		/* [A] psx-pc: D2_SetHud */

/* The replay block in replay_buffer, laid out by InitPadRecording. */
#define REPLAY_STREAM0_OFS		0x0000	/* stream 0: the player pads */
#define REPLAY_STREAM2_OFS		0x0BB8	/* stream 2 */
#define REPLAY_STREAM1_OFS		0x1770	/* stream 1: the chase car pads, loaded from REPLAY.BLK */
#define REPLAY_PINGS_OFS		0x2328	/* PingBuffer: MAX_REPLAY_PINGS PING_RECORDs */
#define REPLAY_PARAMS_OFS		0x2968	/* ReplayParameterPtr: REPLAY_PARAMS */
#define REPLAY_WAYPOINTS_OFS	0x297C	/* PlayerWayRecordPtr: MAX_PLAYER_WAYPOINTS SXYPAIRs */
#define REPLAY_CAMERAS_OFS		0x2BD4	/* PlaybackCamera */
#define REPLAY_END_OFS			0x3444

/* PADRECORDs per stream (the stream end only stops the recording). */
#define REPLAY_PADS				3000
#define REPLAY_PADS_CHASE		2000	/* ReplayMode 3 and 8 */
#define REPLAY_PADS_RECORD		1000	/* ReplayMode 6 and 7, overwritten at once */

#define MAX_REPLAY_PINGS		400
#define MAX_PLAYER_WAYPOINTS	150
#define WAYPOINT_FIRST_DELAY	150		/* frames before the first waypoint */
#define WAYPOINT_SPACING		100		/* frames between waypoints */
#define WAYPOINT_SPACING_CHASE	150		/* ReplayMode 7 and 8 */
#define WAYPOINT_SHIFT			10		/* waypoints are kept in 1024 unit steps */
#define WAYPOINT_CAMERA_FRAME	90		/* TrainingAutoDirect places the camera at this TimeToWay */
#define WAYPOINT_CAMERA_HEIGHT	(-1000)
#define PING_END_MARGIN			20		/* no pings in the last frames of the recording */

/* A PADRECORD keeps the pad high byte (with the steer index in bits 0-3) in pad, the low byte
   in analogue, and run repeats of it. */
#define PAD_RECORD_MASK			0xA0FC	/* the pad bits a replay keeps */
#define PAD_STEER_SHIFT			8
#define PAD_STEER_MASK			0xF
#define STEER_INDEX_CENTRE		8
#define STEER_DEAD_ZONE			45		/* steer within +-45 is recorded as the centre */
#define STEER_INDEX_STEP		12
#define PAD_RECORD_MAX_RUN		143
#define PAD_TYPE_ANALOGUE		2

/* ReplayMode values. */
#define REPLAY_PLAY_CHASE		3		/* a chase car plays back from REPLAY.BLK */
#define REPLAY_RECORD_CHASE		6		/* debug command 10: records car 23 */
#define REPLAY_RECORD_TRAINING	7		/* ... on the training levels 2 and 6 */
#define REPLAY_PLAY_TRAINING	8		/* the training chase car */

#define REPLAY_BLOCK_MISSIONS	20		/* REPLAY.BLK: 20 chases per mission in replayBlockIndices */
#define REPLAY_BLOCK_END		0xFF
#define REPLAY_BLOCK_INDEX_SIZE	1600	/* the offset table at the start of REPLAY.BLK */
#define ATTRACT_REPLAYS			3		/* attract1.r, attract2.r; the count wraps to 1 */

/* Data owned by this file: the IDB types and initial values, in address order. */
/* The steer of a recorded steer index: 1-7 left, 9-15 right, 0 and 8 centre. */
char _AnalogueUnpack[16] = { 0, -51, -63, -75, -87, -99, -111, -123,
							0, 51, 63, 75, 87, 99, 111, 123 };	/* 0x8B6C8 */
/* The missions with chases in REPLAY.BLK, ended by 0xFF. */
unsigned char replayBlockIndices[20] =
{
	7, 12, 25, 28, 36, 41, 110, 111, 112, 113,
	114, 115, 116, 117, 170, 171, 172, 173, REPLAY_BLOCK_END, 0
};										/* 0x8B6D8 */
char _ChaseCarType = 2;					/* 0x967BF */
unsigned char ReplayMode;				/* 0x96898 */
char padRecordingActive[4];				/* 0x96DA0 */
void *PingBuffer;						/* 0x96DC8 */
int PingBufferPos;						/* 0x96DCC */
static int replays_unused_96DD0;		/* 0x96DD0: never read */
static int replays_unused_96DD4;		/* 0x96DD4: never read */
int ClearCameras;						/* 0x96DD8 */
int ReplaySize;							/* 0x96DDC */
int gChaseStreamSize;					/* 0x96DE0 */
int gAttractReplay = 2;					/* 0x96DE4 */
PLAYBACKCAMERA *PlaybackCamera;			/* 0x97608 */
int dword_97614;						/* 0x97614 */
int menuactive;							/* 0x9761C */
int way_distance;						/* 0x97620 */
int TimeToWay;							/* 0x9762C */
short PlayerWaypoints;					/* 0x97634 */
// NOTE: guess; the unread word at 0x97638 lies between PlayerWaypoints and glaunch.c's
// quick_replay (0x9763C).
static int replays_unused_97638;		/* 0x97638: never read */
int AutoDirect;							/* 0x97648 */
unsigned char playbackrun[3];			/* 0x97654 */
SXYPAIR *PlayerWayRecordPtr;			/* 0x9765C */
char CameraChanged;						/* 0x97660 */
int maxpad;								/* 0x97664 */
PADRECORD *gChaseStreamStart;			/* 0x9766C */
char *replayBuffer;						/* 0x97670 */
PADRECORD *ReplayStreams[3];			/* 0xBEED4 */
PADRECORD *PadRecordBufferEnd[3];		/* 0xBEEE0 */
// NOTE: guess; the 1024 unread bytes at 0xBEEEC lie between PadRecordBufferEnd and text.c's
// fontinfo (0xBF2EC).
static int replays_unused_BEEEC[256];	/* 0xBEEEC: never read */

// [A]
// The pad of a packed PADRECORD value, as cjpPlay and cjpRecord return it.
static void UnpackPad(unsigned int packed, unsigned int *ppad, char *psteer, char *ptype)
{
	int steer;

	steer = (packed >> PAD_STEER_SHIFT) & PAD_STEER_MASK;
	if (steer != 0)
	{
		*psteer = _AnalogueUnpack[steer];
		*ptype = PAD_TYPE_ANALOGUE;
	}
	else
	{
		*psteer = 0;
		*ptype = 0;
	}
	*ppad = packed & PAD_RECORD_MASK;
}

// [0x1A94C] [D]
// Steps the physics of the active traffic cars (levels 2 and 6 have no ControlAI).
void ControlCars(void)
{
	CAR_DATA *cp;
	CIV_STATE *ai;
	int slot;

	cp = &car_data[1];
	ai = civilian_ai_data;
	for (slot = 0; slot < MAX_CIV_CARS; slot++, cp++, ai++)
	{
		if (ai->ctrlState != 0)
			StepCarPhysics(cp, 0);
	}
}

// [0x244B8] [D]
// Puts the recorded chase car in slot 23 at the start in the replay parameters.
int InitMissionReplay(void)
{
	if (gDoTraining != 0)
		_ChaseCarType = 0;
	InitCar(MISSION_CAR_ID, &ReplayParameterPtr[1], (short)ReplayParameterPtr[4], _ChaseCarType, 4);
	TheRecordingCar = MISSION_CAR_ID;
	PlayerCar = 0;
	gMissionReplaying = 1;
	gMissionRecording = 0;
	DamageBar.active = 1;
	return RestoreGameFlags();
}

// [0x25F48] [D]
// Restarts a training lesson after its demo, without GameInit.
int InitTrainingReplay(void)
{
	InitialiseAI();
	TheRecordingCar = 0;
	InitGameVariables();
	ReplayMode = REPLAY_PLAY_TRAINING;
	InitPadRecording();
	InitMissionReplay();
	InitPlayerCarPosition();
	InitialiseCarHandling();
	InitTrainingMode();
	if (GameLevel == 2)
		InitInterview();
	if (gKeepReplayCameras != 0)
		return FindNextChange(CameraCnt);
	return DeleteAllCameras();
}

// [0x58814] [D]
void InitPadRecording(void)
{
	int i;

	menuactive = 1;
	padRecordingActive[0] = 1;
	replayBuffer = replay_buffer;
	dword_97614 = 0;
	ReplayStreams[0] = (PADRECORD *)(replay_buffer + REPLAY_STREAM0_OFS);
	// NOTE: the original stores 1000 for ReplayMode 6/7 and overwrites it at once.
	if ((unsigned)(ReplayMode - REPLAY_RECORD_CHASE) < 2)
		maxpad = REPLAY_PADS_RECORD;
	if (ReplayMode == REPLAY_PLAY_CHASE || ReplayMode == REPLAY_PLAY_TRAINING)
		maxpad = REPLAY_PADS_CHASE;
	else
		maxpad = REPLAY_PADS;
	ReplayStreams[1] = (PADRECORD *)(replay_buffer + REPLAY_STREAM1_OFS);
	gChaseStreamStart = ReplayStreams[1];
	ReplayStreams[2] = (PADRECORD *)(replay_buffer + REPLAY_STREAM2_OFS);
	// NOTE: the end is maxpad PADRECORDs after the start, so stream 0 and 2 may run into the
	// next stream as in the original.
	for (i = 0; i < 3; i++)
	{
		PadRecordBufferEnd[i] = ReplayStreams[i] + maxpad;
		playbackrun[i] = 0;
	}
	PingBuffer = replay_buffer + REPLAY_PINGS_OFS;
	ReplayParameterPtr = (int *)(replay_buffer + REPLAY_PARAMS_OFS);
	PlayerWayRecordPtr = (SXYPAIR *)(replay_buffer + REPLAY_WAYPOINTS_OFS);
	PlaybackCamera = (PLAYBACKCAMERA *)(replay_buffer + REPLAY_CAMERAS_OFS);
	PingBufferPos = 0;
	PlayMode = 0;
	gChaseStreamSize = (char *)PlaybackCamera - (char *)ReplayStreams[1];
	ReplaySize = (replay_buffer + REPLAY_END_OFS) - replayBuffer;
	CameraChanged = NoPlayerControl != 0;
	ClearCameras = 0;
	EditMode = 0;
	TimeToWay = WAYPOINT_FIRST_DELAY;
	PlayerWaypoints = 0;
	AutoDirect = 0;
	CursorX = 0;
	if ((unsigned)(ReplayMode - REPLAY_RECORD_TRAINING) < 2)
		way_distance = WAYPOINT_SPACING_CHASE;
	else
		way_distance = WAYPOINT_SPACING;
	for (i = MAX_REPLAY_ICONS - 1; i >= 0; i--)
		GreyIcons[i] = 0;
	LastChange = NULL;
}

// [0x589B4] [D]
// Records a car pinged in at this frame; a PING_RECORD is {short frame; char cookie; char carId}.
int StorePingInfo(char carId, char cookie)
{
	char *entry;

	entry = (char *)PingBuffer + 4 * PingBufferPos;
	if (PingBuffer == NULL)
		return 4 * PingBufferPos;
	if (PingBufferPos >= MAX_REPLAY_PINGS)
		return 0;
	entry[3] = carId;
	entry[2] = cookie;
	*(short *)entry = CameraCnt;
	PingBufferPos++;
	return PingBufferPos;
}

// [0x58A00] [D]
// The car recorded to ping in at this frame, or 255.
int GetPingInfo(int pingPoint, int *cookie)
{
	unsigned char *entry;

	entry = (unsigned char *)PingBuffer + 4 * PingBufferPos;
	if (PingBuffer == NULL || PingBufferPos >= MAX_REPLAY_PINGS)
		return 255;
	if (CameraCnt + PING_END_MARGIN >= *ReplayParameterPtr)
		return 255;
	if ((CameraCnt & 0xFFFF) < *(short *)entry)
		return 255;
	*cookie = entry[2];
	PingBufferPos++;
	return entry[3];
}

// [0x58B2C] [D]
// Adds a camera change at this frame when the camera differs from the last one.
void RecordCamera(int frameCount)
{
	PLAYBACKCAMERA *camera;
	int view;

	view = (cameraview & 7) | (tracking_car << 3);
	if (LastChange == NULL
		|| LastChange->cameraview != view
		|| LastChange->angle.pad != CameraCar
		|| cameraview == 1
		|| (cameraview & 7) == 5
		|| LastChange->gCameraDistance != gCameraDistance
		|| LastChange->gCameraMaxDistance != gCameraMaxDistance
		|| LastChange->gCameraAngle != gCameraAngle
		|| LastChange->CameraPosvy != CameraPos.vy)
	{
		camera = FindFreeCamera();
		if (camera != NULL)
		{
			if (frameCount == 0)
			{
				ThisChange = PlaybackCamera;
			}
			else if (ThisChange == NULL || frameCount != ThisChange->FrameCnt)
			{
				camera->next = LastChange->next;
				camera->prev = LastChange->idx;
				LastChange->next = camera->idx;
				PlaybackCamera[camera->next].prev = camera->idx;
				ThisChange = camera;
			}
			ThisChange->cameraview = view;
			ThisChange->position.vx = camera_position.vx;
			ThisChange->position.vy = camera_position.vy;
			ThisChange->position.vz = camera_position.vz;
			ThisChange->angle.vx = camera_angle.vx;
			ThisChange->angle.vy = camera_angle.vy;
			ThisChange->angle.vz = camera_angle.vz;
			ThisChange->FrameCnt = frameCount;
			ThisChange->gCameraDistance = gCameraDistance;
			ThisChange->gCameraMaxDistance = gCameraMaxDistance;
			ThisChange->gCameraAngle = gCameraAngle;
			ThisChange->angle.pad = CameraCar;
			ThisChange->CameraPosvy = CameraPos.vy;
			LastChange = ThisChange;
		}
	}
	FindNextChange(frameCount);
}

// [0x595B0] [D]
int LoadAttractReplay(void)
{
	char name[128];

	if (gDoCredits == 1)
	{
		sprintf(name, "replays\\credits.r");
	}
	else
	{
		sprintf(name, "replays\\attract%d.r", gAttractReplay);
		if (++gAttractReplay >= ATTRACT_REPLAYS)
			gAttractReplay = 1;
	}
	return Loadfile(name, replayBuffer);
}

// [0x59638] [D]
int LoadChaseReplay(int missionId, int chaseNumber)
{
	return LoadReplayFromBlock(missionId, chaseNumber);
}

// [0x5BF2C] [D]
// The next recorded pad of a stream.
void cjpPlay(int stream, unsigned int *ppad, char *psteer, char *ptype)
{
	PADRECORD *pr;
	unsigned int packed;

	pr = ReplayStreams[stream];
	packed = (pr->pad << 8) | (unsigned char)pr->analogue;
	if (playbackrun[stream] < pr->run)
	{
		playbackrun[stream]++;
	}
	else
	{
		ReplayStreams[stream] = pr + 1;
		playbackrun[stream] = 0;
	}
	UnpackPad(packed, ppad, psteer, ptype);
}

// [0x5BFF0] [D]
// Records the pad of a stream and a player waypoint every way_distance frames, and returns the
// pad as it will be played back.
void cjpRecord(int stream, unsigned int *ppad, char *psteer, char *ptype)
{
	CAR_DATA *cp;
	PADRECORD *pr;
	unsigned int packed;
	int steer;
	int index;
	int ok;

	steer = *psteer;
	if (TimeToWay != 0)
	{
		TimeToWay--;
	}
	else if (PlayerWaypoints < MAX_PLAYER_WAYPOINTS)
	{
		cp = &car_data[PlayerCar];
		PlayerWaypoints++;
		// the original's shift with the negative fix-up is this division (rounds towards zero)
		PlayerWayRecordPtr->x = (cp->location.vx + 512) / (1 << WAYPOINT_SHIFT);
		PlayerWayRecordPtr->y = (cp->location.vz + 512) / (1 << WAYPOINT_SHIFT);
		PlayerWayRecordPtr++;
		TimeToWay = way_distance;
	}

	if ((*ptype & PAD_TYPE_ANALOGUE) == 0)
		index = 0;
	else if (steer < -STEER_DEAD_ZONE)
		index = (-steer - STEER_DEAD_ZONE) / STEER_INDEX_STEP + 1;
	else if (steer <= STEER_DEAD_ZONE)
		index = STEER_INDEX_CENTRE;
	else
		index = (steer - STEER_DEAD_ZONE) / STEER_INDEX_STEP + STEER_INDEX_CENTRE + 1;
	packed = (*ppad & PAD_RECORD_MASK) | ((index & PAD_STEER_MASK) << PAD_STEER_SHIFT);

	pr = ReplayStreams[stream];
	ok = 0;
	if (pr + 1 < PadRecordBufferEnd[stream])
	{
		if (CameraCnt == 0)
		{
			pr->pad = packed >> 8;
		}
		else if (pr->pad == ((packed >> 8) & 0xFF) && (unsigned char)pr->analogue == (packed & 0xFF)
			&& pr->run != PAD_RECORD_MAX_RUN)
		{
			pr->run++;
			ok = 1;
		}
		else
		{
			ReplayStreams[stream] = pr + 1;
			pr[1].pad = packed >> 8;
		}
		if (ok == 0)
		{
			ReplayStreams[stream]->analogue = packed;
			ReplayStreams[stream]->run = 0;
			ok = 1;
		}
	}

	if (ok != 0)
	{
		if (NoPlayerControl == 0)
		{
			ClearCameras = 1;
			if (ReplayMode != REPLAY_PLAY_CHASE && ReplayMode != REPLAY_PLAY_TRAINING && GameType != GT_DIRTTRACK)
				*ReplayParameterPtr = CameraCnt;
		}
	}
	else
	{
		// [A] psx-pc: on the 640 x 480 of the PC HUD. NOTE: guess: the place, above the status text of
		// the mission and the timer at the bottom left; the PC has no such text
		D2_SetHud(D2_HUD_LEFT);
		PrintString(gLanguageStrings[GTXT_OutOfTape], 16, 376);
		D2_SetHud(D2_HUD_OFF);
	}
	UnpackPad(packed, ppad, psteer, ptype);
}

// [0x5C318] [D]
// Loads a chase of a mission from REPLAY.BLK into stream 1.
int LoadReplayFromBlock(int missionId, int chaseNumber)
{
	int index;

	for (index = 0; replayBlockIndices[index] != REPLAY_BLOCK_END; index++)
	{
		if (replayBlockIndices[index] == missionId)
			break;
	}
	if (replayBlockIndices[index] == REPLAY_BLOCK_END)
		return 0;
	if (LoadIndexedFileBlock("REPLAYS\\REPLAY.BLK", REPLAY_BLOCK_MISSIONS * index + chaseNumber,
			(char *)_primTab1, gChaseStreamSize) == 0)
		return 0;
	memcpy(gChaseStreamStart, _primTab1, gChaseStreamSize);
	return 1;
}

// [0x5C3D0] [D]
// Loads block blockIndex of a file starting with an offset table (-1: no block).
int LoadIndexedFileBlock(char *filename, int blockIndex, char *buffer, int blockSize)
{
	int offset;

	LoadfileSeg(filename, buffer, 0, REPLAY_BLOCK_INDEX_SIZE);
	offset = ((int *)buffer)[blockIndex];
	if (offset == -1)
		return 0;
	LoadfileSeg(filename, buffer, offset, blockSize);
	return 1;
}

// [0x5C4C8] [D]
// The training camera: every way_distance frames a fixed camera at the next player waypoint.
SXYPAIR *TrainingAutoDirect(void)
{
	SXYPAIR *result;

	if (TimeToWay == WAYPOINT_CAMERA_FRAME)
	{
		tracking_car = 1;
		cameraview = 1;
		if (CameraCnt + way_distance >= *ReplayParameterPtr)
		{
			camera_position.vx = car_data[MISSION_CAR_ID].location.vx;
			camera_position.vz = car_data[MISSION_CAR_ID].location.vz;
		}
		else
		{
			camera_position.vx = PlayerWayRecordPtr->x << WAYPOINT_SHIFT;
			camera_position.vz = PlayerWayRecordPtr->y << WAYPOINT_SHIFT;
		}
		camera_position.vy = WAYPOINT_CAMERA_HEIGHT;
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
