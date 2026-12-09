#include "driver.h"
/* Driver 1 PSX - motel answerphone.
   IDA folder: FLAT/ANSWERPHONE.C, addresses 0x1CA600-0x1CBA3C.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../frontend/frontend.h"

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct ANSWERPHONE_MESSAGE ANSWERPHONE_MESSAGE;

struct ANSWERPHONE_MESSAGE
{
  int xa_type;
  int mission;
  int xa_file;
  int xa_channel;
};
DR_SIZE(ANSWERPHONE_MESSAGE, 16);
/* ---- end of IDB types ---- */

/* Data at 0x1CF098..0x1CF110, in address order. */
int answerphone_initialized = 0;
int answerphone_highlighted_icon = 0;
int answerphone_current_message = 0;
int answerphone_unplayed_messages = 0;
int answerphone_flash_value = 50;
int answerphone_flash_direction = 20;
/* NOTE: 0x1CF0B0 / 0x1CF0B4 are never read; they look like a second flash value/direction pair. */
static int answerphone_unused_1CF0B0 = 50;
static int answerphone_unused_1CF0B4 = 30;
// NOTE: [A] psx-pc: the text and the icons are where the PC has them on 640 x 480 (the PSX on 512 x 240:
// the text at 200, the icons at x 135, 200, 265, 330 and y 140)
FE_TEXT answerphone_textitems[2] =
{
	{ 50, 430, 0, 1, 0, 0, NULL, { 255, 255, 255, 255 } },
	{ -1, -1, 0, 0, 0, 0, NULL, { 255, 255, 255, 255 } },
};
int answerphone_fade_music = 1;
int answerphone_wait_frames = 0;
int answerphone_rew_x = 142;
int answerphone_play_x = 242;
int answerphone_ffwd_x = 342;
int answerphone_accept_x = 442;
/* the speech of each mission message: MV file * 8 + channel, by the message data (1..41), -1: none.
   NOTE: element 0 is the icon Y coordinate. The IDB type is int[8], but the table goes on up to
   motelsetup_textitems (0x1CF198). Rooms with the messages 42 and 43 only play a render. */
static int answerphone_xa[42] =
{
	350,
	0, 1, 2, 3, 4, 5, -1, 6, 7, 8,
	9, 10, 11, -1, 11, 12, 13, 14, 15, 16,
	17, -1, 18, 20, 21, 21, 22, -1, -1, -1,
	26, 27, 28, 29, 30, 31, 32, 33, 34, 35,
	36,
};

/* 0x1CF288..0x1CF28C. */
int answerphone_message_count = 0;

/* Second motel data block, 0x1D3230..0x1D32CF. */
static TEXTURE_DETAILS answerphone_play_texture;
static TEXTURE_DETAILS answerphone_rew_texture;
static TEXTURE_DETAILS answerphone_accept_texture;
static TEXTURE_DETAILS answerphone_ffwd_texture;
static TEXTURE_DETAILS answerphone_return_texture;
static ANSWERPHONE_MESSAGE answerphone_messages[4];

