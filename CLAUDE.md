# Bernie Max and the Rescue of Santa Claus

C11 + SDL2, an 80's-arcade platformer with *modern pixel art* and Super Mario Bros /
Alex Kidd mechanics. Built iteratively, one piece at a time, by Luiz (the user) and
Claude. Everything is code: **no asset files** (sprites, tiles, sounds and music are
painted/synthesised at start-up). `README.md` is **deliberately minimal** (2026-12-13, the user: "way too big... keep it slim and simple": what the game is, install/update, build commands, controls, the stage list; no
implementation detail); this file, the skills and the memory notes hold the mechanics and the working agreement. Skills for each repeatable task are in
`.claude/skills/` (index at the bottom).

## Commands

```
make                      build (build/bernie-max) then THE GATE: fails unless all unit tests pass and `make coverage`
                          is at 100% (~5 min)                make build/bernie-max   build only (inner loop, no gate)
make run                  the same build + gate, then play      make run NO_TESTS=1   build and play at once, no gate (`--no-tests` cannot work: make eats `--` words)
make stage STAGE=<key>      build (no gate) and start in ONE stage, to test it: `house` (default: the whole house stitched together, from the playroom, world/housewalk.c) or a stage key from world/stage.c (`frozen-forest`, `ember-caverns`, `glimmer-lake`); i.e. --stage KEY. Every stage built from now on is tested like this
make test                 unit tests, no display needed     make shots   headless screenshots -> build/shots/*.bmp
make coverage             THE GATE: 100% of lines/functions (see "Code coverage"); instrumented build in build-cov/
make sdltest              the real game played headless (tests/sdl/; the binary is build/sdltest/run-sdl-tests so it has its own save file); also part of make coverage
make clean                removes build/ but KEEPS the player's build/.bernie-max.json (progress and money)
make sounds               every sound/the soundtrack as WAV -> build/sounds/
make dump SEED=n DIFFICULTY=0..1 [THEME=cave]   a level as ASCII  (the build puts objects in build/obj/src/<module>/)
make BUILD=build-san SAN=1 test    ASan+UBSan run; then `rm -rf build-san`
./build/bernie-max --seed N --difficulty D --no-menu     (--map / --no-map: the world map on/off for one run)
```

**Where the gate runs (2026-12-14, the user: "stop running those tests every time. this is burning tokens... add a workflow to run these tests on github upon push. only run it locally when I ask you to")**: `.github/workflows/ci.yml` runs the plain `make` (build + `make test` + `make coverage`, which includes the headless SDL game) on every push and pull request. **Claude does NOT run `make test`, `make sdltest`, `make coverage` or the sanitizer build locally unless the user asks**; it still writes the tests and the code that keeps the 100% rule, builds the target it needs (`make build/bernie-max`, `build/render-shots` for pictures), and says in the report that the gate was left to GitHub (not run here). A red run on GitHub is then the next thing to fix.

A change is done only when: `make` has **zero warnings**, `make test` passes, **`make coverage` passes (100%
of lines and functions, see "Code coverage")**, the sanitizer run is clean, **the install/uninstall scripts still work (see "The install/uninstall scripts are checked on every update")**, `make shots` was regenerated and *looked at* (visual work), README and memory
are updated, and the report says honestly what was and was not verified.

## Source layout (headers and implementations are separate, one directory per module)

Headers live in `include/<module>/name.h`, implementations in `src/<module>/name.c`, and code
includes a header as `#include "<module>/name.h"` (compiler flag `-Iinclude`; never use
relative `../` includes or bare `#include "name.h"`). Only `src/main.c` is outside a module.
Tests are flat in `tests/test_<name>.c` (plus `alloc_fault.*`, the allocation-failure helper); the headless SDL game test is in
`tests/sdl/` (`test_sdl.c`, `test_draw.c`, `test_map_draw.c`, `test_room_draw.c`, `sdl_harness.*`); tools in `tools/` (`coverage.py` is the gate).

