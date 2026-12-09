// [A]
/*
 * dmscompile.c - [A] psx-pc: text mission scripts (.dms) compiled to the PSX command stream
 *
 * Not an original PSX file. LoadMission takes MISSIONS\mission<n>.dms from the data folder, when
 * there is one, in place of the script of MISSION.BLK. The text is the one
 * psx/tools/dmstool.py decompiles MISSION.BLK into, and the stream is the one it compiles: one
 * command per line, the arguments separated by commas, a line ending with a comma goes on in the
 * next one; '//' or a line starting with '#' is a comment; names are not case sensitive. The
 * command and variable names must stay the same as in dmstool.py (docs/psx.md, "Mission scripts").
 */

#include <ctype.h>

#include "driver.h"
#include "mission/dmscompile.h"

#define DMS_MAX_TOKENS			1024
#define DMS_TOKEN_POOL			16384
#define DMS_LIST_END_WORD		0x7FFFFFFF	/* DMS_LIST_END: ends the LoadTrail list */
#define DMS_TIME_SECOND			0x4000		/* MISSION_TIME_SECOND: '80s' is 80 seconds */

/* the argument forms of a command */
enum
{
	DMS_FORM_ARGS,		/* the kinds of `kinds`, one per argument */
	DMS_FORM_SET,		/* variable, then a value or, for a text variable, a text */
	DMS_FORM_COPS,		/* count, then direction, x, z per cop */
	DMS_FORM_LIST,		/* count, then the words */
	DMS_FORM_TRAIL,		/* the words, then DMS_LIST_END */
};

/* kinds: i int, v variable, l level, p car (an index, TargetCar or Event), s mission time, t text */
typedef struct DMS_TEXT_COMMAND
{
	const char *name;
	int id;
	int form;
	const char *kinds;
} DMS_TEXT_COMMAND;

