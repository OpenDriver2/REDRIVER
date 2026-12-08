#include "driver.h"
/* Driver 1 PSX - the path events: monorails, trams, boats, cars, the blimp, helicopters and
   planes that drive along hard-coded node paths. IDA folder: GAME\EVENT.C, addresses
   0x3181C-0x32DEC. D1 has no event scripts (the PC game and REDRIVER2 do); each level has a
   list of PATH_EVENTs, set up by SetUpEvents and moved by StepEvents. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"
// [A] psx-pc: #include "../stubs.h" - not in psx-pc (the PsyCross host build only)


/* PATH_EVENT flags. NOTE: the names are ours, from what the code does with each flag. */
#define EV_COLLIDE			0x1			/* a cell object for collisions, slow turns (trams) */
#define EV_KEEP_HEADING		0x2			/* rotation.vy is not turned to the path (planes) */
#define EV_ON_GROUND		0x4			/* tilts to the road and throws sparks (trams) */
#define EV_WAIT_TRIGGER		0x8			/* waits at the path end until EventTrigger */
#define EV_LOOP				0x10		/* starts over at the path end, starts at maxSpeed */
#define EV_WAIT_AT_NODES	0x20		/* waits waitTime at every node */
#define EV_STEER			0x40		/* turns smoothly (turnSpeed) and rolls (blimp, helicopter) */
#define EV_RAIL				0x80		/* square corners, kept on the rail line (monorails) */
#define EV_HELICOPTER		0x100		/* rotor, rises, speed from the height */
#define EV_BOAT				0x200		/* wake smoke, EventStarted on EventTrigger */
#define EV_FAR_MODEL		0x400		/* DrawEventModel, no PositionVisible check */
#define EV_BLIMP			0x800		/* set on the blimp, not read */
#define EV_PATH_END_TURN	0x1000		/* turns back at the path end without stopping */
#define EV_LANDING			0x2000		/* sinks to the ground (planes) */
#define EV_TAKE_OFF			0x4000		/* rises to EVENT_MAX_HEIGHT (planes) */
#define EV_MISSION_TRAIN	0x8000		/* the monorail of MISSION_TRAIN */
#define EV_MISSION_TRAM		0x10000		/* the tram of MISSION_TRAM */
#define EV_DISTANCE_CULL	0x20000		/* not drawn beyond EVENT_CULL_DIST (cars) */
#define EV_MISSION_HELI		0x40000		/* the helicopter, only in MISSION_HELI */
#define EV_SETUP_MASK		0xFFFFFF	/* the flags above; the state flags below */
#define EV_ACTIVE			0x1000000
#define EV_TURN_LEFT		0x2000000	/* EV_RAIL corner, rotation.vy - EVENT_RAIL_TURN */
#define EV_TURN_RIGHT		0x4000000	/* EV_RAIL corner, rotation.vy + EVENT_RAIL_TURN */
#define EV_WAITING			0x8000000	/* stands until timer runs out */
#define EV_BACKWARDS		0x10000000	/* runs the path from the end */

/* NOTE: the mission names are ours, from the event each mission uses. */
#define MISSION_TRAIN		13			/* the monorail runs at up to TRAIN_MAX_SPEED */
#define MISSION_HELI		20
#define MISSION_TRAM		24			/* the tram starts off the map */

#define EVENT_PATH_END		0xFFFFFF	/* EVENT_NODE x before the first and after the last node */
#define EVENT_WAIT_FOREVER	32000		/* waitTime: waits until EventTrigger */
#define EVENT_START_WAIT	100			/* frames the events stand at the start */
#define EVENT_OFF_MAP_X		(-200000)
#define TRAIN_START_SPEED	130
#define TRAIN_MAX_SPEED		260
#define EVENT_SLOW_DIST		6000		/* slows down nearer the next node */
#define EVENT_NODE_DIST		1500		/* takes the next node nearer than this */
#define EVENT_FAR_DIST		10000		/* nodes farther on an axis are not measured */
#define EVENT_RAIL_TURN		32			/* a frame of an EV_RAIL corner */
#define EVENT_RAIL_ALIGN	8			/* a frame of moving an EV_RAIL event onto its line */
#define EVENT_TURN_ACCEL	32			/* turnSpeed change a frame */
#define EVENT_ROLL_STEP		8			/* helicopter roll change a frame */
#define EVENT_GROUND_Y		300			/* EV_LANDING stops here */
#define EVENT_MAX_HEIGHT	(-40000)	/* EV_TAKE_OFF stops here */
#define EVENT_CULL_DIST		34999
#define ROTOR_HEIGHT		850			/* the rotor above the helicopter */
#define TRAM_SPARK_TILT		6			/* tilt change a frame that throws sparks */

/* The paths: EVENT_PATH_END, the nodes, EVENT_PATH_END. Events start at node 1 heading for
   node 2. NOTE: the names of the paths and events are ours (unnamed in the IDB). */

/* NOTE: 0x894B8 (zero) is never read; placed here as the word before the first path (guess, it
   may belong to draw.c after the DrawAllBuildings save area). */
static int event_unused_894B8 = 0;			/* 0x894B8 */

