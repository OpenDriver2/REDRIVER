#include "driver.h"
/* Driver 1 PSX - pedestrians: spawn, steering, animation and car hits.
   IDA folder: GAME\PEDEST.C, addresses 0x5D974-0x61228.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   PEDESTRIAN/SEATED_PEDESTRIANS/CAR_COLLISION_BOX to a shared PSX type header. */



/* Other-file data (addresses from the IDB). */
extern int *path_ping_points;			/* 0x99720 */

extern void _break(unsigned int code, unsigned int info);

// [0x5D974] [D]
void InitPedestrianMotion(PEDESTRIAN *pPed)
{
	int look;
	int palette;
	int type;
	int choice;

	pPed->head_rot = 2048;
	pPed->dir.vx = 0;
	pPed->dir.vz = 0;
	look = Random(1);
	palette = Random(1);
	pPed->frame1 = 0;
	pPed->velocity.vy = 10;
	pPed->speed = 10;
	type = pPed->type;
	pPed->pallet = (unsigned char)(look % 5 + 16 * (palette % 5));
	if (type == 3)
	{
		pPed->parts = (void *)ped_part_tables_2;
		pPed->speed = 30;
		pPed->motion = MotionCaptureData[2];
	}
	else if (type == 6)
	{
		pPed->motion = MotionCaptureData[3];
	}
	else
	{
		pPed->motion = MotionCaptureData[0];
	}
	if (pPed->type == 4)
	{
		pPed->parts = (void *)ped_part_tables_4;
		return;
	}
	if (pPed->type == 3)
		return;
	choice = Random(1) % 2;
	if (choice == 0)
		pPed->parts = (void *)ped_part_tables_0;
	else if (choice == 1)
		pPed->parts = (void *)ped_part_tables_1;
}

// [0x5DB30] [D]
void DrawAllPedestrians(void)
{
	PEDESTRIAN *ped;
	int index;

	ped = pedestrians;
	index = 0;
	SetFrustrumMatrix();
	do
	{
		if ((ped->flags & 0x10) && PositionVisible(&ped->position)
			&& FrustrumCheck(ped, 300) != -1)
			DrawCiv(ped, index);
		++index;
		++ped;
	}
	while (index < 20);
}

// [0x5EF08] [D]
int InitPedestrians(void)
{
	PEDESTRIAN *ped;
	SEATED_PEDESTRIANS *seat;
	int i;
	int *slot;
	short *rotation;

	ped = pedestrians;
	seat = seated_pedestrian;
	memset(pedestrians, 0, sizeof(pedestrians));
	DestroyPedestrians();
	pedestrian_count = 0;
	for (i = 0, slot = pedestrian_list; i < 20; i++, slot++, ped++)
	{
		*slot = i;
		ped->index = (short)i;
	}
	seated_count = 0;
	if (seat && seat->rotation != 9999)
	{
		rotation = &seat->rotation;
		do
		{
			rotation[2] = 0;
			rotation += 6;
		}
		while (*rotation != 9999);
	}
	seated_count = 0;
	ping_in_pedestrians = 1;
	return 1;
}

// [0x5EFD0] [D]
int DestroyPedestrians(void)
{
	int i;
	int *slot;
	PEDESTRIAN *ped;
	int result;

	slot = pedestrian_list;
	ped = pedestrians;
	result = 0;
	for (i = 0; i < 20; i++, slot++, ped++)
	{
		if (ped->flags & 0x10)
			DestroyPedestrian(&pedestrians[*slot]);
		result = i + 1 < 20;
	}
	return result;
}

// [0x5F06C] [D]
void DestroyPedestrian(PEDESTRIAN *pPed)
{
	int count;
	int index;

	count = pedestrian_count;
	index = pPed->index;
	pPed->flags = 0;
	pPed->dir.vx = pPed->dir.vy = pPed->dir.vz = 0;
	pedestrian_count = count - 1;
	pedestrian_list[count - 1] = index;
	if (pPed->type == 6)
	{
		if (seated_pedestrian[pPed->seat_index].index)
			seated_pedestrian[pPed->seat_index].index = 0;
	}
}

