# Driver 1 PSX port (`src_rebuild/psx`)

Rules for the PlayStation reconstruction built with PsyCross (`src_rebuild/premake5_psx.lua`).
The IDB `Driver/SLUS_00842.i64` is the source of truth; REDRIVER2
(`D:\Projects\OpenDriver2\ReDriver2\code\src_rebuild`) is the model for structure and names.

## IDB and generated files

The IDB may be edited (types, prototypes, names, locals) when the user asks; it is never saved by
the agent. A wrong type or prototype is fixed **in the IDB** and the C side regenerated, not patched
by hand.

| File | Generator | Contents |
|---|---|---|
| `dr_types.h` | `psx/tools/gen_types.py` | the IDB local types shared by several modules (or not used yet), except the SDK ones and the Driver 2 only ones (`psx/tools/d2_types.txt`), with size checks |
| `<dir>/<file>.h`, `dr_game.h` | `psx/tools/gen_headers.py` | prototypes of the functions a file defines (by its `[0xADDR]` marks) and externs of the IDB data it defines |

- Regenerate everything with `sh psx/tools/regen.sh` (run it twice when new data pointers appear).
- Generated parts are not edited by hand. A module header may carry hand-written declarations only
  between `/* ---- hand-written, kept by gen_headers.py ---- */` and `/* ---- end of hand-written ---- */`.
- Every data item is defined in its owner file (in address order, with its `/* 0xADDR */`). The
  regeneration stops when the sources use IDB data that no file defines; `psx/tools/gen_data.py`
  then writes the missing definitions (IDB type and initial value) to `psx/tools/.regen/missing_data.c`
  to move into the owner files.
- IDB names `_name` are `name` in C (IDA prints them that way). Existing `_` names stay in the IDB; no
  `_` is added; function names have none.

## Declarations

- An IDB type that only one `.c` uses is defined in that file; one that only one module uses
  (its `.c`, its header, other `.c` files) is defined in the module header. Both sit between
  `/* ---- IDB types, checked by psx/tools/check_types.py ---- */` and
  `/* ---- end of IDB types ---- */`, as `gen_types.py` prints them (forward typedefs, bodies,
  `DR_SIZE` checks); `regen.sh` leaves them out of `dr_types.h` and stops when one differs from
  the IDB. A type change is made in the IDB and copied into the block. Every other type comes from
  `dr_types.h` or the PsyQ/PsyCross headers (`RECT16`, `OTTYPE`, `POLY_*`, ...); no file-local
  copies.
- No local `extern`s or prototypes of anything a header declares (`psx/tools/strip_externs.py`
  removes them), and no `static` copy of another file's global (`psx/tools/find_statics.py`).
- `xmplay.c`/`xmplay.h` are a REDRIVER2 copy and are not edited; their types are excluded from
  `dr_types.h`.

## Primitives

PsyCross is built with `USE_EXTENDED_PRIM_POINTERS=1` and `USE_PGXP=0`, so host primitives and OT
entries are bigger than on the PlayStation. Primitive code must therefore never depend on sizes or
byte offsets:

- Primitives are typed pointers (`POLY_FT4 *`, `SPRT *`, `LINE_F2 *`, `DR_TPAGE *`, ...), never
  `char *` with byte offsets.
- Initialise with the type macro (`setPolyFT4`, `setPolyG4`, `setSprt`, `setLineF2`, ...), not
  `setlen` + `code`; add `setSemiTrans(p, 1)` / `setShadeTex(p, 1)` for the code bits.
- Fields with `setRGB0..3`, `setXY4`, `setXYWH`, `setUV4`, `setDrawTPage(p, dfe, dtd, tpage)`.
- Link with `addPrim(current->ot + n, p)`; never the `& 0xFFFFFF` tag arithmetic.
- Advance with `current->primptr += sizeof(POLY_FT4)`. A layout quirk of the original (e.g. 40
  bytes reserved for a 20-byte `SPRT`) is kept in `sizeof` terms with a `// NOTE:`.
- `ClearOTagR`/`DrawOTag` take `(u_long *)` casts of the `OTTYPE *`.
- Hex-Rays prints stores through a `char *` base as `*(p - 13)` where the index is in units of the
  stored type: decode the offsets before trusting them.

### Decompiling drawing code