static const DMS_TEXT_COMMAND dmsTextCommands[] =
{
	{ "MissionEnd", DMS_COM_MISSIONEND, DMS_FORM_ARGS, "" },
	{ "Set", DMS_COM_SET, DMS_FORM_SET, "" },
	{ "PlaySound", DMS_COM_PLAYSOUND, DMS_FORM_ARGS, "iiiiii" },
	{ "WaitForObjectiveComplete", DMS_COM_WAITFOROBJECTIVECOMPLETE, DMS_FORM_ARGS, "" },
	{ "TimePlayer", DMS_COM_TIMEPLAYER, DMS_FORM_ARGS, "" },
	{ "Countdown", DMS_COM_COUNTDOWN, DMS_FORM_ARGS, "s" },
	{ "StopPlayer", DMS_COM_STOPPLAYER, DMS_FORM_ARGS, "" },
	{ "ReleasePlayer", DMS_COM_RELEASEPLAYER, DMS_FORM_ARGS, "" },
	{ "Increase", DMS_COM_INCREASE, DMS_FORM_ARGS, "v" },
	{ "Decrease", DMS_COM_DECREASE, DMS_FORM_ARGS, "v" },
	{ "Add", DMS_COM_ADD, DMS_FORM_ARGS, "vi" },
	{ "Sub", DMS_COM_SUB, DMS_FORM_ARGS, "vi" },
	{ "SetPlayerPosition", DMS_COM_SETPLAYERPOSITION, DMS_FORM_ARGS, "ii" },
	{ "SpawnCops", DMS_COM_SPAWNCOPS, DMS_FORM_COPS, "" },
	{ "InformPlayer", DMS_COM_INFORMPLAYER, DMS_FORM_ARGS, "it" },
	{ "Wait", DMS_COM_WAIT, DMS_FORM_ARGS, "i" },
	{ "SetTarget", DMS_COM_SETTARGET, DMS_FORM_ARGS, "iii" },
	{ "EnableTarget", DMS_COM_ENABLETARGET, DMS_FORM_ARGS, "" },
	{ "DisableTarget", DMS_COM_DISABLETARGET, DMS_FORM_ARGS, "" },
	{ "StopTimer", DMS_COM_STOPTIMER, DMS_FORM_ARGS, "" },
	{ "ContinueTimer", DMS_COM_CONTINUETIMER, DMS_FORM_ARGS, "" },
	{ "Raining", DMS_COM_RAINING, DMS_FORM_ARGS, "" },
	{ "Night", DMS_COM_NIGHT, DMS_FORM_ARGS, "" },
	{ "Play3DSound", DMS_COM_PLAY3DSOUND, DMS_FORM_ARGS, "iiiiiiiii" },
	{ "LoadMap", DMS_COM_LOADMAP, DMS_FORM_ARGS, "l" },
	{ "MissionWindow", DMS_COM_MISSIONWINDOW, DMS_FORM_ARGS, "s" },
	{ "EnableWindow", DMS_COM_ENABLEWINDOW, DMS_FORM_ARGS, "" },
	{ "DisableWindow", DMS_COM_DISABLEWINDOW, DMS_FORM_ARGS, "" },
	{ "SetMaximumCops", DMS_COM_SETMAXIMUMCOPS, DMS_FORM_ARGS, "i" },
	{ "Dusk", DMS_COM_DUSK, DMS_FORM_ARGS, "" },
	{ "Dawn", DMS_COM_DAWN, DMS_FORM_ARGS, "" },
	{ "NoLensFlare", DMS_COM_48, DMS_FORM_ARGS, "" },
	{ "Cops_off", DMS_COM_COPS_OFF, DMS_FORM_ARGS, "" },
	{ "Cops_on", DMS_COM_COPS_ON, DMS_FORM_ARGS, "" },
	{ "SetFailedSound", DMS_COM_51, DMS_FORM_ARGS, "i" },
	{ "SetPlayerYRotation", DMS_COM_SETPLAYERYROTATION, DMS_FORM_ARGS, "i" },
	{ "ForceFelonyRating", DMS_COM_FORCEFELONYRATING, DMS_FORM_ARGS, "i" },
	{ "AddCivCar", DMS_COM_ADDCIVCAR, DMS_FORM_ARGS, "iiiiii" },
	{ "EnablePlayerDamage", DMS_COM_ENABLEPLAYERDAMAGE, DMS_FORM_ARGS, "" },
	{ "DisablePlayerDamage", DMS_COM_DISABLEPLAYERDAMAGE, DMS_FORM_ARGS, "" },
	{ "KillTimer", DMS_COM_KILLTIMER, DMS_FORM_ARGS, "" },
	{ "AddToTimer", DMS_COM_ADDTOTIMER, DMS_FORM_ARGS, "s" },
	{ "SubFromTimer", DMS_COM_SUBFROMTIMER, DMS_FORM_ARGS, "s" },
	{ "RandomChase", DMS_COM_RANDOMCHASE, DMS_FORM_ARGS, "" },
	{ "Crates", DMS_COM_CRATES, DMS_FORM_ARGS, "" },
	{ "PlayerCarType", DMS_COM_PLAYERCARTYPE, DMS_FORM_ARGS, "i" },
	{ "PlayerCarDamage", DMS_COM_PLAYERCARDAMAGE, DMS_FORM_ARGS, "i" },
	{ "Snowing", DMS_COM_SNOWING, DMS_FORM_ARGS, "" },
	{ "SetLeadCarModel", DMS_COM_SETLEADCARMODEL, DMS_FORM_ARGS, "i" },
	{ "SetLeadCarPalette", DMS_COM_68, DMS_FORM_ARGS, "i" },
	{ "AddTarget", DMS_COM_69, DMS_FORM_ARGS, "iiii" },
	{ "TargetText", DMS_COM_70, DMS_FORM_ARGS, "iit" },
	{ "TargetArrow", DMS_COM_71, DMS_FORM_ARGS, "iiiii" },
	{ "MCS_SetNumActors", DMS_COM_74, DMS_FORM_ARGS, "i" },
	{ "MCS_Activate", DMS_COM_77, DMS_FORM_ARGS, "" },
	{ "MCS_WaitForScene", DMS_COM_78, DMS_FORM_ARGS, "" },
	{ "MCS_Actor", DMS_COM_80, DMS_FORM_ARGS, "iiiiiii" },
	{ "MCS_CameraPath", DMS_COM_82, DMS_FORM_ARGS, "iiiii" },
	{ "MCS_Camera", DMS_COM_83, DMS_FORM_ARGS, "ii" },
	{ "Foggy", DMS_COM_FOGGY, DMS_FORM_ARGS, "i" },
	{ "AddZone", DMS_COM_85, DMS_FORM_ARGS, "iii" },
	{ "LoadTrail", DMS_COM_LOADTRAIL, DMS_FORM_TRAIL, "" },
	{ "WaitForEvent", DMS_COM_87, DMS_FORM_ARGS, "" },
	{ "StorePlayer", DMS_COM_STOREPLAYER, DMS_FORM_ARGS, "" },
	{ "RestorePlayer", DMS_COM_RESTOREPLAYER, DMS_FORM_ARGS, "" },
	{ "DisableTargetPulse", DMS_COM_DISABLETARGETPULSE, DMS_FORM_ARGS, "" },
	{ "EnableTargetPulse", DMS_COM_ENABLETARGETPULSE, DMS_FORM_ARGS, "" },
	{ "SetOuterRadius", DMS_COM_92, DMS_FORM_ARGS, "ii" },
	{ "MCS_LookOffset", DMS_COM_93, DMS_FORM_ARGS, "iii" },
	{ "StatusText", DMS_COM_94, DMS_FORM_ARGS, "t" },
	{ "CopTriggers", DMS_COM_95, DMS_FORM_ARGS, "iiii" },
	{ "SetTargetFlags", DMS_COM_96, DMS_FORM_ARGS, "ii" },
	{ "SetTargetCar", DMS_COM_97, DMS_FORM_ARGS, "ip" },
	{ "SetGarageDoor", DMS_COM_SETGARAGEDOOR, DMS_FORM_ARGS, "iii" },
	{ "RestartScript", DMS_COM_99, DMS_FORM_ARGS, "" },
	{ "GotoStart", DMS_COM_100, DMS_FORM_ARGS, "" },
	{ "RecordUpdate", DMS_COM_RECORDUPDATE, DMS_FORM_ARGS, "" },
	{ "WaitForTargetCar", DMS_COM_102, DMS_FORM_ARGS, "" },
	{ "Speech", DMS_COM_SPEECH, DMS_FORM_ARGS, "iii" },
	{ "SpeechList", DMS_COM_104, DMS_FORM_LIST, "" },
	{ "Label", DMS_COM_LABEL, DMS_FORM_ARGS, "i" },
	{ "Goto", DMS_COM_GOTO, DMS_FORM_ARGS, "i" },
	{ "LapTime", DMS_COM_LAPTIME, DMS_FORM_ARGS, "" },
	{ "Flyby", DMS_COM_FLYBY, DMS_FORM_ARGS, "i" },
	{ "IfEqual", DMS_COM_IFEQUAL, DMS_FORM_ARGS, "vvi" },
	{ "SetTrainingLesson", DMS_COM_SETTRAININGLESSON, DMS_FORM_ARGS, "i" },
	{ "MCS_LookTarget", DMS_COM_111, DMS_FORM_ARGS, "i" },
	{ "DopplerPosition", DMS_COM_DOPPLERPOSITION, DMS_FORM_ARGS, "iii" },
	{ "StoreCar", DMS_COM_STORECAR, DMS_FORM_ARGS, "ii" },
	{ "RecreateCar", DMS_COM_RECREATECAR, DMS_FORM_ARGS, "i" },
};

