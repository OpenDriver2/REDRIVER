#include "driver.h"
/* IDA folder: GAME\CAMERA.C, addresses 0x22168-0x3DEE0 and the fly-by 0x6D688-0x6E3A8 (which
   sits inside FMV.C's address range; it is here as in Driver PC camera.c).
   Driver 1 PSX - the in-game cameras (follow, in-car, tripod, target), the camera collision test
   and the mission fly-by.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "game/draw2d.h"	/* [A] psx-pc: the fly-by bars */

/* Data in address order. */
IVECTOR CameraPos = { -45, -380, -125 };	/* 0x8A1DC */
IMATRIX face_camera_work = { { { 4096 }, { 0, 4096 }, { 0, 0, 4096 } } };	/* 0x8A1EC */
IVECTOR camera_position = { 0, -380 };	/* 0x8A8F0 */

/* the Catmull-Rom basis (times 2) of CalcSplinePoint */
int SplineMatrix[4][4] =
{
	{ -1, 3, -3, 1 },
	{ 2, -5, 4, -1 },
	{ -1, 0, 1, 0 },
	{ 0, 2, 0, 0 },
};										/* 0x8D0AC */

int CameraCar;							/* 0x9688C */
int TargetCar;							/* 0x96890 */
unsigned char cameraview;				/* 0x96897 */
/* NOTE: 0x9689C and 0x968A0 are never read; placed here as the words before inGameCamera (guess). */
static int camera_unused_9689C;			/* 0x9689C */
static int camera_unused_968A0 = -1;	/* 0x968A0 */
char inGameCamera[4] = { 1, 0, 2, 1 };	/* 0x968A4 */
int switch_detail_distance = 10000;		/* 0x96A48 */
int cameraAngle = 1024;					/* 0x96A58 */
static int camera_unused_96A5C;			/* 0x96A5C: never read */
int gCameraDistance = 1600;				/* 0x96A60 */
int gCameraAngle = 2048;				/* 0x96A6C */
static int camera_unused_96A70 = -10;	/* 0x96A70: never read */
int gHeadTurnTarget;					/* 0x96A74 */
int gHeadTurn;							/* 0x96A78 */
int headTimer;							/* 0x96A7C */
static int camera_unused_96A80;			/* 0x96A80: never read */
int incar_camera_dist = 500;			/* 0x96A84 */
SVECTOR camera_angle;					/* 0x96C48 */
int FBsegmentFrames = 20;				/* 0x96F74 */
/* NOTE: 0x96F78 and 0x96F7C are never read; placed after FBsegmentFrames (guess). */
static int camera_unused_96F78 = 1;		/* 0x96F78 */
static int camera_unused_96F7C;			/* 0x96F7C */
int FBnumPoints;						/* 0x96F84 */
int flyby_fade_level = 255;				/* 0x96F88 */
unsigned char flyby_bar_height;			/* 0x96F8C */
int viewChange;							/* 0x9706C */
int cammapht;							/* 0x973BC */
CAR_DATA *jcam;							/* 0x973C0 */
int minimum_height;						/* 0x973C4 */
int cameraTargetDist;					/* 0x973C8 */
int carheight;							/* 0x973CC */
unsigned char tracking_car;				/* 0x97658 */
int FBframe;							/* 0x977D4 */
int FBid;								/* 0x977D8 */
IMATRIX inv_camera_matrix;				/* 0xBBE84 */
IMATRIX camera_matrix;					/* 0xBBEA4 */
IVECTOR flyby_positions[40];				/* 0xC71EC */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_F4 flyby_bar_bottom[2];			/* 0xC746C */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_F4 flyby_bar_top[2];				/* 0xC749C */
#endif
IVECTOR flyby_angles[41];				/* 0xC74CC */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_GT4 flyby_fade_tpage[2];			/* 0xC775C */
#endif
IVECTOR flyby_angle;						/* 0xC77C4 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_G4 flyby_fade[2];					/* 0xC77E4 */
#endif

