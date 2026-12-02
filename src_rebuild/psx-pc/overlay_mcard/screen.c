#include "driver.h"
/* Driver 1 PSX memory-card overlay - card screen, save/load handlers and name entry.
   IDA folder: MCARD/SCREEN.C, addresses 0xE90D8-0xEC784.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* Data at 0xED7D4..0xED8AC and 0xEF150..0xEF9FC, in address order. */
int CardSaveSuffix = 0;
int CardLastSaveSuffix = 0;
unsigned char CardHighlightDown = 0;
/* NOTE: name-entry keyboard pairs for up/down and left/right moves. */
char SaveNameKeysUpDown[] = "!l\"m'n(o)p+q,r-s.t/u0v1w2x3y4z";
char SaveNameKeysLeftRight[] = "!45HIWXklz";
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_FT4 CardIconPolys[2][15];
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_F4 CardBlockPolys[2][15];
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_F4 CardStatusBoxes[2];
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
POLY_F4 CardMessageBox;
#endif
CVECTOR CardHighlightColour = { 16, 16, 16, 0 };

// [0xE90D8] [D] [A]
// NOTE: [A] host build: with gFastLoadingScreens, during the boot check (gMemCardBootCheck)
// the VSync(0) wait is skipped and the swap interval (vblank wait) is off
// (REDRIVER2 fast loading), so the 52-frame "Checking MEMORY CARDS" screen passes at once.
// Other memory card screens keep their timing.
void CardFlipBuffers(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	if ( (CardFrameCount & 1) != 0 )
	{
		current = &MPBuff[0];
		last = &MPBuff[1];
	}
	else
	{
		current = &MPBuff[1];
		last = &MPBuff[0];
	}

	PutDispEnv(&current->disp);
	PutDrawEnv(&current->draw);
	current->primptr = current->primtab;
	DrawOTag(last->ot + 13);
	ClearOTagR(current->ot, 14);
	DrawSync(0);
#ifndef PSX
	if ( gFastLoadingScreens == 0 || gMemCardBootCheck == 0 )
#endif
		VSync(0);
	++CardFrameCount;

#ifndef PSX
	// PsyX_BeginScene applies the swap interval, so it stays off until CheckMemoryCards
	// clears gMemCardBootCheck and turns it back on.
	PsyX_EnableSwapInterval(gFastLoadingScreens == 0 || gMemCardBootCheck == 0);
	PsyX_EndScene();
#endif
#endif
}

// [0xE91B8] [D]
void DrawCardScreen(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	DB *db;
	int card;
	MCARD_SLOT *slot;
	int x;
	int status;
	char *text;

	db = current;
	addPrimOT(db->ot, 12, &MemCardPolyA[db->id]);
	addPrimOT(db->ot, 12, &MemCardPolyB[db->id]);
	if ( CardIconPause == 0 && CardIconTimer-- == 1 )
	{
		CardIconTimer = 12;
		++CardIconFrame;
	}
	card = 0;
	slot = CardSlots;
	do
	{
		if ( (slot->status & 2) != 0 || (slot->status & 4) != 0 )
			DrawCardIcons(card);
		++card;
		++slot;
	}
	while ( card < 2 );
	PrintStringCentred(CardScreenTitle, 186);
	DrawCardStatus(0);
	DrawCardStatus(1);
	if ( (CardSlots[CardSelected].status & 2) != 0
	  && (CardSlots[CardSelected].blocks[CardBlockSelected].flags & 1) != 0 )
	{
		x = PrintString("File: ", 24, 206);
		PrintStringFeature(CardSlots[CardSelected].blocks[CardBlockSelected].title,
			x, 206, 4096, 3584, 1);
	}
	else
	{
		status = CardSlots[CardSelected].status;
		if ( status != 4 && status != 1 )
			PrintString(CardMode >= 3 ? "File: Available for use" : "File: Unused", 30, 206);
	}
#endif
}

// [0xE950C] [D]
void UpdateCardHighlight(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int card;
	int block;
	MCARD_FILE *selected;
	int first;
	int count;
	POLY_FT4 *icon;
	POLY_F4 *blockPoly;

	if ( CardHighlightDown != 0 )
	{
		CardHighlightColour.r -= 8;
		CardHighlightColour.b -= 8;
		CardHighlightColour.g -= 8;
		if ( CardHighlightColour.r < 0x11 )
			CardHighlightDown = 0;
	}
	else
	{
		CardHighlightColour.r += 8;
		CardHighlightColour.b += 8;
		CardHighlightColour.g += 8;
		if ( CardHighlightColour.r >= 0xF8 )
			CardHighlightDown = 1;
	}
	selected = &CardSlots[CardSelected].blocks[CardBlockSelected];
	first = selected->first;
	count = selected->numBlocks;
	for ( card = 0; card < 2; ++card )
	{
		for ( block = 0; block < 15; ++block )
		{
			icon = &CardIconPolys[card][block];
			blockPoly = &CardBlockPolys[card][block];
			if ( CardSlots[CardSelected].status != 4 && card == CardSelected
			  && block >= first && block < first + count )
			{
				icon->r0 = CardHighlightColour.r;
				icon->g0 = CardHighlightColour.g;
				icon->b0 = CardHighlightColour.b;
				blockPoly->r0 = 0;
				blockPoly->g0 = CardHighlightColour.g;
				blockPoly->b0 = CardHighlightColour.b;
			}
			else
			{
				icon->r0 = 96;
				icon->g0 = 96;
				icon->b0 = 96;
				blockPoly->r0 = 0;
				blockPoly->g0 = 0x80;
				blockPoly->b0 = 0x80;
			}
		}
	}
#endif
}

