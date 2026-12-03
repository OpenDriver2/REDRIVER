// [A]
/*
 * D3DGlide/psx_gl.c - [A] psx-pc: the PSX drawing on the OpenGL device of glide_gl.c
 *
 * Not an original file. Draws the screen-space primitives of Engine/psxdraw.c into the frame
 * buffers of glide_gl.c, on its context, with a program of its own:
 * - the textures come from the PSX texture pages and CLUTs as tset.c keeps them: each page area
 *   becomes a layer of indices (4 bit, 8 bit) or of colours (15 bit), made again when a load
 *   changed it; the CLUTs are one texture, a row of 64 CLUTs of 16 colours per CLUT row. The
 *   fragment looks up the CLUT, so a (tpage, clut) pair needs no texture of its own;
 * - the colour of a texel: 0x0000 is not drawn; the rest is modulated by the vertex colour, 128
 *   being 1.0 (shade texture: as it is). A semi-transparent primitive blends only the texels
 *   with the STP bit (untextured: all), by the PSX modes: 0 B/2 + F/2, 1 B + F, 2 B - F, 3 B + F/4.
 *   All but mode 2 go through one blend function: the fragment gives F * its factor and, in the
 *   alpha, the factor of B (0 for what is not blended);
 * - the order is the one psxdraw.c gives (the OT). The 3D primitives (PSXGL_3D) are projected
 *   here from view space, clipped by the near / far planes and depth tested: the depth is the
 *   view z (a w-buffer, as the PC Glide device), written unless PSXGL_NODEPTHWRITE.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <glad/glad.h>

#include "sdk_types.h"
#include "debuglog.h"
#include "Engine/3dfx/tset.h"
#include "D3DGlide/glide_gl.h"
#include "D3DGlide/psx_gl.h"

// not in the glad we have (as glide_gl.c)
#ifndef GL_DEPTH_CLAMP
#define GL_DEPTH_CLAMP		0x864F
#endif

#define ATTRIB_POSITION		0
#define ATTRIB_COLOUR		1
#define ATTRIB_TEXCOORD		2
#define ATTRIB_INFO			3
#define ATTRIB_LIMITS		4

#define PAGE_SIZE			256		// texels of a texture page, both ways
#define CLUT_TEXTURE_W		1024	// 64 CLUTs of 16 colours
#define CLUT_TEXTURE_H		PSX_CLUT_ROWS

static const char *psx_vertex_shader =
	"#version 140\n"
	"in vec3 a_position;\n"
	"in vec4 a_colour;\n"
	"in vec2 a_texcoord;\n"
	"in ivec4 a_info;\n"
	"in ivec4 a_limits;\n"
	"out vec4 v_colour;\n"
	"out vec2 v_texcoord;\n"
	"out float v_viewz;\n"
	"flat out ivec4 v_info;\n"
	"flat out ivec4 v_limits;\n"
	"uniform vec2 u_scale;\n"
	"uniform vec3 u_proj;\n"
	"uniform vec2 u_depth;\n"
	"void main()\n"
	"{\n"
	"	if ((a_info.w & 16) != 0)\n"
	"	{\n"
	"		float z = a_position.z;\n"
	"		vec2 s = u_proj.xy * z + a_position.xy * u_proj.z;\n"
	"		gl_Position = vec4(s * u_scale - z, u_depth.x * z + u_depth.y, z);\n"
	"		v_viewz = z;\n"
	"	}\n"
	"	else\n"
	"	{\n"
	"		gl_Position = vec4(a_position.xy * u_scale - 1.0, 0.0, 1.0);\n"
	"		v_viewz = 0.0;\n"
	"	}\n"
	"	v_colour = a_colour;\n"
	"	v_texcoord = a_texcoord;\n"
	"	v_info = a_info;\n"
	"	v_limits = a_limits;\n"
	"}\n";

// v_info: clut x, clut y, layer, flags (1 shade texture, 2 semi-transparent, 4-12 the mode)
static const char *psx_fragment_shader =
	"#version 140\n"
	"in vec4 v_colour;\n"
	"in vec2 v_texcoord;\n"
	"in float v_viewz;\n"
	"flat in ivec4 v_info;\n"
	"flat in ivec4 v_limits;\n"
	"out vec4 o_colour;\n"
	"uniform sampler2DArray u_index;\n"
	"uniform sampler2DArray u_direct;\n"
	"uniform sampler2D u_clut;\n"
	"uniform int u_subtract;\n"
	"uniform float u_far;\n"
	"uniform int u_filter;\n"
	"vec4 Texel(ivec2 t, int layer)\n"
	"{\n"
	"	t &= 255;\n"
	"	if (layer >= 64)\n"
	"		return texelFetch(u_direct, ivec3(t, layer - 64), 0);\n"
	"	int index = int(texelFetch(u_index, ivec3(t, layer), 0).r * 255.0 + 0.5);\n"
	"	return texelFetch(u_clut, ivec2(v_info.x + index, v_info.y), 0);\n"
	"}\n"
	"void main()\n"
	"{\n"
	"	vec3 colour = v_colour.rgb;\n"
	"	bool stp = true;\n"
	"	int layer = v_info.z;\n"
	"	int flags = v_info.w;\n"
	"	float z = v_viewz;\n"
	"	if ((flags & 64) != 0)\n"
	"		z -= 4.0 + z * (1.0 / 256.0);\n"
	"	gl_FragDepth = clamp(z / u_far, 0.0, 1.0);\n"
	"	if (layer >= 0)\n"
	"	{\n"
	"		vec4 texel;\n"
	"		if (u_filter != 0 && (flags & 16) != 0)\n"
	"		{\n"
	"			vec2 tc = v_texcoord - 0.5;\n"
	"			ivec2 t0 = ivec2(floor(tc));\n"
	"			vec2 f = tc - vec2(t0);\n"
	"			ivec2 lo = v_limits.xy;\n"
	"			ivec2 hi = v_limits.zw;\n"
	"			vec4 a = Texel(clamp(t0, lo, hi), layer);\n"
	"			vec4 b = Texel(clamp(t0 + ivec2(1, 0), lo, hi), layer);\n"
	"			vec4 c = Texel(clamp(t0 + ivec2(0, 1), lo, hi), layer);\n"
	"			vec4 d = Texel(clamp(t0 + ivec2(1, 1), lo, hi), layer);\n"
	"			vec4 w = vec4((1.0 - f.x) * (1.0 - f.y), f.x * (1.0 - f.y), (1.0 - f.x) * f.y, f.x * f.y);\n"
	"			vec4 o = vec4(step(0.25, a.a), step(0.25, b.a), step(0.25, c.a), step(0.25, d.a)) * w;\n"
	"			float sum = o.x + o.y + o.z + o.w;\n"
	"			if (sum < 0.5)\n"
	"				discard;\n"
	"			texel.rgb = (a.rgb * o.x + b.rgb * o.y + c.rgb * o.z + d.rgb * o.w) / sum;\n"
	"			texel.a = Texel(clamp(ivec2(floor(v_texcoord)), lo, hi), layer).a;\n"
	"			if (texel.a < 0.25)\n"
	"				texel.a = 0.5;\n"
	"		}\n"
	"		else\n"
	"			texel = Texel(ivec2(floor(v_texcoord)), layer);\n"
	"		if (texel.a < 0.25)\n"
	"			discard;\n"
	"		stp = texel.a > 0.75;\n"
	"		if ((flags & 1) != 0)\n"
	"			colour = texel.rgb;\n"
	"		else\n"
	"			colour = min(texel.rgb * v_colour.rgb * (255.0 / 128.0), 1.0);\n"
	"	}\n"
	"	if ((flags & 2) != 0 && stp)\n"
	"	{\n"
	"		int abr = (flags >> 2) & 3;\n"
	"		if (abr == 0)\n"
	"			o_colour = vec4(colour * 0.5, 0.5);\n"
	"		else if (abr == 3)\n"
	"			o_colour = vec4(colour * 0.25, 1.0);\n"
	"		else\n"
	"			o_colour = vec4(colour, 1.0);\n"
	"	}\n"
	"	else\n"
	"	{\n"
	"		if (u_subtract != 0)\n"
	"			discard;\n"
	"		o_colour = vec4(colour, 0.0);\n"
	"	}\n"
	"}\n";

typedef struct LAYER
{
	unsigned int built[4];		// the versions of the page areas it was made from
	int made;
	int used;					// wanted in this frame
} LAYER;

static int psxgl_active;
static GLuint psxgl_program;
static GLuint psxgl_vertex_array;
static GLuint psxgl_vertex_buffer;
static GLuint psxgl_index_texture;		// 64 layers of R8: 4 bit pages, then 8 bit pages
static GLuint psxgl_direct_texture;		// 32 layers of RGBA8: 15 bit pages
static GLuint psxgl_clut_texture;		// RGBA8
static GLint psxgl_uniform_subtract;
static GLint psxgl_uniform_proj;
static GLint psxgl_uniform_filter;
static int psxgl_filter;		// [A] psxgl_SetFilter
static int psxgl_subtract;
static int psxgl_depth;

static LAYER psxgl_layers[96];

static unsigned char psxgl_index_pixels[PAGE_SIZE * PAGE_SIZE];
static unsigned int psxgl_rgba_pixels[CLUT_TEXTURE_W > PAGE_SIZE * PAGE_SIZE ? CLUT_TEXTURE_W : PAGE_SIZE * PAGE_SIZE];

// [A]
// A PSX colour as RGBA: 0x0000 alpha 0 (not drawn), the STP bit alpha 255, else alpha 128.
static unsigned int PsxColourToRGBA(unsigned short c)
{
	unsigned int r;
	unsigned int g;
	unsigned int b;
	unsigned int a;

	if (c == 0)
		return 0;

	r = c & 31;
	g = (c >> 5) & 31;
	b = (c >> 10) & 31;
	a = (c & 0x8000) ? 255 : 128;

	r = (r << 3) | (r >> 2);
	g = (g << 3) | (g >> 2);
	b = (b << 3) | (b >> 2);

	return r | (g << 8) | (b << 16) | (a << 24);
}

// [A]
static GLuint CompilePsxShader(GLenum type, const char *source)
{
	GLuint shader;
	GLint status;
	char log[1024];

	shader = glCreateShader(type);

	glShaderSource(shader, 1, &source, NULL);
	glCompileShader(shader);
	glGetShaderiv(shader, GL_COMPILE_STATUS, &status);

	if (!status)
	{
		glGetShaderInfoLog(shader, sizeof(log), NULL, log);
		DebugLogPrintf("psx_gl: shader: %s\n", log);
	}

	return shader;
}

// [A]
int psxgl_Init(void)
{
	GLuint vs;
	GLuint fs;
	GLint status;
	char log[1024];
	int width;
	int height;

	psxgl_active = 0;

	if (!gl_IsActive())
		return 0;

	vs = CompilePsxShader(GL_VERTEX_SHADER, psx_vertex_shader);
	fs = CompilePsxShader(GL_FRAGMENT_SHADER, psx_fragment_shader);

	psxgl_program = glCreateProgram();

	glAttachShader(psxgl_program, vs);
	glAttachShader(psxgl_program, fs);

	glBindAttribLocation(psxgl_program, ATTRIB_POSITION, "a_position");
	glBindAttribLocation(psxgl_program, ATTRIB_COLOUR, "a_colour");
	glBindAttribLocation(psxgl_program, ATTRIB_TEXCOORD, "a_texcoord");
	glBindAttribLocation(psxgl_program, ATTRIB_INFO, "a_info");
	glBindAttribLocation(psxgl_program, ATTRIB_LIMITS, "a_limits");

	glLinkProgram(psxgl_program);

	glDeleteShader(vs);
	glDeleteShader(fs);

	glGetProgramiv(psxgl_program, GL_LINK_STATUS, &status);

	if (!status)
	{
		glGetProgramInfoLog(psxgl_program, sizeof(log), NULL, log);
		DebugLogPrintf("psx_gl: program: %s\n", log);
		gl_EndExternalDraw();
		return 0;
	}

	glUseProgram(psxgl_program);
	glUniform2f(glGetUniformLocation(psxgl_program, "u_scale"), 2.0f / 512.0f, 2.0f / 240.0f);
	glUniform1i(glGetUniformLocation(psxgl_program, "u_index"), 1);
	glUniform1i(glGetUniformLocation(psxgl_program, "u_direct"), 2);
	glUniform1i(glGetUniformLocation(psxgl_program, "u_clut"), 3);
	psxgl_uniform_subtract = glGetUniformLocation(psxgl_program, "u_subtract");
	glUniform1i(psxgl_uniform_subtract, 0);
	psxgl_subtract = 0;
	psxgl_uniform_proj = glGetUniformLocation(psxgl_program, "u_proj");
	psxgl_uniform_filter = glGetUniformLocation(psxgl_program, "u_filter");
	glUniform1i(psxgl_uniform_filter, psxgl_filter);
	glUniform3f(psxgl_uniform_proj, 256.0f, 120.0f, 256.0f);
	// clip z of the 3D primitives: the near and far planes clip (the depth is gl_FragDepth)
	glUniform2f(glGetUniformLocation(psxgl_program, "u_depth"), (PSXGL_FAR + PSXGL_NEAR) / (PSXGL_FAR - PSXGL_NEAR),
		-2.0f * PSXGL_FAR * PSXGL_NEAR / (PSXGL_FAR - PSXGL_NEAR));
	glUniform1f(glGetUniformLocation(psxgl_program, "u_far"), PSXGL_FAR);

	glGenVertexArrays(1, &psxgl_vertex_array);
	glGenBuffers(1, &psxgl_vertex_buffer);

	glBindVertexArray(psxgl_vertex_array);
	glBindBuffer(GL_ARRAY_BUFFER, psxgl_vertex_buffer);

	glEnableVertexAttribArray(ATTRIB_POSITION);
	glEnableVertexAttribArray(ATTRIB_COLOUR);
	glEnableVertexAttribArray(ATTRIB_TEXCOORD);
	glEnableVertexAttribArray(ATTRIB_INFO);
	glEnableVertexAttribArray(ATTRIB_LIMITS);

	glVertexAttribPointer(ATTRIB_POSITION, 3, GL_FLOAT, GL_FALSE, sizeof(PSXGLVERTEX), (void *)offsetof(PSXGLVERTEX, x));
	glVertexAttribPointer(ATTRIB_COLOUR, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(PSXGLVERTEX), (void *)offsetof(PSXGLVERTEX, r));
	glVertexAttribPointer(ATTRIB_TEXCOORD, 2, GL_FLOAT, GL_FALSE, sizeof(PSXGLVERTEX), (void *)offsetof(PSXGLVERTEX, u));
	glVertexAttribIPointer(ATTRIB_INFO, 4, GL_SHORT, sizeof(PSXGLVERTEX), (void *)offsetof(PSXGLVERTEX, clutx));
	glVertexAttribIPointer(ATTRIB_LIMITS, 4, GL_UNSIGNED_BYTE, sizeof(PSXGLVERTEX), (void *)offsetof(PSXGLVERTEX, umin));

	glActiveTexture(GL_TEXTURE1);
	glGenTextures(1, &psxgl_index_texture);
	glBindTexture(GL_TEXTURE_2D_ARRAY, psxgl_index_texture);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);
	glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_R8, PAGE_SIZE, PAGE_SIZE, 64, 0, GL_RED, GL_UNSIGNED_BYTE, NULL);

	glActiveTexture(GL_TEXTURE2);
	glGenTextures(1, &psxgl_direct_texture);
	glBindTexture(GL_TEXTURE_2D_ARRAY, psxgl_direct_texture);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);
	glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, PAGE_SIZE, PAGE_SIZE, 32, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

	glActiveTexture(GL_TEXTURE3);
	glGenTextures(1, &psxgl_clut_texture);
	glBindTexture(GL_TEXTURE_2D, psxgl_clut_texture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 0);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, CLUT_TEXTURE_W, CLUT_TEXTURE_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

	memset(psxgl_layers, 0, sizeof(psxgl_layers));
	memset(clut_row_dirty, 1, sizeof(clut_row_dirty));
	clut_dirty = 1;

	gl_GetBufferSize(&width, &height);
	DebugLogPrintf("psx_gl: the PSX drawing at %d x %d\n", width, height);

	gl_EndExternalDraw();

	psxgl_active = 1;

	return 1;
}

// [A]
void psxgl_Shutdown(void)
{
	if (!psxgl_active)
		return;

	psxgl_active = 0;

	if (!gl_IsActive())
		return;

	glDeleteTextures(1, &psxgl_index_texture);
	glDeleteTextures(1, &psxgl_direct_texture);
	glDeleteTextures(1, &psxgl_clut_texture);
	glDeleteBuffers(1, &psxgl_vertex_buffer);
	glDeleteVertexArrays(1, &psxgl_vertex_array);
	glDeleteProgram(psxgl_program);
}

// [A]
int psxgl_Active(void)
{
	return psxgl_active && gl_IsActive();
}

// [A]
// A layer a primitive of this frame draws with; it is made before the drawing.
void psxgl_UseLayer(int layer)
{
	if (layer >= 0 && layer < 96)
		psxgl_layers[layer].used = 1;
}

// [A]
// The page areas a layer is made of: 1 (4 bit), 2 (8 bit) or 4 (15 bit), along the row of pages.
static int LayerPages(int layer, int *pages)
{
	int page;
	int count;
	int i;

	page = layer & 31;
	count = layer >= PSXGL_LAYER_15BIT ? 4 : (layer >= PSXGL_LAYER_8BIT ? 2 : 1);

	for (i = 0; i < count; i++)
		pages[i] = (page & 16) | ((page + i) & 15);

	return count;
}

// [A]
static void MakeLayer(int layer)
{
	int pages[4];
	unsigned short *area[4];
	int count;
	int x;
	int y;
	unsigned short h;

	count = LayerPages(layer, pages);

	for (x = 0; x < count; x++)
		area[x] = GetTPageArea(pages[x]);

	if (layer < PSXGL_LAYER_8BIT)
	{
		for (y = 0; y < PAGE_SIZE; y++)
		{
			for (x = 0; x < PAGE_SIZE; x++)
			{
				h = area[0][y * PSX_TPAGE_WIDTH + (x >> 2)];
				psxgl_index_pixels[y * PAGE_SIZE + x] = (h >> ((x & 3) * 4)) & 15;
			}
		}
	}
	else if (layer < PSXGL_LAYER_15BIT)
	{
		for (y = 0; y < PAGE_SIZE; y++)
		{
			for (x = 0; x < PAGE_SIZE; x++)
			{
				h = area[x >> 7][y * PSX_TPAGE_WIDTH + ((x >> 1) & 63)];
				psxgl_index_pixels[y * PAGE_SIZE + x] = (h >> ((x & 1) * 8)) & 255;
			}
		}
	}
	else
	{
		for (y = 0; y < PAGE_SIZE; y++)
		{
			for (x = 0; x < PAGE_SIZE; x++)
			{
				h = area[x >> 6][y * PSX_TPAGE_WIDTH + (x & 63)];
				psxgl_rgba_pixels[y * PAGE_SIZE + x] = PsxColourToRGBA(h);
			}
		}
	}

	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

	if (layer < PSXGL_LAYER_15BIT)
	{
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D_ARRAY, psxgl_index_texture);
		glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, PAGE_SIZE, PAGE_SIZE, 1, GL_RED, GL_UNSIGNED_BYTE, psxgl_index_pixels);
	}
	else
	{
		glActiveTexture(GL_TEXTURE2);
		glBindTexture(GL_TEXTURE_2D_ARRAY, psxgl_direct_texture);
		glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer - PSXGL_LAYER_15BIT, PAGE_SIZE, PAGE_SIZE, 1, GL_RGBA, GL_UNSIGNED_BYTE, psxgl_rgba_pixels);
	}

	for (x = 0; x < count; x++)
		psxgl_layers[layer].built[x] = tpage_version[pages[x]];

	psxgl_layers[layer].made = 1;
}

// [A]
// The layers used in this frame that a load changed, and the CLUT rows loaded since the last time.
static void UpdateTextures(void)
{
	int pages[4];
	int layer;
	int count;
	int i;
	int y;
	int x;
	int stale;
	unsigned short *row;

	for (layer = 0; layer < 96; layer++)
	{
		if (!psxgl_layers[layer].used)
			continue;

		psxgl_layers[layer].used = 0;

		count = LayerPages(layer, pages);
		stale = !psxgl_layers[layer].made;

		for (i = 0; i < count; i++)
		{
			if (psxgl_layers[layer].built[i] != tpage_version[pages[i]])
				stale = 1;
		}

		if (stale)
			MakeLayer(layer);
	}

	if (!clut_dirty)
		return;

	clut_dirty = 0;

	glActiveTexture(GL_TEXTURE3);
	glBindTexture(GL_TEXTURE_2D, psxgl_clut_texture);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

	for (y = 0; y < CLUT_TEXTURE_H; y++)
	{
		if (!clut_row_dirty[y])
			continue;

		clut_row_dirty[y] = 0;

		row = GetClutData(y << 6);

		for (x = 0; x < CLUT_TEXTURE_W; x++)
			psxgl_rgba_pixels[x] = PsxColourToRGBA(row[x]);

		glTexSubImage2D(GL_TEXTURE_2D, 0, 0, y, CLUT_TEXTURE_W, 1, GL_RGBA, GL_UNSIGNED_BYTE, psxgl_rgba_pixels);
	}
}

// [A]
// Before the primitives of a flush: the device's batches go first, then this program and state.
void psxgl_Begin(void)
{
	int width;
	int height;

	if (!psxgl_Active())
		return;

	gl_BeginExternalDraw();
	gl_GetBufferSize(&width, &height);

	glUseProgram(psxgl_program);
	glUniform1i(psxgl_uniform_filter, psxgl_filter);
	glBindVertexArray(psxgl_vertex_array);
	glBindBuffer(GL_ARRAY_BUFFER, psxgl_vertex_buffer);

	UpdateTextures();

	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D_ARRAY, psxgl_index_texture);
	glActiveTexture(GL_TEXTURE2);
	glBindTexture(GL_TEXTURE_2D_ARRAY, psxgl_direct_texture);
	glActiveTexture(GL_TEXTURE3);
	glBindTexture(GL_TEXTURE_2D, psxgl_clut_texture);
	glActiveTexture(GL_TEXTURE0);

	glViewport(0, 0, width, height);
	glScissor(0, 0, width, height);
	glEnable(GL_SCISSOR_TEST);
	glDisable(GL_DEPTH_TEST);
	glDepthMask(GL_FALSE);
	glDepthFunc(GL_LEQUAL);
	glDisable(GL_CULL_FACE);
	glDisable(GL_DEPTH_CLAMP);		// the near plane clips the 3D primitives
	psxgl_depth = PSXGL_DEPTH_OFF;

	glEnable(GL_BLEND);
	glBlendFunc(GL_ONE, GL_SRC_ALPHA);
	glBlendEquation(GL_FUNC_ADD);

	psxgl_subtract = 0;
	glUniform1i(psxgl_uniform_subtract, 0);
}

// [A]
// One batch: triangles or lines; subtract: semi-transparency mode 2 (B - F), which needs the
// other blend equation.
void psxgl_Draw(int primitive, int subtract, const PSXGLVERTEX *v, int count)
{
	if (!psxgl_Active() || count <= 0)
		return;

	if (subtract != psxgl_subtract)
	{
		psxgl_subtract = subtract;
		glUniform1i(psxgl_uniform_subtract, subtract);
		glBlendEquation(subtract ? GL_FUNC_REVERSE_SUBTRACT : GL_FUNC_ADD);
	}

	glBufferData(GL_ARRAY_BUFFER, count * sizeof(PSXGLVERTEX), v, GL_STREAM_DRAW);
	glDrawArrays(primitive == PSXGL_LINES ? GL_LINES : GL_TRIANGLES, 0, count);
}

// [A]
// The bilinear filter of the textured 3D primitives (from the next psxgl_Begin): between the
// 4 nearest texels of the primitive (its u/v bounds), the transparent ones left out.
void psxgl_SetFilter(int bilinear)
{
	psxgl_filter = bilinear != 0;
}

// [A]
// The projection of the 3D primitives (PSXGL_3D): screen = (ofx, ofy) + view xy * h / view z, in
// PSX screen pixels as the 2D ones, before the scale to the frame.
void psxgl_SetProjection(float ofx, float ofy, float h)
{
	if (!psxgl_Active())
		return;

	glUniform3f(psxgl_uniform_proj, ofx, ofy, h);
}

// [A]
// The depth state of the next batches: PSXGL_DEPTH_OFF (2D), _WRITE (opaque 3D), _TEST (3D that
// does not hide what is drawn after it).
void psxgl_SetDepth(int mode)
{
	if (!psxgl_Active() || mode == psxgl_depth)
		return;

	psxgl_depth = mode;

	if (mode == PSXGL_DEPTH_OFF)
	{
		glDisable(GL_DEPTH_TEST);
		glDepthMask(GL_FALSE);
	}
	else
	{
		glEnable(GL_DEPTH_TEST);
		glDepthMask(mode == PSXGL_DEPTH_WRITE ? GL_TRUE : GL_FALSE);
	}
}

// [A]
void psxgl_End(void)
{
	if (!psxgl_Active())
		return;

	glBlendEquation(GL_FUNC_ADD);
	glEnable(GL_DEPTH_CLAMP);		// as glide_gl.c keeps it
	gl_EndExternalDraw();
}

// [A]
// The pixels of a rect of the PSX draw area (512 x 240) as PSX 15-bit colours (r in the low bits),
// read from the frame being drawn: the PSX code that copies screen pixels (the DR_MOVE and
// StoreImage of the lens flare). Each PSX pixel is the frame pixel at its centre. Called between
// psxgl_End and psxgl_Begin (a PD_AddCallback function).
void psxgl_ReadPixels(int x, int y, int w, int h, unsigned short *out)
{
	int width;
	int height;
	int x0, y0, x1, y1;
	int rw, rh;
	int i, j;
	int px, py;
	GLint drawFramebuffer;
	GLint readFramebuffer;
	unsigned char *rgba;
	unsigned char *c;

	if (!psxgl_Active() || w <= 0 || h <= 0)
		return;

	gl_GetBufferSize(&width, &height);

	x0 = x * width / 512;
	y0 = y * height / 240;
	x1 = ((x + w) * width + 511) / 512;
	y1 = ((y + h) * height + 239) / 240;

	if (x0 < 0) x0 = 0;
	if (y0 < 0) y0 = 0;
	if (x1 > width) x1 = width;
	if (y1 > height) y1 = height;

	rw = x1 - x0;
	rh = y1 - y0;

	if (rw <= 0 || rh <= 0)
		return;

	rgba = (unsigned char *)malloc(rw * rh * 4);

	if (rgba == NULL)
		return;

	// the frame buffer object being drawn to (rows top first, see glide_gl.c)
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &drawFramebuffer);
	glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &readFramebuffer);
	glBindFramebuffer(GL_READ_FRAMEBUFFER, drawFramebuffer);
	glPixelStorei(GL_PACK_ALIGNMENT, 4);
	glReadPixels(x0, y0, rw, rh, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
	glBindFramebuffer(GL_READ_FRAMEBUFFER, readFramebuffer);

	for (j = 0; j < h; j++)
	{
		py = ((2 * (y + j) + 1) * height) / 480 - y0;

		if (py < 0) py = 0;
		if (py >= rh) py = rh - 1;

		for (i = 0; i < w; i++)
		{
			px = ((2 * (x + i) + 1) * width) / 1024 - x0;

			if (px < 0) px = 0;
			if (px >= rw) px = rw - 1;

			c = &rgba[(py * rw + px) * 4];
			out[j * w + i] = (unsigned short)((c[0] >> 3) | ((c[1] >> 3) << 5) | ((c[2] >> 3) << 10));
		}
	}

	free(rgba);
}

// [A]
// DR_AREA: the primitives drawn next are clipped to x, y, w, h of the PSX screen (512 x 240).
// The frame buffer rows are top first (glide_gl.c), so y is not flipped.
void psxgl_SetDrawArea(int x, int y, int w, int h)
{
	int width;
	int height;
	int x0;
	int y0;
	int x1;
	int y1;

	if (!psxgl_Active())
		return;

	gl_GetBufferSize(&width, &height);

	x0 = x * width / 512;
	y0 = y * height / 240;
	x1 = (x + w) * width / 512;
	y1 = (y + h) * height / 240;

	if (x0 < 0)
		x0 = 0;
	if (y0 < 0)
		y0 = 0;
	if (x1 > width)
		x1 = width;
	if (y1 > height)
		y1 = height;
	if (x1 < x0)
		x1 = x0;
	if (y1 < y0)
		y1 = y0;

	glScissor(x0, y0, x1 - x0, y1 - y0);
}
