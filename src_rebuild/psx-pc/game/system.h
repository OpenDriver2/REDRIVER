/* system.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_SYSTEM_H
#define DR_GAME_SYSTEM_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct MODEL_PLOT MODEL_PLOT;
typedef struct PED_PLOT PED_PLOT;
typedef struct SHINY_PLOT SHINY_PLOT;
typedef struct MOTEL_PLOT MOTEL_PLOT;
typedef struct MESH_PLOT MESH_PLOT;
typedef union SCRATCHPAD SCRATCHPAD;

struct MODEL_PLOT
{
  char pad00[24];
  MODEL *model;
  short *depth_ptr;
  char pad20[24];
  unsigned char *lighting;
  unsigned char *poly;
  int pad40;
  DVECTOR verts[127];
  short depth[128];
  int pad340;
  IMATRIX light_matrix;
};
DR_SIZE(MODEL_PLOT, 868);

struct PED_PLOT
{
  char pad00[16];
  DVECTOR screen[32];
  SVECTOR bones[48];
  int depth[32];
};
DR_SIZE(PED_PLOT, 656);

struct SHINY_PLOT
{
  DVECTOR verts[4];
  char pad10[48];
  unsigned short uv[4][2];
  char pad50[16];
  int u_offset;
  int v_offset;
};
DR_SIZE(SHINY_PLOT, 104);

struct MOTEL_PLOT
{
  MOTEL_POLYFUNC polyfunc[4];
  unsigned char polyidx[4];
  unsigned char edgeidx[12];
  unsigned char subquad[4];
  signed char subquadidx[28];
  int pad40;
  MOTEL_VERTEX verts[64];
  DVECTOR sxy[4];
  unsigned char pad254[16];
  unsigned int sz[4];
  unsigned char pad274[396];
};
DR_SIZE(MOTEL_PLOT, 1024);

struct MESH_PLOT
{
  union
  {
    unsigned int ot_save[4];
    char pad00[92];
  };
  DVECTOR screen[25];
  unsigned char uv[25][2];
  short depth[25];
  DVECTOR clip_quad[4];
  unsigned char clip_uv[4][2];
  char pad13c[180];
  unsigned int clip_colour;
  unsigned int clip_colour2;
};
DR_SIZE(MESH_PLOT, 504);

union SCRATCHPAD
{
  _pct plot;
  MODEL_PLOT model;
  PED_PLOT ped;
  SHINY_PLOT shiny;
  unsigned char raw[1024];
  MOTEL_PLOT motel;
  MESH_PLOT mesh;
};
DR_SIZE(SCRATCHPAD, 1024);
/* ---- end of IDB types ---- */

extern char *LevelFiles[8];                                                     /* 0x86EC0 */
extern char *PaletteFiles[8];                                                   /* 0x86EE0 */
extern char *DataFiles[4];                                                      /* 0x8AAFC */
extern DRAW_MODE draw_mode_pal;                                                 /* 0x8AB8C */
extern DRAW_MODE draw_mode_ntsc;                                                /* 0x8AB9C */
extern int DoNotSwap;                                                           /* 0x96CB0 */
extern RECT16 frame_copy_rect;                                                  /* 0x96E28 */
extern DB *last;                                                                /* 0x97524 */
extern DB *current;                                                             /* 0x97530 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern TILE clear_tile;                                                         /* 0xBDF94 */
#endif
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern DB MPBuff[2];                                                            /* 0xBDFA4 */
#endif
extern XYPAIR citylumps[8][4];                                                  /* 0xBE0A4 */

BOOL ClearMem(void *mem, int size);                                             /* 0x12498 */
int UnpackRNC(const char *src, char *dst);                                      /* 0x26140 */
void Unpack(const char *src, char *dst);                                        /* 0x26194 */
void Init_FileSystem(void);                                                     /* 0x503F4 */
int Loadfile(char *name, char *addr);                                           /* 0x50E28 */
int LoadfileSeg(char *name, char *addr, int offset, int loadsize);              /* 0x50EC4 */
void ReportMode(int on);                                                        /* 0x511EC */
void sector_ready(unsigned char intr, unsigned char *result);                   /* 0x5122C */
void loadsectors(char *addr, int sector, int nsectors);                         /* 0x512FC */
void EnableDisplay(void);                                                       /* 0x51374 */
void DisableDisplay(void);                                                      /* 0x513B4 */
void SwapDrawBuffers(void);                                                     /* 0x513D4 */
void SetupDrawBuffer(void);                                                     /* 0x51540 */
void data_ready(void);                                                          /* 0x5167C */
void CopyFrameBuffer(void);                                                     /* 0x5B70C */
/* ---- hand-written, kept by gen_headers.py ---- */
int loadsectorsPC(char *addr, int sector, int nsectors);	/* [A] loadsectors without ShowLoading */
void ShowFrame2D(int vsync, int keep);	/* [A] psx-pc: a frame of the 2D only (the frontend, the loading screens) */

