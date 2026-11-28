#include "driver.h"
/* IDA folder: GAME\SCORES.C, addresses 0x6E39C-0x6EAE0.
   Driver 1 PSX - high score tables in the memory-card save block.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* NOTE: file-local layouts, from psx/types/game.h and the IDB type dump. */

// [0x6E39C] [D]
void SetGameTargetFromHighScore(unsigned int *target, int type, HISCORE_ENTRY *table)
{
	unsigned int score;

	score = table->score;
	if ( type == 18 )
		goto label_9;
	if ( type < 19 )
	{
		if ( type == 17 )
		{
			*target = score & 0x1FFFFFF;
			target[3] = score >> 25;
		}
		return;
	}
	if ( type == 19 )
	{
label_9:
		*target = score;
		return;
	}
	if ( type == 22 )
	{
		*target = score;
		target[2] = table[5].score;
	}
}

// [0x6E418] [D]
HISCORE_ENTRY *GetHighScoreTable(int type, int index)
{
	if ( type == 18 )
		return gSaveData.checkpoint[index].entry;
	if ( type >= 19 )
	{
		if ( type == 19 )
			return gSaveData.survival[index].entry;
		if ( type == 22 )
			return gSaveData.dirttrack[index].entry;
		return 0;
	}
	if ( type == 17 )
		return gSaveData.trailblazer[index].entry;
	return 0;
}

// [0x6E4C0] [D]
int MakeTrailblazerScore(int time, int flags)
{
	return (flags << 25) + time;
}

// [0x6E4CC] [D]
int GetTrailblazerScorePosition(int packedScore, HISCORE_TABLE *scoreTable)
{
	HISCORE_TABLE *endTable;
	int position;
	unsigned int flagsMask;
	int entryScore;
	int compare;

	endTable = scoreTable + 1;
	position = 0;
	if ( scoreTable < &scoreTable[1] )
	{
		flagsMask = packedScore & 0xFE000000;
		do
		{
			entryScore = scoreTable->entry[0].score;
			compare = -1;
			if ( (entryScore & 0xFE000000) >= flagsMask )
			{
				compare = 1;
				if ( flagsMask >= (entryScore & 0xFE000000) )
				{
					compare = -1;
					if ( (entryScore & 0x1FFFFFFu) >= (packedScore & 0x1FFFFFFu) )
						compare = (packedScore & 0x1FFFFFFu) < (entryScore & 0x1FFFFFFu);
				}
			}
			if ( compare == -1 )
				break;
			scoreTable = scoreTable + 12;
			++position;
		}
		while ( scoreTable < endTable );
	}
	if ( scoreTable != endTable )
		return position;
	return -1;
}

// [0x6E558] [D]
int GetSurvivalScorePosition(int time, HISCORE_TABLE *scoreTable)
{
	int i;

	for ( i = 0; i < 5; ++i )
	{
		if ( scoreTable->entry[0].score < time )
			break;
		scoreTable = scoreTable + 12;
	}
	if ( i != 5 )
		return i;
	return -1;
}

// [0x6E598] [D]
int GetTimeTrialScorePosition(int time, int bestLap, HISCORE_TABLE *scoreTable, int *result)
{
	int position;
	HISCORE_TABLE *cursor;

	position = 0;
	cursor = scoreTable;
	do
	{
		if ( time < cursor->entry[0].score )
			break;
		++position;
		cursor = cursor + 12;
	}
	while ( position < 5 );
	if ( position == 5 )
		position = -1;
	if ( bestLap >= scoreTable[1].entry[0].score )
		result[2] = -1;
	else
		result[2] = bestLap;
	*result = time;
	result[1] = position;
	return position;
}

// [0x6E604] [D]
int GetCheckpointScorePosition(int time, HISCORE_TABLE *scoreTable)
{
	int i;

	for ( i = 0; i < 5; ++i )
	{
		if ( time < scoreTable->entry[0].score )
			break;
		scoreTable = scoreTable + 12;
	}
	if ( i != 5 )
		return i;
	return -1;
}

// [0x6E854] [D]
int FindPlayerScorePosition(int *score, int gameType, int raceIndex)
{
	HISCORE_TABLE *table;
	int position;
	int trailblazerScore;
	int unused;

	table = 0;
	if ( gameType == 18 )
		table = &gSaveData.checkpoint[raceIndex];
	else if ( gameType >= 19 )
	{
		if ( gameType == 19 )
			table = &gSaveData.survival[raceIndex];
		else if ( gameType == 22 )
			table = (HISCORE_TABLE *)&gSaveData.dirttrack[raceIndex];
	}
	else if ( gameType == 17 )
		table = &gSaveData.trailblazer[raceIndex];

	if ( table == 0 )
		return 0;
	unused = -1;
	if ( gameType == 18 )
	{
		position = GetCheckpointScorePosition(*score, table);
	}
	else if ( gameType >= 19 )
	{
		if ( gameType == 19 )
			position = GetSurvivalScorePosition(*score, table);
		else
		{
			position = -1;
			if ( gameType == 22 )
				position = GetTimeTrialScorePosition(*score, *(int *)(score[1] + 28), table, &trailblazerScore);
		}
	}
	else
	{
		position = -1;
		if ( gameType == 17 )
		{
			trailblazerScore = MakeTrailblazerScore(*score, *(int *)score[1]);
			position = GetTrailblazerScorePosition(trailblazerScore, table);
		}
	}
	if ( position == -1 && unused == -1 )
		return 0;
	return 1;
}

// [0x6EA0C] [D]
int InsertHighScore(HISCORE_TABLE *scoreTable, int position, char *name, int score)
{
	int last;
	int offset;
	HISCORE_ENTRY *entry;
	int insertResult;

	last = 4;
	if ( position < 4 )
	{
		offset = 36;
		entry = &scoreTable->entry[4];
		do
		{
			/* NOTE: Hex-Rays had `scoreTable + offset`; the IDB uses byte offsets
			   between the 12-byte entries, so the pointer is cast to char*. */
			strcpy(entry->name, (char *)scoreTable + offset);
			offset -= 12;
			--last;
			entry->score = entry[-1].score;
			--entry;
		}
		while ( position < last );
	}
	insertResult = (int)strcpy(scoreTable->entry[position].name, name);
	scoreTable->entry[position].score = score;
	return insertResult;
}
