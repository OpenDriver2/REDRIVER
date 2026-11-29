#include "driver.h"
/* Driver 1 PSX - interview / training overlay.
   IDA folder: IVIEW/INTERVIEW.C, addresses 0x1E0290-0x1E3364.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* Extra types needed only by this file (layouts from psx/types/game.h and the IDB;
   proposed for a shared PSX type header). */








/* NOTE: only primptr/ot/id are used by this file. */

typedef struct CELL_OBJECT_PSX
{
	VECTOR pos;
} CELL_OBJECT_PSX;

/* GTE/LIBGPU macros declared until the shared PsyQ headers are available. */

/* Other-file globals. */
static int classify_zone_high(int vz);
static int classify_zone_low(int vz);

/* String at 0x1E00DC and model names at 0x1E020C..0x1E028E. */

/* Data at 0x1E3358..0x1E42DC, in address order. Zero values are bss. */
int gCarCarCollision = 0;
int giInterviewState = 0;
int BrakeCount = 0;
int ReverseCount = 0;
static int unknown_1E3368, unknown_1E336C, unknown_1E3370;
short CrossoutPositions[9][2] =
{
	{ 400, 30 }, { 397, 40 }, { 399, 52 }, { 403, 63 }, { 403, 74 },
	{ 403, 83 }, { 405, 93 }, { 406, 103 }, { 414, 116 },
};
unsigned char task_max[12] = { 60, 80, 50, 30, 30, 80, 50, 80, 30, 0, 0, 0 };
JOYPAD_BUTTON_PSX JoypadButtons[8] =
{
	{ 0x0080, 0, 0 }, { 0x005B, 22, 16 }, { 0x0020, 0, 0 }, { 0x0070, 22, 16 },
	{ 0x0010, 0, 0 }, { 0x0066, 15, 0 }, { 0x0066, 28, 0 }, { 0x8000, 0, 0 },
};
unsigned char StopwatchFlash[16] = { 32, 64, 96, 127, 118, 98, 88, 78, 68, 58, 48, 38, 28, 18, 0, 0 };
INTERVIEW_TASK_PSX InterviewZoneTasks[6] =
{
	{ 13, 50, { 5, 4, 0, 3, 2, 0, 1, 2, 0, 3, 4, 0, 5 } },
	{ 13, 50, { 1, 2, 0, 3, 4, 0, 5, 4, 0, 3, 2, 0, 1 } },
	{ 13, 50, { 6, 0, 7, 8, 0, 9, 10, 0, 9, 8, 0, 7, 6 } },
	{ 13, 50, { 10, 9, 0, 8, 7, 0, 6, 7, 0, 8, 9, 0, 10 } },
	{ 12, 20, { 0 } },
	{ 0, 0, { 0 } },
};
int InterviewTime = 30;
static int unknown_1E3454;
char *TrainingModelNames[8] =
{
	"CONE_TASTIC1", "CONE_TASTIC2", "CONE_TASTIC3", "CONE_TASTIC4",
	"TRAININGCONES1", "TRAININGCONES2", "TRAININGCONES3", 0,
};
char *TrainingPoleNames[5] = { "POLE1", "POLE2", "POLE3", "POLE4", 0 };
char gszTrainingSpeechBuffer[104];
int Doing180 = 0;
static int unknown_1E34FC;
int Doing360 = 0;
static int unknown_1E3504;
char gszTrainingTextBuffer[80];
int gInterviewScore = 0;
int TimeTillFastSpin = 0;
int gInterviewFrames = 0;
int BrakeTest = 0;
int old_smashable_count = 0;
unsigned char TaskStatus[12];
int gGhostWrap = 0;
int giInterviewDamage = 0;
CAR_DATA GhostStart;
int gCurrentGhostTrail = 0;
GHOST_TRAIL_PSX gGhostTrail[40];
int giTrainingScore = 0;
char gLastScoringPiece = 0;
int TimeTillSpeed = 0;
int TimeTillAverageSpin = 0;
int trainingObjectCount = 0;
int VisitedZones[13];
int ReachedSpeed = 0;
int TurnCount180 = 0;
int TurnCount360 = 0;
int giTrainingSpeechCounter = 0;
TRAINING_OBJECT_PSX *trainingObjects = 0;
int gGivenPraiseTimer = 0;
CAR_DATA ThisCircuitRaceStart;
int MaxAngVel = 0;
unsigned char dword_1E4250[16];
static int unknown_1E4254[3];
int dword_1E4260 = 0;
int TimeTillCarCollision = 0;
int gStopwatchAngle = 0;
int ReverseTest = 0;
int gTrainingOffPath = 0;
int ReverseFlag = 0;
int MaxWheelSpeed = 0;
int gOffPathTimer = 0;
char gClosestPiece = 0;
int LastCarDam = 0;
int gLastLapCount = 0;
int gStopwatchStep = 0;
int gInterviewSpeechPlayed = 0;

/* Local helpers (forward declarations). */
void StepSimSpeech(int counter, int sound);

