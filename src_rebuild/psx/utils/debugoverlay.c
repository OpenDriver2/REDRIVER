#include "driver.h"
/* [A] Debug lines in the world, as REDRIVER2 utils/DebugOverlay.cpp (PC build only).
   The lines are queued during the game update (Debug_AddLine*) and drawn by DrawDebugOverlays
   at the end of the 3D scene (DrawEverything). */

#ifndef PSX

#include "../dr_types.h"
#include "debugoverlay.h"
#include "../game/asmmath.h"
#include "../sound/sound.h"

#define MAX_DEBUG_LINES		512
#define DEBUG_LINE_DIST		15000

typedef struct LineDef_t
{
	VECTOR posA, posB;
	CVECTOR color;
} LineDef_t;

int gShowCollisionDebug = 0;

static LineDef_t gDebug_Lines[MAX_DEBUG_LINES];
static int gDebug_numLines = 0;

// [A]
void DrawDebugOverlays(void)
{
	VECTOR zerov = { 0 };
	SVECTOR a, b;
	LineDef_t *ld;
	LINE_F2 *line;
	DR_TPAGE *tp;
	int z;

	while (gDebug_numLines > 0)
	{
		ld = &gDebug_Lines[gDebug_numLines - 1];

		gte_SetTransVector(&zerov);
		gte_SetRotMatrix(&inv_camera_matrix);

		a.vx = ld->posA.vx - camera_position.vx;
		a.vy = ld->posA.vy - camera_position.vy;
		a.vz = ld->posA.vz - camera_position.vz;

		b.vx = ld->posB.vx - camera_position.vx;
		b.vy = ld->posB.vy - camera_position.vy;
		b.vz = ld->posB.vz - camera_position.vz;

		gte_ldv3(&a, &b, &b);
		gte_rtpt();
		gte_avsz4();
		gte_stopz(&z);

		if (z > 0)
		{
			line = (LINE_F2 *)current->primptr;
			setLineF2(line);
			setSemiTrans(line, 1);

			gte_stsxy0(&line->x0);
			gte_stsxy1(&line->x1);

			setRGB0(line, ld->color.r, ld->color.g, ld->color.b);

			addPrim(current->ot + 2, line);
			current->primptr += sizeof(LINE_F2);
		}

		gDebug_numLines--;
	}

	tp = (DR_TPAGE *)current->primptr;
	setDrawTPage(tp, 1, 1, 0);
	addPrim(current->ot + 2, tp);
	current->primptr += sizeof(DR_TPAGE);
}

// [A]
void Debug_AddLine(VECTOR *pointA, VECTOR *pointB, CVECTOR *color)
{
	VECTOR zero = { 0 };

	Debug_AddLineOfs(pointA, pointB, &zero, color);
}

// [A]
void Debug_AddLineOfs(VECTOR *pointA, VECTOR *pointB, VECTOR *ofs, CVECTOR *color)
{
	LineDef_t *ld;
	int dx, dz;

	if (gDebug_numLines >= MAX_DEBUG_LINES)
		return;

	dx = camera_position.vx - (pointA->vx + ofs->vx);
	dz = camera_position.vz - (pointA->vz + ofs->vz);

	if (dx * dx + dz * dz > DEBUG_LINE_DIST * DEBUG_LINE_DIST)
		return;

	ld = &gDebug_Lines[gDebug_numLines++];

	ld->posA.vx = pointA->vx + ofs->vx;
	ld->posA.vy = -(pointA->vy + ofs->vy);
	ld->posA.vz = pointA->vz + ofs->vz;

	ld->posB.vx = pointB->vx + ofs->vx;
	ld->posB.vy = -(pointB->vy + ofs->vy);
	ld->posB.vz = pointB->vz + ofs->vz;

	ld->color = *color;
}

