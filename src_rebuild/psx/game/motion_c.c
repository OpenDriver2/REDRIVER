#include "driver.h"
/* IDA folder: GAME\MOTION_C.C, addresses 0x5D89C-0x5EEB0.
   Driver 1 PSX - motion capture lump loading and pedestrian model drawing.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   NOTE: the GTE coprocessor sequences are written as the equivalent PsyQ macro
   calls (SetRotMatrix/gte_ldv3/gte_rtpt/...), which load the same Cop2
   registers as the original inline assembly. */

#include <string.h>

#include "../dr_types.h"


extern void _break(unsigned int code, unsigned int info);
extern void RoundShadow(VECTOR *pos, CVECTOR *colour, short size);

/* PsyQ GTE macros used by DrawCiv (provided by the platform layer). */

static unsigned char *motionLumpFlags;	/* NOTE: IDA name not resolved; flags per motion lump */

// [0x5D89C] [D]
char *ProcessMotionLump(char *lumpPtr, int lumpSize)
{
	int slot;
	char *dst;

	memcpy(mallocptr, lumpPtr, lumpSize);
	slot = ThisMotion;
	dst = mallocptr;
	MotionCaptureData[slot] = mallocptr;
	dst[1] = motionLumpFlags[slot];
	if ( ++ThisMotion == 8 && FrameCnt != 2019902241 )
		_break(1u, 0);
	dst = mallocptr + lumpSize;
	mallocptr += lumpSize;
	return dst;
}

