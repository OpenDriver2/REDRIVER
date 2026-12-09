#include "driver.h"
/* IDA folder: GAME\DENTING.C, addresses 0x3E540-0x3F2C4.
   Driver 1 PSX - car denting, damage zones and hubcaps.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. Written close to REDRIVER2 denting.c. */

#include "../dr_types.h"
// [A] psx-pc: #include "../stubs.h" - not in psx-pc (the PsyCross host build only)

#define NUM_DAMAGE_ZONES		6
#define MAX_DAMAGE_ZONE_VERTS	50
#define MAX_DAMAGE_ZONE_POLYS	70


/* The zone tables per level: all point into the denting overlay (DT?.BIN, game/system.h). */
#ifdef PSX
DENT_ZONE_VERTS *DentingPlayerZoneVerts[8] = {
	PlayerCarZoneVerts, PlayerCarZoneVerts, PlayerCarZoneVerts, PlayerCarZoneVerts,
	PlayerCarZoneVerts, PlayerCarZoneVerts, PlayerCarZoneVerts, PlayerCarZoneVerts };	/* 0x8a6bc */
DENT_ZONE_VERTS *DentingCarZoneVerts[8] = {
	CarZoneVerts, CarZoneVerts, CarZoneVerts, CarZoneVerts,
	CarZoneVerts, CarZoneVerts, CarZoneVerts, CarZoneVerts };							/* 0x8a6dc */
DENT_ZONE_POLYS *DentingPlayerZonePolys[8] = {
	PlayerCarZonePolys, PlayerCarZonePolys, PlayerCarZonePolys, PlayerCarZonePolys,
	PlayerCarZonePolys, PlayerCarZonePolys, PlayerCarZonePolys, PlayerCarZonePolys };	/* 0x8a6fc */
DENT_ZONE_POLYS *DentingCarZonePolys[8] = {
	CarZonePolys, CarZonePolys, CarZonePolys, CarZonePolys,
	CarZonePolys, CarZonePolys, CarZonePolys, CarZonePolys };							/* 0x8a71c */
#else
// NOTE: [A] the overlay is a runtime buffer on the PC; InitialiseDenting fills the tables.
DENT_ZONE_VERTS *DentingPlayerZoneVerts[8];		/* 0x8a6bc */
DENT_ZONE_VERTS *DentingCarZoneVerts[8];		/* 0x8a6dc */
DENT_ZONE_POLYS *DentingPlayerZonePolys[8];		/* 0x8a6fc */
DENT_ZONE_POLYS *DentingCarZonePolys[8];		/* 0x8a71c */
#endif

/* the spin of a lost hubcap; LoseHubcap copies 16 bytes, the words after it are not used */
static SVECTOR hubcapSpinAngles = { 0, 0, 10, 0 };	/* 0x96A8C */
static int hubcap_unused_96A94 = 0x0C000000;		/* 0x96A94 */
static int hubcap_unused_96A98;						/* 0x96A98 */
static CVECTOR hubcapShadowColour = { 72, 72, 72, 0 };	/* 0x96A9C */
/* NOTE: 0x96AA0 is never read; placed after hubcapShadowColour (guess). */
static int denting_unused_96AA0 = 4096;				/* 0x96AA0 */
DENT_ZONE_POLYS *gCarDamageZonePolys;				/* 0x973D0 */
DENT_ZONE_POLYS *gPlayerCarDamageZonePolys;			/* 0x973D4 */
int gHubcapTime;									/* 0x973DC */
DENT_ZONE_VERTS *gCarDamageZoneVerts;				/* 0x973E0 */
DENT_ZONE_VERTS *gPlayerCarDamageZoneVerts;			/* 0x973E4 */
IMATRIX drawCarMat[25];								/* 0xAF6A0 */
DENTUVS gTempPlayerCarUVDump[260];					/* 0xB08B8 */
SVECTOR gTempCarVertDump[25][128];					/* 0xB09BC */
IVECTOR ShadowPos;									/* 0xB6E84 */
HUBCAP gHubcap;										/* 0xB700C */

