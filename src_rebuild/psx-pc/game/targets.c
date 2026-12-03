#include "driver.h"
/* IDA folder: GAME\TARGETS.C, addresses 0x56754-0x57968.
   Driver 1 PSX - 3D mission target markers and the mission stop zone.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* NOTE: file-local PsyQ layouts; see report.md for the shared-type proposal. */
/* GTE/LIBGPU helpers: declared until the shared PsyQ headers are available. */

/* Extern data - owned by other files. */

/* Extern functions. */

/* Data owned by this file: the IDB types and initial values, in address order. */
// [A]
// A PD_VERT at a projected point with a colour.
static void TargetVert(PD_VERT *v, DVECTOR *sxy, int r, int g, int b)
{
	v->x = sxy->vx;
	v->y = sxy->vy;
	v->u = 0;
	v->v = 0;
	v->r = (unsigned char)r;
	v->g = (unsigned char)g;
	v->b = (unsigned char)b;
	v->pad = 0;
}

IVECTOR stopZonePoints[4] = { { -500, 0, 500 }, { 500, 0, 500 }, { -500, 0, -500 }, { 500, 0, -500 } };	/* 0x10C94 */

// [0x56754] [D] [A]
// NOTE: D1 has no invert argument and no blue-arrow mode; all triangles are red.
// The third argument is skipStopZone (DrawStopZone runs when it is zero).
// NOTE: [A] psx-pc: ISetRotMatrix(&norot) / gte_ldtr / gte_rtpt are PD_SetRotMatrix / PD_SetTransVector /
// PD_RotTransPers3 (the float projection of the drawing, not the step's GTE), the POLY_F3 a PD_AddPoly
// at the same OT index.
// NOTE: [A] psx-pc: on the 3D path: the triangles are PD_AddPoly3 of the view space vertices. The
// matrix stays norot (the arrow keeps the view axes, as on the PSX: PD_SetRotMatrix), the
// translation is the float camera transform of the position (PD_SetObjectPos) in place of
// Apply_Inv_CameraMatrix; the PSX also turned the tip position (position[1]) into the camera and
// never read it, that is left out.
void DrawTargetArrowModel(TARGET_ARROW_MODEL *model, IVECTOR *position, int skipStopZone)
{
	char *tri;
	DVECTOR sxy[3];
	int sz[3];
	PD_VERT v[3];
	PD_VIEW p[3];

	if (PositionVisible(position) == 0 || FrustrumCheck(position, 800) == -1)
		return;

	PD_SetRotMatrix(&norot);
	PD_SetObjectPos(position->vx, position->vy, position->vz);

	for (tri = model->pTris; tri < model->pTris + 3 * model->numTris; tri += 3)
	{
		PD_RotTransPersV(&model->pVerts[(unsigned char)tri[0]], &sxy[0], &sz[0], &p[0]);
		PD_RotTransPersV(&model->pVerts[(unsigned char)tri[1]], &sxy[1], &sz[1], &p[1]);
		PD_RotTransPersV(&model->pVerts[(unsigned char)tri[2]], &sxy[2], &sz[2], &p[2]);

		TargetVert(&v[0], &sxy[0], 0xFF, 0, 0);
		TargetVert(&v[1], &sxy[1], 0xFF, 0, 0);
		TargetVert(&v[2], &sxy[2], 0xFF, 0, 0);

		/* the OT index: SZ3 (gte_stsz) >> 3 */
		PD_AddPoly3((unsigned int)sz[2] >> 3, 3, 0, 0, 0, v, p);
	}

	if (skipStopZone == 0)
		DrawStopZone(position);
#if 0 // the PSX code
	IVECTOR cameraPosition[2];
	IVECTOR *src;
	int i;
	char *tri;

	if (PositionVisible(position) == 0 || FrustrumCheck(position, 800) == -1)
		return;

	/* The two source positions are the arrow origin and its tip. */
	src = position;
	for (i = 0; i < 2; ++i)
	{
		cameraPosition[i].vx = src->vx - camera_position.vx;
		cameraPosition[i].vy = src->vy - camera_position.vy;
		cameraPosition[i].vz = src->vz - camera_position.vz;
		cameraPosition[i].pad = src->pad;
		Apply_Inv_CameraMatrix(&cameraPosition[i]);
		++src;
	}

	ISetRotMatrix(&norot);
	gte_ldtr(cameraPosition[0].vx, cameraPosition[0].vy, cameraPosition[0].vz);

	for (tri = model->pTris; tri < model->pTris + 3 * model->numTris; tri += 3)
	{
		POLY_F3 *poly = (POLY_F3 *)current->primptr;
		int depth;
		unsigned int otIndex;
		DB *db;

		gte_ldv0(&model->pVerts[(unsigned char)tri[0]]);
		gte_ldv1(&model->pVerts[(unsigned char)tri[1]]);
		gte_ldv2(&model->pVerts[(unsigned char)tri[2]]);
		gte_rtpt();

		setPolyF3(poly);
		poly->r0 = 0xFF;
		poly->g0 = 0;
		poly->b0 = 0;
		gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
		gte_stsz(&depth);

		db = current;
		otIndex = depth >> 3;
		addPrim(&db->ot[otIndex], poly);
		db->primptr += sizeof(POLY_F3);
	}

	if (skipStopZone == 0)
		DrawStopZone(position);
#endif
}

