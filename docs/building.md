# Building and running

Standalone exe, premake like REDRIVER2 (`src_rebuild/premake5.lua`, `premake5.exe`,
`gen_vc2022.bat` for the IDE). x86 only, C, `/J`, static CRT, MBCS; Glide SDK include path;
links SDL2, OpenAL32, ddraw, dxguid, dsound, winmm, ole32; SDL2.dll and OpenAL32.dll
are copied next to the exe. The entry point is `main` (`mainCRTStartup`, no SDL2main, `SDL_MAIN_HANDLED`)
in a windowed subsystem. Toolchain: Visual Studio 2022 (MSVC x86) and
the Windows 10 SDK, which still ships `d3d.h`/`ddraw.h`/`dsound.h`.

```bash
cmd //c 'D:\Projects\OpenDriver1\Driver\src_rebuild\build_vc2022.bat' > <scratchpad>/build.txt 2>&1   # [Debug|Release]
```

- The Glide pointer table is in `D3DGlide/glide_ptrs.h` ([A], defined in `system.c` via
  `#define GLIDE_EXTERN`). Include it instead of declaring Glide pointers by hand.
- Headers (`<file>.h` next to the `.c`, `dr_globals.h`, `dr_types.h`) are maintained by hand:
  declare a global or function other files use in its owner's header.
- Debug builds define `OPENDRIVER_DEBUG`: our own diagnostics ([A]). Never change behaviour under it.
- No code in `game6.4g` includes `windows.h`, the few types it took from there are in `dr_types.h`;
  `DisableProcessWindowsGhosting` has its prototype in `shell.c`. The exe needs `SDL2.dll` and
  `OpenAL32.dll`, which the post-build step copies next to it.
- Windowed mode ([A]) is the default, command line `/FULLSCREEN` (case-insensitive, like the
  original's dropped `/RES640`, `/NOPEDS` switches) turns it off; see `gWindowed` in `shell.c`. The
  window comes from SDL (`InitWindow`), with Windows ghosting disabled (the game doesn't pump
  messages while it waits, so the framed window would turn into "Not responding"). It opens at the
  resolution from the config and keeps its size when the game changes resolution (640x480 in the
  menus): the picture is letterboxed into it. It can be moved and resized, the game stands still
  while the frame is dragged. Alt-Enter switches between the window and full screen, which covers
  the desktop without changing the display mode; `/FULLSCREEN` only picks how it starts.
- Mouse ([A]): the game doesn't read the mouse, so it is left free: there is no mouse device,
  and the cursor is hidden only with `/FULLSCREEN`.
- The 3D device is OpenGL 3.1, the sound OpenAL Soft, FMV pl_mpeg ([A]). `/GLIDE`, `/DSOUND` and
  `/GL` are gone with the old back ends, which stay on `master`. A `/GL` on the command line does
  nothing.
- Music ([A]): `Music\Track02.ogg` - `Track10.ogg` or `.wav` (PCM, 8 or 16 bit, mono or stereo) in
  the game folder, numbered as on the CD. Ogg goes first if both exist. No files means no music.
- Motel room ([A]): command line `/MOTEL` skips the frontend and starts in `DoFlat` (the
  original's own `gDoMotelRoom` branch of `main`), for testing without playing the mission
  ladder up to it.
- Interview / missions ([A]): `/INTERVIEW` starts straight in the interview (IVIEW.LEV, no mission
  script), `/MISSION<n>` in `Scripts\Missions\Mission<n>.dms` (`/MISSION201`: the interview
  training); both set what the mission ladder's INTERVIEW / MISSION commands set and take
  `main`'s own `StartGame(0)` branch.
- `/AUSSIE` ([A]): the polygons and the HUD upside down, for Australia. The switch is a string left
  in the binary with no code using it, `gDoAussie` has no writer there.
- Credits ([A]): command line `/CREDITS` skips the frontend and plays the end credits (the
  `CREDITS` replay with `gDoCredits`, as `credits_choosefunc` does from the cheats menu), then
  quits at the end of the replay or on Escape.
- FPU mode: the game runs the x87 FPU in single precision with chop rounding (`FPUInit`,
  asmmath.c; `FPUMaintain` restores it every frame). premake builds the C float code for the x87
  (`vectorextensions "IA32"`, `/arch:IA32`) so every float operation rounds as in the original:
  with SSE2 code (round to nearest) the road heights and normals (`MapHeight`, `FindSurface`)
  differ by a unit now and then and replays drift. The current CRT parses floats only in
  round-to-nearest mode (debug builds assert "unexpected rounding mode"): scanf calls with `%f`
  switch to it for the call ([A] `fscanf_nearest` in camera.c, `sscanf_nearest` in compiler.c);
  new ones need the same. Defining `OPENDRIVER_NO_FPU_CHOP` leaves the FPU alone ([A]).
- Input ([A]): SDL, see `input.c`. The keys only reach the game while its window has the keyboard
  focus. The `DIK_*` key codes are our own (`dr_keys.h`), with the DirectInput values, so
  `CONFIG.DAT` stays valid.
- Run from the game folder `D:\Projects\OpenDriver1\Driver\data` (the debugger working dir). That
  `Game.exe` is a different build than the IDA database (same MSVC 6, data addresses differ), so
  use it only for its data files. Running overwrites `data\debug.log` (back it up first) and shows
  a message box on errors.

## psx-pc (branch `psx-port-platform-update`)

The PC engine with the PSX content: `src_rebuild/premake5_psxpc.lua` makes the separate workspace
`OpenDriver1PSXPC` (`build_psxpc/`, the exe in `bin_psxpc/`) from `src_rebuild/psx-pc/` only.
C without `/J` (as `psx/`), x86, static CRT; links SDL2. See `docs/psx_platform_update.md` (the
plan) and `docs/psx_inventory.md`.

```bash
cd src_rebuild && premake5.exe vs2022 --file=premake5_psxpc.lua
msbuild build_psxpc/OpenDriver1PSXPC.sln /p:Configuration=Debug /p:Platform=Win32
```

- Stage 2 state: the game step builds without PsyCross. The PSX GTE / libgte math of the step is
  integer, PC style, in `game/asmmath.c` (`I` functions, `ratan2`, `MulMatrix0`,
  `ApplyRotMatrixLV`, `psx_rand`; the tables in `asmmath_tbl.c`).
- The drawing and platform functions wait for stages 4-6: their PSX bodies stay under `#if 0`
  with `// TODO: psx-pc stage 4`, the PSX primitive types are memberless (`psx_prim_types.h`).
- `host_main.c` reads the command line of the psx-port build and `[fs] dataFolder` of
  `config.ini`; `hosttime.c` gives the 60 Hz blank count for `VSync(-1)`.
- The texts are in `LANG\LANG.USA` and `LANG\MISSION.USA` next to the exe; the build copies them from
  `psx-pc/LANG/`. Copy the folder with the exe, as the DLLs. Run premake again after adding a language.
- Frame pacing (`hosttime.c` `WaitFrame`): a timer; on a display of 60 Hz or a multiple it
  follows the refreshes the DWM tells, so that a frame of the 30 fps game stays for equally many of
  them. `[render] vsync=0` in `config.ini` leaves the timer alone, without the swap interval.
- Stage 4 (rendering, `docs/psx_render.md`): the PC window and Glide-on-OpenGL device
  (`D3DGlide/`, `Engine/3dfx/`, `shell.c`; glad and the Glide SDK headers are in the project)
  open at 640x480. `-screenshot <file> <frame>` writes that shown frame as a BMP. Without an
  OpenGL display the game runs without a picture.