// [0x5F0EC] [D]
void PingInPedestrians(void)
{
	int pointCount;
	int *point;
	int i;
	PEDESTRIAN *scan;
	PEDESTRIAN *ped;
	int bestDist;
	int slot;
	int x, z;
	ROUTE_DATA route;
	int index;

	pointCount = num_path_ping_points;
	point = path_ping_points;
	FindSeated();
	for (i = 0; i < pointCount; i++, point += 2)
	{
		if (pedestrian_count >= 20)
			return;
		bestDist = 4002000;
		scan = pedestrians;
		for (slot = 19; slot >= 0; slot--, scan++)
		{
			if (scan->flags & 0x10)
			{
				int dist = (scan->position.vx - point[0]) * (scan->position.vx - point[0])
					+ (scan->position.vz - point[1]) * (scan->position.vz - point[1]);
				if (scan->flags & 0x200)
				{
					if (dist <= 35999999)
					{
						bestDist = 1;
						break;
					}
				}
				else
				{
					bestDist = dist;
					if (dist <= 3999999)
						break;
				}
			}
		}
		if (bestDist <= 3999999)
			continue;
		if (pedestrian_count >= 20)
			return;
		index = pedestrian_list[pedestrian_count++];
		ped = &pedestrians[index];
		ped->flags = 16;
		ped->doing_turn = 0;
		x = point[0];
		z = point[1];
		ped->position.vx = x;
		ped->position.vz = z;
		ped->position.vy = 2000;
		pedestrian_roads.pos = (short)ROADS_GetRoadOrJunction(x, z);
		pedestrian_roads.north = (short)ROADS_GetRoadOrJunction(x, z - 1500);
		pedestrian_roads.south = (short)ROADS_GetRoadOrJunction(x, z + 1500);
		pedestrian_roads.east = (short)ROADS_GetRoadOrJunction(x + 1500, z);
		pedestrian_roads.west = (short)ROADS_GetRoadOrJunction(x - 1500, z);
		ROADS_GetRouteData(x, z, &route);
		if (!(Random(1) & 1) && (modelpointers[route.type]->flags2 & MODEL_FLAG_GRASS))
		{
			ped->type = 3;
			ped->speed = 30;
		}
		else
		{
			ped->type = 2;
			ped->speed = 10;
		}
		if (!(index & 3))
			ped->flags |= 0x4000;
		PedestrianActionInit_WalkToTarget(ped);
		ped->dir.vy &= 0x3FF;
	}
}

