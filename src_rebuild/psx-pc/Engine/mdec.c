// [A]
/*
 * Engine/mdec.c - [A] psx-pc: the pictures of the PSX movie decoder (MDEC)
 *
 * Not an original file; see mdec.h. The bitstream: 4 halfwords (the size of the run / level data in
 * words, 0x3800, the quantisation scale, the version), then 16 bit words read from the high bit. The
 * macroblocks of 16 x 16 go down the columns, left to right; each has the 8 x 8 blocks Cr, Cb and four
 * of Y. A block is its DC, then the run / level codes of MPEG-1 (ISO 11172-2, table B.14). The DC is 10
 * bits in version 2; in version 3 its difference to the last block of the same kind (Cr, Cb, Y) in
 * steps of 4, by the size codes of MPEG-1 (tables B.12, B.13).
 */

#include <math.h>
#include <string.h>

#include "Engine/mdec.h"

#define MDEC_MAGIC			0x3800
#define MDEC_HEADER_SIZE	8
#define MDEC_BLOCK			64		// coefficients of a block
#define MDEC_VLC_BITS		16		// the longest code, without its sign
#define MDEC_DC_SIZES		9		// sizes of a DC difference, 0 .. 8 bits
#define MDEC_PI				3.14159265358979

typedef struct MDEC_CODE
{
	unsigned char length;
	unsigned char code;
	unsigned char run;
	unsigned char level;
} MDEC_CODE;

typedef struct MDEC_BITS
{
	const unsigned char *data;
	int size;					// in bits
	int pos;
} MDEC_BITS;

typedef struct MDEC_DC_CODE
{
	unsigned char length;
	unsigned char code;
} MDEC_DC_CODE;

// the codes of table B.14 without the sign bit, the end of block (10) and the escape (000001)
static const MDEC_CODE mdec_codes[111] =
{
	{ 2, 0x03, 0, 1 }, { 3, 0x03, 1, 1 }, { 4, 0x04, 0, 2 }, { 4, 0x05, 2, 1 },
	{ 5, 0x05, 0, 3 }, { 5, 0x07, 3, 1 }, { 5, 0x06, 4, 1 }, { 6, 0x06, 1, 2 },
	{ 6, 0x07, 5, 1 }, { 6, 0x05, 6, 1 }, { 6, 0x04, 7, 1 }, { 7, 0x06, 0, 4 },
	{ 7, 0x04, 2, 2 }, { 7, 0x07, 8, 1 }, { 7, 0x05, 9, 1 }, { 8, 0x26, 0, 5 },
	{ 8, 0x21, 0, 6 }, { 8, 0x25, 1, 3 }, { 8, 0x24, 3, 2 }, { 8, 0x27, 10, 1 },
	{ 8, 0x23, 11, 1 }, { 8, 0x22, 12, 1 }, { 8, 0x20, 13, 1 }, { 10, 0x0A, 0, 7 },
	{ 10, 0x0C, 1, 4 }, { 10, 0x0B, 2, 3 }, { 10, 0x0F, 4, 2 }, { 10, 0x09, 5, 2 },
	{ 10, 0x0E, 14, 1 }, { 10, 0x0D, 15, 1 }, { 10, 0x08, 16, 1 }, { 12, 0x1D, 0, 8 },
	{ 12, 0x18, 0, 9 }, { 12, 0x13, 0, 10 }, { 12, 0x10, 0, 11 }, { 12, 0x1B, 1, 5 },
	{ 12, 0x14, 2, 4 }, { 12, 0x1C, 3, 3 }, { 12, 0x12, 4, 3 }, { 12, 0x1E, 6, 2 },
	{ 12, 0x15, 7, 2 }, { 12, 0x11, 8, 2 }, { 12, 0x1F, 17, 1 }, { 12, 0x1A, 18, 1 },
	{ 12, 0x19, 19, 1 }, { 12, 0x17, 20, 1 }, { 12, 0x16, 21, 1 }, { 13, 0x1A, 0, 12 },
	{ 13, 0x19, 0, 13 }, { 13, 0x18, 0, 14 }, { 13, 0x17, 0, 15 }, { 13, 0x16, 1, 6 },
	{ 13, 0x15, 1, 7 }, { 13, 0x14, 2, 5 }, { 13, 0x13, 3, 4 }, { 13, 0x12, 5, 3 },
	{ 13, 0x11, 9, 2 }, { 13, 0x10, 10, 2 }, { 13, 0x1F, 22, 1 }, { 13, 0x1E, 23, 1 },
	{ 13, 0x1D, 24, 1 }, { 13, 0x1C, 25, 1 }, { 13, 0x1B, 26, 1 }, { 14, 0x1F, 0, 16 },
	{ 14, 0x1E, 0, 17 }, { 14, 0x1D, 0, 18 }, { 14, 0x1C, 0, 19 }, { 14, 0x1B, 0, 20 },
	{ 14, 0x1A, 0, 21 }, { 14, 0x19, 0, 22 }, { 14, 0x18, 0, 23 }, { 14, 0x17, 0, 24 },
	{ 14, 0x16, 0, 25 }, { 14, 0x15, 0, 26 }, { 14, 0x14, 0, 27 }, { 14, 0x13, 0, 28 },
	{ 14, 0x12, 0, 29 }, { 14, 0x11, 0, 30 }, { 14, 0x10, 0, 31 }, { 15, 0x18, 0, 32 },
	{ 15, 0x17, 0, 33 }, { 15, 0x16, 0, 34 }, { 15, 0x15, 0, 35 }, { 15, 0x14, 0, 36 },
	{ 15, 0x13, 0, 37 }, { 15, 0x12, 0, 38 }, { 15, 0x11, 0, 39 }, { 15, 0x10, 0, 40 },
	{ 15, 0x1F, 1, 8 }, { 15, 0x1E, 1, 9 }, { 15, 0x1D, 1, 10 }, { 15, 0x1C, 1, 11 },
	{ 15, 0x1B, 1, 12 }, { 15, 0x1A, 1, 13 }, { 15, 0x19, 1, 14 }, { 16, 0x13, 1, 15 },
	{ 16, 0x12, 1, 16 }, { 16, 0x11, 1, 17 }, { 16, 0x10, 1, 18 }, { 16, 0x14, 6, 3 },
	{ 16, 0x1A, 11, 2 }, { 16, 0x19, 12, 2 }, { 16, 0x18, 13, 2 }, { 16, 0x17, 14, 2 },
	{ 16, 0x16, 15, 2 }, { 16, 0x15, 16, 2 }, { 16, 0x1F, 27, 1 }, { 16, 0x1E, 28, 1 },
	{ 16, 0x1D, 29, 1 }, { 16, 0x1C, 30, 1 }, { 16, 0x1B, 31, 1 },
};

