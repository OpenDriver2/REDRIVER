#include "driver.h"
/* Driver 1 PSX - the felony rating: offences noted while the cops see the player, the rating
   growing during a pursuit and falling otherwise, and the cops' heading speeches.
   IDA folder: GAME\FELONY.C (functions at 0x13B80, 0x1A9BC, 0x4C9EC, 0x650E4, 0x651F0). */

#include <stdio.h>

#include "../dr_types.h"

#define WRONG_WAY_FAST_SPEED		120		/* gPlayerWrongWayFast: wrong way above this speed */
#define LIGHTS_BROKEN_DAMAGE		1000	/* both headlights (damage[0], damage[1]) broken above this */
#define RECKLESS_REAR_VEL			16000	/* abs(rear_vel) above this counts as reckless (D2: 11100) */
#define SPEEDING_SPEED				180		/* speeding above this speed (PC: 200) */
#define HEADING_SPEECH_INTERVAL		240		/* frames since the last speech before a new heading call */
#define HEADING_SPEECH_MIN_SPEED	20
#define CHASE_HIT_DELAY				15		/* mission.ChaseHitDelay after hitting the chased car */
#define CTRL_STATE_FELONY_IGNORED	4		/* NOTE: guess - CIV_STATE.ctrlState of a cop car that is not charged for being hit */

/* Data owned by this file: the IDB types and initial values, in address order. */
unsigned int slu[4] = { 1, 3, 2, 4 };	/* 0x8BBC8 */
int FelonyRating;	/* 0x97708 */
int FelonyDecreaseTimer;	/* 0x97730 */
int FelonyIncreaseTimer;	/* 0x97734 */
int FelonyDecreaseTime;	/* 0x97750 */
int FelonyIncreaseTime;	/* 0x97754 */
FELONY_DATA felonyData;	/* 0x988C8 */
char gPlayerWrongWayFast;	/* 0xC6F02 */

// [0x13B80] [D]
// Car id0 hit car id1 (handling.c), howHard the impact. In a chase replay a hit between the
// player and the chased car only sets mission.ChaseHitDelay. Between two other cars both
// are wrecked if either is wrecked or a cop; a hit by the player wrecks car id0 and notes the
// collision felony, scaled by howHard (or at full scale above the hard hit thresholds).
// NOTE: the records are CivState(id): for id 0 (the player as id0) the original writes the
// wrecked / turning bytes into felonyData.reoccurrenceDelay[3] and [5] (see CivRecord).
void CarHitByPlayer(int id0, int id1, int howHard)
{
	CIV_STATE *civ0;
	CIV_STATE *civ1;

	civ0 = CivState(id0);
	civ1 = CivState(id1);

	if (ReplayMode == 3 && ((id0 == 0 && id1 == MISSION_CAR_ID) || (id1 == 0 && id0 == MISSION_CAR_ID)))
	{
		mission.ChaseHitDelay = CHASE_HIT_DELAY;
		return;
	}

	if (id0 != 0 && id1 != 0)
	{
		if (civ0->wrecked == 1 || civ1->wrecked == 1 || civ0->IsCopCar || civ1->IsCopCar)
		{
			if (civ0->parked)
				SetLastHitCar(id0);

			if (civ1->parked)
				SetLastHitCar(id1);

			civ0->wrecked = 1;
			civ0->turning = 0;
			civ1->wrecked = 1;
			civ1->turning = 0;
		}

		if (civ0->ctrlState == 1)
		{
			civ0->wrecked = 1;
			civ0->turning = 0;
		}

		if (civ1->ctrlState == 1)
		{
			civ1->wrecked = 1;
			civ1->turning = 0;
		}

		return;
	}

	if (civ0->parked)
		SetLastHitCar(id0);

	civ0->wrecked = 1;
	civ0->turning = 0;

	if (civ0->IsCopCar)
	{
		if (civ0->ctrlState == CTRL_STATE_FELONY_IGNORED)
			return;

		if (howHard >= FELONY_HARD_HIT_COP)
			NoteFelony(&felonyData, FELONY_TYPE_HIT_COP, FELONY_SCALE);
		else
			NoteFelony(&felonyData, FELONY_TYPE_HIT_COP, (short)(howHard << 8));
	}
	else
	{
		if (howHard >= FELONY_HARD_HIT_CIV)
			NoteFelony(&felonyData, FELONY_TYPE_HIT_CAR, FELONY_SCALE);
		else
			NoteFelony(&felonyData, FELONY_TYPE_HIT_CAR, (short)(howHard << 7));
	}
}

