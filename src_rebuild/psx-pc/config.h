// [A]
/* config.h - [A] psx-pc: the settings written back into config.ini (config.c) */
#ifndef CONFIG_H
#define CONFIG_H

extern char gConfigFile[260];		// the config.ini read (-ini <file>)

// the switches of the options screens (flat/moteloptions.c, frontend), 1 by default. They only stop the drawing
// (the sound, the videos): the game step makes the smoke, the debris and the tracks all the same.
extern int gDrawShadows;			// [render] shadows
extern int gDrawSmoke;				// [render] smoke
extern int gDrawDebris;				// [render] debris
extern int gDrawLensFlare;			// [render] lensFlare
extern int gDrawShinyCars;			// [render] shinyCars
extern int gDrawTyreTracks;			// [render] tireTracks
extern int gDrawMap;				// [render] overlayMap
extern int gUseReverb;				// [sound] reverb: the PC gUseEAX
extern int gAllowFMV;				// [game] fmv
extern int gUseDoppler;				// [sound] doppler (eax/pcsound.c)
extern int gAudioSpeakerMode;		// [sound] speakers, 0 - 4 (eax/alsound.c)

struct ini_t;
void LoadConfigSwitches(struct ini_t *config);
int SaveConfig(void);

#endif // CONFIG_H
