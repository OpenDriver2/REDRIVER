#include "driver.h"
/* IDA folder: GAME\CARS.C, addresses 0x3A45C-0x52808.
   Driver 1 PSX - car model construction, drawing, wheels, lighting and cosmetics.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: no shared game-struct header may be edited here; these are file-local
   layouts with the verified IDA sizes/offsets (CAR_DATA 0x18C, CAR_POLY 24,
   CAR_MODEL 60, plotCarGlobals 36, CAR_COSMETICS 100). See psx/agents_game1/report.md. */









/* NOTE: the primitive structs are views over the 4-byte groups Hex-Rays uses
   (r0 packs r,g,b,code; u0/u1 pack x,y and uv values). */


/* Data in address order. */
int model_draw_flag;					/* 0x971c0 */

/* Other globals used here. */

/* Called externals. */
extern void AddWater(int id, short height, int lastSplash);
extern void FindCarLightFade(int id);
extern int PlacePoolForCar(int id, CVECTOR *col, int front);
extern int gte_otz(void);

// [0x3a45c] [D]
void plotNewCarModel(CAR_MODEL *car, int ghost)
{
	plotCarGlobals pg;
	unsigned int *baseOt;
	unsigned short shinyClut;

	pg.primptr = (unsigned char *)current->primptr;
	baseOt = current->ot;
	pg.pciv_clut = civ_clut;
	pg.intensity = 0;
	pg.ot = baseOt + 8;
	pg.ShineyTPageASL16 = (texture_pages[ShinyTexturePage] | 0x20) << 16;
	shinyClut = texture_cluts[ShinyTexturePage][0];
	pg.ghost = ghost;
	pg.damageLevel = (unsigned char *)gTempCarUVPtr;
	pg.shineyTable = Car0_ShinyTable;
	pg.ShineyClutASL16 = shinyClut << 16;
	if (ghost != 0)
		pg.shineyTable = VeryShinyTable;
	pg.ot = current->ot + 28;
	plotCarPolyFT3(car->numF3, car->pF3, car->vlist, &pg, 0, 0);
	pg.intensity = combointensity & 0xFFFFFF;
	pg.ot = current->ot + 8;
	if (gDoCrates != 0 && car == NewCarModel)
		pg.ot = &current->ot[trayoffset];
	plotCarPolyFT3(car->numFT3, car->pFT3, car->vlist, &pg, 0, 0);
	plotCarPolyFT4(car->numFT4, car->pFT4, car->vlist, &pg, 0, 0);
	pg.ot = current->ot + 8;
	plotCarPolyFT3(car->numGT3, car->pGT3, car->vlist, &pg, gCarPalette, 0);
	plotCarPolyFT4(car->numGT4, car->pGT4, car->vlist, &pg, gCarPalette, 0);
	plotCarPolyFT3(car->numGT3ref, car->pGT3ref, car->vlist, &pg, 0, 1);
	plotCarPolyFT4(car->numGT4ref, car->pGT4ref, car->vlist, &pg, 0, 1);
	current->primptr = (char *)pg.primptr;
}