// [0xE96F8] [D]
int DoCardLoad(short pad, unsigned int *buffer, unsigned int size)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	char padLo;
	int result;
	int block;
	int card;
	int ok;
	char *filename;
	int timeout;
	unsigned int *data;
	int syncRes;
	unsigned int *out;
	unsigned int *src;
	int i;
	unsigned int temp;
	int cmds;
	int rslt;

	padLo = pad;
	CardSlotInput(pad);
	result = 1;
	if ( (padLo & 0x10) != 0 )
		return result;
	if ( (padLo & 0x40) == 0 )
		return 0;
	block = CardBlockSelected;
	card = CardSelected;
	if ( (CardSlots[CardSelected].blocks[CardBlockSelected].flags & 1) == 0 )
		return 0;
	if ( (CardSlots[CardSelected].blocks[CardBlockSelected].flags & 2) == 0 )
	{
		ShowCardMessage("Error:\n Please select a Driver save game \n Press X To Continue ", 2);
		return 0;
	}
	ok = 1;
	if ( CardMode == 1 )
	{
		if ( strncmp(CardSlots[card].blocks[block].title, "DRIVER (REPLAY)  - ", 18) != 0 )
		{
			ShowCardMessage("Error:\n Not a Driver Replay Save \n Press X To Continue", 2);
			ok = 0;
		}
	}
	else if ( CardMode == 2 )
	{
		if ( strncmp(CardSlots[card].blocks[block].title, "DRIVER (SCORES)  - ", 18) != 0 )
		{
			ShowCardMessage("Error:\n Not a Driver Hi-Score File  \n Press X To Continue", 2);
			ok = 0;
		}
	}
	else if ( CardMode == 0 )
	{
		if ( strncmp(CardSlots[card].blocks[block].title, "DRIVER (GAME)    - ", 18) != 0 )
		{
			ShowCardMessage("Error:\n Not a Driver Game Save  \n Press X To Continue", 2);
			ok = 0;
		}
	}
	if ( ok == 0 )
		return 0;
	ShowCardMessage("Loading\nDo Not Remove The MEMORY CARD\nPlease wait", 0);
	card = CardSelected;
	if ( CardSlots[card].blocks[block].size < size )
		size = CardSlots[card].blocks[block].size;
	filename = CardSlots[card].blocks[block].filename;
	timeout = 999;
	data = CardDataPtr;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		--timeout;
	}
	while ( MemCardSync(0, &cmds, &rslt) == 0 && timeout != -1 );
	if ( MemCardReadFile(16 * card, filename, data, 0, size) != 1 )
		goto load_failed;
	timeout = 999;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		syncRes = MemCardSync(0, &cmds, &rslt);
		--timeout;
	}
	while ( syncRes == 0 && timeout != -1 );
	if ( syncRes != 1 )
	{
load_failed:
		ShowCardMessage("Load Failed \n Press X To Continue", 2);
	}
	if ( CardMode == 0 )
	{
		if ( strncmp(CardSlots[CardSelected].blocks[CardBlockSelected].title, "DRIVER (GAME)    - ", 18) != 0 )
		{
			ShowCardMessage("Error:\n Not a Driver Game Save  \n Press X To Continue", 2);
			return 0;
		}
		gCardLoadOk = 1;
		CardDataPtr += 128;
		if ( CalcCardChecksum((unsigned char *)CardDataPtr, 0x5E0) != CardDataPtr[376] )
			goto checksum_failed;
		out = buffer;
		src = CardDataPtr;
		for ( i = 0; i < 376; ++i )
			out[i] = src[i];
		out[376] = src[376];
		ShowCardMessage("Data Loaded Successfully \n Press X To Continue ", 1);
		return 1;
	}
	if ( CardMode == 2 )
	{
		if ( strncmp(CardSlots[CardSelected].blocks[CardBlockSelected].title, "DRIVER (SCORES)  - ", 18) != 0 )
		{
			ShowCardMessage("Error:\n Not a Driver Hi-Score File  \n Press X To Continue", 2);
			return 0;
		}
		gCardLoadOk = 1;
		CardDataPtr += 128;
		if ( CalcCardChecksum((unsigned char *)CardDataPtr, 0x5E0) != CardDataPtr[376] )
			goto checksum_failed;
		out = buffer;
		src = CardDataPtr;
		for ( i = 0; i < 376; ++i )
			out[i] = src[i];
		out[376] = src[376];
		ShowCardMessage("Data Loaded Successfully \n Press X To Continue ", 1);
		return 1;
	}
	if ( CardMode != 1 )
	{
		strncmp(CardSlots[CardSelected].blocks[CardBlockSelected].title, "DRIVER (OPTIONS) - ", 18);
		return 0;
	}
	if ( strncmp(CardSlots[CardSelected].blocks[CardBlockSelected].title, "DRIVER (REPLAY)  - ", 18) != 0 )
	{
		ShowCardMessage("Error:\n Not a Driver Replay Save \n Press X To Continue", 2);
		return 0;
	}
	gCardLoadOk = 1;
	gReplayCheats = CardDataPtr[129];
	gReplaySettings = CardDataPtr[128];
	CardDataPtr += 130;
	/* the replay is copied byte by byte (lbu/sb), CardDataPtr steps one byte */
	for ( i = 0; i < 13380; ++i )
	{
		*(unsigned char *)buffer = *(unsigned char *)CardDataPtr;
		CardDataPtr = (unsigned int *)((unsigned char *)CardDataPtr + 1);
		buffer = (unsigned int *)((unsigned char *)buffer + 1);
	}
	ShowCardMessage("Data Loaded Successfully \n Press X To Continue ", 1);
	return 1;
checksum_failed:
	ShowCardMessage("Load Failed \n Press X To Continue", 2);
	gCardLoadOk = 0;
	return 0;
#endif
	return 0;
}

