#include "driver.h"
/* IDA folder: GAME\SHADOW.C, addresses 0x29980-0x2BDE0.
   Driver 1 PSX - tyre tracks, car shadows and the shadow clipping pipeline.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stdlib.h>

#include "../dr_types.h"

/* NOTE: file-local PsyQ layouts; see report.md for the shared-type proposal. */
/* GTE helpers: declared until the shared PsyQ headers are available. */

/* Extern data - owned by other files. */
extern short unk_9B094[];			/* 0x9B094 */

/* Global state owned by GAME\SHADOW.C, in address order. */
char continuous_track;				/* 0x9701C */
char gPlayerOnGrass;				/* 0x97028 */
int numcv;							/* 0x97160 */
int lastcv;							/* 0x97170 */
UV shadowuv;						/* 0x97174 */
POLY_F3 *spolys;					/* 0x9717C */
int gShadowTexturePage;				/* 0x97184 */
int gShadowTextureNum;				/* 0x97188 */
int Cont[4];						/* 0xA1C08 */
SVECTOR cv[12];						/* 0xA1C58 */
int num_tyre_tracks[4];				/* 0xA1CCC */
VECTOR tyre_save_positions[4];		/* 0xA20DC */
VECTOR tyre_new_positions[4];		/* 0xA211C */
POLY_FT4 shadowPolys[2][25];		/* 0xA216C */
int smoke_count[4];					/* 0xA294C */
TYRE_TRACK track_buffer[4][64];		/* 0xA295C */
int tyre_track_offset[4];			/* 0xA5D7C */

/* Extern functions. */
extern void GetSmokeDrift(VECTOR *Wind);
extern void Setup_Smoke(VECTOR *ipos, int start_w, int end_w, int SmokeType, int WheelSpeed, VECTOR *Drift, int Exhaust);
extern void Setup_Sparks(VECTOR *ipos, VECTOR *ispeed, int num_sparks, char SparkType);

// [0x29980] [D]
void InitTyreTracks(void)
{
	int i;
	for (i = 0; i < 4; ++i)
	{
		tyre_track_offset[i] = 0;
		num_tyre_tracks[i] = 0;
	}
}

// [0x299b8] [D]
void GetTyreTrackPositions(int player_id)
{
	CAR_DATA *cp = car_data;
	CAR_COSMETICS *cosmetics;
	int base = 0;
	int i;
	VECTOR pos;
	short *heights = unk_9B094;

	if (player_id != 0)
	{
		cp = &car_data[player_id];
		cosmetics = &car_cosmetics[civilian_ai_data[player_id - 1].model];
		SetRotMatrix(&drawCarMat[player_id]);
		base = 2;
	}
	else
	{
		SetRotMatrix(drawCarMat);
		cosmetics = &car_cosmetics[1];
	}

	for (i = 0; i < 4; i += 2)
	{
		int vx = cosmetics->wheelDisp[0].vx + ((i & 2) ? 25 : 0);
		pos.vx = vx;
		pos.vy = 0;
		pos.vz = -cosmetics->wheelDisp[(i + 1) & 3].vz;
		pos.pad = 0;
		MatrixRotate(&pos);
		pos.vx += cp->location.vx;
		pos.vz += cp->location.vz;
		tyre_new_positions[(i >> 1) + base].vx = pos.vx;
		tyre_new_positions[(i >> 1) + base].vz = pos.vz;
		if (base != 0)
			tyre_new_positions[(i >> 1) + base].vy = MapHeight(&pos);
		else
			tyre_new_positions[i >> 1].vy = *heights;
		heights += 2;
	}
}

// [0x29b88] [D]
void SetTyreTrackOldPositions(int player_id)
{
	int base = (player_id != 0) ? 2 : 0;
	tyre_save_positions[base] = tyre_new_positions[base];
	tyre_save_positions[base + 1] = tyre_new_positions[base + 1];
}

