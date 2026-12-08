#include "pc_types.h"		// [A] psx-pc: before driver.h, so asmmath.h declares the PC float math
#include "driver.h"
/* Driver 1 PSX - the pedestrian motion capture lumps and the pedestrian drawing.
   IDA folder: GAME\MOTION_C.C, addresses 0x5D89C-0x5DBDC.
   A pedestrian is a skeleton of packed bones (one motion lump per animation), drawn as one
   textured quad per body part between two bones, plus a head model when close. */

#include <string.h>

#include "../dr_types.h"

// [A] psx-pc: the PC drawing of the pedestrians (docs/psx_pc_render.md, wave 2 package A)
#include "Engine/3dfx/gfxinit.h"
#include "Engine/3dfx/object.h"
#include "Engine/3dfx/polydraw.h"
#include "game/testmath.h"
// [A] psx-pc: #include "../stubs.h" - not in psx-pc (the PsyCross host build only)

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

/* Data in address order. */
unsigned char motionLumpFlags[MAX_MOTION_CAPTURES] = { 1, 1, 2, 1, 1, 0, 0, 0 };	/* 0x8B704 */
CVECTOR ped_shadow_colour = { 48, 48, 48, 0 };			/* 0x96E48 */
char *MotionCaptureData[MAX_MOTION_CAPTURES];			/* 0xC015C */

// [A] NOTE: the original inlines this three times (body, head and the head's neck tilt).
// The rotation matrix from the angles a (y axis), b and c; every product is rounded.
static void PedAngleMatrix(IMATRIX *m, int a, int b, int c)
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
static IMATRIX *PedDirMatrix(PEDESTRIAN *pPed, IMATRIX *m)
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

// [A] psx-pc: the PC drawing of DrawCiv (docs/psx_pc_render.md, wave 2 package A).
// The bones in the view space of the PC drawing (inv_camera_matrix_f, no PSX aspect), beside
// scratchpad.ped.depth (the same indices).
#define PED_MAX_PROJECTED	32		/* scratchpad.ped.screen / depth hold 32 */
static VECTOR4 ped_view[PED_MAX_PROJECTED];

// [A]
// gte_SetRotMatrix(m) + gte_ldv0(v) + gte_rtv0 + gte_stlvnl(out) of the drawing: out = m * v >> 12
// (MAC1..3), without loading the step's GTE.
static void Ped_RotV0(const IMATRIX *m, const SVECTOR *v, IVECTOR *out)
{
	int i;
	long long mac[3];

	for (i = 0; i < 3; i++)
		mac[i] = ((long long)m->m[i][0] * v->vx + (long long)m->m[i][1] * v->vy + (long long)m->m[i][2] * v->vz) >> 12;

	out->vx = (int)mac[0];
	out->vy = (int)mac[1];
	out->vz = (int)mac[2];
}

// [A]
// The x scale of the PSX screen (the aspect matrix: 512 pixels for the 320 of the PC view space).
static float Ped_AspectX(void)
{
	return (float)aspect.m[0][0] / 4096.0f;
}

// [A]
// A bone into the view space of the PC drawing (CurrentRotationMatrix: the pedestrian's rotation
// times the camera, pos: the pedestrian relative to the camera in view space) and its screen z as
// the GTE gives it (0..65535), for the PSX detail and near tests, the part scale and the OT index.
static void Ped_Project(const SVECTOR *bone, const VECTOR4 *pos, VECTOR4 *view, int *depth)
{
	float z;

	view->vx = (float)bone->vx;
	view->vy = (float)bone->vy;
	view->vz = (float)bone->vz;
	view->vw = 0.0f;

	MatrixRotate(view);

	view->vx += pos->vx;
	view->vy += pos->vy;
	view->vz += pos->vz;

	z = view->vz;

	if (z < 0.0f)
		z = 0.0f;
	else if (z > 65535.0f)
		z = 65535.0f;

	*depth = (int)z;
}

