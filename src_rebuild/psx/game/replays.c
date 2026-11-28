#include "driver.h"
/* IDA folder: GAME\REPLAYS.C, addresses 0x1A94C-0x5C548.
   Driver 1 PSX - pad recording, pings, camera recording and replay loading.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: file-local layouts from the IDB. */
extern int gReplaySize;					/* 0x? */



/* Global state owned by GAME\REPLAYS.C, in address order. */
char _AnalogueUnpack[16] = { 0, -51, -63, -75, -87, -99, -111, -123,
                             0, 51, 63, 75, 87, 99, 111, 123 };	/* 0x8B6C8, IDA name _AnalogueUnpack */
static char replayBlockIndices[20] =
{
	7, 12, 25, 28, 36, 41, 110, 111, 112, 113,
	114, 115, 116, 117, -86, -85, -84, -83, -82, -81
};										/* 0x8B6D8 */
static char _ChaseCarType = 2;			/* 0x967BF, IDA name _ChaseCarType */
int gAttractReplay;						/* 0x96DE4 */
static int PlayMode;					/* 0x97618 */
static int menuactive;					/* 0x9761C */
static int way_distance;				/* 0x97620 */
static int CursorX;						/* 0x97624 */
static int TimeToWay;					/* 0x9762C */
static short PlayerWaypoints;			/* 0x97634 */
static int AutoDirect;					/* 0x97648 */
static unsigned char playbackrun[3];	/* 0x97654 */
static PLAYBACKCAMERA *PlaybackCamera;	/* 0x97608 */
static int dword_97614;					/* 0x97614 */
static char *PingBuffer;				/* 0x? */
static int PingBufferPos;				/* 0x? */
static char CameraChanged;				/* 0x97660 */
static int maxpad;						/* 0x97664 */
static PADRECORD *gChaseStreamStart;	/* 0x9766C */
static SXYPAIR *PlayerWayRecordPtr;		/* 0x9765C */
static PADRECORD *PadRecordBufferEnd[3];	/* 0xBEEE0 */
char GreyIcons[24];				/* 0xBEEBC */
static PLAYBACKCAMERA *LastChange;		/* 0x? */
static PLAYBACKCAMERA *ThisChange;		/* 0x? */
static int gChaseStreamSize;			/* 0x? */

extern char unk_1AB774[];
extern char unk_1AC32C[];
extern char unk_1ACEE4[];
extern char unk_1AD524[];
extern char unk_1AD538[];
extern char unk_1AD790[];
extern char unk_1AE000[];

// [0x1A94C] [D]
void ControlCars(void)
{
	int slot;

	for ( slot = 0; slot < 22; ++slot )
	{
		if ( civilian_ai_data[slot][1] != 0 )
			StepCarPhysics(car_data[slot + 1], 0);
	}
}

// [0x244B8] [D]
int InitMissionReplay(void)
{
	if ( gDoTraining != 0 )
		_ChaseCarType = 0;
	InitCar(23, ReplayParameterPtr + 1, *(ReplayParameterPtr + 8), _ChaseCarType, 4);
	TheRecordingCar = 23;
	PlayerCar = 0;
	gMissionReplaying = 1;
	gMissionRecording = 0;
	DamageBar.active = 1;
	return RestoreGameFlags();
}

// [0x25F48] [D]
int InitTrainingReplay(void)
{
	InitialiseAI();
	TheRecordingCar = 0;
	InitGameVariables();
	ReplayMode = 8;
	InitPadRecording();
	if ( gDoTraining != 0 )
		_ChaseCarType = 0;
	InitCar(23, ReplayParameterPtr + 1, *(ReplayParameterPtr + 8), _ChaseCarType, 4);
	TheRecordingCar = 23;
	PlayerCar = 0;
	gMissionReplaying = 1;
	gMissionRecording = 0;
	DamageBar.active = 1;
	RestoreGameFlags();
	InitPlayerCarPosition();
	InitialiseCarHandling();
	InitTrainingMode();
	if ( GameLevel == 2 )
		InitInterview();
	if ( gKeepReplayCameras != 0 )
		return FindNextChange(CameraCnt);
	return DeleteAllCameras();
}

