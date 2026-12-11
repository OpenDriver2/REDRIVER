// [A]
/* pcoptions.h - [A] psx-pc: the PC settings of the Options menu (pcoptions.c) */
#ifndef DR_FRONTEND_PCOPTIONS_H
#define DR_FRONTEND_PCOPTIONS_H

// the switches of the Detail screens here and in the motel (flat/moteloptions.c)
#define PC_DETAIL_SWITCHES	12
extern int *const pc_detail_switches[PC_DETAIL_SWITCHES];
int PCDetailSwitchText(int i);
void PCDetailSwitchChoose(int i);
char *PCLightsText(void);
void PCLightsChoose(void);

// the names of gAudioSpeakerMode, for the Sound screens
#define PC_SPEAKER_MODES	5
extern int pc_speaker_texts[PC_SPEAKER_MODES];

int SelectPCDetail(void);
int SelectPCControls(void);

// the sliders drawn as bars (the motel, the pause) and the steps of all of them
#define PC_SLIDER_W			127
void DrawPCSlider(int x, int y, float value, int selected);
int StepPCVolume(int volume, int dir);
float PCVolumeValue(int volume);
void StepPCDistance(float *value, float min, float max, int dir);

// the binds of a device (0 the keyboard, 1 the game controller), for the screens here and in the motel
const char *PCBindLabel(int device, int button);
void WaitPCBind(int device, int button, void (*draw)(void));
void WaitPCBindReleased(void (*draw)(void));

#endif
