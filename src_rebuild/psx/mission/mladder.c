#include "driver.h"
/* Driver 1 PSX - mission ladder.
   IDA folder: GAME/MLADDER.C, addresses 0x6EACC-0x6F20C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* NOTE: file-local layouts from IDA (psx/types/game.h); propose moving the
   shared MLADDER_* / MISSION_PSX / SAVE_DATA types to a common header. */
/* Only the objective field of MISSION_PSX is read here (offset 0x104). */
typedef struct MISSION_VIEW { char pad[0x104]; int objective; } MISSION_VIEW;




/* Data in address order. All are global in the IDB. */
int mladder_level;					/* 0x96F90, NOTE: owned here (only the ladder writes it) */
MLADDER_ROOM_PSX *mladder_rooms;		/* 0x977E0 */
MLADDER_ROOM_PSX *mladder_room;		/* 0x977E4 */
int mladder_flags;					/* 0x977E8 */
MLADDER_CMD *mladder_command;		/* 0x977EC */
MLADDER_CMD *mladder_commands;		/* 0x977F0 */

/* NOTE: constant tables at 0x8D0EC (15 entries, -1 terminator) and 0x8D1A0
   (7 entries, -1 terminator), read-only data of this folder. */
static const MLADDER_RENDER mladder_renders[15] =
{
	{ 5, 51, 4 }, { 10, 51, 8 }, { 14, 55, 103 }, { 20, 55, 16 },
	{ 21, 55, 17 }, { 22, 55, 106 }, { 28, 57, 23 }, { 29, 57, 24 },
	{ 30, 57, 25 }, { 37, 58, 32 }, { 40, 58, 35 }, { 41, 58, 36 },
	{ 42, 58, 37 }, { 43, 58, 38 }, { -1, -1, 0 }
};
static const MLADDER_RENDER mladder_msg_renders[7] =
{
	{ 8, 59, 100 }, { 11, 59, 101 }, { 12, 59, 102 }, { 15, 60, 104 },
	{ 17, 60, 105 }, { 39, 62, 105 }, { -1, -1, 0 }
};

/* NOTE: 0x1FE000 is one load area for data\mladder.psx (0xEE8 bytes):
   [0] command count (182 in the IDB), then MLADDER_CMD[n] from +4, then the
   room table. IDA had split off +4 as a separate byte item; it is gone now. */
unsigned char mladder_file[0xEE8];	/* 0x1FE000 */

/* [0x6EACC] [D] */
// NOTE: guessed name - loads data\mladder.psx and resets ladder state.
int LoadMissionLadder(void)
{
	Loadfile("data\\mladder.psx", (char *)mladder_file);
	mladder_commands = (MLADDER_CMD *)(mladder_file + 4);
	mladder_flags = 0;
	gSaveData.mladder_index = 0;
	gSaveData.mladder_flags = 0;
	gSaveData.mladder_level = 0;
	mladder_rooms = (MLADDER_ROOM_PSX *)(mladder_file + 4 * *(int *)mladder_file + 2);
	return 1;
}

/* [0x6EB48] [D] */
int InitMissionLadder(void)
{
	return Loadfile("data\\mladder.psx", (char *)mladder_file);
}

/* [0x6EB74] [D] */
// NOTE: returns -1 in $v0, no caller uses it.
void RunMissionLadder(void)
{
	int running = 1;
	int next_cmd;
	int cmd_index;
	int level;
	int flags;
	int index;
	int i;
	int xa;
	int missionNum;
	int render;

	mladder_command = &mladder_commands[gSaveData.mladder_index];
	mladder_level = gSaveData.mladder_level;
	mladder_flags = gSaveData.mladder_flags;
	while (running)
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
			if (mladder_command == 0)
			{
				gLadderState = 0;
				running = 0;
			}
			goto tail;
		case MLC_MISSION:
			missionNum = mladder_command->data;
			GameType = GT_MISSION;
			GameLevel = mladder_level;
			gCurrentMissionNumber = missionNum;
			GameStart();
			GameType = GT_AFTERMISSION;
			next_cmd = mladder_command->next_cmd;
			goto set_command;
		case MLC_RENDER:
			render = mladder_command->data;
			GameType = GT_RENDER;
			gRenderToPlay = render;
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
			if (mission.objective != 4080)
				goto next_command;
			next_cmd = mladder_command->else_cmd;
			goto set_command;
		case MLC_JUMP:
			goto next_command;
		case MLC_RETRY:
			if (mission.objective != 4080)
				goto next_command;
			cmd_index = gSaveData.mladder_index;
			level = gSaveData.mladder_level;
			flags = gSaveData.mladder_flags;
			goto restore;
		case MLC_QUITONFAIL:
			if (mission.objective == 4080)
			{
				cmd_index = gSaveData.mladder_index;
				level = gSaveData.mladder_level;
				flags = gSaveData.mladder_flags;
				running = 0;
				gLadderState = 0;
restore:
				mladder_command = &mladder_commands[cmd_index];
				mladder_level = level;
				mladder_flags = flags;
			}
			else
				goto next_command;
			goto tail;
		default:
			running = 0;
			goto tail;
		}
