#include "driver.h"
/* IDA folder: GAME\OBJANIM.C, addresses 0x4A718-0x53A30.
   Driver 1 PSX - animated scenery objects, garage door, guitar and traffic lights.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"


extern void GetSmokeDrift(VECTOR *wind);
extern void Setup_Smoke(VECTOR *pos, int startW, int endW, int type, int wheelSpeed, VECTOR *wind, int exhaust);
extern char *ShowGroundLight(VECTOR *pos, CVECTOR *colour, short size);
extern char *AddLightEffect(CELL_OBJECT *cop, int x, int y, int z);
extern int AddSmallStreetLight(CELL_OBJECT *cop, int x, int y, int z, int type);
extern int AddTrafficLight(CELL_OBJECT *cop, int x, int y, int z, short flags);


extern char "TLIGHT01"[], "TLIGHT02"[], "SLAMP1"[], "SLAMP3"[], "SLAMP2"[], "GARAGE"[], "GUITAR"[];
extern char "TLIGHT00"[], "SLIGHT00"[], "SLIGHT01"[], "SLIGHT03"[], "SLIGHT02"[];

/* Data arrays owned by GAME\OBJANIM.C, in address order. */
static ANIMATED_OBJECT Lev0AnimObjects[7] =	/* 0x8ACAC */
{
	{ 0, 0, "TLIGHT01", 0 }, { 1, 0, "TLIGHT02", 0 }, { 2, 0, "SLAMP1", 0 },
	{ 3, 0, "SLAMP3", 1 }, { 4, 0, "SLAMP2", 1 }, { 5, 0, "GARAGE", 0 },
	{ 6, 0, "GUITAR", 0 },
};
static ANIMATED_OBJECT Lev1AnimObjects[6] =	/* 0x8AD1C */
{
	{ 0, 0, "TLIGHT00", 0 }, { 1, 0, "TLIGHT01", 0 }, { 2, 0, "SLIGHT00", 1 },
	{ 3, 0, "SLIGHT01", 1 }, { 4, 0, "SLIGHT03", 0 }, { 5, 0, "SLIGHT02", 0 },
};
static ANIMATED_OBJECT Lev3AnimObjects[4] =	/* 0x8AD7C */
{
	{ 0, 0, "TLIGHT00", 0 }, { 1, 0, "TLIGHT01", 0 },
	{ 2, 0, "SLIGHT00", 1 }, { 3, 0, "SLIGHT01", 1 },
};
static ANIMATED_OBJECT Lev5AnimObjects[6] =	/* 0x8ADCC */
{
	{ 0, 0, "TLIGHT00", 0 }, { 1, 0, "TLIGHT01", 0 }, { 2, 0, "SLIGHT00", 1 },
	{ 3, 0, "SLIGHT01", 1 }, { 4, 0, "SLIGHT02", 0 }, { 5, 0, "SLIGHT02", 0 },
};
static ANIMATED_OBJECT *Level_AnimatingObjectPtrs[8] =
{
	Lev0AnimObjects, Lev1AnimObjects, 0, Lev3AnimObjects,
	0, Lev5AnimObjects, 0, 0,
};										/* 0x8AE3C */
static int Level_NumAnimatedObjects[8] = { 7, 6, 0, 4, 0, 6, 0, 0 }; /* 0x8AE5C */
static void *animObjectModels[5][5];	/* 0x8AE8C, IDA unk_8AE8C */
extern char "CONE_TASTIC"[], aBoxTastic[], aCone1Tastic[], aCone2Tastic[];
char *animObjectNameTable[5][5] =/* 0x8AE90 */
{
	{ "CONE_TASTIC", 0, 0, 0, 0 },
	{ aBoxTastic, 0, 0, 0, 0 },
	{ aCone1Tastic, 0, 0, 0, 0 },
	{ aCone2Tastic, 0, 0, 0, 0 },
	{ 0, 0, 0, 0, 0 },
};
static int GuitarModel;					/* 0x96D18 */
static VECTOR GuitarPos;				/* 0xBE744 */
static GARAGE_DOOR CurrentGarage;		/* 0xBE754 */
static int num_anim_objects;			/* 0x975AC */
CELL_OBJECT **cell_list_buffer;			/* 0x974A4 */

