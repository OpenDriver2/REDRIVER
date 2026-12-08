// [A]
/*
 * debuglog.c - [A] psx-pc: the debug.log of the PC version
 *
 * LogQuick and LogTimestamp come from the PC debug.c (game6.4g/debug.c, Driver_sym2.i64), the
 * log header from the PC WinMain (game6.4g/shell.c). printMsg / printInfo / printWarning /
 * printError (driver.h) write to stdout (if redirected) and to the log through DebugLogPrintf.
 */

#include <stdio.h>
#include <stdarg.h>
#include <time.h>

#include "debuglog.h"

int gDebugLog = 1;		// the PC 0x555e8c
int log_size;

// [0x4c0a60] [D]
// NOTE: the PC debug.c (game6.4g): the first call of a run truncates the log.
void LogQuick(char *text)
{
	FILE *handle;

	if (!gDebugLog)
		return;

	handle = fopen("debug.log", "r+t");

	if (handle && log_size == 0)
	{
		fclose(handle);
		handle = fopen("debug.log", "wt");
	}
	else
	{
		if (handle)
			fclose(handle);

		handle = fopen("debug.log", "a+t");
	}

	if (handle)
	{
		fprintf(handle, "%s\n", text);
		log_size = ftell(handle);
		fclose(handle);
	}
}

// [0x4c0b1d] [D] [A]
// NOTE: the PC debug.c (game6.4g). [A] the C library instead of GetSystemTime
void LogTimestamp(char *text)
{
	char buffer[256];
	time_t now;
	struct tm *utc;

	now = time(NULL);
	utc = gmtime(&now);
	sprintf(buffer, "%s (%d:%02d.%02d)", text, utc->tm_hour, utc->tm_min, utc->tm_sec);
	LogQuick(buffer);
}

// [A]
// NOTE: the log header of the PC WinMain (game6.4g/shell.c); logLine1 and logLine2 are empty
// lines there.
void LogHeader(void)
{
	LogQuick("Driver - Log File -");
	LogQuick("Driver (c)1998-1999 Reflections Interactive");
	LogQuick("");
	LogQuick("Mucho respectomondo to Driver PC coder(s): ");
	LogQuick("Dirty Wayne, Evil Russ, Gentleman Jim, Guru Naif, Hodgy Hax, Steve Royston, Slurpy Chris.");
	LogQuick("");
}

// [A]
// NOTE: printMsg / printInfo / printWarning / printError: stdout and the log, one LogQuick
// line per call (a trailing newline is dropped, LogQuick adds its own).
void DebugLogPrintf(const char *fmt, ...)
{
	char buffer[1024];
	va_list args;
	int len;

	va_start(args, fmt);
	vsnprintf(buffer, sizeof(buffer), fmt, args);
	va_end(args);

	fputs(buffer, stdout);

	len = (int)strlen(buffer);
	if (len > 0 && buffer[len - 1] == '\n')
		buffer[len - 1] = '\0';
	LogQuick(buffer);
}
