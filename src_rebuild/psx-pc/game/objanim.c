#include "driver.h"
/* IDA folder: GAME\OBJANIM.C, addresses 0x4A718-0x538E8.
   Driver 1 PSX - animated scenery objects (traffic lights, street lamps, the garage door, the
   guitar, NY manholes and burning drums) and the smashable object table.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. Names follow REDRIVER2 objanim.c. */

#include <string.h>
#include <stdlib.h>

#include "../dr_types.h"
// [A] psx-pc: #include "../stubs.h" - not in psx-pc (the PsyCross host build only)

/* AddTrafficLight colour flags (as REDRIVER2 debris.c: 0x200 red, 0x400 amber, 0x800 green) */
#define TLIGHT_RED				0x200
#define TLIGHT_AMBER			0x400
#define TLIGHT_GREEN			0x800

/* JunctionLightsNS/WE phases: 1 and 2 show red (CheckRedLights stops on 1) */
#define LIGHT_PHASE_OFF			0
#define LIGHT_PHASE_GREEN		3
#define LIGHT_PHASE_AMBER		4

/* the garage door (setup_garage_door, animate_garage_door) */
#define GARAGE_MISSION			53		/* NOTE: the garage door is not closed by the cops in this mission (guess: the getaway garage mission) */
#define GARAGE_OPEN_DIST		4000	/* the door opens when the player is nearer (x + z distance) */
#define GARAGE_CLOSE_DIST		6000	/* and closes when the player is farther */
#define GARAGE_OPEN_HEIGHT		400		/* how far the door slides up */
#define GARAGE_STEP				12		/* the door moves this much a frame */
#define GARAGE_ROTATE_STEP		25		/* and turns this much a frame */

/* SetStreetLampPolys: the lamp glass polygon types and the first type past the plain ones */
#define LAMP_POLY_F3			8		/* colour at bytes 4..6 */
#define LAMP_POLY_F4			9		/* colour at bytes 8..10 */
#define LAMP_POLY_LAST			0x11	/* NOTE: the walk stops at a type >= 0x11 */
#define LAMP_NIGHT_DIM			24		/* the F4 glass is this much darker than NightAmbient */

/* Data in address order. */
ANIMATED_OBJECT Lev0AnimObjects[7] =	/* 0x8ACAC */
{
	{ 0, 0, "TLIGHT01", 0 },
	{ 1, 0, "TLIGHT02", 0 },
	{ 2, 0, "SLAMP1", 0 },
	{ 3, 0, "SLAMP3", 1 },
	{ 4, 0, "SLAMP2", 1 },
	{ 5, 0, "GARAGE", 0 },
	{ 6, 0, "GUITAR", 0 },
};

ANIMATED_OBJECT Lev1AnimObjects[6] =	/* 0x8AD1C */
{
	{ 0, 0, "TLIGHT00", 0 },
	{ 1, 0, "TLIGHT01", 0 },
	{ 2, 0, "SLIGHT00", 1 },
	{ 3, 0, "SLIGHT01", 1 },
	{ 4, 0, "SLIGHT03", 0 },
	{ 5, 0, "SLIGHT02", 0 },
};

/* NOTE: the 5th entry is never used, Level_NumAnimatedObjects[3] is 4 */
ANIMATED_OBJECT Lev2AnimObjects[5] =	/* 0x8AD7C */
{
	{ 0, 0, "TLIGHT00", 0 },
	{ 1, 0, "TLIGHT01", 0 },
	{ 2, 0, "SLIGHT00", 1 },
	{ 3, 0, "SLIGHT01", 1 },
	{ 4, 0, "SLIGHT02", 0 },
};

