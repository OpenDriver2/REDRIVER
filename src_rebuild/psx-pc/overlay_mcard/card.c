#include "driver.h"
/* Driver 1 PSX memory-card overlay - file/directory I/O and screen primitives.
   IDA folder: MCARD/CARD.C, addresses 0xE7B2C-0xEC8D4.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct MCARD_ICON_TIM MCARD_ICON_TIM;

struct MCARD_ICON_TIM
{
  unsigned int id;
  unsigned int flag;
  unsigned int clutLen;
  short clutX;
  short clutY;
  short clutW;
  short clutH;
  unsigned short clut[16];
  unsigned int pixLen;
  short pixX;
  short pixY;
  short pixW;
  short pixH;
  unsigned char pixels[128];
};
DR_SIZE(MCARD_ICON_TIM, 192);
/* ---- end of IDB types ---- */

/* the 512 byte header at the start of a memory-card file */
typedef struct CARD_HEADER
{
	char Magic[2], Type, BlockEntry;
	char Title[64], reserve[28], Clut[32];
	char Icon[3][128];
} CARD_HEADER;

/* 0xED540..0xED780: save icons */
static MCARD_ICON_TIM ReplayIconTim =
{
	0x10, 0x8, 0x2C, 0, 0, 16, 1,
	{ 0x421, 0x216, 0x2109, 0x371B, 0xC8, 0x190, 0x7BFE, 0xC63,
	  0x4E73, 0x318C, 0x6739, 0x27A, 0x39EF, 0x14C6, 0x433C, 0x442 },
	0x8C, 0, 0, 4, 16,
	{
		0xBB, 0xBB, 0xBB, 0xBB, 0x1B, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0x1B, 0xBB, 0xBB, 0x3B, 0xA6, 0xBC,
		0xBB, 0xB1, 0xBB, 0xBB, 0x63, 0x8A, 0x00, 0xB4, 0xBB, 0xBB, 0xEB, 0xA6, 0x7C, 0x47, 0xB5, 0xB1,
		0xBB, 0x63, 0x9A, 0x72, 0x54, 0xB1, 0x11, 0xB5, 0x6B, 0x7C, 0x40, 0x15, 0x1B, 0x45, 0x00, 0xB0,
		0x0B, 0x54, 0x51, 0x04, 0x40, 0x6C, 0x29, 0xB6, 0x9B, 0x87, 0x26, 0x6C, 0x79, 0x86, 0x8F, 0xB9,
		0x6B, 0x67, 0x09, 0x86, 0x77, 0x07, 0x00, 0xB0, 0x0B, 0x07, 0xD0, 0x27, 0x7F, 0x0D, 0x00, 0xB0,
		0x0B, 0x07, 0x00, 0x20, 0x22, 0xD2, 0xDD, 0xB2, 0x0B, 0x2D, 0xD2, 0x22, 0x70, 0x0D, 0x77, 0xB0,
		0x0B, 0xDD, 0x0D, 0xD0, 0xF0, 0x0D, 0xDF, 0xB0, 0x0B, 0x2D, 0x7D, 0xD0, 0x47, 0x54, 0x15, 0xB1,
		0x0B, 0x40, 0x54, 0x15, 0xB1, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB, 0xBB,
	}
};

static MCARD_ICON_TIM GameIconTim =
{
	0x10, 0x8, 0x2C, 0, 0, 16, 1,
	{ 0x421, 0x1E13, 0x12C, 0x6759, 0x4631, 0xC84, 0xD8F, 0x27A,
	  0x7BFF, 0x56D5, 0x318C, 0x739C, 0x18E7, 0x39CE, 0xA36, 0x442 },
	0x8C, 0, 0, 4, 16,
	{
		0x27, 0x00, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x72, 0xF7, 0x40, 0x38, 0xA4, 0xAA, 0xAA, 0x0C, 0x75,
		0xF7, 0xB0, 0x88, 0x88, 0x88, 0x43, 0xFD, 0x75, 0xF7, 0xBC, 0x88, 0x88, 0x88, 0x93, 0x04, 0x7F,
		0x07, 0xBD, 0x99, 0xB3, 0x93, 0xAD, 0x0C, 0x70, 0x57, 0x49, 0xF0, 0xC5, 0x0C, 0x00, 0x5F, 0x75,
		0xC7, 0x9B, 0x05, 0xD0, 0x0A, 0x00, 0x50, 0x7C, 0x17, 0x83, 0x9B, 0xB3, 0xA9, 0xA4, 0xCD, 0x76,
		0x77, 0x89, 0x8B, 0x88, 0xA9, 0x33, 0xC4, 0x7E, 0x77, 0x84, 0xB8, 0x8B, 0xC9, 0xDA, 0x2C, 0x77,
		0x77, 0xB6, 0x88, 0xDB, 0xF5, 0x5C, 0xE0, 0x77, 0x77, 0x3E, 0x88, 0x98, 0x5A, 0x05, 0x7C, 0x77,
		0x77, 0x41, 0x99, 0xAA, 0x0C, 0x00, 0x75, 0x77, 0x26, 0xD0, 0x4C, 0xCA, 0x05, 0x05, 0xF0, 0x77,
		0x0F, 0x4F, 0xCD, 0x98, 0xFA, 0x0F, 0xF5, 0x7F, 0x00, 0x40, 0xA3, 0xAC, 0x0A, 0x00, 0x00, 0x20,
	}
};

