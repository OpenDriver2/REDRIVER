#include "driver.h"
/* Driver 1 PSX - in-game sound tasks.
   IDA folder: GAME/GAMESND.C, addresses 0x4C29C-0x4D3FC.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "eax/xmplay.h"		// [A] psx-pc: the XM player of the PC side (eax/xmplay.c)
#include "eax/pcsound.h"	// [A] psx-pc: SOUND_ENVIRONMENT_*
#include "eax/psxmusic.h"	// [A] psx-pc: PSXMusic_Lock, the XM player runs on the stream thread
#include "xmcompat.h"

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct GEAR_DESC GEAR_DESC;

struct GEAR_DESC
{
  int lowidl_ws;
  int low_ws;
  int hi_ws;
  int ratio_ac;
  int ratio_id;
};
DR_SIZE(GEAR_DESC, 20);
/* ---- end of IDB types ---- */


/* NOTE: VOICES.BLK load buffer at 0x80100000; outside this folder. */

/* [A] psx-pc: GetCameraEnvironment */
#define COVER_HEIGHT			2000	/* how far below its roof an indoor model covers */
#define COVER_MAX_RADIUS		3000

/* ControlCarRevs */
#define FREE_REVS				20000	/* the revs of an engine running free (wheelspin, rear wheels up) */
#define FREE_REVS_MIN			8000	/* the revs it starts from */
#define REVSVOL_IDLE_SPEED		31		/* the speed below which a car without thrust idles */
#define REVSVOL_IDLE_RISE		200		/* revsvol per frame while idling */
#define REVSVOL_MAX				10000

/* Data in address order. All are global in the IDB. */
int copmusic;						/* 0x96C70 */
int current_music_id;				/* 0x97298 */
char *address;						/* 0x974BC */
int TimeSinceLastSpeech;			/* 0x974C0 */
unsigned char *music_pt;			/* 0x974C4 */
int dword_974C8;					/* 0x974C8 */
int dword_974CC;					/* 0x974CC */
int sndCopCar;						/* 0xBC9AC */

/* NOTE: constant tables at 0x8A988 (11 dwords), 0x8A96C (key/lump pairs,
   0xFF terminator), 0x8AA04 (cop track positions) and 0x8A9B4 (four GEAR_DESC),
   all read-only data of this folder. */
static int blockLimit[11];
static const unsigned char LevelSFXLumps[28] =
{
	1, 1, 3, 3, 11, 2, 17, 1, 18, 4, 20, 7, 21, 1, 37, 7,
	43, 5, 44, 6, 54, 2, 62, 7, 174, 0, 0xFF, 0xFF
};
/* 0x8AA04: one word per track; SoundTasks reads the low half (lhu) */
static const int coptrackpos[8] =
{
	11, 12, 11, 11, 8, 11, 15, 12
};
static const GEAR_DESC geard[4] =
{
	{ 0, 0, 245, 96, 90 },
	{ 130, 200, 390, 60, 57 },
	{ 130, 350, 540, 40, 38 },
	{ 130, 490, 9999, 32, 30 }
};

/* Data owned by this file: the IDB types and initial values, in address order. */
int revsvolDrop = 4000;	/* 0x96C60 */
int revsvolIdleMin = 2000;	/* 0x96C64 */
int maxrevdrop = 1440;	/* 0x96C68 */
int maxrevrise = 1600;	/* 0x96C6C */
int gMissionSfxPitch;	/* 0x97798 */
int gMissionSfxOn;	/* 0x9779C */
SPEECH_QUEUE gSpeechQueue;	/* 0xBC9BC */