Hex-Rays output for primitive code is usually wrong in detail: shifted byte offsets, a wrong
pointer type (`POLY_FT4 *` used for a `POLY_G4`), colours written into UV fields, a missing
`primptr` advance. Work from the disassembly (`psx/tools/disrange.py LO=.. HI=..`) and rebuild the packet:

1. **Find the packet base.** `lw rP, 0(current)` is `primptr`; any `addiu rX, rP, N` is a second
   packet at `primptr + N` (N = size of the packets before it). A register biased by a constant
   (`addiu a2, s0, 0x16`, then `sb -0x13(a2)`) is the base plus that constant: subtract it.
2. **Identify the primitive** by the length byte (`sb N, 3(p)`) and the code byte
   (`sb C, 7(p)`); `ori code, 2` is `setSemiTrans`, `ori code, 1` is `setShadeTex`.

   | len | code | type | PSX size | fields (byte offsets) |
   |---|---|---|---|---|
   | 4 | 0x20 | `POLY_F3` | 20 | rgb0 4, xy0 8, xy1 12, xy2 16 |
   | 5 | 0x28 | `POLY_F4` | 24 | rgb0 4, xy0 8, xy1 12, xy2 16, xy3 20 |
   | 7 | 0x24 | `POLY_FT3` | 32 | rgb0 4, xy0 8, uv0 12, clut 14, xy1 16, uv1 20, tpage 22, xy2 24, uv2 28 |
   | 9 | 0x2C | `POLY_FT4` | 40 | as FT3, then xy3 32, uv3 36 |
   | 6 | 0x30 | `POLY_G3` | 28 | rgb0 4, xy0 8, rgb1 12, xy1 16, rgb2 20, xy2 24 |
   | 8 | 0x38 | `POLY_G4` | 36 | as G3, then rgb3 28, xy3 32 |
   | 9 | 0x34 | `POLY_GT3` | 40 | rgb0 4, xy0 8, uv0 12, clut 14, rgb1 16, xy1 20, uv1 24, tpage 26, rgb2 28, xy2 32, uv2 36 |
   | 12 | 0x3C | `POLY_GT4` | 52 | as GT3, then rgb3 40, xy3 44, uv3 48 |
   | 3 | 0x40 | `LINE_F2` | 16 | rgb0 4, xy0 8, xy1 12 |
   | 4 | 0x50 | `LINE_G2` | 20 | rgb0 4, xy0 8, rgb1 12, xy1 16 |
   | 6 | 0x4C | `LINE_F4` | 28 | rgb0 4, xy0..xy3 8..20, 0x55555555 at 24 |
   | 3 | 0x60 | `TILE` | 16 | rgb0 4, xy0 8, w 12, h 14 |
   | 2 | 0x68 | `TILE_1` | 12 | rgb0 4, xy0 8 |
   | 4 | 0x64 | `SPRT` | 20 | rgb0 4, xy0 8, uv0 12, clut 14, w 16, h 18 |
   | 1 | — | `DR_TPAGE` | 8 | word `0xE1000000 \| dtd 0x200 \| dfe 0x400 \| tpage` |
   | 2 | — | `DR_MODE` | 12 | `SetDrawMode(p, dfe, dtd, tpage, tw)` |

3. **Map every store to a field** by that table; write it with the field name, never an offset.
   A one-word draw mode `0xE1000620` is `setDrawTPage(p, 1, 1, 0x20)`; bits 5-6 of the tpage are the
   semi-transparency mode (0x20 additive, 0x40 subtractive).
4. **Classify each OT link.** `lw ot, 4(db)` then `lw e, n*4(ot)`: if `e` is then dereferenced
   (`lw x, 0(e)`), the original links through the VALUE of `ot[n]` (a source bug the draw order
   depends on) and the C is `addPrimOT(db->ot, n, p)` (`driver.h`); otherwise `addPrim(db->ot + n,
   p)`. The tag arithmetic (`and 0xFFFFFF`, `and 0xFF000000`, `or`) is always `addPrim`.
   `psx/tools/otkind.py` (`LO`, `HI`) prints the kind of every link in a range.
5. **Advance `primptr` exactly where the original does**, in `sizeof` terms, including odd cases:
   - an off-screen `POLY_FT3` with all xy `-1` and only `tpage` set is a texture-page / semi-mode
     reset; keep it with a comment;
   - when the original steps less than the packet size (the next tag overlaps an unused word),
     keep the overlap with the host sizes and a `// NOTE:`;
   - an advance of `primptr` for prims that live in another buffer (`spolys`) is kept.
