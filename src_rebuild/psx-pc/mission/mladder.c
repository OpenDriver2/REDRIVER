#include "driver.h"

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct MLADDER_RENDER MLADDER_RENDER;

struct MLADDER_RENDER
{
  int mission;
  int render;
  int xa;
};
DR_SIZE(MLADDER_RENDER, 12);
/* ---- end of IDB types ---- */
/* Driver 1 PSX - mission ladder: the command list of data\mladder.psx that
   links the cities, the answerphone rooms, the missions and the renders.
   IDA folder: GAME/MLADDER.C, addresses 0x6EACC-0x6F2DC. */

/* DoFlat results below 0 */
#define FLAT_QUIT				(-1)	/* any other negative value: Take A Ride */

/* PlayXA types (GetXAData flags) */
#define XA_PLAY_MISSION			8		/* MV%d.XA, file / channel */
#define XA_PLAY_CUTS			16		/* CUTS.XA, channel */
#define XA_CHANNELS				8		/* channels per MV%d.XA */
#define MLADDER_XA_CUTS			100		/* MLADDER_RENDER.xa from here on: CUTS.XA channel xa - 100 */

/* Take A Ride from a room: the free-roam mission of the city */
#define TAKEARIDE_MIAMI			132
#define TAKEARIDE_FRISCO		135
#define TAKEARIDE_LA			136
#define TAKEARIDE_NEWYORK		139

/* NOTE: guessed names - a message with this data also plays render 33 after it is chosen. */
#define MLADDER_MSG_EXTRA_RENDER	19
#define MLADDER_EXTRA_RENDER		33

#define MLADDER_TABLE_END		(-1)

/* Data in address order. */
int mladder_level;						/* 0x96F90 */
MLADDER_ROOM_PSX *mladder_rooms;		/* 0x977E0 */
MLADDER_ROOM_PSX *mladder_room;			/* 0x977E4 */
int mladder_flags;						/* 0x977E8 */
MLADDER_CMD *mladder_command;			/* 0x977EC */
MLADDER_CMD *mladder_commands;			/* 0x977F0 */

/* 0x8D0EC: render + XA played on entering a room whose first message data matches .mission */
static MLADDER_RENDER mladder_renders[15] =
{
	{ 5, 51, 4 }, { 10, 51, 8 }, { 14, 55, 103 }, { 20, 55, 16 },
	{ 21, 55, 17 }, { 22, 55, 106 }, { 28, 57, 23 }, { 29, 57, 24 },
	{ 30, 57, 25 }, { 37, 58, 32 }, { 40, 58, 35 }, { 41, 58, 36 },
	{ 42, 58, 37 }, { 43, 58, 38 }, { MLADDER_TABLE_END, -1, 0 }
};

/* 0x8D1A0: render + XA played after the player picks a message whose data matches .mission */
static MLADDER_RENDER mladder_msg_renders[7] =
{
	{ 8, 59, 100 }, { 11, 59, 101 }, { 12, 59, 102 }, { 15, 60, 104 },
	{ 17, 60, 105 }, { 39, 62, 105 }, { MLADDER_TABLE_END, -1, 0 }
};

// [A] plays a render with its XA speech; the shared body of both RunLadderRoom tables
// NOTE: [A] psx-pc: the stack pointer saves around PlayRender are left out; the wait for the speech
// shows frames of the last picture (ShowFrame2D), the PSX display stayed as it was.
static void PlayLadderRender(MLADDER_RENDER *r)
{
	PlayRender(r->render);
	ReInitSystem();
	PrepareXA();

	if (r->xa >= MLADDER_XA_CUTS)
		PlayXA(XA_PLAY_CUTS, 0, r->xa - MLADDER_XA_CUTS);
	else
		PlayXA(XA_PLAY_MISSION, r->xa / XA_CHANNELS, r->xa % XA_CHANNELS);

	while (XAPrepared() != 0)
	{
		ReadInput();
		if (paddp != 0)
			StopXA();
		ShowFrame2D(1, 1);
	}
#if 0 // the PSX code
	unsigned int sp;

	sp = GetSp();
	PlayRender(r->render);
	SetSp(sp);
	ReInitSystem();
	PrepareXA();

	if (r->xa >= MLADDER_XA_CUTS)
		PlayXA(XA_PLAY_CUTS, 0, r->xa - MLADDER_XA_CUTS);
	else
		PlayXA(XA_PLAY_MISSION, r->xa / XA_CHANNELS, r->xa % XA_CHANNELS);

	while (XAPrepared() != 0)
	{
		ReadInput();
		if (paddp != 0)
			StopXA();
	}
#endif
}