// [0x5F3F8] [D]
void HandlePedestrians(void)
{
	PEDESTRIAN *ped;
	int i;
	int flags;
	short dir;
	int index;
	CAR_DATA *car;
	int hitSpeed;
	short scale;
	int lookX, lookZ;
	short angle;
	int type;

	basic_car_interest = (car_data[0].st[7] >> 10) + 0;
	BuildCarCollisionBox();
	if (ping_in_pedestrians)
		PingInPedestrians();
	ped = pedestrians;
	for (i = 19; i >= 0; i--, ped++)
	{
		if (!(ped->flags & 0x10))
			continue;
		CalculatePedestrianInterest(ped);
		flags = ped->flags;
		if (flags & 0x40)
		{
			PedReachedCameraTarget(ped, &mcsData);
		}
		else
		{
			if (!(flags & 0x1000))
			{
				CalculatePedestrianInterest(ped);
				if (ped->type != 6)
				{
					int speed = ped->speed;
					dir = ((*(int *)&ped->speed & 0xFFFF00) == 0x90000) ? ped->dir.vy + 2048 : ped->dir.vy + 1850;
					lookX = ped->position.vx + ((500 * rcossin_tbl[2 * (dir & 0xFFF)]) >> 12);
					lookZ = ped->position.vz + ((500 * rcossin_tbl[2 * (dir & 0xFFF) + 1]) >> 12);
					if (IsPavement(lookX, lookZ))
					{
						ped->doing_turn = 0;
						ped->finished_turn++;
						if (ped->finished_turn >= 9)
						{
							short newDir = (short)((ped->dir.vy + 512) & 0xFC00);
							ped->dir.vy = newDir;
							ped->velocity.vx = (short)((speed * rcossin_tbl[2 * ((newDir + 2048) & 0xFFF)]) >> 12);
							ped->velocity.vz = (short)((speed * rcossin_tbl[2 * ((newDir + 2048) & 0xFFF) + 1]) >> 12);
							ped->finished_turn = 9;
						}
					}
					else
					{
						int turn = -128;
						if ((*(int *)&ped->speed & 0xFFFF00) == 0x90000)
						{
							int check = 2 * ((ped->dir.vy + 2560) & 0xFFF);
							lookX = ped->position.vx + ((500 * rcossin_tbl[check]) >> 12);
							lookZ = ped->position.vz + ((500 * rcossin_tbl[check + 1]) >> 12);
							if (IsPavement(lookX, lookZ))
								ped->flags |= 0x2000;
							else
								ped->flags &= ~0x2000;
						}
						if (ped->flags & 0x2000)
							turn = 128;
						if (ped->doing_turn >= 32)
						{
							ped->velocity.vx = (short)((speed * rcossin_tbl[2 * ((ped->dir.vy + 2048) & 0xFFF)]) >> 12);
							ped->velocity.vz = (short)((speed * rcossin_tbl[2 * ((ped->dir.vy + 2048) & 0xFFF) + 1]) >> 12);
						}
						else
						{
							SetPedestrianTurn(ped, turn);
							ped->doing_turn++;
						}
						ped->finished_turn = 0;
					}
				}
			}
			car = FindCarHittingPedestrian(ped);
			if (car)
			{
				hitSpeed = 25;
				if (car == car_data && !(ped->flags & 0x1000))
				{
					scale = gPlayerSirenOn ? 2048 : 4096;
					NoteFelony(&felonyData, 1, scale);
					gPlayerHitPedestrian = 1;
				}
				{
					int vx = car->st[7];
					int vz = car->st[9];
					int cross = (vz * (car->location.vx - ped->position.vx)
						- vx * (car->location.vz - ped->position.vz) + 2048) >> 12;
					angle = (short)(((~cross >> 31) & 0x800) - ratan2(vz, vx));
				}
				ped->dir.vy = angle & 0xFFF;
				ped->velocity.vy = 0;
				if (ped->flags & 0x1000)
				{
					hitSpeed = (ped->frame1 < 3) ? 25 : 50;
				}
				ped->velocity.vx = (short)((hitSpeed * rcossin_tbl[2 * ((ped->dir.vy + 2048) & 0xFFF)]) >> 12);
				ped->velocity.vz = (short)((hitSpeed * rcossin_tbl[2 * ((ped->dir.vy + 2048) & 0xFFF) + 1]) >> 12);
				if (!(ped->flags & 0x1000))
				{
					ped->frame1 = 0;
					ped->motion = MotionCaptureData[1];
				}
				ped->flags |= 0x1000;
				if (ped->type == 6)
				{
					seated_pedestrian[ped->seat_index].index = -1;
					ped->type = 2;
					ped->speed = 20;
				}
			}
		}
		switch (ped->type)
		{
		case 2: case 3: case 4:
			PedestrianAction_WalkToTarget(ped);
			break;
		case 6:
			StepPedestrianAnimation(ped);
			break;
		default:
			break;
		}
		if ((ped->flags & 0x10)
			&& (ped->position.vx - car_data[0].location.vx) * (ped->position.vx - car_data[0].location.vx)
			 + (ped->position.vz - car_data[0].location.vz) * (ped->position.vz - car_data[0].location.vz) > 729864256)
		{
			DestroyPedestrian(ped);
		}
	}
	(void)index;
	(void)type;
}