/* NOTE: the 7th entry (BURNING_DRUM) is never used, Level_NumAnimatedObjects[5] is 6 */
ANIMATED_OBJECT Lev3AnimObjects[7] =	/* 0x8ADCC */
{
	{ 0, 0, "TLIGHT00", 0 },
	{ 1, 0, "TLIGHT01", 0 },
	{ 2, 0, "SLIGHT00", 1 },
	{ 3, 0, "SLIGHT01", 1 },
	{ 4, 0, "SLIGHT02", 0 },
	{ 5, 0, "MANHOLE", 0 },
	{ 6, 0, "BURNING_DRUM", 0 },
};

ANIMATED_OBJECT *Level_AnimatingObjectPtrs[8] =	/* 0x8AE3C */
{
	Lev0AnimObjects, Lev1AnimObjects, NULL, Lev2AnimObjects,
	NULL, Lev3AnimObjects, NULL, NULL,
};

int Level_NumAnimatedObjects[8] = { 7, 6, 0, 4, 0, 6, 0, 0 };	/* 0x8AE5C */

IVECTOR garageDoorPos = { 108000, 0, -392250, 0 };	/* 0x8AE7C */

/* D1 keeps the MODEL pointer in modelIdx (InitAnimatingObjects fills it, CarBuildingCollision
   compares it). */
SMASHABLE_OBJECT smashable[25] =		/* 0x8AE8C */
{
	{ 0, "CONE_TASTIC", 11, 0, 800 },
	{ 0, "BOX_TASTIC", 10, 4000, 4096 },
	{ 0, "CONE1_TASTIC", 11, 0, 800 },
	{ 0, "CONE2_TASTIC", 11, 0, 800 },
	{ 0, "BIN_TASTIC", 13, -6500, 3200 },
	{ 0, "BARRIER_TASTIC", 13, -6500, 3200 },
	{ 0, "BARREL_TASTIC", 12, -3300, 2400 },
	{ 0, "TABLE_TASTIC", 13, -6500, 3200 },
	{ 0, "CHAIR_TASTIC", 13, -6500, 3200 },
	{ 0, "UMBRELLA_TASTIC", 13, -6500, 3200 },
	{ 0, "UMBRELLA1_TASTIC", 13, -6500, 3200 },
	{ 0, "PHONE_TASTIC", 12, -3300, 2400 },
	{ 0, "PHONE1_TASTIC", 12, -3300, 2400 },
	{ 0, "SIGN00_TASTIC", 13, -6500, 3200 },
	{ 0, "NEWS_TASTIC", 13, -6500, 3200 },
	{ 0, "PARKING_TASTIC", 12, -7500, 9000 },
	{ 0, "FENCE_TASTIC", 13, -6500, 3200 },
	{ 0, "CONE_TASTIC1", 11, 0, 800 },
	{ 0, "CONE_TASTIC2", 11, 0, 800 },
	{ 0, "CONE_TASTIC3", 11, 0, 800 },
	{ 0, "CONE_TASTIC4", 11, 0, 800 },
	{ 0, "TRAININGCONES1", 11, 0, 800 },
	{ 0, "TRAININGCONES2", 11, 0, 800 },
	{ 0, "TRAININGCONES3", 11, 0, 800 },
	{ 0, NULL, 0, 0, 0 },
};

int GuitarModel;						/* 0x96D18 */
int gLightsOn;							/* 0x970E8 */
int num_anim_objects;					/* 0x975AC */
IVECTOR GuitarPos;						/* 0xBE744 */
GARAGE_DOOR CurrentGarage;				/* 0xBE754 */

// [0x4A718] [D]
void AddManhole(CELL_OBJECT *cop)
{
	IVECTOR pos, wind;
	CVECTOR colour;

	// NOTE: the colour is made and never used (as in the original); the rand() calls stay
	*(int *)&colour = 0;
	colour.r = (rand() & 0xF) + 16;
	colour.g = rand() & 0xF;
	(void)colour;

	if ((CameraCnt & 7) == 0)
	{
		pos.vx = cop->pos.vx - 32;
		pos.vz = cop->pos.vz - 32;
		pos.vy = cop->pos.vy - 48;
		pos.vx += rand() & 0x1F;
		pos.vz += rand() & 0x1F;

		GetSmokeDrift(&wind);
		wind.vy = 3;
		wind.vx >>= 1;
		wind.vz >>= 1;

		Setup_Smoke(&pos, 50, 400, 6, 1, &wind, 0);
	}
}

