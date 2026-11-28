#include "driver.h"
/* Driver 1 PSX - hard-coded path events (monorail, boats, trams, helicopters).
   IDA folder: GAME\EVENT.C, addresses 0x3181C-0x3246C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>
#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   PATH_EVENT/EVENT_NODE/CELL_OBJECT/MODEL to a shared PSX type header. */

/* 12 */




/* Other-file data (addresses from the IDB). */

extern MATRIX *_RotMatrixY(MATRIX *m, short angle);
extern void Setup_Smoke(VECTOR *ipos, int startW, int endW, int smokeType,
	int wheelSpeed, VECTOR *drift, int exhaust);
extern void Setup_Sparks(VECTOR *ipos, VECTOR *ispeed, int numSparks, char sparkType);

// [0x3181C] [D]
void SetUpEvents(int level, int loadModels)
{
	PATH_EVENT **list;
	PATH_EVENT *ev;
	PATH_EVENT **next;
	MODEL *model;
	short modelIdx;
	unsigned int flags;
	int i;
	int x;

	list = LevelEvents[level];
	ev = *list;
	EventTrigger = 0;
	EventFinished = 0;
	EventStarted = 0;
	EventAtSpeed = 0;
	next = list + 1;
	if (!ev)
		return;
	while (1)
	{
		if (loadModels)
		{
			model = FindModelPtrWithName(ev->modelName);
			ev->model = model;
			if (model)
			{
				modelIdx = 0;
				if (model != modelpointers[0])
				{
					i = 0;
					while (model != modelpointers[i])
					{
						++i;
						++modelIdx;
					}
				}
				ev->modelIdx = modelIdx;
			}
			else
			{
				printf("Model %s was not found\n", ev->modelName);
			}
		}
		flags = ev->flags;
		if ((flags & 0x40000) == 0)
			break;
		if (gCurrentMissionNumber == 20)
		{
			ev->position.vy = ev->startY;
			ev->position.vx = ev->node[1].x;
			ev->position.vz = ev->node[1].z;
			ev->speed = (flags & 0x10) ? ev->maxSpeed : 0;
			if ((flags & 0x8000) && gCurrentMissionNumber == 13)
				ev->speed = 130;
			ev->nodeIdx = 2;
			ev->flags = (ev->flags & 0xFFFFFF) | 0x9000000;
			if (ev->waitTime == 32000)
			{
				ev->timer = 32000;
				ev->field_32 = 0;
				ev->turnSpeed = 0;
				ev->field_36 = 0;
			}
			else
			{
				ev->timer = 100;
				ev->field_32 = 0;
				ev->turnSpeed = 0;
				ev->field_36 = 0;
			}
		}
		ev = *next++;
		if (!ev)
			return;
	}
	if ((flags & 0x10000) && gCurrentMissionNumber == 24)
		x = -200000;
	else
		x = ev->node[1].x;
	ev->position.vx = x;
	ev->position.vy = ev->startY;
	ev->position.vz = ev->node[1].z;
	ev->speed = (flags & 0x10) ? ev->maxSpeed : 0;
	if ((flags & 0x8000) && gCurrentMissionNumber == 13)
		ev->speed = 130;
	ev->nodeIdx = 2;
	ev->flags = (ev->flags & 0xFFFFFF) | 0x9000000;
	ev->timer = (ev->waitTime == 32000) ? 32000 : 100;
	ev->field_32 = 0;
	ev->turnSpeed = 0;
	ev->field_36 = 0;
}