// [A]
// NOTE: inline in PlaceCameraFollowCar, PlaceCameraInCar and PlaceCameraBumper (D2 TurnHead):
// holding L2 or R2 (pad bits 0, 1) for three frames turns the head a quarter to that side.
static void UpdateHeadTurnTarget(void)
{
	if ((padd & 1) != 0)
	{
		if (headTimer >= 2)
			gHeadTurnTarget = 0x4000000;
		else
			headTimer++;
	}
	else if ((padd & 2) != 0)
	{
		if (headTimer >= 2)
			gHeadTurnTarget = -0x4000000;
		else
			headTimer++;
	}
	else
	{
		headTimer = 0;
		gHeadTurnTarget = 0;
	}
}

// [0x22168] [D]
// NOTE: the camera button (0x100) steps through inGameCamera {1, 0, 2, 1}, once per press; a
// view outside the cycle resets it to 2. The tripod (1) and view 5 start 460 behind the car.
void ModifyCamera(void)
{
	char *view;
	CAR_DATA *cp;
	int angle;

	if (NoPlayerControl != 0 || cameraview == 6 || (padd & 0x100) == 0)
		return;

	if (viewChange != FrameCnt - 1)
	{
		for (view = inGameCamera; view < &inGameCamera[3]; view++)
		{
			if (*view == cameraview)
			{
				cameraview = view[1];
				break;
			}
		}
	}
	viewChange = FrameCnt;

	if (cameraview >= 3)
	{
		inGameCamera[0] = 1;
		inGameCamera[1] = 0;
		inGameCamera[2] = 2;
		inGameCamera[3] = 1;
		cameraview = 2;
	}
	if (NoPlayerControl == 0)
	{
		TargetCar = 0;
		CameraCar = 0;
	}
	if (cameraview == 5 || cameraview == 1)
	{
		cp = &car_data[TargetCar];
		angle = (cp->direction + 2048) & 0xFFF;
		camera_position.vx = cp->where.t[0] + 460 * rcossin_tbl[2 * angle] / 4096;
		camera_position.vz = cp->where.t[2] + 460 * rcossin_tbl[2 * angle + 1] / 4096;
	}
}

// [0x3c998] [D]
// NOTE: 1 when the camera is inside a building box or sphere of the 3x3 cells around it, the
// boxes grown by 3 * scr_z - 382. The box test rotates by the packet yang without the >> 12.
int CameraCollisionCheck(void)
{
	int i;
	int cellx;
	int cellz;
	int num;
	int size;
	int numBoxes;
	int count;
	int dx;
	int dy;
	int dz;
	int xd;
	int zd;
	int xs;
	int ys;
	int zs;
	CELL_DATA *cell;
	CELL_OBJECT *cop;
	MODEL *model;
	COLLISION_PACKET *collide;
	IMATRIX *mat;

	size = 3 * scr_z - 382;
	for (i = 0; i < 9; i++)
	{
		cellx = (camera_position.vx + (i % 3) * 1024 - 1024 + units_across_halved) / 3000;
		cellz = (camera_position.vz + (i / 3) * 1024 - 1024 + units_down_halved) / 3000;
		num = cell_ptrs[((cellx / region_size & 1) + 2 * (cellz / region_size & 1)) * region_size * region_size
			+ cellx % region_size + cellz % region_size * region_size];
		if (gCameraDistance <= 0 || num == 0xFFFF)
			continue;

		do
		{
			cell = &cells[num];
			cop = (CELL_OBJECT *)(cell_objects + 16 * cell->num);
			model = modelpointers[cop->type];
			if (model->collision_block != 0 && (model->flags2 & MODEL_FLAG_SMASHABLE) == 0)
			{
				dx = ABS(cop->pos.vx - camera_position.vx);
				dz = ABS(cop->pos.vz - camera_position.vz);
				if (dx * dx + dz * dz < model->bounding_sphere * model->bounding_sphere + size * size)
				{
					numBoxes = *(int *)model->collision_block;
					collide = (COLLISION_PACKET *)(model->collision_block + 4);
					for (count = 0; count < numBoxes; count++, collide++)
					{
						if (collide->type == 0)
						{
							mat = &matrixtable[cop->yang];
							dx = camera_position.vx - cop->pos.vx;
							dz = camera_position.vz - cop->pos.vz;
							xd = (dx * mat->m[0][0] + dz * mat->m[2][0]) / 4096 - collide->xpos;
							dy = camera_position.vy - cop->pos.vy - collide->ypos;
							zd = (dx * mat->m[0][2] + dz * mat->m[2][2]) / 4096 - collide->zpos;
							if (collide->yang != 0)
							{
								mat = &matrixtable[collide->yang];
								dx = xd;
								xd = dx * mat->m[0][0] + zd * mat->m[2][0];
								zd = dx * mat->m[0][2] + zd * mat->m[2][2];
							}
							if (collide->xsize < 500 && collide->zsize < 500)
								continue;
							xs = (collide->xsize >> 1) + size;
							ys = (collide->ysize >> 1) + size;
							zs = (collide->zsize >> 1) + size;
							if (-xs < xd && xd < xs && -zs < zd && zd < zs && -ys < dy && dy < ys)
								return 1;
						}
						else if (collide->type == 1)
						{
							mat = &matrixtable[-cop->yang & 0x3F];
							xd = (collide->xpos * mat->m[0][0] + collide->zpos * mat->m[2][0]) / 4096;
							zd = (collide->xpos * mat->m[0][2] + collide->zpos * mat->m[2][2]) / 4096;
							dx = xd + cop->pos.vx - camera_position.vx;
							dy = collide->ypos + cop->pos.vy - camera_position.vy;
							dz = zd + cop->pos.vz - camera_position.vz;
							if (dx * dx + dy * dy + dz * dz < collide->xsize * collide->xsize / 2)
								return 1;
						}
					}
				}
			}
			num = cell->next;
		}
		while (num != 0xFFFF);
	}
	return 0;
}

