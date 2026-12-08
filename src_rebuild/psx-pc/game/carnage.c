// [A]
/*
 * carnage.c - [A] psx-pc: the Carnage driving game of the PC version
 *
 * Not an original PSX file: the PSX game has no Carnage. The scoring is the PC's (game6.4g
 * carnage.c, bcollide.c DamageCar3D) on the PSX models; the missions are the PC scripts
 * mission111 / 113 / 115 / 117.dms as PSX mission scripts (MISSION.BLK has none).
 *
 * One minute to do as much damage as possible: smashed street objects score by their kind, cars
 * by the damage done to them. As on the PC the game is played with its Freight Train cheat
 * (handling.c): the other cars neither push nor damage the player's car. When the time is up, or
 * the car is wrecked on the buildings, the game ends as the other driving games do.
 */

#include "driver.h"
#include "game/carnage.h"

#define CARNAGE_NONE			255		// model_kind: not worth anything
#define CARNAGE_MAX_SCORE		999999
#define CARNAGE_DAMAGE_MAX		0xFFF	// the PC's CAR_DATA.damage of a region
#define CARNAGE_MIN_STRIKE		0x1000	// DamageCar3D: no damage below this strike velocity
#define CARNAGE_REGION_NOSE		260		// the front and back regions, as bcollide.c DAMAGE_REGION_NOSE

#define CARNAGE_SECONDS			60

// four characters of a text in a mission script
#define SCRIPT_TEXT(a, b, c, d)	((a) | ((b) << 8) | ((c) << 16) | ((d) << 24))

typedef struct CARNAGE_MODEL
{
	const char *name;
	unsigned char kind;
} CARNAGE_MODEL;

typedef struct CARNAGE_UNNAMED
{
	unsigned char level;
	unsigned char kind;
	short model;
} CARNAGE_UNNAMED;

typedef struct CARNAGE_START
{
	int level;
	int x;
	int z;
	int rotation;
} CARNAGE_START;

int carnage_score;
int carnage_flags;
HISCORE_TABLE gCarnageScores[NUM_CARNAGE_MISSIONS];

// the score of each kind, the PC's (11 and 15 have no models)
static const int values[18] =
{
	100, 150, 200, 50, 250, 300, 200, 250, 150, 500, 400, 0, 300, 700, 1000, 200, 95, 175
};

// the smashable models of the four PSX levels in the kinds of the PC's BuildCarnageTable. The shop
// windows GL1 .. GL34 (Miami) are kind 16, see GetCarnageKind
// NOTE: guess: NEWS is the PC's PAPERBOX and CRATE one of its boxes
static const CARNAGE_MODEL carnage_models[] =
{
	{ "CONE_TASTIC", 0 }, { "CONE1_TASTIC", 0 }, { "CONE2_TASTIC", 0 },
	{ "BIN_TASTIC", 2 },
	{ "BOX_TASTIC", 3 }, { "BOX1_TASTIC", 3 }, { "CRATE_TASTIC", 3 }, { "NEWS_TASTIC", 3 },
	{ "BARRIER_TASTIC", 4 }, { "FENCE_TASTIC", 4 },
	{ "PHONE_TASTIC", 5 }, { "PHONE1_TASTIC", 5 },
	{ "SIGN00_TASTIC", 6 }, { "SIGN01_TASTIC", 6 }, { "SIGN02_TASTIC", 6 }, { "SIGN03_TASTIC", 6 },
	{ "SIGN04_TASTIC", 6 }, { "SIGN05_TASTIC", 6 }, { "SIGN06_TASTIC", 6 },
	{ "TABLE_TASTIC", 7 },
	{ "CHAIR_TASTIC", 8 },
	{ "PARKING_TASTIC", 9 },
	{ "BARREL_TASTIC", 12 }, { "BARREL2_TASTIC", 12 },
	{ "UMBRELLA_TASTIC", 17 }, { "UMBRELLA1_TASTIC", 17 },
};

// the smashable models without a name in the levels, by number. Found by their shape: the umbrella,
// cone and parking meter are the same models as named ones
// NOTE: guess: the kinds of the others, by their size (the sign is a 300 x 700 plate)
static const CARNAGE_UNNAMED carnage_unnamed[] =
{
	{ 1, 17, 105 },									// San Francisco: UMBRELLA1_TASTIC
	{ 1, 6, 401 }, { 1, 6, 402 },					// a sign
	{ 1, 3, 403 }, { 1, 3, 404 }, { 1, 3, 417 }, { 1, 3, 447 },	// newspaper boxes
	{ 3, 12, 302 },									// Los Angeles: a small drum
	{ 3, 3, 534 },									// a box
	{ 3, 0, 535 },									// CONE2_TASTIC of San Francisco
	{ 3, 9, 539 },									// PARKING_TASTIC of Miami
	{ 5, 3, 574 },									// New York: a newspaper box
};