// [0x1CA600] [D] [A]
// NOTE: the two `_break` calls in the Hex-Rays output are MSVC division guards
// (divide by zero / INT_MIN / -1), not source-level statements; omitted.
// NOTE: [A] psx-pc: the frames end with MotelEndFrame (DrawSync, SwapDrawBuffers).
int DoMotelAnswerphone(void)
{
	int camera_frames;
	int music_step;
	int ret;

	SetFade(0, 0, 0, 64);
	camera_frames = DoMotelCamera(9);
	music_step = (gMusicVolume - 10000) / camera_frames;
	if ( answerphone_initialized == 0 )
		SetupMotelAnswerphone();
	answerphone_highlighted_icon = 1;
	answerphone_current_message = 0;
	answerphone_wait_frames = 0;
	answerphone_fade_music = 1;
	for ( ;; )
	{
		ReadInput();
		ret = CheckMotelAnswerphoneKeys();
		if ( ret != 0 )
			break;
		if ( answerphone_wait_frames == 2 )
		{
			gMusicVolume = -10000;
			SetXMVolume(gMusicVolume);
			answerphone_fade_music = 0;
			if ( answerphone_unplayed_messages > 0 )
				PlayCurrentMessage(1);
		}
		StartOfMotelFrame();
		FadeTextToFadeColour();
		if ( answerphone_fade_music != 0 )
		{
			gMusicVolume += music_step;
			SetXMVolume(gMusicVolume);
		}
		if ( motel_camera_moving == 0 )
		{
			DrawMotelMenu(answerphone_textitems);
			DrawMotelAnswerphone();
			++answerphone_wait_frames;
		}
		MotelEndFrame();
	}
	SetTextColour(0, 0, 0);
	SetFade(0, 0, 0, 64);
	if ( ret != -1 )
		FadeMotel(0, 32);
	return ret;
#if 0 // the PSX code
	int camera_frames;
	int music_step;
	int ret;

	SetFade(0, 0, 0, 64);
	camera_frames = DoMotelCamera(9);
	music_step = (gMusicVolume - 10000) / camera_frames;
	if ( answerphone_initialized == 0 )
		SetupMotelAnswerphone();
	answerphone_highlighted_icon = 1;
	answerphone_current_message = 0;
	answerphone_wait_frames = 0;
	answerphone_fade_music = 1;
	for ( ;; )
	{
		ReadInput();
		ret = CheckMotelAnswerphoneKeys();
		if ( ret != 0 )
			break;
		if ( answerphone_wait_frames == 2 )
		{
			gMusicVolume = -10000;
			SetXMVolume(gMusicVolume);
			answerphone_fade_music = 0;
			if ( answerphone_unplayed_messages > 0 )
				PlayCurrentMessage(1);
		}
		StartOfMotelFrame();
		FadeTextToFadeColour();
		if ( answerphone_fade_music != 0 )
		{
			gMusicVolume += music_step;
			SetXMVolume(gMusicVolume);
		}
		if ( motel_camera_moving == 0 )
		{
			DrawMotelMenu(answerphone_textitems);
			DrawMotelAnswerphone();
			++answerphone_wait_frames;
		}
		DrawSync(0);
		SwapDrawBuffers();
	}
	SetTextColour(0, 0, 0);
	SetFade(0, 0, 0, 64);
	if ( ret != -1 )
		FadeMotel(0, 32);
	return ret;
#endif
}

// [0x1CA7EC] [D]
void SetupMotelAnswerphone(void)
{
	answerphone_highlighted_icon = 1;
	answerphone_current_message = 0;
	answerphone_initialized = 1;
	answerphone_unplayed_messages = answerphone_message_count;
	SetOptionsMotelAnswerphone();
}

// [0x1CA834] [D]
int CheckMotelAnswerphoneKeys(void)
{
	int message_index;

	if ( motel_camera_moving != 0 )
		return 0;
	if ( (paddp & 0x10) != 0 )
	{
		SetFade(0, 0, 0, 64);
		DoMotelCamera(4);
		return -1;
	}
	if ( paddp < 0 )
	{
		if ( --answerphone_highlighted_icon < 0 )
			answerphone_highlighted_icon = 3;
		SetOptionsMotelAnswerphone();
		return 0;
	}
	if ( (paddp & 0x2000) != 0 )
	{
		if ( ++answerphone_highlighted_icon >= 4 )
			answerphone_highlighted_icon = 0;
		SetOptionsMotelAnswerphone();
		return 0;
	}
	if ( (paddp & 0x40) == 0 )
		return 0;
	if ( answerphone_highlighted_icon == 1 )
	{
		message_index = answerphone_current_message;
		PlayCurrentMessage(answerphone_messages[message_index].xa_type);
		return 0;
	}
	if ( answerphone_highlighted_icon < 2 )
	{
		if ( answerphone_highlighted_icon != 0 )
		{
			answerphone_highlighted_icon = 0;
			return 0;
		}
		if ( --answerphone_current_message < 0 )
			answerphone_current_message = answerphone_message_count - 1;
		message_index = answerphone_current_message;
		PlayCurrentMessage(answerphone_messages[message_index].xa_type);
		return 0;
	}
	if ( answerphone_highlighted_icon == 2 )
	{
		if ( ++answerphone_current_message >= answerphone_message_count )
			answerphone_current_message = 0;
		message_index = answerphone_current_message;
		PlayCurrentMessage(answerphone_messages[message_index].xa_type);
		return 0;
	}
	if ( answerphone_highlighted_icon == 3 )
	{
		if ( answerphone_messages[answerphone_current_message].mission != 0 )
		{
			motel_result = answerphone_current_message;
			return 1;
		}
	}
	else
	{
		answerphone_highlighted_icon = 0;
	}
	return 0;
}