next_command:
		next_cmd = mladder_command->next_cmd;
set_command:
		mladder_command = &mladder_commands[next_cmd];
tail:
		if (gExitLadder == -1)
		{
			gLadderState = 0;
			running = 0;
		}
	}
}

/* [0x6EE90] [D] */
// NOTE: sets bit n in the mission ladder flags; PC TriggerFlag role.
int TriggerFlag(int flagIndex)
{
	mladder_flags |= 1 << flagIndex;
	return 1 << flagIndex;
}

/* [0x6EEAC] [D] */
// NOTE: tests bit n in the mission ladder flags; PC FlagTriggered role.
int FlagTriggered(int flagIndex)
{
	return (mladder_flags & (1 << flagIndex)) != 0;
}

/* [0x6EEC4] [D] */
// NOTE: name from Driver PC (RunLadderRoom); runs a ladder room command
// (loads FRONTEND.BIN / MCARD.BIN) and returns the chosen command, 0 on quit.
MLADDER_CMD *RunLadderRoom(MLADDER_ROOM_PSX *room)
{
	MLADDER_ROOM_PSX copy;
	int choice;
	int i;
	int sp;
	int played;
	int msg;
	int xa;
	int v;
	int missionNum;
	int oldState;

	for (i = 0; i < 4; i++)
		copy.messages[i] = room->messages[i];
	StopAllChannels();
	FreeXM();
	GameLevel = mladder_level;

	for (i = 0; mladder_renders[i].mission != -1; i++)
	{
		if (copy.messages[0].data == mladder_renders[i].mission)
			break;
	}
	if (mladder_renders[i].mission != -1)
	{
		sp = (int)GetSp();
		PlayRender(mladder_renders[i].render);
		SetSp((unsigned int)sp);
		ReInitSystem();
		PrepareXA();
		xa = mladder_renders[i].xa;
		if (xa >= 100)
			PlayXA(16, 0, xa - 100);
		else
			PlayXA(8, xa / 8, xa % 8);
		while (XAPrepared() != 0)
		{
			ReadInput();
			if (paddp != 0)
				StopXA();
		}
		SetDispMask(0);
		Loadfile("data\\mladder.psx", (char *)mladder_file);
		return &mladder_commands[room->messages[0].command];
	}

	while (1)
	{
		GameLevel = mladder_level;
		LOAD_OVERLAY("FRONTEND.BIN", frontend_overlay_load_addr);
		LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
		choice = DoFlat(&copy);
		if (choice >= 0)
			break;
		if (choice == -1)
			return 0;
		{
			oldState = gLadderState;

			GameType = GT_TAKEARIDE;
			gLadderState = 3;
			if (mladder_level == 0)
				missionNum = 132;
			else if (mladder_level == 1)
				missionNum = 135;
			else if (mladder_level == 2)
				missionNum = 136;
			else
				missionNum = 139;
			gCurrentMissionNumber = missionNum;
			GameStart();
			gLadderState = oldState;
			GameType = GT_AFTERMISSION;
			PauseSound();
			FreeXM();
		}
	}
	played = 0;
	if (mladder_msg_renders[0].mission != -1)
	{
		for (i = 0; mladder_msg_renders[i].mission != -1; i++)
		{
			if (room->messages[choice].data == mladder_msg_renders[i].mission)
			{
				sp = (int)GetSp();
				PlayRender(mladder_msg_renders[i].render);
				SetSp((unsigned int)sp);
				ReInitSystem();
				PrepareXA();
				xa = mladder_msg_renders[i].xa;
				if (xa >= 100)
					PlayXA(16, 0, xa - 100);
				else
					PlayXA(8, xa / 8, xa % 8);
				while (XAPrepared() != 0)
				{
					ReadInput();
					if (paddp != 0)
						StopXA();
				}
				Loadfile("data\\mladder.psx", (char *)mladder_file);
				played = 1;
				break;
			}
		}
	}
	msg = choice;
	if (room->messages[msg].data == 19)
	{
		sp = (int)GetSp();
		PlayRender(33);
		SetSp((unsigned int)sp);
		ReInitSystem();
	}
	Loadfile("data\\mladder.psx", (char *)mladder_file); // IDA user comment: Redundant
	v = room->messages[msg].command;
	return &mladder_commands[v];
}
