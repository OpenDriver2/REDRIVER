#include "driver.h"
/* Driver 1 PSX - motel icon drawing ("fudge" sprites).
   IDA folder: FLAT/FUDGE.C, address 0x1CA408.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include "../dr_types.h"

// [0x1CA408] [D]
// NOTE: `mirror` is present in the IDB signature but unused by the body.
// LIBGPU: setSprt(primptr), setSemiTrans(primptr, 1), addPrimOT(db->ot, 1, primptr),
// setPolyFT3(primptr2), setSemiTrans(primptr2, 1), addPrim(db->ot, primptr2).
void MyDrawIcon(short x, short y, TEXTURE_DETAILS *texture,
	unsigned char red, unsigned char green, unsigned char blue, int mirror, unsigned char blend)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	SPRT *primptr;
	DB *db1;
	POLY_FT3 *primptr2;
	DB *db2;

	primptr = (SPRT *)current->primptr;
	setSprt(primptr);
	primptr->r0 = red;
	primptr->g0 = green;
	primptr->b0 = blue;
	primptr->x0 = x;
	primptr->y0 = y;
	setSemiTrans(primptr, 1);
	primptr->u0 = texture->coords.u0;
	primptr->v0 = texture->coords.v0;
	primptr->w = texture->coords.u1 - texture->coords.u0 + 1;
	db1 = current;
	primptr->h = texture->coords.v2 - texture->coords.v0 + 1;
	primptr->clut = texture->clutid;
	addPrimOT(db1->ot, 1, primptr);

	primptr2 = (POLY_FT3 *)(db1->primptr + sizeof(SPRT));
	db1->primptr = (char *)primptr2;
	setPolyFT3(primptr2);
	primptr2->x0 = -1;
	primptr2->y0 = -1;
	primptr2->x1 = -1;
	primptr2->y1 = -1;
	primptr2->x2 = -1;
	primptr2->y2 = -1;
	setSemiTrans(primptr2, 1);
	if ( blend == 3 )
		primptr2->tpage = GetTPage(0, 0, 576, 0);
	else
		primptr2->tpage = texture->tpageid;
	db2 = current;
	addPrim(&db2->ot[0], primptr2);
	db2->primptr += sizeof(POLY_FT3);
#endif
}
