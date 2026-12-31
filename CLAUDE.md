# Bernie Max and the Rescue of Santa Claus

C11 + SDL2, an 80's-arcade platformer with *modern pixel art* and Super Mario Bros /
Alex Kidd mechanics. Built iteratively, one piece at a time, by Luiz (the user) and
Claude. Everything is code: **no asset files** (sprites, tiles, sounds and music are
painted/synthesised at start-up). `README.md` is **deliberately minimal** (2026-12-13, the user: "way too big... keep it slim and simple": what the game is, install/update, build commands, controls, the stage list; no
implementation detail); this file, `docs/`, the skills and the memory notes hold the mechanics and the working agreement. Skills for each repeatable task are in
`.claude/skills/` (index at the bottom).

## Commands

```
make                      build (build/bernie-max) then THE GATE: fails unless unit tests and `make checks` pass and `make coverage`
                          is at 100% (~5 min)                make build/bernie-max   build only (inner loop, no gate)
make run                  the same build + gate, then play      make run NO_TESTS=1   build and play at once, no gate (`--no-tests` cannot work: make eats `--` words)
make stage STAGE=<key>      build (no gate) and start in ONE stage, to test it: `house` (default: the whole house stitched together, from the playroom, world/housewalk.c) or a stage key from world/stage.c (`frozen-forest`, `ember-caverns`, `glimmer-lake`); i.e. --stage KEY. Every stage built from now on is tested like this
make test                 unit tests, no display needed     make shots   headless screenshots -> build/shots/*.bmp
make checks               the class rules for every creature/prop/pickup (~1 s; part of the gate)
make art-sheet STAGE=<key> that stage's art beside approved art -> build/art/<key>.bmp (approve before building)
make coverage             THE GATE: 100% of lines/functions (see "Code coverage"); instrumented build in build-cov/
make sdltest              the real game played headless (tests/sdl/; the binary is build/sdltest/run-sdl-tests so it has its own save file); also part of make coverage
make clean                removes build/ but KEEPS the player's build/.bernie-max.json (progress and money)
make sounds               every sound/the soundtrack as WAV -> build/sounds/
make dump SEED=n DIFFICULTY=0..1 [THEME=cave]   a level as ASCII  (the build puts objects in build/obj/src/<module>/)
make BUILD=build-san SAN=1 test    ASan+UBSan run; then `rm -rf build-san`
./build/bernie-max --seed N --difficulty D --no-menu     (--map / --no-map: the world map on/off for one run)
```

**Nothing in RAM, ever (2026-12-21, the user)**: `/tmp` and the session scratchpad are RAM on this machine and filling them killed the session. Sandboxes, builds, pictures and temp files go on disk (`../bernie-max-crew/`, with `TMPDIR` set to a folder inside it), and are deleted when done.

**Where the gate runs (2026-12-14, the user: "stop running those tests every time. this is burning tokens... add a workflow to run these tests on github upon push. only run it locally when I ask you to")**: `.github/workflows/ci.yml` runs the plain `make` (build + `make test` + `make coverage`, which includes the headless SDL game) on every push and pull request. **Claude does NOT run `make test`, `make sdltest`, `make coverage` or the sanitizer build locally unless the user asks** (`make checks`, about a second, is the exception); it still writes the tests and the code that keeps the 100% rule, builds the target it needs (`make build/bernie-max`, `build/render-shots` for pictures), and says in the report that the gate was left to GitHub (not run here). A red run on GitHub is then the next thing to fix.

A change is done only when: `make` has **zero warnings**, `make test` and `make checks` pass, **`make coverage` passes (100%
of lines and functions, see "Code coverage")**, the sanitizer run is clean, **the install/uninstall scripts still work (see "The install/uninstall scripts are checked on every update")**, `make shots` was regenerated and *looked at* (visual work), README and memory
are updated, and the report says honestly what was and was not verified.

## Source layout

Headers in `include/<module>/name.h`, implementations in `src/<module>/name.c`, included as `#include "<module>/name.h"` (never `../` or bare). Only `src/main.c` is outside a module.