/* DmsVars by index: 0-31 the PC names, then named after the variable they set */
static const char *dmsVarNames[NUM_DMS_VARS] =
{
	"EVENTSCRIPT", "COP_AGGRESSION", "NUM_CHECKPOINTS", "OBJECTIVE",
	"CHECKPOINT_INDEX", "FAILEDMESSAGE", "MAX_COPS", "WINDOWMESSAGE",
	"USEBADGUYMODEL", "USECOPMODEL", "MAXPLAYERDAMAGE", "MISSIONID",
	"DAMAGESCALE", "NEEDTOLOSETAIL", "DEBUGINFO", "COP_RESPAWN",
	"MAXSCARERESULT", "CHASEFILENAME", "DODGYCAR", "MUSTBEHIDDEN",
	"LOSETAILMESSAGE", "SMASHEDMESSAGE", "OUTOFRANGEMESSAGE",
	"CARGOTAWAYMESSAGE", "SMASHEDSOUND", "OUTOFRANGESOUND", "GOTAWAYSOUND",
	"WINDOWSOUND", "LOSETAILSOUND", "TARGETDAMAGE", "CHASEHQMODE",
	"CHASEMODEHITS",
	"MAXSPEEDENABLE", "MAXSPEED", "VAR34", "SHOWALLTARGETS",
	"MAXSPEEDMESSAGE", "EVENTTRIGGER", "TARGETTIMEOUT", "DOINTERVIEW",
	"DOTRAINING", "TARGETMODE", "COPS_SPEEDSCALE", "COPS_POWERSCALE",
	"COPS_BATTERPLAYER", "MULTIPLECOMMANDS", "MINIMUMCOPS",
	"COPS_AUTOPOWERSCALE", "COPS_AUTOSPEEDSCALE", "COPS_AUTORESPAWNSCALE",
	"ROADBLOCKRESPAWN", "COPS_AUTOBATTERTRIGGER", "SHOWMISSIONTARGET",
	"COPS_IMMORTAL", "PURSUITFELONYSCALE", "TOTAL", "DAMAGEBARACTIVE",
	"ROADBLOCKTRIGGER", "COUNT", "SPEECHFLAGS", "SPEECHDELAY",
	"SPEECHDELAYRANGE", "NUMLAPS", "LAPCOUNT", "CHASEHITDELAYEDMESSAGE",
	"CHASEHITMESSAGE", "FELONYBARACTIVE", "DO_PUPPY_DOG_COP",
	"COPS_CUTOFFPOWERSCALE", "MISSIONSFXON", "MISSIONSFXPITCH", "VAR71",
	"TARGETCARID",
};

