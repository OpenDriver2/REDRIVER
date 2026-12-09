#include "driver.h"
/* IDA folder: IVIEW/INTERVIEW.C, addresses 0x1E0290-0x1E3358 (overlay).
   Driver 1 PSX - the driving interview (the car park test of the first mission) and the
   training / demonstration laps (follow the lead car, car 23).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "game/draw2d.h"		/* [A] psx-pc: the 2D through Glide */

/* [A] psx-pc: the ghost trail through Glide as the PC DrawGhostTrail (0x4e8430) */
#include "pc_types.h"
#include "Engine/3dfx/object.h"
#include "game/testmath.h"

/* NOTE: [A] psx-pc: game/asmmath.h declares the PC float math only where pc_types.h came before it */
void MatrixRotate(VECTOR4 *v);

/* [A] psx-pc: the Glide helpers of shadow.c */
extern void PcViewPoly(int n, const VECTOR4 *p, const float *s, const float *t, const float *rgb);
extern void PcSetTexturedState(int tpage, int clut);
extern void PcSetTrans(int trans);

#define PC_TRANS_ADD				3		/* the PC transparencies (polydraw SetTransparency) */
#define PSX_COLOUR_SCALE			2.0f	/* the PSX textured colour 128 = 1.0 (the Glide 255) */

/* the training lead car (it records and replays its pad stream) and its civilian slot */
#define TRAINING_CAR				23
#define TRAINING_CIV				(TRAINING_CAR - 1)
#define TRAINING_MAX_OBJECTS		200		/* the knocked-over objects restored every lap */
#define TRAINING_GHOST_STREAM_SIZE	3000	/* bytes of one replay pad stream (replays.c) */
#define TRAINING_LOST_DIST			40000	/* the lead car is lost further than this */
#define TRAINING_END_FRAMES			120		/* the end message is shown this long */
#define TRAINING_PRAISE_DELAY		120

/* the interview */
#define INTERVIEW_INTRO_FRAMES		60		/* "Show us what you can do..." */
#define INTERVIEW_START_SCORE		5000
#define INTERVIEW_MAX_DAMAGE		4		/* crashes until "The car's wrecked" */
#define INTERVIEW_NUM_TASKS			9
#define INTERVIEW_SPEECH_FRAMES		31		/* a message is shown this long */
#define INTERVIEW_CRASH_FRAMES		25		/* the crash and path messages are shown this long */
#define INTERVIEW_CRASH_DELAY		30		/* frames between two crashes */
#define INTERVIEW_FIRST_CRASH_DELAY	10
#define INTERVIEW_CRASH_DAMAGE		2		/* totalDamage gained in one frame to count a crash */
#define INTERVIEW_STOPWATCH_TURN	4096	/* the time is up after one turn of the hand */
#define INTERVIEW_STOPWATCH_FLASH	3072	/* the stopwatch flashes in the last quarter */
#define INTERVIEW_STILL_MOVING		6		/* linear velocity that keeps the run going after the time is up */

/* the tasks (TaskStatus, CrossoutPositions, task_max); the names are Driver PC's */
#define TASK_BURNOUT				0
#define TASK_HANDBRAKE				1
#define TASK_SLALOM					2
#define TASK_180					3
#define TASK_360					4
#define TASK_REVERSE_180			5
#define TASK_QUICK_STOP				6
#define TASK_BRAKE_TURN				7
#define TASK_LAP					8

#define INTERVIEW_SLALOM_TASKS		4		/* InterviewZoneTasks 0-3 are slaloms, 4-5 laps */
#define INTERVIEW_TASK_SPEED		50		/* burnout and handbrake: faster than this */
#define INTERVIEW_REVERSE_SPEED		100		/* reverse 180: reversing faster than this */
#define INTERVIEW_SPIN_360			300		/* angular velocity of a 360 */
#define INTERVIEW_SPIN_180			250		/* angular velocity of a handbrake 180 */
#define INTERVIEW_SPIN_REVERSE		200		/* angular velocity of a reverse 180 */
#define INTERVIEW_FRAMES_360		35
#define INTERVIEW_FRAMES_180		20
#define INTERVIEW_FRAMES_REVERSE	20
#define INTERVIEW_FRAMES_BRAKE		20
#define INTERVIEW_FAST_SPEED		(180 << 12)	/* wheel_speed: quick stop from this */
#define INTERVIEW_BRAKE_SPEED		(170 << 12)	/* wheel_speed: brake turn from this */
#define INTERVIEW_STOP_SPEED		(20 << 12)	/* wheel_speed: stopped */
#define INTERVIEW_FAST_FRAMES		6
#define CROSSOUT_GROW				19		/* pixels a crossout grows each frame */

/* the car park zones: two columns (zones 1-5 and 6-10) of five rows, 0 is outside */
#define ZONE_LEFT_X					-17407
#define ZONE_LEFT_WIDTH				4096
#define ZONE_RIGHT_X				-7393
#define ZONE_RIGHT_WIDTH			4322
#define ZONE_ROWS					5
#define ZONE_UNVISITED				255

/* speech (PlaySpeech numbers); NOTE: named by where they are played */
#define IVSPEECH_PAINTJOB			100
#define IVSPEECH_CRASH				101
#define IVSPEECH_HIT_CAR			102
#define IVSPEECH_QUICK_STOP			103
#define IVSPEECH_360				104
#define IVSPEECH_WRECKED			105
#define IVSPEECH_TIME_UP			106
#define IVSPEECH_GOT_JOB			107

/* the ghost trail of the lead car */
#define GHOST_TRAIL_LENGTH			40
#define GHOST_MIN_DEPTH				50		/* pieces this close to the camera are not drawn */
#define GHOST_HALF_WIDTH			200
#define GHOST_HEIGHT				140
#define GHOST_BEHIND				200
#define GHOST_TRAIL_COLOUR			80
#define GHOST_ON_PATH				800		/* CloseToTrail distances */
#define GHOST_OFF_PATH				3500
#define GHOST_OFF_PATH_DELAY		15

/* the demonstration camera in the car park */
#define DEMO_CAMERA_X				-10500
#define DEMO_CAMERA_Y				-500
#define DEMO_CAMERA_Z				-15000

