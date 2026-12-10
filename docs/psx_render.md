# psx-pc rendering: the PSX game on the PC renderer

Stage 4 of [psx_platform_update.md](psx_platform_update.md). The PSX drawing code keeps its
logic (culling, colours, UVs, every `rand()` and game-state write) and does not build primitives.
What it drew goes to the PC renderer: the PC drawing functions (`DrawMap`, `object.c`,
`polydraw.c`, the PC sky, shadows and effects lists) adapted to read the PSX data, through Glide on
OpenGL (`D3DGlide/glide_gl.c`). There is no PsyCross, no libgpu/libgte emulation, no VRAM and no
ordering table in memory. How each part was ported: [psx_pc_render.md](psx_pc_render.md).

## Files

| File | Owner | Contents |
|---|---|---|
| `psx-pc/Engine/3dfx/tset.c/.h` | PC copy + `[A]` | The texture store (`InitTextureStore`, `LoadTPageImage`, `LoadClutImage`) and the Glide textures made of it (`SetPsxTexture`). The PC texture sets are left out. |
| `psx-pc/Engine/3dfx/gfxinit.c/.h` | PC copy, `[D] [A]` | Device init, `StartOfFrame`/`EndOfFrame` (clear, swap), `gBilinearFiltering`. |
| `psx-pc/Engine/3dfx/polydraw.*`, `object.*` | PC copy, `[D] [A]` | The PC model and tile drawing on the PSX models. |
| `psx-pc/D3DGlide/*` | PC copy + `[A]` | Glide on OpenGL 3.1 (glad, SDL); `gl_CopyFrontToBack`, the PSX page textures. |
| `psx-pc/game/testmath.c/.h` | PC part + `[A]` | `ooz_table`, the float camera (`BuildWorldMatrix`, `SetFloatCameraAngles`). |
| `psx-pc/game/debris.c` | PSX + `[A]` | The effects list (`EfxAddPoly`, `DisplayEffects`). |
| `psx-pc/game/draw2d.c/.h` | `[A]` | The 2D (HUD, maps, text) through Glide (`D2_*`, `D2_DrawFrame`). |
| `psx-pc/Engine/mdec.c/.h` | `[A]` | MDEC pictures (bitstream versions 2 and 3): to 15 bit colours the credits photos (`cred/credits.c`), to 24 bit the frames of the videos. |
| `psx-pc/FMV/strplay.c/.h` | `[A]` | The videos, `NFMV\<n / 10>\RENDER<n>.STR` as raw sectors (RIFF CDXA, as the XA files): the player of `PlayRender` (`game/fmv.c`) in place of `NFMV.EXE`. The sound is the XA stream on the same file. `-nofmv` turns them off. |
| `psx-pc/shell.c/.h` | PC copy, `[D] [A]` | The window: `InitWindow`, `InitDisplay`, `HandleWinMessages`, `CloseGame`. |
| `psx-pc/pc_types.h` | `[A]` | The float `VECTOR`/`MATRIX` and `TextureSet` of the PC engine files. |

`driver.h` defines the PsyQ `getTPage`/`getClut` (and `GetTPage`/`GetClut`) macros. Files that
load textures include `Engine/3dfx/tset.h`.

## Frame flow

1. `host_main.c` sets the window size (1280x960, or `[render] windowWidth`/`windowHeight`, and
   `[render] fullscreen`; saved on exit) and the filter (`[render] bilinearFiltering`, default 1, `gBilinearFiltering`), calls
   `InitTextureStore`, `InitWindow`, `InitDisplay(2)`, clears the first frame (`StartOfFrame`)
   and runs `driver_main`. Without a display the game runs as before, without a picture.
