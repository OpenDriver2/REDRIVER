// [A]
/* config.h - [A] psx-pc: the settings written back into config.ini (config.c) */
#ifndef CONFIG_H
#define CONFIG_H

extern char gConfigFile[260];		// the config.ini read (-ini <file>)

int SaveConfig(void);

#endif // CONFIG_H
