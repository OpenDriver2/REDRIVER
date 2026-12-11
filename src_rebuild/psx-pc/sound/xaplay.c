#include "driver.h"
/* Driver 1 PSX - XA audio (CD streaming).
   IDA folder: GAME/XAPLAY.C, addresses 0x6F2DC-0x6F8B4.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../eax/alstream.h"	/* [A] psx-pc: the XA stream */

static int xa_serial_volume = 127;	/* [A] psx-pc: SsSetSerialVol, 0 - 127 */
static int xa_music;				/* [A] psx-pc: the stream plays music (MV*.XA) */

// [A]
// NOTE: [A] psx-pc: PsyQ LIBSND's CD/serial input volume (0 - 127) is the volume of the XA stream
// (eax/alstream.cpp); one volume for both sides, the game sets them the same.
void SsSetSerialVol(char s_num, short voll, short volr)
{
	int v = voll;

	if (v < 0)
		v = 0;
	if (v > 127)
		v = 127;

	xa_serial_volume = v;
	ApplyXAVolume();
}

// [A]
// NOTE: [A] psx-pc: the effects volume (gMasterVolume, -10000 - 0) as 0 - 1, linear as SetMasterVolume makes
// gEffectsVolume; read from gMasterVolume, which the settings set before SetMasterVolume is first called
// (the videos at the start)
float XASpeechVolume(void)
{
	int v = gMasterVolume + 10000;

	if (v < 0)
		v = 0;
	if (v > 10000)
		v = 10000;

	return v / 10000.0f;
}

// [A]
// NOTE: [A] psx-pc: the volume of the XA stream: the serial volume, and for the speech (the answerphone,
// the cut scenes of the missions: all but the music of MV*.XA) the effects volume too (XASpeechVolume,
// SetMasterVolume): the PSX played it at 127 whatever the settings. The music has the music volume in
// its serial volume (SetXAVolume). Called again when the effects volume changes.
void ApplyXAVolume(void)
{
	float volume;

	volume = xa_serial_volume / 127.0f;

	if (!xa_music)
		volume *= XASpeechVolume();

	XAStream_SetVolume(volume);
}

// [A]
// psx-pc: the host file of a CD name of XANames ("\\DRIVER\\XA\\MV1.XA;1"): in gDataFolder,
// without the version.
static void XAHostPath(char *out, int size, const char *cdname)
{
	static const char prefix[] = "\\DRIVER\\";
	char *p;

	if (strncmp(cdname, prefix, sizeof(prefix) - 1) == 0)
		cdname += sizeof(prefix) - 1;

	snprintf(out, size, "%s%s", gDataFolder, cdname);

	p = strchr(out, ';');
	if (p)
		*p = '\0';

	FS_FixPathSlashes(out);
}

/* Data in address order. Only XAPLAY.C uses these three (psx/audit). */
static unsigned int finished_count;	/* 0x96F94 */
static int gPlaying;				/* 0x96F98 */
static unsigned short gChannel;		/* 0x96F9C */


/* NOTE: the five XA file names are at 0x116A8..0x1170C in the read-only data
   of this folder; strings and pointer table reconstructed from the IDB bytes. */
static char *XANames[5] =
{
	"\\DRIVER\\XA\\MV1.XA;1", "\\DRIVER\\XA\\MV2.XA;1", "\\DRIVER\\XA\\MV3.XA;1", "\\DRIVER\\XA\\MV4.XA;1", "\\DRIVER\\XA\\MV5.XA;1"
};


/* [0x6F2DC] [D] [A] */
// NOTE: xa: D2 GetXAData, D1 flags variant (0 = all; 8 = MV%d.XA [index or all], 1/4 = NMAJ.XA, 0x10 = CUTS.XA).
// NOTE: [A] psx-pc: nothing to find, PlayXA opens the files by name.
void GetXAData(int flags, int index)
{
}

/* [0x6F478] [D] */
void SetXAVolume(int volume)
{
	int v = 127 - volume / -78;

	if (v == -1)
		v = 0;
	SsSetSerialVol(0, (short)v, (short)v);
}

/* [0x6F4D8] [D] [A] */
// NOTE: xa (guess): fades the CD/XA serial volume out from gMusicVolume to
// -10000 with VSync(2); called from GameStart; no D2 counterpart.
// NOTE: [A] psx-pc: no fade, left out.
int FadeOutXA(void)
{
	return 0;
}

/* [0x6F57C] [D] [A] */
// NOTE: [A] psx-pc: the CD set-up (CdInit, the XA mode, the ready callback) left out.
void PrepareXA(void)
{
	finished_count = 0;
	gPlaying = 0;
}

/* [0x6F5CC] [D] [A] */
// NOTE: xa: D2 PlayXA, D1 variant PlayXA(type, num, channel) with the same
// flags as GetXAData; position by XAPLAY.C order.
// NOTE: [A] psx-pc: the channel of the file plays on the XA stream (eax/alstream.cpp) instead of the
// CD filter and read; the file number of the filter (1) is not checked, the sectors of the game's
// files have 0 there. The music (type 8, MV*.XA) is told from the speech for its volume (ApplyXAVolume).
void PlayXA(int type, int num, int channel)
{
	unsigned short chan;
	char *name;
	char path[128];

	if (gPlaying == 1)
		return;
	if (type == 4)
	{
		name = "\\DRIVER\\XA\\NMAJ.XA;1";
		chan = (unsigned short)(channel + 4);
	}
	else if (type < 5)
	{
		chan = (unsigned short)num;
		if (type != 1)
			return;
		name = "\\DRIVER\\XA\\NMAJ.XA;1";
	}
	else if (type == 8)
	{
		name = XANames[num];
		chan = (unsigned short)channel;
	}
	else
	{
		chan = (unsigned short)channel;
		if (type != 16)
			return;
		name = "\\DRIVER\\XA\\CUTS.XA;1";
	}
	gChannel = chan;
	xa_music = type == 8;	/* [A] psx-pc: see the NOTE above */
	SsSetSerialVol(0, 127, 127);
	XAHostPath(path, sizeof(path), name);
	XAStream_Play(path, chan);
	gPlaying = 1;
}

/* [0x6F6DC] [D] [A] */
// NOTE: xa: D2 XAPrepared (returns the xa playing flag).
// NOTE: [A] psx-pc: the flag is cleared here when the XA stream has played the channel to its end
// marker, what cbready does on the PSX.
int XAPrepared(void)
{
	if (gPlaying != 0 && !XAStream_IsActive())
	{
		gPlaying = 0;
		finished_count = 0;
	}

	return gPlaying;
}

/* [0x6F6E8] [D] [A] */
// NOTE: [A] psx-pc: the XA stream stops, as the CD with its XA mode off.
int UnprepareXA(void)
{
	XAStream_Stop();
	gPlaying = 0;
	return 1;
}

/* [0x6F728] [D] [A] */
// NOTE: [A] psx-pc: the XA stream stops instead of the CD (CdlPause).
int StopXA(void)
{
	SsSetSerialVol(0, 0, 0);
	XAStream_Stop();
	gPlaying = 0;
	return 1;
}
