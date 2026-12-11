#include "pc_types.h"
#include "driver.h"
// [A]
/*
 * interp_fx.c - [A] psx-pc: the effects (debris, smoke, sparks, leaves) in the in-between frame (game/interp.h)
 *
 * Not an original file.
 *
 * The effects are moved by the drawing, not by the step: HandleDebris (debris.c) draws the debris, the smoke,
 * the sparks and the birds and then moves them (the leaves it moves first and draws after), when the game is
 * not paused; the rain and the snow move in DrawRainDrops / DrawSnow (effects.c, RenderGame). The in-between
 * frame is drawn paused (pauseflag 1), so without this it would draw them where the last frame of the game
 * left them, which is where the next frame of the game draws them: they would move at 30 Hz.
 *
 * So HandleDebris keeps them as its moves found them and as they left them (InterpFxMoved, frame N). The
 * in-between frame before frame N + 1 draws them between the two: the debris, the smoke, the sparks and the
 * birds, drawn before they move, from where frame N drew them towards where frame N + 1 will (interp_t of the
 * way, the kept "before" and the live state); the leaves, drawn after they move, interp_t of a move on from
 * where frame N drew them (their last move again). An effect the step changed since (a new one in the slot, a
 * leaf the car swirled up) is drawn as it is. The rain and the snow are moved interp_t of a move in the
 * in-between frame by DrawRainDrops / DrawSnow themselves (interp_frame).
 *
 * Everything the in-between frame changes in the effects (the blend, the drops it moves and frees, the far
 * debris it ends, the wind of the frame, the weather of variable_weather, the crate's position) is put back
 * bit for bit after it (INTERP_RESTORE).
 *
 * The 2D the step draws (glaunch.c GameLoop after INTERP_KEEP: DrawFlyByBars, the texts of MissionHandler,
 * the interview, ...) is in the frame of the game only: draw2d.c keeps it when it is drawn and it is added
 * again to the in-between frame (D2_KeepStepStart, D2_AddStepKept), so it does not flicker at 30 Hz.
 */

#include <string.h>

#include "../dr_types.h"

#include "game/interp.h"

// debris.c
extern BIRD *InterpFlock(int *count);
extern SMOKE *InterpPcSmoke(int *count);

// draw2d.c
extern void D2_KeepStepStart(void);
extern void D2_AddStepKept(void);

#define FX_MAX_FLOCK		8		// debris.c MAX_FLOCK
#define FX_MAX_PCSMOKE		32		// debris.c PC_SMOKE_COUNT

#define FX_DEBRIS			(sizeof(debris) / sizeof(debris[0]))
#define FX_LEAVES			(sizeof(leaf) / sizeof(leaf[0]))
#define FX_SMOKE			(sizeof(smoke) / sizeof(smoke[0]))

// the moving effects of HandleDebris
typedef struct FX_STATE
{
	DEBRIS debris[FX_DEBRIS];
	LEAF leaf[FX_LEAVES];
	SMOKE smoke[FX_SMOKE];
	BIRD flock[FX_MAX_FLOCK];
	SMOKE pcsmoke[FX_MAX_PCSMOKE];
	int numBirds;
} FX_STATE;

static FX_STATE fx_before;			// as the moves of HandleDebris found them
static FX_STATE fx_after;			// as they left them
static int fx_after_frame;			// the FrameCnt of those moves
static int fx_after_kept;

// what the in-between frame changes, put back after it
static FX_STATE fx_save;
static short save_debris_alloc[sizeof(debris_alloc) / sizeof(debris_alloc[0])];
static unsigned short save_smoke_alloc[sizeof(smoke_alloc) / sizeof(smoke_alloc[0])];
static unsigned short save_leaf_alloc[sizeof(leaf_alloc) / sizeof(leaf_alloc[0])];
static RAIN_TYPE save_rain[sizeof(gRain) / sizeof(gRain[0])];
static short save_rain_alloc[sizeof(gRainAlloc) / sizeof(gRainAlloc[0])];
static int save_next_debris;
static int save_next_smoke;
static int save_next_leaf;
static int save_next_rain;
static int save_no_rain_indoors;
static int save_rain_rand;
static int save_wetness;
static int save_smoke_cnt;
static int save_sin_index[3];
static int save_sin_x;
static int save_cos_x;
static int save_wind;
static unsigned char save_rain_count;
static unsigned char save_snow_count;
static int save_weather_level;
static int save_splash_seed;
static IVECTOR save_crate_pos;
static IVECTOR save_crate_centre;

// [A]
// The moving effects into s.
static void FxTake(FX_STATE *s)
{
	BIRD *birds;
	SMOKE *pcsmoke;
	int count;

	memcpy(s->debris, debris, sizeof(s->debris));
	memcpy(s->leaf, leaf, sizeof(s->leaf));
	memcpy(s->smoke, smoke, sizeof(s->smoke));

	birds = InterpFlock(&count);
	memcpy(s->flock, birds, sizeof(BIRD) * (count < FX_MAX_FLOCK ? count : FX_MAX_FLOCK));

	pcsmoke = InterpPcSmoke(&count);
	memcpy(s->pcsmoke, pcsmoke, sizeof(SMOKE) * (count < FX_MAX_PCSMOKE ? count : FX_MAX_PCSMOKE));

	s->numBirds = numBirds;
}