/* Data at 0x1E3358..0x1E42DC, in address order. Zero values are bss. */
int gCarCarCollision;										/* 0x1E3358 */
int giInterviewState;										/* 0x1E335C */
int BrakeCount;												/* 0x1E3360 */
int ReverseCount;											/* 0x1E3364 */
/* 0x1E3368..0x1E3370 are never read. */
static int interview_unused_1E3368;
static int interview_unused_1E336C;
static int interview_unused_1E3370;
short CrossoutPositions[9][2] =								/* 0x1E3374 */
{
	{ 400, 30 }, { 397, 40 }, { 399, 52 }, { 403, 63 }, { 403, 74 },
	{ 403, 83 }, { 405, 93 }, { 406, 103 }, { 414, 116 },
};
unsigned char task_max[12] = { 60, 80, 50, 30, 30, 80, 50, 80, 30, 0, 0, 0 };	/* 0x1E3398 */
JOYPAD_BUTTON_PSX JoypadButtons[8] =						/* 0x1E33A4 */
{
	{ CAR_PAD_BRAKE, 91, 22 },
	{ CAR_PAD_WHEELSPIN, 112, 22 },
	{ CAR_PAD_HANDBRAKE, 102, 15 },
	{ CAR_PAD_ACCEL, 102, 28 },
	{ CAR_PAD_LEFT, 18, 22 },
	{ CAR_PAD_RIGHT, 32, 22 },
	{ CAR_PAD_HORN, 102, 3 },
	{ CAR_PAD_FASTSTEER, 26, 3 },
};
unsigned char StopwatchFlash[16] = { 32, 64, 96, 127, 118, 98, 88, 78, 68, 58, 48, 38, 28, 18, 0, 0 };	/* 0x1E33E4 */
INTERVIEW_TASK_PSX InterviewZoneTasks[6] =					/* 0x1E33F4 */
{
	/* the newest zone first */
	{ 13, 50, { 5, 4, 0, 3, 2, 0, 1, 2, 0, 3, 4, 0, 5 } },
	{ 13, 50, { 1, 2, 0, 3, 4, 0, 5, 4, 0, 3, 2, 0, 1 } },
	{ 13, 50, { 6, 0, 7, 8, 0, 9, 10, 0, 9, 8, 0, 7, 6 } },
	{ 13, 50, { 10, 9, 0, 8, 7, 0, 6, 7, 0, 8, 9, 0, 10 } },
	{ 12, 20, { 0, 1, 2, 3, 4, 5, 0, 6, 7, 8, 9, 10, 0 } },
	{ 12, 20, { 0, 6, 7, 8, 9, 10, 0, 1, 2, 3, 4, 5, 0 } },
};
int InterviewTime = 30;										/* 0x1E3450 */
/* 0x1E3454 and 0x1E348C: zero words before 8 byte aligned arrays (alignment). */
char *TrainingModelNames[8] =								/* 0x1E3458 */
{
	"CONE_TASTIC1", "CONE_TASTIC2", "CONE_TASTIC3", "CONE_TASTIC4",
	"TRAININGCONES1", "TRAININGCONES2", "TRAININGCONES3", NULL,
};
char *TrainingPoleNames[5] = { "POLE1", "POLE2", "POLE3", "POLE4", NULL };	/* 0x1E3478 */
char gszTrainingSpeechBuffer[104];							/* 0x1E3490 */
int Doing180;												/* 0x1E34F8 */
int Doing360;												/* 0x1E3500 */
char gszTrainingTextBuffer[80];								/* 0x1E3508 */
int gInterviewScore;										/* 0x1E3558 */
int TimeTillFastSpin;										/* 0x1E3570 */
int gInterviewFrames;										/* 0x1E3588 */
int BrakeTest;												/* 0x1E3590 */
int old_smashable_count;									/* 0x1E3598 */
unsigned char TaskStatus[12];								/* 0x1E35A0 */
int gGhostWrap;												/* 0x1E35B0 */
int giInterviewDamage;										/* 0x1E35B8 */
CAR_DATA GhostStart;										/* 0x1E35C0 */
int gCurrentGhostTrail;										/* 0x1E3750 */
GHOST_TRAIL_PSX gGhostTrail[GHOST_TRAIL_LENGTH];			/* 0x1E3758 */
int giTrainingScore;										/* 0x1E4018 */
char gLastScoringPiece;										/* 0x1E4020 */
int TimeTillSpeed;											/* 0x1E4028 */
int TimeTillAverageSpin;									/* 0x1E4030 */
int trainingObjectCount;									/* 0x1E4038 */
int VisitedZones[14];									/* 0x1E4048 */
int ReachedSpeed;											/* 0x1E4080 */
int TurnCount180;											/* 0x1E4088 */
int TurnCount360;											/* 0x1E4090 */
int giTrainingSpeechCounter;								/* 0x1E4098 */
TRAINING_OBJECT_PSX *trainingObjects;						/* 0x1E40A0 */
int gGivenPraiseTimer;										/* 0x1E40A8 */
CAR_DATA ThisCircuitRaceStart;								/* 0x1E40B0 */
int MaxAngVel;												/* 0x1E4248 */
unsigned char *dword_1E4250;								/* 0x1E4250 */
int dword_1E4260;											/* 0x1E4260 */
int TimeTillCarCollision;									/* 0x1E4268 */
int gStopwatchAngle;										/* 0x1E4278 */
int ReverseTest;											/* 0x1E4288 */
int gTrainingOffPath;										/* 0x1E4298 */
int ReverseFlag;											/* 0x1E42A0 */
int MaxWheelSpeed;											/* 0x1E42A8 */
int gOffPathTimer;											/* 0x1E42B0 */
char gClosestPiece;											/* 0x1E42B8 */
int LastCarDam;												/* 0x1E42C0 */
int gLastLapCount;											/* 0x1E42C8 */
int gStopwatchStep;											/* 0x1E42D0 */
int gInterviewSpeechPlayed;									/* 0x1E42D8 */

#define NUM_VISITED_ZONES	((int)(sizeof(VisitedZones) / sizeof(VisitedZones[0])))
#define NUM_ZONE_TASKS		((int)(sizeof(InterviewZoneTasks) / sizeof(InterviewZoneTasks[0])))

// [A] the car park zone at x z: 1-5 in the left column, 6-10 in the right one (from the car
// park entrance), 0 outside (inlined in HandleInterviewTasks).
static int InterviewZone(int x, int z)
{
	static const int rowStart[ZONE_ROWS] = { -10240, -13312, -16384, -19456, -23552 };
	static const int rowSize[ZONE_ROWS] = { 4096, 3072, 3072, 3072, 4096 };
	int row;

	for ( row = 0; row < ZONE_ROWS; row++ )
	{
		if ( (unsigned int)(z - rowStart[row]) < (unsigned int)rowSize[row] )
			break;
	}

	if ( row == ZONE_ROWS )
		return 0;

	if ( (unsigned int)(x - ZONE_LEFT_X) < ZONE_LEFT_WIDTH )
		return ZONE_ROWS - row;

	if ( (unsigned int)(x - ZONE_RIGHT_X) < ZONE_RIGHT_WIDTH )
		return ZONE_ROWS + 1 + row;

	return 0;
}

// [A] credits a zone task (inlined twice in HandleInterviewTasks).
static void CompleteZoneTask(int i)
{
	TimeTillSpeed = 0;
	TimeTillAverageSpin = 0;
	TimeTillFastSpin = 0;
	gInterviewScore += InterviewZoneTasks[i].score;

	if ( i < INTERVIEW_SLALOM_TASKS )
		CompleteInterviewTask(TASK_SLALOM);
	else
		CompleteInterviewTask(TASK_LAP);
}

// [A] adds the zone the car is in to VisitedZones (newest first) and credits the zone tasks
// that the newest zones match, forwards or backwards (inlined in HandleInterviewTasks).
static void UpdateVisitedZones(int zone)
{
	INTERVIEW_TASK_PSX *task;
	int i, k, match;

	if ( zone == VisitedZones[0] )
		return;

	// the history is VisitedZones[0..12], the last of the 14 is only filled by InitInterview
	for ( k = NUM_VISITED_ZONES - 2; k > 0; k-- )
		VisitedZones[k] = VisitedZones[k - 1];

	VisitedZones[0] = zone;

	for ( i = NUM_ZONE_TASKS - 1; i >= 0; i-- )
	{
		task = &InterviewZoneTasks[i];

		match = 1;
		for ( k = task->count - 1; k >= 0; k-- )
		{
			if ( task->zones[k] != VisitedZones[k] )
			{
				match = 0;
				break;
			}
		}

		if ( match )
		{
			// a forward match ends the search
			CompleteZoneTask(i);
			break;
		}

		match = 1;
		for ( k = 0; k < task->count; k++ )
		{
			if ( task->zones[k] != VisitedZones[task->count - 1 - k] )
			{
				match = 0;
				break;
			}
		}

		if ( match )
			CompleteZoneTask(i);
	}
}

/* Data owned by this file: the IDB types and initial values, in address order. */
int gTrainingDemo;	/* 0x96874 */
int TheRecordingCar;	/* 0x96884 */
TEXTURE_DETAILS gLineTexture;	/* 0xB90E0 */
TEXTURE_DETAILS gStopwatchTexture;	/* 0xB9160 */
TEXTURE_DETAILS gGhostTexture;	/* 0xB9190 */
TEXTURE_DETAILS gCrossTexture;	/* 0xB91D0 */
TEXTURE_DETAILS gTasksTexture;	/* 0xB91F0 */
TEXTURE_DETAILS gJoypadTexture;	/* 0xB9270 */

