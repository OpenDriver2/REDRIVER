// [A]
/*
 * Engine/psxdraw.c - [A] psx-pc: the drawing of the PSX game code on the PC device
 *
 * Not an original file. The PSX game draws by linking primitives into an ordering table (OT)
 * that the GPU draws at the next SwapDrawBuffers. Here each primitive is a command kept in a list
 * per OT index, in the same order, and PD_EndFrame (SwapDrawBuffers) draws them through
 * D3DGlide/psx_gl.c and shows the frame. No GPU and no VRAM are emulated: a command holds the
 * vertices the PSX primitive would hold. See psxdraw.h and docs/psx_render.md.
 */

#include <math.h>
#include <string.h>

#include "driver.h"
#include "Engine/psxdraw.h"
#include "Engine/3dfx/gfxinit.h"
#include "D3DGlide/glide_gl.h"
#include "D3DGlide/glide_ptrs.h"
#include "D3DGlide/system.h"
#include "D3DGlide/psx_gl.h"
#include "shell.h"

#define PD_MAX_COMMANDS		65536
#define PD_MAX_VERTICES		(PD_MAX_COMMANDS * 6)

// command types
#define CMD_POLY			0		// untextured polygon or tile: the semi-transparency mode is the current one
#define CMD_POLY_TEX		1		// textured polygon: sets the current texture page
#define CMD_LINE			2		// untextured line: the semi-transparency mode is the current one
#define CMD_SPRITE			3		// sprite: the texture page and its mode are the current ones
#define CMD_DRAWMODE		4		// DR_TPAGE / DR_MODE: sets the current texture page
#define CMD_CALLBACK		5		// a function of the caller, drawn at this place of the order
#define CMD_DRAWAREA		6		// DR_AREA: the clip rectangle of the primitives drawn after it

typedef struct PD_CMD
{
	int next;					// the command added before it to the same OT index
	unsigned char type;
	unsigned char flags;		// PD_SEMITRANS, PD_SHADETEX, ...
	unsigned short tpage;
	int first;					// its vertices in pd_vertices
	int count;
	void (*func)(void *data);
	void *data;
	short area[4];				// CMD_DRAWAREA: x, y, w, h
} PD_CMD;

static int pd_active;
static int pd_keep_last_frame;
static int pd_overflow_reported;

static int pd_ot[PD_OT_SIZE];		// the last command added to each OT index, -1 none
static int pd_ot_min;
static int pd_ot_max;
static PD_CMD pd_commands[PD_MAX_COMMANDS];
static int pd_num_commands;
static PSXGLVERTEX pd_vertices[PD_MAX_VERTICES];
static int pd_num_vertices;
static PSXGLVERTEX pd_stream[PD_MAX_VERTICES];

// the GPU draw mode as the commands are drawn: the texture page with its semi-transparency mode
static unsigned short pd_tpage;

// projection (float, rule 5)
static float pd_rot[3][3];
static float pd_trans[3];
static float pd_ofx = 256.0f;		// SetGeomOffset(256, 120) of the game
static float pd_ofy = 120.0f;
static float pd_proj_h = 256.0f;	// scr_z of the last 3D primitive

// [A] the camera of the 3D path: its float rotation and the integer one it was made with
static float pd_cam[3][3];
static IMATRIX pd_cam_int;
static int pd_cam_made;

//------------------------------------------------------------------------------------------
// Frame

// [A]
static void ClearCommands(void)
{
	int i;

	for (i = pd_ot_min; i <= pd_ot_max; i++)
		pd_ot[i] = -1;

	pd_ot_min = PD_OT_SIZE;
	pd_ot_max = -1;
	pd_num_commands = 0;
	pd_num_vertices = 0;
}

// [A]
// After InitDisplay: the program and the textures of the PSX drawing.
int PD_Init(void)
{
	int i;

	for (i = 0; i < PD_OT_SIZE; i++)
		pd_ot[i] = -1;

	pd_ot_min = PD_OT_SIZE;
	pd_ot_max = -1;
	pd_num_commands = 0;
	pd_num_vertices = 0;
	pd_tpage = 0;

	pd_active = psxgl_Init();

	if (pd_active)
		PD_BeginFrame();

	return pd_active;
}

// [A]
void PD_Shutdown(void)
{
	psxgl_Shutdown();
	pd_active = 0;
}

// [A]
int PD_IsActive(void)
{
	return pd_active && psxgl_Active();
}

// [A]
// A new frame: the back buffer cleared (StartOfFrame).
void PD_BeginFrame(void)
{
	if (!PD_IsActive())
		return;

	StartOfFrame();
}

// [A]
// -screenshot <file> <frame>: the frame as a 24 bit BMP, for checks without looking.
char gScreenshotFile[128];
int gScreenshotFrame = -1;
static int pd_frames_shown;

