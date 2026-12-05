#include "driver.h"
/* Driver 1 PSX - motel Setup / Controls / Options menus.
   IDA folder: FLAT/OPTIONS.C, addresses 0x1CB0FC-0x1CDC44.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"

/* Forward declarations for the menu callbacks below (referenced by the
   FE_BUTTON tables in this file). */
static void motelsetup__options_selfunc(int flag);
static void motelsetup__options_unselfunc(int flag);
static int motelsetup__options_choosefunc(void);
static void motelsetup__controls_selfunc(int flag);
static void motelsetup__controls_unselfunc(int flag);
static int motelsetup__controls_choosefunc(void);

static void motelcontrols__inputdevice_selfunc(int flag);
static void motelcontrols__inputdevice_unselfunc(int flag);
static int motelcontrols__inputdevice_choosefunc(void);
static void motelcontrols__resetdefaults_selfunc(int flag);
static void motelcontrols__resetdefaults_unselfunc(int flag);
static int motelcontrols__resetdefaults_choosefunc(void);
static void motelcontrols__redefine_selfunc(int flag);
static void motelcontrols__redefine_unselfunc(int flag);
static int motelcontrols__redefine_choosefunc(void);
static void motelcontrols__forcefeedback_selfunc(int flag);
static void motelcontrols__forcefeedback_unselfunc(int flag);
static int motelcontrols__forcefeedback_choosefunc(void);

static void moteloptions__accept_selfunc(int flag);
static void moteloptions__accept_unselfunc(int flag);
static int moteloptions__accept_choosefunc(void);
static void moteloptions__vibration_selfunc(int flag);
static void moteloptions__vibration_unselfunc(int flag);
static int moteloptions__vibration_choosefunc(void);
static void moteloptions__autobrake_selfunc(int flag);
static void moteloptions__autobrake_unselfunc(int flag);
static int moteloptions__autobrake_choosefunc(void);
static void moteloptions__sfxvolume_selfunc(int flag);
static void moteloptions__sfxvolume_unselfunc(int flag);
static int moteloptions__sfxvolume_choosefunc(void);
static void moteloptions__musicvolume_selfunc(int flag);
static void moteloptions__musicvolume_unselfunc(int flag);
static int moteloptions__musicvolume_choosefunc(void);

/* Strings at 0x1C0A80..0x1C0AE3 (FRONTEND segment), in address order. */
static char moteloptions_empty_text[] = "";	/* 0x1C0AB8: one-byte NUL placeholder for the live volume values */

