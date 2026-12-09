#!/usr/bin/env python3
"""Driver 1 PSX mission scripts: MISSION.BLK <-> text .dms.

MISSION.BLK is a table of int offsets (one per script, plus the end of the file) followed by the
scripts. A script is a stream of 32-bit little-endian words: a command id, then its arguments.
The command sizes and the special cases follow DmsCommandSize / GetNextMissionCommand in
psx-pc/mission/dms.c; the command meanings follow ExecuteMissionScript and
CompileMissionCommand there. Names follow the PC scripts (game6.4g/MScript.c) where the id and
the meaning are the same; the PSX-only commands are named from how the PSX game uses them.

Usage:
  dmstool.py decompile MISSION.BLK OUTDIR [--annotate]   one missionN.dms per script
  dmstool.py compile FILE.dms OUT.bin                     one script -> its command stream
  dmstool.py compile DIR OUT.BLK                          missionN.dms of every script -> MISSION.BLK
  dmstool.py roundtrip MISSION.BLK                        decompile + compile, byte compare
  dmstool.py query MISSION.BLK|DIR [TAG ...]              list missions, filtered by tags

Query tags (all must match, '!' negates): a level (miami, frisco, la, newyork, ...), rain, snow,
dry, night, dusk, dawn, day, timer (counts up), countdown, timed (either), cops, nocops, chase,
crates, trail, cutscene, fog, training, or text=WORD (a word of any text of the script).
Example: dmstool.py query MISSION.BLK night rain !timed
"""

import os
import re
import struct
import sys

# ---- the format, as dms.c reads it -------------------------------------------------------------

# MissionLookup: missions up to `last` are at script index end - (last - mission).
MISSION_LOOKUP = [(44, 43), (64, 55), (73, 59), (87, 67), (97, 75), (103, 79),
                  (117, 87), (127, 95), (139, 105), (158, 113), (174, 118), (183, 122)]

# DmsCommandSize: bytes; <= 0 is a variable size (GetNextMissionCommand) or not walkable.
COMMAND_SIZE = [
    0, 4, -8, 8, 28, 0, 0, 4, 4, 8, 4, 4, 8, 8, 8, 8, 12, 12, 0, 12,
    -8, 4, -12, 0, 8, 16, 4, 4, 4, 4, 4, 4, 0, 40, 8, 8, 4, 4, 8, 4,
    4, 8, 0, 0, 0, 0, 0, 0, 4, 4, 4, 8, 8, 8, 28, 4, 4, 8, 4, 8,
    8, 4, 0, 4, 8, 8, 4, 8, 8, 20, -12, 24, 0, 0, 8, 0, 0, 4, 4, 0,
    32, 0, 24, 12, 8, 16, -4, 4, 4, 4, 4, 4, 12, 16, -4, 20, 12, 12,
    16, 4, 4, 4, 4, 16, -8, 8, 8, 4, 8, 16, 8, 8, 16, 12, 8]

LIST_END = 0x7FFFFFFF            # DMS_LIST_END, ends the LoadTrail list
TIME_SECOND = 0x4000             # MISSION_TIME_SECOND
SCRIPT_SIZE = 3072               # DMS_SCRIPT_SIZE, the bytes SetupMissionMalloc keeps for a script

# LevelFiles (psx-pc/game/system.c), by GameLevel
LEVELS = ['MIAMI', 'FRISCO', 'IVIEW', 'LA', 'FLAT', 'NEWYORK', 'TRAIN', 'CREDITS']

