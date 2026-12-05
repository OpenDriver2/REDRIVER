#include "driver.h"
/* IDA folder: GAME\PAD.C, addresses 0x357B4-0x514E0.
   Driver 1 PSX - controller setup, button mapping and vibration.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "input.h"			/* [A] psx-pc: SDL fills the PADRAW */
#include "pc_types.h"		/* [A] psx-pc: far_clip of the PC drawing */
#include "Engine/3dfx/gfxinit.h"

/* Data in address order. */
unsigned char High_shake_data[20] = { 255, 255, 200, 80, 80, 80, 80, 80, 70, 70, 70, 70, 70, 10, 10, 10, 10, 10, 10 };	/* 0x89EE4 */
unsigned char Med_shake_data[12] = { 200, 200, 100, 70, 70, 70, 70, 70, 10, 10, 10 };	/* 0x89EF8 */
unsigned char Low_shake_data[8] = { 160, 160, 70, 70, 10, 10, 10, 10 };	/* 0x89F04 */
/* the first entry is zero (no shake), the rest are the three shake pattern tables */
static unsigned char *shake_data[4] =	/* 0x89F0C */
{
	0,
	High_shake_data,
	Med_shake_data,
	Low_shake_data,
};
int gVibration = 1;						/* 0x967EC */
// NOTE: guess, a word nothing reads, between spool.c's data and gDualShockMax; it may belong to spool.c
static int pad_unused_96A00 = 9;		/* 0x96A00 */
int gDualShockMax = 255;				/* 0x96A04 */
int pad_connected = 1;					/* 0x96A08 */
static unsigned char dummymotors[4] = { 0, 0, 0, 0 };	/* 0x96A0C */
static unsigned char align_data[6] = { 0, 1, 0xFF, 0xFF, 0xFF, 0xFF };	/* 0x96A10, IDA name: align */
/* the unread words 0x96A18..0x96A20 before cells_across are kept in map.c */
/* shake_request (0x972DC) is defined in handling.c. */
static unsigned char shake_type;		/* 0x972E0 */
unsigned char alarmShakeCounter;		/* 0x972E8 */
static unsigned char *shakeptr;			/* 0x972EC */
short padd;								/* 0x9752C */
short paddp;							/* 0x97538 */
short paddOld;							/* 0x97544 */
static unsigned char padbuffer[2][34];	/* 0xA7FD0 */
PAD_PSX Pads[1];						/* 0xA8014 */

// [0x357B4] [D] [A]
// NOTE: [A] psx-pc: Input_Init (input.c) instead of PadInitDirect and PadStartCom
void InitControllers(void)
{
	Input_Init();
	shakeptr = 0;
	shake_type = 99;
}

// [0x357F0] [D] [A]
// NOTE: [A] psx-pc: the keyboard and the game controller fill the pad buffer when asked (input.c),
// as PsyX_UpdateInput does in REDRIVER2. The menu bindings are used in the frontend, the motel,
// the pause and the cut scenes, as SwitchMappings of the psx-port.
// NOTE: [A] psx-pc: in the game, F1 / F2 change the PC far_clip as the PC's CheckMiscKeys (general.c:
// 3000 a frame while held, 15000 - 45000; the view arc is made every frame by DrawMap, so there is
// no CalculateNormalViewArc call; the PC gDetailLevel is not in psx-pc). Drawing only: the step
// does not read far_clip. F3 / F4 change mirror_far_clip the same way (15000 - 42000; the PC
// CalculateMirrorViewArc is not needed either, game/mirror.c).
void ReadControllers(void)
{
	int menu;
	int keys;

	menu = gInFrontend || gInMotel || pauseflag || (NoPlayerControl != 0 && AttractMode == 0);
	Input_ReadPad((PADRAW *)padbuffer, menu);

	if (!menu)
	{
		keys = Input_FarClipKeys();

		if ((keys & INPUT_LESS_FAR_CLIP) && far_clip > FAR_CLIP_MIN)
			far_clip = far_clip - FAR_CLIP_STEP;

		if ((keys & INPUT_MORE_FAR_CLIP) && far_clip < FAR_CLIP_MAX)
			far_clip = far_clip + FAR_CLIP_STEP;

		if ((keys & INPUT_LESS_MIRROR_FAR_CLIP) && mirror_far_clip > MIRROR_FAR_CLIP_MIN)
			mirror_far_clip = mirror_far_clip - FAR_CLIP_STEP;

		if ((keys & INPUT_MORE_MIRROR_FAR_CLIP) && mirror_far_clip < MIRROR_FAR_CLIP_MAX)
			mirror_far_clip = mirror_far_clip + FAR_CLIP_STEP;
	}

	MapPad(0, (PADRAW *)padbuffer);
}

