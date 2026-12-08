// [A]
/*
 * Engine/mdec.h - [A] psx-pc: the pictures of the PSX movie decoder (MDEC)
 *
 * Not an original file. In place of PsyQ libpress (DecDCTvlc2, DecDCTin, DecDCTout) and the MDEC chip.
 */

#ifndef ENGINE_MDEC_H
#define ENGINE_MDEC_H

// Decodes a bitstream of version 2 (DecDCTvlc2) of size bytes into w x h 15 bit PSX colours, line by
// line; w and h are multiples of 16. stp: the STP bit set in every colour (DecDCTin mode bit 1).
// 1: the whole picture, 0: a bad stream (the macroblocks from the bad one on are left as they were)
extern int DecodeMdecPicture(const unsigned char *data, int size, int w, int h, int stp, unsigned short *out);

#endif // ENGINE_MDEC_H
