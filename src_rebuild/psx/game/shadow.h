/* shadow.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_SHADOW_H
#define DR_GAME_SHADOW_H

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
/* ---- end of hand-written ---- */

#endif
