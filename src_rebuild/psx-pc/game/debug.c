#include "driver.h"
/* IDA folder: GAME\DEBUG.C, addresses 0x25C68-0x25F30.
   Driver 1 PSX - the debug command dispatcher. psx-pc: its data only, nothing on the PSX sets a command.
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <string.h>

#include "../dr_types.h"

/* Data in address order. */
/* NOTE: 0x9685C..0x96864 are never read; placed here as the words before debugFlag (guess). */
static int debug_unused_9685C;			/* 0x9685C */
static int debug_unused_96860;			/* 0x96860 */
static int debug_unused_96864;			/* 0x96864 */
char gRunDebugCommand;					/* 0x96894 */