// the codes of the sizes of the DC differences of version 3: tables B.13 (Cr, Cb) and B.12 (Y)
static const MDEC_DC_CODE mdec_dc_codes[2][MDEC_DC_SIZES] =
{
	{ { 2, 0x00 }, { 2, 0x01 }, { 2, 0x02 }, { 3, 0x06 }, { 4, 0x0E }, { 5, 0x1E }, { 6, 0x3E }, { 7, 0x7E }, { 8, 0xFE } },
	{ { 3, 0x04 }, { 2, 0x00 }, { 2, 0x01 }, { 3, 0x05 }, { 3, 0x06 }, { 4, 0x0E }, { 5, 0x1E }, { 6, 0x3E }, { 7, 0x7E } },
};

// the quantisation matrix of the MDEC, by the place of the coefficient
static const unsigned char mdec_quant[MDEC_BLOCK] =
{
	2, 16, 19, 22, 26, 27, 29, 34,
	16, 16, 22, 24, 27, 29, 34, 37,
	19, 22, 26, 27, 29, 34, 34, 38,
	22, 22, 26, 27, 29, 34, 37, 40,
	22, 26, 27, 29, 32, 35, 40, 48,
	26, 27, 29, 32, 35, 40, 48, 58,
	26, 27, 29, 34, 38, 46, 56, 69,
	27, 29, 35, 38, 46, 56, 69, 83,
};

// the place of each coefficient of the stream
static const unsigned char mdec_zigzag[MDEC_BLOCK] =
{
	0, 1, 8, 16, 9, 2, 3, 10,
	17, 24, 32, 25, 18, 11, 4, 5,
	12, 19, 26, 33, 40, 48, 41, 34,
	27, 20, 13, 6, 7, 14, 21, 28,
	35, 42, 49, 56, 57, 50, 43, 36,
	29, 22, 15, 23, 30, 37, 44, 51,
	58, 59, 52, 45, 38, 31, 39, 46,
	53, 60, 61, 54, 47, 55, 62, 63,
};

