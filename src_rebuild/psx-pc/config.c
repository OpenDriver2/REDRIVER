// [A]
/*
 * config.c - [A] psx-pc: the settings the frontend changes, written back into config.ini
 *
 * Not an original file. The PC saved its settings (frontend/config.c); here they are the keys
 * host_main.c reads from config.ini: [render] drawDistance, mirrorDrawDistance, rearViewMirror,
 * bilinearFiltering, realTimeLights, the switches of config_switches and the game binds of input.c
 * ([kbcontrols_game], [controls_game]). Only those keys are written: each is replaced in its section
 * (its comment kept), or added at the end of the section, or with a new section at the end; the rest
 * of the file stays as it is.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "driver.h"
#include "utils/ini.h"
#include "config.h"
#include "input.h"
#include "shell.h"
#include "Engine/3dfx/gfxinit.h"

extern int gInterpolate;		// [A] psx-pc: game/interp.c

extern int gDoRearViewMirror;		// game/mirror.c

char gConfigFile[260] = "config.ini";

int gDrawShadows = 1;
int gDrawSmoke = 1;
int gDrawDebris = 1;
int gDrawLensFlare = 1;
int gDrawShinyCars = 1;
int gDrawTyreTracks = 1;
int gDrawMap = 1;
int gUseReverb = 1;
int gAllowFMV = 1;

typedef struct CONFIG_SWITCH
{
	const char *section;
	const char *key;
	int *value;
	int max;
} CONFIG_SWITCH;

static const CONFIG_SWITCH config_switches[] =
{
	{ "render", "shadows", &gDrawShadows, 1 },
	{ "render", "smoke", &gDrawSmoke, 1 },
	{ "render", "debris", &gDrawDebris, 1 },
	{ "render", "lensFlare", &gDrawLensFlare, 1 },
	{ "render", "shinyCars", &gDrawShinyCars, 1 },
	{ "render", "tireTracks", &gDrawTyreTracks, 1 },
	{ "render", "overlayMap", &gDrawMap, 1 },
	{ "render", "interpolation", &gInterpolate, 1 },	/* [A] psx-pc: the in-between frames (game/interp.h) */
	{ "sound", "reverb", &gUseReverb, 1 },
	{ "sound", "doppler", &gUseDoppler, 1 },
	{ "sound", "speakers", &gAudioSpeakerMode, 4 },
	{ "game", "fmv", &gAllowFMV, 1 },
};

#define CONFIG_SWITCHES		((int)(sizeof(config_switches) / sizeof(config_switches[0])))

typedef struct CONFIG_TEXT
{
	char *text;
	int len;
	const char *nl;			// the line end of the file
} CONFIG_TEXT;

// [A]
// Replaces len bytes at pos with str.
static void Config_Replace(CONFIG_TEXT *cfg, int pos, int len, const char *str)
{
	int slen;
	char *text;

	slen = (int)strlen(str);
	text = (char *)malloc(cfg->len - len + slen + 1);

	memcpy(text, cfg->text, pos);
	memcpy(text + pos, str, slen);
	memcpy(text + pos + slen, cfg->text + pos + len, cfg->len - pos - len);

	cfg->len = cfg->len - len + slen;
	text[cfg->len] = '\0';

	free(cfg->text);
	cfg->text = text;
}

// [A]
// The length of the line at pos, without its line end.
static int Config_LineLength(CONFIG_TEXT *cfg, int pos)
{
	int end;

	end = pos;

	while (end < cfg->len && cfg->text[end] != '\n' && cfg->text[end] != '\r')
		end++;

	return end - pos;
}

// [A]
// The position of the next line.
static int Config_NextLine(CONFIG_TEXT *cfg, int pos)
{
	pos += Config_LineLength(cfg, pos);

	if (pos < cfg->len && cfg->text[pos] == '\r')
		pos++;
	if (pos < cfg->len && cfg->text[pos] == '\n')
		pos++;

	return pos;
}

