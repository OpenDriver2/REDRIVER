/* spool.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_SPOOL_H
#define DR_GAME_SPOOL_H

void test_changemode(void);                                                     /* 0x32DEC */
int check_regions_present(void);                                                /* 0x32F98 */
void FEInitCdIcon(void);                                                        /* 0x3336C */
void CheckValidSpoolData(void);                                                 /* 0x334B4 */
void UpdateSpool(void);                                                         /* 0x33604 */
void InitSpooling(void);                                                        /* 0x337D4 */
void SendTPage(void);                                                           /* 0x33870 */
void SpoolSYNC(void);                                                           /* 0x33AF8 */
int LoadInAreaTSets(int area);                                                  /* 0x33B10 */
void SendSBK(void);                                                             /* 0x33D18 */
void init_spooled_models(void);                                                 /* 0x33E54 */
void SetupModels(void);                                                         /* 0x33F5C */
void CheckLoadAreaData(int cellx, int cellz);                                   /* 0x33F9C */
void ClearRegion(int target_region);                                            /* 0x34204 */
int LoadRegionData(int region, int targetRegion);                               /* 0x342D4 */
char *ProcessSpoolInfoLump(SXYPAIR *lumpData);                                  /* 0x346C8 */
void stopgame(void);                                                            /* 0x34808 */
void GotRegion(void);                                                           /* 0x3490C */
void data_cb_textures(void);                                                    /* 0x3497C */
void ready_cb_textures(unsigned char intr, unsigned char *result);              /* 0x34B18 */
void ready_cb_regions(unsigned char intr, unsigned char *result);               /* 0x34C74 */
void data_cb_regions(void);                                                     /* 0x34D74 */
void data_cb_soundbank(void);                                                   /* 0x34EE4 */
void ready_cb_soundbank(unsigned char intr, unsigned char *result);             /* 0x35044 */
void data_cb_misc(void);                                                        /* 0x35174 */
void ready_cb_misc(unsigned char intr, unsigned char *result);                  /* 0x352D4 */
void StartSpooling(void);                                                       /* 0x35394 */
void GotRoadMapDataRegion(void);                                                /* 0x3542C */
void GotRoadMapInfoRegion(void);                                                /* 0x354D8 */
int unpack_cellpointers(void);                                                  /* 0x35558 */
void Unpack_CellPtrs(void);                                                     /* 0x3575C */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