| Module | Holds | SDL? |
| --- | --- | --- |
| `core` | `config.h`, `tuning.h`, `geometry.h`, `mathutil.h`, `rng`, `input`, `padmap` (what a USB controller's inputs mean), `camera`, `view`, `json` | no |
| `world` | `tilemap`, `physics`, `levels`, `tree`, `debris`; the generator `levelgen` + `level_*`; the rules between things `game` + `game_*`; stages and the world map as data: `stage`, `worlds`, `progress`, `savefile`; the house as data: `house` (the list of rooms) + `roompiece.h` + `livingroom` and `room_<name>` (one file each); what he takes to the next level: `carry`; the Elf Workshop's machines `belt`, `mover` (also the gear platforms), `warp` + `cog` + `tinsel` + `attic` (toy-chute warps, wall gear teeth, tangled tinsel, the hidden loft) (not `Platform`: SDL owns it), `steam`, `press`, `valve`, `roller`, its layout struct `workshop.h`, `level_workshop` and `game_belts/movers/machines/valves/rollers/workshop/boiler/yoyo`; the sky stage's flight: `plane` (the biplane's physics) + `game_flight` (the rule) + `level_sky` | no |
| `player` | `player` + one `player_<ability>` per thing he does (`player_attack`: the controller's one A button picks item, snow or punch), `player_frames.h`, `projectile` | no |
| `npc` | `fling` (the arc every struck creature leaves the screen on), `penguin` (also the cave's worms: `species`), `snowman`, `bat`, `burrower`, `gull`, `bird` (Aurora Ridge's evil birds), `witch` (her cameo), `sealion` (the lake's), `trundler`, `jumper`, `chugger` (the Elf Workshop's), `freeze` (the Icy Sword's ice clock every creature carries), `enemy_ramp` (the crowd thickening along a stage), `wake` (the snowmen's wake rules, shared by the bats) — anything that acts on its own | no |
| `items` | `candycane`, `boomerang`, `coins`, `fire_lantern` + `fireball` (the Fire Lantern: the pickup and its one fireball), `icy_sword` (the lake's sword, a cane that never wears), `yoyo` (the workshop's Clockwork Yo-Yo, a Fire Lantern-slot item) — anything picked up or collected | no |
| `sound` | `synth` + `chip` + one `voice_<sound>` each; `sfx` + one `sfx_<thing>` each; the soundtracks: `music` (Winter Magic), `music_kit` (the shared bus/tones/pad/reverb/master), `music_tracks` (registry + which plays where), one `music_<place>` per further track (map, house, cave, lake, sky); `dsp.h` — samples and decisions, no output | no |
| `ui` | `font`, `hud`, `menu`, `pause`, `title`, `worldmap` — menu/HUD/logo/map *logic and pixels*, no SDL calls | no |
| `presentation` | `fx` + one `fx_<thing>` each, `wind_down` (the workshop's machinery winding down), `bernie_anim`, `scarf`, `tilestyle.h` — read-only observers of the game | no |
| `render` | `sprites` + one `sprite_<thing>` each; `render` + one `draw_<thing>` each; `render_menu` (+ shared `menu_style`), `render_worldmap` (+ `map_land`, `map_props`, `map_scenery`, `map_bernie`, `map_aurora`: the map's island, prop atlas, placements, mini Bernie and northern lights; the map's animated things are `draw_map_aurora/waves/marker/banner/caption/birds/sea_life/skaters/walkers/glints/comet/cloud_shadows/beacon/dust/tally`), `room_art` + `room_pen` + `room_colors.h` + one `room_<thing>` painter each (the living room) and `room_<name>_<thing>` each (the other rooms, table in `room_<name>_art.c`) + `draw_room` (the rooms), `backdrop`, `lighting`, `paint`, `text` | **yes** |
| `platform` | `platform`, `audio`, `keymap` (keymap needs only SDL's scancode header), `gamepad` (USB controllers: opened from SDL's arrival events, any port), `basepath` (where the executable is; the save file sits there) | **yes** |

## One thing, one file (never break this)

**Every new thing goes into its own file pair** (`include/<module>/x.h` + `src/<module>/x.c`),
never appended to a file that already holds another thing. A *thing* is a creature, item, tile,
sprite, sound, effect, draw call, Bernie ability, level feature or game rule. The big files that
used to hold many things were split on 2026-12-07 and now only **sequence** the small ones:

| Registry / sequencer (stays small) | Calls or lists | One file per... | Name pattern |
| --- | --- | --- | --- |
| `render/render.c` `render_world` | draw order | thing that is drawn | `draw_<thing>`, shared helpers in `draw_util` |
| `render/sprites.c` `define_sprites` + ids in `sprites.h` | atlas build | painted/hand-drawn thing | `sprite_<thing>` with `<thing>_sprites_define()`; `sprite_art` = palette, `Bitmap`, `SpriteDef` |
| `sound/synth.c` `specs[]` + ids in `synth.h` | sound table | sound | `voice_<sound>`; shared voices `voice_bell`, `voice_squawk`; building blocks in `chip` |
| `sound/sfx.c` `sfx_update` | observers | thing that is heard | `sfx_<thing>` exporting `sfx_observe_<thing>`; shared `sfx_emit` |
| `presentation/fx.c` `fx_update` + state in `Fx` (`fx.h`) | observers | thing with effects | `fx_<thing>` exporting `fx_observe_<thing>`; shared `fx_emit` |
| `player/player.c` `player_update` | abilities in a fixed order | thing he does | `player_<ability>`; shared facts in `player_body`; poses in `player_pose` |
| `world/game.c` `game_update` | rules in a fixed order | rule between two things | `game_<rule>` (`game_fall`, `game_penguins`, `game_snowballs`, `game_coins`) |
| `world/levelgen.c` `level_generate` | generator parts | part of a level | `level_<part>` (`builder`, `hazards`, `terraces`, `boomerang`, `limits`, `params`) |
| `world/house.c` (rooms) + `world/livingroom.c`/`room_<name>.c` `k_pieces` + `render/room_art.c` `k_painters[]` / `room_<name>_art.c` | the things standing in a room of the house | piece of furniture or decor | `RoomPieceKind` (living room, shared) or `<Room>Kind` from `ROOM_KIND_<NAME>` + `room_<thing>.c` / `room_<name>_<thing>.c` exporting `..._paint` |

Rules that go with it:
- A new thing = new file pair **+** one line in the registry that sequences it (and the id in the
  enum/table when there is one: `SpriteId`, `SoundId`, `Fx` fields). Wildcards in the Makefile pick
  up `draw_*`, `sprite_*`, `voice_*`, `sfx_*`, `fx_*`, `player_*`, `game_*`, `level_*` files; a file with
  any other name needs a line in its module's list.
- Anything two files need goes in a shared file (`draw_util`, `player_body`, `sfx_emit`, `fx_emit`,
  `level_builder`, `sprite_art`, `chip`) — never reach into another thing's file for a private
  helper, and never copy it. Helpers made public get the file's prefix (`player_feet_y`, `fx_emit`).
- A **facade header** (`levelgen.h`, `fx.h`, `sfx.h`, `synth.h`, `sprites.h`, `render.h`, `player.h`,
  `game.h`) declares the module's public API even where it is implemented across several files;
  those implementation files (`level_limits.c`, `level_params.c`, `player_pose.c`) have no header of their own.
- Still single-file because each is *one* thing, not a registry: `sound/music.c` (one soundtrack),
  `render/backdrop.c`, `ui/title.c`, `presentation/bernie_anim.c`, `npc/snowman.c`, `render/render_menu.c`,
  `render/render_worldmap.c`, `ui/worldmap.c`, `platform/audio.c`, `main.c`, and `core/tuning.h` (the one sheet of every gameplay number, by rule 4).
  When a second soundtrack/backdrop/menu arrives, first move the shared parts out, then add its file.
- Splitting a file is a pure move: prove it with the same tests, a byte-identical `make shots`/`make sounds`/
  `make dump`, and a clean sanitizer run (the 2026-12-07 split did exactly that).

**Where a new thing goes** (details in each skill): a new creature → `npc/`; a new pickup,
weapon or collectible → `items/`; a new level feature or tile → `world/` (`level_<part>.c`, placement from its
own RNG stream); a new Bernie ability → `player/player_<ability>.c`; a tunable
number → `core/tuning.h`; a new sound → `sound/voice_<sound>.c` + `sound/sfx_<thing>.c`; a new particle/glow/
motion → `presentation/fx_<thing>.c`; a new sprite → `render/sprite_<thing>.c`; a new draw call →
`render/draw_<thing>.c`; a menu screen → `ui/` (logic) + `render/render_menu.c` (drawing). A brand new
*kind* of thing gets its own `include/<module>/x.h` + `src/<module>/x.c` + a suite in `tests/` and
a line in the Makefile list of its module (`WORLD_SRC`, `ITEMS_SRC`, ... — engine modules join
`ENGINE_SRC`, SDL ones `PLATFORM_SRC`). Create a new module directory only when a group of
files shares a reason to exist that no current module covers; add it to the Makefile header
comment and this table (the README has no Layout section).

Dependency direction (checked against the actual `#include`s): `core` ← the gameplay group
(`world`, `player`, `npc`, `items`) ← `sound` ← `ui` ← `presentation` ← (`render`, `platform`) ←
`main.c`. Inside the gameplay group includes already go both ways (`game.h` ties everything
together; `player` ↔ `items` ↔ `npc`), so treat those four as one layer. Never include
*upward*: `core/` includes nothing from other modules, `sound/` must not include `ui/` or
`presentation/`, no engine module includes `render/` or `platform/`. (`platform/` only uses
`core` and `sound`; `render/` also uses `presentation` and `ui`.)

## Code coverage: 100%, never violated (2026-12-07)

**Every executable line and every function under `src/` and `include/` is run by the tests. This rule is never
violated, never "mostly", never "later".** The user made it a standing project rule on 2026-12-07 after the
code-quality refactor. It is enforced by a gate, not by good intentions:

```
make coverage      # instrumented build (build-cov/), runs everything, then tools/coverage.py; exit 1 on any gap
```

`tools/coverage.py` merges gcov counters from every run and prints each line that never ran, with its source text. It demands
two things, both 100% of lines **and** of functions (branches are reported, to guide test writing, not gated):

1. **The engine** (`core`, `world`, `player`, `npc`, `items`, `ui`, `sound`, `presentation`, `platform/keymap.c`) by the **unit
   tests alone** (`make test`). A line that only runs while a screenshot is taken is not tested.
2. **The rest** (`main.c`, `platform/`, `render/`) by all headless runs together: `tools/render_shots.c` (a scene for every
   draw state), and `tests/sdl/test_sdl.c` (the real game, `main.c` compiled as `app_main`, played from a script of key
   presses on SDL's dummy video/audio drivers; `tests/sdl/sdl_harness.c` wraps the SDL calls so any of them, and any
   start-up step, can be made to fail on demand).

How the unreachable-looking lines are covered (in this order; an exemption is the last resort):
- failed `malloc`/`calloc` in engine code: `tests/alloc_fault.h`, `alloc_sweep()` fails each allocation in turn (the unit-test binary
  links `--wrap=malloc,calloc`); each allocating function gets a sweep in `tests/test_alloc.c`; the sanitizer run proves no leaks;
- failed SDL/OS call in `render/`/`platform/`: `fault_arm(FAULT_x, n)` in `tests/sdl/sdl_harness.h`; a new call to make failable goes into
  `SDLTEST_WRAPS` (Makefile) and `sdl_harness.c`;
- code nothing can reach is **dead code or a bad shape**: delete it or restructure it so it is real (a table, a loop, a merged `default:`, an
  input parameter a test can set: `title_build_text`, `game_init_blank`). Prove a pure refactor with identical `make dump`/`make sounds`/`make shots`.

**Exemptions** exist only for code that cannot run without a real device or an OS failure no wrap can cause, **never engine code**:
`/* cov-exempt: reason */` (a line), `cov-exempt-start:`/`cov-exempt-end` (a block), `cov-exempt-file:` (a file). Each needs a reason, is
printed by `make coverage` on every run, and **must be named in the report as a deviation**. Never add one to turn a build green.

**Every piece of new code added from now on is covered 100% too, in the same change** (the user's explicit order, 2026-12-07). New
file, new function, new branch, bug fix, tweak, refactor: the lines it adds or touches must run in a test before the work is
reported done, and the baseline never drops (the gate is absolute, so one uncovered new line fails `make coverage`). Concretely:
- a new engine thing ships with its unit tests (and its failed-allocation sweep if it allocates); a new draw call ships with the
  `tools/render_shots.c` scenes that paint each of its branches; a new `main.c`/`platform` path ships with a `tests/sdl` script or fault;
- never loosen the gate to fit new code: no edits to `tools/coverage.py` thresholds/scope/`ENGINE` list, no dropping files from the
  Makefile lists or `SDLTEST_WRAPS`, no `cov-exempt` to skip a line you could test, no deleting a test to make a line "dead";
- never write code you do not intend to test: defensive branches and `default:` cases that no test can reach are not added;
- report the `make coverage` figures (lines, functions) in the end-of-task report; "not run" or "couldn't finish" is stated, not hidden.

Rules that go with it: tests are written *with* the code (a feature without its tests is unfinished); a test must assert an effect, not
merely run a line; a bug fix adds the test that failed; tests are never deleted or weakened to dodge a gap; a new file nothing runs is
reported as NOT MEASURED. Where it goes in a change: `feature-workflow` step 5, `code-quality` ("Code coverage"), `verify-visuals` (a shot per draw state).

## The house: the living room and five more rooms (2026-12-07, design in progress)

The first stage actually begins in a living room (the user's own, from two photos in `~/Downloads/IMG_4727.jpeg` and `IMG_4728.jpeg`, one the
continuation of the other, joined into one wider room): a **flat, classic platformer view**, never realistic or isometric, a brand new
recreation in the game's own style. It is one room of the house (`make stage STAGE=house`); there is no way to start a room alone any more (the room
keys stay for `render-shots DIR room KEY`).
Iterate on the *design* first: tweak a `room_<thing>.c`, `SDL_VIDEODRIVER=dummy ./build/render-shots build/room room`, convert `35_room_*.bmp`
and look (`verify-visuals`). The plan (what stands where) is `k_pieces` in `src/world/livingroom.c`; the solid blocks (what he can stand on) are its
ASCII; a piece painted where it is not solid, or solid where nothing is painted, is a bug (`tests/test_livingroom.c`). Bernie is a toy in it
(22 px in a room 224 px tall): furniture is platforms, tile-aligned heights (2 tiles = a jump). New decor = a new `RoomPieceKind`, a painter file, a row in
`k_painters[]` and a piece in `k_pieces`, plus the same 100% coverage as everything else (`tests/sdl/test_room_draw.c`, `tools/render_shots.c`).

The first stage will be the whole home: besides the living room there are the **staircase** (entrance hall), **upper-staircase**, **bedroom**, **playroom** and **kitchen**
(photos `IMG_4734`..`IMG_4740` in `~/Downloads`), each recreated flat at the *same scale* as the living room and **tidied** (the user: "some of these rooms are a mess"), each
linked into one house (`make stage STAGE=house`; before 2026-12-08 each was playable alone with `--room KEY`, now gone: the user wanted stage identifiers, `house` and the stages' keys, not room ones). A room is DATA in its own
`world/room_<name>.c` (ASCII solids ('B' furniture, '=' a one-way platform he can jump up through and stand on) + `RoomPiece`s, exported through a small accessor function `room_<name>()`, because gcov cannot measure a file that only holds tables), its kinds
of piece are `ROOM_KIND_<NAME>` + n (`roompiece.h`: shared kinds below 100, then a range of 100 per room), its painters `render/room_<name>_<thing>.c` in the table of `room_<name>_art.c`
(`room_<name>_painters()`), its views for screenshots `tools/room_views_<name>.h` (`render-shots DIR room KEY`). `tests/test_house.c` and `tests/sdl/test_room_draw.c` check every room the same
way (a room may be narrower than the screen, >= 256 px: it is centred, black beside; a piece with `front` set, `ROOM_FRONT`, is drawn in front of Bernie); the rooms are fixed scenes, **no randomness**; `--stage house` (`world/housewalk.c`) links them with a dithered fade (`render/draw_transition.c`); each room has its own `tests/test_room_<name>.c` (solid where painted, a bot that only runs and jumps reaches the exit) and `tests/sdl/test_room_<name>_draw.c`.

`scripts/` (not C, not measured by the gate): `install/install.{sh,ps1}`, `uninstall/uninstall.{sh,ps1}` and `update/update.{sh,ps1}` (2026-12-13: sets the old executable aside, runs the latest install script of the same repo and branch, keeps the save, puts the old one back if the install fails; the README's "Easy Install & update" holds the one-liners), the player's one-click build of ONE executable (see README "One-click build"): it leaves only that file (no links, launchers, PATH edits or kept toolchains), builds in a temporary folder that is always deleted, shows a progress bar, and runs `make build/bernie-max`, never the plain `make` (that is the developers' gate); uninstall keeps the save unless `--purge`. Bernie is its icon (`render/draw_icon`, `tools/make_icon.c`).

## The install/uninstall scripts are checked on every update (2026-12-11, the user's standing rule)

**For every update, whatever it touches, check that `scripts/install/install.{sh,ps1}`, `scripts/uninstall/uninstall.{sh,ps1}` and `scripts/update/update.{sh,ps1}` still work, and say what was and was not checked in the report.** They build the game from source, so any change can break them
(a new source directory, a new library or SDL call, a Makefile edit, a renamed target, a new file the link needs).

1. **Every update, run the Linux flow for real** in a throwaway `HOME` and working folder under the scratchpad (never touch `build/.bernie-max.json`):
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

## Mistakes made before — do not repeat

| What went wrong | Rule |
| --- | --- |
| Forward punch arm took ~6 rounds of the user's screenshots (position, x, length) | Render a zoomed strip of the frame, compare it with the approved reference pose (the upward punch), fix, repeat *before* showing the user. Fix both punches whenever one is changed. |
| Walking legs "looked like a skeleton / nothing like standing legs" — **twice** (after the first build and again after the Bernie redesign) | Every gait/jump/climb frame must be built from the *same leg layers* as the standing pose. Always view standing next to a mid-stride frame. |
| Standing arms looked like a T-rex; back-view climbing arms were "awful" for three rounds | Check proportions at game scale *and* zoomed; tuck arms, overlap the body, draw order torso-over-arm when seen from behind. |
| Screen-fixed vignette dither drawn over Bernie made grey "spots" on his face | Nothing with a screen-anchored pattern may be drawn over a character; scenery overlays go *under* the action. |
| Parallax mountains showed a visible repeat seam | Tiling art must colour-match at the wrap; verify by rendering two periods side by side. |
| Presents "decreased" / "gone" reported three times; I could never reproduce | After touching the sprite enum, atlas or level generation, diff pictures and counts against the previous commit (`make dump`, `make shots` before/after). When a report cannot be reproduced, say what was measured and ask for the seed (`level seed:` line) and launch command rather than guessing. |
| Forgot sounds twice ("FORGOT TO ADD A SOUND" for cane throw, snowball throw) | Every new event/item/creature action gets its sound **in the same change** (see `sound-fx`). Audit all verbs: start, hit, miss, break, pick up, throw, land, catch, wake, hurt. |
| Snowball sounds were "not liked"; first throw sounds soft/heavy | Frequent sounds are mild; throw sounds are crisp and arcade-y; the same action by Bernie and by an NPC shares a sound; each event needs a *distinct* sound. |
| First jump seemed silent (output hardware fades in after pure digital silence) | `platform/audio.c` keeps a -86 dBFS dither floor. Never remove it. |
| Added music/mute keys nobody asked for; music "stopped after ~9 minutes" (never reproduced) | No unrequested keys. If music stops while SFX continue, suspect corrupted music state (`music_ready/position/gain/data` in `platform/audio.c`) — do not blame a key. |
| Terraces built as dirt ledges; the user wanted **stones and presents** | Use the game's existing materials (brick slabs, presents) for new structures. Say how an ambiguous request was read. |
| Ladder top: holding Up+Right jittered between side and back view and Bernie could not leave | Test every held-key *combination* at every state transition (mount, top, step-off, ladder + direction), and make transitions lock for a few ticks. |
| Layering bugs: held cane in front of a pine; held cane in front of a planted cane; tree base showing Bernie's shadow | Consult the draw-order list in `art-style-consistency` and render one shot per overlap pair. Planted canes are in front of everything of Bernie's; front trees cover everything of his. |
| Misread "reduce the firing speed by 50%" as slower animation | A "rate" is the gap between uses; animation timing stays as is. If both readings are plausible state the reading you chose. |
| Snowman chance rolled on each approach; user wanted it fixed at spawn | "Random but fixed for that entity forever" = roll once in the `*_add` function and store it on the entity. |
| Boomerang never found in a whole level | Rare, important items must be **guaranteed** and placed where the player will see them (next to a snowman on a platform, 10–30% into the level). |
| Coin counter halved but its pop-up swell not | When scaling one element, scale every effect attached to it in the same proportion. |
| Sword feel "dull" | Keyframe the motion (anticipation, snap, follow-through, impact flash) instead of linear tweens. |
| Engine error paths (failed allocation, NULL results, a dead `default:`) were written but never run | The 100% coverage rule (2026-12-07): every line runs in a test. Make the path reachable (`alloc_sweep`, a parameter the test can set, an SDL fault from `sdl_harness`) or delete it as dead code. No exemptions for engine code. |
| New code added later could slip below 100% unnoticed | `make coverage` is absolute (any uncovered line fails), so new code carries its tests in the same change; never relax the gate, its scope or its thresholds; run it before every report. |
| A new `Game` per stage reset Bernie's money, cane and boomerang when he went through the map (2026-12-07) | Anything he carries from one level/stage to the next goes in `Carry` (`world/carry.h`); `main.c` keeps one across stage entries. A new thing he can hold must be added to it. |
| The player's `.bernie-max.json` was wiped by a rebuild (the SDL test shared it with the game; `make clean` deleted it) (2026-12-10) | The save is the user's: tests run from `build/sdltest/`, `make clean` keeps it; never delete it, recreate it from the user's words if lost |
| Snake "revamp" replaced the caterpillar concept; bats looked like "a vampire head" (2026-12-09) | A revamp keeps the old concept and improves it; judge a creature at game scale in every state against the approved bat before showing it (`character-design`) |
| Lava stones were singles with presents in the gaps, leaving 1-column gaps (2026-12-09) | A range rule ("at least a double") is a named constant, clamped and tested on every generated instance; no breakable thing is the only way across (`stage-design`) |
| A request "keep the number, add a ramp" must not change the base; "resets every level" was easy to misread (2026-12-09) | Restate edges (start, end, next level, exclusions) in the plan and prove each with a test (`test_enemy_ramp.c`) |
| Glimmer Lake's first pass was a second art style (own pines, clouds, backdrop, ice box round frozen foes), the sealion read as a wolf, gulls as blobs; eight fixes in one message (2026-12-10) | `first-try-quality` gates A and B: style match sheet beside the forest asset, references and five defining features, two critique rounds at game scale before showing; a state is the creature itself turned |
| Sealion breach, sealion wake and the gull's top were cut off at the box edge, three reports in an afternoon (2026-12-10) | The box covers the farthest pixel of the worst pose + 2 px (`*_REACH`) and a border test renders every state x phase x facing (`first-try-quality` C) |
| "Respawn where he fell" was asked for the lantern, then the boomerang, then the sword; the gull's redesign made it bigger (2026-12-10) | A rule stated for one thing is a class rule (gate D); a redesign has a frozen list (gate E) |
| Ground cracking/sealion percentages read one way, floating stones too high to climb (2026-12-10) | Name the base of every percentage and measure it over 40 seeds; assert every platform reachable from a lower one (gates F, G) |
| House rooms too wide and empty ("bring everything closer" x4), invented pieces (radiator cover, piano, second door), ragged curtains, a visible sink; stairs shipped with one route working; the first border touch sometimes did not transition (2026-12-08) | Compactness numbers, piece -> photo evidence, and the traversal matrix with held keys (gates H, I, J; `interior-design`, `pc-npc-movement`) |
| Messages the user typed while work was running (fixes, "a few more sealions", "the map, go nuts") were easy to miss; sub-agents left running; seven parallel agents hit the usage limit (2026-12-08..10) | The ledger includes queued messages (gate K); stop everything you started (gate L); 2-3 agents per wave, tail logs (`agent-sandboxes`) |
| Evil birds came back "way too big relative to the plane", then "unfinished", then "flat" (two mid-turn rounds, 2026-12-11); a witch scale went NaN at the end of her pass; `make coverage` failed on an engine helper only the painters called | Size is a named ratio against the thing it meets, fixed *before* drawing; per-pixel creatures get tone ramp, rim light, contrasting parts and details in the first pass (`first-try-quality` B5-B6); envelopes are sampled at `u = 0` and `1`; a hazard is measured with an idle and a dodging bot (F); every exported engine helper has a unit test, and `make test`/`make sdltest` are green before the long `make coverage` (`code-quality`) |
| The scripts build from the repo, so a Makefile or source-layout change can silently break the one-click install (2026-12-11) | Re-run the Linux install/uninstall flow on every update and re-read the `.ps1`/macOS paths ("The install/uninstall scripts are checked on every update") |
| User could not commit: stale `.git/index.lock`; `build/` was tracked | `build/` is in `.gitignore`. Check no git process runs before removing a lock. |

## Things Claude cannot do here — be honest about them

- It **cannot hear** audio and **cannot see the live game**. Sounds/music are verified
  numerically (levels, clicks, seams, pitch); visuals through `make shots` BMPs converted to PNG
  (PIL) in the scratchpad and viewed with Read. Say so in the report and expect tweak requests.
- Do not claim "looks great" about something you did not look at. Do not claim a bug fixed that
  was only reasoned about; reproduce it in a test or a shot first.

## Reporting style

End each task with a short, plain summary: what changed (named knobs and files), what was
verified (test count, SAN, shots), what could not be verified, and any judgement call the user
has not confirmed. No recap of the request, no marketing language.

## The world map and stages (2026-12-07)

- **The second stage, `ember-caverns`** (2026-12-09, the user): a brown and grey cave (`LEVEL_THEME_CAVE`: roof of `TILE_ROCK`, lava in every pit that he falls
  into like a forest pit, drawn in front of him), with **no snow** (and none in the house: `Player.snowless`, so Shift throws no snowball there), a **Fire Lantern**
  pickup (a brass lantern with a moving flame in it; **Shift, Ctrl and Alt** cast one fireball at a time (Ctrl/Alt still punch with no lantern in hand); it pierces enemies, burns presents, stops on unbreakable tiles or the screen edge), **worms** (drawn as caterpillars: `render/draw_worms.c`) instead of penguins
  (`Penguin.species`; each worm a random colour, mostly green: `npc/worm_colour.c`), **bats** in the roof (asleep only their ears show below the rock; wake by the
  snowmen's rules, `npc/wake.c`, but a late riser's timer is 5 s; struck = gone for good) and **worms that burst from the floor** (10% per visit). **Way more lava** (pit weight 16..22),
  including a few much wider fields crossed on **double** brick stones (`LAVA_STONE_COLS`) with gaps of two or more (`LAVA_GAP_FLOOR_COLS`), no presents (2026-12-09, the user: "blocks above it are doubles... the gap at least a double too"; `HAZARD_LAVA_FIELD`, `level_hazards.c`), and **the lakes throw fire up**
  (`world/lava_spit.c`: arcs up and down, touching one shoves him; never two within `LAVA_SPIT_MIN_GAP` = 1 s; a lantern lost in the lava and a boomerang lost in any pit are put back on the bank beside the pit; an airborne somersault knocks a bat out; `LAVA_SPIT_*`). Past the forest's pole there is its mouth (scenery). **Money is always kept**: across stages and the map, and written to the save file's
  `"money"` key whenever play is left (`main.c` `store_save`; the map shows the top-right counter).
- **The third stage, `glimmer-lake`** (2026-12-09, the user: "the best stage yet"; revised 2026-12-10; README "Glimmer Lake"): a frozen lake on a sunny day in a snowstorm (`LEVEL_THEME_LAKE`,
  `world/level_lake.c`). **100% of the ground is one flat frozen lake** that slides a great deal (`TILE_ICE`, `Player.on_ice`, `ICE_*`); **no rocks standing on it, only floating ones** (`world/level_floaters.c`: staircases that start at the first tier and climb one tier at a time, at most 35% of the level); **no pits**: **thin ice** (`TILE_THIN_ICE`, about half the ground in fields of 4-wide patches with 2-wide ribs that hold,
  `world/thin_ice.c`) looks exactly like the rest, cracks (`render/draw_thin_cracks.c`) and breaks **5 s after the first step** into a hole to the water (`game_water.c`). Enemies: **evil gulls** (`npc/gull.c`), **sealions** (`npc/sealion.c`: on floating big rocks or ambushing under thin ice,
  never go away for good) and the forest's **penguins**. **The Icy Sword** (`items/icy_sword.c`, a cane that never wears) **freezes what it hits for 5 s** (`npc/freeze.c`): the creature itself goes ice blue with snow and sheen (`render/frost.c`, `draw_frozen.c` for the glints), never a block round it. The stage ends at **a red biplane** (`sprite_biplane.c`, `draw_biplane.c`) instead of the pole. Art: **the forest's own painters and pine sprites in a day palette** (`backdrop_parts.c`, `backdrop_lake.c`), `Fx.storm`, music `Glimmer` (`music_lake.c`).
  Judgement calls to confirm: the snowstorm is dense wind-slanted snow under a sunny sky; freezing works on every enemy; a breach shoves him rather than killing him; the plane is only the goal.
- **The fourth stage, `aurora-ridge`** (2026-12-10, the user: "Blizzard Pass will come later"; README "Aurora Ridge"; **only the flying is built, enemies etc. come next**): Bernie flies **the red biplane** (the lake's, redesigned from the user's reference, red where it was blue; now also the lake's parked plane) high in a sunny blue sky with clouds, a sea of cloud and peaks below and a mild aurora (`LEVEL_THEME_SKY`, `world/level_sky.c` an empty level; `game_flying` -> `game_update_flight`, `world/plane.c`: free flight with inertia, no auto-scroll, up/down, **never backwards** (the user, 2026-12-10: Left throttles back to half the scene's pace and slides the sprite to the left edge; the scene always flows forward: `Plane.speed`/`scroll`), an idle weave so it is never static, a pitch spring: nose down clockwise in a dive, up counter-clockwise in a climb, nine pre-rendered tilts `SPRITE_BIPLANE_0..8`). Bernie's body is seated at the cockpit neck every tick (only his head shows), so his anim, scarf and fireworks follow. The finish is a gate of light (`draw_sky_gate.c`) and the plane flies on. Sounds `SOUND_PLANE_*` (two loops: `Sfx.engine`, `Sfx.wind`, `AUDIO_MAX_LOOPS` 3, `audio_silence_loops`), music `Afterburner` (`music_sky.c`: rock, E minor, 140 BPM, `kit_guitar_tone`). Both planes (the lake's parked one shares the sprite, `draw_plane_trim` and `plane_parked_middle`) leave a faint white smoke from the tail tip (`PARTICLE_CONTRAIL`, `PLANE_SMOKE_*`) and the parked one's propeller always runs. The lake's plane **takes off with him straight into this stage** (the user, 2026-12-10: "yea do that"; `world/game_takeoff.[ch]`: he hops in, it runs along the ice and climbs; `housewalk.c` `k_flights` carries him on through the one fade, the plane flying on; the lake is saved as cleared at take-off; `LAKE_RUNWAY_COLS` gives it ice to run on). Gingerbread Village is stage 5 and Blizzard Pass 7 now. **Evil birds and a witch** (2026-12-11, the user; README "Evil birds..."): `npc/bird.[ch]` (8 plumages, sizes `BIRD_SIZE_MIN` 0.8..1.5, 40% vicious: warn, lunge once, then fly by), `game_birds` (any bird touching the plane throws it: `PlaneState` KNOCKED -> AWAY -> RETURNING, blinking `PLANE_INVULNERABLE_TIME`), `npc/witch.[ch]` + `game_witch` (a screen-space script at the very end, a loop-the-loop, a laugh with "ha"s, no hit box), painted per pixel through `render/shape_canvas` (`draw_birds`, `draw_witch`, `draw_plane_tumble`), seven new voices. The user wanted the birds smaller (they were "way too big relative to the plane") and more finished (dimension: warm light, indigo shadow, a rim light). Judgement calls to confirm: Left slides and throttles back, jump keys do nothing in the sky, the gate, the lake's plane replaced, the take-off's numbers and the lake's plane standing 14 tiles earlier.
- **The fifth stage, `gingerbread-village`** (2026-12-11, the user's long brief; README "Gingerbread Village"; the user struck out: the Technical Specs section, the cannon's ammo limit, the "can't be stomped" Crusher sentence, the Sniper's telegraph and the thaw/tally ending): a candy street (`LEVEL_THEME_VILLAGE`, `world/level_village.[ch]`, zones as shares of the level, syrup pits via the lava-field machinery and `game_syrup.c`, the last 48 columns a foundry gate + arena). `has_goal` is false: the **Cannon Tank** (`npc/tank`, `game_tank`: 9 hits in 3 phases, core open only while venting) replaces the pole and its defeat calls `game_finish_stage`. Creatures: **Gumdrop Grunts** (`npc/grunt`), **Icing Snipers** (`npc/sniper`: arcing blobs, a sticky patch `Player.sticky_timer`), **Candy Cane Crushers** (`npc/crusher`: tough = 2 hits, shockwaves), **trapped villagers** (`npc/villager`: only the cannon's swirl frees them, all five = a coin shower); things: **gumdrop springs** (`world/spring`) and **rock-candy spikes** (`world/spikes`). The **Peppermint Pop Cannon** is a Fire Lantern-slot variant (`FireLanternPickup.cannon`, `Player.lantern_is_cannon`, `Carry.lantern_is_cannon`, `FireballKind`): tap = a disc that bounces once and chains through foes, hold `CANNON_CHARGE_TIME` = the swirl; **no ammo**. Music `Sleigh Bells` -> `Foundry` (`game_in_foundry`). Not built: crumbling cookie bridges, marshmallow stones, gumball boulders, warp chimneys, the brief's foreground scenery. **2026-12-11 later (the user's two improvements):** the foundry gate has no ceiling and no cut any more (the street goes on to the boss) and an **iron door grows out of the ground behind him** when he crosses the line (`game_tank.c` `grow_door`, `Game.arena_door_*`, `ARENA_DOOR_EVENT_*`, `TANK_DOOR_ROW_TIME`, voices `arena_door_rise/shut`); **sky platforms** (`world/level_village_sky.[ch]`, `SKY_PLATFORM_*`): a one-way waffle ledge 8 tiles up over nearly every spring that has room (made red) plus added ones in the gaps, 12-26 a level, with presents, and **the Pop Cannon's box stands on one instead of on the ground** (`VILLAGE_CANNON_FROM_END_COLS` is gone; the red spring is 175%). **Second round (the user, firmly):** the boss must be in the same scene (the camera glides, `arena_camera_floor`, never jumps) and finishing a stage starts the next at once (see "Finishing a stage starts the next one at once").
- **The sixth stage, `elf-workshop`** (2026-12-11, the user's "Level: Elf Workshop" brief; README "The Elf Workshop and the Clockwork Yo-Yo"): a toy factory (`LEVEL_THEME_WORKSHOP`, `world/level_workshop.[ch]`, layout in `Workshop`): belts, moving catwalks and lifts (`Mover`), steam vents + valves, presses, rolling toys, **Tin Soldier Trundlers, Jack-in-the-Box Jumpers, Choo-Choo Chuggers**, five caged elves in the Packing Hall's gallery (any blow opens a workshop cage; all five = a coin shower, there are no lives), and the **Clockwork Yo-Yo** (Fire Lantern slot, `Player.lantern_is_yoyo`, `Carry`; tap throws, holding after the throw spins). It **ends at the standard pole on the last belt** (the user, 2026-12-12; `has_goal` is false only in the village), the machinery winds down, elves cheer from windows, a sleigh runner rolls off. **It follows the village through `stage_next` with no map between.** Music `Clockwork Carol` -> `Boiler Room` (`game_boiler`). **Second round (2026-12-12, the user: "you must build these concepts"):** toy-chute warps (`world/warp`, `game_warps`: Down on a pipe's top, the one fade `Way.by_warp`, coins spray out of the exit; placed last where nothing stands), the hidden loft (`world/attic`: a hatch over the gallery opened by the fifth freed elf, with a secret flush chute), gear platforms (`MOVER_GEAR`), wall gear teeth (`world/cog`, only the teeth shove), the tangled tinsel (`world/tinsel`, a high jump slows him 1.5 s) and the machinery winding down as a visual (`presentation/wind_down`). **Third round (2026-12-12, seven fixes):** belt treads run with the belt; **a struck creature is never switched off on screen and never waits: it is thrown at the instant of the blow on the penguin's arc (`npc/fling.[ch]`, `game_fling`), for every creature (class rule; a first pass made them lie 0.45-1 s first and was rejected)**; an 8-tile steam plume that dissolves smoothly; pipe ladders 20 px like the forest's; the Yo-Yo breaks presents (`player_break_tiles`) and bobs when idle; the pole at the end; ladders climbed to a one-way shelf can be left (`tilemap_is_support`); a lift's shelf holds him when he walks off it (`game_movers.c` `step_onto_shelf`); the sleigh-runner rail at the pole is gone. **Declined by the user: lives** (the elves' reward stays the coin shower) and **the art pack's upper-left light** (upper right everywhere). Not built: a separate coin-room scene, shutters, heat shimmer.
- **Fourth round (2026-12-12, two asks):** the Clockwork Yo-Yo's box now stands **inside the hidden loft** (`WORKSHOP_YOYO_ATTIC_COLS`), so all five elves must be freed to open the hatch and get it; the **final belt is a gauntlet** (`world/level_gauntlet.[ch]`): it runs backwards at `BELT_FINAL_SPEED` 85, with `WORKSHOP_GAUNTLET_SOLDIERS` 25 soldiers at random places marching either way (six coats, `Trundler.parade`, `trundlers_add_parade`) and one train on it; a flung enemy tumbles in quarter turns like a penguin (`render/tumble.[ch]`, `FLING_TUMBLE_RATE`; the sniper is thrown, no longer crumbles; no lying-down or squash pose is added to a thrown one).
- **The seventh stage, `blizzard-pass`** (2026-12-14, the user's long "Level: Blizzard Pass" brief; **the first pass is built, feedback round one done**): a mountain pass at midnight (`LEVEL_THEME_PASS`, `world/level_pass.[ch]`, layout in `world/pass.h`: Moonlit Approach, Bone Ravine, Avalanche Slope, Frozen Graveyard, Summit Ridge, then the standard pole). **It follows the Elf Workshop through `stage_next` with no map between.** A **headwind** (`world/wind.[ch]`, `Player.wind_push` is a target-velocity offset, `WIND_BASE_PX`/`WIND_GUST_PX`) with gusts, calm pockets (shelters, the staff's bubble) and **gust-free lulls over every crevasse** (judgement call: a gust peak makes a crevasse jump impossible and ledges crumble while he waits; the generator's `PASS_WIND_JUMP_LOSS_COLS` keeps every gap crossable against the steady wind, proved by a bot over 8 seeds x 3 difficulties); **giant snowballs and sleds** (`world/avalanche`), icicles, drifts, crevasses (floes, crumbling `THIN_ICE` ledges `PASS_LEDGE_COLS` 2, rope bridges as `TILE_SHELF`, ice walls as ladders). Creatures: **Bone Wanderers, Swordsmen, Archers** (`npc/wanderer|swordsman|archer`, `npc/bone_ground`; all BREAK when struck (below), all in `test_claire.c`), **five frozen travelers** on the graveyard route (`VillagerField`; freeing all five = the coin shower: the brief's extra life is read that way because lives were declined). **The Winter Staff** (`items/bell_staff`) is a lantern-slot item (`FireLanternPickup.bell`, `Player.lantern_is_bell`, `Carry`): tap rings a shockwave that stuns and clears snow, hold `BELL_CHARGE_TIME` for the calm bubble. Music `Moonlit Approach` etc. (`music_pass*`), 34 new voices (`sfx_pass`), `fx_pass`.
  **Feedback round one (the user, 2026-12-14):** (1) "all skeletons suck... bigger, much better designed, more details and scary": all three are **bigger** (`WANDERER_HEIGHT` 34, `SWORDSMAN_HEIGHT` 37, `ARCHER_HEIGHT` 36, `SKELETON_RADIUS` 40 in `draw_wanderers.h`; hit boxes scale with the art) and painted by `render/skeleton_parts.c` (a hand-pixelled skull with brow, glowing socket, teeth and a dropping jaw; chevron ribs; spine; pelvis; knuckled arms; kneed legs) plus per-kind costume (`draw_wanderers/swordsmen/archers`: heap with skulls, manacle and chain, rags; horned dented helmet, pauldron, strap, notched sword, teal-lined cloak; deep hood with a burning eye, quiver, bigger bow); (2) the staff is redone after the user's Gandalf-like reference: an ivory shaft and an **open-lattice teardrop head with a cyan smouldering core**, a bell hung in it, wisps rising (`draw_bell_staff.c`, `GLOW_SPIRIT`); (3) **much more snow**: `FLAKE_BLIZZARD_EXTRA` 8 on top of the storm gain, bigger flakes and longer streaks in the pass (`FX_MAX_FLAKES` = 15x calm); (4) **fog**: `render/draw_pass_fog.[ch]`, three Bayer-dithered banks rolling left, thicker in a gust, drawn under the tiles and creatures; (5) **the invisible platform** was the long graveyard rope bridge only being drawn from its first plank (so a camera in the middle saw nothing): `draw_rope_bridges.c` now draws the visible slice of any bridge (`tests/sdl/test_pass_draw.c`). Light comes from the upper right (the project rule beats the art pack's upper-left).
  **Feedback rounds two and three (the user, 2026-12-14):** (1) the **banners** were redesigned twice (`draw_pass_props.c` `paint_banner`: a war banner on a cairn, deep swallow-tailed cloth in crimson/black-violet/rust against the night, a gold/frost/bone trim, a horned skull with ember eyes over crossed bones, bitten edges, cloth that sways in waves); (2) the **black stains in the corners** were the front crags and rags of `draw_pass_front.c`: removed; (3) the **wind-shelter rocks** ("I dont know what these are") are now three rounded, lit, cracked boulders with a snow cap and the drift in their lee (`paint_shelter_rock`); (4) the **staff's head is apple-sized** (~7x9 px) and **identical planted and in hand**; (5) **the staff's bubble stops arrows** (`archers_block_arrows`, `SOUND_BELL_DEFLECT`) and follows him, and **the waves travel twice as far** (`BELL_RING_RANGE_PX` 148, `BELL_CHARGED_RANGE_PX` 276); (6) **the waves do not go through barriers or creatures**: the ring ends at the first wall in front of it (a wall two tiles tall: solid at his fist's height AND `BELL_BARRIER_RISE_PX` higher, `bell_ring_wall_probes`; a first version stopped it on every one-tile bump of the ground and the staff "stopped midway and nothing came out", measured on the real level: 452 of 709 rings died early, now only against real 2-tile walls) and at the first creature it strikes (`BellRing.spent`, `bell_ring_stop`; the creatures at its front that tick are all struck, the ones beyond are spared); (7) **ALL skeletons break and get up, none ever leaves the screen**: a blow makes a Wanderer, Swordsman or Archer BREAK where it stands (`*_COLLAPSED`, `npc/skeleton_fall.[ch]`, `SKELETON_REVIVE_TIME` 3 s, `SKELETON_REASSEMBLE_TIME` 0.8 s; harmless and unstrikable meanwhile; it rises facing him); the painter `render/skeleton_break.[ch]` is "epic": a white flash, then the skull, jaw, ribs, spine, pelvis, thigh/shin/arm bones and what it carries (chain; helmet and sword; bow and quiver) fly out as real shapes under the world's gravity, bounce, slide and lie a few px away, rattle, then leap back to their places on arcs and the figure snaps whole in a flash; pieces are a pure function of the seconds since the blow, nothing stored; `SKELETON_RADIUS` is 48 for them; `fx_pass.c` throws chips, snow and sparks at the blow and a shimmer when they knit; the reassembling clatter reuses `SOUND_WANDERER_RISE`. The wanderer's `WANDERER_PILE`/`RISING` still use `skeleton_heap`. (Weakest piece: pieces land at the skeleton's own floor height, so on a narrow ledge they can hang over the edge.) (8) **The staff rings at most once every 5 seconds** (`BELL_COOLDOWN` 5.0, was 0.45; 2026-12-14); (9) **On the map, Blizzard Pass opens only when BOTH Gingerbread Village and the Elf Workshop are cleared** (it lies on two roads, so clearing either opened it; `MapGate` in `world/worlds.h`: a node that also needs stages cleared, `k_gates_north_pole`); (10) **The staff is called the Winter Staff** (not the Bell Staff; the code names `bell_*` stay).
- **The ninth stage, `icebound-wreck`** (2026-12-18, the user's long "Level: Icebound Wreck" brief; **built in a second worktree beside the Abandoned Mine agent, who owns stage 8**; the stage row sits after `abandoned-mine`, which is still `coming_soon`, so `stage_next` chains Blizzard Pass into it): a pirate galleon frozen in a bay at pale dawn (`LEVEL_THEME_WRECK`, `world/level_wreck.[ch]`, layout in `world/wreck.h`: Frozen Bay, gangway, Listing Deck, Rigging and Crow's Nest, the optional Flooded Hold under the rigging's lid, Captain's Stern, then the standard pole; **it ends at the pole, the stern windows are scenery**). **The list** (`world/listing.[ch]`, `LIST_*`) is only a clock now: **it no longer pushes Bernie or Claire** (the user, 2026-12-18, feedback round one: "remove the wind effect that sends Bernie to the back"; `game_listing.c` only ticks it), creatures on the ice still slide with it and cannonballs bend; `LIST_JUMP_LOSS_COLS` stays in the generator (gaps are a touch easier now). **No snow on the wreck** (same round: `Player.snowless` for `LEVEL_THEME_WRECK`). Cargo (`world/barrel`: cask, ball, crate, a rumble first), water gaps crossed on floes, cracked plates (`TILE_THIN_ICE`) or floating barrels, hatches onto the hold, `TILE_LADDER` as frozen nets, `TILE_SHELF` as yardarms, hoists and booms (`MOVER_*`), barrel-stack warps (`warps_place`, no coin-room scene). **Creatures**: Barnacle Scuttlers (`npc/scuttler`), Spectral Parrots (`npc/parrot`), Frozen Cannoneers (`npc/cannoneer`, 2 hits, balls bent by the list), all flung on the penguin arc, frozen by the sword, in `test_claire.c`'s table. **The Ghost Bow** (the user, 2026-12-18, replacing the Captain's Grappling Hook, which they "did not like at all"; the hook, its rings, its reel and its seven sounds are gone): a bow and arrow, both with **a ghostly green glow exactly like a floating present's** (`GLOW_GHOST` has the present glow's own radius/bands/falloff, drawn at `PRESENT_GLOW_STRENGTH` 135 breathing +-14, and the same tinted smoke wisps every `FX_PRESENT_SMOKE_PERIOD_S`: `fx_bow.c` off the pickup and the held bow, `fx_fireball.c` behind the arrow). It is a lantern-slot item (`FireLanternPickup.bow`, `Player.lantern_is_bow`, `Carry.lantern_is_bow`, put back by `game_fall`) and the arrow is **a `FIREBALL_ARROW` kind of the Fire Lantern's fireball** (`BOW_ARROW_SPEED` 400, a 12 x 4 box): one at a time, level, through every creature on its line (so every striker rule, Claire and the frozen/fling machinery already handle it), opens any chest it crosses, sticks (flares) in the first wall; no charge, no ammo. Sounds `SOUND_BOW_PICKUP|LOOSE|HIT|THUNK` (`voice_bow_*`, observed in `sfx_pickups.c` and `sfx_fireball.c`). Ship bells ring when he passes (no checkpoint mechanic). Music `Frozen Shanty` / `Guns Awake` (`music_wreck*`, D minor 6/8; the guns track while a fuse burns or cargo warns/rolls), 29 new voices, `sfx_listing|barrels|scuttlers|parrots|cannoneers|ship_bells` (the bow's are in `sfx_fireball`/`sfx_pickups`). **Feedback round one (2026-12-18):** the three creatures, the deckhands and the pickup are **hand-pixelled** (`render/shape_art.[ch]` stamps rows of characters into the shape canvas so they are still inked, rim-lit, frozen and tumbled; data in `cannoneer_art`, `scuttler_art`, `parrot_art`, `deckhand_art`, `bow_art`, generated once from a preview tool): the Cannoneer is a 36 px gunner (`CANNONEER_WIDTH` 44 x `HEIGHT` 36, tricorn with a skull badge, ghost-green eye, icicle beard, linstock, a big brass-banded deck cannon on wheels; its mouth is `MOUTH_UP_PX` 13), the Scuttler a coral or sea-green crab with eye stalks and an open claw under an iron cannonball shell (22 x 18), the Parrot 28 x 24 art (18 x 16 box), the deckhand a 16 x 28 sailor in a 24 x 36 net (4 colourings, `DECKHAND_REACH_X/UP`), and **the pickup is big and unmissable (now the Ghost Bow, 24 x 26, with a pillar of dithered ghost-green light, a bobbing arrow, orbiting stars and a plank; no creature stands within `WRECK_BOW_CLEAR_COLS` of it)** (he had missed the first one). Look: `render/wreck_tiles` + `sprite_wreck_tiles` (a ship column is one whose floor stands `WRECK_DECK_ELEVATION` over the bay), `backdrop_wreck`, `draw_wreck_hold`, `draw_wreck_props`, `wreck_art`. Not built: a true slope, a pendulum swing, the hidden extra-life room (coin shower instead), checkpoint bells, a coin-room scene, black water (the lake's). **Feedback round two (2026-12-18, five asks):** (1) **the Cannoneer was "a big blob"** (the cannon hid his whole body and everything was navy on teal): the gunner now stands BESIDE the cannon (`GUNNER_X0` -26, `CANNON_X0` -3), in a red coat with gold buttons, pale breeches, a cutlass out behind the hip and the skull-badge tricorn, so the figure is a clear silhouette against the sea; (2) **the crab stuck rattling** was a bug (a wall turned it in `move()` and the rattle then turned it back at the wall: it now tucks only when the wall is in front and the rattle turns it once; `tests/test_wreck.c` fails on the old code); (3) **the grappling hook is replaced by the Ghost Bow** (above; the hook rings are gone from the generator; the level is otherwise byte-identical); (4) **in the second half of the stage 30% of the crabs are buried** (`SCUTTLER_BURY_PERCENT`, a roll of its own at spawn so no place moves; `SCUTTLER_BURIED` -> `TREMBLING` (snow heaves, `SCUTTLER_TREMBLE_TIME`) -> `RISING` once he is within `SCUTTLER_AMBUSH_REACH_PX`; cannot be hit or touched until it is out; `fx_scuttlers.c`, `SOUND_SCUTTLER_TREMBLE|BURST`; `shape_art_stamp_above` clips it at the floor); (5) **the Abandoned Mine's mouth stands at the far left of the stage** where he starts (`render/draw_wreck_mine_exit.c`: scenery only). Judgement calls to confirm: the list as a push (since removed), the bow's single arrow at a time and no charge, the Mine's stage order, ghost-green only as an accent, "the second half" as the second half of the columns the crabs are placed over. **Feedback round three (2026-12-18, three asks):** (1) **"something making bernie float at random places"**: the hoists (`MOVER_LIFT`) and booms (`MOVER_CATWALK`) the generator lays in `workshop.movers` were simulated but **never painted on the wreck** (`draw_movers` is the workshop's only), so he rode an invisible plank; now `render/draw_wreck_movers.[ch]` paints them (a cargo crate on two ropes; a spar on a trolley line), and **the wreck's icicles, also simulated, shaking, falling and shoving him but never painted**, are drawn too (`draw_icicle_field`, shared with the pass). **Class rule: whatever the engine lets him stand on or touch is painted, and a new stage that reuses another stage's machines must call that stage's painter** (the stage-design table); (2) the held bow sits `BOW_PULL_IN_PX` 1 nearer his torso; (3) **"black spots at the far right edge mirroring Bernie"** were the rolling cargo's warning patch (`draw_barrels.c` painted a dark shuddering wedge at the screen's right edge at his floor height, so it followed his jumps): removed, the warning is the rumble sound only (`SOUND_BARREL_RUMBLE`, `barrels_warning`). **Feedback round four (2026-12-18, the user: "make the ice stakes blow up in pieces when they fall from the ceiling... some parts of the ground dont have snow on them when they're under a box or blocks, there must be snow under them"):** (1) **a fallen icicle blows up in pieces**: `PARTICLE_SHARD` (`FX_SHARD_GRAVITY`, drawn by `draw_particles.c` `draw_shard`: a splinter or chunk in the icicle's four blues with an ink outline down-left, tumbling in four turns, thinning at the end of its life) thrown in an upward fan (`FX_ICICLE_SHARDS` 22, `FX_ICICLE_SHARD_SPEED` 190, each lives just until it would land so none sinks into the floor) from where the tip struck, with snow dust and a glint (`presentation/fx_icicles.[ch]`, for the pass's field **and the wreck's**, which had no effect or sound at all: `sound/sfx_icicles.[ch]` now carries the shake, drop and crash of both fields and left `sfx_pass.c`); (2) **the ground shows its top (snow, icing, the workshop's iron strip, the cave's rock top) under a block or a box too**: only more ground above hides it. The forest and the pass already did (`tilemap_is_snowy`); the cave, village and workshop chose the deep art whenever anything solid stood above, so a ground tile under a block or present had none (`draw_tiles.c`; `tests/sdl/test_ice_draw.c` renders the same ground with and without a block over it in six themes and compares the tile pixels, and fails on the old code in three of them). **Second pass on the same ask (the user: "you did not fix the missing snow... elevated blocks and other blocks on top of the ground still have no snow"):** the wreck was the stage they meant: the ground a crate or chest stands on is `TILE_GROUND`, which `wreck_tile_sprite` drew as dark hull (or deep bay ice) with no top, so every crate stood on a bare brown patch; it now draws the deck's snowy planks (or the bay's ice) there, decided by the tile's own row (a stack of crates must not turn a bay column into a ship), and the crates' lid cap is a drift two or three rows deep (`paint_crate`). `test_the_tiles_read_as_a_ship_and_the_bay` checks it; my first test had passed vacuously for the wreck (bare ground is hull both ways), so the wreck is out of the generic loop. **Two tests that were red on a clean HEAD were fixed:** `test_claire_draw.c` (her "reaching" fall frame had only two shoe pixels on its lowest row: the sprite got a wider foot) and `test_pass_draw.c` (a swordsman's sword could settle standing on its point at 1.5 s: a sword settles on a half turn, a piece stops at the edge of where it may lie instead of sliding against it, and a piece hopping in place on its last bounces settles too: `skeleton_break.c`). **Third pass (the user sent two screenshots: "you can this fixed? really?"):** the real cause was `wreck_column_is_ship`, which took the first SOLID tile from the top, so a stack of two crates (or a block up in the air) over the bay's ice made its whole column a "ship": the ice drew as dark deck and the deep ice under it as dark hull, a bare brown block with no snow. The floor (ICE, THIN_ICE, GROUND) decides now; seeds 1..7 have 1-15 such columns each (`tools/wreck_shots.h` shot `353_wreck_crates_on_the_bay`, `test_wreck_draw.c`). **Fourth pass (a third screenshot): the deck itself:** the generator also lays `TILE_GROUND` as the deck surface under blocks hung a tile up, with open air over it, which drew as bare hull; ground on the deck's level with open air over it (and ground with a block directly over it) shows the deck's snowy planks now (`shows_its_top`), and `test_no_surface_of_a_generated_wreck_is_bare_hull` walks 12 real seeds (shot `354_wreck_crates_hung_over_the_deck`). Chests (presents) still have only their small frost cap on every look (a stacked one would show a band in the middle). Reading to confirm: "snow under them" is the ground tile directly under a block or box.
- **Nothing ever just vanishes: a dead boss stays** (2026-12-13, the user: "once we kill a boss, he doesn't just vanish... they stay where they died, without disappearing from the screen... Bernie just walks past them (in front of them), without touching them"): the Cannon Tank's last mode is `TANK_WRECKED` (was `TANK_GONE`), drawn scorched and still for as long as the level lasts (`draw_tank.c`, `WRECK_SCORCH`; its lights out, the core open, no animation), behind Bernie (`render.c` draws it before him), with no hit box, shove, strike or freeze (`tank_touching`/`tank_strike`/`tank_freeze` ignore it). Rule for every boss to come (`stage-design` class rules). Judgement call to confirm: only bosses were named; ordinary creatures still leave the screen as the user's earlier rules say (struck creatures are flung off; `game_fling`).
- **Claire, Bernie's sister, a companion for good** (2026-12-13, the user): met at the start of the Elf Workshop (`game_place_claire`), **she is with him from then on in every stage, room and session, back in earlier maps too** (`Carry.claire`, `carry_apply` -> `game_bring_claire`, `game_enter_room` brings her through doors, the save file's `"claire": true`, written once found, `keep_carry` in `main.c`). She is a second `Player` with `stature` 0.8 (`CLAIRE_STATURE`: 20% shorter; same width), pink dress, red shoes, bangs and two pigtails of which the one behind her shows (`render/sprite_claire.c`, generated from Bernie's parts, drawn by `draw_claire.c` behind him, `Fx.claire` animation, `fx_claire` puff, voice `claire_hop` + `sfx_claire` for her jump/punch pitched up). **The CPU plays her** (`npc/claire.c` `claire_think`: follows, stops beside him, jumps walls/gaps/ledges, turns on and punches foes within `CLAIRE_FOE_REACH_PX`, hops back in when far, stuck or lost) and her buttons are an `Input`, so a person can drive her later (`CLAIRE_PLAYER`, `game_update_claire(game, pad)`). Her fist strikes every creature but the Cannon Tank and the villagers (`game_claire_fist`). **Later the same day (2026-12-13/14, the user):** (1) **she runs after the coins near her** and they go into his money (`game_claire_take_coins`, `coin_wanted`: within `CLAIRE_COIN_REACH_PX`, a jump of hers high, `CLAIRE_COIN_LEASH_PX` of him; gives up on one she cannot reach after `CLAIRE_COIN_PATIENCE`); (2) **left behind and off the screen she never pops up beside him: she runs in fast from the edge of the screen she is off** (`claire_rejoin` -> `entry_spot`, `Claire.dashing`, `Player.run_scale` = `CLAIRE_DASH_SCALE` 2x his pace, from the left, or the right if she is ahead; no puff, no chime); the hop-in beside him stays only for when she is in sight, there is no floor out there, or a run-in is not working; a door or a new level puts her beside him (`game_bring_claire`, no run); (3) **her shoes are red in every pose** (`R`, soles `r`, far shoe `g`, glint `v`; none of Bernie's black boot glyphs: `tests/sdl/test_claire_draw.c` checks every frame; her frames are generated from his parts, so recolour every boot glyph when regenerating); (4) **the meeting** (below).
- **The meeting with Claire: a retro-RPG talk** (2026-12-14, the user; reference: Alex Kidd's shop): at the start of the Elf Workshop, the first time (`carry_apply` arms `Game.meeting` = `MEETING_PENDING` when the carry has no Claire; `game_meeting.[ch]` opens it `DIALOG_START_TIME` after the level begins, once he has landed), the two kids talk before the game goes on: Bernie surprised, looking for her everywhere; she woke to noises, saw Santa, was spying when a witch put him under a spell and took him away; she has followed their tracks since (script `k_script`; the last line, Bernie's "Then let's go find Santa together!", is mine, to confirm). `world/dialog.[ch]`: **white capitals in a black box at the top** (`render/draw_dialog.c`, `DIALOG_SCALE` 1 (halved on 2026-12-14: "way too big"; its arrows too), `DIALOG_ROWS` 3), `NAME: message`, **one message at a time**, **typed letter by letter** (`DIALOG_LETTERS_PER_SECOND` 48) with a soft blip per letter (`SOUND_DIALOG_BLIP`, Claire's higher; `SOUND_DIALOG_NEXT` for the next message; `sfx_dialog.c`); **any non-directional button advances** (while typing it shows the rest, then the next press brings the next message; the Up key's own jump is not one), **the directionals scroll a message longer than the box** (arrows show more above/below, a blinking arrow = press for the next); **the world stands still** (`game_update` gives the buttons to the talk first); once it ends she is his for good (`carry_of` only saves her after they have met). A level that is only built (tests) never talks. Any future scripted talk reuses `Dialog`.
Judgement calls to confirm: she cannot be hurt or die; her blows do not open the elves' cages; belts, movers and hazards do not affect her (she runs in or hops back in); no ladders (she rejoins); no intro animation; hidden while the plane flies; the throws and somersault show her nearest drawn pose; a press while typing shows the rest of the message; the first half second of a talk ignores buttons. Knobs `CLAIRE_*`, `DIALOG_*` in `tuning.h`.
- **Every item is put back where he fell** (2026-12-10, the user: "the rule for EVERY item in this game"): what he held when he fell (Icy Sword, worn cane, lantern, boomerang) stands again on the nearest free floor to where he fell (`game_fall.c`), not where it first appeared. A new item he can hold must follow it (and be in `Carry`).
- **Stage identifiers and testing a stage** (2026-12-08, the user): every stage has a key (`world/stage.c`: `frozen-forest`, ...; the
  stage's own naming convention for every level to come) and `make stage STAGE=<key>` (`--stage KEY`) plays just that stage at once, no
  menu, no map; `STAGE=house` is the whole house. A new stage is therefore testable the day it is built. Rooms have no ids to start alone.
- **START GAME opens the map from the first game** (2026-12-09, the user: "enable the map even before the first stage is cleared";
  it superseded 2026-12-08's "a new game starts in the house"): the first stage, `frozen-forest`, *begins in the house* (`main.c` `run_world_map` -> `run_house`, the pause menu offers MAP); since
  2026-12-09 ("frozen forest should always start inside the house, not only on first play") **every time, cleared or not**; the kitchen door's
  open leaf leads to the forest, whose far left leads back (`world/housewalk.c`); clearing it saves it and **starts the next stage at once** (2026-12-11, see the next section).
  **One transition for the whole game**: the dithered fade-out/fade-in (`HouseWalk` + `render/draw_transition.c` + `SOUND_ROOM_SHIFT`)
  is used for every move between places (room/room, house/stage, and any link to come): add a row/door to `housewalk.c`, never a new fade.
- START GAME opens a **free-roaming graph map** (`ui/worldmap.c`, `world/worlds.c`) unless it is off: the
  `"world_map"` key of `.bernie-max.json` (beside the executable, created at first run) or `--map`/`--no-map`.
  Map off or `--seed` given = the endless run of random levels, exactly as before.
- A **Stage** (`world/stage.c`) is a key + name + difficulty (+ `coming_soon`), **never a fixed level**: the game is random on purpose (2026-12-07,
  "familiar but new with every play"), so `main.c` rolls `fresh_seed()` each time a stage is entered and passes it to
  `game_init_stage`. Cleared stages are saved *by key*
  (`world/savefile.c`, atomic write) and can be replayed. One world (NORTH POLE) on one screen, but `worlds.c` is a
  table: more worlds = more entries. A new stage = a `stage.c` row + a node and path in `worlds.c` (`world_valid` and
  `test_worlds` check it); the plan for twenty themed stages (cave second) is in the memory notes.
- The map is drawn **Super Mario World style** (2026-12-07): full-bleed sea, a 256 px island, a landmark per stage
  (`render/map_*`), a half-size **mini Bernie** for the map only. All twenty stages are on it, but only stage 1 is
  built: the rest have `coming_soon` in `stage.c` (walkable, caption COMING SOON, Enter = "not yet" bleep). Levels are
  built one by one later: give the row a real difficulty and drop `coming_soon`. A node with no stage and two
  paths is a **bend**, walked through without stopping.
- **Finishing a stage starts the next one at once** (2026-12-11, the user, about Aurora Ridge: "upon finishing one stage, the player should immediately start the next one";
  it supersedes "then main.c returns to the map", a pattern the user said is used nowhere else): the goal starts `game_finish_stage` (fanfare, fireworks, hops, fade), the clear is saved,
  and `main.c` (`play_stage`, in `run_world_map` and in the `--stage` path alike) builds `stage_next` (the next row of `stage.c` that is not `coming_soon`) and fades it in, carrying
  what he holds. The map appears only from the pause menu (MAP, which shows him on the stage he is in) and after the last stage that is built. A stage inside a stage (the lake's plane into
  Aurora Ridge, `housewalk.c` `k_flights`) is the same idea. Inside a stage, `game_update` itself never builds a next level.
- **The map never throws a running game away** (2026-12-13, the user: "DO NOT start a new game at that stage"): the pause menu's MAP keeps the game (`Session` in `main.c`); choosing the stage he is in
  again resumes it exactly where he left it (no fade, no new level, no `carry_apply`); choosing another stage, the menu or quitting drops it.
- **A USB controller works in any port with no setup** (2026-12-13, the user's pad: "Microntek USB Joystick" 0079:0006, B = button 0, A = 1, Select = 8, Start = 9, direction = axes 0/1): `platform/gamepad.c` opens
  every controller from SDL's arrival events; `core/padmap.c` is the binding table; one attack button A = `BUTTON_ATTACK`, resolved by `player/player_attack.c` in `main.c` (`read_buttons`): an item in his hand
  (what Shift does; a cane or the Icy Sword is swung, a punch), else snow on snow, else a punch, chosen when A goes down and kept until it is let go. Start pauses/unpauses in a stage and chooses in the main menu; Select chooses in menus and does nothing in the game.
- Demo worlds exist only in `tests/`; the map shots use the real world.
- Keep to the map's rules: no unrequested keys (the map uses arrows, Enter/Space/Z/X/J/Ctrl/Alt, Esc only).
- **The map was revamped as a showpiece** (2026-12-09, "AAA elite designer ... a design award"): northern lights, rolling wave crests,
  glints along the roads, waving flags, rings of light and a bobbing arrow, a ribbon title with a glint, a medallion caption with
  difficulty snowflakes, fairy lights, chimney smoke, cave embers, a rocking wreck, a polar-night vignette. All render-only, each its own
  `draw_map_<thing>.c`; `render_worldmap.c` just sequences them. New life on the map = a new `draw_map_<thing>.c` + one line there. Then "busier, WOW x1000" (2026-12-09) added gulls, sea life
  (whale, dolphin, penguin and polar-bear floes at `MapSeaSpot`s), skaters on the lake, elves/penguins/reindeer on the roads, ice glints, shooting
  stars, cloud shadows, light pillars over the next stages, snow dust behind Bernie and a stars-cleared tally (`draw_map_birds/sea_life/skaters/walkers/
  glints/comet/cloud_shadows/beacon/dust/tally`).
- **The crowd thickens along the stage** (2026-12-09, the user): enemies start at today's density and grow linearly to 50% more at the end
  (`ENEMY_END_GAIN`, `npc/enemy_ramp.[ch]`, used by `penguins_place`, `bats_place`, `burrowers_place`; snowmen excluded, my reading).
- **Twice the enemies, snowmen excepted** (2026-12-09, the user): the gaps between penguins/worms, bats and floor worms were halved (`PENGUIN_GAP_*`,
  `BAT_GAP_*`, `BURROWER_GAP_*` in `tuning.h`) and their pools doubled; snowmen unchanged.
- **Music is per place** (2026-12-09): `MusicTrack` = WINTER (menus, forest, endless run), MAP, HOUSE (calm, **major key only**: the user
  said nothing sad or melancholic), CAVE (mysterious, a tad scary), LAKE (bright and sparkling, D major). `main.c` asks with `audio_set_music` (the menus, the map) and per tick by
  `music_track_for_game`; `platform/audio.c` brings the new one in over 0.1 s as the old fades out under it over 0.3 s (the user disliked long fades, and found the
  cave music slow to begin: so the thread renders the track asked for first, and every loop opens at full presence, tested). A new track = `music_<place>.[ch]` on `music_kit` + a row in `music_tracks.c` + its
  tests (`test_music_tracks.c`: length, level, seam, determinism, key) — never a pad/reverb copy; extend the kit.

## A new stage always ships with its own music and its own sounds (the user's standing rule, 2026-12-09)

Part of the standard procedure for **every** new stage, ticked in the plan and named in the report (the user checked after Glimmer Lake and had to remind: "I hope you didnt forget"):

1. **Net new background music**: a new `music_<place>.[ch]` track on the shared `music_kit` + a row in `music_tracks.c` + `music_track_for_game` + `tools/render_sounds.c` stem + tests (`test_music_tracks.c`: length, level, seam, key). Never reuse another place's track.
2. **Net new sound effects for each enemy** (and hazard): every verb of every new creature gets its own `voice_<creature>_<verb>.c` (notice/wake, move/flap/step, attack, hurt, roar...), observed in an `sfx_<creature>.c`; never borrow another creature's sound.
3. **Net new sound effects for the new item/weapon**: its own pickup chime, its own swing/use sound, and the sound of what it does to a foe; not the generic pickup or punch.
Audit every event bit of every new creature, item and hazard against `sfx_*` in the same change.

## Memory and docs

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
| `items-and-weapons` | pickups, weapons, the one-hand swap rules, projectiles |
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
