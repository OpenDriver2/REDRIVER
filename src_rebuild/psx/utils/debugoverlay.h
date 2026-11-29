#ifndef DEBUGOVERLAY_H
#define DEBUGOVERLAY_H

/* [A] Debug lines in the world, as REDRIVER2 utils/DebugOverlay.cpp (PC build only).
   Debug_AddLine* queue a line (world positions, y up as in the game data), DrawDebugOverlays
   draws the queue at the end of the 3D scene. gShowCollisionDebug is switched with key 2:
   1 - the car and the building boxes of CarBuildingCollision (red when they collide).
   DoFreeCamera is the REDRIVER2 free camera (F7). */

#ifndef PSX

#ifdef __cplusplus
extern "C" {
#endif

extern int gShowCollisionDebug;

void Debug_AddLine(VECTOR *pointA, VECTOR *pointB, CVECTOR *color);
void Debug_AddLineOfs(VECTOR *pointA, VECTOR *pointB, VECTOR *ofs, CVECTOR *color);
void Debug_AddBox2D(CDATA2D *body, int y, CVECTOR *color);
void DrawDebugOverlays(void);

extern int g_FreeCameraControls;
extern int g_FreeCameraEnabled;
extern SVECTOR g_FreeCameraRotation;

void DoFreeCamera(void);
void Debug_PrintPosition(void);

#ifdef __cplusplus
}
#endif

#endif /* PSX */

#endif
