#include "pc_types.h"
#include "driver.h"
// [A]
/*
 * interp_cars.c - [A] psx-pc: the cars (car_data, their matrices, wheels) in the in-between frame (game/interp.h)
 *
 * Not an original file.
 *
 * What the drawing of a car reads of car_data (cars.c DrawCar / DrawCarWheels, draw.c DrawAllTheCars,
 * shadow.c PlaceShadowForCar, cosmetic.c / debris.c the lights, mirror.c the same in the mirror):
 * - where (the matrix: SetDrawCarMatrix -> drawCarMat; where.t is the position the lights use),
 *   location (the position of the model, the frustum test, the shadow's ground test, the light fade);
 * - shadowPoints (the shadow quad / grid);
 * - rotation (the pitch of the light fade), direction (its heading);
 * - wheel_angle (the steered front wheels, the indicators), wheel[].susCompression (the wheel
 *   heights), wheel_speed (the blurred wheel model, the brake / reverse lights);
 * - FrontWheelRotation / BackWheelRotation (cars.c): turned by the drawing of the frame
 *   (DrawCarWheels with pauseflag 0), not by the step.
 * These are blended between the copy kept before the last step and the live state; all of car_data
 * is put back whole after the frame (the lights write light_trails, old_clock, life2 into it).
 * The flying hubcap (denting.c MoveHubcap) is moved by the drawing of the frame too: it is drawn
 * half a move ahead in the in-between frame.
 */

#include "../dr_types.h"

#include "game/interp.h"

#define INTERP_CAR_COUNT		((int)(sizeof(car_data) / sizeof(car_data[0])))
#define INTERP_WHEEL_COUNT		((int)(sizeof(FrontWheelRotation) / sizeof(FrontWheelRotation[0])))

#define INTERP_CAR_MAX_MOVE		3000	// a car moving more in a step jumped (a new car in the slot, a replay cut): not blended

#define WHEELSPIN_ROTATION		700		// cars.c DrawCarWheels: the back wheels turn this fast while spinning
#define HUBCAP_SPIN				220		// denting.c MoveHubcap: the turn of a flying hubcap in a frame

static CAR_DATA kept_car[sizeof(car_data) / sizeof(car_data[0])];			// before the last step (INTERP_KEEP)
static unsigned char kept_ctrl[sizeof(car_data) / sizeof(car_data[0])];		// civilian_ai_data ctrlState of the car (0: none)
static char kept_civ_model[sizeof(car_data) / sizeof(car_data[0])];			// civilian_ai_data model of the car
static int cars_kept;

static CAR_DATA live_car[sizeof(car_data) / sizeof(car_data[0])];			// the live state, put back by INTERP_RESTORE
static int live_front[sizeof(FrontWheelRotation) / sizeof(FrontWheelRotation[0])];
static int live_back[sizeof(BackWheelRotation) / sizeof(BackWheelRotation[0])];
static HUBCAP live_hubcap;
static char live_left_light;
static char live_right_light;
static int live_player_lights;
static int live_gcar_num;
static int cars_blended;

// [A]
// An angle of 4096 a turn blended the short way round, left in the range of a (not masked to 0..4095:
// direction and rotation are signed ratan2 values, handling.c).
static int BlendAngleRaw(int a, int b)
{
	int d;

	d = ((b - a + 2048) & 0xFFF) - 2048;

	return a + InterpInt(0, d);
}

// [A]
// Whether car id is the same car before and after the step: there before and now (the civilian slot in
// use), the same model, not moved farther than INTERP_CAR_MAX_MOVE.
static int SameCar(int id)
{
	CAR_DATA *a;
	CAR_DATA *b;
	CIV_STATE *civ;

	a = &kept_car[id];
	b = &car_data[id];

	if (id != 0)
	{
		if (id - 1 >= MAX_CIV_AI_DATA)
			return 0;

		civ = &civilian_ai_data[id - 1];

		if (kept_ctrl[id] == 0 || civ->ctrlState == 0 || kept_civ_model[id] != civ->model)
			return 0;
	}

	if (a->model != b->model || a->id != b->id)
		return 0;

	return abs(b->location.vx - a->location.vx) <= INTERP_CAR_MAX_MOVE
		&& abs(b->location.vy - a->location.vy) <= INTERP_CAR_MAX_MOVE
		&& abs(b->location.vz - a->location.vz) <= INTERP_CAR_MAX_MOVE;
}