/* LoadMap: GameLevel, as LevelFiles */
static const char *dmsLevelNames[] = { "MIAMI", "FRISCO", "IVIEW", "LA", "FLAT", "NEWYORK", "TRAIN", "CREDITS" };

typedef struct DMS_TOKEN
{
	char *text;			/* in the pool, NUL terminated; a quoted text is unescaped */
	int len;
	int quoted;
} DMS_TOKEN;

typedef struct DMS_COMPILER
{
	const char *name;
	int line;			/* the line the command starts on */
	char *script;
	int size;
	int pos;

	DMS_TOKEN tokens[DMS_MAX_TOKENS];
	int numTokens;
	char pool[DMS_TOKEN_POOL];
	int poolUsed;
} DMS_COMPILER;

static int DmsError(DMS_COMPILER *c, const char *message, const char *what)
{
	printError("%s:%d: %s%s%s\n", c->name, c->line, message, what ? " " : "", what ? what : "");
	return 0;
}

static int DmsSameName(const char *a, const char *b)
{
	while (*a && *b)
	{
		if (toupper((unsigned char)*a) != toupper((unsigned char)*b))
			return 0;
		a++;
		b++;
	}
	return *a == *b;
}

static int DmsPoolByte(DMS_COMPILER *c, int ch)
{
	if (c->poolUsed >= DMS_TOKEN_POOL)
		return DmsError(c, "the command is too long", NULL);

	c->pool[c->poolUsed++] = (char)ch;
	return 1;
}