// [0x3cfe8] [D] [A]
// NOTE: D2 PlaceCameraFollowCar on one global camera. cameraAngle turns to direction +
// gCameraAngle by an eighth a frame (L1+R1: behind the car); the camera keeps 100 over the ground
// unless that differs 900 from under the car (the pitch goes down by half the lift). jcam
// (car 25, a copy of car 0) at half the distance goes through CheckScenaryCollisions, which pulls
// gCameraDistance in.
// NOTE: psx-pc: SetGeomScreen is left out, the PC drawing takes the projection from scr_z (stage 4).
void PlaceCameraFollowCar(int id)
{
	CAR_DATA *cp;
	int angle;
	int k;

	cp = &car_data[id];
	if (pauseflag == 0)
	{
		if ((padd & 3) != 3)
			UpdateHeadTurnTarget();
		gHeadTurn += (gHeadTurnTarget - gHeadTurn) >> 1;
	}

	camera_angle.vx = 25;
	angle = cameraAngle - (gHeadTurn >> 16);
	if (pauseflag == 0 && (padd & 3) == 3)
	{
		angle = cp->direction & 0xFFF;
	}
	else
	{
		if (pauseflag == 0 || EditMode == 2)
		{
			k = (cp->direction + gCameraAngle - cameraAngle + 2048) & 0xFFF;
			cameraAngle = (cameraAngle + (k - 2048) / 8) & 0xFFF;
		}
		k = (angle + gCameraYawOffset) & 0xFFF;
		camera_position.vx = cp->where.t[0] + rcossin_tbl[2 * k] * gCameraDistance / 4096;
		camera_position.vz = cp->where.t[2] + rcossin_tbl[2 * k + 1] * gCameraDistance / 4096;
	}

	camera_position.vy = CameraPos.vy - cp->location.vy;
	minimum_height = CameraPos.vy - MapHeight(&camera_position) - 100;
	carheight = MapHeight(&cp->location);
	cammapht = MapHeight(&camera_position);
	if (minimum_height < camera_position.vy && ABS(carheight - cammapht) < 900)
	{
		camera_angle.vx = ((camera_position.vy - minimum_height) >> 1) + 25;
		camera_position.vy = minimum_height;
	}

	jcam = &car_data[25];
	*jcam = car_data[0];
	jcam->id = 25;
	jcam->direction = angle & 0xFFF;
	jcam->where.t[0] = cp->where.t[0] + ((gCameraDistance * rcossin_tbl[2 * (angle & 0xFFF)] + 2048) >> 12) / 2;
	jcam->where.t[1] = -camera_position.vy;
	jcam->where.t[2] = cp->where.t[2] + ((gCameraDistance * rcossin_tbl[2 * (jcam->direction & 0xFFF) + 1] + 2048) >> 12) / 2;
	CheckScenaryCollisions(25);

	jcam->where.t[1] = -jcam->where.t[1];
	camera_position.vy = jcam->where.t[1];
	jcam->direction &= 0xFFF;
	camera_position.vx = cp->where.t[0] + ((gCameraDistance * rcossin_tbl[2 * jcam->direction] + 2048) >> 12);
	camera_position.vz = cp->where.t[2] + ((gCameraDistance * rcossin_tbl[2 * (jcam->direction & 0xFFF) + 1] + 2048) >> 12);
	camera_angle.vy = -ratan2(cp->where.t[0] - camera_position.vx, cp->where.t[2] - camera_position.vz) & 0xFFF;
	camera_angle.vz = 0;
	// [A] psx-pc: SetGeomScreen(256) left out - the PC drawing takes the projection from scr_z (stage 4)
	scr_z = 256;
	switch_detail_distance = 10000;
	IBuildWorldMatrix();
}

