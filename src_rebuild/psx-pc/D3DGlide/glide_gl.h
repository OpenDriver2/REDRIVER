/*
 * D3DGlide/glide_gl.h - [A] the OpenGL Glide device (glide_gl.c)
 */

#ifndef GLIDE_GL_H
#define GLIDE_GL_H

#include "d3dglide.h"

#define DEVICE_TYPE_GL		2

int UseGLDevice(void);
void gl_GetHWSettings(HARDWARE_SETTINGS *settings);
FxBool gl_LfbLockInfo(GrBuffer_t buffer, LFB_INFO *info);
void gl_RepaintWindow(void);
int gl_ResizeDevice(int width, int height);		// [A] game6.4g: the frame buffers at another size
int gl_StartVideo(int width, int height);		// [A] psx-pc: on the device of the game
void gl_StopVideo(int keep);
void gl_ShowVideoFrame(const void *data, int lines, int swap_interval);
void gl_SetScreenScale(float scale);
void gl_SetFarFade(float far_dist);		// [A] psx-pc: as on the PC
void gl_SetCoverage(int on);			// [A] psx-pc: the coverage alpha of the filtered PSX 2D
void gl_SetSubtract(int on);			// [A] psx-pc: the blend B - F of the PSX
#define GL_BRIGHT_SCALE		4		// [A] psx-pc: gl_SetBrightColours: vertex colours up to 255 * this
void gl_SetBrightColours(int on);
void gl_SetFullFog(int full);
int gl_CreateEmulatedTexture(int tset, unsigned char *data, int palette, char *palette_data);
void gl_ReleaseEmulatedTextures(void);
void gl_TexDownloadMipMapSet(GrChipID_t tmu, FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info, int tset);
void gl_TexDownload8(GrChipID_t tmu, FxU32 startAddress, FxU32 evenOdd, GrTexInfo *info, int tset);
void gl_TexDownload16(int tset, void *data);
void gl_TexDownloadPalette(int palette, void *data);

// [A] psx-pc: the device state for the game code (system.c, draw2d.c, tset.c)
int gl_IsActive(void);
void gl_CopyFrontToBack(void);

// [A] psx-pc: the textures of the PSX pages for the PC drawing (tset.c SetPsxTexture): images of
// 256 x 256 ARGB1555 by index, selected in place of a texture memory surface (grTexSource)
#define GL_PSX_TEXTURES		256

int gl_PsxTextureMade(int index);
int gl_UploadPsxTexture(int index, const unsigned short *data);
void gl_SelectPsxTexture(int index);
void gl_ReleasePsxTextures(void);

#endif // GLIDE_GL_H
