/* precam.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FLAT_PRECAM_H
#define DR_FLAT_PRECAM_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct MOTEL_CAM_FRAME MOTEL_CAM_FRAME;
typedef struct MOTEL_CAM_PATH MOTEL_CAM_PATH;

struct MOTEL_CAM_FRAME
{
  int posx;
  int posy;
  int posz;
  int targetx;
  int targety;
  int targetz;
  int roll;
};
DR_SIZE(MOTEL_CAM_FRAME, 28);

struct MOTEL_CAM_PATH
{
  int unknown[10];
  int num_frames;
  struct MOTEL_CAM_FRAME frames[1];
};
DR_SIZE(MOTEL_CAM_PATH, 72);
/* ---- end of IDB types ---- */

extern unsigned char *motel_camera_data;                                        /* 0x1D3150 */
extern MOTEL_CAM_PATH *motel_cam_paths[10];                                     /* 0x1D3160 */
extern MOTEL_CAM_FRAME *motel_cam_frames[10];                                   /* 0x1D3190 */
extern MOTEL_CAM_FRAME *motel_cam_frame;                                        /* 0x1D31B8 */
extern int motel_camera_position_state[3];                                      /* 0x1D31C0 */
extern int motel_camera_target_state[3];                                        /* 0x1D31D0 */
extern int motel_camera_angle_x;                                                /* 0x1D31E0 */
extern int motel_camera_angle_y;                                                /* 0x1D31E4 */
extern int motel_camera_up_state[3];                                            /* 0x1D31F0 */
extern int motel_camera_index;                                                  /* 0x1D3200 */
extern int motel_camera_destination;                                            /* 0x1D3204 */
extern int motel_camera_frame_index;                                            /* 0x1D3208 */
extern int motel_camera_direction;                                              /* 0x1D320C */
extern int motel_camera_saved_x;                                                /* 0x1D3210 */
extern int motel_camera_saved_y;                                                /* 0x1D3214 */
extern int motel_camera_saved_z;                                                /* 0x1D3218 */
extern int motel_camera_frame_count;                                            /* 0x1D321C */

void InitMotelCameras(int level);                                               /* 0x1C9848 */
void ResetMotelCamera(void);                                                    /* 0x1C98F4 */
void StartMotelCameraMove(int direction);                                       /* 0x1C9928 */
void SetMotelCameraIndex(int camera);                                           /* 0x1C9A0C */
void FollowCameraPath(void);                                                    /* 0x1C9C0C */
void StepCameraPath(void);                                                      /* 0x1C9CF0 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
