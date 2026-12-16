# REDRIVER (Reverse-Engineered Driver)

### Information
- This is the original **Driver** (Reflections Interactive, 1999), PlayStation version (SLUS-00842) — an
  **AI-assisted decompilation**: the PSX executable is translated back to C function by function, with
  an AI agent working from the IDA database under the author's review.

- The PSX code as on the console (`src_rebuild/psx`), run on the PC through
  [PsyCross](https://github.com/OpenDriver2/PsyCross), is in the *psx-port* branch.
- This specific branch is a *psx-port-platform-update* - the PSX game on the engine of the PC version
  (`src_rebuild/psx-pc`: SDL, OpenGL, OpenAL), the game step kept as on the PSX, the drawing, sound and
  input of the PC made to read the PSX data. The branches below it add the PC render update, frame
  interpolation and game fixes on top of it.
- The game data is not included: the files of the PSX disc (the `DRIVER` folder) are needed.

### How is it done?
- An IDA database of the PSX executable with recovered names, types and data layout; the source
  tree is laid out like the original, and IDA function folders map to its files.
- The decompiled PC version (`src_rebuild/game6.4g`) gives the engine of `psx-pc`.
- The [REDRIVER2](https://github.com/OpenDriver2/REDRIVER2) reconstruction of Driver 2 (same
  engine), as well as [OpenDriverTools](https://github.com/OpenDriver2/OpenDriverTools) is used for orientation — names and meanings of constants, structure of tangled code.

### How to use
See [Wiki/Installation Instructions](https://github.com/OpenDriver2/REDRIVER2/wiki/Installation-instructions)

### How can I contribute?
See [Contributing to project](https://github.com/OpenDriver2/REDRIVER2/wiki/Contributing-to-project) page

### What's next
- Verify the decompilation against the original.

### Credits
- **Reflections Interactive** — the original game
- **GameLoft** - providing iOS version symbols bundled with executable
- **Fireboyd78** - mapping iOS symbols onto PC version executable
