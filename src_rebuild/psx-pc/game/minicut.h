/* minicut.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_MINICUT_H
#define DR_GAME_MINICUT_H

extern MCS_POINT *mcsCameraParts[4];                                            /* 0x8B9F8 */

void PlaceCameraMiniCutScene(MCS_DATA *mcs);                                    /* 0x3D6C0 */
BOOL InitMiniCutScene(MCS_DATA *mcsData);                                       /* 0x61220 */
int ControlMiniCutScene(MCS_DATA *mcs);                                         /* 0x61240 */
int Distance3D(IVECTOR *posA, IVECTOR *posB);                                     /* 0x612FC */
void GetMCSCameraPosition(MCS_CAMERA *camera, IVECTOR *position);                /* 0x61374 */
void SetMCSCameraProgress(MCS_CAMERA *camera, IVECTOR *position);                /* 0x61408 */
void MiniCutSceneWalk(MCS_POINT *point);                                        /* 0x614DC */
void InitMiniCutSceneCamera(MCS_CAMERA *camera);                                /* 0x618C8 */
void StartMiniCutScene(MCS_DATA *mcs);                                          /* 0x61A14 */
/* ---- hand-written, kept by gen_headers.py ---- */

#define CAMERAVIEW_MINICUT			6		/* cameraview while a mini cut scene plays */

/* MCS_POINT.mode: what the script position (path) is relative to */
#define MCS_POINT_BASE_MASK			0x07
#define MCS_POINT_PLAYER			1		/* + player car */
#define MCS_POINT_SAVED_CAMERA		2		/* + the camera saved by StartMiniCutScene */
#define MCS_POINT_MISSION_CAR		3		/* + car_data[MISSION_CAR_ID] */
#define MCS_POINT_PLAYER_ROTATED	4		/* rotated by the player car matrix, + player car */
#define MCS_POINT_MISSION_ROTATED	6		/* rotated by the mission car matrix, + mission car */
#define MCS_POINT_SIDE_MASK			0x18	/* then snap to a point behind / in front of the car: */
#define MCS_POINT_SIDE_NEAR			0x08	/*   the nearer of the two */
#define MCS_POINT_SIDE_FAR			0x10	/*   the farther of the two */
#define MCS_POINT_DIST_MASK			0x60	/* how far from the car: */
#define MCS_POINT_DIST_MID			0x20	/*   750 (0: 250) */
#define MCS_POINT_DIST_FAR			0x40	/*   1500 */
#define MCS_POINT_SIDE_MISSION_CAR	0x80	/* the side points are around the mission car (mode < 0) */

/* MCS_CAMERA.flags */
#define MCS_CAMERA_FOLLOW_MASK		0x03
#define MCS_CAMERA_FOLLOW_TARGET	1		/* progress follows the look target pedestrian (PedReachedCameraTarget) */
#define MCS_CAMERA_RELATIVE_MASK	0x0C
#define MCS_CAMERA_START_RELATIVE	0x04	/* start += end */
#define MCS_CAMERA_END_RELATIVE		0x08	/* end += start */
#define MCS_CAMERA_FIXED			0x10	/* no path: the camera is not moved */

/* ---- end of hand-written ---- */

#endif
