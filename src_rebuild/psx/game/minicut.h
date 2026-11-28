/* minicut.c - GENERATED from the IDB by psx/tools/gen_headers.py; edit only the hand-written block. */
#ifndef DR_GAME_MINICUT_H
#define DR_GAME_MINICUT_H

void PlaceCameraMiniCutScene(MCS_DATA *mcs);                                    /* 0x3D6C0 */
BOOL InitMiniCutScene(MCS_DATA *mcsData);                                       /* 0x61220 */
int ControlMiniCutScene(MCS_DATA *mcs);                                         /* 0x61240 */
int Distance3D(VECTOR *posA, VECTOR *posB);                                     /* 0x612FC */
int GetMCSCameraPosition(MCS_CAMERA *camera, VECTOR *position);                 /* 0x61374 */
int SetMCSCameraProgress(MCS_CAMERA *camera, VECTOR *position);                 /* 0x61408 */
int MiniCutSceneWalk(MCS_CAMERA *camera);                                       /* 0x614DC */
int InitMiniCutSceneCamera(MCS_CAMERA *camera);                                 /* 0x618C8 */
void StartMiniCutScene(MCS_DATA *mcs);                                          /* 0x61A14 */
/* ---- hand-written, kept by gen_headers.py ---- */
/* ---- end of hand-written ---- */

#endif