// [0x3d4d0] [D] [A]
// NOTE: the tripod camera looks at the car (when tracking_car); past 27000 it gives up
// (cameraview 0). zoom: scr_z grows with the distance up to 800.
// NOTE: psx-pc: SetGeomScreen is left out, the PC drawing takes the projection from scr_z (stage 4).
void PlaceCameraAtLocation(int id, int zoom)
{
	CAR_DATA *cp;
	IVECTOR temp;
	int d;

	d = 0;
	cp = &car_data[id];
	if (tracking_car != 0)
	{
		temp.vx = cp->location.vx;
		temp.vy = -cp->location.vy;
		temp.vz = cp->location.vz;
		d = PointAtTarget(&camera_position, &temp, &camera_angle);
		cameraTargetDist = d;
		if (d >= 27001)
		{
			cameraview = 0;
			return;
		}
		if (zoom == 0)
		{
			scr_z = 256;
		}
		else
		{
			scr_z = (d >> 4) + 256;
			if (scr_z >= 801)
				scr_z = 800;
		}
	}
	if (scr_z < 256)
		scr_z = 256;
	// [A] psx-pc: SetGeomScreen(scr_z) left out - the PC drawing takes the projection from scr_z (stage 4)
	switch_detail_distance = 4 * d + 10000;
	IBuildWorldMatrix();
}

// [0x3d600] [D]
int PointAtTarget(IVECTOR *position, IVECTOR *target, SVECTOR *angles)
{
	int deltaX;
	int deltaY;
	int deltaZ;
	int d;

	deltaX = target->vx - position->vx;
	deltaY = target->vy - position->vy;
	deltaZ = target->vz - position->vz;
	d = ISquareRoot0(deltaX * deltaX + deltaZ * deltaZ);
	angles->vx = (1024 - ratan2(d, deltaY)) & 0xFFF;
	angles->vy = -ratan2(deltaX, deltaZ) & 0xFFF;
	angles->vz = 0;
	return d;
}