/* [0x4C29C] [D] */
// NOTE: sound: D2 LoadLevelSFX equivalent; the three LoadBankFromLump calls
// are inlined (VOICES.BLK lump 0 -> bank 0, lump 1 -> bank 3, per-level lump -> bank 4).
void LoadLevelSFX(int missionNum)
{
	int size;
	int lump = -1;
	int i;
	int *offsets;

	if (blockLimit[1] == 0)
		LoadfileSeg("SOUND\\VOICES.BLK", (char *)blockLimit, 0, 44);
	size = blockLimit[1] - blockLimit[0];
	LoadfileSeg("SOUND\\VOICES.BLK", &_primTab2[0x100000 - 0xF6600], blockLimit[0], size);
	LoadSoundBank(&_primTab2[0x100000 - 0xF6600], size, 0);

	if (blockLimit[1] == 0)
		LoadfileSeg("SOUND\\VOICES.BLK", (char *)blockLimit, 0, 44);
	size = blockLimit[2] - blockLimit[1];
	LoadfileSeg("SOUND\\VOICES.BLK", &_primTab2[0x100000 - 0xF6600], blockLimit[1], size);
	LoadSoundBank(&_primTab2[0x100000 - 0xF6600], size, 3);

	// (missionNum limit, lump) pairs; the lump of the first pair whose limit reaches missionNum
	i = 0;
	lump = LevelSFXLumps[1];
	while (lump != 255 && LevelSFXLumps[i * 2] < missionNum)
	{
		i++;
		lump = LevelSFXLumps[i * 2 + 1];
	}
	if (lump != 255)
	{
		if (blockLimit[1] == 0)
			LoadfileSeg("SOUND\\VOICES.BLK", (char *)blockLimit, 0, 44);
		offsets = &blockLimit[lump + 2];
		size = offsets[1] - offsets[0];
		LoadfileSeg("SOUND\\VOICES.BLK", &_primTab2[0x100000 - 0xF6600], offsets[0], size);
		LoadSoundBank(&_primTab2[0x100000 - 0xF6600], size, 4);
	}
}

/* [0x4C438] [D] */
void StartGameSounds(void)
{
	int x = car_data[0].location.vx;
	int y = car_data[0].location.vy;
	int z = car_data[0].location.vz;

	sndCopCar = -1;
	samples[0][1].loop = 1;
	dword_974C8 = 0;
	TimeSinceLastSpeech = 0;
	Start3DSoundVolPitch(1, 0, 2, x, y, z, -10000, 4096);
	Start3DSoundVolPitch(0, 0, 1, x, y, z, -10000, 4096);
	Start3DSoundVolPitch(3, 0, 3, x, y, z, -10000, 4096);
	Start3DSoundVolPitch(5, 0, 4, x, y, z, -10000, 4096);
	Start3DSoundVolPitch(6, 0, 4, x, y, z, -10000, 4096);
	Start3DSoundVolPitch(7, 0, 1, x, y, z, -10000, 4096);
	Start3DSoundVolPitch(8, 0, 1, x, y, z, -10000, 4096);
	if (gPlayerCopCar != 0)
		Start3DSoundVolPitch(4, 0, 4,
			car_data[0].location.vx, car_data[0].location.vy, car_data[0].location.vz, -10000, 4096);
}

/* [0x4C610] [D] */
int GetEngineRevs(CAR_DATA *car)
{
	int gear = (unsigned char)car->gear;
	int wheel_speed = car->wheel_speed;
	int thrust = car->thrust;
	int v4 = -wheel_speed;
	int v5;
	const GEAR_DESC *desc;
	int v7;
	int ratio;

	if (wheel_speed > 0)
	{
		v5 = wheel_speed >> 11;
		if (gear >= 4)
			gear = 3;
		desc = &geard[gear];
		while (1)
		{
			v7 = gear;
			if (thrust <= 0)
			{
				if (v5 < desc->lowidl_ws)
				{
					--desc;
					--gear;
				}
			}
			else if (v5 < desc->low_ws)
			{
				--desc;
				--gear;
			}
			if (desc->hi_ws < v5)
			{
				++desc;
				++gear;
			}
			if (v7 == gear)
			{
				car->gear = (char)gear;
				break;
			}
		}
	}
	else
	{
		v5 = v4 >> 11;
		if (v4 < 0)
			v5 = (v4 + 2047) >> 11;
		gear = 0;
		car->gear = 0;
	}
	if (thrust != 0)
		ratio = geard[gear].ratio_ac;
	else
		ratio = geard[gear].ratio_id;
	return ratio * v5;
}