// [0x5FA9C] [D]
void CalculatePedestrianInterest(PEDESTRIAN *pPed)
{
	int dx, dz;
	int dist;
	int interest;
	int flags;
	int headAngle;

	dx = pPed->position.vx - car_data[0].location.vx;
	if (dx < 0) dx = -dx;
	dz = pPed->position.vz - car_data[0].location.vz;
	if (dz < 0) dz = -dz;
	dist = dx + dz;
	interest = (dist < 6001) ? 6000 - dist : 0;
	flags = pPed->flags;
	if (flags & 0x1000)
	{
		pPed->head_rot = (short)(-ratan2(dz, dx) - 1024);
		return;
	}
	if (interest + basic_car_interest < 3000 && !(flags & 0x40))
	{
		pPed->head_rot = (short)(pPed->dir.vy + 2048);
		return;
	}
	pPed->interest = (short)(interest + basic_car_interest);
	headAngle = -ratan2(dz, dx) - 1024;
	pPed->head_rot = (short)headAngle;
	{
		int diff = ((pPed->dir.vy - headAngle + 2048) & 0xFFF) - 1201;
		if ((interest + basic_car_interest) == 100000 && diff >= 0x69F)
			pPed->head_rot = (short)(pPed->dir.vy + 2048);
	}
}

// [0x5FBE0] [D]
int CalcPedestrianDirection(int last_dir, int wx, int wz, VECTOR *target)
{
	int count;
	int directions;
	int choice;
	int mask;
	int cellX, cellZ;

	count = 0;
	directions = 0;
	if (pedestrian_roads.west == -32768) { directions |= 1; count++; }
	if (pedestrian_roads.east == -32768) { directions |= 2; count++; }
	if (pedestrian_roads.north == -32768) { directions |= 4; count++; }
	if (pedestrian_roads.south == -32768) { directions |= 8; count++; }
	mask = directions & last_dir;
	if (mask)
	{
		directions = mask;
	}
	else if (count >= 2)
	{
		choice = Random(0) % count + 1;
		mask = 16;
		while (choice)
		{
			mask >>= 1;
			if (directions & mask)
				--choice;
		}
		directions &= mask;
	}
	cellX = (wx + RoadMapUnitXMid) / 1500;
	cellZ = (RoadMapUnitZMid + 750 - wz) / 1500;
	switch (directions)
	{
	case 1:
		target->vx = 1500 * (cellX - 1) + 750 - RoadMapUnitXMid;
		target->vz = RoadMapUnitZMid - (1500 * cellZ + 750);
		break;
	case 2:
		target->vx = 1500 * (cellX + 1) + 750 - RoadMapUnitXMid;
		target->vz = RoadMapUnitZMid - 1500 * cellZ;
		break;
	case 4:
		target->vx = 1500 * cellX + 750 - RoadMapUnitXMid;
		target->vz = RoadMapUnitZMid - 1500 * (cellZ + 1);
		break;
	case 8:
		target->vx = 1500 * cellX + 750 - RoadMapUnitXMid;
		target->vz = RoadMapUnitZMid - 1500 * (cellZ - 1);
		break;
	default:
		break;
	}
	target->vy = 0;
	return directions;
}

// [0x5FECC] [D]
void PedestrianRandomAction(PEDESTRIAN *pPed)
{
	int value;
	int index;

	value = Random(0);
	index = (value < 0) ? (value + 7) >> 3 : value >> 3;
	index = value - 8 * index;
	if (pPed->type >= 1 && pPed->type <= 5)
		pedRandomActionFuncs[index](pPed);
}

// [0x5FF70] [D]
void j__PedestrianAction_WalkToTarget(PEDESTRIAN *pPed)
{
	PedestrianAction_WalkToTarget(pPed);
}