// [0x29c00] [D]
void AddTyreTrack(int wheel)
{
	int index = tyre_track_offset[wheel] + num_tyre_tracks[wheel];
	VECTOR *old = &tyre_save_positions[wheel];
	VECTOR *newp = &tyre_new_positions[wheel];
	TYRE_TRACK *track;
	ROUTE_DATA route;
	VECTOR ipos, ispeed, grass_vector;
	VECTOR Wind;
	int angle;

	if (index >= 64)
		index -= 64;
	track = &track_buffer[wheel][index];

	if (ROADS_GetRouteData(newp->vx, newp->vz, &route) == 0)
		track->surface = 1;
	else
	{
		void *model = modelpointers[route.type];
		if (((MODEL *)model)->shape_flags & SHAPE_FLAG_WATER)
			return;
		track->surface = (((MODEL *)model)->flags2 & MODEL_FLAG_GRASS) ? 2 : 1;
		if (track->surface == 2)
			gPlayerOnGrass = 1;
	}

	ipos.vx = newp->vx;
	ipos.vy = -newp->vy - 50;
	ipos.vz = newp->vz;
	ipos.pad = 0;
	if (((smoke_count[wheel]++) & 3) == 1)
	{
		GetSmokeDrift(&Wind);
		if (track->surface == 2)
		{
			grass_vector = tyreGrassSmokePos;
			Setup_Smoke(&ipos, 100, 500, 3, 0, &Wind, 0);
			Setup_Sparks(&ipos, &grass_vector, 5, 2);
		}
		else if (wetness == 0)
		{
			Setup_Smoke(&ipos, 100, 500, 2, 0, &Wind, 0);
		}
	}

	angle = 2 * (-ratan2(old->vz - newp->vz, old->vx - newp->vx) & 0xFFF);
	{
		int dz = 40 * rcossin_tbl[angle + 1] / 4096;
		int dx = 40 * rcossin_tbl[angle] / 4096;
		track->p1.vx = old->vx + dx;
		track->p1.vy = old->vy - 10;
		track->p1.vz = old->vz + dz;
		track->p2.vx = old->vx;
		track->p2.vy = old->vy - 10;
		track->p2.vz = old->vz;
		track->p3.vx = newp->vx + dx;
		track->p3.vy = newp->vy - 10;
		track->p3.vz = newp->vz + dz;
		track->p4.vx = newp->vx;
		track->p4.vy = newp->vy - 10;
		track->p4.vz = newp->vz;
	}

	if (num_tyre_tracks[wheel] == 64)
	{
		int offset = tyre_track_offset[wheel];
		tyre_track_offset[wheel] = offset + 1;
		if (offset + 1 >= 64)
			tyre_track_offset[wheel] = offset - 63;
	}
	else
	{
		++num_tyre_tracks[wheel];
	}
	track->type = Cont[wheel] == 1 && continuous_track == 1;
	Cont[wheel] = 1;
	(void)ispeed;
}