// [0xE9CE0] [D]
int DoCardSave(short pad, unsigned char *buffer, unsigned int size)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	char padLo;
	int result;
	int formatted;
	MCARD_SLOT *slot;
	int overwrite;
	int tries;
	int card;
	int removed;
	int timeout;
	int syncRes;
	int cmds2, rslt2, cmds, rslt;
	unsigned int blocksNeeded;
	int accepted;
	int nameExists;
	int i;
	int j;
	char filename[24];
	char title[40];
	int keepFilename;

	padLo = pad;
	CardSlotInput(pad);
	result = 1;
	if ( (paddp & 0x10) != 0 )
		return result;
	if ( (padLo & 0x40) == 0 )
		return 0;
	title[0] = 0;
	filename[0] = 0;
	slot = &CardSlots[CardSelected];
	overwrite = 0;
	keepFilename = 0;
	if ( (slot->status & 4) == 0 )
	{
		if ( (slot->blocks[CardBlockSelected].flags & 1) == 0 )
			goto name_entry;	/* an empty block: check the free blocks */
		if ( CardMode == 4 && slot->blocks[CardBlockSelected].numBlocks < 2
		  && slot->freeBlocks == 0 )
			goto insufficient;
		overwrite = 1;
		if ( CardYesNoPrompt(CardSelected, "Overwrite block?") == 0 )
			return 0;
		if ( strncmp(slot->blocks[CardBlockSelected].filename, "BASLUS-00842", 12) == 0 )
		{
			keepFilename = 1;
			strcpy(filename, slot->blocks[CardBlockSelected].filename);
		}
	}
	else
	{
		formatted = 0;
		tries = 0;
		for ( ;; )
		{
			timeout = 999;
			cmds2 = 0;
			rslt2 = 0;
			cmds = 0;
			rslt = 0;
			card = 16 * CardSelected;
			do
			{
				VSync(0);
				if ( MemCardSync(0, &cmds, &rslt) != 0 )
					break;
				--timeout;
			}
			while ( timeout != -1 );
			MemCardExist(card);
			MemCardSync(0, &cmds2, &rslt2);
			accepted = 0;
			if ( rslt2 == 0 )
			{
				MemCardAccept(card);
				MemCardSync(0, &cmds2, &rslt2);
				accepted = rslt2 == 0;
			}
			if ( accepted != 0 )
				break;	/* a formatted card */
			card = CardSelected;
			timeout = 999;
			cmds2 = 0;
			rslt2 = 0;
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
			MemCardExist(16 * card);
			syncRes = MemCardSync(0, &cmds2, &rslt2);
			removed = 0;
			if ( syncRes == 1 && cmds2 == 1 && rslt2 != 0 )
			{
				ClearCardSlot(card);
				removed = 1;
			}
			else if ( syncRes == -1 )
			{
				MemCardExist(16 * card);
			}
			++tries;
			if ( removed != 0 )
			{
				ShowCardMessage("Error:\n MEMORY CARD was removed", 2);
				return 0;
			}
			if ( tries >= 2 )
				break;
		}
		formatted = tries < 2;
		if ( formatted != 0 )
			goto name_entry;
		card = CardSelected;
		if ( CardYesNoPrompt(card, card != 0 ? " MEMORY CARD in \n MEMORY CARD slot 2 \n is unformatted.\n Do you wish to format it?" : " MEMORY CARD in \n MEMORY CARD slot 1 \n is unformatted.\n Do you wish to format it?") == 0 )
			return 0;
		timeout = 999;
		cmds = 0;
		rslt = 0;
		do
		{
			VSync(0);
			--timeout;
		}
		while ( MemCardSync(0, &cmds, &rslt) == 0 && timeout != -1 );
		slot = &CardSlots[card];
		slot->dirty = 1;
		if ( MemCardFormat(16 * card) != 0 )
		{
			ShowCardMessage("Format Failed \n Press X To Continue", 2);
			return 0;
		}
		ClearCardSlot(card);
		ReadCardDirectory(card);
		slot->message = 0;
	}
name_entry:
	if ( overwrite == 0 )
	{
		slot = &CardSlots[CardSelected];
		if ( slot->status != 2 )
			return 0;
		blocksNeeded = size >> 13;
		if ( (size & 0x1FFF) != 0 )
			++blocksNeeded;
		if ( slot->freeBlocks < blocksNeeded )
			goto insufficient;
	}
	for ( ;; )
	{
		if ( EnterSaveName(CardSelected, title) == 0 )
			return 0;
		nameExists = 0;
		for ( i = 0; i < 15; ++i )
		{
			MCARD_FILE *entry = &CardSlots[CardSelected].blocks[i];
			if ( i != CardBlockSelected && (entry->flags & 2) != 0
			  && strcmp(entry->title, title) == 0 )
			{
				nameExists = 1;
				break;
			}
		}
		if ( nameExists != 0 )
		{
			ShowCardMessage("Error:\n A file with that name\n already exists", 2);
			continue;
		}
		if ( keepFilename == 0 )
		{
			int n = 0;
			for ( ;; )
			{
				int found = 0;
				sprintf(filename, "%s@%d%d", "BASLUS-00842", n + 1, CardSaveSuffix);
				for ( j = 0; j < 15; ++j )
				{
					if ( (CardSlots[CardSelected].blocks[j].flags & 1) != 0
					  && strcmp(CardSlots[CardSelected].blocks[j].filename, filename) == 0 )
					{
						found = 1;
						break;
					}
				}
				if ( !found || ++n >= 15 )
					break;
			}
		}
		card = CardSelected;
		timeout = 999;
		cmds2 = 0;
		rslt2 = 0;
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
		MemCardExist(16 * card);
		syncRes = MemCardSync(0, &cmds2, &rslt2);
		removed = 0;
		if ( syncRes == 1 && cmds2 == 1 && rslt2 != 0 )
		{
			ClearCardSlot(card);
			removed = 1;
		}
		else if ( syncRes == -1 )
		{
			MemCardExist(16 * card);
		}
		if ( removed != 0 )
		{
			ShowCardMessage("Error:\n MEMORY CARD was removed", 2);
			return 0;
		}
		if ( overwrite == 0 || DeleteCardFile(CardSelected, CardBlockSelected) != 0 )
		{
			ShowCardMessage("Saving\nDo Not Remove The MEMORY CARD\nPlease wait", 0);
			if ( WriteCardFile(CardSelected, filename, (unsigned char *)title, buffer, size) == 0 )
				return 0;
		}
		return 0;
	}