// [A]
static void SaveScreenshot(const char *filename)
{
	LFB_INFO info;
	FILE *fp;
	unsigned char header[54];
	unsigned char *row;
	unsigned char *src;
	int width;
	int height;
	int stride;
	int x;
	int y;

	if (!grLfbLock(GR_BUFFER_BACKBUFFER, &info))
		return;

	width = display_width;
	height = display_height;
	stride = (width * 3 + 3) & ~3;

	fp = fopen(filename, "wb");
	row = (unsigned char *)malloc(stride);

	if (fp && row)
	{
		memset(header, 0, sizeof(header));
		header[0] = 'B';
		header[1] = 'M';
		*(int *)&header[2] = 54 + stride * height;
		*(int *)&header[10] = 54;
		*(int *)&header[14] = 40;
		*(int *)&header[18] = width;
		*(int *)&header[22] = height;
		*(short *)&header[26] = 1;
		*(short *)&header[28] = 24;
		*(int *)&header[34] = stride * height;
		fwrite(header, 1, sizeof(header), fp);

		memset(row, 0, stride);

		// the lock gives B, G, R, 0 with the top row first; a BMP starts at the bottom
		for (y = height - 1; y >= 0; y--)
		{
			src = (unsigned char *)info.info.lfbPtr + y * info.info.strideInBytes;

			for (x = 0; x < width; x++)
			{
				row[x * 3 + 0] = src[x * 4 + 0];
				row[x * 3 + 1] = src[x * 4 + 1];
				row[x * 3 + 2] = src[x * 4 + 2];
			}

			fwrite(row, 1, stride, fp);
		}

		printInfo("screenshot: %s (frame %d)\n", filename, pd_frames_shown);
	}

	if (fp)
		fclose(fp);

	free(row);

	gr_LfbUnlock(GR_LFB_READ_ONLY, GR_BUFFER_BACKBUFFER);
}

// [A]
// The frame drawn (the PSX DrawOTag of SwapDrawBuffers) and shown, then the window events.
void PD_EndFrame(void)
{
	if (PD_IsActive())
	{
		PD_Flush();

		if (gScreenshotFile[0] && pd_frames_shown == gScreenshotFrame)
			SaveScreenshot(gScreenshotFile);

		pd_frames_shown++;
		EndOfFrame();
	}

	if (gWindow)
		HandleWinMessages();
}

// [A]
// The PSX CopyFrameBuffer: the next frame starts from the last one shown (Fast Forward).
void PD_KeepLastFrame(void)
{
	pd_keep_last_frame = 1;
}

// [A]
// The layer of a tpage word: the page (bits 0-4) and the colour mode (bits 7-8).
static int TPageLayer(unsigned short tpage)
{
	int mode;

	mode = (tpage >> 7) & 3;

	if (mode == 0)
		return PSXGL_LAYER_4BIT + (tpage & 31);

	if (mode == 1)
		return PSXGL_LAYER_8BIT + (tpage & 31);

	return PSXGL_LAYER_15BIT + (tpage & 31);
}

// [A]
// The draw state through the commands in drawing order: the texture page of sprites and the
// semi-transparency mode of the untextured primitives as the GPU would have them.
static void ResolveCommands(void)
{
	int ot;
	int c;
	int i;
	int layer;
	PD_CMD *cmd;
	PSXGLVERTEX *v;

	for (ot = pd_ot_max; ot >= pd_ot_min; ot--)
	{
		for (c = pd_ot[ot]; c != -1; c = cmd->next)
		{
			cmd = &pd_commands[c];
			v = &pd_vertices[cmd->first];

			switch (cmd->type)
			{
				case CMD_DRAWMODE:
					pd_tpage = cmd->tpage;
					break;

				case CMD_POLY_TEX:
					pd_tpage = cmd->tpage;
					psxgl_UseLayer(v->layer);
					break;

				case CMD_POLY:
				case CMD_LINE:
					if (cmd->flags & PD_SEMITRANS)
					{
						for (i = 0; i < cmd->count; i++)
							v[i].flags = (short)((v[i].flags & ~(3 << PSXGL_ABR_SHIFT)) | (PD_TPAGE_ABR(pd_tpage) << PSXGL_ABR_SHIFT));
					}
					break;

				case CMD_SPRITE:
					layer = TPageLayer(pd_tpage);
					psxgl_UseLayer(layer);

					for (i = 0; i < cmd->count; i++)
					{
						v[i].layer = (short)layer;
						v[i].flags = (short)((v[i].flags & ~(3 << PSXGL_ABR_SHIFT)) | (PD_TPAGE_ABR(pd_tpage) << PSXGL_ABR_SHIFT));
					}
					break;
			}
		}
	}
}

