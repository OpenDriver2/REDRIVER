#include "driver.h"
/* IDA folder: GAME\DENTING.C, addresses 0x3E540-0x3F2C4.
   Driver 1 PSX - car denting, damage zones and hubcaps.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* NOTE: no shared game-struct header may be edited here; these are file-local
   layouts with the verified IDA offsets (CAR_DATA 0x18C, HUBCAP 184,
   SVECTOR 8, DENTUVS 1, DENT_ZONE_VERTS 300, DENT_ZONE_POLYS 420).
   See psx/agents_game1/report.md. */







typedef unsigned char DENT_ZONE_VERTS[6][50];
typedef unsigned char DENT_ZONE_POLYS[6][70];

/* Data in address order. */
int gHubcapTime;						/* 0x973dc */
VECTOR ShadowPos;						/* 0xb6e84 */
HUBCAP gHubcap;							/* 0xb700c */

/* Other globals used here. */
extern SVECTOR hubcapSpinAngles;
extern DENT_ZONE_VERTS **DentingCarZoneVerts;
extern DENT_ZONE_POLYS **DentingCarZonePolys;
extern DENT_ZONE_VERTS **DentingPlayerZoneVerts;
extern DENT_ZONE_POLYS **DentingPlayerZonePolys;

/* Called externals. */
extern void nullsub_2(void);
extern void RoundShadow(VECTOR *position, CVECTOR *colour, short size);

// [0x3e540] [D]
void InitialiseDenting(void)
{
	DENTUVS *uv;
	int index;
	MODEL **lowModel;
	int model;
	int i;

	if (gInMotel == 1)
		return;

	uv = &gTempLDCarUVDump[1][0];
	index = 50;
	lowModel = &gCarLowModelPtr[1];
	gPlayerCarDamageZoneVerts = DentingPlayerZoneVerts[GameLevel];
	gCarDamageZoneVerts = DentingCarZoneVerts[GameLevel];		/* NOTE: Hex-Rays prints [0][0] of the table */
	gCarDamageZonePolys = DentingCarZonePolys[GameLevel];		/* NOTE: Hex-Rays prints [0][0] of the table */
	gPlayerCarDamageZonePolys = DentingPlayerZonePolys[GameLevel];
	model = 1;
	while ((char *)uv < (char *)&ShadowPos)
	{
		i = 0;
		if ((*lowModel)->num_polys != 0)
		{
			do
			{
				gTempLDCarUVDump[0][index + i].u3 = 0;
				i++;
			}
			while (i < gCarLowModelPtr[model]->num_polys);
		}
		uv += 50;
		index += 50;
		lowModel++;
		model++;
		nullsub_2();
	}
	CreateDentableCar(0, 0);
	InitHubcap();
}

