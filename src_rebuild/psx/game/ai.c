#include "driver.h"
/* IDA folder: GAME\AI.C, addresses 0x1250C-0x4C938.
   Driver 1 PSX - civilian traffic AI, roads, junctions and roadblocks.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

// [0x148c4] [D]
void InitPlayerCarPosition(void)
{
	VECTOR start;

	memset(&car_data[0], 0, sizeof(CAR_DATA));
	if (mission.use_start_position == 0 || gInMotel != 0)
	{
		start = StartPositions[GameLevel];
		car_data[0].direction = (GameLevel == 2) ? 0 : 1024;
		car_data[0].location = StartPositions[GameLevel];
		car_data[0].location.vy = MapHeight(&car_data[0].location) + 164;
		start.vy = car_data[0].location.vy;
		InitCarPhysics(&car_data[0], (LONGVECTOR *)&start);
		TempBuildHandlingMatrix(&car_data[0], 0);
		car_data[0].model = 0;
	}
	else
	{
		car_data[0].model = 0;
		car_data[0].location.vx = mission.player_position[0];
		car_data[0].location.vy = mission.player_position[1];
		car_data[0].location.vz = mission.player_position[2];
		InitPingedCar(&car_data[0]);
		start = car_data[0].location;
		InitCarPhysics(&car_data[0], (LONGVECTOR *)&start);
		car_data[0].direction = mission.player_rotation;
		TempBuildHandlingMatrix(&car_data[0], 0);
	}
	camera_position.vx = car_data[0].location.vx;
	camera_position.vy = -car_data[0].location.vy - 200;
	camera_position.vz = car_data[0].location.vz;
}

/* The rest of the folder, not checked against the IDB yet: these come from stubs.c. The
   marks keep their IDB prototypes in the header. */
// [0x1250C] BuildPreRotatedBoxes
// [0x1262C] SlowCarInWayCheck
// [0x12E98] RoadNotSafeToEnter
// [0x130D4] SafeToEnterRoadGiveWay
// [0x138A0] SafeToSpeedUp
// [0x13A90] CarsOnRoads
// [0x13D88] ControlSpeed
// [0x142CC] ControlMaxSpeed
// [0x143CC] GetPingPoints
// [0x147C4] BuildJunctionPingInfo
// [0x14F28] CheckCivilianScenaryCollisions
// [0x14FC4] GetTargetLaneCoords
// [0x15338] GetLaneOffset
// [0x1548C] InitCopState
// [0x154A8] AllocateAndPlaceCar
// [0x16094] InstantCivilianCar
// [0x1638C] InstantCopCar
// [0x16760] InstantCivCar
// [0x16B24] AddCarRelativeToPlayer
// [0x16CE4] InitialiseAI
// [0x16F0C] SelectNextRoad
// [0x17780] SteerCarIntoAllignment
// [0x17A50] RoomForMoreCars
// [0x17A64] AddCivilianCar
// [0x17AA0] EnsureFreeCarSlot
// [0x17C50] RemoveCivilianCar
// [0x17D6C] CivilianState_EMPTY
// [0x17D74] CivilianState_PARKED
// [0x17DE8] CivilianState_MOVING
// [0x18100] SetWheelAngle
// [0x181B4] CivilianState_TURNING
// [0x18478] CivilianState_SWERVING_LEFT
// [0x184DC] CivilianState_SWERVING_RIGHT
// [0x18540] CivilianState_LEADING
// [0x18548] CivilianState_LEADREC
// [0x18550] CivilianState_BLOCKING
// [0x18618] TryParkingCar
// [0x18900] TryUnparkingCar
// [0x18C74] TryChangingLanes
// [0x18F44] FindCarAhead
// [0x192D0] IsRoadblockCar
// [0x19314] RequestRoadBlock
// [0x1943C] SetupRoadBlock
// [0x197E0] AddRoadBlockCar
// [0x19AF4] CreateRoadblock
// [0x19DAC] CanPlaceRoadblock
// [0x19E88] IsRoadBlockPossible
// [0x19FEC] ControlRoadBlock
// [0x1A008] ResetRoadBlock
// [0x1A024] RemoveRoadBlock
// [0x1A1BC] PlayerCloseToCar
// [0x1A30C] ControlAI
// [0x1AC18] CheckRedLights
// [0x1AE7C] StoreGameFlags
// [0x1AECC] RestoreGameFlags
// [0x1AF2C] InitCar
// [0x1B198] FindOncomingCivilianCar
// [0x4C8F8] SetLastHitCar
