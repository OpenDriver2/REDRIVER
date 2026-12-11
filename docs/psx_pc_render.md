# psx-pc: the PC renderer on the PSX content

Rule of the platform update (user, 2026-12-04): the PC renderer is adapted to the PSX content, and
that covers the whole drawing chain: `DrawMap`, `DrawCellObject*`, `DrawObject*`, polydraw, the
textures and so on are the PC functions (game6.4g `map.c`, `Engine/3dfx/object.c`, `polydraw.c`,
`tset.c`, `D3DGlide/glide_gl.c`) made to read the PSX data. No PSX draw function with PC features
bolted on, no "PSX pass + PC pass" hybrids: one function, as on the PC.

The models are drawn **as they are, without conversion**: the PC `ConvertModelToInternalFormat` is
not used. The PC draws polygon by polygon (a draw function per polygon type, triangles straight to
Glide); only whole objects are kept in lists (water, transparent, alpha, neon, shadows). The PSX
model vertices (`SVECTOR`) are cast to float where the PC reads its `VECTOR4` (`GetVertex`), and the
draw functions read the PSX polygon layouts.

All the drawing goes through the PC code now; the PD path (`Engine/psxdraw.c`,
`D3DGlide/psx_gl.c`) and the ordering table are removed (2026-12-04). The frame:
[psx_render.md](psx_render.md).

## The PSX models of the world

The PSX drawing code named below is in `src_rebuild/psx/` (psx-pc no longer has it).

| Kind | Which | Layout (see the PSX drawing code) |
|---|---|---|
| Tiles | `shape_flags & (SHAPE_FLAG_WATER \| SHAPE_FLAG_TILE)` or `flags2 & (MODEL_FLAG_PATH \| MODEL_FLAG_GRASS)` | `game/tile.c` (DrawTILES, Tile1x1, TileNxN, Tiles_DrawFlatModel*, PlotBuildingModel): polygons of 3 / 4 / 5 words, the handler of each picked by 3-bit modes in the words after the MODEL (0x24, 0x28), the subdivision words from 0x2C (`SubDivisionArrays`: 9 points and uvs per quad), LOD by `Low2HighDetailTable` / `Low2LowerDetailTable` |
| Buildings | the other non-sprite models of the cells | `game/draw.c` DrawTile and TilePoly*: `point_normals` is a table of plane groups (3 plane normals and distances per light block, a header word per group: poly count, run words, colour index, bit 31 near), polygons F3 / F4 / FT3 / FT4 of 2 / 3 / 4 / 4 words |
| Sprites | `SHAPE_FLAG_SPRITE` | `game/draw.c` Asm_PlotSprite: camera-facing quads, `SPR_TPAGE` / `SPR_CLUT`; shadows by day (addSpriteShadow) |
| Generic | cars, smashables, events, ... | `game/draw.c` PlotMDL_less_than_128 / RenderModel: the type byte `& 0x1F`, `PolySizes` (draw.c), the handlers DrawPOLY*_1/_2 (draw.c 0x89FFC table) |

The tiles are drawn from the polygons of the model at any distance. The 3x3 grids of
`SubDivisionArrays`, which the PSX drew past 2000, are not used: they are smaller than the model and left
a gap at the kerbs.

The detail distances are the PC's: the tiles have no low detail (`building_near_dist` /
`building_far_dist`, set in `game/glaunch.c`), the low detail cars and pedestrians start at view
depth 15000 (`DETAIL_DISTANCE`, `game/camera.h`; the PSX 10000). The smoke, fire and water of a car
still end at the PSX distance: they use `rand` and change the game state.

The textures of a polygon are a PSX texture page and CLUT (`texture_pages[]`, `texture_cluts[][]`,
the tpage word: bits 0-4 the page area, 5-6 ABR, 7-8 the colour mode).

## Contracts

The skeleton (live parts at the top of the files, building) fixes these; a package changes a
contract only in its own files and says so in its report.