// [0x1E0290] [D]
// NOTE: addresses used as constants by Hex-Rays (unk_AA000, gTempCarVertDump[..],
// loc_13FFC+3) are speed thresholds in the original; kept as the numeric values
// of those addresses (0xAA000, 0xB9F??, 0x13FFF). MSVC division guards omitted.
void HandleInterviewTasks(void)
{
	int zone;
	CAR_DATA *cp;
	char pad;
	char v3;
	int v4;
	int speed;
	int angVel;
	int totalDamage;
	int i;
	int visited;
	int taskIndex;
	INTERVIEW_TASK_PSX *task;
	int matched;
	int score;
	int crashed;
	char randomValue;
	int speech;
	int damageBefore;
	int v37;
	int rev_flag;

	SetTextColour(0x7F, 0x7F, 0x7F);
	zone = 0;
	if ( gTrainingDemo != 0 )
		cp = &car_data[23];
	else
		cp = &car_data[PlayerCar];
	if ( gTrainingDemo != 0 || NoPlayerControl != 0 )
		pad = gPlayerPad;
	else
		pad = padd;
	if ( gDoTraining != 0 )
	{
		AddToGhostTrail();
		DrawGhostTrail();
	}
	if ( gTrainingDemo != 0 )
	{
		v3 = CameraCnt & 0x1F;
		if ( (CameraCnt & 0x1F) >= 0x10 )
			v3 = 32 - (CameraCnt & 0x1F);
		SetTextColour(8 * v3, 0, 0);
		PrintString("Demonstration", 210, 30);
		TargetCar = 23;
		cameraview = 1;
		tracking_car = 1;
		camera_position.vx = -10500;
		camera_position.vz = -15000;
		camera_position.vy = -500;
		DrawJoypad(20);
	}
	else
	{
		DrawStopwatch();
	}
	DrawTasks();
	if ( pauseflag == 0 )
		++gInterviewFrames;
	switch ( giInterviewState )
	{
		case 0:
		case 4:
			if ( NoPlayerControl == 0 )
				gCameraAngle = (gCameraAngle + 64) & 0xFFF;
			if ( giInterviewState == 0 )
			{
				giTrainingSpeechCounter = 31;
				if ( gTrainingDemo != 0 )
					sprintf(gszTrainingSpeechBuffer, "Now Pay Attention...");
				else
					sprintf(gszTrainingSpeechBuffer, "Show us what you can do...");
			}
			giInterviewState = 4;
			gInterviewSpeechPlayed = 0;
			if ( gInterviewFrames >= 61 )
			{
				giInterviewState = 1;
				gCameraAngle = 2048;
				gStopPadReads = 0;
				gInterviewFrames = 0;
				return;
			}
			goto show_speech;
		case 2:
			if ( NoPlayerControl == 0 )
				gCameraAngle = (gCameraAngle - 22) & 0xFFF;
			if ( gTrainingDemo == 0 )
				giTrainingSpeechCounter = 31;
			sprintf(gszTrainingSpeechBuffer, "That's it.  You get the job.");
			if ( gInterviewSpeechPlayed == 0 )
			{
				gInterviewSpeechPlayed = 1;
				InterviewPlaySpeech(&gSpeechQueue, 107);
			}
			if ( IsSpeechQueueEmpty(&gSpeechQueue) != 0 )
			{
				gMissionCompleted = 1;
				game_over = 1;
			}
show_speech:
			if ( giTrainingSpeechCounter > 0 )
			{
				if ( giTrainingSpeechCounter >= 13 )
					v4 = 127;
				else
					v4 = 8 * giTrainingSpeechCounter;
				SetTextColour(v4, v4, v4);
				if ( FastForward == 0 )
					PrintStringCentred(gszTrainingSpeechBuffer, 180);
				if ( giTrainingSpeechCounter-- == 1 )
					sprintf(gszTrainingTextBuffer, "");
			}
			return;
		case 3:
			if ( gTrainingDemo == 0 )
				gCameraAngle = (gCameraAngle - 22) & 0xFFF;
			if ( giInterviewDamage == 4 )
			{
				giTrainingSpeechCounter = 31;
				sprintf(gszTrainingSpeechBuffer, "The car's wrecked.  Get out of my sight.");
				speech = 105;
			}
			else
			{
				giTrainingSpeechCounter = 31;
				sprintf(gszTrainingSpeechBuffer, "You ran out of time!  Loser...");
				speech = 106;
			}
			if ( gInterviewSpeechPlayed == 0 )
			{
				gInterviewSpeechPlayed = 1;
				InterviewPlaySpeech(&gSpeechQueue, speech);
			}
			if ( gTrainingDemo == 0 )
				cameraview = 0;
			tracking_car = 1;
			if ( IsSpeechQueueEmpty(&gSpeechQueue) != 0 )
				game_over = 1;
			goto show_speech;
		default:
			break;
	}
	if ( gStopwatchAngle < 4096 )
	{
		if ( pauseflag == 0 )
			gStopwatchAngle += gStopwatchStep;
		goto measure;
	}
	gStopPadReads = 1;
measure:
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
	if ( MaxWheelSpeed < speed )
		MaxWheelSpeed = speed;
	angVel = cp->st.v[11] >> 12;
	if ( angVel < 0 )
		angVel = -angVel;
	if ( MaxAngVel < angVel )
		MaxAngVel = angVel;
	totalDamage = cp->totalDamage;
	if ( giInterviewDamage == 4 )
	{
		giInterviewState = 3;
		gStopPadReads = 1;
		gInterviewFrames = 0;
		return;
	}
	if ( (cp->location.vx + 17407) >= 0x1000 )
	{
		if ( (cp->location.vx + 7393) >= 0x10E2 )
			zone = 0;
		else if ( (cp->location.vz + 10240) >= 0x1000 )
			zone = classify_zone_high(cp->location.vz);
		else
			zone = 6;
	}
	else if ( (cp->location.vz + 10240) >= 0x1000 )
	{
		zone = classify_zone_low(cp->location.vz);
	}
	else
	{
		zone = 5;
	}
	if ( zone == VisitedZones[0] )
		goto spin_checks;
	for ( i = 11; i >= 0; --i )
		VisitedZones[i + 1] = VisitedZones[i];
	VisitedZones[0] = zone;
	taskIndex = 5;
	task = &InterviewZoneTasks[5];
	while ( taskIndex >= 0 )
	{
		matched = 1;
		for ( i = 0; i < task->count; ++i )
		{
			if ( task->zones[i] != VisitedZones[i] )
			{
				matched = 0;
				break;
			}
		}
		if ( matched )
		{
			score = task->score;
			TimeTillSpeed = 0;
			TimeTillAverageSpin = 0;
			TimeTillFastSpin = 0;
			gInterviewScore += score;
			CompleteInterviewTask(taskIndex < 4 ? 2 : 8);
		}
		--taskIndex;
		--task;
	}
spin_checks:
	visited = angVel < 301;
	if ( visited )
	{
		Doing360 = 0;
	}
	else if ( Doing360 != 0 )
	{
		if ( TurnCount360 != 0 )
			--TurnCount360;
		else if ( CompleteInterviewTask(4) != 0 )
		{
			InterviewPlaySpeech(&gSpeechQueue, 104);
			visited = angVel < 251;
			goto spin180;
		}
	}
	else
	{
		Doing360 = 1;
		TurnCount360 = 35;
	}
spin180:
	if ( visited )
	{
		Doing180 = 0;
	}
	else if ( Doing180 != 0 )
	{
		if ( TurnCount180 != 0 )
			--TurnCount180;
		else
			CompleteInterviewTask(3);
	}
	else if ( (pad & 0x10) != 0 )
	{
		Doing180 = 1;
		TurnCount180 = 20;
	}
	if ( TimeTillSpeed > 0 )
		--TimeTillSpeed;
	if ( TimeTillAverageSpin > 0 )
		--TimeTillAverageSpin;
	if ( TimeTillFastSpin > 0 )
		--TimeTillFastSpin;
	if ( TimeTillCarCollision > 0 )
		--TimeTillCarCollision;
	if ( dword_1E4260 > 0 )
		--dword_1E4260;
	crashed = 0;
	if ( gCarCarCollision != 0 && TimeTillCarCollision == 0 )
	{
		crashed = 1;
		TimeTillCarCollision = 30;
		sprintf(gszTrainingSpeechBuffer, "You hit that car!");
		giTrainingSpeechCounter = 25;
		randomValue = Random(CameraCnt);
		speech = (randomValue & 1) != 0 ? 102 : 101;
		InterviewPlaySpeech(&gSpeechQueue, speech);
	}
	damageBefore = totalDamage;
	if ( totalDamage - LastCarDam >= 2 && TimeTillCarCollision == 0 )
	{
		TimeTillCarCollision = 30;
		giTrainingSpeechCounter = 25;
		sprintf(gszTrainingSpeechBuffer, "Watch the paintjob!!!");
		crashed = 1;
		randomValue = Random(CameraCnt);
		speech = (randomValue & 1) != 0 ? 100 : 101;
		InterviewPlaySpeech(&gSpeechQueue, speech);
	}
	LastCarDam = damageBefore;
	gCarCarCollision = 0;
	if ( crashed != 0 && giInterviewDamage < 4 )
		++giInterviewDamage;
	if ( ReverseFlag != 0 )
	{
		v37 = angVel < 201;
		if ( speed < 101 )
		{
			if ( v37 || ReverseTest == 0 )
			{
				ReverseTest = 0;
				ReverseCount = 20;
			}
			else
			{
				if ( ReverseCount == 0 )
				{
					CompleteInterviewTask(5);
					goto brake_check;
				}
				--ReverseCount;
			}
brake_check:
			if ( 0xAA000 >= cp->wheel_speed )
			{
				if ( (pad & 0x80) == 0 || crashed != 0 )
					BrakeTest = 0;
			}
			else
			{
				BrakeTest = 1;
				BrakeCount = 20;
			}
			if ( BrakeTest != 0 )
			{
				if ( BrakeCount != 0 )
					--BrakeCount;
				else
					CompleteInterviewTask(7);
			}
			if ( 0xB9FBC > cp->wheel_speed )
				++ReachedSpeed;
			if ( crashed != 0 || cp->wheel_speed < 0 )
				ReachedSpeed = 0;
			if ( ReachedSpeed >= 6 )
			{
				if ( 0x13FFF >= cp->wheel_speed )
				{
					if ( CompleteInterviewTask(6) != 0 )
						InterviewPlaySpeech(&gSpeechQueue, 103);
					ReachedSpeed = 0;
				}
			}
			if ( (pad & 0x20) != 0 && speed >= 51 )
				CompleteInterviewTask(0);
			if ( (pad & 0x10) != 0 && speed >= 51 )
				CompleteInterviewTask(1);
			rev_flag = 0;
		}
		else
		{
			ReverseTest = 1;
			rev_flag = 1;
		}
		if ( rev_flag != 0 )
		{
			v37 = angVel < 201;
			goto brake_check;
		}
	}
}