// [0x1E0290] [D]
// The interview from GameLoop: the intro, the tasks, the timer, the crash checks and the
// messages; draws the stopwatch (the joypad in the demonstration) and the task list.
void HandleInterviewTasks(void)
{
	CAR_DATA *cp;
	unsigned int pad;
	int speed, angVel, totalDamage, crashed;
	unsigned char col;

	SetTextColour(127, 127, 127);

	if ( gTrainingDemo != 0 )
		cp = &car_data[TRAINING_CAR];
	else
		cp = &car_data[PlayerCar];

	if ( gTrainingDemo != 0 || NoPlayerControl != 0 )
		pad = (unsigned char)gPlayerPad;
	else
		pad = (unsigned char)padd;

	if ( gDoTraining != 0 )
	{
		AddToGhostTrail();
		DrawGhostTrail();
	}

	if ( gTrainingDemo != 0 )
	{
		col = CameraCnt & 0x1F;
		if ( col >= 16 )
			col = 32 - col;

		SetTextColour(col * 8, 0, 0);
		PrintString(gLanguageStrings[GTXT_Demonstration], 210, 30);

		TargetCar = TRAINING_CAR;
		cameraview = 1;
		tracking_car = 1;
		camera_position.vx = DEMO_CAMERA_X;
		camera_position.vz = DEMO_CAMERA_Z;
		camera_position.vy = DEMO_CAMERA_Y;

		DrawJoypad(20);
	}
	else
	{
		DrawStopwatch();
	}

	DrawTasks();

	if ( pauseflag == 0 )
		gInterviewFrames++;

	switch ( giInterviewState )
	{
		case INTERVIEW_START:
		case INTERVIEW_INTRO:
			if ( NoPlayerControl == 0 )
				gCameraAngle = (gCameraAngle + 64) & 0xFFF;

			if ( giInterviewState == INTERVIEW_START )
			{
				giTrainingSpeechCounter = INTERVIEW_SPEECH_FRAMES;

				if ( gTrainingDemo != 0 )
					snprintf(gszTrainingSpeechBuffer, sizeof(gszTrainingSpeechBuffer), "%s", gLanguageStrings[GTXT_NowPayAttention]);
				else
					snprintf(gszTrainingSpeechBuffer, sizeof(gszTrainingSpeechBuffer), "%s", gLanguageStrings[GTXT_ShowUsWhatYouCanDo]);
			}

			giInterviewState = INTERVIEW_INTRO;
			gInterviewSpeechPlayed = 0;

			if ( gInterviewFrames > INTERVIEW_INTRO_FRAMES )
			{
				giInterviewState = INTERVIEW_RUNNING;
				gCameraAngle = 2048;
				gStopPadReads = 0;
				gInterviewFrames = 0;
				return;
			}
			goto print_speech;

		case INTERVIEW_PASSED:
			if ( NoPlayerControl == 0 )
				gCameraAngle = (gCameraAngle - 22) & 0xFFF;

			if ( gTrainingDemo == 0 )
				giTrainingSpeechCounter = INTERVIEW_SPEECH_FRAMES;

			snprintf(gszTrainingSpeechBuffer, sizeof(gszTrainingSpeechBuffer), "%s", gLanguageStrings[GTXT_ThatsItYouGetTheJob]);

			if ( gInterviewSpeechPlayed == 0 )
			{
				gInterviewSpeechPlayed = 1;
				InterviewPlaySpeech(&gSpeechQueue, IVSPEECH_GOT_JOB);
			}

			if ( IsSpeechQueueEmpty(&gSpeechQueue) != 0 )
			{
				gMissionCompleted = 1;
				game_over = 1;
			}
			goto print_speech;

		case INTERVIEW_OVER:
			if ( gTrainingDemo == 0 )
				gCameraAngle = (gCameraAngle - 22) & 0xFFF;

			giTrainingSpeechCounter = INTERVIEW_SPEECH_FRAMES;

			if ( giInterviewDamage == INTERVIEW_MAX_DAMAGE )
			{
				snprintf(gszTrainingSpeechBuffer, sizeof(gszTrainingSpeechBuffer), "%s", gLanguageStrings[GTXT_TheCarsWreckedGetOutOfMySight]);

				if ( gInterviewSpeechPlayed == 0 )
				{
					gInterviewSpeechPlayed = 1;
					InterviewPlaySpeech(&gSpeechQueue, IVSPEECH_WRECKED);
				}
			}
			else
			{
				snprintf(gszTrainingSpeechBuffer, sizeof(gszTrainingSpeechBuffer), "%s", gLanguageStrings[GTXT_YouRanOutOfTimeLoser]);

				if ( gInterviewSpeechPlayed == 0 )
				{
					gInterviewSpeechPlayed = 1;
					InterviewPlaySpeech(&gSpeechQueue, IVSPEECH_TIME_UP);
				}
			}

			if ( gTrainingDemo == 0 )
				cameraview = 0;

			tracking_car = 1;

			if ( IsSpeechQueueEmpty(&gSpeechQueue) != 0 )
				game_over = 1;
			goto print_speech;
	}

	// INTERVIEW_RUNNING: the time is up when the hand has gone round, but the run goes on
	// while the car is still moving
	if ( gStopwatchAngle < INTERVIEW_STOPWATCH_TURN )
	{
		if ( pauseflag == 0 )
			gStopwatchAngle += gStopwatchStep;
	}
	else
	{
		gStopPadReads = 1;

		if ( cp->st.n.linearVelocity[0] < INTERVIEW_STILL_MOVING &&
			 cp->st.n.linearVelocity[1] < INTERVIEW_STILL_MOVING &&
			 cp->st.n.linearVelocity[2] < INTERVIEW_STILL_MOVING )
		{
			giInterviewState = INTERVIEW_OVER;
			gInterviewFrames = 0;

			if ( gTrainingDemo == 0 )
				cameraview = 0;

			tracking_car = 1;
			return;
		}
	}

	speed = cp->wheel_speed >> 12;

	if ( speed < 0 )
	{
		ReverseFlag = 1;
		speed = -speed;
	}
	else
	{
		ReverseFlag = 0;
	}

	if ( speed > MaxWheelSpeed )
		MaxWheelSpeed = speed;

	angVel = cp->st.n.angularVelocity[1] >> 12;

	if ( angVel < 0 )
		angVel = -angVel;

	if ( angVel > MaxAngVel )
		MaxAngVel = angVel;

	totalDamage = cp->totalDamage;

	if ( giInterviewDamage == INTERVIEW_MAX_DAMAGE )
	{
		giInterviewState = INTERVIEW_OVER;
		gStopPadReads = 1;
		gInterviewFrames = 0;
		return;
	}

	UpdateVisitedZones(InterviewZone(cp->location.vx, cp->location.vz));

	// spinning
	if ( angVel <= INTERVIEW_SPIN_360 )
	{
		Doing360 = 0;
	}
	else if ( Doing360 != 0 )
	{
		if ( TurnCount360 != 0 )
			TurnCount360--;
		else if ( CompleteInterviewTask(TASK_360) != 0 )
			InterviewPlaySpeech(&gSpeechQueue, IVSPEECH_360);
	}
	else
	{
		Doing360 = 1;
		TurnCount360 = INTERVIEW_FRAMES_360;
	}

	// a handbrake turn
	if ( angVel <= INTERVIEW_SPIN_180 )
	{
		Doing180 = 0;
	}
	else if ( Doing180 != 0 )
	{
		if ( TurnCount180 != 0 )
			TurnCount180--;
		else
			CompleteInterviewTask(TASK_180);
	}
	else if ( pad & CAR_PAD_HANDBRAKE )
	{
		Doing180 = 1;
		TurnCount180 = INTERVIEW_FRAMES_180;
	}

	if ( TimeTillSpeed > 0 )
		TimeTillSpeed--;

	if ( TimeTillAverageSpin > 0 )
		TimeTillAverageSpin--;

	if ( TimeTillFastSpin > 0 )
		TimeTillFastSpin--;

	if ( TimeTillCarCollision > 0 )
		TimeTillCarCollision--;

	if ( dword_1E4260 > 0 )
		dword_1E4260--;

	// crashes
	crashed = 0;

	if ( gCarCarCollision != 0 && TimeTillCarCollision == 0 )
	{
		crashed = 1;
		TimeTillCarCollision = INTERVIEW_CRASH_DELAY;
		snprintf(gszTrainingSpeechBuffer, sizeof(gszTrainingSpeechBuffer), "%s", gLanguageStrings[GTXT_YouHitThatCar]);
		giTrainingSpeechCounter = INTERVIEW_CRASH_FRAMES;
		InterviewPlaySpeech(&gSpeechQueue, (Random(CameraCnt) & 1) ? IVSPEECH_HIT_CAR : IVSPEECH_CRASH);
	}

	if ( totalDamage - LastCarDam >= INTERVIEW_CRASH_DAMAGE && TimeTillCarCollision == 0 )
	{
		TimeTillCarCollision = INTERVIEW_CRASH_DELAY;
		giTrainingSpeechCounter = INTERVIEW_CRASH_FRAMES;
		snprintf(gszTrainingSpeechBuffer, sizeof(gszTrainingSpeechBuffer), "%s", gLanguageStrings[GTXT_WatchThePaintjob]);
		crashed = 1;
		InterviewPlaySpeech(&gSpeechQueue, (Random(CameraCnt) & 1) ? IVSPEECH_PAINTJOB : IVSPEECH_CRASH);
	}

	LastCarDam = totalDamage;
	gCarCarCollision = 0;

	if ( crashed != 0 && giInterviewDamage < INTERVIEW_MAX_DAMAGE )
		giInterviewDamage++;

	// spinning after reversing fast
	if ( ReverseFlag != 0 && speed > INTERVIEW_REVERSE_SPEED )
		ReverseTest = 1;

	if ( angVel <= INTERVIEW_SPIN_REVERSE || ReverseTest == 0 )
	{
		ReverseTest = 0;
		ReverseCount = INTERVIEW_FRAMES_REVERSE;
	}
	else if ( ReverseCount != 0 )
	{
		ReverseCount--;
	}
	else
	{
		CompleteInterviewTask(TASK_REVERSE_180);
	}

	// braking from speed
	if ( cp->wheel_speed > INTERVIEW_BRAKE_SPEED )
	{
		BrakeTest = 1;
		BrakeCount = INTERVIEW_FRAMES_BRAKE;
	}
	else if ( (pad & CAR_PAD_BRAKE) == 0 || crashed != 0 )
	{
		BrakeTest = 0;
	}

	if ( BrakeTest != 0 )
	{
		if ( BrakeCount != 0 )
			BrakeCount--;
		else
			CompleteInterviewTask(TASK_BRAKE_TURN);
	}

	// fast for a few frames, then stopped
	if ( cp->wheel_speed > INTERVIEW_FAST_SPEED )
		ReachedSpeed++;

	if ( crashed != 0 || cp->wheel_speed < 0 )
		ReachedSpeed = 0;

	if ( ReachedSpeed >= INTERVIEW_FAST_FRAMES && cp->wheel_speed < INTERVIEW_STOP_SPEED )
	{
		if ( CompleteInterviewTask(TASK_QUICK_STOP) != 0 )
			InterviewPlaySpeech(&gSpeechQueue, IVSPEECH_QUICK_STOP);

		ReachedSpeed = 0;
	}

	if ( (pad & CAR_PAD_WHEELSPIN) && speed > INTERVIEW_TASK_SPEED )
		CompleteInterviewTask(TASK_BURNOUT);

	if ( (pad & CAR_PAD_HANDBRAKE) && speed > INTERVIEW_TASK_SPEED )
		CompleteInterviewTask(TASK_HANDBRAKE);

print_speech:
	if ( giTrainingSpeechCounter > 0 )
	{
		if ( giTrainingSpeechCounter > 12 )
			col = 127;
		else
			col = giTrainingSpeechCounter * 8;

		SetTextColour(col, col, col);

		if ( FastForward == 0 )
			PrintStringCentred(gszTrainingSpeechBuffer, 180);

		// NOTE: the original clears gszTrainingTextBuffer here, not the speech buffer it prints
		if ( giTrainingSpeechCounter-- == 1 )
			gszTrainingTextBuffer[0] = '\0';
	}
}