// [0x1A9BC] [D]
// The player's driving offences each frame: running a red light on entering a road, driving
// the wrong way, without lights at night, recklessly, and speeding.
// NOTE: the sprintf calls write a debug buffer that is never read; kept from the original.
void CheckPlayerMiscFelonies(void)
{
	unsigned char travelDirection;
	unsigned short cell;
	int roadDirection;
	char debugBuffer[80];

	travelDirection = GetCarDirectionOfTravel(car_data[0].direction);
	cell = ROADS_GetRoadOrJunction(car_data[0].location.vx, car_data[0].location.vz);

	if (cell == 0xFFFF)
	{
		PlayerLastRoad = -1;
	}
	else if (cell != (unsigned short)ROAD_NONE)
	{
		if (cell >= ROAD_JUNCTION)
		{
			sprintf(debugBuffer, "Driving on junction %d.\n", cell & ROAD_JUNCTION_MASK);
		}
		else
		{
			sprintf(debugBuffer, "Driving on road %d.\n", cell);

			if (cell != PlayerLastRoad)
			{
				if (CheckRedLights(cell))
					NoteFelony(&felonyData, FELONY_TYPE_RED_LIGHT, FELONY_SCALE);

				PlayerLastRoad = cell;
			}
		}
	}

	// wrong way
	roadDirection = ROADS_GetDirectionOfTravel(car_data[0].location.vx, car_data[0].location.vz);

	if (roadDirection == -1 || (roadDirection & ROAD_NOT_ROAD) || roadDirection != ((travelDirection + 2) & 3))
	{
		felonyData.occurrenceDelay[FELONY_TYPE_WRONG_WAY].current = 0;
	}
	else
	{
		felonyData.occurrenceDelay[FELONY_TYPE_WRONG_WAY].current++;

		if (car_data[0].speed > WRONG_WAY_FAST_SPEED)
			gPlayerWrongWayFast = 1;
	}

	NoteFelony(&felonyData, FELONY_TYPE_WRONG_WAY, FELONY_SCALE);

	// if lights are off (broken)
	if (gNight && car_data[0].damage[0] > LIGHTS_BROKEN_DAMAGE && car_data[0].damage[1] > LIGHTS_BROKEN_DAMAGE)
		NoteFelony(&felonyData, FELONY_TYPE_NO_LIGHTS, FELONY_SCALE);

	// reckless driving: wheelspin or the rear wheels sliding
	if (car_data[0].wheelspin || ABS(car_data[0].rear_vel) > RECKLESS_REAR_VEL)
		felonyData.occurrenceDelay[FELONY_TYPE_RECKLESS].current++;
	else
		felonyData.occurrenceDelay[FELONY_TYPE_RECKLESS].current = 0;

	NoteFelony(&felonyData, FELONY_TYPE_RECKLESS, FELONY_SCALE);

	// speeding
	if (car_data[0].speed > SPEEDING_SPEED)
		NoteFelony(&felonyData, FELONY_TYPE_SPEEDING, FELONY_SCALE);
}

// [0x4C9EC] [D]
// Pushes count speeches in front of the speech queue (queueCount: SPEECH_QUEUE.count), each
// one ahead of the previous; a full queue drops them.
// NOTE: the result is the last value the original left in $v0 (no caller uses it).
int PlaySpeechSeq(int *queueCount, int *speechIds, int count)
{
	SPEECH_QUEUE *queue;
	int result;
	int i;
	int j;

	queue = (SPEECH_QUEUE *)queueCount;
	result = 0;

	for (i = 0; i < count; i++)
	{
		if (queue->count >= SPEECH_QUEUE_SIZE)
		{
			result = 0;
			continue;
		}

		result = ++queue->count;

		for (j = queue->count - 2; j >= 0; j--)
		{
			result = queue->slot[j];
			queue->slot[j + 1] = result;
		}

		queue->slot[0] = speechIds[i];
	}

	return result;
}