// [0x57510] [D] [A]
// NOTE: overlay (guess): a red/green triangle marker above a visible target.
// NOTE: [A] psx-pc: ISetRotMatrix(&norot) / gte_ldtr / RotTransPers are PD_SetRotMatrix / PD_SetTransVector /
// PD_RotTransPers, the POLY_G3 a PD_AddPoly. The result is PositionVisible's (the PSX returns the
// primitive pointer, which no caller uses).
// NOTE: guess: the decompiled OT index is p >> 3, p being the depth-cue value RotTransPers gives;
// the PC projection has no depth cue, so the screen z of the last vertex >> 3 is used, as in
// DrawTargetArrowModel.
// NOTE: [A] psx-pc: on the 3D path: a PD_AddPoly3 of the view space vertices; the matrix stays
// norot (PD_SetRotMatrix), the translation is the float camera transform of the position
// (PD_SetObjectPos) in place of Apply_Inv_CameraMatrix.
char *Draw3DTarget(IVECTOR *position)
{
	char *result = (char *)PositionVisible(position);
	SVECTOR v15[3];
	DVECTOR sxy[3];
	int sz;
	PD_VERT pv[3];
	PD_VIEW p[3];
	int i;

	if (result == 0 || FrustrumCheck(position, 800) == -1)
		return result;

	v15[0].vx = 0; v15[0].vy = 0; v15[0].vz = 0; v15[0].pad = 0;
	v15[1].vx = -150; v15[1].vy = -300; v15[1].vz = 0; v15[1].pad = 0;
	v15[2].vx = 150; v15[2].vy = -300; v15[2].vz = 0; v15[2].pad = 0;

	PD_SetRotMatrix(&norot);
	PD_SetObjectPos(position->vx, -MapHeight(position), position->vz);

	for (i = 0; i < 3; ++i)
		PD_RotTransPersV(&v15[i], &sxy[i], &sz, &p[i]);

	TargetVert(&pv[0], &sxy[0], 0, 0, 0);
	TargetVert(&pv[1], &sxy[1], 255, 0, 0);
	TargetVert(&pv[2], &sxy[2], 255, 0, 0);

	PD_AddPoly3((unsigned int)sz >> 3, 3, PD_GOURAUD, 0, 0, pv, p);
	return result;
#if 0 // the PSX code
	char *result = (char *)PositionVisible(position);
	SVECTOR v15[3];
	POLY_G3 *poly;
	int p;
	int flag;
	IVECTOR v;
	int depth;
	unsigned int otIndex;
	DB *db;
	int i;

	if (result == 0 || FrustrumCheck(position, 800) == -1)
		return result;

	v15[0].vx = 0; v15[0].vy = 0; v15[0].vz = 0; v15[0].pad = 0;
	v15[1].vx = -150; v15[1].vy = -300; v15[1].vz = 0; v15[1].pad = 0;
	v15[2].vx = 150; v15[2].vy = -300; v15[2].vz = 0; v15[2].pad = 0;

	v.vx = position->vx - camera_position.vx;
	v.vy = -MapHeight(position) - camera_position.vy;
	v.vz = position->vz - camera_position.vz;
	v.pad = 0;
	Apply_Inv_CameraMatrix(&v);

	poly = (POLY_G3 *)current->primptr;
	setPolyG3(poly);
	poly->r0 = 0; poly->g0 = 0; poly->b0 = 0;
	/* NOTE: the packed *&primptr->r1 = 255 / primptr->b1 = 0 writes are
	   expanded to the individual colour bytes. */
	poly->r1 = 255; poly->g1 = 0; poly->b1 = 0;
	poly->r2 = 255; poly->g2 = 0; poly->b2 = 0;

	ISetRotMatrix(&norot);
	gte_ldtr(v.vx, v.vy, v.vz);

	for (i = 0; i < 3; ++i)
	{
		DVECTOR sxy;
		RotTransPers(&v15[i], &sxy, &p, &flag);
		/* NOTE: Hex-Rays picks x2/x1/x0 by comparing the destination pointer;
		   the net effect is one screen XY per source vertex. */
		if (i == 0) { poly->x0 = sxy.vx; poly->y0 = sxy.vy; }
		else if (i == 1) { poly->x1 = sxy.vx; poly->y1 = sxy.vy; }
		else { poly->x2 = sxy.vx; poly->y2 = sxy.vy; }
	}
	gte_stsz(&depth);

	db = current;
	otIndex = p >> 3;
	addPrim(&db->ot[otIndex], poly);
	db->primptr += sizeof(POLY_G3);
	return db->primptr;
#endif
}