// [0x4A83C] [D]
char *AddBurningDrum(CELL_OBJECT *cop)
{
	IVECTOR pos, wind;
	CVECTOR colour;

	*(int *)&colour = 0;
	colour.r = (rand() & 0xF) + 16;
	colour.g = rand() & 0xF;

	if ((CameraCnt & 1) != 0)
	{
		pos.vx = cop->pos.vx - 64;
		pos.vz = cop->pos.vz - 64;
		pos.vy = cop->pos.vy - 350;
		pos.vx += rand() & 0x7F;

		wind.vy = -10;
		wind.vx = 0;
		wind.vz = 0;

		pos.vz += rand() & 0x7F;

		Setup_Smoke(&pos, 80, 100, 4, 0, &wind, 0);

		if ((CameraCnt & 3) == 3)
		{
			GetSmokeDrift(&wind);
			pos.vy -= 100;
			Setup_Smoke(&pos, 100, 500, 1, 1, &wind, 0);
		}
	}

	pos.vx = cop->pos.vx - camera_position.vx;
	pos.vy = -cop->pos.vy - camera_position.vy;
	pos.vz = cop->pos.vz - camera_position.vz;

	return ShowGroundLight(&pos, &colour, (rand() & 0x7F) + 500);
}

// [0x52A78] [D]
// Finds the models of the level's animated objects and of the smashable objects.
char *InitAnimatingObjects(void)
{
	ANIMATED_OBJECT *aop;
	SMASHABLE_OBJECT *sip;
	MODEL *model;
	int loop, i;
	int model_num;

	num_anim_objects = Level_NumAnimatedObjects[GameLevel];
	model_num = 0;

	aop = Level_AnimatingObjectPtrs[GameLevel];

	for (loop = 0; loop < num_anim_objects; loop++, aop++)
	{
		model = FindModelPtrWithName(aop->name);

		if (model != NULL)
		{
			model_num = 0;
			while (model != modelpointers[model_num])
				model_num++;

			aop->model_num = model_num;
			model->shape_flags |= SHAPE_FLAG_ANIMOBJ;
		}

		// NOTE: a model that is not found keeps the previous model_num here (as in the original)
		for (i = 0; i < num_models_in_pack; i++)
		{
			if (modelpointers[i]->instance_number == model_num)
				modelpointers[i]->shape_flags |= SHAPE_FLAG_ANIMOBJ;
		}
	}

	for (sip = smashable; sip->name != NULL; sip++)
		sip->modelIdx = (int)FindModelPtrWithName(sip->name);
	return NULL;
}

// [0x52C04] [D]
void int_garage_door(void)
{
	CurrentGarage.cop = NULL;
}

// [0x52C10] [D]
void DrawAnimatingObject(MODEL *model, CELL_OBJECT *cop)
{
	ANIMATED_OBJECT *aop;
	int type;
	int i;

	type = cop->type;
	aop = Level_AnimatingObjectPtrs[GameLevel];

	if (modelpointers[type]->instance_number != -1)
		type = modelpointers[type]->instance_number;

	for (i = 0; i < num_anim_objects; i++, aop++)
	{
		if (type == aop->model_num)
		{
			// NOTE: the original goes on comparing with the internal id (as here)
			type = aop->internal_id;
			animate_object(cop, aop->internal_id);
		}
	}
}

