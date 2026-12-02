/* takearide.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FRONTEND_TAKEARIDE_H
#define DR_FRONTEND_TAKEARIDE_H

extern int cityselect_state;                                                    /* 0x1CDEDC */

int SelectCity(void);                                                           /* 0x1C41D8 */
void SetupCityPictures(void);                                                   /* 0x1C4810 */
void DrawCityPicture(void);                                                     /* 0x1C49C8 */
/* ---- hand-written, kept by gen_headers.py ---- */
extern FE_POLY cityselect_polyitems[2];
extern FE_TEXT cityselect_textitems[6];
extern char *cityselect_citynames[4];
/* ---- end of hand-written ---- */

#endif
