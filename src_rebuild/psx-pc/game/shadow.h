/* shadow.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_SHADOW_H
#define DR_GAME_SHADOW_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct TYRE_TRACK TYRE_TRACK;

struct TYRE_TRACK
{
  char type;
  char shade;
  char shade_type;
  char surface;
  VECTOR_NOPAD p1;
  VECTOR_NOPAD p2;
  VECTOR_NOPAD p3;
  VECTOR_NOPAD p4;
};
DR_SIZE(TYRE_TRACK, 52);
/* ---- end of IDB types ---- */

extern IVECTOR tyreGrassSmokePos;                                                /* 0x10420 */
extern UV shadowuv;                                                             /* 0x97174 */
extern POLY_F3 *spolys;                                                         /* 0x9717C */
extern int gShadowTexturePage;                                                  /* 0x97184 */
extern int gShadowTextureNum;                                                   /* 0x97188 */
extern short light_col;                                                         /* 0x97484 */
extern int Cont[4];                                                             /* 0xA1C08 */
extern SVECTOR cv[12];                                                          /* 0xA1C58 */
extern int num_tyre_tracks[4];                                                  /* 0xA1CCC */
extern IVECTOR tyre_save_positions[4];                                           /* 0xA20DC */
extern IVECTOR tyre_new_positions[4];                                            /* 0xA211C */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_FT4 shadowPolys[2][25];                                             /* 0xA216C */
#endif
extern int smoke_count[4];                                                      /* 0xA294C */
extern TYRE_TRACK track_buffer[4][64];                                          /* 0xA295C */
extern int tyre_track_offset[4];                                                /* 0xA5D7C */
extern TEXTURE_DETAILS gTyreTexture;                                            /* 0xBBE44 */

void InitTyreTracks(void);                                                      /* 0x29980 */
void GetTyreTrackPositions(int player_id);                                      /* 0x299B8 */
void SetTyreTrackOldPositions(int player_id);                                   /* 0x29B88 */
void AddTyreTrack(int wheel);                                                   /* 0x29C00 */
void DrawTyreTracks(void);                                                      /* 0x2A084 */
void InitShadow(void);                                                          /* 0x2A5CC */
unsigned int SubdivShadow(int z0, int z1, int z2, int z3, POLY_FT4 *sps);       /* 0x2A808 */
void PlaceShadowForCar(int id);                                                 /* 0x2ADEC */
int clipAgainstZ(void);                                                         /* 0x2B20C */
void clippedPoly(void);                                                         /* 0x2B560 */
void sQuad(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3);                 /* 0x2B9BC */
/* ---- hand-written, kept by gen_headers.py ---- */
void PcTyreTracks_Update(int set, int id);	/* [A] psx-pc: the PC tyre tracks of all 4 wheels */
/* ---- end of hand-written ---- */

#endif