// [A]
// Draws what was added so far in the order of the OT and empties the lists: as DrawOTag and
// DrawSync. SwapDrawBuffers does it through PD_EndFrame; a loop that draws a table of its own
// mid-frame (DrawOTag / DrawPrim + DrawSync) calls it itself.
void PD_Flush(void)
{
	int ot;
	int c;
	int count;
	int primitive;
	int subtract;
	int batch_primitive;
	int batch_subtract;
	int depth;
	int batch_depth;
	unsigned short tpage;
	PD_CMD *cmd;
	PSXGLVERTEX *v;

	if (!PD_IsActive())
	{
		ClearCommands();
		return;
	}

	if (pd_keep_last_frame)
	{
		pd_keep_last_frame = 0;
		gl_CopyFrontToBack();
	}

	if (pd_num_commands == 0)
		return;

	// the state of the GPU replayed twice: once to know the layers, once to draw
	tpage = pd_tpage;
	ResolveCommands();
	pd_tpage = tpage;

	psxgl_Begin();
	psxgl_SetProjection(pd_ofx, pd_ofy, pd_proj_h);

	count = 0;
	batch_primitive = PSXGL_TRIANGLES;
	batch_subtract = 0;
	batch_depth = PSXGL_DEPTH_OFF;

	for (ot = pd_ot_max; ot >= pd_ot_min; ot--)
	{
		for (c = pd_ot[ot]; c != -1; c = cmd->next)
		{
			cmd = &pd_commands[c];
			v = &pd_vertices[cmd->first];

			if (cmd->type == CMD_DRAWMODE)
			{
				pd_tpage = cmd->tpage;
				continue;
			}

			if (cmd->type == CMD_DRAWAREA)
			{
				psxgl_Draw(batch_primitive, batch_subtract, pd_stream, count);
				count = 0;

				psxgl_SetDrawArea(cmd->area[0], cmd->area[1], cmd->area[2], cmd->area[3]);
				continue;
			}

			if (cmd->type == CMD_CALLBACK)
			{
				psxgl_Draw(batch_primitive, batch_subtract, pd_stream, count);
				count = 0;

				psxgl_End();
				cmd->func(cmd->data);
				psxgl_Begin();
				psxgl_SetProjection(pd_ofx, pd_ofy, pd_proj_h);
				psxgl_SetDepth(batch_depth);
				continue;
			}

			if (cmd->type == CMD_POLY_TEX)
				pd_tpage = cmd->tpage;

			primitive = cmd->type == CMD_LINE ? PSXGL_LINES : PSXGL_TRIANGLES;
			subtract = (v->flags & PSXGL_SEMITRANS) && ((v->flags >> PSXGL_ABR_SHIFT) & 3) == 2;

			if (!(v->flags & PSXGL_3D) || (v->flags & PSXGL_NODEPTHTEST))
				depth = PSXGL_DEPTH_OFF;
			else if (v->flags & PSXGL_NODEPTHWRITE)
				depth = PSXGL_DEPTH_TEST;
			else
				depth = PSXGL_DEPTH_WRITE;

			if (count != 0 && (primitive != batch_primitive || subtract != batch_subtract || depth != batch_depth))
			{
				psxgl_Draw(batch_primitive, batch_subtract, pd_stream, count);
				count = 0;
			}

			if (depth != batch_depth)
				psxgl_SetDepth(depth);

			batch_primitive = primitive;
			batch_subtract = subtract;
			batch_depth = depth;

			memcpy(&pd_stream[count], v, cmd->count * sizeof(PSXGLVERTEX));
			count += cmd->count;
		}
	}

	psxgl_Draw(batch_primitive, batch_subtract, pd_stream, count);
	psxgl_End();

	ClearCommands();
}

//------------------------------------------------------------------------------------------
// Primitives

// [A]
// A command at the head of the list of an OT index (addPrim), with room for count vertices.
static PD_CMD *AddCommand(int ot, int type, int flags, unsigned short tpage, int count)
{
	PD_CMD *cmd;

	if (!pd_active)
		return NULL;

	if (pd_num_commands >= PD_MAX_COMMANDS || pd_num_vertices + count > PD_MAX_VERTICES)
	{
		if (!pd_overflow_reported)
		{
			pd_overflow_reported = 1;
			printWarning("psxdraw: more than %d primitives in a frame, the rest is not drawn\n", PD_MAX_COMMANDS);
		}

		return NULL;
	}

	if (ot < 0)
		ot = 0;
	else if (ot >= PD_OT_SIZE)
		ot = PD_OT_SIZE - 1;

	cmd = &pd_commands[pd_num_commands];

	cmd->type = (unsigned char)type;
	cmd->flags = (unsigned char)flags;
	cmd->tpage = tpage;
	cmd->first = pd_num_vertices;
	cmd->count = count;
	cmd->func = NULL;
	cmd->data = NULL;

	cmd->next = pd_ot[ot];
	pd_ot[ot] = pd_num_commands;

	if (ot < pd_ot_min)
		pd_ot_min = ot;

	if (ot > pd_ot_max)
		pd_ot_max = ot;

	pd_num_commands++;
	pd_num_vertices += count;

	return cmd;
}

