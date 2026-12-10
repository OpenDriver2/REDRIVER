// [A]
/*
 * pc_types.h - [A] psx-pc: the types of the PC engine (game6.4g/dr_types.h) that the PSX game does
 * not have
 *
 * Not an original file. The PC drawing keeps its float MATRIX / VECTOR (docs/psx_platform_update.md,
 * rule 5: rendering on the float MATRIX); the PSX game step has IMATRIX / IVECTOR (sdk_types.h).
 * The layouts are those of game6.4g/dr_types.h. Only PC-only types go here: a name the PSX game
 * defines too (MODEL, CAR_DATA, ...) is the PSX one (docs/psx_inventory.md, section 6).
 */

#ifndef PC_TYPES_H
#define PC_TYPES_H

#define FX_GLIDE_NO_FUNC_PROTO
#include <glide.h>

// math.h of the PC engine

typedef struct VECTOR
{
	float vx;
	float vy;
	float vz;
} VECTOR;

typedef struct VECTOR4
{
	float vx;
	float vy;
	float vz;
	float vw;
} VECTOR4;

typedef struct MATRIX
{
	float m[4][3];
	float t[4];
} MATRIX;

// a 256x256 texture set (texture page) of the PC game (Engine/3dfx/tset.c)
typedef struct TextureSet
{
	char flags;
	unsigned char texture_slot;		// 255: not in texture memory
	char unk_3;
	char unk_4;
	void *data;
	int texture_ram_address;
	GrTexInfo *TInfo;
} TextureSet;

typedef struct HARDWARE_SETTINGS
{
	int rbits;
	int rshift;
	int gbits;
	int gshift;
	int bbits;
	int bshift;
	int abits;
	int ashift;
	int emulate_8bit;
	int device_flags;
	unsigned short *texlookup16;
} HARDWARE_SETTINGS;

// a model vertex of the PC drawing (game6.4g/dr_types.h), rotated and projected once per object
// (conv_points, VertexRotatePers)
typedef struct VERTEX
{
	int computed;		// current_vertex_computed_value when done this frame
	float oow;
	float ooz;
	float vx;
	float vy;
	float vz;
	float tx;			// rotated x / y before the projection
	float ty;
} VERTEX;

// sound.h of the PC engine (eax/pcsound.c, eax/alsound.c)

typedef int LONGVECTOR3[3];

typedef struct SOUND_CALLBACKS
{
	void (*CloseAudio)(void);
	int (*EnableDoppler)(int);
	void (*StartFrame)(void);
	void (*EndFrame)(void);
	void (*SetMasterVolume)(int);
	void (*SetSoundFormat)(int, int);
	void (*SetSpeakerMode)(int);
	void (*SetWorldStats)(float, float, float, float, float);
	void (*SetEnvironment)(int);
	int (*LoadSoundBuffer)(int, char *);
	int (*DuplicateSample)(int, int);
	void (*ReleaseSample)(int);
	void (*SetListenerPosition)(float, float, float);
	void (*SetListenerOrientation)(float, float, float, float, float, float);
	void (*SetListenerVelocity)(float, float, float);
	int (*PlayChannel)(int, int);
	void (*StopChannel)(int);
	void (*RestartChannel)(int);
	void (*SetChannelVolume)(int, int);
	void (*SetChannelFrequency)(int, int);
	void (*SetChannelPosition)(int, float, float, float);
	void (*SetChannelVelocity)(int, float, float, float);
	void (*SetChannelMode)(int, int);
	void (*GetChannelStatus)(int, void *);
} SOUND_CALLBACKS;

typedef struct DSOUND_CARD_INFO
{
	int field_00;
	char name[32];
} DSOUND_CARD_INFO;

// lamps.h of the PC engine

// NOTE: [A] psx-pc: 64 (the PC 20): the street lamps fade out towards the distance of the first one
// there is no room for (game/effects.c AddStreetLamps), and with 20 that was near in the streets full
// of lamp posts, so the lamps a little away lost their light
#define MAX_LAMPS		64

// a lamp lighting the models this frame (AddLamp); position in camera space
typedef struct GAMELAMP
{
	VECTOR position;
	int radius;
	VECTOR color;
	float sqradius;
	float scale;			// 1 / sqradius
} GAMELAMP;

// [A] the lamps (headlights, sirens, street lamps: AddLamp in object.c) reach LAMP_RANGE_SCALE
// times as far and fall off as the inverse square of the distance, 1 / (1 + LAMP_INV_SQUARE * x),
// x = d^2 / R^2 with R the new range, times (1 - x^2)^2 to reach 0 at R (AddLampLight in
// polydraw.c, the shader in glide_gl.c), instead of 1 - d^2 / r^2; comment out for the original
// falloff and range (as game6.4g dr_globals.h)
#define OPENDRIVER_SMOOTH_LAMPS
#define LAMP_RANGE_SCALE	2		// the range of every lamp times this
#define LAMP_INV_SQUARE		8.0	// 16 / 2^2: half the light at a half of the original range

// [A] the lamps light each pixel in the OpenGL device's shader (glide_gl.c) instead of each vertex
// (AddLampLight in polydraw.c), with the falloff of OPENDRIVER_SMOOTH_LAMPS; comment out for the
// light per vertex
#define OPENDRIVER_PIXEL_LIGHTS

// [A] OPENDRIVER_PIXEL_LIGHTS: tmuvtx[1].oow of a draw vertex the lamps light (polydraw.c); the
// second TMU is not used, a value no vertex has by chance. tmuvtx[1].sow, tow and z hold the point
// in camera space.
#define PIXEL_LAMP_MARK		-4096.0f

typedef struct PLAMP_RGB
{
	float red;
	float green;
	float blue;
} PLAMP_RGB;

// a lamp to add later in the frame (AddPendingLamp)
typedef struct PENDING_LAMP
{
	VECTOR position;
	int range;
	PLAMP_RGB colour;
} PENDING_LAMP;

#endif // PC_TYPES_H
