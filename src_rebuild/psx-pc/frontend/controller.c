#include "driver.h"
/* Driver 1 PSX - controller screen and Centre Screen adjustment.
   IDA folder: FRONTEND\CONTROLLER.C, functions 0x1C36DC-0x1C3FB0,
   data 0x1C0260-0x1CDFB4 (menu labels belong to OPTIONS.C).
   Decompiled from IDA; functions carry [0xADDR] [D] marks. */

#include <stddef.h>
#include "frontend.h"
#include "pcoptions.h"	/* [A] psx-pc: the PC Controls and Detail screens */

/* ---- IDB types, checked by psx/tools/check_types.py ---- */
typedef struct PAD PAD;

struct PAD
{
  unsigned char active;
  unsigned char type;
  unsigned char dualshock;
  unsigned char reserved1;
  unsigned short direct;
  unsigned short dirnew;
  char diranalog[4];
  unsigned short mapped;
  unsigned short mapnew;
  char mapanalog[4];
  MAPPING mappings;
  unsigned char alarmShakeCounter;
  unsigned char asd;
  unsigned char sdf;
  unsigned char dfg;
  unsigned char delay;
  unsigned char port;
  unsigned char state;
  unsigned char dsactive;
  unsigned char *shakeptr;
  unsigned char motors[2];
  unsigned char shake_type;
  unsigned char vibrate;
};
DR_SIZE(PAD, 72);
/* ---- end of IDB types ---- */

/* 0x1CDFAC: NOTE: four min/max screen offsets per video mode, used by
   SelectCenterScreen (PSX-only screen adjustment). */
static short centre_screen_limits[10] = { -16, -11, 16, 21, -12, 5, 19, 37, 0, 0 };

/* [0x1C36DC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
void options__control_selfunc(int flag)
{
	options_textitems[3].font = 1;
}

/* [0x1C36EC] [D]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
void options__control_unselfunc(int flag)
{
	options_textitems[3].font = 0;
}

/* [0x1C36F8] [D] [A]
   NOTE: frontend menu handler; name from Driver PC, matched through the PSX menu table item order. */
// NOTE: [A] psx-pc: the PC Controls screen (frontend/pcoptions.c) in place of the PSX pad picture.
int options__control_choosefunc(void)
{
	FEOpenCloseScreen(0, options_textitems, 0);
	SelectPCControls();
	FEOpenCloseScreen(0, options_textitems, 1);
	return 0;
#if 0 // the PSX code
	FEOpenCloseScreen(0, options_textitems, 0);
	SelectController();
	FEOpenCloseScreen(0, options_textitems, 1);
	return 0;
#endif
}

#ifndef PSX
/* [A] PsyCross shows only what was drawn, not VRAM itself: copy the displayed VRAM
   area to the screen with 16-bit textured quads (tiles stay inside one texture page). */
static void DrawDisplayedVram(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	POLY_FT4 tiles[32];
	OTTYPE ot[1];
	DRAWENV env;
	RECT16 *area;
	int n, x, y, w, h, u, v, tx, ty;

	area = &current->disp.disp;
	SetDefDrawEnv(&env, area->x, area->y, area->w, area->h);
	env.isbg = 1;		/* texel 0 is transparent: clear to black, as the PSX shows it */
	setRGB0(&env, 0, 0, 0);
	PutDrawEnv(&env);
	ClearOTagR((u_long *)ot, 1);	/* NOTE: PsyCross ClearOTag drops the terminator */

	n = 0;
	for (y = 0; y < area->h; y += h)
	{
		ty = (area->y + y) & ~255;
		v = area->y + y - ty;
		h = 256 - v;
		if (h > 128)
			h = 128;
		if (h > area->h - y)
			h = area->h - y;

		for (x = 0; x < area->w && n < 32; x += w)
		{
			tx = (area->x + x) & ~63;
			u = area->x + x - tx;
			w = 128;
			if (w > area->w - x)
				w = area->w - x;

			setPolyFT4(&tiles[n]);
			setShadeTex(&tiles[n], 1);
			setXYWH(&tiles[n], x, y, w, h);
			setUVWH(&tiles[n], u, v, w, h);
			if (v + h > 255)	/* a byte cannot hold 256: clamp at the page edge, as PsyCross does for SPRT */
				tiles[n].v2 = tiles[n].v3 = 255;
			tiles[n].tpage = getTPage(2, 0, tx, ty);
			tiles[n].clut = 0;
			addPrim(ot, &tiles[n]);
			n++;
		}
	}

	DrawOTag((u_long *)ot);
	PsyX_EndScene();
#endif
}
#endif

