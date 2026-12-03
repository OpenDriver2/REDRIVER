# psx-pc rendering: the PSX drawing code on the PC device

Stage 4 of [psx_platform_update.md](psx_platform_update.md). The PSX drawing code keeps its
logic (culling, OT indices, colours, UVs) and does not build primitives. Each `addPrim` site
becomes a call to the immediate API in `Engine/psxdraw.h`. That API draws through OpenGL on the
window of the PC engine. There is no PsyCross, no libgpu/libgte emulation and no VRAM.

## Files

| File | Owner | Contents |
|---|---|---|
| `psx-pc/Engine/psxdraw.c/.h` | `[A]` render | The API: per-OT command lists, draw state, float projection, `-screenshot`. |
| `psx-pc/D3DGlide/psx_gl.c/.h` | `[A]` render | The GL backend: index/CLUT textures, the shader, ABR blending. |
| `psx-pc/Engine/3dfx/tset.c/.h` | PC copy + `[A]` | The texture store: `InitTextureStore`, `LoadTPageImage`, `LoadClutImage`. The PC texture sets are kept under `#if 0`. |
| `psx-pc/Engine/3dfx/gfxinit.c/.h` | PC copy, `[D] [A]` | Device init, `StartOfFrame`/`EndOfFrame` (clear, swap). |
| `psx-pc/Engine/3dfx/polydraw.*`, `object.*` | PC copy | Entirely under `#if 0`, for the 3D path later. |
| `psx-pc/D3DGlide/*` (other files) | PC copy | Glide on OpenGL 3.1 (glad, SDL). `glide_gl.c` adds `gl_BeginExternalDraw`/`gl_EndExternalDraw`. |
| `psx-pc/shell.c/.h` | PC copy, `[D] [A]` | The window: `InitWindow`, `InitDisplay`, `HandleWinMessages`, `CloseGame`. |
| `psx-pc/pc_types.h` | `[A]` | The float `VECTOR`/`MATRIX` and `TextureSet` of the PC engine files. |

`driver.h` includes `Engine/psxdraw.h` and defines the PsyQ `getTPage`/`getClut` (and
`GetTPage`/`GetClut`) macros, so every game file can call `PD_*` directly. Files that load
textures include `Engine/3dfx/tset.h`.

## Frame flow

1. `host_main.c` sets the window size (1280x960, or `[render] windowWidth`/`windowHeight`) and calls `InitTextureStore`, `InitWindow`, `InitDisplay(2)` and
   `PD_Init` before `driver_main`. Without a display the game runs as before, without a picture.
2. The game draws: every `PD_Add*` call appends a command to the list of its OT index.
3. `SwapDrawBuffers` (game/system.c) calls `PD_EndFrame` and then `PD_BeginFrame`.
   - `PD_EndFrame` replays the lists (`PD_Flush`), saves the `-screenshot` frame, swaps
     (`EndOfFrame`) and pumps the SDL events (`HandleWinMessages`).
   - `PD_BeginFrame` clears (`StartOfFrame`).
4. `CopyFrameBuffer` calls `PD_KeepLastFrame`: the next frame starts from the last one
   (Fast Forward).
5. `DrawSync`/`VSync` stay as they were: the PC device has no queue to wait for. Closing the
   window calls `CloseGame`.

`-screenshot <file> <frame>` writes the shown frame number `<frame>` as a 24-bit BMP.

## Textures

- The PSX loads go to the texture store in place of `LoadImage`, with the same rects and data:
  - `LoadTPageImage(rect, data)` for page pixels;
  - `LoadClutImage(rect, data)` for CLUTs.
  The call sites are `LoadTPageAndCluts`, `LoadPermanentTPages`, `SendTPage` (spool),
  `ProcessPalletLump` and `LoadSky`.
- The store keeps:
  - 32 page areas of 64x256 halfwords (`tpage & 31`);
  - the CLUT words `(y << 6) | (x >> 4)`.
  It is a record of what was loaded, not a VRAM. Nothing draws into it, and `MoveImage`/`StoreImage`
  are not emulated.
- `psx_gl.c` uploads the changed pages and CLUT rows at flush time:
  - 4-bit and 8-bit pages become index textures, looked up through the CLUT in the shader;
  - 15-bit pages become direct RGBA.
- A primitive selects its texture with the PSX `tpage`/`clut` words and gives UVs in texels
  (0..255), as the primitive did.
- Colour `0x0000` is transparent. The STP bit decides which texels blend in semi-transparent
  primitives.

## The API (`Engine/psxdraw.h`)

Coordinates are those of the PSX draw area: 512x240, the PSX `x`/`y` after the geometry offset.
Colours are packed `0x00BBGGRR` (`PD_RGB(r, g, b)`). Flags:

- `PD_TEXTURED`: POLY_FT*/GT*; uses `tpage`, `clut` and `u`/`v`.
- `PD_GOURAUD`: one colour per vertex; otherwise vertex 0's colour is used.
- `PD_SEMITRANS`: setSemiTrans. The mode is the ABR in `tpage` bits 5-6.
- `PD_SHADETEX`: setShadeTex. The texel is not modulated.

| Call | PSX primitive |
|---|---|
| `PD_AddPoly(ot, 3 or 4, flags, tpage, clut, v)` | POLY_F3/F4/G3/G4/FT3/FT4/GT3/GT4. Quad vertex order as the PSX (0,1,2 + 1,2,3). |
| `PD_AddLine(ot, flags, v0, v1)` | LINE_F2/G2. |
| `PD_AddTile(ot, flags, x, y, w, h, rgb)` | TILE, TILE_1/8/16. |
| `PD_AddSprite(ot, flags, x, y, w, h, u, v, clut, rgb)` | SPRT, SPRT_8/16. Uses the current tpage. |
| `PD_AddDrawMode(ot, tpage)` | DR_TPAGE/DR_MODE. Sets the current tpage and ABR. |
| `PD_AddCallback(ot, func, data)` | Runs a function at that place in the order (for special cases). |

Semi-transparency (ABR):

| ABR | Result |
|---|---|
| 0 | 0.5B + 0.5F |
| 1 | B + F |
| 2 | B - F |
| 3 | B + 0.25F |

For textured primitives only STP texels blend; the others are opaque.

Projection for the drawing code is float (rule 5) and does not touch the step's GTE state:

- `PD_SetRotMatrix(IMATRIX *)`, `PD_SetTransVector`/`PD_SetTransMatrix`, `PD_SetGeomOffset`;
- `PD_RotTransPers` (rtps) and `PD_RotTransPers3` (rtpt): they return `sz >> 2` as
  RotTransPers does, and keep the GTE limits that the PSX tests rely on (screen xy clamped to
  -1024..1023, the division capped when `sz < scr_z / 2`).

The drawing code must not call the step's integer GTE functions (`ISetRotMatrix`, `MulMatrix0`,
...). They load the step's GTE registers and change the step.

### Depth rules

The 2D primitives (`PD_AddPoly`, ...) have no depth. The order is the PSX ordering table:

- OT indices are drawn from the highest to 0 (far to near, `ClearOTagR` + `DrawOTag`). Use the
  same index the PSX code passed to `addPrim` (the game uses 0..4223; the API accepts 0..8191).
- Within one index, the command added last is drawn first (`addPrim` links at the head).
- The draw state (current tpage, ABR) is replayed in that drawing order, as the GPU would:
  - textured polygons and `PD_AddDrawMode` set it;
  - untextured semi-transparent primitives and sprites use it.
- The 3D primitives below go into the same lists; the OT index orders them among the 2D ones and
  the transparent ones among themselves, the depth buffer does the rest.

## The 3D path

Everything that is in the world (buildings, roads, sprites, cars, wheels, shadows, debris, smoke,
lights, peds, markers) is drawn as the PC engine draws it (`object.c`, `polydraw.c`): in float,
at the window's resolution.

- The vertices reach the device in view space (`PD_VIEW`, float x y z with the PSX axes and the
  aspect of the camera matrix). The device projects them (`ofx + x * scr_z / z`, the same framing as
  the PSX), sub-pixel and with perspective-correct textures and colours, and clips them at the near
  plane (`PSXGL_NEAR` = 8) and the far plane.