// the level and the start of mission111 / 113 / 115 / 117.dms on the PSX maps. San Francisco and New
// York have the PC's coordinates, Miami is moved by 9000, -9000 (its junctions and mission points)
// Los Angeles is put together anew from parts of the PC's, with no one offset: the part of the start is
// moved by -180000 along z (the junctions around it, checked in the game)
static const CARNAGE_START carnage_starts[NUM_CARNAGE_MISSIONS] =
{
	{ 0, 8745, 409712, 2091 },			// Miami, the car park in Bal Harbour
	{ 1, 360176, 45390, 3080 },			// San Francisco, the Marina
	{ 3, 36336, -94352, 4077 },			// Los Angeles
	{ 5, -142886, -301532, 1034 },		// New York
};

// the kind of every model of the level
static unsigned char model_kind[sizeof(modelpointers) / sizeof(modelpointers[0])];

// the damage of the regions of the cars by the PC's formula, for the score only
static int carnage_damage[MAX_CARS][NUM_DAMAGE_ZONES];

// [A]
static int GetCarnageKind(const char *name)
{
	int i;

	for (i = 0; i < (int)(sizeof(carnage_models) / sizeof(carnage_models[0])); i++)
	{
		if (strcmp(name, carnage_models[i].name) == 0)
			return carnage_models[i].kind;
	}

	if (name[0] == 'G' && name[1] == 'L' && name[2] >= '1' && name[2] <= '9')
		return 16;

	return CARNAGE_NONE;
}

// [A]
// The PC InitCarnage. GameInit calls it for every game, after the level is loaded; the names of the
// models are read only then (a restart keeps the kinds).
void InitCarnage(void)
{
	char *name;
	int i;

	carnage_flags = 0;

	if (GameType != GT_CARNAGE)
		return;

	carnage_flags |= 1;
	carnage_score = 0;
	memset(carnage_damage, 0, sizeof(carnage_damage));

	if (NewLevel == 0)
		return;

	memset(model_kind, CARNAGE_NONE, sizeof(model_kind));
	name = modelname_buffer;

	for (i = 0; i < num_models_in_pack && i < (int)sizeof(model_kind); i++)
	{
		model_kind[i] = (unsigned char)GetCarnageKind(name);
		name += strlen(name) + 1;
	}

	for (i = 0; i < (int)(sizeof(carnage_unnamed) / sizeof(carnage_unnamed[0])); i++)
	{
		if (carnage_unnamed[i].level == GameLevel)
			model_kind[carnage_unnamed[i].model] = carnage_unnamed[i].kind;
	}
}

// [A]
static void AddCarnageScore(int score)
{
	carnage_score += score;

	if (carnage_score > CARNAGE_MAX_SCORE)
		carnage_score = CARNAGE_MAX_SCORE;
}

// [A]
// Scores a smashed object by its model (damage_object).
void ReportCarnage(int type)
{
	if ((carnage_flags & 1) == 0 || type < 0 || type >= (int)sizeof(model_kind))
		return;

	if (model_kind[type] != CARNAGE_NONE)
		AddCarnageScore(values[model_kind[type]]);
}