// [A]
// NOTE: added - the Miami traffic light pair of animate_object cases 0 and 1 (inline in the
// original): two lights offset apart at y, z -80, coloured by the junction phase.
static void AddMiamiTrafficLights(CELL_OBJECT *cop, int angle, int redX, int amberX, int greenX, int offset, int y)
{
	int phase;

	// NOTE: angle + 39 < 79 / angle - 2001 < 79 (angle is a multiple of 64): facing north or south
	if ((unsigned int)(angle | 0x27) < 0x4F || (unsigned int)(angle - 2001) < 0x4F)
		phase = JunctionLightsNS;
	else
		phase = JunctionLightsWE;

	if (phase == LIGHT_PHASE_GREEN)
	{
		AddTrafficLight(cop, greenX, y, -80, TLIGHT_GREEN);
		AddTrafficLight(cop, greenX + offset, y, -80, TLIGHT_GREEN);
	}
	else if (phase == LIGHT_PHASE_AMBER)
	{
		AddTrafficLight(cop, amberX, y, -80, TLIGHT_AMBER);
		AddTrafficLight(cop, amberX + offset, y, -80, TLIGHT_AMBER);
	}
	else if (phase != LIGHT_PHASE_OFF && phase < LIGHT_PHASE_AMBER)
	{
		AddTrafficLight(cop, redX, y, -80, TLIGHT_RED);
		AddTrafficLight(cop, redX + offset, y, -80, TLIGHT_RED);
	}
}

// [0x52CDC] [D] [A]
// NOTE: [A] psx-pc: in the rear view mirror (poly_mirror_view) the lights only, not the objects that change the game
// (the garage door, the guitar, the manhole, the burning drum)
void animate_object(CELL_OBJECT *cop, int type)
{
	int angle;

	angle = cop->yang << 6;

	switch (GameLevel)
	{
		case 0:		// Miami
			switch (type)
			{
				case 0:
					AddMiamiTrafficLights(cop, angle, -1460, -1395, -1330, 1080, -1030);
					break;
				case 1:
					AddMiamiTrafficLights(cop, angle, -1530, -1465, -1400, 1090, -1040);
					break;
				case 2:
					if (gLightsOn)
						AddSmallStreetLight(cop, 0, -700, 0, 0);
					break;
				case 3:
					if (gLightsOn)
					{
						AddLightEffect(cop, 625, -1350, 0);
						AddLightEffect(cop, -625, -1350, 0);
					}
					break;
				case 4:
					if (gLightsOn)
						AddLightEffect(cop, -600, -1450, 0);
					break;
				case 5:
					if (!poly_mirror_view)
						setup_garage_door(cop);
					break;
				case 6:
					if (!poly_mirror_view)
						setup_guitar(cop);
					break;
			}
			break;
		case 1:		// Frisco
			switch (type)
			{
				case 0:
				case 1:
					AddTrafficLight2(angle, cop, -750);
					break;
				case 2:
					if (gLightsOn)
						AddLightEffect(cop, -750, -1850, 0);
					break;
				case 3:
					if (gLightsOn)
						AddLightEffect(cop, -300, -1750, 0);
					break;
				case 4:
					if (gLightsOn)
						AddSmallStreetLight(cop, 0, -1400, 0, 1);
					break;
				case 5:
					if (gLightsOn)
						AddSmallStreetLight(cop, 0, -1350, 0, 1);
					break;
			}
			break;
		case 3:		// LA
			// NOTE: the LA lamps light up in the day too (no gLightsOn check, as in the original)
			switch (type)
			{
				case 0:
					AddTrafficLight2(angle, cop, -770);
					break;
				case 1:
					AddTrafficLight2(angle, cop, -730);
					break;
				case 2:
					AddLightEffect(cop, -900, -2350, 0);
					break;
				case 3:
					AddLightEffect(cop, 1100, -2150, 0);
					AddLightEffect(cop, -1100, -2150, 0);
					break;
			}
			break;
		case 5:		// New York
			switch (type)
			{
				case 0:
					AddTrafficLight2(angle, cop, -998);
					break;
				case 1:
					AddTrafficLight2(angle, cop, -990);
					break;
				case 2:
					if (gLightsOn)
						AddLightEffect(cop, -750, -2250, 0);
					break;
				case 3:
					if (gLightsOn)
					{
						AddLightEffect(cop, 1450, -3850, 0);
						AddLightEffect(cop, -1450, -3850, 0);
					}
					break;
				case 4:
					if (gLightsOn)
						AddSmallStreetLight(cop, 0, -1170, 0, 0);
					break;
				case 5:
					if (!poly_mirror_view)
						AddManhole(cop);
					break;
				case 6:
					if (!poly_mirror_view)
						AddBurningDrum(cop);
					break;
			}
			break;
	}
}

