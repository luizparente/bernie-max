---
name: code-quality
description: C code conventions, warning policy, module/header style, unit-test patterns and sanitizer runs for this project. Use whenever writing or changing any .c/.h file or test.
---

# Code quality (C11)

The first message of the project asked for "all code conventions of the C programming language
and the best possible C code quality". That bar never lapsed.

## Build policy

- `make` itself fails unless the unit tests pass and coverage is 100%; to check warnings fast use `make build/bernie-max`.
- `-std=c11 -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wstrict-prototypes
  -Wmissing-prototypes -Wcast-qual -Wformat=2 -Wundef -Wvla`. **Zero warnings**: check with
  `make build/bernie-max 2>&1 | grep -E "warning|error"` (and `make shots`, `make test`, which build more files).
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
- **Tests never touch the player's files.** The save file (`.bernie-max.json`) lives beside the executable, so the headless game test runs from its own folder
  (`build/sdltest/run-sdl-tests`) and has its own; `make clean` keeps the player's. A new test that writes a file uses the test's own folder or a temp path.
- A rule with a range ("at least 2", "never 1") is tested on **every instance a generator can make** (loop the parameter space), not on a few seeds.

## Code coverage: 100%, never violated (2026-12-07)

**Every executable line and every function under `src/` and `include/` must run in the test suite.** Not "most".
`make coverage` is the gate (`tools/coverage.py`), and the plain `make` runs it after `make test`, so a failing test or an uncovered
line **fails the build** (use `make build/bernie-max` for a compile-only inner loop; it never replaces the gate before reporting): it builds everything with `--coverage`, runs the unit tests,
the headless SDL game (`tests/sdl/`), the screenshot, sound and level tools, merges the gcov counters and
**fails (exit 1) listing every line that never ran**. A change is not done while it fails.

Two demands, both 100% of lines and of functions:
1. **The engine** (`core`, `world`, `player`, `npc`, `items`, `ui`, `sound`, `presentation`, `platform/keymap.c`)
   by the **unit tests alone** (`make test`). Seeing a line run in a screenshot is not testing it.
2. **Everything else** (`main.c`, `platform/`, `render/`) by all the headless runs together: the screenshot tool
   (`tools/render_shots.c`: add a scene for every new draw state) and the SDL game test (`tests/sdl/test_sdl.c`:
   `main.c` is compiled as `app_main`; a script of key presses plays the real game on SDL's dummy video and audio
   drivers, and `sdl_harness` makes any SDL call or start-up step fail on demand).

**This applies to all new code from now on, in the same change that adds it** (the user's standing order): a new file, function,
branch, bug fix, tweak or refactor leaves the project at 100%, never below. The gate is absolute, so a single uncovered new
line fails `make coverage`. Do not loosen it: no edits to the thresholds, scope or `ENGINE` list of `tools/coverage.py`, no files
left out of the Makefile lists, no `cov-exempt` for a line a test could run, no test removed so that a line becomes "unreachable".
Do not write code you will not test (no speculative defensive branches); write the test first or with the code.

Branch coverage is reported, not gated; use it to find the untested `else`. A test must also *check* something:
running a line without asserting its effect is cheating the rule, not meeting it.

How to cover the lines that look hard to reach (do these, in this order, before thinking of an exemption):
- **Out of memory / failed allocation** in the engine: `tests/alloc_fault.h`. The unit-test binary is linked with
  `--wrap=malloc,calloc`; `alloc_sweep(body, arg, limit)` runs `body` once per allocation it makes, failing that
  one, and the sanitizer run proves nothing leaks. Every new function that allocates gets a sweep in `tests/test_alloc.c`.
- **Failed SDL / OS call** in `render/` or `platform/`: `tests/sdl/sdl_harness.h` (`fault_arm(FAULT_x, nth)`,
  `fault_arm_always`). To make a new call failable, add it to `SDLTEST_WRAPS` in the Makefile and give it a
  `__wrap_` function and a `Fault` id in `sdl_harness.c`.
- **Defensive code that nothing can reach** is dead code or a design smell: delete it, or restructure so the
  case is real (a table, a loop with a natural end, a `default:` merged into the last case, a function taking
  its input as a parameter so a test can hand it the odd value: `title_build_text`, `game_init_blank`). Prove a
  pure refactor with byte-identical `make sounds` / `make dump` / `make shots`. Never keep a branch only to
  "be safe" if no test can make it run.
- **Time-dependent or rare states**: take the clock/random source as an input, or script it (the harness's fake clock).

**Exemptions are the last resort, and loud.** Allowed only for code that cannot run without a real device or a
real OS failure that no wrap can cause, and never for engine code (engine code is always testable). Written
in the source, with a reason, and printed by `make coverage` on every run:

```
foo();   /* cov-exempt: reason */                        this line
/* cov-exempt-start: reason */ ... /* cov-exempt-end */   a block
/* cov-exempt-file: reason */                             a whole file
```
A bare marker (no reason) or an unclosed block fails the gate. Every exemption in a change must be named in
the report as a deviation from the rule, with why a test could not do it. Do not add one to get a build green.

Workflow for new code: write the test with the code (red, then green); run `make coverage` before reporting; read
the "never ran" list: each line is either a missing test, dead code to delete, or (rarely) an exemption. A bug fix
adds the test that failed first. Removing a test is not allowed if the lines it covered then go unrun.

Lessons from the 2026-12-11 bird/witch work (two `make coverage` runs of 15-20 min, the first wasted):
- **`make test` and `make sdltest` are green before `make coverage` starts**, and `src/` and `tests/` are not touched while it runs (a stray start with two failing tests cost a kill and a restart). Run it in the background with a log and wait for it; do not poll.
- **An engine function the renderer happens to call is not covered**: the engine is measured by the unit tests alone, so `plane_turn` (used by the painters) failed the gate at lines 220/222 until a unit test called it. For every new exported engine helper, name its unit test in the plan.
- A new tool header included from `tools/sky_shots.h` goes after the helper it uses (`sky_scene`); a `static` helper is defined before its first user (`seg` before `stroke_to`). Both cost a compile round.

## Sanitizers

```
make BUILD=build-san SAN=1 test     # relative BUILD dir so it never touches build/
make BUILD=build-san SAN=1 sdltest  # the headless game and its forced failures (found a real leak in backdrop.c)
rm -rf build-san
```
Run before reporting any engine change (and after presentation changes that allocate). It also runs the
allocation-failure sweeps, so a leak on an error path shows up here.

## Refactoring rule

Do not refactor outside the request. If a change forces a shared helper (e.g. `render_world` split out of
`render_game` for the menu), keep the old call sites' behaviour byte-for-byte and say so.