static int classify_zone_high(int vz)
{
	if ( (vz + 13312) >= 0xC00 )
	{
		if ( (vz + 0x4000) >= 0xC00 )
		{
			if ( (vz + 19456) >= 0xC00 )
				return (vz + 23552) < 0x1000 ? 10 : 0;
			return 9;
		}
		return 8;
	}
	return 7;
}

static int classify_zone_low(int vz)
{
	if ( (vz + 13312) >= 0xC00 )
	{
		if ( (vz + 0x4000) >= 0xC00 )
		{
			if ( (vz + 19456) >= 0xC00 )
				return (vz + 23552) < 0x1000 ? 1 : 0;
			return 2;
		}
		return 3;
	}
	return 4;
}

// [0x1E1008] [D]
// NOTE: the MSVC divide-by-zero guard on `60 * InterviewTime` is omitted.
void InitInterview(void)
{
	int i;
	unsigned int *p;

	LastCarDam = 0;
	MaxAngVel = 0;
	MaxWheelSpeed = 0;
	TimeTillSpeed = 0;
	gMissionCompleted = 0;
	TimeTillAverageSpin = 0;
	TimeTillFastSpin = 0;
	TimeTillCarCollision = 10;
	gInterviewFrames = 0;
	ReachedSpeed = 0;
	p = (unsigned int *)&dword_1E4250[15];
	for ( i = 0; i < 13; ++i )
		*p-- = 255;
	dword_1E4250[9] += 2;
	dword_1E4250[11] -= 2;
	giInterviewState = 0;
	gStopwatchAngle = 0;
	gCameraAngle = 2048;
	gStopPadReads = 1;
	cameraview = 0;
	tracking_car = 1;
	gInterviewScore = 5000;
	giInterviewDamage = 0;
	gStopwatchStep = 4096 / (60 * InterviewTime);
	InitInterviewTasks();
	InstantCivCar(-16000, 200, -10000, 1024, 0);
	InstantCivCar(-16000, 200, -14000, 1024, 0);
	InstantCivCar(-12800, 200, -10200, 1024, 0);
	InstantCivCar(-4700, 200, -9000, 3072, 0);
	InstantCivCar(-4700, 200, -14000, 3072, 0);
	InstantCivCar(-8200, 200, -20000, 3072, 0);
	InitInterviewGhost();
	giInterviewState = 0;
	if ( gTrainingDemo != 0 )
		sprintf(gszTrainingTextBuffer, "Now Pay Attention...");
	else
		sprintf(gszTrainingTextBuffer, "Follow my leader...");
}

