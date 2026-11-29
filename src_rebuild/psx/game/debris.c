#include "driver.h"
/* IDA folder: GAME\DEBRIS.C, addresses 0x40BAC-0x46D00.
   Driver 1 PSX - debris, smoke, sparks, leaves, birds and the effect texture lookups.
   Decompiled from IDA; functions carry [0xADDR] [D] marks.
   NOTE: only part of the file is translated so far; the other DEBRIS.C functions are
   still stubs (stubs.c). */

#include "../dr_types.h"

// [0x41E2C] [D]
void InitDebrisNames(void)
{
	GetTextureDetails("SMOKE", &smoke_texture);
	GetTextureDetails("DEBRIS", &debris_texture);

	if ( gDoInterview == 0 )
		GetTextureDetails("LITTER", &litter_texture);

	GetTextureDetails("SUN2", &cop_texture);
	GetTextureDetails("SUN2", &light_texture);
	GetTextureDetails("SKID", &gTyreTexture);
	GetTextureDetails("FLARE1", &flare_texture);
	GetTextureDetails("SPLASH", &sea_texture);
	GetTextureDetails("SWBIRD1", &bird_texture1);
	GetTextureDetails("SWBIRD2", &bird_texture2);
	GetTextureDetails("SUN2", &lensflare_texture);
	GetTextureDetails("SKYSUN", &sun_texture);
	GetTextureDetails("DROP", &drop_texture);
	GetTextureDetails("DIGIT", &digit_texture);
	SetCLUT16Flags(digit_texture.clutid, 6, 0);
	GetTextureDetails("COLLON", &collon_texture);
	GetTextureDetails("JEANS1", &jeans_texture);
	GetTextureDetails("ARM1", &arm1_texture);
	GetTextureDetails("FOREARM1", &forearm1_texture);
	GetTextureDetails("CHEST1", &chest1_texture);
	GetTextureDetails("LOWHEAD", &head1_texture);

	/* the film director icons */
	texture_is_icon = 1;
	GetTextureDetails("ADDCAM", &addcam);
	GetTextureDetails("FRAMEADV", &frameadv);
	GetTextureDetails("AUTO", &autocam);
	GetTextureDetails("CHASEC", &chasecar);
	GetTextureDetails("CHOOSECA", &choosecar);
	GetTextureDetails("CLOCK", &clock);
	GetTextureDetails("DELCAM", &delcam);
	GetTextureDetails("EDITCAM", &editcam);
	GetTextureDetails("FIXEDCA", &fixedcam);
	GetTextureDetails("INCAR", &incar);
	GetTextureDetails("LENSCHA", &lenschan);
	GetTextureDetails("LOOKCAR", &lookcar);
	GetTextureDetails("MOVECMP", &movecam);
	GetTextureDetails("MOVECAM", &movecampos);
	GetTextureDetails("OK", &ok);
	GetTextureDetails("PAUSE", &pause);
	GetTextureDetails("PLAYCAM", &playcam);
	GetTextureDetails("PLAYPAU", &playpause);
	GetTextureDetails("SAVE2CA", &save2card);
	GetTextureDetails("RESTREP", &restart);
	GetTextureDetails("SEA", &debrisTextureInfo);
	texture_is_icon = 0;

	head1_texture.coords.u3 = head1_texture.coords.u0 + 8;
	head1_texture.coords.u1 = head1_texture.coords.u0 + 8;

	if ( GameLevel == 2 || GameLevel == 6 )
	{
		GetTextureDetails("STOPWTCH", &gStopwatchTexture);
		GetTextureDetails("TRAIL", &gGhostTexture);
		GetTextureDetails("ELPAPEL", &gTasksTexture);
		GetTextureDetails("JOYPAD", &gJoypadTexture);
		GetTextureDetails("CROSS", &gCrossTexture);
		GetTextureDetails("LINE", &gLineTexture);
	}

	GetTextureDetails("LIGHTREF", &lightref_texture);
	GetTextureDetails("SUN2", &light_pool_texture);
}