/* [0x1C37BC] [D] [A]
   NOTE: frontend (pc): controller screen (PAD.TIM).
   NOTE: [A] on the PC the wait loop also waits for the vblank and draws the picture,
   since PsyCross neither shows VRAM directly nor limits the loop. The picture is
   reloaded every frame: PsyX_EndScene copies the scaled window back over that VRAM area. */
int SelectController(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	int frame;
	RECT16 rect;
	char name[24];

	strcpy(name, "GFX\\PAD.TIM");
	frame = 0;
	memset(&name[16], 0, 4);
	StopAllChannels();
	FreeXM();
	rect.w = 320;
	rect.x = 0;
	rect.y = 0;
	rect.h = 480;
	SetDispMask(0);
	EnableDisplay();
	DrawSync(0);
	VSync(0);
	Loadfile(name, _other_buffer);
	LoadImage(&rect, (u_long *)&_other_buffer[20]);
	DrawSync(0);
	ReadInput();
	do
	{
		if (frame == 2)
			SetDispMask(1);
		ReadInput();
#ifndef PSX
		VSync(0);
		LoadImage(&rect, (u_long *)&_other_buffer[20]);	/* EndScene stores the drawn frame back to VRAM */
		DrawSync(0);
		DrawDisplayedVram();
#endif
		++frame;
	}
	while ((paddp & 0x40) == 0);
	SetDispMask(0);
	LOAD_OVERLAY("MCARD.BIN", mcard_overlay_load_addr);
	LoadFont2("gfx\\font1.bnk", "DRFONT1", 0, -2);
	LoadFont2("gfx\\font1.bnk", "DRFONT2", 1, -2);
	LoadFont2("gfx\\font3.bnk", "DRFONT3", 2, -2);
	LoadFont2("gfx\\font3.bnk", "DRFONT4", 3, -2);
	InitFrontendSound();
	EnableDisplay();
	DrawSync(0);
	return VSync(0);
#endif
	return 0;
}

/* [0x1C3988] [D]
   NOTE: frontend (guess): Centre Screen adjust (SC1/SC2), not in Driver PC.
   NOTE: Hex-Rays emits merged dword writes into a 40-dword scratch pad; the
   byte/word stores in the disassembly were used to rebuild the four POLY_FT4
   entries ([0..1] SC1, [2..3] SC2, one per draw buffer). */
