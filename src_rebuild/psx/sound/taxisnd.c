#include "driver.h"
/* Driver 1 PSX - taxi (scare-the-passenger) mission sounds.
   IDA folder: GAME/TAXISND.C, addresses 0x6B97C-0x6BD7C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* NOTE: invented name; 0xC6EA8, 11 blocks of { initial, bonus, limit, held frames } shorts.
   gPlayerCarDamaged, gPlayerHitPedestrian and gPlayerWrongWayFast follow it at 0xC6F00. */
unsigned char taxiScareFlags[88];

/* NOTE: reconstructed tables at 0x8C324 / 0x8C33C (eleven shorts each),
   read-only data of this folder: initial counter and trigger limit. */
static const short scareInitial[11] =
{
	100, 100, 100, 150, 200, 150, 75, 50, 100, 100, 50
};
static const short scareLimits[11] =
{
	0, 20, 20, 35, 0, 0, 0, 20, 0, 0, 20
};

/* NOTE: table at 0x8C354, terminated by the exclusive end address 0x8C380. */
static int (*scareConditions[11])(CAR_DATA *, unsigned char *) =
{
	Scare_HighSpeed, Scare_Spin, Scare_ReverseSpin, Scare_BigSpin, Scare_Damaged,
	Scare_InAir, Scare_Pedestrian, Scare_Felony, Scare_NearMiss,
	Scare_NearScenery, Scare_Skid
};

/* [0x6B97C] [D] */
// NOTE: invented name (D1 scare-the-passenger mission, no D2/PC reference):
// initialises the eleven scare condition counters (limits from 0x8C324/0x8C33C).
int InitTaxiSounds(short *scareCounters)
{
	int i;

	for (i = 0; i < 11; i++)
	{
		scareCounters[4 * i + 0] = scareInitial[i];
		scareCounters[4 * i + 1] = scareInitial[i];
		scareCounters[4 * i + 2] = scareLimits[i];
		scareCounters[4 * i + 3] = 0;
	}
	return 1;
}

/* [0x6B9D8] [D] [A] */
// NOTE: [A] the original clears scareFlags[88..90], which are gPlayerCarDamaged,
// gPlayerHitPedestrian and gPlayerWrongWayFast (0xC6F00..0xC6F02, right after taxiScareFlags);
// here those globals live in other files, so they are cleared by name.
// NOTE: invented name (D1 scare-the-passenger mission): mission type 4
// (FreakBar/scare_target); runs the condition table on car_data[0], a condition
// held long enough adds to the meter and plays passenger speech 100..106;
// clears the event flags +88..+90 and returns the new meter.
int HandleTaxiSounds(unsigned char *scareFlags, CAR_DATA *car, short scareMeter)
{
	int (**conditionFunc)(CAR_DATA *, unsigned char *);
	short *counter;	/* per condition: { initial, bonus, limit, held frames } */
	short bonus;

	counter = (short *)scareFlags;
	for (conditionFunc = scareConditions; conditionFunc < &scareConditions[11]; conditionFunc++, counter += 4)
	{
		/* the condition result is tested as a short */
		if ((short)(*conditionFunc)(car, scareFlags) != 0)
		{
			counter[3]++;
			if (counter[3] < counter[2])
				continue;	/* not held long enough yet */

			/* held: a big enough bonus scares the passenger, then halves */
			bonus = counter[1];
			if (bonus >= 11)
			{
				scareMeter += bonus;
				PlaySpeech(&gSpeechQueue, Random(scareMeter) % 7 + 100);
				counter[1] = bonus >> 1;
			}
		}
		counter[3] = 0;
	}
	gPlayerCarDamaged = 0;
	gPlayerHitPedestrian = 0;
	gPlayerWrongWayFast = 0;
	return scareMeter;
}

/* [0x6BB24] [D] */
// NOTE: invented name (D1 scare-the-passenger mission): speed >= 181.
int Scare_HighSpeed(CAR_DATA *car, unsigned char *scareFlags)
{
	return car->speed >= 181;
}

