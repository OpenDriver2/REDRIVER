/* spool.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_SPOOL_H
#define DR_GAME_SPOOL_H

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct Spool Spool;
typedef struct SPOOLQ SPOOLQ;
typedef struct AreaDataStr AreaDataStr;
typedef struct SPL_REGIONINFO_D1 SPL_REGIONINFO_D1;

struct Spool
{
  unsigned short offset;
  unsigned char connected_areas[2];
  unsigned char pvs_size;
  unsigned char cell_data_size[3];
  unsigned char super_region;
  unsigned char num_connected_areas;
  unsigned char roadm_size;
  unsigned char roadh_size;
};
DR_SIZE(Spool, 12);

struct SPOOLQ
{
  unsigned char type;
  unsigned char data;
  unsigned short nsectors;
  unsigned int sector;
  char *addr;
  void (*func)();
};
DR_SIZE(SPOOLQ, 16);

struct AreaDataStr
{
  unsigned short gfx_offset;
  unsigned short model_offset;
  unsigned short music_offset;
  unsigned short ambient_offset;
  unsigned char model_size;
  unsigned char pad;
  unsigned char num_tpages;
  unsigned char ambient_size;
  unsigned char music_size;
  unsigned char music_samples_size;
  unsigned char music_id;
  unsigned char ambient_id;
};
DR_SIZE(AreaDataStr, 16);

struct SPL_REGIONINFO_D1
{
  unsigned short region_to_unpack;
  unsigned short target_barrel_region;
  int nsectors;
  char *cell_addr;
  char *roadm_addr;
  char *roadi_addr;
};
DR_SIZE(SPL_REGIONINFO_D1, 20);
/* ---- end of IDB types ---- */

extern unsigned short cd_icon[288];                                             /* 0x89104 */
extern int LoadingArea;                                                         /* 0x969E8 */
extern int spoolpos_reading;                                                    /* 0x969EC */
extern int spoolpos_writing;                                                    /* 0x969F0 */
extern char *target_address;                                                    /* 0x971F0 */
extern int current_sector;                                                      /* 0x971F4 */
extern int sectors_to_read;                                                     /* 0x971F8 */
extern int sectors_this_chunk;                                                  /* 0x971FC */
extern int chunk_complete;                                                      /* 0x97200 */
extern int switch_spooltype;                                                    /* 0x97204 */
extern int nTPchunks;                                                           /* 0x97208 */
extern int nTPchunks_reading;                                                   /* 0x9720C */
extern int nTPchunks_writing;                                                   /* 0x97210 */
extern RECT16 tpage_send;                                                       /* 0x97218 */
extern int ntpages;                                                             /* 0x97220 */
extern int endchunk;                                                            /* 0x97224 */
extern int num_samples;                                                         /* 0x97228 */
extern int new_area_location;                                                   /* 0x97230 */
extern int spoolpos;                                                            /* 0x97234 */
extern char *model_spool_buffer;                                                /* 0x97238 */
extern SXYPAIR *Music_And_AmbientOffsets;                                       /* 0x9723C */
extern int loadbank_write;                                                      /* 0x97244 */
extern int models_ready;                                                        /* 0x97248 */
extern char *packed_cell_pointers;                                              /* 0x9724C */
extern int tsetpos;                                                             /* 0x97250 */
extern char *RegionSpoolInfo;                                                   /* 0x97254 */
extern short *unpack_roadm_dest;                                                /* 0x97258 */
extern short *unpack_roadm_src;                                                 /* 0x9725C */
extern int spoolseek;                                                           /* 0x97260 */
extern int NumAreas;                                                            /* 0x97264 */
extern int loadbank_read;                                                       /* 0x97268 */
extern u_char *AreaTPages;                                                      /* 0x97270 */
extern int sample_chunk;                                                        /* 0x97274 */
extern int spool_regioncounter;                                                 /* 0x9727C */
extern int send_bank;                                                           /* 0x97280 */
extern short loading_region[4];                                                 /* 0x9728C */
extern AreaDataStr *AreaData;                                                   /* 0x97294 */
extern unsigned int spuaddress;                                                 /* 0x9729C */
extern int unpack_cellptr_flag;                                                 /* 0x972A0 */
extern int unpack_roadmap_flag;                                                 /* 0x972A4 */
extern int unpack_roadinfo_flag;                                                /* 0x972A8 */
extern unsigned short *spoolinfo_offsets;                                       /* 0x972AC */
extern int spoolcounter;                                                        /* 0x972B0 */
extern int tsetcounter;                                                         /* 0x972B4 */
extern int spool_regionpos;                                                     /* 0x972BC */
extern int *unpack_roadi_dest;                                                  /* 0x972C8 */
extern int *unpack_roadi_src;                                                   /* 0x972CC */
extern unsigned short *newmodels;                                               /* 0x972D0 */
extern int spoolactive;                                                         /* 0x972D4 */
extern int spoolerror;                                                          /* 0x972D8 */
#if 0 // [A] psx-pc: a PSX platform type (stage 4)
extern POLY_FT4 cd_sprite;                                                      /* 0xA7B3C */
#endif
extern SPOOLQ spooldata[48];                                                    /* 0xA7BA4 */
extern SPL_REGIONINFO_D1 spool_regioninfo[8];                                   /* 0xA7EA4 */
extern int unpack_cellptr_tbl[3];                                               /* 0xA7F44 */
extern int tsetinfo[32];                                                        /* 0xA7F50 */
extern int cell_slots_add[5];                                                   /* 0xAA7D4 */
extern int regions_unpacked[4];                                                 /* 0xAAF90 */
extern int cell_objects_add[5];                                                 /* 0xAB040 */

void test_changemode(void);                                                     /* 0x32DEC */
int check_regions_present(void);                                                /* 0x32F98 */
void FEInitCdIcon(void);                                                        /* 0x3336C */
void CheckValidSpoolData(void);                                                 /* 0x334B4 */
void UpdateSpool(void);                                                         /* 0x33604 */
void InitSpooling(void);                                                        /* 0x337D4 */
void SendTPage(void);                                                           /* 0x33870 */
void SpoolSYNC(void);                                                           /* 0x33AF8 */
void LoadInAreaTSets(int area);                                                 /* 0x33B10 */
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
int UpdateSpoolPC(void);			/* [A] host: reads the spool queue at once (REDRIVER2 SIMPLE_SPOOL) */
/* ---- end of hand-written ---- */

#endif