// [0x5FF90] [D]
void j__StepPedestrianAnimation(PEDESTRIAN *pPed)
{
	StepPedestrianAnimation(pPed);
}

// [0x5FFB0] [D]
void PedestrianActionInit_WalkToTarget(PEDESTRIAN *pPed)
{
	int direction;
	int count;
	int index;

	direction = CalcPedestrianDirection(0, pPed->position.vx, pPed->position.vz, &pPed->target);
	if (direction)
	{
		pPed->last_dir = (short)direction;
		CorrectPathPosition(pPed, &pPed->position);
		CorrectTargetPosition(pPed, &pPed->target);
		CorrectPedDirection(pPed);
		InitPedestrianMotion(pPed);
	}
	else
	{
		count = pedestrian_count;
		index = pPed->index;
		pPed->flags = 0;
		pPed->dir.vx = pPed->dir.vy = pPed->dir.vz = 0;
		pedestrian_count = count - 1;
		pedestrian_list[count - 1] = index;
		if (pPed->type == 6 && seated_pedestrian[pPed->seat_index].index)
			seated_pedestrian[pPed->seat_index].index = 0;
	}
}

// [0x6009C] [D]
void CorrectPathPosition(PEDESTRIAN *pPed, VECTOR *position)
{
	int x = 1500 * ((position->vx + RoadMapUnitXMid) / 1500) + 750 - RoadMapUnitXMid;
	int z = RoadMapUnitZMid - 1500 * ((RoadMapUnitZMid + 750 - position->vz) / 1500);
	unsigned int north = ROADS_GetRoadOrJunction(x, z - 1500);
	unsigned int south = ROADS_GetRoadOrJunction(x, z + 1500);
	unsigned int west = ROADS_GetRoadOrJunction(x - 1500, z);
	unsigned int east = ROADS_GetRoadOrJunction(x + 1500, z);
	int lastDir = pPed->last_dir;

	switch (lastDir)
	{
	case 2:
		if (south > 0x7FFF) { pPed->flags &= ~0x100; position->vz = z - 350; }
		else { pPed->flags |= 0x100; position->vz = z + 550; }
		break;
	case 1:
		if (north > 0x7FFF) { pPed->flags &= ~0x100; position->vz = z + 350; }
		else { pPed->flags |= 0x100; position->vz = z - 550; }
		break;
	case 4:
		if (east > 0x7FFF) { pPed->flags &= ~0x100; position->vx = x - 350; }
		else { pPed->flags |= 0x100; position->vx = x + 550; }
		break;
	case 8:
		if (west > 0x7FFF) { pPed->flags &= ~0x100; position->vx = x + 350; }
		else { pPed->flags |= 0x100; position->vx = x - 550; }
		break;
	default:
		break;
	}
}

// [0x60328] [D]
void CorrectTargetPosition(PEDESTRIAN *pPed, VECTOR *target)
{
	int x = 1500 * ((target->vx + RoadMapUnitXMid) / 1500) + 750 - RoadMapUnitXMid;
	int z = RoadMapUnitZMid - 1500 * ((RoadMapUnitZMid + 750 - target->vz) / 1500);

	ROADS_GetRoadOrJunction(x, z - 1500);
	ROADS_GetRoadOrJunction(x, z + 1500);
	ROADS_GetRoadOrJunction(x - 1500, z);
	ROADS_GetRoadOrJunction(x + 1500, z);
	switch (pPed->last_dir)
	{
	case 2:
		target->vx = x + 550;
		target->vz = z + 550;
		break;
	case 1:
		target->vx = x - 550;
		target->vz = z - 550;
		break;
	case 4:
		target->vx = x - 350;
		target->vz = z - 350;
		break;
	case 8:
		target->vx = x + 350;
		target->vz = z + 350;
		break;
	default:
		break;
	}
}

// [0x604B0] [D]
int sub_604B0(unsigned char *actionState)
{
	switch (actionState[86])
	{
	case 1: case 2: case 3: case 4: case 5:
		return 1;
	default:
		return -1;
	}
}

