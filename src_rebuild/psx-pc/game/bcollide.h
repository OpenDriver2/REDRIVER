/* bcollide.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_BCOLLIDE_H
#define DR_GAME_BCOLLIDE_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct CRET2D CRET2D;

struct CRET2D
{
  IVECTOR hit;
  IVECTOR surfNormal;
  int penetration;
  int neverfree;
};
DR_SIZE(CRET2D, 40);
/* ---- end of IDB types ---- */

extern int player_damage_factor;                                                /* 0x977B0 */
extern CDATA2D cd[2];                                                           /* 0xB70C4 */
extern CRET2D collisionResult;                                                  /* 0xB7184 */
extern char gPlayerCarDamaged;                                                  /* 0xC6F00 */

int bcollided2d(CDATA2D *body);                                                 /* 0x3F2E0 */
int bFindCollisionPoint(CDATA2D *body, CRET2D *collisionResult);                /* 0x3F658 */
int bFindCollisionTime(CDATA2D *cd, CRET2D *collisionResult);                   /* 0x3F88C */
void ApplyDamage(CAR_DATA *cp, char region, int value, char fakeDamage);        /* 0x3FAE8 */
int DamageCar3D(CAR_DATA *cp, LONGVECTOR *delta, int strikeVel, CAR_DATA *pOtherCar);/* 0x3FC98 */
BOOL CarBuildingCollision(CAR_DATA *car, BUILDING_BOX *building, CELL_OBJECT *cop);/* 0x3FF0C */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