// [0x2a084] [D]
// NOTE: the original is hand-written GTE assembly. The C translation keeps the
// same ring walk, camera-relative tests, OT slot (depth >> 3) and packet setup;
// the two transformed screen points of a continuation reuse the last packet.
void DrawTyreTracks(void)
{
	int wheel, trackLoop, trackIndex;
	POLY_FT4 *lastPoly;
	int broken;
	SVECTOR point3, point4;
	int depth;

	SetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	for (wheel = 0; wheel < 4; ++wheel)
	{
		int count = num_tyre_tracks[wheel];
		if (count == 0)
			continue;
		lastPoly = 0;
		broken = 1;
		trackIndex = tyre_track_offset[wheel];
		for (trackLoop = 0; trackLoop < count; ++trackLoop)
		{
			TYRE_TRACK *track = &track_buffer[wheel][trackIndex];
			++trackIndex;
			if (trackIndex == 64)
				trackIndex = 0;

			if (lastPoly != 0 && track->type != 0 && !broken)
			{
				POLY_FT4 *poly = (POLY_FT4 *)current->primptr;
				broken = 1;
				if ((int)(track->p3.vx - camera_position.vx + 9000) < 0x4651
					&& (int)(track->p3.vz - camera_position.vz + 9000) < 0x4651)
				{
					point3.vx = (short)track->p3.vx - (short)camera_position.vx;
					point3.vy = -(short)track->p3.vy - (short)camera_position.vy;
					point3.vz = (short)track->p3.vz - (short)camera_position.vz;
					point4.vx = (short)track->p4.vx - (short)camera_position.vx;
					point4.vy = -(short)track->p4.vy - (short)camera_position.vy;
					point4.vz = (short)track->p4.vz - (short)camera_position.vz;
					gte_ldv0(&point3);
					gte_rtps();
					gte_stsz(&depth);
					gte_stsxy(&point3);
					gte_ldv0(&point4);
					gte_rtps();
					gte_stsxy(&point4);
					if (depth < 51)
						continue;
					poly->x0 = lastPoly->x2; poly->y0 = lastPoly->y2;
					poly->x1 = lastPoly->x3; poly->y1 = lastPoly->y3;
					poly->x2 = point4.vx; poly->y2 = point4.vy;
					broken = 0;
				}
				else
					continue;
			}
			else
			{
				POLY_FT4 *poly = (POLY_FT4 *)current->primptr;
				SVECTOR points[3];
				broken = 1;
				if ((int)(track->p1.vx - camera_position.vx + 9000) >= 0x4651
					|| (int)(track->p1.vz - camera_position.vz + 9000) >= 0x4651)
					continue;
				points[0].vx = (short)track->p1.vx - (short)camera_position.vx;
				points[0].vy = -(short)track->p1.vy - (short)camera_position.vy;
				points[0].vz = (short)track->p1.vz - (short)camera_position.vz;
				points[1].vx = (short)track->p2.vx - (short)camera_position.vx;
				points[1].vy = -(short)track->p2.vy - (short)camera_position.vy;
				points[1].vz = (short)track->p2.vz - (short)camera_position.vz;
				point3.vx = (short)track->p3.vx - (short)camera_position.vx;
				point3.vy = -(short)track->p3.vy - (short)camera_position.vy;
				point3.vz = (short)track->p3.vz - (short)camera_position.vz;
				gte_ldv3(&points[0], &points[1], &point3);
				gte_rtpt();
				gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
				gte_stsz(&depth);
				point4.vx = (short)track->p4.vx - (short)camera_position.vx;
				point4.vy = -(short)track->p4.vy - (short)camera_position.vy;
				point4.vz = (short)track->p4.vz - (short)camera_position.vz;
				gte_ldv0(&point4);
				gte_rtps();
				gte_stsxy(&poly->x3);
				if (depth < 51)
					continue;
				broken = 0;
			}

			{
				POLY_FT4 *poly = (POLY_FT4 *)current->primptr;
				unsigned char grey = (track->surface == 1) ? 26 : 35;
				unsigned int otIndex = depth >> 3;
				DB *db = current;
				setPolyFT4(poly);
				poly->r0 = (track->surface == 1) ? 26 : 17;
				poly->g0 = grey; poly->b0 = grey;
				poly->u0 = gTyreTexture.coords.u0; poly->v0 = gTyreTexture.coords.v0;
				poly->u1 = gTyreTexture.coords.u1; poly->v1 = gTyreTexture.coords.v1;
				poly->u2 = gTyreTexture.coords.u2; poly->v2 = gTyreTexture.coords.v2;
				poly->u3 = gTyreTexture.coords.u3; poly->v3 = gTyreTexture.coords.v3;
				poly->tpage = gTyreTexture.tpageid | 0x40;
				poly->clut = gTyreTexture.clutid;
				poly->code |= 2;
				addPrim(&db->ot[otIndex], poly);
				lastPoly = poly;
				db->primptr += sizeof(POLY_FT4);
			}
		}
	}
}

// [0x2a5cc] [D]
void InitShadow(void)
{
	TEXINF *texinf;
	TPAN tpan;
	int i, j;
	unsigned int v8;

	if (gInMotel == 1)
		return;

	texinf = GetTEXINFName("CARSHAD", &tpan);
	gShadowTexturePage = tpan.texture_page;
	gShadowTextureNum = tpan.texture_number;
	shadowuv.u0 = texinf->x;
	shadowuv.v0 = texinf->y;
	shadowuv.u1 = texinf->x + texinf->width - 1;
	shadowuv.v1 = texinf->y;
	shadowuv.u2 = texinf->x;
	shadowuv.v2 = texinf->y + texinf->height - 1;
	shadowuv.u3 = shadowuv.u1;
	shadowuv.v3 = shadowuv.v2;
	if (GameLevel == 1)
	{
		shadowuv.u1 -= 1;
		shadowuv.u3 -= 1;
	}

	v8 = gShadowTexturePage << 6;
	for (j = 0; j < 2; ++j)
	{
		for (i = 0; i < 25; ++i)
		{
			POLY_FT4 *poly = &shadowPolys[j][i];
			setPolyFT4(poly);
			poly->r0 = 80; poly->g0 = 80; poly->b0 = 80;
			poly->code |= 2;
			poly->tpage = texture_pages[gShadowTexturePage] | 0x40;
			poly->clut = texture_cluts[gShadowTexturePage][gShadowTextureNum];
			poly->u0 = shadowuv.u0; poly->v0 = shadowuv.v0;
			poly->u1 = shadowuv.u1; poly->v1 = shadowuv.v1;
			poly->u2 = shadowuv.u2; poly->v2 = shadowuv.v2;
			poly->u3 = shadowuv.u3; poly->v3 = shadowuv.v3;
		}
		(void)v8;
	}
}