static int DmsHexDigit(int ch)
{
	if (ch >= '0' && ch <= '9')
		return ch - '0';
	ch = toupper(ch);
	if (ch >= 'A' && ch <= 'F')
		return ch - 'A' + 10;
	return -1;
}

/* Adds the tokens of one line; *comma is set when the line ends with a comma. */
static int DmsTokenizeLine(DMS_COMPILER *c, const char *p, const char *end, int *comma)
{
	const char *s = p;
	DMS_TOKEN *tok;

	*comma = 0;

	while (s < end && (*s == ' ' || *s == '\t'))
		s++;

	if (s < end && *s == '#')
		return 1;

	while (s < end)
	{
		while (s < end && (*s == ' ' || *s == '\t' || *s == '\r'))
			s++;

		if (s >= end || (s[0] == '/' && s + 1 < end && s[1] == '/'))
			break;

		if (c->numTokens >= DMS_MAX_TOKENS)
			return DmsError(c, "the command has too many arguments", NULL);

		tok = &c->tokens[c->numTokens];
		tok->text = c->pool + c->poolUsed;
		tok->quoted = (*s == '"');

		if (tok->quoted)
		{
			s++;
			while (s < end && *s != '"')
			{
				int ch = (unsigned char)*s++;

				if (ch == '\\' && s < end)
				{
					ch = (unsigned char)*s++;

					if (ch == '0')
						ch = 0;
					else if (ch == 'n')
						ch = '\n';
					else if (ch == 'x' && s + 1 < end && DmsHexDigit(s[0]) >= 0 && DmsHexDigit(s[1]) >= 0)
					{
						ch = DmsHexDigit(s[0]) * 16 + DmsHexDigit(s[1]);
						s += 2;
					}
				}

				if (!DmsPoolByte(c, ch))
					return 0;
			}

			if (s >= end)
				return DmsError(c, "the text has no closing quote", NULL);
			s++;
		}
		else
		{
			while (s < end && *s != ' ' && *s != '\t' && *s != '\r' && *s != ',' && *s != '"'
				&& !(s[0] == '/' && s + 1 < end && s[1] == '/'))
			{
				if (!DmsPoolByte(c, *s++))
					return 0;
			}
		}

		tok->len = (int)(c->pool + c->poolUsed - tok->text);
		if (!DmsPoolByte(c, 0))
			return 0;
		c->numTokens++;

		while (s < end && (*s == ' ' || *s == '\t' || *s == '\r'))
			s++;

		*comma = (s < end && *s == ',');
		if (*comma)
			s++;
	}

	return 1;
}

static int DmsEmit(DMS_COMPILER *c, int value)
{
	if (c->pos + 4 > c->size)
		return DmsError(c, "the script is longer than the game keeps for it", NULL);

	memcpy(c->script + c->pos, &value, 4);
	c->pos += 4;
	return 1;
}

/* the length word and the text: NUL terminated, zeros up to a whole word (a text that already
   ends with NUL on a whole word stays as it is) */
static int DmsEmitText(DMS_COMPILER *c, DMS_TOKEN *tok)
{
	int len = tok->len;
	int i;

	if (len == 0 || (len & 3) != 0 || tok->text[len - 1] != 0)
		len = (len + 1 + 3) & ~3;

	if (!DmsEmit(c, len))
		return 0;

	if (c->pos + len > c->size)
		return DmsError(c, "the script is longer than the game keeps for it", NULL);

	for (i = 0; i < len; i++)
		c->script[c->pos + i] = i < tok->len ? tok->text[i] : 0;

	c->pos += len;
	return 1;
}

