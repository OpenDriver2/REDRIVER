#include "driver.h"
/* IDA folder: GAME\OBJCOLL.C, addresses 0x4A9F4-0x4C21C.
   Driver 1 PSX - scenery cell lookup, building boxes and camera collision.

   CheckScenaryCollisions collects the cell objects of the 2x2 cells around the car (four sorted
   lists merged into one), turns the collision packets of the near ones into building boxes,
   merges boxes that touch (so the car can't catch the seam) and collides the car with them
   (bcollide.c). For the camera (car 25) the boxes pull the camera in towards the player car,
   and with no hit it moves back out to gCameraMaxDistance. */

#include "../dr_types.h"

/* Data in address order. Globals whose main user is this file are defined here;
   the rest belong to the map/model/game subsystems and stay extern. */
int NumEventCellObjects;				/* 0x971d0 */
CELL_OBJECT **cell_list_buffer;			/* 0x974a4 */
short gLastModelCollisionCheck;			/* 0x974a8 */
int gCameraBoxOverlap;					/* 0x974ac */
int copcount;							/* 0x974b0 */
CELL_OBJECT EventCellObjects[8];		/* 0xa7abc */
CELL_OBJECT *coplist[60];				/* 0xbbf14 */
BUILDING_BOX pbbox[60];					/* 0xbc004 */
int cell_list_count[5];					/* 0xbc784 */
int cell_list_start[5];					/* 0xbc798 */

#define MAX_BBOXES			60
#define MIN_CAMERA_DIST		260

#define OBJECT_CLEARANCE	580		/* added to a model's bounding sphere for the clearance tests */

/* Data owned by this file: the IDB types and initial values, in address order. */
int maxcopcount;	/* 0x96C50 */

// [0x4A9F4] [D]
// 1 when no collidable object of the cell around position (cell centres at half a cell) is within
// its bounding sphere + OBJECT_CLEARANCE in x/z; 1 too when the cell's region is not loaded.
int CellEmpty(IVECTOR *position)
{
	int cellx, cellz;
	int regx, regz;
	int barrel;
	unsigned short index;
	CELL_DATA *cell;
	CELL_OBJECT *cop;
	MODEL *model;
	int dx, dz, radius;

	cellx = (position->vx + units_across_halved - CELL_SIZE / 2) / CELL_SIZE;
	cellz = (position->vz + units_down_halved - CELL_SIZE / 2) / CELL_SIZE;
	regx = cellx / region_size;
	regz = cellz / region_size;
	barrel = (regx & 1) + (regz & 1) * 2;

	if (RoadMapRegions[barrel] != regx + regz * (cells_across / region_size))
		return 1;

	index = cell_ptrs[barrel * region_size * region_size + (cellx - regx * region_size) +
		(cellz - regz * region_size) * region_size];

	while (index != 0xFFFF)
	{
		cell = &cells[index];
		cop = (CELL_OBJECT *)cell_objects + cell->num;
		model = modelpointers[cop->type];

		if (model->collision_block != 0)
		{
			dx = cop->pos.vx - position->vx;
			dz = cop->pos.vz - position->vz;
			radius = model->bounding_sphere + OBJECT_CLEARANCE;

			if (dx * dx + dz * dz < radius * radius)
				return 0;
		}

		index = cell->next;
	}

	return 1;
}

// [0x4AC88] [D]
int MergeCellObjectLists(int a, int b, int dst)
{
	int ia, ib, out;
	int na, nb;
	CELL_OBJECT *ca, *cb;
	CELL_OBJECT **v;

	// two lists sorted by address into one, without the objects that are in both
	ia = cell_list_start[a];
	ib = cell_list_start[b];
	out = cell_list_start[dst];
	na = cell_list_count[a];
	nb = cell_list_count[b];

	if (out < 299)
	{
		v = cell_list_buffer + out;

		for (;;)
		{
			ca = na != 0 ? cell_list_buffer[ia] : (CELL_OBJECT *)-8;

			if (na == 0 && nb == 0)
				break;

			cb = nb != 0 ? cell_list_buffer[ib] : (CELL_OBJECT *)-8;

			if (ca == cb)
			{
				ia++;
				na--;
				ib++;
				nb--;
				*v++ = cb;
			}
			else if (ca >= cb)
			{
				ib++;
				nb--;
				*v++ = cb;
			}
			else
			{
				ia++;
				na--;
				*v++ = ca;
			}

			if (++out >= 299)
				break;
		}
	}

	out -= cell_list_start[dst];
	cell_list_count[dst] = out;

	return out;
}