// [A]
static void MakeVertex(PSXGLVERTEX *dv, const PD_VERT *sv, const PD_VERT *colour, int layer, unsigned short clut, int flags)
{
	dv->x = (float)sv->x;
	dv->y = (float)sv->y;
	dv->z = 0.0f;
	dv->r = colour->r;
	dv->g = colour->g;
	dv->b = colour->b;
	dv->a = 255;
	dv->u = (float)sv->u;
	dv->v = (float)sv->v;
	dv->clutx = (short)((clut & 63) * 16);
	dv->cluty = (short)((clut >> 6) & 511);
	dv->layer = (short)layer;
	dv->flags = (short)flags;
	dv->umin = 0;
	dv->vmin = 0;
	dv->umax = 255;
	dv->vmax = 255;
}

// [A]
// The PSX vertex flags of a primitive: shade texture, semi-transparency and its mode.
static int VertexFlags(int flags, unsigned short tpage)
{
	int vflags;

	vflags = 0;

	if ((flags & PD_SHADETEX) && (flags & PD_TEXTURED))
		vflags |= PSXGL_SHADETEX;

	if (flags & PD_SEMITRANS)
	{
		vflags |= PSXGL_SEMITRANS;

		if (flags & PD_TEXTURED)
			vflags |= PD_TPAGE_ABR(tpage) << PSXGL_ABR_SHIFT;
	}

	return vflags;
}

// [A]
// POLY_F3 / F4 / FT3 / FT4 / G3 / G4 / GT3 / GT4: nverts 3 or 4 in the PSX order (a quad is the
// triangles 0 1 2 and 1 2 3). tpage / clut / uv only with PD_TEXTURED, the colours of v[1..] only
// with PD_GOURAUD.
void PD_AddPoly(int ot, int nverts, int flags, unsigned short tpage, unsigned short clut, const PD_VERT *v)
{
	static const int quad[6] = { 0, 1, 2, 1, 2, 3 };
	PD_CMD *cmd;
	PSXGLVERTEX *dv;
	int count;
	int layer;
	int vflags;
	int i;
	int k;

	count = nverts == 4 ? 6 : 3;

	cmd = AddCommand(ot, (flags & PD_TEXTURED) ? CMD_POLY_TEX : CMD_POLY, flags, tpage, count);

	if (cmd == NULL)
		return;

	layer = (flags & PD_TEXTURED) ? TPageLayer(tpage) : PSXGL_LAYER_NONE;
	vflags = VertexFlags(flags, tpage);
	dv = &pd_vertices[cmd->first];

	for (i = 0; i < count; i++)
	{
		k = quad[i];
		MakeVertex(&dv[i], &v[k], (flags & PD_GOURAUD) ? &v[k] : &v[0], layer, clut, vflags);
	}
}

// [A]
// LINE_F2 / LINE_G2 (a LINE_F3 / F4 is one call per segment).
void PD_AddLine(int ot, int flags, const PD_VERT *v0, const PD_VERT *v1)
{
	PD_CMD *cmd;
	PSXGLVERTEX *dv;
	int vflags;

	flags &= ~(PD_TEXTURED | PD_SHADETEX);

	cmd = AddCommand(ot, CMD_LINE, flags, 0, 2);

	if (cmd == NULL)
		return;

	vflags = VertexFlags(flags, 0);
	dv = &pd_vertices[cmd->first];

	MakeVertex(&dv[0], v0, v0, PSXGL_LAYER_NONE, 0, vflags);
	MakeVertex(&dv[1], v1, (flags & PD_GOURAUD) ? v1 : v0, PSXGL_LAYER_NONE, 0, vflags);
}

// [A]
// TILE / TILE_1 / TILE_8 / TILE_16: a flat rectangle, rgb as PD_RGB.
void PD_AddTile(int ot, int flags, int x, int y, int w, int h, unsigned int rgb)
{
	PD_VERT v[4];
	int i;

	for (i = 0; i < 4; i++)
	{
		v[i].x = (short)(x + ((i & 1) ? w : 0));
		v[i].y = (short)(y + ((i & 2) ? h : 0));
		v[i].u = 0;
		v[i].v = 0;
		v[i].r = (unsigned char)rgb;
		v[i].g = (unsigned char)(rgb >> 8);
		v[i].b = (unsigned char)(rgb >> 16);
		v[i].pad = 0;
	}

	PD_AddPoly(ot, 4, flags & ~(PD_TEXTURED | PD_GOURAUD | PD_SHADETEX), 0, 0, v);
}

