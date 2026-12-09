#include "driver.h"
/* Driver 1 PSX - XA audio (CD streaming).
   IDA folder: GAME/XAPLAY.C, addresses 0x6F2DC-0x6F8B4.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct XA_TRACK XA_TRACK;

struct XA_TRACK
{
  int start;
  int end;
};
DR_SIZE(XA_TRACK, 8);
/* ---- end of IDB types ---- */

#ifndef PSX
#define SS_VOLUME_MAX		127
#define SPU_CD_VOLUME_MAX	0x7FFF

// [A]
// NOTE: [A] host: PsyQ LIBSND's CD/serial input volume (0..127); PsyCross has no LIBSND, but the
// LIBSPU call for the volume of the CD.
void SsSetSerialVol(char s_num, short voll, short volr)
{
	(void)s_num;

	SpuSetCommonCDVolume((short)(voll * SPU_CD_VOLUME_MAX / SS_VOLUME_MAX), (short)(volr * SPU_CD_VOLUME_MAX / SS_VOLUME_MAX));
}
#endif

/* Data in address order. Only XAPLAY.C uses these three (psx/audit). */
static unsigned int finished_count;	/* 0x96F94 */
static int gPlaying;				/* 0x96F98 */
static unsigned short gChannel;		/* 0x96F9C */

static unsigned short CurrentChannel;	/* 0x977F4 */
static unsigned short CurrentID;		/* 0x977F6 */
static int StartPos;					/* 0x977F8 */
static CdlCB oldreadycallback;		/* 0x977FC */
static XA_TRACK XANmajTrack;			/* 0x97800 */
static XA_TRACK XACutsTrack;			/* 0x97808 */

/* NOTE: the five XA file names are at 0x116A8..0x1170C in the read-only data
   of this folder; strings and pointer table reconstructed from the IDB bytes. */
static char *XANames[5] =
{
	"\\DRIVER\\XA\\MV1.XA;1", "\\DRIVER\\XA\\MV2.XA;1", "\\DRIVER\\XA\\MV3.XA;1", "\\DRIVER\\XA\\MV4.XA;1", "\\DRIVER\\XA\\MV5.XA;1"
};

static unsigned int cbready_buffer[8];	/* 0xC782C */
static XA_TRACK XAMissionMessages[5];	/* 0xC784C */

/* [0x6F2DC] [D] */
// NOTE: xa: D2 GetXAData, D1 flags variant (0 = all; 8 = MV%d.XA [index or all], 1/4 = NMAJ.XA, 0x10 = CUTS.XA).
void GetXAData(int flags, int index)
{
	char f = (char)flags;
	int i;
	CdlFILE file;

	if (flags == 0)
	{
		for (i = 0; i < 5; i++)
		{
			CdSearchFile(&file, XANames[i]);
			XAMissionMessages[i].start = CdPosToInt(&file.pos);
		}
		CdSearchFile(&file, "\\DRIVER\\XA\\NMAJ.XA;1");
		XANmajTrack.start = CdPosToInt(&file.pos);
		CdSearchFile(&file, "\\DRIVER\\XA\\CUTS.XA;1");
		XACutsTrack.start = CdPosToInt(&file.pos);
		return;
	}
	if ((flags & 8) != 0)
	{
		if (index != -1)
		{
			CdSearchFile(&file, XANames[index]);
			XAMissionMessages[index].start = CdPosToInt(&file.pos);
		}
		else
		{
			for (i = 0; i < 5; i++)
			{
				CdSearchFile(&file, XANames[i]);
				XAMissionMessages[i].start = CdPosToInt(&file.pos);
			}
		}
	}
	if ((f & 1) != 0 || (f & 4) != 0)
	{
		CdSearchFile(&file, "\\DRIVER\\XA\\NMAJ.XA;1");
		XANmajTrack.start = CdPosToInt(&file.pos);
	}
	if ((f & 0x10) != 0)
	{
		CdSearchFile(&file, "\\DRIVER\\XA\\CUTS.XA;1");
		XACutsTrack.start = CdPosToInt(&file.pos);
	}
}

/* [0x6F478] [D] */
void SetXAVolume(int volume)
{
	int v = 127 - volume / -78;

	if (v == -1)
		v = 0;
	SsSetSerialVol(0, (short)v, (short)v);
}

