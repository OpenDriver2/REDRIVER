#include "driver.h"
/* Driver 1 PSX - felony rating, collision reporting and speech sequencing.
   IDA folder: GAME\FELONY.C, addresses 0x13B80-0x65444.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdio.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   CAR_DATA / FELONY_DATA / MISSION_PSX / ROADBLOCK to a shared PSX header. */




#define LOBYTE(x)	((unsigned char)((x) & 0xFF))
#define HIBYTE(x)	((unsigned char)(((unsigned short)(x)) >> 8))

/* Other-file symbols (addresses from the IDB). */


// [0x13B80] [D]
// The per-car records are taken with CivRecord (see ai.h): the IDB types them as
// &felonyData.reoccurrenceDelay[20 * id + 3], which is civilian_ai_data[id - 1] for
// id >= 1 - the record bytes are the CIV_STATE fields id/ctrlState/wrecked/driving,
// trafficLightPhaseId/IsCopCar/ping_slot/parked/turning, ...
void CarHitByPlayer(int id0, int id1, int howHard)
{
	FELONY_DELAY *v5;
	FELONY_DELAY *v6;
	int current_high;
	unsigned char type;
	short scale;

	v5 = CivRecord(id0);
	v6 = CivRecord(id1);
	if (ReplayMode == 3 && ((id0 == 0 && id1 == MISSION_CAR_ID) || (id1 == 0 && id0 == MISSION_CAR_ID)))
	{
		mission.ChaseHitDelay = 15;
		return;
	}
	if (id1 != 0 && id0 != 0)
	{
		if (LOBYTE(v5->maximum) == 1
			|| LOBYTE(v6->maximum) == 1
			|| HIBYTE(v5[1].current) != 0
			|| HIBYTE(v6[1].current) != 0)
		{
			if (HIBYTE(v5[1].maximum) != 0)
				SetLastHitCar(id0);
			if (HIBYTE(v6[1].maximum) != 0)
				SetLastHitCar(id1);
			v5->maximum = (short)((v5->maximum & 0xFF00) | 1);
			v5[2].current = (short)(v5[2].current & 0xFF00);
			v6->maximum = (short)((v6->maximum & 0xFF00) | 1);
			v6[2].current = (short)(v6[2].current & 0xFF00);
		}
		if (HIBYTE(v5->current) == 1)
		{
			v5->maximum = (short)((v5->maximum & 0xFF00) | 1);
			v5[2].current = (short)(v5[2].current & 0xFF00);
		}
		if (HIBYTE(v6->current) == 1)
		{
			v6->maximum = (short)((v6->maximum & 0xFF00) | 1);
			v6[2].current = (short)(v6[2].current & 0xFF00);
		}
		return;
	}
	if (HIBYTE(v5[1].maximum) != 0)
		SetLastHitCar(id0);
	current_high = HIBYTE(v5[1].current);
	v5->maximum = (short)((v5->maximum & 0xFF00) | 1);
	v5[2].current = (short)(v5[2].current & 0xFF00);
	if (current_high != 0)
	{
		if (HIBYTE(v5->current) == 4)
			return;
		if (howHard >= FELONY_HARD_HIT_COP)
		{
			NoteFelony(&felonyData, 5, FELONY_SCALE);
			return;
		}
		type = 5;
		// NOTE: SHIWORD(howHard << 24) == (short)(howHard << 8).
		scale = (short)(howHard << 8);
	}
	else
	{
		if (howHard >= FELONY_HARD_HIT_CIV)
		{
			NoteFelony(&felonyData, 4, FELONY_SCALE);
			return;
		}
		type = 4;
		// NOTE: SHIWORD(howHard << 23) == (short)(howHard << 7).
		scale = (short)(howHard << 7);
	}
	NoteFelony(&felonyData, type, scale);
}

// [0x1A9BC] [D]
// NOTE: the sprintf calls write a dead debug buffer (never read); kept because
// they are part of the original behaviour.
void CheckPlayerMiscFelonies(void)
{
	unsigned short roadOrJunction;
	unsigned char travelDirection;
	short roadValue;
	int roadIndex;
	int roadDirection;
	int absRearVelocity;
	char debugBuffer[80];

	travelDirection = GetCarDirectionOfTravel(car_data[0].direction);
	roadOrJunction = (unsigned short)ROADS_GetRoadOrJunction(car_data[0].location.vx, car_data[0].location.vz);
	roadValue = (short)roadOrJunction;
	roadIndex = roadOrJunction;
	if (roadOrJunction == 0xFFFF)
	{
		PlayerLastRoad = -1;
	}
	else if (roadOrJunction != 0x8000)
	{
		if (roadOrJunction >= 0x4000)
		{
			sprintf(debugBuffer, "Driving on junction %d.\n", roadOrJunction & 0x3FFF);
		}
		else
		{
			sprintf(debugBuffer, "Driving on road %d.\n", roadOrJunction);
			if (roadIndex != PlayerLastRoad)
			{
				if (CheckRedLights(roadIndex))
					NoteFelony(&felonyData, 3, FELONY_SCALE);
				PlayerLastRoad = roadValue;
			}
		}
	}
	roadDirection = ROADS_GetDirectionOfTravel(car_data[0].location.vx, car_data[0].location.vz);

	// wrong way
	if (roadDirection == -1 || (roadDirection & 0xC000) != 0 || roadDirection != ((travelDirection + 2) & 3))
	{
		felonyData.occurrenceDelay[8].current = 0;
	}
	else
	{
		++felonyData.occurrenceDelay[8].current;
		if (car_data[0].speed >= 121)
			gPlayerWrongWayFast = 1;
	}
	NoteFelony(&felonyData, 8, FELONY_SCALE);
	if (gNight && car_data[0].damage[0] >= 1001 && car_data[0].damage[1] >= 1001)
		NoteFelony(&felonyData, 9, FELONY_SCALE);
	if (car_data[0].wheelspin)
		goto LABEL_24;
	absRearVelocity = car_data[0].rear_vel;
	if (car_data[0].rear_vel < 0)
		absRearVelocity = -car_data[0].rear_vel;
	if (absRearVelocity >= 16001)
	{
	LABEL_24:
		++felonyData.occurrenceDelay[10].current;
	}
	else
	{
		felonyData.occurrenceDelay[10].current = 0;
	}
	NoteFelony(&felonyData, 10, 4096);

	// speeding
	if (car_data[0].speed >= 181)
		NoteFelony(&felonyData, 2, FELONY_SCALE);
}

