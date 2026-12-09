/* flat.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FLAT_FLAT_H
#define DR_FLAT_FLAT_H

extern FE_TEXT motel_textitems[2];                                              /* 0x1CEF30 */
extern int motel_unknown_flag;                                                  /* 0x1CEF50 */
extern int motel_saved_music_volume;                                            /* 0x1CEF54 */
extern MLADDER_ROOM_PSX *motel_room;                                            /* 0x1CEF58 */
extern int motel_restore_music;                                                 /* 0x1CEF5C */
extern int motel_last_vsync;                                                    /* 0x1CEF60 */
extern unsigned char motel_cam_pairs[10][2];                                    /* 0x1CEF70 */
extern int motel_camera_option;                                                 /* 0x1CEF84 */
extern int motel_camera_moving;                                                 /* 0x1CEF88 */
extern int motel_result;                                                        /* 0x1CF28C */
extern IMATRIX motel_base_matrix;                                                /* 0x1CF2D8 */
extern int motel_fade_active;                                                   /* 0x1CF2F8 */
extern int motel_fade_step;                                                     /* 0x1CF2FC */
extern int motel_fade_intensity;                                                /* 0x1CF300 */
extern TEXTURE_DETAILS motel_left_arrow_texture;                                /* 0x1D30F0 */
extern TEXTURE_DETAILS motel_right_arrow_texture;                               /* 0x1D3100 */
extern int motel_music_target;                                                  /* 0x1D3110 */
extern int motel_music_step;                                                    /* 0x1D3118 */

int DoFlat(MLADDER_ROOM_PSX *room);                                             /* 0x1C9048 */
void FadeInOptionName(void);                                                    /* 0x1C9298 */
int ControlMotel(void);                                                         /* 0x1C9344 */
int DoMotelSelect(void);                                                        /* 0x1C9404 */
void DoMotelMoveRight(void);                                                    /* 0x1C96C8 */
void DoMotelMoveLeft(void);                                                     /* 0x1C9724 */
int DoMotelCamera(int camera);                                                  /* 0x1C9A18 */
void FadeMotel(int fade_in, int frames);                                        /* 0x1CB4A0 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