// [0x1CAA0C] [D]
void DrawMotelAnswerphone(void)
{
	answerphone_flash_value += answerphone_flash_direction;
	if ( answerphone_flash_value >= 256 )
	{
		answerphone_flash_value = 255;
		answerphone_flash_direction = -answerphone_flash_direction;
	}
	if ( answerphone_flash_value < 0 )
	{
		answerphone_flash_value = 0;
		answerphone_flash_direction = -answerphone_flash_direction;
	}
	if ( answerphone_highlighted_icon != 0 )
		MyDrawIcon(answerphone_rew_x, answerphone_xa[0], &answerphone_rew_texture, 255, 255, 255, 1, 3);
	else
		MyDrawIcon(answerphone_rew_x, answerphone_xa[0], &answerphone_rew_texture,
			answerphone_flash_value, answerphone_flash_value, answerphone_flash_value, 1, 3);
	if ( answerphone_highlighted_icon == 1 )
		MyDrawIcon(answerphone_play_x, answerphone_xa[0], &answerphone_play_texture,
			answerphone_flash_value, answerphone_flash_value, answerphone_flash_value, 0, 3);
	else
		MyDrawIcon(answerphone_play_x, answerphone_xa[0], &answerphone_play_texture, 255, 255, 255, 0, 3);
	if ( answerphone_highlighted_icon == 2 )
		MyDrawIcon(answerphone_ffwd_x, answerphone_xa[0], &answerphone_ffwd_texture,
			answerphone_flash_value, answerphone_flash_value, answerphone_flash_value, 0, 3);
	else
		MyDrawIcon(answerphone_ffwd_x, answerphone_xa[0], &answerphone_ffwd_texture, 255, 255, 255, 0, 3);
	if ( answerphone_highlighted_icon == 3 )
		MyDrawIcon(answerphone_accept_x, answerphone_xa[0], &answerphone_accept_texture,
			answerphone_flash_value, answerphone_flash_value, answerphone_flash_value, 0, 3);
	else
		MyDrawIcon(answerphone_accept_x, answerphone_xa[0], &answerphone_accept_texture, 255, 255, 255, 0, 3);
}

// [0x1CAC70] [D]
// The name of the highlighted icon.
void SetOptionsMotelAnswerphone(void)
{
	char *label;

	if ( answerphone_highlighted_icon == 1 )
		label = gLanguageStrings[GTXT_ReplayCurrentMessage];
	else if ( answerphone_highlighted_icon == 2 )
		label = gLanguageStrings[GTXT_HearNextMessage];
	else if ( answerphone_highlighted_icon == 3 )
		label = gLanguageStrings[GTXT_AcceptMission];
	else
		label = gLanguageStrings[GTXT_HearPreviousMessage];
	answerphone_textitems[0].text = label;
}

