#include "driver.h"
/* Driver 1 PSX - frontend sound options (and the pause-menu music volume handlers).
   IDA folder: FRONTEND\SOUNDOPTIONS.C.
   Functions: 0x6C020-0x6C078 and 0x1C35F4-0x1C6DDC; data: 0x1C0698-0x1C06F0
   (strings), 0x1CE8A8-0x1CE9E4 (menu tables), 0x1D2C70-0x1D2D10 (slider polys),
   0x1D2E38-0x1D2E40 (saved volumes).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"
#include "pcoptions.h"		/* [A] psx-pc */
#include "config.h"
#include "eax/pcsound.h"

/* Menu strings (0x1C0698..0x1C06F0), in address order.
   NOTE: unk_1C0698 is four zero bytes (empty string). */
static char sound_empty_text[4] = "";		/* 0x1C0698 */

/* 0x1CE8A8: two slider pictures per row plus terminator. */
static FE_POLY sound_polyitems[5] =
{
	{ 452, 200, "SLIDEPSX", 1, 0, 0, { 255, 255, 255, 255 }, 5 },
	{ 454, 200, "BUTTPSX", 1, 0, 0, { 255, 255, 255, 255 }, 4 },
	{ 452, 225, "SLIDEPSX", 1, 0, 0, { 255, 255, 255, 255 }, 5 },
	{ 454, 225, "BUTTPSX", 1, 0, 0, { 255, 255, 255, 255 }, 4 },
	{   0,   0, sound_empty_text, 4, 0, 0, { 0, 0, 0, 0 }, 1 },
};

