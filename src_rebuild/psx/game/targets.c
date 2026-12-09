#include "driver.h"
/* IDA folder: GAME\TARGETS.C, addresses 0x56754-0x57AE4.
   Driver 1 PSX - 3D mission target markers and the mission stop zone. */

#include "../dr_types.h"

#define TARGET_FRUSTUM_RADIUS	800

#define ARROW_OT_SHIFT			3

#define MARKER_HALF_WIDTH		150		/* Draw3DTarget: the triangle marker above the target */
#define MARKER_HEIGHT			300
#define MARKER_OT_SHIFT			3

#define STOP_ZONE_POINTS		4
#define STOP_ZONE_FLASH_STEPS	16		/* the corners shrink over 16 frames */
#define STOP_ZONE_COLOUR		64
#define STOP_ZONE_OT_SHIFT		4
#define STOP_ZONE_OT_OFFSET		512
#define TPAGE_ABR_ADD			0x20	/* tpage semi-transparency mode 1 (night) */
#define TPAGE_ABR_SUB			0x40	/* tpage semi-transparency mode 2 (day) */

/* Data owned by this file: the IDB types and initial values, in address order. */
VECTOR stopZonePoints[STOP_ZONE_POINTS] =
{
	{ -500, 0, 500 }, { 500, 0, 500 }, { -500, 0, -500 }, { 500, 0, -500 }
};										/* 0x10C94 */

// [0x56754] [D]
// Draws the red triangles of a target arrow at position, then the stop zone unless skipStopZone.
// NOTE: D1 has no invert argument and no blue-arrow mode; all triangles are red.
void DrawTargetArrowModel(TARGET_ARROW_MODEL *model, VECTOR *position, int skipStopZone)
{
	VECTOR cameraPosition;
	SVECTOR *pVerts;
	unsigned char *tri;
	POLY_F3 *poly;
	DB *db;
	int depth;
	int otIndex;

	if (PositionVisible(position) == 0)
		return;
	if (FrustrumCheck((CELL_OBJECT *)position, TARGET_FRUSTUM_RADIUS) == -1)
		return;

	pVerts = model->pVerts;
	cameraPosition.vx = position->vx - camera_position.vx;
	cameraPosition.vy = position->vy - camera_position.vy;
	cameraPosition.vz = position->vz - camera_position.vz;
	Apply_Inv_CameraMatrix(&cameraPosition);

	gte_SetRotMatrix(&norot);
	gte_SetTransVector(&cameraPosition);

	tri = (unsigned char *)model->pTris;
	while (tri < (unsigned char *)model->pTris + 3 * (unsigned char)model->numTris)
	{
		poly = (POLY_F3 *)current->primptr;

		gte_ldv0(&pVerts[tri[0]]);
		gte_ldv1(&pVerts[tri[1]]);
		gte_ldv2(&pVerts[tri[2]]);
		tri += 3;
		gte_rtpt();

		setPolyF3(poly);
		setRGB0(poly, 255, 0, 0);
		gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
		gte_stsz(&depth);

		db = current;
		otIndex = depth >> ARROW_OT_SHIFT;
		addPrim(&db->ot[otIndex], poly);
		db->primptr += sizeof(POLY_F3);
	}

	if (skipStopZone == 0)
		DrawStopZone(position);
}