// [0x3E540] [D] [A]
// NOTE: D1 has the zone tables in the denting overlay (DentingCarZoneVerts ... per level) and
// clears the low detail damage of the three other models. The original walks
// gTempLDCarUVDump[1..3] up to &ShadowPos (the next variable); nullsub_2 is called once per model.
// NOTE: [A] on the PC the per level tables are filled here first (static initializers on PSX).
void InitialiseDenting(void)
{
	int model;
	int i;

#ifndef PSX
	for (i = 0; i < 8; i++)
	{
		DentingPlayerZoneVerts[i] = PlayerCarZoneVerts;
		DentingCarZoneVerts[i] = CarZoneVerts;
		DentingPlayerZonePolys[i] = PlayerCarZonePolys;
		DentingCarZonePolys[i] = CarZonePolys;
	}
#endif

	if (gInMotel == 1)
		return;

	gPlayerCarDamageZoneVerts = DentingPlayerZoneVerts[GameLevel];
	gCarDamageZoneVerts = DentingCarZoneVerts[GameLevel];
	gCarDamageZonePolys = DentingCarZonePolys[GameLevel];
	gPlayerCarDamageZonePolys = DentingPlayerZonePolys[GameLevel];

	for (model = 1; model < 4; model++)
	{
		for (i = 0; i < gCarLowModelPtr[model]->num_polys; i++)
			gTempLDCarUVDump[model][i].u3 = 0;

		nullsub_2();
	}

	CreateDentableCar(0, 0);
	InitHubcap();
}

// [0x3E6A0] [D]
// NOTE: D1 takes the car id (0 = player, else civilian_ai_data[id - 1].model). The vertex damage
// is kept in gTempCarVertDump[id][].pad (D2: a local tempDamage) and averaged instead of adding
// the half. Damage levels: civilian cars 0..1 << 7 in gTempHDCarUVDump[id - 1], the player car
// 0..3 << 6 in gTempPlayerCarUVDump; there is no damage level table.
void DentCar(int id)
{
	int Zone;
	int Damage;
	int MaxDamage;
	int model;
	int VertNo;
	int Poly;
	u_char *DamPtr;
	DENTUVS *dentptr;
	DENTUVS *uvs;
	SVECTOR *tempVert;
	SVECTOR *CleanVertPtr;
	SVECTOR *DamVertPtr;
	MODEL *pCleanModel;
	MODEL *pDamModel;

	MaxDamage = 0;

	if (id != 0)
	{
		model = civilian_ai_data[id - 1].model;
		pDamModel = gCarDamModelPtr[model];
		pCleanModel = gCarCleanModelPtr[model];
	}
	else
	{
		model = gPlayerCarModelType;
		pDamModel = gCarDamModelPtr[0];
		pCleanModel = gCarCleanModelPtr[0];
	}

	DamVertPtr = (SVECTOR *)pDamModel->vertices;
	CleanVertPtr = (SVECTOR *)pCleanModel->vertices;

	// collect vertices from zones
	tempVert = gTempCarVertDump[id];

	for (VertNo = 0; VertNo < pCleanModel->num_vertices; VertNo++)
		tempVert[VertNo].pad = 0;

	for (Zone = 0; Zone < NUM_DAMAGE_ZONES; Zone++)
	{
		Damage = car_data[id].damage[Zone];

		if (Damage > MaxDamage)
			MaxDamage = Damage;

		for (VertNo = 0; VertNo < MAX_DAMAGE_ZONE_VERTS; VertNo++)
		{
			if (id == 0)
				DamPtr = &gPlayerCarDamageZoneVerts[model][Zone][VertNo];
			else
				DamPtr = &gCarDamageZoneVerts[model][Zone][VertNo];

			if (*DamPtr == 0xFF)
				break;

			if (tempVert[*DamPtr].pad == 0)
				tempVert[*DamPtr].pad = Damage;
			else
				tempVert[*DamPtr].pad = (tempVert[*DamPtr].pad + Damage) >> 1;
		}
	}

	// update vertices positon
	for (VertNo = 0; VertNo < pCleanModel->num_vertices; VertNo++)
	{
		tempVert->vx = CleanVertPtr->vx + FIXEDH((DamVertPtr->vx - CleanVertPtr->vx) * tempVert->pad);
		tempVert->vy = CleanVertPtr->vy + FIXEDH((DamVertPtr->vy - CleanVertPtr->vy) * tempVert->pad);
		tempVert->vz = CleanVertPtr->vz + FIXEDH((DamVertPtr->vz - CleanVertPtr->vz) * tempVert->pad);

		DamVertPtr++;
		CleanVertPtr++;
		tempVert++;
	}

	// update polygon UVs
	if (id != 0)
		uvs = gTempHDCarUVDump[id - 1];
	else
		uvs = gTempPlayerCarUVDump;

	// reset UV coordinates
	for (Poly = 0; Poly < pCleanModel->num_polys; Poly++)
		uvs[Poly].u3 = 0;

	for (Zone = 0; Zone < NUM_DAMAGE_ZONES; Zone++)
	{
		Damage = car_data[id].damage[Zone] >> 10;

		for (Poly = 0; Poly < MAX_DAMAGE_ZONE_POLYS; Poly++)
		{
			if (id != 0)
				DamPtr = &gCarDamageZonePolys[model][Zone][Poly];
			else
				DamPtr = &gPlayerCarDamageZonePolys[model][Zone][Poly];

			if (*DamPtr == 0xFF)
				break;

			dentptr = uvs + *DamPtr;

			// add a damage level
			dentptr->u3 += Damage;

			// clamp level
			if (id != 0)
			{
				if ((u_char)dentptr->u3 >= 2)
					dentptr->u3 = 1;
			}
			else if ((u_char)dentptr->u3 >= 4)
			{
				dentptr->u3 = 3;
			}
		}
	}

	// the UV offset of the damaged texture
	dentptr = uvs;

	for (Poly = 0; Poly < pCleanModel->num_polys; Poly++)
	{
		if (id != 0)
			dentptr->u3 <<= 7;
		else
			dentptr->u3 <<= 6;

		dentptr++;
	}
}