static MDEC_CODE mdec_lookup[1 << MDEC_VLC_BITS];	// by the next 16 bits; length 0: no code
static float mdec_cos[8][8];						// [sample][coefficient]
static int mdec_ready;

// [A]
static void InitMdecTables(void)
{
	const MDEC_CODE *code;
	int first;
	int i, j;

	for (i = 0; i < (int)(sizeof(mdec_codes) / sizeof(mdec_codes[0])); i++)
	{
		code = &mdec_codes[i];
		first = code->code << (MDEC_VLC_BITS - code->length);

		for (j = 0; j < 1 << (MDEC_VLC_BITS - code->length); j++)
			mdec_lookup[first + j] = *code;
	}

	for (i = 0; i < 8; i++)
	{
		for (j = 0; j < 8; j++)
			mdec_cos[i][j] = (float)(j == 0 ? sqrt(0.125) : 0.5 * cos((2 * i + 1) * j * MDEC_PI / 16.0));
	}

	mdec_ready = 1;
}

// [A]
// The next count bits (16 at most), not taken; zeros past the end.
static int PeekBits(const MDEC_BITS *bits, int count)
{
	unsigned int value;
	int word;
	int i;

	value = 0;
	word = bits->pos >> 4;

	for (i = word; i < word + 2; i++)
	{
		value <<= 16;

		if ((i + 1) * 16 <= bits->size)
			value |= bits->data[i * 2] | (bits->data[i * 2 + 1] << 8);
	}

	return (int)((value << (bits->pos & 15)) >> (32 - count));
}

// [A]
static int GetBits(MDEC_BITS *bits, int count)
{
	int value;

	value = PeekBits(bits, count);
	bits->pos += count;

	return value;
}

// [A]
// 10 bits with a sign.
static int GetSigned10(MDEC_BITS *bits)
{
	int value;

	value = GetBits(bits, 10);

	return value >= 512 ? value - 1024 : value;
}

// [A]
// The DC difference of version 3 added to dc; luma: a block of Y. 0: a bad stream.
static int AddDCDifference(MDEC_BITS *bits, int luma, int *dc)
{
	const MDEC_DC_CODE *code;
	int size;
	int value;

	for (size = 0; size < MDEC_DC_SIZES; size++)
	{
		code = &mdec_dc_codes[luma][size];

		if (PeekBits(bits, code->length) == code->code)
			break;
	}

	if (size == MDEC_DC_SIZES)
		return 0;

	bits->pos += code->length;

	if (size > 0)
	{
		value = GetBits(bits, size);

		// the lower half is negative
		if (value < 1 << (size - 1))
			value -= (1 << size) - 1;

		*dc += value * 4;
	}

	return 1;
}

// [A]
// The inverse cosine transform, along the lines and then the columns.
static void InverseDCT(const float *in, float *out)
{
	float temp[MDEC_BLOCK];
	float sum;
	int x, y, i;

	for (y = 0; y < 8; y++)
	{
		for (x = 0; x < 8; x++)
		{
			sum = 0.0f;

			for (i = 0; i < 8; i++)
				sum += mdec_cos[x][i] * in[y * 8 + i];

			temp[y * 8 + x] = sum;
		}
	}

	for (y = 0; y < 8; y++)
	{
		for (x = 0; x < 8; x++)
		{
			sum = 0.0f;

			for (i = 0; i < 8; i++)
				sum += mdec_cos[y][i] * temp[i * 8 + x];

			out[y * 8 + x] = sum;
		}
	}
}

// [A]
// The 64 samples of the next block with its DC dc, the bits are past it; 0: a bad stream.
static int DecodeBlock(MDEC_BITS *bits, int dc, int scale, float *out)
{
	float block[MDEC_BLOCK];
	const MDEC_CODE *code;
	int place;
	int level;
	int run;
	int i;

	memset(block, 0, sizeof(block));
	block[0] = (float)(dc * mdec_quant[0]);

	i = 0;

	for (;;)
	{
		if (bits->pos >= bits->size)
			return 0;

		if (PeekBits(bits, 2) == 2)			// the end of the block
		{
			bits->pos += 2;
			break;
		}

		if (PeekBits(bits, 6) == 1)			// the escape: the run and the level as they are
		{
			bits->pos += 6;
			run = GetBits(bits, 6);
			level = GetSigned10(bits);
		}
		else
		{
			code = &mdec_lookup[PeekBits(bits, MDEC_VLC_BITS)];

			if (code->length == 0)
				return 0;

			bits->pos += code->length;
			run = code->run;
			level = GetBits(bits, 1) ? -code->level : code->level;
		}

		i += run + 1;

		if (i >= MDEC_BLOCK)
			return 0;

		place = mdec_zigzag[i];
		block[place] = (float)(level * mdec_quant[place] * scale) / 8.0f;
	}

	InverseDCT(block, out);

	return 1;
}

