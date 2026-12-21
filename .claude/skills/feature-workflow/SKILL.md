---
name: feature-workflow
description: The standard loop for ANY new Bernie Max feature or change, from reading the request to the final report. Use at the start of every feature request (new mechanic, enemy, item, level element, effect, menu) before touching code.
---

# Feature workflow

**Before step 1 and again before step 7, apply `first-try-quality`** (the requirements ledger with every queued message, the design loop for any art, bounds/reach, class rules, frozen list, measured percentages, reachability, compactness, traversal matrix, the loose-ends sweep). The user's wish is fewer feedback rounds: those gates are how.

The user works in short, rule-like requests and plays the result immediately. Features land in
small, complete, tested steps. Follow this loop every time.

## 1. Read the request as game rules

- Re-read the user's exact words. Extract: **what**, **numbers** (sizes, %, seconds), **which
  object each rule applies to**, **when it applies** (spawn time vs. every frame), and
  **constraints** ("only this part", "subtle", "doesn't die", "never both").
- Note which earlier rules this supersedes (`project-bernie-max-vision.md` memory has the history).
  Superseded behaviour, tests, README text and memory notes are *replaced*, not kept alongside.
- If a phrase has two plausible readings, pick the one a player would feel, state it in the
  report, and make it a one-line change. Ask a question only when the choice is expensive and
  cannot be inferred (rare: the user prefers progress over questions).
- Reference files/images are references, not requirements. Reuse real game assets.

## 2. Check what already exists

`grep -r` the module that owns the concept before inventing one (see Source layout in `CLAUDE.md` and
Layout in CLAUDE.md). Reuse: `rng_hash` streams (`core/rng`), `presentation/scarf`, `world/debris`
and fx particles, `draw_*` helpers (`render/draw_util.c`, one `draw_<thing>.c` each), `paint_*` (`render/paint.c`), `render/text`,
the pickup/swap machinery in `player/player_hands.c`, `fx_observe_*` in `presentation/fx_<thing>.c` and `sfx_observe_*` in `sound/sfx_<thing>.c`. Do not recreate a prop,
sprite or system that exists.

## 3. Design before coding (write it in your head or the plan)

- **Engine part** (SDL-free): data in a struct + pool/field, an `*_update`, tuning constants in
  `include/core/tuning.h`, parameters in `LevelParams` (`include/world/levelgen.h`) if
  level-dependent, its own RNG stream. **Where the files go:**
  creature → `npc/`, pickup/weapon/collectible → `items/`, Bernie ability → `player/`, level
  element → `world/`, menu/HUD logic → `ui/`; header in `include/<module>/`, code in
  `src/<module>/`, test in `tests/`. Each skill below says more.
- **Presentation part**: sprites (`sprite-design`), animation (`sprite-animation`), fx
  (`visual-effects`), sound (`sound-fx`). A feature is not complete without all of its
  presentation: **sound, sprite, effect, draw order, HUD if any**.
- **Interactions with existing systems**: list them. Typical ones: Bernie holding a cane /
  boomerang, airborne, ducking, climbing, pit respawn (what is lost/kept/reset?), new level,
  pause/menu (nothing may advance while paused), camera/screen edges, the generated-level bot test.
- Decide what the **respawn / new level / pause** behaviour is for every new piece of state.

## 4. Implement

- Engine first with tests (`code-quality`): the tests are written **with** the code, because every line must be covered
  by the unit tests (the 100% rule). Keep engine files SDL-free.
- Then presentation; confirm with `git diff` that presentation-only work left engine files untouched.
- Constants in `include/core/tuning.h` with a comment saying what it feels like and its unit.
- **One thing, one file**: the new thing is its own file pair (`draw_<thing>`, `sprite_<thing>`, `voice_<sound>`, `sfx_<thing>`,
  `fx_<thing>`, `player_<ability>`, `game_<rule>`, `level_<part>`, or a creature/item file) plus one line in the registry that
  sequences it; never add it to a file that holds another thing.
- New files: `include/<module>/x.h` (include as `"<module>/x.h"`), `src/<module>/x.c`, add the .c to
  that module's list in the `Makefile` (`WORLD_SRC`, `NPC_SRC`, `ITEMS_SRC`, ... for engine code;
  `PLATFORM_SRC` for `render/` and `platform/` code), declare the suite in `tests/test.h` and run it
  from `tests/test_main.c`.
- Update the `CLAUDE.md` module table if a file or module was added.

## 5. Verify (all of it, every time)

The new code from steps 3-4 must itself be 100% covered (the project rule, `code-quality`): if `make coverage` lists a line you
added, the feature is not finished. Never lower the bar to get past it.