static MCARD_ICON_TIM ScoresIconTim =
{
	0x10, 0x8, 0x2C, 0, 0, 16, 1,
	{ 0xC9, 0x69A, 0x7FFF, 0x12FD, 0x1B2, 0x331D, 0x216, 0x170,
	  0x6DE, 0x173F, 0x12C, 0x259, 0x1F4, 0x16BB, 0x273E, 0x22FC },
	0x8C, 0, 0, 4, 16,
	{
		0x22, 0x42, 0xCC, 0x66, 0xBB, 0x8B, 0x2D, 0x22, 0x72, 0x77, 0xC7, 0xB6, 0x1B, 0x91, 0xFF, 0x2F,
		0x27, 0x72, 0xC4, 0xB6, 0x8B, 0x99, 0x2E, 0xE2, 0x27, 0x72, 0xC4, 0xBC, 0x31, 0xE3, 0x25, 0xE2,
		0xA7, 0xAA, 0xC4, 0xB6, 0xD1, 0xEF, 0xE5, 0xF5, 0x22, 0xA2, 0x77, 0xBC, 0xD1, 0xEF, 0x25, 0x22,
		0x22, 0x02, 0x47, 0xBC, 0xDB, 0x5F, 0x25, 0x22, 0x22, 0x02, 0x7A, 0xBC, 0xD1, 0x5F, 0x25, 0x22,
		0x22, 0x00, 0x7A, 0x64, 0xDB, 0x5F, 0x5E, 0x22, 0x22, 0x02, 0xAA, 0x67, 0xD1, 0x5F, 0x25, 0x22,
		0x22, 0x22, 0xA0, 0x64, 0xF1, 0x5E, 0x22, 0x22, 0x22, 0x22, 0xA2, 0xC7, 0xF1, 0x25, 0x22, 0x22,
		0x22, 0x22, 0x22, 0x67, 0xF1, 0x22, 0x22, 0x22, 0x22, 0x22, 0x22, 0xC2, 0x24, 0x22, 0x22, 0x22,
		0x22, 0x22, 0x22, 0x64, 0xF1, 0x22, 0x22, 0x22, 0x22, 0x22, 0x72, 0x64, 0xD1, 0x2F, 0x22, 0x22,
	}
};

int CardFrameCount = 0;	/* 0xED780 */
int gMemCardBootCheck = 0;	/* 0xED7D0 */
/* NOTE: {SJIS base, ASCII base} for 0-9, A-Z, a-z. */
static unsigned short SjisRangeTable[3][2] =
{
	{ 33359, 48 }, { 33376, 65 }, { 33409, 97 },
};
/* NOTE: {SJIS 0x81xx code, ASCII} punctuation pairs. */
static unsigned short SjisPunctTable[33][2] =
{
	{ 33088, 32 }, { 33097, 33 }, { 33128, 34 }, { 33172, 35 }, { 33168, 36 },
	{ 33171, 37 }, { 33173, 38 }, { 33126, 39 }, { 33129, 40 }, { 33130, 41 },
	{ 33174, 42 }, { 33147, 43 }, { 33091, 44 }, { 33148, 45 }, { 33092, 46 },
	{ 33118, 47 }, { 33094, 58 }, { 33095, 59 }, { 33137, 60 }, { 33153, 61 },
	{ 33138, 62 }, { 33096, 63 }, { 33175, 64 }, { 33133, 91 }, { 33167, 92 },
	{ 33134, 93 }, { 33103, 94 }, { 33105, 95 }, { 33125, 96 }, { 33135, 123 },
	{ 33122, 124 }, { 33136, 125 }, { 33104, 126 },
};
unsigned int *CardDataPtr = (unsigned int *)0x10C600;
int gMemCardDirResult = 0;