// [0x57734] [D] [A]
// NOTE: [A] the host clamps the OT index (#ifndef PSX).
// NOTE: rotates four corners with CameraCnt, projects them with RotTransPers and
// emits one semi-transparent light_texture quad at OT depth (z >> 4) + 512.
// NOTE: [A] psx-pc: ISetRotMatrix(&norot) / gte_ldtr / RotTransPers are PD_SetRotMatrix / PD_SetTransVector /
// PD_RotTransPers, the POLY_FT4 a PD_AddPoly.
// NOTE: [A] psx-pc: on the 3D path: a PD_AddPoly3 of the view space corners, PD_DECAL (it lies on
// the road). Each corner is its world position by the float camera (PD_SetObjectRot(NULL) +
// PD_SetObjectPos of the corner, a zero vertex) in place of Apply_Inv_CameraMatrix and norot; the
// integer results still give the OT index.
void DrawStopZone(IVECTOR *position)
{
	static const SVECTOR zero = { 0, 0, 0, 0 };
	IVECTOR points[4];
	int z;
	DVECTOR sxy[4];
	PD_VERT v[4];
	PD_VIEW p[4];
	unsigned int otIndex;
	int i;

	for (i = 0; i < 4; ++i)
	{
		points[i] = stopZonePoints[i];
	}

	PD_SetObjectRot(NULL);

	for (i = 0; i < 4; ++i)
	{
		int scaleX = -CameraCnt;
		int frame = CameraCnt;
		int scaleZ = -frame;

		if (CameraCnt > 0)
			scaleX = 15 - CameraCnt;
		points[i].vx = points[i].vx * (-CameraCnt - 16 * (scaleX >> 4)) / 16;
		if (frame > 0)
			scaleZ = 15 - frame;
		points[i].vz = points[i].vz * (-frame - 16 * (scaleZ >> 4)) / 16;
		points[i].vx += position->vx;
		points[i].vz += position->vz;
		points[i].vy = -MapHeight(&points[i]);
		PD_SetObjectPos(points[i].vx, points[i].vy, points[i].vz);
		PD_RotTransPersV(&zero, &sxy[i], &z, &p[i]);	/* z: the OT depth, SZ of the last corner (gte_stsz) */
	}

	for (i = 0; i < 4; ++i)
		TargetVert(&v[i], &sxy[i], 64, 64, 64);

	v[0].u = light_texture.coords.u0; v[0].v = light_texture.coords.v0;
	v[1].u = light_texture.coords.u1; v[1].v = light_texture.coords.v1;
	v[2].u = light_texture.coords.u2; v[2].v = light_texture.coords.v2;
	v[3].u = light_texture.coords.u3; v[3].v = light_texture.coords.v3;

	otIndex = (unsigned int)z >> 4;

	/* [A] SZ above 59392 would link past the OT (OTSIZE); the original does not check */
	if (otIndex + 512 >= OTSIZE)
		otIndex = OTSIZE - 1 - 512;

	PD_AddPoly3(otIndex + 512, 4, PD_TEXTURED | PD_SEMITRANS | PD_DECAL, light_texture.tpageid | (gNight ? 0x20 : 0x40), light_texture.clutid, v, p);
#if 0 // the PSX code
	IVECTOR points[4];
	SVECTOR temp;
	int depth;
	int clipFlags;
	int z;
	POLY_FT4 *poly;
	DB *db;
	int i;

	for (i = 0; i < 4; ++i)
	{
		points[i] = stopZonePoints[i];
	}

	ISetRotMatrix(&norot);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	poly = (POLY_FT4 *)current->primptr;
	setPolyFT4(poly);

	for (i = 0; i < 4; ++i)
	{
		int scaleX = -CameraCnt;
		int frame = CameraCnt;
		int scaleZ = -frame;
		DVECTOR *screen = (i == 0) ? &poly->x0 : (i == 1) ? &poly->x1 : (i == 2) ? &poly->x2 : &poly->x3;

		if (CameraCnt > 0)
			scaleX = 15 - CameraCnt;
		points[i].vx = points[i].vx * (-CameraCnt - 16 * (scaleX >> 4)) / 16;
		if (frame > 0)
			scaleZ = 15 - frame;
		points[i].vz = points[i].vz * (-frame - 16 * (scaleZ >> 4)) / 16;
		points[i].vx += position->vx;
		points[i].vz += position->vz;
		points[i].vy = -MapHeight(&points[i]);
		points[i].vx -= camera_position.vx;
		points[i].vy -= camera_position.vy;
		points[i].vz -= camera_position.vz;
		Apply_Inv_CameraMatrix(&points[i]);
		temp.vx = points[i].vx;
		temp.vy = points[i].vy;
		temp.vz = points[i].vz;
		temp.pad = 0;
		RotTransPers(&temp, screen, &depth, &clipFlags);
	}
	gte_stsz(&z);		/* the OT depth: SZ of the last corner */

	poly->r0 = 64; poly->g0 = 64; poly->b0 = 64;
	poly->code |= 2;
	poly->u0 = light_texture.coords.u0; poly->v0 = light_texture.coords.v0;
	poly->u1 = light_texture.coords.u1; poly->v1 = light_texture.coords.v1;
	poly->u2 = light_texture.coords.u2; poly->v2 = light_texture.coords.v2;
	poly->u3 = light_texture.coords.u3; poly->v3 = light_texture.coords.v3;
	poly->tpage = light_texture.tpageid | (gNight ? 0x20 : 0x40);
	poly->clut = light_texture.clutid;

	db = current;
	{
		unsigned int otIndex = z >> 4;

#ifndef PSX
		/* [A] SZ above 59392 would link past the OT (OTSIZE); the original does not check */
		if (otIndex + 512 >= OTSIZE)
			otIndex = OTSIZE - 1 - 512;
#endif
		addPrim(&db->ot[otIndex + 512], poly);
	}
	db->primptr += sizeof(POLY_FT4);
#endif
}
