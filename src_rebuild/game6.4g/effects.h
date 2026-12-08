/*
 * effects.h - globals and functions of effects.c used by other files
 */

#ifndef EFFECTS_H
#define EFFECTS_H

#include "dr_types.h"

// globals
// most references: effects.c 2, glaunch.c 1
extern char gNightRed;
extern char gNightGreen;
extern char gNightBlue;
extern int text3d[2];
extern RAIN_LIST gNormalRainList;
extern char gDuskGreen;
extern RAIN_LIST gMirroredRainList;
extern char gDawnRed;
extern int gDawnTimer;
extern RAIN_LIST *gRainList;
extern char gDawnBlue;
extern int gDoPlayerHeadlight;
extern int gNumLightReflections;
extern char gDawnGreen;
extern int gLampDawnScale;
extern char gDuskRed;
extern char gDuskBlue;

// [A] GetCoverType
#define COVER_NONE		0
#define COVER_GARAGE	1
#define COVER_TUNNEL	2

// functions
extern void AddRainDrops(void);
extern void AddSnow(void);
extern void ChangeLightLevel(void);
extern void ChangeSkyRGB(u_char red, u_char green, u_char blue);
extern int CheckForUnderCover(float x, float y, float z);
extern int GetCoverType(float x, float y, float z);
extern void DisplayLightReflections(void);
extern void DoDawn(void);
extern void DoDusk(void);
extern void DoNightSpecificStuff(void);
extern void Draw3dText(void);
extern void DrawCheckpoint(CHECKPOINT_DATA *cp);
extern void DrawRainDrops(void);
extern void DrawSnow(void);
extern void DrawWord(int word, int frame);
extern void Handle3dText(void);
extern void HandleRainDrops(void);
extern void HandleSnow(void);
extern void InitEffectGlobals(void);
extern void SetupLightning(void);
extern void SetupRain(RAIN_LIST *rain);
extern void SetupSnow(RAIN_LIST *snow);
extern void StoreLightReflection(VECTOR4 *pos, char type, char transparency);

#endif // EFFECTS_H