// [0x1E1008] [D] [A]
// Resets the interview and places the parked cars.
// NOTE: the original adds 2 to byte 9 and takes 2 from byte 11 of dword_1E4250, a pointer that
// is never set (it writes to PSX address 9 and 11); skipped while it is NULL.
void InitInterview(void)
{
	int i;

	LastCarDam = 0;
	MaxAngVel = 0;
	MaxWheelSpeed = 0;
	TimeTillSpeed = 0;
	gMissionCompleted = 0;
	TimeTillAverageSpin = 0;
	TimeTillFastSpin = 0;
	TimeTillCarCollision = INTERVIEW_FIRST_CRASH_DELAY;
	gInterviewFrames = 0;
	ReachedSpeed = 0;

	// VisitedZones[0] is not reset, the zone history uses [0..12]
	for ( i = NUM_VISITED_ZONES - 1; i > 0; i-- )
		VisitedZones[i] = ZONE_UNVISITED;

	if ( dword_1E4250 != NULL )
	{
		dword_1E4250[9] += 2;
		dword_1E4250[11] -= 2;
	}

	giInterviewState = INTERVIEW_START;
	gStopwatchAngle = 0;
	gCameraAngle = 2048;
	gStopPadReads = 1;
	cameraview = 0;
	tracking_car = 1;
	gInterviewScore = INTERVIEW_START_SCORE;
	giInterviewDamage = 0;
	gStopwatchStep = INTERVIEW_STOPWATCH_TURN / (60 * InterviewTime);

	InitInterviewTasks();

	InstantCivCar(-16000, 200, -10000, 1024, 0);
	InstantCivCar(-16000, 200, -14000, 1024, 0);
	InstantCivCar(-12800, 200, -10200, 1024, 0);
	InstantCivCar(-4700, 200, -9000, 3072, 0);
	InstantCivCar(-4700, 200, -14000, 3072, 0);
	InstantCivCar(-8200, 200, -20000, 3072, 0);

	InitInterviewGhost();

	giInterviewState = INTERVIEW_START;

	if ( gTrainingDemo != 0 )
		snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_NowPayAttention]);
	else
		snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_FollowMyLeader]);
}

// [A]
// psx-pc: the vertices of a POLY_FT4 from x0, y0 to x1, y1 with the u, v of tex and the colour r, g, b.
static void InterviewQuad(D2_VERT *v, int x0, int y0, int x1, int y1, const TEXTURE_DETAILS *tex, int r, int g, int b)
{
	int i;

	memset(v, 0, sizeof(D2_VERT) * 4);

	v[0].x = (short)x0;
	v[0].y = (short)y0;
	v[1].x = (short)x1;
	v[1].y = (short)y0;
	v[2].x = (short)x0;
	v[2].y = (short)y1;
	v[3].x = (short)x1;
	v[3].y = (short)y1;

	v[0].u = tex->coords.u0;
	v[0].v = tex->coords.v0;
	v[1].u = tex->coords.u1;
	v[1].v = tex->coords.v1;
	v[2].u = tex->coords.u2;
	v[2].v = tex->coords.v2;
	v[3].u = tex->coords.u3;
	v[3].v = tex->coords.v3;

	for (i = 0; i < 4; i++)
	{
		v[i].r = (unsigned char)r;
		v[i].g = (unsigned char)g;
		v[i].b = (unsigned char)b;
	}
}

// [0x1E1248] [D] [A]
// The stopwatch (flashing red in the last quarter) and its hand.
// NOTE: [A] psx-pc: the POLY_FT4 and the LINE_F2 are D2_AddPoly / D2_AddLine (Glide, game/draw2d.c).
void DrawStopwatch(void)
{
	D2_VERT v[4];
	unsigned char flash;

	if ( gStopwatchAngle > INTERVIEW_STOPWATCH_FLASH )
	{
		flash = StopwatchFlash[CameraCnt & 0xF];
		InterviewQuad(v, 12, 14, 108, 96, &gStopwatchTexture, 128 + flash, 128 - flash, 128 - flash);
	}
	else
	{
		InterviewQuad(v, 12, 14, 108, 96, &gStopwatchTexture, 128, 128, 128);
	}

	D2_AddPoly(1, 4, D2_TEXTURED, gStopwatchTexture.tpageid | 0x20, gStopwatchTexture.clutid, v);

	v[0].x = 60;
	v[0].y = 70;
	v[1].x = (short)(((60 * RSIN(gStopwatchAngle)) >> 13) + 60);
	v[1].y = (short)(((-20 * RCOS(gStopwatchAngle)) >> 12) + 70);
	v[0].r = 40;
	v[0].g = 40;
	v[0].b = 40;

	D2_AddLine(0, 0, &v[0], &v[1]);
	D2_End();
#if 0 // the PSX code
	POLY_FT4 *poly;
	LINE_F2 *hand;
	unsigned char flash;

	poly = (POLY_FT4 *)current->primptr;
	setPolyFT4(poly);

	poly->x0 = 12;
	poly->y0 = 14;
	poly->x1 = 108;
	poly->y1 = 14;
	poly->x2 = 12;
	poly->y2 = 96;
	poly->x3 = 108;
	poly->y3 = 96;

	poly->u0 = gStopwatchTexture.coords.u0;
	poly->v0 = gStopwatchTexture.coords.v0;
	poly->u1 = gStopwatchTexture.coords.u1;
	poly->v1 = gStopwatchTexture.coords.v1;
	poly->u2 = gStopwatchTexture.coords.u2;
	poly->v2 = gStopwatchTexture.coords.v2;
	poly->u3 = gStopwatchTexture.coords.u3;
	poly->v3 = gStopwatchTexture.coords.v3;

	if ( gStopwatchAngle > INTERVIEW_STOPWATCH_FLASH )
	{
		flash = StopwatchFlash[CameraCnt & 0xF];
		poly->r0 = 128 + flash;
		poly->g0 = 128 - flash;
		poly->b0 = 128 - flash;
	}
	else
	{
		poly->r0 = 128;
		poly->g0 = 128;
		poly->b0 = 128;
	}

	poly->tpage = gStopwatchTexture.tpageid | 0x20;
	poly->clut = gStopwatchTexture.clutid;

	addPrim(current->ot + 1, poly);
	current->primptr += sizeof(POLY_FT4);

	hand = (LINE_F2 *)current->primptr;
	setLineF2(hand);

	hand->x0 = 60;
	hand->y0 = 70;
	hand->x1 = ((60 * RSIN(gStopwatchAngle)) >> 13) + 60;
	hand->y1 = ((-20 * RCOS(gStopwatchAngle)) >> 12) + 70;
	hand->r0 = 40;
	hand->g0 = 40;
	hand->b0 = 40;

	addPrim(current->ot, hand);
	current->primptr += sizeof(LINE_F2);
#endif
}