- The depth is the view z (a w-buffer, as the PC's Glide device), `GL_LEQUAL`, cleared each frame.
  Opaque primitives write it; `PD_SEMITRANS` and `PD_NODEPTHWRITE` ones only test it; `PD_DECAL`
  moves the depth towards the eye and does not write it (for what lies on a surface drawn before:
  shadows, tyre tracks, road marks, as the PC's `grDepthBiasLevel`); `PD_NODEPTHTEST` only
  projects (the sky).
- `[render] bilinearFiltering` (default 1) filters the textures of the 3D primitives in the
  shader: the 4 nearest texels of the CLUT page, clamped to the u/v bounds of the primitive (no
  bleeding from the next texture of the page), the transparent texels left out.
- Car shadows and tyre tracks are the PC's (`game/shadow.c`): the detailed shadow grid over the
  ground height, and tracks (with front wheel smoke) from all 4 wheels kept in drawing-only
  buffers beside the PSX ones, which the step still makes.
- The camera is float: `IBuildWorldMatrix` gives the angles (`PD_SetCameraAngles`); when
  `inv_camera_matrix` was made some other way it is taken from that.

The calls:

| Call | Use |
|---|---|
| `PD_SetObjectRot(obj)` | rotation = camera × `obj` (an `IMATRIX` of the model: `matrixtable[yang]`, a car's matrix ...; `NULL` for the camera alone). Use it in place of `PD_SetRotMatrix(&CompoundMatrix[..])` / `face_camera` ... where the PSX multiplied the camera in. |
| `PD_SetObjectPos(wx, wy, wz)` | translation = camera × (world − `camera_position`). Use it where the PSX code rotated `pos - camera_position` by `inv_camera_matrix` into the translation. |
| `PD_RotTransPersV` / `PD_RotTransPersXYV` | as `PD_RotTransPers` / `PD_RotTransPersXY`, and the `PD_VIEW` of the vertex. The integer results stay for the PSX code's culling and OT indices. |
| `PD_TransformV(v, &view)` | the view vertex only. |
| `PD_AddPoly3(ot, n, flags, tpage, clut, v, p)` | `PD_AddPoly` with the positions `p[]` (view space); `v[]` gives u, v and the colours. |
| `PD_AddLine3(ot, flags, v0, v1, p0, p1)` | `PD_AddLine` in view space. |

`PD_SetRotMatrix` / `PD_SetTransVector` still set the same transform (from the integer matrix),
for code whose matrix is not camera × object.

Converting a 3D drawing site (example: `DrawTile` and `TilePolyF3/F4/FT3/FT4` in `game/draw.c`):

1. Where the code sets the drawing matrix and translation, also call `PD_SetObjectRot` and
   `PD_SetObjectPos` with the model's own rotation and world position (after the PSX loads, so the
   float transform is the one in use).
2. Where it projects vertices, keep the view vertex next to the screen one (a `PD_VIEW` array
   beside the `SXY` array, indexed the same way).
3. Emit with `PD_AddPoly3` / `PD_AddLine3`, same OT index, flags, tpage, clut, uv and colours.
4. Drop what the PSX did only for its rasteriser: screen-space subdivision of near polygons
   (affine texture warping), the 2D clipping of polygons at the near plane or the screen edges,
   the clamping of screen coordinates. The device clips. Keep the PSX culling (back faces, the
   frustum, distances), the OT index, colours, fog and lighting.
5. Sprites and billboards that the PSX built in screen space (smoke, lights, flares) become quads
   in view space: the centre through `PD_TransformV`, the corners offset in view x / y by the
   size the PSX used at that depth (`size * z / scr_z`).
6. Mark the function `[D] [A]` with a `// NOTE:` (the 3D path; what was dropped).

## Converting an addPrim site

1. Keep the code that computes the primitive: culling, projection results, colours, UVs and the
   OT index. Use `PD_RotTransPers*` in place of `RotTransPers*`/`gte_rtp*`.
2. Fill `PD_VERT`s (`x`, `y`, `u`, `v`, `r`, `g`, `b`) from what the code put into the primitive's
   fields. Call the matching `PD_Add*` with the OT index of `addPrim`, and `tpage`/`clut` taken
   from the same expressions.
3. Drop the primitive buffer bookkeeping (`current->primptr` advances, `setPolyFT4`, `addPrim`).
   Keep the PSX code under `#if 0` below, as `sky.c` does.
4. Mark the function `[D] [A]` with a `// NOTE:` that names the PD call that replaces the
   primitive.

Example: `PlotSkyPoly` and `DrawSkyDome` in `game/sky.c`.

## Keep the step unchanged

- **rand (rule 6):** every `rand()` the PSX drawing code calls stays, at the same place and as
  often, even if the result only affects the picture. One generator serves the step and
  drawing. Example: `InitDebris` (`main_cop_light_pos = rand() % 7`).
- **Game-state writes in drawing code stay:**
  - `drawCarMat` (`SetDrawCarMatrix` in `cars.c`, read by `PlaceCameraInCar` in `camera.c`);
  - the `gInvincibleCar` damage clear in `RenderGame` (`main.c`);
  - the debris tables: `debris_alloc` and `debris_rot_table` (built in `InitDebris`), and the
    `ground_debris` list (`AddGroundDebris`).
- **Pointer bits:** `FindSeated` passes the low byte of the `seated_pedestrian` pointer to
  `Random`. The PSX RAM and the heap blocks (`InitMemoryMap`, `game/system.c`) are 256-byte
  aligned, so that byte is the PSX one and does not depend on where the linker places the
  buffers.
- Check: `Driver.exe -replay 1 -stepdump <file>` must match the dump from before the change.

## Known gaps

- ABR 2 with textured primitives discards non-STP texels instead of drawing them opaque in the
  same pass.
- Recreating the GL context (fullscreen toggle) loses the `psx_gl` objects.
- Events are pumped only in `SwapDrawBuffers` (not in frontend loops that do not swap).
- `FadingScreen`/`gSkipPresent` are not handled yet in `SwapDrawBuffers`.
