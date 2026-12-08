#include "driver.h"
/* IDA folder: GAME\SMASHABLE.C, addresses 0x4287C-0x4343C.
   Driver 1 PSX - knocked over objects, lamp damage and their drawing. */

#include <stdlib.h>

#include "../dr_types.h"
#include "game/carnage.h"	/* [A] psx-pc: the Carnage game of the PC */

#define MAX_DAMAGED_LAMPS		5		/* damaged_lamp[5] */
#define DAMAGED_LAMPS_SEARCHED	4		/* damage_lamp searches only the first four */
#define LAMP_BREAK_HITS			3

#define SMASH_FLOOR_Y			50		/* the object is dropped once its y reaches this */
#define SMASH_GRAVITY			10
#define SMASH_MAX_RISE			(-100)
#define SMASH_VELOCITY_SHIFT	10
#define SMASH_REMOVED_X			(-45678912)	/* the hit object itself is moved out of the world */
#define MAX_TRAINING_OBJECT		200		/* trainingObjectCount stops at 201 */

#define SPRITE_CODE_FT4			0x2C000000	/* the code byte of the sprite colour word */
#define SPRITE_COLOUR_DAY		0x2C808080

/* Data owned by this file: the IDB types and initial values, in address order. */
IMATRIX smashableFaceCamera = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };	/* 0x1064C */
// NOTE: guess; the 8 unread bytes at 0x971B8 lie between draw.c's FrAng (0x971B4) and
// model_draw_flag.
static int smashable_unused_971B8[2];	/* 0x971B8: never read */
int model_draw_flag;					/* 0x971C0 */
int NextDamagedPmeter;					/* 0x9741C */
int giSmashablesHit;					/* 0x9745C */
int damagedLampIndex;					/* 0x97478 */
DAMAGED_OBJECT damaged_object[MAX_DAMAGED_OBJECTS];	/* 0xB7F3C */
// NOTE: guess; the 44 unread bytes at 0xB7FFC lie between damaged_object and debris.c's
// gRainAlloc (0xB8028).
static int smashable_unused_B7FFC[11];	/* 0xB7FFC: never read */
/* NOTE: unnamed in the IDB (unk_B8190); named after D2. Five 8-byte entries, the lamp
   object and its hit count; also used by InitDebris and AddSmallStreetLight. */
DAMAGED_LAMP damaged_lamp[MAX_DAMAGED_LAMPS];	/* 0xB8190 */

// [0x4287C] [D] [A]
// Draws the knocked over objects, spinning by rot_speed * damage.
// NOTE: [A] the original skips a slot unless 0 < cop <= 0x1FFFFFF (an address in PSX RAM);
// here the slot is used when cop is not NULL, as host pointers are above that.
// NOTE: [A] psx-pc: on the PC drawing: ISetRotMatrix(&m) + gte_ldtr of the Apply_Inv_CameraMatrix
// position are SetModelDrawView (draw.c: m is a view space matrix, the face-camera one turned and
// widened, not camera x object; the world position), set just before Asm_PlotSprite /
// PlotMDL_less_than_128, which draw through Glide with it. The sprite is called without the prim
// buffer and OT pointer (NULL), as DrawMap does.
void DrawSmashable_sprites(void)
{
	DAMAGED_OBJECT *dam;
	CELL_OBJECT *cop;
	MODEL *model;
	IVECTOR v;
	IMATRIX m;
	int count;

	dam = damaged_object;

	for (count = 0; count < MAX_DAMAGED_OBJECTS; count++, dam++)
	{
		cop = dam->cop;

		if (cop == NULL)
			continue;

		m = smashableFaceCamera;
		model = modelpointers[cop->type];

		if ((model->shape_flags & SHAPE_FLAG_SPRITE) == 0)
			IRotMatrixY((3 * dam->rot_speed * dam->damage) & 0xFFF, &m);

		IRotMatrixZ((dam->rot_speed * dam->damage) & 0xFFF, &m);

		model_draw_flag = 0;

		/* 1.5 times wider */
		m.m[0][0] = (3 * m.m[0][0]) >> 1;
		m.m[0][1] = (3 * m.m[0][1]) >> 1;
		m.m[0][2] = (3 * m.m[0][2]) >> 1;

		v.vx = dam->vx;
		v.vy = cop->pos.vy;
		v.vz = cop->pos.vz;
		SetFrustrumMatrix();

		/* FrustrumCheck only reads the position, at the start of both */
		if (FrustrumCheck((CELL_OBJECT *)&v, model->bounding_sphere) != -1)
		{
			SetModelDrawView(&m, dam->vx, cop->pos.vy, cop->pos.vz);

			if ((model->shape_flags & SHAPE_FLAG_SPRITE) != 0)
			{
				if (gRainCount != 0 || gNight != 0)
					scratchpad.plot.colours[0] = (NightAmbient << 16) | (NightAmbient << 8) | NightAmbient | SPRITE_CODE_FT4;
				else
					scratchpad.plot.colours[0] = SPRITE_COLOUR_DAY;

				Asm_PlotSprite(model, NULL, NULL, 0);
			}
			else
			{
				PlotMDL_less_than_128(model);
			}
		}
	}
#if 0
	DAMAGED_OBJECT *dam;
	int count;
	CELL_OBJECT *cop;
	MODEL *model;
	IVECTOR v;
	IMATRIX m;

	dam = damaged_object;

	for ( count = 0; count < 8; count++, dam++ )
	{
		cop = dam->cop;

		if ( cop == NULL )
			continue;

		m = smashableFaceCamera;
		model = modelpointers[cop->type];

		if ( (model->shape_flags & SHAPE_FLAG_SPRITE) == 0 )
			IRotMatrixY((3 * (short)dam->rot_speed * dam->damage) & 0xFFF, &m);

		IRotMatrixZ((dam->rot_speed * dam->damage) & 0xFFF, &m);

		model_draw_flag = 0;
		v.vx = dam->vx - camera_position.vx;
		v.vy = cop->pos.vy - camera_position.vy;
		v.vz = cop->pos.vz - camera_position.vz;

		/* 1.5 times wider */
		m.m[0][0] = (3 * m.m[0][0]) >> 1;
		m.m[0][1] = (3 * m.m[0][1]) >> 1;
		m.m[0][2] = (3 * m.m[0][2]) >> 1;

		Apply_Inv_CameraMatrix(&v);
		ISetRotMatrix(&m);
		gte_ldtr(v.vx, v.vy, v.vz);

		v.vx = dam->vx;
		v.vy = cop->pos.vy;
		v.vz = cop->pos.vz;
		SetFrustrumMatrix();

		/* FrustrumCheck only reads the position, at the start of both */
		if (FrustrumCheck((CELL_OBJECT *)&v, model->bounding_sphere) != -1)
		{
			if ((model->shape_flags & SHAPE_FLAG_SPRITE) != 0)
			{
				if (gRainCount != 0 || gNight != 0)
					scratchpad.plot.colours[0] = (NightAmbient << 16) | (NightAmbient << 8) | NightAmbient | SPRITE_CODE_FT4;
				else
					scratchpad.plot.colours[0] = SPRITE_COLOUR_DAY;

				current->primptr = Asm_PlotSprite(model, current->primptr, (unsigned int *)current->ot, 0);
			}
			else
			{
				PlotMDL_less_than_128(model);
			}
		}
	}
#endif
}

