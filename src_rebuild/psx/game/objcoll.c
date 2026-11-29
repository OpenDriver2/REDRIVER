#include "driver.h"
/* IDA folder: GAME\OBJCOLL.C, addresses 0x4A9F4-0x4C21C.
   Driver 1 PSX - scenery cell lookup, building boxes and camera collision.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* NOTE: no shared game-struct header may be edited here; these are file-local
   layouts with the verified IDA sizes/offsets (CAR_DATA 0x18C, CELL_OBJECT 16,
   COLLISION_PACKET 20, BUILDING_BOX 32). See psx/agents_game1/report.md. */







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

/* Other globals used here. */

/* Called externals. */

#define GT_DIRTTRACK 22

// [0x4a9f4] [D]
int CellEmpty(VECTOR *position)
{
	int x;
	int z;
	int barrel;
	int regionX;
	int regionZ;
	int index;
	int cell;
	unsigned short *entry;
	char *object;
	MODEL *model;
	int dz;
	int radius;
	int result;

	x = (position->vx + units_across_halved - 1500) / 3000;
	regionX = x / region_size;
	z = (position->vz + units_down_halved - 1500) / 3000;
	regionZ = z / region_size;

	barrel = ((regionX) & 1) + 2 * ((regionZ) & 1);
	index = barrel * region_size * region_size + (x % region_size) + (z % region_size) * region_size;
	if (RoadMapRegions[barrel] == regionX + regionZ * (cells_across / region_size))
		cell = *(short *)(2 * index + (char *)cell_ptrs);
	else
		cell = -1;
	if (cell == -1 || cell == 0xFFFF)
		return 1;

	while (1)
	{
		entry = (unsigned short *)((char *)cells + 4 * cell);
		object = cell_objects + 16 * *entry;
		model = modelpointers[*(unsigned short *)(object + 7)];
		if (model->collision_block != 0)
		{
			dz = *(int *)(object + 2) - position->vz;
			radius = model->bounding_sphere + 580;
			if ((*(int *)object - position->vx) * (*(int *)object - position->vx) + dz * dz < radius * radius)
				return 0;
		}
		cell = entry[1];
		if (cell == 0xFFFF)
			return 1;
	}
	result = 1;
	return result;
}