# DmsVars (psx-pc/mission/dms.c) by index: (name, is_text). The names of 0-31 are the PC names
# (same index, same variable); the PSX table differs from 32 on, those are named after the
# variable the PSX entry points at.
VARS = [
    ('EVENTSCRIPT', 1), ('COP_AGGRESSION', 0), ('NUM_CHECKPOINTS', 0), ('OBJECTIVE', 0),
    ('CHECKPOINT_INDEX', 0), ('FAILEDMESSAGE', 1), ('MAX_COPS', 0), ('WINDOWMESSAGE', 1),
    ('USEBADGUYMODEL', 0), ('USECOPMODEL', 0), ('MAXPLAYERDAMAGE', 0), ('MISSIONID', 0),
    ('DAMAGESCALE', 0), ('NEEDTOLOSETAIL', 0), ('DEBUGINFO', 0), ('COP_RESPAWN', 0),
    ('MAXSCARERESULT', 0), ('CHASEFILENAME', 1), ('DODGYCAR', 0), ('MUSTBEHIDDEN', 0),
    ('LOSETAILMESSAGE', 1), ('SMASHEDMESSAGE', 1), ('OUTOFRANGEMESSAGE', 1),
    ('CARGOTAWAYMESSAGE', 1), ('SMASHEDSOUND', 0), ('OUTOFRANGESOUND', 0), ('GOTAWAYSOUND', 0),
    ('WINDOWSOUND', 0), ('LOSETAILSOUND', 0), ('TARGETDAMAGE', 0), ('CHASEHQMODE', 0),
    ('CHASEMODEHITS', 0),
    ('MAXSPEEDENABLE', 0), ('MAXSPEED', 0), ('VAR34', 0), ('SHOWALLTARGETS', 0),
    ('MAXSPEEDMESSAGE', 1), ('EVENTTRIGGER', 0), ('TARGETTIMEOUT', 0), ('DOINTERVIEW', 0),
    ('DOTRAINING', 0), ('TARGETMODE', 0), ('COPS_SPEEDSCALE', 0), ('COPS_POWERSCALE', 0),
    ('COPS_BATTERPLAYER', 0), ('MULTIPLECOMMANDS', 0), ('MINIMUMCOPS', 0),
    ('COPS_AUTOPOWERSCALE', 0), ('COPS_AUTOSPEEDSCALE', 0), ('COPS_AUTORESPAWNSCALE', 0),
    ('ROADBLOCKRESPAWN', 0), ('COPS_AUTOBATTERTRIGGER', 0), ('SHOWMISSIONTARGET', 0),
    ('COPS_IMMORTAL', 0), ('PURSUITFELONYSCALE', 0), ('TOTAL', 0), ('DAMAGEBARACTIVE', 0),
    ('ROADBLOCKTRIGGER', 0), ('COUNT', 0), ('SPEECHFLAGS', 0), ('SPEECHDELAY', 0),
    ('SPEECHDELAYRANGE', 0), ('NUMLAPS', 0), ('LAPCOUNT', 0), ('CHASEHITDELAYEDMESSAGE', 1),
    ('CHASEHITMESSAGE', 1), ('FELONYBARACTIVE', 0), ('DO_PUPPY_DOG_COP', 0),
    ('COPS_CUTOFFPOWERSCALE', 0), ('MISSIONSFXON', 0), ('MISSIONSFXPITCH', 0), ('VAR71', 0),
    ('TARGETCARID', 0)]

# DMS_COM_97 car argument
POSITIONS = {-2: 'TargetCar', -1: 'Event'}