// [0x3e6a0] [D]
void DentCar(int id)
{
	SVECTOR *vert;
	int maxDamage;
	int model;
	MODEL *damModel;
	MODEL *cleanModel;
	MODEL *pMod;
	int i;
	SVECTOR *tempVert;
	int zone;
	unsigned char *zoneVerts;
	int j;
	unsigned char index;
	int damageLevel;
	int m;
	int polyZone;
	int level;
	unsigned char polyIndex;
	SVECTOR *cleanVert;
	SVECTOR *damVert;
	DENTUVS *uvs;
	int n;

	vert = gTempCarVertDump[id];
	maxDamage = 0;
	if (id != 0)
	{
		model = civilian_ai_data[id - 1].model;
		damModel = gCarDamModelPtr[model];
		cleanModel = gCarCleanModelPtr[model];
	}
	else
	{
		model = gPlayerCarModelType;
		damModel = gCarDamModelPtr[0];
		cleanModel = gCarCleanModelPtr[0];
	}

	pMod = (id != 0) ? gCarCleanModelPtr[model] : gCarCleanModelPtr[0];
	for (i = 0; i < pMod->num_vertices; i++)
	{
		vert->pad = 0;
		vert++;
	}

	tempVert = gTempCarVertDump[id];
	for (zone = 0; zone < 6; zone++)
	{
		damageLevel = car_data[id].damage[zone];
		if (maxDamage < damageLevel)
			maxDamage = damageLevel;
		for (j = 0; j < 50; j++)
		{
			if (id == 0)
				zoneVerts = &((unsigned char *)gPlayerCarDamageZoneVerts)[300 * model + zone * 50 + j];
			else
				zoneVerts = &gCarDamageZoneVerts[model][zone][j];
			index = *zoneVerts;
			if (index == 255)
				break;
			if (tempVert[index].pad != 0)
				tempVert[index].pad = (tempVert[index].pad + damageLevel) >> 1;
			else
				tempVert[index].pad = damageLevel;
		}
	}

	cleanVert = (SVECTOR *)cleanModel->vertices;
	damVert = (SVECTOR *)damModel->vertices;
	for (i = 0; i < pMod->num_vertices; i++)
	{
		int factor = tempVert->pad;
		tempVert->vx = cleanVert->vx + (((damVert->vx - cleanVert->vx) * factor) >> 12);
		tempVert->vy = cleanVert->vy + (((damVert->vy - cleanVert->vy) * factor) >> 12);
		tempVert->vz = cleanVert->vz + (((damVert->vz - cleanVert->vz) * factor) >> 12);
		damVert = (SVECTOR *)((char *)damVert + 16);
		cleanVert = (SVECTOR *)((char *)cleanVert + 16);
		tempVert++;
	}

	/* NOTE: the IDA expression &drawCarMat[22].t[1] + 0x96*id + 2 is the
	   gTempHDCarUVDump[id - 1] block (150 bytes per car). */
	uvs = (id != 0) ? gTempHDCarUVDump[id - 1] : gTempPlayerCarUVDump;
	for (i = 0; i < pMod->num_polys; i++)
		uvs[i].u3 = 0;

	(void)maxDamage;

	for (polyZone = 0; polyZone < 6; polyZone++)
	{
		level = car_data[id].damage[polyZone] >> 10;
		for (m = 0; m < 70; m++)
		{
			if (id != 0)
				polyIndex = gCarDamageZonePolys[model][polyZone][m];
			else
				polyIndex = gPlayerCarDamageZonePolys[model][polyZone][m];
			if (polyIndex == 255)
				break;
			uvs[polyIndex].u3 += level;
			if (id != 0)
			{
				if ((unsigned char)uvs[polyIndex].u3 >= 2)
					uvs[polyIndex].u3 = 1;
			}
			else if ((unsigned char)uvs[polyIndex].u3 >= 4)
			{
				uvs[polyIndex].u3 = 3;
			}
		}
	}

	for (n = 0; n < pMod->num_polys; n++)
	{
		uvs[n].u3 = (id != 0) ? uvs[n].u3 << 7 : uvs[n].u3 << 6;
	}
}

// [0x3eb0c] [D]
void CreateDentableCar(int id, int model)
{
	MODEL *src;
	short *vertices;
	int i;
	SVECTOR *dst;
	DENTUVS *uvs;
	int n;

	if (model >= 0x11)
		return;

	src = gCarCleanModelPtr[model];
	vertices = (short *)src->vertices;
	i = src->num_vertices - 1;
	dst = gTempCarVertDump[id];
	if (src->num_vertices != 0)
	{
		do
		{
			dst->vx = vertices[0];
			dst->vy = vertices[1];
			dst->vz = vertices[2];
			vertices += 4;
			i--;
			dst++;
		}
		while (i != -1);
	}

	uvs = (id != 0) ? gTempHDCarUVDump[id - 1] : gTempPlayerCarUVDump;
	for (n = 0; n < src->num_polys; n++)
		uvs[n].u3 = 0;

	nullsub_2();

	/* NOTE: Hex-Rays indexes damage[] through where.m[2][2] + 69 shorts;
	   the assembly stores at 0x114..0x128, i.e. damage[0..5]. */
	for (i = 0; i < 6; i++)
		car_data[id].damage[i] = 0;
	car_data[id].totalDamage = 0;
}

// [0x3eccc] [D]
void nullsub_2(void)
{
}

// [0x3ecd4] [D]
HUBCAP *InitHubcap(void)
{
	gHubcapTime = Random(1) & 0x7FF;
	gHubcap.Present[3] = 1;
	gHubcap.Present[2] = 1;
	gHubcap.Present[1] = 1;
	gHubcap.Present[0] = 1;
	gHubcap.Offset[0].vx = 205;
	gHubcap.Offset[1].vx = 205;
	gHubcap.Offset[0].vy = 20;
	gHubcap.Offset[0].vz = 290;
	gHubcap.Offset[1].vy = 20;
	gHubcap.Offset[1].vz = -275;
	gHubcap.Offset[2].vx = -205;
	gHubcap.Offset[2].vy = 20;
	gHubcap.Offset[2].vz = 290;
	gHubcap.Offset[3].vx = -205;
	gHubcap.Offset[3].vy = 20;
	gHubcap.Offset[3].vz = -275;
	return &gHubcap;
}