// [0x4A718] [D]
void AddManhole(CELL_OBJECT *cop)
{
	VECTOR pos, wind;
	unsigned char data[8];

	memset(data, 0, 4);
	data[0] = (rand() & 0xF) + 16;
	data[1] = rand() & 0xF;
	if ( (CameraCnt & 7) == 0 )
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
	(void)data;
}

// [0x4A83C] [D]
char *AddBurningDrum(CELL_OBJECT *cop)
{
	VECTOR pos, wind;
	CVECTOR colour;
	unsigned char data[8];
	int tint;

	memset(data, 0, 4);
	data[0] = (rand() & 0xF) + 16;
	data[1] = rand() & 0xF;
	*(int *)&colour = *(int *)data;
	if ( (CameraCnt & 1) != 0 )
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
		if ( (CameraCnt & 3) == 3 )
		{
			GetSmokeDrift(&wind);
			pos.vy -= 100;
			Setup_Smoke(&pos, 100, 500, 1, 1, &wind, 0);
		}
	}
	pos.vx = cop->pos.vx - camera_position.vx;
	pos.vy = -cop->pos.vy - camera_position.vy;
	pos.vz = cop->pos.vz - camera_position.vz;
	tint = rand();
	return ShowGroundLight(&pos, &colour, (tint & 0x7F) + 500);
}

// [0x4AC88] [D]
int MergeCellObjectLists(int a, int b, int dst)
{
	int ia, ib, out;
	int na, nb;
	CELL_OBJECT *ca, *cb;
	CELL_OBJECT **v;

	ia = cell_list_start[a];
	ib = cell_list_start[b];
	out = cell_list_start[dst];
	na = cell_list_count[a];
	nb = cell_list_count[b];
	if ( out < 299 )
	{
		v = cell_list_buffer + out;
		for ( ;; )
		{
			ca = na != 0 ? cell_list_buffer[ia] : (CELL_OBJECT *)-8;
			if ( na == 0 && nb == 0 )
				break;
			cb = nb != 0 ? cell_list_buffer[ib] : (CELL_OBJECT *)-8;
			if ( ca == cb )
			{
				++ia;
				--na;
				++ib;
				--nb;
				*v++ = cb;
			}
			else if ( ca >= cb )
			{
				++ib;
				--nb;
				*v++ = cb;
			}
			else
			{
				++ia;
				--na;
				*v++ = ca;
			}
			if ( ++out >= 299 )
				break;
		}
	}
	out -= cell_list_start[dst];
	cell_list_count[dst] = out;
	return out;
}

// [0x52A78] [D]
char *InitAnimatingObjects(void)
{
	int count;
	char *result;
	int i;
	ANIMATED_OBJECT *objects;
	MODEL *model;
	int index;

	count = Level_NumAnimatedObjects[GameLevel];
	num_anim_objects = count;
	result = 0;
	if ( count > 0 )
	{
		objects = Level_AnimatingObjectPtrs[GameLevel];
		for ( i = 0; i < count; ++i )
		{
			model = FindModelPtrWithName(objects[i].name);
			if ( model != 0 )
			{
				index = 0;
				while ( model != modelpointers[index] )
					++index;
				objects[i].model_num = index;
				model->shape_flags |= SHAPE_FLAG_ANIMOBJ;
			}
			for ( index = 0; index < num_models_in_pack; ++index )
			{
				if ( modelpointers[index]->instance_number == objects[i].model_num )
					modelpointers[index]->shape_flags |= SHAPE_FLAG_ANIMOBJ;
			}
		}
	}
	for ( i = 0; i < 5 && animObjectNameTable[i][0] != 0; ++i )
		animObjectModels[i][0] = FindModelPtrWithName(animObjectNameTable[i][0]);
	return result;
}

// [0x52C04] [D]
void int_garage_door(void)
{
	CurrentGarage.cop = 0;
}

