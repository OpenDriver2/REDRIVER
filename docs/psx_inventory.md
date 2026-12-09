# Inventory for `psx-port-platform-update` (stage 1)

Stage 1 of [psx_platform_update.md](psx_platform_update.md): what the PSX game step is, where it
touches drawing, PsyQ and `rand`, which PSX content the PC code must read, the texts, and the file
layout. Taken from `src_rebuild/psx` at `81158e7` by reading the code and a call graph of it
(1269 functions; `#ifdef PSX` blocks dropped, the host side kept).

The decisions of the user are in section 10.

## 1. The game loop (PSX `GameLoop`, `game/glaunch.c`)

One pass of the loop is one frame and one game step:

1. `CheckValidSpoolData`, `DrawCredits`, `PreLampStreak`; `SwapDrawBuffers`, `ReadInput` →
   `controller_bits`.
2. Camera: `ModifyCamera`, then by `cameraview` `PlaceCameraFollowCar` / `PlaceCameraAtLocation` /
   `PlaceCameraInCar` (+ `CalcCarRotation`) / `RunFlyBy` / `PlaceCameraMiniCutScene` /
   `PlaceCameraBumper`; sinking in water; `NightAmbient`, `DoLightning`.
3. **Drawing before the step:** `RenderGame` (or only `SetupDrawMap` in Fast Forward), then
   `HandleDebris` (not in Fast Forward), `ShowReplayOptions`, the pause menu.
4. **The step:** `CheckCameraChange`, `StepSim`, `ControlTrainingReplay`, `TrainingHandler`,
   `HandleInterviewTasks`, `MissionHandler`, `DrawFlyByBars`, `ControlReplay`.
5. Wait for 2 VSyncs (not in Fast Forward), `++FrameCnt`, `DrawSync`.

`srand(0x1234)` at the start of `GameLoop`, in `FlatInit` and in `InitGameVariables`.

Consequences for the PC loop:

- **Rate:** one step per 2 VSyncs (NTSC ~29.97 Hz, PAL 25 Hz), not the PC control-frame scheme
  of the PC `GameLoop`.
- **Order:** the drawing of a frame comes **before** the step of that frame and reads the state
  of the previous step; the PC loop keeps this order (camera → draw → step), because drawing
  writes state the step reads (section 3).
- **Fast Forward:** the original draws no game (`SetupDrawMap` only, no `HandleDebris`). The `[A]`
  of `psx-port` (`skipFrame`, a drawn frame every `FAST_FORWARD_FRAMES`) calls `RenderGame` and
  so `rand` on other frames than the PSX: a replay in Fast Forward goes apart from the console.
  Decided: `psx-port` keeps its `[A]`. `psx-pc` takes the `#ifdef PSX` code of `GameLoop` and
  `RenderGame` (no drawing in Fast Forward, no sky `[A]`), so it calls `rand` on the console's
  frames. The step check against `psx-port` runs replays without Fast Forward.

## 2. The step boundary

Roots: the step calls of item 4 above and the camera calls of item 2, plus
`CheckValidSpoolData`. Reached from them: 366 functions. Per file:

| Area | Files (functions reached) |
|---|---|
| Cars, AI, cops | `ai` 39, `handling` 22, `cop_ai` 11, `felony` 5, `bcollide` 6, `bcoll3d` 3, `objcoll` 5, `denting` 3 |
| Scenario | `event` 2, `dms` 19, `pedest` 26, `replays` 9, `director` 17, `minicut` 8, `iview/interview` 20, `job_fx` 2, `objanim` 1, `smashable` 3 |
| World | `map` 7, `spool` 31, `pathfind` 5, `roadbits` 8, `camera` 13 |
| Math | `asmmath` 6, `convert` 1 (`Random`) |
| Effects spawned by the step | `debris` 8, `shadow` 3 |
| Platform reached from the step | `pad` 6, `system` 7, `text` 7, `sound` 18, `gamesnd` 6, `taxisnd` 2, `loadview` 1, `overmap` 1, `overlay_mcard` 29, `fs` 1 |