// [0x4C72C] [D]
// NOTE: the engine follows the wheels (GetEngineRevs) unless it runs free: with wheelspin, or with
// both rear wheels off the ground (always in training and missions 127, 170..179, and for the chase
// car 23 off the dirt track). Running free it revs at FREE_REVS in gear 0, from FREE_REVS_MIN up.
// A drop of more than maxrevdrop is a gear change: changingGear is set (ProcessCarPad cuts the
// thrust next frame) and the revs fall by maxrevdrop; they rise by at most maxrevrise.
void ControlCarRevs(CAR_DATA *cp)
{
	int thrust = cp->thrust;
	int revs = (unsigned short)cp->revs;
	int engineRevs;
	unsigned short newRevs;
	int minVol;
	short vol;

	cp->changingGear = 0;
	if (cp->wheelspin == 0
		&& ((((unsigned char)cp->id != MISSION_CAR_ID || GameType == GT_DIRTTRACK)
				&& mission.id != 127 && (unsigned)(mission.id - 170) >= 10 && gDoTraining == 0)
			|| gDoTraining != 0
			|| cp->wheel[1].susCompression != 0
			|| cp->wheel[3].susCompression != 0))
	{
		engineRevs = (unsigned short)GetEngineRevs(cp);
	}
	else
	{
		/* the original takes this path with wheelspin too (gear 0, revs from FREE_REVS_MIN) */
		engineRevs = FREE_REVS;
		cp->gear = 0;
		if (revs < FREE_REVS_MIN)
			revs = FREE_REVS_MIN;
	}
	newRevs = (unsigned short)engineRevs;
	if (maxrevdrop < revs - engineRevs)
	{
		thrust = 0;
		newRevs = (unsigned short)(revs - (unsigned short)maxrevdrop);
		cp->changingGear = 1;
	}
	if (maxrevrise < newRevs - revs)
		newRevs = (unsigned short)(revs + (unsigned short)maxrevrise);
	cp->revs = (short)newRevs;
	/* the engine volume: down while it drives (to revsvolIdleMin rolling without thrust), up
	   when it idles */
	if (thrust != 0 || cp->speed >= REVSVOL_IDLE_SPEED)
	{
		minVol = 0;
		if (thrust == 0)
			minVol = revsvolIdleMin;
		vol = (short)(cp->revsvol - revsvolDrop);
		cp->revsvol = vol;
		if (vol < minVol)
			cp->revsvol = (short)minVol;
	}
	else
	{
		vol = (short)(cp->revsvol + REVSVOL_IDLE_RISE);
		cp->revsvol = vol;
		if (vol > REVSVOL_MAX)
			cp->revsvol = REVSVOL_MAX;
	}
}

/* [0x4C934] [D] */
// NOTE: the 32-bit read at CHANNEL_DATA+0x40 covers loop/locked/time; the
// mask drops locked, so this is loop == 0 && time == 0.
int IsSpeechQueueEmpty(SPEECH_QUEUE *pSpeechQueue)
{
	if (channels[9].loop == 0 && channels[9].time == 0)
		return pSpeechQueue->count == 0;
	return 0;
}

/* [0x4C96C] [D] */
int PlaySpeech(SPEECH_QUEUE *pSpeechQueue, int sound)
{
	int count = pSpeechQueue->count;
	int i;

	if (count >= 7)
		return 0;
	pSpeechQueue->count = count + 1;
	for (i = count - 1; i >= 0; i--)
		pSpeechQueue->slot[i + 1] = pSpeechQueue->slot[i];
	pSpeechQueue->slot[0] = sound;
	return 1;
}

/* [0x4C9CC] [D] */
int InitSpeechQueue(SPEECH_QUEUE *speechQueue)
{
	return ClearMem(speechQueue, 32);
}