insufficient:
	ShowCardMessage(" Insufficient Free Blocks \n Press X To Continue", 12);
	return 0;
#endif
	return 0;
}

// [0xEA484] [D]
void InitCardScreenPrims(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int card;
	int v3;
	int v4;
	int v5;
	int v6;
	int v7;
	POLY_FT4 *icon;
	short x;
	short y;
	short yDown;
	POLY_F4 *box;
	POLY_F4 *statusBox;
	TEXTURE_DETAILS info;

	v7 = 0;
	v6 = 0;
	v5 = 0;
	for ( card = 0; card < 2; ++card )
	{
		int left = card != 0 ? 320 : 32;
		int right = card != 0 ? 344 : 56;
		v3 = 0;
		v4 = 16 * card;
		for ( v5 = 15; v3 < 15; ++v3 )	/* v5: the right u, 16 * block + 15 */
		{
			icon = &CardIconPolys[0][card * 15 + v3];
			setPolyFT4(icon);
			icon->r0 = 0x80;
			icon->g0 = 0x80;
			icon->b0 = 0x80;
			icon->tpage = GetTPage(0, 0, 896, 256);
			icon->u0 = 16 * v3;
			icon->u2 = 16 * v3;
			x = right + 32 * (v3 % 3);
			y = 20 * (v3 / 3) + 90;
			icon->v0 = v4;
			icon->u1 = v5;
			icon->v1 = v4;
			icon->v2 = v4 + 15;
			icon->u3 = v5;
			icon->v3 = v4 + 15;
			icon->x0 = x;
			icon->y0 = y;
			icon->y1 = y;
			icon->x2 = x;
			yDown = 20 * (v3 / 3) + 106;
			icon->y2 = yDown;
			icon->x1 = x + 25;
			icon->y3 = yDown;
			icon->x3 = x + 25;
			icon->clut = GetClut(912, v4 + v3 + 352);
			v5 += 16;
			box = &CardBlockPolys[0][card * 15 + v3];
			setPolyF4(box);
			box->r0 = 64;
			box->g0 = 64;
			box->b0 = 255;
			box->x0 = x;
			box->y0 = y;
			box->y1 = y;
			box->x2 = x;
			box->y2 = yDown;
			box->x1 = x + 25;
			box->y3 = yDown;
			box->x3 = x + 25;
		}
		v6 += 600;
		statusBox = &CardStatusBoxes[card];	/* byte offset 8 * (3 * card) */
		v7 += 3;
		setPolyF4(statusBox);
		statusBox->y0 = 90;
		statusBox->y1 = 90;
		statusBox->r0 = 0;
		statusBox->g0 = 0;
		statusBox->b0 = 0;
		statusBox->x0 = left;
		statusBox->x1 = left + 166;
		statusBox->x2 = left;
		statusBox->y2 = 130;
		statusBox->x3 = left + 166;
		statusBox->y3 = 130;
		statusBox->code = (statusBox->code & 0xFC) | 2;
	}
	FindTextureDetail("MEM1", &info);
	for ( card = 0; card < 2; ++card )
	{
		POLY_FT4 *poly = &MemCardPolyA[card];
		setPolyFT4(poly);
		poly->r0 = 0x80;
		poly->g0 = 0x80;
		poly->b0 = 0x80;
		poly->x0 = 0;
		poly->y0 = 0;
		poly->x1 = 256;
		poly->y1 = 0;
		poly->x2 = 0;
		poly->x3 = 256;
		poly->y2 = info.coords.v2 - info.coords.v0 + 1;
		poly->y3 = poly->y2;
		poly->tpage = info.tpageid;
		poly->clut = GetClut(944, 511);
		poly->u0 = info.coords.u0;
		poly->v0 = info.coords.v0;
		poly->u1 = info.coords.u1;
		poly->v1 = info.coords.v1;
		poly->u2 = info.coords.u2;
		poly->v2 = info.coords.v2;
		poly->u3 = info.coords.u3;
		poly->v3 = info.coords.v3;
	}
	FindTextureDetail("MEM2", &info);
	for ( card = 0; card < 2; ++card )
	{
		POLY_FT4 *poly = &MemCardPolyB[card];
		setPolyFT4(poly);
		poly->r0 = 0x80;
		poly->g0 = 0x80;
		poly->b0 = 0x80;
		poly->x0 = 256;
		poly->y0 = 0;
		poly->x1 = 512;
		poly->y1 = 0;
		poly->x2 = 256;
		poly->x3 = 512;
		poly->y2 = info.coords.v2 - info.coords.v0 + 1;
		poly->y3 = poly->y2;
		poly->tpage = info.tpageid;
		poly->clut = GetClut(928, 511);
		poly->u0 = info.coords.u0;
		poly->v0 = info.coords.v0;
		poly->u1 = info.coords.u1;
		poly->v1 = info.coords.v1;
		poly->u2 = info.coords.u2;
		poly->v2 = info.coords.v2;
		poly->u3 = info.coords.u3;
		poly->v3 = info.coords.v3;
	}
	setPolyF4(&MemCardBox1);
	MemCardBox1.r0 = 0;
	MemCardBox1.g0 = 0;
	MemCardBox1.b0 = 0;
	MemCardBox1.x0 = 0;
	MemCardBox1.y0 = 0;
	MemCardBox1.x1 = 512;
	MemCardBox1.y1 = 0;
	MemCardBox1.x2 = 0;
	MemCardBox1.y2 = 12;
	MemCardBox1.x3 = 512;
	MemCardBox1.y3 = 12;
	setPolyF4(&MemCardBox2);
	MemCardBox2.r0 = 0;
	MemCardBox2.g0 = 0;
	MemCardBox2.b0 = 0;
	MemCardBox2.x0 = 0;
	MemCardBox2.y0 = 220;
	MemCardBox2.x1 = 512;
	MemCardBox2.y1 = 220;
	MemCardBox2.x2 = 0;
	MemCardBox2.y2 = 256;
	MemCardBox2.x3 = 512;
	MemCardBox2.y3 = 256;
#endif
}