// [0x3a698] [D]
void DrawCar(int id, int slot)
{
	int modelSlot;
	int cosmeticsIndex;
	CAR_DATA *cp;
	int carY;
	int visibility;
	VECTOR position;
	int worldX;
	int worldZ;
	MATRIX combinedMatrix;
	MATRIX *bodyMatrix;
	MATRIX *drawMatrix;
	int matrixComponent;
	int detailDistance;
	MODEL *lowDetailModel;
	int carSpeed;
	int smokeCarId;
	int smokeKind;
	char exhaustSmoke;
	int effectCarId;
	int velocityZ;
	CAR_DATA *sinkingCar;
	CIV_STATE *ai;
	char lightFlags;
	ROUTE_DATA route;
	CVECTOR poolColour;

	modelSlot = slot & 3;
	if (GameLevel == 3)
		combointensity = 0x282828;
	if (cameraview == 2 && id == CameraCar)
	{
		int leftDamage;
		int rightDamage;

		bodyMatrix = &car_data[id].where;
		drawMatrix = &drawCarMat[id];
		if ((slot & 3) == 0 && ROADS_GetRouteData(car_data[0].location.vx, car_data[0].location.vz, &route) != 0)
		{
			if ((modelpointers[route.type]->shape_flags & 0x80) != 0 && car_data[0].location.vy < 220)
			{
				if (pauseflag == 0)
				{
					int waterVelocityZ;
					if (gTimeInWater != 0)
						gTimeInWater--;
					sinkingCar = &car_data[id];
					waterVelocityZ = car_data[id].st.v[9];
					sinkingCar->st.v[7] = car_data[id].st.v[7] - (car_data[id].st.v[7] >> 4);
					sinkingCar->st.v[9] = waterVelocityZ - (waterVelocityZ >> 4);
				}
			}
			else
			{
				gTimeInWater = 25;
				gSinkingTimer = 100;
			}
		}
		drawMatrix->m[0][0] = ~bodyMatrix->m[0][0];
		drawMatrix->m[0][2] = ~bodyMatrix->m[0][2];
		drawMatrix->m[1][1] = bodyMatrix->m[1][1];
		drawMatrix->m[2][0] = ~bodyMatrix->m[2][0];
		drawMatrix->m[2][2] = ~bodyMatrix->m[2][2];

		leftDamage = car_data[id].damage[0];
		LeftLight = (leftDamage >= 500) ? (leftDamage < 1000) : 2;
		rightDamage = car_data[id].damage[1];
		RightLight = (rightDamage >= 500) ? (rightDamage < 1000) : 2;
		if (gLightsOn != 0)
			PlacePoolForCar(id, &poolColour, 1);
		return;
	}

	model_draw_flag = 0;
	cosmeticsIndex = slot & 3;
	cp = &car_data[id];
	if (id == 0)
		cosmeticsIndex = 0;
	position = cp->location;
	worldX = position.vx;
	carY = -cp->location.vy;
	position.vy = carY;
	worldZ = position.vz;
	if (gCheatFlags.MiniCars != 0)
	{
		position.vy = carY + 120;
		if (gCheatFlags.Stilts != 0)
			position.vy = carY + 180;
	}
	SetFrustrumMatrix();
	visibility = FrustrumCheck(&position, 800);
	position.vx -= camera_position.vx;
	position.vy -= camera_position.vy;
	position.vz -= camera_position.vz;
	Apply_Inv_CameraMatrix(&position);
	if (visibility == -1)
		goto label101;

	num_cars_drawn++;
	bodyMatrix = &car_data[id].where;
	drawMatrix = &drawCarMat[id];
	drawMatrix->m[0][0] = ~bodyMatrix->m[0][0];
	drawMatrix->m[0][2] = ~bodyMatrix->m[0][2];
	drawMatrix->m[1][1] = bodyMatrix->m[1][1];
	drawMatrix->m[2][0] = ~bodyMatrix->m[2][0];
	drawMatrix->m[2][2] = ~bodyMatrix->m[2][2];
	if (gCheatFlags.MiniCars != 0)
	{
		/* NOTE: Hex-Rays advances the MATRIX pointer by two per iteration;
		   the effect is to scale each of the nine rotation words by 1/4. */
		for (matrixComponent = 0; matrixComponent < 9; matrixComponent++)
			((short *)drawMatrix)[matrixComponent] >>= 2;
	}

	if (id != 0 && id != 23)
	{
		detailDistance = (GameLevel == 2) ? 5 * switch_detail_distance : switch_detail_distance;
		if (detailDistance < position.vz || gForceLowDetailCars != 0)
		{
			lowDetailModel = gCarLowModelPtr[cosmeticsIndex];
			gTempCarUVPtr = gTempLDCarUVDump[cosmeticsIndex];
			if (lowDetailModel != 0)
				RenderModel(lowDetailModel, &drawCarMat[id], &position, 0);
			goto label87;
		}
	}
	else if (id == 0)
	{
		PlayerCarFX(car_data, 0);
	}

	carSpeed = cp->speed << 13;
	if (cp->totalDamage < MaxPlayerDamage)
	{
		int frontDamage = cp->damage[0];
		int rearDamage = cp->damage[1];
		if (frontDamage >= 3001 || rearDamage >= 3001)
		{
			if (carSpeed + 399999 > 1199998)
				goto label56;
			smokeCarId = id;
			smokeKind = 1;
			goto label55;
		}
		if ((frontDamage >= 2001 || rearDamage >= 2001) && carSpeed + 399999 <= 0x124F7E)
		{
			smokeCarId = id;
			smokeKind = 0;
			goto label55;
		}
	}
	else
	{
		if (carSpeed + 59999 <= 119998)
			AddFlamingEngine(id);
		if (carSpeed + 399999 <= 1199998)
		{
			smokeCarId = id;
			smokeKind = 1;
label55:
			AddSmokingEngine(smokeCarId, smokeKind, carSpeed);
		}
	}
label56:
	if (carSpeed + 59999 > 119998)
		goto label66;
	if (id != 0)
	{
		if (civilian_ai_data[id - 1].ctrlState == 1 || gDoSmoke == 0)
			goto label66;
	}
	else if (gTrainingDemo != 0)
	{
		goto label66;
	}
	exhaustSmoke = 0;
	if (cp->damage[0] >= 3001 || cp->damage[1] >= 3001)
		exhaustSmoke = 1;
	AddExhaustSmoke(id, carSpeed, exhaustSmoke);
	goto label66;

label77:
	effectCarId = id;
	ComputeCarLightingLevels(effectCarId, carLightingNormals);
	gTempCarUVPtr = gTempPlayerCarUVDump;
label80:
	NewCarModel[cosmeticsIndex & 3].vlist = gTempCarVertDump[id];
	MulMatrix0(&inv_camera_matrix, &drawCarMat[id], &combinedMatrix);
	if (ReplayMode == 8 && id == 23 && gTrainingDemo == 0)
		transparent = 1;
	if (id != 0 || gTrainingDemo != 1)
	{
		DrawCarObject(&NewCarModel[cosmeticsIndex & 3], &combinedMatrix, &position);
		DrawCarWheels(id, &combinedMatrix, &position, 0, cosmeticsIndex);
		transparent = 0;
	}
	goto label87;

label66:
	if (modelSlot != 0)
	{
		/* NOTE: &drawCarMat[22].t[1] + 0x96*id + 2 is gTempHDCarUVDump[id-1]. */
		gTempCarUVPtr = gTempHDCarUVDump[id - 1];
		PlaceShadowForCar(id);
		goto label80;
	}
	if (ROADS_GetRouteData(cp->location.vx, cp->location.vz, &route) == 0)
		goto label77;
	if (GameLevel == 1)
	{
		effectCarId = id;
	}
	else
	{
		effectCarId = id;
		if ((modelpointers[route.type]->shape_flags & 0x80) != 0 && cp->location.vy < 220)
		{
			if (pauseflag == 0)
			{
				if (gTimeInWater != 0)
				{
					gTimeInWater--;
					effectCarId = id;
				}
				AddWater(effectCarId, route.height + 100, gTimeInWater == 0);
				sinkingCar = &car_data[id];
				velocityZ = sinkingCar->st.v[9];
				sinkingCar->st.v[7] -= sinkingCar->st.v[7] >> 4;
				sinkingCar->st.v[9] = velocityZ - (velocityZ >> 4);
			}
			goto label77;
		}
		gTimeInWater = 25;
		gSinkingTimer = 100;
		PlaceShadowForCar(effectCarId);
		goto label77;
	}

label87:
	FindCarLightFade(id);
	if (id != 0)
	{
		ai = &civilian_ai_data[id - 1];
		if (ai->ctrlState != 1 && Random(id) == 0)
		{
			if (gLightsOn != 0)
				lightFlags = ai->stateFlags | 0x40;
			else
				lightFlags = ai->stateFlags & 0xBF;
			ai->stateFlags = lightFlags;
		}
		if ((civilian_ai_data[id - 1].stateFlags & 0x40) == 0)
			goto label99;
	}
	else if (gLightsOn == 0)
	{
		goto label99;
	}
	AddNightLights(id);
	goto label99;

label99:
	if (gCheatFlags.MiniCars != 0)
	{
		bodyMatrix = &car_data[id].where;
		drawMatrix = &drawCarMat[id];
		drawMatrix->m[0][0] = ~bodyMatrix->m[0][0];
		drawMatrix->m[0][2] = ~bodyMatrix->m[0][2];
		drawMatrix->m[1][1] = bodyMatrix->m[1][1];
		drawMatrix->m[2][0] = ~bodyMatrix->m[2][0];
		drawMatrix->m[2][2] = ~bodyMatrix->m[2][2];
	}
label101:
	model_draw_flag = 1;
	(void)worldX;
	(void)worldZ;
	(void)poolColour;
}

