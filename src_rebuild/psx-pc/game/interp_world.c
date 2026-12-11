#include "pc_types.h"
#include "driver.h"
// [A]
/*
 * interp_world.c - [A] psx-pc: the pedestrians, the events (trains, boats, the helicopter), the animated objects in the in-between frame (game/interp.h)
 *
 * Not an original file.
 *
 * What the step (main.c StepSim) moves and the drawing of RenderGame draws from:
 * - the pedestrians (HandlePedestrians; the actors of a mini cut scene are the last pedestrians):
 *   their position, direction, head and the frame of their walk (DrawCiv);
 * - the events of the level (StepEvents: the trains, trams, boats, cars, the blimp, the helicopter,
 *   the planes; DrawEvents): their position and rotation; DrawEvents tilts a tram to the road from
 *   its position itself (it writes the event, put back here);
 * - the knocked over objects (MoveSmashable_object; DrawSmashable_sprites): their position (the
 *   spin, by their damage count, is blended in DrawSmashable_sprites);
 * - the garage door (animate_garage_door; draw_garage_door): its height and turn.
 * The guitar turns by CameraCnt (draw_guitar blends it). The animated objects of the map (traffic
 * lights, lamps) do not move. Each kept state is a copy of the state before the step; the blend is
 * put into the live state (copied first) and the copy put back after the frame, bit for bit.
 */

#include "../dr_types.h"

#include "game/interp.h"

#define WORLD_MAX_EVENTS	16			/* the longest list of LevelEvents (Miami, 14) and more */
#define WORLD_EV_ACTIVE		0x1000000	/* event.c EV_ACTIVE */

/* moved more in a step: put somewhere else (a new pedestrian in the slot, an event starting its
   path again, a slot of a new knocked over object), drawn as it is */
#define PED_MAX_MOVE		1024
#define EVENT_MAX_MOVE		2048
#define SMASH_MAX_MOVE		2048

typedef struct INTERP_SMASH
{
	CELL_OBJECT *cop;
	int vx;
	int vy;
	int vz;
} INTERP_SMASH;

static int world_kept;		/* the state before the last step is kept (INTERP_KEEP) */
static int world_blended;	/* the blend is in the live state (INTERP_BLEND .. INTERP_RESTORE) */

static PEDESTRIAN kept_peds[MAX_PEDESTRIANS];
static PEDESTRIAN live_peds[MAX_PEDESTRIANS];

static PATH_EVENT **kept_event_list;
static int num_kept_events;
static PATH_EVENT kept_events[WORLD_MAX_EVENTS];
static PATH_EVENT live_events[WORLD_MAX_EVENTS];

static INTERP_SMASH kept_smash[MAX_DAMAGED_OBJECTS];
static INTERP_SMASH live_smash[MAX_DAMAGED_OBJECTS];

static GARAGE_DOOR kept_garage;
static GARAGE_DOOR live_garage;

// [A]
// An angle (4096 a turn) between a and b the short way, in the range of b (the step keeps some
// angles signed, the roll of the blimp, the pitch of the helicopter).
static short WorldAngle(int a, int b)
{
	int d;

	d = ((InterpAngle(a, b) - b + 2048) & 0xFFF) - 2048;

	return (short)(b + d);
}

// [A]
// Whether a position moved less than max on every axis in the step.
static int WorldNear(int ax, int ay, int az, int bx, int by, int bz, int max)
{
	return abs(bx - ax) <= max && abs(by - ay) <= max && abs(bz - az) <= max;
}

// [A]
// The frame of the walk between the pedestrian before (a) and after (b) the step. The walk steps
// frame1 by motion[1] half frames (StepPedestrianAnimation) and starts again at 0 past the last frame
// (2 * (motion[0] - 1)); an odd frame1 is drawn as the average of two frames (DrawCiv), the last and
// the first past the end. Anything else (a pause at the end of the loop, another motion, a pedestrian
// knocked over) keeps the frame of the last step.
static int PedFrame(const PEDESTRIAN *a, const PEDESTRIAN *b)
{
	const unsigned char *motion;
	int step;
	int last;
	int to;
	int frame;

	motion = b->motion;

	if (motion == NULL || a->motion != motion)
		return b->frame1;

	step = motion[1];
	last = 2 * (motion[0] - 1);

	if (b->frame1 == ((a->frame1 + step) & 0xFF))
		to = a->frame1 + step;
	else if (b->frame1 == 0 && a->frame1 + step >= last)
		to = a->frame1 + step;
	else
		return b->frame1;

	frame = InterpInt(a->frame1, to);

	if (frame > last + 1)
		return b->frame1;

	return frame;
}

// [A]
static void KeepWorld(void)
{
	PATH_EVENT **list;
	DAMAGED_OBJECT *dam;
	int i;

	memcpy(kept_peds, pedestrians, sizeof(kept_peds));

	list = LevelEvents[GameLevel];
	kept_event_list = list;

	for (i = 0; i < WORLD_MAX_EVENTS && list[i] != NULL; i++)
		kept_events[i] = *list[i];

	num_kept_events = i;

	for (i = 0, dam = damaged_object; i < MAX_DAMAGED_OBJECTS; i++, dam++)
	{
		kept_smash[i].cop = dam->cop;

		if (dam->cop != NULL)
		{
			kept_smash[i].vx = dam->vx;
			kept_smash[i].vy = dam->cop->pos.vy;
			kept_smash[i].vz = dam->cop->pos.vz;
		}
	}

	kept_garage = CurrentGarage;
}