// [0xEABBC] [D]
// LIBGPU: addPrim(current->ot + 4, v16).
void DrawCardIcons(int card)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int block;
	int u;
	int v0;
	int v1;
	int v2;
	int iconIndex;
	int blockOffset;
	int polyOffset;
	int frame;
	POLY_FT4 *icon;
	POLY_F4 *blockPoly;
	DB *db;

	if ( card >= 3 )
		return;
	block = 0;
	v0 = 48 * card;
	v1 = v0 + 15;
	v2 = v0 + 31;
	u = v0 + 47;
	iconIndex = 15 * card;
	polyOffset = 15 * card;
	blockOffset = 15 * card;
	do
	{
		int uvX = 16 * block;
		int uvRight = 16 * block + 15;
		if ( (CardSlots[card].blocks[block].flags & 1) == 0 )
		{
			db = current;
			addPrim(&db->ot[8], &CardBlockPolys[0][polyOffset]);
			goto next_block;
		}
		/* NOTE: MSVC's divide-by-zero guard on iconFrames is omitted. */
		frame = (CardIconFrame + block) % CardSlots[card].blocks[block].iconFrames;
		icon = &CardIconPolys[0][iconIndex];
		if ( frame == 1 )
		{
			icon->u0 = uvX;
			icon->v0 = v0 + 16;
			icon->u1 = uvRight;
			icon->v1 = v0 + 16;
			icon->u2 = uvX;
			icon->v2 = v2;
			icon->u3 = uvRight;
			icon->v3 = v2;
		}
		else if ( frame >= 2 )
		{
			if ( frame == 2 )
			{
				icon->u0 = uvX;
				icon->v0 = v0 + 32;
				icon->u1 = uvRight;
				icon->v1 = v0 + 32;
				icon->u2 = uvX;
				icon->v2 = u;
				icon->u3 = uvRight;
				icon->v3 = u;
			}
		}
		else if ( frame == 0 )
		{
			icon->u0 = uvX;
			icon->v0 = v0;
			icon->u1 = uvRight;
			icon->v1 = v0;
			icon->u2 = uvX;
			icon->v2 = v1;
			icon->u3 = uvRight;
			icon->v3 = v1;
		}
		db = current;
		addPrim(&db->ot[8], &CardIconPolys[0][iconIndex]);
next_block:
		++blockOffset;
		++polyOffset;
		++iconIndex;
		++block;
	}
	while ( block < 15 );
#endif
}

// [0xEAE3C] [D]
void ShowCardMessage(char *text, int wait)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int frame;
	int pos;
	int numLines;
	int lineLen;
	char *p;
	int lineOffs;
	u_long *ot;
	char *lineStart;
	int i;
	short y;
	char *line;
	char lines[3][96];

	setlen(&CardMessageBox, 5);
	CardMessageBox.r0 = 16;
	CardMessageBox.g0 = 16;
	CardMessageBox.b0 = 16;
	CardMessageBox.y0 = 92;
	CardMessageBox.y1 = 92;
	CardMessageBox.y2 = 148;
	CardMessageBox.y3 = 148;
	CardMessageBox.x0 = 86;
	CardMessageBox.x1 = 434;
	CardMessageBox.x2 = 86;
	CardMessageBox.x3 = 434;
	CardMessageBox.code = 41;
	if ( wait != 0 )
		CardIconPause = 1;
	frame = 0;
	for ( ;; )
	{
		/* no wait: two frames; wait: read the pad first, X closes the box */
		if ( wait == 0 )
		{
			if ( frame >= 2 )
				return;
		}
		else
		{
			ReadInput();
			if ( (paddp & 0x40) != 0 )
				break;
		}
		pos = 0;
		numLines = 0;
		lineLen = 0;
		p = text;
		lineOffs = 0;
		addPrim(current->ot + 3, &CardMessageBox);
		gFontOTIndex = 0;
		memset(lines[0], 0, 40);
		memset(lines[1], 0, 40);
		memset(lines[2], 0, 40);
		lineStart = text;
		while ( pos < strlen(text) )
		{
			if ( *p == 10 )
			{
				strncpy(lines[lineOffs], lineStart, lineLen);
				lineStart = &text[pos + 1];
				++lineOffs;
				++numLines;
				lineLen = 0;
			}
			else
			{
				++lineLen;
				++pos;
			}
			++p;
		}
		if ( numLines > 0 )
			strncpy(lines[numLines++], lineStart + 1, lineLen);
		if ( numLines != 0 )
		{
			i = 0;
			y = 100;
			line = lines[0];
			do
			{
				PrintStringCentred(line, y);
				y += 14;
				++i;
				line += 96;
			}
			while ( i < numLines );
		}
		else
		{
			PrintStringCentred(text, 100);
		}
		gFontOTIndex = 4;
		DrawCardScreen();
		++frame;
		CardFlipBuffers();
	}
	CardIconPause = 0;
	ResetCardHighlight();
#endif
}

// [0xEB104] [D]
void DrawCardStatus(int card)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	MCARD_SLOT *slot;
	u_long *prim;
	DB *db;

	slot = &CardSlots[card];
	if ( slot->message != 0 )
	{
		addPrim(current->ot + 6, &CardStatusBoxes[card]);
		if ( card != 0 )
			PrintStringFeature(slot->message, 324, 94, 3584, 3584, 1);
		else
			PrintStringFeature(CardSlots[0].message, 36, 94, 3584, 3584, 1);
	}
