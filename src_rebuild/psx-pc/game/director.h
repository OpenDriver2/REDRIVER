/* director.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_DIRECTOR_H
#define DR_GAME_DIRECTOR_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct REPLAY_ICON REPLAY_ICON;

struct REPLAY_ICON
{
  short x;
  short y;
  TEXTURE_DETAILS *texture;
  int text;				/* [A] GTXT_*, the PSX has a pointer (TextPtr) here */
  short tx;
  short ty;
};
DR_SIZE(REPLAY_ICON, 16);
/* ---- end of IDB types ---- */

extern REPLAY_ICON replay_icons[23];                                            /* 0x8B528 */
extern unsigned char menu0[4];                                                  /* 0x8B698 */
extern unsigned char menu1[12];                                                 /* 0x8B69C */
extern unsigned char menu2[8];                                                  /* 0x8B6A8 */
extern unsigned char menu3[4];                                                  /* 0x8B6B0 */
extern unsigned char menu4[4];                                                  /* 0x8B6B4 */
extern unsigned char menu5[8];                                                  /* 0x8B6B8 */
extern unsigned char menu6[8];                                                  /* 0x8B6C0 */
extern int *savemapinfo;                                                        /* 0x967A0 */
extern int gCameraMaxDistance;                                                  /* 0x96A64 */
extern int SetFastForward;                                                      /* 0x96DA4 */
extern int EditMode;                                                            /* 0x96DA8 */
extern PLAYBACKCAMERA *NextChange;                                              /* 0x96DAC */
extern PLAYBACKCAMERA *ThisChange;                                              /* 0x96DB0 */
extern PLAYBACKCAMERA *LastChange;                                              /* 0x96DB4 */
extern int editing_existing_camera;                                             /* 0x96DC0 */
extern int FastForward;                                                         /* 0x96DC4 */
extern int time_taken;                                                          /* 0x9760C */
extern int PlayMode;                                                            /* 0x97618 */
extern int CursorX;                                                             /* 0x97624 */
extern int CursorY;                                                             /* 0x97628 */
extern int cammapht2;                                                           /* 0x97630 */
extern int frame_advance_count;                                                 /* 0x9764C */
extern int MenuOffset;                                                          /* 0x97650 */
extern int ReplayContinue;                                                      /* 0x97678 */
extern int mapstuff;                                                            /* 0x9767C */
extern char GreyIcons[24];                                                      /* 0xBEEBC */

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
int dist(IVECTOR *pos1, IVECTOR *pos2);                                           /* 0x5C458 */
int NoMoreCamerasErrorMessage(void);                                            /* 0x5C5B0 */
int FirstCamera(void);                                                          /* 0x5C660 */
/* ---- hand-written, kept by gen_headers.py ---- */

/* PLAYBACKCAMERA: a free camera has FrameCnt CAMERA_FREE; next/prev link the cameras in frame
   order by index. */
#define CAMERA_FREE				100000
#define CAMERA_NO_PREV			255		/* prev of the first camera */
#define CAMERA_LAST				254		/* next of the last camera (FindNextChange) */
#define CAMERA_UNLINKED			127		/* next set by DeleteAllCameras */

/* [A] psx-pc: "Auto Director" and "Fast Forward", on the 640 x 480 of the PC HUD (D2_SetHud): beside the
   first icon of the menu, as the PC has the text beside an icon; 100, 30 on the PSX */
#define DIRECTOR_STATUS_X		65
#define DIRECTOR_STATUS_Y		39

/* ---- end of hand-written ---- */

#endif
