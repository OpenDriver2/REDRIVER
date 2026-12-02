#include "driver.h"
/* Driver 1 PSX - mini cut scenes: a scripted camera path and up to three
   pedestrians walking along cameras[0] (started by the mission script).
   IDA folder: GAME/MINICUT.C, addresses 0x3D6C0, 0x61220-0x61BB0. */


#define MCS_SCREEN_Z			256
#define MCS_DETAIL_DISTANCE		10000
#define MCS_LOOK_HEIGHT			(-300)	/* StartMiniCutScene: look_offset.vy */

/* MiniCutSceneWalk: the side points behind / in front of the car */
#define MCS_SIDE_DIST_NEAR		250
#define MCS_SIDE_DIST_MID		750
#define MCS_SIDE_DIST_FAR		1500

/* Data owned by this file: the IDB types and initial values, in address order. */
/* 0x8B9F8 */
MCS_POINT *mcsCameraParts[4] =
{
	(MCS_POINT *)&mcsData, (MCS_POINT *)((char *)&mcsData + 24),
	(MCS_POINT *)((char *)&mcsData + 56), (MCS_POINT *)((char *)&mcsData + 80),
};

// [0x3D6C0] [D] [A]
// NOTE: psx-pc: SetGeomScreen is left out, the PC drawing takes the projection from scr_z (stage 4).
void PlaceCameraMiniCutScene(MCS_DATA *mcs)
{
	int dx, dy, dz;

	GetMCSCameraPosition(&mcs->cameras[1], &camera_position);

	dx = mcs->look_target->vx + mcs->look_offset.vx - camera_position.vx;
	dy = mcs->look_target->vy + mcs->look_offset.vy - camera_position.vy;
	dz = mcs->look_target->vz + mcs->look_offset.vz - camera_position.vz;

	camera_angle.vx = (1024 - ratan2(ISquareRoot0(dx * dx + dz * dz), dy)) & 0xFFF;
	camera_angle.vy = -ratan2(dx, dz) & 0xFFF;
	camera_angle.vz = 0;

	// [A] psx-pc: SetGeomScreen(MCS_SCREEN_Z) left out - the PC drawing takes the projection from scr_z (stage 4)
	scr_z = MCS_SCREEN_Z;
	switch_detail_distance = MCS_DETAIL_DISTANCE;
	IBuildWorldMatrix();
}

// [0x61220] [D]
BOOL InitMiniCutScene(MCS_DATA *mcsData)
{
	return ClearMem(mcsData, sizeof(MCS_DATA));
}

// [0x61240] [D]
// Returns the number of actors still walking; restores the camera when none is left.
int ControlMiniCutScene(MCS_DATA *mcs)
{
	int num_actors;

	num_actors = mcs->num_actors;
	mcs->cameras[1].progress = mcs->cameras[0].progress;

	if (num_actors != 0)
	{
		/* one path point a frame */
		MiniCutSceneWalk(mcsCameraParts[CameraCnt % 4]);
	}
	else
	{
		ping_in_pedestrians = 1;
		camera_position.vx = mcs->saved_x;
		camera_position.vy = mcs->saved_y;
		camera_position.vz = mcs->saved_z;
		cameraview = (unsigned char)mcs->saved_cameraview;
		mcs->active = 0;
	}

	return num_actors;
}

// [0x612FC] [D]
int Distance3D(IVECTOR *posA, IVECTOR *posB)
{
	int dx, dy, dz;

	dx = posA->vx - posB->vx;
	dy = posA->vy - posB->vy;
	dz = posA->vz - posB->vz;

	return ISquareRoot0(dx * dx + dy * dy + dz * dz);
}

// [0x61374] [D]
void GetMCSCameraPosition(MCS_CAMERA *camera, IVECTOR *position)
{
	int progress;

	progress = camera->progress;

	if ((camera->flags & MCS_CAMERA_FIXED) == 0)
	{
		position->vx = camera->start.position.vx + FIXED_ROUND(progress * (camera->end.position.vx - camera->start.position.vx));
		position->vy = camera->start.position.vy + FIXED_ROUND(progress * (camera->end.position.vy - camera->start.position.vy));
		position->vz = camera->start.position.vz + FIXED_ROUND(progress * (camera->end.position.vz - camera->start.position.vz));
	}
}

// [0x61408] [D]
void SetMCSCameraProgress(MCS_CAMERA *camera, IVECTOR *position)
{
	if ((camera->flags & MCS_CAMERA_FIXED) == 0)
		camera->progress = (Distance3D(position, &camera->start.position) * ONE) / camera->length;
}