#endif
}

// [0xEB1F8] [D]
int CardYesNoPrompt(int card, char *question)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int yes;
	int textOffs;
	int timeout;
	short boxBottom;
	int result;
	int syncRes;
	int removed;
	u_long *ot;
	int cmds, rslt, cmds2, rslt2;

	yes = 0;
	textOffs = 0;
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
	setPolyF4(&CardMessageBox);
	CardMessageBox.r0 = 0;
	CardMessageBox.g0 = 0;
	CardMessageBox.b0 = 0;
	if ( strcmp(question, " MEMORY CARD in \n MEMORY CARD slot 1 \n is unformatted.\n Do you wish to format it?") == 0 || strcmp(question, " MEMORY CARD in \n MEMORY CARD slot 2 \n is unformatted.\n Do you wish to format it?") == 0 )
	{
		CardMessageBox.y0 = 92;
		CardMessageBox.y1 = 92;
		boxBottom = 172;
	}
	else
	{
		CardMessageBox.y0 = 92;
		CardMessageBox.y1 = 92;
		boxBottom = 148;
	}
	CardMessageBox.x0 = 96;
	CardMessageBox.x1 = 408;
	CardMessageBox.x2 = 96;
	CardMessageBox.y2 = boxBottom;
	CardMessageBox.x3 = 408;
	CardMessageBox.y3 = boxBottom;
	CardMessageBox.code = (CardMessageBox.code & 0xFC) | 1;
	if ( strcmp(question, "Overwrite block?") == 0 )
		textOffs = 60;
	for ( ;; )
	{
		cmds2 = 0;
		rslt2 = 0;
		syncRes = MemCardSync(1, &cmds2, &rslt2);
		removed = 0;
		if ( syncRes == 1 && cmds2 == 1 && rslt2 != 0 )
		{
			ClearCardSlot(card);
			removed = 1;
		}
		else if ( syncRes == -1 )
		{
			MemCardExist(16 * card);
		}
		if ( removed != 0 )
		{
			ShowCardMessage("Error:\n MEMORY CARD was removed", 2);
			return 0;
		}
		ReadInput();
		if ( (paddp & 0xA000) != 0 )
		{
			yes ^= 1;
			ResetCardHighlight();
		}
		if ( (paddp & 0x40) != 0 )
			break;
		DrawCardScreen();
		addPrim(current->ot + 3, &CardMessageBox);
		gFontOTIndex = 1;
		PrintStringFeature(question, textOffs + 124, 100, 4096, 4096, 1);
		if ( yes != 0 )
		{
			if ( strcmp(question, " MEMORY CARD in \n MEMORY CARD slot 1 \n is unformatted.\n Do you wish to format it?") == 0 || strcmp(question, " MEMORY CARD in \n MEMORY CARD slot 2 \n is unformatted.\n Do you wish to format it?") == 0 )
			{
				PrintString("Yes", 226, 152);
				goto prompt_drawn;
			}
			PrintString("Yes", 226, 128);
		}
		else
		{
			if ( strcmp(question, " MEMORY CARD in \n MEMORY CARD slot 1 \n is unformatted.\n Do you wish to format it?") == 0 || strcmp(question, " MEMORY CARD in \n MEMORY CARD slot 2 \n is unformatted.\n Do you wish to format it?") == 0 )
			{
				PrintString("No", 226, 152);
				goto prompt_drawn;
			}
			PrintString("No", 226, 128);
		}
prompt_drawn:
		CardFlipBuffers();
		gFontOTIndex = 4;
	}
	timeout = 999;
	ResetCardHighlight();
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
	result = yes;
	return result;
#endif
	return 0;
}

// [0xEB5B8] [D]
void DrawDeleteAcceptButtons(int selected)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	POLY_F4 *primptr;
	DB *db;

	DrawNameEntryChars(126, 92, 362, selected, 0);
	if ( selected == 128 )
		SetTextColour(255, 0, 0);
	PrintString("Delete", 120, 172);
	SetTextColour(255, 255, 255);
	if ( selected == 129 )
		SetTextColour(255, 0, 0);
	PrintString("Accept", 320, 172);
	SetTextColour(255, 255, 255);
	primptr = (POLY_F4 *)current->primptr;
	setPolyF4(primptr);
	setSemiTrans(primptr, 1);
	primptr->y0 = 90;
	primptr->y1 = 90;
	primptr->y2 = 190;
	primptr->y3 = 190;
	primptr->x0 = 100;
	primptr->x2 = 100;
	primptr->r0 = 16;
	primptr->g0 = 16;
	primptr->b0 = 16;
	db = current;
	primptr->x1 = 400;
	primptr->x3 = 400;
	addPrim(&db->ot[8], primptr);
	db->primptr += sizeof(POLY_F4);
#endif
}

