#include "driver.h"
/* [A] Host file-system helpers, taken from REDRIVER2's utils/fs.cpp.
   The PSX build never includes this file via platform.h. */

#include "fs.h"

void FS_FixPathSlashes(char *pathbuff)
{
	char *p;

	for (p = pathbuff; *p; ++p)
	{
		if (*p == '/')
			*p = '\\';
	}
}