// [0x52C10] [D]
void DrawAnimatingObject(MODEL *model, CELL_OBJECT *cop)
{
	int type;
	ANIMATED_OBJECT *objects;
	int i;

	type = cop->type;
	objects = Level_AnimatingObjectPtrs[GameLevel];
	if ( modelpointers[type]->instance_number != -1 )
		type = modelpointers[type]->instance_number;
	for ( i = 0; i < num_anim_objects; ++objects )
	{
		if ( type == objects->model_num )
		{
			type = objects->internal_id;
			animate_object(cop, objects->internal_id);
		}
		++i;
	}
}

// [0x52CDC] [D]
void animate_object(CELL_OBJECT *cop, int type)
{
	int angle;

	angle = cop->yang << 6;
	switch ( GameLevel )
	{
		case 0:							/* MIAMI */
			switch ( type )
			{
				case 0:
					if ( (unsigned)(angle | 0x27) >= 0x4F && (unsigned)(angle - 2001) >= 0x4F )
						angle = JunctionLightsWE;
					else
						angle = JunctionLightsNS;
					if ( angle == 3 )
					{
						AddTrafficLight(cop, -1330, -1030, -80, 2048);
						AddTrafficLight(cop, -250, -1030, -80, 2048);
					}
					else if ( angle < 4 )
					{
						if ( angle != 0 )
						{
							AddTrafficLight(cop, -1460, -1030, -80, 512);
							AddTrafficLight(cop, -380, -1030, -80, 512);
						}
					}
					else if ( angle == 4 )
					{
						AddTrafficLight(cop, -1395, -1030, -80, 1024);
						AddTrafficLight(cop, -315, -1030, -80, 1024);
					}
					return;
				case 1:
					if ( (unsigned)(angle | 0x27) >= 0x4F && (unsigned)(angle - 2001) >= 0x4F )
						angle = JunctionLightsWE;
					else
						angle = JunctionLightsNS;
					if ( angle == 3 )
					{
						AddTrafficLight(cop, -1400, -1040, -80, 2048);
						AddTrafficLight(cop, -310, -1040, -80, 2048);
					}
					else if ( angle < 4 )
					{
						if ( angle != 0 )
						{
							AddTrafficLight(cop, -1530, -1040, -80, 512);
							AddTrafficLight(cop, -440, -1040, -80, 512);
						}
					}
					else if ( angle == 4 )
					{
						AddTrafficLight(cop, -1465, -1040, -80, 1024);
						AddTrafficLight(cop, -375, -1040, -80, 1024);
					}
					return;
				case 2:
					if ( gLightsOn != 0 )
						AddSmallStreetLight(cop, 0, -700, 0, 0);
					return;
				case 3:
					if ( gLightsOn != 0 )
					{
						AddLightEffect(cop, 625, -1350, 0);
						AddLightEffect(cop, -625, -1350, 0);
					}
					return;
				case 4:
					if ( gLightsOn != 0 )
						AddLightEffect(cop, -600, -1450, 0);
					return;
				case 5:
					setup_garage_door(cop);
					return;
				case 6:
					setup_guitar(cop);
					return;
				default:
					return;
			}
		case 1:							/* FRISCO */
			switch ( type )
			{
				case 0:
				case 1:
					AddTrafficLight2(angle, cop, -750);
					break;
				case 2:
					if ( gLightsOn != 0 )
						AddLightEffect(cop, -750, -1850, 0);
					break;
				case 3:
					if ( gLightsOn != 0 )
						AddLightEffect(cop, -300, -1750, 0);
					break;
				case 4:
					if ( gLightsOn != 0 )
						AddSmallStreetLight(cop, 0, -1400, 0, 1);
					break;
				case 5:
					if ( gLightsOn != 0 )
						AddSmallStreetLight(cop, 0, -1350, 0, 1);
					break;
				default:
					return;
			}
			return;
		case 3:							/* LA */
			if ( type == 1 )
				AddTrafficLight2(angle, cop, -730);
			else if ( type >= 2 )
			{
				if ( type == 2 )
					AddLightEffect(cop, -900, -2350, 0);
				else if ( type == 3 )
				{
					AddLightEffect(cop, 1100, -2150, 0);
					AddLightEffect(cop, -1100, -2150, 0);
				}
			}
			else if ( type == 0 )
				AddTrafficLight2(angle, cop, -770);
			return;
		case 5:							/* NY */
			switch ( type )
			{
				case 0:
					AddTrafficLight2(angle, cop, -998);
					break;
				case 1:
					AddTrafficLight2(angle, cop, -990);
					break;
				case 2:
					if ( gLightsOn != 0 )
						AddLightEffect(cop, -750, -2250, 0);
					break;
				case 3:
					if ( gLightsOn != 0 )
					{
						AddLightEffect(cop, 1450, -3850, 0);
						AddLightEffect(cop, -1450, -3850, 0);
					}
					break;
				case 4:
					if ( gLightsOn != 0 )
						AddSmallStreetLight(cop, 0, -1170, 0, 0);
					break;
				case 5:
					AddManhole(cop);
					break;
				case 6:
					AddBurningDrum(cop);
					break;
				default:
					return;
			}
			return;
		default:
			return;
	}
}