// [0xEB728] [D]
int EnterSaveName(int card, char *name)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int repeatDelay;
	int done;
	char cursorOn;
	int key;
	int blinkTimer;
	int timeout;
	int accepted;
	int len;
	char *cursor;
	int syncRes;
	int removed;
	int chain;
	int i;
	int chan;
	char *pairs;
	int cmds, rslt, cmds2, rslt2;
	DB *db;

	repeatDelay = 0;
	done = 0;
	cursorOn = 0;
	key = 33;
	blinkTimer = 0;
	timeout = 999;
	accepted = 0;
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
	LoadFrontendTPage(19, 17);
	LoadFrontendTPage(20, 18);
	ClearOTagR(current->ot, 4224);
	ClearOTagR(last->ot, 4224);
	len = strlen(name);
	setlen(&CardMessageBox, 5);
	CardMessageBox.y0 = 92;
	CardMessageBox.y1 = 92;
	CardMessageBox.y2 = 148;
	CardMessageBox.y3 = 148;
	CardMessageBox.r0 = 0;
	CardMessageBox.g0 = 0;
	CardMessageBox.b0 = 0;
	CardMessageBox.x0 = 72;
	CardMessageBox.x1 = 248;
	CardMessageBox.x2 = 72;
	CardMessageBox.x3 = 248;
	CardMessageBox.code = 41;
	if ( len == 0 )
	{
		if ( CardMode == 4 )
			strcpy(name, "DRIVER (REPLAY)  - ");
		else if ( CardMode == 5 )
			strcpy(name, "DRIVER (OPTIONS) - ");
		else if ( CardMode == 6 )
			strcpy(name, "DRIVER (SCORES)  - ");
		else if ( CardMode == 3 )
			strcpy(name, "DRIVER (GAME)    - ");
		len = 18;
	}
	chan = 16 * card;
	cursor = &name[len];
	do
	{
		cmds2 = 0;
		rslt2 = 0;
		syncRes = MemCardSync(1, &cmds2, &rslt2);
		removed = 0;
		if ( syncRes == 1 && cmds2 == 1 && rslt2 != 0 )
		{
			ClearCardSlot(card);
			removed = 1;
		}
		else if ( syncRes == -1 )
		{
			MemCardExist(chan);
		}
		if ( removed != 0 )
		{
			ShowCardMessage("Error:\n MEMORY CARD was removed", 2);
			return 0;
		}
		if ( repeatDelay > 0 )
			--repeatDelay;
		ReadInput();
		if ( (padd & 0x4000) != 0 )
		{
			if ( repeatDelay <= 0 )
			{
				chain = 0;
				pairs = SaveNameKeysUpDown;
				do
				{
					repeatDelay = 8;
					if ( key == pairs[1] )
					{
						if ( key >= 116 )
							key = 129;
						else
							key = 128;
						chain = 1;
					}
					pairs += 2;
				}
				while ( *pairs != 0 );
				if ( chain == 0 )
				{
					if ( key == 128 )
					{
						key = 33;
					}
					else if ( key == 129 )
					{
						key = 52;
					}
					else
					{
						/* one row down: 15 printable characters on */
						for ( i = 0; i < 15; ++i )
						{
							++key;
							while ( GetCharWidth(AsciiTable[key]) == 0 )
							{
								if ( ++key >= 129 )
								{
									key = 129;
									break;
								}
							}
						}
					}
					repeatDelay = 8;
				}
			}
		}
		else if ( (padd & 0x1000) != 0 )
		{
			if ( repeatDelay <= 0 )
			{
				chain = 0;
				pairs = SaveNameKeysUpDown;
				do
				{
					repeatDelay = 8;
					if ( key == *pairs )
					{
						key = pairs[1];
						chain = 1;
					}
					pairs += 2;
				}
				while ( *pairs != 0 );
				if ( chain == 0 )
				{
					if ( key == 128 )
						key = 108;
					else if ( key == 129 )
						key = 122;
					else
					{
						/* one row up: 15 printable characters back */
						for ( i = 0; i < 15; ++i )
						{
							--key;
							while ( GetCharWidth(AsciiTable[key]) == 0 )
							{
								if ( --key < 0 )
								{
									key = 129;
									break;
								}
							}
						}
					}
					repeatDelay = 8;
				}
			}
		}
		else if ( padd < 0 )
		{
			if ( repeatDelay <= 0 )
			{
				chain = 0;
				pairs = SaveNameKeysLeftRight;
				do
				{
					repeatDelay = 8;
					if ( key == *pairs )
					{
						key = pairs[1];
						chain = 1;
					}
					pairs += 2;
				}
				while ( *pairs != 0 );
				if ( chain == 0 )
				{
					if ( key == 129 )
						key = 128;
					else if ( key == 128 )
						key = 129;
					else
					{
						--key;
						while ( key >= 0 && GetCharWidth(AsciiTable[key]) == 0 )
							--key;
						if ( key < 0 )
							key = 129;
					}
					repeatDelay = 8;
				}
			}
		}
		else if ( (padd & 0x2000) != 0 )
		{
			if ( repeatDelay <= 0 )
			{
				chain = 0;
				pairs = SaveNameKeysLeftRight;
				do
				{
					repeatDelay = 8;
					if ( key == pairs[1] )
					{
						key = *pairs;
						chain = 1;
					}
					pairs += 2;
				}
				while ( *pairs != 0 );
				if ( chain == 0 )
				{
					if ( key == 129 )
						key = 128;
					else if ( key == 128 )
						key = 129;
					else
					{
						/* 127 steps onto Delete (128) without a width test */
						if ( ++key >= 130 )
							key = 0;
						if ( key < 128 )
						{
							while ( GetCharWidth(AsciiTable[key]) == 0 )
							{
								if ( ++key >= 129 )
								{
									key = 129;
									break;
								}
							}
						}
					}
					repeatDelay = 8;
				}
			}
		}
		else
		{
			repeatDelay = 0;
		}
		if ( (paddp & 0x40) != 0 )
		{
			if ( key == 128 )
			{
				if ( len >= 19 )
				{
					*cursor-- = 0;
					--len;
				}
			}
			else if ( key == 129 )
			{
				if ( len >= 19 )
				{
					accepted = 1;
					done = 1;
				}
			}
			else if ( len < 31 )
			{
				*cursor++ = key;
				++len;
				*cursor = 0;
			}
		}
		else
		{
			timeout = 999;
			if ( (paddp & 0x10) != 0 )
				break;
		}
		db = current;
		++blinkTimer;
		addPrim(&db->ot[12], &MemCardPolyA[db->id]);
		addPrim(&db->ot[12], &MemCardPolyB[db->id]);
		DrawDeleteAcceptButtons(key);
		if ( blinkTimer >= 33 )
		{
			blinkTimer = 0;
			cursorOn ^= 1;
		}
		if ( len < 32 )
		{
			*cursor = cursorOn != 0 ? 45 : 0;
			cursor[1] = 0;
		}
		gFontOTIndex = 1;
		SetTextColour(0x80, 0x80, 0x80);
		PrintString("Enter save name:", 32, 74);
		SetTextColour(0xD6, 0, 8);
		PrintString(name, 32, 198);
		SetTextColour(255, 255, 255);
		gFontOTIndex = 4;
		CardFlipBuffers();
		timeout = 999;
	}
	while ( done == 0 );
	name[len] = 0;
	cmds = 0;
	rslt = 0;
	do
	{
		VSync(0);
		--timeout;
	}
	while ( MemCardSync(0, &cmds, &rslt) == 0 && timeout != -1 );
	SetTextColour(0xD6, 0x9D, 0);
	DrawSync(0);
	LoadFrontendTPage(14, 17);
	LoadFrontendTPage(15, 18);
	ClearOTagR(current->ot, 4224);
	ClearOTagR(last->ot, 4224);
	CardSaveSuffix = VSync(-1) % 1024;
	if ( CardSaveSuffix == CardLastSaveSuffix )
	{
		int n = 0;
		do
		{
			int v = VSync(-1) + n++;
			CardSaveSuffix = v % 1024;
		}
		while ( CardSaveSuffix == CardLastSaveSuffix );
	}
	return accepted;
