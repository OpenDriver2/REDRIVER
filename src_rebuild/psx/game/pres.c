#include "driver.h"
/* IDA folder: GAME\PRES.C, addresses 0x1CA270-0x1CA410.
   Driver 1 PSX - text colour fade (pres.c in the PC build).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"



/* Extern data - owned by GAME\TEXT.C (0x97698). */

/* Global state owned by GAME\PRES.C, in address order. */
char gFontFadeR;						/* 0x97680 */
char gFontFadeG;						/* 0x97681 */
char gFontFadeB;						/* 0x97682 */
/* NOTE: gap 0x97683..0x9768B holds other folders' globals. */
int gFontFadeTick;						/* 0x9768C */
int gFontFadeTarget;					/* 0x97690 */

// [0x1CA270] [D]
void SetFade(char r, char g, char b, int frames)
{
	gFontFadeR = r;
	gFontFadeG = g;
	gFontFadeB = b;
	gFontFadeTarget = frames;
	gFontFadeTick = 0;
}

// [0x1CA298] [D]
int FadeTextToFadeColour(void)
{
	int r_delta;
	char r_step;
	int g_delta;
	int g_step;
	int b_delta;

	if ( gFontFadeTick == gFontFadeTarget )
	{
		SetTextColour(0, 0, 0);
		return 0;
	}

	r_delta = (gFontFadeR - gFontColour.r) * gFontFadeTick;
	r_step = (char)(r_delta / gFontFadeTarget);
	g_delta = (gFontFadeG - gFontColour.g) * gFontFadeTick;
	g_step = g_delta / gFontFadeTarget;
	b_delta = (gFontFadeB - gFontColour.b) * gFontFadeTick;
	SetTextColour(gFontColour.r + r_step, gFontColour.g + g_step, gFontColour.b + b_delta / gFontFadeTarget);
	++gFontFadeTick;
	return 1;
}
