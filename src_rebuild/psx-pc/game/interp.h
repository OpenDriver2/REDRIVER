// [A]
/*
 * interp.h - [A] psx-pc: the frame drawn between two steps of the game (OPENDRIVER_INTERPOLATE)
 *
 * Not an original file. The PSX steps the game 30 times a second (2 vertical blanks of 60 Hz,
 * glaunch.c GameLoop); the PC display shows 60 frames a second: between two frames of the game
 * one more is drawn, its moving things half way between the last two steps.
 *
 * The frames of one turn of GameLoop: the frame of the step before (shown by SwapDrawBuffers),
 * the camera of this turn, the in-between frame (InterpDrawFrame: drawn and shown, one vertical
 * blank), the frame of this turn (RenderGame), the step, the wait of one vertical blank.
 * Frame N shows the state after step N - 1 with camera N; the in-between frame before it shows
 * the state between steps N - 2 and N - 1 (kept by INTERP_KEEP before step N - 1) with the camera
 * between N - 1 and N.
 *
 * The in-between frame is drawn as the pause menu draws the game (pauseflag 1): the PSX functions
 * move nothing. What the drawing writes anyway (rand, drawCarMat, the GTE, the light clocks) is
 * kept and put back (interp.c); functions that change something even in a pause test
 * interp_frame, as they test poly_mirror_view for the rear view mirror.
 */
#ifndef DR_GAME_INTERP_H
#define DR_GAME_INTERP_H

#include "pc_types.h"

// [A] the in-between frames; undefine for the PSX rate of frames
#define OPENDRIVER_INTERPOLATE

// what the parts (InterpCars, InterpWorld, InterpEffects) are asked to do
#define INTERP_KEEP			0	// before the step: keep the state the step is going to change
#define INTERP_BLEND		1	// before the in-between frame is drawn: put the blend of the kept and the current state in place
#define INTERP_RESTORE		2	// after it is drawn: put the current state back
#define INTERP_RESET		3	// nothing kept is good any more (a new game, a jump, a replay seek)

extern int gInterpolate;		// [render] interpolation (host_main.c), 1 by default
extern int interp_frame;		// 1 while the in-between frame is drawn
extern int interp_camera;		// 1 while the camera of the in-between frame is the blended one (InterpBlendCamera)
extern float interp_t;			// where it is between the two steps: 0 the one before, 1 the last (0.5)

// glaunch.c GameLoop
void InterpKeepState(void);		// right before the step
int InterpDrawFrame(void);		// after the camera of the turn, before RenderGame; 1 if a frame was shown (one vertical blank waited)
void InterpReset(void);			// GameLoop start, replay seeks

// the motel (flat/frontend.c StartOfMotelFrame, flat/flat.c FadeMotel): after the camera of the frame, before
// its DrawMap; 1 if a frame was shown (one vertical blank waited, MotelEndFrame waits one more)
int InterpMotelFrame(void);

// testmath.c BuildWorldMatrix: the float camera of the in-between frame
void InterpBlendCamera(void);

// helpers for the parts
int InterpInt(int a, int b);					// a + (b - a) * interp_t, rounded
int InterpAngle(int a, int b);					// angles of 4096 a turn, the short way round, 0..4095
float InterpFloat(float a, float b);
void InterpRotation(const float a[3][3], const float b[3][3], float out[3][3]);	// rows blended and made orthonormal again (a mirrored matrix stays mirrored)
void InterpIMatrix(const IMATRIX *a, const IMATRIX *b, IMATRIX *out);			// the same for a PSX matrix (4096 is 1), t[] blended too

// the parts, each in its own file (INTERP_KEEP, INTERP_BLEND, INTERP_RESTORE, INTERP_RESET)
void InterpCars(int op);		// game/interp_cars.c: the cars
void InterpWorld(int op);		// game/interp_world.c: the pedestrians, the events, the animated objects
void InterpEffects(int op);		// game/interp_fx.c: the effects (debris, smoke, sparks ...)

// game/system.c: SwapDrawBuffers without the sound of the frame
void ShowInterpFrame(void);

// game/asmmath.c: the BIOS rand seed, kept over the in-between frame
unsigned int GetPsxRandSeed(void);
void SetPsxRandSeed(unsigned int seed);

#endif