// [0x604F8] [D]
void CorrectPedDirection(PEDESTRIAN *pPed)
{
	int vx = pPed->target.vx - pPed->position.vx;
	int vy = pPed->target.vy - pPed->position.vy;
	int vz = pPed->target.vz - pPed->position.vz;
	short angle;

	pPed->field_14 = vz;
	pPed->field_10 = vy;
	pPed->dir.vx = pPed->dir.vz = 0;
	angle = (short)((-ratan2(vz, vx) - 1024) & 0xFFF);
	pPed->dir.vy = angle;
	pPed->velocity.vx = (short)((pPed->speed * rcossin_tbl[2 * ((angle + 2048) & 0xFFF)]) >> 12);
	pPed->velocity.vz = (short)((pPed->speed * rcossin_tbl[2 * ((angle + 2048) & 0xFFF) + 1]) >> 12);
}

// [0x605D8] [D]
void BuildCarCollisionBox(void)
{
	int radius;
	int i;
	int slot;
	int x, z;
	CAR_DATA *car;
	CIV_STATE *ai;
	CAR_COLLISION_BOX *box;

	radius = gPlayerSirenOn ? 1200 : 400;
	collision_car_ptr[0] = car_data;
	x = car_data[0].location.vx + (car_data[0].st[7] >> 8);
	z = car_data[0].location.vz + (car_data[0].st[9] >> 8);
	collision_box[0].min_x = x - radius;
	collision_box[0].min_z = z - radius;
	collision_box[0].max_x = x + radius;
	collision_box[0].max_z = z + radius;
	radius = gPlayerSirenOn ? 1200 : 400;
	x = car_data[0].location.vx + (car_data[0].st[7] >> 9);
	z = car_data[0].location.vz + (car_data[0].st[9] >> 9);
	collision_box[1].min_x = x - radius;
	collision_box[1].max_x = x + radius;
	collision_box[1].min_z = z - radius;
	collision_box[1].max_z = z + radius;
	i = 2;
	collision_car_ptr[1] = car_data;
	slot = CameraCnt & 3;
	while (slot < 25)
	{
		ai = &civilian_ai_data[slot];
		if (ai->ctrlState)
		{
			car = &car_data[slot];
			radius = gPlayerSirenOn ? 1200 : 400;
			x = car->location.vx + (car->st[7] >> 8);
			z = car->location.vz + (car->st[9] >> 8);
			box = &collision_box[i];
			box->min_x = x - radius;
			box->min_z = z - radius;
			box->max_x = x + radius;
			box->max_z = z + radius;
			collision_car_ptr[i] = car;
			++i;
		}
		slot += 4;
	}
	num_collision_boxes = i;
}

// [0x607AC] [D]
CAR_DATA *FindCarHittingPedestrian(PEDESTRIAN *pPed)
{
	int i;

	for (i = 0; i < num_collision_boxes; i++)
	{
		if (PointInCollisionBox(&pPed->position, &collision_box[i]))
			return collision_car_ptr[i];
	}
	return 0;
}

// [0x60840] [D]
int PointInCollisionBox(VECTOR *pos, CAR_COLLISION_BOX *box)
{
	if (pos->vx >= box->min_x && box->max_x >= pos->vx)
		return pos->vz >= box->min_z && box->max_z >= pos->vz;
	return 0;
}

// [0x608A4] [D]
void StepPedestrianAnimation(PEDESTRIAN *pPed)
{
	if (pPed->wait)
	{
		pPed->wait--;
	}
	else
	{
		pPed->frame1 += pPed->motion[1];
		if (pPed->frame1 >= 2 * (*pPed->motion - 1))
		{
			pPed->frame1 = 0;
			pPed->wait = Random(1);
		}
	}
}