/* A number, or by kind a variable, a level, a car or whole seconds ('80s'). */
static int DmsParseValue(DMS_COMPILER *c, DMS_TOKEN *tok, int kind, int *value)
{
	char *end;
	long long v;
	int i;

	if (tok->quoted)
		return DmsError(c, "a text where a number belongs:", tok->text);

	if (kind == 'v')
	{
		for (i = 0; i < NUM_DMS_VARS; i++)
		{
			if (DmsSameName(tok->text, dmsVarNames[i]))
			{
				*value = i;
				return 1;
			}
		}
	}
	else if (kind == 'l')
	{
		for (i = 0; i < (int)(sizeof(dmsLevelNames) / sizeof(dmsLevelNames[0])); i++)
		{
			if (DmsSameName(tok->text, dmsLevelNames[i]))
			{
				*value = i;
				return 1;
			}
		}
	}
	else if (kind == 'p')
	{
		if (DmsSameName(tok->text, "TargetCar"))
		{
			*value = -2;	/* DMS_POS_TARGET_CAR */
			return 1;
		}
		if (DmsSameName(tok->text, "Event"))
		{
			*value = -1;	/* DMS_POS_EVENT */
			return 1;
		}
	}
	else if (kind == 's' && tok->len > 1 && toupper((unsigned char)tok->text[tok->len - 1]) == 'S')
	{
		for (i = (tok->text[0] == '-'); i < tok->len - 1; i++)
		{
			if (tok->text[i] < '0' || tok->text[i] > '9')
				break;
		}

		if (i == tok->len - 1 && i > (tok->text[0] == '-'))
		{
			*value = atoi(tok->text) * DMS_TIME_SECOND;
			return 1;
		}
	}

	v = strtoll(tok->text, &end, 0);
	if (tok->len == 0 || *end != 0)
		return DmsError(c, kind == 'v' ? "not a number or a variable:" : kind == 'l' ? "not a number or a level:" : "not a number:", tok->text);

	if (v < -0x80000000LL || v > 0xFFFFFFFFLL)
		return DmsError(c, "the number does not fit in a word:", tok->text);

	*value = (int)(unsigned int)v;
	return 1;
}

static int DmsCompileCommand(DMS_COMPILER *c)
{
	const DMS_TEXT_COMMAND *cmd = NULL;
	DMS_TOKEN *args = c->tokens + 1;
	int numArgs = c->numTokens - 1;
	int i, value, var;

	if (c->tokens[0].quoted)
		return DmsError(c, "a line starts with a text", NULL);

	for (i = 0; i < (int)(sizeof(dmsTextCommands) / sizeof(dmsTextCommands[0])); i++)
	{
		if (DmsSameName(c->tokens[0].text, dmsTextCommands[i].name))
		{
			cmd = &dmsTextCommands[i];
			break;
		}
	}

	if (cmd == NULL)
		return DmsError(c, "no command", c->tokens[0].text);

	if (!DmsEmit(c, cmd->id))
		return 0;

	switch (cmd->form)
	{
		case DMS_FORM_SET:
			if (numArgs != 2)
				return DmsError(c, "Set takes a variable and a value", NULL);

			if (!DmsParseValue(c, &args[0], 'v', &var) || !DmsEmit(c, var))
				return 0;

			if (var >= 0 && var < NUM_DMS_VARS && DmsVars[var].type == DMSVAR_TEXT)
			{
				if (!args[1].quoted)
					return DmsError(c, "a text variable takes a text in quotes:", args[0].text);
				return DmsEmitText(c, &args[1]);
			}

			if (args[1].quoted)
				return DmsError(c, "not a text variable:", args[0].text);

			return DmsParseValue(c, &args[1], 'i', &value) && DmsEmit(c, value);

		case DMS_FORM_COPS:
		case DMS_FORM_LIST:
			if (cmd->form == DMS_FORM_COPS && numArgs % 3 != 0)
				return DmsError(c, "SpawnCops takes direction, x, z per cop", NULL);

			if (!DmsEmit(c, cmd->form == DMS_FORM_COPS ? numArgs / 3 : numArgs))
				return 0;
			// fall through
		case DMS_FORM_TRAIL:
			for (i = 0; i < numArgs; i++)
			{
				if (!DmsParseValue(c, &args[i], 'i', &value))
					return 0;

				if (cmd->form == DMS_FORM_TRAIL && value == DMS_LIST_END_WORD)
					return DmsError(c, "0x7FFFFFFF ends the list, it cannot be a point", NULL);

				if (!DmsEmit(c, value))
					return 0;
			}

			return cmd->form != DMS_FORM_TRAIL || DmsEmit(c, DMS_LIST_END_WORD);

		default:
			if (numArgs != (int)strlen(cmd->kinds))
			{
				printError("%s:%d: %s takes %d arguments, not %d\n", c->name, c->line, cmd->name,
					(int)strlen(cmd->kinds), numArgs);
				return 0;
			}

			for (i = 0; i < numArgs; i++)
			{
				if (cmd->kinds[i] == 't')
				{
					if (!args[i].quoted)
						return DmsError(c, "a text in quotes belongs here, not", args[i].text);

					if (!DmsEmitText(c, &args[i]))
						return 0;
				}
				else if (!DmsParseValue(c, &args[i], cmd->kinds[i], &value) || !DmsEmit(c, value))
				{
					return 0;
				}
			}

			return 1;
	}
}