// [0x5DBDC] [D]
void DrawCiv(PEDESTRIAN *pPed, int index)
{
	PEDESTRIAN *ped;
	SVECTOR *bone;
	int relX;
	int shadowPhase;
	int shadowSize;
	int yaw;
	MATRIX *rotationMatrix;
	int yawIdx, pitchIdx, rollIdx;
	int sinYaw, cosYaw, sinPitch, cosPitch, sinRoll, cosRoll;
	PEDESTRIAN *pedLoop;
	int frame;
	unsigned char *motion;
	int numBones;
	unsigned int *frameA, *frameB;
	int boneCount;
	unsigned int packed, packedA;
	PED_PART *part;
	POLY_FT4 *limb;
	PED_PART *headPart;
	int partDepth;
	int baseScale, partScale;
	int partIndex;
	unsigned int xyMask;
	int currentBone, nextBone;
	TEXTURE_DETAILS *texture;
	int vertex0, vertex1;
	int palette, clut;
	int upperPalette, lowerPalette;
	DVECTOR screen0, screen1;
	int x0Fixed, y0Fixed, x1Fixed, y1Fixed;
	int depth0, depth1;
	int dx, dy;
	int depthSum;
	int angle, dimensions, zBias, width;
	int offsetY, offsetX;
	int adjustment, shiftNear, dyNear, dyFar, dxNear, dxFar;
	int headTexOffset;
	int sinIdx;
	int spriteScale;
	DB *db;
	unsigned int otIndex;
	MODEL *headModel;
	SVECTOR *headBone, *neckBone;
	int headVariant;
	MATRIX bodyRotation;
	MATRIX headRotation;
	VECTOR relativePos, position;
	SVECTOR headPosition;
	VECTOR normal, ignored;
	CVECTOR shadowColour;
	short headOriginX = 0, headOriginY = 0, headOriginZ = 0;
	short headYawFinal, head_rot, headPitchFinal;
	int bone0Z, bone1Y, bone0Y, headTilt;
	int headRotIdx, headPitchIdx, headRollIdx;
	int sinHeadRot, cosHeadRot, sinHeadPitch, cosHeadPitch, sinHeadRoll, cosHeadRoll;
	int rotProduct0, rotProduct1, rotProduct2, rotProduct3, rotProduct4, m00;
	DVECTOR sxy[3];
	int sz, sz0, sz1, sz2;
	int i;
	int foundPalette;

	ped = pPed;
	bone = scratchpad.ped.bones;
	currentBone = 0;
	headPart = 0;
	relX = pPed->position.vx - camera_position.vx;
	relativePos.vx = relX;
	relativePos.vy = pPed->position.vy - camera_position.vy;
	relativePos.vz = pPed->position.vz - camera_position.vz;
	SetRotMatrix(&inv_camera_matrix);
	position.vy = relativePos.vy - 30;
	position.vx = relX;
	position.vz = relativePos.vz;
	if ( gNight == 0 && (pPed->flags & 0x1000) == 0 )
	{
		int phase;
		shadowColour = ped_shadow_colour;
		phase = 2 * (pPed->frame1 & 0xF);
		shadowSize = phase < 16 ? phase + 80 : 112 - phase;
		RoundShadow(&position, &shadowColour, shadowSize);
	}
	ped = pPed;
	MatrixRotate(&relativePos);
	gte_ldtr(relativePos.vx, relativePos.vy, relativePos.vz);
	if ( ped->dir.vx != 0 || ped->dir.vz != 0 )
	{
		yawIdx = 2 * (ped->dir.vy & 0xFFF);
		pitchIdx = 2 * (ped->dir.vz & 0xFFF);
		rollIdx = 2 * (ped->dir.vx & 0xFFF);
		sinYaw = rcossin_tbl[yawIdx + 1];
		cosYaw = rcossin_tbl[yawIdx];
		sinPitch = rcossin_tbl[pitchIdx + 1];
		cosPitch = rcossin_tbl[pitchIdx];
		sinRoll = rcossin_tbl[rollIdx + 1];
		cosRoll = rcossin_tbl[rollIdx];
		bodyRotation.m[1][0] = cosPitch;
		bodyRotation.m[0][2] = ((sinRoll * cosYaw + 2048) >> 12)
		                    + ((((sinYaw * cosRoll + 2048) >> 12) * cosPitch + 2048) >> 12);
		bodyRotation.m[1][1] = (sinRoll * sinPitch + 2048) >> 12;
		bodyRotation.m[0][0] = (sinYaw * sinPitch + 2048) >> 12;
		bodyRotation.m[1][2] = -((sinPitch * cosRoll + 2048) >> 12);
		bodyRotation.m[2][0] = -((cosYaw * sinPitch + 2048) >> 12);
		bodyRotation.m[0][1] = (((-sinRoll * ((sinYaw * cosPitch + 2048) >> 12) + 2048) >> 12)
		                    + ((cosRoll * cosYaw + 2048) >> 12));
		bodyRotation.m[2][1] = ((bodyRotation.m[0][2] * cosPitch + 2048) >> 12)
		                    - ((bodyRotation.m[0][0] * -((sinPitch * cosRoll + 2048) >> 12) + 2048) >> 12);
		bodyRotation.m[2][2] = ((bodyRotation.m[0][0] * bodyRotation.m[1][1] + 2048) >> 12)
		                    - ((bodyRotation.m[0][1] * cosPitch + 2048) >> 12);
		rotationMatrix = &bodyRotation;
	}
	else
	{
		yaw = ped->dir.vy;
		if ( (yaw & 0x3F) != 0 )
		{
			bodyRotation.m[1][0] = 0;
			*(int *)&bodyRotation.m[1][1] = 4096;
			bodyRotation.m[2][2] = rcossin_tbl[2 * (ped->dir.vy & 0xFFF) + 1];
			*(int *)&bodyRotation.m[0][0] = bodyRotation.m[2][2];
			bodyRotation.m[0][2] = rcossin_tbl[2 * (ped->dir.vy & 0xFFF)];
			*(int *)&bodyRotation.m[2][0] = -bodyRotation.m[0][2];
			rotationMatrix = &bodyRotation;
		}
		else
		{
			rotationMatrix = &matrixtable[(yaw & 0xFC0) >> 1];
		}
	}
	MulMatrix0(&inv_camera_matrix, rotationMatrix, &bodyRotation);
	SetRotMatrix(&bodyRotation);
	pedLoop = ped;
	frame = ped->frame1;
	motion = ped->motion;
	numBones = motion[2];
	frameA = (unsigned int *)&motion[*(unsigned char *)&motion[(frame & 0xFFFFFFFE) + 4]];
	boneCount = numBones;
	if ( (frame & 1) != 0 )
	{
		if ( frame >= 2 * (*motion - 1) )
		{
			frameB = (unsigned int *)&motion[*(unsigned char *)&motion[2]];
			boneCount = motion[2];
		}
		else
		{
			frameB = (unsigned int *)&motion[*(unsigned char *)&motion[((frame + 1) & 0xFFFFFFFE) + 4]];
		}
		for ( bone = scratchpad.ped.bones; boneCount > 0; ++bone )
		{
			SVECTOR *outZ;
			--boneCount;
			packed = *frameB++;
			packedA = *frameA++;
			outZ = (SVECTOR *)((char *)bone + 2);
			bone->vx = ((packed & 0x7FF) + (packedA & 0x7FF) - 2048) >> 1;
			outZ->vy = (((packed >> 11) & 0x3FF) + ((packedA >> 11) & 0x3FF) - 1024) >> 1;
			outZ->vz = ((packed >> 21) + (packedA >> 21) - 2048) >> 1;
		}
	}
	else
	{
		for ( bone = scratchpad.ped.bones; boneCount > 0; ++bone )
		{
			SVECTOR *outZ;
			--boneCount;
			packed = *frameA++;
			outZ = (SVECTOR *)((char *)bone + 2);
			bone->vx = (packed & 0x7FF) - 1024;
			outZ->vy = ((packed >> 11) & 0x3FF) - 512;
			outZ->vz = (packed >> 21) - 1024;
		}
	}
	gte_ldv3(&scratchpad.ped.bones[0], &scratchpad.ped.bones[1], &scratchpad.ped.bones[2]);
	gte_rtpt();
	gte_stsz(&sz);
	part = *ped->parts++;
	partDepth = scratchpad.ped.depth[0] + (scr_z >> 2);
	baseScale = (scr_z << 12) / partDepth;
	partScale = baseScale;
	if ( (pedLoop->flags & 0x4000) != 0 )
		partScale = (5 * baseScale) >> 2;
	partIndex = 0;
	if ( part != 0 )
	{
		xyMask = 0xFFFF0000;
		do
		{
			texture = part->texture;
			currentBone = currentBone;
			if ( currentBone < numBones )
			{
				gte_stsxy3(&sxy[0], &sxy[1], &sxy[2]);
				gte_stsz3(&sz0, &sz1, &sz2);
				scratchpad.ped.screen[currentBone + 0] = sxy[0];
				scratchpad.ped.screen[currentBone + 1] = sxy[1];
				scratchpad.ped.screen[currentBone + 2] = sxy[2];
				scratchpad.ped.depth[currentBone + 0] = sz0;
				scratchpad.ped.depth[currentBone + 1] = sz1;
				scratchpad.ped.depth[currentBone + 2] = sz2;
			}
			nextBone = currentBone + 3;
			if ( currentBone < numBones - 3 )
			{
				currentBone = nextBone;
				gte_ldv3(&scratchpad.ped.bones[nextBone], &scratchpad.ped.bones[nextBone + 1],
				         &scratchpad.ped.bones[nextBone + 2]);
				gte_rtpt();
			}
			vertex0 = part->vertex0;
			vertex1 = part->vertex1;
			if ( scratchpad.ped.depth[0] < switch_detail_distance
			     || partIndex != 0 && partIndex != 3 && partIndex != 8 && partIndex != 11 )
			{
				if ( part->model == 0 || (switch_detail_distance >> 2) < scratchpad.ped.depth[0] )
				{
					palette = pedLoop->pallet;
					db = current;
					screen0 = scratchpad.ped.screen[vertex0];
					screen1 = scratchpad.ped.screen[vertex1];
					x0Fixed = screen0.vx & xyMask;
					y0Fixed = screen0.vy << 16;
					x1Fixed = screen1.vx & xyMask;
					depth0 = scratchpad.ped.depth[vertex0];
					y1Fixed = screen1.vy << 16;
					if ( depth0 < 50 )
						return;
					dx = x0Fixed - x1Fixed;
					dy = y0Fixed - y1Fixed;
					depth1 = scratchpad.ped.depth[vertex1];
					angle = -ratan2(dy, dx);
					adjustment = part->adj;
					shiftNear = adjustment & 0xF;
					dyNear = dy >> shiftNear;
					adjustment >>= 4;
					dyFar = dy >> adjustment;
					dxNear = dx >> shiftNear;
					dxFar = dx >> adjustment;
					depthSum = depth0 + depth1;
					limb = (POLY_FT4 *)db->primptr;
					/* the clut: a civilian palette chosen by pedLoop->pallet (high nibble for
					   texPal 25, low nibble for the others), else the texture's own.
					   NOTE: the original reads it as a word at civ_clut + 0x254 + 20 * texture_number
					   + 4 * index; written here as the u_short element that word starts with. */
					{
						int pal = palette;
						int index = 0;
						if ( part->texPal == 25 )
							index = pal >> 4;
						else if ( part->texPal != 0 )
							index = pal & 0xF;
						if ( index != 0 )
							limb->clut = civ_clut[298 + 10 * texture->texture_number + 2 * index];
						else
							limb->clut = texture->clutid;
					}
					limb->tpage = texture->tpageid;
					*(unsigned int *)&limb->r0 = combointensity;
					/* the head texture is offset by its rotation; the u/v halfwords are added to */
					if ( partIndex == 6 )
					{
						headTexOffset = ((camera_angle.vy + pedLoop->head_rot + 2048) & 0xFFF) >> 7;
						*(unsigned short *)&limb->u0 = *(unsigned short *)&texture->coords.u0 + headTexOffset;
						*(unsigned short *)&limb->u1 = *(unsigned short *)&texture->coords.u1 + headTexOffset;
						*(unsigned short *)&limb->u2 = *(unsigned short *)&texture->coords.u2 + headTexOffset;
						*(unsigned short *)&limb->u3 = *(unsigned short *)&texture->coords.u3 + headTexOffset;
					}
					else
					{
						if ( partIndex == 7 )
							partScale += (*(&rcossin_tbl[1] + ((8 * (pedLoop->dir.vy + camera_angle.vy)) & 0x3FF8)) >> 6);
						*(unsigned short *)&limb->u0 = *(unsigned short *)&texture->coords.u0;
						*(unsigned short *)&limb->u1 = *(unsigned short *)&texture->coords.u1;
						*(unsigned short *)&limb->u2 = *(unsigned short *)&texture->coords.u2;
						*(unsigned short *)&limb->u3 = *(unsigned short *)&texture->coords.u3;
					}
					sinIdx = 2 * (angle & 0xFFF);
					dimensions = part->dimensions;
					zBias = dimensions >> 5;
					width = dimensions & 0x3F;
					offsetY = partScale * 3 * rcossin_tbl[sinIdx + 1] * width;
					offsetX = partScale * rcossin_tbl[sinIdx] * width;
					setPolyFT4(limb);
					/* NOTE: each xy is stored as one word; the packing expressions are as Hex-Rays gives them, not checked */
					*(int *)&limb->x0 = ((x0Fixed + (offsetX >> 8) + dxNear) & xyMask) + ((y0Fixed + (offsetY >> 9) + dyNear) >> 16);
					*(int *)&limb->x1 = ((x0Fixed - (offsetX >> 8) + dxNear) & xyMask) + ((y0Fixed - (offsetY >> 9) + dyNear) >> 16);
					*(int *)&limb->x2 = ((x1Fixed + (offsetX >> 8) - dxFar) & xyMask) + ((y1Fixed + (offsetY >> 9) - dyFar) >> 16);
					*(int *)&limb->x3 = ((x1Fixed - (offsetX >> 8) - dxFar) & xyMask) + ((y1Fixed - (offsetY >> 9) - dyFar) >> 16);
					otIndex = (depthSum >> 4) + zBias;
					addPrim(&db->ot[otIndex], limb);
					db->primptr += sizeof(POLY_FT4);
					goto nextPart;
				}
			}
			headPart = part;
			foundPalette = 0;
			if ( part->texPal == 25 )
			{
				upperPalette = palette >> 4;
				if ( upperPalette != 0 )
				{
					clut = civ_clut[10 * texture->texture_number + 298 + 2 * upperPalette] << 16;
					foundPalette = 1;
				}
			}
			else
			{
				lowerPalette = palette & 0xF;
				if ( part->texPal != 0 && lowerPalette != 0 )
				{
					clut = civ_clut[10 * texture->texture_number + 298 + 2 * lowerPalette] << 16;
					foundPalette = 1;
				}
			}
			if ( !foundPalette )
				clut = texture->clutid << 16;
			(void)clut;
nextPart:
			++partIndex;
			part = *ped->parts++;
		}
		while ( part != 0 );
	}
	if ( headPart == 0 )
		return;
	headModel = (MODEL *)*headPart->model;
	headBone = &scratchpad.ped.bones[headPart->vertex1];
	neckBone = &scratchpad.ped.bones[headPart->vertex0];
	headVariant = index & 3;
	if ( headVariant == 1 )
		headModel = gPed2HeadModelPtr;
	else if ( headVariant == 2 )
		headModel = gPed3HeadModelPtr;
	else if ( headVariant == 3 )
		headModel = gPed4HeadModelPtr;
	else
		headModel = gPed1HeadModelPtr;
	if ( headModel == 0 )
		headModel = gPed2HeadModelPtr;
	if ( pedLoop->dir.vx != 0 || pedLoop->dir.vz != 0 )
	{
		yawIdx = 2 * (pedLoop->dir.vy & 0xFFF);
		pitchIdx = 2 * (pedLoop->dir.vz & 0xFFF);
		rollIdx = 2 * (pedLoop->dir.vx & 0xFFF);
		sinYaw = rcossin_tbl[yawIdx + 1];
		cosYaw = rcossin_tbl[yawIdx];
		sinPitch = rcossin_tbl[pitchIdx + 1];
		cosPitch = rcossin_tbl[pitchIdx];
		sinRoll = rcossin_tbl[rollIdx + 1];
		cosRoll = rcossin_tbl[rollIdx];
		headRotation.m[1][1] = (sinRoll * sinPitch + 2048) >> 12;
		headRotation.m[1][0] = cosPitch;
		headRotation.m[0][2] = ((sinRoll * cosYaw + 2048) >> 12)
		                    + ((((sinYaw * cosRoll + 2048) >> 12) * cosPitch + 2048) >> 12);
		headRotation.m[0][0] = (sinYaw * sinPitch + 2048) >> 12;
		headRotation.m[1][2] = -((sinPitch * cosRoll + 2048) >> 12);
		headRotation.m[2][0] = -((cosYaw * sinPitch + 2048) >> 12);
		headRotation.m[0][1] = (((-sinRoll * ((sinYaw * cosPitch + 2048) >> 12) + 2048) >> 12)
		                    + ((cosRoll * cosYaw + 2048) >> 12));
		headRotation.m[2][1] = ((headRotation.m[0][2] * cosPitch + 2048) >> 12)
		                    - ((headRotation.m[0][0] * -((sinPitch * cosRoll + 2048) >> 12) + 2048) >> 12);
		headRotation.m[2][2] = ((headRotation.m[0][0] * headRotation.m[1][1] + 2048) >> 12)
		                    - ((headRotation.m[0][1] * cosPitch + 2048) >> 12);
		SetRotMatrix(&headRotation);
	}
	else
	{
		yaw = pedLoop->dir.vy;
		if ( (yaw & 0x3F) != 0 )
		{
			headRotation.m[1][0] = 0;
			*(int *)&headRotation.m[1][1] = 4096;
			headRotation.m[2][2] = rcossin_tbl[2 * (pedLoop->dir.vy & 0xFFF) + 1];
			*(int *)&headRotation.m[0][0] = headRotation.m[2][2];
			headRotation.m[0][2] = rcossin_tbl[2 * (pedLoop->dir.vy & 0xFFF)];
			*(int *)&headRotation.m[2][0] = -headRotation.m[0][2];
			SetRotMatrix(&headRotation);
		}
		else
		{
			SetRotMatrix(&matrixtable[(yaw & 0xFC0) >> 1]);
		}
	}
	gte_ldv0(headBone);
	gte_rtv0();
	gte_stlvnl(&normal);
	/* NOTE: the decompiler never shows headOriginX/Y/Z being assigned; the
	   three words are the low halves of the normal vector produced here. */
	headOriginX = normal.vx;
	headOriginY = normal.vy;
	headOriginZ = normal.vz;
	SetRotMatrix(&inv_camera_matrix);
	headPosition.vx = headOriginX + (short)pedLoop->position.vx - (short)camera_position.vx;
	headPosition.vy = headOriginY + (short)pedLoop->position.vy - (short)camera_position.vy;
	headPosition.vz = headOriginZ + (short)pedLoop->position.vz - (short)camera_position.vz;
	gte_ldv0(&headPosition);
	gte_rtv0();
	gte_stlvnl(&ignored);
	bone0Z = neckBone->vz;
	bone1Y = headBone->vy;
	bone0Y = neckBone->vy;
	headYawFinal = pedLoop->dir.vx - ratan2(headBone->vz - bone0Z, bone1Y - bone0Y);
	head_rot = pedLoop->head_rot;
	headTilt = ratan2(headBone->vx - neckBone->vx, headBone->vy - neckBone->vy);
	headRotIdx = 2 * (head_rot & 0xFFF);
	headPitchFinal = pedLoop->dir.vz - headTilt;
	headPitchIdx = 2 * (headPitchFinal & 0xFFF);
	sinHeadRot = rcossin_tbl[headRotIdx + 1];
	cosHeadPitch = rcossin_tbl[headPitchIdx];
	sinHeadPitch = rcossin_tbl[headPitchIdx + 1];
	headRollIdx = 2 * (headYawFinal & 0xFFF);
	sinHeadRoll = rcossin_tbl[headRollIdx + 1];
	cosHeadRot = rcossin_tbl[headRotIdx];
	cosHeadRoll = rcossin_tbl[headRollIdx];
	rotProduct0 = sinHeadRot * sinHeadPitch;
	rotProduct1 = -sinHeadRoll * ((sinHeadRot * cosHeadPitch + 2048) >> 12);
	rotProduct2 = cosHeadRoll * cosHeadRot;
	rotProduct3 = ((sinHeadRot * cosHeadRoll + 2048) >> 12) * cosHeadPitch;
	rotProduct4 = sinHeadPitch * cosHeadRoll;
	m00 = (rotProduct0 + 2048) >> 12;
	headRotation.m[1][0] = cosHeadPitch;
	headRotation.m[1][1] = (sinHeadRoll * sinHeadPitch + 2048) >> 12;
	headRotation.m[0][2] = ((sinHeadRoll * cosHeadRot + 2048) >> 12) + ((rotProduct3 + 2048) >> 12);
	headRotation.m[0][0] = m00;
	headRotation.m[1][2] = -((rotProduct4 + 2048) >> 12);
	headRotation.m[2][0] = -((cosHeadRot * sinHeadPitch + 2048) >> 12);
	headRotation.m[0][1] = ((rotProduct1 + 2048) >> 12) + ((rotProduct2 + 2048) >> 12);
	headRotation.m[2][1] = ((headRotation.m[0][2] * cosHeadPitch + 2048) >> 12)
	                    - ((m00 * -((rotProduct4 + 2048) >> 12) + 2048) >> 12);
	headRotation.m[2][2] = ((m00 * headRotation.m[1][1] + 2048) >> 12)
	                    - ((headRotation.m[0][1] * cosHeadPitch + 2048) >> 12);
	SetRotMatrix(&headRotation);
	((unsigned char *)&model_draw_flag)[0] = 0;
	RenderModel(headModel, &headRotation, &position, 0);
	(void)i;
}