// [0x58814] [D]
void InitPadRecording(void)
{
	int v0;
	int i;
	PADRECORD **end;
	PADRECORD **stream;

	menuactive = 1;
	padRecordingActive[0] = 1;
	replayBuffer = replay_buffer;
	dword_97614 = 0;
	ReplayStreams[0] = replay_buffer;
	if ( ReplayMode - 6 < 2 )
		maxpad = 1000;
	v0 = 3000;
	if ( ReplayMode == 3 || ReplayMode == 8 )
		v0 = 2000;
	maxpad = v0;
	i = 0;
	end = PadRecordBufferEnd;
	stream = (PADRECORD **)ReplayStreams;
	ReplayStreams[1] = unk_1AC32C;
	gChaseStreamStart = (PADRECORD *)unk_1AC32C;
	ReplayStreams[2] = unk_1AB774;
	do
	{
		PADRECORD *record = *stream++;
		*end++ = record + 3 * maxpad;
		playbackrun[i++] = 0;
	}
	while ( i < 3 );
	PingBuffer = unk_1ACEE4;
	ReplayParameterPtr = (int *)unk_1AD524;
	PlayerWayRecordPtr = (SXYPAIR *)unk_1AD538;
	PlaybackCamera = (PLAYBACKCAMERA *)unk_1AD790;
	PingBufferPos = 0;
	PlayMode = 0;
	gChaseStreamSize = unk_1AD790 - (char *)ReplayStreams[1];
	gReplaySize = unk_1AE000 - replayBuffer;
	CameraChanged = NoPlayerControl != 0;
	ClearCameras = 0;
	EditMode = 0;
	TimeToWay = 150;
	PlayerWaypoints = 0;
	AutoDirect = 0;
	CursorX = 0;
	i = 23;
	way_distance = (ReplayMode - 7 < 2) ? 150 : 100;
	{
		char *icon = GreyIcons + 23;
		do
		{
			*icon = 0;
			--i;
			--icon;
		}
		while ( i >= 0 );
	}
	LastChange = 0;
}

// [0x589B4] [D]
int StorePingInfo(char carId, char cookie)
{
	char *entry;
	short frame;

	entry = (char *)PingBuffer + 4 * PingBufferPos;
	if ( PingBuffer == 0 )
		return 4 * PingBufferPos;
	if ( PingBufferPos >= 0x190 )
		return 0;
	frame = CameraCnt;
	entry[3] = carId;
	entry[2] = cookie;
	*entry = frame;
	PingBufferPos = PingBufferPos + 1;
	return PingBufferPos;
}

// [0x58A00] [D]
int GetPingInfo(int pingPoint, int *cookie)
{
	char *entry;

	entry = (char *)PingBuffer + 4 * PingBufferPos;
	if ( PingBuffer == 0 )
		return 255;
	if ( PingBufferPos >= 0x190 )
		return 255;
	if ( CameraCnt + 20 >= *ReplayParameterPtr )
		return 255;
	if ( CameraCnt >= *(short *)entry )
	{
		*cookie = entry[2];
		++PingBufferPos;
		return entry[3];
	}
	return 255;
}