// [0x1E14D4] [D] [A]
// The task list: grows one crossout a frame, draws the done ones and the crash crosses; all
// tasks done passes the interview.
// NOTE: [A] psx-pc: the POLY_FT4 is a D2_AddPoly (Glide, game/draw2d.c).
void DrawTasks(void)
{
	D2_VERT v[4];
	int i, grown, done;

	InterviewQuad(v, 380, 10, 508, 131, &gTasksTexture, 100, 100, 100);
	D2_AddPoly(3, 4, D2_TEXTURED, gTasksTexture.tpageid | 0x20, gTasksTexture.clutid, v);
	D2_End();

	grown = 0;
	done = 0;

	for ( i = 0; i < INTERVIEW_NUM_TASKS; i++ )
	{
		if ( TaskStatus[i] == 0 )
			continue;

		if ( grown == 0 )
			grown = HandleCrossouts(i);

		if ( TaskStatus[i] >= 2 )
			DrawScaledLine(i);

		done++;
	}

	DrawCrossout();

	if ( done == INTERVIEW_NUM_TASKS && giInterviewState != INTERVIEW_PASSED )
	{
		gInterviewFrames = 0;
		giInterviewState = INTERVIEW_PASSED;
		cameraview = 0;
		tracking_car = 1;
	}
#if 0 // the PSX code
	POLY_FT4 *poly;
	int i, grown, done;

	poly = (POLY_FT4 *)current->primptr;
	setPolyFT4(poly);

	poly->x0 = 380;
	poly->y0 = 10;
	poly->x1 = 508;
	poly->y1 = 10;
	poly->x2 = 380;
	poly->y2 = 131;
	poly->x3 = 508;
	poly->y3 = 131;

	poly->u0 = gTasksTexture.coords.u0;
	poly->v0 = gTasksTexture.coords.v0;
	poly->u1 = gTasksTexture.coords.u1;
	poly->v1 = gTasksTexture.coords.v1;
	poly->u2 = gTasksTexture.coords.u2;
	poly->v2 = gTasksTexture.coords.v2;
	poly->u3 = gTasksTexture.coords.u3;
	poly->v3 = gTasksTexture.coords.v3;

	poly->r0 = 100;
	poly->g0 = 100;
	poly->b0 = 100;

	poly->tpage = gTasksTexture.tpageid | 0x20;
	poly->clut = gTasksTexture.clutid;

	addPrim(current->ot + 3, poly);
	current->primptr += sizeof(POLY_FT4);

	grown = 0;
	done = 0;

	for ( i = 0; i < INTERVIEW_NUM_TASKS; i++ )
	{
		if ( TaskStatus[i] == 0 )
			continue;

		if ( grown == 0 )
			grown = HandleCrossouts(i);

		if ( TaskStatus[i] >= 2 )
			DrawScaledLine(i);

		done++;
	}

	DrawCrossout();

	if ( done == INTERVIEW_NUM_TASKS && giInterviewState != INTERVIEW_PASSED )
	{
		gInterviewFrames = 0;
		giInterviewState = INTERVIEW_PASSED;
		cameraview = 0;
		tracking_car = 1;
	}
#endif
}

// [0x1E16D8] [D] [A]
// The joypad of the demonstration with its pressed buttons lit (steering from gPlayerSteer).
// NOTE: [A] psx-pc: the POLY_FT4s are D2_AddPoly (Glide, game/draw2d.c).
void DrawJoypad(int x)
{
	D2_VERT v[4];
	JOYPAD_BUTTON_PSX *button;
	int i;
	short bx, by;

	InterviewQuad(v, x, 10, x + 128, 70, &gJoypadTexture, 100, 100, 100);
	D2_AddPoly(3, 4, D2_TEXTURED, gJoypadTexture.tpageid | 0x20, gJoypadTexture.clutid, v);
	D2_End();

	gPlayerPad &= ~(CAR_PAD_LEFT | CAR_PAD_RIGHT);

	if ( gPlayerSteer < -20 )
		gPlayerPad |= CAR_PAD_LEFT;

	if ( gPlayerSteer > 20 )
		gPlayerPad |= CAR_PAD_RIGHT;

	// the recording has ended: only the handbrake is lit
	if ( CameraCnt >= *ReplayParameterPtr )
		gPlayerPad = CAR_PAD_HANDBRAKE;

	button = JoypadButtons;

	for ( i = 0; i < 8; i++, button++ )
	{
		if ( (gPlayerPad & button->mask) == 0 )
			continue;

		bx = x + button->x;
		by = button->y;

		InterviewQuad(v, bx - 15, by + 1, bx + 15, by + 19, &flare_texture, 80, 80, 80);
		D2_AddPoly(2, 4, D2_TEXTURED | D2_SEMITRANS, flare_texture.tpageid | 0x20, flare_texture.clutid, v);
	}

	D2_End();
#if 0 // the PSX code
	POLY_FT4 *poly;
	JOYPAD_BUTTON_PSX *button;
	int i;
	short bx, by;

	poly = (POLY_FT4 *)current->primptr;
	setPolyFT4(poly);

	poly->x0 = x;
	poly->y0 = 10;
	poly->x1 = x + 128;
	poly->y1 = 10;
	poly->x2 = x;
	poly->y2 = 70;
	poly->x3 = x + 128;
	poly->y3 = 70;

	poly->u0 = gJoypadTexture.coords.u0;
	poly->v0 = gJoypadTexture.coords.v0;
	poly->u1 = gJoypadTexture.coords.u1;
	poly->v1 = gJoypadTexture.coords.v1;
	poly->u2 = gJoypadTexture.coords.u2;
	poly->v2 = gJoypadTexture.coords.v2;
	poly->u3 = gJoypadTexture.coords.u3;
	poly->v3 = gJoypadTexture.coords.v3;

	poly->r0 = 100;
	poly->g0 = 100;
	poly->b0 = 100;

	poly->tpage = gJoypadTexture.tpageid | 0x20;
	poly->clut = gJoypadTexture.clutid;

	addPrim(current->ot + 3, poly);
	current->primptr += sizeof(POLY_FT4);

	gPlayerPad &= ~(CAR_PAD_LEFT | CAR_PAD_RIGHT);

	if ( gPlayerSteer < -20 )
		gPlayerPad |= CAR_PAD_LEFT;

	if ( gPlayerSteer > 20 )
		gPlayerPad |= CAR_PAD_RIGHT;

	// the recording has ended: only the handbrake is lit
	if ( CameraCnt >= *ReplayParameterPtr )
		gPlayerPad = CAR_PAD_HANDBRAKE;

	button = JoypadButtons;

	for ( i = 0; i < 8; i++, button++ )
	{
		if ( (gPlayerPad & button->mask) == 0 )
			continue;

		bx = x + button->x;
		by = button->y;

		poly = (POLY_FT4 *)current->primptr;
		setPolyFT4(poly);
		setSemiTrans(poly, 1);

		poly->x0 = bx - 15;
		poly->y0 = by + 1;
		poly->x1 = bx + 15;
		poly->y1 = by + 1;
		poly->x2 = bx - 15;
		poly->y2 = by + 19;
		poly->x3 = bx + 15;
		poly->y3 = by + 19;

		poly->u0 = flare_texture.coords.u0;
		poly->v0 = flare_texture.coords.v0;
		poly->u1 = flare_texture.coords.u1;
		poly->v1 = flare_texture.coords.v1;
		poly->u2 = flare_texture.coords.u2;
		poly->v2 = flare_texture.coords.v2;
		poly->u3 = flare_texture.coords.u3;
		poly->v3 = flare_texture.coords.v3;

		poly->r0 = 80;
		poly->g0 = 80;
		poly->b0 = 80;

		poly->tpage = flare_texture.tpageid | 0x20;
		poly->clut = flare_texture.clutid;

		addPrim(current->ot + 2, poly);
		current->primptr += sizeof(POLY_FT4);
	}
#endif
}

// [0x1E19E4] [D]
// Marks a task done (its crossout starts growing); 1 the first time.
int CompleteInterviewTask(int task)
{
	if ( TaskStatus[task] != 0 )
		return 0;

	TaskStatus[task] = 1;
	return 1;
}

// [0x1E1A14] [D] [A]
// The crossout line of a done task, TaskStatus[task] pixels long.
// NOTE: [A] psx-pc: the POLY_FT4 is a D2_AddPoly (Glide, game/draw2d.c).
void DrawScaledLine(int task)
{
	D2_VERT v[4];
	int x, y, length;

	x = CrossoutPositions[task][0];
	y = CrossoutPositions[task][1];
	length = TaskStatus[task];

	InterviewQuad(v, x, y, x + length, y + 8, &gLineTexture, 128, 128, 128);
	v[1].u = (unsigned char)(gLineTexture.coords.u0 + length);
	v[2].u = gLineTexture.coords.u0;
	v[3].u = (unsigned char)(gLineTexture.coords.u0 + length);

	D2_AddPoly(2, 4, D2_TEXTURED, gLineTexture.tpageid | 0x20, gLineTexture.clutid, v);
	D2_End();
#if 0 // the PSX code
	POLY_FT4 *poly;
	int x, y, length;

	x = CrossoutPositions[task][0];
	y = CrossoutPositions[task][1];
	length = TaskStatus[task];

	poly = (POLY_FT4 *)current->primptr;
	setPolyFT4(poly);

	poly->x0 = x;
	poly->y0 = y;
	poly->x1 = x + length;
	poly->y1 = y;
	poly->x2 = x;
	poly->y2 = y + 8;
	poly->x3 = x + length;
	poly->y3 = y + 8;

	poly->u0 = gLineTexture.coords.u0;
	poly->v0 = gLineTexture.coords.v0;
	poly->u1 = gLineTexture.coords.u0 + length;
	poly->v1 = gLineTexture.coords.v1;
	poly->u2 = gLineTexture.coords.u0;
	poly->v2 = gLineTexture.coords.v2;
	poly->u3 = gLineTexture.coords.u0 + length;
	poly->v3 = gLineTexture.coords.v3;

	poly->r0 = 128;
	poly->g0 = 128;
	poly->b0 = 128;

	poly->tpage = gLineTexture.tpageid | 0x20;
	poly->clut = gLineTexture.clutid;

	addPrim(current->ot + 2, poly);
	current->primptr += sizeof(POLY_FT4);
#endif
}

