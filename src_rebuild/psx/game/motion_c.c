#include "driver.h"
/* Driver 1 PSX - the pedestrian motion capture lumps and the pedestrian drawing.
   IDA folder: GAME\MOTION_C.C, addresses 0x5D89C-0x5EEB0.
   A pedestrian is a skeleton of packed bones (one motion lump per animation), drawn as one
   textured quad per body part between two bones, plus a head model when close. */

#include <string.h>

#include "../dr_types.h"
#include "../stubs.h"		// RoundShadow is not translated yet

#define ONE					4096	/* 1.0 in the 4096 fixed point, as PsyQ libgte.h */
#define FIXED_ROUND(a)		(((a) + 2048) >> 12)	/* a 4096 fixed product, rounded */

/* The motion lump: [0] frame count, [1] frame step (motionLumpFlags), [2] bone count,
   [4..] a short offset per frame to its packed bones (one word per bone: x 11 bits,
   y 10 bits, z 11 bits). frame1 counts half frames. */
#define MOTION_NUM_FRAMES(m)	((m)[0])
#define MOTION_NUM_BONES(m)		((m)[2])
#define MOTION_FRAME(m, f)		((unsigned int *)((m) + *(short *)((m) + 4 + ((f) & ~1))))

#define PED_PART_HEAD		6			/* the head sprite, its texture turned to the camera */
#define PED_PART_CHEST		7			/* widened as the body turns from the camera */
#define PED_HEAD_TEX_SHIFT	7			/* head texture offset: 32 steps per circle */
#define PED_NEAR_DEPTH		50			/* nothing more is drawn once a part is closer */
#define PED_SHADOW_Y		30			/* the shadow height above the position */
#define PED_SHADOW_SIZE		80			/* the shadow grows to 95 and back with the walk */
#define PED_TEX_PAL_UPPER	25			/* texPal: the upper pallet nibble (the jeans), else the lower */

// [A] NOTE: the original inlines this three times (body, head and the head's neck tilt).
// The rotation matrix from the angles a (y axis), b and c; every product is rounded.
static void PedAngleMatrix(MATRIX *m, int a, int b, int c)
{
	int sa, ca, sb, cb, sc, cc;

	sa = RSIN(a);
	ca = RCOS(a);
	sb = RSIN(b);
	cb = RCOS(b);
	sc = RSIN(c);
	cc = RCOS(c);

	m->m[1][0] = sb;
	m->m[0][0] = FIXED_ROUND(ca * cb);
	m->m[0][2] = FIXED_ROUND(cc * sa) + FIXED_ROUND(FIXED_ROUND(ca * sc) * sb);
	m->m[1][1] = FIXED_ROUND(cc * cb);
	m->m[1][2] = -FIXED_ROUND(cb * sc);
	m->m[2][0] = -FIXED_ROUND(sa * cb);
	m->m[0][1] = FIXED_ROUND(-cc * FIXED_ROUND(ca * sb)) + FIXED_ROUND(sc * sa);
	m->m[2][1] = FIXED_ROUND(m->m[0][2] * m->m[1][0]) - FIXED_ROUND(m->m[0][0] * m->m[1][2]);
	m->m[2][2] = FIXED_ROUND(m->m[0][0] * m->m[1][1]) - FIXED_ROUND(m->m[0][1] * m->m[1][0]);
}

// [A] NOTE: inlined twice in the original. The pedestrian rotation without the camera:
// all three angles when tilted, else a y rotation, or the matrixtable entry for a 64th angle.
static MATRIX *PedDirMatrix(PEDESTRIAN *pPed, MATRIX *m)
{
	if (pPed->dir.vx != 0 || pPed->dir.vz != 0)
	{
		PedAngleMatrix(m, pPed->dir.vy, pPed->dir.vz, pPed->dir.vx);
		return m;
	}

	if (pPed->dir.vy & 0x3F)
	{
		m->m[0][1] = 0;
		m->m[1][0] = 0;
		m->m[1][2] = 0;
		m->m[2][1] = 0;
		m->m[1][1] = ONE;
		m->m[0][0] = m->m[2][2] = RCOS(pPed->dir.vy);
		m->m[0][2] = RSIN(pPed->dir.vy);
		m->m[2][0] = -m->m[0][2];
		return m;
	}

	return &matrixtable[(pPed->dir.vy & 0xFC0) >> 6];
}