// [0x58B2C] [D]
void RecordCamera(int frameCount)
{
	PLAYBACKCAMERA *free;

	if ( LastChange == 0
	    || LastChange->cameraview != ((cameraview & 7) | (8 * tracking_car))
	    || CameraCar != LastChange->angle.pad
	    || cameraview == 1
	    || (cameraview & 7) == 5
	    || LastChange->gCameraDistance != gCameraDistance
	    || LastChange->gCameraMaxDistance != gCameraMaxDistance
	    || LastChange->gCameraAngle != gCameraAngle
	    || LastChange->CameraPosvy != CameraPos.vy )
	{
		free = FindFreeCamera();
		if ( free != 0 )
		{
			if ( frameCount != 0 )
			{
				if ( ThisChange == 0 || frameCount != ThisChange->FrameCnt )
				{
					free->next = LastChange->next;
					free->prev = LastChange->idx;
					LastChange->next = free->idx;
					PlaybackCamera[free->next].prev = free->idx;
					ThisChange = free;
				}
			}
			else
			{
				ThisChange = PlaybackCamera;
			}
			ThisChange->cameraview = (cameraview & 7) | (8 * tracking_car);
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

	if ( gDoCredits == 1 )
		strcpy(name, "replays\\credits.r");
	else
	{
		sprintf(name, "replays\\attract%d.r", gAttractReplay);
		if ( ++gAttractReplay >= 3 )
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
void cjpPlay(int stream, unsigned int *ppad, char *psteer, char *ptype)
{
	PADRECORD **record;
	unsigned char *run;
	unsigned int packed;
	int steer;
	unsigned int pad;

	record = (PADRECORD **)&ReplayStreams[stream];
	run = &playbackrun[stream];
	packed = ((*record)->pad << 8) | (unsigned char)(*record)->analogue;
	if ( *run < (*record)->run )
		*run = *run + 1;
	else
	{
		++*record;
		*run = 0;
	}
	pad = packed & 0xA0FC;
	steer = (packed >> 8) & 0xF;
	if ( steer != 0 )
	{
		*psteer = _AnalogueUnpack[steer];
		*ptype = 2;
	}
	else
	{
		*psteer = 0;
		*ptype = 0;
	}
	*ppad = pad;
}

// [0x5BFF0] [D]
void cjpRecord(int stream, unsigned int *ppad, char *psteer, char *ptype)
{
	unsigned int pad;
	int steer;
	int vx, vz;
	int packedSteer;
	unsigned int packed;
	PADRECORD **record;
	PADRECORD *pr;
	int ok;
	int run;
	PADRECORD *next;
	int steerIndex;
	int value;

	pad = *ppad;
	steer = *psteer;
	if ( TimeToWay != 0 )
	{
		--TimeToWay;
	}
	else if ( PlayerWaypoints < 150 )
	{
		vx = *(int *)(car_data[PlayerCar] + 0xC8);
		vz = *(int *)(car_data[PlayerCar] + 0xD0);
		value = (vx + 512) >> 10;
		if ( vx + 512 < 0 )
			value = (vx + 1535) >> 10;
		PlayerWayRecordPtr->x = value;
		value = vz + 512;
		if ( vz + 512 < 0 )
			value = vz + 1535;
		PlayerWayRecordPtr->y = value >> 10;
		++PlayerWaypoints;
		++PlayerWayRecordPtr;
		TimeToWay = way_distance;
	}
	value = pad & 0xA0FC;
	if ( (*ptype & 2) != 0 )
	{
		if ( steer >= -45 )
			packedSteer = steer < 46 ? 8 : (steer - 45) / 12 + 9;
		else
			packedSteer = (-steer - 45) / 12 + 1;
	}
	else
	{
		packedSteer = 0;
	}
	packed = value | ((packedSteer & 0xF) << 8);
	record = (PADRECORD **)&ReplayStreams[stream];
	pr = *record;
	ok = 0;
	if ( &pr[1] < PadRecordBufferEnd[stream] )
	{
		if ( CameraCnt != 0 )
		{
			if ( (unsigned char)pr->pad == (unsigned char)packed && pr->analogue == (signed char)(unsigned char)(packed >> 8) )
			{
				run = pr->run;
				if ( run != 143 )
				{
					pr->run = run + 1;
					goto recorded;
				}
			}
			next = (*record)++;
			next[1].pad = packed >> 8;
		}
		else
		{
			pr->pad = packed >> 8;
		}
		(*record)->analogue = packed;
		(*record)->run = 0;
recorded:
		ok = 1;
	}
	if ( ok != 0 )
	{
		if ( NoPlayerControl == 0 )
		{
			ClearCameras = 1;
			if ( ReplayMode != 3 && ReplayMode != 8 && GameType != 22 )
				*ReplayParameterPtr = CameraCnt;
		}
	}
	else
	{
		PrintString("Out of Tape", 20, 208);
	}
	steerIndex = (packed >> 8) & 0xF;
	value = packed & 0xA0FC;
	if ( steerIndex != 0 )
	{
		*psteer = _AnalogueUnpack[steerIndex];
		*ptype = 2;
	}
	else
	{
		*psteer = 0;
		*ptype = 0;
	}
	*ppad = value;
}

// [0x5C318] [D]
int LoadReplayFromBlock(int missionId, int chaseNumber)
{
	int index;
	char *cursor;
	int value;

	index = 0;
	if ( replayBlockIndices[0] == -1 )
		return 0;
	cursor = replayBlockIndices;
	value = replayBlockIndices[0];
	do
	{
		++cursor;
		if ( value == missionId )
			break;
		value = *cursor;
		++index;
	}
	while ( value != -1 );
	if ( replayBlockIndices[index] == -1
	    || LoadIndexedFileBlock("REPLAYS\\REPLAY.BLK", 20 * index + chaseNumber, _primTab1, gChaseStreamSize) == 0 )
		return 0;
	memcpy(gChaseStreamStart, _primTab1, gChaseStreamSize);
	return 1;
}

// [0x5C3D0] [D]
int LoadIndexedFileBlock(char *filename, int blockIndex, char *buffer, int blockSize)
{
	int block;

	LoadfileSeg(filename, buffer, 0, 1600);
	block = *(int *)(buffer + 4 * blockIndex);
	if ( block == -1 )
		return 0;
	LoadfileSeg(filename, buffer, block, blockSize);
	return 1;
}

// [0x5C4C8] [D]
SXYPAIR *TrainingAutoDirect(void)
{
	SXYPAIR *result;

	if ( TimeToWay == 90 )
	{
		tracking_car = 1;
		cameraview = 1;
		if ( CameraCnt + way_distance >= *ReplayParameterPtr )
		{
			camera_position.vx = *(int *)(car_data[23] + 0xC8);
			camera_position.vz = *(int *)(car_data[23] + 0xD0);
		}
		else
		{
			camera_position.vx = PlayerWayRecordPtr->x << 10;
			camera_position.vz = PlayerWayRecordPtr->y << 10;
		}
		camera_position.vy = -1000;
	}
	result = (SXYPAIR *)(TimeToWay - 1);
	if ( TimeToWay != 0 )
	{
		--TimeToWay;
	}
	else
	{
		result = PlayerWayRecordPtr + 1;
		TimeToWay = way_distance;
		++PlayerWayRecordPtr;
	}
	return result;
}
