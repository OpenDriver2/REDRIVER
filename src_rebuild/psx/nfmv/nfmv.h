#ifndef NFMV_H
#define NFMV_H

/* [A] The FMV player of NFMV\NFMV.EXE, for the host build (nfmv.c). */

#ifndef PSX
/* plays \DRIVER\NFMV\<n / 10>\RENDER<n>.STR; the sound has to be set up again after it (ReInitSystem) */
void NFMV_Main(int render);
#endif

#endif // NFMV_H