// [A]
// SPRT / SPRT_8 / SPRT_16: a textured rectangle of the current texture page (the last draw mode
// or textured polygon before it in drawing order), u v its top left texel.
void PD_AddSprite(int ot, int flags, int x, int y, int w, int h, int u, int v, unsigned short clut, unsigned int rgb)
{
	static const int quad[6] = { 0, 1, 2, 1, 2, 3 };
	PD_CMD *cmd;
	PSXGLVERTEX *dv;
	PD_VERT colour;
	int vflags;
	int i;
	int k;

	cmd = AddCommand(ot, CMD_SPRITE, flags | PD_TEXTURED, 0, 6);

	if (cmd == NULL)
		return;

	colour.r = (unsigned char)rgb;
	colour.g = (unsigned char)(rgb >> 8);
	colour.b = (unsigned char)(rgb >> 16);

	vflags = 0;

	if (flags & PD_SHADETEX)
		vflags |= PSXGL_SHADETEX;

	if (flags & PD_SEMITRANS)
		vflags |= PSXGL_SEMITRANS;

	dv = &pd_vertices[cmd->first];

	for (i = 0; i < 6; i++)
	{
		PD_VERT corner;

		k = quad[i];
		corner.x = (short)(x + ((k & 1) ? w : 0));
		corner.y = (short)(y + ((k & 2) ? h : 0));
		corner.u = 0;
		corner.v = 0;

		MakeVertex(&dv[i], &corner, &colour, PSXGL_LAYER_NONE, clut, vflags);

		// the texels run on past the byte of a vertex: u + w may be 256
		dv[i].u = (float)(u + ((k & 1) ? w : 0));
		dv[i].v = (float)(v + ((k & 2) ? h : 0));
	}
}

// [A]
// DR_TPAGE / DR_MODE (setDrawTPage, SetDrawMode): the texture page and semi-transparency mode of
// the primitives drawn after it. Also the PSX trick of an off-screen POLY_FT3 that only sets
// its tpage.
void PD_AddDrawMode(int ot, unsigned short tpage)
{
	AddCommand(ot, CMD_DRAWMODE, 0, tpage, 0);
}

// [A]
// A function called when the drawing reaches this place of the order, with the PSX drawing's GL
// state put back: for a drawer of its own (the 3D path, rule 5) that must sit between the
// primitives of the OT.
void PD_AddCallback(int ot, void (*func)(void *data), void *data)
{
	PD_CMD *cmd;

	cmd = AddCommand(ot, CMD_CALLBACK, 0, 0, 0);

	if (cmd == NULL)
		return;

	cmd->func = func;
	cmd->data = data;
}

//------------------------------------------------------------------------------------------
// Projection

// [A]
// The rotation of the drawing (the PSX SetRotMatrix / gte_SetRotMatrix of a drawing function),
// as floats: 4096 is 1.0.
void PD_SetRotMatrix(const IMATRIX *m)
{
	int i;
	int j;

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			pd_rot[i][j] = (float)m->m[i][j] / 4096.0f;
}

// [A]
// The translation (gte_ldtr / SetTransMatrix).
void PD_SetTransVector(int x, int y, int z)
{
	pd_trans[0] = (float)x;
	pd_trans[1] = (float)y;
	pd_trans[2] = (float)z;
}

// [A]
void PD_SetTransMatrix(const IMATRIX *m)
{
	PD_SetTransVector(m->t[0], m->t[1], m->t[2]);
}

// [A]
// SetGeomOffset; the projection distance is scr_z (SetGeomScreen).
void PD_SetGeomOffset(int ofx, int ofy)
{
	pd_ofx = (float)ofx;
	pd_ofy = (float)ofy;
}

// [A]
// gte_rtps: v rotated, translated and projected. sz is the screen z (0..65535), the result its
// quarter (as RotTransPers). As the GTE: near or behind the eye (sz < scr_z / 2) the division
// gives at most 2 (the GTE's 0x1FFFF), and the screen xy stay in -1024..1023, so the PSX tests of
// the results (the sign bit of y, x < 512, ...) work the same.
// NOTE: float, not the GTE's fixed point: a result may differ from the PSX by one pixel.
int PD_RotTransPers(const SVECTOR *v, DVECTOR *sxy, int *sz)
{
	return PD_RotTransPersV(v, sxy, sz, NULL);
}

// [A]
// v by the current transform, in view space.
void PD_TransformV(const SVECTOR *v, PD_VIEW *view)
{
	view->x = pd_rot[0][0] * v->vx + pd_rot[0][1] * v->vy + pd_rot[0][2] * v->vz + pd_trans[0];
	view->y = pd_rot[1][0] * v->vx + pd_rot[1][1] * v->vy + pd_rot[1][2] * v->vz + pd_trans[1];
	view->z = pd_rot[2][0] * v->vx + pd_rot[2][1] * v->vy + pd_rot[2][2] * v->vz + pd_trans[2];
}

// [A]
// PD_RotTransPers, and the vertex in view space for the 3D path (view may be NULL).
int PD_RotTransPersV(const SVECTOR *v, DVECTOR *sxy, int *sz, PD_VIEW *view)
{
	PD_VIEW p;
	float x;
	float y;
	float z;
	float q;
	float h;
	float sx;
	float sy;

	PD_TransformV(v, &p);

	if (view)
		*view = p;

	x = p.x;
	y = p.y;
	z = p.z;

	if (z < 0.0f)
		z = 0.0f;
	else if (z > 65535.0f)
		z = 65535.0f;

	h = (float)scr_z;

	if (z * 2.0f > h)
		q = h / z;
	else
		q = 131071.0f / 65536.0f;

	if (q > 131071.0f / 65536.0f)
		q = 131071.0f / 65536.0f;

	sx = pd_ofx + x * q;
	sy = pd_ofy + y * q;

	if (sx < -1024.0f)
		sx = -1024.0f;
	else if (sx > 1023.0f)
		sx = 1023.0f;

	if (sy < -1024.0f)
		sy = -1024.0f;
	else if (sy > 1023.0f)
		sy = 1023.0f;

	sxy->vx = (short)floorf(sx);
	sxy->vy = (short)floorf(sy);

	if (sz)
		*sz = (int)z;

	return (int)z >> 2;
}

