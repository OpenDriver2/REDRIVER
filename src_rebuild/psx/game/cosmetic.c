#include "driver.h"
/* IDA folder: GAME\COSMETIC.C, addresses 0x4388C-0x46ECC.
   Driver 1 PSX - car lights, smoke and engine fire.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: no shared game-struct header may be edited here; these are file-local
   layouts with the verified IDA sizes/offsets (CAR_DATA 0x18C, CAR_COSMETICS
   100, CIV_STATE 0x50, TEXTURE_DETAILS 14). See psx/agents_game1/report.md. */









/* Data in address order. */

/* Other globals used here. */

/* Called externals. */
extern void ShowCarlight(SVECTOR *position, int carId, CVECTOR *colour, short size, TEXTURE_DETAILS *texture, int flag);
extern int PlacePoolForCar(int id, CVECTOR *col, int front);
extern void GetSmokeDrift(VECTOR *wind);
extern void Setup_Smoke(VECTOR *ipos, int start_w, int end_w, int smokeType, int wheelSpeed, VECTOR *drift, int exhaust);

// [0x4388c] [D]
void AddReverseLight(int id)
{
	CAR_COSMETICS *carCos;
	int vz;
	CAR_DATA *cp;
	SVECTOR position;
	CVECTOR col;

	/* NOTE: qmemcpy(&col, "dZZ", 3) - the fourth byte is never used. */
	col.r = 100;
	col.g = 90;
	col.b = 90;
	col.cd = 0;
	carCos = (id != 0) ? &car_cosmetics[car_data[id].model] : &car_cosmetics[0];
	vz = carCos->revLight.vz;
	position.vx = carCos->revLight.vx;
	position.vy = carCos->revLight.vy;
	position.vz = vz;
	position.pad = carCos->revLight.pad;
	cp = &car_data[id];
	if (cp->damage[4] < 500)
		ShowCarlight(&position, id, &col, 20, &light_texture, 0);
	if (cp->damage[3] < 500)
	{
		position.vx = -position.vx;
		ShowCarlight(&position, id, &col, 20, &light_texture, 0);
	}
}

// [0x439e4] [D]
void AddIndicatorLight(int id, int type)
{
	char *indicatorLife;
	char *brakeLife;
	char life;
	unsigned char brightness;
	CAR_DATA *cp;
	CAR_COSMETICS *cosmetics;
	unsigned int side;
	CVECTOR col;
	SVECTOR frontPos;
	SVECTOR position;

	indicatorLife = &car_data[id].life;
	brakeLife = &car_data[id].life2;
	if ((unsigned char)*indicatorLife >= 0x80)
		life = (char)(-1 - *indicatorLife);
	else
		life = *indicatorLife;
	brightness = 2 * life;
	col.r = brightness;
	col.g = 0;
	col.b = 0;
	col.cd = 0;
	if (pauseflag == 0)
		*indicatorLife += 8;

	cp = &car_data[id];
	if (cp->model == 1 && civilian_ai_data[id - 1].ctrlState == 4)
		return;

	cosmetics = (id != 0) ? &car_cosmetics[cp->model] : &car_cosmetics[0];
	position = cosmetics->backInd;
	frontPos = cosmetics->frontInd;
	side = type - 1;
	if (type == 0 || type == 2)
	{
		if (car_data[id].damage[4] < 500)
		{
			*brakeLife += brightness >> 3;
			ShowCarlight(&position, id, &col, 30, &light_texture, 0);
		}
		if (car_data[id].damage[0] < 500)
		{
			col.r = brightness;
			ShowCarlight(&frontPos, id, &col, 30, &light_texture, 1);
		}
		side = type - 1;
	}
	if (side < 2)
	{
		if (car_data[id].damage[3] < 500)
		{
			position.vx = -position.vx;
			*brakeLife += brightness >> 3;
			col.r = brightness;
			ShowCarlight(&position, id, &col, 30, &light_texture, 0);
		}
		if (car_data[id].damage[1] < 500)
		{
			col.r = brightness;
			frontPos.vx = -frontPos.vx;
			ShowCarlight(&frontPos, id, &col, 30, &light_texture, 1);
		}
	}
}