// [A]
// Compiles a .dms text into the command stream at script (size bytes at most).
// Returns the bytes written, or -1 with the error in the log.
int CompileMissionText(const char *source, const char *name, char *script, int size)
{
	DMS_COMPILER *c;
	const char *p = source;
	const char *eol;
	int line = 0;
	int comma = 0;
	int result;

	c = (DMS_COMPILER *)malloc(sizeof(DMS_COMPILER));
	if (c == NULL)
		return -1;

	c->name = name;
	c->script = script;
	c->size = size;
	c->pos = 0;
	c->numTokens = 0;
	c->poolUsed = 0;
	result = 0;

	while (*p || comma)
	{
		line++;
		eol = p;
		while (*eol && *eol != '\n')
			eol++;

		if (!comma)
			c->line = line;

		if (!DmsTokenizeLine(c, p, eol, &comma))
		{
			result = -1;
			break;
		}

		p = *eol ? eol + 1 : eol;

		if (comma && *p)
			continue;

		comma = 0;
		if (c->numTokens != 0 && !DmsCompileCommand(c))
		{
			result = -1;
			break;
		}

		c->numTokens = 0;
		c->poolUsed = 0;
	}

	if (result == 0)
		result = c->pos;

	free(c);
	return result;
}

// [A]
// Compiles MISSIONS\mission<n>.dms of the data folder into script. Returns the bytes of the
// stream, -1 when there is no such file, -2 when it does not compile (the error is in the log).
int LoadMissionText(int missionnum, char *script, int size)
{
	char namebuffer[128];
	char *source;
	FILE *fp;
	long fileSize;
	int result;

	sprintf(namebuffer, "%s" DMS_TEXT_FILE, gDataFolder, missionnum);
	FS_FixPathSlashes(namebuffer);

	fp = fopen(namebuffer, "rb");
	if (fp == NULL)
		return -1;

	fseek(fp, 0, SEEK_END);
	fileSize = ftell(fp);
	fseek(fp, 0, SEEK_SET);

	source = (char *)malloc(fileSize + 1);
	if (source == NULL)
	{
		fclose(fp);
		return -2;
	}

	fileSize = (long)fread(source, 1, fileSize, fp);
	source[fileSize] = 0;
	fclose(fp);

	result = CompileMissionText(source, namebuffer, script, size);
	free(source);

	if (result < 0)
		return -2;

	printInfo("LoadMission: %s, %d bytes\n", namebuffer, result);
	return result;
}