| Module | Holds | SDL |
| --- | --- | --- |
| `core` | config, tuning, geometry, rng, input, camera, view, json | no |
| `world` | tilemap, physics, the `Game` and its rules (`game_*`), the generator (`level_*`), stages, map data, saves, carry, the house's rooms, stage machines | no |
| `player` | Bernie, one `player_<ability>` each, projectiles | no |
| `npc` | anything that acts on its own | no |
| `items` | anything picked up or collected | no |
| `sound` | synth, `voice_<sound>`, `sfx_<thing>`, the soundtracks (`music_*`) | no |
| `ui` | font, HUD, menus, title, world map logic | no |
| `presentation` | `fx_<thing>`, animation: read-only observers | no |
| `render` | `sprite_<thing>`, `draw_<thing>`, backdrops, room painters | yes |
| `platform` | window, audio, keys, gamepad, save path | yes |

**One thing, one file (never break this).** Every new creature, item, tile, sprite, sound, effect, draw call, ability, level feature or rule is its own file pair plus one line in the registry that sequences it (`render.c`, `sprites.c`, `synth.c`, `sfx.c`, `fx.c`, `player.c`, `game.c`, `levelgen.c`, `house.c`). Shared helpers go in a shared file; never copy one or reach into another thing's file. Dependency direction: `core` <- `world`/`player`/`npc`/`items` <- `sound` <- `ui` <- `presentation` <- `render`/`platform` <- `main.c`; never include upward.

Before adding a file or a kind of thing, read `docs/layout.md` (the full module table, the registry table, where a new thing goes, the Makefile lists).

## Code coverage: 100%, never violated

**Every executable line and every function under `src/` and `include/` is run by the tests.** `make coverage` enforces it: the engine by the unit tests alone, `main.c`, `platform/` and `render/` by all headless runs together.

- New code ships with its tests in the same change: a test asserts an effect, a bug fix adds the test that failed, an allocating function gets an `alloc_sweep`, a new draw branch gets a `tools/render_shots.c` scene, a new `main.c`/`platform` path an SDL script or fault.
- Never loosen the gate: no edits to `tools/coverage.py` thresholds or scope, no dropping files from the Makefile lists or `SDLTEST_WRAPS`, no deleting tests. No unreachable defensive code.
- `cov-exempt` is only for code that needs a real device or an OS failure nothing can wrap, never engine code; give a reason and name it in the report.
- Report the figures, or say that the gate was not run. How to cover hard-to-reach lines: `docs/coverage.md`.

## Class rules (check every new creature, item, prop and stage against all of them)

A rule the user states for one thing means the whole class. **[checks]** = `make checks` asks it of everything; the rest you verify yourself. Full table with dates: the `stage-design` skill.

Creatures: every blow strikes it (fist, Claire, boomerang, fireball, snowball where there is snow, Icy Sword freezes) **[checks]**; Bernie bounces and it makes a sound of its own **[checks]**; a struck one is thrown at once and leaves the screen, never vanishing on it **[checks]** (a creature that stays is listed in `k_stays`, `check_creatures.c`), on the penguin's arc, spinning; a dead boss stays; skeletons break and get up.

Pictures: one connected shape, standing on the floor, not cut off by its box **[checks]**; nothing floats or hangs; the forest's art style (outline, tones, evil red eyes); every limb keeps its line, left open only where it joins the body (`shape_joint`, 2026-12-23), and the arm on the far side goes behind the torso; a state is drawn on the creature, never a box round it; a picture never stretches at run time; what stands on the ground has no ink line under it; what stands on the floor in front of creatures hides their feet (`render/draw_foot_snow.h`, 2026-12-23); see-through is a smooth fade (`toon_fade`), never a checkerboard.

World: what he can stand on or touch is painted; movers never overlap tiles; every platform is reachable and no gap is wider than a jump; ground looks the same whatever stands on it and shows snow under blocks; thrown things break where they hit; gates retract, they never pop.

Items and stages: whatever weapon he holds still frees captives and breaks blocks and breakable walls (`world/game_breaks.c`; the user, 2026-12-21); every item he finds is his for good (`items/stage_item.h`, 2026-12-29: OPTIONS > ITEMS, in the save file; never left on the ground, never lost in a fall), only a candy cane is put back; money is always kept; every new stage has its own music, enemy sounds and item sounds; every stage has a key; one transition everywhere.

