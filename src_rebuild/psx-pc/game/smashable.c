#include "driver.h"
/* IDA folder: GAME\SMASHABLE.C, addresses 0x4287C-0x43334.
   Driver 1 PSX - knocked over objects, lamp damage and their drawing.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdlib.h>

#include "../dr_types.h"

/* Data in address order. */
IMATRIX smashableFaceCamera = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };	/* 0x1064C */
int model_draw_flag;					/* 0x971C0 */
int NextDamagedPmeter;					/* 0x9741C */
int giSmashablesHit;					/* 0x9745C */
int damagedLampIndex;					/* 0x97478 */
DAMAGED_OBJECT damaged_object[8];		/* 0xB7F3C */
/* NOTE: unnamed in the IDB (unk_B8190); named after D2. Five 8-byte entries, the lamp
   object and its hit count; also used by InitDebris and AddSmallStreetLight. */
DAMAGED_LAMP damaged_lamp[5];			/* 0xB8190 */

// [0x4287C] [D] [A]
/* NOTE: the original skips a slot unless 0 < cop <= 0x1FFFFFF (an address in PSX RAM);
   here the slot is used when cop is not NULL, as host pointers are above that. */
// NOTE: [A] psx-pc: on the 3D path: ISetRotMatrix(&m) is PD_SetRotMatrix(&m) (m is a view space
// matrix, the face-camera one turned and widened, not camera x object), gte_ldtr of the
// Apply_Inv_CameraMatrix position the float camera transform of the world position
// (PD_SetObjectPos); Asm_PlotSprite / PlotMDL_less_than_128 (draw.c) project with it and emit the
// polygons. The sprite is called without the prim buffer and OT pointer (NULL), as DrawMapPSX does.
void DrawSmashable_sprites(void)
{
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

		/* 1.5 times wider */
		m.m[0][0] = (3 * m.m[0][0]) >> 1;
		m.m[0][1] = (3 * m.m[0][1]) >> 1;
		m.m[0][2] = (3 * m.m[0][2]) >> 1;

		PD_SetRotMatrix(&m);
		PD_SetObjectPos(dam->vx, cop->pos.vy, cop->pos.vz);

		v.vx = dam->vx;
		v.vy = cop->pos.vy;
		v.vz = cop->pos.vz;
		SetFrustrumMatrix();

		/* FrustrumCheck only reads the position, at the start of both */
		if ( FrustrumCheck((CELL_OBJECT *)&v, model->bounding_sphere) != -1 )
		{
			if ( (model->shape_flags & SHAPE_FLAG_SPRITE) != 0 )
			{
				if ( gRainCount != 0 || gNight != 0 )
					scratchpad.plot.colours[0] = (NightAmbient << 16) | (NightAmbient << 8) | NightAmbient | 0x2C000000;
				else
					scratchpad.plot.colours[0] = 0x2C808080;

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
		if ( FrustrumCheck((CELL_OBJECT *)&v, model->bounding_sphere) != -1 )
		{
			if ( (model->shape_flags & SHAPE_FLAG_SPRITE) != 0 )
			{
				if ( gRainCount != 0 || gNight != 0 )
					scratchpad.plot.colours[0] = (NightAmbient << 16) | (NightAmbient << 8) | NightAmbient | 0x2C000000;
				else
					scratchpad.plot.colours[0] = 0x2C808080;

				current->primptr = Asm_PlotSprite(model, current->primptr, current->ot, 0);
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
/* NOTE: the cop check is as in DrawSmashable_sprites (cop != NULL instead of a PSX RAM
   address range). The object falls until its y reaches 50, gravity 10 per frame. */
void MoveSmashable_object(void)
{
	DAMAGED_OBJECT *dam;
	int count;
	CELL_OBJECT *cop;

	dam = damaged_object;

	for ( count = 0; count < 8; count++, dam++ )
	{
		cop = dam->cop;

		if ( cop == NULL )
			continue;

		if ( cop->pos.vy >= 50 )
		{
			dam->cop = NULL;
		}
		else
		{
			dam->vx += dam->velocity.vx;
			cop->pos.vy += dam->velocity.vy;
			cop->pos.vz += dam->velocity.vz;
			dam->damage++;
			dam->velocity.vy += 10;
		}
	}
}

// [0x431CC] [D]
/* Counts a hit on a lamp; returns TRUE on the third hit. Only the first four of the
   five entries are searched (as in the original). */
BOOL damage_lamp(int lampId)
{
	DAMAGED_LAMP *dam;
	int i;
	int old;

	dam = damaged_lamp;

	for ( i = 0; i < 4; i++, dam++ )
	{
		if ( (int)dam->cop == lampId )
		{
			old = (unsigned char)dam->damage;
			dam->damage = old + 1;

			if ( old < 3 )
				return (unsigned char)dam->damage >= 3;

			return 0;
		}
	}

	damaged_lamp[damagedLampIndex].damage = 0;
	damaged_lamp[damagedLampIndex++].cop = (CELL_OBJECT *)lampId;

	if ( damagedLampIndex >= 5 )
		damagedLampIndex = 0;

	return 0;
}

// [0x43270] [D]
/* Starts a knocked over object; the object itself is moved away (x = -45678912) and drawn
   by DrawSmashable_sprites at the DAMAGED_OBJECT position. */
int damage_object(CELL_OBJECT *cop, IVECTOR *velocity)
{
	DAMAGED_OBJECT *dam;
	TRAINING_OBJECT_PSX *saved;
	int n;

	dam = &damaged_object[NextDamagedPmeter++];
	dam->cop = cop;
	giSmashablesHit++;
	dam->damage = 0;
	dam->vx = cop->pos.vx;
	dam->velocity.vx = velocity->vx >> 10;
	dam->velocity.vz = velocity->vz >> 10;

	if ( dam->velocity.vx >= 0 )
		dam->velocity.vy = -velocity->vx;
	else
		dam->velocity.vy = velocity->vx;

	if ( dam->velocity.vz >= 0 )
		dam->velocity.vy -= velocity->vz;
	else
		dam->velocity.vy += velocity->vz;

	dam->velocity.vy >>= 1;

	if ( (rand() & 1) != 0 )
		dam->rot_speed = dam->velocity.vy;
	else
		dam->rot_speed = -dam->velocity.vy;

	if ( dam->velocity.vy < -100 )
		dam->velocity.vy = -100;

	if ( NextDamagedPmeter >= 8 )
		NextDamagedPmeter = 0;

	/* saved for RestoreTrainingObjects */
	if ( GameType == GT_DIRTTRACK )
	{
		n = trainingObjectCount;
		saved = &trainingObjects[n];
		saved->cop = cop;
		saved->vx = cop->pos.vx;
		saved->vy = cop->pos.vy;
		saved->vz = cop->pos.vz;

		if ( n < 200 )
			trainingObjectCount = n + 1;
	}

	cop->pos.vx = -45678912;
	return 0;
}
