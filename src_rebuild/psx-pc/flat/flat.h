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
extern int motel_model_flags;                                                   /* 0x1CF304 */
extern unsigned char *motel_polyidx;                                            /* 0x1CF308 */
extern unsigned char *motel_edgeidx;                                            /* 0x1CF30C */
extern signed char *motel_subquadidx;                                           /* 0x1CF314 */
extern MOTEL_VERTEX *motel_verts;                                               /* 0x1CF318 */
extern DVECTOR *motel_sxy;                                                      /* 0x1CF31C */
extern DVECTOR *motel_sxy_alias;                                                /* 0x1CF320 */
extern unsigned int *motel_sz;                                                  /* 0x1CF324 */
extern MOTEL_POLYFUNC motel_polyfuncs[4];                                       /* 0x1CF328 */
extern unsigned char motel_polyidx_init[4];                                     /* 0x1CF338 */
extern unsigned char motel_edgeidx_init[12];                                    /* 0x1CF33C */
extern signed char motel_subquadidx_init[28];                                   /* 0x1CF348 */
extern TEXTURE_DETAILS motel_left_arrow_texture;                                /* 0x1D30F0 */
extern TEXTURE_DETAILS motel_right_arrow_texture;                               /* 0x1D3100 */
extern int motel_music_target;                                                  /* 0x1D3110 */
extern int motel_music_step;                                                    /* 0x1D3118 */
extern unsigned int motel_poly_tpage;                                           /* 0x1D3280 */
extern unsigned int motel_poly_clut;                                            /* 0x1D3284 */
extern int motel_num_verts;                                                     /* 0x1D3288 */
extern unsigned char *motel_model_vertices;                                     /* 0x1D328C */
extern int motel_subdivision_depth;                                             /* 0x1D3290 */
extern short motel_clip_counts[10];                                             /* 0x1D3298 */

int DoFlat(MLADDER_ROOM_PSX *room);                                             /* 0x1C9048 */
void FadeInOptionName(void);                                                    /* 0x1C9298 */
int ControlMotel(void);                                                         /* 0x1C9344 */
int DoMotelSelect(void);                                                        /* 0x1C9404 */
void DoMotelMoveRight(void);                                                    /* 0x1C96C8 */
void DoMotelMoveLeft(void);                                                     /* 0x1C9724 */
int DoMotelCamera(int camera);                                                  /* 0x1C9A18 */
void FadeMotel(int fade_in, int frames);                                        /* 0x1CB4A0 */
void DrawMotelPolyType0(void);                                                  /* 0x1CBA94 */
void DrawMotelPolyType1(void);                                                  /* 0x1CBA9C */
void AddMotelTri(unsigned char *indices);                                       /* 0x1CBAA4 */
void DrawMotelPolyFT3(unsigned char *poly);                                     /* 0x1CBD08 */
int TransformMotelTri(unsigned char *indices);                                  /* 0x1CBE30 */
BOOL MotelPolyOffscreen(int count);                                             /* 0x1CBEFC */
void AddMotelQuad(unsigned char *indices);                                      /* 0x1CC1D0 */
void DrawMotelPolyFT4(unsigned char *poly);                                     /* 0x1CC76C */
void DrawMotelModel(CELL_OBJECT **list, int count);                             /* 0x1CC894 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