Light (2026-12-23): every sun, moon, flame, lamp, lit window and light beam glows as the Cold Cemetery's moon does, through `render/soft_glow.h` (the sprite glows of `render/lighting.c` are the same curve). Never paint a banded, ringed or checkered halo.

Weapons everywhere (2026-12-21): every weapon works every lever, switch and cage (2026-12-23, `world/game_thing_blows.h`) and works the same in every stage, against its creatures and its shots, with its sounds and pictures **[checks]**, each painted by its own painter only, lying and held (`check_weapons.c`, 2026-12-23) (the watch holds, `world/game_time_stop.h`; the staff and fan knock shots down, `world/game_ward.h`; a new shot is one line in `world/foe_shots.c`). Nothing just disappears: what ends goes in a burst, shatters, or stays. Nothing is too high (2026-12-22): every ledge, coin and captive is had with a single jump or a ladder, no puzzle (`tests/test_reach.c`; a ladder stands one tile above its ledge).

## Art is approved before it is built (2026-12-21, the user)

For a new stage, creature, item or prop set, **draw the art first and stop**: write the painters, add the rows to `tests/foes.c` and `tests/checks/` (`painters.c`, `catalogue.c`), run `make art-sheet STAGE=<key>`, look at `build/art/<key>.bmp` yourself beside the approved row and fix what you would be told to fix, then give the user that file's full path and **wait for their OK** before writing behaviour, levels, sounds or music. The same for a redesign, with the old picture beside the new.

## `make checks` (tests/checks/)

The class rules asked of every creature, prop and pickup at once; part of the plain `make`. It takes about a second, so run it locally for any change to a creature, prop, pickup or their painters (this is the one test target you run unasked). `tests/checks/known_failures.txt` lists what fails today: fix and delete lines, never add one to turn a new failure green.

## The install/uninstall scripts are checked on every update (2026-12-11, the user's standing rule)

**For every update, whatever it touches, check that `scripts/install/install.{sh,ps1}`, `scripts/uninstall/uninstall.{sh,ps1}` and `scripts/update/update.{sh,ps1}` still work, and say what was and was not checked in the report.** They build the game from source, so any change can break them
(a new source directory, a new library or SDL call, a Makefile edit, a renamed target, a new file the link needs).

1. **Every update, run the Linux flow for real** in a throwaway `HOME`, working folder and `TMPDIR` on disk under `../bernie-max-crew/`, never the scratchpad (never touch `build/.bernie-max.json`):
   `BERNIE_MAX_SRC=<this tree> bash scripts/install/install.sh` must end with exactly one file (`bernie-max`) in that folder, an empty temp folder, and an executable that starts (run it briefly: `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 2 ./bernie-max --no-menu`);
   then `bash scripts/uninstall/uninstall.sh` removes it and keeps the save, `--purge` removes the save too. Also run `BERNIE_MAX_SRC=<this tree> bash scripts/update/update.sh` over an installed game with a save (the exe is rebuilt, the save is byte-identical, the temp folder is gone) and once with a source that cannot build (the old exe must come back). Also `bash -n` on all the `.sh` files.
2. **The scripts build `make build/bernie-max`**: if the Makefile's default build target, `SDL_CFLAGS`/`SDL_LIBS`, `APP_ICON`, the link rule, or the list of files the build needs changes, re-read both install scripts against it (the Windows one links statically with `-static` and `SDL_LIBS` from `pkg-config --static`; macOS passes `SDL_CFLAGS`/`SDL_LIBS` itself).
3. **A new dependency** (another SDL library, a new tool the build calls) goes into the package lists of `install.sh` (`packages_for` for each package manager, macOS, the static SDL build) and `install.ps1` (the pacman package list) in the *same change*.
4. **Windows and macOS cannot be run here** (no machine, no `pwsh`): when a change could affect them, re-read the `.ps1`/macOS paths against it, parse the `.ps1` if `pwsh` exists, and report them as *not run*. Never write "works" for a path that was only read.
5. A script that cannot be made to work, or a check that cannot be run, is reported in the first lines, not at the end.

