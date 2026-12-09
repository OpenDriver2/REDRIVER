# OpenDriver1 / Driver — the PSX port (branch `psx-port`)

Reply in the user's language. This file and `docs/` are kept in English.

The Driver 1 PSX code (SLUS_00842) is reconstructed in `src_rebuild/psx/` from the IDA database —
one `.c` per IDA folder — built as a Windows x86 `Driver.exe` on PsyCross, with the same sources
still buildable with PsyQ for the original PlayStation. The PC rebuild tree (`src_rebuild/game6.4g/`)
belongs to the other project; do not touch it here.

## Before editing

1. Read this file, [docs/psx.md](docs/psx.md) and [docs/psx_agents.md](docs/psx_agents.md).
2. Run `git status --short`. The worktree is shared and often dirty; assume every existing change
   belongs to the user or another agent.
3. Read [docs/COMMIT_MESSAGES.md](docs/COMMIT_MESSAGES.md) before committing.
4. Check whether another agent is working on the same files. Partition the work (by source file)
   or coordinate before editing overlapping code. The IDA database is shared too (one `ida-mcp`
   session).
5. At the start of each new task in a long-running session, and always right before committing,
   check whether this file or the docs you rely on changed since you read them
   (`git status --short -- CLAUDE.md docs/`, `git log -1 --format=%h -- CLAUDE.md docs/`).
   Re-read any that changed and follow the current version; other agents may update the rules
   in parallel sessions.

## Docs

| File | Contents |
|---|---|
| [docs/psx_platform_update.md](docs/psx_platform_update.md) | The plan of this branch: the PC engine with the PSX content, the PSX game step 1:1 |
| [docs/psx_inventory.md](docs/psx_inventory.md) | Stage 1 of the plan: the game loop, the step boundary, step and drawing, rand, PsyQ, types, content, texts, file layout |
| [docs/psx.md](docs/psx.md) | Generated files, declarations, primitives, GTE, memory, file I/O, mission scripts (`dmstool.py`), host glue, PsyCross pitfalls |
| [docs/psx_agents.md](docs/psx_agents.md) | Agent workflow: sources of truth, per-function steps, Hex-Rays pitfalls, [A] cases, in-game testing, current state and open tasks |
| [docs/architecture.md](docs/architecture.md) | The PC rebuild: main flow, Glide pointer table, CPU-drawn frontend, input/timing, data blocks per file |
| [docs/building.md](docs/building.md) | premake build, running from `data\`, windowed mode, input |
| [docs/COMMIT_MESSAGES.md](docs/COMMIT_MESSAGES.md) | Commit message format and the review-before-commit procedure |

## Key rules

- The IDB is **the** reference: every function and data item is checked against it. The agent never
  saves the IDB, and changes it (types, prototypes, names) only when the user asks — a wrong type is
  fixed in the IDB and the C side regenerated, not patched by hand.
- REDRIVER2 (`D:\Projects\OpenDriver2\ReDriver2\code\src_rebuild`) is the model for structure, names
  and types; code identical to it may be copied as is. The Driver PC rebuild is a second reference for
  orientation only — never copy PC code. Never modify the reference repositories.
- Generated files (`dr_types.h`, `dr_data.c/h`, `stubs.c`, the module headers, `dr_game.h`) are not
  edited by hand; regenerate with `sh psx/tools/regen.sh` (see psx.md). Files in `excluded.txt` are
  out of the build until reviewed.
- No magic numbers: shared engine limits grounded in the IDB data sizes live in `dr1limits.h`
  (names mirror ReDriver2's `dr2limits.h`), per-module tuning sits at the top of its module,
  felony values in `felony.h`. When translating a function, look up the constant that already
  exists and use it; add a new named constant when a number has a clear role.
- Every function carries its address and status (`// [0xADDR] [D]`, see "Function status");
  intentional behaviour changes are `[A]` with a `// NOTE:` saying what and why. The agent sets
  only `[D]` and `[A]`.
- Mark guesses with `// NOTE:` and mention them in the reply.
- Build after changing code and fix errors before reporting: `sh psx/tools/build.sh` (premake regen
  first when files were added or `excluded.txt` changed). In-game testing goes through
  `psx/tools/drive.ps1`, which backs up `data\DRIVER.log` itself; if you run `Driver.exe` by hand,
  back it up first. In-game testing is done by one agent at a time: the game takes the keyboard focus.

## Function status

Marks as in REDRIVER2 — cumulative, space separated, after the address:
`// [0x404610] [D]` → `// [0x404610] [D] [T]` → `// [0x404610] [D] [T] [F]`.

| Mark | Meaning |
|---|---|
| `[D]` | Decompiled: translated from IDA and cleaned up; behaviour matches the original by reading, not verified by running. |
| `[T]` | Tested: verified to behave 1:1 with the original (compared against the game/binary). |
| `[F]` | Final: after `[T]`, names, types, constants and comments are finished; don't touch without a reason. |
| `[A]` | Altered/Added. With `[D]` (`[D] [A]`) — behaviour **intentionally** differs from the original (bug fix, platform code replacement); a `// NOTE:` saying what and why is required. A lone `// [A]` without an address — a function or data that does not exist in the original (added by us). |

- The agent only sets `[D]` and `[A]` itself. `[T]` and `[F]` only when the user confirmed the check
  or explicitly asked.
- A behaviour-changing edit to a `[T]`/`[F]` function resets its marks to `[D]`.

## Commits

- Commit only when the user asks. Write commit messages following
  [docs/COMMIT_MESSAGES.md](docs/COMMIT_MESSAGES.md); PSX lines are `- psx: <file> - <change>`
  (see psx_agents.md).
- Before running `git commit`, prepare the commit following "Review before committing" in
  `docs/COMMIT_MESSAGES.md` (check the index, stage only the task files or use
  `git commit --only` when others have staged files), show the user the file list and the full
  commit message, and commit only after the user confirms.
- Never commit `src_rebuild/dependency/*` (local SDKs).

Example of a finished file: `src_rebuild/psx/game/overlay.c` — reviewed and taken off `excluded.txt`.