- **Types:** `MODEL`, `CELL_OBJECT`, `SVECTOR`, ... are the PSX ones (`dr_types.h` via `driver.h`);
  the PC-only types are in `pc_types.h` (`VECTOR4`, float `MATRIX`, `VERTEX`, Glide).
- **Float camera** (`game/testmath.h`): `camera_matrix_f`, `inv_camera_matrix_f`,
  `camera_position_f`. The PSX step has integer globals named `camera_matrix`,
  `inv_camera_matrix`, `camera_position`, so the PC ones carry `_f`. Made every frame from the PSX
  camera by package M. View space is the PSX one: x right, y down, z forward;
  `MatrixRotate(v)` (rows: `out.x = x*m[0][0] + y*m[1][0] + z*m[2][0]`) with
  `CurrentRotationMatrix = &inv_camera_matrix_f` takes a world vector relative to the camera into
  view space, so `inv_camera_matrix_f.m[j][i] = inv_camera_matrix.m[i][j] / 4096`.
- **Projection** (`game/asmmath.c`, PC float math): `MatrixRotate`, `MatrixRotateB`,
  `VertexRotate`, `VertexRotatePers` (`ooz_table` of `game/testmath.c`, `DIST`, `screen_xmid` /
  `screen_ymid`, `VERTEX_SNAPPER`) as on the PC; Glide screen vertices with `oow`.
- **Object drawing** (`Engine/3dfx/object.h`): `DrawObjectOS`, `DrawObjectOSReuseMatrices`,
  `DrawObjectOSUseAxisChecks`, `DrawBoatModel` take the PSX `MODEL *`, `yang` = the PSX
  `cop->yang & 0x3F` (64 angles of 64 units, `matrixtable`), `pos` = the model position relative
  to the camera rotated into view space (`MatrixRotate` with `inv_camera_matrix_f`), `clip_mode`
  0 / 1 near / 2 far, as `FrustrumCheckFar` returns (0: not drawn). They recognise the model kind
  (table above) themselves. `x_trans` ..., `CurrentRotationMatrix`, `input_vertices_ptr`
  (`SVECTOR *`), `do_clipping`, `FlipX` are the model being drawn.
- **Polygons** (`Engine/3dfx/polydraw.h`): `polyblock` the polygon being drawn (each draw function
  steps past it), `conv_points`, `force_transparency`, the generic tables
  `PolygonDrawFunction_Glide` / `ClipNearPolygonDrawFunction_Glide` /
  `ClipFarPolygonDrawFunction_Glide[56]` by the PSX type byte. The building / tile / sprite
  polygon draw functions are package R's own.
- **Textures** (`Engine/3dfx/tset.h`): `SetPsxTexture(tpage, clut)` makes the texture of that page
  and CLUT the current Glide texture.

## Packages

Status (2026-12-04): T, R, M and wave 2 (A, B, E, S, H) are done, and PD and the OT are removed.
The world, cars, peds, objects, effects, sky, shadows and the HUD draw through Glide; the 2D groups
are drawn at the end of the frame in the PSX OT order (`D2_DrawFrame`). The dead PSX map drawing
(`DrawTile`, `TilePoly*`, `Tile_*`, `DrawAllBuildings`, `tile.c` DrawTILES and its helpers) and the
PSX model polygon handlers (`DrawPOLY*`, `PolygonDrawFunction`, `modelPolyDrawFuncs`) are removed
from psx-pc.

The contracts wave 2 added:
- `Engine/3dfx/object.h`: `DrawObject` (a PSX MODEL under its own float matrix), `DrawCarModel(car,
  matrix, pos, clip_mode, ghost)`, `DrawWheelModel`, `DrawCarLowModel`, `PsxToFloatMatrix`.
- `Engine/3dfx/polydraw.h`: `poly_clip_mode`, `DrawPsxViewPoly` (a textured polygon given in view
  space), `SetupCarShine` / `DrawCarShine` (per car).
- `game/draw.h`: `BeginGlideModel` / `EndGlideModel`, `DrawGlidePoly`, `GlideAbrTrans`,
  `SetModelDrawObject` / `SetModelDrawView` (the transform of the next `PlotMDL_less_than_128` /
  `Asm_PlotSprite`).