// [0x31AE0] [D]
void DrawEvents(int level)
{
	PATH_EVENT **list;
	PATH_EVENT *ev;
	PATH_EVENT **next;
	unsigned int flags;
	int rotZ;
	int v6;
	int v7;
	int v8;
	int tiltChange;
	int zBias;
	int skipRender;
	MATRIX m;
	VECTOR pos;
	SVECTOR angles;
	VECTOR groundPos;
	VECTOR smokePos;
	VECTOR Drift;
	VECTOR ipos;
	VECTOR ispeed;
	MODEL *model;
	int i;
	int absX, absZ;

	list = LevelEvents[level];
	ev = *list;
	next = list + 1;
	if (!ev)
		return;
	do
	{
		flags = ev->flags;
		rotZ = ev->rotation.vz;
		v6 = flags & 0x200;
		if (flags & 4)
		{
			if (((ev->rotation.vy - 1024) & 0x800) != 0)
			{
				groundPos.vx = ev->position.vx;
				groundPos.vz = ev->position.vz + 250;
				groundPos.vy = ev->position.vy;
				v7 = -MapHeight(&groundPos);
				groundPos.vz -= 500;
			}
			else
			{
				groundPos.vx = ev->position.vx + 250;
				groundPos.vz = ev->position.vz;
				groundPos.vy = ev->position.vy;
				v7 = -MapHeight(&groundPos);
				groundPos.vx -= 500;
			}
			v8 = -MapHeight(&groundPos);
			ev->rotation.vz = (short)ratan2(v8 - v7, 500);
			ev->position.vy = (short)((v8 + v7) >> 1);
			v6 = flags & 0x200;
		}
		if (v6)
		{
			smokePos.vy = (Random(3) & 0x3F) - 60;
			i = 2 * (ev->rotation.vy & 0xFFF);
			smokePos.vx = (125 * rcossin_tbl[i]) >> 9;
			smokePos.vz = (125 * rcossin_tbl[i + 1]) >> 9;
			smokePos.vx += ev->position.vx + (Random(0) & 0x7F);
			smokePos.vz += ev->position.vz + (Random(1) & 0x7F);
			Drift.vx = 0;
			Drift.vy = 10;
			Drift.vz = 0;
			if (ev->speed >= 61 && PositionVisible(&smokePos) == 1)
				Setup_Smoke(&smokePos, 200, 400, 5, ev->speed - 60, &Drift, 0);
		}
		SetFrustrumMatrix();
		if ((flags & 0x1000000) == 0)
			goto next_event;
		if (FrustrumCheck((CELL_OBJECT *)&ev->position, 800) == -1)
			goto next_event;
		if ((flags & 0x400) == 0 && PositionVisible(&ev->position) == 0)
			goto next_event;
		if (flags & 0x100)
		{
			pos.vx = ev->position.vx - camera_position.vx;
			pos.vy = ev->position.vy - (camera_position.vy + 850);
			pos.vz = ev->position.vz - camera_position.vz;
			angles.vx = ev->rotation.vx;
			angles.vy = rand() & 0xFFF;
			angles.vz = ev->rotation.vz;
			Calc_Object_MatrixXYZ(&m, &angles);
			_RotMatrixY(&m, (short)(rand() & 0xFFF));
			SetRotMatrix(&inv_camera_matrix);
			MatrixRotate(&pos);
			rotZ -= ev->rotation.vz;
			if (rotZ < 0)
				rotZ = -rotZ;
			DrawEventModel(gRotorPtr, &m, &pos);
		}
		model = ev->model;
		pos.vx = ev->position.vx - camera_position.vx;
		pos.vy = ev->position.vy - camera_position.vy;
		pos.vz = ev->position.vz - camera_position.vz;
		angles.vx = ev->rotation.vx;
		angles.vy = ev->rotation.vy + 1024;
		angles.vz = ev->rotation.vz;
		Calc_Object_MatrixYZX(&m, &angles);
		SetRotMatrix(&inv_camera_matrix);
		MatrixRotate(&pos);
		tiltChange = rotZ - ev->rotation.vz;
		if (tiltChange < 0)
			tiltChange = -tiltChange;
		skipRender = 0;
		zBias = 0;
		if (flags & 0x400)
		{
			DrawEventModel(model, &m, &pos);
		}
		else
		{
			if ((flags & 4) == 0 && ev->position.vy < camera_position.vy)
			{
				if (flags & 0x20000)
				{
					absX = pos.vx < 0 ? -pos.vx : pos.vx;
					absZ = pos.vz < 0 ? -pos.vz : pos.vz;
					if (absX + absZ > 34999)
						skipRender = 1;
					else
						zBias = 600;
				}
				else
				{
					zBias = 40;
				}
			}
			if (!skipRender)
				RenderModel(model, &m, &pos, zBias);
		}
		if ((flags & 4) && tiltChange >= 6)
		{
			SetRotMatrix(&m);
			for (i = 0; i < 4; i++)
			{
				memset(&ispeed, 0, sizeof(ispeed));
				ipos.vx = TramSparkOffsets[i].vx;
				ipos.vy = TramSparkOffsets[i].vy;
				ipos.vz = TramSparkOffsets[i].vz;
				MatrixRotate(&ipos);
				ipos.vx += ev->position.vx;
				ipos.vy += ev->position.vy;
				ipos.vz += ev->position.vz;
				Setup_Sparks(&ipos, &ispeed, 5, 0);
			}
		}
	next_event:
		ev = *next++;
	}
	while (ev);
}

