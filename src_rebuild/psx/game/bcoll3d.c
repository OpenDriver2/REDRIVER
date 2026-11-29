#include "driver.h"
/* IDA folder: GAME\BCOLL3D.C, addresses 0x67838-0x67E5C.
   Driver 1 PSX - oriented car-box collision test.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* NOTE: the PSX tree has no shared header for game structs yet (dr_types.h is
   intentionally not edited). These are file-local layouts; the fields used here
   sit at the verified IDA offsets and the padding keeps the IDA strides
   (CAR_DATA 0x18C, MATRIX 32, TestBoundBox 124, TestResult 36). Move them into
   a shared game_types.h when a second translated file needs them - see
   psx/agents_game1/report.md. */





/* Other-file symbols. */

// [0x67838] [D]
int collided3d(TestBoundBox *cp0, TestBoundBox *cp1, TestResult *least)
{
	int i;
	int j;

	least->depth = 0x40000000;

	/* NOTE: Hex-Rays renders this loop as advancing pBox by 4 and pCar by 16;
	   the field accesses show it scales the three box axes by bounds[0][1..3]:
	   bounds[i + 1] = the box axis row where[i] scaled by its half size. */
	for (i = 0; i < 3; i++)
	{
		cp0->bounds[i + 1][0] = (cp0->where[i][0] * cp0->bounds[0][i + 1] + 2048) >> 12;
		cp0->bounds[i + 1][1] = (cp0->where[i][1] * cp0->bounds[0][i + 1] + 2048) >> 12;
		cp0->bounds[i + 1][2] = (cp0->where[i][2] * cp0->bounds[0][i + 1] + 2048) >> 12;
		cp1->bounds[i + 1][0] = (cp1->where[i][0] * cp1->bounds[0][i + 1] + 2048) >> 12;
		cp1->bounds[i + 1][1] = (cp1->where[i][1] * cp1->bounds[0][i + 1] + 2048) >> 12;
		cp1->bounds[i + 1][2] = (cp1->where[i][2] * cp1->bounds[0][i + 1] + 2048) >> 12;
	}

	/* NOTE: face 2 is tested first and only gates the test of the other faces;
	   its penetration is discarded before faces 0 and 1 are checked. */
	PointFaceCheck(cp0, cp1, 2, least, 1);
	if (least->depth >= 0)
	{
		PointFaceCheck(cp1, cp0, 2, least, -1);
		if (least->depth >= 0)
		{
			least->depth = 0x40000000;
			for (j = 0; j < 2; j++)
			{
				PointFaceCheck(cp0, cp1, j, least, 1);
				if (least->depth < 0)
					return 0;
				PointFaceCheck(cp1, cp0, j, least, -1);
				if (least->depth < 0)
					return 0;
			}
			return 1;
		}
	}
	return 0;
}

// [0x67a44] [D]
void PointFaceCheck(TestBoundBox *bb0, TestBoundBox *bb1, int i, TestResult *least, int nSign)
{
	int normal_vx;
	int normal_vy;
	int normal_vz;
	int point_vx;
	int point_vy;
	int point_vz;
	int depth;
	int partialDepth;
	int k;

	normal_vx = bb0->where[i][0];
	normal_vy = bb0->where[i][1];
	normal_vz = bb0->where[i][2];
	point_vx = bb1->trans[0];
	point_vy = bb1->trans[1];
	point_vz = bb1->trans[2];

	depth = (normal_vx * (point_vx - bb0->trans[0])
		+ normal_vy * (point_vy - bb0->trans[1])
		+ normal_vz * (point_vz - bb0->trans[2]) + 2048) >> 12;

	if (depth >= 0)
	{
		depth = -depth;
	}
	else
	{
		normal_vx = -normal_vx;
		normal_vy = -normal_vy;
		normal_vz = -normal_vz;
	}

	depth += bb0->bounds[0][i + 1];

	for (k = 0; k < 3; k++)
	{
		partialDepth = (bb1->bounds[k + 1][0] * normal_vx
			+ bb1->bounds[k + 1][1] * normal_vy
			+ bb1->bounds[k + 1][2] * normal_vz + 2048) >> 12;
		if (partialDepth >= 0)
		{
			point_vx -= bb1->bounds[k + 1][0];
			point_vy -= bb1->bounds[k + 1][1];
			depth += partialDepth;
			point_vz -= bb1->bounds[k + 1][2];
		}
		else
		{
			point_vx += bb1->bounds[k + 1][0];
			point_vy += bb1->bounds[k + 1][1];
			depth -= partialDepth;
			point_vz += bb1->bounds[k + 1][2];
		}
	}

	if (depth < least->depth)
	{
		least->depth = depth;
		if (depth >= 0)
		{
			least->location.vx = point_vx;
			least->location.vy = point_vy;
			least->location.vz = point_vz;
			if (nSign < 0)
			{
				normal_vx = -normal_vx;
				normal_vy = -normal_vy;
				normal_vz = -normal_vz;
			}
			least->normal.vx = normal_vx;
			least->normal.vy = normal_vy;
			least->normal.vz = normal_vz;
		}
	}
}

// [0x67c9c] [D]
int CarCarCollision3(CAR_DATA *c0, CAR_DATA *c1, int *depth, VECTOR *where, VECTOR *normal)
{
	TestBoundBox box[2];
	TestResult tr;
	TestBoundBox *bbox;
	CAR_DATA *cp0;
	CAR_DATA *cp1;
	int i;
	int collided;
	int halfWidth;

	bbox = &box[0];
	cp0 = c0;
	cp1 = c1;
	for (i = 0; i < 2; i++)
	{
		bbox->where[0][0] = cp0->where.m[0][0];
		bbox->where[0][1] = cp0->where.m[1][0];
		bbox->where[0][2] = cp0->where.m[2][0];
		bbox->where[2][0] = cp0->where.m[0][1];
		bbox->where[2][1] = cp0->where.m[1][1];
		bbox->where[2][2] = cp0->where.m[2][1];
		bbox->where[1][0] = cp0->where.m[0][2];
		bbox->where[1][1] = cp0->where.m[1][2];
		bbox->where[1][2] = cp0->where.m[2][2];
		bbox->trans[0] = cp0->where.t[0];
		bbox->trans[1] = cp0->where.t[1];
		bbox->trans[2] = cp0->where.t[2];

		/* NOTE: D1 uses fixed half sizes 186 x 90 x 520 (the PC reads the
		   cosmetic colBox); a pursuer hitting a civilian uses 162 x 468. */
		if (cp0->fourWheelDrive == 1 && cp1->id != 0 && cp1->fourWheelDrive != 1)
		{
			bbox->bounds[0][1] = 162;
			halfWidth = 468;
		}
		else
		{
			bbox->bounds[0][1] = 186;
			halfWidth = 520;
		}
		bbox->bounds[0][2] = halfWidth;
		bbox->bounds[0][3] = 90;

		bbox = &box[1];
		cp0 = c1;
		cp1 = c0;
	}

	collided = collided3d(&box[0], &box[1], &tr);
	if (collided)
	{
		*depth = tr.depth;
		where->vx = tr.location.vx;
		where->vy = tr.location.vy;
		where->vz = tr.location.vz;
		normal->vx = tr.normal.vx;
		normal->vy = tr.normal.vy;
		normal->vz = tr.normal.vz;
	}
	return collided;
}