// [0x1E1B70] [D]
// Grows the crossout of a task up to its length; 0 when it is already full.
int HandleCrossouts(int task)
{
	int length;

	if ( TaskStatus[task] >= task_max[task] )
		return 0;

	length = TaskStatus[task] + CROSSOUT_GROW;

	if ( length > task_max[task] )
		length = task_max[task];

	TaskStatus[task] = length;
	return 1;
}

// [0x1E1BCC] [D] [A]
// A cross at the top of the task list for each crash.
// NOTE: [A] psx-pc: the POLY_FT4s are D2_AddPoly (Glide, game/draw2d.c).
void DrawCrossout(void)
{
	D2_VERT v[4];
	int i, x;

	for ( i = 0, x = 396; i < giInterviewDamage; i++, x += 28 )
	{
		InterviewQuad(v, x, 16, x + 14, 32, &gCrossTexture, 128, 128, 128);
		D2_AddPoly(2, 4, D2_TEXTURED, gCrossTexture.tpageid | 0x20, gCrossTexture.clutid, v);
	}

	D2_End();
#if 0 // the PSX code
	POLY_FT4 *poly;
	int i, x;

	for ( i = 0, x = 396; i < giInterviewDamage; i++, x += 28 )
	{
		poly = (POLY_FT4 *)current->primptr;
		setPolyFT4(poly);

		poly->x0 = x;
		poly->y0 = 16;
		poly->x1 = x + 14;
		poly->y1 = 16;
		poly->x2 = x;
		poly->y2 = 32;
		poly->x3 = x + 14;
		poly->y3 = 32;

		poly->u0 = gCrossTexture.coords.u0;
		poly->v0 = gCrossTexture.coords.v0;
		poly->u1 = gCrossTexture.coords.u1;
		poly->v1 = gCrossTexture.coords.v1;
		poly->u2 = gCrossTexture.coords.u2;
		poly->v2 = gCrossTexture.coords.v2;
		poly->u3 = gCrossTexture.coords.u3;
		poly->v3 = gCrossTexture.coords.v3;

		poly->r0 = 128;
		poly->g0 = 128;
		poly->b0 = 128;

		poly->tpage = gCrossTexture.tpageid | 0x20;
		poly->clut = gCrossTexture.clutid;

		addPrim(current->ot + 2, poly);
		current->primptr += sizeof(POLY_FT4);
	}
#endif
}

// [0x1E1D30] [D]
// Starts a training or demonstration lap.
void InitTrainingMode(void)
{
	InitInterviewGhost();

	giTrainingScore = 0;
	gTrainingOffPath = 0;
	old_smashable_count = 0;
	gOffPathTimer = GHOST_OFF_PATH_DELAY;
	giInterviewState = INTERVIEW_START;

	if ( gTrainingDemo != 0 )
	{
		snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_NowPayAttention]);
		gStopPadReads = 0;
	}
	else
	{
		snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_FollowMyLeader]);
	}

	giTrainingSpeechCounter = INTERVIEW_SPEECH_FRAMES;
	gGivenPraiseTimer = TRAINING_PRAISE_DELAY;
	camera_position.vy = -200;
	CameraPos.vy = -200;
	gCameraAngle = 2048;

	InitialiseDenting();
	SpoolSYNC();
	InitMap();
}

// [0x1E1E08] [D]
// The training / demonstration lap from GameLoop: follow the lead car on its ghost trail.
void TrainingHandler(void)
{
	unsigned char col;

	if ( pad_connected != 1 )
		return;

	if ( gTrainingDemo != 0 )
	{
		col = CameraCnt & 0x1F;
		if ( col >= 16 )
			col = 32 - col;

		SetTextColour(col * 8, 0, 0);
		PrintString(gLanguageStrings[GTXT_Demonstration], 210, 30);

		TargetCar = TRAINING_CAR;
		cameraview = (gDoInterview == 0);
		tracking_car = 1;

		if ( GameLevel == 6 )
		{
			if ( CameraCnt < *ReplayParameterPtr )
				TrainingAutoDirect();
		}
		else
		{
			camera_position.vx = DEMO_CAMERA_X;
			camera_position.vz = DEMO_CAMERA_Z;
			camera_position.vy = DEMO_CAMERA_Y;
		}

		DrawJoypad(360);
	}
	else if ( GameLevel == 2 )
	{
		DrawTasks();
	}

	if ( giInterviewState != INTERVIEW_PASSED && gTrainingDemo == 0 && ReplayMode == 8 &&
		 dist(&car_data[0].location, &car_data[TRAINING_CAR].location) > TRAINING_LOST_DIST )
	{
		gInterviewFrames = 0;
		TheRecordingCar = 0;
		giInterviewState = INTERVIEW_PASSED;
		gStopPadReads = 1;
	}

	switch ( giInterviewState )
	{
		case INTERVIEW_START:
			gCameraAngle = (gCameraAngle - 64) & 0xFFF;

			AddToGhostTrail();
			DrawGhostTrail();

			if ( gInterviewFrames > INTERVIEW_INTRO_FRAMES )
			{
				giInterviewState = INTERVIEW_RUNNING;
				gCameraAngle = 2048;
				gStopPadReads = 0;
				gInterviewFrames = 0;
				return;
			}
			break;

		case INTERVIEW_PASSED:
			gCameraAngle = (gCameraAngle - 22) & 0xFFF;
			SetTextColour(127, 127, 127);

			if ( gTrainingDemo != 0 )
			{
				snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_EndOfDemonstration]);
			}
			else if ( TheRecordingCar != 0 )
			{
				snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_EndOfTrainingSession]);
				DrawTrainingScore();
			}
			else
			{
				snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_YouLostTheLeadCar]);
			}

			giTrainingSpeechCounter = INTERVIEW_SPEECH_FRAMES;

			if ( gInterviewFrames > TRAINING_END_FRAMES )
				game_over = 1;
			break;

		case INTERVIEW_OVER:
			gCameraAngle = (gCameraAngle - 22) & 0xFFF;
			snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_YouTotalledTheCar]);
			giTrainingSpeechCounter = INTERVIEW_SPEECH_FRAMES;
			cameraview = 0;
			tracking_car = 1;

			if ( gInterviewFrames > TRAINING_END_FRAMES )
				game_over = 1;
			break;

		default:
			AddToGhostTrail();
			DrawGhostTrail();
			CloseToTrail();

			// the recording has ended
			if ( CameraCnt > *ReplayParameterPtr && giInterviewState != INTERVIEW_PASSED )
			{
				giInterviewState = INTERVIEW_PASSED;

				if ( gTrainingDemo == 0 )
					cameraview = 0;

				tracking_car = 1;
				gInterviewFrames = 0;
				gStopPadReads = 1;

				if ( gTrainingDemo == 0 )
					TaskStatus[gTrainingLesson] = 1;
			}
			break;
	}

	if ( gGivenPraiseTimer > 0 )
		gGivenPraiseTimer--;

	if ( giTrainingSpeechCounter > 0 )
	{
		if ( giTrainingSpeechCounter >= 10 )
			col = 127;
		else
			col = giTrainingSpeechCounter * 8;

		SetTextColour(col, col, col);

		if ( FastForward == 0 )
			PrintStringCentred(gszTrainingTextBuffer, 180);

		if ( giTrainingSpeechCounter-- == 1 )
			gszTrainingTextBuffer[0] = '\0';
	}

	if ( pauseflag == 0 )
		gInterviewFrames++;
}

// [0x1E22CC] [D]
void InitInterviewTasks(void)
{
	int i;

	for ( i = INTERVIEW_NUM_TASKS - 1; i >= 0; i-- )
		TaskStatus[i] = 0;
}

// [0x1E22F4] [D]
void InitInterviewGhost(void)
{
	memset(gGhostTrail, 0, sizeof(gGhostTrail));
	gCurrentGhostTrail = 0;
	gGhostWrap = 0;
}