// [0x3EAE0] [D]
void ResetPlayerDenting(void)
{
	CreateDentableCar(0, 0);
	ResetHubcaps();
}

// [0x3EB0C] [D]
// NOTE: D1 takes the car id and the model; it clears the HD damage (the player's own dump for
// id 0) and always resets the damage. The vertex copy keeps the old pad (damage) halfwords.
void CreateDentableCar(int id, int model)
{
	MODEL *srcModel;
	SVECTOR *dst;
	SVECTOR *src;
	DENTUVS *uvs;
	int count;
	int vcount;

	if ((u_int)model > 16)
		return;

	srcModel = gCarCleanModelPtr[model];

	src = (SVECTOR *)srcModel->vertices;
	dst = gTempCarVertDump[id];
	vcount = srcModel->num_vertices;

	while (--vcount != -1)
	{
		dst->vx = src->vx;
		dst->vy = src->vy;
		dst->vz = src->vz;

		dst++;
		src++;
	}

	if (id != 0)
		uvs = gTempHDCarUVDump[id - 1];
	else
		uvs = gTempPlayerCarUVDump;

	for (count = 0; count < gCarCleanModelPtr[model]->num_polys; count++)
		uvs[count].u3 = 0;

	nullsub_2();

	for (count = 0; count < NUM_DAMAGE_ZONES; count++)
		car_data[id].damage[count] = 0;

	car_data[id].totalDamage = 0;
}

// [0x3ECCC] [D]
void nullsub_2(void)
{
}

