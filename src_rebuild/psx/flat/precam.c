#include "driver.h"
/* Driver 1 PSX - motel camera paths.
   IDA folder: FLAT/PRESCAM.C, addresses 0x1C9848-0x1C9E24.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* Types from psx/types/game.h (proposed for a shared PSX type header). */



/* Data at 0x1D3150..0x1D3220, in address order. */
unsigned char *motel_camera_data = 0;
/* 0x1D3154..0x1D315C: unnamed padding inside this chunk. */
MOTEL_CAM_PATH *motel_cam_paths[10];
MOTEL_CAM_FRAME *motel_cam_frames[10];
MOTEL_CAM_FRAME *motel_cam_frame = 0;
int motel_camera_position_state[3] = { 0, 0, 0 };
int motel_camera_target_state[3] = { 0, 0, 0 };
/* NOTE: guessed duplicate camera-angle state; only written by StepCameraPath. */
int motel_camera_angle_x = 0;
int motel_camera_angle_y = 0;
int motel_camera_up_state[3] = { 0, 0, 0 };
int motel_camera_index = 0;
int motel_camera_destination = 0;
int motel_camera_frame_index = 0;
int motel_camera_direction = 0;
/* NOTE: role unresolved; cleared with the camera state, possibly a saved target vector. */
int motel_camera_saved_x = 0;
int motel_camera_saved_y = 0;
int motel_camera_saved_z = 0;
int motel_camera_frame_count = 0;

// [0x1C9848] [D]
// Strings: "DATA\\%d.PBN" at 0x1C0A18.
void InitMotelCameras(int level)
{
	unsigned int record_size;
	int file_size;
	int i;
	MOTEL_CAM_FRAME **frames_out;
	MOTEL_CAM_PATH **paths_out;
	unsigned int *data;
	MOTEL_CAM_PATH *path;
	char name[32];

	sprintf(name, "DATA\\%d.PBN", level);
	motel_camera_data = (unsigned char *)mallocptr;
	file_size = Loadfile(name, mallocptr);
	data = (unsigned int *)motel_camera_data;
	mallocptr += file_size;
	i = 0;
	frames_out = motel_cam_frames;
	paths_out = motel_cam_paths;
	do
	{
		record_size = *data++;
		path = (MOTEL_CAM_PATH *)data;
		*paths_out = path;
		*frames_out++ = path->frames;
		++i;
		data += record_size >> 2;
		++paths_out;
	}
	while ( i < 10 );
}

// [0x1C98F4] [D]
void ResetMotelCamera(void)
{
	motel_camera_saved_x = 0;
	motel_camera_saved_y = 0;
	motel_camera_saved_z = 0;
	motel_camera_moving = 0;
	motel_camera_frame_index = 0;
	motel_camera_frame_count = 0;
}

// [0x1C9928] [D]
void StartMotelCameraMove(int direction)
{
	int path_index;

	motel_camera_moving = 0;
	if ( motel_camera_direction == 0 )
	{
		if ( direction != 0 )
		{
			if ( ++motel_camera_option >= 5 )
				motel_camera_option = 0;
			path_index = motel_camera_index;
		}
		else
		{
			path_index = motel_camera_destination;
		}
		motel_cam_frame = motel_cam_frames[path_index];
	}
	else if ( motel_camera_direction == 1 )
	{
		if ( direction == 0 )
		{
			if ( --motel_camera_option < 0 )
				motel_camera_option = 4;
			path_index = motel_camera_index;
		}
		else
		{
			path_index = motel_camera_destination;
		}
		motel_cam_frame = motel_cam_frames[path_index];
	}
	motel_camera_destination = motel_camera_option;
	motel_camera_index = motel_camera_option;
	StepCameraPath();
}

// [0x1C9A0C] [D]
void SetMotelCameraIndex(int camera)
{
	motel_camera_index = camera;
}

// [0x1C9C0C] [D]
void FollowCameraPath(void)
{
	int settled_camera;

	if ( motel_camera_moving != 0 )
	{
		if ( motel_camera_frame_index < motel_camera_frame_count )
		{
			StepCameraPath();
			++motel_camera_frame_index;
		}
		else
		{
			motel_camera_frame_count = 0;
			settled_camera = motel_camera_destination;
			motel_camera_saved_x = 0;
			motel_camera_saved_y = 0;
			motel_camera_saved_z = 0;
			motel_camera_destination = -1;
			motel_camera_moving = 0;
			motel_camera_frame_index = 0;
			motel_camera_index = settled_camera;
		}
	}
	else
	{
		camera_position.vx = motel_camera_position_state[0];
		camera_position.vy = motel_camera_position_state[1];
		camera_position.vz = motel_camera_position_state[2];
		PointCameraAtTarget(motel_camera_target_state, motel_camera_up_state);
	}
}

// [0x1C9CF0] [D]
void StepCameraPath(void)
{
	short *sin_entry;
	int cos_value;
	int angle;
	MOTEL_CAM_FRAME *next_frame;
	int target[4];
	int up[4];

	camera_position.vx = motel_cam_frame->posx;
	motel_camera_position_state[0] = camera_position.vx;
	camera_position.vy = motel_cam_frame->posy;
	motel_camera_position_state[1] = camera_position.vy;
	camera_position.vz = motel_cam_frame->posz;
	motel_camera_position_state[2] = camera_position.vz;
	target[0] = motel_cam_frame->targetx;
	motel_camera_target_state[0] = target[0];
	target[1] = motel_cam_frame->targety;
	motel_camera_target_state[1] = target[1];
	target[2] = motel_cam_frame->targetz;
	motel_camera_target_state[2] = target[2];
	sin_entry = &rcossin_tbl[2 * (motel_cam_frame->roll & 0xFFF)];
	up[0] = *sin_entry;
	motel_camera_up_state[0] = up[0];
	cos_value = sin_entry[1];
	up[2] = 0;
	motel_camera_up_state[2] = 0;
	up[1] = -cos_value;
	motel_camera_up_state[1] = -cos_value;
	PointCameraAtTarget(target, up);
	motel_camera_angle_x = 0;
	camera_angle.vx = 0;
	angle = ratan2(camera_position.vx - target[0], target[2] - camera_position.vz) & 0xFFF;
	camera_angle.vy = angle;
	motel_camera_angle_y = angle;
	if ( motel_camera_direction != 0 )
		next_frame = motel_cam_frame + 1;
	else
		next_frame = motel_cam_frame - 1;
	motel_cam_frame = next_frame;
}