// [0x3b168] [D]
void DrawCarObject(CAR_MODEL *car, MATRIX *matrix, VECTOR *pos)
{
	gte_ldtr(pos->vx, pos->vy, pos->vz);
	SetRotMatrix(matrix);
	if (GameLevel != 3)
		savedSP = SetSp((unsigned int)&scratchpad.raw[776]);
	plotNewCarModel(car, transparent);
	if (GameLevel != 3)
		SetSp(savedSP);
}

// [0x3b208] [D]
void DrawCarWheels(int id, MATRIX *matrix, VECTOR *pos, int zclip, int cosmeticsIndex)
{
	CAR_DATA *cp;
	int frontSpeed;
	int rearSpeed;
	CAR_COSMETICS *cosmetics;
	unsigned int frontSpeedRange;
	MODEL *frontWheelModel;
	MODEL *rearWheelModel;
	int wheel;
	short *vertices;
	int angleIndex;
	int sinValue;
	int cosValue;
	short *rearVertices;
	CAR_COSMETICS *wheelCosmetics;
	MATRIX frontMatrix;
	MATRIX steerMatrix;
	int worldX;
	int worldY;
	int worldZ;
	SVECTOR local;
	VECTOR transformed;
	MODEL *wheelModel;
	SVECTOR *modelVerts;
	int wheelSide;
	int wheelX;
	MODEL *drawModel;

	cp = &car_data[id];
	frontSpeed = cp->wheel_speed / 256;
	rearSpeed = frontSpeed;
	cosmetics = (id != 0) ? &car_cosmetics[cosmeticsIndex] : &car_cosmetics[0];
	if (cp->wheelspin != 0)
		rearSpeed = -700;
	if (cp->wheel[0].locked != 0)
		frontSpeed = 0;
	if (cp->wheel[3].locked != 0)
		rearSpeed = 0;
	frontSpeedRange = frontSpeed + 500;
	if (pauseflag == 0)
	{
		FrontWheelRotation[id] = (FrontWheelRotation[id] + frontSpeed) & 0xFFF;
		BackWheelRotation[id] = (BackWheelRotation[id] + rearSpeed) & 0xFFF;
		frontSpeedRange = frontSpeed + 500;
	}
	frontWheelModel = (frontSpeedRange < 0x3E9) ? gCleanWheelModelPtr : gFastWheelModelPtr;
	rearWheelModel = ((rearSpeed + 500) < 0x3E9) ? gCleanWheelModelPtr : gFastWheelModelPtr;

	vertices = (short *)frontWheelModel->vertices;
	angleIndex = 2 * (FrontWheelRotation[id] & 0xFFF);
	sinValue = (101 * rcossin_tbl[angleIndex + 1]) >> 12;
	cosValue = (101 * rcossin_tbl[angleIndex]) >> 12;
	vertices[33] = sinValue;
	vertices[61] = sinValue;
	vertices[34] = cosValue;
	vertices[62] = cosValue;
	vertices[37] = -cosValue;
	vertices[57] = -cosValue;
	vertices[38] = sinValue;
	vertices[58] = sinValue;
	vertices[41] = -sinValue;
	vertices[53] = -sinValue;
	vertices[42] = -cosValue;
	vertices[54] = -cosValue;
	vertices[45] = cosValue;
	vertices[49] = cosValue;
	vertices[46] = -sinValue;
	vertices[50] = -sinValue;

	rearVertices = (short *)rearWheelModel->vertices;
	angleIndex = 4 * (BackWheelRotation[id] & 0xFFF);
	sinValue = (101 * rcossin_tbl[angleIndex + 1]) >> 12;
	cosValue = (101 * rcossin_tbl[angleIndex]) >> 12;
	rearVertices[33] = sinValue;
	rearVertices[61] = sinValue;
	rearVertices[34] = cosValue;
	rearVertices[62] = cosValue;
	rearVertices[37] = -cosValue;
	rearVertices[57] = -cosValue;
	rearVertices[38] = sinValue;
	rearVertices[58] = sinValue;
	rearVertices[41] = -sinValue;
	rearVertices[53] = -sinValue;
	rearVertices[42] = -cosValue;
	rearVertices[54] = -cosValue;
	rearVertices[45] = cosValue;
	rearVertices[49] = cosValue;
	rearVertices[46] = -sinValue;
	rearVertices[50] = -sinValue;

	wheelCosmetics = cosmetics;
	steerMatrix.m[2][2] = rcossin_tbl[2 * (cp->wheel_angle & 0xFFF) + 1];
	steerMatrix.m[0][0] = steerMatrix.m[2][2];
	angleIndex = rcossin_tbl[2 * (cp->wheel_angle & 0xFFF)];
	steerMatrix.m[1][2] = 0;
	steerMatrix.m[1][0] = 0;
	steerMatrix.m[1][1] = 0x1000;
	steerMatrix.m[0][2] = angleIndex;
	steerMatrix.m[2][0] = -angleIndex;
	MulMatrix0(matrix, &steerMatrix, &frontMatrix);

	for (wheel = 0; wheel < 4; wheel++)
	{
		wheelModel = (wheel & 1) ? rearWheelModel : frontWheelModel;
		modelVerts = (SVECTOR *)(char *)(unsigned int)wheelModel->vertices;
		wheelSide = wheel & 2;
		if (id == 0)
		{
			if (gHubcap.Present[3 - wheel] == 0)
				wheelModel = gDamWheelModelPtr;
		}
		if (wheelSide != 0)
			wheelX = -wheelCosmetics->wheelDisp[0].vx - 25;
		else
			wheelX = 25 - wheelCosmetics->wheelDisp[0].vx;
		local.vx = wheelX;
		local.vy = -wheelCosmetics->wheelDisp[0].vy - (cp->wheel[wheel].susCompression + 50);
		local.vz = -wheelCosmetics->wheelDisp[0].vz;
		local.pad = 0;

		SetRotMatrix(matrix);
		gte_ldv0(&local);
		gte_rtv0();
		gte_stlvnl(&transformed);
		local.vx = transformed.vx;
		local.vy = transformed.vy;
		local.vz = transformed.vz;
		worldX = transformed.vx + pos->vx;
		worldY = transformed.vy + pos->vy;
		worldZ = transformed.vz + pos->vz;
		gte_ldtr(worldX, worldY, worldZ);

		drawModel = wheelModel;
		if ((wheel & 1) == 0)
		{
			SetRotMatrix(&frontMatrix);
			drawModel = wheelModel;
		}
		/* NOTE: Hex-Rays advances CAR_COSMETICS* by 8 - one wheelDisp entry. */
		wheelCosmetics = (CAR_COSMETICS *)((char *)wheelCosmetics + 8);
		DrawWheelObject(drawModel, modelVerts, transparent);
	}
	(void)zclip;
}

