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

/* [A] psx-pc: the PC passenger (game6.4g taxisnd.c, Driver_sym2 0x527750 - 0x527b8c): the
   complaints, each at most once per 250 frames (the PC's 500) and never twice in a row, add their woahh to the
   meter. HandleTaxiSounds runs it in place of the PSX conditions above. */

// complaints (taxi_sounds indices)
#define TAXI_BRAKE			0	// braked hard from speed
#define TAXI_HANDBRAKE		1
#define TAXI_SPIN180		2	// handbrake turn
#define TAXI_REVERSE		3
#define TAXI_SPIN360		4
#define TAXI_CAR_CRASH		5
#define TAXI_WHEELSPIN		6
#define TAXI_DAMAGE			7
#define TAXI_SPEED			8

#define NUM_TAXI_SOUNDS		9

// NOTE: [A] psx-pc: the PC's frames are 60 a second, these the PSX's 30: its 500 frames here are
// 250, its 70 / 40 / 5 frame counts of HandleTaxiSounds 35 / 20 / 2
#define TAXI_SOUND_FRAMES	250	// a complaint again after this many frames

typedef struct TAXI_SOUND
{
	int frame;		// taxi_frame it last played
	int woahh;		// added to the meter
} TAXI_SOUND;

// the PC's 0x5788d8 (its speech samples are not used, see HandleTaxiSounds)
static TAXI_SOUND taxi_sounds[NUM_TAXI_SOUNDS] =
{
	{ 0, 10 }, { 0, 10 }, { 0, 200 }, { 0, 200 }, { 0, 500 },
	{ 0, 50 }, { 0, 10 }, { 0, 10 }, { 0, 500 },
};

static int taxi_frame;		// the PC's game_frame: the frames since InitTaxiSounds
static int ReverseCount;
static int LastCarDam;
static int TurnCount180;
static int MaxAngVel;
static int TurnCount360;
static int last_id;			// the last complaint played
static int ReachedSpeed;
static int MaxWheelSpeed;
static int BrakeCount;
static int ReverseTest;
static int ReverseFlag;
static int BrakeTest;
static int Doing180;
static int Doing360;

/* [0x6B97C] [D] [A] */
// NOTE: invented name (D1 scare-the-passenger mission, no D2/PC reference):
// initialises the eleven scare condition counters (limits from 0x8C324/0x8C33C).
// NOTE: [A] psx-pc: also the state of the PC passenger (the PC's InitTaxiSounds, 0x527750);
// gCarCarCollision is left alone, the interview owns it here (the PC cleared it)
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

	taxi_frame = 0;
	BrakeCount = 0;
	Doing180 = 0;
	Doing360 = 0;
	LastCarDam = 0;
	MaxAngVel = 0;
	MaxWheelSpeed = 0;
	ReachedSpeed = 0;
	ReverseCount = 0;
	ReverseFlag = 0;
	ReverseTest = 0;
	TurnCount180 = 0;
	TurnCount360 = 0;
	BrakeTest = 0;
	last_id = -1;

	for (i = 0; i < NUM_TAXI_SOUNDS; i++)
		taxi_sounds[i].frame = 0;

	return 1;
}

// [A]
// NOTE: [A] psx-pc: the PC's ScareTaxi (0x527b07): a complaint once per TAXI_SOUND_FRAMES and never twice
// in a row adds its woahh to the meter and plays a passenger speech. The speech is the PSX's
// (100 + Random % 7, as its HandleTaxiSounds): which of the PSX samples says what is not known.
static short ScareTaxi(int sound, short scareMeter)
{
	if (last_id != sound && taxi_frame - taxi_sounds[sound].frame > TAXI_SOUND_FRAMES)
	{
		scareMeter += taxi_sounds[sound].woahh;
		PlaySpeech(&gSpeechQueue, Random((char)scareMeter) % 7 + 100);

		taxi_sounds[sound].frame = taxi_frame;
		last_id = sound;
	}

	return scareMeter;
}

