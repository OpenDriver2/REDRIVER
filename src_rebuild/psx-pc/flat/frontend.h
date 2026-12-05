/* frontend.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_FLAT_FRONTEND_H
#define DR_FLAT_FRONTEND_H

extern int motel_arrow_flash_value;                                             /* 0x1CEF64 */
extern int motel_arrow_flash_direction;                                         /* 0x1CEF68 */
extern IVECTOR motel_start_positions[4];                                         /* 0x1CF290 */
extern int motel_geom_screen;                                                   /* 0x1CF2D4 */
extern unsigned char *motel_subquad;                                            /* 0x1CF310 */
extern int motel_camera_basis[9];                                               /* 0x1D3120 */
extern int motel_camera_basis_9;                                                /* 0x1D3144 */
extern int motel_camera_basis_10;                                               /* 0x1D3148 */

void DrawMotelArrows(void);                                                     /* 0x1C977C */
void motel_alignment_nop(void);                                                 /* 0x1CB18C */
void InitFlat(void);                                                            /* 0x1CB190 */
void StartOfMotelFrame(void);                                                   /* 0x1CB380 */
int MotelMenuKeyControl(FE_BUTTON *buttons, int selection);                     /* 0x1CB790 */
void DrawMotelMenu(FE_TEXT *texts);                                             /* 0x1CB95C */
/* ---- hand-written, kept by gen_headers.py ---- */
#define MOTEL_FADE_OT	0x1000		/* [A] the fade quad: under all the 2D of the motel */
void DrawMotelFade(void);		/* [A] */
void MotelEndFrame(void);		/* [A] */
/* ---- end of hand-written ---- */

#endif