// [A]
// The drawn state of car cp between a (before the step) and cp itself (after it).
static void BlendCar(const CAR_DATA *a, CAR_DATA *cp)
{
	IMATRIX where;
	int i;

	InterpIMatrix(&a->where, &cp->where, &where);
	cp->where = where;

	cp->location.vx = InterpInt(a->location.vx, cp->location.vx);
	cp->location.vy = InterpInt(a->location.vy, cp->location.vy);
	cp->location.vz = InterpInt(a->location.vz, cp->location.vz);

	// where.t is location (handling.c): the same blend for both
	cp->where.t[0] = cp->location.vx;
	cp->where.t[1] = cp->location.vy;
	cp->where.t[2] = cp->location.vz;

	for (i = 0; i < 4; i++)
	{
		cp->shadowPoints[i].vx = InterpInt(a->shadowPoints[i].vx, cp->shadowPoints[i].vx);
		cp->shadowPoints[i].vy = InterpInt(a->shadowPoints[i].vy, cp->shadowPoints[i].vy);
		cp->shadowPoints[i].vz = InterpInt(a->shadowPoints[i].vz, cp->shadowPoints[i].vz);

		cp->wheel[i].susCompression = (char)InterpInt(a->wheel[i].susCompression, cp->wheel[i].susCompression);
	}

	cp->rotation.vx = (short)BlendAngleRaw(a->rotation.vx, cp->rotation.vx);
	cp->rotation.vy = (short)BlendAngleRaw(a->rotation.vy, cp->rotation.vy);
	cp->rotation.vz = (short)BlendAngleRaw(a->rotation.vz, cp->rotation.vz);
	cp->direction = BlendAngleRaw(a->direction, cp->direction);

	cp->wheel_angle = InterpInt(a->wheel_angle, cp->wheel_angle);
	cp->wheel_speed = InterpInt(a->wheel_speed, cp->wheel_speed);
}

// [A]
// The wheels of car id half the turn of the next frame on: the increments of cars.c DrawCarWheels from the
// live state (the next frame turns them by these).
static void BlendWheels(int id)
{
	CAR_DATA *cp;
	int front;
	int back;

	cp = &car_data[id];

	back = front = cp->wheel_speed / 256;

	if (cp->wheelspin != 0)
		back = -WHEELSPIN_ROTATION;

	if (cp->wheel[0].locked != 0)
		front = 0;

	if (cp->wheel[3].locked != 0)
		back = 0;

	FrontWheelRotation[id] = (FrontWheelRotation[id] + InterpInt(0, front)) & 0xfff;
	BackWheelRotation[id] = (BackWheelRotation[id] + InterpInt(0, back)) & 0xfff;
}

// [A]
// The flying hubcap half the move of the next frame on (denting.c MoveHubcap moves it in the drawing of
// the frame, before it is drawn).
static void BlendHubcap(void)
{
	if (gHubcap.Duration < 1)
		return;

	gHubcap.Position.vx += InterpInt(0, gHubcap.Direction.vx);
	gHubcap.Position.vy += InterpInt(0, gHubcap.Direction.vy);
	gHubcap.Position.vz += InterpInt(0, gHubcap.Direction.vz);

	_RotMatrixX(&gHubcap.LocalOrientation, (short)InterpInt(0, -HUBCAP_SPIN));
}

// [A]
// INTERP_KEEP, INTERP_BLEND, INTERP_RESTORE, INTERP_RESET (game/interp.h)
void InterpCars(int op)
{
	int id;

	switch (op)
	{
		case INTERP_KEEP:
			memcpy(kept_car, car_data, sizeof(kept_car));

			for (id = 0; id < INTERP_CAR_COUNT; id++)
			{
				if (id != 0 && id - 1 < MAX_CIV_AI_DATA)
				{
					kept_ctrl[id] = civilian_ai_data[id - 1].ctrlState;
					kept_civ_model[id] = civilian_ai_data[id - 1].model;
				}
				else
				{
					kept_ctrl[id] = 0;
					kept_civ_model[id] = 0;
				}
			}

			cars_kept = 1;
			break;

		case INTERP_BLEND:
			// what the drawing writes and the step reads: kept whole, put back by INTERP_RESTORE
			memcpy(live_car, car_data, sizeof(live_car));
			memcpy(live_front, FrontWheelRotation, sizeof(live_front));
			memcpy(live_back, BackWheelRotation, sizeof(live_back));
			live_hubcap = gHubcap;
			live_left_light = LeftLight;
			live_right_light = RightLight;
			live_player_lights = gPlayerCarLights;
			live_gcar_num = gcar_num;
			cars_blended = 1;

			// the wheels from the live state, before it is blended
			for (id = 0; id < INTERP_WHEEL_COUNT; id++)
				BlendWheels(id);

			BlendHubcap();

			if (!cars_kept)
				break;

			for (id = 0; id < INTERP_CAR_COUNT; id++)
			{
				if (SameCar(id))
					BlendCar(&kept_car[id], &car_data[id]);
			}
			break;

		case INTERP_RESTORE:
			if (!cars_blended)
				break;

			memcpy(car_data, live_car, sizeof(live_car));
			memcpy(FrontWheelRotation, live_front, sizeof(live_front));
			memcpy(BackWheelRotation, live_back, sizeof(live_back));
			gHubcap = live_hubcap;
			LeftLight = live_left_light;
			RightLight = live_right_light;
			gPlayerCarLights = live_player_lights;
			gcar_num = live_gcar_num;
			cars_blended = 0;
			break;

		case INTERP_RESET:
			cars_kept = 0;
			break;
	}
}