// [0x4ad94] [D] [A]
void CheckScenaryCollisions(int id)
{
	CAR_DATA *cp;
	CELL_OBJECT *cop;
	MODEL *model;
	COLLISION_PACKET *collide;
	BUILDING_BOX building;
	BUILDING_BOX *bbox;
	CELL_OBJECT **pcl;
	CELL_DATA *cdp;
	IMATRIX *m;
	IVECTOR pos;
	IVECTOR offset;
	int playerX, playerZ;
	int oldX, oldZ;
	int cellx, cellz;
	int regionX, regionZ;
	int barrel;
	int cell;
	int count;
	int num;
	int num_cb;
	int radius;
	int dx, dz;
	int yang;
	int tries;
	int expand;
	int speed;
	int i, j, k, n;

	playerX = car_data[0].where.t[0];
	playerZ = car_data[0].where.t[2];

	if (ghost_mode || (id == 0 && playerghost))
		return;

	cp = &car_data[id];

	copcount = 0;
	gCameraBoxOverlap = -1;

	for (i = 0; i < MAX_BBOXES; i++)
		pbbox[i].xsize = 0;

	pos.vx = cp->where.t[0];
	pos.vy = cp->where.t[1];
	pos.vz = cp->where.t[2];

	// the objects of the 2x2 cells around the car, one list per cell
	count = 0;
	n = 0;

	cellx = (pos.vx + units_across_halved - 1500) / 3000;

	for (i = 0; i < 2; i++, cellx++)
	{
		cellz = (pos.vz + units_down_halved - 1500) / 3000;

		for (j = 0; j < 2; j++, cellz++)
		{
			regionX = cellx / region_size;
			regionZ = cellz / region_size;

			barrel = (regionX & 1) + 2 * (regionZ & 1);
			cell = cell_ptrs[barrel * region_size * region_size + cellx % region_size + (cellz % region_size) * region_size];

			cell_list_start[n++] = count;

			if (RoadMapRegions[barrel] == regionX + regionZ * (cells_across / region_size) && cell != 0xFFFF)
			{
				pcl = &cell_list_buffer[count];

				while (count < 296)
				{
					cdp = &cells[cell];

					count++;
					*pcl++ = (CELL_OBJECT *)(cell_objects + sizeof(CELL_OBJECT) * cdp->num);

					cell = cdp->next;

					if (cell == 0xFFFF)
						break;
				}
			}
		}
	}

	// one list, each object once
	cell_list_start[4] = count;
	cell_list_count[4] = 0;

	cell_list_count[0] = cell_list_start[1] - cell_list_start[0];
	cell_list_count[1] = cell_list_start[2] - cell_list_start[1];
	cell_list_count[2] = cell_list_start[3] - cell_list_start[2];
	cell_list_count[3] = count - cell_list_start[3];

	MergeCellObjectLists(0, 1, 4);
	MergeCellObjectLists(2, 4, 0);
	MergeCellObjectLists(0, 3, 4);

	num = cell_list_count[4];

	// NOTE: a packet of another type than a box or a cylinder uses the box of the packet
	// before it (not initialised in the binary)
	memset(&building, 0, sizeof(building));

	for (k = 0; k < num + NumEventCellObjects; k++)
	{
		if (k < num)
			cop = cell_list_buffer[cell_list_start[4] + k];
		else
			cop = &EventCellObjects[k - num];

		model = modelpointers[cop->type];

		if (id == 23 && GameType == GT_DIRTTRACK && (model->flags2 & MODEL_FLAG_SMASHABLE))
			continue;

		if ((unsigned int)(model->num_vertices - 3) >= 300
			|| model->num_point_normals >= 300
			|| model->num_polys >= 300
			|| model->collision_block == 0)
		{
			continue;
		}

		// the camera indoors stays above the road
		if (id == CAMERA_CAR_ID && (model->flags2 & MODEL_FLAG_INDOORS)
			&& (GameLevel == 3
				|| (GameLevel == 5 && camera_position.vz > -445000)
				|| (GameLevel == 1 && cp->where.t[2] > 238000)))
		{
			pos.vy = MapHeight(&pos) + 500;
			cp->where.t[1] = pos.vy;
		}

		radius = model->bounding_sphere + cp->speed + OBJECT_CLEARANCE;

		dx = cop->pos.vx - pos.vx;
		dz = cop->pos.vz - pos.vz;

		if (dx * dx + dz * dz >= radius * radius)
			continue;

		num_cb = *(int *)model->collision_block;
		collide = (COLLISION_PACKET *)(model->collision_block + 4);

		for (i = 0; i < num_cb; i++, collide++)
		{
			if (collide->type == COLLISION_CYLINDER)
			{
				offset.vx = collide->xpos;
				offset.vy = collide->ypos;
				offset.vz = collide->zpos;

				ISetRotMatrix(&matrixtable[-cop->yang & 0x3F]);
				IMatrixRotate(&offset);

				building.pos.vx = cop->pos.vx + offset.vx;
				building.pos.vy = cop->pos.vy + offset.vy;
				building.pos.vz = cop->pos.vz + offset.vz;

				building.xsize = collide->xsize / 2;
				building.zsize = collide->xsize / 2;

				yang = cop->yang;
			}
			else if (collide->type == COLLISION_BOX)
			{
				m = &matrixtable[-cop->yang & 0x3F];

				offset.vx = (collide->xpos * m->m[0][0] + collide->zpos * m->m[2][0]) / 4096;
				offset.vz = (collide->xpos * m->m[0][2] + collide->zpos * m->m[2][2]) / 4096;

				building.pos.vx = cop->pos.vx + offset.vx;
				building.pos.vy = cop->pos.vy + collide->ypos;
				building.pos.vz = cop->pos.vz + offset.vz;

				building.xsize = collide->zsize / 2;
				building.zsize = collide->xsize / 2;

				yang = cop->yang + collide->yang;
			}

			// another packet type keeps all of the box of the packet before, theta and height too
			if (collide->type == COLLISION_CYLINDER || collide->type == COLLISION_BOX)
			{
				building.theta = (yang << 6) & 0xFFF;
				building.height = collide->ysize;

				gLastModelCollisionCheck = cop->type;
			}

			if (id == CAMERA_CAR_ID)
			{
				// the camera: no chairs, smashables or thin objects; the boxes are a bit bigger
				if ((modelpointers[cop->type]->flags2 & (MODEL_FLAG_CHAIR | MODEL_FLAG_SMASHABLE))
					|| (building.xsize < 101 && building.zsize < 101))
				{
					goto next_packet;
				}

				building.xsize += 100;
				building.zsize += 100;

				if (copcount >= MAX_BBOXES)
				{
					// NOTE: the binary passes coplist[copcount] (one past the end, the first
					// word of pbbox); this object is passed instead
					tries = 5;

					while (gCameraDistance >= MIN_CAMERA_DIST && CarBuildingCollision(cp, &building, cop) && tries > 0)
					{
						gCameraDistance -= gCameraBoxOverlap;

						if (gCameraDistance < MIN_CAMERA_DIST)
							gCameraDistance = MIN_CAMERA_DIST;

						cp->where.t[0] = playerX + ((gCameraDistance * RSIN(cp->direction) / 2 + 2048) >> 12);
						cp->where.t[2] = playerZ + ((gCameraDistance * RCOS(cp->direction) / 2 + 2048) >> 12);

						tries--;
					}

					goto next_packet;
				}
			}
			else if (copcount >= MAX_BBOXES || (modelpointers[cop->type]->flags2 & MODEL_FLAG_SMASHABLE))
			{
				if (CarBuildingCollision(cp, &building, cop))
					cp->needsDenting = 1;

				goto next_packet;
			}

			pbbox[copcount] = building;
			coplist[copcount] = cop;
			copcount++;

		next_packet:
			if (maxcopcount < copcount)
				maxcopcount = copcount;
		}
	}

	for (i = 0; i < copcount; i++)
	{
		if (!pbbox[i].xsize)
			continue;

		for (j = i + 1; j < copcount; j++)
		{
			if (pbbox[j].xsize && MergeAllBoxes(pbbox, j, i, id))
				break;
		}
	}

	if (id != CAMERA_CAR_ID)
	{
		for (i = 0; i < copcount; i++)
		{
			if (pbbox[i].xsize && CarBuildingCollision(cp, &pbbox[i], coplist[i]))
				cp->needsDenting = 1;
		}

		return;
	}

	// the camera: pull it in towards the player car while it is in a box (the last box first)
	for (i = copcount - 1; i >= 0; i--)
	{
		bbox = &pbbox[i];

		if (!bbox->xsize)
			continue;

		tries = 5;

		if (gCameraDistance < MIN_CAMERA_DIST)
			continue;

		while (CarBuildingCollision(cp, bbox, coplist[i]) && tries > 0)
		{
			gCameraDistance -= gCameraBoxOverlap;

			if (gCameraDistance < MIN_CAMERA_DIST)
				gCameraDistance = MIN_CAMERA_DIST;

			cp->where.t[0] = playerX + ((gCameraDistance * RSIN(cp->direction) / 2 + 2048) >> 12);
			cp->where.t[2] = playerZ + ((gCameraDistance * RCOS(cp->direction) / 2 + 2048) >> 12);

			tries--;
		}
	}

	// no hit: move it back out, unless that puts it in a box
	if (gCameraBoxOverlap == -1 && gCameraDistance < gCameraMaxDistance && (pauseflag == 0 || NoPlayerControl == 0))
	{
		oldX = cp->where.t[0];
		oldZ = cp->where.t[2];

		speed = ABS(car_data[0].speed);

		if (speed >= 10 && gCameraMaxDistance >= gCameraDistance + 30)
			expand = 20;
		else
			expand = 10;

		gCameraDistance += expand;

		if (gCameraDistance > gCameraMaxDistance)
			gCameraDistance = gCameraMaxDistance;

		cp->where.t[0] = car_data[0].where.t[0] + ((gCameraDistance * RSIN(cp->direction) / 2 + 2048) >> 12);
		cp->where.t[2] = car_data[0].where.t[2] + ((gCameraDistance * RCOS(cp->direction) / 2 + 2048) >> 12);

		for (i = 0; i < copcount; i++)
		{
			if (pbbox[i].xsize && CarBuildingCollision(cp, &pbbox[i], coplist[i]))
			{
				gCameraDistance -= expand;

				if (gCameraDistance < MIN_CAMERA_DIST)
					gCameraDistance = MIN_CAMERA_DIST;

				cp->where.t[0] = oldX;
				cp->where.t[2] = oldZ;
				break;
			}
		}
	}
}