// [0x1E1248] [D]
// LIBGPU: setPolyFT4, addPrim(current->ot + 1, primptr).
void DrawStopwatch(void)
{
	POLY_FT4 *primptr;
	unsigned char v1;
	unsigned char v2;
	unsigned char v3;
	DB *db;
	LINE_F2 *hand;
	int v6;
	DB *db2;
	short handX, handY;

	primptr = (POLY_FT4 *)current->primptr;
	primptr->y0 = 14;
	primptr->y1 = 14;
	primptr->y2 = 96;
	primptr->y3 = 96;
	primptr->x0 = 12;
	primptr->x1 = 108;
	primptr->x2 = 12;
	primptr->x3 = 108;
	primptr->u0 = gStopwatchTexture.coords.u0;
	primptr->v0 = gStopwatchTexture.coords.v0;
	primptr->u1 = gStopwatchTexture.coords.u1;
	primptr->v1 = gStopwatchTexture.coords.v1;
	primptr->u2 = gStopwatchTexture.coords.u2;
	primptr->v2 = gStopwatchTexture.coords.v2;
	primptr->u3 = gStopwatchTexture.coords.u3;
	v1 = gStopwatchTexture.coords.v3;
	setPolyFT4(primptr);
	primptr->v3 = v1;
	if ( gStopwatchAngle >= 3073 )
	{
		v3 = StopwatchFlash[CameraCnt & 0xF];
		primptr->r0 = v3 + 0x80;
		v2 = 0x80 - v3;
	}
	else
	{
		v2 = 0x80;
		primptr->r0 = 0x80;
	}
	primptr->g0 = v2;
	primptr->b0 = v2;
	db = current;
	primptr->tpage = gStopwatchTexture.tpageid | 0x20;
	primptr->clut = gStopwatchTexture.clutid;
	addPrim(&db->ot[1], primptr);
	v6 = 2 * (gStopwatchAngle & 0xFFF);
	db->primptr += sizeof(POLY_FT4);
	/* the hand: a line from the centre (60, 70) */
	hand = (LINE_F2 *)db->primptr;
	handX = ((60 * rcossin_tbl[v6]) >> 13) + 60;
	handY = ((-20 * rcossin_tbl[v6 + 1]) >> 12) + 70;
	hand->x0 = 60;
	hand->y0 = 70;
	hand->x1 = handX;
	hand->r0 = 40;
	hand->g0 = 40;
	hand->b0 = 40;
	setLineF2(hand);
	hand->y1 = handY;
	db2 = current;
	addPrim(db2->ot, hand);
	db2->primptr += sizeof(LINE_F2);
}

// [0x1E14D4] [D]
void DrawTasks(void)
{
	POLY_FT4 *primptr;
	int grown;
	int done;
	DB *db;
	int i;
	unsigned char *status;
	int crossed;

	primptr = (POLY_FT4 *)current->primptr;
	primptr->y0 = 10;
	primptr->y1 = 10;
	primptr->x1 = 508;
	primptr->x3 = 508;
	primptr->x0 = 380;
	primptr->x2 = 380;
	primptr->y2 = 131;
	primptr->y3 = 131;
	primptr->u0 = gTasksTexture.coords.u0;
	primptr->v0 = gTasksTexture.coords.v0;
	primptr->u1 = gTasksTexture.coords.u1;
	primptr->v1 = gTasksTexture.coords.v1;
	primptr->u2 = gTasksTexture.coords.u2;
	grown = 0;
	primptr->v2 = gTasksTexture.coords.v2;
	primptr->u3 = gTasksTexture.coords.u3;
	primptr->v3 = gTasksTexture.coords.v3;
	setPolyFT4(primptr);
	primptr->r0 = 100;
	primptr->g0 = 100;
	primptr->b0 = 100;
	primptr->tpage = gTasksTexture.tpageid | 0x20;
	done = 0;
	primptr->clut = gTasksTexture.clutid;
	db = current;
	addPrim(&db->ot[3], primptr);
	db->primptr += sizeof(POLY_FT4);
	status = TaskStatus;
	for ( i = 0; i < 9; ++i )
	{
		if ( *status != 0 )
		{
			if ( grown == 0 )
				grown = HandleCrossouts(i);
			if ( TaskStatus[i] >= 2 )
				DrawScaledLine(i);
			++done;
		}
		++status;
	}
	DrawCrossout();
	if ( done == 9 && giInterviewState != 2 )
	{
		gInterviewFrames = 0;
		giInterviewState = 2;
		cameraview = 0;
		tracking_car = 1;
	}
}

// [0x1E16D8] [D]
void DrawJoypad(int x)
{
	short left;
	short right;
	POLY_FT4 *primptr;
	unsigned char v4;
	DB *db;
	unsigned int v6;
	int v7;
	char *v8;
	int i;
	JOYPAD_BUTTON_PSX *button;
	short bx;
	short bx2;
	POLY_FT4 *lit;
	short y;
	short y1;
	DB *db2;

	left = x;
	right = x + 128;
	primptr = (POLY_FT4 *)current->primptr;
	primptr->y0 = 10;
	primptr->y1 = 10;
	primptr->x1 = right;
	primptr->x3 = right;
	primptr->x0 = left;
	primptr->x2 = left;
	primptr->y2 = 70;
	primptr->y3 = 70;
	primptr->u0 = gJoypadTexture.coords.u0;
	primptr->v0 = gJoypadTexture.coords.v0;
	primptr->u1 = gJoypadTexture.coords.u1;
	primptr->v1 = gJoypadTexture.coords.v1;
	primptr->u2 = gJoypadTexture.coords.u2;
	primptr->v2 = gJoypadTexture.coords.v2;
	primptr->u3 = gJoypadTexture.coords.u3;
	v4 = gJoypadTexture.coords.v3;
	setPolyFT4(primptr);
	primptr->r0 = 100;
	primptr->g0 = 100;
	primptr->b0 = 100;
	primptr->v3 = v4;
	primptr->tpage = gJoypadTexture.tpageid | 0x20;
	primptr->clut = gJoypadTexture.clutid;
	db = current;
	addPrim(&db->ot[3], primptr);
	v6 = gPlayerPad & 0xFFFF5FFF;
	v7 = gPlayerSteer;
	v8 = db->primptr;
	gPlayerPad = v6;
	db->primptr = v8 + sizeof(POLY_FT4);
	if ( v7 < -20 )
		gPlayerPad = v6 | 0x8000;
	if ( v7 >= 21 )
		gPlayerPad |= 0x2000;
	i = 0;
	if ( CameraCnt >= *ReplayParameterPtr )
		gPlayerPad = 16;
	button = JoypadButtons;
	do
	{
		if ( (gPlayerPad & button->mask) != 0 )
		{
			bx = left + button->x;
			bx2 = bx - 15;
			lit = (POLY_FT4 *)current->primptr;
			y = button->y;
			bx += 15;
			y1 = y + 1;
			y += 19;
			lit->x0 = bx2;
			lit->y0 = y1;
			lit->x1 = bx;
			lit->y1 = y1;
			lit->x2 = bx2;
			lit->y2 = y;
			lit->x3 = bx;
			lit->y3 = y;
			lit->u0 = flare_texture.coords.u0;
			lit->v0 = flare_texture.coords.v0;
			lit->u1 = flare_texture.coords.u1;
			lit->v1 = flare_texture.coords.v1;
			lit->u2 = flare_texture.coords.u2;
			lit->v2 = flare_texture.coords.v2;
			lit->u3 = flare_texture.coords.u3;
			y1 = flare_texture.coords.v3;
			setPolyFT4(lit);
			lit->r0 = 80;
			lit->g0 = 80;
			lit->b0 = 80;
			lit->v3 = y1;
			lit->code = 46;
			db2 = current;
			lit->tpage = flare_texture.tpageid | 0x20;
			lit->clut = flare_texture.clutid;
			addPrim(&db2->ot[2], lit);
			db2->primptr += sizeof(POLY_FT4);
		}
		++i;
		++button;
	}
	while ( i < 8 );
}