// [A]
// 0 .. 255 to the 5 bits of a PSX colour.
static int Colour5(float value)
{
	int colour;

	if (value <= 0.0f)
		return 0;

	colour = (int)(value + 4.0f) >> 3;

	return colour > 31 ? 31 : colour;
}

// [A]
// 0 .. 255 to the 8 bits of a colour.
static unsigned char Colour8(float value)
{
	if (value <= 0.0f)
		return 0;

	if (value >= 255.0f)
		return 255;

	return (unsigned char)(value + 0.5f);
}

// [A]
// The picture as 15 bit PSX colours in out15 or as B, G, R, 255 bytes in out32, the other is NULL.
static int DecodePicture(const unsigned char *data, int size, int w, int h, int stp, unsigned short *out15, unsigned char *out32)
{
	MDEC_BITS bits;
	float block[6][MDEC_BLOCK];		// Cr, Cb, Y: top left, top right, bottom left, bottom right
	int dc[3];						// the last of Cr, Cb, Y
	float luma, cr, cb;
	float r, g, b;
	unsigned char *pixel;
	int version;
	int scale;
	int kind;
	int mx, my;
	int x, y;
	int i;

	if (!mdec_ready)
		InitMdecTables();

	if (size < MDEC_HEADER_SIZE || (data[2] | (data[3] << 8)) != MDEC_MAGIC)
		return 0;

	scale = data[4] | (data[5] << 8);
	version = data[6] | (data[7] << 8);

	if (version != 2 && version != 3)
		return 0;

	bits.data = data + MDEC_HEADER_SIZE;
	bits.size = (size - MDEC_HEADER_SIZE) / 2 * 16;
	bits.pos = 0;

	dc[0] = dc[1] = dc[2] = 0;

	for (mx = 0; mx < w; mx += 16)
	{
		for (my = 0; my < h; my += 16)
		{
			for (i = 0; i < 6; i++)
			{
				kind = i < 2 ? i : 2;

				if (version == 2)
					dc[kind] = GetSigned10(&bits);
				else if (!AddDCDifference(&bits, kind == 2, &dc[kind]))
					return 0;

				if (!DecodeBlock(&bits, dc[kind], scale, block[i]))
					return 0;
			}

			for (y = 0; y < 16; y++)
			{
				for (x = 0; x < 16; x++)
				{
					luma = block[2 + (y >> 3) * 2 + (x >> 3)][(y & 7) * 8 + (x & 7)] + 128.0f;
					cr = block[0][(y >> 1) * 8 + (x >> 1)];
					cb = block[1][(y >> 1) * 8 + (x >> 1)];

					r = luma + 1.402f * cr;
					g = luma - 0.3437f * cb - 0.7143f * cr;
					b = luma + 1.772f * cb;

					if (out15 != NULL)
					{
						out15[(my + y) * w + mx + x] = (unsigned short)(Colour5(r) | (Colour5(g) << 5)
							| (Colour5(b) << 10) | (stp ? 0x8000 : 0));
					}
					else
					{
						pixel = out32 + ((my + y) * w + mx + x) * 4;
						pixel[0] = Colour8(b);
						pixel[1] = Colour8(g);
						pixel[2] = Colour8(r);
						pixel[3] = 255;
					}
				}
			}
		}
	}

	return 1;
}

// [A]
int DecodeMdecPicture(const unsigned char *data, int size, int w, int h, int stp, unsigned short *out)
{
	return DecodePicture(data, size, w, h, stp, out, NULL);
}

// [A]
int DecodeMdecFrame(const unsigned char *data, int size, int w, int h, unsigned char *out)
{
	return DecodePicture(data, size, w, h, 0, NULL, out);
}