// [0x3d810] [D] [A]
// NOTE: in the car (bumper: 70 lower) at incar_camera_dist along rotation.vy; L1+R1 looks back.
// The view matrix is the car's draw matrix inverted, turned by the head and the aspect.
// NOTE: psx-pc: SetGeomScreen is left out, the PC drawing takes the projection from scr_z (stage 4).
void PlaceCameraInCar(int id, int BumperCam)
{
	CAR_DATA *cp;
	IVECTOR pos;

	cp = &car_data[id];
	if (NoPlayerControl == 0)
	{
		id = 0;
		cp = &car_data[0];
	}
	pos.vx = 0;
	pos.vz = incar_camera_dist;
	pos.vy = BumperCam != 0 ? -60 : 10;
	if ((padd & 3) == 3)
		pos.vz = 0;
	camera_position.vx = cp->where.t[0] + ((rcossin_tbl[2 * (cp->rotation.vy & 0xFFF)] * pos.vz + 2048) >> 12);
	camera_position.vy = pos.vy - cp->where.t[1];
	camera_position.vz = cp->where.t[2] + ((rcossin_tbl[2 * (cp->rotation.vy & 0xFFF) + 1] * pos.vz + 2048) >> 12);

	if ((padd & 3) != 3)
		UpdateHeadTurnTarget();
	gHeadTurn += (gHeadTurnTarget - gHeadTurn) >> 1;
	if ((padd & 3) == 3)
		camera_angle.vy = (2048 - cp->rotation.vy) & 0xFFF;
	else
		camera_angle.vy = ((gHeadTurn >> 16) - cp->rotation.vy) & 0xFFF;
	camera_angle.vx = cp->rotation.vx & 0xFFF;
	camera_angle.vz = cp->rotation.vz & 0xFFF;
	// [A] psx-pc: SetGeomScreen(256) left out - the PC drawing takes the projection from scr_z (stage 4)
	scr_z = 256;

	IInvertMatrix(&drawCarMat[id], &inv_camera_matrix);
	if ((padd & 3) == 3)
	{
		pos.vz = 250;
	}
	else
	{
		_RotMatrixY(&inv_camera_matrix, 2048);
		_RotMatrixY(&inv_camera_matrix, gHeadTurn >> 16);
		pos.vz = -250;
	}
	MulMatrix0(&aspect, &inv_camera_matrix, &inv_camera_matrix);
	if (gCheatFlags.Australia != 0)
	{
		inv_camera_matrix.m[1][0] = -inv_camera_matrix.m[1][0];
		inv_camera_matrix.m[1][2] = -inv_camera_matrix.m[1][2];
		inv_camera_matrix.m[1][1] = -inv_camera_matrix.m[1][1];
	}
	if (gCheatFlags.Australia != gCheatFlags.MagicMirror)
	{
		inv_camera_matrix.m[0][0] = -inv_camera_matrix.m[0][0];
		inv_camera_matrix.m[0][1] = -inv_camera_matrix.m[0][1];
		inv_camera_matrix.m[0][2] = -inv_camera_matrix.m[0][2];
	}
	IInvertMatrix(&inv_camera_matrix, &camera_matrix);

	face_camera_work.m[0][0] = 4096;
	face_camera_work.m[0][2] = 0;
	face_camera_work.m[2][0] = 0;
	face_camera_work.m[2][2] = 4096;
	IRotMatrixY(-camera_angle.vy & 0xFFF, &face_camera_work);
	IRotMatrixY(2048, &face_camera_work);
	MulMatrix0(&inv_camera_matrix, &face_camera_work, &face_camera);

	/* the eye 60 up and 250 along the view */
	pos.vx = 0;
	pos.vy = -60;
	ISetRotMatrix(&camera_matrix);
	IMatrixRotate(&pos);
	switch_detail_distance = 10000;
	camera_position.vx += pos.vx;
	camera_position.vy += pos.vy;
	camera_position.vz += pos.vz;
}

// [0x3dc00] [D] [A]
// NOTE: PC/D2 name, but in D1 cameraview 8 is a camera circling mission_target_pos at
// gCameraDistance (L1+R1: fixed in +z), looking at it; it turns to gCameraAngle by an eighth a
// frame (cameraAngle).
// NOTE: psx-pc: SetGeomScreen is left out, the PC drawing takes the projection from scr_z (stage 4).
void PlaceCameraBumper(void)
{
	int angle;
	int dx;
	int dz;
	int d;

	if (pauseflag == 0 || EditMode == 2)
	{
		if ((padd & 3) != 3)
			UpdateHeadTurnTarget();
		gHeadTurn += (gHeadTurnTarget - gHeadTurn) >> 1;

		if ((padd & 3) == 3)
		{
			camera_position.vx = mission_target_pos.vx;
			camera_position.vy = CameraPos.vy - mission_target_pos.vy;
			camera_position.vz = mission_target_pos.vz + gCameraDistance;
		}
		else
		{
			angle = (gCameraAngle - cameraAngle + 2048) & 0xFFF;
			cameraAngle = (cameraAngle + (angle - 2048) / 8) & 0xFFF;
			angle = (cameraAngle - (gHeadTurn >> 16)) & 0xFFF;
			camera_position.vx = mission_target_pos.vx + rcossin_tbl[2 * angle] * gCameraDistance / 4096;
			camera_position.vy = CameraPos.vy - mission_target_pos.vy;
			camera_position.vz = mission_target_pos.vz + rcossin_tbl[2 * angle + 1] * gCameraDistance / 4096;
		}

		dx = mission_target_pos.vx - camera_position.vx;
		dz = mission_target_pos.vz - camera_position.vz;
		d = ISquareRoot0(dx * dx + 360000 + dz * dz);
		camera_angle.vx = (ratan2(d, camera_position.vy > 0 ? 600 : -600) - 1200) & 0xFFF;
		camera_angle.vy = -ratan2(dx, dz) & 0xFFF;
		camera_angle.vz = 0;
	}
	// [A] psx-pc: SetGeomScreen(256) left out - the PC drawing takes the projection from scr_z (stage 4)
	scr_z = 256;
	switch_detail_distance = 10000;
	IBuildWorldMatrix();
}