// [0x3b748] [D]
void DrawWheelObject(MODEL *model, SVECTOR *verts, int transparent)
{
	POLYFT4 *src;
	int remaining;
	POLY_FT4 *prim;
	int textureSet;
	unsigned int tpage;
	unsigned int clut;
	unsigned int vindices;
	SVECTOR *v0;
	SVECTOR *v1;
	SVECTOR *v2;
	SVECTOR *v3;
	unsigned int oldTag;
	unsigned char code;
	int clipResult;
	int depth;
	unsigned int uv;

	src = (POLYFT4 *)model->poly_block;
	remaining = model->num_polys - 1;
	prim = (POLY_FT4 *)current->primptr;
	textureSet = src->texture_set;
	tpage = (texture_pages[textureSet] | 0x20) << 16;
	clut = texture_cluts[textureSet][src->texture_id] << 16;
	if (model->num_polys != 0)
	{
		do
		{
			vindices = src->v0 | (src->v1 << 8) | (src->v2 << 16);
			v0 = &verts[vindices];
			v1 = &verts[(vindices >> 5) & 0x7F8];
			v2 = &verts[(vindices >> 13) & 0x7F8];
			gte_ldv3(v1, v2, v0);
			gte_rtpt();
			gte_nclip();
			gte_stopz(&clipResult);
			gte_stsxy0(&code);
			v3 = &verts[(vindices >> 21) & 0x7F8];
			gte_ldv0(v3);
			gte_rtps();
			gte_avsz4();
			gte_stotz(&depth);
			if (depth >= 3)
			{
				unsigned int *otEntry = &current->ot[(depth >> 1) + 9];
				oldTag = *otEntry;
				*otEntry = (unsigned int)prim & 0xFFFFFF;
				prim->tag = (oldTag & 0xFFFFFF) | 0x9000000;
				if (remaining >= 2 && clipResult >= 0)
					prim->r0 = (combointensity & 0xFFFFFF) | 0x2C000000;
				else
					prim->r0 = 738197504;
				code = prim->r0;
				if (transparent != 0)
					code |= 2;
				else
					code &= 0xFD;
				prim->r0 = (prim->r0 & 0xFFFFFF00) | code;
				uv = src->uv0 | clut;
				prim->u0 = (prim->u0 & 0xFFFF0000) | (uv & 0xFFFF);
				gte_stsxy0(&prim->u0);
				uv = src->uv1 | tpage;
				prim->u1 = (prim->u1 & 0xFFFF0000) | (uv & 0xFFFF);
				gte_stsxy2(&prim->u1);
				prim->u2 = src->uv3;
				gte_stsxy1(&prim->u2);
				prim++;
				prim->u3 = src->uv2;
			}
			remaining--;
			src++;
		}
		while (remaining != -1);
	}
	current->primptr = (char *)prim;
}

// [0x3b994] [D]
void PlayerCarFX(CAR_DATA *cp, int id)
{
	int wheelSpeed;
	int wheelAngle;
	int hardLeft;
	int indicator;

	wheelSpeed = cp->wheel_speed;
	FindCarLightFade(0);
	if (wheelSpeed > 0 && cp->thrust < 0)
		goto brake;
	if (wheelSpeed < 0)
	{
		if (cp->thrust > 0)
		{
brake:
			AddBrakeLight(id);
		}
		if (wheelSpeed < 0 && cp->thrust < 0)
			AddReverseLight(id);
	}
	if (wheelSpeed + 199 > 0x4B0C6)
		return;
	wheelAngle = cp->wheel_angle;
	hardLeft = wheelAngle < -200;
	if (wheelAngle < 201)
	{
		if (!hardLeft)
			return;
		indicator = 0;
	}
	else
	{
		indicator = 1;
	}
	AddIndicatorLight(id, indicator);
}