// [A]
// Scores the damage of a car hit by another one: 100 for every 120 of the PC damage.
// NOTE: [A] the damage is worked out by the formula of the PC DamageCar3D in carnage_damage. The PSX
// one is a fixed 896 at least for any touch, which would fill a region (and its whole score) in
// one light push. Call it before the PSX damage: a car without any is a new one in its slot.
void ReportCarnageCarHit(CAR_DATA *cp, LONGVECTOR *delta, int strikeVel)
{
	static const signed char symmetric[NUM_DAMAGE_ZONES] = { 1, 0, -1, 4, 3, -1 };

	int *damage;
	int nose, door;
	int region;
	int before;
	int other;
	int i;

	if ((carnage_flags & 1) == 0 || cp->id <= 0 || cp->id >= MAX_CARS || cp->fourWheelDrive == 1)
		return;

	damage = carnage_damage[cp->id];

	for (i = 0; i < NUM_DAMAGE_ZONES && cp->damage[i] == 0; i++)
		;

	if (i == NUM_DAMAGE_ZONES)
		memset(damage, 0, sizeof(carnage_damage[0]));

	if (strikeVel < CARNAGE_MIN_STRIKE)
		return;

	nose = ((*delta)[0] * cp->where.m[0][2] + (*delta)[1] * cp->where.m[1][2] + (*delta)[2] * cp->where.m[2][2] + 2048) >> 12;
	door = ((*delta)[0] * cp->where.m[0][0] + (*delta)[1] * cp->where.m[1][0] + (*delta)[2] * cp->where.m[2][0] + 2048) >> 12;

	if (door <= 0)
	{
		if (nose > CARNAGE_REGION_NOSE)
			region = 0;
		else
			region = (nose > -CARNAGE_REGION_NOSE) ? 5 : 4;
	}
	else
	{
		if (nose > CARNAGE_REGION_NOSE)
			region = 1;
		else
			region = (nose > -CARNAGE_REGION_NOSE) ? 2 : 3;
	}

	strikeVel >>= 8;

	if (strikeVel > 0x400)
		strikeVel = 0x400;

	strikeVel = ((strikeVel * 1024 + strikeVel * strikeVel) >> 10) + 16;

	before = damage[region];
	damage[region] = CARNAGE_DAMAGE_MAX
		- (((CARNAGE_DAMAGE_MAX - strikeVel) * (CARNAGE_DAMAGE_MAX - before) + 2048) >> 12);

	// the region on the other side of the car gets at least half
	other = symmetric[region];

	if (other != -1 && damage[other] < damage[region] / 2)
		damage[other] = damage[region] / 2;

	AddCarnageScore(100 * ((damage[region] - before) / 120));
}

// [A]
// The level of a carnage mission.
int GetCarnageLevel(int missionnum)
{
	return carnage_starts[missionnum - CARNAGE_MISSION].level;
}

// [A]
// Writes the script of a carnage mission (LoadMission); returns its size in bytes.
// NOTE: [A] the PC script without its 3-2-1-Go, the event script and the target off the map, which
// only keeps the mission running: here the objective of Survival does. The car is the default one
// of the city. The message of the time up is the one of the PSX Trail Blazer.
int BuildCarnageMission(int missionnum, int *script)
{
	const CARNAGE_START *start;

	start = &carnage_starts[missionnum - CARNAGE_MISSION];

	{
		const int commands[] =
		{
			DMS_COM_STOPPLAYER,
			DMS_COM_SET, 45, 1,			// mission.multiple_commands
			DMS_COM_LOADMAP, start->level,
			DMS_COM_SETMAXIMUMCOPS, 0,
			DMS_COM_COPS_OFF,
			DMS_COM_ENABLEPLAYERDAMAGE,
			DMS_COM_SET, DMSV_MAX_PLAYER_DAMAGE, 22000,
			DMS_COM_SET, 66, 0,			// no felony bar
			DMS_COM_SET, 52, 0,			// showMissionTarget
			DMS_COM_SET, DMSV_TIME_UP_MESSAGE, 16,
				SCRIPT_TEXT('O', 'u', 't', ' '), SCRIPT_TEXT('o', 'f', ' ', 't'), SCRIPT_TEXT('i', 'm', 'e', '!'), 0,
			DMS_COM_SETPLAYERPOSITION, start->x, start->z,
			DMS_COM_SETPLAYERYROTATION, start->rotation,
			DMS_COM_COUNTDOWN, CARNAGE_SECONDS * MISSION_TIME_SECOND,
			DMS_COM_STOPTIMER,
			DMS_COM_INFORMPLAYER, 60, 12,
				SCRIPT_TEXT('C', 'a', 'r', 'n'), SCRIPT_TEXT('a', 'g', 'e', '!'), 0,
			DMS_COM_WAIT, 2,
			DMS_COM_RELEASEPLAYER,
			DMS_COM_CONTINUETIMER,
			DMS_COM_SET, 3, MISSION_OBJ_TIMED_OUT,	// mission.objective, as Survival: never completed
			DMS_COM_WAITFOROBJECTIVECOMPLETE,
			DMS_COM_MISSIONEND,
		};

		memcpy(script, commands, sizeof(commands));

		return sizeof(commands);
	}
}