// [0x3dee0] [D]
// NOTE: 1 when the tripod could zoom on car 0: no collision at the scr_z the zoom would use.
int OK_To_Zoom(void)
{
	int old_z;
	int hit;
	IVECTOR pos2;

	old_z = scr_z;
	pos2.vx = car_data[0].location.vx;
	pos2.vy = -car_data[0].location.vy;
	pos2.vz = car_data[0].location.vz;
	scr_z = (dist(&camera_position, &pos2) >> 4) + 256;
	if (scr_z >= 801)
		scr_z = 800;
	if (scr_z < 256)
		scr_z = 256;
	hit = CameraCollisionCheck();
	scr_z = old_z;
	return hit == 0;
}

// [0x6D688] [D]
void CalcSplinePoint(IVECTOR *points, IVECTOR *out, int reverse, int frame)
{
	int t2, t3;
	int n2, n3;
	int c0, c1, c2, c3;
	int step;
	int x, y, z;

	/* NOTE: the divide-by-zero breaks of the original are left out; FBsegmentFrames is 20 */
	t2 = frame * frame;
	t3 = frame * frame * frame;
	n2 = FBsegmentFrames * FBsegmentFrames;
	n3 = FBsegmentFrames * FBsegmentFrames * FBsegmentFrames;
	c0 = (t3 * SplineMatrix[0][0] + t2 * SplineMatrix[1][0] * FBsegmentFrames
		+ frame * SplineMatrix[2][0] * n2 + SplineMatrix[3][0] * n3) / FBsegmentFrames;
	c1 = (t3 * SplineMatrix[0][1] + t2 * SplineMatrix[1][1] * FBsegmentFrames
		+ frame * SplineMatrix[2][1] * n2 + SplineMatrix[3][1] * n3) / FBsegmentFrames;
	c2 = (t3 * SplineMatrix[0][2] + t2 * SplineMatrix[1][2] * FBsegmentFrames
		+ frame * SplineMatrix[2][2] * n2 + SplineMatrix[3][2] * n3) / FBsegmentFrames;
	c3 = (t3 * SplineMatrix[0][3] + t2 * SplineMatrix[1][3] * FBsegmentFrames
		+ frame * SplineMatrix[2][3] * n2 + SplineMatrix[3][3] * n3) / FBsegmentFrames;

	/* the four points from points[0] forwards, or backwards when reverse */
	step = reverse ? -1 : 1;
	x = c0 * points[0].vx + c1 * points[step].vx + c2 * points[2 * step].vx + c3 * points[3 * step].vx;
	y = c0 * points[0].vy + c1 * points[step].vy + c2 * points[2 * step].vy + c3 * points[3 * step].vy;
	z = c0 * points[0].vz + c1 * points[step].vz + c2 * points[2 * step].vz + c3 * points[3 * step].vz;
	out->vx = (x >> 1) / (FBsegmentFrames * FBsegmentFrames);
	out->vy = (y >> 1) / (FBsegmentFrames * FBsegmentFrames);
	out->vz = (z >> 1) / (FBsegmentFrames * FBsegmentFrames);
}