// [0x5326C] [D]
// Takes the garage door cell object over: the door is drawn by draw_garage_door, the cell
// object is moved out of the way.
void setup_garage_door(CELL_OBJECT *cop)
{
	if ((CopsCanSeePlayer == 0 || FelonyRating < FELONY_PURSUIT_MIN_VALUE) &&
		garageDoorPos.vx == cop->pos.vx && garageDoorPos.vz == cop->pos.vz &&
		CurrentGarage.cop != cop)
	{
		if (CurrentGarage.cop != NULL)
			cop->pos = CurrentGarage.old_pos;

		CurrentGarage.old_pos = cop->pos;
		CurrentGarage.pos = CurrentGarage.old_pos;
		CurrentGarage.cop = cop;
		CurrentGarage.rotation = 0;
		CurrentGarage.yang = cop->yang << 6;

		cop->pos.vx = OBJECT_SMASHED_MARK;
	}
}

// [0x5334C] [D]
void animate_garage_door(void)
{
	CELL_OBJECT *cop;
	int dx, dz, dist;

	cop = CurrentGarage.cop;

	if (cop == NULL)
		return;

	// the cops see the player: the door is a plain cell object again
	if (gCurrentMissionNumber != GARAGE_MISSION && CopsCanSeePlayer != 0 && FelonyRating >= FELONY_PURSUIT_MIN_VALUE)
	{
		cop->pos = CurrentGarage.old_pos;
		CurrentGarage.cop = NULL;
		return;
	}

	dx = ABS(CurrentGarage.old_pos.vx - car_data[0].location.vx);
	dz = ABS(CurrentGarage.old_pos.vz - car_data[0].location.vz);
	dist = dx + dz;

	if (dist > GARAGE_CLOSE_DIST || gStopPadReads != 0)
	{
		if (CurrentGarage.pos.vy < CurrentGarage.old_pos.vy)
		{
			CurrentGarage.pos.vy += GARAGE_STEP;
			CurrentGarage.rotation -= GARAGE_ROTATE_STEP;
		}
	}
	else if (dist < GARAGE_OPEN_DIST && CurrentGarage.pos.vy > CurrentGarage.old_pos.vy - GARAGE_OPEN_HEIGHT)
	{
		CurrentGarage.pos.vy -= GARAGE_STEP;
		CurrentGarage.rotation += GARAGE_ROTATE_STEP;
	}
}