/* [0x6BB38] [D] */
// NOTE: invented name: abs(angularVelocity.y) > 0xFA000.
int Scare_Spin(CAR_DATA *car, unsigned char *scareFlags)
{
	int angularVelocity = car->st.v[11];

	if (angularVelocity < 0)
		angularVelocity = -angularVelocity;
	return angularVelocity > 0xFA000;
}

/* [0x6BB58] [D] */
// NOTE: invented name: wheel_speed < -409600 and abs(angularVelocity.y) > 0xC8000.
int Scare_ReverseSpin(CAR_DATA *car, unsigned char *scareFlags)
{
	int angularRate;

	if (car->wheel_speed >= -409600)
		return 0;
	angularRate = car->st.v[11];
	if (angularRate < 0)
		angularRate = -angularRate;
	return angularRate > 0xC8000;
}

/* [0x6BB9C] [D] */
// NOTE: invented name: abs(angularVelocity.y) > 0x12C000.
int Scare_BigSpin(CAR_DATA *car, unsigned char *scareFlags)
{
	int angularVelocity = car->st.v[11];

	if (angularVelocity < 0)
		angularVelocity = -angularVelocity;
	return angularVelocity > 0x12C000;
}

/* [0x6BBBC] [D] [A] */
// NOTE: invented name: the player car was damaged (set in ApplyDamage).
// NOTE: [A] reads gPlayerCarDamaged by name; the original reads it as scareFlags[88].
int Scare_Damaged(CAR_DATA *car, unsigned char *scareFlags)
{
	return (unsigned char)gPlayerCarDamaged;
}

/* [0x6BBC8] [D] */
// NOTE: invented name: location.vy > MapHeight + 204 (airborne).
int Scare_InAir(CAR_DATA *car, unsigned char *scareFlags)
{
	return MapHeight(&car->location) + 204 < car->location.vy;
}

/* [0x6BC00] [D] [A] */
// NOTE: invented name: the player hit a pedestrian (set in HandlePedestrians).
// NOTE: [A] reads gPlayerHitPedestrian by name; the original reads it as scareFlags[89].
int Scare_Pedestrian(CAR_DATA *car, unsigned char *scareFlags)
{
	return (unsigned char)gPlayerHitPedestrian;
}

/* [0x6BC0C] [D] [A] */
// NOTE: invented name: the player drove fast on the wrong side (set in CheckPlayerMiscFelonies).
// NOTE: [A] reads gPlayerWrongWayFast by name; the original reads it as scareFlags[90].
int Scare_Felony(CAR_DATA *car, unsigned char *scareFlags)
{
	return (unsigned char)gPlayerWrongWayFast;
}

/* [0x6BC18] [D] */
// NOTE: invented name: speed >= 91 and an active civilian car within Distance3D 500.
int Scare_NearMiss(CAR_DATA *car, unsigned char *scareFlags)
{
	int i;

	if (car->speed < 91)
		return 0;
	/* NOTE: IDA also emitted a bogus __CFADD__ overflow check on the array
	   end; it is a pointer-arithmetic artifact and was dropped. */
	for (i = 0; i < 23; i++)
	{
		if (civilian_ai_data[i].ctrlState != 0
			&& &car_data[i + 1] != car
			&& Distance3D(&car->location, &car_data[i + 1].location) < 500)
			return 1;
	}
	return 0;
}

/* [0x6BCD8] [D] */
// NOTE: invented name: speed >= 91 and CellEmpty(location) == 0.
int Scare_NearScenery(CAR_DATA *car, unsigned char *scareFlags)
{
	if (car->speed >= 91)
		return CellEmpty(&car->location) == 0;
	return 0;
}

/* [0x6BD18] [D] */
// NOTE: invented name: wheelspin, or abs(car_data[0].rear_vel) > 16000.
int Scare_Skid(CAR_DATA *car, unsigned char *scareFlags)
{
	int rear_vel;

	if (car->wheelspin != 0)
		return 1;
	rear_vel = car_data[0].rear_vel;
	if (rear_vel < 0)
		rear_vel = -rear_vel;
	return rear_vel >= 16001;
}
