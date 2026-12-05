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

// [A]
// NOTE: [A] psx-pc: the radius of the triangles of an arrow model about its origin, for the
// frustum check of the PC drawing (|x| + |y| + |z|, not less than the length)
static int TargetArrowRadius(TARGET_ARROW_MODEL *model)
{
	SVECTOR *v;
	char *tri;
	int radius;
	int r;
	int i;

	radius = 0;

	for (tri = model->pTris; tri < model->pTris + 3 * model->numTris; tri++)
	{
		v = &model->pVerts[(unsigned char)*tri];
		r = 0;

		for (i = 0; i < 3; i++)
			r += (&v->vx)[i] < 0 ? -(&v->vx)[i] : (&v->vx)[i];

		if (r > radius)
			radius = r;
	}

	return radius;
}

IVECTOR stopZonePoints[STOP_ZONE_POINTS] =
{
	{ -500, 0, 500 }, { 500, 0, 500 }, { -500, 0, -500 }, { 500, 0, -500 }
};										/* 0x10C94 */

// [0x56754] [D] [A]
// NOTE: D1 has no invert argument and no blue-arrow mode; all triangles are red.
// The third argument is skipStopZone (DrawStopZone runs when it is zero).
// NOTE: [A] psx-pc: on the PC drawing: ISetRotMatrix(&norot) / gte_ldtr is BeginGlideModel with
// norot (the arrow keeps the view axes) at the world position (in place of
// Apply_Inv_CameraMatrix), the frustum check by TargetArrowRadius; each POLY_F3 a flat red
// DrawGlidePoly, both windings (the PSX did not test the facing); the OT order is the depth
// buffer's. The PSX also turned the tip position (position[1]) into the camera and never read it,
// that is left out.
void DrawTargetArrowModel(TARGET_ARROW_MODEL *model, IVECTOR *position, int skipStopZone)
{
	char *tri;
	DRAW_POLY dp;

	if (PositionVisible(position) == 0 || FrustrumCheck(position, 800) == -1)
		return;

	if (BeginGlideModel(&norot, 1, position->vx, position->vy, position->vz, TargetArrowRadius(model), model->pVerts))
	{
		memset(&dp, 0, sizeof(dp));
		dp.n = 3;
		dp.rgb[0] = 0x0000FF;

		for (tri = model->pTris; tri < model->pTris + 3 * model->numTris; tri += 3)
		{
			dp.vi[0] = (unsigned char)tri[0];
			dp.vi[1] = (unsigned char)tri[1];
			dp.vi[2] = (unsigned char)tri[2];
			DrawGlidePoly(&dp, 0, GLIDEPOLY_TWOSIDED);
		}

		EndGlideModel();
	}

	if (skipStopZone == 0)
		DrawStopZone(position);
#if 0 // the PSX code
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
#endif
}

// [0x57510] [D] [A]
// NOTE: overlay (guess): a red/green triangle marker above a visible target.
// NOTE: [A] psx-pc: on the PC drawing: ISetRotMatrix(&norot) / gte_ldtr is BeginGlideModel with
// norot at the world position (x, -MapHeight, z; MapHeight called once as on the PSX), the POLY_G3
// a gouraud DrawGlidePoly (black tip, red top), both windings; the OT order is the depth buffer's.
// The result is PositionVisible's (the PSX returns the primitive pointer, which no caller uses).
char *Draw3DTarget(IVECTOR *position)
{
	char *result = (char *)PositionVisible(position);
	SVECTOR v15[3];
	DRAW_POLY dp;
	int y;

	if (result == 0 || FrustrumCheck(position, 800) == -1)
		return result;

	v15[0].vx = 0; v15[0].vy = 0; v15[0].vz = 0; v15[0].pad = 0;
	v15[1].vx = -150; v15[1].vy = -300; v15[1].vz = 0; v15[1].pad = 0;
	v15[2].vx = 150; v15[2].vy = -300; v15[2].vz = 0; v15[2].pad = 0;

	y = -MapHeight(position);

	if (BeginGlideModel(&norot, 1, position->vx, y, position->vz, 400, v15))
	{
		memset(&dp, 0, sizeof(dp));
		dp.n = 3;
		dp.gouraud = 1;
		dp.vi[0] = 0;
		dp.vi[1] = 1;
		dp.vi[2] = 2;
		dp.rgb[0] = 0x000000;
		dp.rgb[1] = 0x0000FF;
		dp.rgb[2] = 0x0000FF;

		DrawGlidePoly(&dp, 0, GLIDEPOLY_TWOSIDED);
		EndGlideModel();
	}

	return result;
#if 0 // the PSX code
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
#endif
}