6. **Order matters:** `addPrim` prepends, so a draw-mode packet added after a primitive is drawn
   before it.

Stack data: Hex-Rays often splits one stack array into unrelated locals (`pos`, `point`, `nx`,
`aux[]`). Print the frame (`psx/tools/frame.py EA=..`); members 16 bytes apart passed to one call
with a count (`WorldToOverheadMapPositions(&v[0], &v[0], 3, ...)`) are one `VECTOR v[n]`.

Arithmetic: a colour or coordinate clamped after a subtraction (`skyred - 20`, `bgez` → 0) is an
`int` in the original; an `unsigned char` local makes the clamp dead code.

### GTE

The IDB comments name the macro for each GTE instruction. Translate by the registers, not by the
Hex-Rays text (which often loads the same vertex twice or reuses one depth variable):

| Instructions | Macro |
|---|---|
| `lwc2 $0, $1` ← v | `gte_ldv0(v)` |
| `lwc2 $0..$5` ← a, b, c | `gte_ldv3(a, b, c)`: the order of the `$0/$2/$4` sources |
| `ctc2 $0..$4` | `SetRotMatrix` (`gte_SetRotMatrix`) |
| `ctc2 $5..$7` | `gte_ldtr(x, y, z)` / `SetTransMatrix` |
| `cop2 0x180001` | `gte_rtps()` |
| `cop2 0x280030` | `gte_rtpt()` |
| `cop2 0x1400006` | `gte_nclip()`, read with `mfc2 $24` (`gte_stopz`) |
| `cop2 0x158002D` / `0x168002E` | `gte_avsz3()` / `gte_avsz4()`, read with `mfc2 $7` (`gte_stotz`) |
| `swc2 $12, $13, $14` | `gte_stsxy3(&a, &b, &c)`; `swc2 $14` alone is `gte_stsxy(&p)` |
| `swc2 $17, $18, $19` | `gte_stsz3(&z0, &z1, &z2)`: three separate variables |
| `swc2 $19` alone | `gte_stsz(&z)` |

- `stsxy` targets are the packet fields (`&poly->x0`), so the store offsets also tell which
  vertex goes where: check them against the table above.
- A depth average such as `(z0 + z1 + z2 + z3) >> 2` reads four distinct stack slots; keep four
  variables (`int z[4]`).
- `mult` by `0x55555556` + `mfhi` + `sra 31` / `subu` is `/ 3`.

## Memory

- The shared PSX buffers are pointers declared in `game/system.h`: `_other_buffer` (also `_OT1`),
  `_OT2`, `_primTab1`, `_primTab2`, the overlay load addresses, the heap `malloctab`, ...
  `InitMemoryMap()` sets them; on the PC the data buffers keep their PSX offsets inside one 2 MiB
  block, the OTs and prim tables are separate (`OTSIZE`, `PRIMTAB_SIZE`).
- No names for views into a buffer: write the offset, as REDRIVER2 does
  (`(u_long *)&_other_buffer[20]`).
- Code overlays are loaded with `LOAD_OVERLAY("X.BIN", x_overlay_load_addr)`; never an absolute
  address or a string as the destination.

## Files

File I/O works exactly as in REDRIVER2: with `USE_PC_FILESYSTEM` a function first tries the host
file (`gDataFolder`), then falls through to the PsyQ CD API path under `USE_CD_FILESYSTEM` (the
original D1 code). `loadsectors` reads `g_CurrentLevelFileName` on the PC (`loadsectorsPC`).

## Mission scripts (`MISSION.BLK` and `.dms`)

`MISSIONS\MISSION.BLK` holds the 123 mission scripts as binary command streams. It starts with an
int offset per script and one for the end of the file; script `i` is the bytes between offsets `i`
and `i + 1`. `LoadMission` (`mission/dms.c`) finds the script of mission `n` through
`MissionLookup`: the first entry with `last >= n`, index `end - (last - n)`. Each index belongs to
one mission number (1-44, 53-64, 70-73, 80-87, 90-97, 100-103, 110-117, 120-127, 130-139,
151-158, 170-174, 180-183); the numbers between the ranges fall back onto other scripts.

