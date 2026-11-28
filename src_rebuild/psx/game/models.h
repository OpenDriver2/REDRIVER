/* models.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_MODELS_H
#define DR_GAME_MODELS_H

extern int num_models_in_pack;                                                  /* 0x97370 */
extern MODEL *gCarCleanModelPtr[4];                                             /* 0xA1AB0 */
extern MODEL *gCarDamModelPtr[4];                                               /* 0xA1AD0 */
extern MODEL *gCarLowModelPtr[4];                                               /* 0xA1AE0 */

void ProcessMDSLump(int *lumpFile);                                             /* 0x52434 */
void ProcessCarModelLump(int lumpPtr);                                          /* 0x527BC */
MODEL *GetCarModel(char *src, int keepPolyBlock, int keepPointNormals);         /* 0x52944 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