// [0x3ba7c] [D]
void ComputeCarLightingLevels(int id, unsigned char *normal_out)
{
	CAR_DATA *cp;
	int xOffset;
	SVECTOR *point_normals;
	int zOffset;
	int normalIndex;
	unsigned char *out;
	SVECTOR *normal;
	VECTOR transformed;
	int lightX;
	int lightZ;
	int lightLevel;
	int xUv;
	int zUv;
	MATRIX lightMatrix;

	cp = &car_data[id];
	xOffset = (cp->location.vx >> 8) & 0x3F;
	point_normals = (SVECTOR *)gCarCleanModelPtr[0]->point_normals;
	zOffset = -(cp->location.vz >> 8) & 0x3F;
	InvertMatrix(&car_data[id].where, &lightMatrix);
	SetRotMatrix(&lightMatrix);
	normalIndex = 0;
	if (gCarCleanModelPtr[0]->num_point_normals != 0)
	{
		out = normal_out;
		normal = point_normals;
		do
		{
			gte_ldv0(normal);
			gte_rtv0();
			gte_stlvnl(&transformed);
			lightX = transformed.vx;
			lightZ = transformed.vz;
			lightLevel = 4096 - lightX;
			xUv = lightLevel >> 7;
			if (lightLevel < 0)
				xUv = (4223 - lightX) >> 7;
			*out = xUv + xOffset;
			lightLevel = 4096 - lightZ;
			zUv = lightLevel >> 7;
			if (lightLevel < 0)
				zUv = (4223 - lightZ) >> 7;
			out[1] = zUv + zOffset;
			out += 2;
			normalIndex++;
			normal = (SVECTOR *)((char *)normal + 8);
		}
		while (normalIndex < gCarCleanModelPtr[0]->num_point_normals);
	}
	(void)scratchpad;
}

// [0x3bbf8] [D]
void buildNewCars(void)
{
	CAR_MODEL *car;
	int modelIndex;
	int i;
	unsigned int baseClut;
	unsigned int baseTpage;
	int polyIndex;
	int *words;
	short *damagedVertexWords;
	int vertexIndex;
	int remaining;
	short *vz;
	int j;

	car = NewCarModel;
	buildNewCarFromModel(&NewCarModel[0], gCarCleanModelPtr[0], 1, 0, 1);
	buildNewCarFromModel(&NewCarModel[1], gCarCleanModelPtr[1], 0, 0, 0);
	buildNewCarFromModel(&NewCarModel[2], gCarCleanModelPtr[2], 0, 1, 0);
	buildNewCarFromModel(&NewCarModel[3], gCarCleanModelPtr[3], 0, 1, 0);

	modelIndex = 0;
	i = 0;
	baseClut = (unsigned int)NewCarModel[0].pFT3->clut_uv0 & 0xFFFF0000;
	baseTpage = (unsigned int)NewCarModel[0].pFT3->tpage_uv1 & 0xFFFF0000;
	do
	{
		polyIndex = 0;
		if (car->numF3 > 0)
		{
			words = &car->pF3->tpage_uv1;
			do
			{
				words[-1] = baseClut;
				words[0] = baseTpage;
				polyIndex++;
				words += 6;
			}
			while (polyIndex < NewCarModel[i].numF3);
		}
		i++;
		modelIndex++;
		car++;
	}
	while (modelIndex < 4);

	if (GameLevel == 1)
	{
		SVECTOR *vlist = NewCarModel[1].vlist;
		damagedVertexWords = (short *)gCarDamModelPtr[1]->vertices;
		vertexIndex = gCarCleanModelPtr[1]->num_vertices - 1;
		if (gCarCleanModelPtr[1]->num_vertices != 0)
		{
			vz = damagedVertexWords + 2;
			for (j = 0; j < gCarCleanModelPtr[1]->num_vertices; j++)
			{
				vlist->vx += carDisplayOffset.vx;
				remaining = vertexIndex;
				vlist->vy += carDisplayOffset.vy;
				vertexIndex--;
				vlist->vz += carDisplayOffset.vz;
				vlist++;
				*damagedVertexWords += carDisplayOffset.vx;
				vz[0] += carDisplayOffset.vy;
				vz[1] += carDisplayOffset.vz;
				damagedVertexWords += 4;
				vz += 4;
			}
			(void)remaining;
		}
	}
}