// [0x43d0c] [D]
void AddBrakeLight(int id)
{
	char *brakeLife;
	CAR_COSMETICS *cosmetics;
	CAR_DATA *cp;
	SVECTOR position;
	CVECTOR col;

	col.r = (char)-56;
	col.g = 0;
	col.b = 0;
	col.cd = 0;
	brakeLife = &car_data[id].life2;
	cosmetics = (id != 0) ? &car_cosmetics[car_data[id].model] : &car_cosmetics[0];
	position = cosmetics->brakeLight;
	cp = &car_data[id];
	if (cp->damage[4] < 500)
	{
		ShowCarlight(&position, id, &col, 25, &light_texture, 0);
		*brakeLife += 8;
	}
	if (cp->damage[3] < 500)
	{
		position.vx = -position.vx;
		ShowCarlight(&position, id, &col, 25, &light_texture, 0);
		*brakeLife += 8;
	}
}

// [0x46000] [D]
void AddCopCarLight(int id)
{
	int sideSign;
	char *copLife;
	int side;
	int patternPos;
	int bulb;
	short offsetX;
	unsigned char intensity;
	int lightSize;
	SVECTOR position;
	CVECTOR col;

	sideSign = 1;
	copLife = &car_data[id].coplife;
	if ((CameraCar == id && cameraview == 2) || FastForward != 0)
		return;

	if (car_data[id].where.m[1][1] >= 100)
	{
		patternPos = (main_cop_light_pos + id) & 7;
		side = 1;
		do
		{
			for (bulb = 2; bulb >= 0; bulb--)
			{
				offsetX = xpos1[patternPos] * sideSign;
				intensity = 90;
				position.vy = -164;
				position.vx = offsetX;
				if (gNight != 0)
					intensity = 50;
				if (pauseflag == 0 && (CameraCnt & 1) != 0)
					patternPos = (patternPos + 1) & 7;
				position.vz = 15;
				position.pad = 0;
				patternPos &= 7;
				if ((unsigned char)*copLife >= 0x80)
					lightSize = 255 - *copLife;
				else
					lightSize = (unsigned char)*copLife;
				if (side != 0)
				{
					col.r = -1;
					col.g = intensity;
					col.b = intensity;
				}
				else
				{
					col.r = intensity;
					col.g = intensity;
					col.b = -1;
				}
				col.cd = 0;
				if (pauseflag == 0)
					*copLife += 16;
				ShowCarlight(&position, id, &col, lightSize >> 1, &cop_texture, 255);
				if (pauseflag == 0 && (CameraCnt & 1) != 0)
					patternPos++;
				patternPos &= 7;
			}
			side--;
			sideSign = -sideSign;
		}
		while (side != -1);
	}
}

