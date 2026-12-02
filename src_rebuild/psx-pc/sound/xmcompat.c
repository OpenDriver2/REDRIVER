#include "driver.h"
#include "xmcompat.h"
/* Driver 1 PSX - loader helper that lived in the original XMPLAY.C but is
   not part of the REDRIVER2 XM library. [D] Kept here so map.c/roadbits.c
   keep their decompiled call sites. */

int Getlong(char *dest, char *source)
{
	int result;

	*dest = *source;
	dest[1] = source[1];
	dest[2] = source[2];
	result = source[3];
	dest[3] = result;
	return result;
}
