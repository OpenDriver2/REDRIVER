# PSX port: how agents work on it

How to translate, check, build and test the Driver 1 PSX port (`src_rebuild/psx`, branch
`psx-port`). It complements [psx.md](psx.md), which covers the generated files, primitives, GTE,
memory and file I/O. Read both before editing. The rules in [../CLAUDE.md](../CLAUDE.md) also apply.

## Sources of truth

| What | Where | Use |
|---|---|---|
| IDB of SLUS_00842 | opened in IDA with ida-mcp; `psx/tools/idacall.py` | **the** reference: every function and data item is checked against it |
| Driver 2 (REDRIVER2) | `D:\Projects\OpenDriver2\ReDriver2\code\src_rebuild\Game` | structure, names, types, enums; identical code may be copied as is |
| Driver 2 symbols | `D:\Projects\OpenDriver2\Decompile\SPANISH.i64` | open only a **copy** in the scratchpad (through a copy of `idacall.py`) |
| Driver PC rebuild | `D:\Projects\OpenDriver1\Driver\src_rebuild\game6.4g` | second reference. D1 PSX civ AI, missions and frontend are closer to PC than to D2. Only for orientation: never copy PC code |

- D1 PSX went through a refactor that brought it close to D2. Names and types follow D2 where a
  counterpart exists. Use the D2 name exactly; never make up composite names. Where there is no
  counterpart, keep the IDB name.
- The reference repositories are read-only. The IDB is changed only when the user asks, and it
  is never saved by the agent.
- Enums and defines that REDRIVER2 has for the flags, states and ids used by the code being
  ported are carried over and used instead of raw numbers.

## Layout of the port

- One `.c` per IDA folder (`GAME/AI.C` → `game/ai.c`). The folder of a function in the IDB
  decides its file, not where an earlier agent put it. Check with `call_tree.py` or
  `dump_folder.py`, which print the folder. Example: `InitialiseMissionDefaults` (0x68384) lies
  in `GAME/DMS.C` (`mission/dms.c`), although it was first written into `mission/mission.c`.
- Inside a file, functions and data are in address order. The file starts with a comment naming
  the folder and its address range.
- A translated function carries `// [0xADDR] [D]` (or `[D] [A]` plus a `// NOTE:`). A function
  not done yet is a bare placeholder line `// [0xADDR] Name` at the end of the file. Its
  prototype still goes to the header, and `gen_stubs.py` makes a stub for it in `stubs.c`.
  The stub prints `UNIMPLEMENTED` and returns 0.
- `src_rebuild/psx/excluded.txt` lists files that are left out of the build. They are old agent
  output that has not been reviewed. Their functions are stubs; data they define that built files use must be defined in a built file.
  Take a file off the list only when the whole file compiles and has been checked. Until then, a
  single function that you need is translated into its proper file if that file is built. If its
  file is excluded, it is removed from the excluded file so no duplicate stays behind.
- `stubs.c`, the module headers and `dr_game.h` are generated. Never edit them
  by hand. Hand-written declarations go only into the marked block of a module header.

## Workflow for one function or group

1. **Pick the scope.** Find the callers and callees with
   `python psx/tools/idacall.py py psx/tools/call_tree.py ROOTS="ControlAI" DEPTH=3 SRC="D:\Projects\OpenDriver1\Driver_psx\src_rebuild\psx"`.
   A `+` only means that a mark exists; a placeholder counts too. Check `stubs.c` to see what is
   really missing.
2. **Get the original.**
   - `python psx/tools/idacall.py py psx/tools/decomp.py ADDRS="154A8,1AF2C" OUT=<file>` prints
     selected functions.
   - `python psx/tools/idacall.py py psx/tools/dump_folder.py FOLDER="GAME/AI.C" OUT=<file>`
     prints a whole folder: functions, the data they reference with types, initial values and
     xrefs, the called externals and the struct types.
   - Write large outputs to a file in the scratchpad and read them in parts.
3. **Distrust Hex-Rays and check the disassembly** (`disrange.py LO=.. HI=..`) wherever the
   output looks odd:
   - Negative offsets from a field pointer: `*(v66 - 75)` with `v66 = &ai->currentZ` is a byte
     at `-0x4B` from `currentZ` (76), so offset 1 = `ctrlState`. Read the `lbu/lw` offsets.
   - Inlined `memset`/clear loops (the align-to-4 / word / tail pattern) are one
     `memset(p, 0, sizeof(T))` or `ClearMem`. Copy loops over a struct are struct assignments.
   - `_break(7)` / `_break(6)` are the compiler's division checks; drop them.
   - `91625969LL * x` followed by `>> 37` (`SHIDWORD >> 5`) minus the sign is `x / 1500`;
     `0x55555556` is `/ 3`.
   - Unreachable cross branches (Hex-Rays splits one pointer into two loop variables `v0`/`v2`):
     write the simple loop.
   - A loop over the global (`::mission.targets`) although an argument is passed: keep the
     original's meaning and add a `// NOTE:` when you write it through the argument.
4. **Resolve raw addresses.** Tables dumped from the IDB may hold PSX addresses
   (`(void *)0x000977B0`). Map each one with `idc.get_item_head(ea)` plus the offset, and the
   offset to a member with `ida_typeinf` (`get_udt_details`). Then write `&player_damage_factor`
   or `&mission.objective`. A table of raw addresses is a bug: the data never reaches the
   variables. Missing mission defaults were why car damage did not count.
5. **Check names and types against D2**, then against PC. If a struct field looks unnamed or
   wrong (`field_14`), use it as it is. Do not rename it in the C. Report it so that the user can
   fix it in the IDB.