A script is 32-bit little-endian words: a command id, then its arguments. `DmsCommandSize` gives the
size in bytes; the variable ones are walked by `GetNextMissionCommand`:

| Command | Layout after the id |
|---|---|
| `Set` (0x02) | variable, value; a text variable (`DmsVars` type `DMSVAR_TEXT`): variable, length, text |
| `SpawnCops` (0x14) | count, then direction, x, z per cop |
| `InformPlayer` (0x16) | frames, length, text |
| `TargetText` (0x46) | target, `field_14`, length, text |
| `LoadTrail` (0x56) | x, z pairs up to `DMS_LIST_END` (0x7FFFFFFF) |
| `StatusText` (0x5E) | length, text |
| `SpeechList` (0x68) | count, then the samples |

A text is NUL-terminated and padded with zeros to a whole word; the length counts the padding.
Mission times (`Countdown`, `MissionWindow`, `AddToTimer`, `SubFromTimer`) are 18.14 fixed-point
seconds (`MISSION_TIME_SECOND`). The PC `.dms` scripts are not compatible: the PC and PSX ids
agree up to 68 only where both run the command, differ after it, and the PC scripts refer to PC
data.

`src_rebuild/psx/tools/dmstool.py` (Python 3) turns the scripts into text and back:

- `dmstool.py decompile MISSION.BLK DIR [--annotate]` writes `DIR\mission<n>.dms` per script: one
  command per line, arguments separated by commas, texts in quotes (C escapes), DMS variables,
  levels (`LoadMap MIAMI`) and the car of `SetTargetCar` (`TargetCar`, `Event`) by name, whole
  seconds as `80s`. A line ending with a comma goes on in the next line (long `LoadTrail` and
  `SpawnCops` lists). `--annotate` adds the argument names as comments. Comments are `//` or a
  line starting with `#`; names are not case sensitive.
- `dmstool.py compile FILE.dms OUT` compiles one script; `dmstool.py compile DIR MISSION.BLK`
  builds the whole file from `DIR\mission<n>.dms`. It checks the argument counts and the text
  variables, and warns when a script is over `DMS_SCRIPT_SIZE` (3072 bytes).
- `dmstool.py roundtrip MISSION.BLK` decompiles and compiles every script (with and without
  `--annotate`) and rebuilds the file; the original `MISSION.BLK` comes back byte-identical.
- `dmstool.py query MISSION.BLK|DIR [TAG ...]` lists the missions (level, time of day, weather,
  timer, cops, first message) that have all the tags; `!` negates. Tags: a level name, `rain`,
  `snow`, `dry`, `night`, `dusk`, `dawn`, `day`, `timer` (counts up), `countdown`, `timed`,
  `cops`, `nocops`, `chase`, `crates`, `trail`, `cutscene`, `fog`, `training`, `text=WORD`.
  Example: `dmstool.py query MISSION.BLK night rain !timed`.

Command names are the PC names (`game6.4g/MScript.c`) where the id and the meaning are the same.
The others are named from `ExecuteMissionScript`: `AddTarget` (0x45, target, radius, x, z, active),
`TargetText` (0x46), `TargetArrow` (0x47), `MCS_SetNumActors` (0x4A), `MCS_Activate` (0x4D),
`MCS_WaitForScene` (0x4E), `MCS_Actor` (0x50), `MCS_CameraPath` (0x52), `MCS_Camera` (0x53),
`AddZone` (0x55), `WaitForEvent` (0x57), `SetOuterRadius` (0x5C), `MCS_LookOffset` (0x5D),
`StatusText` (0x5E), `CopTriggers` (0x5F), `SetTargetFlags` (0x60), `SetTargetCar` (0x61),
`RestartScript` (0x63), `GotoStart` (0x64), `WaitForTargetCar` (0x66), `SpeechList` (0x68),
`MCS_LookTarget` (0x6F). `NoLensFlare` (0x30), `SetFailedSound` (0x33) and `SetLeadCarPalette`
(0x44) are in the scripts with the PC sizes but the PSX game does not run them. Ids without a name
(none of them is in `MISSION.BLK`) are written `Com<id>`. DMS variables 0-31 have the PC names; the
PSX table differs from 32 on, those are named after the variable they set (`VAR34` and `VAR71` are
the unnamed `mission.field_2C8` and `mission.field_108`).