// [0x1E232C] [D] [A]
// The ghost trail of the lead car: projects every piece, fades it, and draws the pieces from
// the newest back to the oldest as semi-transparent quads.
// NOTE: [A] psx-pc: drawn at once through Glide as the PC DrawGhostTrail (0x4e8430): the pieces in
// the PC view space (camera_position_f, inv_camera_matrix_f, MatrixRotate), the quads additive
// (the ABR 1 of the PSX page) and depth tested (PcViewPoly: the PC near plane), in place of the
// GTE projection and the OT by depth. depth is the view z (the GTE SZ); view_left / view_right
// (the screen positions only this function reads) are not set. The PSX colours, the fade and the
// order of the pieces are kept.
void DrawGhostTrail(void)
{
	static VECTOR4 view[GHOST_TRAIL_LENGTH][2];
	GHOST_TRAIL_PSX *gt, *gt0, *gt1;
	VECTOR4 p[4];
	float s[4], t[4], rgb[12];
	int i, n, next, wrapped, depth;

	if ( gTrainingDemo != 0 )
		return;

	CurrentRotationMatrix = &inv_camera_matrix_f;

	for ( i = GHOST_TRAIL_LENGTH - 1; i >= 0; i-- )
	{
		gt = &gGhostTrail[i];

		view[i][0].vx = (float)gt->left.vx - camera_position_f.vx;
		view[i][0].vy = (float)gt->left.vy - camera_position_f.vy;
		view[i][0].vz = (float)gt->left.vz - camera_position_f.vz;
		view[i][0].vw = 0.0f;
		MatrixRotate(&view[i][0]);

		view[i][1].vx = (float)gt->right.vx - camera_position_f.vx;
		view[i][1].vy = (float)gt->right.vy - camera_position_f.vy;
		view[i][1].vz = (float)gt->right.vz - camera_position_f.vz;
		view[i][1].vw = 0.0f;
		MatrixRotate(&view[i][1]);

		if ( pauseflag == 0 )
		{
			if ( gt->r != 0 )
				gt->r--;

			if ( gt->g >= 2 )
				gt->g -= 2;

			if ( gt->b >= 2 )
				gt->b -= 2;
		}

		gt->depth = ((int)view[i][0].vz + (int)view[i][1].vz) >> 1;
	}

	wrapped = 0;
	n = gCurrentGhostTrail - 2;

	if ( n < 0 )
	{
		if ( gGhostWrap == 0 )
			return;

		n += GHOST_TRAIL_LENGTH;
		wrapped = 1;
	}

	PcSetTexturedState(gGhostTexture.tpageid | 0x20, gGhostTexture.clutid);
	PcSetTrans(PC_TRANS_ADD);

	for ( ;; )
	{
		next = n + 1;
		if ( next >= GHOST_TRAIL_LENGTH )
			next = 0;

		gt0 = &gGhostTrail[n];
		gt1 = &gGhostTrail[next];

		depth = (gt0->depth + gt1->depth) >> 1;

		if ( depth > GHOST_MIN_DEPTH )
		{
			// the PSX vertices 0 1 3 2 (gt0 left, gt0 right, gt1 right, gt1 left) around the quad
			p[0] = view[n][0];
			p[1] = view[n][1];
			p[2] = view[next][1];
			p[3] = view[next][0];

			s[0] = (float)gGhostTexture.coords.u0;
			t[0] = (float)gGhostTexture.coords.v0;
			s[1] = (float)gGhostTexture.coords.u1;
			t[1] = (float)gGhostTexture.coords.v1;
			s[2] = (float)gGhostTexture.coords.u3;
			t[2] = (float)gGhostTexture.coords.v3;
			s[3] = (float)gGhostTexture.coords.u2;
			t[3] = (float)gGhostTexture.coords.v2;

			// NOTE: green and blue are swapped in the original
			for ( i = 0; i < 2; i++ )
			{
				rgb[i * 3 + 0] = (float)gt0->r * PSX_COLOUR_SCALE;
				rgb[i * 3 + 1] = (float)gt0->b * PSX_COLOUR_SCALE;
				rgb[i * 3 + 2] = (float)gt0->g * PSX_COLOUR_SCALE;
				rgb[i * 3 + 6] = (float)gt1->r * PSX_COLOUR_SCALE;
				rgb[i * 3 + 7] = (float)gt1->b * PSX_COLOUR_SCALE;
				rgb[i * 3 + 8] = (float)gt1->g * PSX_COLOUR_SCALE;
			}

			PcViewPoly(4, p, s, t, rgb);
		}

		n--;

		if ( n == gCurrentGhostTrail - 1 )
			break;

		if ( n < 0 )
		{
			if ( wrapped != 0 || gGhostWrap == 0 )
				break;

			n += GHOST_TRAIL_LENGTH;
			wrapped = 1;
		}
	}
#if 0 // the PSX code
	GHOST_TRAIL_PSX *gt, *gt0, *gt1;
	POLY_GT4 *poly;
	SVECTOR left, right;
	int i, n, next, wrapped, depth;
	int szLeft, szRight;

	if ( gTrainingDemo != 0 )
		return;

	gte_SetRotMatrix(&inv_camera_matrix);
	gte_SetTransVector(&dummy);

	for ( i = GHOST_TRAIL_LENGTH - 1; i >= 0; i-- )
	{
		gt = &gGhostTrail[i];

		left.vx = gt->left.vx - camera_position.vx;
		left.vy = gt->left.vy - camera_position.vy;
		left.vz = gt->left.vz - camera_position.vz;

		gte_ldv0(&left);
		gte_rtps();

		right.vx = gt->right.vx - camera_position.vx;
		right.vy = gt->right.vy - camera_position.vy;
		right.vz = gt->right.vz - camera_position.vz;

		gte_stsz(&szLeft);
		gte_stsxy(&left.vx);

		gte_ldv0(&right);
		gte_rtps();

		if ( pauseflag == 0 )
		{
			if ( gt->r != 0 )
				gt->r--;

			if ( gt->g >= 2 )
				gt->g -= 2;

			if ( gt->b >= 2 )
				gt->b -= 2;
		}

		gte_stsxy(&right.vx);
		gte_stsz(&szRight);

		// the screen x y, vz keeps the camera relative z
		gt->view_left = left;
		gt->view_right = right;
		gt->depth = (szLeft + szRight) >> 1;
	}

	wrapped = 0;
	n = gCurrentGhostTrail - 2;

	if ( n < 0 )
	{
		if ( gGhostWrap == 0 )
			return;

		n += GHOST_TRAIL_LENGTH;
		wrapped = 1;
	}

	for ( ;; )
	{
		next = n + 1;
		if ( next >= GHOST_TRAIL_LENGTH )
			next = 0;

		gt0 = &gGhostTrail[n];
		gt1 = &gGhostTrail[next];

		depth = (gt0->depth + gt1->depth) >> 1;

		if ( depth > GHOST_MIN_DEPTH )
		{
			poly = (POLY_GT4 *)current->primptr;
			setPolyGT4(poly);
			setSemiTrans(poly, 1);

			// NOTE: green and blue are swapped in the original
			poly->r0 = gt0->r;
			poly->g0 = gt0->b;
			poly->b0 = gt0->g;
			poly->r1 = gt0->r;
			poly->g1 = gt0->b;
			poly->b1 = gt0->g;
			poly->r2 = gt1->r;
			poly->g2 = gt1->b;
			poly->b2 = gt1->g;
			poly->r3 = gt1->r;
			poly->g3 = gt1->b;
			poly->b3 = gt1->g;

			poly->x0 = gt0->view_left.vx;
			poly->y0 = gt0->view_left.vy;
			poly->x1 = gt0->view_right.vx;
			poly->y1 = gt0->view_right.vy;
			poly->x2 = gt1->view_left.vx;
			poly->y2 = gt1->view_left.vy;
			poly->x3 = gt1->view_right.vx;
			poly->y3 = gt1->view_right.vy;

			poly->u0 = gGhostTexture.coords.u0;
			poly->v0 = gGhostTexture.coords.v0;
			poly->u1 = gGhostTexture.coords.u1;
			poly->v1 = gGhostTexture.coords.v1;
			poly->u2 = gGhostTexture.coords.u2;
			poly->v2 = gGhostTexture.coords.v2;
			poly->u3 = gGhostTexture.coords.u3;
			poly->v3 = gGhostTexture.coords.v3;

			poly->tpage = gGhostTexture.tpageid | 0x20;
			poly->clut = gGhostTexture.clutid;

			current->primptr += sizeof(POLY_GT4);
			addPrim(current->ot + (depth >> 3), poly);
		}

		n--;

		if ( n == gCurrentGhostTrail - 1 )
			break;

		if ( n < 0 )
		{
			if ( wrapped != 0 || gGhostWrap == 0 )
				break;

			n += GHOST_TRAIL_LENGTH;
			wrapped = 1;
		}
	}
#endif
}

