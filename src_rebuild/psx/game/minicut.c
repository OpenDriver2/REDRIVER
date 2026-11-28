#include "driver.h"
/* Driver 1 PSX - mini cut scenes: camera paths and cutscene pedestrians.
   IDA folder: GAME\MINICUT.C, addresses 0x3D6C0-0x61BB0.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: minimal file-local layouts at the verified IDA offsets. Propose moving
   MCS_CAMERA/MCS_DATA/PEDESTRIAN/CAR_DATA to a shared PSX type header. */



/* Other-file data (addresses from the IDB). */

extern void _MatrixRotate(VECTOR *pos);

// [0x3D6C0] [D]
void PlaceCameraMiniCutScene(MCS_DATA *mcs)
{
	int y, x, z;

	GetMCSCameraPosition(&mcs->cameras[1], &camera_position);
	y = mcs->field_70->vx + mcs->field_74.vx - camera_position.vx;
	x = mcs->field_70->vy + mcs->field_74.vy - camera_position.vy;
	z = mcs->field_70->vz + mcs->field_74.vz - camera_position.vz;
	camera_angle.vx = (short)((1024 - ratan2(SquareRoot0(y * y + z * z), x)) & 0xFFF);
	camera_angle.vy = (short)(-ratan2(y, z) & 0xFFF);
	camera_angle.vz = 0;
	SetGeomScreen(256);
	scr_z = 256;
	switch_detail_distance = 10000;
	BuildWorldMatrix();
}

// [0x61220] [D]
int InitMiniCutScene(MCS_DATA *mcsData)
{
	return ClearMem(mcsData, 0xD4);
}

// [0x61240] [D]
int ControlMiniCutScene(MCS_DATA *mcs)
{
	int active;

	active = mcs->field_d0;
	/* NOTE: original copies the four bytes at field_34 with one dword store. */
	memcpy(&mcs->cameras[1].field_34, &mcs->cameras[0].field_34, 4);
	if (active)
	{
		MiniCutSceneWalk(mcsCameraParts[CameraCnt % 4]);
	}
	else
	{
		ping_in_pedestrians = 1;
		camera_position.vx = mcs->field_84;
		camera_position.vy = mcs->field_88;
		camera_position.vz = mcs->field_8c;
		cameraview = (unsigned char)mcs->field_90;
		mcs->field_d1 = 0;
	}
	return active;
}

// [0x612FC] [D]
int Distance3D(VECTOR *posA, VECTOR *posB)
{
	int dy = posA->vy - posB->vy;
	int dz = posA->vz - posB->vz;

	return SquareRoot0((posA->vx - posB->vx) * (posA->vx - posB->vx) + dy * dy + dz * dz);
}

// [0x61374] [D]
int GetMCSCameraPosition(MCS_CAMERA *camera, VECTOR *position)
{
	int progress;
	int result;
	int dz;

	progress = *(int *)&camera->field_34;
	result = camera->field_36 & 0x10;
	if ((camera->field_36 & 0x10) == 0)
	{
		position->vx = camera->field_00 + ((progress * (camera->field_18 - camera->field_00) + 2048) >> 12);
		position->vy = camera->field_04 + ((progress * (camera->field_1c - camera->field_04) + 2048) >> 12);
		dz = camera->field_08;
		result = (progress * (camera->field_20 - dz) + 2048) >> 12;
		position->vz = dz + result;
	}
	return result;
}

// [0x61408] [D]
int SetMCSCameraProgress(MCS_CAMERA *camera, VECTOR *position)
{
	int result;
	int dy, dz, distance, scaled;

	result = camera->field_36 & 0x10;
	if ((camera->field_36 & 0x10) == 0)
	{
		dy = position->vy - camera->field_04;
		dz = position->vz - camera->field_08;
		distance = SquareRoot0((position->vx - camera->field_00) * (position->vx - camera->field_00) + dy * dy + dz * dz);
		scaled = distance << 12;
		if (camera->field_30 == -1 && scaled == 0x80000000)
			_break(6, 0);
		*(int *)&camera->field_34 = scaled / camera->field_30;
		return scaled / camera->field_30;
	}
	return result;
}