// [0x57734] [D] [A]
// Draws the flashing stop zone square on the road around position.
// NOTE: [A] the host clamps the OT index (#ifndef PSX).
// NOTE: rotates four corners with CameraCnt, projects them with RotTransPers and
// emits one semi-transparent light_texture quad at OT depth (z >> 4) + 512.
// NOTE: [A] psx-pc: on the PC drawing: the corners (scaled by CameraCnt, MapHeight of each, in
// the PSX order) relative to the first are the vertices of BeginGlideModel at the first corner
// (the camera rotation alone, in place of Apply_Inv_CameraMatrix and norot); the POLY_FT4 a
// textured DrawGlidePoly (perimeter 0 1 3 2) of light_texture's page and texture, colour 64,
// the semi-transparency of the tpage's ABR (additive at night, else subtractive), lying on the road
// (GLIDEPOLY_DECAL), both windings; the OT order is the depth buffer's.
// NOTE: guess: light_texture.tpageid / clutid are texture_pages / texture_cluts of its
// texture_page / texture_number (as GetTextureDetails sets them), so the Glide texture is that one.
void DrawStopZone(IVECTOR *position)
{
	IVECTOR points[STOP_ZONE_POINTS];
	SVECTOR verts[STOP_ZONE_POINTS];
	DRAW_POLY dp;
	int i;

	for (i = 0; i < STOP_ZONE_POINTS; i++)
		points[i] = stopZonePoints[i];

	for (i = 0; i < STOP_ZONE_POINTS; i++)
	{
		points[i].vx = points[i].vx * (-CameraCnt % STOP_ZONE_FLASH_STEPS) / STOP_ZONE_FLASH_STEPS;
		points[i].vz = points[i].vz * (-CameraCnt % STOP_ZONE_FLASH_STEPS) / STOP_ZONE_FLASH_STEPS;
		points[i].vx += position->vx;
		points[i].vz += position->vz;
		points[i].vy = -MapHeight(&points[i]);
	}

	for (i = 0; i < 4; ++i)
	{
		verts[i].vx = (short)(points[i].vx - points[0].vx);
		verts[i].vy = (short)(points[i].vy - points[0].vy);
		verts[i].vz = (short)(points[i].vz - points[0].vz);
		verts[i].pad = 0;
	}

	if (!BeginGlideModel(NULL, 0, points[0].vx, points[0].vy, points[0].vz, 1500, verts))
		return;

	memset(&dp, 0, sizeof(dp));
	dp.n = 4;
	dp.textured = 1;
	dp.tset = (unsigned char)light_texture.texture_page;
	dp.tex = (unsigned char)light_texture.texture_number;
	dp.rgb[0] = 0x404040;
	dp.vi[0] = 0;
	dp.vi[1] = 1;
	dp.vi[2] = 3;
	dp.vi[3] = 2;
	dp.uv[0] = light_texture.coords.u0 | (light_texture.coords.v0 << 8);
	dp.uv[1] = light_texture.coords.u1 | (light_texture.coords.v1 << 8);
	dp.uv[2] = light_texture.coords.u3 | (light_texture.coords.v3 << 8);
	dp.uv[3] = light_texture.coords.u2 | (light_texture.coords.v2 << 8);

	DrawGlidePoly(&dp, GlideAbrTrans(gNight ? 0x20 : 0x40), GLIDEPOLY_TWOSIDED | GLIDEPOLY_DECAL);
	EndGlideModel();
#if 0 // the PSX code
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
#endif
}
