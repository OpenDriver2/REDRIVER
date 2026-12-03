// [A]
/* debuglog.h - [A] psx-pc: the debug.log of the PC version (debuglog.c) */
#ifndef DEBUGLOG_H
#define DEBUGLOG_H

#include <string.h>

extern int gDebugLog;
extern int log_size;

void LogQuick(char *text);
void LogTimestamp(char *text);
void LogHeader(void);
void DebugLogPrintf(const char *fmt, ...);

#endif // DEBUGLOG_H