// [0x650E4] [D]
// Raises FelonyRating for an offence of type, scaled by scale / 4096: only while the cops see
// the player, once the offence lasted its occurrence delay and not within its reoccurrence
// delay; the placid value below the pursuit rating, the angry one (scaled) in a pursuit.
void NoteFelony(FELONY_DATA *pFelonyData, unsigned char type, short scale)
{
	int value;

	if (gUseCopModel == 0)
		return;

	if (pFelonyData->occurrenceDelay[type].current < pFelonyData->occurrenceDelay[type].maximum)
		return;

	if (CopsCanSeePlayer == 0 || pFelonyData->reoccurrenceDelay[type].current != 0)
		return;

	pFelonyData->reoccurrenceDelay[type].current = pFelonyData->reoccurrenceDelay[type].maximum;

	if (FelonyRating < FELONY_PURSUIT_MIN_VALUE)
		value = pFelonyData->value[type].placid;
	else
		value = (pFelonyData->value[type].angry * pFelonyData->pursuitFelonyScale) >> 12;

	FelonyRating += (value * scale) >> 12;

	if (FelonyRating > FELONY_MAX_VALUE)
		FelonyRating = FELONY_MAX_VALUE;

	if (type == FELONY_TYPE_HIT_CAR)
		PlaySpeech(&gSpeechQueue, FELONY_SPEECH_HIT_CAR);

	if (type == FELONY_TYPE_RED_LIGHT)
		PlaySpeech(&gSpeechQueue, FELONY_SPEECH_RED_LIGHT);
}

// [0x651F0] [D]
// Once a frame: below the pursuit rating FelonyRating falls by one every FelonyDecreaseTime
// frames; in a pursuit while the cops see the player it rises every FelonyIncreaseTime frames,
// the cops call out the player's heading and roadblocks are requested. Counts down all
// reoccurrence delays.
void AdjustFelony(FELONY_DATA *pFelonyData)
{
	FELONY_DELAY *delay;
	unsigned char direction;
	int heading;
	int speechIds[2];

	if (FelonyRating != 0 && FelonyRating < FELONY_PURSUIT_MIN_VALUE)
	{
		if (FelonyDecreaseTimer == FelonyDecreaseTime)
		{
			FelonyRating--;
			FelonyDecreaseTimer = 0;
		}
		else
		{
			FelonyDecreaseTimer++;
		}
	}
	else if (CopsCanSeePlayer && FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
	{
		if (TimeSinceLastSpeech > HEADING_SPEECH_INTERVAL && car_data[0].speed > HEADING_SPEECH_MIN_SPEED)
		{
			direction = GetCarDirectionOfTravel(car_data[0].direction);

			if (car_data[0].wheel_speed < 0)
				direction = (direction + 2) & 3;

			/* NOTE: guess - the compass of the city map (Miami +1, San Francisco +2 quarter turns) */
			heading = direction;

			if (GameLevel == 0)
				heading = direction + 1;
			else if (GameLevel == 1)
				heading = direction + 2;

			if (heading != LastHeading)
			{
				speechIds[0] = FELONY_SPEECH_HEADING;
				speechIds[1] = slu[heading & 3];
				PlaySpeechSeq(&gSpeechQueue.count, speechIds, 2);
			}

			LastHeading = heading;
		}

		if (FelonyIncreaseTimer == FelonyIncreaseTime)
		{
			if (++FelonyRating > FELONY_MAX_VALUE)
				FelonyRating = FELONY_MAX_VALUE;

			FelonyIncreaseTimer = 0;
		}
		else
		{
			FelonyIncreaseTimer++;
		}

		if (FelonyRating >= gCopData.roadblockTrigger)
		{
			direction = GetCarDirectionOfTravel(car_data[0].direction);

			if (car_data[0].wheel_speed < 0)
				direction = (direction + 2) & 3;

			RequestRoadBlock(&Roadblock, direction);
		}
	}

	for (delay = pFelonyData->reoccurrenceDelay; delay < (FELONY_DELAY *)pFelonyData->value; delay++)
	{
		if (delay->current != 0)
			delay->current--;
	}
}