// [0x5347C] [D] [A]
// NOTE: [A] psx-pc: on the PC drawing: ISetRotMatrix + IMatrixRotate of the hinge offset is
// FxMatrixRotate (no step GTE state); the camera transform (IMatrixRotate of pos, MulMatrix0,
// gte_ldtr, ISetRotMatrix) is SetModelDrawObject (draw.c) with the door's matrix at its world
// position plus the hinge offset, which the next PlotMDL_less_than_128 draws through Glide with.
void draw_garage_door(void)
{
	IVECTOR offset;
	SVECTOR angles;
	IMATRIX m;

	if (CurrentGarage.cop == NULL || PositionVisible((IVECTOR *)&CurrentGarage.pos) != 1)
		return;

	angles.vx = 0;
	angles.vz = 0;
	offset.vx = 0;
	offset.vy = 0;

	// the door hinge: move back by a quarter of the rotation along the door direction
	angles.vy = CurrentGarage.yang;
	offset.vz = -(CurrentGarage.rotation >> 2);

	Calc_Object_MatrixYZX(&m, &angles);
	FxMatrixRotate(&m, &offset);

	angles.vx = CurrentGarage.rotation;
	Calc_Object_MatrixYZX(&m, &angles);

	SetModelDrawObject(&m, CurrentGarage.pos.vx + offset.vx, CurrentGarage.pos.vy, CurrentGarage.pos.vz + offset.vz);

	PlotMDL_less_than_128(modelpointers[CurrentGarage.cop->type]);
#if 0 // the PSX primitives
	IVECTOR pos, offset;
	SVECTOR angles;
	IMATRIX m;

	if (CurrentGarage.cop == NULL || PositionVisible((IVECTOR *)&CurrentGarage.pos) != 1)
		return;

	angles.vx = 0;
	angles.vz = 0;
	offset.vx = 0;
	offset.vy = 0;

	pos.vx = CurrentGarage.pos.vx - camera_position.vx;
	pos.vy = CurrentGarage.pos.vy - camera_position.vy;
	pos.vz = CurrentGarage.pos.vz - camera_position.vz;

	// the door hinge: move back by a quarter of the rotation along the door direction
	angles.vy = CurrentGarage.yang;
	offset.vz = -(CurrentGarage.rotation >> 2);

	Calc_Object_MatrixYZX(&m, &angles);
	ISetRotMatrix(&m);
	IMatrixRotate(&offset);

	pos.vx += offset.vx;
	pos.vz += offset.vz;

	angles.vx = CurrentGarage.rotation;
	Calc_Object_MatrixYZX(&m, &angles);

	ISetRotMatrix(&inv_camera_matrix);
	IMatrixRotate(&pos);
	MulMatrix0(&inv_camera_matrix, &m, &m);

	gte_ldtr(pos.vx, pos.vy, pos.vz);
	ISetRotMatrix(&m);

	PlotMDL_less_than_128(modelpointers[CurrentGarage.cop->type]);
#endif
}

// [0x53600] [D]
void setup_guitar(CELL_OBJECT *cop)
{
	if (cop->pos.vx != OBJECT_SMASHED_MARK)
	{
		GuitarPos.vx = cop->pos.vx;
		GuitarPos.vy = cop->pos.vy;
		GuitarPos.vz = cop->pos.vz;
		GuitarModel = cop->type;
	}

	cop->pos.vx = OBJECT_SMASHED_MARK;
}

// [0x53644] [D] [A]
// The guitar model spinning at GuitarPos (Miami).
// NOTE: [A] psx-pc: on the PC drawing: as draw_garage_door, the camera transform is
// SetModelDrawObject (draw.c) with the guitar's matrix at GuitarPos.
void draw_guitar(void)
{
	SVECTOR angles;
	IMATRIX m2;

	if (GuitarModel == 0 || PositionVisible(&GuitarPos) != 1)
		return;

	angles.vx = 0;
	angles.vz = 0;

	angles.vy = (CameraCnt * 4) & (ANGLE_CIRCLE - 1);

	Calc_Object_MatrixYZX(&m2, &angles);

	SetModelDrawObject(&m2, GuitarPos.vx, GuitarPos.vy, GuitarPos.vz);

	PlotMDL_less_than_128(modelpointers[GuitarModel]);
#if 0 // the PSX primitives
	IVECTOR pos;
	SVECTOR angles;
	IMATRIX m2;

	if (GuitarModel == 0 || PositionVisible(&GuitarPos) != 1)
		return;

	angles.vx = 0;
	angles.vz = 0;

	pos.vx = GuitarPos.vx - camera_position.vx;
	pos.vy = GuitarPos.vy - camera_position.vy;
	pos.vz = GuitarPos.vz - camera_position.vz;

	angles.vy = (CameraCnt * 4) & (ANGLE_CIRCLE - 1);

	ISetRotMatrix(&inv_camera_matrix);
	IMatrixRotate(&pos);

	Calc_Object_MatrixYZX(&m2, &angles);
	MulMatrix0(&inv_camera_matrix, &m2, &m2);

	gte_ldtr(pos.vx, pos.vy, pos.vz);
	ISetRotMatrix(&m2);

	PlotMDL_less_than_128(modelpointers[GuitarModel]);
#endif
}