// [A]
static void BlendPedestrians(void)
{
	PEDESTRIAN *a;
	PEDESTRIAN *p;
	int i;

	memcpy(live_peds, pedestrians, sizeof(live_peds));

	for (i = 0; i < MAX_PEDESTRIANS; i++)
	{
		a = &kept_peds[i];
		p = &pedestrians[i];

		if ((p->flags & PED_FLAG_ACTIVE) == 0 || (a->flags & PED_FLAG_ACTIVE) == 0 || a->type != p->type)
			continue;

		if (!WorldNear(a->position.vx, a->position.vy, a->position.vz, p->position.vx, p->position.vy, p->position.vz, PED_MAX_MOVE))
			continue;

		p->position.vx = InterpInt(a->position.vx, p->position.vx);
		p->position.vy = InterpInt(a->position.vy, p->position.vy);
		p->position.vz = InterpInt(a->position.vz, p->position.vz);

		p->dir.vx = WorldAngle(a->dir.vx, p->dir.vx);
		p->dir.vy = WorldAngle(a->dir.vy, p->dir.vy);
		p->dir.vz = WorldAngle(a->dir.vz, p->dir.vz);
		p->head_rot = WorldAngle(a->head_rot, p->head_rot);

		p->frame1 = (unsigned char)PedFrame(a, p);
	}
}

// [A]
static void BlendEvents(void)
{
	PATH_EVENT **list;
	PATH_EVENT *a;
	PATH_EVENT *ev;
	int i;

	list = LevelEvents[GameLevel];

	if (list != kept_event_list)
	{
		num_kept_events = 0;
		return;
	}

	for (i = 0; i < num_kept_events; i++)
	{
		a = &kept_events[i];
		ev = list[i];

		live_events[i] = *ev;

		if ((a->flags & WORLD_EV_ACTIVE) == 0 || (ev->flags & WORLD_EV_ACTIVE) == 0)
			continue;

		if (!WorldNear(a->position.vx, a->position.vy, a->position.vz, ev->position.vx, ev->position.vy, ev->position.vz, EVENT_MAX_MOVE))
			continue;

		ev->position.vx = InterpInt(a->position.vx, ev->position.vx);
		ev->position.vy = InterpInt(a->position.vy, ev->position.vy);
		ev->position.vz = InterpInt(a->position.vz, ev->position.vz);

		ev->rotation.vx = WorldAngle(a->rotation.vx, ev->rotation.vx);
		ev->rotation.vy = WorldAngle(a->rotation.vy, ev->rotation.vy);
		ev->rotation.vz = WorldAngle(a->rotation.vz, ev->rotation.vz);
	}
}

// [A]
// The live state is copied for all slots before any is blended: the copy put back last to first is the
// live state even if two slots hold the same object.
static void BlendSmashables(void)
{
	DAMAGED_OBJECT *dam;
	INTERP_SMASH *a;
	CELL_OBJECT *cop;
	int i;

	for (i = 0, dam = damaged_object; i < MAX_DAMAGED_OBJECTS; i++, dam++)
	{
		live_smash[i].cop = dam->cop;

		if (dam->cop != NULL)
		{
			live_smash[i].vx = dam->vx;
			live_smash[i].vy = dam->cop->pos.vy;
			live_smash[i].vz = dam->cop->pos.vz;
		}
	}

	for (i = 0, dam = damaged_object; i < MAX_DAMAGED_OBJECTS; i++, dam++)
	{
		a = &kept_smash[i];
		cop = dam->cop;

		if (cop == NULL || a->cop != cop)
			continue;

		if (!WorldNear(a->vx, a->vy, a->vz, live_smash[i].vx, live_smash[i].vy, live_smash[i].vz, SMASH_MAX_MOVE))
			continue;

		dam->vx = InterpInt(a->vx, live_smash[i].vx);
		cop->pos.vy = InterpInt(a->vy, live_smash[i].vy);
		cop->pos.vz = InterpInt(a->vz, live_smash[i].vz);
	}
}

// [A]
static void BlendGarage(void)
{
	live_garage = CurrentGarage;

	if (CurrentGarage.cop == NULL || kept_garage.cop != CurrentGarage.cop)
		return;

	CurrentGarage.pos.vy = InterpInt(kept_garage.pos.vy, CurrentGarage.pos.vy);
	CurrentGarage.rotation = (short)InterpInt(kept_garage.rotation, CurrentGarage.rotation);
}

// [A]
static void RestoreWorld(void)
{
	PATH_EVENT **list;
	DAMAGED_OBJECT *dam;
	int i;

	memcpy(pedestrians, live_peds, sizeof(live_peds));

	list = LevelEvents[GameLevel];

	for (i = 0; i < num_kept_events; i++)
		*list[i] = live_events[i];

	for (i = MAX_DAMAGED_OBJECTS - 1; i >= 0; i--)
	{
		dam = &damaged_object[i];
		dam->cop = live_smash[i].cop;

		if (dam->cop != NULL)
		{
			dam->vx = live_smash[i].vx;
			dam->cop->pos.vy = live_smash[i].vy;
			dam->cop->pos.vz = live_smash[i].vz;
		}
	}

	CurrentGarage = live_garage;
}

// [A]
// INTERP_KEEP, INTERP_BLEND, INTERP_RESTORE, INTERP_RESET (game/interp.h)
void InterpWorld(int op)
{
	switch (op)
	{
		case INTERP_KEEP:
			KeepWorld();
			world_kept = 1;
			break;
		case INTERP_BLEND:
			if (!world_kept)
				break;

			BlendPedestrians();
			BlendEvents();
			BlendSmashables();
			BlendGarage();
			world_blended = 1;
			break;
		case INTERP_RESTORE:
			if (!world_blended)
				break;

			RestoreWorld();
			world_blended = 0;
			break;
		case INTERP_RESET:
			world_kept = 0;
			world_blended = 0;
			num_kept_events = 0;
			kept_event_list = NULL;
			break;
	}
}