// [A]
// the 2D box of a collision body (bcollided2d) at height y: the axes red and yellow,
// the outline in the colour
void Debug_AddBox2D(CDATA2D *body, int y, CVECTOR *color)
{
	static CVECTOR rrcv = { 250, 0, 0 };
	static CVECTOR yycv = { 250, 250, 0 };
	VECTOR zero = { 0 };
	VECTOR pos;
	VECTOR ax[2];
	VECTOR box_points[4];
	int i;

	pos.vx = body->x.vx;
	pos.vy = y;
	pos.vz = body->x.vz;

	for (i = 0; i < 2; i++)
	{
		ax[i].vx = (body->axis[i].vx * body->length[i]) >> 12;
		ax[i].vy = 0;
		ax[i].vz = (body->axis[i].vz * body->length[i]) >> 12;
	}

	Debug_AddLineOfs(&zero, &ax[0], &pos, &rrcv);
	Debug_AddLineOfs(&zero, &ax[1], &pos, &yycv);

	// front left, front right, back right, back left
	box_points[0].vx = ax[0].vx - ax[1].vx;
	box_points[0].vz = ax[0].vz - ax[1].vz;
	box_points[1].vx = ax[0].vx + ax[1].vx;
	box_points[1].vz = ax[0].vz + ax[1].vz;
	box_points[2].vx = -ax[0].vx + ax[1].vx;
	box_points[2].vz = -ax[0].vz + ax[1].vz;
	box_points[3].vx = -ax[0].vx - ax[1].vx;
	box_points[3].vz = -ax[0].vz - ax[1].vz;

	for (i = 0; i < 4; i++)
		box_points[i].vy = 0;

	for (i = 0; i < 4; i++)
		Debug_AddLineOfs(&box_points[i], &box_points[(i + 1) & 3], &pos, color);
}

// [A] REDRIVER2 free camera: F7 switches it, the mouse turns it, W/S/A/D fly
int g_FreeCameraControls = 0;
int g_FreeCameraEnabled = 0;
VECTOR g_FreeCameraPosition;
SVECTOR g_FreeCameraRotation;
VECTOR g_FreeCameraVelocity;

// [A]
// replaces the camera placed by the game (GameLoop frameSetup) with the free camera
static void BuildFreeCameraMatrix(void)
{
	camera_position = g_FreeCameraPosition;
	camera_angle.vx = g_FreeCameraRotation.vx & 0xFFF;
	camera_angle.vy = g_FreeCameraRotation.vy & 0xFFF;
	camera_angle.vz = g_FreeCameraRotation.vz & 0xFFF;
	lis_pos = camera_position;

	BuildWorldMatrix();
}

// [A]
void DoFreeCamera(void)
{
	int sign;

	if (g_FreeCameraEnabled == 0)
	{
		g_FreeCameraPosition = camera_position;
		g_FreeCameraRotation = camera_angle;
		g_FreeCameraVelocity.vx = 0;
		g_FreeCameraVelocity.vy = 0;
		g_FreeCameraVelocity.vz = 0;
		return;
	}

	BuildFreeCameraMatrix();

	g_FreeCameraPosition.vx += g_FreeCameraVelocity.vx >> 12;
	g_FreeCameraPosition.vy += g_FreeCameraVelocity.vy >> 12;
	g_FreeCameraPosition.vz += g_FreeCameraVelocity.vz >> 12;

	// deaccel
	g_FreeCameraVelocity.vx -= g_FreeCameraVelocity.vx / 8;
	g_FreeCameraVelocity.vy -= g_FreeCameraVelocity.vy / 8;
	g_FreeCameraVelocity.vz -= g_FreeCameraVelocity.vz / 8;

	// forward/back
	if (g_FreeCameraControls & 0x3)
	{
		sign = (g_FreeCameraControls & 0x2) ? -1 : 1;

		g_FreeCameraVelocity.vx += inv_camera_matrix.m[2][0] * 32 * sign;
		g_FreeCameraVelocity.vy += inv_camera_matrix.m[2][1] * 32 * sign;
		g_FreeCameraVelocity.vz += inv_camera_matrix.m[2][2] * 32 * sign;
	}

	// right/left
	if (g_FreeCameraControls & 0xC)
	{
		sign = (g_FreeCameraControls & 0x8) ? 1 : -1;

		g_FreeCameraVelocity.vx += inv_camera_matrix.m[0][0] * 32 * sign;
		g_FreeCameraVelocity.vy += inv_camera_matrix.m[0][1] * 32 * sign;
		g_FreeCameraVelocity.vz += inv_camera_matrix.m[0][2] * 32 * sign;
	}
}

// [A]
// key 1: the player car and camera positions to the log (REDRIVER2 shows them on screen)
void Debug_PrintPosition(void)
{
	CAR_DATA *cp;

	cp = &car_data[PlayerCar];

	printf("car %d: X %d Y %d Z %d dir %d; camera: X %d Y %d Z %d angle %d %d %d\n", PlayerCar,
		cp->where.t[0], cp->where.t[1], cp->where.t[2], cp->direction & 0xFFF,
		camera_position.vx, camera_position.vy, camera_position.vz,
		camera_angle.vx, camera_angle.vy, camera_angle.vz);
}

#endif /* PSX */