/* [0x6F4D8] [D] */
// NOTE: xa (guess): fades the CD/XA serial volume out from gMusicVolume to
// -10000 with VSync(2); called from GameStart; no D2 counterpart.
int FadeOutXA(void)
{
	int v;
	short vol;
	int more;

	if (gMusicVolume < -9999)
		return 1;

	v = gMusicVolume - 1000;
	do
	{
		if (v < -10000)
			v = -10000;

		/* the original divides by 78 with a multiply (as SetXAVolume); -10000 gives -1 */
		vol = (short)(127 + v / 78);
		SsSetSerialVol(0, vol, vol);
		VSync(2);

		/* tested before the step: the last pass is at -10000 */
		more = v >= -9999;
		v -= 1000;
	}
	while (more);

	return 1;
}

/* [0x6F57C] [D] */
void PrepareXA(void)
{
	unsigned char param[8];

	finished_count = 0;
	gPlaying = 0;
	CdInit();
	param[0] = 0xE8;
	CdControlB(0xEu, param, 0);
	oldreadycallback = CdReadyCallback((CdlCB)cbready);		/* NOTE: PsyQ has (u_char, u_char *) */
}

/* [0x6F5CC] [D] [A] */
// NOTE: xa: D2 PlayXA, D1 variant PlayXA(type, num, channel) with the same
// flags as GetXAData; position by XAPLAY.C order.
void PlayXA(int type, int num, int channel)
{
	unsigned short chan;
	int start;
	CdlFILTER filt;
	CdlLOC loc;
	unsigned char res[8];

	if (gPlaying == 1)
		return;
	if (type == 4)
	{
		start = XANmajTrack.start;
		chan = (unsigned short)(channel + 4);
		filt.chan = (unsigned char)(channel + 4);
	}
	else if (type < 5)
	{
		chan = (unsigned short)num;
		if (type != 1)
			return;
		start = XANmajTrack.start;
		filt.chan = (unsigned char)num;
	}
	else if (type == 8)
	{
		start = XAMissionMessages[num].start;
		chan = (unsigned short)channel;
		filt.chan = (unsigned char)channel;
	}
	else
	{
		chan = (unsigned short)channel;
		if (type != 16)
			return;
		start = XACutsTrack.start;
		filt.chan = (unsigned char)channel;
	}
	gChannel = chan;
	StartPos = start;
	filt.file = 1;
	SsSetSerialVol(0, 127, 127);
	CdControlB(0xDu, (unsigned char *)&filt, res);
	CdIntToPos(StartPos, &loc);
#ifndef PSX
	// [A] without the XA file there is nothing to wait for; set first, the callback of PsyCross
	// comes from another thread
	gPlaying = 1;
	if (CdControlB(0x1Bu, (unsigned char *)&loc, res) == 0)
		gPlaying = 0;
#else
	CdControlB(0x1Bu, (unsigned char *)&loc, res);
	gPlaying = 1;
#endif
}

/* [0x6F6DC] [D] */
// NOTE: xa: D2 XAPrepared (returns the xa playing flag).
int XAPrepared(void)
{
	return gPlaying;
}

/* [0x6F6E8] [D] */
int UnprepareXA(void)
{
	unsigned char param[8];
	int result;

	CdReadyCallback(oldreadycallback);
	param[0] = 0x80;
	result = CdControlB(0xEu, param, 0);
	gPlaying = 0;
	return result;
}

/* [0x6F728] [D] */
int StopXA(void)
{
	int result;

	SsSetSerialVol(0, 0, 0);
	result = CdControlF(9u, 0);
	gPlaying = 0;
	return result;
}

/* [0x6F760] [D] */
void cbready(int intr)
{
	unsigned int v;

	if ((unsigned char)intr == 1)
	{
		CdGetSector(cbready_buffer, 8);
		CurrentChannel = (unsigned short)(((cbready_buffer[3] >> 16) & 0x7C00) >> 10);
		CurrentID = (unsigned short)cbready_buffer[3];
		if ((unsigned short)cbready_buffer[3] == 352)
		{
			v = (unsigned int)(finished_count | (1 << (CurrentChannel + 1)));
			finished_count = (int)v;
			if (CurrentChannel == gChannel || v == 255)
			{
				SsSetSerialVol(0, 0, 0);
				CdControlF(9u, 0);
				gPlaying = 0;
				finished_count = 0;
			}
		}
	}
}
