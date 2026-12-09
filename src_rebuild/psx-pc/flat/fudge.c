#include "driver.h"
/* Driver 1 PSX - motel icon drawing ("fudge" sprites).
   IDA folder: FLAT/FUDGE.C, address 0x1CA408.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"
#include "../game/draw2d.h"

// [0x1CA408] [D] [A]
// NOTE: `mirror` is present in the IDB signature but unused by the body.
// LIBGPU: setSprt(primptr), setSemiTrans(primptr, 1), addPrimOT(db->ot, 1, primptr),
// setPolyFT3(primptr2), setSemiTrans(primptr2, 1), addPrim(db->ot, primptr2).
// NOTE: [A] psx-pc: the SPRT through the 2D drawing with the tpage of the icon set right before it. The PSX
// set it with an off-screen POLY_FT3 at OT 0, drawn after the sprites of OT 1, so a sprite took the
// tpage current then.
// NOTE: [A] psx-pc: x, y are of the PC motel, 640 x 480 (D2_SetHud, in the middle of a window wider than
// 4:3 as the PC motel_xoffset): a texel is a pixel of it, as on the PC, whose icons are as large.
void MyDrawIcon(short x, short y, TEXTURE_DETAILS *texture,
	unsigned char red, unsigned char green, unsigned char blue, int mirror, unsigned char blend)
{
	unsigned short tpage;

	if ( blend == 3 )
		tpage = GetTPage(0, 0, 576, 0);
	else
		tpage = texture->tpageid;

	D2_SetHud(D2_HUD_CENTRE);

	/* added last, drawn first: the icon's tpage, then the sprite */
	D2_AddSprite(1, D2_SEMITRANS, x, y,
		texture->coords.u1 - texture->coords.u0 + 1, texture->coords.v2 - texture->coords.v0 + 1,
		texture->coords.u0, texture->coords.v0, texture->clutid, D2_RGB(red, green, blue));
	D2_AddDrawMode(1, tpage);
	D2_End();

	D2_SetHud(D2_HUD_OFF);
}