/* 0xEF8D0..0xEF9A0; CardHeader at 0xEFA00 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_FT4 MemCardPolyA[2];
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_FT4 MemCardPolyB[2];
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_F4 MemCardBox1;
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_F4 MemCardBox2;
#endif
static CARD_HEADER CardHeader;


// [0xE7B2C] [D]
// NOTE: the `CardSlots[v7 / 0x404]` / `CardSlots + 68*block + v7` expressions
// in the decompilation are one MCARD_SLOT (0x404 bytes) plus one MCARD_FILE
// (68 bytes); rewritten with typed pointers.
void ReadCardDirectory(int card)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int block;
	int timeout;
	int i;
	MCARD_SLOT *slot;
	int files;
	DIRENTRY dir[15];
	int cmds;
	int rslt;
	int numBlocks;
	int size;
	int file_index;

	block = 0;
	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		--timeout;
	}
	while ( MemCardSync(0, &cmds, &rslt) == 0 && timeout != -1 );
	ClearCardSlot(card);
	if ( MemCardGetDirentry(16 * card, "*", dir, &files, 0, 15) != 0 || files >= 0x10 )
	{
		CardSlots[card].status = 8;
		CardSlots[card].message = "MEMORY CARD\ninvalid";
		return;
	}
	i = 0;
	slot = &CardSlots[card];
	slot->status = 2;
	slot->freeBlocks = 15;
	slot->message = "READING\nMEMORY CARD";
	file_index = 0;
	if ( files > 0 )
	{
		for ( ;; )
		{
			if ( CardWasRemoved(card, 1) != 0 )
				return;	/* the slot was cleared, no status message */
			numBlocks = dir[file_index].size / 0x2000 + ((dir[file_index].size & 0x1FFF) != 0);
			strcpy(slot->blocks[block].filename, dir[file_index].name);
			size = dir[file_index].size;
			slot->blocks[block].first = block;
			slot->blocks[block].numBlocks = numBlocks;
			slot->blocks[block].size = size;
			if ( strncmp(dir[file_index].name, "BASLUS-00842", 12) != 0 )
				slot->blocks[block].flags = 1;
			else
				slot->blocks[block].flags = 3;
			if ( ReadCardFile(card, dir[file_index].name, &CardHeader, 512) == 0 )
			{
				ClearCardSlot(card);
				CardSlots[card].status = 8;
				CardSlots[card].message = "MEMORY CARD\ninvalid";
				return;
			}
			slot->blocks[block].iconFrames = CardHeader.Type & 3;
			SjisToAscii((unsigned char *)CardHeader.Title, slot->blocks[block].title);
			LoadCardIcon((u_long *)CardHeader.Icon, (u_long *)CardHeader.Clut, card, block);
			if ( numBlocks > 1 )
			{
				int j = 1;
				int next = block + 1;
				while ( j < numBlocks )
				{
					slot->blocks[next] = slot->blocks[block];
					LoadCardIcon((u_long *)CardHeader.Icon, (u_long *)CardHeader.Clut, card, next);
					++j;
					++next;
				}
			}
			block += numBlocks;
			slot->freeBlocks -= numBlocks;
			for ( timeout = 0; timeout < 2; ++timeout )
			{
				UpdateCardHighlight();
				DrawCardScreen();
				CardFlipBuffers();
			}
			++i;
			++file_index;
			if ( i >= files )
				break;
		}
	}
	/* the save modes (3..6) report a full card or too few free blocks */
	if ( (unsigned int)(CardMode - 3) >= 4 )
		slot->message = 0;
	else if ( slot->freeBlocks != 0 )
	{
		if ( slot->freeBlocks >= CardBlocksNeeded )
			slot->message = 0;
		else
			slot->message = " Insufficient \n Free \n Blocks";
	}
	else
	{
		slot->message = "MEMORY CARD\nis full";
	}
#endif
}