// [0x1E19E4] [D]
int CompleteInterviewTask(int task)
{
	if ( TaskStatus[task] == 0 )
	{
		TaskStatus[task] = 1;
		return 1;
	}
	return 0;
}

// [0x1E1A14] [D]
void DrawScaledLine(int task)
{
	short *pos;
	unsigned char length;
	short right;
	POLY_FT4 *primptr;
	short bottom;
	DB *db;

	pos = CrossoutPositions[task];
	length = TaskStatus[task];
	right = pos[0] + length;
	primptr = (POLY_FT4 *)current->primptr;
	bottom = pos[1];
	primptr->y0 = bottom;
	primptr->y1 = bottom;
	bottom += 8;
	primptr->x0 = pos[0];
	primptr->x2 = pos[0];
	primptr->x1 = right;
	primptr->y2 = bottom;
	primptr->x3 = right;
	primptr->y3 = bottom;
	primptr->u0 = gLineTexture.coords.u0;
	primptr->v0 = gLineTexture.coords.v0;
	primptr->u1 = gLineTexture.coords.u0 + length;
	primptr->v1 = gLineTexture.coords.v1;
	primptr->u2 = gLineTexture.coords.u0;
	primptr->v2 = gLineTexture.coords.v2;
	primptr->u3 = gLineTexture.coords.u0 + length;
	primptr->v3 = gLineTexture.coords.v3;
	setPolyFT4(primptr);
	primptr->r0 = 0x80;
	primptr->g0 = 0x80;
	primptr->b0 = 0x80;
	db = current;
	primptr->tpage = gLineTexture.tpageid | 0x20;
	primptr->clut = gLineTexture.clutid;
	addPrim(&db->ot[2], primptr);
	db->primptr += sizeof(POLY_FT4);
}

// [0x1E1B70] [D]
int HandleCrossouts(int task)
{
	unsigned char *status;
	unsigned char *max;
	int grown;

	status = &TaskStatus[task];
	max = &task_max[task];
	if ( *status >= *max )
		return 0;
	grown = *status + 19;
	*status = grown;
	if ( *max < grown )
		*status = *max;
	return 1;
}

// [0x1E1BCC] [D]
void DrawCrossout(void)
{
	int i;
	int x1;
	int x0;
	POLY_FT4 *primptr;
	unsigned char v4;
	DB *db;

	i = 0;
	if ( giInterviewDamage > 0 )
	{
		x1 = 410;
		x0 = 396;
		do
		{
			primptr = (POLY_FT4 *)current->primptr;
			primptr->x0 = x0;
			primptr->y0 = 16;
			primptr->x1 = x1;
			primptr->y1 = 16;
			primptr->x2 = x0;
			primptr->y2 = 32;
			primptr->x3 = x1;
			primptr->y3 = 32;
			primptr->u0 = gCrossTexture.coords.u0;
			primptr->v0 = gCrossTexture.coords.v0;
			primptr->u1 = gCrossTexture.coords.u1;
			primptr->v1 = gCrossTexture.coords.v1;
			primptr->u2 = gCrossTexture.coords.u2;
			primptr->v2 = gCrossTexture.coords.v2;
			primptr->u3 = gCrossTexture.coords.u3;
			v4 = gCrossTexture.coords.v3;
			setPolyFT4(primptr);
			primptr->r0 = 0x80;
			primptr->g0 = 0x80;
			primptr->b0 = 0x80;
			primptr->v3 = v4;
			primptr->tpage = gCrossTexture.tpageid | 0x20;
			++i;
			primptr->clut = gCrossTexture.clutid;
			db = current;
			x1 += 28;
			addPrim(&db->ot[2], primptr);
			x0 += 28;
			db->primptr += sizeof(POLY_FT4);
		}
		while ( i < giInterviewDamage );
	}
}

// [0x1E1D30] [D]
void InitTrainingMode(void)
{
	InitInterviewGhost();
	giTrainingScore = 0;
	gTrainingOffPath = 0;
	old_smashable_count = 0;
	gOffPathTimer = 15;
	giInterviewState = 0;
	if ( gTrainingDemo != 0 )
	{
		sprintf(gszTrainingTextBuffer, "Now Pay Attention...");
		gStopPadReads = 0;
	}
	else
	{
		sprintf(gszTrainingTextBuffer, "Follow my leader...");
	}
	giTrainingSpeechCounter = 31;
	gGivenPraiseTimer = 120;
	camera_position.vy = -200;
	CameraPos.vy = -200;
	gCameraAngle = 2048;
	InitialiseDenting();
	SpoolSYNC();
	InitMap();
}