// [0x4ad94] [D]
void CheckScenaryCollisions(int id)
{
	BUILDING_BOX *bb;
	CAR_DATA *cp;
	int count;
	int deltaX;
	int *start;
	int cellx;
	int cellz;
	int regionX;
	int regionZ;
	int barrel;
	int cell;
	CELL_OBJECT **pcl;
	unsigned short *entry;
	int num;
	int k;
	CELL_OBJECT *cop;
	MODEL *model;
	int radius;
	int collisionBlock;
	int num_cb;
	int n;
	short *cbsize;
	short *rot;
	int rotVx;
	int rotVz;
	short yang;
	int zsize;
	int theta;
	int height;
	int tries;
	CAR_DATA *ccp;
	int v48;
	int direction;
	int bi;
	int bj;
	int bk;
	BUILDING_BOX *kbox;
	CELL_OBJECT **kcop;
	int tries2;
	int distance;
	int oldX;
	int oldZ;
	int expand;
	int m;
	BUILDING_BOX *mbox;
	CELL_OBJECT **mcop;
	int m2;
	BUILDING_BOX *m2box;
	COLLISION_PACKET *collide;
	VECTOR pos;
	BUILDING_BOX building;
	VECTOR offset;
	int playerX;
	int playerZ;

	playerX = car_data[0].where.t[0];
	playerZ = car_data[0].where.t[2];
	if (ghost_mode != 0 || (id == 0 && playerghost != 0))
		return;

	cp = &car_data[id];
	copcount = 0;
	gCameraBoxOverlap = -1;
	for (bb = pbbox; bb < &pbbox[60]; bb++)
		bb->xsize = 0;

	count = 0;
	deltaX = 0;
	start = cell_list_start;
	pos.vx = cp->where.t[0];
	pos.vy = cp->where.t[1];
	pos.vz = cp->where.t[2];
	cellx = (pos.vx + units_across_halved - 1500) / 3000;
	do
	{
		int deltaZ = 0;
		cellz = (pos.vz + units_down_halved - 1500) / 3000;
		do
		{
			regionX = cellx / region_size;
			regionZ = cellz / region_size;
			barrel = (regionX & 1) + 2 * (regionZ & 1);
			cell = *(short *)(2 * (barrel * region_size * region_size
				+ cellx % region_size + (cellz % region_size) * region_size)
				+ (char *)cell_ptrs);
			*start = count;
			if (RoadMapRegions[barrel] == regionX + regionZ * (cells_across / region_size)
				&& cell != 0xFFFF)
			{
				char *objectBase = cell_objects;
				pcl = &cell_list_buffer[count];
				do
				{
					if (count >= 296)
						break;
					entry = (unsigned short *)((char *)cells + 4 * cell);
					count++;
					*pcl = (CELL_OBJECT *)&objectBase[16 * *entry];
					cell = entry[1];
					pcl++;
				}
				while (cell != 0xFFFF);
			}
			start++;
			deltaZ++;
			cellz++;
		}
		while (deltaZ < 2);
		deltaX++;
		cellx++;
	}
	while (deltaX < 2);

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
	k = 0;
	if (cell_list_count[4] + NumEventCellObjects <= 0)
		goto doneColliders;

nextObject:
	cop = k < num
		? cell_list_buffer[cell_list_start[4] + k]
		: &EventCellObjects[k - num];
	model = modelpointers[cop->type];
	if ((id != 23 || GameType != GT_DIRTTRACK || (model->flags2 & MODEL_FLAG_SMASHABLE) == 0)
		&& model->num_vertices - 3 < 0x12C
		&& model->num_point_normals < 0x12C
		&& model->num_polys < 0x12C
		&& model->collision_block != 0)
	{
		if (id == 25
			&& (model->flags2 & MODEL_FLAG_INDOORS) != 0
			&& (GameLevel == 3
				|| (GameLevel == 5 && camera_position.vz > -445000)
				|| (GameLevel == 1 && cp->where.t[2] > 238000)))
		{
			pos.vy = MapHeight(&pos) + 500;
			cp->where.t[1] = pos.vy;
		}
		radius = model->bounding_sphere + cp->speed + 580;
		if ((cop->pos.vx - pos.vx) * (cop->pos.vx - pos.vx)
			+ (cop->pos.vz - pos.vz) * (cop->pos.vz - pos.vz) < radius * radius)
		{
			collisionBlock = model->collision_block;
			num_cb = *(int *)collisionBlock;
			collide = (COLLISION_PACKET *)((char *)collisionBlock + 4);
			cbsize = (short *)((char *)collisionBlock + 20);
			n = 0;
			if (num_cb > 0)
				goto nextPacket;
		}
	}
	k++;
	if (k >= num + NumEventCellObjects)
		goto doneColliders;
	goto nextObject;

nextPacket:
	/* NOTE: a type 0 packet is a plain box, a type 1 packet has its offset
	   rotated by the GTE (SetRotMatrix writes ctc2 R11R12..R33 in the binary). */
	if (collide->type == 1)
	{
		offset.vx = cbsize[-7];
		offset.vy = cbsize[-6];
		offset.vz = cbsize[-5];
		SetRotMatrix(&matrixtable[-cop->yang & 0x3F]);
		gte_ldv0(&offset);
		MatrixRotate(&offset);
		building.pos.vx = cop->pos.vx + offset.vx;
		building.pos.vy = cop->pos.vy + offset.vy;
		building.pos.vz = cop->pos.vz + offset.vz;
		building.xsize = (cbsize[-1] + (cbsize[-1] >> 15)) >> 1;
		building.zsize = (cbsize[-1] + (cbsize[-1] >> 15)) >> 1;
		yang = cop->yang;
		goto boxReady;
	}

	rot = (short *)&matrixtable[-cop->yang & 0x3F];
	rotVx = cbsize[-7] * rot[0] + cbsize[-5] * rot[6];
	if (rotVx < 0)
		rotVx = (rotVx + 4095) >> 12;
	else
		rotVx >>= 12;
	offset.vx = rotVx;
	rotVz = cbsize[-7] * rot[2] + cbsize[-5] * rot[8];
	if (rotVz < 0)
		rotVz = (rotVz + 4095) >> 12;
	else
		rotVz >>= 12;
	offset.vz = rotVz;
	building.pos.vx = cop->pos.vx + rotVx;
	building.pos.vy = cop->pos.vy + cbsize[-6];
	building.pos.vz = cop->pos.vz + rotVz;
	building.xsize = (cbsize[1] + (cbsize[1] >> 15)) >> 1;
	building.zsize = (cbsize[-1] + (cbsize[-1] >> 15)) >> 1;
	yang = cop->yang + cbsize[-3];

boxReady:
	building.theta = (yang << 6) & 0xFFF;
	building.height = *cbsize;
	gLastModelCollisionCheck = cop->type;

	if (id == 25)
	{
		if ((modelpointers[cop->type]->flags2 & (MODEL_FLAG_CHAIR | MODEL_FLAG_SMASHABLE)) != 0)
			goto boxDone;
		zsize = building.xsize + 100;
		if (building.xsize < 101)
		{
			zsize = building.xsize + 100;
			if (building.zsize < 101)
				goto boxDone;
		}
		building.xsize = zsize;
		building.zsize += 100;
		if (copcount >= 60)
		{
			tries = 5;
			if (gCameraDistance >= 260)
			{
				ccp = &car_data[id];
				while (CarBuildingCollision(ccp, &building, coplist[copcount]))
				{
					if (tries <= 0)
						break;
					gCameraDistance -= gCameraBoxOverlap;
					if (gCameraDistance < 260)
						gCameraDistance = 260;
					v48 = gCameraDistance;
					direction = cp->direction;
					cp->where.t[0] = playerX + ((gCameraDistance * rcossin_tbl[2 * (direction & 0xFFF)] / 2 + 2048) >> 12);
					tries--;
					cp->where.t[2] = playerZ + ((v48 * rcossin_tbl[2 * (direction & 0xFFF) + 1] / 2 + 2048) >> 12);
					if (v48 < 260)
						break;
				}
			}
			goto boxDone;
		}
		bb = &pbbox[copcount];
		bb->pos = building.pos;
		zsize = building.zsize;
		theta = building.theta;
		height = building.height;
		bb->xsize = building.xsize;
		bb->zsize = zsize;
		bb->theta = theta;
		bb->height = height;
	}
	else
	{
		int slot = copcount;
		if (copcount >= 60)
		{
			if (CarBuildingCollision(&car_data[id], &building, cop))
				cp->needsDenting = 1;
			goto boxDone;
		}
		if ((modelpointers[cop->type]->flags2 & MODEL_FLAG_SMASHABLE) != 0)
		{
			if (CarBuildingCollision(&car_data[id], &building, cop))
				cp->needsDenting = 1;
			goto boxDone;
		}
		bb = &pbbox[slot];
		bb->pos = building.pos;
		zsize = building.zsize;
		theta = building.theta;
		height = building.height;
		bb->xsize = building.xsize;
		bb->zsize = zsize;
		bb->theta = theta;
		bb->height = height;
	}
	coplist[copcount] = cop;
	copcount++;

boxDone:
	if (maxcopcount < copcount)
		maxcopcount = copcount;
	n++;
	collide++;
	cbsize += 10;
	if (n < num_cb)
		goto nextPacket;

	k++;
	if (k >= num + NumEventCellObjects)
		goto doneColliders;
	goto nextObject;

doneColliders:
	/* Merge the boxes that touch each other so the car cannot catch the seam. */
	for (bi = 0; bi < copcount; bi++)
	{
		if (pbbox[bi].xsize == 0)
			continue;
		for (bj = bi + 1; bj < copcount; bj++)
		{
			if (pbbox[bj].xsize != 0 && MergeAllBoxes(pbbox, bj, bi, id) != 0)
				break;
		}
	}

	if (id == 25)
	{
		/* NOTE: Hex-Rays indexes kbox through coplist at 8*copcount+52; coplist
		   is followed immediately by pbbox, so this is &pbbox[copcount]. */
		bk = copcount - 1;
		kbox = &pbbox[copcount];
		if (bk >= 0)
		{
			kcop = &coplist[bk];
			do
			{
				if (kbox->xsize != 0)
				{
					tries2 = 5;
					if (gCameraDistance >= 260)
					{
						do
						{
							if (!CarBuildingCollision(cp, kbox, *kcop))
								break;
							if (tries2 <= 0)
								break;
							gCameraDistance -= gCameraBoxOverlap;
							if (gCameraDistance < 260)
								gCameraDistance = 260;
							distance = gCameraDistance;
							direction = cp->direction;
							cp->where.t[0] = playerX + ((gCameraDistance * rcossin_tbl[2 * (direction & 0xFFF)] / 2 + 2048) >> 12);
							tries2--;
							cp->where.t[2] = playerZ + ((distance * rcossin_tbl[2 * (direction & 0xFFF) + 1] / 2 + 2048) >> 12);
						}
						while (distance >= 260);
					}
				}
				kcop--;
				bk--;
				kbox--;
			}
			while (bk >= 0);
		}

		if (gCameraBoxOverlap == -1
			&& gCameraDistance < gCameraMaxDistance
			&& (pauseflag == 0 || NoPlayerControl == 0))
		{
			int speed = car_data[0].speed;
			oldX = cp->where.t[0];
			oldZ = cp->where.t[2];
			if (car_data[0].speed < 0)
				speed = -car_data[0].speed;
			expand = 10;
			if (speed >= 10 && gCameraMaxDistance >= gCameraDistance + 30)
				expand = 20;
			gCameraDistance += expand;
			if (gCameraMaxDistance < gCameraDistance)
				gCameraDistance = gCameraMaxDistance;
			distance = gCameraDistance;
			rot = (short *)&rcossin_tbl[2 * (cp->direction & 0xFFF)];
			cp->where.t[0] = car_data[0].where.t[0] + ((gCameraDistance * rot[0] / 2 + 2048) >> 12);
			cp->where.t[2] = car_data[0].where.t[2] + ((distance * rot[1] / 2 + 2048) >> 12);
			m = 0;
			mbox = pbbox;
			if (copcount > 0)
			{
				mcop = coplist;
				while (mbox->xsize == 0 || !CarBuildingCollision(cp, mbox, *mcop))
				{
					mcop++;
					m++;
					mbox++;
					if (m >= copcount)
						return;
				}
				gCameraDistance -= expand;
				if (gCameraDistance < 260)
					gCameraDistance = 260;
				cp->where.t[0] = oldX;
				cp->where.t[2] = oldZ;
			}
		}
	}
	else
	{
		m2 = 0;
		m2box = pbbox;
		mcop = coplist;
		while (m2 < copcount)
		{
			if (m2box->xsize != 0 && CarBuildingCollision(cp, m2box, *mcop))
				cp->needsDenting = 1;
			mcop++;
			m2++;
			m2box++;
		}
	}
}