// [0xE7F5C] [D]
int ReadCardFile(int card, char *filename, void *buffer, int size)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int timeout;
	int cmds;
	int rslt;
	int result;
	int syncRes;

	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		if ( MemCardSync(0, &cmds, &rslt) != 0 )
			break;
		--timeout;
	}
	while ( timeout != -1 );
	if ( MemCardReadFile(16 * card, filename, buffer, 0, size) != 1 )
		goto failed;
	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		syncRes = MemCardSync(0, &cmds, &rslt);
		result = 1;
		if ( syncRes != 0 )
			break;
		--timeout;
	}
	while ( timeout != -1 );
	if ( syncRes != 1 )
	{
failed:
		ShowCardMessage("Load Failed \n Press X To Continue", 2);
		return 0;
	}
	return result;
#endif
	return 0;
}

// [0xE806C] [D]
// NOTE: the two aligned/unaligned pixel-copy loops of the decompilation are
// compiler memcpy expansions; one typed copy is used here.
int WriteCardFile(int card, char *filename, unsigned char *title, unsigned char *data, int size)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int timeout;
	int syncRes;
	int numBlocks;
	char *msg;
	MCARD_ICON_TIM *icon;
	int i;
	int cmds;
	int rslt;
	unsigned int *dst;
	unsigned int *src;
	int result;

	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		if ( MemCardSync(0, &cmds, &rslt) != 0 )
			break;
		--timeout;
	}
	while ( timeout != -1 );
	CardSlots[card].dirty = 1;
	numBlocks = (size + 512 + 0x1FFF) >> 13;
	if ( MemCardCreateFile(16 * card, filename, numBlocks) != 0 )
		goto save_failed;
	if ( CardWasRemoved(card, 1) != 0 )
		goto card_removed;
	memset(&CardHeader, 0, sizeof(CardHeader));
	CardHeader.Magic[0] = 'S';
	CardHeader.Magic[1] = 'C';
	CardHeader.Type = 17;
	CardHeader.BlockEntry = numBlocks;
	AsciiToSjis(title, CardHeader.Title);
	if ( CardMode == 4 )
		icon = &ReplayIconTim;
	else if ( CardMode == 3 )
		icon = &GameIconTim;
	else
		icon = &ScoresIconTim;
	memcpy(CardHeader.Clut, icon->clut, sizeof(CardHeader.Clut));
	memcpy(CardHeader.Icon[0], icon->pixels, 128);
	if ( MemCardWriteFile(16 * card, filename, (unsigned int *)&CardHeader, 0, 512) != 1 )
		goto save_failed;
	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		syncRes = MemCardSync(0, &cmds, &rslt);
		if ( syncRes != 0 )
			break;
		--timeout;
	}
	while ( timeout != -1 );
	if ( syncRes != 1 )
		goto save_failed;
	if ( CardWasRemoved(card, 1) != 0 )
		goto card_removed;
	if ( CardMode == 3 || CardMode == 6 )
	{
		dst = CardDataPtr;
		src = (unsigned int *)data;
		for ( i = 0; i < 376; ++i )
			dst[i] = src[i];
		dst[376] = src[376];
	}
	else
	{
		int n = 16 * card;
		if ( CardMode == 4 )
		{
			/* bytes 0..2 of gReplaySettings (sb): level, game type, mission */
			gReplaySettings = (gReplaySettings & 0xFF000000)
				| (unsigned char)GameLevel
				| ((unsigned char)GameType << 8)
				| ((unsigned char)gCurrentMissionNumber << 16);
			gReplayCheats = (gReplayCheats & 0xFFFFFFF0)
				| (gCheatFlags.RearWheelSteer & 1)
				| ((2 * (gCheatFlags.MiniCars & 1)) & 3)
				| ((4 * (gCheatFlags.Stilts & 1)) & 0xF7)
				| (8 * (gCheatFlags.Australia & 1));
			gReplaySettings = (gReplaySettings & 0xFFFFFF)
				| ((gDoInterview & 1) << 24)
				| ((gDoTraining & 1) << 25)
				| ((gTrainingMode & 3) << 26)
				| ((gDifficulty & 3) << 28)
				| ((gInvincibleCar & 1) << 30)
				| (gPlayerImmune << 31);
			CardDataPtr[0] = gReplaySettings;
			CardDataPtr[1] = gReplayCheats;
			{
				/* the replay follows byte by byte (lbu/sb); data is restored afterwards */
				unsigned char *out = (unsigned char *)(CardDataPtr + 2);
				for ( i = 0; i < 13380; ++i )
					out[i] = data[i];
			}
		}
	}
	if ( MemCardWriteFile(16 * card, filename, CardDataPtr, 512, size) != 1 )
		goto save_failed;
	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		syncRes = MemCardSync(0, &cmds, &rslt);
		if ( syncRes != 0 )
			break;
		--timeout;
	}
	while ( timeout != -1 );
	if ( syncRes != 1 )
		goto save_failed;
	if ( CardWasRemoved(card, 1) != 0 )
		goto card_removed;
	if ( CardMode != 3 && CardMode != 6 )
	{
		result = 1;
		if ( CardMode != 4 )
			return result;
		/* replay save: read back and compare 13380 words */
		timeout = 999;
		cmds = 0;
		rslt = 0;
		do
		{
			VSync(0);
			if ( MemCardSync(0, &cmds, &rslt) != 0 )
				break;
			--timeout;
		}
		while ( timeout != -1 );
		if ( MemCardReadFile(16 * card, filename, (unsigned long *)CardVerifyReplayBuffer, 0, size) != 1 )
			goto verify_failed;
		timeout = 999;
		cmds = 0;
		rslt = 0;
		do
		{
			VSync(0);
			syncRes = MemCardSync(0, &cmds, &rslt);
			if ( syncRes != 0 )
				break;
			--timeout;
		}
		while ( timeout != -1 );
		if ( syncRes != 1 )
verify_failed:
			ShowCardMessage("Load Failed \n Press X To Continue", 2);
		/* the read-back file: 0x200 bytes of header, the replay settings, 4 bytes, the data */
		if ( (*(unsigned int *)(CardVerifyReplayBuffer + 0x200) & 0x3FFFFFF) == (gReplaySettings & 0x3FFFFFF) )
		{
			/* all 13380 bytes are compared */
			for ( i = 0; i < 13380; ++i )
			{
				if ( (unsigned char)CardVerifyReplayBuffer[0x208 + i] != data[i] )
					break;
			}
			if ( i == 13380 )
				goto verified;
		}
		msg = "Save Failed \n Press X To Continue";
		ShowCardMessage(msg, 2);
		return 1;
	}
	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		if ( MemCardSync(0, &cmds, &rslt) != 0 )
			break;
		--timeout;
	}
	while ( timeout != -1 );
	if ( MemCardReadFile(16 * card, filename, (unsigned long *)CardVerifyBuffer, 0, size) != 1 )
		goto load_failed;
	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		syncRes = MemCardSync(0, &cmds, &rslt);
		if ( syncRes != 0 )
			break;
		--timeout;
	}
	while ( timeout != -1 );
	if ( syncRes != 1 )
	{
load_failed:
		ShowCardMessage("Load Failed \n Press X To Continue", 2);
	}
	{
		unsigned char *verify = (unsigned char *)CardVerifyBuffer + 0x200;
		int mismatch = 0;
		for ( i = 0; i < 0x5E4; ++i )
		{
			if ( verify[i] != data[i] )
			{
				mismatch = 1;
				break;
			}
		}
		if ( !mismatch )
			goto verified;
	}
	msg = "Save Failed \n Press X To Continue";
	ShowCardMessage(msg, 2);
	return 1;
