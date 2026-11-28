/* director.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_DIRECTOR_H
#define DR_GAME_DIRECTOR_H

void setCamera(PLAYBACKCAMERA *Change);                                         /* 0x58A84 */
int FindNextChange(int frameCount);                                             /* 0x58D70 */
int CheckCameraChange(int CameraCnt);                                           /* 0x58DE0 */
unsigned int CameraBar(int cameraCnt);                                          /* 0x58FCC */
PLAYBACKCAMERA *FindFreeCamera(void);                                           /* 0x59658 */
int DeleteAllCameras(void);                                                     /* 0x59698 */
void ShowIcons(unsigned char *menu, int selected, int x_offset);                /* 0x5972C */
void ShowReplayOptions(void);                                                   /* 0x59B84 */
void ShowReplayMenu(void);                                                      /* 0x59BBC */
void ControlReplay(void);                                                       /* 0x59D94 */
SXYPAIR *DoAutoDirect(void);                                                    /* 0x5B784 */
int SelectCameraCar(int current);                                               /* 0x5BC04 */
int InvalidCamera(int carNum);                                                  /* 0x5BCE0 */
int valid_region(int x, int z);                                                 /* 0x5BDF8 */
int dist(VECTOR *pos1, VECTOR *pos2);                                           /* 0x5C458 */
int NoMoreCamerasErrorMessage(void);                                            /* 0x5C5B0 */
int FirstCamera(void);                                                          /* 0x5C660 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