Not in the call graph but part of the step (data, init): `GameInit`, `GameStart`, `LaunchGame`,
`InitGameVariables`, the level load (`LoadGameLevel`, `ProcessLumps`), `mladder`, `mission`,
`cheats`, `motion_c` (motion capture data of the pedestrians), `cosmetic` (data).

The step **draws** too, through these functions (the PSX adds primitives to the OT inside the
step; on the PC they become calls of the PC drawing at the same point):
`PrintString`, `PrintStringCentred`, `PrintStringFeature`, `DrawNameEntryChars`, `InitFlyByBars`,
`ShowLoading`, `CycleCdIcon`, the interview drawing (`DrawGhostTrail`, `DrawStopwatch`, `DrawTasks`,
`DrawJoypad`, `DrawCrossout`, `DrawScaledLine`) and the memory card screens (`overlay_mcard`).

Modules with both step and drawing functions (the PSX file stays whole; its drawing functions are
rewritten onto the PC drawing, `[D] [A]`): `cars` (physics / `DrawCar`), `debris`, `shadow`,
`event` (`StepEvents` / `DrawEvents`), `objanim`, `smashable`, `camera`, `interview`, `director`,
`overlay`, `pause`.

## 3. Where the step and drawing meet

76 functions are reached from both the step and drawing. What matters:

- **`rand`** — section 4.
- **`drawCarMat`** — written by `DrawCar` (`SetDrawCarMatrix`, `cars.c`) only for the cars it
  draws, read by the step: `CheckCarEffects` → `GetTyreTrackPositions` (tyre tracks), the smoke
  and sparks of `debris.c` / `cosmetic.c`. It feeds no physics, but tracks and smoke depend on
  it: the PC drawing fills `drawCarMat` exactly where the PSX `DrawCar` does.
- **`RenderGame` writes game state:** with `gInvincibleCar` it clears `car_data[0].damage[]` and
  `totalDamage`. The PC `RenderGame` keeps that write at the same point.
- **Debris spawned by the step:** `Setup_Smoke`, `Setup_Sparks`, `AddLeaf`, `Setup_Debris`,
  `CreateBirds`, `SwirlLeaves`, `jump_debris` (step) fill the debris and smoke tables that
  `HandleDebris` (drawing) moves and draws.
- **Spooling:** `ControlMap`, `CheckUnpackNewRegions`, `UnpackRegion`, `GetPVSRegionCell`, the
  `spool.c` callbacks: one path from the step and drawing; on the PC all of it is the step's
  (`SIMPLE_SPOOL`).
- **Camera:** `CameraCollisionCheck`, `OK_To_Zoom` — the step's.

## 4. `rand`

One BIOS generator (`psx_rand`) for everything. Calls (S step, I init, D drawing):

| Where | Functions (calls) |
|---|---|
| S | `CarBuildingCollision` (1), `CreateBirds` (6), `Setup_Debris` (2), `SwirlLeaves` (1), `DoAutoDirect` (3), `RandomChaseCamera` (3), `jump_debris` (2), `ControlCrate` (6), `damage_object` (1) |
| S + D | `Setup_Smoke` (8), `Setup_Sparks` (2), `AddLeaf` (1) |
| D | `AddGroundDebris` (2), `AddSmallStreetLight` (1), `AddWater` (5), `AddFlamingEngine` (2), `AddSmokingEngine` (1), `DoLightning` (3), `DrawEvents` (2), `AddBurningDrum` (5), `AddManhole` (4) |
| I | `RandomInit` (2), `InitDebris` (1), `InitialiseCarHandling` (2), `InitGameVariables`, `GameLoop`, `FlatInit` (`srand`) |

- The D calls shift the sequence of the S calls: the PC drawing calls `rand` in these functions,
  in the same order and count, and only on the frames the PSX draws.
- `Random(index)` (`convert.c`) is a table (`randomTable[(CameraCnt ± index) & 0xFF]`), not
  `rand`; deterministic as it is.

## 5. PsyQ in the step → PC

Calls of PsyQ libraries from functions of the step:

| Library | Calls | On the PC |
|---|---|---|
| libgte | `ratan2`, `SquareRoot0`, `MulMatrix0`, `RotMatrixX/Y/Z`, `ApplyRotMatrixLV`, `SetRotMatrix`, `SetGeomScreen` | `I` functions in `asmmath.c` (below); `SetGeomScreen` goes to the PC camera projection |
| GTE macros | `gte_SetRotMatrix`, `gte_ldtr`, `gte_ldv0`, `gte_rt`, `gte_stlvnl` (`StepOneCar`, `SetShadowPoints`); `gte_ldlvl`, `gte_sqr0`, `gte_stlvnl` (`CalculateVolume`, `ComputeDoppler`); `gte_rtps`, `gte_stsxy`, `gte_stsz` (`DrawGhostTrail`) | step: `I` functions; sound and drawing: the PC sound and drawing |
| `ABS` | many | a macro of our own |
| libapi | `SetSp` (`StepSim`, scratchpad stack) | removed |
| libetc, libgpu | `VSync`, `DrawSync`, primitives, `LoadImage`, `ClearOTagR`, `DrawOTag`, ... | PC loop and drawing |
| libcd | `CdReadFile`, `CdControlB/F`, callbacks (`spool.c`, `system.c`) | PC files (`SIMPLE_SPOOL`, `file.c`) |
| libpad | `PadGetState`, `PadInfoMode`, `PadSetAct`, `PadSetActAlign` | PC input (SDL) building the pad word |
| libspu | `SpuSetKey`, `SpuSetVoiceAttr`, `SpuWrite`, ... | PC sound |
| libmcrd | `MemCard*` | PC saves |
| PsyCross | `PsyX_UpdateInput`, `PsyX_EndScene`, `PsyX_EnableSwapInterval` | removed |

The GTE keeps state between calls: `SetRotMatrix(m)` then `MatrixRotate(v)` in another function
(`CheckScenaryCollisions`, `GetTyreTrackPositions`, `MiniCutSceneWalk`, `AddToGhostTrail`). The
PC style has the same idea (a current matrix that `MatrixRotate` uses), so the `I` functions keep
an integer current matrix and translation.

`I` functions (integer, exact PSX/GTE results; `IMATRIX`, PSX vectors):

| PSX | PC name | Note |
|---|---|---|
| `SetRotMatrix`, `gte_SetRotMatrix` | `ISetRotMatrix` | the current integer matrix |
| `gte_ldtr`, `SetTransMatrix` | `ISetTransVector` | the current translation |
| `ApplyRotMatrixLV` | `ApplyRotMatrixLV` | no PC name |
| `MatrixRotate` (`asmmath.c` 0x4EAC0) | `IMatrixRotate` | PC `MatrixRotate` is float |
| `InvertMatrix` (0x4EB10) | `IInvertMatrix` | PC is float |
| `BuildWorldMatrix` (0x4EB7C) | `IBuildWorldMatrix` | PC (`testmath.c`) is float |
| `_RotMatrixY` (0x4EA6C) | `_RotMatrixY` | no PC name |
| `RotMatrixX/Y/Z` | `IRotMatrixX/Y/Z` | PC is float |
| `MulMatrix0` | `MulMatrix0` | no PC name |
| `SquareRoot0` | `ISquareRoot0` | PC `SquareRoot0` is float |
| `ratan2` | `ratan2` | no PC name |
| `gte_ldv0` + `gte_rt` + `gte_stlvnl` | `IRotTrans` (or a sequence of the above) | `StepOneCar`, `SetShadowPoints` |
| `PointInQuad2d`, `PointInTri2d` | `IPointInQuad2d`, `IPointInTri2d` | PC (`testmath.c`) to check: integer already? |
| `Random`, `RandomInit` (`convert.c`) | `Random`, `RandomInit` | the PSX ones stay (step). The PC ones (`general.c`: an LCG + xorshift, `game_frame` in recorded missions) differ and leave; their PC users either leave with the step or follow the PSX code (`gsound`) |