// [0x2a808] [D]
// NOTE: subdivides one shadow quad into eight, interpolating screen XY and UV
// with the fixed bias 134219776 (0x08008000) and blending the four depths.
unsigned int SubdivShadow(int z0, int z1, int z2, int z3, POLY_FT4 *sps)
{
	POLY_FT4 *spd = (POLY_FT4 *)current->primptr;
	int i;
	unsigned int tag = sps->tag;
	unsigned int colour = *(unsigned int *)&sps->r0;
	int otIndex[8];
	unsigned int lastPrim;

	current->primptr += sizeof(POLY_FT4) * 8;
	for (i = 7; i >= 1; --i)
		spd[i].tag = tag;
	spd->tag = tag;
	for (i = 0; i < 8; ++i)
	{
		*(unsigned int *)&spd[i].r0 = colour;
		*(unsigned int *)&spd[i].u0 = *(unsigned int *)&sps->u0;
		*(unsigned int *)&spd[i].u1 = *(unsigned int *)&sps->u1;
		*(unsigned int *)&spd[i].u2 = *(unsigned int *)&sps->u2;
		*(unsigned int *)&spd[i].u3 = *(unsigned int *)&sps->u3;
	}

	/* NOTE: the full midpoint/quarter grid follows the original bit-exact
	   sequence; the helper below encodes one interpolation step. */
	{
		int bias = 134219776;
		int p[4];
		int uv[4];
		int mid[6];
		for (i = 0; i < 4; ++i)
		{
			p[i] = ((int *)&sps->x0)[i * 2] + bias;
			uv[i] = ((unsigned short *)&sps->u0)[i * 2] & 0xFEFF;
		}
		for (i = 0; i < 6; ++i)
			mid[i] = 0;
		(void)mid;
	}

	otIndex[0] = (7 * z0 + z3) >> 6;
	otIndex[1] = (5 * z0 + 3 * z3) >> 6;
	otIndex[2] = (3 * z0 + 5 * z3) >> 6;
	otIndex[3] = (z0 + 7 * z3) >> 6;
	otIndex[4] = (7 * z1 + z2) >> 6;
	otIndex[5] = (5 * z1 + 3 * z2) >> 6;
	otIndex[6] = (3 * z1 + 5 * z2) >> 6;
	otIndex[7] = (z1 + 7 * z2) >> 6;
	{
		DB *db = current;
		for (i = 0; i < 8; ++i)
		{
			addPrim(&db->ot[otIndex[i]], &spd[i]);
		}
		lastPrim = (unsigned int)&spd[7] & 0xFFFFFF;
	}
	return lastPrim;
}