/* [0x6B9D8] [D] [A] */
// NOTE: [A] the original clears scareFlags[88..90], which are gPlayerCarDamaged,
// gPlayerHitPedestrian and gPlayerWrongWayFast (0xC6F00..0xC6F02, right after taxiScareFlags);
// here those globals live in other files, so they are cleared by name.
// NOTE: invented name (D1 scare-the-passenger mission): mission type 4
// (FreakBar/scare_target); runs the condition table on car_data[0], a condition
// held long enough adds to the meter and plays passenger speech 100..106;
// clears the event flags +88..+90 and returns the new meter.
// NOTE: [A] psx-pc: the meter of the PC passenger (the PC's HandleTaxiSounds, 0x527818) in place of
// the PSX conditions: on the PSX six of them count every frame they hold (speed, damage, in the
// air, a pedestrian, a near miss, near a wall), 100 + 50 + 25 + 12 in 4 frames, each with a
// speech, so the meter filled at once. The PC's complaints come once per 250 frames each (the
// mission is harder). The car's pad is its last_pad (the PSX CAR_PAD bits); the PC's wheel_speed,
// angular velocity, speed and totalDamage limits are taken as they are (NOTE: guess: the same
// units, the PSX limits of the same kind match the PC's: spin 0xFA000 >> 12 = 250). As on the
// PC, the reverse complaint never plays (ReverseTest is never set) and the crash one only in the
// interview (gCarCarCollision). The PSX Scare_* conditions stay unused.
int HandleTaxiSounds(unsigned char *scareFlags, CAR_DATA *car, short scareMeter)
{
	int pad;
	int speed;
	int angVel;
	int damage;
	int scared;

	pad = car->last_pad;
	taxi_frame++;

	speed = car->wheel_speed >> 12;

	if (speed < 0)
	{
		ReverseFlag = 1;
		speed = -speed;
	}
	else
	{
		ReverseFlag = 0;
	}

	if (MaxWheelSpeed < speed)
		MaxWheelSpeed = speed;

	angVel = car->st.n.angularVelocity[1] >> 12;

	if (angVel < 0)
		angVel = -angVel;

	if (angVel > MaxAngVel)
		MaxAngVel = angVel;

	damage = car->totalDamage >> 3;

	// spinning for 35 frames (the PC's 70)
	if (angVel <= 300)
	{
		Doing360 = 0;
	}
	else if (Doing360)
	{
		if (TurnCount360)
			TurnCount360--;
		else
			scareMeter = ScareTaxi(TAXI_SPIN360, scareMeter);
	}
	else
	{
		Doing360 = 1;
		TurnCount360 = 35;
	}

	// a handbrake turn for 20 frames (the PC's 40)
	if (angVel <= 250)
	{
		Doing180 = 0;
	}
	else if (Doing180)
	{
		if (TurnCount180)
			TurnCount180--;
		else
			scareMeter = ScareTaxi(TAXI_SPIN180, scareMeter);
	}
	else if (pad & CAR_PAD_HANDBRAKE)
	{
		Doing180 = 1;
		TurnCount180 = 20;
	}

	scared = 0;

	if (gCarCarCollision)
	{
		gCarCarCollision = 0;
		LastCarDam = damage;
		scareMeter = ScareTaxi(TAXI_CAR_CRASH, scareMeter);
	}

	if (damage - LastCarDam > 30)
	{
		scared = 1;
		LastCarDam = damage;
	}

	if (scared)
		scareMeter = ScareTaxi(TAXI_DAMAGE, scareMeter);

	if (angVel > 200 && ReverseTest)
	{
		if (ReverseCount)
			ReverseCount--;
		else
			scareMeter = ScareTaxi(TAXI_REVERSE, scareMeter);
	}
	else
	{
		ReverseTest = 0;
		ReverseCount = 20;
	}

	// braking from speed, 20 frames on (the PC's 40)
	if (car->wheel_speed > 696320)
	{
		BrakeTest = 1;
		BrakeCount = 20;
	}
	else if (!(pad & CAR_PAD_BRAKE) || scared)
	{
		BrakeTest = 0;
	}

	if (BrakeTest)
	{
		if (BrakeCount)
			BrakeCount--;
		else
			scareMeter = ScareTaxi(TAXI_BRAKE, scareMeter);
	}

	// fast for more than 2 frames (the PC's 5)
	if (car->speed > 270)
		ReachedSpeed++;

	if (scared || car->speed < 270)
		ReachedSpeed = 0;

	if (ReachedSpeed > 2)
	{
		scareMeter = ScareTaxi(TAXI_SPEED, scareMeter);
		ReachedSpeed = 0;
	}

	if ((pad & CAR_PAD_WHEELSPIN) && speed > 50)
		scareMeter = ScareTaxi(TAXI_WHEELSPIN, scareMeter);

	if ((pad & CAR_PAD_HANDBRAKE) && speed > 50)
		scareMeter = ScareTaxi(TAXI_HANDBRAKE, scareMeter);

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