// [0x1E1E08] [D]
void TrainingHandler(void)
{
	char v0;
	int frames;
	unsigned char v2;

	if ( pad_connected == 1 )
	{
		if ( gTrainingDemo != 0 )
		{
			v0 = CameraCnt & 0x1F;
			if ( (CameraCnt & 0x1F) >= 0x10 )
				v0 = 32 - (CameraCnt & 0x1F);
			SetTextColour(8 * v0, 0, 0);
			PrintString("Demonstration", 210, 30);
			TargetCar = 23;
			cameraview = gDoInterview == 0;
			tracking_car = 1;
			if ( GameLevel == 6 )
			{
				if ( CameraCnt < *ReplayParameterPtr )
					TrainingAutoDirect();
			}
			else
			{
				camera_position.vx = -10500;
				camera_position.vz = -15000;
				camera_position.vy = -500;
			}
			DrawJoypad(360);
		}
		else if ( GameLevel == 2 )
		{
			DrawTasks();
		}
		if ( giInterviewState != 2 && gTrainingDemo == 0 && ReplayMode == 8
		  && dist(&car_data[0].location, &car_data[23].location) > 40000 )
		{
			gInterviewFrames = 0;
			TheRecordingCar = 0;
			giInterviewState = 2;
			gStopPadReads = 1;
		}
		switch ( giInterviewState )
		{
			case 0:
				gCameraAngle = (gCameraAngle - 64) & 0xFFF;
				AddToGhostTrail();
				DrawGhostTrail();
				if ( gInterviewFrames >= 61 )
				{
					giInterviewState = 1;
					gCameraAngle = 2048;
					gStopPadReads = 0;
					gInterviewFrames = 0;
					return;
				}
				goto frame_done;
			case 2:
				gCameraAngle = (gCameraAngle - 22) & 0xFFF;
				SetTextColour(0x7F, 0x7F, 0x7F);
				if ( gTrainingDemo != 0 )
					sprintf(gszTrainingTextBuffer, "End of Demonstration.");
				else if ( TheRecordingCar != 0 )
				{
					sprintf(gszTrainingTextBuffer, "End of training session.");
					DrawTrainingScore();
				}
				else
				{
					sprintf(gszTrainingTextBuffer, "You Lost The Lead Car!");
				}
				frames = gInterviewFrames;
				giTrainingSpeechCounter = 31;
				break;
			case 3:
				gCameraAngle = (gCameraAngle - 22) & 0xFFF;
				sprintf(gszTrainingTextBuffer, "You totalled the car!");
				giTrainingSpeechCounter = 31;
				cameraview = 0;
				frames = gInterviewFrames;
				tracking_car = 1;
				break;
			default:
				AddToGhostTrail();
				DrawGhostTrail();
				CloseToTrail();
				if ( *ReplayParameterPtr < CameraCnt && giInterviewState != 2 )
				{
					giInterviewState = 2;
					if ( gTrainingDemo == 0 )
						cameraview = 0;
					tracking_car = 1;
					gInterviewFrames = 0;
					gStopPadReads = 1;
					if ( gTrainingDemo == 0 )
						TaskStatus[gTrainingLesson] = 1;
				}
				goto frame_done;
		}
		if ( frames >= 121 )
			game_over = 1;
frame_done:
		if ( gGivenPraiseTimer > 0 )
			--gGivenPraiseTimer;
		if ( giTrainingSpeechCounter > 0 )
		{
			if ( giTrainingSpeechCounter >= 10 )
				v2 = 127;
			else
				v2 = 8 * giTrainingSpeechCounter;
			SetTextColour(v2, v2, v2);
			if ( FastForward == 0 )
				PrintStringCentred(gszTrainingTextBuffer, 180);
			if ( giTrainingSpeechCounter-- == 1 )
				sprintf(gszTrainingTextBuffer, "");
		}
		if ( pauseflag == 0 )
			++gInterviewFrames;
	}
}

// [0x1E22CC] [D]
void InitInterviewTasks(void)
{
	int i;

	for ( i = 8; i >= 0; --i )
		TaskStatus[i] = 0;
}

// [0x1E22F4] [D]
void InitInterviewGhost(void)
{
	memset(gGhostTrail, 0, sizeof(gGhostTrail));
	gCurrentGhostTrail = 0;
	gGhostWrap = 0;
}