/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x868DC */
SAVE_DATA gSaveData =
{
	0,
	0,
	0,
	0,
	{ 0 },
	{ 0 },
	{
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
		},
	},
	{
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
			{ { 0 }, 2147483647 },
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
			{ { 0 }, 2147483647 },
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
			{ { 0 }, 2147483647 },
		},
		{
			{
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
				{ { 0 }, 2147483647 },
			},
			{ { 0 }, 2147483647 },
		},
	},
};
int gLadderState;	/* 0x96814 */

// [0x6EACC] [D]
// NOTE: guessed name - loads data\mladder.psx and resets the ladder state.
int LoadMissionLadder(void)
{
	Loadfile("data\\mladder.psx", mladder_file);

	/* [0] command count, MLADDER_CMD[count], one more dword, then the rooms */
	mladder_commands = (MLADDER_CMD *)((int *)mladder_file + 1);
	mladder_flags = 0;
	gSaveData.mladder_index = 0;
	gSaveData.mladder_flags = 0;
	gSaveData.mladder_level = 0;
	mladder_rooms = (MLADDER_ROOM_PSX *)((char *)&mladder_commands[*(int *)mladder_file] + sizeof(int));

	return 1;
}

// [0x6EB48] [D]
int InitMissionLadder(void)
{
	return Loadfile("data\\mladder.psx", mladder_file);
}

// [0x6EB74] [D]
void RunMissionLadder(void)
{
	int running;
	int next_cmd;

	running = 1;
	mladder_command = &mladder_commands[gSaveData.mladder_index];
	mladder_level = gSaveData.mladder_level;
	mladder_flags = gSaveData.mladder_flags;

	do
	{
		switch (mladder_command->type)
		{
			case MLC_SETCITY:
				mladder_level = mladder_command->data;
				if (gNumCitiesOpen < mladder_level + 1)
					gNumCitiesOpen = mladder_level + 1;
				next_cmd = mladder_command->next_cmd;
				goto set_command;
			case MLC_ROOM:
				gSaveData.numCitiesOpen = gNumCitiesOpen;
				gSaveData.mladder_index = mladder_command - mladder_commands;
				gSaveData.mladder_flags = mladder_flags;
				gSaveData.mladder_level = mladder_level;
				mladder_room = &mladder_rooms[mladder_command->data];
				mladder_command = RunLadderRoom(mladder_room);
				if (mladder_command == NULL)
				{
					gLadderState = 0;
					running = 0;
				}
				break;
			case MLC_MISSION:
				GameType = GT_MISSION;
				GameLevel = mladder_level;
				gCurrentMissionNumber = mladder_command->data;
				GameStart();
				GameType = GT_AFTERMISSION;
				next_cmd = mladder_command->next_cmd;
				goto set_command;
			case MLC_RENDER:
				GameType = GT_RENDER;
				gRenderToPlay = mladder_command->data;
				GameStart();
				if (gExitLadder == 1)
				{
					gLadderState = 0;
					running = 0;
				}
				goto next_command;
			case MLC_TRIGGER:
				TriggerFlag(mladder_command->data);
				goto next_command;
			case MLC_IF:
				if (FlagTriggered(mladder_command->data))
					goto next_command;
				next_cmd = mladder_command->else_cmd;
				goto set_command;
			case MLC_IFOK:
				if (mission.objective != MISSION_OBJ_FAILED)
					goto next_command;
				next_cmd = mladder_command->else_cmd;
				goto set_command;
			case MLC_JUMP:
				goto next_command;
			case MLC_RETRY:
			case MLC_QUITONFAIL:
				if (mission.objective != MISSION_OBJ_FAILED)
					goto next_command;

				/* back to the last room */
				if (mladder_command->type == MLC_QUITONFAIL)
				{
					running = 0;
					gLadderState = 0;
				}
				mladder_command = &mladder_commands[gSaveData.mladder_index];
				mladder_level = gSaveData.mladder_level;
				mladder_flags = gSaveData.mladder_flags;
				break;
			default:
				running = 0;
				break;
			next_command:
				next_cmd = mladder_command->next_cmd;
			set_command:
				mladder_command = &mladder_commands[next_cmd];
				break;
		}

		if (gExitLadder == -1)
		{
			gLadderState = 0;
			running = 0;
		}
	} while (running);
}

// [0x6EE90] [D]
int TriggerFlag(int flagIndex)
{
	mladder_flags |= 1 << flagIndex;
	return 1 << flagIndex;
}

// [0x6EEAC] [D]
BOOL FlagTriggered(int flagIndex)
{
	return (mladder_flags & (1 << flagIndex)) != 0;
}