// [0x57510] [D]
// Draws a red-shaded triangle marker standing on the road at a visible target.
// NOTE: the original returns the PositionVisible or FrustrumCheck result, or the advanced
// primptr; its only caller ignores it.
char *Draw3DTarget(VECTOR *position)
{
	SVECTOR verts[3];
	VECTOR v;
	POLY_G3 *poly;
	short *sxy;
	DB *db;
	int p;
	int flag;
	int result;
	int i;

	result = PositionVisible(position);
	if (result == 0)
		return NULL;
	result = FrustrumCheck((CELL_OBJECT *)position, TARGET_FRUSTUM_RADIUS);
	if (result == -1)
		return (char *)result;

	verts[0].vx = 0;
	verts[0].vy = 0;
	verts[0].vz = 0;
	verts[1].vx = -MARKER_HALF_WIDTH;
	verts[1].vy = -MARKER_HEIGHT;
	verts[1].vz = 0;
	verts[2].vx = MARKER_HALF_WIDTH;
	verts[2].vy = -MARKER_HEIGHT;
	verts[2].vz = 0;

	v.vy = -MapHeight(position) - camera_position.vy;
	v.vx = position->vx - camera_position.vx;
	v.vz = position->vz - camera_position.vz;
	Apply_Inv_CameraMatrix(&v);

	poly = (POLY_G3 *)current->primptr;
	setPolyG3(poly);
	gte_SetRotMatrix(&norot);
	setRGB0(poly, 0, 0, 0);
	gte_SetTransVector(&v);
	setRGB1(poly, 255, 0, 0);
	setRGB2(poly, 255, 0, 0);

	sxy = &poly->x0;
	for (i = 0; i < 3; i++)
	{
		RotTransPers(&verts[i], (int *)sxy, &p, &flag);
		sxy = (sxy == &poly->x0) ? &poly->x1 : &poly->x2;
	}
	gte_stsz(&p);

	db = current;
	addPrim(&db->ot[p >> MARKER_OT_SHIFT], poly);
	db->primptr += sizeof(POLY_G3);
	return db->primptr;
}

// [0x57734] [D] [A]
// Draws the flashing stop zone square on the road around position.
// NOTE: [A] the host clamps the OT index (#ifndef PSX).
void DrawStopZone(VECTOR *position)
{
	VECTOR points[STOP_ZONE_POINTS];
	SVECTOR temp;
	VECTOR *point;
	POLY_FT4 *poly;
	short *sxy;
	DB *db;
	int p;
	int flag;
	int sz;
	int otIndex;
	int i;

	for (i = 0; i < STOP_ZONE_POINTS; i++)
		points[i] = stopZonePoints[i];

	gte_SetRotMatrix(&norot);
	gte_SetTransVector(&dummy);

	poly = (POLY_FT4 *)current->primptr;
	setPolyFT4(poly);

	sxy = &poly->x0;
	for (point = points; point < &points[STOP_ZONE_POINTS]; point++)
	{
		point->vx = point->vx * (-CameraCnt % STOP_ZONE_FLASH_STEPS) / STOP_ZONE_FLASH_STEPS;
		point->vz = point->vz * (-CameraCnt % STOP_ZONE_FLASH_STEPS) / STOP_ZONE_FLASH_STEPS;
		point->vx += position->vx;
		point->vz += position->vz;
		point->vy = -MapHeight(point);
		point->vx -= camera_position.vx;
		point->vy -= camera_position.vy;
		point->vz -= camera_position.vz;
		Apply_Inv_CameraMatrix(point);

		temp.vx = point->vx;
		temp.vy = point->vy;
		temp.vz = point->vz;
		RotTransPers(&temp, (int *)sxy, &p, &flag);

		if (sxy == &poly->x0)
			sxy = &poly->x1;
		else if (sxy == &poly->x1)
			sxy = &poly->x2;
		else
			sxy = &poly->x3;
	}
	gte_stsz(&sz);		/* the OT depth: SZ of the last corner */

	setRGB0(poly, STOP_ZONE_COLOUR, STOP_ZONE_COLOUR, STOP_ZONE_COLOUR);
	setSemiTrans(poly, 1);
	poly->u0 = light_texture.coords.u0;
	poly->v0 = light_texture.coords.v0;
	poly->u1 = light_texture.coords.u1;
	poly->v1 = light_texture.coords.v1;
	poly->u2 = light_texture.coords.u2;
	poly->v2 = light_texture.coords.v2;
	poly->u3 = light_texture.coords.u3;
	poly->v3 = light_texture.coords.v3;
	if (gNight != 0)
		poly->tpage = light_texture.tpageid | TPAGE_ABR_ADD;
	else
		poly->tpage = light_texture.tpageid | TPAGE_ABR_SUB;
	poly->clut = light_texture.clutid;

	db = current;
	otIndex = (sz >> STOP_ZONE_OT_SHIFT) + STOP_ZONE_OT_OFFSET;
#ifndef PSX
	/* [A] SZ above 59392 would link past the OT (OTSIZE); the original does not check */
	if (otIndex >= OTSIZE)
		otIndex = OTSIZE - 1;
#endif
	addPrim(&db->ot[otIndex], poly);
	db->primptr += sizeof(POLY_FT4);
}