// [0x4bd48] [D]
int MergeAllBoxes(BUILDING_BOX *bbox, int a, int b, int id)
{
	BUILDING_BOX *boxA = &bbox[a];
	BUILDING_BOX *boxB = &bbox[b];
	int theta;
	int carY;
	int diff;
	int xA;
	int xB;
	int sizeA;
	int sizeB;
	int maxX;
	int maxZ;
	int minX;
	int minZ;
	int maxY;
	int minY;
	int halfA;
	int halfB;
	int sideA;
	int sideB;
	int mergedX;
	int result = 0;

	theta = boxA->theta;
	if ((theta & 0x3FF) != 0)
		return 0;
	if ((boxB->theta & 0x3FF) != 0)
		return 0;

	carY = car_data[id].where.t[1];
	diff = carY + boxA->pos.vy;
	if (diff < 0)
		diff = -diff;
	if (boxA->height / 2 < diff)
		return 0;
	diff = carY + boxB->pos.vy;
	if (diff < 0)
		diff = -diff;
	if (boxB->height / 2 < diff)
		return 0;

	if ((theta & 0x400) == 0)
	{
		int t = boxA->xsize;
		boxA->theta = 1024;
		boxA->xsize = boxA->zsize;
		boxA->zsize = t;
	}
	if ((boxB->theta & 0x400) == 0)
	{
		int t = boxB->xsize;
		boxB->theta = 1024;
		boxB->xsize = boxB->zsize;
		boxB->zsize = t;
	}

	xA = boxA->pos.vx;
	xB = boxB->pos.vx;
	sizeA = boxA->xsize;
	sizeB = boxB->xsize;
	maxX = xA + sizeA;
	if (maxX < xB + sizeB)
		maxX = xB + sizeB;
	maxZ = boxA->pos.vz + boxA->zsize;
	if (maxZ < boxB->pos.vz + boxB->zsize)
		maxZ = boxB->pos.vz + boxB->zsize;

	halfA = boxA->height / 2;
	halfB = boxB->height / 2;
	maxY = boxA->pos.vy + halfA;
	if (maxY < boxB->pos.vy + halfB)
		maxY = boxB->pos.vy + halfB;
	minX = xA - sizeA;
	if (xB - sizeB < minX)
		minX = xB - sizeB;
	minZ = boxA->pos.vz - boxA->zsize;
	if (boxB->pos.vz - boxB->zsize < minZ)
		minZ = boxB->pos.vz - boxB->zsize;
	minY = boxA->pos.vy - halfA;
	if (boxB->pos.vy - halfB < minY)
		minY = boxB->pos.vy - halfB;

	sideA = (car_data[id].where.t[0] - xA > 0) ? 1 : -1;
	sideB = (car_data[id].where.t[0] - xB > 0) ? 1 : -1;
	if (sideA == sideB)
	{
		int gap = boxB->zsize + 50;
		if (xA + sideA * sizeA - xB - sideB * sizeB + 49 < 0x63)
		{
			int depth = boxA->zsize + gap;
			int near = boxA->pos.vz - boxB->pos.vz;
			int close = near < depth;
			if (near < 0)
				close = boxB->pos.vz - boxA->pos.vz < depth;
			if (close)
				goto merge;
		}
	}

	sideA = (car_data[id].where.t[2] - boxA->pos.vz > 0) ? 1 : -1;
	sideB = (car_data[id].where.t[2] - boxB->pos.vz > 0) ? 1 : -1;
	if (sideA == sideB)
	{
		if (boxA->pos.vz + sideA * boxA->zsize - boxB->pos.vz - sideB * boxB->zsize + 49 < 0x63)
		{
			int gap = boxA->xsize + boxB->xsize + 50;
			int delta = boxA->pos.vx - boxB->pos.vx;
			if (delta >= 0)
			{
				if (delta >= gap)
					return 0;
				goto merge;
			}
			if (boxB->pos.vx - boxA->pos.vx < gap)
			{
merge:
				mergedX = maxX + minX;
				boxA->pos.vx = mergedX / 2;
				boxA->pos.vy = (maxY + minY) / 2;
				boxA->pos.vz = (maxZ + minZ) / 2;
				boxA->xsize = (maxX - minX) / 2;
				boxA->zsize = (maxZ - minZ) / 2;
				boxA->height = maxY - minY;
				if (maxY - minY < 0)
					boxA->height = minY - maxY;
				boxB->xsize = 0;
				return 1;
			}
		}
	}
	return result;
}

// [0x4c15c] [D]
void DoScenaryCollisions(void)
{
	CheckScenaryCollisions(0);
	if (gMissionRecording != 0 || gMissionReplaying != 0 || ReplayMode == 8)
		CheckScenaryCollisions(23);
	CheckCivilianScenaryCollisions();
}