// [A]
// key = value in [section].
static void Config_Set(CONFIG_TEXT *cfg, const char *section, const char *key, const char *value)
{
	char line[256];
	char name[64];
	int pos;
	int len;
	int in_section;
	int section_found;
	int insert;
	int i;
	int eq;
	int vend;
	char *p;

	in_section = 0;
	section_found = 0;
	insert = -1;

	for (pos = 0; pos < cfg->len; pos = Config_NextLine(cfg, pos))
	{
		len = Config_LineLength(cfg, pos);
		p = cfg->text + pos;

		i = 0;
		while (i < len && (p[i] == ' ' || p[i] == '\t'))
			i++;

		if (i < len && p[i] == '[')
		{
			if (in_section)
				break;

			eq = i + 1;
			while (eq < len && p[eq] != ']')
				eq++;

			in_section = eq - i - 1 == (int)strlen(section) && !_strnicmp(p + i + 1, section, eq - i - 1);

			if (in_section)
			{
				section_found = 1;
				insert = Config_NextLine(cfg, pos);
			}

			continue;
		}

		if (!in_section)
			continue;

		if (i >= len || p[i] == '#' || p[i] == ';')
			continue;

		insert = Config_NextLine(cfg, pos);

		eq = i;
		while (eq < len && p[eq] != '=')
			eq++;

		if (eq >= len)
			continue;

		vend = eq;
		while (vend > i && (p[vend - 1] == ' ' || p[vend - 1] == '\t'))
			vend--;

		if (vend - i >= (int)sizeof(name))
			continue;

		memcpy(name, p + i, vend - i);
		name[vend - i] = '\0';

		if (_stricmp(name, key))
			continue;

		// the value: after '=' up to a comment that follows a blank, without the blanks before it
		vend = eq + 1;
		while (vend < len && !((p[vend] == '#' || p[vend] == ';') && (p[vend - 1] == ' ' || p[vend - 1] == '\t')))
			vend++;
		while (vend > eq + 1 && (p[vend - 1] == ' ' || p[vend - 1] == '\t'))
			vend--;

		Config_Replace(cfg, pos + eq + 1, vend - eq - 1, value);
		return;
	}

	if (section_found)
	{
		snprintf(line, sizeof(line), "%s=%s%s", key, value, cfg->nl);
		Config_Replace(cfg, insert, 0, line);
	}
	else
	{
		if (cfg->len > 0 && cfg->text[cfg->len - 1] != '\n')
			Config_Replace(cfg, cfg->len, 0, cfg->nl);

		snprintf(line, sizeof(line), "%s[%s]%s%s=%s%s", cfg->nl, section, cfg->nl, key, value, cfg->nl);
		Config_Replace(cfg, cfg->len, 0, line);
	}
}

// [A]
// The switches config.ini has; a value out of range is left out.
void LoadConfigSwitches(ini_t *config)
{
	int value;
	int i;

	for (i = 0; i < CONFIG_SWITCHES; i++)
	{
		value = -1;

		if (ini_sget(config, config_switches[i].section, config_switches[i].key, "%d", &value)
			&& value >= 0 && value <= config_switches[i].max)
			*config_switches[i].value = value;
	}
}

// [A]
// NOTE: [A] psx-pc: the settings of the options screens (the frontend and the motel) written into
// config.ini (gConfigFile), as the PC saved its config; returns 0 when the file can not be written.
int SaveConfig(void)
{
	CONFIG_TEXT cfg;
	FILE *fp;
	char value[32];
	long size;
	int i;

	cfg.text = NULL;
	cfg.len = 0;
	cfg.nl = "\n";

	fp = fopen(gConfigFile, "rb");

	if (fp)
	{
		fseek(fp, 0, SEEK_END);
		size = ftell(fp);
		fseek(fp, 0, SEEK_SET);

		cfg.text = (char *)malloc(size + 1);
		cfg.len = (int)fread(cfg.text, 1, size, fp);
		cfg.text[cfg.len] = '\0';
		fclose(fp);

		if (strstr(cfg.text, "\r\n"))
			cfg.nl = "\r\n";
	}
	else
	{
		cfg.text = (char *)malloc(1);
		cfg.text[0] = '\0';
	}

	sprintf(value, "%d", (int)far_clip);
	Config_Set(&cfg, "render", "drawDistance", value);
	sprintf(value, "%d", (int)mirror_far_clip);
	Config_Set(&cfg, "render", "mirrorDrawDistance", value);
	sprintf(value, "%d", gDoRearViewMirror != 0);
	Config_Set(&cfg, "render", "rearViewMirror", value);
	sprintf(value, "%d", gBilinearFiltering != 0);
	Config_Set(&cfg, "render", "bilinearFiltering", value);
	sprintf(value, "%d", gRealTimeLights != 0);
	Config_Set(&cfg, "render", "realTimeLights", value);
	sprintf(value, "%d", gUltraLamps != 0);
	Config_Set(&cfg, "render", "ultraLamps", value);
	sprintf(value, "%d", gDoPlayerHeadlight != 0);
	Config_Set(&cfg, "render", "playerHeadlight", value);

	/* [A] the framed window and full screen (shell.c), as game6.4g keeps them in config.dat */
	if (gWindowWidth && gWindowHeight)
	{
		sprintf(value, "%d", gWindowWidth);
		Config_Set(&cfg, "render", "windowWidth", value);
		sprintf(value, "%d", gWindowHeight);
		Config_Set(&cfg, "render", "windowHeight", value);
	}
	sprintf(value, "%d", gWindowed == 0);
	Config_Set(&cfg, "render", "fullscreen", value);

	for (i = 0; i < CONFIG_SWITCHES; i++)
	{
		sprintf(value, "%d", *config_switches[i].value);
		Config_Set(&cfg, config_switches[i].section, config_switches[i].key, value);
	}

	for (i = 0; i < INPUT_BINDS; i++)
	{
		// no bind is an empty value (Input_LoadConfig)
		Config_Set(&cfg, "kbcontrols_game", Input_ButtonName(i), Input_KeyName(Input_GetKeyBind(i)));
		Config_Set(&cfg, "controls_game", Input_ButtonName(i), Input_PadBindName(Input_GetPadBind(i)));
	}

	fp = fopen(gConfigFile, "wb");

	if (!fp)
	{
		free(cfg.text);
		return 0;
	}

	fwrite(cfg.text, 1, cfg.len, fp);
	fclose(fp);
	free(cfg.text);

	return 1;
}