static EVENT_NODE HeliPath[5] = {			/* 0x894BC */
	{ EVENT_PATH_END, EVENT_PATH_END }, { -538303, 615900 }, { -540665, 632932 }, { -548953, 787764 },
	{ EVENT_PATH_END, EVENT_PATH_END }
};
static EVENT_NODE BlimpPath[9] = {			/* 0x894E4 */
	{ EVENT_PATH_END, EVENT_PATH_END }, { 62245, 387999 }, { 52005, 412575 }, { 76581, 434079 },
	{ 25381, 435103 }, { -21723, 406431 }, { -28431, 447582 }, { 32997, 418911 },
	{ EVENT_PATH_END, EVENT_PATH_END }
};
static EVENT_NODE MiamiPlanePath[4] = {		/* 0x8952C */
	{ EVENT_PATH_END, EVENT_PATH_END }, { 12517, 493663 }, { 14517, 315487 }, { EVENT_PATH_END, EVENT_PATH_END }
};
static EVENT_NODE BoatPath[18] = {			/* 0x8954C */
	{ EVENT_PATH_END, EVENT_PATH_END }, { 125284, 15960 }, { 125100, 26200 }, { 107876, 32344 },
	{ 91492, 25176 }, { 56776, 22625 }, { 45512, 27745 }, { 40364, 53345 }, { 46536, 93281 },
	{ 64968, 95329 }, { 87496, 99425 }, { 163272, 99425 }, { 188872, 106049 }, { 176584, 135505 },
	{ 178632, 150081 }, { 181800, 204801 }, { 183700, 219500 }, { EVENT_PATH_END, EVENT_PATH_END }
};
static EVENT_NODE TrainPath[11] = {			/* 0x895DC */
	{ EVENT_PATH_END, EVENT_PATH_END }, { 278100, -60450 }, { 278100, -33450 }, { 67200, -33450 },
	{ 67200, -63600 }, { 97650, -63600 }, { 97650, -90100 }, { 77150, -90100 }, { 77150, -117200 },
	{ 44381, -117200 }, { EVENT_PATH_END, EVENT_PATH_END }
};
static EVENT_NODE MonorailPath1[8] = {		/* 0x89634 */
	{ EVENT_PATH_END, EVENT_PATH_END }, { 97500, -33450 }, { 97500, -22000 }, { 113500, -22000 },
	{ 113500, -11500 }, { 133500, -11500 }, { 133500, -33450 }, { EVENT_PATH_END, EVENT_PATH_END }
};
static EVENT_NODE MonorailPath2[6] = {		/* 0x89674 */
	{ EVENT_PATH_END, EVENT_PATH_END }, { 211350, -33450 }, { 211350, -11537 }, { 246948, -11537 },
	{ 246948, 13500 }, { EVENT_PATH_END, EVENT_PATH_END }
};
static EVENT_NODE TramPath[6][4] = {		/* 0x896A4 */
	{ { EVENT_PATH_END, EVENT_PATH_END }, { -533433, 385940 }, { 109862, 385940 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { 109862, 385108 }, { -533433, 385108 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { -102261, 380948 }, { -102261, 134164 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { -101593, 134164 }, { -101593, 380948 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { -29533, 124625 }, { -29533, -86507 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { -30425, -86507 }, { -30425, 124625 }, { EVENT_PATH_END, EVENT_PATH_END } }
};
static EVENT_NODE CarPath[8][4] = {			/* 0x89764 */
	{ { EVENT_PATH_END, EVENT_PATH_END }, { 74359, 260670 }, { 53879, 249406 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { 54903, 246334 }, { 76407, 258000 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { 13366, -128000 }, { 46134, -128000 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { 46134, -131000 }, { 13366, -131000 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { -84360, 428606 }, { -70024, 381502 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { -66952, 382526 }, { -81288, 429630 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { -55927, 170558 }, { -76407, 157246 }, { EVENT_PATH_END, EVENT_PATH_END } },
	{ { EVENT_PATH_END, EVENT_PATH_END }, { -74359, 154174 }, { -54903, 167486 }, { EVENT_PATH_END, EVENT_PATH_END } }
};
static EVENT_NODE NewYorkPlanePath1[4] = {	/* 0x89864 */
	{ EVENT_PATH_END, EVENT_PATH_END }, { -520000, -460000 }, { -300000, -460000 }, { EVENT_PATH_END, EVENT_PATH_END }
};
static EVENT_NODE NewYorkPlanePath0[4] = {	/* 0x89884 */
	{ EVENT_PATH_END, EVENT_PATH_END }, { -530000, -440000 }, { -220000, -440000 }, { EVENT_PATH_END, EVENT_PATH_END }
};

/* node, flags, speed, maxSpeed, modelName, model, position, rotation, modelIdx, nodeIdx,
   field_2b, timer, waitTime, startY, field_32, turnSpeed, field_36, field_38 */
#define CAR_EVENT(n) \
	{ CarPath[n], EV_DISTANCE_CULL | EV_LOOP, 0, 160, "EVENTCAR", NULL, { 0, -1900, 0 }, { 0, 0, 0, 0 }, 0, 2, 1, 10, 10, -1850, 0, 0, 0, 0 }
#define TRAM_EVENT(n, flags, model, angle, wait) \
	{ TramPath[n], (flags) | EV_ON_GROUND | EV_KEEP_HEADING | EV_COLLIDE, 0, 110, model, NULL, { 0, 0, 0 }, { 0, angle, 0, 0 }, 0, 2, 1, wait, wait, 0, 0, 0, 0, 0 }

static PATH_EVENT TrainEvent =				/* 0x898A4 */
	{ TrainPath, EV_MISSION_TRAIN | EV_RAIL, 0, 160, "MONORAIL1", NULL, { 0, 0, 0 }, { 0, 0, 0, 0 }, 0, 2, 1, 400, 400, -1500, 0, 0, 0, 0 };
static PATH_EVENT CarEvent[8] = {			/* 0x898E0 */
	CAR_EVENT(0), CAR_EVENT(1), CAR_EVENT(2), CAR_EVENT(3), CAR_EVENT(4), CAR_EVENT(5), CAR_EVENT(6), CAR_EVENT(7)
};
static PATH_EVENT BlimpEvent =				/* 0x89AC0 */
	{ BlimpPath, EV_PATH_END_TURN | EV_BLIMP | EV_FAR_MODEL | EV_STEER, 0, 40, "BLIMP", NULL, { 0, 0, 0 }, { 0, 0, 0, 0 }, 0, 2, 1, 0, 0, -12000, 0, 0, 0, 0 };
static PATH_EVENT MonorailEvent[2] = {		/* 0x89AFC */
	{ MonorailPath1, EV_RAIL, 0, 100, "MONORAIL1", NULL, { 0, 0, 0 }, { 0, 0, 0, 0 }, 0, 2, 1, 400, 400, -1500, 0, 0, 0, 0 },
	{ MonorailPath2, EV_RAIL, 0, 100, "MONORAIL1", NULL, { 0, 0, 0 }, { 0, 0, 0, 0 }, 0, 2, 1, 400, 400, -1500, 0, 0, 0, 0 }
};
static PATH_EVENT BoatEvent =				/* 0x89B74 */
	{ BoatPath, EV_BOAT | EV_STEER | EV_WAIT_TRIGGER, 0, 200, "SPEEDBOAT", NULL, { 0, 0, 0 }, { 0, 2048, 0, 0 }, 0, 2, 1, EVENT_WAIT_FOREVER, EVENT_WAIT_FOREVER, -163, 0, 0, 0, 0 };
static PATH_EVENT HeliEvent =				/* 0x89BB0 */
	{ HeliPath, EV_MISSION_HELI | EV_FAR_MODEL | EV_HELICOPTER | EV_STEER | EV_WAIT_TRIGGER, 0, 100, "HELICOPTER", NULL, { 0, 0, 0 }, { 0, 2048, 0, 0 }, 0, 2, 1, 20, EVENT_WAIT_FOREVER, -50, 0, 0, 0, 0 };
static PATH_EVENT TramEvent[6] = {			/* 0x89BEC */
	TRAM_EVENT(0, 0, "TRAM2", 1024, 10),
	TRAM_EVENT(1, EV_MISSION_TRAM, "TRAM2", 1024, 100),
	TRAM_EVENT(2, 0, "TRAM1", 0, 10),
	TRAM_EVENT(3, 0, "TRAM1", 0, 10),
	TRAM_EVENT(4, 0, "TRAM1", 0, 10),
	TRAM_EVENT(5, 0, "TRAM1", 0, 10)
};
static PATH_EVENT MiamiPlaneEvent =			/* 0x89D54 */
	{ MiamiPlanePath, EV_LANDING | EV_FAR_MODEL | EV_LOOP | EV_KEEP_HEADING, 0, 200, "BOEING", NULL, { 0, 0, 0 }, { 96, 1024, 0, 0 }, 0, 2, 1, 1000, 1000, -10000, 0, 0, 0, 0 };
static PATH_EVENT NewYorkPlaneEvent[2] = {	/* 0x89D90 */
	{ NewYorkPlanePath0, EV_LANDING | EV_FAR_MODEL | EV_LOOP | EV_KEEP_HEADING, 0, 200, "BOEING", NULL, { 0, 0, 0 }, { 150, 0, 0, 0 }, 0, 2, 1, 3000, 3000, -10000, 0, 0, 0, 0 },
	{ NewYorkPlanePath1, EV_TAKE_OFF | EV_FAR_MODEL | EV_LOOP | EV_KEEP_HEADING, 0, 200, "BOEING", NULL, { 0, 0, 0 }, { 300, 0, 0, 0 }, 0, 2, 1, 3000, 3000, 0, 0, 0, 0, 0 }
};

/* The events of each level, ended by NULL. */
PATH_EVENT *EventsLevel0[15] = {			/* 0x89E08 */
	&TrainEvent, &MonorailEvent[0], &MonorailEvent[1], &BoatEvent,
	&CarEvent[0], &CarEvent[1], &CarEvent[2], &CarEvent[3], &CarEvent[4], &CarEvent[5], &CarEvent[6], &CarEvent[7],
	&BlimpEvent, &MiamiPlaneEvent, NULL
};
PATH_EVENT *EventsLevel1[8] = {				/* 0x89E44 */
	&TramEvent[0], &TramEvent[1], &TramEvent[2], &TramEvent[3], &TramEvent[4], &TramEvent[5], &HeliEvent, NULL
};
PATH_EVENT *EventsLevel2[1] = { NULL };		/* 0x89E64 */
PATH_EVENT *EventsLevel3[3] = { &NewYorkPlaneEvent[1], &NewYorkPlaneEvent[0], NULL };	/* 0x89E68 */
PATH_EVENT *EventsLevel4[1] = { NULL };		/* 0x89E74 */
PATH_EVENT *EventsLevel5[1] = { NULL };		/* 0x89E78 */
PATH_EVENT *EventsLevel6[1] = { NULL };		/* 0x89E7C */
PATH_EVENT *EventsLevel7[1] = { NULL };		/* 0x89E80 */

PATH_EVENT **LevelEvents[8] = {				/* 0x89E84 */
	EventsLevel0, EventsLevel1, EventsLevel2, EventsLevel3, EventsLevel4, EventsLevel5, EventsLevel6, EventsLevel7
};

/* Roll of the EV_STEER events without EV_HELICOPTER, by position. */
unsigned char EventBobTable[32] = {			/* 0x89EA4 */
	0, 2, 4, 5, 6, 5, 4, 2, 0, 2, 6, 8, 12, 7, 5, 4, 2, 1, 4, 0, 3, 6, 9, 12, 17, 20, 15, 10, 8, 6, 4, 2
};

/* The sparks of a tilting tram, in model space. */
SVECTOR TramSparkOffsets[4] = {				/* 0x89EC4 */
	{ -600, -40, 350 }, { 600, -40, -350 }, { -600, -40, 350 }, { 600, -40, 350 }
};

/* NOTE: 0x971C4 and 0x971C8 are never read; placed here as the words before EventStarted
   (guess, they may belong to smashable.c after model_draw_flag). */
static int event_unused_971C4;				/* 0x971C4 */
static int event_unused_971C8;				/* 0x971C8 */
int EventStarted;							/* 0x971CC */
int EventFinished;							/* 0x971D4 */
int EventAtSpeed;							/* 0x971D8 */
int EventTrigger;							/* 0x971DC */
IVECTOR EventTargetPosition;					/* 0xA7AAC */

// [A]
// Puts the event at the path start, standing EVENT_START_WAIT frames (or until EventTrigger).
// NOTE: inlined three times in the original (SetUpEvents twice, StepEvents).
static void ResetEvent(PATH_EVENT *ev)
{
	if ((ev->flags & EV_MISSION_TRAM) != 0 && gCurrentMissionNumber == MISSION_TRAM)
		ev->position.vx = EVENT_OFF_MAP_X;
	else
		ev->position.vx = ev->node[1].x;

	ev->position.vy = ev->startY;
	ev->position.vz = ev->node[1].z;

	if ((ev->flags & EV_LOOP) != 0)
		ev->speed = ev->maxSpeed;
	else
		ev->speed = 0;

	if ((ev->flags & EV_MISSION_TRAIN) != 0 && gCurrentMissionNumber == MISSION_TRAIN)
		ev->speed = TRAIN_START_SPEED;

	ev->nodeIdx = 2;
	ev->flags = (ev->flags & EV_SETUP_MASK) | EV_ACTIVE | EV_WAITING;

	if (ev->waitTime == EVENT_WAIT_FOREVER)
		ev->timer = EVENT_WAIT_FOREVER;
	else
		ev->timer = EVENT_START_WAIT;

	ev->field_32 = 0;
	ev->turnSpeed = 0;
	ev->field_36 = 0;
}

// [0x3181C] [D] [A]
// NOTE: the original breaks into the debugger (break 1 unless FrameCnt == 2019902241) after the
// "not found" message; left out, the host has no debugger break there.
void SetUpEvents(int level, int loadModels)
{
	PATH_EVENT **list;
	PATH_EVENT *ev;
	MODEL *model;
	short modelIdx;

	EventTrigger = 0;
	EventFinished = 0;
	EventStarted = 0;
	EventAtSpeed = 0;

	for (list = LevelEvents[level]; (ev = *list) != NULL; list++)
	{
		if (loadModels != 0)
		{
			model = FindModelPtrWithName(ev->modelName);
			ev->model = model;

			if (model != NULL)
			{
				modelIdx = 0;
				while (modelpointers[modelIdx] != model)
					modelIdx++;

				ev->modelIdx = modelIdx;
			}
			else
			{
				printInfo("Model %s was not found\n", ev->modelName);
			}
		}

		if ((ev->flags & EV_MISSION_HELI) == 0 || gCurrentMissionNumber == MISSION_HELI)
			ResetEvent(ev);
	}
}

// [0x31AE0] [D]
// NOTE: an EV_HELICOPTER event takes its rotor tilt off rotZ, as the original does; the tram
// spark check reads it after that (no event has both flags).
void DrawEvents(int level)
{
	PATH_EVENT **list;
	PATH_EVENT *ev;
	unsigned int flags;
	int rotZ;
	int tiltChange;
	int frontY;
	int backY;
	int zBias;
	int i;
	IMATRIX m;
	IVECTOR pos;
	SVECTOR angles;
	IVECTOR groundPos;
	IVECTOR smokePos;
	IVECTOR Drift;
	IVECTOR ipos;
	IVECTOR ispeed;

	for (list = LevelEvents[level]; (ev = *list) != NULL; list++)
	{
		flags = ev->flags;
		rotZ = ev->rotation.vz;

		// tilt to the road
		if ((flags & EV_ON_GROUND) != 0)
		{
			groundPos.vy = ev->position.vy;

			if (((ev->rotation.vy - 1024) & 2048) != 0)
			{
				groundPos.vx = ev->position.vx;
				groundPos.vz = ev->position.vz + 250;
				frontY = -MapHeight(&groundPos);
				groundPos.vz -= 500;
			}
			else
			{
				groundPos.vx = ev->position.vx + 250;
				groundPos.vz = ev->position.vz;
				frontY = -MapHeight(&groundPos);
				groundPos.vx -= 500;
			}

			backY = -MapHeight(&groundPos);
			ev->rotation.vz = ratan2(backY - frontY, 500);
			ev->position.vy = (backY + frontY) >> 1;
		}

		// the boat wake
		if ((flags & EV_BOAT) != 0)
		{
			smokePos.vy = (Random(3) & 0x3F) - 60;
			smokePos.vx = (RSIN(ev->rotation.vy) * 125) >> 9;
			smokePos.vz = (RCOS(ev->rotation.vy) * 125) >> 9;
			smokePos.vx += ev->position.vx + (Random(0) & 0x7F);
			smokePos.vz += ev->position.vz + (Random(1) & 0x7F);

			Drift.vx = 0;
			Drift.vy = 10;
			Drift.vz = 0;

			if (ev->speed > 60 && PositionVisible(&smokePos) == 1)
				Setup_Smoke(&smokePos, 200, 400, 5, ev->speed - 60, &Drift, 0);
		}

		SetFrustrumMatrix();

		if ((flags & EV_ACTIVE) == 0)
			continue;

		// NOTE: the position is passed as a cell object, as in the original (pos comes first).
		if (FrustrumCheck((CELL_OBJECT *)&ev->position, 800) == -1)
			continue;

		if ((flags & EV_FAR_MODEL) == 0 && PositionVisible((IVECTOR *)&ev->position) == 0)
			continue;

		if ((flags & EV_HELICOPTER) != 0)
		{
			pos.vx = ev->position.vx - camera_position.vx;
			pos.vy = ev->position.vy - (camera_position.vy + ROTOR_HEIGHT);
			pos.vz = ev->position.vz - camera_position.vz;

			angles.vx = ev->rotation.vx;
			angles.vy = rand() & 0xFFF;
			angles.vz = ev->rotation.vz;

			Calc_Object_MatrixXYZ(&m, &angles);
			_RotMatrixY(&m, rand() & 0xFFF);

			ISetRotMatrix(&inv_camera_matrix);
			IMatrixRotate(&pos);

			rotZ -= ev->rotation.vz;
			if (rotZ < 0)
				rotZ = -rotZ;

			DrawEventModel(gRotorPtr, &m, &pos);
		}

		pos.vx = ev->position.vx - camera_position.vx;
		pos.vy = ev->position.vy - camera_position.vy;
		pos.vz = ev->position.vz - camera_position.vz;

		angles.vx = ev->rotation.vx;
		angles.vy = ev->rotation.vy + 1024;
		angles.vz = ev->rotation.vz;

		Calc_Object_MatrixYZX(&m, &angles);

		ISetRotMatrix(&inv_camera_matrix);
		IMatrixRotate(&pos);

		tiltChange = rotZ - ev->rotation.vz;
		if (tiltChange < 0)
			tiltChange = -tiltChange;

		if ((flags & EV_FAR_MODEL) != 0)
		{
			DrawEventModel(ev->model, &m, &pos);
		}
		else
		{
			zBias = 0;

			if ((flags & EV_ON_GROUND) == 0 && ev->position.vy < camera_position.vy)
			{
				if ((flags & EV_DISTANCE_CULL) != 0)
					zBias = 600;
				else
					zBias = 40;
			}

			if (zBias != 600 || ABS(pos.vx) + ABS(pos.vz) <= EVENT_CULL_DIST)
				RenderModel(ev->model, &m, &pos, zBias);
		}

		if ((flags & EV_ON_GROUND) != 0 && tiltChange >= TRAM_SPARK_TILT)
		{
			ISetRotMatrix(&m);

			for (i = 0; i < 4; i++)
			{
				memset(&ispeed, 0, sizeof(ispeed));

				ipos.vx = TramSparkOffsets[i].vx;
				ipos.vy = TramSparkOffsets[i].vy;
				ipos.vz = TramSparkOffsets[i].vz;

				IMatrixRotate(&ipos);

				ipos.vx += ev->position.vx;
				ipos.vy += ev->position.vy;
				ipos.vz += ev->position.vz;

				Setup_Sparks(&ipos, &ispeed, 5, 0);
			}
		}
	}
}

// [0x32088] [D]
// NOTE: the original also calls ratan2(dx, dz) at the start of the EV_STEER branch and drops
// the result; left out. The EV_RAIL corner check at a node reads the flags of the frame start,
// so a corner finished this frame does not start the next corner until the next frame.
void StepEvents(int level)
{
	PATH_EVENT **list;
	PATH_EVENT *ev;
	EVENT_NODE *node;
	EVENT_NODE *from;
	unsigned int flags;
	int slowSpeed;
	int dx;
	int dz;
	int dist;
	int dir;
	int turn;
	int roll;
	int rise;
	int lastIdx;

	NumEventCellObjects = 0;

	for (list = LevelEvents[level]; (ev = *list) != NULL; list++)
	{
		flags = ev->flags;

		// the mission target
		if ((flags & EV_BOAT) != 0)
		{
			if (EventTrigger != 0)
			{
				EventTargetPosition.vx = ev->position.vx;
				EventTargetPosition.vy = ev->position.vy;
				EventTargetPosition.vz = ev->position.vz;
				EventStarted = 1;
			}
		}
		else if ((flags & (EV_MISSION_TRAIN | EV_MISSION_TRAM)) != 0)
		{
			EventTargetPosition.vx = ev->position.vx;
			EventTargetPosition.vy = ev->position.vy;
			EventTargetPosition.vz = ev->position.vz;
		}

		if ((flags & EV_ACTIVE) == 0)
			continue;

		// speed up
		if ((flags & EV_WAITING) == 0)
		{
			if ((flags & EV_MISSION_TRAIN) != 0 && gCurrentMissionNumber == MISSION_TRAIN)
			{
				ev->speed += 2;

				if (ev->speed > TRAIN_MAX_SPEED)
					ev->speed = TRAIN_MAX_SPEED;
			}
			else
			{
				ev->speed++;

				if (ev->speed > ev->maxSpeed)
					ev->speed = ev->maxSpeed;
			}
		}

		if ((flags & EV_MISSION_TRAM) != 0 && gCurrentMissionNumber == MISSION_TRAM)
		{
			EventTargetPosition.vx = ev->position.vx;
			EventTargetPosition.vy = ev->position.vy;
			EventTargetPosition.vz = ev->position.vz;

			if (ev->speed > 40)
				EventAtSpeed = 1;

			if (ev->speed < 10 && EventAtSpeed != 0)
				EventFinished = 1;
		}

		if ((flags & EV_MISSION_HELI) != 0 && EventTrigger != 0)
		{
			EventTargetPosition.vx = ev->position.vx;
			EventTargetPosition.vy = ev->position.vy;
			EventTargetPosition.vz = ev->position.vz;

			if (ev->speed > 40)
				EventAtSpeed = 1;

			if (ev->position.vy < -6000)
				EventFinished = 1;
		}

		slowSpeed = 160;

		if ((flags & EV_RAIL) != 0)
		{
			slowSpeed = 60;

			if (EventStarted == 0 && (flags & EV_MISSION_TRAIN) != 0 && ev->nodeIdx >= 7 && ev->speed < 10)
				EventFinished = 1;

			// move onto the line to the next node
			if ((flags & (EV_TURN_LEFT | EV_TURN_RIGHT)) == 0)
			{
				node = &ev->node[ev->nodeIdx];

				if ((ev->rotation.vy & 1024) != 0)
				{
					if (ev->position.vz < node->z)
					{
						ev->position.vz += EVENT_RAIL_ALIGN;

						if (ev->position.vz > node->z)
							ev->position.vz = node->z;
					}
					else
					{
						ev->position.vz -= EVENT_RAIL_ALIGN;

						if (ev->position.vz < node->z)
							ev->position.vz = node->z;
					}
				}
				else
				{
					if (ev->position.vx < node->x)
					{
						ev->position.vx += EVENT_RAIL_ALIGN;

						if (ev->position.vx > node->x)
							ev->position.vx = node->x;
					}
					else
					{
						ev->position.vx -= EVENT_RAIL_ALIGN;

						if (ev->position.vx < node->x)
							ev->position.vx = node->x;
					}
				}
			}
		}

		node = &ev->node[ev->nodeIdx];
		dz = ev->position.vz - node->z;
		dx = ev->position.vx - node->x;

		if ((flags & EV_HELICOPTER) != 0)
			slowSpeed = 160;

		// slow down near the node, in a corner and while waiting
		if (ABS(dx) > EVENT_FAR_DIST || ABS(dz) > EVENT_FAR_DIST)
		{
			dist = EVENT_FAR_DIST;
		}
		else
		{
			dist = ISquareRoot0(dx * dx + dz * dz);

			if ((dist < EVENT_SLOW_DIST || (flags & (EV_TURN_LEFT | EV_TURN_RIGHT)) != 0) &&
				(ev->speed > slowSpeed || (flags & EV_WAITING) != 0))
			{
				if ((flags & EV_RAIL) == 0)
					ev->speed -= 3;
				else if ((flags & EV_MISSION_TRAIN) != 0 && gCurrentMissionNumber == MISSION_TRAIN)
					ev->speed -= 10;
				else
					ev->speed -= 5;

				if (ev->speed < 0)
					ev->speed = 0;
			}
		}

		// heading
		if ((flags & EV_STEER) != 0)
		{
			if (EventStarted != 0 && ev->nodeIdx >= 3 && ev->speed < 10)
				EventFinished = 1;

			if (ev->node[ev->nodeIdx + 1].x == EVENT_PATH_END && ev->speed > 40)
				ev->speed -= 2;

			dir = ev->rotation.vy;

			if (ev->timer == 0 && (ev->flags & EV_WAITING) == 0)
			{
				turn = 2048 - ((ev->rotation.vy - (ratan2(dx, dz) & 0xFFF) + 2048) & 0xFFF);

				if (turn < ev->turnSpeed)
				{
					ev->turnSpeed -= EVENT_TURN_ACCEL;

					if (ev->turnSpeed < turn)
						ev->turnSpeed = turn;
				}
				else if (turn > ev->turnSpeed)
				{
					ev->turnSpeed += EVENT_TURN_ACCEL;

					if (ev->turnSpeed > turn)
						ev->turnSpeed = turn;
				}

				if ((flags & EV_COLLIDE) != 0)
					dir += ev->turnSpeed >> 6;
				else
					dir += ev->turnSpeed >> 4;

				if ((flags & EV_HELICOPTER) != 0)
					ev->rotation.vx = ev->turnSpeed;
				else
					ev->rotation.vx = ev->turnSpeed >> 2;
			}

			if ((flags & EV_HELICOPTER) != 0)
			{
				roll = ev->speed * 2;

				if (ev->rotation.vz > roll)
				{
					ev->rotation.vz -= EVENT_ROLL_STEP;

					if (ev->rotation.vz < roll)
						ev->rotation.vz = roll;
				}
				else
				{
					ev->rotation.vz += EVENT_ROLL_STEP;

					if (ev->rotation.vz > roll)
						ev->rotation.vz = roll;
				}
			}
			else
			{
				ev->rotation.vz = EventBobTable[((ev->position.vx + ev->position.vy) >> 8) & 31] - (ev->speed >> 1);
			}
		}
		else if ((flags & EV_TURN_LEFT) != 0)
		{
			dir = ev->rotation.vy - EVENT_RAIL_TURN;

			if ((dir & 1023) == 0)
				ev->flags &= ~EV_TURN_LEFT;
			else
				ev->rotation.vy = dir & 0xFFF;

			dir = ev->rotation.vy;
		}
		else if ((flags & EV_TURN_RIGHT) != 0)
		{
			dir = ev->rotation.vy + EVENT_RAIL_TURN;

			if ((dir & 1023) == 0)
				ev->flags &= ~EV_TURN_RIGHT;
			else
				ev->rotation.vy = dir & 0xFFF;

			dir = ev->rotation.vy;
		}
		else
		{
			dir = ratan2(dx, dz) & 0xFFF;
		}

		if ((flags & EV_KEEP_HEADING) == 0)
			ev->rotation.vy = dir;

		if (EventTrigger == 1 && (flags & EV_WAIT_TRIGGER) != 0)
		{
			EventTrigger = 2;
			ev->timer = 0;
		}

		if (ev->timer != 0)
			ev->timer--;
		else
			ev->flags &= ~EV_WAITING;

		// the helicopter is slow near the ground
		if ((flags & EV_HELICOPTER) != 0)
		{
			ev->speed = -(ev->position.vy + 1000);

			if (ev->speed < 0)
				ev->speed = 0;

			ev->speed >>= 5;
		}

		ev->position.vx -= FIXEDH(ev->speed * RSIN(dir));
		ev->position.vz -= FIXEDH(ev->speed * RCOS(dir));

		// height
		if ((flags & EV_HELICOPTER) != 0 && ev->timer == 0)
		{
			if (ev->position.vy < -4000)
				rise = -20;
			else if (ev->position.vy < -2000)
				rise = -30;
			else if (ev->position.vy < -1000)
				rise = -40;
			else
				rise = -10;

			ev->position.vy += rise;
		}

		if ((flags & EV_LANDING) != 0 && ev->timer == 0)
		{
			if (GameLevel != 0)
				ev->position.vy += 20;
			else
				ev->position.vy += 10;

			if (ev->position.vy > EVENT_GROUND_Y)
				ev->position.vy = EVENT_GROUND_Y;
		}

		if ((flags & EV_TAKE_OFF) != 0 && ev->timer == 0)
		{
			ev->position.vy -= 40;

			if (ev->position.vy < EVENT_MAX_HEIGHT)
				ev->position.vy = EVENT_MAX_HEIGHT;
		}

		// the next node
		if (dist < EVENT_NODE_DIST && (ev->flags & (EV_TURN_LEFT | EV_TURN_RIGHT)) == 0)
		{
			lastIdx = ev->nodeIdx;

			if ((flags & EV_BACKWARDS) != 0)
				ev->nodeIdx--;
			else
				ev->nodeIdx++;

			if ((flags & (EV_PATH_END_TURN | EV_LOOP)) == 0 && ev->node[ev->nodeIdx].x == EVENT_PATH_END &&
				(ev->speed > 6 || (flags & EV_WAIT_TRIGGER) != 0))
			{
				// stop at the path end
				ev->nodeIdx = lastIdx;
				ev->flags |= EV_WAITING;
				ev->timer = ev->waitTime;
			}
			else if (ev->node[ev->nodeIdx].x == EVENT_PATH_END)
			{
				ev->speed = 0;
				ev->timer = ev->waitTime;

				if ((flags & EV_LOOP) != 0)
				{
					ev->nodeIdx = 1;
					ResetEvent(ev);
				}
				else if ((flags & EV_BACKWARDS) != 0)
				{
					ev->flags &= ~EV_BACKWARDS;
					ev->nodeIdx += 2;
				}
				else
				{
					ev->flags |= EV_BACKWARDS;
					ev->nodeIdx -= 2;
				}
			}
			else
			{
				if ((flags & EV_WAIT_AT_NODES) != 0)
					ev->timer = ev->waitTime;

				// a square corner to the next node
				if ((flags & EV_RAIL) != 0 && (flags & (EV_TURN_LEFT | EV_TURN_RIGHT)) == 0)
				{
					from = &ev->node[lastIdx];
					node = &ev->node[ev->nodeIdx];

					if (((ev->rotation.vy - (ratan2(from->x - node->x, from->z - node->z) & 0xFFF) + 2048) & 0xFFF) < 2048)
						ev->flags |= EV_TURN_RIGHT;
					else
						ev->flags |= EV_TURN_LEFT;

					ev->rotation.vy = (ev->rotation.vy + 512) & 0xC00;
				}
			}
		}

		if ((flags & EV_COLLIDE) != 0)
		{
			EventCellObjects[NumEventCellObjects].pos = ev->position;
			EventCellObjects[NumEventCellObjects].yang = (ev->rotation.vy + 1024) >> 6;
			EventCellObjects[NumEventCellObjects].type = ev->modelIdx;
			NumEventCellObjects++;
		}
	}
}

// [A]
// NOTE: [A] psx-pc: the events of the rear view mirror (game/mirror.c; the PC mirror called
// DisplayEvents): those DrawEvents draws (active; in the PSX PVS unless EV_FAR_MODEL), at the
// position and rotation DrawEvents left this frame (the ground tilt), drawn by draw.c
// DrawMirrorModel with the mirror's camera; no wake smoke, no tram sparks, no tilt, no PSX
// FrustrumCheck (the PC frustum of DrawMirrorModel). The EV_DISTANCE_CULL test is on the world x / z
// distance to the camera (the PSX: the view x / z).
// NOTE: [A] psx-pc: the helicopter rotor turns by rand() in DrawEvents; here by FrameCnt
// (MIRROR_ROTOR_STEP a frame, a guess) so the mirror does not call rand()
#define MIRROR_ROTOR_STEP	1229

void DrawMirrorEvents(int level)
{
	PATH_EVENT **list;
	PATH_EVENT *ev;
	unsigned int flags;
	IMATRIX m;
	IVECTOR world;
	SVECTOR angles;

	for (list = LevelEvents[level]; (ev = *list) != NULL; list++)
	{
		flags = ev->flags;

		if ((flags & EV_ACTIVE) == 0)
			continue;

		if ((flags & EV_FAR_MODEL) == 0 && PositionVisible((IVECTOR *)&ev->position) == 0)
			continue;

		if ((flags & EV_HELICOPTER) != 0)
		{
			world.vx = ev->position.vx;
			world.vy = ev->position.vy - ROTOR_HEIGHT;
			world.vz = ev->position.vz;

			angles.vx = ev->rotation.vx;
			angles.vy = (short)((FrameCnt * MIRROR_ROTOR_STEP) & 0xFFF);
			angles.vz = ev->rotation.vz;

			Calc_Object_MatrixXYZ(&m, &angles);
			DrawMirrorModel(gRotorPtr, &m, &world, 1);
		}

		world.vx = ev->position.vx;
		world.vy = ev->position.vy;
		world.vz = ev->position.vz;

		angles.vx = ev->rotation.vx;
		angles.vy = ev->rotation.vy + 1024;
		angles.vz = ev->rotation.vz;

		Calc_Object_MatrixYZX(&m, &angles);

		if ((flags & EV_FAR_MODEL) != 0)
		{
			DrawMirrorModel(ev->model, &m, &world, 1);
		}
		else if ((flags & (EV_ON_GROUND | EV_DISTANCE_CULL)) != EV_DISTANCE_CULL || ev->position.vy >= camera_position.vy ||
			ABS(ev->position.vx - camera_position.vx) + ABS(ev->position.vz - camera_position.vz) <= EVENT_CULL_DIST)
		{
			DrawMirrorModel(ev->model, &m, &world, 0);
		}
	}
}