// [0x6dbc8] [D]
// NOTE: the fly-by camera from GameLoop: position and angles on splines between the points
// (21 steps per segment); a button or the last segment ends it (CurrentGameMode 4).
void RunFlyBy(void)
{
	IVECTOR angle;

	if (paddp != 0)
	{
		CurrentGameMode = 4;
		UnPauseSFX();
		FBframe = 0;
		cameraview = 0;
		FBid++;
	}
	CalcSplinePoint(&flyby_positions[FBid], &camera_position, 0, FBframe);
	angle = flyby_angle;
	CalcSplinePoint(&flyby_angles[FBid], &angle, 0, FBframe);
	FBframe++;
	flyby_angle = angle;
	if (FBframe >= 21)
	{
		FBframe = 1;
		if (++FBid == FBnumPoints - 3)
		{
			CurrentGameMode = 4;
			FBid = FBnumPoints - 2;
			FBframe = 0;
			cameraview = 0;
			UnPauseSFX();
		}
	}
	camera_angle.vx = flyby_angle.vx & 0xFFF;
	camera_angle.vy = flyby_angle.vy & 0xFFF;
	camera_angle.vz = flyby_angle.vz & 0xFFF;
}

// [0x6dd3c] [D]
// NOTE: loads FB\<mission / 10>\FB<mission>.FB: the point count (a byte), then the positions and
// the angles as 16-byte records; cameraview 5 and the bars. Started from ExecuteMissionScript.
void InitialiseFlyBy(int mission)
{
	u_long *data;
	int i;
	char name[32];

	data = (u_long *)(_other_buffer + 4);
	FBnumPoints = 0;
	FBid = 0;
	tracking_car = 0;
	cameraview = 5;
	sprintf(name, "FB\\%d\\FB%d.FB", mission / 10, mission);
	Loadfile(name, _other_buffer);
	FBnumPoints = *(unsigned char *)_other_buffer;
	for (i = 0; i < FBnumPoints; i++, data += 4)
	{
		flyby_positions[i].vx = data[0];
		flyby_positions[i].vy = data[1];
		flyby_positions[i].vz = data[2];
	}
	for (i = 0; i < FBnumPoints; i++, data += 4)
	{
		flyby_angles[i].vx = data[0];
		flyby_angles[i].vy = data[1];
		flyby_angles[i].vz = data[2];
	}
	gCameraDistance = 1600;
	cameraAngle = (car_data[0].direction + 2048) & 0xFFF;
	InitFlyByBars();
	CurrentGameMode = 2;
	if (mission == 13)
		FBnumPoints -= 2;
}

// [0x6DEC0] [D] [A]
// NOTE: [A] psx-pc: the primitives are made in DrawFlyByBars each frame (PD), only the state is set
// here; the PSX set up of flyby_bar_top / flyby_bar_bottom / flyby_fade is kept under #if 0
void InitFlyByBars(void)
{
	flyby_fade_level = 255;
	flyby_bar_height = 0;
#if 0 // the PSX code
	POLY_F4 *top;
	POLY_F4 *bottom;
	POLY_G4 *fade;
	POLY_GT4 *fadeTpage;
	int i;

	top = flyby_bar_top;
	fade = flyby_fade;
	fadeTpage = flyby_fade_tpage;
	for ( i = 0; i < 2; i++ )
	{
		setPolyGT4(fadeTpage);
		setSemiTrans(fadeTpage, 1);
		setXY4(fadeTpage, -1, -1, 0, -1, -1, 0, 0, 0);
		fadeTpage->tpage = GetTPage(0, 2, 0, 0);

		setPolyG4(fade);

		bottom = &flyby_bar_bottom[i];
		setPolyF4(top);
		setPolyF4(bottom);
		setXY4(top, 0, 0, 512, 0, 0, 42, 512, 42);
		setXY4(bottom, 0, 214, 512, 214, 0, 256, 512, 256);
		setRGB0(top, 0, 0, 0);
		setRGB0(bottom, 0, 0, 0);

		top++;
		fade++;
		fadeTpage++;
	}
	flyby_fade_level = 255;
	flyby_bar_height = 0;
#endif
}

