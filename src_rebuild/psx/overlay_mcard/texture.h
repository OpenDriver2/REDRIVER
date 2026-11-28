/* texture.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_OVERLAY_MCARD_TEXTURE_H
#define DR_OVERLAY_MCARD_TEXTURE_H

extern FE_TPAGE feTPages[32];                                                   /* 0xEFC08 */

void LoadCardIcon(u_long *image, u_long *clut, short card, short block);        /* 0xEAAFC */
void LoadTextureDetails(char *filename);                                        /* 0xEC508 */
void LoadFrontendTPage(int page, int slot);                                     /* 0xEC550 */
void FindTextureDetail(char *name, TEXTURE_DETAILS *info);                      /* 0xEC6BC */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