// [0x614DC] [D]
// Places a path point: the script position made relative to its base, then optionally
// snapped to the nearer / farther of the two points behind and in front of a car.
void MiniCutSceneWalk(MCS_POINT *point)
{
	int *path;
	int mode;
	int x, y, z;
	IVECTOR behind;
	IVECTOR front;
	int distBehind, distFront;

	x = car_data[0].location.vx;
	y = car_data[0].location.vy;
	z = car_data[0].location.vz;

	path = point->path;
	mode = point->mode;

	point->position.vx = path[0];
	point->position.vy = path[1];
	point->position.vz = path[2];

	switch (mode & MCS_POINT_BASE_MASK)
	{
		case MCS_POINT_PLAYER:
			point->position.vx += x;
			point->position.vy -= y;
			point->position.vz += z;
			break;
		case MCS_POINT_SAVED_CAMERA:
			point->position.vx += mcsData.saved_x;
			point->position.vy += mcsData.saved_y;
			point->position.vz += mcsData.saved_z;
			break;
		case MCS_POINT_PLAYER_ROTATED:
			ISetRotMatrix(&drawCarMat[0]);
			IMatrixRotate(&point->position);
			point->position.vx += x;
			point->position.vy -= y;
			point->position.vz += z;
			break;
		case MCS_POINT_MISSION_ROTATED:
			ISetRotMatrix(&drawCarMat[MISSION_CAR_ID]);
			IMatrixRotate(&point->position);
			/* fall through */
		case MCS_POINT_MISSION_CAR:
			point->position.vx += car_data[MISSION_CAR_ID].location.vx;
			point->position.vy -= car_data[MISSION_CAR_ID].location.vy;
			point->position.vz += car_data[MISSION_CAR_ID].location.vz;
			break;
	}

	behind.vy = 0;
	behind.vz = 0;

	switch (mode & MCS_POINT_DIST_MASK)
	{
		case MCS_POINT_DIST_MID:
			behind.vx = -MCS_SIDE_DIST_MID;
			break;
		case MCS_POINT_DIST_FAR:
			behind.vx = -MCS_SIDE_DIST_FAR;
			break;
		default:
			behind.vx = -MCS_SIDE_DIST_NEAR;
			break;
	}

	/* the player car matrix, also when the points are around the mission car */
	ISetRotMatrix(&drawCarMat[0]);
	IMatrixRotate(&behind);

	if (mode & MCS_POINT_SIDE_MISSION_CAR)
	{
		x = car_data[MISSION_CAR_ID].location.vx;
		y = car_data[MISSION_CAR_ID].location.vy;
		z = car_data[MISSION_CAR_ID].location.vz;
	}

	front.vx = x - behind.vx;
	front.vy = -y - behind.vy;
	front.vz = z - behind.vz;
	front.pad = 0;		/* NOTE: left unset in the original (never read) */

	behind.vx += x;
	behind.vy -= y;
	behind.vz += z;

	distBehind = Distance3D(&behind, &point->position);
	distFront = Distance3D(&front, &point->position);

	switch (mode & MCS_POINT_SIDE_MASK)
	{
		case MCS_POINT_SIDE_NEAR:
			point->position = distBehind < distFront ? behind : front;
			break;
		case MCS_POINT_SIDE_FAR:
			point->position = distFront < distBehind ? behind : front;
			break;
	}
}

// [0x618C8] [D]
void InitMiniCutSceneCamera(MCS_CAMERA *camera)
{
	MiniCutSceneWalk(&camera->start);
	MiniCutSceneWalk(&camera->end);

	if ((camera->flags & MCS_CAMERA_FIXED) == 0)
		camera->length = Distance3D(&camera->start.position, &camera->end.position);

	switch (camera->flags & MCS_CAMERA_RELATIVE_MASK)
	{
		case MCS_CAMERA_START_RELATIVE:
			camera->start.position.vx += camera->end.position.vx;
			camera->start.position.vy += camera->end.position.vy;
			camera->start.position.vz += camera->end.position.vz;
			break;
		case MCS_CAMERA_END_RELATIVE:
			camera->end.position.vx += camera->start.position.vx;
			camera->end.position.vy += camera->start.position.vy;
			camera->end.position.vz += camera->start.position.vz;
			break;
	}
}

// [0x61A14] [D]
// Saves the camera and sends the actors (the last pedestrian slots) from around
// cameras[0].start to cameras[0].end; the camera follows cameras[1].
void StartMiniCutScene(MCS_DATA *mcs)
{
	int num_actors;
	int i;
	PEDESTRIAN *pPed;
	MCS_ACTOR *actor;

	num_actors = mcs->num_actors;
	if (num_actors == 0)
		return;

	mcs->saved_x = camera_position.vx;
	mcs->saved_y = camera_position.vy;
	mcs->saved_z = camera_position.vz;
	*(unsigned char *)&mcs->saved_cameraview = cameraview;	/* only the low byte is stored */
	ping_in_pedestrians = 0;

	InitMiniCutSceneCamera(&mcs->cameras[1]);
	cameraview = CAMERAVIEW_MINICUT;

	mcs->look_offset.vx = 0;
	mcs->look_offset.vy = MCS_LOOK_HEIGHT;
	mcs->look_offset.vz = 0;

	InitMiniCutSceneCamera(&mcs->cameras[0]);

	pPed = &pedestrians[MAX_PEDESTRIANS - 1];
	mcs->look_target = &pPed->position;
	actor = mcs->actors;

	for (i = 0; i < num_actors; i++)
	{
		pPed->type = actor->type;
		InitPedestrianMotion(pPed);

		pPed->position.vx = mcs->cameras[0].start.position.vx + actor->x;
		pPed->position.vz = mcs->cameras[0].start.position.vz + actor->z;
		pPed->position.vy = -MapHeight(&pPed->position);

		pPed->target.vx = mcs->cameras[0].end.position.vx;
		pPed->target.vy = mcs->cameras[0].end.position.vy;
		pPed->target.vz = mcs->cameras[0].end.position.vz;

		pPed->flags = actor->flags | PED_FLAG_ACTIVE | PED_FLAG_CAMERA_TARGET;
		pPed->pallet = actor->pallet;
		pPed->speed = actor->speed;

		pPed--;
		actor++;
	}

	mcs->active = 1;
}