// [0x3bdc8] [D]
void buildNewCarFromModel(CAR_MODEL *car, MODEL *model, int first, int paletted, int shiny)
{
	int pass;
	int polyIndex;
	unsigned char *polyBlock;
	int sourceIndex;
	int firstPalettedPage;
	unsigned char ptype;
	CAR_POLY *cp;
	int polyType;
	int triUv2;
	int quadUv2;
	int quadUv3;
	CAR_POLY *second;

	if (first != 0)
		whichCP = 0;
	if (model == 0)
	{
		car->numGT3 = 0;
		car->numGT4 = 0;
		car->numFT3 = 0;
		car->numFT4 = 0;
		car->numF3 = 0;
		car->numGT3ref = 0;
		car->numGT4ref = 0;
		return;
	}

	car->vlist = (SVECTOR *)(char *)(unsigned int)model->vertices;
	for (pass = 0; pass < 7; pass++)
	{
		CAR_POLY **list;
		int *count;

		switch (pass)
		{
		case 0: list = &car->pGT3; count = &car->numGT3; break;
		case 1: list = &car->pGT4; count = &car->numGT4; break;
		case 2: list = &car->pFT3; count = &car->numFT3; break;
		case 3: list = &car->pFT4; count = &car->numFT4; break;
		case 4: list = &car->pF3; count = &car->numF3; break;
		case 5: list = &car->pGT3ref; count = &car->numGT3ref; break;
		default: list = &car->pGT4ref; count = &car->numGT4ref; break;
		}
		*list = &carPolyBuffer[whichCP];
		polyBlock = (unsigned char *)model->poly_block;
		polyIndex = whichCP;
		firstPalettedPage = first_paletised_page;
		for (sourceIndex = 0; sourceIndex < model->num_polys; sourceIndex++)
		{
			ptype = *polyBlock;
			polyType = ptype & 0x1F;
			cp = &carPolyBuffer[polyIndex];
			switch (polyType)
			{
			case 0:							/* F3 */
				if (pass == 4)
				{
					cp->nindices = 0;
					cp->clut_uv0 = 0;
					cp->tpage_uv1 = 0;
					cp->uv3_uv2 = 0;
					cp->originalindex = sourceIndex;
					cp->vindices = polyBlock[1] + (polyBlock[2] << 8) + (polyBlock[3] << 16);
					polyIndex++;
				}
				break;
			case 1:							/* F4 (two triangles) */
				if (pass == 4)
				{
					cp->nindices = 0;
					cp->clut_uv0 = 0;
					cp->tpage_uv1 = 0;
					cp->uv3_uv2 = 0;
					cp->originalindex = sourceIndex;
					cp->vindices = polyBlock[4] + (polyBlock[5] << 8) + (polyBlock[6] << 16);
					second = cp + 1;
					second->nindices = 0;
					second->clut_uv0 = 0;
					second->tpage_uv1 = 0;
					second->uv3_uv2 = 0;
					second->originalindex = sourceIndex;
					second->vindices = polyBlock[4] + (polyBlock[6] << 8) + (polyBlock[7] << 16);
					polyIndex += 2;
				}
				break;
			case 20:						/* FT3 */
				if (pass == 2)
				{
					POLYFT3 *p = (POLYFT3 *)polyBlock;
					cp->nindices = 0;
					cp->vindices = p->v0 + (p->v1 << 8) + (p->v2 << 16);
					cp->clut_uv0 = (texture_cluts[p->texture_set][p->texture_id] << 16) | p->uv0;
					cp->tpage_uv1 = (texture_pages[p->texture_set] << 16) | p->uv1;
					triUv2 = p->uv2;
					polyIndex++;
					cp->originalindex = sourceIndex;
					cp->uv3_uv2 = triUv2;
				}
				break;
			case 21:						/* FT4 */
				if (pass == 3)
				{
					POLYFT4 *p = (POLYFT4 *)polyBlock;
					cp->nindices = 0;
					cp->vindices = p->v0 + (p->v1 << 8) + (p->v3 << 16) + (p->v2 << 24);
					cp->clut_uv0 = (texture_cluts[p->texture_set][p->texture_id] << 16) | p->uv0;
					cp->tpage_uv1 = (texture_pages[p->texture_set] << 16) | p->uv1;
					quadUv2 = p->uv2;
					quadUv3 = p->uv3;
					polyIndex++;
					cp->originalindex = sourceIndex;
					cp->uv3_uv2 = (quadUv2 << 16) | quadUv3;
				}
				break;
			case 22:						/* GT3 */
				if (pass == 0 && paletted != 0)
				{
					POLYGT3 *p = (POLYGT3 *)polyBlock;
					civ_clut[300 * (p->texture_set - firstPalettedPage) + 8 + 10 * p->texture_id] =
						texture_cluts[p->texture_set][p->texture_id];
					cp->vindices = p->v0 + (p->v1 << 8) + (p->v2 << 16);
					cp->nindices = p->n0 + (p->n1 << 8) + (p->n2 << 16);
					cp->clut_uv0 = ((20 * p->texture_id + 600 * (p->texture_set - firstPalettedPage)) << 14) | p->uv0;
					cp->tpage_uv1 = (texture_pages[p->texture_set] << 16) | p->uv1;
					triUv2 = p->uv2;
					polyIndex++;
					cp->originalindex = sourceIndex;
					cp->uv3_uv2 = triUv2;
				}
				else if ((shiny != 0 && pass == 5) || (shiny == 0 && pass == 2))
				{
					POLYGT3 *p = (POLYGT3 *)polyBlock;
					if (paletted == 0)
					{
						cp->vindices = p->v0 + (p->v1 << 8) + (p->v2 << 16);
						cp->nindices = p->n0 + (p->n1 << 8) + (p->n2 << 16);
						cp->clut_uv0 = (texture_cluts[p->texture_set][p->texture_id] << 16) | p->uv0;
						cp->tpage_uv1 = (texture_pages[p->texture_set] << 16) | p->uv1;
						triUv2 = p->uv2;
						polyIndex++;
						cp->originalindex = sourceIndex;
						cp->uv3_uv2 = triUv2;
					}
				}
				break;
			case 23:						/* GT4 */
				if (pass == 1 && paletted != 0)
				{
					POLYGT4 *p = (POLYGT4 *)polyBlock;
					civ_clut[300 * (p->texture_set - firstPalettedPage) + 8 + 10 * p->texture_id] =
						texture_cluts[p->texture_set][p->texture_id];
					cp->vindices = p->v0 + (p->v1 << 8) + (p->v3 << 16) + (p->v2 << 24);
					cp->nindices = p->n0 + (p->n1 << 8) + (p->n3 << 16) + (p->n2 << 24);
					cp->clut_uv0 = ((20 * p->texture_id + 600 * (p->texture_set - firstPalettedPage)) << 14) | p->uv0;
					cp->tpage_uv1 = (texture_pages[p->texture_set] << 16) | p->uv1;
					quadUv2 = p->uv2;
					quadUv3 = p->uv3;
					polyIndex++;
					cp->originalindex = sourceIndex;
					cp->uv3_uv2 = (quadUv2 << 16) | quadUv3;
				}
				else if ((shiny != 0 && pass == 6) || (shiny == 0 && pass == 3))
				{
					POLYGT4 *p = (POLYGT4 *)polyBlock;
					if (paletted == 0)
					{
						cp->vindices = p->v0 + (p->v1 << 8) + (p->v3 << 16) + (p->v2 << 24);
						cp->nindices = p->n0 + (p->n1 << 8) + (p->n3 << 16) + (p->n2 << 24);
						cp->clut_uv0 = (texture_cluts[p->texture_set][p->texture_id] << 16) | p->uv0;
						cp->tpage_uv1 = (texture_pages[p->texture_set] << 16) | p->uv1;
						quadUv2 = p->uv2;
						quadUv3 = p->uv3;
						polyIndex++;
						cp->originalindex = sourceIndex;
						cp->uv3_uv2 = (quadUv2 << 16) | quadUv3;
					}
				}
				break;
			}
			polyBlock += PolySizes[polyType];
			if (polyIndex >= 666)
				break;
		}
		*count = polyIndex - whichCP;
		whichCP = polyIndex;
	}
}

