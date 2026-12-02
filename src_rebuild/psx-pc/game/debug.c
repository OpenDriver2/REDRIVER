#include "driver.h"
/* IDA folder: GAME\DEBUG.C, addresses 0x25C68-0x25F30.
   Driver 1 PSX - the (stripped-menu) debug command dispatcher.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* Data in address order. */
int debugCommand;						/* 0x9684C */
/* NOTE: 0x9685C..0x96864 are never read; placed here as the words before debugFlag (guess). */
static int debug_unused_9685C;			/* 0x9685C */
static int debug_unused_96860;			/* 0x96860 */
static int debug_unused_96864;			/* 0x96864 */
int debugFlag;							/* 0x96868 */
char gRunDebugCommand;					/* 0x96894 */

// [0x25C68] [D]
// NOTE: the IDA name DoDebugCommand is invented; dword_9684C is not written by
// any translated code (a stripped debug menu), so the command numbers are
// documented by their effects only.
void DoDebugCommand(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int startpos[3];
	SVECTOR r;
	SVECTOR rot;

	switch ( debugCommand )
	{
		case 1:
			game_over = 1;
			gRunDebugCommand = 0;
			pauseflag = 0;
			debugFlag = 0;
			debugCommand = 0;
			PauseSound();
			ReplayMode = 0;
			NoPlayerControl = 0;
			PlayerCar = 0;
			break;
		case 2:
			gInvincibleCar ^= 1;
			break;
		case 3:
			ResetPlayerDenting();
			break;
		case 4:
			memset(&rot, 0, sizeof(rot));
			rot.vy = car_data[0].direction;
			r = rot;
			startpos[0] = car_data[0].location.vx;
			startpos[1] = car_data[0].location.vy - 100;
			startpos[2] = car_data[0].location.vz;
			InitCarPhysics(car_data, startpos);
			car_data[0].wheel_speed = 0;
			RotMatrix(&r, &car_data[0].where);
			break;
		case 5:
			gRainCount = 180;
			wetness = 10000;
			gSnowCount = 0;
			break;
		case 6:
			gSnowCount = (unsigned char)-76;
			gRainCount = 0;
			wetness = 10000;
			break;
		case 7:
			gRainCount = 0;
			wetness = 0;
			gSnowCount = 0;
			break;
		case 9:
			game_over = 1;
			gRunDebugCommand = 0;
			pauseflag = 0;
			debugFlag = 0;
			debugCommand = 0;
			PauseSound();
			ReplayMode = 0;
			NoPlayerControl = 0;
			PlayerCar = 0;
			if ( ++gPlayerCarModelType >= 4 )
				gPlayerCarModelType = 0;
			break;
		case 10:
			game_over = 1;
			gRunDebugCommand = 0;
			pauseflag = 0;
			debugCommand = 0;
			PauseSound();
			PlayerCar = MISSION_CAR_ID;
			TheRecordingCar = MISSION_CAR_ID;
			gMissionReplaying = 0;
			gMissionRecording = 1;
			ReplayMode = (GameLevel == 2 || GameLevel == 6) ? 7 : 6;
			NoPlayerControl = 0;
			break;
		case 11:
			game_over = 1;
			gRunDebugCommand = 0;
			pauseflag = 0;
			debugCommand = 0;
			PauseSound();
			TheRecordingCar = MISSION_CAR_ID;
			PlayerCar = 0;
			ReplayMode = (GameLevel == 2 || GameLevel == 6) ? 8 : 3;
			NoPlayerControl = 0;
			gMissionReplaying = 1;
			gMissionRecording = 0;
			break;
		case 12:
			NoPlayerControl = 1;
			gKeepReplayCameras = 1;
			game_over = 1;
			gRunDebugCommand = 0;
			pauseflag = 0;
			debugCommand = 0;
			PauseSound();
			break;
		default:
			return;
	}
#endif
}