unsigned char motionLumpFlags[MAX_MOTION_CAPTURES] = { 1, 1, 2, 1, 1, 0, 0, 0 };
char *MotionCaptureData[MAX_MOTION_CAPTURES];
CVECTOR ped_shadow_colour = { 48, 48, 48, 0 };

// [0x5D89C] [D]
char *ProcessMotionLump(char *lumpPtr, int lumpSize)
{
	memcpy(mallocptr, lumpPtr, lumpSize);

	MotionCaptureData[ThisMotion] = mallocptr;
	mallocptr[1] = motionLumpFlags[ThisMotion];

	// NOTE: the original breaks into the debugger when this reaches MAX_MOTION_CAPTURES
	ThisMotion++;

	mallocptr += lumpSize;
	return mallocptr;
}

// [0x5DBDC] [D]
void DrawCiv(PEDESTRIAN *pPed, int index)
{
	int frame, numBones, boneIndex, partIndex;
	int partScale, spriteScale;
	int count;
	unsigned char *motion;
	unsigned int *frameA, *frameB;
	unsigned int a, b;
	SVECTOR *bone;
	PED_PART **parts;
	PED_PART *part, *headPart;
	MATRIX bodyRotation, headRotation;
	MATRIX *rotation;
	VECTOR relativePos, position, headOrigin;
	SVECTOR headPosition;
	SVECTOR *headBone, *neckBone;
	CVECTOR colour;
	MODEL *headModel;

	SetRotMatrix(&inv_camera_matrix);

	relativePos.vx = pPed->position.vx - camera_position.vx;
	relativePos.vy = pPed->position.vy - camera_position.vy;
	relativePos.vz = pPed->position.vz - camera_position.vz;

	position.vx = relativePos.vx;
	position.vy = relativePos.vy - PED_SHADOW_Y;
	position.vz = relativePos.vz;

	if (gNight == 0 && (pPed->flags & PED_FLAG_KNOCKED) == 0)
	{
		int phase;

		colour = ped_shadow_colour;
		phase = 2 * (pPed->frame1 & 0xF);
		RoundShadow(&position, &colour, phase < 16 ? phase + PED_SHADOW_SIZE : PED_SHADOW_SIZE + 32 - phase);
	}

	MatrixRotate(&relativePos);
	gte_ldtr(relativePos.vx, relativePos.vy, relativePos.vz);

	rotation = PedDirMatrix(pPed, &bodyRotation);
	MulMatrix0(&inv_camera_matrix, rotation, &bodyRotation);
	SetRotMatrix(&bodyRotation);

	// decode the bones of this frame; an odd half frame averages two frames
	frame = pPed->frame1;
	motion = pPed->motion;
	numBones = MOTION_NUM_BONES(motion);
	frameA = MOTION_FRAME(motion, frame);
	bone = scratchpad.ped.bones;

	if (frame & 1)
	{
		if (frame >= 2 * (MOTION_NUM_FRAMES(motion) - 1))
			frameB = MOTION_FRAME(motion, 0);
		else
			frameB = MOTION_FRAME(motion, frame + 1);

		for (count = numBones; count > 0; count--, bone++)
		{
			a = *frameA++;
			b = *frameB++;
			bone->vx = (int)((b & 0x7FF) + (a & 0x7FF) - 2048) >> 1;
			bone->vy = (int)(((b >> 11) & 0x3FF) + ((a >> 11) & 0x3FF) - 1024) >> 1;
			bone->vz = (int)((b >> 21) + (a >> 21) - 2048) >> 1;
		}
	}
	else
	{
		for (count = numBones; count > 0; count--, bone++)
		{
			a = *frameA++;
			bone->vx = (a & 0x7FF) - 1024;
			bone->vy = ((a >> 11) & 0x3FF) - 512;
			bone->vz = (a >> 21) - 1024;
		}
	}

	// project the bones three at a time, one batch ahead of the parts
	boneIndex = 0;
	gte_ldv3(&scratchpad.ped.bones[0], &scratchpad.ped.bones[1], &scratchpad.ped.bones[2]);
	gte_rtpt();

	parts = pPed->parts;
	part = *parts++;

	gte_stsz(&scratchpad.ped.depth[0]);

	partScale = (scr_z << 12) / (scratchpad.ped.depth[0] + (scr_z >> 2));

	if (pPed->flags & PED_FLAG_BIG)
		partScale = (partScale * 5) >> 2;

	headPart = NULL;
	partIndex = 0;

	while (part != NULL)
	{
		if (boneIndex < numBones)
		{
			gte_stsxy3(&scratchpad.ped.screen[boneIndex], &scratchpad.ped.screen[boneIndex + 1], &scratchpad.ped.screen[boneIndex + 2]);
			gte_stsz3(&scratchpad.ped.depth[boneIndex], &scratchpad.ped.depth[boneIndex + 1], &scratchpad.ped.depth[boneIndex + 2]);
		}

		if (boneIndex < numBones - 3)
		{
			boneIndex += 3;
			gte_ldv3(&scratchpad.ped.bones[boneIndex], &scratchpad.ped.bones[boneIndex + 1], &scratchpad.ped.bones[boneIndex + 2]);
			gte_rtpt();
		}

		// far away the head, the upper arm and both thighs are left out
		if (scratchpad.ped.depth[0] < switch_detail_distance ||
			(partIndex != 0 && partIndex != 3 && partIndex != 8 && partIndex != 11))
		{
			if (part->model == NULL || (switch_detail_distance >> 2) < scratchpad.ped.depth[0])
			{
				TEXTURE_DETAILS *texture;
				POLY_FT4 *poly;
				unsigned int clut, tpage, packed, xy;
				int pal;
				int x0, y0, x1, y1, dx, dy, depth0, depthSum;
				int angle, nearShift, farShift, width, zBias, offX, offY;

				texture = part->texture;

				// the texPal parts take the pedestrian's colours
				if (part->texPal == PED_TEX_PAL_UPPER)
					pal = pPed->pallet >> 4;
				else if (part->texPal != 0)
					pal = pPed->pallet & 0xF;
				else
					pal = 0;

				// NOTE: the original index is 298 + 10 * texture_number + 2 * pal: the second
				// paletted page, palette pal - 1 (our reading of the table layout)
				if (pal != 0)
					clut = (u_int)civ_clut[CIV_CLUT_PER_PAGE + CIV_CLUT_PER_TEXTURE * texture->texture_number + 2 * (pal - 1)] << 16;
				else
					clut = (u_int)texture->clutid << 16;

				tpage = (u_int)texture->tpageid << 16;
				poly = (POLY_FT4 *)current->primptr;

				// the screen words: y in the upper half, x shifted up
				packed = *(u_int *)&scratchpad.ped.screen[part->vertex0];
				y0 = packed & 0xFFFF0000;
				x0 = packed << 16;

				packed = *(u_int *)&scratchpad.ped.screen[part->vertex1];
				y1 = packed & 0xFFFF0000;
				x1 = packed << 16;

				depth0 = scratchpad.ped.depth[part->vertex0];

				if (depth0 < PED_NEAR_DEPTH)
					return;

				dx = x0 - x1;
				dy = y0 - y1;
				depthSum = depth0 + scratchpad.ped.depth[part->vertex1];

				angle = -ratan2(dx, dy);

				nearShift = part->adj & 0xF;
				farShift = part->adj >> 4;

				*(u_int *)&poly->r0 = combointensity;

				spriteScale = partScale;

				if (partIndex == PED_PART_HEAD)
				{
					int texOffset;

					// NOTE: the original uses the texture offset as the sprite angle too
					texOffset = ((camera_angle.vy + pPed->head_rot + 2048) & 0xFFF) >> PED_HEAD_TEX_SHIFT;
					angle = texOffset;

					*(u_int *)&poly->u0 = (*(u_short *)&texture->coords.u0 | clut) + texOffset;
					*(u_int *)&poly->u1 = (*(u_short *)&texture->coords.u1 | tpage) + texOffset;
					*(u_int *)&poly->u2 = *(u_short *)&texture->coords.u2 + texOffset;
					*(u_int *)&poly->u3 = *(u_short *)&texture->coords.u3 + texOffset;
				}
				else
				{
					if (partIndex == PED_PART_CHEST)
						spriteScale += RCOS(2 * (pPed->dir.vy + camera_angle.vy)) >> 6;

					*(u_int *)&poly->u0 = *(u_short *)&texture->coords.u0 | clut;
					*(u_int *)&poly->u1 = *(u_short *)&texture->coords.u1 | tpage;
					*(u_int *)&poly->u2 = *(u_short *)&texture->coords.u2;
					*(u_int *)&poly->u3 = *(u_short *)&texture->coords.u3;
				}

				width = part->dimensions & 0x3F;
				zBias = part->dimensions >> 5;

				offY = spriteScale * 3 * RCOS(angle) * width;
				offX = spriteScale * RSIN(angle) * width;

				setPolyFT4(poly);

				// each vertex as the original's packed word (a negative x borrows from y)
				xy = ((y0 + (offX >> 8) + (dy >> nearShift)) & 0xFFFF0000) + ((x0 + (offY >> 9) + (dx >> nearShift)) >> 16);
				poly->x0 = (short)xy;
				poly->y0 = (short)(xy >> 16);

				xy = ((y0 - (offX >> 8) + (dy >> nearShift)) & 0xFFFF0000) + ((x0 - (offY >> 9) + (dx >> nearShift)) >> 16);
				poly->x1 = (short)xy;
				poly->y1 = (short)(xy >> 16);

				xy = ((y1 + (offX >> 8) - (dy >> farShift)) & 0xFFFF0000) + ((x1 + (offY >> 9) - (dx >> farShift)) >> 16);
				poly->x2 = (short)xy;
				poly->y2 = (short)(xy >> 16);

				xy = ((y1 - (offX >> 8) - (dy >> farShift)) & 0xFFFF0000) + ((x1 - (offY >> 9) - (dx >> farShift)) >> 16);
				poly->x3 = (short)xy;
				poly->y3 = (short)(xy >> 16);

				addPrim(current->ot + (depthSum >> 4) + zBias, poly);
				current->primptr += sizeof(POLY_FT4);
			}
			else
			{
				headPart = part;
			}
		}

		partIndex++;
		part = *parts++;
	}

	if (headPart == NULL)
		return;

	// NOTE: the original also reads *headPart->model and throws it away
	switch (index & 3)
	{
		case 1:
			headModel = gPed2HeadModelPtr;
			break;
		case 2:
			headModel = gPed3HeadModelPtr;
			break;
		case 3:
			headModel = gPed4HeadModelPtr;
			break;
		default:
			headModel = gPed1HeadModelPtr;
			break;
	}

	if (headModel == NULL)
		headModel = gPed2HeadModelPtr;

	headBone = &scratchpad.ped.bones[headPart->vertex1];
	neckBone = &scratchpad.ped.bones[headPart->vertex0];

	// the head bone in the world, then in the camera
	SetRotMatrix(PedDirMatrix(pPed, &headRotation));

	gte_ldv0(headBone);
	gte_rtv0();
	gte_stlvnl(&headOrigin);

	SetRotMatrix(&inv_camera_matrix);

	headPosition.vx = headOrigin.vx + pPed->position.vx - camera_position.vx;
	headPosition.vy = headOrigin.vy + pPed->position.vy - camera_position.vy;
	headPosition.vz = headOrigin.vz + pPed->position.vz - camera_position.vz;

	gte_ldv0(&headPosition);
	gte_rtv0();
	gte_stlvnl(&position);

	// the head turns to head_rot and follows the neck
	PedAngleMatrix(&headRotation, pPed->head_rot,
		(short)(pPed->dir.vz - ratan2(headBone->vx - neckBone->vx, headBone->vy - neckBone->vy)),
		(short)(pPed->dir.vx - ratan2(headBone->vz - neckBone->vz, headBone->vy - neckBone->vy)));

	SetRotMatrix(&headRotation);

	*(unsigned char *)&model_draw_flag = 0;		// the low byte only
	RenderModel(headModel, &headRotation, &position, 0);
}