// [0x35818] [D] [A]
// NOTE: [A] psx-pc: the pad is always connected and there is no vibration yet; the libpad state
// and actuator part of the original is kept under #if 0
int MapPad(int pad, PADRAW *pData)
{
	int id;
	unsigned short buttons;

	id = pData->id >> 4;
	buttons = (unsigned short)((pData->buttons[0] << 8) | pData->buttons[1]);
	Pads[0].mapped = ~buttons;
	if ( id == 4 )
	{
		Pads[0].type = 1;
	}
	else
	{
		Pads[0].type = 2;
		if ( id == 7 )
			Pads[0].analog = pData->analog[2];
		else
			id = 16;
	}
	pad_connected = 1;
	return 1;

#if 0
	int id;
	int state;
	int result;
	unsigned char *motors;
	unsigned short buttons;

	id = pData->id >> 4;
	buttons = (unsigned short)((pData->buttons[0] << 8) | pData->buttons[1]);
	Pads[0].mapped = ~buttons;
	if ( id == 4 )
	{
		Pads[0].type = 1;
	}
	else
	{
		Pads[0].type = 2;
		if ( id == 7 )
			Pads[0].analog = pData->analog[2];
		else
			id = 16;
	}
	state = PadGetState(pad);
	result = 16;
	if ( state != 0 )
	{
		if ( id == 16 )
		{
			pad_connected = -1;
			return -1;
		}
		pad_connected = 1;
		if ( PadInfoMode(pad, 2, 0) != 0 )
			Pads[0].type |= 4;
		if ( state == 1 || state == 6 )
			Pads[0].dsactive = 0;
		result = Pads[0].dsactive;
		if ( Pads[0].dsactive == 0 )
		{
			result = 1;
			if ( (Pads[0].type & 4) != 0 )
			{
				motors = (gVibration == 1) ? Pads[0].motors : dummymotors;
				PadSetAct(pad, motors, 2);
				result = 6;
				if ( state == 2 || (state == 6 && (result = PadSetActAlign(pad, align_data)) != 0) )
				{
					Pads[0].dsactive = 1;
					return 1;
				}
			}
		}
	}
	else
	{
		pad_connected = 0;
	}
	return result;
#endif
}

// [0x359BC] [D]
void StopPadVibration(void)
{
	Pads[0].motors[1] = 0;
	Pads[0].motors[0] = 0;
}

// [0x359D0] [D]
void HandlePadVibration(void)
{
	int strength;
	int absSpeed;
	int capped;
	int level;
	unsigned char *cursor;
	unsigned char previousAlarm;

	strength = 0;
	if ( CurrentGameMode == 3 || CurrentGameMode == 1 || NoPlayerControl != 0 || gDualShockMax == 0 )
	{
		Pads[0].motors[1] = 0;
		Pads[0].motors[0] = 0;
		return;
	}
	if ( gPlayerOnGrass != 0 )
	{
		absSpeed = car_data[0].st.v[11] >> 15;
		if ( absSpeed < 0 )
			absSpeed = -absSpeed;
		level = absSpeed + car_data[0].speed;
		capped = 60;
		if ( level < 61 )
			capped = level;
		strength = capped;
	}
	if ( shake_request != 0 )
	{
		cursor = shakeptr;
		if ( shakeptr == 0 )
		{
			cursor = shake_data[shake_request];
			shake_type = shake_request;
			shakeptr = cursor;
		}
	}
	cursor = shakeptr;
	if ( shakeptr != 0 )
	{
		strength += *cursor;
		shakeptr = cursor + 1;
		if ( cursor[1] == 0 )
			shakeptr = 0;
	}
	if ( strength >= 256 )
		strength = 255;
	previousAlarm = alarmShakeCounter;
	shake_request = 0;
	Pads[0].motors[1] = (unsigned char)(((strength * (gDualShockMax + 256)) >> 9) & 0xFF);
	if ( alarmShakeCounter != 0 )
	{
		--alarmShakeCounter;
		Pads[0].motors[0] = previousAlarm != 1;
	}
}

// [0x35B50] [D]
void SetPadVibration(unsigned char type)
{
	shake_request = type;
}

// [0x514E0] [D]
// TODO: psx-pc stage 6 - the PC input switches its menu / game mapping here (the frontend, the
// flat and the pause menu: the menu one), as the psx-port build does with PsyCross.
void ReadInput(void)
{
	short changed;

	ReadControllers();
	if ( (padd & 0x2000) != 0 && padd < 0 )
		padd &= 0x5FFF;
	paddOld = padd;
	changed = padd ^ Pads[0].mapped;
	padd = Pads[0].mapped;
	paddp = Pads[0].mapped & changed;
}