// [0x3ed78] [D]
void LoseHubcap(int hubcap)
{
	SVECTOR angles;
	int *fields;

	angles = hubcapSpinAngles;
	if (car_data[0].wheel_speed < 0)
		return;

	if (gHubcap.Present[hubcap] != 0)
	{
		fields = &gHubcap.Present[4 * hubcap];
		gHubcap.Present[hubcap] = 0;
		gHubcap.Position = gHubcap.Offset[hubcap];

		SetRotMatrix(drawCarMat);
		MatrixRotate(&gHubcap.Position);

		gHubcap.Position.vx += car_data[0].location.vx;
		gHubcap.Position.vy -= car_data[0].location.vy;
		gHubcap.Position.vz += car_data[0].location.vz;

		gHubcap.Orientation = drawCarMat[0];
		Calc_Object_MatrixYZX(&gHubcap.LocalOrientation, &angles);
		/* NOTE: the comparison is unsigned in the assembly (sltiu). */
		if ((unsigned)(hubcap - 2) < 2)
		{
			gHubcap.Orientation.m[0][0] = -gHubcap.Orientation.m[0][0];
			gHubcap.Orientation.m[1][0] = -gHubcap.Orientation.m[1][0];
			gHubcap.Orientation.m[2][0] = -gHubcap.Orientation.m[2][0];
			gHubcap.Orientation.m[0][2] = -gHubcap.Orientation.m[0][2];
			gHubcap.Orientation.m[1][2] = -gHubcap.Orientation.m[1][2];
			gHubcap.Orientation.m[2][2] = -gHubcap.Orientation.m[2][2];
		}
		gHubcap.Direction.vx = (car_data[0].st.v[11] >> 12) * fields[6] / 4096 + (car_data[0].st.v[7] >> 12);
		gHubcap.Direction.vy = car_data[0].st.v[8] >> 12;
		gHubcap.Direction.vz = -(car_data[0].st.v[11] >> 12) * fields[4] / 4096 + (car_data[0].st.v[9] >> 12);
		/* NOTE: Hex-Rays leaves Direction.pad uninitialised here; use zero. */
		gHubcap.Direction.pad = 0;
		gHubcap.Duration = 100;
	}
}

// [0x3f01c] [D]
void MoveHubcap(void)
{
	int groundY;
	int spin;
	VECTOR Position;
	MATRIX m2;
	CVECTOR colour[24];					/* NOTE: only colour[0] is initialised by the original */

	colour[0] = hubcapShadowColour;
	if (pauseflag == 0 && gHubcapTime > 0)
		gHubcapTime--;
	if (gHubcap.Duration > 0 || gHubcapTime != 0)
	{
		if (pauseflag == 0)
		{
			gHubcap.Duration--;
			if (gHubcap.Duration > 0)
			{
				gHubcap.Position.vx += gHubcap.Direction.vx;
				gHubcap.Position.vy += gHubcap.Direction.vy;
				gHubcap.Position.vz += gHubcap.Direction.vz;
				RotMatrixX(&gHubcap.LocalOrientation, -220);
				gHubcap.Direction.vy += 5;
				groundY = -MapHeight(&gHubcap.Position) - 60;
				if (gHubcap.Position.vy >= groundY)
				{
					gHubcap.Position.vy = groundY;
					gHubcap.Direction.vy /= -2;
				}
			}
		}
		if (gHubcap.Duration > 0)
		{
			MulMatrix0(&gHubcap.Orientation, &gHubcap.LocalOrientation, &m2);
			Position.vx = gHubcap.Position.vx - camera_position.vx;
			Position.vy = gHubcap.Position.vy - camera_position.vy;
			Position.vz = gHubcap.Position.vz - camera_position.vz;
			ShadowPos.vx = gHubcap.Position.vx - camera_position.vx;
			ShadowPos.vz = gHubcap.Position.vz - camera_position.vz;
			ShadowPos.vy = -MapHeight(&gHubcap.Position) - camera_position.vy;
			SetRotMatrix(&inv_camera_matrix);
			MatrixRotate(&Position);
			RenderModel(gHubcapModelPtr, &m2, &Position, 0);
			RoundShadow(&ShadowPos, colour, 65);
		}
	}
	else
	{
		spin = car_data[0].st.v[10] + car_data[0].st.v[11] + car_data[0].st.v[12];
		if (spin >= -1000000)
		{
			if (spin <= 1000000)
				return;
			LoseHubcap(Random(4) & 1);
			spin = 5;
		}
		else
		{
			LoseHubcap((Random(2) & 1) | 2);
			spin = 3;
		}
		gHubcapTime = Random(spin) & 0x417;
	}
}