/* [0x4CA5C] [D] */
// NOTE: sound: D1 DoDopplerSFX - sorts cars 1..24 by camera distance
// (|dx|+|dz|), assigns siren/horn channels 5/6 and engine channels 7/8.
void DoDopplerSFX(void)
{
	unsigned short lists[96];
	unsigned short *carSlot = lists + 8;	/* NOTE: IDA stored the car numbers at +0x10 bytes */
	int *distSlot = (int *)(lists + 44);	/* NOTE: distances at +0x58 bytes, indexed by car */
	int cars = 0;
	int car;
	int i;
	int j;
	int k;
	int engines = 2;
	int sirens = 2;
	int carIndex;
	unsigned int dying;
	int channel;
	CHANNEL_DATA *ch;
	IVECTOR *srcposition;

	for (car = 0; car < 25; car++)
	{
		if (car != 0 && civilian_ai_data[car - 1].ctrlState != 0 && civilian_ai_data[car - 1].ctrlState != 1)
		{
			int dx = car_data[car].location.vx - camera_position.vx;
			int dz;
			int dist;

			if (dx < 0)
				dx = camera_position.vx - car_data[car].location.vx;
			dz = car_data[car].location.vz - camera_position.vz;
			if (dz < 0)
				dist = dx + camera_position.vz - car_data[car].location.vz;
			else
				dist = dx + dz;
			carSlot[cars++] = (unsigned short)car;
			distSlot[car] = dist;
		}
	}
	/* selection sort, ascending by distance */
	for (i = 0; i < cars; i++)
	{
		for (j = i + 1; j < cars; j++)
		{
			if (distSlot[carSlot[j]] < distSlot[carSlot[i]])
			{
				unsigned short tmp = carSlot[i];

				carSlot[i] = carSlot[j];
				carSlot[j] = tmp;
			}
		}
	}
	for (i = 0; i < cars; i++)
	{
		CAR_DATA *cp2;
		CIV_STATE *civ;

		carIndex = carSlot[i];
		if (carIndex >= 25)
			continue;
		cp2 = &car_data[carIndex];
		if (cp2->fourWheelDrive == 1 && sirens != 0)
		{
			civ = &civilian_ai_data[carIndex - 1];
			if (civ->model == 1 && (unsigned char)civ->field_0d < 80)
			{
				dying = (unsigned char)civ->field_0d;
				--sirens;
				channels[sirens + 5].time = 50;
				SetChannelPosition3(sirens + 5, &cp2->location, &cp2->velocity.vx,
					-2000 - 30 * dying, 4 * carIndex - (48 * dying - 4096));
			}
		}
		if (cp2->fourWheelDrive == 1 || cp2->phys == 1)
		{
			if (engines != 0)
			{
				--engines;
				channels[engines + 7].time = 50;
				SetChannelPosition3(engines + 7, &cp2->location, &cp2->velocity.vx,
					-2000, (cp2->revs >> 2) - ((cp2->revsvol >> 7) - 1000));
			}
		}
	}
	for (i = 0; i < cars; i++)
	{
		CAR_DATA *cp3;

		carIndex = carSlot[i];
		if (carIndex >= 25)
			continue;
		cp3 = &car_data[carIndex];
		if (cp3->fourWheelDrive != 1 && cp3->phys != 1 && engines != 0)
		{
			--engines;
			channels[engines + 7].time = 50;
			SetChannelPosition3(engines + 7, &cp3->location, &cp3->velocity.vx, -6000, 2096);
		}
	}
	if (gMissionSfxOn != 0 && sirens != 0)
	{
		--sirens;
		channels[sirens + 5].time = 50;
		SetChannelPosition3(sirens + 5, mission.sfx_position, &dummy.vx, -2000, gMissionSfxPitch);
	}
	for (i = sirens - 1; i >= 0; i--)
		SetChannelVolume(i + 5, -10000);
	for (i = engines - 1; i >= 0; i--)
		SetChannelVolume(i + 7, -10000);
	ch = channels;
	for (channel = 0; channel < 16; channel++, ch++)
	{
		if (ch->loop == 0 && ch->time != 0)
		{
			srcposition = ch->srcposition;
			if (srcposition != 0)
				SetChannelPosition3(channel, srcposition, ch->srcvelocity, ch->srcvolume, ch->srcpitch);
		}
	}
}