# Argument kinds: i int, v variable, l level, p car or position, s mission time, t text.
# A mission time is 18.14 fixed point seconds (MISSION_TIME_SECOND); whole seconds are written Ns.
# Variable forms: 'set', 'list3' (count + triples), 'list' (count + words), 'trail' (words up to
# LIST_END). (id, name, kinds or form, argument names for --annotate)
COMMANDS = [
    (0x01, 'MissionEnd', '', ''),
    (0x02, 'Set', 'set', 'variable, value'),
    (0x04, 'PlaySound', 'iiiiii', 'sound, bank, sample, volume, pitch, delay'),
    (0x07, 'WaitForObjectiveComplete', '', ''),
    (0x08, 'TimePlayer', '', ''),
    (0x09, 'Countdown', 's', 'time'),
    (0x0A, 'StopPlayer', '', ''),
    (0x0B, 'ReleasePlayer', '', ''),
    (0x0C, 'Increase', 'v', 'variable'),
    (0x0E, 'Decrease', 'v', 'variable'),
    (0x10, 'Add', 'vi', 'variable, value'),
    (0x11, 'Sub', 'vi', 'variable, value'),
    (0x13, 'SetPlayerPosition', 'ii', 'x, z'),
    (0x14, 'SpawnCops', 'list3', 'direction, x, z per cop'),
    (0x16, 'InformPlayer', 'it', 'frames, text'),
    (0x18, 'Wait', 'i', 'seconds'),
    (0x19, 'SetTarget', 'iii', 'radius, x, z (target 0)'),
    (0x1A, 'EnableTarget', '', ''),
    (0x1B, 'DisableTarget', '', ''),
    (0x1C, 'StopTimer', '', ''),
    (0x1D, 'ContinueTimer', '', ''),
    (0x1E, 'Raining', '', ''),
    (0x1F, 'Night', '', ''),
    (0x21, 'Play3DSound', 'iiiiiiiii', 'sound, bank, sample, volume, pitch, delay, x, y, z'),
    (0x22, 'LoadMap', 'l', 'level'),
    (0x23, 'MissionWindow', 's', 'time'),
    (0x24, 'EnableWindow', '', ''),
    (0x25, 'DisableWindow', '', ''),
    (0x26, 'SetMaximumCops', 'i', 'count'),
    (0x27, 'Dusk', '', ''),
    (0x28, 'Dawn', '', ''),
    (0x30, 'NoLensFlare', '', ''),                        # not run by the PSX game
    (0x31, 'Cops_off', '', ''),
    (0x32, 'Cops_on', '', ''),
    (0x33, 'SetFailedSound', 'i', 'sound'),               # not run by the PSX game
    (0x34, 'SetPlayerYRotation', 'i', 'angle'),
    (0x35, 'ForceFelonyRating', 'i', 'level'),
    (0x36, 'AddCivCar', 'iiiiii', 'car, model, palette, direction, x, z'),
    (0x37, 'EnablePlayerDamage', '', ''),
    (0x38, 'DisablePlayerDamage', '', ''),
    (0x3A, 'KillTimer', '', ''),
    (0x3B, 'AddToTimer', 's', 'time'),
    (0x3C, 'SubFromTimer', 's', 'time'),
    (0x3D, 'RandomChase', '', ''),
    (0x3F, 'Crates', '', ''),
    (0x40, 'PlayerCarType', 'i', 'model'),
    (0x41, 'PlayerCarDamage', 'i', 'damage per zone'),
    (0x42, 'Snowing', '', ''),
    (0x43, 'SetLeadCarModel', 'i', 'model'),
    (0x44, 'SetLeadCarPalette', 'i', 'palette'),          # not run by the PSX game
    (0x45, 'AddTarget', 'iiii', 'target, radius, x, z'),
    (0x46, 'TargetText', 'iit', 'target, field_14, text'),
    (0x47, 'TargetArrow', 'iiiii', 'target, arrow height, offset x, y, z'),
    (0x4A, 'MCS_SetNumActors', 'i', 'count'),
    (0x4D, 'MCS_Activate', '', ''),
    (0x4E, 'MCS_WaitForScene', '', ''),
    (0x50, 'MCS_Actor', 'iiiiiii', 'actor, x, z, speed, type, palette, flags'),
    (0x52, 'MCS_CameraPath', 'iiiii', 'point, x, y, z, mode'),
    (0x53, 'MCS_Camera', 'ii', 'camera, flags'),
    (0x54, 'Foggy', 'i', 'fog'),
    (0x55, 'AddZone', 'iii', 'radius, x, z'),
    (0x56, 'LoadTrail', 'trail', 'x, z, ...'),
    (0x57, 'WaitForEvent', '', ''),
    (0x58, 'StorePlayer', '', ''),
    (0x59, 'RestorePlayer', '', ''),
    (0x5A, 'DisableTargetPulse', '', ''),
    (0x5B, 'EnableTargetPulse', '', ''),
    (0x5C, 'SetOuterRadius', 'ii', 'target, radius'),
    (0x5D, 'MCS_LookOffset', 'iii', 'x, y, z'),
    (0x5E, 'StatusText', 't', 'text'),
    (0x5F, 'CopTriggers', 'iiii', 'trigger 0, 1, 2, 3'),
    (0x60, 'SetTargetFlags', 'ii', 'target, flags'),
    (0x61, 'SetTargetCar', 'ip', 'target, car (index, TargetCar or Event)'),
    (0x62, 'SetGarageDoor', 'iii', 'x, y, z'),
    (0x63, 'RestartScript', '', ''),
    (0x64, 'GotoStart', '', ''),
    (0x65, 'RecordUpdate', '', ''),
    (0x66, 'WaitForTargetCar', '', ''),
    (0x67, 'Speech', 'iii', 'sound, delay, sample'),
    (0x68, 'SpeechList', 'list', 'samples'),
    (0x69, 'Label', 'i', 'label'),
    (0x6A, 'Goto', 'i', 'label'),
    (0x6B, 'LapTime', '', ''),
    (0x6C, 'Flyby', 'i', 'fly-by'),
    (0x6D, 'IfEqual', 'vvi', 'variable, variable, label'),
    (0x6E, 'SetTrainingLesson', 'i', 'lesson'),
    (0x6F, 'MCS_LookTarget', 'i', 'look target'),
    (0x70, 'DopplerPosition', 'iii', 'x, y, z'),
    (0x71, 'StoreCar', 'ii', 'slot, car'),
    (0x72, 'RecreateCar', 'i', 'slot'),
]