/* 0x1CE90C: title, Music volume, Effects volume, Accept, terminator. */
// NOTE: [A] psx-pc: the settings of the PC Sound screen that psx-pc has are added (the name and the value
// of each, after Accept), Accept is under them (260 on the PSX)
static FE_TEXT sound_textitems[11] =
{
	{  40, 150, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  60, 200, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  60, 225, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 320, 335, 2, 2, 0, 0, NULL, { 255, 255, 255, 255 } },
	{  60, 250, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 580, 250, 2, 1, 0, 0, sound_empty_text, { 255, 255, 255, 255 } },
	{  60, 275, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 580, 275, 2, 1, 0, 0, sound_empty_text, { 255, 255, 255, 255 } },
	{  60, 300, 2, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ 580, 300, 2, 1, 0, 0, sound_empty_text, { 255, 255, 255, 255 } },
	{  -1,  -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};

/* Forward declarations for the handlers in the menu table. */
static void sound__accept_selfunc(int flag);
static void sound__accept_unselfunc(int flag);
static int sound__accept_choosefunc(void);
static void sound__effectsvolume_selfunc(int flag);
static void sound__effectsvolume_unselfunc(int flag);
static int sound__effectsvolume_choosefunc(void);
static void sound__musicvolume_selfunc(int flag);
static void sound__musicvolume_unselfunc(int flag);
static int sound__musicvolume_choosefunc(void);
static void sound__pc_selfunc(int flag);
static void sound__pc_unselfunc(int flag);
static int sound__pc_choosefunc(void);

#define SOUND_ITEMS		6		/* [A] psx-pc: the menu items */
#define SOUND_REVERB	3		/* the first one added */
#define SOUND_DOPPLER	4
#define SOUND_SPEAKERS	5
#define SOUND_PC_TEXT(item)	(4 + ((item) - SOUND_REVERB) * 2)

/* 0x1CE95C: 3 menu items, then 4 left/right slider callbacks (indices 3-6).
   NOTE: the callbacks return int in IDA; cast to FE_BUTTON.selfunc (void) as
   HandleMenu ignores the result. */
// NOTE: [A] psx-pc: 3 items are added after Accept (3-5), the slider callbacks are 6-9
static FE_BUTTON sound_menufunc[SOUND_ITEMS + 4] =
{
	{ sound__musicvolume_selfunc, sound__musicvolume_unselfunc, sound__musicvolume_choosefunc, 8, 9, 2, 1 },
	{ sound__effectsvolume_selfunc, sound__effectsvolume_unselfunc, sound__effectsvolume_choosefunc, 6, 7, 0, 3 },
	{ sound__accept_selfunc, sound__accept_unselfunc, sound__accept_choosefunc, 2, 2, 5, 0 },
	{ sound__pc_selfunc, sound__pc_unselfunc, sound__pc_choosefunc, 3, 3, 1, 4 },
	{ sound__pc_selfunc, sound__pc_unselfunc, sound__pc_choosefunc, 4, 4, 3, 5 },
	{ sound__pc_selfunc, sound__pc_unselfunc, sound__pc_choosefunc, 5, 5, 4, 2 },
	{ (void (*)(int))EffectsVolumeDown, 0, 0, 0, 0, 0, 0 },
	{ (void (*)(int))EffectsVolumeUp, 0, 0, 0, 0, 0, 0 },
	{ (void (*)(int))MusicVolumeDown, 0, 0, 0, 0, 0, 0 },
	{ (void (*)(int))MusicVolumeUp, 0, 0, 0, 0, 0, 0 },
};

/* 0x1CE9CC / 0x1CE9D0: IDA has no name for this pair (Off, On).
   0x1CE9D4 / 0x1CE9E0: HandleMenu index and the forced-update flag. */
static int sound_onoff_texts[2] = { GTXT_Off, GTXT_On };
static int sound_selection = 0;
static char force_volume_slider_update = 0;

/* 0x1D2C70..0x1D2D0F: four all-zero POLY_FT4s at startup, shared with
   SetupSliders/DrawSliders in FEMAIN.C (UpdateVolumeSliders writes their geometry).
   [0] is the effects (master) volume, [1] the music volume; DrawSliders steps
   through them with a pointer, so each pair is an array. */
/* NOTE: [A] psx-pc: FE_QUAD for the POLY_FT4 (femain.h) */
FE_QUAD slider_bar[2];			/* 0x1D2C70: IDA slider_master_bar, slider_music_bar */
FE_QUAD slider_knob[2];			/* 0x1D2CC0: IDA slider_master_knob, slider_music_knob */

/* 0x1D2E38 / 0x1D2E3C: saved volumes, restored on Cancel. */
static int sound_saved_music_volume = 0;
static int sound_saved_master_volume = 0;
static int sound_saved_reverb;		/* [A] psx-pc */
static int sound_saved_doppler;
static int sound_saved_speakers;

/* [0x6C020] [D]
   NOTE: guessed name - pause menu item select/unselect handler (menu table 0x8c3bc..) */
void musicvolume_selfunc(void)
{
	VolumeSlider = 2;
}

/* [0x6C030] [D]
   NOTE: guessed name - pause menu item select/unselect handler (menu table 0x8c3bc..) */
void musicvolume_unselfunc(void)
{
	VolumeSlider = 0;
	ActiveMenuText[ActiveMenuItem].r = 255;
	ActiveMenuText[ActiveMenuItem].g = 255;
	ActiveMenuText[ActiveMenuItem].b = 255;
}

/* [0x1C35F4] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
void options__audio_selfunc(int flag)
{
	options_textitems[1].font = 1;
}

/* [0x1C3604] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
void options__audio_unselfunc(int flag)
{
	options_textitems[1].font = 0;
}

/* [0x1C3610] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
int options__audio_choosefunc(void)
{
	int result;

	FEOpenCloseScreen(0, options_textitems, 0);
	result = SelectAudioOptions();
	FEOpenCloseScreen(0, options_textitems, 1);
	return result;
}

// [A]
// The values of the items added.
static void SetPCSoundOptions(void)
{
	sound_textitems[SOUND_PC_TEXT(SOUND_REVERB) + 1].text = gLanguageStrings[sound_onoff_texts[gUseReverb != 0]];
	sound_textitems[SOUND_PC_TEXT(SOUND_DOPPLER) + 1].text = gLanguageStrings[sound_onoff_texts[gUseDoppler != 0]];
	sound_textitems[SOUND_PC_TEXT(SOUND_SPEAKERS) + 1].text = gLanguageStrings[pc_speaker_texts[gAudioSpeakerMode]];
}

// [A]
// The items added share their handlers: sound_selection is the new item here.
static void sound__pc_selfunc(int flag)
{
	sound_textitems[SOUND_PC_TEXT(sound_selection)].font = 3;
	sound_textitems[SOUND_PC_TEXT(sound_selection) + 1].font = 3;
}

// [A]
// All of them are unselected (HandleMenu and FESetMenu select the new one after it).
static void sound__pc_unselfunc(int flag)
{
	int i;

	for (i = SOUND_PC_TEXT(SOUND_REVERB); i <= SOUND_PC_TEXT(SOUND_SPEAKERS) + 1; i++)
		sound_textitems[i].font = 2;
}

// [A]
// The frontend has no reverb: the next SetReverbEnvironment takes gUseReverb.
static int sound__pc_choosefunc(void)
{
	if (sound_selection == SOUND_REVERB)
	{
		gUseReverb = gUseReverb == 0;
	}
	else if (sound_selection == SOUND_DOPPLER)
	{
		gUseDoppler = gUseDoppler == 0;
		SetSoundSystemDoppler(gUseDoppler);
	}
	else
	{
		if (++gAudioSpeakerMode == PC_SPEAKER_MODES)
			gAudioSpeakerMode = 0;

		SetSoundSystemMode(gAudioSpeakerMode);
	}

	SetPCSoundOptions();
	return 0;
}

// [A]
// The texts of the menu, filled when it opens as on the PC.
static void SetupAudioOptions(void)
{
	sound_textitems[0].text = gLanguageStrings[GTXT_SoundTitle];
	sound_textitems[1].text = gLanguageStrings[GTXT_MusicVolume];
	sound_textitems[2].text = gLanguageStrings[GTXT_EffectsVolume];
	sound_textitems[3].text = gLanguageStrings[GTXT_AcceptChanges];
	sound_textitems[4].text = gLanguageStrings[GTXT_EnvironmentalAudio];
	sound_textitems[6].text = gLanguageStrings[GTXT_DopplerEffect];
	sound_textitems[8].text = gLanguageStrings[GTXT_Speakers];
}

/* [0x1C6748] [D] [A]
   NOTE: frontend (pc): runs the Sound menu. */
// NOTE: [A] psx-pc: with the items added (SetPCSoundOptions); Accept writes them into config.ini
int SelectAudioOptions(void)
{
	int result;

	force_volume_slider_update = 1;
	SetupSliders();
	UpdateVolumeSliders();
	force_volume_slider_update = 0;
	sound_selection = 0;
	SetPCSoundOptions();
	FESetMenu(sound_menufunc, SOUND_ITEMS, 0);
	SetupAudioOptions();
	FEOpenCloseScreen(sound_polyitems, sound_textitems, 1);
	sound_saved_music_volume = gMusicVolume;
	sound_saved_master_volume = gMasterVolume;
	sound_saved_reverb = gUseReverb;
	sound_saved_doppler = gUseDoppler;
	sound_saved_speakers = gAudioSpeakerMode;
	for ( ;; )
	{
		ReadInput();
		result = HandleMenu(sound_menufunc, &sound_selection);
		if (result != 0)
			break;
		DrawFrontend();
		DrawSliders(2);
		DrawMenu(sound_textitems);
		EndFrame();
	}
	FEOpenCloseScreen(sound_polyitems, sound_textitems, 0);
	if (result == -1)
	{
		gMusicVolume = sound_saved_music_volume;
		gMasterVolume = sound_saved_master_volume;
		SetXAVolume(sound_saved_music_volume);
		SetMasterVolume(gMasterVolume);

		gUseReverb = sound_saved_reverb;
		gUseDoppler = sound_saved_doppler;
		SetSoundSystemDoppler(gUseDoppler);

		if (gAudioSpeakerMode != sound_saved_speakers)
		{
			gAudioSpeakerMode = sound_saved_speakers;
			SetSoundSystemMode(gAudioSpeakerMode);
		}
	}
	else
	{
		SaveConfig();
	}
	return 0;
}

/* [0x1C6894] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void sound__accept_selfunc(int flag)
{
	sound_textitems[3].font = 3;
}

/* [0x1C68A4] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void sound__accept_unselfunc(int flag)
{
	sound_textitems[3].font = 2;
}

/* [0x1C68B4] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static int sound__accept_choosefunc(void)
{
	return 1;
}

/* [0x1C68BC] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void sound__effectsvolume_selfunc(int flag)
{
	PauseXM();
	StartSound(0, 0, 1, gMasterVolume, 4096);
	sound_textitems[2].font = 3;
	on_slider = 1;
}

/* [0x1C6910] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void sound__effectsvolume_unselfunc(int flag)
{
	if (gFESettingMenu == 0)
		StopChannel(0);
	sound_textitems[2].font = 2;
	on_slider = 0;
}

/* [0x1C694C] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static int sound__effectsvolume_choosefunc(void)
{
	return 0;
}

/* [0x1C6954] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void sound__musicvolume_selfunc(int flag)
{
	sound_textitems[1].font = 3;
	on_slider = 1;
}

/* [0x1C6970] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static void sound__musicvolume_unselfunc(int flag)
{
	sound_textitems[1].font = 2;
	on_slider = 0;
}

/* [0x1C6988] [D]
   NOTE: frontend menu handler, name in the PC scheme (menu._item_kind) from the PSX
   menu table; item not in Driver PC or shared by several items. */
static int sound__musicvolume_choosefunc(void)
{
	return 0;
}

/* [0x1C6990] [D] [A]
   NOTE: frontend (guess): recomputes the Sound menu slider polys from
   gMasterVolume/gMusicVolume. */
// NOTE: [A] psx-pc: the same corners in the FE_QUAD (x0..x3, u0..u3 as v[0..3]).
int UpdateVolumeSliders(void)
{
	int result = force_volume_slider_update;
	int offset;
	FE_QUAD *bar;
	FE_QUAD *knob;

	if (effectsSliderActive || result)
	{
		bar = &slider_bar[0];
		knob = &slider_knob[0];
		bar->v[0].x = 226;
		bar->v[0].y = 225;
		bar->v[1].y = 225;
		bar->v[2].x = 226;
		knob->v[0].y = 225;
		knob->v[1].y = 225;
		bar->v[1].x = bar->v[1].u - bar->v[0].u + 226;
		bar->v[2].y = bar->v[2].v - bar->v[0].v + 225;
		bar->v[3].x = bar->v[1].x;
		bar->v[3].y = bar->v[2].y;
		knob->v[2].y = knob->v[2].v - knob->v[0].v + 225;
		offset = ((gMasterVolume + 10000) * (((bar->v[1].u - bar->v[0].u) << 12) / 10000)) >> 12;
		knob->v[1].x = offset + knob->v[1].u - knob->v[0].u + 227;
		knob->v[0].x = offset + 227;
		knob->v[2].x = offset + 227;
		knob->v[3].x = knob->v[1].x;
		knob->v[3].y = knob->v[2].y;
	}
	if (musicSliderActive || result)
	{
		bar = &slider_bar[1];
		knob = &slider_knob[1];
		bar->v[0].x = 226;
		bar->v[0].y = 200;
		bar->v[1].y = 200;
		bar->v[2].x = 226;
		knob->v[0].y = 200;
		knob->v[1].y = 200;
		bar->v[1].x = bar->v[1].u - bar->v[0].u + 226;
		bar->v[2].y = bar->v[2].v - bar->v[0].v + 200;
		bar->v[3].x = bar->v[1].x;
		bar->v[3].y = bar->v[2].y;
		knob->v[2].y = knob->v[2].v - knob->v[0].v + 200;
		offset = ((gMusicVolume + 10000) * (((bar->v[1].u - bar->v[0].u) << 12) / 10000)) >> 12;
		knob->v[0].x = offset + 227;
		knob->v[1].x = offset + knob->v[1].u - knob->v[0].u + 227;
		knob->v[2].x = offset + 227;
		knob->v[3].x = knob->v[1].x;
		knob->v[3].y = knob->v[2].y;
		return knob->v[2].v - knob->v[0].v + 200;
	}
	return result;
#if 0 // the PSX code
	int result = force_volume_slider_update;
	int offset;

	if (effectsSliderActive || result)
	{
		slider_bar[0].x0 = 226;
		slider_bar[0].y0 = 225;
		slider_bar[0].y1 = 225;
		slider_bar[0].x2 = 226;
		slider_knob[0].y0 = 225;
		slider_knob[0].y1 = 225;
		slider_bar[0].x1 = slider_bar[0].u1 - slider_bar[0].u0 + 226;
		slider_bar[0].y2 = slider_bar[0].v2 - slider_bar[0].v0 + 225;
		slider_bar[0].x3 = slider_bar[0].x1;
		slider_bar[0].y3 = slider_bar[0].y2;
		slider_knob[0].y2 = slider_knob[0].v2 - slider_knob[0].v0 + 225;
		offset = ((gMasterVolume + 10000) * (((slider_bar[0].u1 - slider_bar[0].u0) << 12) / 10000)) >> 12;
		slider_knob[0].x1 = offset + slider_knob[0].u1 - slider_knob[0].u0 + 227;
		slider_knob[0].x0 = offset + 227;
		slider_knob[0].x2 = offset + 227;
		slider_knob[0].x3 = slider_knob[0].x1;
		slider_knob[0].y3 = slider_knob[0].y2;
	}
	if (musicSliderActive || result)
	{
		slider_bar[1].x0 = 226;
		slider_bar[1].y0 = 200;
		slider_bar[1].y1 = 200;
		slider_bar[1].x2 = 226;
		slider_knob[1].y0 = 200;
		slider_knob[1].y1 = 200;
		slider_bar[1].x1 = slider_bar[1].u1 - slider_bar[1].u0 + 226;
		slider_bar[1].y2 = slider_bar[1].v2 - slider_bar[1].v0 + 200;
		slider_bar[1].x3 = slider_bar[1].x1;
		slider_bar[1].y3 = slider_bar[1].y2;
		slider_knob[1].y2 = slider_knob[1].v2 - slider_knob[1].v0 + 200;
		offset = ((gMusicVolume + 10000) * (((slider_bar[1].u1 - slider_bar[1].u0) << 12) / 10000)) >> 12;
		slider_knob[1].x0 = offset + 227;
		slider_knob[1].x1 = offset + slider_knob[1].u1 - slider_knob[1].u0 + 227;
		slider_knob[1].x2 = offset + 227;
		slider_knob[1].x3 = slider_knob[1].x1;
		slider_knob[1].y3 = slider_knob[1].y2;
		return slider_knob[1].v2 - slider_knob[1].v0 + 200;
	}
	return result;
#endif
}

/* [0x1C6C3C] [D]
   NOTE: frontend (guess): effects volume +100 (gMasterVolume), from the Sound
   menu left/right table. */
int EffectsVolumeUp(void)
{
	int result = effectsSliderActive;

	if (effectsSliderActive)
	{
		result = gMasterVolume + 100;
		if (gMasterVolume < 0)
		{
			gMasterVolume += 100;
			if (result > 0)
				gMasterVolume = 0;
			SetMasterVolume(gMasterVolume);
			SetChannelVolume(0, gMasterVolume);
			return UpdateVolumeSliders();
		}
	}
	return result;
}

/* [0x1C6CA8] [D]
   NOTE: frontend (guess): effects volume -100 (gMasterVolume). */
int EffectsVolumeDown(void)
{
	int result = effectsSliderActive;

	if (effectsSliderActive)
	{
		result = gMasterVolume - 100;
		if (gMasterVolume >= -9999)
		{
			gMasterVolume -= 100;
			if (result < -10000)
				gMasterVolume = -10000;
			SetMasterVolume(gMasterVolume);
			SetChannelVolume(0, gMasterVolume);
			return UpdateVolumeSliders();
		}
	}
	return result;
}

/* [0x1C6D20] [D]
   NOTE: frontend (guess): music volume +100 (gMusicVolume, SetXAVolume). */
int MusicVolumeUp(void)
{
	int result = musicSliderActive;

	if (musicSliderActive)
	{
		result = gMusicVolume + 100;
		if (gMusicVolume < 0)
		{
			gMusicVolume += 100;
			if (result > 0)
				gMusicVolume = 0;
			SetXAVolume(gMusicVolume);
			return UpdateVolumeSliders();
		}
	}
	return result;
}

/* [0x1C6D78] [D]
   NOTE: frontend (guess): music volume -100 (gMusicVolume, SetXAVolume). */
int MusicVolumeDown(void)
{
	int result = musicSliderActive;

	if (musicSliderActive)
	{
		result = gMusicVolume - 100;
		if (gMusicVolume >= -9999)
		{
			gMusicVolume -= 100;
			if (result < -10000)
				gMusicVolume = -10000;
			SetXAVolume(gMusicVolume);
			return UpdateVolumeSliders();
		}
	}
	return result;
}