// [0x1E282C] [D]
// Every 4th frame adds a piece (two points behind the lead car) to the ghost trail.
void AddToGhostTrail(void)
{
	GHOST_TRAIL_PSX *gt;
	IVECTOR pos;

	if ( (CameraCnt & 3) != 0 || pauseflag != 0 )
		return;

	ISetRotMatrix(&drawCarMat[TRAINING_CAR]);

	gt = &gGhostTrail[gCurrentGhostTrail];
	gt->r = 0;
	gt->g = 0;
	gt->b = 0;

	if ( gCurrentGhostTrail != 0 )
	{
		gt[-1].r = GHOST_TRAIL_COLOUR;
		gt[-1].g = GHOST_TRAIL_COLOUR;
		gt[-1].b = GHOST_TRAIL_COLOUR;
	}
	else if ( gGhostWrap != 0 )
	{
		gGhostTrail[GHOST_TRAIL_LENGTH - 1].r = GHOST_TRAIL_COLOUR;
		gGhostTrail[GHOST_TRAIL_LENGTH - 1].g = GHOST_TRAIL_COLOUR;
		gGhostTrail[GHOST_TRAIL_LENGTH - 1].b = GHOST_TRAIL_COLOUR;
	}

	pos.vx = GHOST_HALF_WIDTH;
	pos.vy = GHOST_HEIGHT;
	pos.vz = -GHOST_BEHIND;
	IMatrixRotate(&pos);
	pos.vx += car_data[TRAINING_CAR].location.vx;
	pos.vy -= car_data[TRAINING_CAR].location.vy;
	pos.vz += car_data[TRAINING_CAR].location.vz;
	gt->left = pos;

	pos.vx = -GHOST_HALF_WIDTH;
	pos.vy = GHOST_HEIGHT;
	pos.vz = -GHOST_BEHIND;
	IMatrixRotate(&pos);
	pos.vx += car_data[TRAINING_CAR].location.vx;
	pos.vy -= car_data[TRAINING_CAR].location.vy;
	pos.vz += car_data[TRAINING_CAR].location.vz;
	gt->right = pos;

	gCurrentGhostTrail++;

	if ( gCurrentGhostTrail >= GHOST_TRAIL_LENGTH )
	{
		gCurrentGhostTrail = 0;
		gGhostWrap = 1;
	}
}

// [0x1E2AB4] [D]
// Scores the player for driving on the ghost trail; warns when off it.
void CloseToTrail(void)
{
	GHOST_TRAIL_PSX *gt;
	int closest, count, n, d;

	closest = 99999999;

	if ( pauseflag != 0 || gTrainingDemo != 0 )
		return;

	if ( gOffPathTimer > 0 )
		gOffPathTimer--;

	// before the trail wraps the newest piece is not checked
	if ( gGhostWrap != 0 )
		count = GHOST_TRAIL_LENGTH;
	else if ( gCurrentGhostTrail != 0 )
		count = gCurrentGhostTrail - 1;
	else
		return;

	for ( n = count - 1; n >= 0; n-- )
	{
		gt = &gGhostTrail[n];

		d = ABS(car_data[0].location.vx - gt->left.vx) + ABS(car_data[0].location.vz - gt->left.vz) +
			ABS(car_data[0].location.vx - gt->right.vx) + ABS(car_data[0].location.vz - gt->right.vz);

		if ( d < closest )
		{
			closest = d;
			gClosestPiece = n;
		}
	}

	DrawTrainingScore();

	if ( closest < GHOST_ON_PATH && gClosestPiece != gLastScoringPiece )
	{
		gLastScoringPiece = gClosestPiece;

		if ( gGivenPraiseTimer == 0 )
		{
			snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_GoodKeepOnThePath]);
			giTrainingSpeechCounter = INTERVIEW_CRASH_FRAMES;
			gGivenPraiseTimer = -1;
		}

		giTrainingScore++;
	}

	if ( closest > GHOST_OFF_PATH )
	{
		snprintf(gszTrainingTextBuffer, sizeof(gszTrainingTextBuffer), "%s", gLanguageStrings[GTXT_DontStrayFromThePath]);
		giTrainingSpeechCounter = INTERVIEW_CRASH_FRAMES;

		if ( gOffPathTimer == 0 )
		{
			gOffPathTimer = GHOST_OFF_PATH_DELAY;
			gTrainingOffPath++;
		}
	}
}

// [0x1E2CC8] [D]
// NOTE: in the interview the penalties line prints the buffer it does not fill (as the original).
void DrawTrainingScore(void)
{
	char buffer[104];

	SetTextColour(127, 127, 127);
	SetTextColour(0, 128, 0);
	snprintf(buffer, sizeof(buffer), "%s  %d", gLanguageStrings[GTXT_Score], giTrainingScore);
	PrintString(buffer, 250, 25);

	SetTextColour(128, 0, 0);

	if ( gDoInterview == 0 )
		snprintf(buffer, sizeof(buffer), "%s  %d", gLanguageStrings[GTXT_Penalties], giSmashablesHit);

	PrintString(buffer, 25, 38);
}

// [0x1E2D70] [D]
// Shows the cones and poles of one training lesson and hides the others.
void SetTrainingModels(int lesson)
{
	MODEL *model;
	int i;

	for ( i = 0; TrainingModelNames[i] != NULL; i++ )
	{
		model = FindModelPtrWithName(TrainingModelNames[i]);

		if ( model == NULL )
			continue;

		if ( i == lesson )
			model->shape_flags &= ~SHAPE_FLAG_NOCOLLIDE;
		else
			model->shape_flags |= SHAPE_FLAG_NOCOLLIDE;
	}

	for ( i = 0; TrainingPoleNames[i] != NULL; i++ )
	{
		model = FindModelPtrWithName(TrainingPoleNames[i]);

		if ( model == NULL )
			continue;

		if ( i == lesson )
			model->shape_flags &= ~SHAPE_FLAG_NOCOLLIDE;
		else
			model->shape_flags |= SHAPE_FLAG_NOCOLLIDE;
	}
}

// [0x1E2E70] [D]
// The training laps: smash penalties, and at each new lap restores the knocked-over objects
// and in practice mode restarts the lead car on the best lap so far.
void ControlTrainingReplay(void)
{
	int last_lap, best_lap;

	last_lap = mission.last_lap;
	best_lap = mission.best_lap;

	if ( CameraCnt == *ReplayParameterPtr - 2 ||
		 (ReplayMode == 8 && dist(&car_data[0].location, &car_data[TRAINING_CAR].location) > TRAINING_LOST_DIST) )
	{
		EndOfTrainingReplay();
	}

	if ( gStopPadReads == 0 && old_smashable_count < giSmashablesHit )
		AddMissionHitPenalty(&mission, giSmashablesHit - old_smashable_count, 0);

	old_smashable_count = giSmashablesHit;

	if ( (mission.timer_flags & MISSION_TIMER_RUNNING) == 0 )
		return;

	if ( gLastLapCount >= mission.lap_count )
		return;

	if ( mission.lap_count > 0 )
		RestoreTrainingObjects();

	gLastLapCount = mission.lap_count;

	if ( gPracticeMode == 0 )
		return;

	InitPadRecording();

	// the first lap or a new best: the lead car replays the lap just driven
	if ( gLastLapCount == 1 || best_lap >= last_lap )
	{
		GhostStart = ThisCircuitRaceStart;
		memcpy(ReplayStreams[1], ReplayStreams[0], TRAINING_GHOST_STREAM_SIZE);
		TheRecordingCar = TRAINING_CAR;
		*ReplayParameterPtr = CameraCnt;
	}

	if ( mission.lap_count != 0 )
	{
		civilian_ai_data[TRAINING_CIV].ctrlState = 7;
		ReplayMode = 8;
	}

	car_data[TRAINING_CAR] = GhostStart;
	car_data[TRAINING_CAR].id = TRAINING_CAR;
	ThisCircuitRaceStart = car_data[0];
	CameraCnt = 0;
}

// [0x1E320C] [D]
// Makes car 23 the dentable lead car and allocates the object restore list.
void InitTrainingCar(void)
{
	CIV_STATE *civ;

	gLastLapCount = -1;

	civ = &civilian_ai_data[TRAINING_CIV];
	ClearMem(civ, sizeof(CIV_STATE));
	civ->wrecked = 1;
	civ->model = 0;
	civ->palette = 0;
	civ->ctrlState = 0;
	civ->id = TRAINING_CIV;
	civ->IsCopCar = 0;

	CreateDentableCar(TRAINING_CAR, 0);

	trainingObjectCount = 0;
	trainingObjects = (TRAINING_OBJECT_PSX *)mallocptr;
	mallocptr += TRAINING_MAX_OBJECTS * sizeof(TRAINING_OBJECT_PSX);
}

// [0x1E32A0] [D]
// Puts the knocked-over objects back, newest first.
void RestoreTrainingObjects(void)
{
	TRAINING_OBJECT_PSX *obj;

	while ( trainingObjectCount != 0 )
	{
		obj = &trainingObjects[--trainingObjectCount];
		obj->cop->pos.vx = obj->vx;
		obj->cop->pos.vy = obj->vy;
		obj->cop->pos.vz = obj->vz;
	}
}

// [0x1E3310] [D]
void InterviewPlaySpeech(SPEECH_QUEUE *pSpeechQueue, int sound)
{
	if ( gTrainingDemo == 0 )
		PlaySpeech(pSpeechQueue, sound);
}

// [0x1E333C] [D]
void EndOfTrainingReplay(void)
{
	civilian_ai_data[TRAINING_CIV].ctrlState = 0;
	ReplayMode = 0;
	TheRecordingCar = 0;
}