// [0x6EEC4] [D] [A]
// Returns the command of the chosen message, NULL when the player quits.
// NOTE: [A] psx-pc: the overlays are not loaded (the MCARD one is gone: the motel saves as the PC,
// flat/savegame.c), the stack pointer saves around PlayRender and SetDispMask are left out.
MLADDER_CMD *RunLadderRoom(MLADDER_ROOM_PSX *room)
{
	MLADDER_ROOM_PSX copy;
	MLADDER_RENDER *r;
	int choice;
	int oldState;

	copy = *room;
	StopAllChannels();
	FreeXM();
	GameLevel = mladder_level;

	/* a room that is only a render: play it and go on with its first message */
	for (r = mladder_renders; r->mission != MLADDER_TABLE_END; r++)
	{
		if (copy.messages[0].data == r->mission)
		{
			PlayLadderRender(r);
			Loadfile("data\\mladder.psx", mladder_file);
			return &mladder_commands[room->messages[0].command];
		}
	}

	while (1)
	{
		GameLevel = mladder_level;

		choice = DoFlat(&copy);
		if (choice >= 0)
			break;
		if (choice == FLAT_QUIT)
			return NULL;

		/* Take A Ride */
		oldState = gLadderState;
		GameType = GT_TAKEARIDE;
		gLadderState = 3;

		switch (mladder_level)
		{
			case 0:
				gCurrentMissionNumber = TAKEARIDE_MIAMI;
				break;
			case 1:
				gCurrentMissionNumber = TAKEARIDE_FRISCO;
				break;
			case 2:
				gCurrentMissionNumber = TAKEARIDE_LA;
				break;
			case 3:
				gCurrentMissionNumber = TAKEARIDE_NEWYORK;
				break;
		}

		GameStart();
		gLadderState = oldState;
		GameType = GT_AFTERMISSION;
		PauseSound();
		FreeXM();
	}

	for (r = mladder_msg_renders; r->mission != MLADDER_TABLE_END; r++)
	{
		if (room->messages[choice].data == r->mission)
		{
			PlayLadderRender(r);
			Loadfile("data\\mladder.psx", mladder_file);
			break;
		}
	}

	if (room->messages[choice].data == MLADDER_MSG_EXTRA_RENDER)
	{
		PlayRender(MLADDER_EXTRA_RENDER);
		ReInitSystem();
	}

	Loadfile("data\\mladder.psx", mladder_file);	/* redundant in the original */

	return &mladder_commands[room->messages[choice].command];
#if 0 // the PSX code
	MLADDER_ROOM_PSX copy;
	MLADDER_RENDER *r;
	int choice;
	int oldState;
	unsigned int sp;

	copy = *room;
	StopAllChannels();
	FreeXM();
	GameLevel = mladder_level;

	/* a room that is only a render: play it and go on with its first message */
	for (r = mladder_renders; r->mission != MLADDER_TABLE_END; r++)
	{
		if (copy.messages[0].data == r->mission)
		{
			PlayLadderRender(r);
			SetDispMask(0);
			Loadfile("data\\mladder.psx", mladder_file);
			return &mladder_commands[room->messages[0].command];
		}
	}

	while (1)
	{
		GameLevel = mladder_level;
		LOAD_OVERLAY("FRONTEND.BIN", frontend_overlay_load_addr);
		LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);

		choice = DoFlat(&copy);
		if (choice >= 0)
			break;
		if (choice == FLAT_QUIT)
			return NULL;

		/* Take A Ride */
		oldState = gLadderState;
		GameType = GT_TAKEARIDE;
		gLadderState = 3;

		switch (mladder_level)
		{
			case 0:
				gCurrentMissionNumber = TAKEARIDE_MIAMI;
				break;
			case 1:
				gCurrentMissionNumber = TAKEARIDE_FRISCO;
				break;
			case 2:
				gCurrentMissionNumber = TAKEARIDE_LA;
				break;
			case 3:
				gCurrentMissionNumber = TAKEARIDE_NEWYORK;
				break;
		}

		GameStart();
		gLadderState = oldState;
		GameType = GT_AFTERMISSION;
		PauseSound();
		FreeXM();
	}

	for (r = mladder_msg_renders; r->mission != MLADDER_TABLE_END; r++)
	{
		if (room->messages[choice].data == r->mission)
		{
			PlayLadderRender(r);
			Loadfile("data\\mladder.psx", mladder_file);
			break;
		}
	}

	if (room->messages[choice].data == MLADDER_MSG_EXTRA_RENDER)
	{
		sp = GetSp();
		PlayRender(MLADDER_EXTRA_RENDER);
		SetSp(sp);
		ReInitSystem();
	}

	Loadfile("data\\mladder.psx", mladder_file);	/* redundant in the original */

	return &mladder_commands[room->messages[choice].command];
#endif
}