/* 0x1CF198..0x1CF208: Setup menu records and button table (the menu loop is not in the game). */
static FE_TEXT motelsetup_textitems[5] =
{
	{ 40, 40, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 0, 100, 0, 1, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 0, 115, 0, 1, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 0, 130, 0, 1, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ -1, -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

static FE_BUTTON motelsetup_buttons[2] =
{
	{ motelsetup__options_selfunc, motelsetup__options_unselfunc, motelsetup__options_choosefunc, 0, 0, 0, 0 },
	{ motelsetup__controls_selfunc, motelsetup__controls_unselfunc, motelsetup__controls_choosefunc, 2, 2, 0, 0 },
};

/* 0x1CF368..0x1CF464: Controls menu records, buttons and state. */
static FE_TEXT motelcontrols_textitems[9] =
{
	{ 40, 40, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 60, 100, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 452, 100, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 40, 120, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 60, 132, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 60, 145, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 60, 157, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 452, 157, 0, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ -1, -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

static FE_BUTTON motelcontrols_buttons[4] =
{
	{ motelcontrols__inputdevice_selfunc, motelcontrols__inputdevice_unselfunc, motelcontrols__inputdevice_choosefunc, 0, 0, 3, 1 },
	{ motelcontrols__resetdefaults_selfunc, motelcontrols__resetdefaults_unselfunc, motelcontrols__resetdefaults_choosefunc, 1, 1, 0, 2 },
	{ motelcontrols__redefine_selfunc, motelcontrols__redefine_unselfunc, motelcontrols__redefine_choosefunc, 2, 2, 1, 3 },
	{ motelcontrols__forcefeedback_selfunc, motelcontrols__forcefeedback_unselfunc, motelcontrols__forcefeedback_choosefunc, 3, 3, 2, 0 },
};

static int motelcontrols_selected = 0;
static int motelcontrols_language_indices[2] = { 107, 106 };
static int motelcontrols_input_device = 0;
static int motelcontrols_force_feedback = 0;
static int motelcontrols_itemmap[4] = { 1, 4, 5, 6 };
static int motelcontrols_flash_value = 0;
static int motelcontrols_flash_direction = 0;

/* 0x1CF710..0x1CF884: Options menu records, buttons and state. */
static FE_TEXT moteloptions_textitems[11] =
{
	{ 40, 40, 0, 0, 0, 0, "Options:", { 255, 255, 255, 255 } },
	{ 110, 100, 2, 0, 0, 0, "Music Volume", { 255, 255, 255, 255 } },
	{ 420, 100, 2, 2, 0, 0, moteloptions_empty_text, { 255, 255, 255, 255 } },
	{ 110, 116, 2, 0, 0, 0, "Sfx Volume", { 255, 255, 255, 255 } },
	{ 420, 116, 2, 2, 0, 0, moteloptions_empty_text, { 255, 255, 255, 255 } },
	{ 110, 130, 2, 0, 0, 0, "Auto Handbrake", { 255, 255, 255, 255 } },
	{ 420, 130, 2, 2, 0, 0, moteloptions_empty_text, { 255, 255, 255, 255 } },
	{ 110, 146, 2, 0, 0, 0, "Vibration", { 255, 255, 255, 255 } },
	{ 420, 146, 2, 2, 0, 0, moteloptions_empty_text, { 255, 255, 255, 255 } },
	{ 512, 164, 2, 1, 0, 0, "Accept Changes", { 255, 255, 255, 255 } },
	{ -1, -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

static FE_BUTTON moteloptions_buttons[9] =
{
	{ moteloptions__musicvolume_selfunc, moteloptions__musicvolume_unselfunc, moteloptions__musicvolume_choosefunc, 7, 8, 4, 1 },
	{ moteloptions__sfxvolume_selfunc, moteloptions__sfxvolume_unselfunc, moteloptions__sfxvolume_choosefunc, 5, 6, 0, 2 },
	{ moteloptions__autobrake_selfunc, moteloptions__autobrake_unselfunc, moteloptions__autobrake_choosefunc, 2, 2, 1, 3 },
	{ moteloptions__vibration_selfunc, moteloptions__vibration_unselfunc, moteloptions__vibration_choosefunc, 3, 3, 2, 4 },
	{ moteloptions__accept_selfunc, moteloptions__accept_unselfunc, moteloptions__accept_choosefunc, 4, 4, 3, 0 },
	/* the slider steps: the l / r of the slider items index these, selfunc steps the value */
	{ (void (*)(int))MotelSfxVolumeDown, 0, 0, 0, 0, 0, 0 },
	{ (void (*)(int))MotelSfxVolumeUp, 0, 0, 0, 0, 0, 0 },
	{ (void (*)(int))MotelMusicVolumeDown, 0, 0, 0, 0, 0, 0 },
	{ (void (*)(int))MotelMusicVolumeUp, 0, 0, 0, 0, 0, 0 },
};

static int moteloptions_selected = 0;
/* 0x1CF854 / 0x1CF858 are never read. */
static int moteloptions_unused_1CF854 = 0;
static int moteloptions_unused_1CF858 = 0;
static char *moteloptions_on_text = "On";
static char *moteloptions_off_text = "Off";
static int moteloptions_itemmap[5] = { 1, 3, 5, 7, 9 };
static int moteloptions_accepted = 0;
static int moteloptions_flash_value = 0;
static int moteloptions_flash_direction = 0;

/* 0x1D32F0..0x1D3308: formatted values and saved settings. */
static char moteloptions_sfx_volume_text[4];
static char moteloptions_music_volume_text[4];
static int moteloptions_saved_master_volume = 0;
static int moteloptions_saved_music_volume = 0;
static int moteloptions_saved_vibration = 0;
static int moteloptions_saved_training = 0;

// [0x1CB0FC] [D]
// NOTE: guess empty FE_BUTTON self callback for the unused Setup Options item.
static void motelsetup__options_selfunc(int flag)
{
}

// [0x1CB104] [D]
// NOTE: guess empty FE_BUTTON unself callback; restores the Setup Options item colour.
static void motelsetup__options_unselfunc(int flag)
{
	motelsetup_textitems[1].color.r = -1;
	motelsetup_textitems[1].color.g = -1;
	motelsetup_textitems[1].color.b = -1;
}

// [0x1CB124] [D]
// NOTE: guess Setup Options callback; calls DoMotelOptions.
static int motelsetup__options_choosefunc(void)
{
	DoMotelOptions();
	return 0;
}

// [0x1CB144] [D]
// NOTE: guess empty FE_BUTTON self callback for the unused Setup Controls item.
static void motelsetup__controls_selfunc(int flag)
{
}

// [0x1CB14C] [D]
// NOTE: guess restores the unused Setup Controls item colour.
static void motelsetup__controls_unselfunc(int flag)
{
	motelsetup_textitems[2].color.r = -1;
	motelsetup_textitems[2].color.g = -1;
	motelsetup_textitems[2].color.b = -1;
}

// [0x1CB16C] [D]
// NOTE: guess Setup Controls callback; calls DoMotelControls.
static int motelsetup__controls_choosefunc(void)
{
	DoMotelControls();
	return 0;
}

// [0x1CCD58] [D]
// NOTE: frontend (guess): motel Controls menu loop (Input device / Reset to
// defaults / Redefine / Force feedback, gLangBuffer 108..116); PC keeps these
// in keymap/joymap menus.
int DoMotelControls(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	SetupMotelControls();
	motelcontrols_selected = 0;
	do
	{
		ReadInput();
		VSync(0);
		motelcontrols_selected = MotelMenuKeyControl(motelcontrols_buttons, motelcontrols_selected);
		FlashMotelControlsItem();
		StartOfMotelFrame();
		FadeTextToFadeColour();
		DrawMotelMenu(motelcontrols_textitems);
		DrawSync(0);
		SwapDrawBuffers();
	}
	while ( motelcontrols_selected != -1 );
	return -1;
#endif
	return 0;
}

// [0x1CCDF4] [D]
// NOTE: frontend (guess): resets input device to keyboard and fills the
// Controls menu labels.
void SetupMotelControls(void)
{
	motelcontrols_input_device = 0;
	SetOptionsMotelControls();
}

// [0x1CCE18] [D]
// NOTE: frontend (guess): fills the Controls menu labels from gLangBuffer.
void SetOptionsMotelControls(void)
{
	if ( motelcontrols_input_device != 0 )
	{
		motelcontrols_textitems[2].text = gLangBuffer[115];	// Joystick
		motelcontrols_textitems[7].text = gLangBuffer[motelcontrols_language_indices[motelcontrols_force_feedback]];	// Off/On
	}
	else
	{
		motelcontrols_textitems[2].text = gLangBuffer[114];	// Keyboard
		motelcontrols_textitems[7].text = gLangBuffer[116];	// Not Available
	}
	motelcontrols_textitems[0].text = gLangBuffer[108];	// Control:
	motelcontrols_textitems[1].text = gLangBuffer[109];	// Input device:
	motelcontrols_textitems[3].text = gLangBuffer[110];	// Controls
	motelcontrols_textitems[4].text = gLangBuffer[111];	// Reset to defaults
	motelcontrols_textitems[5].text = gLangBuffer[112];	// Redefine
	motelcontrols_textitems[6].text = gLangBuffer[113];	// Force feedback
}

// [0x1CCEDC] [D]
// NOTE: frontend (guess): pulses the highlight colour of the current
// Controls item.
void FlashMotelControlsItem(void)
{
	if ( motelcontrols_flash_direction != 0 )
	{
		motelcontrols_flash_value -= 16;
		if ( motelcontrols_flash_value < 0 )
		{
			motelcontrols_flash_value = 0;
			motelcontrols_flash_direction = 0;
		}
	}
	else
	{
		motelcontrols_flash_value += 16;
		if ( motelcontrols_flash_value >= 256 )
		{
			motelcontrols_flash_value = 255;
			motelcontrols_flash_direction = 1;
		}
	}
	if ( motelcontrols_selected != -1 )
	{
		motelcontrols_textitems[motelcontrols_itemmap[motelcontrols_selected]].color.r = motelcontrols_flash_value;
		motelcontrols_textitems[motelcontrols_itemmap[motelcontrols_selected]].color.g = motelcontrols_flash_value;
		motelcontrols_textitems[motelcontrols_itemmap[motelcontrols_selected]].color.b = motelcontrols_flash_value;
	}
}

// [0x1CCFCC] [D]
// NOTE: guess empty FE_BUTTON self callback for Input device.
static void motelcontrols__inputdevice_selfunc(int flag)
{
}

// [0x1CCFD4] [D]
// NOTE: guess restores the Controls Input device item colour.
static void motelcontrols__inputdevice_unselfunc(int flag)
{
	motelcontrols_textitems[1].color.r = -1;
	motelcontrols_textitems[1].color.g = -1;
	motelcontrols_textitems[1].color.b = -1;
}

// [0x1CCFF4] [D]
// NOTE: frontend: motel menu item names from the label record each unselfunc
// resets (colour at record+0xC, label at record+8).
static int motelcontrols__inputdevice_choosefunc(void)
{
	motelcontrols_input_device = 0;
	SetOptionsMotelControls();
	return 0;
}

// [0x1CD018] [D]
// NOTE: guess empty FE_BUTTON self callback for Reset to defaults.
static void motelcontrols__resetdefaults_selfunc(int flag)
{
}

// [0x1CD020] [D]
// NOTE: guess restores the Controls Reset to defaults item colour.
static void motelcontrols__resetdefaults_unselfunc(int flag)
{
	motelcontrols_textitems[4].color.r = -1;
	motelcontrols_textitems[4].color.g = -1;
	motelcontrols_textitems[4].color.b = -1;
}

// [0x1CD040] [D]
// NOTE: guess Reset to defaults callback; body is empty.
static int motelcontrols__resetdefaults_choosefunc(void)
{
	return 0;
}

// [0x1CD048] [D]
// NOTE: guess empty FE_BUTTON self callback for Redefine.
static void motelcontrols__redefine_selfunc(int flag)
{
}

// [0x1CD050] [D]
// NOTE: guess restores the Controls Redefine item colour.
static void motelcontrols__redefine_unselfunc(int flag)
{
	motelcontrols_textitems[5].color.r = -1;
	motelcontrols_textitems[5].color.g = -1;
	motelcontrols_textitems[5].color.b = -1;
}

// [0x1CD070] [D]
// NOTE: guess Redefine callback; only refreshes the Controls labels.
static int motelcontrols__redefine_choosefunc(void)
{
	SetOptionsMotelControls();
	return 0;
}

// [0x1CD090] [D]
// NOTE: guess empty FE_BUTTON self callback for Force feedback.
static void motelcontrols__forcefeedback_selfunc(int flag)
{
}

// [0x1CD098] [D]
// NOTE: guess restores the Controls Force feedback item colour.
static void motelcontrols__forcefeedback_unselfunc(int flag)
{
	motelcontrols_textitems[6].color.r = -1;
	motelcontrols_textitems[6].color.g = -1;
	motelcontrols_textitems[6].color.b = -1;
}

// [0x1CD0B8] [D]
// NOTE: guess toggles Force feedback when a joystick is selected.
static int motelcontrols__forcefeedback_choosefunc(void)
{
	if ( motelcontrols_input_device != 0 )
		motelcontrols_force_feedback ^= 1;
	SetOptionsMotelControls();
	return 0;
}

// [0x1CD5A8] [D] [A]
// NOTE: frontend (pc): PC DoMotelOptions - motel Options menu (Music Volume,
// Sfx Volume, Auto Handbrake, Vibration, Accept).
// NOTE: [A] psx-pc: the frames end with MotelEndFrame (VSync(0), DrawSync, SwapDrawBuffers).
int DoMotelOptions(void)
{
	DoMotelCamera(8);
	moteloptions_saved_master_volume = gMasterVolume;
	moteloptions_saved_music_volume = gMusicVolume;
	moteloptions_saved_vibration = gVibration;
	moteloptions_saved_training = gTrainingMode;
	SetupMotelOptions();
	moteloptions_accepted = 0;
	moteloptions_selected = 0;
	on_slider = 1;
	do
	{
		ReadInput();
		if ( motel_camera_moving == 0 )
		{
			moteloptions_selected = MotelMenuKeyControl(moteloptions_buttons, moteloptions_selected);
			FlashMotelOptionsItem();
		}
		StartOfMotelFrame();
		if ( motel_camera_moving == 0 )
		{
			FadeTextToFadeColour();
			DrawMotelMenu(moteloptions_textitems);
		}
		MotelEndFrame();
	}
	while ( moteloptions_selected != -1 && moteloptions_accepted == 0 );
	if ( moteloptions_accepted != 0 )
	{
		motel_saved_music_volume = gMusicVolume;
	}
	else
	{
		gMasterVolume = moteloptions_saved_master_volume;
		gMusicVolume = moteloptions_saved_music_volume;
		gVibration = moteloptions_saved_vibration;
		gTrainingMode = moteloptions_saved_training;
		SetXMVolume(moteloptions_saved_music_volume);
		SetMasterVolume(gMasterVolume);
	}
	ResetMotelMenuItem(9);
	SetTextColour(0, 0, 0);
	SetFade(255, 255, 255, 64);
	DoMotelCamera(3);
	return -1;
#if 0 // the PSX code
	DoMotelCamera(8);
	moteloptions_saved_master_volume = gMasterVolume;
	moteloptions_saved_music_volume = gMusicVolume;
	moteloptions_saved_vibration = gVibration;
	moteloptions_saved_training = gTrainingMode;
	SetupMotelOptions();
	moteloptions_accepted = 0;
	moteloptions_selected = 0;
	on_slider = 1;
	do
	{
		ReadInput();
		VSync(0);
		if ( motel_camera_moving == 0 )
		{
			moteloptions_selected = MotelMenuKeyControl(moteloptions_buttons, moteloptions_selected);
			FlashMotelOptionsItem();
		}
		StartOfMotelFrame();
		if ( motel_camera_moving == 0 )
		{
			FadeTextToFadeColour();
			DrawMotelMenu(moteloptions_textitems);
		}
		DrawSync(0);
		SwapDrawBuffers();
	}
	while ( moteloptions_selected != -1 && moteloptions_accepted == 0 );
	if ( moteloptions_accepted != 0 )
	{
		motel_saved_music_volume = gMusicVolume;
	}
	else
	{
		gMasterVolume = moteloptions_saved_master_volume;
		gMusicVolume = moteloptions_saved_music_volume;
		gVibration = moteloptions_saved_vibration;
		gTrainingMode = moteloptions_saved_training;
		SetXMVolume(moteloptions_saved_music_volume);
		SetMasterVolume(gMasterVolume);
	}
	ResetMotelMenuItem(9);
	SetTextColour(0, 0, 0);
	SetFade(255, 255, 255, 64);
	DoMotelCamera(3);
	return -1;
#endif
}

// [0x1CD780] [D]
// NOTE: frontend (pc): PC SetupMotelOptions - resets items 1/3/5/7 and fills
// values.
void SetupMotelOptions(void)
{
	ResetMotelMenuItem(1);
	ResetMotelMenuItem(3);
	ResetMotelMenuItem(5);
	ResetMotelMenuItem(7);
	SetOptionsMotelOptions();
}

// [0x1CD7C0] [D]
// NOTE: frontend (guess): fills the motel Options values (volumes as %d,
// On/Off).
void SetOptionsMotelOptions(void)
{
	sprintf(moteloptions_sfx_volume_text, "%d", gMasterVolume / 100 + 100);
	sprintf(moteloptions_music_volume_text, "%d", gMusicVolume / 100 + 100);
	moteloptions_textitems[4].text = moteloptions_sfx_volume_text;
	moteloptions_textitems[2].text = moteloptions_music_volume_text;
	if ( (Pads[0].type & 4) != 0 )
	{
		if ( gVibration != 0 )
			moteloptions_textitems[8].text = moteloptions_on_text;
		else
			moteloptions_textitems[8].text = moteloptions_off_text;
	}
	else
	{
		gVibration = 0;
		moteloptions_textitems[8].text = moteloptions_off_text;
	}
	if ( gTrainingMode != 0 )
		moteloptions_textitems[6].text = moteloptions_on_text;
	else
		moteloptions_textitems[6].text = moteloptions_off_text;
}

// [0x1CD90C] [D]
// NOTE: frontend (guess): pulses the highlight colour of the current Options
// item.
void FlashMotelOptionsItem(void)
{
	if ( moteloptions_flash_direction != 0 )
	{
		moteloptions_flash_value -= 16;
		if ( moteloptions_flash_value < 0 )
		{
			moteloptions_flash_value = 0;
			moteloptions_flash_direction = 0;
		}
	}
	else
	{
		moteloptions_flash_value += 16;
		if ( moteloptions_flash_value >= 256 )
		{
			moteloptions_flash_value = 255;
			moteloptions_flash_direction = 1;
		}
	}
	if ( moteloptions_selected != -1 )
	{
		moteloptions_textitems[moteloptions_itemmap[moteloptions_selected]].color.r = moteloptions_flash_value;
		moteloptions_textitems[moteloptions_itemmap[moteloptions_selected]].color.g = moteloptions_flash_value;
		moteloptions_textitems[moteloptions_itemmap[moteloptions_selected]].color.b = moteloptions_flash_value;
	}
}

// [0x1CD9FC] [D]
// NOTE: frontend (guess): sets item colour to white (unhighlight) in the
// Options menu.
void ResetMotelMenuItem(int item)
{
	moteloptions_textitems[item].color.r = -1;
	moteloptions_textitems[item].color.g = -1;
	moteloptions_textitems[item].color.b = -1;
}

// [0x1CDA20] [D]
// NOTE: guess empty FE_BUTTON self callback for Options Accept.
static void moteloptions__accept_selfunc(int flag)
{
}

// [0x1CDA28] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static void moteloptions__accept_unselfunc(int flag)
{
	moteloptions_textitems[9].color.r = -1;
	moteloptions_textitems[9].color.g = -1;
	moteloptions_textitems[9].color.b = -1;
}

// [0x1CDA48] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static int moteloptions__accept_choosefunc(void)
{
	moteloptions_accepted = 1;
	return -2;
}

// [0x1CDA5C] [D]
// NOTE: guess empty FE_BUTTON self callback for Options Vibration.
static void moteloptions__vibration_selfunc(int flag)
{
}

// [0x1CDA64] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static void moteloptions__vibration_unselfunc(int flag)
{
	moteloptions_textitems[7].color.r = -1;
	moteloptions_textitems[7].color.g = -1;
	moteloptions_textitems[7].color.b = -1;
}

// [0x1CDA84] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static int moteloptions__vibration_choosefunc(void)
{
	if ( (Pads[0].type & 4) != 0 )
	{
		gVibration ^= 1;
		SetOptionsMotelOptions();
	}
	return 1;
}

// [0x1CDAC4] [D]
// NOTE: guess empty FE_BUTTON self callback for Options Auto Handbrake.
static void moteloptions__autobrake_selfunc(int flag)
{
}

// [0x1CDACC] [D]
// NOTE: frontend menu handler; name from Driver PC, matched through the PSX
// menu table item order.
static void moteloptions__autobrake_unselfunc(int flag)
{
	moteloptions_textitems[5].color.r = -1;
	moteloptions_textitems[5].color.g = -1;
	moteloptions_textitems[5].color.b = -1;
}

// [0x1CDAEC] [D]
// NOTE: frontend menu handler; name from Driver PC, matched through the PSX
// menu table item order.
static int moteloptions__autobrake_choosefunc(void)
{
	gTrainingMode ^= 1;
	SetOptionsMotelOptions();
	return 1;
}

// [0x1CDB18] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static void moteloptions__sfxvolume_selfunc(int flag)
{
	on_slider = 1;
}

// [0x1CDB28] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static void moteloptions__sfxvolume_unselfunc(int flag)
{
	moteloptions_textitems[3].color.r = -1;
	moteloptions_textitems[3].color.g = -1;
	moteloptions_textitems[3].color.b = -1;
	on_slider = 0;
}

// [0x1CDB50] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static int moteloptions__sfxvolume_choosefunc(void)
{
	return 1;
}

// [0x1CDB58] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static void moteloptions__musicvolume_selfunc(int flag)
{
	on_slider = 1;
}

// [0x1CDB68] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static void moteloptions__musicvolume_unselfunc(int flag)
{
	moteloptions_textitems[1].color.r = -1;
	moteloptions_textitems[1].color.g = -1;
	moteloptions_textitems[1].color.b = -1;
	on_slider = 0;
}

// [0x1CDB90] [D]
// NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from
// the PSX menu table; item not in Driver PC or shared by several items.
static int moteloptions__musicvolume_choosefunc(void)
{
	return 0;
}

// [0x1CDB98] [D]
// NOTE: frontend (guess): motel Options left/right table - sfx volume +100.
void MotelSfxVolumeUp(void)
{
	if ( gMasterVolume < 0 )
	{
		gMasterVolume += 100;
		SetMasterVolume(gMasterVolume);
		SetOptionsMotelOptions();
	}
}

// [0x1CDBD0] [D]
// NOTE: frontend (guess): motel Options left/right table - sfx volume -100.
void MotelSfxVolumeDown(void)
{
	if ( gMasterVolume >= -9999 )
	{
		gMasterVolume -= 100;
		SetMasterVolume(gMasterVolume);
		SetOptionsMotelOptions();
	}
}

// [0x1CDC0C] [D]
// NOTE: frontend (guess): motel Options left/right table - music volume +100
// (SetXMVolume).
void MotelMusicVolumeUp(void)
{
	if ( gMusicVolume < 0 )
	{
		gMusicVolume += 100;
		SetXMVolume(gMusicVolume);
		SetOptionsMotelOptions();
	}
}

// [0x1CDC44] [D]
// NOTE: frontend (guess): motel Options left/right table - music volume -100
// (SetXMVolume).
void MotelMusicVolumeDown(void)
{
	if ( gMusicVolume >= -9999 )
	{
		gMusicVolume -= 100;
		SetXMVolume(gMusicVolume);
		SetOptionsMotelOptions();
	}
}