// [0x60920] [D]
void PedestrianAction_WalkToTarget(PEDESTRIAN *pPed)
{
	int ground;
	int speed;

	if (pauseflag)
		return;
	pPed->position.vx += pPed->velocity.vx;
	pPed->position.vz += pPed->velocity.vz;
	ground = MapHeight(&pPed->position);
	speed = 40 - ground;
	if (pPed->position.vy < speed || (pPed->flags & 0x1000))
	{
		pPed->position.vy += pPed->velocity.vy;
		pPed->velocity.vy += 8;
	}
	if (speed < pPed->position.vy)
	{
		pPed->position.vy = speed;
		pPed->velocity.vy = 10;
	}
	if (!(pPed->flags & 0x1000))
		goto animate;
	if (pPed->frame1 == 2)
	{
		pPed->velocity.vx = (short)(2 * pPed->velocity.vx);
		pPed->velocity.vz = (short)(2 * pPed->velocity.vz);
	}
	else if (pPed->frame1 == 14)
	{
		pPed->velocity.vx >>= 1;
		pPed->velocity.vz >>= 1;
	}
	if (pPed->frame1 >= 2 * (*pPed->motion - 2))
	{
		NewTarget(pPed);
		pPed->motion = (pPed->type == 2) ? MotionCaptureData[0] : MotionCaptureData[2];
		pPed->flags &= ~0x1000;
	}
animate:
	pPed->frame1 += pPed->motion[1];
	if (pPed->frame1 >= 2 * (*pPed->motion - 1))
		pPed->frame1 = 0;
}

// [0x60AD4] [D]
int IsPavement(int x, int z)
{
	if (car_data[0].location.vx - 250 >= x || x >= car_data[0].location.vx + 250
		|| car_data[0].location.vz - 250 >= z || z >= car_data[0].location.vz + 250)
	{
		if (ROADS_GetRoadOrJunction(x, z) == -32768)
		{
			if ((ROADS_GetRoadOrJunction(x - 300, z - 300) << 16) > 0)
				return 1;
			if ((ROADS_GetRoadOrJunction(x + 300, z - 300) << 16) > 0)
				return 1;
			return ((ROADS_GetRoadOrJunction(x - 300, z + 300) << 16) > 0)
				|| ((ROADS_GetRoadOrJunction(x - 300, z + 300) << 16) > 0);
		}
	}
	return 0;
}

// [0x60C18] [D]
void SetPedestrianTurn(PEDESTRIAN *pPed, int turn)
{
	int vx, vz;
	short dir;

	vx = pPed->position.vx;
	vz = pPed->velocity.vz;
	dir = (short)((pPed->dir.vy + turn) & 0xFFF);
	pPed->dir.vy = dir;
	pPed->position.vz -= vz;
	pPed->position.vx -= pPed->velocity.vx;
	pPed->velocity.vx = (short)((pPed->speed * rcossin_tbl[2 * ((dir + 2048) & 0xFFF)]) >> 12);
	pPed->velocity.vz = (short)((pPed->speed * rcossin_tbl[2 * ((dir + 2048) & 0xFFF) + 1]) >> 12);
}

// [0x60C9C] [D]
void PedReachedCameraTarget(PEDESTRIAN *pPed, MCS_DATA *mcs)
{
	int speed = pPed->speed;
	int dz = mcs->cameras[0].field_20 - pPed->position.vz;
	int dx = mcs->cameras[0].field_18 - pPed->position.vx;
	int distance;
	int count;
	int index;
	short angle;

	if (mcs->field_70 == pPed && (mcs->cameras[0].field_36 & 3) == 1)
		SetMCSCameraProgress(mcs->cameras, &pPed->position);
	distance = dx + 19;
	if (distance < 0x27 && dz < 20)
	{
		if (dz >= -19)
		{
			count = pedestrian_count;
			index = pPed->index;
			pPed->flags = 0;
			pPed->dir.vx = pPed->dir.vy = pPed->dir.vz = 0;
			pedestrian_count = count - 1;
			pedestrian_list[count - 1] = index;
			if (pPed->type == 6 && seated_pedestrian[pPed->seat_index].index)
				seated_pedestrian[pPed->seat_index].index = 0;
			--mcs->field_d0;
		}
	}
	angle = (short)((-ratan2(dz, dx) - 1024) & 0xFFF);
	pPed->dir.vy = angle;
	pPed->velocity.vx = (short)((speed * rcossin_tbl[2 * ((angle + 2048) & 0xFFF)]) >> 12);
	pPed->velocity.vz = (short)((speed * rcossin_tbl[2 * ((angle + 2048) & 0xFFF) + 1]) >> 12);
}

