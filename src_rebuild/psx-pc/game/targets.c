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

IVECTOR stopZonePoints[4] = { { -500, 0, 500 }, { 500, 0, 500 }, { -500, 0, -500 }, { 500, 0, -500 } };	/* 0x10C94 */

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
	IVECTOR points[4];
	SVECTOR verts[4];
	DRAW_POLY dp;
	int i;

	for (i = 0; i < 4; ++i)
	{
		points[i] = stopZonePoints[i];
	}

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