// [A]
// The environment in an indoor model, SOUND_ENVIRONMENT_NONE if the camera is not below its top and
// inside the box of its vertices.
// NOTE: guess: a tunnel is made of long sections (1500 x 3000, the entrance 4500 x 1500), the ceilings
// of the garages of square tiles; so it is in all the cities.
static int GetModelEnvironment(CELL_OBJECT *cop, MODEL *model)
{
	IMATRIX *mat;
	SVECTOR *vert;
	int dx, dy, dz;
	int x, z;
	int minx, maxx, minz, maxz, top;
	int i;

	dx = camera_position.vx - cop->pos.vx;
	dy = camera_position.vy - cop->pos.vy;
	dz = camera_position.vz - cop->pos.vz;

	if (ABS(dx) > model->bounding_sphere || ABS(dz) > model->bounding_sphere || model->num_vertices == 0)
		return SOUND_ENVIRONMENT_NONE;

	// as CameraCollisionCheck
	mat = &matrixtable[cop->yang & 0x3F];
	x = (dx * mat->m[0][0] + dz * mat->m[2][0]) / 4096;
	z = (dx * mat->m[0][2] + dz * mat->m[2][2]) / 4096;

	vert = (SVECTOR *)model->vertices;
	minx = maxx = vert->vx;
	minz = maxz = vert->vz;
	top = vert->vy;

	for (i = 1, vert++; i < model->num_vertices; i++, vert++)
	{
		minx = MIN(minx, vert->vx);
		maxx = MAX(maxx, vert->vx);
		minz = MIN(minz, vert->vz);
		maxz = MAX(maxz, vert->vz);
		top = MIN(top, vert->vy);
	}

	// y points down; a wall (no width) is never above
	if (x <= minx || x >= maxx || z <= minz || z >= maxz || dy < top || dy > top + COVER_HEIGHT)
		return SOUND_ENVIRONMENT_NONE;

	if (maxx - minx >= 2 * (maxz - minz) || maxz - minz >= 2 * (maxx - minx))
		return SOUND_ENVIRONMENT_TUNNEL;

	return SOUND_ENVIRONMENT_GARAGE;
}

