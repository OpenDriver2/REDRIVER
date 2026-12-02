#include "driver.h"
/* Driver 1 PSX memory-card overlay entry point.
   IDA folder: MCARD/MCARD.C, address 0xE7508.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"


/* Data at 0xED784..0xEFC04, in address order. */
char CardScreenTitle[64];
int CardIconFrame = 0;
int CardIconTimer = 12;
int CardIconPause = 0;
/* 0xED7D0..0xED86C belongs to CARD.C / SCREEN.C. */
int CardBlocksNeeded = 1;
int CardDataChecksum = 0;
MCARD_SLOT CardSlots[2];
int CardPortChan = 0;
int CardSelected = 0;
int CardBlockSelected = 0;
int CardMode = 0;
int CardScreenFrame = 0;

// [0xE7508] [D]
// NOTE: mode -> CardMode: 0 load game, 1 load replay, 2 load scores, 3 save
// configuration, 4 save game, 5 save replay, 6 save scores.
void CallMemoryCard(int mode, void *buffer, unsigned int size)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int chan;
	int card;
	int done;
	char *blocks_text;
	int title_mode;
	int cmds;
	int rslt;
	int retries;
	int cmdPending;
	int syncRes;
	MCARD_SLOT *slot;
	RECT16 rect;

	chan = 0;
	card = 0;
	done = 0;
	rslt = 0;
	cmds = 0;
	rect.x = 0;
	rect.y = 0;
	rect.w = 512;
	rect.h = 512;
	ClearImage(&rect, 0, 0, 0);
	DrawSync(0);
	MemCardStart();
	if ( size + 512 >= 0x2001 )
		blocks_text = "blocks";
	else
		blocks_text = "block";
	CardBlocksNeeded = (size >> 13) + ((size & 0x1FFF) != 0);
	switch ( mode )
	{
		case 0:
			CardMode = 0;
			sprintf(CardScreenTitle, "%s Game", "Load ");
			break;
		case 1:
			CardMode = 1;
			sprintf(CardScreenTitle, "%s Replay", "Load ");
			break;
		case 2:
			CardMode = 2;
			sprintf(CardScreenTitle, "%s HighScores", "Load ");
			break;
		case 3:
			sprintf(CardScreenTitle, "%s (%d %s)", "Save configuration:", CardBlocksNeeded, blocks_text);
			title_mode = 5;
			goto save_title_done;
		case 4:
			sprintf(CardScreenTitle, "%s (%d %s)", "Save game:", CardBlocksNeeded, blocks_text);
			CardMode = 3;
			goto checksum_done;
		case 5:
			sprintf(CardScreenTitle, "%s (%d %s)", "Save replay:", CardBlocksNeeded, blocks_text);
			title_mode = 4;
save_title_done:
			CardMode = title_mode;
			break;
		case 6:
			sprintf(CardScreenTitle, "%s (%d %s)", "Save Hi-Scores:", CardBlocksNeeded, blocks_text);
			CardMode = 6;
checksum_done:
			CardDataChecksum = CalcCardChecksum(buffer, 0x5E0);
			/* NOTE: 376 dwords == 0x5E0 bytes; Hex-Rays printed `buffer + 376`
			   with a void* pointer, losing the scaling. */
			((unsigned int *)buffer)[376] = CardDataChecksum;
			break;
		default:
			printf("Error: Invalid card mode\n");
			return;
	}
	ClearCardSlot(0);
	ClearCardSlot(1);
	CardSlots[0].dirty = 1;
	CardSlots[1].dirty = 1;
	CardIconPause = 1;
	CardIconFrame = 0;
	CardIconTimer = 12;
	CardPortChan = 0;
	CardSelected = 0;
	CardSlots[0].message = "CHECKING\nMEMORY CARD";
	CardSlots[1].message = "CHECKING\nMEMORY CARD";
	CardBlockSelected = 0;
	InitCardScreenPrims();
	DrawSync(0);
	retries = 2;
	ClearOTagR(current->ot, 4224);
	cmdPending = 1;
	ClearOTagR(last->ot, 4224);
	VSync(0);
	MemCardExist(0);
	CardScreenFrame = 0;
	do
	{
		syncRes = MemCardSync(1, &cmds, &rslt);
		if ( CardScreenFrame == 2 )
			SetDispMask(1);
		if ( syncRes != 0 )
		{
			if ( syncRes > 0 )
			{
				if ( syncRes == 1 )
				{
					if ( cmds == 1 )
					{
						/* rslt 0: card present, 3: new card; anything else clears the slot */
						if ( rslt == 3 )
						{
							CardSlots[card].message = "CHECKING\nMEMORY CARD";
						}
						else if ( rslt == 0 )
						{
							slot = &CardSlots[card];
							if ( slot->dirty == 0 )
								goto frame_done;
							slot->message = "CHECKING\nMEMORY CARD";
						}
						else
						{
							ClearCardSlot(card);
							goto frame_done;
						}
						MemCardAccept(chan);
						cmdPending = 1;
					}
					else if ( cmds == 2 )
					{
						if ( rslt == 3 || rslt == 0 )
						{
							cmdPending = 1;
							ReadCardDirectory(card);
						}
						else if ( rslt != 4 )
						{
							ClearCardSlot(card);
						}
						else
						{
							if ( retries != 0 )
							{
								MemCardAccept(chan);
								--retries;
							}
							else
							{
								ClearCardSlot(card);
								CardSlots[card].message = "MEMORY CARD\nis unformatted";
								CardSlots[card].status = 4;
							}
						}
					}
				}
			}
			else if ( syncRes == -1 )
			{
				retries = 2;
				cmdPending = 0;
				CardIconPause = 0;
				chan ^= 0x10;
				card ^= 1;
				MemCardExist(chan);
			}
		}
frame_done:
		if ( cmdPending == 0 )
		{
			ReadInput();
			if ( CardMode >= 0 )
			{
				if ( CardMode >= 3 )
				{
					if ( CardMode < 7 )
						done = DoCardSave(paddp, buffer, size);
				}
				else
				{
					done = DoCardLoad(paddp, buffer, size);
				}
			}
		}
		UpdateCardHighlight();
		DrawCardScreen();
		CardFlipBuffers();
		++CardScreenFrame;
	}
	while ( done == 0 );
	DrawSync(0);
	VSync(0);
	MemCardSync(0, &cmds, &rslt);
	MemCardStop();
	ClearOTagR(current->ot, 4224);
	ClearOTagR(last->ot, 4224);
	DrawSync(0);
	CardFlipBuffers();
	CardFlipBuffers();
#endif
}