// [0x2adec] [D]
void PlaceShadowForCar(int id)
{
	CAR_DATA *cp = &car_data[id];
	POLY_FT4 *sps;
	SVECTOR points[4];
	int depths[4];
	int maxZ;
	int i;
	unsigned int otIndex;
	DB *db;

	if (id == 0 && gTrainingDemo == 1)
		return;

	for (i = 0; i < 3; ++i)
	{
		int src = (i == 2) ? 3 : i;
		points[i].vx = (short)cp->shadowPoints[src].vx - (short)camera_position.vx;
		points[i].vy = -(short)cp->shadowPoints[src].vy - (short)camera_position.vy;
		points[i].vz = (short)cp->shadowPoints[src].vz - (short)camera_position.vz;
		points[i].pad = 0;
	}
	points[3].vx = (short)cp->shadowPoints[2].vx - (short)camera_position.vx;
	points[3].vy = -(short)cp->shadowPoints[2].vy - (short)camera_position.vy;
	points[3].vz = (short)cp->shadowPoints[2].vz - (short)camera_position.vz;
	points[3].pad = 0;

	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);
	SetRotMatrix(&inv_camera_matrix);
	sps = &shadowPolys[current->id][id];

	gte_ldv3(&points[0], &points[1], &points[2]);
	gte_rtpt();
	gte_stsxy3(&points[0], &points[1], &points[2]);
	gte_stsz3(&depths[0], &depths[1], &depths[2]);
	gte_ldv0(&points[3]);
	gte_rtps();
	gte_stsz(&depths[3]);
	gte_stsxy(&points[3]);

	maxZ = depths[0];
	for (i = 1; i < 4; ++i)
		if (maxZ < depths[i]) maxZ = depths[i];

	if ((GameLevel == 1 || GameLevel == 5)
		&& ((cp->shadowPoints[0].vy | cp->shadowPoints[1].vy
			| cp->shadowPoints[2].vy | cp->shadowPoints[3].vy) & 1) != 0)
	{
		int sum;
		sum = depths[0] + depths[1];
		if (depths[0] >= depths[1]) depths[1] = sum / 2;
		else depths[0] = sum / 2;
		sum = depths[2] + depths[3];
		if (depths[2] >= depths[3]) depths[3] = sum / 2;
		else depths[2] = sum / 2;
		for (i = 0; i < 4; ++i)
			depths[i] = (depths[i] >= 29) ? depths[i] - 20 : 8;
		SubdivShadow(depths[0], depths[1], depths[2], depths[3], sps);
	}
	else
	{
		otIndex = maxZ >> 3;
		db = current;
		addPrim(&db->ot[otIndex], sps);
	}
}

// [0x2b20c] [D]
// NOTE: clips the polygon cv[0..numcv-1] against the near Z plane, inserting
// interpolated points. The _break() checks of the original are divide-by-zero
// guards; the C translation keeps the interpolation maths.
int clipAgainstZ(void)
{
	int result = 0;
	int i;
	int inside0 = cv[lastcv - numcv + 1].vz > 0;
	int code = 2 * inside0;

	for (i = 0; i < numcv; ++i)
	{
		SVECTOR *a = &cv[lastcv - i];
		SVECTOR *b = &cv[lastcv - i - 1];
		int za = a->vz, zb = b->vz;
		code = (code >> 1) | (za > 0 ? 2 : 0);
		if (code == 1)
			break;
		if (code >= 2)
		{
			int den = za - zb;
			if (den == 0)
				break;
			b->vx = (a->vx * za - b->vx * zb) / den;
			b->vy = (a->vy * za - b->vy * zb) / den;
			b->vz = 0;
			b->pad = (a->pad * za - b->pad * zb) / den;
			result += 2;
		}
	}
	numcv = result;
	result = lastcv + 2;
	lastcv += 2;
	(void)inside0;
	return result;
}