// [A]
// The moving effects back from s.
static void FxPut(const FX_STATE *s)
{
	BIRD *birds;
	SMOKE *pcsmoke;
	int count;

	memcpy(debris, s->debris, sizeof(s->debris));
	memcpy(leaf, s->leaf, sizeof(s->leaf));
	memcpy(smoke, s->smoke, sizeof(s->smoke));

	birds = InterpFlock(&count);
	memcpy(birds, s->flock, sizeof(BIRD) * (count < FX_MAX_FLOCK ? count : FX_MAX_FLOCK));

	pcsmoke = InterpPcSmoke(&count);
	memcpy(pcsmoke, s->pcsmoke, sizeof(SMOKE) * (count < FX_MAX_PCSMOKE ? count : FX_MAX_PCSMOKE));

	numBirds = s->numBirds;
}

// [A]
// HandleDebris (debris.c), when it moves the effects (pauseflag 0): before the moves (after 0) and after them (1).
void InterpFxMoved(int after)
{
	if (!gInterpolate)
	{
		fx_after_kept = 0;
		return;
	}

	if (!after)
	{
		FxTake(&fx_before);
		return;
	}

	FxTake(&fx_after);
	fx_after_frame = FrameCnt;
	fx_after_kept = 1;
}

// [A]
// a position between a and b (interp_t)
static void FxBlendVector(IVECTOR *out, const IVECTOR *a, const IVECTOR *b)
{
	out->vx = InterpInt(a->vx, b->vx);
	out->vy = InterpInt(a->vy, b->vy);
	out->vz = InterpInt(a->vz, b->vz);
}

// [A]
// A smoke, water or spark sprite drawn before it moves: between before (drawn by the last frame of the game)
// and now (to be drawn by the next one).
static void FxBlendSmoke(SMOKE *sm, const SMOKE *before, const SMOKE *after)
{
	if ((sm->flags & SMOKE_FLAG_ACTIVE) == 0 || memcmp(sm, after, sizeof(SMOKE)) != 0)
		return;		// gone, or a new one in the slot

	if ((before->flags & SMOKE_FLAG_ACTIVE) == 0 || before->num != sm->num || before->flags != sm->flags)
		return;		// new in the last frame: drawn as it is

	FxBlendVector(&sm->position, &before->position, &after->position);
	sm->start_w = (short)InterpInt(before->start_w, after->start_w);
	sm->transparency = (short)InterpInt(before->transparency, after->transparency);

	if (sm->flags & SMOKE_FLAG_SPARK)
	{
		// the tail: drift the last position, final_tail_pos the one before
		FxBlendVector(&sm->drift, &before->drift, &after->drift);
		FxBlendVector(&sm->final_tail_pos, &before->final_tail_pos, &after->final_tail_pos);
	}
}

// [A]
// The kept moves of the last frame of the game into the live effects (see the comment at the top).
static void FxBlend(void)
{
	DEBRIS *db;
	const DEBRIS *dbefore;
	LEAF *lf;
	const LEAF *lbefore;
	BIRD *birds;
	SMOKE *pcsmoke;
	IVECTOR next;
	int count;
	int ground;
	int i;

	// debris: drawn before it moves
	for (i = 0, db = debris; i < (int)FX_DEBRIS; i++, db++)
	{
		dbefore = &fx_before.debris[i];

		if ((db->flags & DEBRIS_FLAG_ACTIVE) == 0 || memcmp(db, &fx_after.debris[i], sizeof(DEBRIS)) != 0)
			continue;

		if ((dbefore->flags & DEBRIS_FLAG_ACTIVE) == 0 || dbefore->num != db->num)
			continue;

		FxBlendVector(&db->position, &dbefore->position, &db->position);
		db->pos = (unsigned short)InterpInt(dbefore->pos, dbefore->pos + (unsigned short)(db->pos - dbefore->pos));
	}

	// leaves: drawn after they move, so on by their last move (one on the ground moves no more)
	ground = (gDoInterview != 0) ? 0 : -50;

	for (i = 0, lf = leaf; i < (int)FX_LEAVES; i++, lf++)
	{
		lbefore = &fx_before.leaf[i];

		if ((lf->flags & DEBRIS_FLAG_ACTIVE) == 0 || memcmp(lf, &fx_after.leaf[i], sizeof(LEAF)) != 0)
			continue;

		if ((lbefore->flags & DEBRIS_FLAG_ACTIVE) == 0 || lbefore->num != lf->num || lf->position.vy >= ground)
			continue;

		next.vx = 2 * lf->position.vx - lbefore->position.vx;
		next.vy = 2 * lf->position.vy - lbefore->position.vy;
		next.vz = 2 * lf->position.vz - lbefore->position.vz;

		// NOTE: guess: not below the ground, where the next move stops it
		if (next.vy > ground)
			next.vy = ground;

		FxBlendVector(&lf->position, &lf->position, &next);
		lf->pos = (unsigned short)(InterpInt(lf->pos, lf->pos + (unsigned char)lf->step) & 0xFF);
	}

	// smoke, water, sparks: drawn before they move
	for (i = 0; i < (int)FX_SMOKE; i++)
		FxBlendSmoke(&smoke[i], &fx_before.smoke[i], &fx_after.smoke[i]);

	pcsmoke = InterpPcSmoke(&count);

	for (i = 0; i < count && i < FX_MAX_PCSMOKE; i++)
		FxBlendSmoke(&pcsmoke[i], &fx_before.pcsmoke[i], &fx_after.pcsmoke[i]);

	// birds: drawn before they move (a new flock has other birds in the slots)
	birds = InterpFlock(&count);

	if (numBirds == fx_after.numBirds && numBirds == fx_before.numBirds)
	{
		for (i = 0; i < numBirds && i < count && i < FX_MAX_FLOCK; i++)
		{
			if (birds[i].life <= 0 || fx_before.flock[i].life <= 0 || memcmp(&birds[i], &fx_after.flock[i], sizeof(BIRD)) != 0)
				continue;

			FxBlendVector(&birds[i].position, &fx_before.flock[i].position, &birds[i].position);
		}
	}
}