6. **Write the C** following psx.md:
   - typed primitives;
   - `RSIN`/`RCOS`;
   - inline string literals;
   - no local `extern`s;
   - no `static` on data that is global in the IDB (a `static` copy hides the symbol, e.g.
     `FelonyBar` and `FreakBar` in `overlay.c` had to become global for `dms.c`);
   - no `_` prefix on new names.
7. **Mark it**: `// [0xADDR] [D]`. Remove its placeholder line. Write a `// NOTE:` for every
   guess and every `[A]`, and list them in your reply.
8. **Regenerate and build.**
   - `cd src_rebuild && ./premake5.exe --file=premake5_psx.lua vs2022` (only when files were
     added or `excluded.txt` changed).
   - `sh psx/tools/regen.sh` (from `Driver_psx`; run it twice when new data pointers appear).
   - `sh psx/tools/build.sh`.
   - Fix every error before going on. Look at the `git diff` of `stubs.c` and the module headers:
     each added or removed line must be explained by your change.
9. **Run the game and look** (below). A function counts as checked only by reading (`[D]`). The
   user sets `[T]` and `[F]`.

## Typical [A] cases

Behaviour that differs from the original on purpose needs `[D] [A]` and a `// NOTE:` that says
what and why:

| Case | Example |
|---|---|
| The original tests that a pointer lies in PSX RAM (`0 < p <= 0x1FFFFFF`, `p >= 0x80000000`) | `DrawSmashable_sprites`: test `p != NULL` instead |
| The IDB type is wrong and the IDB may not be changed, so the generated `extern` keeps it | `gChaseModeHitsRequired` is `__int16` in the IDB, but every access is `lw/sw`. `InitMissionVariables` stores it as a short. Report the IDB type to the user |
| PC replacements of hardware waits, CD reads and overlay loads | see psx.md |

## Testing in the game

- Back up `data\DRIVER.log` (and `data\debug.log`, if present) before a run. `drive.ps1` backs
  up `DRIVER.log` itself.
- `powershell -File psx/tools/drive.ps1 -Wait 22 -Hold UP [-Steer LEFT] -Secs 10 -Out <scratchpad>`
  starts `Driver.exe -mission 120` from `data\`, waits for the level, holds the key and saves
  `drive_N.png` every second. Read the PNGs to check the result.
  - `-Args2` changes the command line. `-motel` starts in the motel room.
  - `-Pre "ESC,UP"` presses keys once before the run.
- Check the HUD bars (Damage, Felony), the minimap, smashed objects, traffic, cops, and that the
  process is still alive ("exited N" means it crashed).
- On a crash, read `data\DRIVER.dmp` with
  `"/c/Program Files (x86)/Windows Kits/10/Debuggers/x86/cdb.exe" -z data/DRIVER.dmp -c ".ecxr; kb; q"`
  (the build is Win32) and the end of `data\DRIVER.log`.
- In-game testing is done by one agent at a time: the game takes the keyboard focus.

## Shell pitfalls on this machine

- The Bash tool turns `\\` into `\` inside heredocs, even with `<<'EOF'`. Write scripts or C text
  that contain backslashes with the Write/Edit tools, then run them.
- `idacall.py py` passes `NAME=VALUE` as raw strings. Addresses for `decomp.py` are hex, comma
  separated.
- Git warns about LF→CRLF on every generated header; this is harmless.

## Commits

- Commit only when the user asks. Follow [COMMIT_MESSAGES.md](COMMIT_MESSAGES.md). One line per
  change: `- psx: <file> - <change>` (`[A]` changes say so: `- psx: overlay - [A] ...`), and
  `- psx: stubs - regenerate for ...` for the generated files.
- Commit with `git commit --only -F <msgfile> -- <files>`, listing the task files and the
  regenerated files that the task changed.
- Never commit `src_rebuild/dependency/*` (local SDKs) or the untracked `inline_n.h` of the PC
  tree.
- Show "Ready for review" with the file list and the full message, and wait for the user's
  approval.

## Current state and open tasks (2026-12-01)

Traffic (GAME/AI.C, `game/ai.c`) is done: every function is translated and checked against the
IDB, cars drive on the roads and collide with each other. `civilian_ai_data` is `CIV_STATE[25]`
(`MAX_CIV_AI_DATA`); records of car ids are read through `CivRecord` (`ai.h`). `CIV_STATE` field
names follow the IDB, not PC (`driving`/`turning` vs PC `InJunction`/`driving`).

`game/objanim.c` is built: `InitAnimatingObjects` fills `smashable[].modelIdx` (the MODEL
pointer in D1), so each smashed object plays its own sound.

Open, in the order the user wants them:

1. **Debris** (`game/debris.c`). Only `InitDebrisNames` is done: `Setup_Debris`,
   `Setup_Sparks`, `HandleDebris` and the rest are missing. The traffic lights and street lamps
   of `objanim.c` stay dark until `AddTrafficLight`, `AddLightEffect`, `AddSmallStreetLight`
   and `ShowGroundLight` are done.
2. **Cops** (`game/cop_ai.c`, excluded). `AllocateCopCar`, `RemoveCop` and
   `ControlCopDetectModes` are stubs. `RemoveCop(&(&unk_C4690)[490 * IsCopCar])` in `ai.c` is
   `&cop_data[IsCopCar - 1]` (`COP` is 1960 bytes, `cop_data` is at 0xC4E38).
3. The rest of `mission/mission.c` and `mission/dms.c` (`ExecuteMissionScript`,
   `MissionHandler`, ...), `game/pedest.c`, and the other files in `excluded.txt`.