// [0x1CACE0] [D] [A]
// NOTE: [A] psx-pc: the frames of the wait for the message end with MotelEndFrame (DrawSync,
// SwapDrawBuffers); the PSX code is kept below.
void PlayCurrentMessage(int type)
{
	int selected_icon;
	ANSWERPHONE_MESSAGE *message;
	int xa_file;
	int xa_channel;
	int play_type;

	selected_icon = answerphone_highlighted_icon;
	if ( type == 4 )
	{
		play_type = 4;
		xa_channel = answerphone_messages[answerphone_current_message].xa_channel;
		xa_file = 0;
		PlayXA(play_type, xa_file, xa_channel);
		--answerphone_unplayed_messages;
		goto wait_for_xa;
	}
	if ( type >= 5 )
	{
		if ( type != 8 )
			return;
		message = &answerphone_messages[answerphone_current_message];
		xa_file = message->xa_file;
		xa_channel = message->xa_channel;
		play_type = 8;
		PlayXA(play_type, xa_file, xa_channel);
		--answerphone_unplayed_messages;
		goto wait_for_xa;
	}
	if ( type != 1 )
		return;
	PlayXA(1, answerphone_unplayed_messages - 1, 0);
wait_for_xa:
	answerphone_highlighted_icon = -1;
	while ( XAPrepared() != 0 )
	{
		ReadInput();
		if ( paddp != 0 )
			StopXA();
		StartOfMotelFrame();
		if ( motel_camera_moving == 0 )
		{
			DrawMotelMenu(answerphone_textitems);
			DrawMotelAnswerphone();
			++answerphone_wait_frames;
		}
		MotelEndFrame();
	}
	answerphone_highlighted_icon = selected_icon;
#if 0 // the PSX code
	int selected_icon;
	ANSWERPHONE_MESSAGE *message;
	int xa_file;
	int xa_channel;
	int play_type;

	selected_icon = answerphone_highlighted_icon;
	if ( type == 4 )
	{
		play_type = 4;
		xa_channel = answerphone_messages[answerphone_current_message].xa_channel;
		xa_file = 0;
		PlayXA(play_type, xa_file, xa_channel);
		--answerphone_unplayed_messages;
		goto wait_for_xa;
	}
	if ( type >= 5 )
	{
		if ( type != 8 )
			return;
		message = &answerphone_messages[answerphone_current_message];
		xa_file = message->xa_file;
		xa_channel = message->xa_channel;
		play_type = 8;
		PlayXA(play_type, xa_file, xa_channel);
		--answerphone_unplayed_messages;
		goto wait_for_xa;
	}
	if ( type != 1 )
		return;
	PlayXA(1, answerphone_unplayed_messages - 1, 0);
wait_for_xa:
	answerphone_highlighted_icon = -1;
	while ( XAPrepared() != 0 )
	{
		ReadInput();
		if ( paddp != 0 )
			StopXA();
		StartOfMotelFrame();
		if ( motel_camera_moving == 0 )
		{
			DrawMotelMenu(answerphone_textitems);
			DrawMotelAnswerphone();
			++answerphone_wait_frames;
		}
		DrawSync(0);
		SwapDrawBuffers();
	}
	answerphone_highlighted_icon = selected_icon;
#endif
}

// [0x1CAE64] [D]
// NOTE: the IDB decompilation walks motel_room with an 8-byte stride; that is one
// MLADDER_MESSAGE_PSX, not one room, so the loop below reads messages[0..3] of the room.
void InitAnswerphoneMessages(void)
{
	int i;
	MLADDER_MESSAGE_PSX *message;
	ANSWERPHONE_MESSAGE *out;
	short type;
	int xa_type;
	int index;

	i = 0;
	message = motel_room->messages;
	out = answerphone_messages;
	answerphone_message_count = 0;
	do
	{
		type = message->type;
		xa_type = 4;
		if ( (type & 4) != 0 || (xa_type = 2, (type & 8) != 0) )
		{
			out->xa_type = xa_type;
			out->mission = 0;
			out->xa_file = 0;
			out->xa_channel = message->data;
			index = answerphone_message_count;
			answerphone_message_count = index + 1;
		}
		else if ( (type & 2) != 0 )
		{
			out->xa_type = 8;
			out->mission = 1;
			out->xa_file = answerphone_xa[message->data] / 8;
			out->xa_channel = answerphone_xa[message->data] % 8;
			index = answerphone_message_count;
			answerphone_message_count = index + 1;
		}
		++out;
		++i;
		++message;
	}
	while ( i < 4 );
}

// [0x1CBA18] [D]
void LoadMotelAnswerphoneIcons(void)
{
	GetTextureDetails("REW", &answerphone_rew_texture);
	GetTextureDetails("FFWD", &answerphone_ffwd_texture);
	GetTextureDetails("PLAY", &answerphone_play_texture);
	GetTextureDetails("ACCEPT", &answerphone_accept_texture);
	GetTextureDetails("RETURN", &answerphone_return_texture);
}