// [0x53764] [D]
// A traffic light zOffset - 720 along the post, by the junction phase.
void AddTrafficLight2(short angle, CELL_OBJECT *cop, int zOffset)
{
	int phase;

	// NOTE: facing north or south: angle within 9 of 0 or 2048 (halfword compares)
	if ((unsigned short)(angle + 9) < 0x13 || (unsigned short)(angle - 2039) < 0x13)
		phase = JunctionLightsNS;
	else
		phase = JunctionLightsWE;

	if (phase == LIGHT_PHASE_GREEN)
		AddTrafficLight(cop, zOffset - 720, -1240, -70, TLIGHT_GREEN);
	else if (phase == LIGHT_PHASE_AMBER)
		AddTrafficLight(cop, zOffset - 720, -1350, -70, TLIGHT_AMBER);
	else if (phase != LIGHT_PHASE_OFF && phase < LIGHT_PHASE_AMBER)
		AddTrafficLight(cop, zOffset - 720, -1460, -70, TLIGHT_RED);
}

// [0x53828] [D]
// Every frame from DrawMap (outside the motel): relights the lamp models.
void UpdateAnimObjectLampPolys(void)
{
	ANIMATED_OBJECT *aop;
	int loop;

	num_anim_objects = Level_NumAnimatedObjects[GameLevel];
	aop = Level_AnimatingObjectPtrs[GameLevel];

	for (loop = 0; loop < num_anim_objects; loop++, aop++)
	{
		if (aop->LitPoly)
			SetStreetLampPolys(modelpointers[aop->model_num]);
	}
}

// [0x538E8] [D]
// Lamp glass polygons: full bright with the lights on, NightAmbient otherwise.
int SetStreetLampPolys(MODEL *model)
{
	unsigned char *poly_block;
	unsigned char value;
	int i;

	poly_block = (unsigned char *)model->poly_block;

	for (i = 0; i < model->num_polys; i++)
	{
		if (*poly_block == LAMP_POLY_F4)
		{
			value = gLightsOn ? 255 : NightAmbient - LAMP_NIGHT_DIM;
			poly_block[8] = poly_block[9] = poly_block[10] = value;
		}

		if (*poly_block == LAMP_POLY_F3)
		{
			value = gLightsOn ? 255 : NightAmbient;
			poly_block[4] = poly_block[5] = poly_block[6] = value;
		}

		if (*poly_block >= LAMP_POLY_LAST)
			break;

		poly_block += PolySizes[*poly_block];
	}

	// NOTE: the original returns 0 on every path (the last compare)
	return 0;
}

// [A]
// NOTE: [A] psx-pc: the lamps of the lamp posts of animate_object (the cases that call
// AddSmallStreetLight / AddLightEffect, with their gLightsOn tests; LA has none), for
// debris.c AddCellStreetLamp, as the PC has them. The lamps of the PC levels (the lamps lump, GLMP, which the PSX
// levels do not have) stand each at a lamp post, one for a double one too, at one height under it for a
// city; all those of a model have the same range and colour but for a few. The old street lights of
// the PC (OLDLIGHT) have no lamp there but a white one at their light (AddDamageStreetLight).
// NOTE: guess - which PC model is which PSX one: by their lights (one, two, small), the numbers and places of them
// NOTE: not every lamp post of the PC has a lamp (Miami 339 of 653, LA 187 of 638), here they all have; SLIGHT00 of
// Frisco is LAMP and DLAMP of the PC, the lamp is that of most LAMPs
// NOTE: SLAMP2 of Miami has the range of the double one: 1500 of the PC LAMP2 lights too little of the road
#define LAMP_UNDER_MIAMI	1120
#define LAMP_UNDER_FRISCO	530
#define LAMP_UNDER_LA		530
#define LAMP_UNDER_NY		1520