// [A]
// The environment of the camera: a tunnel or a garage when it is under a roof (the PC
// CheckForUnderCover looks for the cover boxes of the indoor models; the PSX models have none): an
// indoor model is above it, or the road is one, the test DoWeather makes for the rain (the road of the
// San Francisco tunnels and of some garages is an ordinary one). The models larger than
// COVER_MAX_RADIUS are the hills and houses around an entrance.
// NOTE: guess: with only the road it stays what it was, else a road of the traffic is a tunnel (below
// a bridge).
// In the open it is SOUND_ENVIRONMENT_OUTSIDE: the reverb rings out after the exit.
static int GetCameraEnvironment(void)
{
	static int last_environment = SOUND_ENVIRONMENT_NONE;
	ROUTE_DATA route;
	CELL_OBJECT *cop;
	MODEL *model;
	int cellx, cellz;
	int x, z;
	int regx, regz;
	int barrel;
	int cell;
	int environment;

	if (GameLevel == 2)
		return SOUND_ENVIRONMENT_GARAGE;

	cellx = (camera_position.vx + units_across_halved) / cell_size;
	cellz = (camera_position.vz + units_down_halved) / cell_size;

	for (x = MAX(cellx - 1, 0); x <= cellx + 1 && x < cells_across; x++)
	{
		for (z = MAX(cellz - 1, 0); z <= cellz + 1 && z < cells_down; z++)
		{
			regx = x / region_size;
			regz = z / region_size;
			barrel = (regx & 1) + 2 * (regz & 1);

			if (RoadMapRegions[barrel] != regx + regz * (cells_across / region_size))
				continue;

			cell = cell_ptrs[barrel * region_size * region_size + x % region_size + (z % region_size) * region_size];

			for (; cell != 0xFFFF; cell = cells[cell].next)
			{
				cop = (CELL_OBJECT *)cell_objects + cells[cell].num;
				model = modelpointers[cop->type];

				if (model == NULL || (model->flags2 & MODEL_FLAG_INDOORS) == 0 || model->bounding_sphere > COVER_MAX_RADIUS)
					continue;

				environment = GetModelEnvironment(cop, model);

				if (environment != SOUND_ENVIRONMENT_NONE)
				{
					last_environment = environment;
					return environment;
				}
			}
		}
	}

	if (ROADS_GetRouteData(camera_position.vx, camera_position.vz, &route))
	{
		model = modelpointers[route.type];

		if (model != NULL && (model->flags2 & MODEL_FLAG_INDOORS))
		{
			if (last_environment == SOUND_ENVIRONMENT_NONE)
			{
				if (ROADS_GetRoadOrJunction(camera_position.vx, camera_position.vz) < 0)
					last_environment = SOUND_ENVIRONMENT_GARAGE;
				else
					last_environment = SOUND_ENVIRONMENT_TUNNEL;
			}

			return last_environment;
		}
	}

	last_environment = SOUND_ENVIRONMENT_NONE;
	return SOUND_ENVIRONMENT_OUTSIDE;
}

/* [0x4CF50] [D] [A] */
// NOTE: sound: D2 SoundTasks; cop music once FelonyRating >= 659, listener
// velocity from the player car, engine/idle/siren channels and speech channel 9.
// NOTE: [A] psx-pc: XM_SetSongPos with the lock and only with a song set up (xmplay.c would index
// its tables with -1)
// NOTE: [A] psx-pc: the reverb under a roof, as the PC SoundTasks, but another one in a garage than in
// a tunnel; the PSX has it in GameLevel 2 only (GameInit).
void SoundTasks(void)
{
	unsigned short pos;
	CAR_DATA *cp;
	int count;
	int sample;

	SetReverbEnvironment(GetCameraEnvironment());

	if (copmusic == 0 && FelonyRating >= 659)
	{
		pos = (unsigned short)coptrackpos[current_music_id];
		copmusic = 1;
		PSXMusic_Lock();
		if (Song_ID != -1)
			XM_SetSongPos(Song_ID, pos);
		PSXMusic_Unlock();
	}
	if (cameraview != 2 && cameraview != 0)
	{
		lis_vel.vx = 0;
		lis_vel.vy = 0;
		lis_vel.vz = 0;
	}
	else
	{
		cp = &car_data[0];
		lis_vel.vx = cp->velocity.vx;
		lis_vel.vy = cp->velocity.vy;
		lis_vel.vz = cp->velocity.vz;
	}
	cp = &car_data[PlayerCar];
	SetChannelPosition3(1, &cp->location, &cp->velocity.vx, cp->revsvol - 12000, 4096);
	SetChannelPosition3(0, &cp->location, &cp->velocity.vx,
		-cp->revsvol - 2000, (cp->revs >> 2) - ((cp->revsvol >> 7) - 1000));
	if (gPlayerCopCar != 0)
		SetChannelPosition3(4, &cp->location, &cp->velocity.vx,
			gPlayerSirenOn != 0 ? 1000 : -10000, 4096);
	DoDopplerSFX();
	count = gSpeechQueue.count;
	if (count <= 0)
	{
		++TimeSinceLastSpeech;
	}
	else
	{
		if (channels[9].loop == 0 && channels[9].time == 0)
		{
			--gSpeechQueue.count;
			sample = gSpeechQueue.slot[count - 1];
			if (sample < 100)
			{
				if (gUseCopModel != 0 && GameLevel != 2)
					StartSound(9, 3, sample, -4000, 4096);
			}
			else
			{
				StartSound(9, 4, sample - 100, 0, 4096);
			}
			channels[9].time = channels[9].time * 5 / 6;
		}
		TimeSinceLastSpeech = 0;
	}
}