// [0x614DC] [D]
int MiniCutSceneWalk(MCS_CAMERA *camera)
{
	int *path;
	signed char mode;
	int vx, vy, vz;
	int v20, v21, v22;
	int v23;							// NOTE: never assigned in the IDB pseudocode
	VECTOR pos;
	int d0, d1, d2;
	int dA, dB, dC;
	int distA, distB;
	int result;

	vx = car_data[0].location.vx;
	vy = car_data[0].location.vy;
	vz = car_data[0].location.vz;
	path = camera->field_10;
	mode = camera->field_14;
	camera->field_00 = path[0];
	camera->field_04 = path[1];
	camera->field_08 = path[2];
	switch (mode & 7)
	{
	case 1:
		camera->field_00 += vx;
		camera->field_04 -= vy;
		camera->field_08 += vz;
		break;
	case 2:
		camera->field_00 += mcsData.field_84;
		camera->field_04 += mcsData.field_88;
		camera->field_08 += mcsData.field_8c;
		break;
	case 3:
		goto use_car_23;
	case 4:
		SetRotMatrix(drawCarMat);
		_MatrixRotate((VECTOR *)camera);
		camera->field_00 += vx;
		camera->field_04 -= vy;
		camera->field_08 += vz;
		break;
	case 6:
		SetRotMatrix(&drawCarMat[23]);
		_MatrixRotate((VECTOR *)camera);
	use_car_23:
		camera->field_00 += car_data[23].location.vx;
		camera->field_04 -= car_data[23].location.vy;
		camera->field_08 += car_data[23].location.vz;
		break;
	default:
		break;
	}
	pos.vx = 0;
	pos.vy = 0;
	pos.vz = 0;
	switch (mode & 0x60)
	{
	case 0x20:
		pos.vx = -750;
		break;
	case 0x40:
		pos.vx = -1500;
		break;
	default:
		pos.vx = -250;
		break;
	}
	SetRotMatrix(drawCarMat);
	_MatrixRotate(&pos);
	if (mode < 0)
	{
		vx = car_data[23].location.vx;
		vy = car_data[23].location.vy;
		vz = car_data[23].location.vz;
	}
	v20 = vx - pos.vx;
	v21 = -vy - pos.vy;
	v22 = vz - pos.vz;
	pos.vx += vx;
	pos.vy -= vy;
	pos.vz += vz;
	d0 = pos.vx - camera->field_00;
	d1 = pos.vy - camera->field_04;
	d2 = pos.vz - camera->field_08;
	distA = SquareRoot0(d0 * d0 + d1 * d1 + d2 * d2);
	dA = v20 - camera->field_00;
	dB = v21 - camera->field_04;
	dC = v22 - camera->field_08;
	distB = SquareRoot0(dA * dA + dB * dB + dC * dC);
	if ((mode & 0x18) == 8)
	{
		if (distA < distB)
			goto closer_alt;
		goto use_alt;
	}
	result = 16;
	if ((unsigned)(mode & 0x18) >= 9)
	{
		result = distB < distA;
		if ((mode & 0x18) == 0x10)
		{
			if (distB < distA)
			{
			closer_alt:
				result = pos.vx;
				*(VECTOR *)&camera->field_00 = pos;
				return result;
			}
		use_alt:
			result = v20;
			v23 = 0;				// NOTE: uninitialised in the original
			camera->field_00 = v20;
			camera->field_04 = v21;
			camera->field_08 = v22;
			camera->field_0c = v23;
		}
	}
	return result;
}

// [0x618C8] [D]
int InitMiniCutSceneCamera(MCS_CAMERA *camera)
{
	int dy, dz;
	int result;

	MiniCutSceneWalk(camera);
	MiniCutSceneWalk((MCS_CAMERA *)&camera->field_18);
	if ((camera->field_36 & 0x10) == 0)
	{
		dy = camera->field_04 - camera->field_1c;
		dz = camera->field_08 - camera->field_20;
		camera->field_30 = SquareRoot0(
			(camera->field_00 - camera->field_18) * (camera->field_00 - camera->field_18)
			+ dy * dy + dz * dz);
	}
	result = (camera->field_36 & 0xC) < 5;
	if ((camera->field_36 & 0xC) == 4)
	{
		dy = camera->field_1c;
		dz = camera->field_20;
		camera->field_00 += camera->field_18;
		result = camera->field_04 + dy;
		camera->field_04 = result;
		camera->field_08 += dz;
	}
	else if ((unsigned)(camera->field_36 & 0xC) >= 5)
	{
		result = 8;
		if ((camera->field_36 & 0xC) == 8)
		{
			dy = camera->field_04;
			dz = camera->field_08;
			camera->field_18 += camera->field_00;
			result = camera->field_1c + dy;
			camera->field_1c = result;
			camera->field_20 += dz;
		}
	}
	return result;
}

// [0x61A14] [D]
// NOTE: the IDB's byte/int pointer arithmetic is written with named fields.
// mcs->field_d1 (byte after field_d0) is the "started" flag.
void StartMiniCutScene(MCS_DATA *mcs)
{
	unsigned int count;
	int i;
	PEDESTRIAN *ped;
	int *actorData;
	unsigned char *extra;

	count = mcs->field_d0;
	if (!count)
		return;
	mcs->field_84 = camera_position.vx;
	mcs->field_88 = camera_position.vy;
	mcs->field_8c = camera_position.vz;
	mcs->field_90 = (int)cameraview;
	ping_in_pedestrians = 0;
	InitMiniCutSceneCamera(&mcs->cameras[1]);
	cameraview = 6;
	mcs->field_74.vx = 0;
	mcs->field_74.vy = -300;
	mcs->field_74.vz = 0;
	InitMiniCutSceneCamera(mcs->cameras);
	ped = &pedestrians[19];
	mcs->field_70 = &ped->position;
	actorData = &mcs->field_94;
	extra = (unsigned char *)mcs + 0xA6;
	for (i = 0; i < (int)count; i++)
	{
		ped->type = extra[-2];
		InitPedestrianMotion(ped);
		ped->position.vx = mcs->cameras[0].field_00 + actorData[0];
		ped->position.vz = mcs->cameras[0].field_08 + *(int *)&extra[-10];
		ped->position.vy = -MapHeight(&ped->position);
		ped->target.vx = mcs->cameras[0].field_18;
		ped->target.vy = mcs->cameras[0].field_1c;
		ped->target.vz = mcs->cameras[0].field_20;
		ped->flags = *(int *)&extra[-6] | 0x50;
		ped->pallet = extra[-1];
		ped->speed = extra[0];
		--ped;
		actorData += 5;
		extra += 20;
	}
	mcs->field_d1 = 1;
}