/* Shared buffers: fixed PSX RAM areas (see the IDB comment at 0xD0200).
   PSX: the pointers hold the original addresses (game/main.c).
   PC:  [A] the data buffers point into one 2 MiB block with the PSX layout, so the
        areas overlap exactly as on the PlayStation; the OTs and prim tables are
        separate arrays, because host primitives are bigger (extended prim pointers).
        Set up by InitMemoryMap() in redriver2_psxpc.cpp. */
#define OTSIZE				4224
#define CDSECTOR_SIZE		2048

#ifndef MIN
#define MIN(a, b)			((a) < (b) ? (a) : (b))
#define ABS(a)				((a) < 0 ? -(a) : (a))
#endif

#ifndef MAX
#define MAX(a, b)			((a) > (b) ? (a) : (b))
#endif

/* sine/cosine table of the GTE library (PsyQ LIBGTE, PsyCross) */
extern const short rcossin_tbl[8192];	/* [A] psx-pc: const, game/asmmath_tbl.c */
#define RSIN(a)				(rcossin_tbl[((a) & 4095) * 2])		/* as REDRIVER2 dr2math.h */
#define RCOS(a)				(rcossin_tbl[((a) & 4095) * 2 + 1])

/* 4.12 fixed point (GTE) */
#ifndef ONE
#define ONE					4096		/* 1.0, as PsyQ libgte.h (PsyCross does not define it) */
#endif
#define FIXEDH(a)			((a) >> 12)				/* as REDRIVER2 */
#define FIXED_ROUND(a)		(((a) + ONE / 2) >> 12)	/* a 4.12 product, rounded */

#define TPAGE_SEMITRANS_ADD	0x20		/* tpage abr 1: additive blending */

#ifdef PSX
#define PRIMTAB_SIZE		0x1E000
#else
#define PRIMTAB_SIZE		0x50000		/* [A] host primitives are bigger */
#endif

/* PSX address of a buffer -> pointer (PC: into the emulated block) */
#ifdef PSX
#define PSX_RAM(addr)		((char *)(0x80000000 | (addr)))
#else
extern char *psx_ram;
#define PSX_RAM(addr)		(psx_ram + ((addr) & 0x1FFFFF))
#endif

extern char *_other_buffer;					/* 0xD0200, IDB __other_buffer */
extern OTTYPE *_OT1;						/* 0xD0200, same area as _other_buffer */
extern OTTYPE *_OT2;						/* 0xD4400, IDB __OT2 */
extern char *_primTab1;						/* 0xD8600, IDB __primTab1 */
extern char *_primTab2;						/* 0xF6600, IDB __primTab2 */
extern char *mcard_overlay_load_addr;		/* 0xE6600, MCARD.BIN */
extern char *font_buffer;					/* 0xF8600 */
extern char *CardVerifyBuffer;				/* 0x10E600 */
extern char *CardVerifyReplayBuffer;		/* 0x110600 */
extern char *scratch_buffer_4k;				/* 0x114600 */
extern char *malloctab;						/* 0x115600, the game heap (host: its own buffer) */
#define PSX_MALLOC_SIZE		(0x1AABBC - 0x115600)	/* [A] the PSX heap: malloctab up to replay_buffer */
#define HOST_MALLOC_SIZE	0x200000				/* [A] as REDRIVER2: the host heap */
extern char *cred_overlay_load_addr;		/* 0x1A0000, CRED.BIN */
extern char *replay_buffer;				/* 0x1AABBC, replay streams and the memory card replay */
extern char *frontend_overlay_load_addr;	/* 0x1C0000, FRONTEND.BIN */
extern char *iview_overlay_load_addr;		/* 0x1E0000, IVIEW.BIN */
extern char *denting_overlay_load_addr;		/* 0x1F8BBC, DT?.BIN (DentingFiles) */
/* the damage zone tables of the denting overlay (IDB segment DENTING) */
#define PlayerCarZoneVerts	((unsigned char (*)[6][50])PSX_RAM(0x1F8BC0))	/* [5][6][50] */
#define CarZoneVerts		((unsigned char (*)[6][50])PSX_RAM(0x1F919C))	/* [4][6][50] */
#define PlayerCarZonePolys	((unsigned char (*)[6][70])PSX_RAM(0x1F964C))	/* [5][6][70] */
#define CarZonePolys		((unsigned char (*)[6][70])PSX_RAM(0x1F9E80))	/* [4][6][70] */
extern char *mladder_file;					/* 0x1FE000, mladder.psx */

/* PsyQ startup variables (libsn) */
extern unsigned int __stacksize;			/* 0x943E8 */
extern unsigned int __ramsize;				/* 0x943EC */

/* 0x1F800000 */
#ifdef PSX
#define scratchpad			(*(SCRATCHPAD *)0x1F800000)
#else
extern SCRATCHPAD scratchpad;
#endif

#if USE_PC_FILESYSTEM
extern char g_CurrentLevelFileName[64];	/* [A] */
#endif

void InitMemoryMap(void);					/* [A] sets the pointers above */

#ifndef PSX
extern int gSkipPresent;					/* [A] SwapDrawBuffers does not present (Fast Forward) */
#endif

/* [A] psx-pc: -screenshot <file> <frame> (host_main.c), saved by SwapDrawBuffers */
extern char gScreenshotFile[128];
extern int gScreenshotFrame;
/* ---- end of hand-written ---- */

#endif