verified:
	ShowCardMessage("Save complete\n Press X To Continue", 1);
	return 1;
save_failed:
	ShowCardMessage("Save Failed \n Press X To Continue", 2);
	return 0;
card_removed:
	ShowCardMessage("Error:\n MEMORY CARD was removed. \nFile may be corrupt!", 2);
	return 0;
#endif
	return 0;
}

// [0xE8B80] [D]
int DeleteCardFile(int card, int block)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int timeout;
	int cmds;
	int rslt;
	int i;
	MCARD_SLOT *slot;

	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		--timeout;
	}
	while ( MemCardSync(0, &cmds, &rslt) == 0 && timeout != -1 );
	CardSlots[card].dirty = 1;
	if ( MemCardDeleteFile(16 * card, CardSlots[card].blocks[block].filename) != 0 )
	{
		ShowCardMessage("Error:\n Deletion error", 2);
		return 0;
	}
	slot = &CardSlots[card];
	if ( slot->blocks[block].numBlocks != 0 )
	{
		for ( i = 0; i < slot->blocks[block].numBlocks; ++i )
			slot->blocks[slot->blocks[block].first + i].flags = 0;
	}
	return 1;
#endif
	return 0;
}

// [0xE8CBC] [D]
int CardWasRemoved(int card, int wait)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int chan;
	int timeout;
	int cmds;
	int rslt;
	int result;
	int syncRes;
	int cmds2;
	int rslt2;

	chan = 16 * card;
	cmds2 = 0;
	rslt2 = 0;
	if ( wait != 0 )
	{
		timeout = 999;
		cmds = 0;
		rslt = 0;
		do
		{
			VSync(0);
			--timeout;
		}
		while ( MemCardSync(0, &cmds, &rslt) == 0 && timeout != -1 );
		MemCardExist(chan);
		result = MemCardSync(0, &cmds2, &rslt2);
	}
	else
	{
		result = MemCardSync(1, &cmds2, &rslt2);
	}
	syncRes = result;
	result = 0;
	if ( syncRes != 0 )
	{
		if ( syncRes > 0 )
		{
			if ( syncRes == 1 && cmds2 == 1 && rslt2 != 0 )
			{
				ClearCardSlot(card);
				return 1;
			}
		}
		else if ( syncRes == -1 )
		{
			MemCardExist(chan);
			return 0;
		}
	}
	return result;
