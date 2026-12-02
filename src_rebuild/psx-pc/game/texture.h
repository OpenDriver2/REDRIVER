/* texture.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_TEXTURE_H
#define DR_GAME_TEXTURE_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct TPAN TPAN;
typedef struct TEXINF TEXINF;
typedef struct TP TP;

struct TPAN
{
  unsigned char texture_page;
  unsigned char texture_number;
};
DR_SIZE(TPAN, 2);

struct TEXINF
{
  unsigned short id;
  unsigned short nameoffset;
  unsigned char x;
  unsigned char y;
  unsigned char width;
  unsigned char height;
};
DR_SIZE(TEXINF, 8);

struct TP
{
  unsigned int flags;
  unsigned int offset;
};
DR_SIZE(TP, 8);
/* ---- end of IDB types ---- */

extern unsigned short texture_pages[128];                                       /* 0x86F30 */
extern unsigned short texture_cluts[128][32];                                   /* 0x87030 */
extern int ShinyTexturePage;                                                    /* 0x974B4 */
extern XYPAIR *speclist;                                                        /* 0x97548 */
extern int icon_tpage;                                                          /* 0x9754C */
extern RECT16 clutpos;                                                          /* 0x97550 */
extern int texamount;                                                           /* 0x97558 */
extern int tpage_amount;                                                        /* 0x9755C */
extern int slotsused;                                                           /* 0x97560 */
extern TP *tpage_position;                                                      /* 0x97564 */
extern int nspecpages;                                                          /* 0x97570 */
extern RECT16 tpage;                                                            /* 0x97574 */
extern int NoTextureMemory;                                                     /* 0x9757C */
extern int icons_sector;                                                        /* 0x97580 */
extern int icons_nsectors;                                                      /* 0x97584 */
extern int icons_tpage2send;                                                    /* 0x97588 */
extern int nperms;                                                              /* 0x9758C */
extern int icons_slot;                                                          /* 0x97590 */
extern XYPAIR *permlist;                                                        /* 0x97594 */
extern RECT16 icons_clutpos;                                                    /* 0x97598 */
extern RECT16 mapclutpos;                                                       /* 0x975A0 */
extern RECT16 MapRect;                                                          /* 0x975F0 */
extern RECT16 fontclutpos;                                                      /* 0x976A4 */
extern DVECTOR slot_clutpos[15];                                                /* 0xBE1BC */
extern u_char tpageloaded[128];                                                 /* 0xBE278 */
extern int tpage_texamts[128];                                                  /* 0xBE2F8 */
extern u_char tpageslots[15];                                                   /* 0xBE4F8 */
extern TEXINF *tpage_ids[128];                                                  /* 0xBE508 */
extern DVECTOR slot_tpagepos[15];                                               /* 0xBE708 */

void InitTextureNames(void);                                                    /* 0x317B0 */
void IncrementClutNum(RECT16 *clut);                                            /* 0x516AC */
void LoadTPageAndCluts(RECT16 *tpage, RECT16 *cluts, int tpage2send, char *tpageaddress);/* 0x516E4 */
int ModelUsesTPage(MODEL *model, int tpageId);                                  /* 0x51898 */
TEXINF *GetTEXINFName(char *name, TPAN *tpan);                                  /* 0x5192C */
char *ProcessTextureInfo(TP *lumpPtr);                                          /* 0x51A40 */
void LoadPermanentTPages(int *sector);                                          /* 0x51ADC */
void ReloadIcons(void);                                                         /* 0x52198 */
int GetTextureDetails(char *name, TEXTURE_DETAILS *info);                       /* 0x52240 */
/* ---- hand-written, kept by gen_headers.py ---- */
void frontend__GetTextureDetails(char *name, TEXTURE_DETAILS *info);
/* ---- end of hand-written ---- */

#endif
