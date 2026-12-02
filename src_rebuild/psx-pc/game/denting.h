/* denting.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_DENTING_H
#define DR_GAME_DENTING_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct HUBCAP HUBCAP;

struct HUBCAP
{
  int Present[4];
  IVECTOR Offset[4];
  IMATRIX Orientation;
  IMATRIX LocalOrientation;
  IVECTOR Position;
  IVECTOR Direction;
  float Height;
  int Duration;
};
DR_SIZE(HUBCAP, 184);

typedef unsigned char DENT_ZONE_VERTS[6][50];

typedef unsigned char DENT_ZONE_POLYS[6][70];
/* ---- end of IDB types ---- */

extern unsigned char (*DentingPlayerZoneVerts[8])[6][50];                       /* 0x8A6BC */
extern unsigned char (*DentingCarZoneVerts[8])[6][50];                          /* 0x8A6DC */
extern unsigned char (*DentingPlayerZonePolys[8])[6][70];                       /* 0x8A6FC */
extern unsigned char (*DentingCarZonePolys[8])[6][70];                          /* 0x8A71C */
extern DENT_ZONE_POLYS *gCarDamageZonePolys;                                    /* 0x973D0 */
extern DENT_ZONE_POLYS *gPlayerCarDamageZonePolys;                              /* 0x973D4 */
extern DENT_ZONE_VERTS *gCarDamageZoneVerts;                                    /* 0x973E0 */
extern DENT_ZONE_VERTS *gPlayerCarDamageZoneVerts;                              /* 0x973E4 */
extern IMATRIX drawCarMat[25];                                                   /* 0xAF6A0 */
extern DENTUVS gTempPlayerCarUVDump[260];                                       /* 0xB08B8 */
extern SVECTOR gTempCarVertDump[25][128];                                       /* 0xB09BC */
extern IVECTOR ShadowPos;                                                        /* 0xB6E84 */
extern HUBCAP gHubcap;                                                          /* 0xB700C */

void InitialiseDenting(void);                                                   /* 0x3E540 */
void DentCar(int id);                                                           /* 0x3E6A0 */
void ResetPlayerDenting(void);                                                  /* 0x3EAE0 */
void CreateDentableCar(int id, int model);                                      /* 0x3EB0C */
HUBCAP *InitHubcap(void);                                                       /* 0x3ECD4 */
HUBCAP *ResetHubcaps(void);                                                     /* 0x3ED58 */
void LoseHubcap(int hubcap);                                                    /* 0x3ED78 */
void MoveHubcap(void);                                                          /* 0x3F01C */
/* ---- hand-written, kept by gen_headers.py ---- */
void nullsub_2(void);
/* ---- end of hand-written ---- */

#endif