// [0x4C9EC] [D]
int PlaySpeechSeq(int *queueCount, int *speechIds, int count)
{
	int i;
	int j;
	int oldCount;
	int speechId;
	int result;

	result = 0;
	for (i = 0; i < count; i++)
	{
		speechId = speechIds[i];
		oldCount = *queueCount;
		if (oldCount >= 7)
		{
			result = 0;
			continue;
		}
		*queueCount = oldCount + 1;
		for (j = oldCount - 1; j >= 0; j--)
			queueCount[j + 2] = queueCount[j + 1];
		queueCount[1] = speechId;
		result = oldCount + 1;
	}
	return result;
}

// [0x650E4] [D]
// NOTE: pFelonyData is advanced by 4 bytes per felony type; each FELONY_DATA
// byte offset then addresses that type's occurrence/reoccurrence/value fields.
void NoteFelony(FELONY_DATA *pFelonyData, unsigned char type, short scale)
{
	FELONY_DATA *felonyEntry;
	int placid;
	int offenseType;

	if (gUseCopModel)
	{
		felonyEntry = (FELONY_DATA *)((unsigned char *)pFelonyData + 4 * type);
		if (felonyEntry->occurrenceDelay[0].current >= felonyEntry->occurrenceDelay[0].maximum
			&& CopsCanSeePlayer
			&& felonyEntry->reoccurrenceDelay[0].current == 0)
		{
			felonyEntry->reoccurrenceDelay[0].current = felonyEntry->reoccurrenceDelay[0].maximum;
			if (FelonyRating < FELONY_PURSUIT_MIN_VALUE)
				placid = felonyEntry->value[0].placid;
			else
				placid = (felonyEntry->value[0].angry * pFelonyData->pursuitFelonyScale) >> 12;
			FelonyRating += (placid * scale) >> 12;
			offenseType = type;
			if (FelonyRating > FELONY_MAX_VALUE)
				FelonyRating = FELONY_MAX_VALUE;
			if (type == 4)
				PlaySpeech(&gSpeechQueue, 7);
			if (offenseType == 3)
				PlaySpeech(&gSpeechQueue, 10);
		}
	}
}

// [0x651F0] [D]
void AdjustFelony(FELONY_DATA *pFelonyData)
{
	FELONY_DELAY *delay;
	FELONY_VALUE *valueEnd;
	unsigned char travelDirection;
	int heading;
	unsigned char roadblockDirection;
	int speechIds[2];

	delay = pFelonyData->reoccurrenceDelay;
	if (FelonyRating != 0 && FelonyRating < FELONY_PURSUIT_MIN_VALUE)
	{
		if (FelonyDecreaseTimer == FelonyDecreaseTime)
		{
			--FelonyRating;
			FelonyDecreaseTimer = 0;
		}
		else
		{
			++FelonyDecreaseTimer;
		}
	}
	else
	{
		if (CopsCanSeePlayer && FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
		{
			if (TimeSinceLastSpeech >= 241 && car_data[0].speed >= 21)
			{
				travelDirection = GetCarDirectionOfTravel(car_data[0].direction);
				if (car_data[0].wheel_speed < 0)
					travelDirection = (travelDirection + 2) & 3;
				heading = travelDirection;
				if (GameLevel != 0)
				{
					if (GameLevel == 1)
						heading = travelDirection + 2;
				}
				else
				{
					heading = travelDirection + 1;
				}
				if (heading != LastHeading)
				{
					speechIds[0] = 0;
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
				++FelonyIncreaseTimer;
			}
			if (FelonyRating >= gCopData.roadblockTrigger)
			{
				roadblockDirection = GetCarDirectionOfTravel(car_data[0].direction);
				if (car_data[0].wheel_speed < 0)
					roadblockDirection = (roadblockDirection + 2) & 3;
				RequestRoadBlock(&Roadblock, roadblockDirection);
			}
		}
	}
	valueEnd = pFelonyData->value;
	while ((void *)delay < (void *)valueEnd)
	{
		if (delay->current != 0)
			--delay->current;
		++delay;
	}
}