```
make build/bernie-max 2>&1 | grep -E "warning|error"   # must print nothing
make test                                # 0 failed
make BUILD=build-san SAN=1 test; rm -rf build-san
make coverage                            # 100% of lines and functions, no gaps (see `code-quality`)
make shots                               # then LOOK: see `verify-visuals`
SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 4 build/bernie-max   # starts without crashing
```

A new **stage** (a `stage.c` row built, `coming_soon` dropped) is tried with `make stage STAGE=<its key>` (`--stage KEY`: no menu, no map; `house` is the house of the first game), and gets its key in the SDL tests' list of stages; stage keys are kebab-case ids (`frozen-forest`) and never change once shipped.
Add shots for the new thing (a sheet of its states, an in-level scene, each overlap/draw-order
pair). Levels/placement changes: `make dump SEED=.. DIFFICULTY=..` before/after.

## 6. Document

memory (README only if install, build, controls or the stage list changed) (`docs-and-memory`),
Makefile help text if a target changed.

## 7. Report

Plain, short: what the player will see/hear/feel; the knob names; the numbers verified; what
you could not verify (audio, live play); judgement calls the user has not confirmed. Never
commit unless asked.

## Completeness checklist (new gameplay element)

- [ ] sound for each verb (start, hit, miss, break, pick up, throw, land, catch, wake, hurt)
- [ ] sprite(s) in the existing palette and style, painted at the needed sizes (never scaled)
- [ ] draw order decided against Bernie, held items, planted canes, trees, tiles
- [ ] fx observer (particles/glow) if it breaks/lands/hits
- [ ] behaviour on: pit fall, new level, pause, menu world, screen edge, level width 256..1024
- [ ] parameters configurable; random values fixed at spawn if the user said so
- [ ] tests: unit + game-level; generated-level bot still passes
- [ ] **100% coverage** (`make coverage` passes): unit tests for every engine line (including failure paths: `alloc_sweep`),
      a `tools/render_shots.c` scene for every new draw state, a `tests/sdl` script/fault for new `main.c`/`platform` paths;
      no new `cov-exempt` (if unavoidable, say so in the report)
- [ ] **`make checks` passes** with no new line in `tests/checks/known_failures.txt`; new art was approved on its art sheet before anything was built on it (`first-try-quality` gate M)
- [ ] **install/uninstall scripts still work** (CLAUDE.md "The install/uninstall scripts are checked on every update"): the Linux flow run for real from this tree, the `.ps1`/macOS paths re-read against any Makefile or dependency change and reported as not run
- [ ] files are in the right module directory, headers in `include/`, Makefile lists updated, the new thing has its own file (not appended to another)
- [ ] memory updated (README only if a player-visible line there changed)

## Lessons from the Ember Caverns session (2026-12-09)

- **A brief is a checklist.** Long briefs (the stage-2 brief had 15+ asks) are split into numbered items in the plan, each ticked in the report by number. A forgotten item
  ("add the stage flags", "the money counter on the map", "a scary cave entrance in the forest") costs the user a round.
- **Later words win, everywhere**: Fire Ring became Fire Lantern; "single blocks and/or presents" became doubles with no presents; "map only after the first clear" became "enable it before"; "house on first play"
  became "house always". Replace the old rule in code, tests, README, CLAUDE.md, skills and memory in one change and grep for the old word before the report.
- **Restate a rule with its edges** when it involves a range or a counter: where it starts, where it ends, what happens on the next level, what is excluded (the enemy ramp: "+50% at the end, resets in every
  level, snowmen out"). Prove every edge with a test, and say your reading of anything the user did not state.
- **Anything the user did not ask for is named in the report** as a removable extra (the map's cleared-stars tally was one) and lives in its own file.
- **"Wow x1000" / "AAA" = bold and self-critiqued with shots**, then reported honestly (what is visible only on wide screens, what was not looked at).
- **A change to what a build does to the user's own files is a bug**: the player's `.bernie-max.json` sits next to the executable; tests run elsewhere and `make clean` keeps it.
- **Defaults when the brief is silent**: prefer the simplest **unconditional** rule (the forest *always* begins in the house, not "only on first play"; the map is open from the first game); a rule that depends on progress is stated as such and is one line to flip. Say the reading you took.
- **Messages typed while you work are part of the brief.** Re-read the tail of the conversation before the report; tick each.
- **Do not rewrite what was not named**: a redesign keeps size, counts, sounds and knobs (`first-try-quality` E).
- A whole new stage follows `stage-design`; a new enemy `character-design`; a new weapon `items-and-weapons`.