// [0x1E232C] [D]
// GTE: SetRotMatrix, gte_ldtr, gte_ldv0, gte_rtps, gte_stsxy, gte_stsz;
// LIBGPU: setPolyGT4, setSemiTrans, addPrim.
// NOTE: the two GTE store sequences are used to project the left and right
// edge of each trail piece; the decompiled locals v23..v34 hold their SZ values.
void DrawGhostTrail(void)
{
	int wrapped;
	int i;
	GHOST_TRAIL_PSX *gt;
	int r;
	unsigned int g;
	unsigned int b;
	int n;
	GHOST_TRAIL_PSX *gt0;
	int v17;
	int next;
	GHOST_TRAIL_PSX *gt1;
	POLY_GT4 *primptr;
	DB *db;
	int otIndex;
	DVECTOR sxy[2];
	int sz0;
	int sz1;

	wrapped = 0;
	if ( gTrainingDemo == 0 )
	{
		SetRotMatrix(&inv_camera_matrix);
		gte_ldtr(dummy.vx, dummy.vy, dummy.vz);
		i = 39;
		gt = &gGhostTrail[39];
		do
		{
			SVECTOR left, right;
			left.vx = gt->left.vx - camera_position.vx;
			left.vy = gt->left.vy - camera_position.vy;
			left.vz = gt->left.vz - camera_position.vz;
			gte_ldv0(&left);
			gte_rtps();
			gte_stsz(&sz0);
			gte_stsxy(&sxy[0]);
			right.vx = gt->right.vx - camera_position.vx;
			right.vy = gt->right.vy - camera_position.vy;
			right.vz = gt->right.vz - camera_position.vz;
			gte_ldv0(&right);
			gte_rtps();
			gte_stsxy(&sxy[1]);
			gte_stsz(&sz1);
			if ( pauseflag == 0 )
			{
				r = gt->r;
				if ( r != 0 )
					gt->r = r - 1;
				g = gt->g;
				if ( g >= 2 )
					gt->g = g - 2;
				b = gt->b;
				if ( b >= 2 )
					gt->b = b - 2;
			}
			gt->view_left.vx = sxy[0].vx;
			gt->view_left.vy = sxy[0].vy;
			gt->view_left.vz = sz0;
			gt->view_right.vx = sxy[1].vx;
			gt->view_right.vy = sxy[1].vy;
			gt->view_right.vz = sz1;
			gt->depth = (sz0 + sz1) >> 1;
			--i;
			--gt;
		}
		while ( i != -1 );
		n = gCurrentGhostTrail - 2;
		if ( n < 0 )
		{
			n = gCurrentGhostTrail + 38;
			if ( gGhostWrap == 0 )
				return;
			wrapped = 1;
		}
		gt0 = &gGhostTrail[n];
		v17 = n;
		for ( ;; )
		{
			next = n + 1;
			if ( next >= 40 )
				next = 0;
			r = gGhostTrail[v17].r;
			g = gGhostTrail[v17].g;
			gt1 = &gGhostTrail[next];
			b = gGhostTrail[v17].b;
			otIndex = (gt0->depth + gt1->depth) >> 1;
			if ( otIndex >= 51 )
			{
				primptr = (POLY_GT4 *)current->primptr;
				setPolyGT4(primptr);
				setSemiTrans(primptr, 1);
				/* NOTE: the original stores green/blue swapped into the poly. */
				primptr->r0 = r;
				primptr->g0 = b;
				primptr->b0 = g;
				primptr->r1 = r;
				primptr->g1 = b;
				primptr->b1 = g;
				primptr->r2 = gt1->r;
				primptr->g2 = gt1->b;
				primptr->b2 = gt1->g;
				primptr->r3 = gt1->r;
				primptr->g3 = gt1->b;
				primptr->b3 = gt1->g;
				primptr->x0 = gGhostTrail[v17].view_left.vx;
				primptr->y0 = gGhostTrail[v17].view_left.vy;
				primptr->x1 = gGhostTrail[v17].view_right.vx;
				primptr->y1 = gGhostTrail[v17].view_right.vy;
				primptr->x2 = gGhostTrail[next].view_left.vx;
				primptr->y2 = gGhostTrail[next].view_left.vy;
				primptr->x3 = gGhostTrail[next].view_right.vx;
				primptr->y3 = gGhostTrail[next].view_right.vy;
				primptr->u0 = gGhostTexture.coords.u0;
				primptr->v0 = gGhostTexture.coords.v0;
				primptr->u1 = gGhostTexture.coords.u1;
				primptr->v1 = gGhostTexture.coords.v1;
				primptr->u2 = gGhostTexture.coords.u2;
				primptr->v2 = gGhostTexture.coords.v2;
				primptr->u3 = gGhostTexture.coords.u3;
				primptr->v3 = gGhostTexture.coords.v3;
				db = current;
				primptr->tpage = gGhostTexture.tpageid | 0x20;
				primptr->clut = gGhostTexture.clutid;
				otIndex >>= 3;
				db->primptr += sizeof(POLY_GT4);
				addPrim(&db->ot[otIndex], primptr);
			}
			--gt0;
			--n;
			--v17;
			if ( n == gCurrentGhostTrail - 1 )
				break;
			next = n + 1;
			if ( n < 0 )
			{
				if ( wrapped == 0 )
				{
					gt0 += 40;
					if ( gGhostWrap != 0 )
					{
						v17 += 40;
						n += 40;
						wrapped = 1;
						continue;
					}
				}
				return;
			}
		}
	}
}

// [0x1E282C] [D]
void AddToGhostTrail(void)
{
	VECTOR pos;

	if ( (CameraCnt & 3) == 0 && pauseflag == 0 )
	{
		SetRotMatrix(&drawCarMat[23]);
		gGhostTrail[gCurrentGhostTrail].r = 0;
		gGhostTrail[gCurrentGhostTrail].g = 0;
		gGhostTrail[gCurrentGhostTrail].b = 0;
		if ( gCurrentGhostTrail != 0 )
		{
			gGhostTrail[gCurrentGhostTrail - 1].r = 80;
			gGhostTrail[gCurrentGhostTrail - 1].g = 80;
			gGhostTrail[gCurrentGhostTrail - 1].b = 80;
		}
		else if ( gGhostWrap != 0 )
		{
			gGhostTrail[39].r = 80;
			gGhostTrail[39].g = 80;
			gGhostTrail[39].b = 80;
		}
		pos.vx = 200;
		pos.vy = 140;
		pos.vz = -200;
		MatrixRotate(&pos);
		pos.vx += car_data[23].location.vx;
		pos.vz += car_data[23].location.vz;
		pos.vy -= car_data[23].location.vy;
		gGhostTrail[gCurrentGhostTrail].left = pos;
		pos.vx = -200;
		pos.vy = 140;
		pos.vz = -200;
		MatrixRotate(&pos);
		pos.vx += car_data[23].location.vx;
		pos.vy -= car_data[23].location.vy;
		pos.vz += car_data[23].location.vz;
		gGhostTrail[gCurrentGhostTrail].right = pos;
		++gCurrentGhostTrail;
		if ( gCurrentGhostTrail >= 40 )
		{
			gCurrentGhostTrail = 0;
			gGhostWrap = 1;
		}
	}
}