BY_ID = {c[0]: c for c in COMMANDS}
BY_NAME = {c[1].upper(): c for c in COMMANDS}
VAR_BY_NAME = {name: i for i, (name, _) in enumerate(VARS)}
LEVEL_BY_NAME = {name: i for i, name in enumerate(LEVELS)}
POS_BY_NAME = {name.upper(): v for v, name in POSITIONS.items()}

# The ids without a name (not in MISSION.BLK) are written Com<id> with plain int arguments;
# the size table says how many.
for _id, _size in enumerate(COMMAND_SIZE):
    if _id not in BY_ID and _size > 0:
        _c = (_id, 'Com%d' % _id, 'i' * (_size // 4 - 1), '')
        BY_ID[_id] = _c
        BY_NAME[_c[1].upper()] = _c


class DmsError(Exception):
    pass


def mission_to_index(mission):
    for last, end in MISSION_LOOKUP:
        if last >= mission:
            return end - (last - mission)
    return None


def index_to_mission():
    """The mission number of every script index: the one MissionLookup entry that covers it."""
    result = {}
    prev_end = -1
    for last, end in MISSION_LOOKUP:
        for idx in range(prev_end + 1, end + 1):
            result[idx] = last - (end - idx)
        prev_end = end
    return result


def read_blk(path):
    with open(path, 'rb') as f:
        data = f.read()
    first = struct.unpack_from('<i', data, 0)[0]
    count = first // 4
    offsets = struct.unpack_from('<%di' % count, data, 0)
    if offsets[-1] != len(data):
        raise DmsError('%s: the last offset %d is not the file size %d' % (path, offsets[-1], len(data)))
    return [data[offsets[i]:offsets[i + 1]] for i in range(count - 1)]


def write_blk(scripts):
    header = 4 * (len(scripts) + 1)
    offsets = [header]
    for s in scripts:
        offsets.append(offsets[-1] + len(s))
    return struct.pack('<%di' % len(offsets), *offsets) + b''.join(scripts)


# ---- texts --------------------------------------------------------------------------------------

def text_bytes(payload):
    """The .dms form of a text payload: the text up to its NUL when the payload is the text, a
    NUL and zeros up to a word; else the whole payload (ending in NUL, a whole number of words)."""
    core = payload.split(b'\0', 1)[0]
    if pad_text(core) == payload:
        return core
    return payload


def pad_text(raw):
    if len(raw) % 4 == 0 and raw.endswith(b'\0'):
        return raw
    raw += b'\0'
    return raw + b'\0' * (-len(raw) % 4)


def quote(raw):
    out = []
    for b in raw:
        c = chr(b)
        if c == '"' or c == '\\':
            out.append('\\' + c)
        elif b == 0:
            out.append('\\0')
        elif 0x20 <= b < 0x7F:
            out.append(c)
        else:
            out.append('\\x%02X' % b)
    return '"' + ''.join(out) + '"'


def unquote(token):
    body = token[1:-1]
    out = bytearray()
    i = 0
    while i < len(body):
        c = body[i]
        if c == '\\':
            n = body[i + 1]
            if n == '0':
                out.append(0)
                i += 2
            elif n == 'x':
                out.append(int(body[i + 2:i + 4], 16))
                i += 4
            elif n == 'n':
                out.append(10)
                i += 2
            else:
                out.append(ord(n))
                i += 2
        else:
            out.append(ord(c) & 0xFF)
            i += 1
    return bytes(out)


# ---- decompiler ---------------------------------------------------------------------------------

def walk(script):
    """Yields (offset in words, id, argument words, text payload or None) for each command."""
    n = len(script) // 4
    words = struct.unpack('<%di' % n, script[:n * 4])
    if len(script) % 4:
        raise DmsError('the script is not a whole number of words')
    i = 0
    while i < n:
        cid = words[i]
        if cid < 0 or cid >= len(COMMAND_SIZE):
            raise DmsError('word %d: no command %d' % (i, cid))
        size = COMMAND_SIZE[cid]
        text = None
        if size > 0:
            nxt = i + size // 4
            args = list(words[i + 1:nxt])
        elif cid == 0x02:
            var = words[i + 1]
            if 0 <= var < len(VARS) and VARS[var][1]:
                length = words[i + 2]
                nxt = i + 3 + (length + 3) // 4
                args = [var]
                text = script[(i + 3) * 4:(i + 3) * 4 + length]
            else:
                nxt = i + 3
                args = [var, words[i + 2]]
        elif cid == 0x14:
            nxt = i + 2 + 3 * words[i + 1]
            args = list(words[i + 2:nxt])
        elif cid == 0x16:
            length = words[i + 2]
            nxt = i + 3 + (length + 3) // 4
            args = [words[i + 1]]
            text = script[(i + 3) * 4:(i + 3) * 4 + length]
        elif cid == 0x46:
            length = words[i + 3]
            nxt = i + 4 + (length + 3) // 4
            args = [words[i + 1], words[i + 2]]
            text = script[(i + 4) * 4:(i + 4) * 4 + length]
        elif cid == 0x56:
            j = i + 1
            while j < n and words[j] != LIST_END:
                j += 1
            if j >= n:
                raise DmsError('word %d: LoadTrail list has no end' % i)
            nxt = j + 1
            args = list(words[i + 1:j])
        elif cid == 0x5E:
            length = words[i + 1]
            nxt = i + 2 + (length + 3) // 4
            args = []
            text = script[(i + 2) * 4:(i + 2) * 4 + length]
        elif cid == 0x68:
            nxt = i + 2 + words[i + 1]
            args = list(words[i + 2:nxt])
        else:
            raise DmsError('word %d: command %d has no size' % (i, cid))
        if nxt > n:
            raise DmsError('word %d: command %d runs past the end' % (i, cid))
        if text is not None and (len(text) % 4 or not text.endswith(b'\0')):
            raise DmsError('word %d: text length %d is not whole words ending in NUL' % (i, len(text)))
        yield i, cid, args, text
        i = nxt


def format_arg(kind, value):
    if kind == 'v' and 0 <= value < len(VARS):
        return VARS[value][0]
    if kind == 'l' and 0 <= value < len(LEVELS):
        return LEVELS[value]
    if kind == 'p' and value in POSITIONS:
        return POSITIONS[value]
    if kind == 's' and value % TIME_SECOND == 0:
        return '%ds' % (value // TIME_SECOND)
    return str(value)


def decompile_script(script, header=(), annotate=False):
    lines = ['// ' + h for h in header]
    for _, cid, args, text in walk(script):
        cmd = BY_ID[cid]
        name, kinds = cmd[1], cmd[2]
        if kinds == 'set':
            parts = [VARS[args[0]][0] if 0 <= args[0] < len(VARS) else str(args[0])]
            parts.append(quote(text_bytes(text)) if text is not None else str(args[1]))
        elif kinds in ('list3', 'list', 'trail'):
            parts = [str(a) for a in args]
            # a long list goes on in the next lines: one cop, or four trail points per line
            per_line = {'list3': 3, 'trail': 8}.get(kinds)
            if per_line and len(parts) > per_line:
                parts = [', '.join(parts[i:i + per_line]) for i in range(0, len(parts), per_line)]
                lines.append(name + ' ' + (',\n' + ' ' * (len(name) + 1)).join(parts)
                             + ('\t// ' + cmd[3] if annotate and cmd[3] else ''))
                continue
        else:
            parts = [format_arg(k, a) for k, a in zip(kinds.replace('t', ''), args)]
            if text is not None:
                parts.append(quote(text_bytes(text)))
        if kinds == 'set':
            line = '%s %s %s' % (name, parts[0], parts[1])
        else:
            line = name + (' ' + ', '.join(parts) if parts else '')
        if annotate and cmd[3]:
            line += '\t// ' + cmd[3]
        lines.append(line)
    return '\n'.join(lines) + '\n'


def describe(idx, mission):
    return ['Driver 1 PSX mission script, MISSION.BLK script %d, mission %d' % (idx, mission),
            'Written by dmstool.py; dmstool.py compile turns it back into the command stream.']


def cmd_decompile(argv):
    annotate = '--annotate' in argv
    argv = [a for a in argv if a != '--annotate']
    blk, outdir = argv
    scripts = read_blk(blk)
    missions = index_to_mission()
    os.makedirs(outdir, exist_ok=True)
    for idx, s in enumerate(scripts):
        text = decompile_script(s, describe(idx, missions[idx]), annotate)
        with open(os.path.join(outdir, 'mission%d.dms' % missions[idx]), 'w', newline='\n') as f:
            f.write(text)
    print('%d scripts written to %s' % (len(scripts), outdir))


# ---- compiler -----------------------------------------------------------------------------------

TOKEN = re.compile(r'\s*(?:("(?:[^"\\]|\\.)*")|([^\s,"]+))\s*,?')


def tokenize(line, where):
    """The tokens of a line, and whether it ends with a comma (the command goes on in the next
    line). Comments: '//' outside a text, or a line starting with '#'."""
    if line.lstrip().startswith('#'):
        return [], False
    tokens = []
    comma = False
    pos = 0
    while pos < len(line):
        if line.startswith('//', pos) or not line[pos:].strip():
            break
        m = TOKEN.match(line, pos)
        if not m or m.end() == pos:
            raise DmsError('%s: cannot read "%s"' % (where, line[pos:].strip()))
        tok = m.group(1) or m.group(2)
        if m.group(2) and '//' in tok:
            tok = tok[:tok.index('//')]
            if tok:
                tokens.append(tok)
                comma = False
            break
        tokens.append(tok)
        comma = m.group(0).rstrip().endswith(',')
        pos = m.end()
    return tokens, comma


def parse_int(token, kind, where):
    up = token.upper()
    if kind == 'v' and up in VAR_BY_NAME:
        return VAR_BY_NAME[up]
    if kind == 'l' and up in LEVEL_BY_NAME:
        return LEVEL_BY_NAME[up]
    if kind == 'p' and up in POS_BY_NAME:
        return POS_BY_NAME[up]
    if kind == 's' and re.fullmatch(r'-?\d+S', up):
        return int(up[:-1]) * TIME_SECOND
    try:
        value = int(token, 0)
    except ValueError:
        raise DmsError('%s: "%s" is not a number%s' % (where, token, {
            'v': ' or a variable', 'l': ' or a level', 'p': ' or a car'}.get(kind, '')))
    if not -0x80000000 <= value <= 0xFFFFFFFF:
        raise DmsError('%s: %s does not fit in a word' % (where, token))
    return value - 0x100000000 if value > 0x7FFFFFFF else value


def is_text(token):
    return token.startswith('"')


def compile_script(source, name='<dms>'):
    out = bytearray()

    def emit(*values):
        out.extend(struct.pack('<%di' % len(values), *values))

    source_lines = source.splitlines()
    pending = []
    for lineno, line in enumerate(source_lines + [''], 1):
        if not pending:
            where = '%s:%d' % (name, lineno)
        tokens, comma = tokenize(line, '%s:%d' % (name, lineno))
        tokens = pending + tokens
        if comma and lineno <= len(source_lines):
            pending = tokens
            continue
        pending = []
        if not tokens:
            continue
        cmd = BY_NAME.get(tokens[0].upper())
        if cmd is None:
            raise DmsError('%s: no command "%s"' % (where, tokens[0]))
        cid, kinds, args = cmd[0], cmd[2], tokens[1:]
        if kinds == 'set':
            if len(args) != 2:
                raise DmsError('%s: Set takes a variable and a value' % where)
            var = parse_int(args[0], 'v', where)
            if 0 <= var < len(VARS) and VARS[var][1]:
                if not is_text(args[1]):
                    raise DmsError('%s: %s is a text variable' % (where, VARS[var][0]))
                payload = pad_text(unquote(args[1]))
                emit(cid, var, len(payload))
                out.extend(payload)
            else:
                if is_text(args[1]):
                    raise DmsError('%s: %s is not a text variable' % (where, args[0]))
                emit(cid, var, parse_int(args[1], 'i', where))
        elif kinds in ('list3', 'list', 'trail'):
            values = [parse_int(a, 'i', where) for a in args]
            if kinds == 'list3':
                if len(values) % 3:
                    raise DmsError('%s: SpawnCops takes direction, x, z per cop' % where)
                emit(cid, len(values) // 3, *values)
            elif kinds == 'list':
                emit(cid, len(values), *values)
            else:
                if LIST_END in values:
                    raise DmsError('%s: %d ends the list' % (where, LIST_END))
                emit(cid, *values)
                emit(LIST_END)
        else:
            if len(args) != len(kinds):
                raise DmsError('%s: %s takes %d arguments (%s), not %d' % (
                    where, cmd[1], len(kinds), cmd[3] or 'none', len(args)))
            values = []
            payload = None
            for k, a in zip(kinds, args):
                if k == 't':
                    if not is_text(a):
                        raise DmsError('%s: %s needs a text in quotes' % (where, cmd[1]))
                    payload = pad_text(unquote(a))
                else:
                    if is_text(a):
                        raise DmsError('%s: %s is not a text argument' % (where, a))
                    values.append(parse_int(a, k, where))
            if payload is not None:
                emit(cid, *values, len(payload))
                out.extend(payload)
            else:
                emit(cid, *values)
    if len(out) > SCRIPT_SIZE:
        print('warning: %s: %d bytes, the game keeps %d for a script' % (name, len(out), SCRIPT_SIZE),
              file=sys.stderr)
    return bytes(out)


def read_text(path):
    with open(path, encoding='latin-1') as f:
        return f.read()


def compile_dir(directory, count):
    missions = index_to_mission()
    scripts = []
    for idx in range(count):
        path = os.path.join(directory, 'mission%d.dms' % missions[idx])
        if not os.path.exists(path):
            raise DmsError('%s is missing (script %d)' % (path, idx))
        scripts.append(compile_script(read_text(path), path))
    return scripts


def cmd_compile(argv):
    src, out = argv
    if os.path.isdir(src):
        data = write_blk(compile_dir(src, len(index_to_mission())))
    else:
        data = compile_script(read_text(src), src)
    with open(out, 'wb') as f:
        f.write(data)
    print('%s: %d bytes' % (out, len(data)))


def cmd_roundtrip(argv):
    blk = argv[0]
    with open(blk, 'rb') as f:
        original = f.read()
    scripts = read_blk(blk)
    missions = index_to_mission()
    bad = 0
    rebuilt = []
    for idx, s in enumerate(scripts):
        for annotate in (False, True):
            text = decompile_script(s, describe(idx, missions[idx]), annotate)
            back = compile_script(text, 'mission%d.dms' % missions[idx])
            if back != s:
                bad += 1
                first = next((i for i in range(min(len(s), len(back))) if s[i] != back[i]),
                             min(len(s), len(back)))
                print('script %d (mission %d, annotate %s): differs at byte %d (%d vs %d bytes)' % (
                    idx, missions[idx], annotate, first, len(back), len(s)))
        rebuilt.append(back)
    whole = write_blk(rebuilt)
    print('%d scripts, %d differ; MISSION.BLK rebuilt %s (%d bytes)' % (
        len(scripts), bad, 'byte-identical' if whole == original else 'DIFFERENT', len(whole)))
    return 0 if bad == 0 and whole == original else 1


# ---- query --------------------------------------------------------------------------------------

def mission_info(script):
    info = {'level': None, 'tags': set(), 'texts': [], 'countdown': None, 'title': None}
    tags = info['tags']
    for _, cid, args, text in walk(script):
        if text is not None:
            info['texts'].append(text.split(b'\0', 1)[0].decode('latin-1'))
            if cid == 0x16 and info['title'] is None:
                info['title'] = info['texts'][-1]
        if cid == 0x22:
            info['level'] = args[0]
        elif cid == 0x1E:
            tags.add('rain')
        elif cid == 0x42:
            tags.add('snow')
        elif cid == 0x1F:
            tags.add('night')
        elif cid == 0x27:
            tags.add('dusk')
        elif cid == 0x28:
            tags.add('dawn')
        elif cid == 0x08:
            tags.add('timer')
        elif cid == 0x09:
            tags.add('countdown')
            if info['countdown'] is None:
                info['countdown'] = args[0]
        elif cid in (0x32, 0x14, 0x35):
            tags.add('cops')
        elif cid in (0x3D, 0x43):
            tags.add('chase')
        elif cid == 0x3F:
            tags.add('crates')
        elif cid == 0x56:
            tags.add('trail')
        elif cid == 0x4D:
            tags.add('cutscene')
        elif cid == 0x54:
            tags.add('fog')
        elif cid == 0x6E:
            tags.add('training')
    if not tags & {'rain', 'snow'}:
        tags.add('dry')
    if not tags & {'night', 'dusk', 'dawn'}:
        tags.add('day')
    if tags & {'timer', 'countdown'}:
        tags.add('timed')
    if 'cops' not in tags:
        tags.add('nocops')
    if info['level'] is not None and 0 <= info['level'] < len(LEVELS):
        tags.add(LEVELS[info['level']].lower())
    return info


def matches(info, terms):
    words = set()
    for t in info['texts']:
        words.update(w.lower() for w in re.findall(r"[A-Za-z0-9']+", t))
    for term in terms:
        neg = term.startswith('!')
        term = term.lstrip('!').lower()
        if term.startswith('text='):
            hit = term[5:] in words or any(term[5:] in t.lower() for t in info['texts'])
        else:
            hit = term in info['tags']
        if hit == neg:
            return False
    return True


def cmd_query(argv):
    src, terms = argv[0], argv[1:]
    missions = index_to_mission()
    if os.path.isdir(src):
        scripts = compile_dir(src, len(missions))
    else:
        scripts = read_blk(src)
    shown = 0
    print('%-7s %-6s %-8s %-6s %-5s %-10s %-5s %s' % (
        'mission', 'script', 'level', 'time', 'sky', 'timer', 'cops', 'first message'))
    for idx, s in enumerate(scripts):
        info = mission_info(s)
        if not matches(info, terms):
            continue
        tags = info['tags']
        level = info['level']
        level = LEVELS[level] if level is not None and 0 <= level < len(LEVELS) else str(level)
        time = next((t for t in ('dawn', 'dusk', 'night') if t in tags), 'day')
        sky = 'snow' if 'snow' in tags else 'rain' if 'rain' in tags else '-'
        if 'countdown' in tags:
            t = info['countdown'] // TIME_SECOND
            timer = 'down %d:%02d' % (t // 60, t % 60)
        elif 'timer' in tags:
            timer = 'up'
        else:
            timer = '-'
        extra = ' '.join(sorted(tags & {'chase', 'crates', 'trail', 'cutscene', 'fog', 'training'}))
        title = info['title'] or ''
        print('%-7d %-6d %-8s %-6s %-5s %-10s %-5s %s%s' % (
            missions[idx], idx, level, time, sky, timer, 'yes' if 'cops' in tags else '-', title,
            '  [%s]' % extra if extra else ''))
        shown += 1
    print('%d of %d missions' % (shown, len(scripts)))


def main(argv):
    if len(argv) < 2 or argv[1] not in ('decompile', 'compile', 'roundtrip', 'query'):
        print(__doc__)
        return 2
    try:
        return {'decompile': cmd_decompile, 'compile': cmd_compile, 'roundtrip': cmd_roundtrip,
                'query': cmd_query}[argv[1]](argv[2:]) or 0
    except DmsError as e:
        print('error: %s' % e, file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main(sys.argv))
