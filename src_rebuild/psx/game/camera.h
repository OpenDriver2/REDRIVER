/* camera.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_CAMERA_H
#define DR_GAME_CAMERA_H

extern int SplineMatrix[4][4];                                                  /* 0x8D0AC */
extern int flyby_fade_level;                                                    /* 0x96F88 */
extern unsigned char flyby_bar_height;                                          /* 0x96F8C */
extern int viewChange;                                                          /* 0x9706C */
extern int cammapht;                                                            /* 0x973BC */
extern CAR_DATA *jcam;                                                          /* 0x973C0 */
extern int minimum_height;                                                      /* 0x973C4 */
extern int cameraTargetDist;                                                    /* 0x973C8 */
extern int carheight;                                                           /* 0x973CC */
extern int FBframe;                                                             /* 0x977D4 */
extern int FBid;                                                                /* 0x977D8 */
extern VECTOR flyby_positions[40];                                              /* 0xC71EC */
extern POLY_F4 flyby_bar_bottom[2];                                             /* 0xC746C */
extern POLY_F4 flyby_bar_top[2];                                                /* 0xC749C */
extern VECTOR flyby_angles[41];                                                 /* 0xC74CC */
extern POLY_GT4 flyby_fade_tpage[2];                                            /* 0xC775C */
extern VECTOR flyby_angle;                                                      /* 0xC77C4 */
extern POLY_G4 flyby_fade[2];                                                   /* 0xC77E4 */

void ModifyCamera(void);                                                        /* 0x22168 */
int CameraCollisionCheck(void);                                                 /* 0x3C998 */
void PlaceCameraFollowCar(int id);                                              /* 0x3CFE8 */
void PlaceCameraAtLocation(int id, int zoom);                                   /* 0x3D4D0 */
int PointAtTarget(VECTOR *position, VECTOR *target, SVECTOR *angles);           /* 0x3D600 */
void PlaceCameraInCar(int id, int BumperCam);                                   /* 0x3D810 */
void PlaceCameraBumper(void);                                                   /* 0x3DC00 */
int OK_To_Zoom(void);                                                           /* 0x3DEE0 */
void CalcSplinePoint(VECTOR *points, VECTOR *out, int reverse, int frame);      /* 0x6D688 */
void RunFlyBy(void);                                                            /* 0x6DBC8 */
void InitialiseFlyBy(int mission);                                              /* 0x6DD3C */
void InitFlyByBars(void);                                                       /* 0x6DEC0 */
void DrawFlyByBars(void);                                                       /* 0x6E040 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