#endif
	return 0;
}

// [0xE8DD4] [D]
void ClearCardSlot(int card)
{
	MCARD_SLOT *slot;
	int block;

	slot = &CardSlots[card];
	slot->status = 1;
	slot->freeBlocks = 0;
	slot->dirty = 0;
	slot->message = gLanguageStrings[GTXT_NoMemoryCard];
	for ( block = 0; block < 15; ++block )
	{
		snprintf(slot->blocks[block].filename, sizeof(slot->blocks[block].filename), "%s", gLanguageStrings[GTXT_Empty]);
		slot->blocks[block].first = block;
		slot->blocks[block].size = 0;
		slot->blocks[block].numBlocks = 1;
		slot->blocks[block].flags = 0;
	}
}

// [0xE8E84] [D]
void SjisToAscii(unsigned char *sjis, char *ascii)
{
	int i;
	char c;
	int code;
	int second;
	int j;
	unsigned short *pair;

	i = 0;
	do
	{
		c = '?';
		code = *sjis++;
		if ( code == 0 )
			break;
		if ( code == 130 )
		{
			second = *sjis++;
			/* unsigned range tests (sltiu) */
			if ( (unsigned int)(second - 79) >= 0xA && (unsigned int)(second - 96) >= 0x1A )
			{
				if ( (unsigned int)(second + 127) < 0x1A )
					c = second - 32;
			}
			else
			{
				c = second - 31;
			}
		}
		else if ( code == 129 )
		{
			second = *sjis++;
			j = 0;
			do
			{
				pair = SjisPunctTable[j];
				if ( second == *pair )
					c = pair[1];
				++j;
			}
			while ( j < 0x21 );
		}
		*ascii = c;
		++i;
		++ascii;
	}
	while ( i < 0x20 );
	*ascii = 0;
}

// [0xE8F68] [D]
void AsciiToSjis(unsigned char *ascii, char *sjis)
{
	char *out;
	int c;
	int i;
	int range;
	int punct;
	unsigned short value;
	unsigned char *next;

	out = sjis;
	range = 255;
	punct = 0;
	memset(sjis, 0, 32);
	for ( i = 0; i < 31; ++i )
	{
		c = *ascii++;
		if ( c == 0 )
			break;
		punct = 0;	/* reset per character; range keeps its last value */
		/* unsigned range tests (sltiu) */
		if ( (unsigned int)(c - 32) < 0x10 )
		{
			punct = 1;
		}
		else if ( (unsigned int)(c - 48) < 0xA )
		{
			range = 0;
		}
		else if ( (unsigned int)(c - 58) < 7 )
		{
			punct = 11;
		}
		else if ( (unsigned int)(c - 65) < 0x1A )
		{
			range = 1;
		}
		else if ( (unsigned int)(c - 91) < 6 )
		{
			punct = 37;
		}
		else if ( (unsigned int)(c - 97) < 0x1A )
		{
			range = 2;
		}
		else if ( (unsigned int)(c - 123) < 4 )
		{
			punct = 63;
		}
		else
		{
			*out = 0x81;
			out[1] = 0x40;
			out += 2;
			continue;
		}
		if ( punct != 0 )
			value = SjisPunctTable[c - (punct + 31)][0];
		else
			value = SjisRangeTable[range][0] + c - SjisRangeTable[range][1];
		*out = value >> 8;
		next = out + 1;
		*next = value & 0xFF;
		out = next + 1;
	}
}