Not listed here: the GTE drawing code (`gte_rtps`, `gte_rtpt`, `gte_avsz*`, ...) of the drawing
functions, which becomes PC drawing (stage 4).

## 6. Types

PC (`game6.4g`) and PSX (`psx/dr_types.h` + module headers) define the same names with other
layouts:

- PsyQ types: PSX `MATRIX` (`short m[3][3]; long t[3]`) ↔ PC `MATRIX` (float), PSX `VECTOR`
  (`long vx, vy, vz, pad`) ↔ PC `VECTOR` (float). The PC has `IMATRIX` and `IVECTOR`
  (`int vx, vy, vz, vw`) with the PSX layouts. `SVECTOR` is the same in both.
  Decided: the step uses `IMATRIX` for `MATRIX` and `IVECTOR` for `VECTOR`;
  `psx/tools/gen_types.py` writes them for the IDB `MATRIX` / `VECTOR`.
- 43 game types with the same name: `CAR_DATA`, `CAR_COSMETICS`, `MODEL`, `CELL_DATA`,
  `CELL_OBJECT`, `COP`, `COP_DATA`, `PEDESTRIAN`, `EVENT`, `ROAD`, `JUNCTION`, `SMASHABLE_OBJECT`,
  `FELONY_DATA`, `WHEEL`, `RGB`, `RGBA`, `PERCENTAGE_BAR`, `FE_BUTTON`, `FE_TEXT`, ... The PSX
  ones win (the step and the content are PSX). PC drawing code that uses them is rewritten onto
  the PSX layouts; PC-only types stay in a PC header.

## 7. Content: PSX files → PC code

The PSX data (disc layout `DRIVER\...`) and the PC code that reads its counterpart today.