// [A]
// gte_rtpt (RotTransPers3): three vertices; the result is the quarter of the third screen z.
int PD_RotTransPers3(const SVECTOR *v0, const SVECTOR *v1, const SVECTOR *v2,
	DVECTOR *sxy0, DVECTOR *sxy1, DVECTOR *sxy2, int *sz0, int *sz1, int *sz2)
{
	PD_RotTransPers(v0, sxy0, sz0);
	PD_RotTransPers(v1, sxy1, sz1);

	return PD_RotTransPers(v2, sxy2, sz2);
}

//------------------------------------------------------------------------------------------
// Helpers for the PSX drawing code that keeps its primitives as packed words (psx-pc stage 4)

// [A]
// gte_rtps + gte_stsxy: v projected, the screen xy packed as the GTE SXY register (x in the low
// halfword, y in the high one); sz (may be NULL) the screen z.
unsigned int PD_RotTransPersXY(const SVECTOR *v, int *sz)
{
	return PD_RotTransPersXYV(v, sz, NULL);
}

// [A]
// PD_RotTransPersXY, and the vertex in view space (view may be NULL).
unsigned int PD_RotTransPersXYV(const SVECTOR *v, int *sz, PD_VIEW *view)
{
	DVECTOR s;

	PD_RotTransPersV(v, &s, sz, view);

	return (unsigned short)s.vx | ((unsigned int)(unsigned short)s.vy << 16);
}

// [A]
// A PD_VERT from the packed words of a primitive: xy (x low), uv (u low byte, v the next) and
// rgb (0x00BBGGRR; the code byte above it is ignored).
void PD_SetVert(PD_VERT *p, unsigned int xy, unsigned int uv, unsigned int rgb)
{
	p->x = (short)xy;
	p->y = (short)(xy >> 16);
	p->u = (unsigned char)uv;
	p->v = (unsigned char)(uv >> 8);
	p->r = (unsigned char)rgb;
	p->g = (unsigned char)(rgb >> 8);
	p->b = (unsigned char)(rgb >> 16);
	p->pad = 0;
}

// [A]
// The PD flags of a GPU command word (the code in bits 24-31, as the PSX colour word rgb0 | code
// << 24): 0x04 textured, 0x10 gouraud, 0x02 semi-transparent, 0x01 raw texture (setShadeTex).
int PD_CodeFlags(unsigned int word)
{
	unsigned int code = word >> 24;
	int flags = 0;

	if (code & 0x04)
		flags |= PD_TEXTURED;

	if (code & 0x10)
		flags |= PD_GOURAUD;

	if (code & 0x02)
		flags |= PD_SEMITRANS;

	if (code & 0x01)
		flags |= PD_SHADETEX;

	return flags;
}

// [A]
// PsyQ NormalClip / gte_nclip: the doubled signed area of the screen triangle (packed xy words);
// > 0 for the PSX front face.
int PD_NormalClip(unsigned int xy0, unsigned int xy1, unsigned int xy2)
{
	int x0 = (short)xy0;
	int y0 = (short)(xy0 >> 16);
	int x1 = (short)xy1;
	int y1 = (short)(xy1 >> 16);
	int x2 = (short)xy2;
	int y2 = (short)(xy2 >> 16);

	return x0 * y1 + x1 * y2 + x2 * y0 - x0 * y2 - x1 * y0 - x2 * y1;
}

// [A]
// The pixels of a rect of the draw area as PSX 15-bit colours, w * h shorts, rows first: what the
// frame holds when the drawing reaches the PD_AddCallback this is called from (psx_gl.c). Without
// a display out is left as it is.
void PD_ReadPixels(int x, int y, int w, int h, unsigned short *out)
{
	if (!PD_IsActive())
		return;

	psxgl_ReadPixels(x, y, w, h, out);
}

//------------------------------------------------------------------------------------------
// [A] psx-pc HUD: draw areas and DrawPrim

// [A]
// DR_AREA (SetDrawArea): the primitives drawn after it in the order are clipped to the rectangle
// x, y, w, h of the PSX screen (the buffer offset of the VRAM rect dropped). Each flush (and each
// callback) starts with the whole screen, as PutDrawEnv of SwapDrawBuffers does on the PSX.
void PD_AddDrawArea(int ot, int x, int y, int w, int h)
{
	PD_CMD *cmd;

	cmd = AddCommand(ot, CMD_DRAWAREA, 0, 0, 0);

	if (cmd == NULL)
		return;

	cmd->area[0] = (short)x;
	cmd->area[1] = (short)y;
	cmd->area[2] = (short)w;
	cmd->area[3] = (short)h;
}