## Architecture rules (never break these)

1. **Engine is pure C with no SDL** (`ENGINE_SRC` in the Makefile: core, world, player, npc, items,
   ui, sound, presentation) and unit-tested; the **platform layer** (SDL: the `render` and
   `platform` modules) draws and plays. Tests link only the engine (+ `keymap`). Never `#include`
   SDL from an engine file; if something needs SDL types it belongs in `render/` or `platform/`.
2. **Presentation never feeds back into the simulation.** `fx`, `sfx`, `bernie_anim`, `title`,
   `render*` only *read* `Game`/`Player`, own their own RNG, and are deterministic. A visual or
   sound change must leave engine files byte-identical (`git diff` the engine files to prove it).
3. `game_update(&game, &input)` is a pure function of state + input, fixed 60 Hz tick
   (`TICK_DT`). Units are pixels and seconds. The player has **no state machine**: behaviour is
   derived from facts and timers (`on_ground`, `ducking`, `climbing`, `punch_timer`, ...), and
   `player_pose()` maps that to a pose for `bernie_anim`.
4. **Every gameplay-feel number lives in `include/core/tuning.h`** (or `LevelParams` for level
   generation). No magic numbers in logic. Probabilities and ranges are *parameters*, never literals.
5. **Levels are a pure function of (seed, `LevelParams`)**. Every extra (canes, trees, penguins,
   snowmen, boomerang, terraces) draws from **its own RNG stream** (`rng_hash(seed ^ CONSTANT)`)
   so adding or changing one never reshuffles the others. A bot test must still finish every
   generated level at every difficulty: a parameter may make a level harder, never impossible.
6. Pixel rules: square pixels, integer scale, a limited palette (`k_palette` in `render/sprites.c`),
   soft effects are **quantised and Bayer-dithered** (`render/paint.c`), nothing is ever smoothed,
   blurred or alpha-feathered. Logical screen is 224 px tall, width fitted to the display,
   always fullscreen (no window mode, no scale flag). Tiles 16 px; Bernie 12x22 (16 ducked).
7. Every file pair has a header (`include/<module>/`, or a facade header, see above) with a comment block
   explaining the *why*. Engine things have a suite in `tests/test_*.c` registered in `tests/test.h` +
   `tests/test_main.c` (one suite may cover a family: `test_fx.c` covers every `fx_*`, `test_player.c` every
   `player_*`); SDL files (`draw_*`, `sprite_*`) are checked with `make shots`. Use `CHECK` / `CHECK_NEAR`.
8. The test room (`world/levels.c`) has a wall ~34 px from the spawn: for motion/animation/projectile
   tests use a generated level (`game_init`, difficulty 0, a fixed seed) instead.
9. **100% line and function coverage** (the section above). `make coverage` is part of "done", and the plain `make` runs it (with `make test`): a failing test or an uncovered line fails the build.
10. C conventions live in the `code-quality` skill; read it before writing any `.c`/`.h`. The ones that have
   bitten before: guard NULL in public functions, give every enum-indexed table its row, and treat files and
   command-line input as untrusted (parse to a scratch copy, commit on success).

## How the user works (learned from every session)

- Short, lowercase, outcome-focused messages. They **play the real game** and send annotated
  screenshots; they notice small visual things (a few grey pixels, a leg shape, a layering
  glitch). Treat every screenshot as ground truth and every adjective ("awful", "dull",
  "sloppy") as a real defect to fix, not a matter of taste to argue.