// [0x5326C] [D]
void setup_garage_door(CELL_OBJECT *cop)
{
	if ( (CopsCanSeePlayer == 0 || FelonyRating < 659)
	     && garageDoorPos.vx == cop->pos.vx
	     && garageDoorPos.vz == cop->pos.vz
	     && CurrentGarage.cop != cop )
	{
		if ( CurrentGarage.cop != 0 )
			cop->pos = CurrentGarage.old_pos;
		CurrentGarage.old_pos = cop->pos;
		CurrentGarage.pos = CurrentGarage.old_pos;
		CurrentGarage.cop = cop;
		CurrentGarage.rotation = 0;
		CurrentGarage.yang = cop->yang << 6;
		cop->pos.vx = 0xFD46FEC0;
	}
}

// [0x5334C] [D]
void animate_garage_door(void)
{
	CELL_OBJECT *cop;
	int dx, dz, distance;
	short rotation;

	cop = CurrentGarage.cop;
	if ( cop == 0 )
		return;
	if ( gCurrentMissionNumber != 53 && CopsCanSeePlayer != 0 && FelonyRating >= 659 )
	{
		cop->pos = CurrentGarage.old_pos;
		CurrentGarage.cop = 0;
		return;
	}
	dx = CurrentGarage.old_pos.vx - *(int *)((char *)car_data + 0xC8);
	dz = CurrentGarage.old_pos.vz - *(int *)((char *)car_data + 0xD0);
	if ( dx < 0 )
		dx = -dx;
	distance = dx + dz;
	if ( dz < 0 )
		distance = dx - dz;
	if ( distance >= 6001 || gStopPadReads != 0 )
	{
		if ( CurrentGarage.pos.vy >= CurrentGarage.old_pos.vy )
			return;
		CurrentGarage.pos.vy += 12;
		rotation = CurrentGarage.rotation - 25;
		CurrentGarage.rotation = rotation;
	}
	else if ( distance < 4000 && CurrentGarage.old_pos.vy - 400 < CurrentGarage.pos.vy )
	{
		CurrentGarage.pos.vy -= 12;
		rotation = CurrentGarage.rotation + 25;
		CurrentGarage.rotation = rotation;
	}
}

// [0x5347C] [D]
void draw_garage_door(void)
{
	VECTOR v3, pos;
	SVECTOR angles;
	MATRIX m;

	if ( CurrentGarage.cop != 0 && PositionVisible((VECTOR *)&CurrentGarage.pos) == 1 )
	{
		angles.vx = 0;
		angles.vz = 0;
		pos.vx = 0;
		pos.vy = 0;
		v3.vx = CurrentGarage.pos.vx - camera_position.vx;
		v3.vy = CurrentGarage.pos.vy - camera_position.vy;
		v3.vz = CurrentGarage.pos.vz - camera_position.vz;
		angles.vy = CurrentGarage.yang;
		pos.vz = -(CurrentGarage.rotation >> 2);
		Calc_Object_MatrixYZX(&m, &angles);
		SetRotMatrix(&m);
		MatrixRotate(&pos);
		v3.vx += pos.vx;
		v3.vz += pos.vz;
		angles.vx = CurrentGarage.rotation;
		Calc_Object_MatrixYZX(&m, &angles);
		SetRotMatrix(&inv_camera_matrix);
		MatrixRotate(&v3);
		MulMatrix0(&inv_camera_matrix, &m, &m);
		gte_ldtr(v3.vx, v3.vy, v3.vz);
		SetRotMatrix(&m);
		PlotMDL_less_than_128(modelpointers[CurrentGarage.cop->type]);
	}
}