// [0x3c6cc] [D]
int MangleWheelModels(void)
{
	int i;
	MODEL *model;
	unsigned char *poly_block;
	int result;

	for (i = 0; i < 3; i++)
	{
		int v;
		model = (i == 1) ? gCleanWheelModelPtr : (i >= 2 ? gDamWheelModelPtr : gFastWheelModelPtr);
		poly_block = (unsigned char *)model->poly_block;
		/* NOTE: the 20-byte records are shuffled in place by the original. */
		v = *(int *)(poly_block + 44);
		*(int *)(poly_block + 44) = *(int *)(poly_block + 40);
		*(int *)(poly_block + 40) = v;
		v = *(int *)(poly_block + 64);
		*(int *)(poly_block + 64) = *(int *)(poly_block + 56);
		*(int *)(poly_block + 56) = v;
		v = *(int *)(poly_block + 84);
		*(int *)(poly_block + 84) = *(int *)(poly_block + 76);
		*(int *)(poly_block + 76) = v;
		v = *(int *)(poly_block + 124);
		*(int *)(poly_block + 124) = *(int *)(poly_block + 116);
		*(int *)(poly_block + 116) = v;
		poly_block[44] = 16;
		poly_block[45] = 17;
		poly_block[46] = 23;
		poly_block[47] = 22;
		poly_block[64] = 21;
		poly_block[65] = 20;
		poly_block[66] = 19;
		poly_block[67] = 18;
		poly_block[0] = (poly_block[8] >> 1) + (poly_block[12] >> 1);
		poly_block[48] = poly_block[0];
		poly_block[50] = poly_block[0];
		poly_block[52] = poly_block[0];
		poly_block[54] = poly_block[0];
		poly_block[68] = poly_block[0];
		poly_block[70] = poly_block[0];
		poly_block[72] = poly_block[0];
		poly_block[74] = poly_block[0];
		poly_block[1] = (poly_block[9] >> 1) + (poly_block[13] >> 1);
		poly_block[49] = poly_block[1];
		poly_block[51] = poly_block[1];
		poly_block[53] = poly_block[1];
		poly_block[55] = poly_block[1];
		poly_block[69] = poly_block[1];
		poly_block[71] = poly_block[1];
		poly_block[73] = poly_block[1];
		poly_block[75] = poly_block[1];
		model->num_polys = 4;
		for (v = 0; v < 2; v++)
		{
			unsigned char t = poly_block[8];
			poly_block[8] = poly_block[10];
			poly_block[10] = poly_block[12];
			poly_block[12] = poly_block[14];
			poly_block[14] = t;
			poly_block += 20;
		}
	}
	result = 3;
	if (GameLevel == 3)
	{
		gFastWheelModelPtr = gCleanWheelModelPtr;
		return (int)gCleanWheelModelPtr;
	}
	return result;
}

// [0x3df94] [D]
void plotCarPolyFT3(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny)
{
	POLY_FT3 *prim;
	int *ot;
	unsigned int rgb;
	unsigned short *paletteClut;
	int remaining;
	unsigned char *normalUv;
	SVECTOR *v0;
	SVECTOR *v1;
	SVECTOR *v2;
	int clutUv0;
	int tpageUv1;
	int uv3Uv2;
	int damage;
	int depth;
	int shine;
	int nindices;
	unsigned int oldTag;
	int *otEntry;
	int clipResult;

	prim = (POLY_FT3 *)pg->primptr;
	ot = pg->ot;
	rgb = pg->intensity | 0x24000000;
	if (palette == 1)
		paletteClut = pg->pciv_clut + 8;
	else
		paletteClut = &pg->pciv_clut[2 * palette - 4];
	remaining = numTris;
	normalUv = (unsigned char *)scratchpad.raw + 0x38;	/* NOTE: model.lighting */
	for (; remaining > 0; remaining--, src++)
	{
		v0 = &vlist[src->vindices];
		v1 = &vlist[(src->vindices >> 5) & 0x7F8];
		v2 = &vlist[(src->vindices >> 13) & 0x7F8];
		gte_ldv3(v2, v1, v0);
		gte_rtpt();
		clutUv0 = src->clut_uv0;
		tpageUv1 = src->tpage_uv1;
		uv3Uv2 = src->uv3_uv2;
		if (palette != 0)
			clutUv0 |= paletteClut[2 * (clutUv0 >> 16)] << 16;
		gte_nclip();
		damage = pg->damageLevel[src->originalindex];
		if (damage != 0)
		{
			clutUv0 += damage;
			tpageUv1 += damage;
			uv3Uv2 += damage;
		}
		gte_stopz(&clipResult);
		gte_avsz3();
		depth = gte_otz();
		if (src->vindices >= 0)
		{
			otEntry = &ot[depth >> 1];
			if (shiny != 0)
			{
				gte_stsxy0(&prim->u0);
				gte_stsxy1(&prim->u1);
				gte_stsxy2(&prim->u2);
				shine = pg->shineyTable[src->originalindex];
				prim->r0 = (shine << 16) | (shine << 8) | 0x26000000 | shine;
				nindices = src->nindices;
				prim->u0 = normalUv[2 * nindices] | pg->ShineyClutASL16;
				prim->u1 = normalUv[(nindices >> 7) & 0x1FE] | pg->ShineyTPageASL16;
				prim->u2 = normalUv[(nindices >> 15) & 0x1FE];
				prim->tag = *otEntry | 0x7000000;
				*otEntry = (int)prim;
				prim++;
			}
			prim->r0 = rgb;
			prim->u0 = clutUv0;
			oldTag = *otEntry;
			prim->u1 = tpageUv1;
			prim->u2 = uv3Uv2;
			prim->tag = oldTag | 0x7000000;
			if (pg->ghost == 0)
				*otEntry = (int)prim;
			prim++;
		}
	}
	pg->primptr = (unsigned char *)prim;
}