| PSX file / data | PSX code | PC code to rewrite onto it |
|---|---|---|
| `LEVELS\*.LEV` lumps: models (1), car models, road map (7), roads (8), junctions (9), surface (10), road bounds (16/17), subdivision (20), low detail (21), motion capture (22), overlay map (24), spool info (26), map (27), chairs (33), texture info (34) | `ProcessLumps` (`main.c`) and the `Process*Lump` functions; regions through `spool.c` | `map.c` (`ReadLevelFile`, `Process*Lump`, `InitCellData`, `UnpackRegion`), `chairs.c` (`ProcessChairLump`), `motion_c.c` (`LoadMCDFile`), `overlay.c` (`LoadLevelMap`) — the step parts become the PSX code; the drawing reads the PSX structures |
| Texture pages and CLUTs in the `.LEV` (spooled) | `texture.c`, `spool.c` (`SendTPage`, `LoadInAreaTSets`) | `Engine/3dfx/tset.c` (`LoadInRegionTSets`, `LoadInTextureSets`, `LoadTextureSet`), `map.c` (`ProcessTextureLump`, `LoadTexturePalettes`, `GetTextureDetails`) |
| PSX `MODEL` (world, cars, debris, events) | `draw.c`, `models.c`, `cars.c`, `debris.c`, `event.c` | `Engine/3dfx/object.c`, `polydraw.c`, `map.c` (`ProcessModelLump`), `cars.c` |
| Car cosmetics, denting (in the `.LEV`) | `cosmetic.c`, `denting.c` | `map.c` `LoadCosmeticsAndDentData` (`.DEN`) |
| `DATA\SKY.BIN` | `sky.c` | `map.c` `InitHorizon`, the PC sky drawing |
| `GFX\FONT2.FNT`, `FONT.FNT`, `FONT*.BNK` | `text.c` (`LoadFont`) | PC fonts (`pres.c`, the font tset) |
| `GFX\*.TIM` (splash, loading, pad), `GFX\FACES.TEX` (credits) | `main.c`, `femain.c`, `controller.c`, `credits.c` | `frontend.c` `LoadScreenImage`, `credits.c` |
| `FRNT\FRNT.B1..B3`, `FECLUT.CLT`, `TPDATA.DAT`, `T*.R` | `femain.c`, `overlay_mcard/texture.c` | `frontend.c` (`LoadFrontendTextures`, `InitFrontend`) |
| `DATA\n.PBN` (motel cameras), `LEVELS\FLAT.LEV` | `flat/precam.c`, `flat/*` | PC `flat/*` |
| `LEVELS\IVIEW.LEV`, `CREDITS.LEV`, `TRAIN.LEV` | as the cities | `map.c` `GetLumpFile` |
| `MISSIONS\MISSION.BLK` | `dms.c`, `mission.c` (step) | replaces `MScript.c`, `compiler.c` (scripts) |
| `DATA\MLADDER.PSX` | `mladder.c` (step) | replaces `mladder/mladder.c` (`MLADDER.DML`) |
| `FB\n\FBn.FB` (fly-bys) | `camera.c` (step) | replaces `camera.c` `LoadFlyByData` |
| `REPLAYS\*.R`, `REPLAY.BLK` | `replays.c` (step) | replaces `replays.c`, `DirectorStorage.c`; saved replays: PC files |
| `SOUND\VOICES.BLK`, the sound banks of the `.LEV` (`data_cb_soundbank`), `SOUND\FESAMPS.SBK` | `gamesnd.c`, `sound.c` | `sound.c` (`LoadSounds`, `.dss`), `gsound.c`, `eax/alsound.c` (`OpenAL_LoadSoundBuffer`) |
| `SOUND\MUSIC.BIN`, `FETUNE.XM` + `FETUNE.SBK` | `gamesnd.c` | `eax/psxmusic.c` (game songs today; the frontend tune to add), `eax/cdaudio.c` |
| `XA\CUTS.XA`, `NMAJ.XA`, `MV1..5.XA` | `sound/xaplay.c` | new: XA decoder → `eax/alstream.cpp` |
| FMV (`NFMV\NFMV.EXE`, PAL `FMV\PFMV.EXE` + STR) | `fmv.c` | `FMV/strplay.c`, `Engine/mdec.c` (new), the sound `eax/alstream.cpp` |
| `DATA\LANG.ENG` | `text.c` `InitStringLanguage` (164 lines) | not read: `pres.c` as on the PC, with our own files (section 8) |
| Memory card (`BASLUS-00842*`) | `overlay_mcard/*` | `frontend/config.c` (`LoadSavedGame`, `UpdateSavedGame`, scores, replays) |
| Code overlays `FRONTEND.BIN`, `MCARD.BIN`, `CRED.BIN`, `IVIEW.BIN`, `DT*.BIN` | `LOAD_OVERLAY` | none: compiled in |