// [0x53600] [D]
void setup_guitar(CELL_OBJECT *cop)
{
	if ( cop->pos.vx != 0xFD46FEC0 )
	{
		GuitarPos.vx = cop->pos.vx;
		GuitarPos.vy = cop->pos.vy;
		GuitarPos.vz = cop->pos.vz;
		GuitarModel = cop->type;
	}
	cop->pos.vx = 0xFD46FEC0;
}

// [0x53644] [D]
void draw_guitar(void)
{
	VECTOR pos;
	SVECTOR angles;
	MATRIX m2;

	if ( GuitarModel != 0 && PositionVisible((VECTOR *)&GuitarPos) == 1 )
	{
		angles.vx = 0;
		angles.vz = 0;
		pos.vx = GuitarPos.vx - camera_position.vx;
		pos.vy = GuitarPos.vy - camera_position.vy;
		pos.vz = GuitarPos.vz - camera_position.vz;
		angles.vy = (4 * CameraCnt) & 0xFFF;
		SetRotMatrix(&inv_camera_matrix);
		MatrixRotate(&pos);
		Calc_Object_MatrixYZX(&m2, &angles);
		MulMatrix0(&inv_camera_matrix, &m2, &m2);
		gte_ldtr(pos.vx, pos.vy, pos.vz);
		SetRotMatrix(&m2);
		PlotMDL_less_than_128(modelpointers[GuitarModel]);
	}
}

// [0x53764] [D]
void AddTrafficLight2(short angle, CELL_OBJECT *cop, int zOffset)
{
	int phase;

	if ( (unsigned)(angle + 9) >= 0x13 && (unsigned)(angle - 2039) >= 0x13 )
		phase = JunctionLightsWE;
	else
		phase = JunctionLightsNS;
	if ( phase == 3 )
		AddTrafficLight(cop, zOffset - 720, -1240, -70, 2048);
	else if ( phase < 4 )
	{
		if ( phase != 0 )
			AddTrafficLight(cop, zOffset - 720, -1460, -70, 512);
	}
	else if ( phase == 4 )
		AddTrafficLight(cop, zOffset - 720, -1350, -70, 1024);
}

// [0x53828] [D]
void UpdateAnimObjectLampPolys(void)
{
	int count;
	int i;
	ANIMATED_OBJECT *objects;

	count = Level_NumAnimatedObjects[GameLevel];
	num_anim_objects = count;
	if ( count <= 0 )
		return;
	objects = Level_AnimatingObjectPtrs[GameLevel];
	for ( i = 0; i < count; ++i )
	{
		if ( objects[i].LitPoly != 0 )
			SetStreetLampPolys(modelpointers[objects[i].model_num]);
	}
}

// [0x538E8] [D]
int SetStreetLampPolys(MODEL *model)
{
	unsigned char *poly_block;
	int i;
	int type;
	char value;

	i = 0;
	type = model->num_polys;
	poly_block = (unsigned char *)model->poly_block;
	while ( i < model->num_polys )
	{
		type = *poly_block;
		if ( type == 9 )
		{
			value = gLightsOn != 0 ? -1 : NightAmbient - 24;
			poly_block[8] = poly_block[9] = poly_block[10] = value;
		}
		if ( type == 8 )
		{
			value = gLightsOn != 0 ? -1 : NightAmbient;
			poly_block[4] = poly_block[5] = poly_block[6] = value;
		}
		if ( type >= 0x11 )
			break;
		poly_block += PolySizes[type];
		++i;
	}
	return type < 0x11;
}