// [A]
// The PSX screen xy of a view space point relative to the screen centre, in float (the GTE's
// limit of the division near the eye kept), for the part angles.
static void Ped_Screen(const VECTOR4 *p, float *sx, float *sy)
{
	float h = (float)scr_z;
	float q;

	if (p->vz * 2.0f > h)
		q = h / p->vz;
	else
		q = 131071.0f / 65536.0f;

	*sx = p->vx * Ped_AspectX() * q;
	*sy = p->vy * q;

	if (*sx < -2048.0f) *sx = -2048.0f; else if (*sx > 2047.0f) *sx = 2047.0f;
	if (*sy < -2048.0f) *sy = -2048.0f; else if (*sy > 2047.0f) *sy = 2047.0f;
}

// [A]
// A corner: e offset by (ox, oy) PSX screen pixels, turned into view x / y at the depth of e.
static void Ped_Corner(VECTOR4 *out, const VECTOR4 *e, float ox, float oy)
{
	float k = e->vz / (float)scr_z;

	out->vx = e->vx + ox * k / Ped_AspectX();
	out->vy = e->vy + oy * k;
	out->vz = e->vz;
	out->vw = 0.0f;
}

// [0x5DBDC] [D] [A]
// NOTE: [A] psx-pc: the PC drawing. The body transform is the float one of the PC drawing (the
// pedestrian's matrix PedDirMatrix as a rotation into the world times inv_camera_matrix_f, its
// position relative to the camera in view space) in place of ISetRotMatrix / IMatrixRotate /
// MulMatrix0 / gte_ldtr, which load the step's GTE; the bones are turned into view space
// (Ped_Project: ped_view, and the screen z into scratchpad.ped.depth for the detail and near tests,
// the scale and the OT index). Each part is a quad drawn by polydraw.c DrawPsxViewPoly (the PC
// projection and near / far clip): its two ends in view space, pushed out along the bone by the
// PSX fractions (adj), and the PSX's screen space half-width (from partScale and the part angle)
// turned into view x / y at the depth of each end (size * z / scr_z, x through the PSX aspect).
// The part angle comes from the float projection of the bones (sub-pixel). The head is drawn by
// object.c DrawObject (the PC draws the pedestrian parts with it) with the head matrix as a float
// rotation and the head position in view space (the PC frustum, FrustrumCheckFar, leaves it out
// or clips it) in place of RenderModel; RenderModel's writes to the game globals are kept
// (gTempCarUVPtr steps once per polygon, transparent = 0; gCarPalette is 0 here: draw.c sets it
// only around DrawCar). The head bone is turned by Ped_RotV0 (the integer rtv0) as the PSX did.
// Dropped: scratchpad.ped.screen (nothing but this drawing read it), the packed screen words (a
// negative x borrowing one from y), the 16.16 integer corner arithmetic (and its overflow of
// offX / offY close to the camera), the OT index (the PC drawing has the depth buffer).
// NOTE: psx-pc: all bones are projected before the parts; the PSX projects three per part, one
// batch ahead, so a part could only use bones up to 3 * part index + 2 (a later one would read
// the previous pedestrian's values). The part lists are assumed not to do that.
// NOTE: [A] psx-pc: in the rear view mirror (poly_mirror_view, DrawMirrorPedestrians) no round
// shadow is added (the effects list of the frame is drawn already).
// NOTE: [A] psx-pc: all the parts and the head model up to DETAIL_DISTANCE, as the PC; the PSX had
// the head model up to a quarter of switch_detail_distance, a sprite from there.
void DrawCiv(PEDESTRIAN *pPed, int index)
{
	int frame, numBones, numProjected, partIndex;
	int partScale, spriteScale;
	int count;
	int i;
	unsigned char *motion;
	unsigned int *frameA, *frameB;
	unsigned int a, b;
	SVECTOR *bone;
	PED_PART **parts;
	PED_PART *part, *headPart;
	IMATRIX bodyRotation, headRotation;
	IMATRIX *rotation;
	IVECTOR relativePos, position, headOrigin;
	SVECTOR *headBone, *neckBone;
	CVECTOR colour;
	MODEL *headModel;
	MATRIX bodyMat, drawMat, headMat;
	VECTOR4 pedPos, headPos, headWorld;
	char headClip;

	relativePos.vx = pPed->position.vx - camera_position.vx;
	relativePos.vy = pPed->position.vy - camera_position.vy;
	relativePos.vz = pPed->position.vz - camera_position.vz;

	position.vx = relativePos.vx;
	position.vy = relativePos.vy - PED_SHADOW_Y;
	position.vz = relativePos.vz;

	if (gNight == 0 && (pPed->flags & PED_FLAG_KNOCKED) == 0 && !poly_mirror_view)
	{
		int phase;

		colour = ped_shadow_colour;
		phase = 2 * (pPed->frame1 & 0xF);
		RoundShadow(&position, &colour, phase < 16 ? phase + PED_SHADOW_SIZE : PED_SHADOW_SIZE + 32 - phase);
	}

	rotation = PedDirMatrix(pPed, &bodyRotation);

	/* [A] psx-pc: the PC drawing transform */
	pedPos.vx = (float)relativePos.vx;
	pedPos.vy = (float)relativePos.vy;
	pedPos.vz = (float)relativePos.vz;
	pedPos.vw = 0.0f;

	CurrentRotationMatrix = &inv_camera_matrix_f;
	MatrixRotate(&pedPos);

	PsxToFloatMatrix(rotation, &bodyMat);
	MulMatrix(&bodyMat, &inv_camera_matrix_f, &drawMat);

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

	// project the bones (rtpt: three at a time, so up to a multiple of three)
	numProjected = (numBones + 2) / 3 * 3;

	if (numProjected < 3)
		numProjected = 3;

	if (numProjected > PED_MAX_PROJECTED)
		numProjected = PED_MAX_PROJECTED;

	CurrentRotationMatrix = &drawMat;

	for (i = 0; i < numProjected; i++)
		Ped_Project(&scratchpad.ped.bones[i], &pedPos, &ped_view[i], &scratchpad.ped.depth[i]);

	CurrentRotationMatrix = &inv_camera_matrix_f;

	parts = pPed->parts;
	part = *parts++;

	// gte_stsz after the first rtpt: SZ3, the depth of bone 2
	partScale = (scr_z << 12) / (scratchpad.ped.depth[2] + (scr_z >> 2));

	if (pPed->flags & PED_FLAG_BIG)
		partScale = (partScale * 5) >> 2;

	headPart = NULL;
	partIndex = 0;

	while (part != NULL)
	{
		// far away the head, the upper arm and both thighs are left out
		if (scratchpad.ped.depth[0] < DETAIL_DISTANCE ||
			(partIndex != 0 && partIndex != 3 && partIndex != 8 && partIndex != 11))
		{
			if (part->model == NULL || DETAIL_DISTANCE < scratchpad.ped.depth[0])
			{
				TEXTURE_DETAILS *texture;
				unsigned int clut, tpage, uv0, uv1, uv2, uv3;
				unsigned int uv[4];
				int pal;
				int dx, dy, depth0;
				int angle, nearShift, farShift, width;
				float sx0, sy0, sx1, sy1;
				float ox, oy, en, ef;
				const VECTOR4 *p0, *p1;
				VECTOR4 e0, e1;
				VECTOR4 q[4];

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

				p0 = &ped_view[part->vertex0 < PED_MAX_PROJECTED ? part->vertex0 : 0];
				p1 = &ped_view[part->vertex1 < PED_MAX_PROJECTED ? part->vertex1 : 0];

				depth0 = scratchpad.ped.depth[part->vertex0];

				if (depth0 < PED_NEAR_DEPTH)
					return;

				// the bone on the screen, 16.16 as the PSX words (x0 - x1, y0 - y1)
				Ped_Screen(p0, &sx0, &sy0);
				Ped_Screen(p1, &sx1, &sy1);
				dx = (int)((sx0 - sx1) * 65536.0f);
				dy = (int)((sy0 - sy1) * 65536.0f);

				angle = -ratan2(dx, dy);

				nearShift = part->adj & 0xF;
				farShift = part->adj >> 4;

				spriteScale = partScale;

				if (partIndex == PED_PART_HEAD)
				{
					int texOffset;

					// NOTE: the original uses the texture offset as the sprite angle too
					texOffset = ((camera_angle.vy + pPed->head_rot + 2048) & 0xFFF) >> PED_HEAD_TEX_SHIFT;
					angle = texOffset;

					uv0 = (*(u_short *)&texture->coords.u0 | clut) + texOffset;
					uv1 = (*(u_short *)&texture->coords.u1 | tpage) + texOffset;
					uv2 = *(u_short *)&texture->coords.u2 + texOffset;
					uv3 = *(u_short *)&texture->coords.u3 + texOffset;
				}
				else
				{
					if (partIndex == PED_PART_CHEST)
						spriteScale += RCOS(2 * (pPed->dir.vy + camera_angle.vy)) >> 6;

					uv0 = *(u_short *)&texture->coords.u0 | clut;
					uv1 = *(u_short *)&texture->coords.u1 | tpage;
					uv2 = *(u_short *)&texture->coords.u2;
					uv3 = *(u_short *)&texture->coords.u3;
				}

				width = part->dimensions & 0x3F;

				// the half-width in screen pixels: (offY >> 9) and (offX >> 8) of the 16.16 words,
				// offY = spriteScale * 3 * cos * width, offX = spriteScale * sin * width
				ox = (float)spriteScale * 3.0f * (float)RCOS(angle) * (float)width / 33554432.0f;
				oy = (float)spriteScale * (float)RSIN(angle) * (float)width / 16777216.0f;

				// the ends pushed out along the bone: dx >> nearShift at the near end, back by
				// dx >> farShift at the far one
				en = 1.0f / (float)(1 << nearShift);
				ef = 1.0f / (float)(1 << farShift);
				e0.vx = p0->vx + (p0->vx - p1->vx) * en;
				e0.vy = p0->vy + (p0->vy - p1->vy) * en;
				e0.vz = p0->vz + (p0->vz - p1->vz) * en;
				e1.vx = p1->vx - (p0->vx - p1->vx) * ef;
				e1.vy = p1->vy - (p0->vy - p1->vy) * ef;
				e1.vz = p1->vz - (p0->vz - p1->vz) * ef;

				// the prim corners 0 1 2 3 in perimeter order (0 1 3 2)
				Ped_Corner(&q[0], &e0, ox, oy);
				Ped_Corner(&q[1], &e0, -ox, -oy);
				Ped_Corner(&q[3], &e1, ox, oy);
				Ped_Corner(&q[2], &e1, -ox, -oy);

				uv[0] = uv0;
				uv[1] = uv1;
				uv[2] = uv3;
				uv[3] = uv2;

				// the colour: the low three bytes of combointensity (setPolyFT4 sets the code byte),
				// opaque
				DrawPsxViewPoly(4, q, uv, (unsigned int)combointensity & 0xFFFFFF, (unsigned short)(uv1 >> 16), (unsigned short)(uv0 >> 16), 0);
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
	Ped_RotV0(PedDirMatrix(pPed, &headRotation), headBone, &headOrigin);

	/* [A] psx-pc: the head in the world and in the view space of the PC drawing */
	headWorld.vx = (float)(headOrigin.vx + pPed->position.vx);
	headWorld.vy = (float)(headOrigin.vy + pPed->position.vy);
	headWorld.vz = (float)(headOrigin.vz + pPed->position.vz);
	headWorld.vw = 0.0f;

	headPos.vx = (float)(headOrigin.vx + pPed->position.vx - camera_position.vx);
	headPos.vy = (float)(headOrigin.vy + pPed->position.vy - camera_position.vy);
	headPos.vz = (float)(headOrigin.vz + pPed->position.vz - camera_position.vz);
	headPos.vw = 0.0f;

	CurrentRotationMatrix = &inv_camera_matrix_f;
	MatrixRotate(&headPos);

	// the head turns to head_rot and follows the neck
	PedAngleMatrix(&headRotation, pPed->head_rot,
		(short)(pPed->dir.vz - ratan2(headBone->vx - neckBone->vx, headBone->vy - neckBone->vy)),
		(short)(pPed->dir.vx - ratan2(headBone->vz - neckBone->vz, headBone->vy - neckBone->vy)));

	*(unsigned char *)&model_draw_flag = 0;		// the low byte only

	/* [A] psx-pc: the PC drawing in place of RenderModel(headModel, &headRotation, &position, 0) */
	switch (FrustrumCheckFar(&headWorld, (float)headModel->bounding_sphere))
	{
		case 0:
			headClip = -1;
			break;
		case 2:
			headClip = 1;
			break;
		case 3:
			headClip = 2;
			break;
		default:
			headClip = 0;
			break;
	}

	if (headClip >= 0)
	{
		PsxToFloatMatrix(&headRotation, &headMat);
		DrawObject(headModel, &headMat, &headPos, headClip);
	}

	gTempCarUVPtr += headModel->num_polys;	/* RenderModel's step per polygon */
	transparent = 0;						/* RenderModel's */
#if 0
	int frame, numBones, boneIndex, partIndex;
	int partScale, spriteScale;
	int count;
	unsigned char *motion;
	unsigned int *frameA, *frameB;
	unsigned int a, b;
	SVECTOR *bone;
	PED_PART **parts;
	PED_PART *part, *headPart;
	IMATRIX bodyRotation, headRotation;
	IMATRIX *rotation;
	IVECTOR relativePos, position, headOrigin;
	SVECTOR headPosition;
	SVECTOR *headBone, *neckBone;
	CVECTOR colour;
	MODEL *headModel;

	ISetRotMatrix(&inv_camera_matrix);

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

	IMatrixRotate(&relativePos);
	gte_ldtr(relativePos.vx, relativePos.vy, relativePos.vz);

	rotation = PedDirMatrix(pPed, &bodyRotation);
	MulMatrix0(&inv_camera_matrix, rotation, &bodyRotation);
	ISetRotMatrix(&bodyRotation);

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
	ISetRotMatrix(PedDirMatrix(pPed, &headRotation));

	gte_ldv0(headBone);
	gte_rtv0();
	gte_stlvnl(&headOrigin);

	ISetRotMatrix(&inv_camera_matrix);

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

	ISetRotMatrix(&headRotation);

	*(unsigned char *)&model_draw_flag = 0;		// the low byte only
	RenderModel(headModel, &headRotation, &position, 0);
#endif
}

// [A]
// NOTE: [A] psx-pc: the pedestrians of the rear view mirror (game/mirror.c; the PC mirror called
// DisplayPedestrians): those pedest.c DrawAllPedestrians draws (active, in the PSX PVS, the PSX
// FrustrumCheck radius 300 here the PC frustum of the mirror's camera), drawn by DrawCiv; the
// globals DrawCiv writes (the scratchpad bones, gTempCarUVPtr, transparent, model_draw_flag) put
// back.
void DrawMirrorPedestrians(void)
{
	PEDESTRIAN *pPed;
	VECTOR4 w;
	int i;
	DENTUVS *save_uvs;
	int save_transparent;
	int save_flag;
	static SVECTOR save_bones[sizeof(scratchpad.ped.bones) / sizeof(SVECTOR)];
	static int save_depth[sizeof(scratchpad.ped.depth) / sizeof(scratchpad.ped.depth[0])];

	if (!gLoadedMotionCapture)
		return;

	save_uvs = gTempCarUVPtr;
	save_transparent = transparent;
	save_flag = model_draw_flag;
	memcpy(save_bones, scratchpad.ped.bones, sizeof(save_bones));
	memcpy(save_depth, scratchpad.ped.depth, sizeof(save_depth));

	for (i = 0, pPed = pedestrians; i < MAX_PEDESTRIANS; i++, pPed++)
	{
		if ((pPed->flags & PED_FLAG_ACTIVE) == 0 || !PositionVisible(&pPed->position))
			continue;

		w.vx = (float)pPed->position.vx;
		w.vy = (float)pPed->position.vy;
		w.vz = (float)pPed->position.vz;
		w.vw = 0.0f;

		if (FrustrumCheckFar(&w, PED_MIRROR_RADIUS) == 0)
			continue;

		DrawCiv(pPed, i);
	}

	gTempCarUVPtr = save_uvs;
	transparent = save_transparent;
	model_draw_flag = save_flag;
	memcpy(scratchpad.ped.bones, save_bones, sizeof(save_bones));
	memcpy(scratchpad.ped.depth, save_depth, sizeof(save_depth));

	CurrentRotationMatrix = &inv_camera_matrix_f;
}