/* [0x4D208] [D] [A] */
// NOTE: gamesnd: D2 InitMusic; MUSIC.BIN entry is three ints
// (song, samples, end), VAB loaded as sound bank 2.
// NOTE: [A] psx-pc: the XM file header and the song are buffers of their own (xm_header, xm_song),
// set the first time; the heap keeps its room for them (mallocptr). The D1 XM library sets slot 0
// of the header (XM_HeaderAddress[0] = addr, XM_HA = 1); the REDRIVER2 xmplay.c appends to the next
// slot and InitXMData reads slot 0, so on the heap it would write the header to the heap of the
// first level, over the new level's data (the menu after the attract demo, Take a Ride). The XM
// file itself stays on the heap (music_pt), as the PSX.
// NOTE: [A] psx-pc: the XM calls with the lock (the stream thread runs XM_Update)
void InitMusic(int musicnum)
{
	static unsigned char *xm_header;	// [A] psx-pc
	static unsigned char *xm_song;		// [A] psx-pc
	int mode;
	int depth;
	char *v4;
	int sample_len;
	int FileHeaderSize;
	int SongSize;
	int musicpos[3];

	copmusic = 0;
	if (NewLevel != 0)
	{
		mode = 3;
		if (GameLevel == 2)
		{
			mode = 5;
			depth = 0x4000;
		}
		else
		{
			depth = 0x2000;
		}
		AllocateReverb(mode, depth);
		current_music_id = musicnum;
		LoadfileSeg("SOUND\\MUSIC.BIN", (char *)musicpos, 8 * musicnum, 12);
		v4 = mallocptr;
		sample_len = musicpos[2] - musicpos[1];
		dword_974CC = (int)mallocptr;
		music_pt = (unsigned char *)mallocptr;
		mallocptr += (musicpos[1] - musicpos[0] + 3) & 0xFFFFFFFC;
		address = mallocptr;
		LoadfileSeg("SOUND\\MUSIC.BIN", v4, musicpos[0], musicpos[2] - musicpos[0]);
		PSXMusic_Lock();
		if (Song_ID == -1)
		{
			VABID = XM_GetFreeVAB();
			LoadSoundBank(address, sample_len, 2);
			FileHeaderSize = XM_GetFileHeaderSize();
			if (xm_header == NULL)
			{
				xm_header = (unsigned char *)calloc(1, FileHeaderSize);
				XM_SetFileHeaderAddress(xm_header);
			}
			mallocptr += FileHeaderSize;
			SongSize = XM_GetSongSize();
			if (xm_song == NULL)
				xm_song = (unsigned char *)calloc(1, SongSize);
			XM_SetSongAddress(xm_song);
			mallocptr += SongSize;
		}
		PSXMusic_Unlock();
	}
	PSXMusic_Lock();
	InitXMData(music_pt, 0, 0);
	Song_ID = XM_Init(VABID, 0, 0, 16, 1, -1, 0, 0);
	if (music_paused != 0)
		XM_Pause(Song_ID);
	PSXMusic_Unlock();
#if 0 // the PSX code
		if (Song_ID == -1)
		{
			VABID = XM_GetFreeVAB();
			LoadSoundBank(address, sample_len, 2);
			FileHeaderSize = XM_GetFileHeaderSize();
			XM_SetFileHeaderAddress((unsigned char *)mallocptr);
			mallocptr += FileHeaderSize;
			SongSize = XM_GetSongSize();
			XM_SetSongAddress((unsigned char *)mallocptr);
			mallocptr += SongSize;
		}
	}
	InitXMData(music_pt, 0, 0);
	Song_ID = XM_Init(VABID, 0, 0, 16, 1, -1, 0, 0);
	if (music_paused != 0)
		XM_Pause(Song_ID);
#endif
}