// [A]
// The PSX DrawPrim: the primitive is drawn at once into the frame being shown, over what the
// ordering table drew there. Call right after the PD_Add* (or PD_AddCallback) of the primitive at
// OT index 0: the command moves from the head of the list of index 0 to its end, so it is drawn
// after everything of the frame, in the order of the DrawPrim calls.
// NOTE: the PSX draws it over the previous frame's OT picture (one frame of delay); here it is
// over the picture of the same frame.
void PD_MakeImmediate(void)
{
	int c;
	int last;

	c = pd_ot[0];

	// the command just added is the head of index 0, else it was not added (overflow)
	if (c == -1 || c != pd_num_commands - 1)
		return;

	if (pd_commands[c].next == -1)
		return;

	pd_ot[0] = pd_commands[c].next;

	for (last = pd_ot[0]; pd_commands[last].next != -1; last = pd_commands[last].next)
		;

	pd_commands[last].next = c;
	pd_commands[c].next = -1;
}

// [A]
// For a PD_AddCallback that loads a texture page (LoadTPageImage): the layer of tpage is made
// again from the store before the primitives after the callback are drawn.
void PD_UseTPage(unsigned short tpage)
{
	psxgl_UseLayer(TPageLayer(tpage));
}

//------------------------------------------------------------------------------------------
// [A] The 3D path (psxdraw.h): the float camera and transforms, view space primitives

#define PD_ANGLE_TO_RAD		(3.14159265358979323846 / 2048.0)

// [A]
// The float camera rotation as IBuildWorldMatrix makes inv_camera_matrix: the identity turned
// about y, z and x (IRotMatrixY / Z / X), then the aspect matrix (x * 6553 / 4096); the cheats flip
// rows 1 (Australia) and 0. Kept with the integer matrix it stands for.
void PD_SetCameraAngles(int ax, int ay, int az, int flip_y, int flip_x)
{
	double m[3][3];
	double s;
	double c;
	double t1;
	double t2;
	int i;
	int j;

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			m[i][j] = i == j ? 1.0 : 0.0;

	// IRotMatrixY
	s = sin(ay * PD_ANGLE_TO_RAD);
	c = cos(ay * PD_ANGLE_TO_RAD);
	for (i = 0; i < 3; i++)
	{
		t1 = m[0][i];
		t2 = m[2][i];
		m[0][i] = t1 * c + t2 * s;
		m[2][i] = -t1 * s + t2 * c;
	}

	// IRotMatrixZ
	s = sin(az * PD_ANGLE_TO_RAD);
	c = cos(az * PD_ANGLE_TO_RAD);
	for (i = 0; i < 3; i++)
	{
		t1 = m[0][i];
		t2 = m[1][i];
		m[0][i] = t1 * c - t2 * s;
		m[1][i] = t1 * s + t2 * c;
	}

	// IRotMatrixX
	s = sin(ax * PD_ANGLE_TO_RAD);
	c = cos(ax * PD_ANGLE_TO_RAD);
	for (i = 0; i < 3; i++)
	{
		t1 = m[1][i];
		t2 = m[2][i];
		m[1][i] = t1 * c - t2 * s;
		m[2][i] = t1 * s + t2 * c;
	}

	// the aspect matrix: the PSX screen is 512 pixels wide for 320 of a 4:3 picture
	for (i = 0; i < 3; i++)
		m[0][i] *= 6553.0 / 4096.0;

	if (flip_y)
	{
		for (i = 0; i < 3; i++)
			m[1][i] = -m[1][i];
	}

	if (flip_x)
	{
		for (i = 0; i < 3; i++)
			m[0][i] = -m[0][i];
	}

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			pd_cam[i][j] = (float)m[i][j];

	pd_cam_int = inv_camera_matrix;
	pd_cam_made = 1;
}

// [A]
// The float camera; made from inv_camera_matrix when that is not the one PD_SetCameraAngles saw
// (the motel and the look-at cameras set it themselves).
static void CameraRotation(void)
{
	int i;
	int j;

	if (pd_cam_made && memcmp(pd_cam_int.m, inv_camera_matrix.m, sizeof(pd_cam_int.m)) == 0)
		return;

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			pd_cam[i][j] = (float)inv_camera_matrix.m[i][j] / 4096.0f;

	pd_cam_int = inv_camera_matrix;
	pd_cam_made = 1;
}

// [A]
// rotation = camera * obj (obj NULL: the camera alone).
void PD_SetObjectRot(const IMATRIX *obj)
{
	float o[3][3];
	int i;
	int j;

	CameraRotation();

	if (obj == NULL)
	{
		memcpy(pd_rot, pd_cam, sizeof(pd_rot));
		return;
	}

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			o[i][j] = (float)obj->m[i][j] / 4096.0f;

	for (i = 0; i < 3; i++)
	{
		for (j = 0; j < 3; j++)
			pd_rot[i][j] = pd_cam[i][0] * o[0][j] + pd_cam[i][1] * o[1][j] + pd_cam[i][2] * o[2][j];
	}
}