2. The game draws (`DrawGame`, `RenderGame`, game/main.c):
   - the world, cars, peds, objects, the sky, shadows go to Glide at once, ordered by the depth
     buffer (`1 - 64 * oow`, a w-buffer as the PC's Glide device, `GR_CMP_LEQUAL`);
   - the effects (debris, smoke, lights, flares, haze ...) go to the effects list (`EfxAddPoly`),
     drawn by `DisplayEffects` after `RenderGame`;
   - the 2D goes to the groups of `draw2d.c` (`D2_Add*`).
3. `SwapDrawBuffers` (game/system.c): the last frame copied back first when `CopyFrameBuffer`
   asked (Fast Forward, `gl_CopyFrontToBack`), the 2D of the frame (`D2_DrawFrame`), the
   `-screenshot` frame saved, the frame shown (`EndOfFrame`), the SDL events pumped
   (`HandleWinMessages`), the next frame cleared (`StartOfFrame`).
4. `DrawSync`/`VSync` stay as they were: the PC device has no queue to wait for. Closing the
   window calls `CloseGame`.

`-screenshot <file> <frame>` writes the shown frame number `<frame>` as a 24-bit BMP.

## Order

The PSX ordering table is not kept; what it ordered is ordered so:

- the 3D (world, models, sky) by the depth buffer, as the PC;
- the effects list by the PSX OT index of each primitive, from the highest, within one index the
  one added last first (as `addPrim` links at the head and `DrawOTag` of a `ClearOTagR` table
  draws); screen-space ones (`EFX_SCREEN`) at the depth of their OT index;
- the 2D groups (one per run of `D2_Add*` calls at one OT index) the same way, after all the 3D;
  the `D2_DRAWPRIM` groups (the PSX `DrawPrim`) last, in the order of the calls. The draw state
  (current tpage, ABR, draw area) is replayed in that order, as the GPU would.

Semi-transparency (the PSX ABR in tpage bits 5-6) is the PC blend of polydraw.c:

| ABR | PSX | PC |
|---|---|---|
| 0 | 0.5B + 0.5F | constant alpha 0.5 (`TRANS_HALF`) |
| 1 | B + F | additive |
| 2 | B - F | subtractive `B * (1 - F)` |
| 3 | B + 0.25F | `TRANS_QUARTER` |

## Textures

- The PSX loads go to the texture store in place of `LoadImage`, with the same rects and data:
  `LoadTPageImage(rect, data)` for page pixels, `LoadClutImage(rect, data)` for CLUTs. The call
  sites are `LoadTPageAndCluts`, `LoadPermanentTPages`, `SendTPage` (spool), `ProcessPalletLump`
  and `LoadSky`.
- The store keeps 32 page areas of 64x256 halfwords (`tpage & 31`) and the CLUT words
  `(y << 6) | (x >> 4)`. It is a record of what was loaded, not a VRAM: nothing draws into it,
  and `MoveImage`/`StoreImage` are not emulated.
- `SetPsxTexture(tpage, clut)` makes the 256x256 Glide texture of a page in its colour mode with a
  CLUT (ARGB 1555, as the PC's 16 bit copies of its 8 bit sets; texel 0x0000 not drawn, the PC
  alpha test), cached and made again when its page area or CLUT colours change.
- With `gBilinearFiltering` the 3D is filtered; the sky and the effects take their texture
  coordinates half a texel in from the edges (the PSX pages hold many pictures). The 2D is
  filtered too (not the overhead map): its alpha is the coverage of the drawn texels
  (`gl_SetCoverage`, glide_gl.c), so the edges blend in and semi-transparency works with the filter.
- The STP bit: a texture is made in parts (`SetPsxTexturePart`: all texels, those without STP,
  those with it). A semi-transparent textured 2D primitive is drawn twice: the texels without STP
  opaque, those with STP blended, as the PSX.

## Converting a drawing site

The PC function the PSX one stands for is adapted (see [psx_pc_render.md](psx_pc_render.md)):

1. Keep the PSX code's culling and every game-state write and `rand()`; its integer projection
   only where the step or the culling reads it (`EfxRtps`, `DrawLcir`, the `Fx*` helpers of
   debris.c: they never load the step's GTE).
2. Draw through the PC code: `DrawObject` / `BeginGlideModel` + `DrawGlidePoly` for models,
   `EfxAddPoly` for effects, `PcViewPoly` / `PcScreenQuad` for shadows and the sky, `D2_Add*` for
   the 2D.
3. Do not keep the PSX code (it is in `src_rebuild/psx/`); mark the function `[D] [A]` with a `// NOTE:` saying what draws
   now.

The drawing code must not call the step's integer GTE functions (`ISetRotMatrix`, `MulMatrix0`,
...). They load the step's GTE registers and change the step.

## Keep the step unchanged

- **rand (rule 6):** every `rand()` the PSX drawing code calls stays, at the same place and as
  often, even if the result only affects the picture. One generator serves the step and
  drawing. Example: `InitDebris` (`main_cop_light_pos = rand() % 7`).
- **Game-state writes in drawing code stay:**
  - `drawCarMat` (`SetDrawCarMatrix` in `cars.c`, read by `PlaceCameraInCar` in `camera.c`);
  - the `gInvincibleCar` damage clear in `RenderGame` (`main.c`);
  - the debris tables: `debris_alloc` and `debris_rot_table` (built in `InitDebris`), and the
    `ground_debris` list (`AddGroundDebris`);
  - what `DrawMapPSX` writes for the cells of the PSX window (`cop->pad`, ground debris, animated
    objects, the barrel globals; see psx_pc_render.md).
- **Pointer bits:** `FindSeated` passes the low byte of the `seated_pedestrian` pointer to
  `Random`. The PSX RAM and the heap blocks (`InitMemoryMap`, `game/system.c`) are 256-byte
  aligned, so that byte is the PSX one and does not depend on where the linker places the
  buffers.
- Check: `Driver.exe -replay 1 -stepdump <file>` must match the dump from before the change.

## Known gaps

- The STP bit (per-texel semi-transparency) is kept in the 2D only: a semi-transparent textured 3D primitive
  blends all its texels.
- A 2D primitive is over all the 3D, whatever its OT index.
- Events are pumped only in `SwapDrawBuffers` (not in frontend loops that do not swap).
- `FadingScreen`/`gSkipPresent` are not handled yet in `SwapDrawBuffers`.
- More, found in play: [psx_pc_render.md](psx_pc_render.md) "Known issues".