// [0x46234] [D]
int AddNightLights(int id)
{
	int lit;
	char *life2;
	CAR_COSMETICS *carCos;
	int result;
	CAR_DATA *cp;
	SVECTOR position;
	SVECTOR position2;
	CVECTOR col;

	lit = 0;
	LeftLight = 0;
	RightLight = 0;
	life2 = &car_data[id].life2;
	carCos = (id != 0) ? &car_cosmetics[car_data[id].model] : &car_cosmetics[0];
	result = 0;
	/* NOTE: Hex-Rays tentatively called this byte felonyData.reoccurrenceDelay...
	   the address is actually civilian_ai_data[id - 1] + 0x24 (a CIV_STATE byte). */
	if (id != 0 && ((unsigned char *)&civilian_ai_data[id - 1])[0x24] == 1)
		return 1;

	position = carCos->headLight;
	position2.vx = position.vx - 30;
	position2.vy = position.vy;
	position2.vz = position.vz;
	position2.pad = position.pad;
	cp = &car_data[id];
	position.vz = carCos->headLight.vz + (cp->damage[0] >> 6);
	position2.vz = carCos->headLight.vz + (cp->damage[0] >> 6);
	gcar_num = id;
	if (cp->damage[0] < 1000)
	{
		LeftLight = 1;
		col.r = -1;
		col.b = -1;
		col.g = -1;
		col.cd = 0;
		ShowCarlight(&position, id, &col, 30, &light_texture, 9);
		lit = 1;
		if (cp->damage[0] < 500)
		{
			lit = 2;
			LeftLight = 2;
			col.r = -1;
			col.b = -1;
			col.g = -1;
			ShowCarlight(&position2, id, &col, 30, &light_texture, 1);
		}
	}

	position = carCos->headLight;
	position.vx = -position.vx;
	position2.vx = position.vx + 30;
	position2.vy = position.vy;
	position2.vz = position.vz;
	position2.pad = position.pad;
	position.vz = carCos->headLight.vz + (car_data[id].damage[1] >> 6);
	position2.vz = position.vz;
	if (car_data[id].damage[1] < 1000)
	{
		RightLight = 1;
		col.r = -1;
		col.b = -1;
		col.g = -1;
		ShowCarlight(&position, id, &col, 30, &light_texture, 17);
		lit++;
		if (car_data[id].damage[1] < 500)
		{
			lit++;
			RightLight = 2;
			col.r = -1;
			col.b = -1;
			col.g = -1;
			ShowCarlight(&position2, id, &col, 30, &light_texture, 1);
		}
	}

	col.r = (id > 0) ? -1 : (char)-56;
	col.b = 0;
	col.g = 0;
	col.cd = 0;
	position = carCos->brakeLight;
	if (car_data[id].damage[4] < 500)
	{
		ShowCarlight(&position, id, &col, 25, &light_texture, 2);
		*life2 += 16;
	}
	if (car_data[id].damage[3] < 500)
	{
		position.vx = -position.vx;
		ShowCarlight(&position, id, &col, 25, &light_texture, 4);
		*life2 += 16;
	}

	if (lit != 0)
	{
		col.r = 16 * lit;
		col.b = 16 * lit;
		col.g = 16 * lit;
		PlacePoolForCar(id, &col, 1);
	}
	result = (unsigned char)*life2;
	if (*life2 != 0)
	{
		col.r = *life2;
		col.b = 0;
		col.g = 0;
		result = PlacePoolForCar(id, &col, 0);
		*life2 = 0;
	}
	if (id == 0)
	{
		result = 2 * lit;
		if (gDoInterview != 0)
			gPlayerCarLights = 2 * lit;
		else
			gPlayerCarLights = lit;
	}
	return result;
}

// [0x467dc] [D]
void AddExhaustSmoke(int id, int WheelSpeed, int damaged)
{
	char damagedCopy;
	CAR_COSMETICS *carCos;
	CAR_DATA *cp;
	MATRIX *carMatrix;
	int exhaustVZ;
	int finalWidth;
	int smokeType;
	VECTOR exhaust;
	SVECTOR svec;
	VECTOR drift;
	SVECTOR svecCopy;
	VECTOR transformed;

	damagedCopy = damaged;
	if ((CameraCnt & 3) != (id & 3))
		return;

	carCos = (id != 0) ? &car_cosmetics[car_data[id].model] : &car_cosmetics[0];
	if (gSmokeDetail == 0 || pauseflag != 0)
		return;

	cp = &car_data[id];
	exhaust.vx = cp->location.vx;
	exhaust.vy = -cp->location.vy;
	exhaust.vz = cp->location.vz;
	exhaust.pad = cp->location.pad;
	carMatrix = &drawCarMat[id];
	SetRotMatrix(carMatrix);

	exhaustVZ = carCos->policeLight.vz;
	svec.vx = carCos->policeLight.vx;
	svec.vy = carCos->policeLight.vy;
	svec.vz = exhaustVZ - (cp->damage[3] >> 6);
	svec.pad = carCos->policeLight.pad;
	svecCopy = carCos->policeLight;
	gte_ldtr(exhaust.vx, exhaust.vy, exhaust.vz);
	gte_ldv0(&svecCopy);
	gte_rt();
	gte_stlvnl(&transformed);

	/* NOTE: the GTE result is discarded by the original; drift is overwritten. */
	drift.vy = -1;
	drift.vx = 0;
	drift.vz = 2;
	drift.pad = 0;
	MatrixRotate(&drift);
	if (damagedCopy != 0)
	{
		finalWidth = 200;
		smokeType = 1;
	}
	else
	{
		finalWidth = 100;
		smokeType = 2;
	}
	Setup_Smoke(&exhaust, 20, finalWidth, smokeType, WheelSpeed, &drift, 1);
}