- They give **numeric adjustments** ("cut by half", "20% shorter", "reduce firing speed by
  50%", "35% bigger"). Apply exactly that number, to exactly the thing named, and say what the
  knob is called afterwards.
- "**only this part, dont change anything else**" is literal. Touch nothing outside it.
- When they say "act as a top elite / AAA / award-winning designer ... wow factor x1000" they
  mean it: go bold, spend the effort, self-critique with screenshots *before* reporting. A timid
  first pass drew "was this really the best you could do? come on, more effort". When they say
  "very subtle / only a tad / nothing radical", stay subtle. Match the wording.
- They think in **game rules**, and later rules **supersede** earlier ones (an awake snowman
  never deactivates; random values are fixed at spawn; the caption panel is gone). When a new
  rule contradicts an old one, replace the old behaviour, its tests, README text and memory
  note; do not leave both.
- "Applies to all future items / this must be the logic for all items" means build the general
  mechanism and a checklist, not a one-off.
- "Think deeply and make no mistakes" = enumerate the state matrix (what is held x what is
  under him x airborne x flying x pressed/held) and test each cell.
- References (HTML drafts, images) are *references, not requirements*. **Reuse real game
  assets; do not recreate what exists.** Do not port extra things (Santa, captions, HIGH SCORES
  without backing) the user did not ask for; they were removed again.
- **Every new line of code must be covered 100% by tests, from now on and for ever** (2026-12-07, "make sure that every new code added
  moving forward has 100% coverage too"). It is a rule of the project, not a preference: see "Code coverage". Write the tests with the code.
- **No unrequested features or keys.** The user had the N (music) and M (mute) keys, the C and
  K throw keys and the menu caption removed. There are deliberately no sound keys. Add no
  hotkeys, options, HUD elements or art that were not asked for.
- They never asked for commits except when they said so. **Do not commit unless asked.** The
  repo has `.gitignore` for `build/`. If a commit is ever requested, end the message with the
  attribution line from the session's system reminder.
- **Every new thing goes in its own isolated file** (2026-12-07, after the big files were split): a new
  sound, sprite, effect, draw call, ability, level part or rule is a new file plus one line in the registry
  that sequences it. See "One thing, one file".
- Use **they/them** for any person whose pronouns are not stated.
- **They want fewer feedback rounds** (2026-12-10: "I would love to give you less feedback if you got things right the first time"). Every request runs the gates of the `first-try-quality` skill *before* the report: a numbered requirements ledger that includes messages typed mid-turn, a self-critique loop (two rounds, three for "wow") at game scale beside the approved neighbours for any art, a border test so nothing is cut off, class rules applied to every sibling, a frozen list of what must not change, measured percentages, reachability, compact scenes, a state matrix for traversal, a loose-ends sweep.
- **A rule they state for one thing is for the whole class** ("the rule for EVERY item"): grep the siblings, fix all, record it in `stage-design` "Standing class rules".
- **A redesign changes only what was named**: size, hitbox, counts and sounds stay (the gull came back "too big").
- **Honest weakest-piece reporting beats "looks great"**: say which one or two things you are least sure of.
- **Every new stage ships with net new music, net new sounds for each enemy, and net new sounds for its item/weapon** (2026-12-09): see "A new stage always ships with its own music and its own sounds".

## Things Claude cannot do here — be honest about them

- It **cannot hear** audio and **cannot see the live game**. Sounds/music are verified
  numerically (levels, clicks, seams, pitch); visuals through `make shots` BMPs converted to PNG
  (PIL) in `../bernie-max-crew/` (on disk) and viewed with Read. Say so in the report and expect tweak requests.
- Do not claim "looks great" about something you did not look at. Do not claim a bug fixed that
  was only reasoned about; reproduce it in a test or a shot first.

## Reporting style

End each task with a short, plain summary: what changed (named knobs and files), what was
verified (test count, SAN, shots), what could not be verified, and any judgement call the user
has not confirmed. No recap of the request, no marketing language.

## Stage history: read before touching a stage

Each stage's design, decisions, what was not built and what the user rejected is in `docs/stages/<key>.md`: `house`, `ember-caverns`, `glimmer-lake`, `aurora-ridge`, `gingerbread-village`, `elf-workshop`, `blizzard-pass`, `abandoned-mine`, `icebound-wreck`, `glacier-slide`, `reindeer-stables`, `snow-fort`, `arctic-falls`, `clocktower`, `hot-springs`, `snow-queens-halls`; plus `claire.md`, `barney.md` and `map-and-flow.md` (map, stage chaining, saves, controller, music per place: read it before changing any of those). Past mistakes and the rule each left: `docs/mistakes.md`.

A stage is a row in `world/stage.c` (key, name, difficulty), rolled with a fresh seed each time; `make stage STAGE=<key>` plays one. Finishing a stage starts the next at once; the pause menu's MAP keeps the running game.

## A new stage always ships with its own music and its own sounds (the user's standing rule, 2026-12-09)

Part of the standard procedure for **every** new stage, ticked in the plan and named in the report (the user checked after Glimmer Lake and had to remind: "I hope you didnt forget"):

1. **Net new background music**: a new `music_<place>.[ch]` track on the shared `music_kit` + a row in `music_tracks.c` + `music_track_for_game` + `tools/render_sounds.c` stem + tests (`test_music_tracks.c`: length, level, seam, key). Never reuse another place's track.
2. **Net new sound effects for each enemy** (and hazard): every verb of every new creature gets its own `voice_<creature>_<verb>.c` (notice/wake, move/flap/step, attack, hurt, roar...), observed in an `sfx_<creature>.c`; never borrow another creature's sound.
3. **Net new sound effects for the new item/weapon**: its own pickup chime, its own swing/use sound, and the sound of what it does to a foe; not the generic pickup or punch.
Audit every event bit of every new creature, item and hazard against `sfx_*` in the same change.

## Memory and docs

Stage notes and decisions go in `docs/stages/<key>.md`, never back into this file: `make checks` fails if CLAUDE.md passes 32,000 bytes.

After each feature update the matching file in the project memory directory
(`~/.claude/projects/-home-luiz-code-bernie-max/memory/`): `project-bernie-max-vision.md`
(design decisions, judgement calls), `project-bernie-max-audio.md`, `project-bernie-max-boomerang.md`,
index `MEMORY.md`. Record the user's *decisions and corrections* (with dates), not code structure. **`README.md` is touched only when something a player sees there changes**
(the install/update lines, the build commands, the controls, the list of stages): never a mechanic, a number, a file layout or a sound table (the user, 2026-12-13: "minimal README"; the easy install & update section stays as it is).

## Skills index (`.claude/skills/`)

| Skill | Use it for |
| --- | --- |
| `feature-workflow` | any new feature or change: the standard loop from request to report |
| `stage-design` | a whole new stage (theme, generator part, enemies, weapon, music, map node, way in): the order of work and what the user rejected |
| `tweak-requests` | small numeric / "only this part" adjustments and visual nitpicks |
| `bug-reports` | "it's broken / missing / jittery": reproduce, measure, fix, guard with a test |
| `code-quality` | C conventions, warnings, headers, NULL guards, enum-parallel tables, untrusted input, tests, sanitizers |
| `art-style-consistency` | palette, pixel rules, dithering, light, draw order |
| `sprite-design` | new sprites, props, tiles, terrain pieces |
| `sprite-animation` | frames, gait, timing, keyframes, smoothing, secondary motion |
| `character-design` | Bernie, penguins, snowmen, any new character |
| `pc-npc-movement` | player movement, state, penguin/snowman/NPC behaviour and AI |
| `items-and-weapons` | pickups, weapons, the one-hand and bag rules, projectiles |
| `playability-and-tuning` | game feel, difficulty, controls, tuning knobs |
| `randomness-and-params` | random-at-spawn, per-entity fixed rolls, own RNG streams, parameters |
| `scenario-design` | level generation, terraces, scenery, placement, backdrop |
| `visual-effects` | particles, glows, hit effects, juice |
| `menu-and-ui-design` | start/pause menus, title logo, HUD, fonts, text |
| `sound-fx` | every sound effect |
| `music-track` | the soundtrack and any new loop |
| `verify-visuals` | the screenshot workflow for judging art and motion |
| `docs-and-memory` | README, memory files, commit policy |
| `interior-design` | rooms of the house: photos -> flat scenes, scale, tidying, pieces, narrow rooms, front layer, one-way platforms, linking rooms (`--stage house`), the door out to a stage and the one transition |
| `first-try-quality` | **read first for any non-trivial request and again before the report**: the gates that turn the user's past rejections into checks (ledger, design loop, style match, bounds, class rules, frozen list, measured percentages, reachability, compactness, traversal matrix, sweep) |
| `agent-sandboxes` | delegating to parallel sub-agents: sandbox copies, briefs, merging by explicit file list, what to verify |