// [A]
// translation = camera * (world - camera_position).
void PD_SetObjectPos(int wx, int wy, int wz)
{
	float dx;
	float dy;
	float dz;
	int i;

	CameraRotation();

	dx = (float)(wx - camera_position.vx);
	dy = (float)(wy - camera_position.vy);
	dz = (float)(wz - camera_position.vz);

	for (i = 0; i < 3; i++)
		pd_trans[i] = pd_cam[i][0] * dx + pd_cam[i][1] * dy + pd_cam[i][2] * dz;
}

// [A]
static void MakeVertex3(PSXGLVERTEX *dv, const PD_VIEW *p, const PD_VERT *sv, const PD_VERT *colour, int layer, unsigned short clut, int flags)
{
	MakeVertex(dv, sv, colour, layer, clut, flags);

	dv->x = p->x;
	dv->y = p->y;
	dv->z = p->z;
}

// [A]
// The vertex flags of a 3D primitive.
static int VertexFlags3(int flags, unsigned short tpage)
{
	int vflags;

	vflags = VertexFlags(flags, tpage) | PSXGL_3D;

	if ((flags & (PD_NODEPTHWRITE | PD_SEMITRANS)) || (flags & PD_DECAL))
		vflags |= PSXGL_NODEPTHWRITE;

	if (flags & PD_DECAL)
		vflags |= PSXGL_DECAL;

	if (flags & PD_NODEPTHTEST)
		vflags |= PSXGL_NODEPTHTEST;

	return vflags;
}

// [A]
// PD_AddPoly with view space vertices (psxdraw.h).
void PD_AddPoly3(int ot, int nverts, int flags, unsigned short tpage, unsigned short clut, const PD_VERT *v, const PD_VIEW *p)
{
	static const int quad[6] = { 0, 1, 2, 1, 2, 3 };
	int umin, umax, vmin, vmax;
	PD_CMD *cmd;
	PSXGLVERTEX *dv;
	int count;
	int layer;
	int vflags;
	int i;
	int k;

	// all behind the near plane: nothing to draw
	for (i = 0; i < nverts; i++)
	{
		if (p[i].z > PSXGL_NEAR)
			break;
	}

	if (i == nverts)
		return;

	count = nverts == 4 ? 6 : 3;

	cmd = AddCommand(ot, (flags & PD_TEXTURED) ? CMD_POLY_TEX : CMD_POLY, flags, tpage, count);

	if (cmd == NULL)
		return;

	pd_proj_h = (float)scr_z;

	layer = (flags & PD_TEXTURED) ? TPageLayer(tpage) : PSXGL_LAYER_NONE;
	vflags = VertexFlags3(flags, tpage);
	dv = &pd_vertices[cmd->first];

	for (i = 0; i < count; i++)
	{
		k = quad[i];
		MakeVertex3(&dv[i], &p[k], &v[k], (flags & PD_GOURAUD) ? &v[k] : &v[0], layer, clut, vflags);
	}

	// the texels of the primitive, for the bilinear filter
	umin = umax = v[0].u;
	vmin = vmax = v[0].v;

	for (i = 1; i < nverts; i++)
	{
		if (v[i].u < umin) umin = v[i].u;
		if (v[i].u > umax) umax = v[i].u;
		if (v[i].v < vmin) vmin = v[i].v;
		if (v[i].v > vmax) vmax = v[i].v;
	}

	for (i = 0; i < count; i++)
	{
		dv[i].umin = (unsigned char)umin;
		dv[i].vmin = (unsigned char)vmin;
		dv[i].umax = (unsigned char)umax;
		dv[i].vmax = (unsigned char)vmax;
	}
}

// [A]
// PD_AddLine with view space vertices.
void PD_AddLine3(int ot, int flags, const PD_VERT *v0, const PD_VERT *v1, const PD_VIEW *p0, const PD_VIEW *p1)
{
	PD_CMD *cmd;
	PSXGLVERTEX *dv;
	int vflags;

	if (p0->z <= PSXGL_NEAR && p1->z <= PSXGL_NEAR)
		return;

	flags &= ~(PD_TEXTURED | PD_SHADETEX);

	cmd = AddCommand(ot, CMD_LINE, flags, 0, 2);

	if (cmd == NULL)
		return;

	pd_proj_h = (float)scr_z;

	vflags = VertexFlags3(flags, 0);
	dv = &pd_vertices[cmd->first];

	MakeVertex3(&dv[0], p0, v0, v0, PSXGL_LAYER_NONE, 0, vflags);
	MakeVertex3(&dv[1], p1, v1, (flags & PD_GOURAUD) ? v1 : v0, PSXGL_LAYER_NONE, 0, vflags);
}