// [0x60E4C] [D]
SEATED_PEDESTRIANS *FindSeated(void)
{
	SEATED_PEDESTRIANS *seat;
	int tries;

	if (GameLevel == 7)
		return 0;
	if (!seated_pedestrian)
		return 0;
	if (!(Random((unsigned char)seated_pedestrian) & 1))
		return 0;
	tries = 3;
	while (1)
	{
		seat = &seated_pedestrian[++seated_count];
		if (seat->rotation == 9999)
		{
			seated_count = 0;
			seat = seated_pedestrian;
		}
		if (!seat->index)
		{
			--tries;
			int dx = (seat->x - car_data[0].location.vx) >> 12;
			int dz = (seat->z - car_data[0].location.vz) >> 12;
			if (dx * dx + dz * dz - 11 < 0x1D)
				break;
		}
		if (!tries)
			return 0;
	}
	add_seated(seat, (unsigned char)seated_count);
	return seat;
}

// [0x60F54] [D]
void add_seated(SEATED_PEDESTRIANS *seat, unsigned char seatIndex)
{
	int slot;
	PEDESTRIAN *ped;

	if (pedestrian_count >= 20)
		return;
	slot = pedestrian_list[pedestrian_count++];
	ped = &pedestrians[slot];
	ped->flags = 16;
	if (slot != -1)
	{
		seat->index = (char)(slot + 1);
		ped->type = 6;
		ped->speed = 0;
		ped->velocity.vx = ped->velocity.vy = ped->velocity.vz = 0;
		ped->dir.vy = seat->rotation;
		ped->position.vx = seat->x - ((45 * rcossin_tbl[2 * (seat->rotation & 0xFFF)]) >> 11);
		ped->position.vz = seat->z - ((45 * rcossin_tbl[2 * (seat->rotation & 0xFFF) + 1]) >> 11);
		ped->position.vy = -MapHeight(&ped->position);
		ped->index = (short)slot;
		ped->seat_index = seatIndex;
		InitPedestrianMotion(ped);
	}
}

// [0x610A4] [D]
void NewTarget(PEDESTRIAN *pPed)
{
	int speed;
	int index;
	short newDir;
	char turns;
	int x, z;

	speed = pPed->speed + 7;
	while (1)
	{
		index = 2 * ((pPed->dir.vy + 2048) & 0xFFF);
		x = pPed->position.vx + ((125 * rcossin_tbl[index]) >> 9);
		z = pPed->position.vz + ((125 * rcossin_tbl[index + 1]) >> 9);
		if (IsPavement(x, z))
			break;
		newDir = (short)(pPed->dir.vy + 128);
		turns = pPed->doing_turn + 1;
		pPed->doing_turn = turns;
		pPed->dir.vy = newDir;
		if (turns >= 32)
			return;
	}
	pPed->position.vx -= pPed->velocity.vx;
	pPed->position.vz -= pPed->velocity.vz;
	index = 2 * ((pPed->dir.vy + 2048) & 0xFFF);
	pPed->velocity.vx = (short)((speed * rcossin_tbl[index]) >> 12);
	pPed->velocity.vz = (short)((speed * rcossin_tbl[index + 1]) >> 12);
	pPed->doing_turn = 32;
}

// [0x61214] [D]
void ProcessChairLump(SEATED_PEDESTRIANS *chairLump)
{
	seated_pedestrian = chairLump;
}