- `game/debris.c`: the PC effects list (`EfxAddPoly`; `DisplayEffects` at the end of `HandleDebris`
  and after `RenderGame` in `DrawGame`), `EfxScreenPoint` for PSX screen points.
- `game/shadow.c`: `PcSetTexturedState`, `PcSetFlatState`, `PcSetTrans`, `PcViewPoly`,
  `PcScreenQuad` (sky.c uses them).
- `game/draw2d.c/h`: the 2D through Glide (`D2_*`, the PSX primitives' arguments, PSX OT order;
  `D2_DrawFrame` from `SwapDrawBuffers`).
- The HUD and its text are on the 640 x 480 of the PC HUD (`D2_SetHud`), with the positions and sizes
  of the PC: the bars (`HUD_BAR_*`, `overlay.h`), the overhead map (`HUD_MAP_*`, `overmap.h`), the
  compass, the cop indicators, the counters, the timer, the mission messages, the pause menu and the
  menus at the end of a game (`PAUSE_ROW_Y`, `pause.c`), the film director (`ICON_POS`,
  `CAMERA_BAR_*`, `director.c`), the full screen map (`SetFullscreenMapTransform`, `overlay.c`), the
  save slots (`SLOTS_*`, `saves.c`) and the motel (`DrawMotelMenu`, `MyDrawIcon`: all in the middle, as
  the PC motel). The order, the colours and the semi-transparency
  stay those of the PSX. On a window wider than 4:3 this space keeps its proportions, and an item stays
  at its side (`D2_HUD_LEFT`, `D2_HUD_CENTRE`, `D2_HUD_RIGHT`).
- The motel options are the PC menus (`flat/moteloptions.c`: Detail, Sound, Control, Gameplay) with the
  settings psx-pc has, saved into `config.ini` (`config.c` `config_switches`). The Detail switches only
  stop the drawing (`gDrawShadows`, `gDrawSmoke`, ...): the game step stays the same with them off.
  The Detail and Sound screens of the frontend (`frontend/pcoptions.c`, `soundoptions.c`) have the same
  settings.
- The pause menus have the rows of the PC ones: Sound Setup and Gfx Details (`game/pauseoptions.c`, the
  settings of the motel) in place of the PSX volume rows, Show Map grey without a map, Exit under Enter
  Score after a record. Save Game after a mission stays from the PSX (the PC does not have it there).
- The text of the other screens (the interview) is still on the PSX 512 x 240 screen, but as high as
  on the PC, in the middle of its line (`D2_SetTextLine`, `FONT_ASPECT`): the PSX screen draws the same
  font about 1.5 times higher.
- `game/testmath.h`: `SetFloatCameraAngles` (from `IBuildWorldMatrix`), the source of the float
  camera `BuildWorldMatrix` makes.
- `Engine/3dfx/gfxinit.h`: `gBilinearFiltering` (`[render] bilinearFiltering`).
- With the bilinear filter the sky and the 2D take their texture coordinates half a texel in from
  the edges (the PSX texture pages hold many pictures).
- A filtered glyph (`D2_SetGlyph`) is drawn from a copy with undrawn texels around it (`GetPsxGlyph`,
  `tset.c`), as the glyphs of the PSX fonts touch each other: its edges are soft, its texels all of one size.
- `D2_SetOnTop`: the pause menus are drawn over the HUD and the map, as on the PC.
- The street lamps are those of the PC levels (the lamps lump): the range, the colour and the height
  under the road by lamp post model (`AnimObjectLamp`, `game/objanim.c`). The PSX levels have no lamps
  lump, so every lamp post has its lamp. At dawn and dusk they fade with `NightAmbient` (`SetLampDawnScale`).
- LA has the night in its textures and `gNight` 0: `LampsOn` is true there, and the lamps brighten the
  textures above their own colours (`lamps_on_night_textures`, `gl_SetBrightColours`).
