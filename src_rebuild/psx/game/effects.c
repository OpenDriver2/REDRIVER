#include "driver.h"
/* IDA folder: GAME\EFFECTS.C, addresses 0x49538-0x4A820.
   Driver 1 PSX - rain, snow, splashes, light reflections and lightning.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* NOTE: file-local PsyQ layouts; see report.md for the shared-type proposal. */
/* GTE helpers: declared until the shared PsyQ headers are available. */

/* Extern data - owned by other files. */

/* Global state owned by GAME\EFFECTS.C, in address order. */
int gNextRainDrop;					/* 0x97428 */
short gRainAlloc[180];				/* 0xB8028 */
RAIN_TYPE gRain[180];				/* 0xB81C8 */

/* Extern functions. */
extern void GetSmokeDrift(VECTOR *Wind);
extern int ShowLight(VECTOR *position, CVECTOR *colour, short size, TEXTURE_DETAILS *texture);
extern void add_haze(int top_col, int bot_col, short ot_pos);

// [0x49538] [D]
void SetupRain(void)
{
	int i;
	for (i = 0; i < 180; ++i)
	{
		gRainAlloc[i] = i;
		gRain[i].oldposition.pad = i;
	}
	gNextRainDrop = 0;
}

// [0x49590] [D]
void DrawRainDrops(void)
{
	int col;
	RAIN_TYPE *drop;
	int count;
	SVECTOR pos;
	VECTOR Wind;
	int z;
	int dropIndex;

	if (gNextRainDrop == 0)
		return;

	GetSmokeDrift(&Wind);
	{
		int bright = (cameraview == 1) ? 70 : 70 - (short)(car_data[0].wheel_speed >> 16);
		if (bright < 50)
			bright = 50;
		if (gNight)
			bright -= 15;
		col = (bright >> 1) | ((bright >> 1) << 8);
		col |= col << 16;
	}
	if (NoRainIndoors == 0)
		DisplaySplashes();

	SetRotMatrix(&inv_camera_matrix);
	gte_ldtr(dummy.vx, dummy.vy, dummy.vz);

	drop = gRain;
	count = gNextRainDrop - 1;
	{
		unsigned int tpageWord = light_texture.tpageid | 0x200000;
		unsigned int clutWord = light_texture.clutid << 16;
		while (count >= 0)
		{
			if (pauseflag == 0)
			{
				drop->position.vy += 30;
				drop->position.vx -= 2 * Wind.vx;
				drop->position.vz -= 2 * Wind.vz;
			}
			pos.vx = drop->position.vx - camera_position.vx;
			pos.vy = drop->position.vy - camera_position.vy;
			pos.vz = drop->position.vz - camera_position.vz;
			pos.pad = 0;

			{
				POLY_GT3 *poly = (POLY_GT3 *)current->primptr;
				int hadOld = drop->oldposition.vx;

				gte_ldv0(&pos);
				gte_rtps();
				setPolyGT3(poly);
				setSemiTrans(poly, 1);
				*(int *)&poly->r1 = col;
				*(int *)&poly->r2 = col;
				poly->r0 = 0;
				poly->x0 = drop->oldposition.vx;
				poly->y0 = drop->oldposition.vy;
				gte_stsz(&z);
				gte_stsxy((DVECTOR *)&poly->x2);

				if ((unsigned)(z - 151) < 0x352
					&& poly->x2 >= -100 && poly->x2 < 613
					&& poly->y2 >= -50 && poly->y2 < 241)
				{
					drop->oldposition.vx = poly->x2;
					drop->oldposition.vy = poly->y2;
					if (hadOld != 0)
					{
						unsigned int otIndex;
						DB *db;
						*(int *)&poly->u0 = *(int *)&light_texture.coords.u0 | (int)clutWord;
						*(int *)&poly->u1 = *(int *)&light_texture.coords.u1 | (int)tpageWord;
						poly->u2 = light_texture.coords.u2;
						poly->y1 = poly->y2;
						poly->x1 = poly->x2 - ((z >> 10) - 2);
						otIndex = z >> 3;
						db = current;
						addPrim(&db->ot[otIndex], poly);
						db->primptr += sizeof(POLY_GT3);
					}
				}
				else
				{
					dropIndex = drop->oldposition.pad;
					gRainAlloc[--gNextRainDrop] = dropIndex;
				}
			}
			++drop;
			--count;
		}
	}
}