// [0x46a1c] [D]
void AddSmokingEngine(int id, int blackSmoke, int WheelSpeed)
{
	CAR_COSMETICS *carCos;
	int smokeVZ;
	CAR_DATA *cp;
	MATRIX *carMatrix;
	int finalWidth;
	int smokeType;
	VECTOR smokePos;
	VECTOR drift;
	SVECTOR svec;
	SVECTOR svecCopy;
	VECTOR transformed;

	if ((CameraCnt & 3) != (id & 3))
		return;

	carCos = (id != 0) ? &car_cosmetics[car_data[id].model] : &car_cosmetics[0];
	if (gSmokeDetail == 0 || pauseflag != 0)
		return;

	smokeVZ = carCos->smoke.vz;
	svec.vx = carCos->smoke.vx;
	svec.vy = carCos->smoke.vy;
	svec.vz = smokeVZ;
	svec.pad = carCos->smoke.pad;
	svec.vx = (rand() & 0x7F) - 64;
	cp = &car_data[id];
	smokePos.vx = cp->location.vx;
	smokePos.vy = -cp->location.vy;
	smokePos.vz = cp->location.vz;
	smokePos.pad = cp->location.pad;
	if (blackSmoke != 0)
		smokePos.vy = -cp->location.vy - 50;

	carMatrix = &drawCarMat[id];
	SetRotMatrix(carMatrix);
	svecCopy = svec;
	gte_ldtr(smokePos.vx, smokePos.vy, smokePos.vz);
	gte_ldv0(&svecCopy);
	gte_rt();
	gte_stlvnl(&transformed);

	GetSmokeDrift(&drift);
	if (blackSmoke != 0)
	{
		finalWidth = 500;
		smokeType = 1;
	}
	else
	{
		finalWidth = 400;
		smokeType = 2;
	}
	Setup_Smoke(&smokePos, 100, finalWidth, smokeType, WheelSpeed, &drift, 0);
}

// [0x46c58] [D]
void AddFlamingEngine(int id)
{
	CAR_COSMETICS *carCos;
	int fireVZ;
	CAR_DATA *cp;
	VECTOR smokePos;
	SVECTOR svec;
	VECTOR drift;
	SVECTOR svecCopy;
	VECTOR transformed;

	if ((CameraCnt & 1) != (id & 1))
		return;

	carCos = (id != 0) ? &car_cosmetics[car_data[id].model] : &car_cosmetics[0];
	if (gSmokeDetail == 0 || pauseflag != 0)
		return;

	fireVZ = carCos->fire.vz;
	svec.vx = carCos->fire.vx;
	svec.vy = carCos->fire.vy;
	svec.vz = fireVZ;
	svec.pad = carCos->fire.pad;
	svec.vx += rand() & 0x3F;
	svec.vz += rand() & 0x3F;
	cp = &car_data[id];
	smokePos.vx = cp->location.vx;
	smokePos.vy = -cp->location.vy;
	smokePos.vz = cp->location.vz;
	smokePos.pad = cp->location.pad;
	SetRotMatrix(&drawCarMat[id]);
	svecCopy = svec;
	gte_ldtr(smokePos.vx, smokePos.vy, smokePos.vz);
	gte_ldv0(&svecCopy);
	gte_rt();
	gte_stlvnl(&transformed);

	memset(&drift, 0, sizeof(drift));
	Setup_Smoke(&smokePos, 50, 100, 4, 0, &drift, 0);
}
