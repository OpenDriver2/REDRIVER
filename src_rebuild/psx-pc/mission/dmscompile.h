// [A]
/* dmscompile.h - [A] psx-pc: text mission scripts (.dms) compiled to the PSX command stream */
#ifndef DMSCOMPILE_H
#define DMSCOMPILE_H

#define DMS_TEXT_FILE		"MISSIONS\\mission%d.dms"	/* the text script of a mission, in gDataFolder */

int CompileMissionText(const char *source, const char *name, char *script, int size);
int LoadMissionText(int missionnum, char *script, int size);

#endif // DMSCOMPILE_H
