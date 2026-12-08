/* camera.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_CAMERA_H
#define DR_GAME_CAMERA_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct COLLISION_PACKET COLLISION_PACKET;

struct COLLISION_PACKET
{
  short type;
  short xpos;
  short ypos;
  short zpos;
  short flags;
  short yang;
  short empty;
  short xsize;
  short ysize;
  short zsize;
};
DR_SIZE(COLLISION_PACKET, 20);
/* ---- end of IDB types ---- */

extern IVECTOR CameraPos;                                                        /* 0x8A1DC */
extern IMATRIX face_camera_work;                                                 /* 0x8A1EC */
extern IVECTOR camera_position;                                                  /* 0x8A8F0 */
extern int SplineMatrix[4][4];                                                  /* 0x8D0AC */
extern int CameraCar;                                                           /* 0x9688C */
extern int TargetCar;                                                           /* 0x96890 */
extern unsigned char cameraview;                                                /* 0x96897 */
extern char inGameCamera[4];                                                    /* 0x968A4 */
extern int switch_detail_distance;                                              /* 0x96A48 */
extern int cameraAngle;                                                         /* 0x96A58 */
extern int gCameraDistance;                                                     /* 0x96A60 */
extern int gCameraAngle;                                                        /* 0x96A6C */
extern int gHeadTurnTarget;                                                     /* 0x96A74 */
extern int gHeadTurn;                                                           /* 0x96A78 */
extern int headTimer;                                                           /* 0x96A7C */
extern int incar_camera_dist;                                                   /* 0x96A84 */
extern SVECTOR camera_angle;                                                    /* 0x96C48 */
extern int FBsegmentFrames;                                                     /* 0x96F74 */
extern int FBnumPoints;                                                         /* 0x96F84 */
extern int flyby_fade_level;                                                    /* 0x96F88 */
extern unsigned char flyby_bar_height;                                          /* 0x96F8C */
extern int viewChange;                                                          /* 0x9706C */
extern int cammapht;                                                            /* 0x973BC */
extern CAR_DATA *jcam;                                                          /* 0x973C0 */
extern int minimum_height;                                                      /* 0x973C4 */
extern int cameraTargetDist;                                                    /* 0x973C8 */
extern int carheight;                                                           /* 0x973CC */
extern unsigned char tracking_car;                                              /* 0x97658 */
extern int FBframe;                                                             /* 0x977D4 */
extern int FBid;                                                                /* 0x977D8 */
extern IMATRIX inv_camera_matrix;                                                /* 0xBBE84 */
extern IMATRIX camera_matrix;                                                    /* 0xBBEA4 */
extern IVECTOR flyby_positions[40];                                              /* 0xC71EC */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_F4 flyby_bar_bottom[2];                                             /* 0xC746C */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_F4 flyby_bar_top[2];                                                /* 0xC749C */
#endif
extern IVECTOR flyby_angles[41];                                                 /* 0xC74CC */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_GT4 flyby_fade_tpage[2];                                            /* 0xC775C */
#endif
extern IVECTOR flyby_angle;                                                      /* 0xC77C4 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_G4 flyby_fade[2];                                                   /* 0xC77E4 */
#endif

void ModifyCamera(void);                                                        /* 0x22168 */
int CameraCollisionCheck(void);                                                 /* 0x3C998 */
void PlaceCameraFollowCar(int id);                                              /* 0x3CFE8 */
void PlaceCameraAtLocation(int id, int zoom);                                   /* 0x3D4D0 */
int PointAtTarget(IVECTOR *position, IVECTOR *target, SVECTOR *angles);           /* 0x3D600 */
void PlaceCameraInCar(int id, int BumperCam);                                   /* 0x3D810 */
void PlaceCameraBumper(void);                                                   /* 0x3DC00 */
int OK_To_Zoom(void);                                                           /* 0x3DEE0 */
void CalcSplinePoint(IVECTOR *points, IVECTOR *out, int reverse, int frame);      /* 0x6D688 */
void RunFlyBy(void);                                                            /* 0x6DBC8 */
void InitialiseFlyBy(int mission);                                              /* 0x6DD3C */
void InitFlyByBars(void);                                                       /* 0x6DEC0 */
void DrawFlyByBars(void);                                                       /* 0x6E040 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* [A] psx-pc: the view depth up to which cars and pedestrians are drawn in full detail: the PC's
   15000 in place of the PSX 10000, farther with the zoom as switch_detail_distance */
#define DETAIL_DISTANCE		(switch_detail_distance + 5000)
/* ---- end of hand-written ---- */

#endif