int SelectCenterScreen(void)
{
	// TODO: psx-pc stage 4 - the PC drawing / platform; the PSX code is kept below
#if 0
	POLY_FT4 polys[4];
	TEXTURE_DETAILS info;
	int i;
	DB *db;
	int screen_x;
	int screen_y;

	SetupDrawBuffer();
	LoadFrontendTPage(21, 14);
	LoadFrontendTPage(22, 15);
	ClearOTagR(current->ot, 4224);
	ClearOTagR(last->ot, 4224);

	for (i = 0; i < 2; ++i)
	{
		POLY_FT4 *p = &polys[i];

		frontend__GetTextureDetails("SC1", &info);
		setPolyFT4(p);
		p->r0 = 0x80;
		p->g0 = 0x80;
		p->b0 = 0x80;
		p->code = (p->code & 0xFD) | 1;		/* setShadeTex(p, 1) */
		p->x0 = 256;
		p->y0 = 0;
		p->x1 = 512;
		p->y1 = 0;
		p->x2 = 256;
		p->y2 = 240;
		p->x3 = 512;
		p->y3 = 240;
		p->tpage = 24;
		p->clut = GetClut(960, info.clutid + 256);
		p->u0 = info.coords.u0;
		p->v0 = info.coords.v0;
		p->u1 = info.coords.u1;
		p->v1 = info.coords.v1;
		p->u2 = info.coords.u2;
		p->v2 = info.coords.v2;
		p->u3 = info.coords.u3;
		p->v3 = info.coords.v3;
	}
	for (i = 0; i < 2; ++i)
	{
		POLY_FT4 *p = &polys[2 + i];

		frontend__GetTextureDetails("SC2", &info);
		setPolyFT4(p);
		p->r0 = 0x80;
		p->g0 = 0x80;
		p->b0 = 0x80;
		p->code = (p->code & 0xFD) | 1;		/* setShadeTex(p, 1) */
		p->x0 = 0;
		p->y0 = 0;
		p->x1 = 256;
		p->y1 = 0;
		p->x2 = 0;
		p->y2 = 240;
		p->x3 = 256;
		p->y3 = 240;
		p->tpage = 25;
		p->clut = GetClut(960, info.clutid + 256);
		p->u0 = info.coords.u0;
		p->v0 = info.coords.v0;
		p->u1 = info.coords.u1;
		p->v1 = info.coords.v1;
		p->u2 = info.coords.u2;
		p->v2 = info.coords.v2;
		p->u3 = info.coords.u3;
		p->v3 = info.coords.v3;
	}

	SetDispMask(1);
	for (;;)
	{
		ReadInput();
		if (padd < 0)
		{
			if (centre_screen_limits[4 * video_mode] < current->disp.screen.x)
			{
				--current->disp.screen.x;
				--last->disp.screen.x;
			}
		}
		else if ((padd & 0x2000) != 0)
		{
			if (current->disp.screen.x < centre_screen_limits[4 * video_mode + 2])
			{
				++current->disp.screen.x;
				++last->disp.screen.x;
			}
		}
		else if ((padd & 0x1000) != 0)
		{
			if (centre_screen_limits[4 * video_mode + 1] < current->disp.screen.y)
			{
				--current->disp.screen.y;
				--last->disp.screen.y;
			}
		}
		else if ((padd & 0x4000) != 0)
		{
			if (current->disp.screen.y < centre_screen_limits[4 * video_mode + 3])
			{
				++current->disp.screen.y;
				++last->disp.screen.y;
			}
		}
		else if ((paddp & 0x40) != 0)
		{
			draw_mode_pal.framex = current->disp.screen.x;
			draw_mode_pal.framey = current->disp.screen.y;
			draw_mode_ntsc.framex = current->disp.screen.x;
			draw_mode_ntsc.framey = current->disp.screen.y;
			goto done;
		}
		else if ((paddp & 0x10) != 0)
			break;

		db = current;
		addPrim(db->ot + 1, &polys[db->id]);
		addPrim(db->ot + 1, &polys[db->id + 2]);
		PrintStringCentred("Center Screen", 120);
		EndFrame();
	}

	/* Cancel: restore the last confirmed screen position. */
	if (video_mode != 0)
	{
		screen_x = draw_mode_pal.framex;
		screen_y = draw_mode_pal.framey;
	}
	else
	{
		screen_x = draw_mode_ntsc.framex;
		screen_y = draw_mode_ntsc.framey;
	}
	current->disp.screen.x = screen_x;
	current->disp.screen.y = screen_y;
	last->disp.screen.x = screen_x;
	last->disp.screen.y = screen_y;

done:
	ClearOTagR(current->ot, 4224);
	ClearOTagR(last->ot, 4224);
	DrawSync(0);
	SetDispMask(0);
	SetFEDrawMode();
	ReloadFrontendScreens();
	InitFrontendSound();
	return 0;
#endif
	return 0;
}