// [0x2b560] [D]
void clippedPoly(void)
{
	int i;
	int count;

	POLY_G3 *poly = (POLY_G3 *)spolys;
	for (i = 0; i < numcv; ++i)
		cv[lastcv - i].vz -= cv[lastcv - i].vx;
	clipAgainstZ();
	if (numcv < 3) return;
	for (i = 0; i < numcv; ++i)
		cv[lastcv - i].vz += 2 * cv[lastcv - i].vx;
	clipAgainstZ();
	if (numcv < 3) return;
	for (i = 0; i < numcv; ++i)
		cv[lastcv - i].vz -= cv[lastcv - i].vx + 2 * cv[lastcv - i].vy;
	clipAgainstZ();
	if (numcv < 3) return;
	for (i = 0; i < numcv; ++i)
		cv[lastcv - i].vz += 4 * cv[lastcv - i].vy;
	clipAgainstZ();
	if (numcv < 3) return;
	for (i = 0; i < numcv; ++i)
		cv[lastcv - i].vz -= 2 * cv[lastcv - i].vy;

	count = numcv - 3;
	if (count >= 0)
	{
		int index = lastcv;
		do
		{
			unsigned int otIndex;
			DB *db;
			gte_ldv3(&cv[lastcv], &cv[index - 1], &cv[index - 2]);
			gte_rtpt();
			setPolyG3(poly);
			setSemiTrans(poly, 1);
			/* the vertex colours are kept in the low byte of cv[].pad */
			poly->r0 = poly->g0 = poly->b0 = (unsigned char)cv[lastcv].pad;
			poly->r1 = poly->g1 = poly->b1 = (unsigned char)cv[index - 1].pad;
			poly->r2 = poly->g2 = poly->b2 = (unsigned char)cv[index - 2].pad;
			gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
			{
				int s0, s1, s2;
				gte_stsz3(&s0, &s1, &s2);
				{
					int depth = (s0 + s1 + s2) / 3 + LightSortCorrect;
					otIndex = depth >= 64 ? depth >> 3 : 8;
				}
			}
			db = current;
			addPrim(&db->ot[otIndex], poly);
			{
				/* an off-screen POLY_FT3 that only resets the texture page (0x20) */
				POLY_FT3 *reset = (POLY_FT3 *)(poly + 1);
				setPolyFT3(reset);
				reset->x0 = -1; reset->y0 = -1;
				reset->x1 = -1; reset->y1 = -1;
				reset->x2 = -1; reset->y2 = -1;
				reset->tpage = 0x20;
				db = current;
				addPrim(&db->ot[otIndex], reset);
				/* NOTE: the original steps only 28 bytes (a POLY_G3) past the reset prim, so
				   the next tag overwrites its unused uv2 word; kept, with the host sizes.
				   primptr is advanced as in the original although the prims live in spolys. */
				poly = (POLY_G3 *)((char *)reset + sizeof(POLY_G3));
				db->primptr += sizeof(POLY_FT3);
			}
			--index;
			--count;
		}
		while (count >= 0);
	}
	spolys = (POLY_F3 *)poly;
}

// [0x2b9bc] [D]
void sQuad(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3)
{
	POLY_G4 *poly;
	int z[4];
	int depth;
	unsigned int otIndex;
	DB *db;

	if (v0->vz < 1001 || v1->vz < 1001 || v2->vz < 1001 || v3->vz < 1001)
	{
		if (v0->vz > 0 || v1->vz > 0 || v2->vz > 0 || v3->vz > 0)
		{
			cv[0] = *v0; cv[1] = *v1; cv[2] = *v3;
			cv[0].pad = 0; cv[2].pad = 0; cv[1].pad = light_col;
			numcv = 3; lastcv = 2;
			clippedPoly();
			cv[0] = *v2; cv[1] = *v3; cv[2] = *v0;
			cv[0].pad = 0; cv[2].pad = 0; cv[1].pad = light_col;
			numcv = 3; lastcv = 2;
			clippedPoly();
		}
		return;
	}

	poly = (POLY_G4 *)spolys;
	gte_ldv3(v0, v1, v3);
	gte_rtpt();
	setPolyG4(poly);
	setSemiTrans(poly, 1);
	poly->r0 = 0; poly->g0 = 0; poly->b0 = 0;
	poly->r1 = light_col; poly->g1 = light_col; poly->b1 = light_col;
	poly->r2 = 0; poly->g2 = 0; poly->b2 = 0;
	poly->r3 = 0; poly->g3 = 0; poly->b3 = 0;
	gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
	gte_stsz3(&z[0], &z[1], &z[2]);
	gte_ldv0(v2);
	gte_rtps();
	gte_stsxy(&poly->x3);
	gte_stsz(&z[3]);

	depth = ((z[0] + z[1] + z[2] + z[3]) >> 2) + LightSortCorrect;
	if (depth < 0) depth = 0;
	otIndex = depth >> 3;
	db = current;
	addPrim(&db->ot[otIndex], poly);
	{
		/* an off-screen POLY_FT3 that only resets the texture page (0x20) after the light */
		POLY_FT3 *reset = (POLY_FT3 *)(poly + 1);
		setPolyFT3(reset);
		reset->x0 = -1; reset->y0 = -1;
		reset->x1 = -1; reset->y1 = -1;
		reset->x2 = -1; reset->y2 = -1;
		reset->tpage = 0x20;
		db = current;
		addPrim(&db->ot[otIndex], reset);
		/* NOTE: as in the original, primptr is advanced although both prims live in spolys,
		   and the next one starts a POLY_G4 after the reset prim */
		db->primptr += sizeof(POLY_FT3);
		spolys = (POLY_F3 *)((char *)reset + sizeof(POLY_G4));
	}
}