static void AnimObjectLamp(CELL_OBJECT *cop, int type)
{
	switch (GameLevel)
	{
		case 0:		// Miami
			if (!gLightsOn)
				break;

			switch (type)
			{
				case 2:		// SLAMP1, PC OLDLIGHT
					AddCellStreetLamp(cop, -700, 2000, 255, 255, 255, 1);
					break;
				case 3:		// SLAMP3, PC DLAMP
					AddCellStreetLamp(cop, LAMP_UNDER_MIAMI, 3000, 255, 215, 153, 0);
					break;
				case 4:		// SLAMP2, PC LAMP2
					AddCellStreetLamp(cop, LAMP_UNDER_MIAMI, 3000, 255, 217, 128, 0);
					break;
			}
			break;
		case 1:		// Frisco
			if (!gLightsOn)
				break;

			switch (type)
			{
				case 2:		// SLIGHT00, PC LAMP
					AddCellStreetLamp(cop, LAMP_UNDER_FRISCO, 2000, 219, 211, 255, 0);
					break;
				case 3:		// SLIGHT01, PC LAMP2
					AddCellStreetLamp(cop, LAMP_UNDER_FRISCO, 2000, 255, 255, 245, 0);
					break;
				case 4:		// SLIGHT03, PC OLDLIGHT
					AddCellStreetLamp(cop, -1400, 2000, 255, 255, 255, 1);
					break;
				case 5:		// SLIGHT02, PC OLIGHT2
					AddCellStreetLamp(cop, LAMP_UNDER_FRISCO, 2000, 234, 205, 199, 1);
					break;
			}
			break;
		case 3:		// LA
			switch (type)
			{
				case 2:		// SLIGHT00, PC LAMP
					AddCellStreetLamp(cop, LAMP_UNDER_LA, 3500, 255, 236, 121, 0);
					break;
				case 3:		// SLIGHT01, PC DLAMP
					AddCellStreetLamp(cop, LAMP_UNDER_LA, 4000, 255, 247, 123, 0);
					break;
			}
			break;
		case 5:		// New York
			if (!gLightsOn)
				break;

			switch (type)
			{
				case 2:		// SLIGHT00, PC LAMP
					AddCellStreetLamp(cop, LAMP_UNDER_NY, 3500, 249, 222, 130, 0);
					break;
				case 3:		// SLIGHT01, PC DLAMP
					AddCellStreetLamp(cop, LAMP_UNDER_NY, 4000, 249, 222, 130, 0);
					break;
				case 4:		// SLIGHT02, PC OLDLIGHT
					AddCellStreetLamp(cop, -1170, 2000, 255, 255, 255, 1);
					break;
			}
			break;
	}
}

// [A]
// NOTE: [A] psx-pc: the lamps of a cell object at night: an animated object as DrawAnimatingObject
// finds it (its internal id, every match), its lamp posts by AnimObjectLamp. Called by the PC map
// walk (draw.c DrawMap, also of the mirror) for each object they meet, so the lamps do not depend on
// the PSX window and frustum (MapPsxObject) that the PSX lights (AddSmallStreetLight) are made in.
void AddAnimObjectLamps(CELL_OBJECT *cop)
{
	ANIMATED_OBJECT *aop;
	int type;
	int i;

	if (!LampsOn())
		return;

	type = cop->type;

	if ((modelpointers[type]->shape_flags & SHAPE_FLAG_ANIMOBJ) == 0)
		return;

	aop = Level_AnimatingObjectPtrs[GameLevel];

	if (modelpointers[type]->instance_number != -1)
		type = modelpointers[type]->instance_number;

	for (i = 0; i < num_anim_objects; i++, aop++)
	{
		if (type == aop->model_num)
		{
			type = aop->internal_id;
			AnimObjectLamp(cop, aop->internal_id);
		}
	}
}
