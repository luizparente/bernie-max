---
name: code-quality
description: C code conventions, warning policy, module/header style, unit-test patterns and sanitizer runs for this project. Use whenever writing or changing any .c/.h file or test.
---

# Code quality (C11)

The first message of the project asked for "all code conventions of the C programming language
and the best possible C code quality". That bar never lapsed.

## Build policy

- `-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wstrict-prototypes
  -Wmissing-prototypes -Wcast-qual -Wformat=2 -Wundef -Wvla`. **Zero warnings**: check with
  `make 2>&1 | grep -E "warning|error"` (and `make shots`, `make test`, which build more files).
- Typical traps: `-Wconversion` on float/int/size_t mixes (cast explicitly: `(int)lroundf(x)`),
  `-Wsign-conversion` on `(uint32_t)(x * constant)` (cast the operand first), `-Wdouble-promotion`
  (use `f` suffixes, `sinf`), enums can only hold ints (use `#define` for float constants),
  missing prototypes for non-static functions (make helpers `static`), unused static functions
  after removing a feature (delete them).
- IDE (clang) diagnostics about missing includes are noise; `make` is the truth.

## Where files go (separate header and implementation directories)

- Headers: `include/<module>/name.h`. Implementations: `src/<module>/name.c`. Header-only files
  (constants, inline helpers) live only in `include/`. Only `src/main.c` sits outside a module.
- Include with the module path: `#include "world/tilemap.h"` (compile flag `-Iinclude`). Never
  `#include "name.h"` bare, never `../`. System headers use `<...>`; SDL headers only appear in
  `render/` and `platform/` files (and `platform/keymap`, which needs the scancode header).
- Modules and what they hold are in `CLAUDE.md` ("Source layout"); the dependency direction is
  `core` ← gameplay group (`world`/`player`/`npc`/`items`, mutually dependent today) ← `sound` ← `ui` ←
  `presentation` ← `render`/`platform` ← `main.c`. An include that points *up* that chain is a design
  error: move the code or the data it needs down. (Re-check with a script over the `#include "x/y.h"`
  lines after big moves.)
- **One thing, one file** (`CLAUDE.md`, "One thing, one file"): a new sound, sprite, effect, draw call, ability, level part or
  game rule is its own file pair plus one line in the registry that sequences it (`render_world`, `define_sprites`/`SpriteId`,
  `specs[]`/`SoundId`, `sfx_update`, `fx_update`, `player_update`, `game_update`, `level_generate`). Never append it to a file that
  holds another thing; shared helpers go in the shared file (`draw_util`, `player_body`, `sfx_emit`, `fx_emit`, `level_builder`,
  `chip`) and a helper made public takes the file's prefix. After a split, prove it is a pure move: same tests, byte-identical
  `make shots` / `make sounds` / `make dump`, clean sanitizers.
- New `.c` → add to its module's list in the `Makefile` (wildcards already pick up `draw_*`, `sprite_*`, `voice_*`, `sfx_*`, `fx_*`,
  `player_*`, `game_*`, `level_*`; (`CORE_SRC`, `WORLD_SRC`, `PLAYER_SRC`, `NPC_SRC`,
  `ITEMS_SRC`, `UI_SRC`, `SOUND_SRC`, `PRESENTATION_SRC`, or `PLATFORM_SRC` for any other name). Tests: `tests/test_<name>.c`
  (flat; one suite may cover a family such as every `fx_*`). Quick tools: `tools/`.
- Moving files: use `git mv` (history), update every include, the Makefile, README Layout,
  `CLAUDE.md`, and skills in the same change.

## Style

- Every header opens with a block comment explaining the module's purpose and rules; functions are
  documented in the header (what, units, ownership, NULL handling, return value on failure).
- Include guards `BERNIE_<NAME>_H`; `#include` only what is needed (module-qualified paths); engine
  headers never include SDL.
- Small `static` functions, one concept each; named constants (in `core/tuning.h` or at the top of the
  file); `const` correctness; `bool`/`stdint` types; no VLAs; no globals except test counters.
- Ownership explicit: `*_init`/`*_free`, `*_create`/`*_destroy`; functions returning `bool` leave
  outputs empty on failure and own nothing; always handle `malloc` failure.
- **Public functions guard their arguments.** A pointer a caller may legitimately get wrong (a lookup that
  can miss, e.g. `stage_at`) is checked for NULL at the top: return `false`/NULL and leave outputs untouched,
  never dereference. Document it in the header and give it a test (`game_init_stage(NULL)` crashed until one did).
- **A table parallel to an enum is updated with the enum.** Every new id (`SoundId`, `SpriteId`, a name table
  such as `tools/render_sounds.c`) gets its row in *every* table indexed by it, in the same change; designated
  initialisers leave a silent NULL (`(null).wav`) when one is missed. Tests that loop over `*_COUNT` catch some.
- **Input from outside the program is untrusted** (the save file, JSON, command line): parse into a scratch
  copy, commit only on success, so a bad file leaves the caller's data untouched; cap every length and depth;
  test truncated, trailing-garbage, wrong-type, NUL-containing and oversized input (`tests/test_savefile.c`).
- Units: pixels and seconds. Positions are `float`; convert to pixels once (`to_pixel`) at draw time.
- Determinism: same seed → same result; no `rand()`, no time sources in the engine; use `rng.h`.
- Observer-style modules (`presentation/fx`, `sound/sfx`, `presentation/bernie_anim`) take
  `const Game *` / `const Player *` and never write to them. (`ui/title` is a pure generator: it
  takes only a height and a time.)

## Tests

- One suite per thing or family of files (`test_fx.c` covers every `fx_*`): `tests/test_<name>.c`, declared in `tests/test.h`, run from
  `tests/test_main.c` via `RUN_SUITE(...)`. Helpers `CHECK(cond)` and `CHECK_NEAR(a, e, tol)`.
- Test *behaviour a player would notice*, with numbers: timings (ticks), distances, counts,
  determinism, bounds (e.g. every sound peaks between 8000 and 32767 and ends at 0; a title fits
  `MIN_SCREEN_W` 256), and "the thing the user asked for" (e.g. airborne throws never plant the
  item; an awake snowman never deactivates; item swap matrix).
- Game-level tests use `game_init` with a generated level (e.g. difficulty 0.0, seed 5).
  The generated-level **bot test must keep passing** at every difficulty.
- When a rule changes, update the test that encoded the old rule; don't weaken it.
- Free everything a test allocates (the sanitizer run catches leaks).

## Sanitizers

```
make BUILD=build-san SAN=1 test     # relative BUILD dir so it never touches build/
rm -rf build-san
```
Run before reporting any engine change (and after presentation changes that allocate).

## Refactoring rule

Do not refactor outside the request. If a change forces a shared helper (e.g. `render_world` split out of
`render_game` for the menu), keep the old call sites' behaviour byte-for-byte and say so.