// [0x49914] [D]
void DrawSnow(void)
{
	RAIN_TYPE *drop;
	int col;
	int count;
	POLY_FT4 *poly;
	SVECTOR v[4];
	VECTOR pos, newpos, Wind;
	int z;
	int i;

	GetSmokeDrift(&Wind);
	if (gNextRainDrop == 0)
		return;

	drop = gRain;
	SetRotMatrix(&norot);
	col = (cameraview == 1) ? 150 : 150 - (car_data[0].wheel_speed >> 12);
	if (col < 30)
		col = 30;
	if (gNight)
		col >>= 1;
	count = gNextRainDrop - 1;

	while (count >= 0)
	{
		if (pauseflag == 0)
		{
			drop->position.vy += 6;
			drop->position.vx -= Wind.vx;
			drop->position.vz -= Wind.vz;
		}
		poly = (POLY_FT4 *)current->primptr;
		setPolyFT4(poly);
		setSemiTrans(poly, 1);

		pos.vx = drop->position.vx;
		pos.vy = drop->position.vy;
		pos.vz = drop->position.vz;
		pos.pad = 0;
		newpos.vx = drop->position.vx - camera_position.vx;
		newpos.vy = drop->position.vy - camera_position.vy;
		newpos.vz = drop->position.vz - camera_position.vz;
		newpos.pad = 0;
		drop->position.vx = newpos.vx + camera_position.vx;
		drop->position.vy = newpos.vy + camera_position.vy;
		drop->position.vz = newpos.vz + camera_position.vz;

		/* NOTE: the original tests the stored camera-relative position before
		   projecting the four 4x4 quad corners. */
		v[0].vx = -2; v[0].vy = -2; v[0].vz = 0; v[0].pad = 0;
		v[1].vx = 2; v[1].vy = -2; v[1].vz = 0; v[1].pad = 0;
		v[2].vx = -2; v[2].vy = 2; v[2].vz = 0; v[2].pad = 0;
		v[3].vx = 2; v[3].vy = 2; v[3].vz = 0; v[3].pad = 0;

		if (pos.vx != 0)
		{
			Apply_Inv_CameraMatrix(&pos);
			Apply_Inv_CameraMatrix(&newpos);
			gte_ldtr(newpos.vx, newpos.vy, newpos.vz);
			for (i = 0; i < 4; ++i)
			{
				DVECTOR sxy;
				gte_ldv0(&v[i]);
				gte_rtps();
				gte_stsz(&z);
				gte_stsxy(&sxy);
				if (i == 0) { poly->x0 = sxy.vx; poly->y0 = sxy.vy; }
				else if (i == 1) { poly->x1 = sxy.vx; poly->y1 = sxy.vy; }
				else if (i == 2) { poly->x2 = sxy.vx; poly->y2 = sxy.vy; }
				else { poly->x3 = sxy.vx; poly->y3 = sxy.vy; }
			}
			if ((unsigned)(z - 151) < 0x352
				&& poly->x0 >= -100 && poly->x0 < 613
				&& poly->y0 >= -50 && poly->y0 < 241)
			{
				unsigned int otIndex;
				DB *db;
				poly->tpage = light_texture.tpageid | 0x20;
				poly->clut = light_texture.clutid;
				poly->u0 = light_texture.coords.u0; poly->v0 = light_texture.coords.v0;
				poly->u1 = light_texture.coords.u1; poly->v1 = light_texture.coords.v1;
				poly->u2 = light_texture.coords.u2; poly->v2 = light_texture.coords.v2;
				poly->u3 = light_texture.coords.u3; poly->v3 = light_texture.coords.v3;
				poly->r0 = col; poly->g0 = col; poly->b0 = col;
				otIndex = z >> 3;
				db = current;
				addPrim(&db->ot[otIndex], poly);
				db->primptr += sizeof(POLY_FT4);
				++drop;
				--count;
				continue;
			}
		}
		{
			int index = drop->oldposition.pad;
			gRainAlloc[--gNextRainDrop] = index;
		}
		++drop;
		--count;
	}
}

