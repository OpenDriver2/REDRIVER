#include "driver.h"
/* IDA folder: GAME\MODELS.C, addresses 0x52434-0x52A78.
   Driver 1 PSX - level MDS lump processing and car model extraction.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* the car models lump: a word, then a table of {clean, damaged, low} model offsets (-1: none),
   then the models; the offsets count from the end of the table */
#define NUM_CAR_MODEL_ENTRIES	13	/* NOTE: guess: 0x9C bytes / 12; the last index is gPlayerCarModelType + 5 */
#define CAR_MODEL_TABLE_SIZE	(NUM_CAR_MODEL_ENTRIES * 3 * (int)sizeof(int))

/* Global state owned by GAME\MODELS.C, in address order. */
int dword_9712C;					/* 0x9712C, written by ProcessMDSLump only */
int num_models_in_pack;				/* 0x97370 */
MODEL *gCarCleanModelPtr[4];		/* 0xA1AB0 */
// NOTE: 0xA1AC0..0xA1ACC are read by nothing; ProcessCarModelLump writes gCarCleanModelPtr[4] and [5]
// to the first two. MODEL * instead of int, as the port stores the pointers here.
static MODEL *models_unused_A1AC0[4];	/* 0xA1AC0 */
MODEL *gCarDamModelPtr[4];			/* 0xA1AD0 */
MODEL *gCarLowModelPtr[4];			/* 0xA1AE0 */

// [A]
// The word the original writes for table[slot] in ProcessCarModelLump: slots 4 and 5 run past the
// end of the three MODEL *[4] tables (0xA1AB0, 0xA1AD0, 0xA1AE0) into the memory that follows.
static MODEL **CarModelSlot(MODEL **table, int slot)
{
	static MODEL *lowOverflow[2];	// [A] stands for leadcar_pos.vx/vy (0xA1AF0), see below

	if (slot < 4)
		return &table[slot];

	slot -= 4;

	if (table == gCarCleanModelPtr)
		return &models_unused_A1AC0[slot];

	if (table == gCarDamModelPtr)
		return &gCarLowModelPtr[slot];	/* damaged slots 4 and 5 are low slots 0 and 1 */

	/* NOTE: the original writes leadcar_pos.vx/vy here; StepSim only ever writes leadcar_pos,
	   so the writes are kept out of it */
	return &lowOverflow[slot];
}

// [0x52434] [D]
void ProcessMDSLump(int *lumpFile)
{
	int num_models;
	int *lump;
	int size;
	int i;
	MODEL **slot;
	MODEL *model;
	MODEL *inst;

	num_models = *lumpFile;
	lump = lumpFile + 1;

	dword_9712C = num_models;
	num_models_in_pack = num_models;

	for (i = 0, slot = modelpointers; i < num_models; ++i, ++slot)
	{
		/* the size word is in bytes */
		size = *lump;
		*slot = (MODEL *)(lump + 1);
		lump = (int *)((char *)(lump + 1) + size);
	}

	/* instances share the vertices, normals and collision data of their model */
	for (i = 0, slot = modelpointers; i < num_models; ++i, ++slot)
	{
		model = *slot;

		/* the size word before the model: 0 for an empty slot */
		if (((int *)model)[-1] != 0 && model->instance_number != -1)
		{
			inst = modelpointers[model->instance_number];

			if (inst->collision_block != 0)
				model->collision_block = (int)((char *)inst + inst->collision_block);

			model->vertices = (int)((char *)inst + inst->vertices);
			model->normals = (int)((char *)inst + inst->normals);
			model->point_normals = (int)((char *)inst + inst->point_normals);
		}
	}

	/* then the remaining offsets of every model are made absolute */
	for (i = 0, slot = modelpointers; i < num_models; ++i, ++slot)
	{
		model = *slot;

		if (((int *)model)[-1] != 0)
		{
			if (model->instance_number == -1)
			{
				if (model->collision_block != 0)
					model->collision_block = (int)((char *)model + model->collision_block);

				model->vertices = (int)((char *)model + model->vertices);
				model->normals = (int)((char *)model + model->normals);
				model->point_normals = (int)((char *)model + model->point_normals);
			}

			model->poly_block = (int)((char *)model + model->poly_block);
		}
	}
}

// [0x527BC] [D]
// NB: only room for 4 models but game will allow for 5
// NOTE: entries 0..4 go to slots 1..5, then the player car (entry gPlayerCarModelType + 5) to slot 0.
// Slots 4 and 5 lie past the [4] tables; CarModelSlot gives the words the original writes, so the
// damaged models of entries 3 and 4 end up in gCarLowModelPtr[0] and [1] as on the PlayStation
// (slot 0 is written again by the player car).
void ProcessCarModelLump(int lumpPtr)
{
	char *table;
	int *entry;
	int slot;
	int i;

	for (i = 0; i < 4; i++)
	{
		gCarCleanModelPtr[i] = NULL;
		gCarDamModelPtr[i] = NULL;
		gCarLowModelPtr[i] = NULL;
	}

	table = (char *)lumpPtr + 4;
	slot = 1;

	/* NOTE: as the original, i becomes gPlayerCarModelType + 5 for the last entry and the loop
	   ends after it */
	for (i = 0; i < 6; i++, slot++)
	{
		if (i == 5)
		{
			slot = 0;
			i = gPlayerCarModelType + 5;
		}

		entry = (int *)table + i * 3;

		if (entry[0] != -1)
			*CarModelSlot(gCarCleanModelPtr, slot) = GetCarModel(table + entry[0] + CAR_MODEL_TABLE_SIZE, 0, 1);

		if (entry[1] != -1)
			*CarModelSlot(gCarDamModelPtr, slot) = GetCarModel(table + entry[1] + CAR_MODEL_TABLE_SIZE, 0, 1);

		if (entry[2] != -1)
			*CarModelSlot(gCarLowModelPtr, slot) = GetCarModel(table + entry[2] + CAR_MODEL_TABLE_SIZE, 1, 1);
	}

	buildNewCars();
	InitCarCosmetics();
}

// [0x52944] [D]
// NOTE: the IDB marks this name as guessed.
// The model is copied to mallocptr; without keepPolyBlock / keepPointNormals the heap ends before
// that block and the pointer is left in the lump.
MODEL *GetCarModel(char *src, int keepPolyBlock, int keepPointNormals)
{
	int size;
	char *mem;
	MODEL *model;

	mem = src + 4;
	model = (MODEL *)mallocptr;
	size = *(int *)src;

	memcpy(mallocptr, mem, size);
	mallocptr += size;
	if (keepPolyBlock == 0)
		mallocptr = (char *)model + model->poly_block;
	if (keepPointNormals == 0)
		mallocptr = (char *)model + model->point_normals;
	mallocptr = (char *)(((int)mallocptr + 3) & ~3);

	model->vertices = (int)((char *)model + model->vertices);
	model->normals = (int)((char *)model + model->normals);
	model->point_normals = keepPointNormals
		? (int)((char *)model + model->point_normals)
		: (int)(mem + model->point_normals);
	model->poly_block = keepPolyBlock
		? (int)((char *)model + model->poly_block)
		: (int)(mem + model->poly_block);
	return model;
}
