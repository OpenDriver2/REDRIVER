#include "driver.h"
/* IDA folder: GAME\SMASHABLE.C, addresses 0x4287C-0x43334.
   Driver 1 PSX - knocked over objects, lamp damage and their drawing.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdlib.h>

#include "../dr_types.h"

/* NOTE: no shared game-struct header may be edited here; these are file-local
   layouts with the verified IDA offsets (DAMAGED_OBJECT 24, MODEL 40,
   MATRIX 32, SCRATCHPAD.plot.colours at 0x1F0). See psx/agents_game1/report.md. */







/* Data in address order. */
int model_draw_flag;					/* 0x971c0 */
int NextDamagedPmeter;					/* 0x9741c */
int giSmashablesHit;					/* 0x9745c */
int damagedLampIndex;					/* 0x97478 */
/* NOTE: IDA data at 0x1064C, 32 bytes; the three ints after m[3][3] are zero
   in the database except for the last word, which looks like the next string. */
MATRIX smashableFaceCamera = { { { 0x1000, 0, 0 }, { 0, 0x1000, 0 }, { 0, 0, 0x1000 } }, { 0, 0, 0 } };
DAMAGED_OBJECT damaged_object[8];		/* 0xb7f3c */
unsigned char unk_B8190[5 * 8];			/* 0xb8190, five 8-byte lamp entries */

/* Other globals used here. */

#define GT_DIRTTRACK 22

/* Called externals. */

// [0x4287c] [D]
void DrawSmashable_sprites(void)
{
	DAMAGED_OBJECT *dam;
	int count;
	CELL_OBJECT *cop;
	MODEL *model;
	int vx;
	int vz;
	int colour;
	VECTOR v;
	MATRIX m;

	dam = damaged_object;
	count = 0;
	do
	{
		cop = dam->cop;
		if (cop != 0 && cop <= (CELL_OBJECT *)0x1FFFFFF)
		{
			m = smashableFaceCamera;
			model = modelpointers[cop->type];
			if ((model->shape_flags & SHAPE_FLAG_SPRITE) == 0)
				RotMatrixY((3 * (short)dam->rot_speed * dam->damage) & 0xFFF, &m);
			RotMatrixZ((dam->rot_speed * dam->damage) & 0xFFF, &m);

			vx = dam->vx;
			model_draw_flag = 0;
			v.vx = vx - camera_position.vx;
			v.vy = cop->pos.vy - camera_position.vy;
			vz = cop->pos.vz;
			m.m[0][0] *= 3;
			v.vz = vz - camera_position.vz;
			m.m[0][0] >>= 1;
			m.m[0][1] = (3 * m.m[0][1]) >> 1;
			m.m[0][2] = (3 * m.m[0][2]) >> 1;
			Apply_Inv_CameraMatrix(&v);
			SetRotMatrix(&m);
			gte_ldtr(v.vx, v.vy, v.vz);

			v.vx = dam->vx;
			v.vy = cop->pos.vy;
			v.vz = cop->pos.vz;
			SetFrustrumMatrix();
			if (FrustrumCheck(&v, model->bounding_sphere) != -1)
			{
				if ((model->shape_flags & SHAPE_FLAG_SPRITE) != 0)
				{
					if (gRainCount != 0 || gNight != 0)
						colour = (NightAmbient << 16) | (NightAmbient << 8) | NightAmbient | 0x2C000000;
					else
						colour = 746619008;
					scratchpad.colours[0] = colour;
					current->primptr = Asm_PlotSprite(model, current->primptr, current->ot, 0);
				}
				else
				{
					PlotMDL_less_than_128(model);
				}
			}
		}
		count++;
		dam++;
	}
	while (count < 8);
}

// [0x42bd0] [D]
void MoveSmashable_object(void)
{
	DAMAGED_OBJECT *dam;
	int count;
	CELL_OBJECT *cop;
	int vy;

	dam = damaged_object;
	count = 0;
	do
	{
		cop = dam->cop;
		if (cop != 0 && cop <= (CELL_OBJECT *)0x1FFFFFF)
		{
			if (cop->pos.vy >= 50)
			{
				dam->cop = 0;
			}
			else
			{
				vy = dam->velocity.vy;
				dam->vx += dam->velocity.vx;
				cop->pos.vy += vy;
				cop->pos.vz += dam->velocity.vz;
				dam->damage++;
				dam->velocity.vy = vy + 10;
			}
		}
		count++;
		dam++;
	}
	while (count < 8);
}

// [0x431cc] [D]
BOOL damage_lamp(int lampId)
{
	int i;
	unsigned char *entry;
	int oldCount;
	int count;

	entry = unk_B8190;
	for (i = 1; i < 5; i++)
	{
		if (lampId == *entry)
		{
			oldCount = entry[4];
			count = oldCount + 1;
			entry[4] = count;
			if (oldCount < 3)
				return count >= 3;
			return 0;
		}
		entry += 8;
	}

	unk_B8190[8 * damagedLampIndex + 4] = 0;
	unk_B8190[8 * damagedLampIndex] = lampId;
	damagedLampIndex++;
	if (damagedLampIndex >= 5)
		damagedLampIndex = 0;
	return 0;
}

// [0x43270] [D]
int damage_object(CELL_OBJECT *cop, VECTOR *velocity)
{
	DAMAGED_OBJECT *dam;
	int vx;
	int vy;
	int savedIndex;
	CELL_OBJECT **saved;

	dam = &damaged_object[NextDamagedPmeter];
	NextDamagedPmeter++;
	dam->cop = cop;
	giSmashablesHit++;
	dam->damage = 0;
	dam->vx = cop->pos.vx;
	dam->velocity.vx = velocity->vx >> 10;
	vx = dam->velocity.vx;
	dam->velocity.vz = velocity->vz >> 10;
	dam->velocity.vy = (vx >= 0) ? -(short)velocity->vx : (short)velocity->vx;
	dam->velocity.vy = (dam->velocity.vz >= 0)
		? dam->velocity.vy - (short)velocity->vz
		: dam->velocity.vy + (short)velocity->vz;
	dam->velocity.vy >>= 1;
	vy = (rand() & 1) != 0 ? dam->velocity.vy : -dam->velocity.vy;
	dam->rot_speed = vy;
	if (dam->velocity.vy < -100)
		dam->velocity.vy = -100;

	if (NextDamagedPmeter >= 8)
		NextDamagedPmeter = 0;

	if (GameType == GT_DIRTTRACK)
	{
		savedIndex = trainingObjectCount;
		saved = &trainingObjects[savedIndex];
		*saved = cop;
		saved[1] = (CELL_OBJECT *)cop->pos.vx;
		saved[2] = (CELL_OBJECT *)cop->pos.vy;
		saved[3] = (CELL_OBJECT *)cop->pos.vz;
		if (savedIndex < 200)
			trainingObjectCount = savedIndex + 1;
	}

	cop->pos.vx = -45678912;
	return 0;
}