- The lamps fall off as the inverse square at twice the range and light each pixel in the shader, as
  game6.4g (`OPENDRIVER_SMOOTH_LAMPS`, `OPENDRIVER_PIXEL_LIGHTS` in `pc_types.h`): `polydraw.c`
  `SetLampVertex` puts the camera space point and `PIXEL_LAMP_MARK` into the draw vertex of an opaque
  polygon, `glide_gl.c` `SyncLamps` gives the shader the lamps. The bright colours of LA go into the shader too.
- The game display takes the size of the window between frames (`FollowWindowSize`, `ResizeDisplay`,
  `gl_ResizeDevice`), not after a frame drawn over the last one. Wider than 4:3 the view widens
  (`wide_aspect`) and the HUD goes to the sides (`D2_SetHud`); the frontend, the loading and splash
  screens and the videos stay 4:3 in the middle (`D2_OVER_WINDOW_4_3`).
- 60 frames a second (`OPENDRIVER_INTERPOLATE`, `[render] interpolation`, `game/interp.h`): the step stays at
  30 Hz as the PSX; between two frames of the game one more is drawn (`InterpDrawFrame`, called by
  `GameLoop` before `RenderGame`), paused (`pauseflag` 1, `interp_frame` 1), with the camera, the cars
  (`interp_cars.c`), the pedestrians, events and objects (`interp_world.c`) and the effects (`interp_fx.c`)
  half way between the last two steps, kept before the step (`INTERP_KEEP`) and put back after the frame
  bit for bit (`INTERP_RESTORE`). What the drawing writes anyway (rand, `drawCarMat`, the light trails,
  the HUD timers, `cop->pad` in `DrawMap` ...) is kept or tested with `interp_frame`, as the mirror tests
  `poly_mirror_view`; the 2D the step draws (the fly-by bars, the mission texts) is drawn again
  (`D2_AddStepKept`). Not in Fast Forward, a pause, after a cut or a jump of the camera. In the motel
  (`InterpMotelFrame`) the camera and the fade are blended and the 2D of the frame before is drawn again.
- The tyre tracks are drawn with the PSX blend B - F (`gl_SetSubtract`): the PC blend does not show on
  the dark roads of LA.
- The rear view mirror is drawn as on the PC: `DrawRearViewMirror` calls the drawing functions of the main
  view again with its camera. Meanwhile `pauseflag` is 1, so the PSX functions move nothing, and
  `poly_mirror_view` is 1 (the PC `FlipX`): a drawing function that changes the game in a pause too (`rand()`, the
  light streaks, `cop->pad`) has to test it, or `KeepMirrorState` (`game/mirror.c`) has to put the value back.
- `DrawGame` (the pause menu, the fades) calls `HandleDebris` paused, so the smoke, the debris and the
  birds stay in the picture; the PSX left them out.

Each package owns its files; nobody edits another package's files. Shared needs go into the report.

### T - textures (`Engine/3dfx/tset.c/h`, `D3DGlide/glide_gl.c/h`)

- `SetPsxTexture(tpage, clut)`: the 256 x 256 texture of the page in its colour mode (4 bit, 8 bit
  through the CLUT; 15 bit direct), made as the PC makes its 16 bit copies of 8 bit sets (one per
  palette): ARGB 1555, texel 0x0000 not drawn (alpha 0, the PC alpha test), the rest alpha 1.
  The page data and CLUTs are in tset.c (`tpage_area`, `clut_data`, `tpage_version`).
- A cache of the (page, mode, CLUT) textures, made again when their page area or CLUT colours
  change; the glide_gl side selects it the way glide_gl selects its textures (filtering by the PC
  setting, the batch flushed on a change).
- The STP bit (per-texel semi-transparency of the PSX) has no place in the PC model: a NOTE.

### R - models (`Engine/3dfx/polydraw.c/h`, `Engine/3dfx/object.c/h`, the PC float section of `game/asmmath.c/h`)