// [A]
// A screen quad for DrawFlyByBars, the vertices in the PSX order (top left, top right, bottom left,
// bottom right), all in one colour.
static void SetFlyByQuad(D2_VERT *v, int y0, int y1, int level)
{
	int i;

	for (i = 0; i < 4; i++)
	{
		v[i].x = (short)((i & 1) ? 512 : 0);
		v[i].y = (short)((i & 2) ? y1 : y0);
		v[i].u = 0;
		v[i].v = 0;
		v[i].r = (unsigned char)level;
		v[i].g = (unsigned char)level;
		v[i].b = (unsigned char)level;
		v[i].pad = 0;
	}
}

// [0x6E040] [D] [A]
// NOTE: [A] psx-pc: the primitives through the 2D drawing (game/draw2d.c) at OT index 0, added in the original addPrim order:
// the fade (POLY_G4 with the tpage POLY_GT4 that sets subtraction, abr 2) in modes 1-3, then the
// black bars (POLY_F4). The bars are 42 - flyby_bar_height high, as the PSX primitives hold them
// (flyby_bar_height is 0 until mode 4). The PSX code is kept under #if 0.
void DrawFlyByBars(void)
{
	D2_VERT v[4];
	int height;

	if ( (unsigned int)(CurrentGameMode - 1) < 3 )
	{
		SetFlyByQuad(v, 0, 256, flyby_fade_level);
		D2_AddPoly(0, 4, D2_GOURAUD | D2_SEMITRANS, 0, 0, v);
		D2_AddDrawMode(0, GetTPage(0, 2, 0, 0));
	}
	else if ( CurrentGameMode == 4 )
	{
		flyby_bar_height += 4;
		if ( flyby_bar_height >= 42 )
		{
			flyby_bar_height = 42;
			cameraview = 0;
			CurrentGameMode = 5;
		}
	}

	height = flyby_bar_height;
	SetFlyByQuad(v, 0, 42 - height, 0);
	D2_AddPoly(0, 4, 0, 0, 0, v);
	SetFlyByQuad(v, height + 214, 256, 0);
	D2_AddPoly(0, 4, 0, 0, 0, v);
	D2_End();

	if ( CurrentGameMode == 3 )
		flyby_fade_level -= 4;
	if ( flyby_fade_level <= 0 )
		flyby_fade_level = 0;
#if 0 // the PSX code
	int id;
	int height;
	POLY_G4 *fade;
	POLY_F4 *top;
	POLY_F4 *bottom;

	id = current->id;
	fade = &flyby_fade[id];
	top = &flyby_bar_top[id];
	bottom = &flyby_bar_bottom[id];

	if ( (unsigned int)(CurrentGameMode - 1) < 3 )
	{
		setRGB0(fade, flyby_fade_level, flyby_fade_level, flyby_fade_level);
		setRGB1(fade, flyby_fade_level, flyby_fade_level, flyby_fade_level);
		setRGB2(fade, flyby_fade_level, flyby_fade_level, flyby_fade_level);
		setRGB3(fade, flyby_fade_level, flyby_fade_level, flyby_fade_level);
		setXY4(fade, 0, 0, 512, 0, 0, 256, 512, 256);
		setSemiTrans(fade, 1);

		addPrim(current->ot, fade);
		addPrim(current->ot, &flyby_fade_tpage[current->id]);
	}
	else if ( CurrentGameMode == 4 )
	{
		flyby_bar_height += 4;
		if ( flyby_bar_height >= 42 )
		{
			flyby_bar_height = 42;
			cameraview = 0;
			CurrentGameMode = 5;
		}
		height = flyby_bar_height;
		setXY4(top, 0, 0, 512, 0, 0, 42 - height, 512, 42 - height);
		setXY4(bottom, 0, height + 214, 512, height + 214, 0, 256, 512, 256);
	}

	addPrim(current->ot, top);
	addPrim(current->ot, bottom);

	if ( CurrentGameMode == 3 )
		flyby_fade_level -= 4;
	if ( flyby_fade_level <= 0 )
		flyby_fade_level = 0;
#endif
}