// [0x4bd48] [D]
int MergeAllBoxes(BUILDING_BOX *bbox, int a, int b, int id)
{
	BUILDING_BOX *bb0, *bb1;
	int carx, carz;
	int sign, t;
	int xmin, xmax, ymin, ymax, zmin, zmax;

	bb0 = &bbox[a];
	bb1 = &bbox[b];

	// axis aligned boxes only
	if ((bb0->theta & 0x3FF) || (bb1->theta & 0x3FF))
		return 0;

	if (ABS(car_data[id].where.t[1] + bb0->pos.vy) > bb0->height / 2)
		return 0;

	if (ABS(car_data[id].where.t[1] + bb1->pos.vy) > bb1->height / 2)
		return 0;

	if (!(bb0->theta & 0x400))
	{
		t = bb0->xsize;
		bb0->xsize = bb0->zsize;
		bb0->zsize = t;
		bb0->theta = 1024;
	}

	if (!(bb1->theta & 0x400))
	{
		t = bb1->xsize;
		bb1->xsize = bb1->zsize;
		bb1->zsize = t;
		bb1->theta = 1024;
	}

	xmax = MAX(bb0->pos.vx + bb0->xsize, bb1->pos.vx + bb1->xsize);
	zmax = MAX(bb0->pos.vz + bb0->zsize, bb1->pos.vz + bb1->zsize);
	ymax = MAX(bb0->pos.vy + bb0->height / 2, bb1->pos.vy + bb1->height / 2);

	xmin = MIN(bb0->pos.vx - bb0->xsize, bb1->pos.vx - bb1->xsize);
	zmin = MIN(bb0->pos.vz - bb0->zsize, bb1->pos.vz - bb1->zsize);
	ymin = MIN(bb0->pos.vy - bb0->height / 2, bb1->pos.vy - bb1->height / 2);

	// the faces towards the car in line (closer than 50), along x or else along z
	carx = car_data[id].where.t[0];
	sign = (carx - bb0->pos.vx > 0) ? 1 : -1;

	if (sign != ((carx - bb1->pos.vx > 0) ? 1 : -1)
		|| (unsigned int)(bb0->pos.vx + sign * bb0->xsize - bb1->pos.vx - sign * bb1->xsize + 49) >= 99
		|| ABS(bb0->pos.vz - bb1->pos.vz) >= bb0->zsize + bb1->zsize + 50)
	{
		carz = car_data[id].where.t[2];
		sign = (carz - bb0->pos.vz > 0) ? 1 : -1;

		if (sign != ((carz - bb1->pos.vz > 0) ? 1 : -1)
			|| (unsigned int)(bb0->pos.vz + sign * bb0->zsize - bb1->pos.vz - sign * bb1->zsize + 49) >= 99
			|| ABS(bb0->pos.vx - bb1->pos.vx) >= bb0->xsize + bb1->xsize + 50)
		{
			return 0;
		}
	}

	// bb0 becomes the box around both
	bb0->pos.vx = (xmax + xmin) / 2;
	bb0->pos.vy = (ymax + ymin) / 2;
	bb0->pos.vz = (zmax + zmin) / 2;

	bb0->xsize = (xmax - xmin) / 2;
	bb0->zsize = (zmax - zmin) / 2;

	bb0->height = ABS(ymax - ymin);

	bb1->xsize = 0;

	return 1;
}

// [0x4c15c] [D]
void DoScenaryCollisions(void)
{
	CheckScenaryCollisions(0);

	// the recording car of a mission replay
	if (gMissionRecording != 0 || gMissionReplaying != 0 || ReplayMode == 8)
		CheckScenaryCollisions(23);

	CheckCivilianScenaryCollisions();
}