// [0x3e244] [D]
void plotCarPolyFT4(int numTris, CAR_POLY *src, SVECTOR *vlist, plotCarGlobals *pg, int palette, int shiny)
{
	POLY_FT4 *prim;
	int *ot;
	unsigned int rgb;
	unsigned short *paletteClut;
	unsigned char *normalUv;
	int vindices;
	SVECTOR *v0;
	SVECTOR *v1;
	SVECTOR *v2;
	SVECTOR *v3;
	int clutUv0;
	int tpageUv1;
	unsigned int uv3Uv2;
	int clipResult;
	int damage;
	int depth;
	int *otEntry;
	int shine;
	int nindices;
	int normalUv1;
	unsigned int shinyTPage;
	unsigned int oldTag;
	int ghost;

	prim = (POLY_FT4 *)pg->primptr;
	ot = pg->ot;
	rgb = pg->intensity | 0x2C000000;
	if (palette == 1)
		paletteClut = pg->pciv_clut + 8;
	else
		paletteClut = &pg->pciv_clut[2 * palette - 4];
	if (palette == 0)
		paletteClut = 0;
	normalUv = (unsigned char *)scratchpad.raw + 0x38;	/* NOTE: model.lighting */
	if (numTris <= 0)
	{
		pg->primptr = (unsigned char *)prim;
		return;
	}

	vindices = src->vindices;
	v0 = &vlist[vindices];
	do
	{
		v1 = &vlist[(vindices >> 5) & 0x7F8];
		v2 = &vlist[(vindices >> 13) & 0x7F8];
		v3 = &vlist[(vindices >> 21) & 0x7F8];
		gte_ldv3(v3, v2, v1);
		gte_rtpt();
		vindices = src[1].vindices;
		clutUv0 = src->clut_uv0;
		tpageUv1 = src->tpage_uv1;
		v0 = &vlist[vindices];
		uv3Uv2 = src->uv3_uv2;
		gte_nclip();
		clipResult = 0;
		if (shiny != 0)
		{
			gte_stsxy0(&prim->u0);
			gte_stsxy1(&prim->u1);
			gte_stsxy2(&prim->u2);
		}
		if (clipResult >= 0)
		{
			gte_ldv0(v0);
			gte_rtps();
			if (paletteClut != 0)
				clutUv0 = src->clut_uv0 | (paletteClut[2 * (src->clut_uv0 >> 16)] << 16);
			damage = pg->damageLevel[src->originalindex];
			if (damage != 0)
			{
				clutUv0 += damage;
				tpageUv1 += damage;
				uv3Uv2 += 65537 * damage;
			}
			gte_avsz4();
			depth = gte_otz();
			otEntry = &ot[depth >> 1];
			if (shiny != 0)
			{
				shine = pg->shineyTable[src->originalindex];
				prim->r0 = (shine << 16) | (shine << 8) | 0x2E000000 | shine;
				nindices = src->nindices;
				normalUv1 = normalUv[(nindices >> 7) & 0x1FE];
				shinyTPage = pg->ShineyTPageASL16;
				prim->u0 = normalUv[2 * nindices] | pg->ShineyClutASL16;
				prim->u1 = normalUv1 | shinyTPage;
				prim->u2 = normalUv[(nindices >> 15) & 0x1FE];
				prim->u3 = normalUv[2 * (nindices >> 24)];
				prim->tag = *otEntry | 0x9000000;
				*otEntry = (int)prim;
				prim++;
			}
			oldTag = *otEntry | 0x9000000;
			prim->r0 = rgb;
			prim->u0 = clutUv0;
			prim->u1 = tpageUv1;
			ghost = pg->ghost;
			prim->u2 = uv3Uv2;
			prim->u3 = uv3Uv2 >> 16;
			prim->tag = oldTag;
			if (ghost == 0)
				*otEntry = (int)prim;
			prim++;
		}
		numTris--;
		src++;
	}
	while (numTris > 0);
	pg->primptr = (unsigned char *)prim;
}

// [0x3eae0] [D]
void ResetPlayerDenting(void)
{
	CreateDentableCar(0, 0);
	ResetHubcaps();
}

// [0x3ed58] [D]
HUBCAP *ResetHubcaps(void)
{
	gHubcap.Present[0] = 1;
	gHubcap.Present[1] = 1;
	gHubcap.Present[2] = 1;
	gHubcap.Present[3] = 1;
	return &gHubcap;
}

// [0x52620] [D]
void InitCarCosmetics(void)
{
	int base;
	CAR_COSMETICS *dst;
	int i;
	unsigned char *src;

	switch (GameLevel)
	{
	case 1: base = 8; break;
	case 2: base = 16; break;
	case 3: base = 24; break;
	case 5: base = 32; break;
	case 7: base = 40; break;
	default: base = 0; break;
	}

	src = (unsigned char *)&player_car_cosmetics[gPlayerCarModelType + base];
	dst = car_cosmetics;
	for (i = 0; i < 25; i++)
	{
		dst->headLight.vx = *src;
		src += 4;
		dst++;
	}

	src = (unsigned char *)&player_car_cosmetics[base + 5];
	dst = &car_cosmetics[1];
	for (i = 0; i < 25; i++)
	{
		dst->headLight.vx = *(short *)src;
		src += 4;
		dst++;
	}

	src = (unsigned char *)&player_car_cosmetics[base + 6];
	dst = &car_cosmetics[2];
	for (i = 0; i < 25; i++)
	{
		dst->headLight.vx = *(short *)src;
		src += 4;
		dst++;
	}

	src = (unsigned char *)&player_car_cosmetics[base + 7];
	dst = &car_cosmetics[3];
	for (i = 0; i < 25; i++)
	{
		dst->headLight.vx = *(short *)src;
		src += 4;
		dst++;
	}

	UpdateWheelPoints();
}