PC data with no PSX use: `.dss` banks, `Audio\`, `FMVData\*.mpg`, `Music\` (CD tracks),
`Scripts\`, `Levels\*` (PC), `frontend.tsd`, `0..3.BIN`, `*.bmp`, `FSIN.DAT`, `FRUSTRUM.DAT`
(PSX has its own in `DATA\`), `TRAIL.DAT`, `ReplayData\`.

## 8. Texts

- The PSX **already loads a PC-format language file**: `DATA\LANG.ENG` (164 lines,
  `InitStringLanguage` in `text.c`, read through `gLangBuffer[n]` in `flat/answerphone.c`,
  `flat/detailoptions.c`, ...). It is a leftover of the PC development (it has `EXIT TO WINDOWS`).
- The rest is inline: about 710 string literals in 42 files (with texture and model names among
  them, e.g. in `debris.c`, `objanim.c`, `femain.c`, which are not texts). The most: `pause` 86,
  `credits` 104, `overlay_mcard/screen` 56, `selrace` 38, `card` 35, `director` 24, `details` 21,
  `frontend/main` 20.
- Done (`game/pres.c`, as on the PC): all of them are in two files of the PC / REDRIVER2 format, one text a
  line: `LANG.USA` (the game, the HUD, the pause menus, the frontend, the motel) and `MISSION.USA`
  (the mission messages). The lines are named by the enums `GTXT_*` / `MTXT_*` (`game/language.h`) and read
  through `gLanguageStrings` / `gMissionStrings`. `DATA\LANG.ENG` and `gLangBuffer` are not used. See rule 10 of
  [psx_platform_update.md](psx_platform_update.md).

## 9. File layout

- **A new folder `src_rebuild/psx-pc/`** holds the port; its own premake project
  (`premake5_psxpc.lua`, solution `build_psxpc`, output `bin_psxpc`), the libraries from
  `src_rebuild/dependency` (SDL2, OpenAL Soft, glad, pl_mpeg, stb).
- `src_rebuild/psx/` (the PsyCross build, the reference of the step) and `src_rebuild/game6.4g/`
  (the PC rebuild) are **not changed** by this work; both keep building.
- Into `psx-pc/` come, as copies (`git mv` is not used, the sources stay):
  - **from `psx/`, the step**, in its folders (`game/`, `mission/`, `iview/`, `frontend/`,
    `flat/`, ...), with the IDB addresses, the data order and the generated headers;
  - **from `game6.4g/`, the platform**: `D3DGlide/*`, `Engine/3dfx/*`, `eax/*` (with
    `eax/xmplay.c`), `FMV/*`, `input`, `shell`, `glaunch` (the PC loop, made to follow
    section 1), `time`, `file`, `pres`, `frontend/*`, `flat/*`, `asmmath`, `testmath`, `debug`,
    `credits`, `sound`, `gsound`, and the bonus modules `carnage`, `lamps`, `mirror`.
- PC files whose job the PSX step takes are **not** copied: `ai`, `cops`, `felony`, `handling`,
  `bcollide`, `bcoll3d`, `objcoll`, `event`, `MScript`, `compiler`, `mladder/mladder`, `pedest`,
  `motion_c`, `replays`, `Director`, `DirectorStorage`, `pathfind`, `roadbits`, `denting`,
  `smashable`, `objanim`, `camera`, `minicutscene`, `interview`, `job_fx`, `cheats`, `chairs`
  (PSX: `ProcessChairLump` in `pedest.c`), `taxisnd` (PSX: `sound/taxisnd.c`), `checkpoint` (PSX:
  `GT_CHECKPOINT`); of `general`, `map` and `cars` only the drawing parts are taken.
- PSX files that are pure platform are **not** copied: `pad`, `system` (memory map, CD),
  `sound/sound`, `sound/xaplay`, `sound/xmplay` + `xmcompat`, `fs`, `overlay_mcard`, `utils/ini`,
  `redriver2_psxpc.cpp`, `fmv`, `loadview`; the drawing-only files (`draw`, `models`, `texture`,
  `tile`, `sky`, `text`, `overlay`, `overmap`) neither — their jobs go to the PC drawing reading
  the PSX data.
- Where the same file name comes from both sides (`frontend/`, `flat/`, `main`, `glaunch`,
  `sound`, ...), the PSX step file keeps its name and the PC one is merged into it or renamed;
  decided per file at stage 2.
- **Keeping `psx-pc/` in step with `psx/`:** fixes of the step against the IDB are made in `psx/`
  (the reference) and carried over to `psx-pc/`; the generators (`psx/tools`) work on `psx/`.
  How the generated headers of `psx-pc/` are refreshed (the tools taking a target folder, or a
  copy script) is settled at stage 2.

## 10. Decisions

1. Fast Forward: `psx-port` keeps its `[A]`; `psx-pc` takes the `#ifdef PSX` code; the step
   check runs without Fast Forward (section 1).
2. `IVECTOR` for the PSX `VECTOR`, `IMATRIX` for `MATRIX` (section 6).
3. `Random` / `RandomInit`: game code, deterministic; the PSX ones stay (section 5).
4. Texts: `LANG.<language>` and `MISSION.<language>` of our own for all of them (section 8).
5. FMV: an STR player of our own (`FMV/strplay.c`) in place of `NFMV.EXE`.
6. `carnage`, `lamps`, `mirror` stay (a bonus later); `checkpoint` leaves for the PSX one.
7. File layout: a new folder `src_rebuild/psx-pc/` with its own project; `psx/` and
   `game6.4g/` stay as they are (section 9).