// [0x42BD0] [D] [A]
// Moves the knocked over objects until they fall below SMASH_FLOOR_Y.
// NOTE: [A] the cop check is as in DrawSmashable_sprites (cop != NULL instead of a PSX RAM
// address range).
void MoveSmashable_object(void)
{
	DAMAGED_OBJECT *dam;
	CELL_OBJECT *cop;
	int count;

	dam = damaged_object;

	for (count = 0; count < MAX_DAMAGED_OBJECTS; count++, dam++)
	{
		cop = dam->cop;

		if (cop == NULL)
			continue;

		if (cop->pos.vy >= SMASH_FLOOR_Y)
		{
			dam->cop = NULL;
		}
		else
		{
			dam->vx += dam->velocity.vx;
			cop->pos.vy += dam->velocity.vy;
			cop->pos.vz += dam->velocity.vz;
			dam->damage++;
			dam->velocity.vy += SMASH_GRAVITY;
		}
	}
}

// [0x431CC] [D]
// Counts a hit on a lamp; returns TRUE on the third hit. Only the first four of the
// five entries are searched (as in the original).
BOOL damage_lamp(int lampId)
{
	DAMAGED_LAMP *dam;
	int i;
	int old;

	dam = damaged_lamp;

	for (i = 0; i < DAMAGED_LAMPS_SEARCHED; i++, dam++)
	{
		if ((int)dam->cop == lampId)
		{
			old = (unsigned char)dam->damage;
			dam->damage = old + 1;

			if (old < LAMP_BREAK_HITS)
				return (unsigned char)dam->damage >= LAMP_BREAK_HITS;

			return 0;
		}
	}

	damaged_lamp[damagedLampIndex].damage = 0;
	damaged_lamp[damagedLampIndex++].cop = (CELL_OBJECT *)lampId;

	if (damagedLampIndex >= MAX_DAMAGED_LAMPS)
		damagedLampIndex = 0;

	return 0;
}

// [0x43270] [D] [A]
// Starts a knocked over object; the object itself is moved away (x = SMASH_REMOVED_X) and
// drawn by DrawSmashable_sprites at the DAMAGED_OBJECT position.
// NOTE: [A] psx-pc: the object scores in the Carnage game (ReportCarnage), as on the PC
int damage_object(CELL_OBJECT *cop, IVECTOR *velocity)
{
	DAMAGED_OBJECT *dam;
	TRAINING_OBJECT_PSX *saved;
	int n;

	ReportCarnage(cop->type);	/* [A] */

	dam = &damaged_object[NextDamagedPmeter++];
	dam->cop = cop;
	giSmashablesHit++;
	dam->damage = 0;
	dam->vx = cop->pos.vx;
	dam->velocity.vx = velocity->vx >> SMASH_VELOCITY_SHIFT;
	dam->velocity.vz = velocity->vz >> SMASH_VELOCITY_SHIFT;

	if (dam->velocity.vx >= 0)
		dam->velocity.vy = -velocity->vx;
	else
		dam->velocity.vy = velocity->vx;

	if (dam->velocity.vz >= 0)
		dam->velocity.vy -= velocity->vz;
	else
		dam->velocity.vy += velocity->vz;

	dam->velocity.vy >>= 1;

	if ((rand() & 1) != 0)
		dam->rot_speed = dam->velocity.vy;
	else
		dam->rot_speed = -dam->velocity.vy;

	if (dam->velocity.vy < SMASH_MAX_RISE)
		dam->velocity.vy = SMASH_MAX_RISE;

	if (NextDamagedPmeter >= MAX_DAMAGED_OBJECTS)
		NextDamagedPmeter = 0;

	/* saved for RestoreTrainingObjects */
	if (GameType == GT_DIRTTRACK)
	{
		n = trainingObjectCount;
		saved = &trainingObjects[n];
		saved->cop = cop;
		saved->vx = cop->pos.vx;
		saved->vy = cop->pos.vy;
		saved->vz = cop->pos.vz;

		if (n < MAX_TRAINING_OBJECT)
			trainingObjectCount = n + 1;
	}

	cop->pos.vx = SMASH_REMOVED_X;
	return 0;
}