// [0x4a064] [D]
void DisplaySplashes(void)
{
	VECTOR pos, v12, v13, position;
	CVECTOR colour = splashColour;
	int count;
	int i;

	if (pauseflag != 0)
		return;

	{
		int density = (gRainCount + gSnowCount) >> 2;
		int range = density >= 0x1F ? 90 : density * 3;
		count = (range * FrAng) >> 12;
	}
	SetRotMatrix(&norot);

	pos.vx = camera_position.vx;
	pos.vz = camera_position.vz;
	pos.vy = -MapHeight(&pos) - camera_position.vy;
	pos.pad = 0;
	{
		int ang = 2 * ((FrAng - camera_angle.vy) & 0xFFF);
		v12.vx = rcossin_tbl[ang] + camera_position.vx;
		v12.vz = rcossin_tbl[ang + 1] + camera_position.vz;
		v12.pad = 0;
	}
	v12.vy = -MapHeight(&v12) - camera_position.vy - pos.vy;
	v12.vx -= pos.vx;
	v12.vz -= pos.vz;
	{
		int ang = 2 * ((-camera_angle.vy - FrAng) & 0xFFF);
		v13.vx = rcossin_tbl[ang] + camera_position.vx;
		v13.vz = rcossin_tbl[ang + 1] + camera_position.vz;
		v13.pad = 0;
	}
	v13.vy = -MapHeight(&v13) - camera_position.vy - pos.vy;
	v13.vx -= pos.vx;
	v13.vz -= pos.vz;

	for (i = count - 1; count != 0 && i >= 0; --i)
	{
		unsigned int seed = splashRandomSeed;
		int a = (26125 * seed - 3233) >> 4;
		int b;
		splashRandomSeed = 1664525 * (1664525 * seed + 1013904223) + 1013904223;
		b = (splashRandomSeed >> 14) & 0xFFF;
		position.vx = (v12.vx * a + v13.vx * b + 2048) >> 12;
		position.vy = ((v12.vy * a + v13.vy * b + 2048) >> 12) + pos.vy;
		position.vz = (v12.vz * a + v13.vz * b + 2048) >> 12;
		position.pad = 0;
		ShowLight(&position, &colour, 12, &drop_texture);
	}
}

// [0x4a398] [D]
// NOTE: returns the advanced prim pointer on success, otherwise a small
// boolean (wetness < 10) - the IDB types the result as char*.
char *DisplayLightReflections(VECTOR *position, CVECTOR *colour, short size, unsigned short *uvCoords)
{
	SVECTOR v[5];
	POLY_FT4 *poly;
	int depth;
	unsigned int otIndex;
	DB *db;
	unsigned int clutWord, tpageWord;
	int i;

	if (wetness < 10)
		return (char *)(wetness < 10);

	clutWord = uvCoords[5] << 16;
	tpageWord = (uvCoords[4] | 0x20) << 16;

	gte_ldtr(position->vx, position->vy, position->vz);
	Apply_Inv_CameraMatrix(position);
	gte_ldtr(position->vx, position->vy, position->vz);
	SetRotMatrix(&face_camera);

	v[0].vx = -size; v[0].vy = 0; v[0].vz = 0; v[0].pad = 0;
	v[1].vx = size; v[1].vy = 0; v[1].vz = 0; v[1].pad = 0;
	v[2].vx = 0; v[2].vy = 0; v[2].vz = 0; v[2].pad = 0;
	v[3].vx = 0; v[3].vy = size; v[3].vz = 0; v[3].pad = 0;
	v[4].vx = 0; v[4].vy = -size; v[4].vz = 0; v[4].pad = 0;

	gte_ldv0(&v[0]);
	gte_rtps();
	gte_stsz(&depth);
	gte_stsxy((DVECTOR *)&v[0].vx);
	if (depth < 150)
		return (char *)(depth < 150);

	poly = (POLY_FT4 *)current->primptr;
	setPolyFT4(poly);
	setSemiTrans(poly, 1);
	poly->tpage = (depth >> 3) + 250;
	{
		int packed = (colour->r >> 3) | ((colour->g >> 3) << 8) | ((colour->b >> 3) << 16);
		poly->r0 = packed; poly->g0 = packed >> 8; poly->b0 = packed >> 16;
	}
	*(int *)&poly->u0 = uvCoords[0] | (int)clutWord;
	*(int *)&poly->u1 = uvCoords[1] | (int)tpageWord;
	poly->u2 = uvCoords[2];
	poly->u3 = uvCoords[3];

	gte_ldv3(&v[1], &v[2], &v[3]);
	gte_rtpt();
	gte_stsxy3((DVECTOR *)&v[1].vx, (DVECTOR *)&v[2].vx, (DVECTOR *)&v[3].vx);
	poly->x0 = v[0].vx; poly->y0 = v[0].vy;
	poly->x1 = v[1].vx; poly->y1 = v[1].vy;
	poly->x2 = v[2].vx; poly->y2 = v[2].vy;
	poly->x3 = v[3].vx; poly->y3 = v[3].vy;

	otIndex = depth >> 4;
	db = current;
	addPrim(&db->ot[otIndex], poly);
	db->primptr += sizeof(POLY_FT4);
	(void)i;
	return (char *)&poly->x2;
}

// [0x4a654] [D]
void DoLightning(void)
{
	int timer;
	if (LightningTimer >= -10)
		timer = LightningTimer - 1;
	else
		timer = rand();
	LightningTimer = timer;
	if (timer < 0 && (rand() & 1) == 0)
	{
		if ((rand() & 1) != 0)
			add_haze(50, 0, 4222);
		else
		{
			NightAmbient *= 2;
			if (NightAmbient >= 129)
				NightAmbient = 128;
			lightning = 12;
		}
	}
}
