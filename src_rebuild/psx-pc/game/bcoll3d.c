#include "driver.h"
/* Driver 1 PSX - the oriented box test of two cars (separating axes of the box faces).
   IDA folder: GAME\BCOLL3D.C, addresses 0x67838-0x67E58. */

#include "../dr_types.h"

#define BOX_NO_DEPTH			0x40000000	/* TestResult.depth before any face is tested */

/* the car box half sizes (D1 constants; the PC reads car_cosmetics colBox) */
#define CAR_BOX_HALF_WIDTH		186
#define CAR_BOX_HALF_HEIGHT		90
#define CAR_BOX_HALF_LENGTH		520
#define PURSUER_BOX_HALF_WIDTH	162			/* a pursuer hitting a civilian car: 7/8 */
#define PURSUER_BOX_HALF_LENGTH	468			/* 9/10 */

// [0x67838] [D]
// Whether two boxes overlap: the face 2 axes gate the test, then the faces 0 and 1 give the
// least penetration (least->depth, location, normal).
int collided3d(TestBoundBox *cp0, TestBoundBox *cp1, TestResult *least)
{
	int i;
	int j;

	least->depth = BOX_NO_DEPTH;

	/* bounds[i + 1]: the box axis where[i] scaled by its half size bounds[0][i + 1] */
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
			least->depth = BOX_NO_DEPTH;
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

// [0x67A44] [D]
// The depth of box bb1 behind face i of box bb0 (both faces along that axis); keeps the
// least one in least with the deepest corner of bb1 and the face normal (negated for nSign < 0).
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

// [0x67C9C] [D]
// The collision of two cars as boxes from their matrices (axes: x width, z length, y height).
int CarCarCollision3(CAR_DATA *c0, CAR_DATA *c1, int *depth, IVECTOR *where, IVECTOR *normal)
{
	TestBoundBox box[2];
	TestResult tr;
	TestBoundBox *bbox;
	CAR_DATA *cp0;
	CAR_DATA *cp1;
	int i;
	int collided;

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

		/* a pursuer (fourWheelDrive 1) hitting a civilian car has a smaller box */
		if (cp0->fourWheelDrive == 1 && cp1->id != 0 && cp1->fourWheelDrive != 1)
		{
			bbox->bounds[0][1] = PURSUER_BOX_HALF_WIDTH;
			bbox->bounds[0][2] = PURSUER_BOX_HALF_LENGTH;
		}
		else
		{
			bbox->bounds[0][1] = CAR_BOX_HALF_WIDTH;
			bbox->bounds[0][2] = CAR_BOX_HALF_LENGTH;
		}
		bbox->bounds[0][3] = CAR_BOX_HALF_HEIGHT;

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