// [0x1E2AB4] [D]
void CloseToTrail(void)
{
	int closest;
	int last;
	int n;
	GHOST_TRAIL_PSX *gt;
	int dx, dz;
	int dist;

	closest = 99999999;
	if ( pauseflag == 0 && gTrainingDemo == 0 )
	{
		if ( gOffPathTimer > 0 )
			--gOffPathTimer;
		last = 40;
		if ( gGhostWrap != 0 || (last = gCurrentGhostTrail - 1, gCurrentGhostTrail != 0) )
		{
			n = last - 1;
			if ( n != -1 )
			{
				gt = &gGhostTrail[n];
				do
				{
					dx = car_data[0].location.vx - gt->left.vx;
					if ( dx < 0 )
						dx = -dx;
					dz = car_data[0].location.vz - gt->left.vz;
					if ( dz < 0 )
						dz = -dz;
					dist = dx + dz;
					dx = car_data[0].location.vx - gt->right.vx;
					if ( dx < 0 )
						dx = -dx;
					dz = car_data[0].location.vz - gt->right.vz;
					if ( dz < 0 )
						dz = -dz;
					dist += dx + dz;
					if ( dist < closest )
					{
						closest = dist;
						gClosestPiece = n;
					}
					--n;
					--gt;
				}
				while ( n != -1 );
			}
			DrawTrainingScore();
			if ( closest < 800 && gClosestPiece != gLastScoringPiece )
			{
				gLastScoringPiece = gClosestPiece;
				if ( gGivenPraiseTimer == 0 )
				{
					sprintf(gszTrainingTextBuffer, "Good.  Keep on the path");
					giTrainingSpeechCounter = 25;
					gGivenPraiseTimer = -1;
				}
				++giTrainingScore;
			}
			if ( closest >= 3501 )
			{
				sprintf(gszTrainingTextBuffer, "Don't stray from the path!");
				giTrainingSpeechCounter = 25;
				if ( gOffPathTimer == 0 )
				{
					gOffPathTimer = 15;
					++gTrainingOffPath;
				}
			}
		}
	}
}

// [0x1E2CC8] [D]
void DrawTrainingScore(void)
{
	char buffer[104];

	SetTextColour(0x7F, 0x7F, 0x7F);
	SetTextColour(0, 0x80, 0);
	sprintf(buffer, "Score:  %d", giTrainingScore);
	PrintString(buffer, 250, 25);
	SetTextColour(0x80, 0, 0);
	if ( gDoInterview == 0 )
		sprintf(buffer, "Penalties:  %d", giSmashablesHit);
	PrintString(buffer, 25, 38);
}

// [0x1E2D70] [D]
void SetTrainingModels(int lesson)
{
	int i;
	char **name;
	MODEL *model;
	int j;
	char **pole;

	i = 0;
	if ( TrainingModelNames[0] != 0 )
	{
		name = TrainingModelNames;
		do
		{
			model = FindModelPtrWithName(*name);
			if ( model != 0 )
			{
				if ( i == lesson )
					model->shape_flags &= ~SHAPE_FLAG_NOCOLLIDE;
				else
					model->shape_flags |= SHAPE_FLAG_NOCOLLIDE;
			}
			++name;
			++i;
		}
		while ( *name != 0 );
	}
	j = 0;
	if ( TrainingPoleNames[0] != 0 )
	{
		pole = TrainingPoleNames;
		do
		{
			model = FindModelPtrWithName(*pole);
			if ( model != 0 )
			{
				if ( j == lesson )
					model->shape_flags &= ~SHAPE_FLAG_NOCOLLIDE;
				else
					model->shape_flags |= SHAPE_FLAG_NOCOLLIDE;
			}
			++pole;
			++j;
		}
		while ( *pole != 0 );
	}
}

// [0x1E2E70] [D]
// NOTE: the decompiled loops walk CAR_DATA/PADRECORD structures in 16-byte
// steps; written here with typed pointers and array indexing.
void ControlTrainingReplay(void)
{
	int last_lap;
	int best_lap;
	int lap_count;
	int i;
	CIV_STATE *civ;
	CAR_DATA *src;
	CAR_DATA *dst;
	PADRECORD *padOut;
	PADRECORD *padIn;

	last_lap = mission.last_lap;
	best_lap = mission.best_lap;
	if ( CameraCnt == *ReplayParameterPtr - 2
	  || (ReplayMode == 8 && dist(&car_data[0].location, &car_data[23].location) > 40000) )
	{
		EndOfTrainingReplay();
	}
	if ( gStopPadReads == 0 && old_smashable_count < giSmashablesHit )
		AddMissionHitPenalty(&mission, giSmashablesHit - old_smashable_count, 0);
	old_smashable_count = giSmashablesHit;
	if ( (mission.timer_flags & 8) != 0 )
	{
		lap_count = mission.lap_count;
		if ( gLastLapCount < mission.lap_count )
		{
			if ( mission.lap_count > 0 )
			{
				RestoreTrainingObjects();
				lap_count = mission.lap_count;
			}
			gLastLapCount = lap_count;
			if ( gPracticeMode != 0 )
			{
				InitPadRecording();
				if ( gLastLapCount == 1 || best_lap >= last_lap )
				{
					dst = &GhostStart;
					src = &ThisCircuitRaceStart;
					*dst = *src;
					padOut = ReplayStreams[1];
					padIn = ReplayStreams[0];
					for ( i = 0; i < 187; ++i )
						padOut[i] = padIn[i];
					TheRecordingCar = 23;
					*ReplayParameterPtr = CameraCnt;
				}
				if ( mission.lap_count != 0 )
				{
					civ = &civilian_ai_data[22];
					civ->ctrlState = 7;
					ReplayMode = 8;
				}
				car_data[23] = GhostStart;
				car_data[23].id = 23;
				ThisCircuitRaceStart = car_data[0];
				CameraCnt = 0;
			}
		}
	}
}

// [0x1E320C] [D]
void InitTrainingCar(void)
{
	gLastLapCount = -1;
	ClearMem(&civilian_ai_data[22], 80);
	civilian_ai_data[22].wrecked = 1;
	civilian_ai_data[22].model = 0;
	civilian_ai_data[22].palette = 0;
	civilian_ai_data[22].ctrlState = 0;
	civilian_ai_data[22].id = 22;
	civilian_ai_data[22].IsCopCar = 0;
	CreateDentableCar(23, 0);
	trainingObjectCount = 0;
	trainingObjects = (TRAINING_OBJECT_PSX *)mallocptr;
	mallocptr += 3200;
}

// [0x1E32A0] [D]
void RestoreTrainingObjects(void)
{
	TRAINING_OBJECT_PSX *obj;
	CELL_OBJECT_PSX *cop;
	int vy, vz;

	while ( trainingObjectCount != 0 )
	{
		obj = &trainingObjects[trainingObjectCount - 1];
		cop = obj->cop;
		cop->pos.vx = obj->vx;
		vy = obj->vy;
		--trainingObjectCount;
		cop->pos.vy = vy;
		vz = obj->vz;
		cop->pos.vz = vz;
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
	civilian_ai_data[22].ctrlState = 0;
	ReplayMode = 0;
	TheRecordingCar = 0;
}