// [0x32088] [D]
// NOTE: many register copies in the IDA decompilation are dead and were
// removed; the flag/state transitions are kept verbatim. Names for the event
// flags come from the IDA comments/report.
void StepEvents(int level)
{
	PATH_EVENT **list;
	PATH_EVENT *ev;
	PATH_EVENT **next;
	unsigned int flags;
	int slowSpeed;
	int dx, dz, dist;
	int maxSpeed;
	short speed;
	EVENT_NODE *node;
	int vy;
	int v47;
	int i;
	int newIdx;
	int oldIdx;
	int dirIdx;
	int waitTime;
	int rise;
	short turnAngle;
	int v42, v43;
	int nodeFlags;

	list = LevelEvents[level];
	NumEventCellObjects = 0;
	ev = *list;
	if (!ev)
		return;
	next = list + 1;
	do
	{
		flags = ev->flags;
		if (flags & 0x200)
		{
			if (EventTrigger)
			{
				EventTargetPosition.vx = ev->position.vx;
				EventTargetPosition.vy = ev->position.vy;
				EventTargetPosition.vz = ev->position.vz;
				EventStarted = 1;
			}
		}
		else if (flags & 0x18000)
		{
			EventTargetPosition.vx = ev->position.vx;
			EventTargetPosition.vy = ev->position.vy;
			EventTargetPosition.vz = ev->position.vz;
		}
		if ((flags & 0x1000000) == 0)
			goto next_event;
		if ((flags & 0x8000000) == 0)
		{
			if ((flags & 0x8000) && gCurrentMissionNumber == 13)
			{
				speed = ev->speed + 2;
				ev->speed = speed;
				if (speed >= 261)
					ev->speed = 260;
			}
			else
			{
				maxSpeed = ev->maxSpeed;
				speed = ev->speed + 1;
				ev->speed = speed;
				if (speed > maxSpeed)
					ev->speed = (short)maxSpeed;
			}
		}
		if ((flags & 0x10000) && gCurrentMissionNumber == 24)
		{
			EventTargetPosition.vx = ev->position.vx;
			EventTargetPosition.vy = ev->position.vy;
			EventTargetPosition.vz = ev->position.vz;
			if (ev->speed >= 41)
				EventAtSpeed = 1;
			if (ev->speed < 10 && EventAtSpeed)
				EventFinished = 1;
		}
		if (flags & 0x40000)
		{
			if (EventTrigger)
			{
				EventTargetPosition.vx = ev->position.vx;
				EventTargetPosition.vy = ev->position.vy;
				EventTargetPosition.vz = ev->position.vz;
				if (ev->speed >= 41)
					EventAtSpeed = 1;
				if (ev->position.vy < -6000)
					EventFinished = 1;
			}
		}
		slowSpeed = 160;
		if (flags & 0x80)
		{
			slowSpeed = 60;
			if (!EventStarted && (flags & 0x8000) && ev->nodeIdx >= 7 && ev->speed < 10)
				EventFinished = 1;
			if ((flags & 0x6000000) == 0)
			{
				node = &ev->node[ev->nodeIdx];
				if (ev->rotation.vy & 0x400)
				{
					if (ev->position.vz >= node->z)
					{
						ev->position.vz -= 8;
						if (ev->position.vz < node->z)
							ev->position.vz = node->z;
					}
					else
					{
						ev->position.vz += 8;
						if (node->z < ev->position.vz)
							ev->position.vz = node->z;
					}
				}
				else
				{
					if (ev->position.vx >= node->x)
					{
						ev->position.vx -= 8;
						if (ev->position.vx < node->x)
							ev->position.vx = node->x;
					}
					else
					{
						ev->position.vx += 8;
						if (node->x < ev->position.vx)
							ev->position.vx = node->x;
					}
				}
			}
		}
		node = &ev->node[ev->nodeIdx];
		dz = ev->position.vz - node->z;
		dx = ev->position.vx - node->x;
		if (flags & 0x100)
			slowSpeed = 160;
		if ((unsigned)(dx + 10000) >= 0x4E21 || (unsigned)(dz + 10000) >= 0x4E21)
		{
			dist = 10000;
		}
		else
		{
			dist = SquareRoot0(dx * dx + dz * dz);
			if (dist < 6000 || (flags & 0x6000000))
			{
				if (slowSpeed < ev->speed || (flags & 0x8000000))
				{
					if (flags & 0x80)
					{
						if ((flags & 0x8000) && gCurrentMissionNumber == 13)
							ev->speed -= 10;
						else
							ev->speed -= 5;
					}
					else
					{
						ev->speed -= 3;
					}
					if (ev->speed < 0)
						ev->speed = 0;
				}
			}
		}
		if (flags & 0x40)
		{
			if (EventStarted && ev->nodeIdx >= 3 && ev->speed < 10)
				EventFinished = 1;
			ratan2(dx, dz);				// NOTE: result unused in the original
			if (ev->node[ev->nodeIdx + 1].x == 0xFFFFFF && ev->speed >= 41)
				ev->speed -= 2;
			vy = ev->rotation.vy;
			v42 = ev->position.vx - node->x;
			v43 = ev->position.vz - node->z;
			if (ev->timer == 0 && (ev->flags & 0x8000000) == 0)
			{
				turnAngle = (short)ratan2(v42, v43);
				v47 = 2048 - ((ev->rotation.vy - (turnAngle & 0xFFF) + 2048) & 0xFFF);
				if (ev->turnSpeed > v47)
				{
					ev->turnSpeed = (short)(ev->turnSpeed - 32);
					if (ev->turnSpeed < v47)
						ev->turnSpeed = (short)v47;
				}
				else if (ev->turnSpeed < v47)
				{
					ev->turnSpeed = (short)(ev->turnSpeed + 32);
					if (v47 < ev->turnSpeed)
						ev->turnSpeed = (short)v47;
				}
				vy += (flags & 1) ? ev->turnSpeed >> 6 : ev->turnSpeed >> 4;
				ev->rotation.vx = (short)((flags & 0x100) ? ev->turnSpeed : ev->turnSpeed >> 2);
			}
			if (flags & 0x100)
			{
				int low = ev->rotation.vz - 8;
				int high = ev->rotation.vz + 8;
				if (2 * ev->speed >= ev->rotation.vz)
				{
					ev->rotation.vz = (short)high;
					low = 2 * ev->speed;
				}
				else
				{
					ev->rotation.vz = (short)low;
					high = 2 * ev->speed;
				}
				if (low < high)
					ev->rotation.vz = (short)(2 * ev->speed);
			}
			else
			{
				i = ((ev->position.vx + ev->position.vy) >> 8) & 0x1F;
				ev->rotation.vz = (short)(EventBobTable[i] - (ev->speed >> 1));
			}
		}
		else
		{
			if (flags & 0x2000000)
			{
				vy = ev->rotation.vy - 32;
				if ((vy & 0x3FF) == 0)
				{
					ev->flags &= -33619968 | 0xFFFF;
					vy = ev->rotation.vy;
				}
				else
				{
					ev->rotation.vy = (short)(vy & 0xFFF);
					vy = ev->rotation.vy;
				}
			}
			else if (flags & 0x4000000)
			{
				vy = ev->rotation.vy + 32;
				if ((vy & 0x3FF) == 0)
				{
					ev->flags &= -67174400 | 0xFFFF;
					vy = ev->rotation.vy;
				}
				else
				{
					ev->rotation.vy = (short)(vy & 0xFFF);
					vy = ev->rotation.vy;
				}
			}
			else
			{
				vy = ratan2(dx, dz) & 0xFFF;
			}
		}
		if ((flags & 2) == 0)
			ev->rotation.vy = (short)vy;
		if (EventTrigger == 1 && (flags & 8))
		{
			EventTrigger = 2;
			ev->timer = 0;
		}
		if (ev->timer)
			--ev->timer;
		else
			ev->flags &= ~0x8000000u;
		if (flags & 0x100)
		{
			speed = (short)-((unsigned short)ev->position.vy + 1000);
			if (speed & 0x8000)
				speed = 0;
			speed >>= 5;
		}
		i = 2 * (vy & 0xFFF);
		ev->position.vx -= (ev->speed * rcossin_tbl[i]) >> 12;
		ev->position.vz -= (ev->speed * rcossin_tbl[i + 1]) >> 12;
		if ((flags & 0x2000) && ev->timer == 0)
		{
			rise = -10;
			if (ev->position.vy >= -4000)
			{
				if (ev->position.vy >= -2000)
				{
					if (ev->position.vy < -1000)
						rise = -40;
				}
				else
				{
					rise = -30;
				}
			}
			else
			{
				rise = -20;
			}
			ev->position.vy += rise;
		}
		if ((flags & 0x4000) && ev->timer == 0)
		{
			ev->position.vy += (GameLevel != 0) ? 20 : 10;
			if (ev->position.vy >= 301)
				ev->position.vy = 300;
		}
		if ((flags & 0x8000) && ev->timer == 0)
		{
			ev->position.vy -= 40;
			if (ev->position.vy < -40000)
				ev->position.vy = -40000;
		}
		if (dist < 1500)
		{
			int addCellObject = flags & 1;
			if ((ev->flags & 0x6000000) == 0)
			{
				oldIdx = ev->nodeIdx;
				newIdx = oldIdx - 1;
				if ((flags & 0x10000000) == 0)
					newIdx = oldIdx + 1;
				ev->nodeIdx = (unsigned char)newIdx;
				dirIdx = flags & 0x20;
				if ((flags & 0x1010) != 0)
					goto reached_node;
				if (ev->node[ev->nodeIdx].x != 0xFFFFFF)
					goto reached_node;
				if (ev->speed >= 7 || (flags & 8))
				{
					ev->nodeIdx = (unsigned char)oldIdx;
					ev->flags |= 0x8000000;
					ev->timer = ev->waitTime;
					goto add_cell;
				}
			reached_node:
				if (ev->node[ev->nodeIdx].x != 0xFFFFFF)
				{
					if (dirIdx)
						ev->timer = ev->waitTime;
					if (flags & 0x80)
					{
						EVENT_NODE *from = &ev->node[oldIdx];
						EVENT_NODE *to = &ev->node[ev->nodeIdx];
						short h = (short)ratan2(from->x - to->x, from->z - to->z);
						nodeFlags = (((ev->rotation.vy - (h & 0xFFF) + 2048) & 0xFFF) >= 0x800)
							? 0x2000000 : 0x4000000;
						ev->flags |= nodeFlags;
						ev->rotation.vy = (ev->rotation.vy + 512) & 0xC00;
					}
					goto add_cell;
				}
				// end-of-path node
				waitTime = ev->waitTime;
				ev->speed = 0;
				ev->timer = waitTime;
				if (flags & 0x10)
				{
					ev->nodeIdx = 1;
					if ((flags & 0x10000) && gCurrentMissionNumber == 24)
						ev->position.vx = -200000;
					else
						ev->position.vx = ev->node[1].x;
					ev->position.vy = ev->startY;
					ev->position.vz = ev->node[1].z;
					ev->speed = (flags & 0x10) ? ev->maxSpeed : 0;
					if ((flags & 0x8000) && gCurrentMissionNumber == 13)
						ev->speed = 130;
					ev->nodeIdx = 2;
					ev->flags = (ev->flags & 0xFFFFFF) | 0x9000000;
					ev->timer = (ev->waitTime == 32000) ? 32000 : 100;
					ev->field_32 = 0;
					ev->turnSpeed = 0;
					ev->field_36 = 0;
				}
				else if (flags & 0x10000000)
				{
					ev->nodeIdx += 2;
					ev->flags &= ~0x10000000u;
				}
				else
				{
					ev->nodeIdx -= 2;
					ev->flags |= 0x10000000u;
				}
			}
		add_cell:
			if (addCellObject)
			{
				CELL_OBJECT *cop = &EventCellObjects[NumEventCellObjects];
				cop->pos = ev->position;
				cop->yang = (unsigned char)((ev->rotation.vy + 1024) >> 6);
				cop->type = ev->modelIdx;
				++NumEventCellObjects;
			}
		}
	next_event:
		ev = *next++;
	}
	while (ev);
}