// [0x3ECD4] [D]
// NOTE: D1 keeps the player's hubcaps in gHubcap (Present, Offset per wheel); the return value is
// a leftover register.
HUBCAP *InitHubcap(void)
{
	gHubcapTime = Random(1) & 0x7ff;

	gHubcap.Present[3] = 1;
	gHubcap.Present[2] = 1;
	gHubcap.Present[1] = 1;
	gHubcap.Present[0] = 1;

	gHubcap.Offset[0].vx = 205;
	gHubcap.Offset[0].vy = 20;
	gHubcap.Offset[0].vz = 290;

	gHubcap.Offset[1].vx = 205;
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

// [0x3ED58] [D]
// NOTE: the return value is a leftover register.
HUBCAP *ResetHubcaps(void)
{
	gHubcap.Present[0] = 1;
	gHubcap.Present[1] = 1;
	gHubcap.Present[2] = 1;
	gHubcap.Present[3] = 1;

	return &gHubcap;
}

// [0x3ED78] [D]
// NOTE: D1 loses the player's hubcap only: the position is gHubcap.Offset turned by
// drawCarMat[0]. The spin is a local orientation matrix (D2: a Rotation angle).
void LoseHubcap(int Hubcap)
{
	SVECTOR InitialLocalAngle;
	IVECTOR *offset;
	CAR_DATA *cp;

	InitialLocalAngle = hubcapSpinAngles;
	cp = &car_data[0];

	// check speed and if hubcap lost
	if (cp->wheel_speed < 0 || gHubcap.Present[Hubcap] == 0)
		return;

	offset = &gHubcap.Offset[Hubcap];
	gHubcap.Present[Hubcap] = 0;

	gHubcap.Position.vx = offset->vx;
	gHubcap.Position.vy = offset->vy;
	gHubcap.Position.vz = offset->vz;

	ISetRotMatrix(&drawCarMat[0]);
	IMatrixRotate(&gHubcap.Position);

	gHubcap.Position.vx += cp->location.vx;
	gHubcap.Position.vy -= cp->location.vy;
	gHubcap.Position.vz += cp->location.vz;

	gHubcap.Orientation = drawCarMat[0];

	Calc_Object_MatrixYZX(&gHubcap.LocalOrientation, &InitialLocalAngle);

	if ((u_int)(Hubcap - 2) < 2)
	{
		gHubcap.Orientation.m[0][0] = -gHubcap.Orientation.m[0][0];
		gHubcap.Orientation.m[1][0] = -gHubcap.Orientation.m[1][0];
		gHubcap.Orientation.m[2][0] = -gHubcap.Orientation.m[2][0];
		gHubcap.Orientation.m[0][2] = -gHubcap.Orientation.m[0][2];
		gHubcap.Orientation.m[1][2] = -gHubcap.Orientation.m[1][2];
		gHubcap.Orientation.m[2][2] = -gHubcap.Orientation.m[2][2];
	}

	// NOTE: the original also stores an unset register into Direction.pad; zero here.
	gHubcap.Direction.vx = FIXEDH(cp->st.n.angularVelocity[1]) * offset->vz / 4096 + FIXEDH(cp->st.n.linearVelocity[0]);
	gHubcap.Direction.vy = FIXEDH(cp->st.n.linearVelocity[1]);
	gHubcap.Direction.vz = -FIXEDH(cp->st.n.angularVelocity[1]) * offset->vx / 4096 + FIXEDH(cp->st.n.linearVelocity[2]);
	gHubcap.Direction.pad = 0;

	gHubcap.Duration = 100;
}

// [0x3F01C] [D] [A]
// NOTE: D1 also does the player's hubcap loss here (D2 HandlePlayerHubcaps) when no hubcap is
// flying and the timer ran out; ShadowPos is a global.
// NOTE: [A] psx-pc: no hubcap is lost in a pause: the pause menu and the rear view mirror only draw it
void MoveHubcap(void)
{
	int CurrentMapHeight;
	int VelocityMagnitude;
	IVECTOR Position;
	IMATRIX Orientation;
	CVECTOR col;

	col = hubcapShadowColour;
	if (pauseflag == 0 && gHubcapTime > 0)
		gHubcapTime--;

	if (gHubcap.Duration < 1 && gHubcapTime == 0)
	{
		if (pauseflag != 0)
			return;

		VelocityMagnitude = car_data[0].st.n.angularVelocity[0] + car_data[0].st.n.angularVelocity[1] + car_data[0].st.n.angularVelocity[2];

		if (VelocityMagnitude < -1000000)
		{
			LoseHubcap(Random(2) & 1 | 2);
			VelocityMagnitude = 3;
		}
		else if (VelocityMagnitude > 1000000)
		{
			LoseHubcap(Random(4) & 1);
			VelocityMagnitude = 5;
		}
		else
			return;

		gHubcapTime = Random(VelocityMagnitude) & 0x417;
		return;
	}

	if (pauseflag == 0)
		gHubcap.Duration--;

	// draw current hubcap
	if (gHubcap.Duration > 0)
	{
		if (pauseflag == 0)
		{
			// move hubcap
			gHubcap.Position.vx += gHubcap.Direction.vx;
			gHubcap.Position.vy += gHubcap.Direction.vy;
			gHubcap.Position.vz += gHubcap.Direction.vz;

			_RotMatrixX(&gHubcap.LocalOrientation, -220);

			gHubcap.Direction.vy += 5;

			CurrentMapHeight = -MapHeight(&gHubcap.Position) - 60;

			if (gHubcap.Position.vy >= CurrentMapHeight)
			{
				gHubcap.Position.vy = CurrentMapHeight;
				gHubcap.Direction.vy /= -2;
			}
		}

		MulMatrix0(&gHubcap.Orientation, &gHubcap.LocalOrientation, &Orientation);

		ShadowPos.vx = gHubcap.Position.vx - camera_position.vx;
		Position.vx = gHubcap.Position.vx - camera_position.vx;
		Position.vy = gHubcap.Position.vy - camera_position.vy;
		Position.vz = gHubcap.Position.vz - camera_position.vz;
		ShadowPos.vz = gHubcap.Position.vz - camera_position.vz;

		ISetRotMatrix(&inv_camera_matrix);

		ShadowPos.vy = -MapHeight(&gHubcap.Position);

		IMatrixRotate(&Position);

		RenderModel(gHubcapModelPtr, &Orientation, &Position, 0);

		ShadowPos.vy -= camera_position.vy;

		RoundShadow(&ShadowPos, &col, 65);
	}
}