// [A]
// What the in-between frame changes in the effects, kept before it (restore 0) and put back after it (1).
static void FxKeepDrawState(int restore)
{
	if (!restore)
	{
		FxTake(&fx_save);
		memcpy(save_debris_alloc, debris_alloc, sizeof(save_debris_alloc));
		memcpy(save_smoke_alloc, smoke_alloc, sizeof(save_smoke_alloc));
		memcpy(save_leaf_alloc, leaf_alloc, sizeof(save_leaf_alloc));
		memcpy(save_rain, gRain, sizeof(save_rain));
		memcpy(save_rain_alloc, gRainAlloc, sizeof(save_rain_alloc));
		save_next_debris = next_debris;
		save_next_smoke = next_smoke;
		save_next_leaf = next_leaf;
		save_next_rain = gNextRainDrop;
		save_no_rain_indoors = NoRainIndoors;
		save_rain_rand = rain_rand;
		save_wetness = wetness;
		save_smoke_cnt = SmokeCnt;
		save_sin_index[0] = SinTabIndex1;
		save_sin_index[1] = SinTabIndex2;
		save_sin_index[2] = SinTabIndex3;
		save_sin_x = SinX;
		save_cos_x = CosX;
		save_wind = WindMagnitude;
		save_rain_count = gRainCount;
		save_snow_count = gSnowCount;
		save_weather_level = weather_level;
		save_splash_seed = splashRandomSeed;
		save_crate_pos = x;				// job_fx.c DrawCrate: the crate, read by ControlCrate
		save_crate_centre = ex_centre;
		return;
	}

	FxPut(&fx_save);
	memcpy(debris_alloc, save_debris_alloc, sizeof(save_debris_alloc));
	memcpy(smoke_alloc, save_smoke_alloc, sizeof(save_smoke_alloc));
	memcpy(leaf_alloc, save_leaf_alloc, sizeof(save_leaf_alloc));
	memcpy(gRain, save_rain, sizeof(save_rain));
	memcpy(gRainAlloc, save_rain_alloc, sizeof(save_rain_alloc));
	next_debris = save_next_debris;
	next_smoke = save_next_smoke;
	next_leaf = save_next_leaf;
	gNextRainDrop = save_next_rain;
	NoRainIndoors = save_no_rain_indoors;
	rain_rand = save_rain_rand;
	wetness = save_wetness;
	SmokeCnt = save_smoke_cnt;
	SinTabIndex1 = save_sin_index[0];
	SinTabIndex2 = save_sin_index[1];
	SinTabIndex3 = save_sin_index[2];
	SinX = save_sin_x;
	CosX = save_cos_x;
	WindMagnitude = save_wind;
	gRainCount = save_rain_count;
	gSnowCount = save_snow_count;
	weather_level = save_weather_level;
	splashRandomSeed = save_splash_seed;
	x = save_crate_pos;
	ex_centre = save_crate_centre;
}

// [A]
// INTERP_KEEP, INTERP_BLEND, INTERP_RESTORE, INTERP_RESET (game/interp.h)
void InterpEffects(int op)
{
	switch (op)
	{
		case INTERP_KEEP:
			// the 2D the step draws from here on is kept for the next in-between frame (draw2d.c)
			D2_KeepStepStart();
			break;

		case INTERP_BLEND:
			FxKeepDrawState(0);

			// the moves of the last frame of the game (its FrameCnt was one less)
			if (fx_after_kept && fx_after_frame == FrameCnt - 1)
				FxBlend();
			break;

		case INTERP_RESTORE:
			FxKeepDrawState(1);

			// the 2D of the last step, as in the frame of the game
			D2_AddStepKept();
			break;

		case INTERP_RESET:
			fx_after_kept = 0;
			break;
	}
}