// [0xEC4DC] [D]
int CalcCardChecksum(unsigned char *data, unsigned int size)
{
	unsigned int i;
	int sum;

	i = 0;
	sum = 0;
	while ( i < size )
	{
		++i;
		sum += *data++;
	}
	return sum;
}

// [0xEC89C] [D] [A]
// NOTE: [A] host build: gMemCardBootCheck is cleared at the end. It lives in the MCARD
// overlay data, so the original gets 0 back each time MCARD.BIN is reloaded; the host
// build does not reload overlay data. The swap interval CardFlipBuffers turned off for
// fast loading is turned back on here.
void CheckMemoryCards(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int frame;
	int timeout;
	int i;
	int size;
	int free1;
	int free2;
	int numCards;
	int showFull;
	int files1;
	int files2;
	int cmds;
	int rslt;
	int offset;
	TEXTURE_DETAILS info;
	DIRENTRY dir[15];

	numCards = 0;
	showFull = 0;
	gMemCardBootCheck = 1;
	SetupMemCardScreen(0);

	MPBuff[0].primtab = _primTab1;
	MPBuff[0].primptr = _primTab1;
	current = &MPBuff[0];
	MPBuff[1].primtab = _primTab2;
	MPBuff[1].primptr = _primTab2;
	MPBuff[0].ot = _OT1;
	MPBuff[1].ot = _OT2;
	last = &MPBuff[1];
	EnableDisplay();

	/* the "MEMORY CARD" title, two 256 wide halves */
	FindTextureDetail("MEM2A", &info);
	frame = 0;
	setPolyFT4(&MemCardPolyA[0]);
	setRGB0(&MemCardPolyA[0], 128, 128, 128);
	setXYWH(&MemCardPolyA[0], 0, 0, 256, info.coords.v2 - info.coords.v0 + 1);
	MemCardPolyA[0].tpage = info.tpageid;
	MemCardPolyA[0].clut = GetClut(944, 511);
	setUV4(&MemCardPolyA[0], info.coords.u0, info.coords.v0, info.coords.u1, info.coords.v1,
		info.coords.u2, info.coords.v2, info.coords.u3, info.coords.v3);

	FindTextureDetail("MEM2B", &info);
	setPolyFT4(&MemCardPolyB[0]);
	setRGB0(&MemCardPolyB[0], 128, 128, 128);
	setXYWH(&MemCardPolyB[0], 256, 0, 256, info.coords.v2 - info.coords.v0 + 1);
	MemCardPolyB[0].tpage = info.tpageid;
	MemCardPolyB[0].clut = GetClut(928, 511);
	setUV4(&MemCardPolyB[0], info.coords.u0, info.coords.v0, info.coords.u1, info.coords.v1,
		info.coords.u2, info.coords.v2, info.coords.u3, info.coords.v3);

	/* the black boxes that close over the screen at the end */
	setPolyF4(&MemCardBox1);
	setRGB0(&MemCardBox1, 0, 0, 0);
	setXY4(&MemCardBox1, 0, 0, 512, 0, 0, 25, 512, 25);
	setPolyF4(&MemCardBox2);
	setRGB0(&MemCardBox2, 0, 0, 0);
	setXY4(&MemCardBox2, 0, 216, 512, 216, 0, 256, 512, 256);

	do
	{
		ReadInput();
		if ( frame == 2 )
			SetDispMask(1);

		/* NOTE: the original always adds the [0] primitives here, not [current->id] */
		addPrim(current->ot + 12, &MemCardPolyA[0]);
		addPrim(current->ot + 12, &MemCardPolyB[0]);
		frame++;

		PrintStringCentred("Checking MEMORY CARDS", 120);
		CardFlipBuffers();
	}
	while ( frame < 52 );

	/* slot 1 */
	timeout = 999;
	MemCardStart();
	MemCardExist(0);
	ClearCardSlot(0);
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		if ( MemCardSync(0, &cmds, &rslt) != 0 )
			break;
		timeout--;
	}
	while ( timeout != -1 );

	free2 = 15;
	free1 = 15;
	gMemCardDirResult = MemCardGetDirentry(0, "*", dir, &files1, 0, 15);
	if ( gMemCardDirResult == 0 )
	{
		for ( i = 0; i < files1; i++ )
		{
			size = dir[i].size;
			if ( (size & 0x1FFF) != 0 )
				free1 = free1 - 1 - size / 0x2000;
			else
				free1 = free1 - size / 0x2000;
		}
		numCards++;
	}

	/* slot 2 */
	MemCardExist(16);
	ClearCardSlot(1);
	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		timeout--;
	}
	while ( MemCardSync(0, &cmds, &rslt) == 0 && timeout != -1 );

	gMemCardDirResult = -1;
	do
	{
		gMemCardDirResult = MemCardGetDirentry(16, "*", dir, &files2, 0, 15);
	}
	while ( gMemCardDirResult == -1 );

	if ( gMemCardDirResult == 0 )
	{
		for ( i = 0; i < files2; i++ )
		{
			size = dir[i].size;
			if ( (size & 0x1FFF) != 0 )
				free2 = free2 - 1 - size / 0x2000;
			else
				free2 = free2 - size / 0x2000;
		}
		numCards++;
	}

	if ( numCards == 1 )
	{
		if ( free1 == 0 || free2 == 0 )
		{
			while ( padd == 0 )
			{
				ReadInput();
				if ( frame == 2 )
					SetDispMask(1);

				addPrim(current->ot + 12, &MemCardPolyA[current->id]);
				addPrim(current->ot + 12, &MemCardPolyB[current->id]);

				PrintStringCentred("The MEMORY CARD is full.", 70);
				PrintStringCentred("Please insert a MEMORY CARD with at least ", 100);
				PrintStringCentred(" 1 free block if you wish to save data.", 115);
				PrintStringCentred("Press Any Button To Continue ", 200);
				frame++;
				CardFlipBuffers();
			}
			showFull = 1;
		}
	}
	else if ( numCards == 2 && free1 == 0 && free2 == 0 )
	{
		while ( paddp == 0 )
		{
			ReadInput();
			if ( frame == 2 )
				SetDispMask(1);

			addPrim(current->ot + 12, &MemCardPolyA[current->id]);
			addPrim(current->ot + 12, &MemCardPolyB[current->id]);

			PrintStringCentred("The MEMORY CARD in MEMORY CARD slot 1 is full.", 70);
			PrintStringCentred("The MEMORY CARD in MEMORY CARD slot 2 is full.", 86);
			PrintStringCentred("Please insert a MEMORY CARD with at least ", 110);
			PrintStringCentred(" 1 free block if you wish to save data.", 125);
			PrintStringCentred("Press Any Button To Continue ", 200);
			frame++;
			CardFlipBuffers();
		}
		showFull = 1;
	}

	if ( showFull == 1 )
	{
		/* close the boxes over the message */
		offset = 0;
		do
		{
			addPrim(current->ot + 12, &MemCardPolyA[current->id]);
			addPrim(current->ot + 12, &MemCardPolyB[current->id]);
			addPrim(current->ot, &MemCardBox1);
			addPrim(current->ot, &MemCardBox2);

			if ( numCards == 1 )
			{
				PrintStringCentred("The MEMORY CARD is full.", 70);
			}
			else
			{
				PrintStringCentred("The MEMORY CARD is full.", 70);
				PrintStringCentred("The MEMORY CARD in MEMORY CARD slot 1 is full.", 86);
			}
			PrintStringCentred("Please insert a MEMORY CARD with at least ", 100);
			PrintStringCentred(" 1 free block if you wish to save data.", 115);
			PrintStringCentred("Press Any Button To Continue ", 200);
			CardFlipBuffers();

			setXY4(&MemCardBox1, 0, 0, 512, 0, 0, offset + 25, 512, offset + 25);
			setXY4(&MemCardBox2, 0, 216 - offset, 512, 216 - offset, 0, 256, 512, 256);
			offset += 8;
		}
		while ( offset < 232 );
	}

	SetDispMask(0);
	MemCardStop();
#ifndef PSX
	gMemCardBootCheck = 0;
	PsyX_EnableSwapInterval(1);
#endif
#endif
}
