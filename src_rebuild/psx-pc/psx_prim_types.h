// [A]
/*
 * psx_prim_types.h - [A] psx-pc, stages 2-4 only: the PSX drawing / platform types as incomplete types
 *
 * Not an original file and not a PsyQ header: the types have no members, so no code can build
 * a primitive or read one. They only let the prototypes and the signatures of the functions whose
 * bodies wait under #if 0 for stage 4 (the PC drawing / platform) compile. Stage 4 replaces those
 * signatures; stage 7 removes this file (see docs/psx_platform_update.md).
 */

#ifndef PSX_PRIM_TYPES_H
#define PSX_PRIM_TYPES_H

typedef struct POLY_F3 POLY_F3;
typedef struct POLY_F4 POLY_F4;
typedef struct POLY_FT3 POLY_FT3;
typedef struct POLY_FT4 POLY_FT4;
typedef struct POLY_G3 POLY_G3;
typedef struct POLY_G4 POLY_G4;
typedef struct POLY_GT3 POLY_GT3;
typedef struct POLY_GT4 POLY_GT4;
typedef struct LINE_F2 LINE_F2;
typedef struct LINE_F4 LINE_F4;
typedef struct LINE_G2 LINE_G2;
typedef struct SPRT SPRT;
typedef struct TILE TILE;
typedef struct TILE_1 TILE_1;
typedef struct DR_AREA DR_AREA;
typedef struct DR_ENV DR_ENV;
typedef struct DR_LOAD DR_LOAD;
typedef struct DR_MODE DR_MODE;
typedef struct DR_MOVE DR_MOVE;
typedef struct DR_STP DR_STP;
typedef struct DR_TPAGE DR_TPAGE;
typedef struct DR_TWIN DR_TWIN;
typedef struct DISPENV DISPENV;
typedef struct DRAWENV DRAWENV;
typedef struct OTTYPE OTTYPE;
typedef struct RECT RECT;
typedef struct CdlFILE CdlFILE;
typedef struct CdlFILTER CdlFILTER;
typedef struct CdlLOC CdlLOC;
typedef struct SpuCommonAttr SpuCommonAttr;
typedef struct SpuExtAttr SpuExtAttr;
typedef struct SpuReverbAttr SpuReverbAttr;
typedef struct SpuStVoiceAttr SpuStVoiceAttr;
typedef struct SpuVoiceAttr SpuVoiceAttr;
typedef struct SpuVolume SpuVolume;

#endif // PSX_PRIM_TYPES_H