- polydraw: the Glide draw functions of the PC (no D3D) adapted to the PSX polygons: `GetVertex`
  from `SVECTOR`, the off screen tests, colour combine, `SetTransparency` (PSX ABR: 0 B/2+F/2,
  1 B+F, 2 B-F, 3 B+F/4, from the polygon's code and tpage), near and far clipping
  (`ClipTestScale*`, `FarClipTestScale*`, `ProjectClipPoly`, `DrawClipFan`), textures by
  `SetPsxTexture`. Draw functions for every PSX layout of the table above: generic (the 56-entry
  tables), buildings, tiles (with the LOD tables), sprites.
- object.c: `DrawObjectOS*`, `DrawBoatModel` on the PSX models (the kind dispatch, the plane
  groups of the buildings as the PC's "first polygon of the normal" back-face test, PC lighting
  from the plane normals and `ambient_light_level`, the axis precalcs), `FrustrumCheckFar` /
  `SetupFrustrum` / `SetFrustrumClip` (the PC frustum and far clip), the float rotation matrices of
  the 64 PSX angles (from `matrixtable`, transposed / 4096 as the camera).
- Sprites drawn as the PC draws them, with the PSX sprite data.

### M - map and frame (`game/draw.c` DrawMap part, `game/testmath.c/h`, `Engine/3dfx/gfxinit.c/h`, `game/main.c`, `game/pad.c`, `input.c/h`, `host_main.c`, `Engine/psxdraw.c/h`, `D3DGlide/psx_gl.c/h`)

- The float camera every frame (`BuildWorldMatrix` of the PC on the PSX camera), the viewport and
  `ooz_table` (`ResetViewport`, `PreCalculateOOZ`), `far_clip` and the PC far fade / fog
  (`SetFrustrumClip` is R's; M calls it), the far clip keys of the PC (`CheckMiscKeys`: F1 / F2)
  and `[render] drawDistance`, the ambient light of the PSX night / rain.
- `DrawMap` = the PC `DrawMap` (map.c 0x4f0a14): the view arc (made in code every frame, see
  mirror.c `CalculateNormalViewArc`), the PVS (the PSX `CurrentPVS` is 19 x 19, `pvs_square`), the
  draw types from the PSX shape flags, `DrawCellObject` / `DrawCellObjectCheckIfRoad`, the lists
  drawn after (`DrawWater`, `DrawTransparentObjects`, alpha, shadows) in the PC frame order.
- The game state the PSX `DrawMapPSX` writes stays 1:1 (the step reads it): `ControlMap` and the
  rest of `SetupDrawMapPSX` once a frame; for the cells of the PSX window (19 x 19, the first and
  last 4 rows clipped by 4..1 cells, the PSX view planes, the PVS) in the PSX order (rows, then
  columns, both ascending): `cop->pad`, `ground_debris` (`AddGroundDebris` calls `rand()`),
  `treecount` / `alleycount`, `anim_obj_buffer` with its limits (`DrawAnimatingObject` calls
  `rand()`), `tile_overflow_buffer` (it is `cell_list_buffer`), the barrel globals as DrawMapPSX
  leaves them. Whether an object is drawn this frame is a mark of the drawing's own.
- The far clip / fade is the PC one (`SetFarFade`, `gl_SetFarFade`).

## Wave 2: the rest of the drawing

Everything that still draws through PD moves to the PC code the same way (the PC function, made to
read the PSX data, drawn through Glide). The files of T / R / M not listed below
(`Engine/3dfx/tset.c`, `gfxinit.c`, `D3DGlide/*`, `Engine/psxdraw.c`, `game/testmath.c`,
`game/main.c`, `game/tile.c`) are the integrator's: say in the report what you need there. Glide
state shared by all: `last_state`, `last_trans_on` (gfxinit.h) - a file that sets the colour
combine or the blend itself sets them as the PC does (or to -1) so polydraw sets its own again.
What the PD drawing does to the game state (`rand()` calls, writes the step reads) stays, in the
same order (`docs/psx_render.md` "Keep the step unchanged"). PD is not removed in this wave: a
function moved to Glide simply stops calling PD.

| Package | Files | The PC code |
|---|---|---|
| A models | `Engine/3dfx/object.c/h`, `Engine/3dfx/polydraw.c/h`, `game/cars.c`, `game/motion_c.c` | `DrawCarModel`, `DrawObject`, wheels, `DrawCarShine`, peds (`DrawCiv`, motion capture bodies) on the PSX models |
| B world objects | `game/draw.c` (not DrawMap and its helpers), `game/targets.c`, `game/smashable.c`, `game/objanim.c` | shiny objects, events (`DrawEventModel*`), `RenderModel` / `PlotMDL_less_than_128` callers, `DrawLevel5FixedMesh`, smashable sprites, sprite shadows (`addSpriteShadow`): `DrawObjectOS*`, `DrawGenericModelOS`, the PC lists (alpha, shadow) |
| E effects | `game/debris.c`, `game/effects.c`, `game/job_fx.c` | PC `debris.c` and its draw lists: debris, smoke, sparks, water, lights, flares, lens flare, birds, haze, round shadows, pools; `SetFarFade(0/1)` around them as the PC |
| S sky, shadows | `game/sky.c`, `game/shadow.c` | PC `sky.c` (dome, horizon, sun), PC car shadows and tyre tracks |
| H HUD, 2D | `game/overlay.c`, `game/overmap.c`, `game/text.c`, `game/director.c`, `game/loadview.c`, `mission/mission.c` | PC 2D through Glide (`overlay.c`, `text.c`, the map): fonts, bars, compass, the overhead and full screen map, on the PSX textures (`SetPsxTexture`) |

The dead PSX map drawing (`DrawTile`, `TilePoly*`, `tile.c` DrawTILES and its helpers) was removed by
the integrator after the wave, with PD and the OT.

## Rules for the packages

- Read the worktree `CLAUDE.md`, `docs/psx_platform_update.md`, `docs/psx_render.md` and this file.
- The PC reference is `D:\Projects\OpenDriver1\Driver\src_rebuild\game6.4g`; the PSX reference
  the psx-pc files themselves (`game/draw.c`, `game/tile.c`). Never edit `psx/`, `game6.4g/` or the
  reference repositories; never touch the IDB.
- A PC function adapted keeps its PC address mark: `// [0xADDR] [D] [A]` with a `// NOTE: [A]
  psx-pc: ...` saying what reads the PSX data; the PC original is not
  kept in the file (it is in `game6.4g/`). New functions are `// [A]`. Guesses are
  `// NOTE:` and go into the report.
- Build with `T:\Temp\claude\s\063762965906\scratchpad\build_lock.ps1` (PowerShell; `-Premake`
  when you add a file); keep your files compiling whenever you build. An error in a file you do
  not own: wait and build again, or report it.
- Do not run the game; do not commit; no git commands that change the worktree (checkout, stash,
  reset, add). Write scripts with the Write tool (Bash heredocs collapse backslashes).

## Known issues

Found in play (2026-12-04), to do later:

- Bleeding on the car shadow (the CARSHAD texture with the bilinear filter: no half-texel inset).
  Fixed (`ShadowTexRange`, shadow.c), not checked in play yet.
- Mission 122: the car wheels are drawn wrong. Fixed: the San Francisco wheel rim has uv0 = uv2,
  which only the PSX split of a quad (v0 v1 v3, v1 v2 v3) draws right; `DrawWheelPolys` draws
  the wheel quads so. Other PSX quads are still drawn as a fan from v0 (`DrawPsxPoly`).
- Semi-transparency of the textures (the text) was gone since the drawing moved to the PC
  functions. Fixed in the 2D: the STP bit per texel (`SetPsxTexturePart`, two passes in draw2d.c).
  The 3D still blends a semi-transparent polygon as a whole.
- The text should be filtered as the 3D; only its semi-transparency does not work with the filter
  (the 2D is point sampled for now, `draw2d.c` `D2_SetState`). Fixed: filtered, with the
  coverage alpha (`gl_SetCoverage`).