psx-pc reads the text scripts itself ([A] in `LoadMission`): when the data folder has
`MISSIONS\mission<n>.dms` (e.g. `DRIVER\MISSIONS\mission38.dms` next to `MISSION.BLK`), it is
compiled by `mission/dmscompile.c` into the stream at `MissionMallocPtr` in place of the script of
`MISSION.BLK`, and `debug.log` says so. A script that does not compile (the file, line and error are
in `debug.log`) or is over `DMS_SCRIPT_SIZE` is skipped and `MISSION.BLK` is read. So a mission is
changed by decompiling `MISSION.BLK` and copying the edited `mission<n>.dms` there; delete it to go
back to the original. `dmscompile.c` makes the same stream as `dmstool.py` (checked on all 123
scripts), but knows only the named commands, not `Com<id>`; the two keep the same names.

## Host glue and input

- `redriver2_psxpc.cpp` is REDRIVER2's `main()` without the D2 game options: `config.ini` is read
  with `utils/ini.c` (an unmodified REDRIVER2 copy) via `ini_load` / `ini_sget`, the
  `kbcontrols_*` / `controls_*` sections with `ParseKeyboardMappings` / `ParseControllerMappings`.
- The PsyCross graphical improvements stay off through `config.ini` (`pgxp*`, `bilinearFiltering`
  = 0), not by overriding them in code.
- Pads are polled by PsyCross only after `PadStartCom()`; libpad wrappers of the original (e.g.
  `StartPadCom` 0x7AEB4) are replaced by the libpad call they wrap.
- `ReadInput` calls `SwitchMappings(gInFrontend || gInMotel || pauseflag)` under `#ifndef PSX`,
  the D1 counterpart of D2's `UpdatePadData`: menu mapping in the frontend, the flat and the pause
  menu, game mapping otherwise.
- `-motel` on the command line ([A], `gStartInMotel`) starts straight in the motel room: after the
  memory card check `driver_main` calls `DoFlat` with an empty room, without the frontend and the
  mission ladder; for testing.
- PsyCross fills the pad buffers only in `PsyX_UpdateInput()`, which `ReadControllers` calls first
  under `#ifndef PSX` (as REDRIVER2 does).

### PsyCross display pitfalls

- PsyCross shows only what was drawn and presented (`PsyX_EndScene`), never VRAM itself, and
  `VSync` does not present. A loop that only polls the pad (e.g. `SelectController`) needs a
  `VSync(0)` and a draw + `PsyX_EndScene` on the PC, or the window freezes and the loop spins.
- A picture put straight into the display area with `LoadImage` is drawn with 16-bit textured quads
  (`DrawDisplayedVram` in `frontend/controller.c`): clear the background (`isbg`), because texel 0
  is transparent, and reload the picture every frame, because `PsyX_EndScene` copies the scaled
  window back over that VRAM area.
- Texture coordinates are bytes: a tile ending at a page edge must stop at 255, not 256 (it wraps
  to 0 and flips the texture).
- PsyCross `ClearOTag` overwrites its own terminator (the last entry points past the array); use
  `ClearOTagR`.
- Globals the original reaches by pointer arithmetic (`++prim` from one to the next) must be an
  array on the PC, and a primitive is always declared with its PsyCross type (`POLY_FT4`), never a
  40-byte PSX copy of it (e.g. `slider_bar[2]` / `slider_knob[2]` in `frontend/soundoptions.c`).

## Code

- Code identical to REDRIVER2 may be taken from it as is.
- `rcossin_tbl` is read through `RSIN(a)` / `RCOS(a)` (`game/system.h`, as REDRIVER2), never by
  index or byte offset. Keep the original's angle: an element `rcossin_tbl[x & 0x1ffe]` (or byte
  offset `(2 * x) & 0x3ffc`) is `RSIN(x >> 1)`, the next one `RCOS(x >> 1)`.
- String literals are written inline (`Loadfile("frnt\\feclut.clt", ...)`), not through IDA string
  variables (`aFeclut`); only strings the code writes to stay variables.
- Platform differences are `[A]` with a `// NOTE:` and kept under `#ifdef PSX` / `USE_PC_FILESYSTEM`
  so the same sources still build with PsyQ.
- Syntax-check one file without MSBuild: `sh psx/tools/cl_syntax.sh <file>` from `src_rebuild/psx`.