#endif
	return 0;
}

// [0xEC02C] [D]
void CardSlotInput(short pad)
{
	int selected;
	int usable;
	unsigned short status;
	unsigned short otherStatus;

	selected = CardSelected;
	status = CardSlots[CardSelected].status;
	if ( CardMode >= 3 )
	{
		if ( (status & 2) != 0 )
			goto move_cursor;
		usable = status & 4;
	}
	else
	{
		usable = status & 2;
	}
	if ( usable == 0 )
	{
		CardSelected = selected ^ 1;
		CardBlockSelected = 0;
		CardPortChan ^= 0x10;
		return;
	}
move_cursor:
	/* no input while a card directory is being read */
	if ( CardSlots[0].dirty != 0 || CardSlots[1].dirty != 0 )
		return;
	{
		if ( (pad & 0x1000) != 0 )
		{
			if ( CardBlockSelected >= 3 )
				CardBlockSelected -= 3;
			goto highlight;
		}
		if ( (pad & 0x4000) != 0 )
		{
			if ( CardBlockSelected < 12 )
				CardBlockSelected += 3;
			goto highlight;
		}
		if ( pad < 0 )
		{
			if ( CardBlockSelected > 0 )
				--CardBlockSelected;
			goto highlight;
		}
		if ( (pad & 0x2000) != 0 )
		{
			if ( CardBlockSelected < 14 )
				++CardBlockSelected;
			goto highlight;
		}
		if ( (pad & 0x20) == 0 )
			return;
		if ( CardMode < 3 )
		{
			if ( (CardSlots[CardSelected ^ 1].status & 2) == 0 )
				return;
			CardSelected ^= 1;
			goto switch_port;
		}
		otherStatus = CardSlots[CardSelected ^ 1].status;
		if ( (otherStatus & 2) != 0 || (otherStatus & 4) != 0 )
		{
			CardSelected ^= 1;
switch_port:
			CardBlockSelected = 0;
			CardPortChan ^= 0x10;
			goto highlight;
		}
		return;
	}
highlight:
	ResetCardHighlight();
}

// [0xEC260] [D]
void ResetCardHighlight(void)
{
	CardHighlightColour.r = 16;
	CardHighlightColour.g = 16;
	CardHighlightColour.b = 16;
}

// [0xEC280] [D] [A]
// NOTE: [A] the frontend cluts come from FRNT\TPDATA.DAT instead of fixed numbers, see below.
void SetupMemCardScreen(int noEnvSetup)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int i;
	u_long *clut;
	int x;
	int clutLeft;
	int clutRight;

	SetDispMask(0);
	SetTextColour(0xD6, 0x5C, 0);
	if ( noEnvSetup == 0 )
	{
		SetDefDrawEnv(&MPBuff[0].draw, 0, 0, 512, 240);
		SetDefDrawEnv(&MPBuff[1].draw, 0, 256, 512, 240);
		SetDefDispEnv(&MPBuff[0].disp, 0, 256, 512, 240);
		SetDefDispEnv(&MPBuff[1].disp, 0, 0, 512, 240);
		PutDispEnv(&MPBuff[0].disp);
		PutDrawEnv(&MPBuff[0].draw);
		fontclutpos.x = 976;
		fontclutpos.y = 259;
		fontclutpos.w = 16;
		fontclutpos.h = 1;
		LoadFont();
	}
	LoadTextureDetails("frnt\\tpdata.dat");
	if ( gMemCardBootCheck == 1 )
	{
		LoadFrontendTPage(19, 17);
		i = 20;
	}
	else
	{
		LoadFrontendTPage(14, 17);
		i = 15;
	}
	LoadFrontendTPage(i, 18);
	/* the left half (page i - 1) uses the clut at 944,511, the right half (page i) 928,511 */
	clutLeft = feTPages[i - 1].textures[0].clutid;
	clutRight = feTPages[i].textures[0].clutid;
	Loadfile("frnt\\feclut.clt", (char *)_other_buffer);
	clut = (u_long *)&_other_buffer[4];
	for ( i = 0; i < *(u_long *)_other_buffer; ++i )
	{
		if ( *(short *)clut == 128 )		/* the first colour (lh/sh) */
			*(short *)clut = -1;
		/* NOTE: [A] the original loads cluts 21 and 22 (SLUS_00842) for both screens; other
		   builds' FRNT\TPDATA.DAT name other cluts (41/42, 0/2), so take them from there. */
		if ( i == clutLeft || i == clutRight )
		{
			x = (i == clutLeft) ? 944 : 928;
			LoadClut2(clut, x, 511);
			DrawSync(0);
		}
		clut += 8;							/* 16 colours, 32 bytes */
	}
#endif
}
