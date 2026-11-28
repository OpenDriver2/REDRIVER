#include "driver.h"
/* IDA folder: GAME\MODELS.C, addresses 0x52434-0x52A74.
   Driver 1 PSX - level MDS lump processing and car model extraction.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: the PSX tree has no shared header for game structs yet. These are
   file-local layouts with the verified IDA field offsets; see report.md for
   the shared-type proposal. */
/* Extern data - owned by other files. */

/* Global state owned by GAME\MODELS.C, in address order. */
int dword_9712C;					/* 0x9712C, written by ProcessMDSLump only */
int num_models_in_pack;				/* 0x97370 */
MODEL *gCarCleanModelPtr[4];		/* 0xA1AB0 */
MODEL *gCarDamModelPtr[4];			/* 0xA1AD0 */
MODEL *gCarLowModelPtr[4];			/* 0xA1AE0 */

/* Extern functions. */

// [0x52434] [D]
void ProcessMDSLump(int *lumpFile)
{
	int num_models = *lumpFile;
	int *lump = lumpFile + 1;
	int i;
	MODEL **slot;

	dword_9712C = num_models;
	num_models_in_pack = num_models;

	for (i = 0, slot = modelpointers; i < num_models; ++i, ++slot)
	{
		int size = *lump;
		*slot = (MODEL *)(lump + 1);
		/* NOTE: the size word is in bytes; the original adds it to a byte
		   pointer. Hex-Rays prints it as int* arithmetic. */
		lump = (int *)((char *)(lump + 1) + size);
	}

	/* Relocate the instance/collision references of each model. */
	for (i = 0, slot = modelpointers; i < num_models; ++i, ++slot)
	{
		MODEL *model = *slot;
		/* NOTE: the word at -4 is the lump's size field, read as collision_block
		   through a MODEL* one record back (IDA view). */
		if (*(int *)((char *)model - 4) != 0 && model->instance_number != -1)
		{
			MODEL *inst = modelpointers[model->instance_number];
			if (inst->collision_block != 0)
				model->collision_block = (char *)inst + inst->collision_block;
			model->vertices = (char *)inst + inst->vertices;
			model->normals = (char *)inst + inst->normals;
			model->point_normals = (char *)inst + inst->point_normals;
		}
	}

	/* Finish the relocation and make all remaining offsets absolute. */
	for (i = 0, slot = modelpointers; i < num_models; ++i, ++slot)
	{
		MODEL *model = *slot;
		if (*(int *)((char *)model - 4) != 0)
		{
			if (model->instance_number == -1)
			{
				if (model->collision_block != 0)
					model->collision_block = (char *)model + model->collision_block;
				model->vertices = (char *)model + model->vertices;
				model->normals = (char *)model + model->normals;
				model->point_normals = (char *)model + model->point_normals;
			}
			model->poly_block = (char *)model + model->poly_block;
		}
	}
}

// [0x527bc] [D]
// NB: only room for 4 models but game will allow for 5
void ProcessCarModelLump(int lumpPtr)
{
	int slot = 1;
	int i;

	{
		int j;
		for (j = 0; j < 4; ++j)
		{
			gCarCleanModelPtr[j] = 0;
			gCarDamModelPtr[j] = 0;
			gCarLowModelPtr[j] = 0;
		}
	}

	/* NOTE: the original comment warns that five models are written into the
	   four-entry arrays (slot 5 is the player-car model in slot 0). */
	for (i = 0; i < 6; ++i, ++slot)
	{
		int index = i;
		int *entry;

		if (i == 5)
		{
			slot = 0;
			index = gPlayerCarModelType + 5;
		}
		entry = (int *)((char *)lumpPtr + 4 + index * 12);
		if (entry[0] != -1)
			gCarCleanModelPtr[slot] = GetCarModel((char *)lumpPtr + 4 + entry[0] + 156, 0, 1);
		if (entry[1] != -1)
			gCarDamModelPtr[slot] = GetCarModel((char *)lumpPtr + 4 + entry[1] + 156, 0, 1);
		if (entry[2] != -1)
			gCarLowModelPtr[slot] = GetCarModel((char *)lumpPtr + 4 + entry[2] + 156, 1, 1);
	}

	buildNewCars();
	InitCarCosmetics();
}

// [0x52944] [D]
// NOTE: the IDB marks this name as guessed; the body is unambiguous.
MODEL *GetCarModel(char *src, int keepPolyBlock, int keepPointNormals)
{
	int size = *(int *)src;
	char *mem = src + 4;
	MODEL *model = (MODEL *)mallocptr;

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
