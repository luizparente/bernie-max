# Bernie Max and the Rescue of Santa Claus

An 80's-arcade-style platformer in C11 + SDL2, with Super Mario Bros / Alex Kidd
mechanics. The engine milestone (movement, jumping, punching, breakable
presents) is done; the **level milestone** adds scrolling, randomly generated
levels with pits and obstacles.

## Easy Install & update

No need to download the code first: one line in a terminal builds the game into **one file**, `bernie-max` (`bernie-max.exe` on Windows), in the folder you are in. It checks what the machine is missing, builds in a temporary folder and deletes everything but that one file (details in "One-click build" below).

**Install** (Linux and macOS):

```sh
curl -fsSL https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/install/install.sh | bash
```

**Install** (Windows, PowerShell):

```powershell
irm https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/install/install.ps1 | iex
```

**Update to the latest version** (run it in the folder that holds the game):

```sh
curl -fsSL https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/update/update.sh | bash
```

```powershell
irm https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/update/update.ps1 | iex
```

- **The update removes the current program and installs the latest one; your progress and settings are kept** (`.bernie-max.json`, beside the game). The old program is only set aside until the new one is built: if the update fails (no network, a build error, Ctrl-C) it is put back, so a failed update never leaves you without the game. With no game in the folder it is a plain install.
- A game that is somewhere else: `... | bash -s -- /path/to/bernie-max` (Linux and macOS), or set `BERNIE_MAX_OUT=C:\path\bernie-max.exe` before the Windows line.
- To remove the game, see "One-click build" below (`scripts/uninstall/`; your progress is kept unless you ask for `--purge`).
- Both lines fetch what is on GitHub's `master` branch, so they give the version that has been pushed there.

## Build & run

Requires a C11 compiler, `make`, `pkg-config` and SDL2 development files.

```sh
make              # build, then the gate: fails unless every unit test passes and coverage is 100% (about 5 minutes)
make build/bernie-max   # only build the game (no gate)
make run          # the same build and gate, then play
make stage        # build (no gate) and start straight in one stage, to test it (STAGE=house, the default, or STAGE=frozen-forest; one key per stage)
make test         # engine unit tests (headless, no display needed)
make shots        # render reference screenshots to build/shots/*.bmp
make sounds       # write every sound effect and the four soundtracks as WAVs to build/sounds/
make SAN=1 test   # same, under AddressSanitizer + UBSan
make sdltest      # the real game played headless on SDL's dummy drivers (key script, forced failures); runs from build/sdltest/ so it never touches your save file
make clean        # removes build/ but keeps build/.bernie-max.json (your progress and money)
make coverage     # THE GATE: instrumented build, runs everything, fails below 100% line/function coverage
make dump SEED=7 DIFFICULTY=0.5   # print a generated level as ASCII (add THEME=cave for the Ember Caverns, THEME=lake for Glimmer Lake)
```

The game opens on its **start menu** (see below). `./build/bernie-max --seed N
--difficulty D` plays a given level at a given difficulty (0 gentle, 1
demanding, default 0.5) once START GAME is chosen; add `--no-menu` to skip the
menu and play at once. Without `--seed` every run is different. Each level's
seed is printed when it starts, so a good one can be replayed.

`--stage KEY` skips the menu and the map and plays **just that stage** (`make stage STAGE=KEY`): `house` is the whole
house stitched together, started in the playroom (see "The house"); `frozen-forest` is the first level, a new random one each
time. The keys are the stages' own (`world/stage.c`), so every stage built from now on is tested the same way:
`make stage STAGE=<its key>`. A stage not built yet (`coming_soon`) is refused. The house's rooms are not started alone any more.

START GAME opens the **world map** from the very first game (2026-12-09: the map is there before any stage is cleared). The first
stage, `frozen-forest`, **always begins in the house** (2026-12-09, cleared or not): Enter on its marker starts him in the playroom, and
out of the kitchen's sliding door is the forest, a new random level each time; clearing it is saved and **the next stage starts at once** (the user, 2026-12-11: "upon finishing one stage, the player should immediately start the next one": the fanfare and fade out of one are followed by the fade in of the next, no map in between; the map is the pause menu's MAP, and what follows the last stage that is built, `stage_next`). (`--seed` and
`--no-map` still play the endless run of random levels, with no house.)

START GAME opens the **world map** (see "The world map") unless it is switched
off: `--no-map` for one run, `--map` to force it, or the `"world_map"` setting in
`.bernie-max.json` (next to the executable, created at the first run; `true` by
default). With the map off, or with `--seed` (a given level is played as an endless
run, never as a stage), START GAME plays the endless run of random levels as before.

### Code coverage: 100%, a standing rule

Every line and function of `src/` and `include/` must run in the tests; `make coverage` fails and lists
the lines that did not. The engine (everything but `main.c`, `render/` and `platform/` apart from the key
map) must reach 100% from the unit tests (`make test`) alone; the SDL layer is covered by `tools/render_shots.c` (a scene
for each thing drawn) and `tests/sdl/test_sdl.c` (the real game, driven by a script of key presses, with SDL
calls failed on demand by `tests/sdl/sdl_harness.c`). Failed allocations are run by `tests/alloc_fault.h`
(`alloc_sweep`: fail each `malloc` in turn). Branch coverage is reported but not gated. Lines that truly cannot run
without a device are marked `cov-exempt: reason` in the source and listed by `make coverage` on every run; there
are none for engine code. **All new code added from now on must be covered 100% in the same change**; the gate is
absolute, so any uncovered new line fails it. See `CLAUDE.md` ("Code coverage") and the `code-quality` skill.

### One-click build of the one executable (`scripts/`, 2026-12-11)

For someone who only wants to play, with nothing installed beforehand (the user: "assume the user has zero dependencies... one-click... build one single executable, not install any binaries deep into the user's machine... clean up and remove repo files after building... make Bernie the icon"). Each script is a `.sh` (Linux and macOS, detected with `uname`) and a `.ps1` (Windows):

```
curl -fsSL https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/install/install.sh | bash
irm https://raw.githubusercontent.com/luizparente/bernie-max/master/scripts/install/install.ps1 | iex
```

- **The result is one file**, `bernie-max` (`bernie-max.exe`), in the folder you run it from (`BERNIE_MAX_OUT` picks another place). No symlink, menu entry, Start Menu shortcut, PATH edit, registry key or Homebrew. The game has no asset files, so nothing else is needed to run it; your progress is saved beside it (`.bernie-max.json`).
- **A progress bar** (one redrawn line on a terminal, a line per tenth in a log; `Write-Progress` on Windows): tools, source, then the build counted in compile steps (the total comes from a `make -n` dry run).
- **Everything else is deleted** when it ends, even on an error or Ctrl-C: the downloaded source, the build, the logs, and on Windows and macOS the compiler/SDL2 sandbox. They live in a temporary folder that is removed.
- **It checks every dependency and installs only what is missing**, and only as far as the machine needs:
  - *Linux*: a compiler, make, pkg-config, the SDL2 development files and curl/wget/tar, with the distro's package manager (apt, dnf, pacman, zypper or apk) through `sudo`, once, only if something is missing (the user's choice: "package manager, build tools only"). The executable uses the system's SDL2 (Arch, for one, ships no static SDL2).
  - *macOS*: Apple's command line tools (their own installer window, then it carries on by itself); SDL2 is **built from source in the temporary folder and linked into the executable** (`SDL_VERSION` 2.32.8), so it needs nothing from Homebrew.
  - *Windows*: a **private** MSYS2 downloaded into a temporary folder (never one you already have), no administrator rights; the `.exe` is linked fully statically, so it needs no DLL.
- **Bernie is the icon** (`render/draw_icon.[ch]`: his head sprite at a whole-number scale on a rounded dusk-sky plate, painted by the code, no icon file in the repository): the window gets it at start-up (`SDL_SetWindowIcon`: the taskbar, Alt-Tab), and the Windows build also paints it into an `.ico` (`tools/make_icon.c`, six sizes), wraps it with `windres` and links it in as the file's own icon (Explorer, pinned taskbar; `APP_ICON` in the Makefile, empty off Windows). If that step fails the Windows script builds again without it. Linux has no file icon for a bare executable and macOS shows its generic one in Finder and the Dock: only the window icon is possible there.
- **Uninstall** with `scripts/uninstall/uninstall.sh` or `.ps1`: deletes that one executable (`[path]` for one that is elsewhere) and **keeps the saved progress**; `--purge` (`-Purge`, or `BERNIE_MAX_PURGE=1`) deletes it too. Linux build tools installed through the package manager are left (other programs may use them).
- **Update** with `scripts/update/update.sh` or `.ps1` (the one-liners are at the top, "Easy Install & update"): sets the current executable aside, runs the latest `install` script of the same repository and branch, then drops the old one; **the save is never touched**, and if the install fails the old executable is put back (`update.sh` fetches the installer *before* touching anything, so it cannot fail because of the network after the game was removed). Same settings as the installer.
- Settings (environment variables): `BERNIE_MAX_OUT`, `BERNIE_MAX_REPO`, `BERNIE_MAX_REF`, `BERNIE_MAX_SRC` (build a local folder instead of downloading it).
- **Run for real: only the Linux scripts** (the build from GitHub and from a local tree, the bar on a terminal and in a pipe, a missing SDL2 installed through a stand-in package manager, a failed download leaving nothing behind, both uninstalls, the `.ico` written and decoded). **The macOS and Windows scripts and the Windows icon link were written but never run.** The Windows build also meets the `rename` caveat in `world/savefile.c` (on Windows `rename` does not replace an existing file, so the save would not update after the first write).

## Running it without the tests

`make run` builds, passes the whole gate (unit tests and 100% coverage, minutes), then plays. **`make run NO_TESTS=1`** builds
and plays the current code at once. (It cannot be spelled `--no-tests`: make reads every word that starts with `--` as one of
its own options.)

## Controls

| Action | Keys |
| --- | --- |
| Move | Left / Right, A / D |
| Duck (in front of a candy cane: take it as a sword; in front of the golden boomerang or the Fire Lantern: pick it up; with a full hand: swap it for what he holds) | Down, S |
| Jump (hold = higher); press again in the air for a double jump (a somersault, half a jump more) | Z, Space, Up, W |
| Climb a ladder: Up grabs it and climbs, Down goes down. Jump off with Z or Space | Up, W / Down, S |
| Punch forward (breaks presents). With the Fire Lantern in his hand Ctrl and Alt cast a fireball instead; with the Clockwork Yo-Yo they throw it (hold on after the throw and it spins round him) (they are fire keys too: X and J still punch). With the Icy Sword the punch is a sword stroke that freezes whatever it hits | X, J, Ctrl, Alt (either side) |
| Scoop and throw snow (hold; snowy ground only). In front of a candy cane: grab it and throw it instead. With a cane in hand: throw it (press; also in mid-air). With the golden boomerang: throw it (press; also in mid-air). With the Fire Lantern (the cave): cast a fireball (press; one on screen at a time; Ctrl and Alt cast it too). In the house and in the cave there is no snow, so no snowball | Shift (either side) |
| **Flying the biplane (Aurora Ridge)**: up / down, Right = full throttle and slides right, Left = throttle back and slides left (the plane never flies backwards), no keys added | Up, Down, Left, Right (W, S, A, D); Z and Space do nothing there |
| Hitbox / grid overlay | F1 |
| Pause (the pause menu: Continue / Stage map / Main menu; Esc again continues; "Stage map" only in a stage chosen from the map) | Esc |
| In the menu: choose an entry / confirm / back or quit | Up, Down (W, S) / Enter, Space, Z, X, J, Ctrl, Alt / Esc |
| On the world map: walk along a path / play the stage he stands on / back to the menu | arrows or WASD / Enter, Space, Z, X, J, Ctrl, Alt / Esc |

### A USB controller (2026-12-13, the user)

Plug a USB game controller into **any** USB port, before the game starts or while it runs, and it plays: nothing to
configure, no key to press. Every controller that appears is opened from SDL's own arrival event (`platform/gamepad.c`), so
the port, the device path and the order of plugging mean nothing; unplugging and plugging it somewhere else carries on. Up to
sixteen at once, any of them works, and the keyboard keeps working beside it. The bindings are the ones measured on the user's pad
(a "Microntek USB Joystick", USB 0079:0006, sold as a generic NES-style pad; `core/padmap.h`):

| On the controller | Does |
| --- | --- |
| Direction pad (the first two axes; a hat works too) | Left / Right, Down, and **Up: climbs a ladder and jumps**, exactly as the keyboard's Up does (B jumps too) |
| **B** (button 0) | Jump (hold = higher; again in the air = somersault) |
| **A** (button 1) | **Attack**: see below |
| **Start** (button 9) | In a stage: opens the pause menu; pressed again it closes it with no change (the same as Esc). In the **main menu** it chooses, like Select. On the map it does nothing |
| **Select** (button 8) | Chooses in the main menu, the pause menu and the map (A and B choose there as well, as X and Z do). **In the game it does nothing** |

The pad has one attack button, so **A picks the attack when it goes down** (`player/player_attack.c`), in this order:
1. **An item in his hand**: the boomerang (not while it is away), the Fire Lantern, the Pop Cannon or the Yo-Yo: what **Shift** does (press, or hold for the cannon's charge and the yo-yo's spin).
2. **Snow** where he stands on snow: a snowball, and holding A throws one after another, like holding Shift.
3. **A punch** otherwise (the house, the cave, bare ice).

The choice is kept until A is let go. A **cane or the Icy Sword in his hand is swung** (a punch), never thrown, even on snow: Shift
would throw the cane away, and the pad has no other button to swing it with. Consequences of the order, worth knowing: with the lantern
or the boomerang in his hand he cannot punch (use the keyboard's X for that), and on snow he cannot punch (he throws snow).

The game always runs fullscreen. The picture is scaled by a whole number (every
game pixel is an exact square, nothing is stretched or blurred) and the logical
width grows to fill the screen: a 16:9 display shows 480x224 game pixels at
1080p instead of black bars beside a 256x224 box. The room is built to that
width (centred, floor running to the edges), and the background is painted at
it. See `view.h`.

## Levels

Every level is **generated at random** and is exactly `LEVEL_LENGTH_COLS`
(850) tiles long, so each play is different but always the same size. **Half of
what it was** (the user, 2026-12-10: "with the exception of the house and aurora ridge, let's make every other
stage, including new stages moving forward, 50% shorter. it takes a long while to finish each level"): it was 1700,
the forest, the caves and the lake and every stage to come take this length (the house is rooms, and Aurora Ridge has
its own `SKY_LENGTH_COLS`), and so does the endless run, which is the same generator. The crowds keep their density per tile
(so half as many of everything), and the ramp of the crowd, the sword's place and the rest are shares of the length. A bot
that never stops running finishes one in about 2.3 minutes; a player who jumps,
ducks and punches presents along the way should take two to three and a half.

- Falling into a pit does **not** restart the level: `deaths` goes up and the
  game carries on exactly as it was (broken presents stay broken, penguins where
  they are, the clock running). A **5-second countdown** (`RESPAWN_COUNTDOWN_SECONDS`)
  shows in the middle of the screen, in big arcade digits, while the world goes
  on without him; then Bernie **falls in from the top of the screen**, flashing
  like after a shove (`RESPAWN_INVULNERABLE_TIME`, 2.5 s: nothing can shove him),
  empty-handed: **a cane in his hand is lost for good** (the level has plenty
  more, so it goes back nowhere). **The boomerang is lost in the
  fall** too (in his hand or in the air): it **reappears on the nearest ground beside the pit he fell in**
  (2026-12-10, the user: not where it first appeared; `return_boomerang_near` in `game_fall.c`, the same search as the Fire Lantern lost in lava: outward from the pit, either side,
  within `ITEM_PIT_REACH_COLS` = 40 columns, on real ground with room to stand and never under a block or over a lake). Only when no ground is in reach does it go back where he
  collected it (or the nearest free stone beside that spot if a cane has been stuck there since). Input is ignored while he waits. He lands on
  the nearest firm ground to where he last stood (`game_fall.c: find_landing`): the
  ground he was on, flat, wider than he is by `RESPAWN_EDGE_MARGIN_PX` each side
  (never right on an edge) and open all the way up, so he never comes down
  inside a pit or under a platform; failing that any ground within
  `RESPAWN_SEARCH_PX`, failing that the start of the level. While he waits the
  snowmen aim at where he will land.
- Touching the candy-cane pole at the end builds a **new** level from a seed
  derived from the last one.
- The camera scrolls through a dead zone (`CAMERA_ZONE_*` in `tuning.h`) and the
  background has three parallax layers over a fixed sky.

A level is a flat run-in, then a hazard and some flat ground to land on, over
and over, then a run to the goal. The hazards:

| Hazard | What it is |
| --- | --- |
| pit | a gap in the floor (only on the base floor) |
| step | the floor rises or drops by a few tiles |
| block | a mesa of bricks or breakable presents to jump over or punch |
| bar | a low bar of bricks: duck and walk under it, or jump on top |

Longer flat stretches may also carry floating bricks and presents to bump.

**Candy canes** stand planted in the snow every now and then (28 to 64 tiles
apart, on flat open snowy ground, never near the start or the goal). They
come from a random stream of their own, so they never change a level's shape,
and a level always has the same ones. Each leans a random angle (up to 15 degrees, either way) so none
stands dead straight. They do not block anything: Bernie walks
*behind* them, and they are drawn in front of him. See *Candy canes* below.

### Tuning the generator

`levelgen.h` holds `LevelParams`: pacing (flat ground between hazards), the
weight of each hazard, and its sizes. `level_params_for_difficulty(d)` blends a
gentle and a demanding set for any `d` from 0 to 1, and every field can be
edited by hand. The length is never touched by difficulty.

**A parameter can make a level harder but never impossible.** Sizes are clamped
to limits derived from the jump in `tuning.h` (`level_limit_pit_cols()`,
`level_limit_climb_rows()`, `level_limit_recovery_cols()`): the widest pit is
what a full-speed jump clears with some timing to spare, the tallest step or
block is what the jump height climbs, and there is always enough flat ground
after a hazard to land and settle. Retune the jump and the limits follow.

The tests check this three ways: structural invariants on many seeds and
parameter sets (including absurd ones), determinism (same seed, same level), and
a **bot that plays the real game** (run right, jump at pits and walls, nothing
else) and must finish every level at every difficulty.

## Mechanics

- **Fixed 60 Hz simulation**, decoupled from the display refresh rate.
- **Tile collision**: axis-separated AABB sweep (X then Y), flush snapping,
  contact flags, no tunnelling even at very high speed. World sides are walls;
  the top and bottom are open.
- **Movement**: acceleration, friction, and braking when reversing.
- **Real gravity**: one constant acceleration acts on everything, so a jump is
  a symmetric parabola. `tuning.h` derives gravity and take-off speed from the
  jump height (50.4 px, about 3 tiles) and the time to the apex (0.35 s), and
  the simulation integrates it exactly (velocity Verlet), so the apex matches
  the tuned height at any tick rate.
- **Air control**: momentum is kept in the air (no drag) and Left/Right steer
  while airborne.
- **Variable-height jump** (release early to cut it), **coyote time** and
  **jump buffering**.
- **Double jump = the somersault** (the user, 2026-12-10: "let's also give Bernie double-jump capabilities. pressing SPACE
  while airborne triggers a second jump that allows him to go 50% higher in somersaults"; it supersedes "the somersault
  changes nothing about how he flies, no extra height"): a second jump press in the air (Z, Space, Up or W; once per
  jump, re-armed on landing; from a jump, a fall or a walk off a ledge once the coyote time is over) tucks him into a
  spinning ball until he lands **and throws him up again**: **the second jump is 50% the height of the first**
  (the user's correction the same day: "the total height jumped would be 1.5x overall"), `PLAYER_DOUBLE_JUMP_SCALE` = 0.5
  of `PLAYER_JUMP_HEIGHT`, so 25.2 px (about 1.6 tiles) from wherever he presses it; pressed at the top of a jump he
  reaches 75.6 px in all, 1.5x a single jump. Holding the button gives the full height and letting go cuts it short
  (the same speed cap as the first jump, so it takes off 7 px of the 25), gravity and steering are untouched. Its own sound (`SOUND_DOUBLE_JUMP`, below). It also
  adds a smashing landing: while he falls in a somersault, anything breakable under his feet
  (today the presents) shatters and he carries on falling through it.
  `player_stomp_rect()` gives the area under his feet, ready for enemies to be
  tested against. A press just before touching down is still the buffered
  jump, and a press within the coyote time of a ledge is still the ledge jump.
  Starting one cancels a punch in progress; he cannot punch while spinning.
- **Candy canes** (`candycane.[ch]`, `player_hands.c`): with a cane overlapping him
  (he is "behind" it):
  - **Shift** does not scoop snow. He bends, grabs the cane out of the ground
    (it disappears from the snow as his hand closes on it, and from then on the
    throw is committed even if Shift is let go), winds up and throws it. It
    flies like a snowball (`SNOWBALL_*`), breaks a present it hits, and shatters
    into pieces on whatever it hits, ground included, the way a present does.
  - **Down** (ducking there) picks it up as a **sword**. Punch (X) then swings
    it: the fist reaches `PLAYER_SWORD_REACH` (16 px, instead of 8), and every
    swing that smashes something wears it down; it breaks, in the same shower
    of pieces as a present, on the `PLAYER_SWORD_HITS`th (5th). A swing that hits
    nothing, or a brick, costs nothing, and one swing counts once however many
    blocks it breaks.
  - He holds **one thing at a time** (see *Swapping items*): with a sword in
    hand Shift never scoops snow. A fresh **Shift** press instead
    **throws the sword**: no bend or scoop, straight to the wind-up and the
    throw, and the cane flies and shatters like any thrown cane. This works in
    **mid-air** too, jumping or falling: the same throw over the legs of a jump
    (`PF_CANE_AIR_*`), and he is not planted but flies on as he was. The hits it
    had left do not matter once it is gone. If the throw is cut short by ducking,
    he keeps the sword with the hits it had. Shift already held while he picks
    the cane up does not throw it. Ducking in the middle of a throw, after the
    grab, keeps the cane as a sword.
  - A somersault does not wear the sword; neither does a head bump.
- **Ducking**: smaller hitbox (exactly one tile high). He can still walk
  while holding Down, at half speed (`PLAYER_DUCK_SPEED`); ducking at a run
  slides him down to that speed. If there's no headroom Bernie stays ducked
  until he has walked out from under the ceiling.
- **Punch**: a short-lived fist hitbox in front of Bernie. He keeps moving
  while he punches (standing or ducked) and his facing is held for the punch.
  A standing fist hits floor-level blocks, so reaching higher ones needs a
  jump. Breaks present blocks with the same shatter as a head bump.
- **Head bumps**: jumping into a present from underneath breaks it (bricks and
  ground stay solid, and the jump is cut short as usual). When a present is
  overhead and within reach (32 px) Bernie throws an arm up while rising so it
  reads as an uppercut; the arm stays up for 0.2 s after the break. Without a
  present above him he jumps normally, and a brick in the way means no arm.
- **Shattering**: a broken present bursts into 16 fragments cut from its own
  art. They pop up and outward, tumble in quarter turns and fall under the
  same gravity as everything else (`debris.[ch]`, tuned in `tuning.h`).
- **Scooping snow (hold Shift)**: Shift only works on snow, i.e. ground with an
  open top (the snow-capped tiles). On ice bricks, on presents and in the air
  it does nothing at all: no scooping, and he walks and jumps as usual. On
  snow it runs a cycle: bend down, scoop a ball from the snow, stand and cock
  the arm, swing, release, follow through (about 0.6 s, phases in
  `PLAYER_SNOW_*` in `tuning.h`). Shift must stay down until the ball leaves
  his hand (0.42 s in); letting go sooner, jumping or ducking aborts the cycle
  and throws nothing. After the release Shift can be let go, or kept down to
  throw again. The **rate of fire** is half of back to back
  (`PLAYER_SNOW_FIRE_RATE`): after a throw he rests, planted, for about 0.6 s
  before the next one can start, so holding Shift throws one ball every 1.2 s.
  The animation itself is not slowed. Aborting a throw costs no rest, and
  tapping Shift cannot beat the rate. While Shift is down on snow he is
  planted: he brakes to a stop and can neither walk nor jump. His facing and
  the punch button are locked during a cycle (he can turn between throws).
  This is Bernie's only way to throw.
- **Snowballs**: leave the hand at shoulder height, 10 degrees above the
  horizontal, and just go: they rise a few pixels, then sink to the ground
  under a gravity of their own (derived from `SNOWBALL_FLIGHT_TIME`), about a
  second in the air and roughly ten tiles. They splat where they land or hit:
  no bouncing. **A ball that bursts against a
  present breaks it** (as a punch does); bricks and ground stay. Thrown from
  point blank, the ball breaks the block it starts inside.
- Falling out of the world costs a death, a countdown and a drop back in (see Levels).

## Layout

(Working conventions for contributors and for Claude live in `CLAUDE.md` and `.claude/skills/`.)

Headers live in `include/<module>/`, implementations in `src/<module>/`, and code
includes a header as `#include "<module>/name.h"` (the compiler gets `-Iinclude`).
Only `src/main.c` sits outside a module. Tests are flat in `tests/` (one suite per
module file), tools in `tools/`.

```
include/<module>/name.h      src/<module>/name.c

core/          constants, maths, input, random numbers, camera, view fitting
  config.h       screen size, tile size, tick rate
  tuning.h       every gameplay-feel constant (edit this to tune)
  geometry.h     Vec2, Rect, Facing
  mathutil.h     clamp / approach / min helpers
  rng.[ch]       seeded random numbers (levels, particles); rng_hash for per-feature streams
  json.[ch]      a small JSON reader (cursor; objects, arrays, strings, numbers, bools, skipping what it does not know) and string writer
  input.[ch]     button bitmask + pressed/released edges
  padmap.[ch]    which controller input is which button (data; tested without SDL)
  camera.[ch]    scrolling camera with a dead zone
  view.[ch]      fits the logical screen to the display (whole-number scale)
world/         the level and the simulation that runs it
  tilemap.[ch]   tile grid, ASCII level loader, collision queries
  physics.[ch]   Body + physics_move() tile collision
  levels.[ch]    the hand-made test room, built to any width
  house.[ch]     the house: the list of rooms (HouseRoom) and how to ask for one (key, pieces, solid blocks); roompiece.h what a piece is (kind, box, design size)
  livingroom.[ch], room_<name>.[ch] (staircase, upper_staircase, bedroom, playroom, kitchen): one room each as DATA: its solid blocks (ASCII), where Bernie starts, the pieces that stand in it
  carry.[ch]     what he takes from one level or stage to the next: his money, the cane in his hand (with its hits left), the golden boomerang
  levelgen.[ch]  random level generator: the sequence and the public API (levelgen.h)
  level_builder.[ch]   the Builder (map, parameters, own random stream, column) and layout constants
  level_hazards.[ch]   pits, steps, blocks, bars, flat stretches with floating bricks
  level_terraces.[ch]  stone ledges, ladders, a snowman on each platform
  level_boomerang.[ch] the guaranteed golden boomerang beside a snowman
  level_limits.c       what the jump can clear (declared in levelgen.h)
  level_params.c       parameters for a difficulty, and clamping edited ones (declared in levelgen.h)
  stage.[ch]     a Stage (key, name, difficulty, coming_soon; its seed is rolled on every entry): the table of the game's stages and the level parameters of each
  worlds.[ch]    the world map as a graph: nodes (a stage or a crossing, feet position on a 256 px board), paths, the open/closed rules; the table of worlds
  progress.[ch]  which stages are cleared (a bit set) and the one played last
  savefile.[ch]  `.bernie-max.json`: parse, format, load, store (atomic: temporary file + rename); the "world_map" setting and the progress
  game.[ch]      whole simulation state (level, deaths, goal, money, the wait after a fall); game_update(input)
  game_stage_clear.[ch] finishing a stage chosen from the map: Bernie's hop for joy, the countdown, the fade
  game_fall.[ch]       falling into a pit: safe ground, landing, the boomerang and the lantern put back
  game_lava.[ch]       the cave's lava: a lake in every pit, falling into it; game_lava_spits.[ch] the fire the lakes throw up and the world
  game_fireball.[ch]   the Fire Lantern's fireball and the world; game_bats.[ch], game_burrowers.[ch] the bats and the worms in the floor and the world
  level_cave.[ch]      what makes a level a cave: the lantern, the worms, the bats, the burrowers, the roof of rock
  game_penguins.[ch]   penguins thrown by what strikes them; shoving Bernie
  game_snowballs.[ch]  snowballs bursting on the boomerang or hurting Bernie
  game_coins.[ch]      coins thrown from broken presents
  game_player.[ch]     where Bernie is, for the rules above
  plane.[ch]     the biplane's flight (Aurora Ridge): inertia, the idle weave, the pitch spring, the neck, being thrown out of the sky by a bird and coming back; game_birds.[ch] (the birds look at the plane, the one that touches it throws it), game_witch.[ch] (the witch starts before the gate); game_flight.[ch] the flight rule (`game_flying`, seating Bernie, the gate); game_takeoff.[ch] the lake's plane taking him off into it; level_sky.[ch] the empty sky level
  tree.[ch]      pines on the ground: random placement, size, snow, depth
  debris.[ch]    fragments of broken blocks (visual only)
player/        Bernie
  player.[ch]    state, timers and the update order; one file per thing he does:
  player_body.[ch]     shared facts: feet, height, headroom, busy hands
  player_run.[ch]  player_jump.[ch]  player_duck.[ch]  player_climb.[ch]  player_punch.[ch]
  player_hands.[ch]    item pickup and swap
  player_snow.[ch]     scoop and throw a snowball or a cane
  player_attack.[ch]   the controller's one attack button A: item, else snow, else a punch
  player_boomerang.[ch] the golden boomerang throw and catch
  player_lantern.[ch]     the Fire Lantern in his hand: casting a fireball
  player_pose.c        which pose and gait frame to show (declared in player.h)
  player_frames.h  the list of Bernie's frames (shared by anim and sprites)
  projectile.[ch]  snowball and thrown-cane pool
npc/           things that move on their own
  penguin.[ch]   evil penguins: placement, walking, chasing, being thrown
  snowman.[ch]   snowmen: placement, waking, the throwing state machine, the pose
  wake.[ch]      when a sleeper wakes (the snowmen's rules, shared with the bats)
  bat.[ch]       the cave's bats: placement, waking, the flight script, the pose
  (world/) lava_spit.[ch]  the blobs of fire a lake throws up: launch, flight, touch
  burrower.[ch]  the worms in the cave floor: the ambush, the burst, the grab
items/         things Bernie picks up or collects
  candycane.[ch] candy canes planted in the snow, and standing in front of one
  boomerang.[ch] the golden boomerang: the one in the snow, and its flight
  coins.[ch]     gold coins thrown out of broken presents: burst, bounce, blink
  fire_lantern.[ch] the Fire Lantern on the floor of a cave; fireball.[ch] its one fireball
  icy_sword.[ch] the Icy Sword lying on the lake ice (a cane that never wears)
ui/            menus, text, the logo (engine side: no drawing)
  font.[ch]      the 5x7 bitmap font (letters, digits, a few marks)
  hud.[ch]       where the "$ amount" counter sits (shared by render and fx)
  menu.[ch]      the start menu: a world of the game's own parts, entries, Bernie's autopilot
  pause.[ch]     the in-game pause menu: Continue / Main menu (and Stage map in a stage chosen from the map)
  worldmap.[ch]  the world map: Bernie walks the paths of a world, chooses stages, unlocks what he clears (logic, own blank Game for his body and the scenery)
  title.[ch]     the "BERNIE MAX" logo: chrome letters, extrusion, snow, icicles, shine
sound/         what is heard (engine side: samples and decisions, no output)
  synth.[ch]     the sound effects, painted as samples; the table of every sound; no files
  chip.[ch]      the building blocks of a voice: oscillators, noise, fades, stepped pitch
  voice_<sound>.[ch] one file per sound effect (jump, punch, coin, ...), plus the shared voice_bell, voice_squawk
  dsp.h          filters, band-limited sawtooth, panning (shared by synth and music)
  music.[ch]     "Winter Magic", the first soundtrack: a one-minute seamless loop, composed and mixed in code
  music_kit.[ch] what every soundtrack is built from: the looping mix bus, struck tones, noise and drum tones, the pad, the reverb, the master
  music_tracks.[ch] the six soundtracks (MusicTrack) and which plays where; music_map / music_house / music_cave / music_lake / music_sky.[ch] one file per new track
  sfx.[ch]       which sounds a tick earned, where from, how loud; reads a Game, never writes
  sfx_<thing>.[ch] one observer per thing that is heard (player, penguins, snowmen, coins, plane, ...); sfx_emit is the shared queue
presentation/  how the game looks and moves (read-only observers of Game)
  fx.[ch]        visual effects: the Fx state and the update order; reads a Game, never writes
  fx_<thing>.[ch] one observer per thing with effects (flakes, player, presents, coins, ...); fx_emit spawns particles
  bernie_anim.[ch] which frame Bernie shows, and his scarf; reads a Player
  scarf.[ch]     the Verlet scarf chain (Bernie's and the snowmen's)
  tilestyle.h    which cosmetic variant a tile takes (shared by fx and render)
render/        drawing (SDL2)
  sprites.[ch]   the texture atlas: lays out every sprite, polishes it, uploads it
  sprite_art.[ch]  the palette, Bitmap and SpriteDef every sprite is built from
  sprite_<thing>.[ch] one file per painted thing (bernie, penguin, tree, tiles, coin, cane, ...), with its own <thing>_sprites_define()
  render.[ch]    draws a Game and its effects (render_world: the draw order; render_game adds the overlays)
  draw_<thing>.[ch] one file per thing that is drawn (tiles, trees, snowman, penguins, player, particles, money, ...); draw_util has the shared helper;
                 the cave: draw_lava, draw_lava_spits, draw_fire_lantern, draw_fireball, draw_worms, draw_bats, draw_burrowers, draw_cave_mouth, draw_cave_exit; backdrop_cave, sprite_cave_tiles
                 the lake: draw_water, draw_gulls, draw_sealions, draw_frozen (the ice shell on any frozen creature), draw_icy_plasma; backdrop_lake, sprite_lake_tiles, sprite_icy_sword
                 the sky (Aurora Ridge): draw_flight (the plane, Bernie's head, scarf), draw_propeller and draw_plane_trim (the wheel hub and cowl gleam; both shared with the lake's parked plane in draw_biplane), draw_sky_gate, draw_wind_streaks; backdrop_sky, backdrop_aurora (the forest's northern lights, shared); sprite_biplane (nine tilts), draw_plane_tumble (it thrown out of the sky), draw_birds, draw_witch, shape_canvas (what they are put together on)
  render_menu.[ch] draws the start menu and the pause menu over their worlds; the fade
  menu_style.[ch]  the menu look shared by every menu screen: colours, gradient, panel, blink
  map_land.[ch]  the world map's island, sea, cliff and ground patches, painted once
  map_props.[ch] the world map's atlas: procedural landmarks, trees, markers, flag
  map_scenery.[ch] where the map's props stand (kept clear of roads and markers)
  map_bernie.[ch] mini Bernie, 12x12 frames for the map only
  render_worldmap.[ch] draws the world map (land, sea, roads, props and markers sorted by their feet, mini Bernie): it only sequences
                 map_aurora.[ch] (the northern lights, painted once) and draw_map_aurora / waves / marker / banner / caption / birds / sea_life / skaters / walkers / glints / comet / cloud_shadows / beacon / dust / tally
  backdrop.[ch]  sky, stars, aurora, parallax scenery
  lighting.[ch]  dithered glows and the vignette
  paint.[ch]     pixel painting helpers: colour mixing, Bayer dithering, the outline pass
  room_art.[ch]  a room of the house painted whole (one texture each) from its pieces; room_pen.[ch] the pen and the blinking lights; room_colors.h the palette;
                 room_<thing>.c one painter per piece (wall, floor, ceiling_light, window, wreath, picture, plate, lamp, rug, shadow, chair_front, tree, sofa, pillow,
                 plush, basket, gift, chair_side, table, runner, cup, papers, vase, bench, door), declared together in room_painters.h;
                 room_<name>_art.c + room_<name>_<thing>.c the painters of one of the other rooms (its own kinds, `ROOM_KIND_<NAME>` + n, declared in room_<name>_painters.h)
  draw_room.[ch] draws that picture for the camera's view, and blinks the window's string of lights and the tree's
  text.[ch]      draws the bitmap font: outline, shaded face, extrusion
platform/      the machine (SDL2)
  platform.[ch]  window, event loop, keyboard and controllers -> buttons
  gamepad.[ch]   USB controllers: opened as they are plugged in (any port), read each tick
  keymap.[ch]    which key is which button (data; tested without SDL)
  audio.[ch]     sound output: a small voice mixer (pan, pitch) over the synth samples, plus loops that follow something
  basepath.[ch]  where the executable lives (the save file sits beside it)
main.c         (src/main.c) the menu loop, the world map and stage loop, then the fixed-timestep game loop
tests/           unit tests (one suite per thing, or per family: test_fx.c covers every fx_*);
                 alloc_fault.[ch]: fails the nth malloc (test_alloc.c sweeps every allocating function);
                 test_json.c: the JSON reader's bad input
tests/sdl/       test_sdl.c: the real game (main.c as app_main) played headless from a key script;
                 test_draw.c / test_map_draw.c: the rarer draw states, wrong art, screens that cannot be built;
                 sdl_harness.[ch]: scripted clock, keys and window events, and SDL calls that fail on demand
tools/           render_shots.c: headless screenshots; dump_level.c: ASCII levels;
                 render_sounds.c: the effects as WAV files; coverage.py: the 100% coverage gate
```

Includes only point one way: `core` includes nothing from the other modules; the
gameplay modules (`world`, `player`, `npc`, `items`) use `core` and each other (`game.c`
ties them together); `sound` reads those; `ui` adds `sound`; `presentation` adds
`ui` (the HUD layout); `render` and `platform` sit on top and are the only code that
includes SDL (`keymap` needs just its scancode header).

The simulation never touches SDL: `game_update(&game, &input)` is a pure
function of state and input, which is what makes it testable and keeps replays,
netplay or a different frontend possible later.

## Art

Bernie is authored as ASCII bitmaps in `src/render/sprite_bernie.c` (one glyph per palette
colour) and packed into an atlas at start-up, so there are no asset files.
His frames are composed from shared head / torso / leg layers so every pose
stays consistent. Walking swings the arms one pixel and leans the torso one
pixel into each stride; the head dips once per cycle. Ducking and punching
have their own walking frames. `make shots` writes `build/shots/atlas.bmp` to
review every sprite.

### The look: modern, still pixel art

The goal is a modern game that still reads as an 80's arcade one, so the rules
are strict: every pixel is a square, the scale is a whole number, the palette
is limited, and nothing is ever smoothed. Soft things (gradients, glows, fog,
the vignette) are quantised to a few levels and **ordered-dithered** with a
Bayer matrix, the way 8/16-bit hardware did it (`paint.c`).

- **Characters** get a finish applied to the finished pixels (`polish_sprite`):
  selective outlining (the outline takes a dark shade of the colour it borders
  instead of flat black), a cool moon rim-light on edges facing the moon and a
  warm one on top, and shading toward violet on the far side. Every pose gets
  it without being redrawn.
- **Terrain** is painted by code, in variants picked per cell (`tilestyle.h`),
  so the ground is not a wallpaper: snow caps with drips and rounded drift
  ends, frozen earth with stones and frost that darkens with depth, ice bricks
  with snow on top and icicles underneath, and presents in three wrappings.
  Everything stays inside the tile, so what you see is exactly what collides.
- **Backdrop** (`backdrop.c`): a dithered sky gradient, a sphere-shaded moon
  with a halo, twinkling stars, a rippling aurora, drifting clouds, mountain
  ranges lit on the side facing the moon and hazy at their foot, mist banks, a
  far forest with a cabin whose window flickers, and near pines. Seven layers
  scroll at different speeds.
- **Lighting** (`lighting.c`): dithered additive glows (moon, cabin window,
  the goal's star, flying snowballs) and a dithered vignette.
- **Motion and feel** (`fx_flakes.c`, `fx_player.c`, `fx_presents.c`, ...): three depths of falling snow, dust when Bernie
  takes off, lands or runs on snow, his breath in the cold air, a snow trail
  and splash on snowballs, sparkles when a block breaks (gold, red and green
  for a present, ice-blue for a brick), a rippling goal flag, glints on snow
  and ice, a blob shadow under Bernie that shows where a jump will end, and a
  shooting star every so often.

### Terraces and ladders

Besides the path along the ground, levels have platforms of stone bricks and
presents hung in the air, with wooden ladders up to them. `carve_terraces` in
`levelgen.c` adds them after the whole path is laid out, from a random stream of
its own, so the ground, hazards and bricks are exactly what they would be without
them (a level promises only what the bot test proves: the path alone can be
finished).

- **Where:** over flat, clear stretches (open air for 5 tiles above the ground),
  two tiles in from each end so nothing hangs over a pit or a step, never within
  8 tiles of the start or the goal. `LevelParams.terrace_percent` is the chance a
  stretch gets one (about 30%; 0 turns them off).
- **First level:** a row of stones 4 to 10 wide, one tile thick, its top 5 tiles
  above the path (a jump is 3, so it needs the ladder). Presents sit among the
  stones (about one in five), the same breakable blocks as the floating ones: a
  head bump from below breaks one away. The stone beside the ladder is always a
  brick, so he can step off onto something that will not vanish.
- **Second level:** more than half of the time, a shorter row of stones (3 to 6)
  stands a little further along on the side away from the ladder, 2 tiles higher
  (`TERRACE_STEP_ROWS`) with 1 or 2 tiles of air between: Bernie runs off the end
  of the first level and jumps up to it. The stone he lands on is a brick too.
  Tests prove every platform has a way up (a ladder, or a jump up from one that
  has a ladder), and a player test makes the widest jump.
- **Snowmen** (`snowman.[ch]`): one stands on top of every platform, first and
  second level alike, on a stone that is always a brick and never the ladder's
  or the landing one. Two snowballs (the bottom one the biggest), a red-banded
  top hat with a gold buckle, coal eyes, rosy cheek, carrot nose, coal smile and
  buttons, forked twig arms ("gravetos") and a scarf of one random solid colour
  out of 8 (never Bernie's red and white), 35% taller than the biggest penguin
  (`SNOWMAN_SCALE`), hat included. The scarf is the same Verlet chain as his
  (`scarf.[ch]`, shared) and blows in a gusty wind (`fx_wind`).
  - **Friendly** while Bernie is far. Everything random about a snowman is
    decided once, when it is made, and never changes for that snowman: its wake
    distance (picked from 10%, `SNOWMAN_WAKE_MIN_SHARE`, up to all of half a
    screen, `SNOWMAN_WAKE_RANGE`, sideways) and whether it is one that wakes at
    all (50% are, `SNOWMAN_ACTIVATE_PERCENT`, the level parameter
    `snowman_activate_percent`; the rest are sleepers). A waker wakes when he
    comes within its distance. Of the sleepers, 50% (`SNOWMAN_LATE_PERCENT`, level
    parameter `snowman_late_percent`, also drawn once at spawn) are **late
    risers**, and each late riser is one of two kinds, 50/50
    (`SNOWMAN_CONTACT_PERCENT`, `snowman_contact_percent`, drawn once at spawn),
    never both: a **timed** one wakes `SNOWMAN_LATE_DELAY` (10) seconds after
    Bernie has crossed its x position (from either side, wherever he is by then;
    the countdown never starts before he crosses) and ignores touch; a **contact**
    one wakes the moment Bernie's box touches it and has no timer. The other
    sleepers never wake. Waking: its eyes flicker on red and
    glow, it leaps with its arms thrown up, its hat flies off and lands again,
    and it turns an evil face to him (brows down, jagged grin, roar).
  - **Awake** it loops: snarl (`GLARE`), crouch and **scoop** snow off the
    platform with a hand that really touches the surface (chips fly, a ball grows
    and is patted round), **wind up** with the ball by its head, **throw** (a
    whip with pale streaks, body leaning into it, the ball leaves at 40% of it)
    and **recover**: about one ball every 2.5 s.
  - **The ball** is aimed at where he will be: it flies in an arc, leading his
    running by 60% so he can still dodge. It breaks no presents, flies
    straight through the platform its snowman stands on (and only that one), bursts on any
    other wall, and knocks him back (like a penguin's shove) when it hits. Bernie's own
    snowballs and canes burst it in the air.
  - **For good:** once a snowman has woken it never goes back to sleep. Its
    eyes stay lit and its face stays evil, and it keeps scooping and throwing
    wherever Bernie goes (a ball thrown at someone far away is gone off-screen).
      - How it is built: `snowmen_update` runs the behaviour (a state machine);
    `snowman_pose` says where every part is at the moment (squash, lean, head,
    hat, two-bone arms solved to reach where the phase wants the hand, the ball in
    hand, how brightly the eyes glow). The sprite painter makes parts (bottom ball
    at four crouches, three faces, hat, four ball sizes), `draw_snowman.c` puts them
    together every frame with the pixel-drawn arms, glowing eyes and scarf, and
    `fx_snowmen.c` adds the particles for each moment (`SNOWMAN_EVENT_*`). Thrown balls
    live in their own pool, `Game.foe_balls`.
- **Ladders** are 20 px wide (a tile and 2 px each side, drawn over what stands
  beside them), and rise one tile above the platform they serve.
- **Scenery:** canes, pines and penguins stay on the snowy ground path, and none
  stands in a ladder's column.
- **Climbing** (`player_update_climb` in `player_climb.c`, `PLAYER_CLIMB_*` in `tuning.h`):
  **Up** or **W** with a ladder at his middle grabs it (they still jump when
  there is no ladder; on one, the Up key only climbs). He is drawn to the middle
  of the rungs, **Up** and **Down** climb (down is quicker), and with no key held
  he hangs there, with no gravity. He stops at the platform's height; a press
  toward the stones steps off: he is lifted the last pixels to their height, then
  hops a little with his sideways speed carried straight on, so he never runs
  into their side. Holding Up and the direction together climbs and steps off in
  one motion; the ladder is not grabbed again until he is clear of it or lets go
  of Up and Down. **Z** or **Space** jumps
  off at any height (a bit lower than a normal jump). Climbing down to the ground
  lets go. A penguin's shove knocks him off. To come back down, walk off the
  platform's edge toward the ladder holding **Down**, and he lowers himself onto
  the rungs. He cannot punch, throw or scoop on a ladder, and a cane in his hand
  is not drawn there (both hands are on the rungs).
- **Bernie on a ladder** is seen from behind, never mirrored, in a four-frame
  cycle (`PF_CLIMB_0..3`): the left hand reaches high while the right foot steps
  up and the right hand is low, both pass, then the right hand and the left foot,
  as someone climbing does; a step every 6 px climbed, up or down. The back of his
  head has its own hair (highlight, strands, ears, nape), the shirt shoulder
  blades, and the boot soles show on the foot that is up. His arms are out in
  front of him, so they are drawn under his body and head: only the elbows and
  sleeves at his shoulders and a sliver of fist show, one hand reaching up beside
  his head while the other hangs lower, and they swap each step.
- **His scarf** is the same live chain as ever, tied in a knot just right of his
  spine and hanging down his back over the drawing (the first 5 of its 7 links).
  Climbing swings the tail from side to side in time with his hands, hanging still
  it settles, and getting on or off a ladder the tie point slides between his neck
  and his back over a few ticks rather than jumping.
- **Look:** wooden rails with light and shaded edges, rungs every 8 px (two to a tile), snow
  settled on some rungs in three patterns, and rails that end in snow-capped
  tips.

`make shots` writes `86_ladder_scene`, `87`-`92` (the climb and stepping onto the
stones), `93`-`95_two_levels_*` and `96_climb_sheet` (the four frames) and `97_climb_zoom` (a close-up strip of a
climb in the real scene, scarf included).

### Pine trees

`tree.[ch]` places them, the sprite painter draws them, the renderer sorts them.
Scenery only: they have no collision and never get in Bernie's way.

- **Where:** here and there on the flat snowy ground he walks on, never under a
  floating platform, never within 6 tiles of the start or the goal. They use a
  random stream of their own, so they never change a level's tiles.
- **Random in every way:** each level has its own density (some are woodier, some
  sparse), the gaps between trees are random, now and then the next one stands
  just a few tiles away, and every tree draws its own height (eight steps, 36 to
  72 px: from a bit over one and a half Bernies to over three), snow pattern
  (three), mirroring, and side.
- **In front or behind:** 45% are in front of Bernie (he walks behind them and
  is hidden for the moment he passes), the rest are behind him. Trees behind are
  drawn before the ground, which hides the foot of the trunk; trees in front
  after him, the penguins and the canes.
- **Snow:** along the upper edge of every bough, brighter on the moonlit side,
  with clumps on the tiers, a cap on the tip and a mound round the trunk.

`make shots` writes `75_tree_sheet` (every size and pattern beside Bernie),
`76_trees_in_level` and `77`-`79_tree_depth_*` (walking in front of and behind).

### Floating presents

A present with nothing solid under it (the ones in the overhead rows, not the
ones in a stack or a mesa) is a little alive. All of it is presentation, in
`fx.c` and the renderer, and none of it moves the collision box.

- **Hover:** it drifts about a pixel up and down, slowly (about 3.4 s a beat),
  each present on its own beat. Pixels stay square, so it moves in whole steps.
- **Glow and smoke:** a faint dithered halo, and a thin wisp of smoke rising off
  the top every so often, both in the colour of that box (red, green or blue).
- **Weight:** when Bernie or a penguin stands on one it sinks about 2 px (a
  taller penguin weighs more), with a small bounce as it is stepped on, and stops
  hovering while it is held. Whoever stands on it is drawn riding it down and
  back up. It rises again when they step off.

`make shots` writes `73_floating_presents` and `74_present_weight`.

### The start menu

The game opens on a menu built from the game's own parts, so none of its art is
redrawn (`menu.[ch]`, `render_menu.c`). Its world is a real `Game`
(`game_init_blank`) drawn by the game's own renderer (`render_world`): the
night-sky backdrop, the brick tiles, a friendly snowman, a candy cane, a pile of
presents, pines, and **Bernie himself**, with his own frames, jump, landing
squash and flapping scarf. The three entries, START GAME, HOW TO PLAY and QUIT,
are a staircase of brick slabs climbing to the right, each carrying its label;
Bernie stands on the chosen one and, as the choice moves, **hops there by
himself**: a small autopilot presses his buttons (walk to the foot of the next
slab, jump straight up, then over onto it; off the end to go down), so what is
on screen is the real jump physics, and his jumps and landings make the game's
own sounds. Up/Down (wrapping) move the choice with a bleep (the countdown's);
Enter, Space, Z, X, J, Ctrl or Alt choose with the pickup chime.

- **START GAME:** Bernie jumps for joy, the screen fades to black (about 0.9 s),
  and the game starts, fading in. Whatever key chose it is not counted as a first
  jump.
- **HOW TO PLAY:** the controls over the dimmed scene; Enter or Esc closes it.
- **QUIT** (or Esc on the first page): fades and exits (Esc in the game pauses instead).
- **The logo:** "BERNIE MAX" is not in the 5x7 font (that is for the counters and
  labels: `font.[ch]`, drawn by `text.[ch]`) but in a display face of its own,
  built pixel by pixel (`title.[ch]`, no SDL; `render_menu.c` puts it on screen).
  Each letter is a few rounded boxes and thick strokes rasterised at the size the
  screen allows (28, 34 or 38 px tall) and dressed like an 80s arcade logo: a
  **chrome face** (bright sky, a hard horizon half way down, a light reflection
  under it, a bevel catching the light on the upper left; BERNIE in ice, MAX in
  red-hot metal), a **solid extrusion** (crimson under the ice, deep blue under
  the fire), **snow piled on every top** (drifting in height) and **icicles**
  hanging from the undersides, a dark outline and a dithered coloured halo. The
  letters **rain down one after another**, bounce twice and each lands in a burst
  of snow; a **double-stripe shine sweeps across it** every five seconds and
  glints twinkle on the tops. Under it "AND THE RESCUE OF SANTA CLAUS" is in the
  5x7 font made italic (`TextStyle.slant`), in gold, climbing a little to the
  right. Bernie drops in from the top of the screen onto the lowest slab, and the
  chosen slab takes a breathing gold wash, a glow
  and blinking arrowheads (there is no caption: the entries speak for
  themselves). All of it is real game assets. It fits any screen width: the
  staircase is centred and the scenery only appears where there is room.
- **The pause menu:** in the game Esc freezes everything (the game, its effects
  and the boomerang's whirr; the music goes on) and shows PAUSED over the dimmed
  frame with CONTINUE and MAIN MENU (and MAP between them in a stage chosen
  from the map; `pause.[ch]`, `render_pause`). Up/Down move,
  Enter/jump/punch choose, Esc again is Continue. MAIN MENU drops the game and
  shows the start menu again; START GAME there begins a new game (a new level,
  unless `--seed` was given), and QUIT leaves. Closing the window quits from
  anywhere. A key still held from the choice is not counted as a new press by the
  menu or the game.
- **No menu logic in the game:** `menu_update` only needs `Input` and Esc;
  `main.c` runs the menu loop, then the game loop. `make shots` writes
  `90_menu_*` (every entry, mid-hop, the controls page, at 1920x1080 and at the
  narrowest 256 px).

### The living room (design in progress)

The first stage actually begins in a living room: the user's own, from two photographs of it (one a continuation of the
other), joined into one wider room and redrawn as a **flat, classic platformer view**, in the game's own style (the same
outlines in a dark shade of their colours, the same dithered light, the same limited palette), not a realistic or
isometric one. Where in the game it finally goes is still to be decided, it is one room of the house (below), reached from the staircase and the kitchen; nothing else knows about it but `Game.indoors` + `Game.room`, which tell the renderer to draw the room
instead of the night sky and the snow tiles.

From left to right (a plan in `include/world/livingroom.h`, 64 tiles = 1024 px wide, the widest screen): the wide window (twice its first width) with pale curtains,
two swags of blinking lights and the snowy night outside, a wreath above it, the wicker basket with the purple blanket, the tall black
floor lamp with three heads, the dark leather sofa with its four pillows (cream cable-knit, HO HO HO under a Santa hat, a snowy house,
plain cream) and the plush doll, the presents, the slim tree (red, gold and green baubles, blue/yellow/red lights that blink, a silver
star, a white skirt), a light switch and a socket, the dining table with its plaid runner, two red cups, papers and the vase of red
flowers, the bench, four black chairs, the framed winter picture above the table (a snowy village in a pewter frame with a cream mat, after the user's photo IMG_4739), the grey rugs on the planked floor, and **one** wide barn door unit on its rail at the right (two leaves meeting at a single seam, their pulls in the middle; one outline, one rail). **The tree is 50% bigger** (2026-12-07: drawn 72x164 instead of 48x109, base centred at x 370; its lights are a denser grid, `LIGHT_COLS` 6 and `LIGHT_ROWS` 27, `LIGHTS_END` 144, the star's glow stays the same size). Eight recessed ceiling lights throw warm pools down the grey wall.

**Scale:** Bernie (22 px) is small in a room a screen tall (224 px), so the furniture is drawn at about two thirds of the size a real living
room would have (a door 103 px instead of 154; the user's choice, 2026-12-07: "about 65%", it need not be human scale, only not so far off). Each piece
has the size its painter lays it out at (`dw` x `dh`, the original design) and the smaller size it has in the room (`w` x `h`); the pen
(`room_pen.c`) maps the one into the other by the corners of every shape, so edges stay crisp and shading is made at the final size. What he stands on
is made of 16 px tiles, so the heights that matter are whole tiles: a seat (the sofa's, the chairs') is 2 tiles up, the table top 3, the presents 1 and 2. The path from the
window to the door is the sofa, the presents, up a chair to the table, along it, down the other chair; the solid blocks are the ASCII in `livingroom.c` and the pieces
are painted exactly where they stand (`test_livingroom.c` checks it, and that a bot that only runs and jumps reaches the door). **Smaller dining set (2026-12-07):** the chairs and the table (and what is on them) were made a fifth smaller. A table 38 px tall has its top between two rows of
tiles, so the dining set stands 8 px nearer the viewer, on the floor strip below the line he walks on (its feet at y 200): its tops fall on tiles (the table's at 2 up, the
seats' at 1 up), and he ducks under the table. The chairs are still 2 tiles wide (32 px), as their seats are made of 2 tiles. The sofa's arms stand 20% higher than they were; its seat is where it was.
**Lights:** the baked picture holds the unlit bulbs; `draw_room.c` lights them on top in four states (off, dim, on, peak) that follow a wave running through the string (`pen_light`),
and draws the tree's star as a `pen_glow`: a heart, two dithered rings and four rays in a colour that cycles. `35_room_f_lights_*` are three moments of it.

**Painting:** each piece is its own painter (`room_<thing>.c`), outlined on its own
surface, back to front in the order of `k_pieces`; light and shadow are quantised bands, dithered. `make shots` writes `35_room_*`
(`pano`: the whole room at 2x, then Bernie at the window, the sofa, the tree, the table, the door at 1920x1080); `SDL_VIDEODRIVER=dummy
./build/render-shots build/room room living-room` writes only those, quickly (without the key: every room's).

### The house (design in progress)

**`make stage STAGE=house` (`--stage house`), and the first stage every time: the house, linked, and its door to the forest** (2026-12-08, `world/housewalk.[ch]`, `world/game_enter.c`). He starts in the playroom; pushing against a side wall that leads on, or Up in front of a door, fades the screen out to black (a Bayer-dithered fade in 8 steps, `HOUSEWALK_FADE_SECONDS` = 0.32 s each way, `render/draw_transition.c`), builds the next room and fades back in, with a soft "whoosh-bip" (`SOUND_ROOM_SHIFT`) at the darkest moment. Money, the cane and the boomerang go with him (`Carry`). The links are the table `k_exits` in `housewalk.c` (the user's own wiring, with the side he appears on explicit in every row):
- ground floor: kitchen <-> living room <-> staircase. Leaving the staircase's right edge **on the floor** he appears at the living room's **right** edge; leaving the living room's left he appears at the kitchen's **left** (the user: "follow my answers literally": the same side glues to the same side, and the living room's right edge leads back to the staircase's right edge); the kitchen's other end is the tail.
- upstairs: the staircase's right edge **up on the gallery** -> upper-staircase (in by its left); its left leads back to the gallery's right end; its right -> playroom (in by its left, the tail); Up in front of the bedroom doorway on the landing enters the bedroom (at its start) and Up in front of the bedroom's doorway comes out in front of the landing's. Those upstairs sides are my judgement (out of the right, in at the left): flip a row's `enter` if it should be otherwise.
- Keys held through the fade count (the user, 2026-12-08: "I have to press them again for the triggers to kick in"): a side leads out as soon as the fade is over and he is leaning on it, however long ago he pressed the key, and Up at a doorway is a *held* key too. Two safeguards against going straight back (the user: "only in those transitions where Bernie starts the next scene on the same side of the screen that he was in"): a link that arrives on the side he left by (the ground floor's) makes that side wait for its key to be let go once, or he would bounce between the two rooms; and coming out of a door with Up still held does not take him straight back in. Every other link (the upstairs ones) is open at once, so the far wall of a room crossed holding one key leads on at the first touch. The one-room modes (`--room KEY`) have no links.
- **Out to the first stage and back** (the user, 2026-12-08): in the kitchen, **Up in front of the open half of the sliding glass door** (not the fixed pane: `KITCHEN_SLIDER_OPEN_FROM..OPEN_TO`) fades out into `frozen-forest` (a level built from a seed `housewalk` derives from the run's, a different forest every time, his money and what he holds along); **walking out of the far left of the forest** fades back into the kitchen, in front of the open half of the door, looking into the room (Up still held does not take him straight out again). Clearing the forest from the house ends the house: the stage is saved as cleared (with his money) and the world map opens. Entering a stage is a **cut** for the effects and sounds (`fx_update`, `sfx_update`), like a death. Pushing against the left edge of any other level does nothing.
- **The one transition** (the user: "we'll use that one transition throughout the whole game"): this dithered fade-out/fade-in (`HouseWalk`, `draw_transition`, `SOUND_ROOM_SHIFT`) is how the game moves between any two places from now on (room to room, house to stage, and the stages to come); do not invent another.
- Up is a new key use only at those doors (it is already the climb/jump key).

**One-way tile** (2026-12-08, `TILE_SHELF`, '=' in the ASCII maps): solid only from above: he lands on it falling onto it, and passes through it going up, sideways or from below; penguins, snowballs, the camera and the level generator ignore it (only `physics_move` treats it as a floor). Used by the kitchen counter and the staircase's steps and gallery.

**The staircase** (2026-12-08): the steps and the gallery are one-way tiles (`TILE_SHELF`), so the floor under the stairs is free: he can walk the whole room on the floor to its right end (the way on to the living room); a jump from the floor at the entrance (under steps 1-3, or a forward jump over them) lands him on a step and he hops up to the gallery; jumping elsewhere (in front of the entrance, or under the higher steps) does nothing. The banisters are drawn over him only while he stands up on the stairs (`fx.front_over_him`, `fx_front_layer.c`, `ROOM_FRONT_FEET_Y`); on the floor they are behind him.

Besides the living room, five more rooms of the user's home were recreated from photographs (2026-12-07), each a flat platformer room at the **same scale** as the living room (a door 103 px tall, tile-aligned heights), **tidied** (the user: "some of these rooms are a mess": no toys on the floor, no laundry, a made bed...), all linked into the house (`make stage STAGE=house`; one room alone is looked at with `SDL_VIDEODRIVER=dummy ./build/render-shots build/room room <key>`). A room is data in `src/world/room_<name>.c` (ASCII solids + pieces), registered in `house.c`; its painters are `src/render/room_<name>_*.c` (one per thing, kinds from `ROOM_KIND_<NAME>`, table in `room_<name>_art.c`); `tools/room_views_<name>.h` lists its screenshot views (`36_staircase_*` ... `40_kitchen_*`). Each has a bot test: a player who only runs and jumps reaches its exit.
- **staircase** (entrance hall, 608 px wide): the white front door with a ribbed-glass sidelight on **each** side (one casing; its black lever is at the door's left, user 2026-12-08), one big black mat on the diamond tiles, the pinwheel picture, a rustic dresser with a bag and a plant (scenery: he walks in front of it, cannot climb it), a folded gate, then 8 carpeted oak steps up (1 tile each, from the floor) to a gallery; the banisters (stairs and gallery) are drawn **in front of Bernie** (`ROOM_FRONT`, see below); the gallery banister runs on to the right edge and off the scene; the big white six-panel door sits 25 px from where the stairs end (decor); exit = the far right end of the gallery (`STAIRCASE_EXIT_X`; the lit doorway there was removed, user round 4). The room starts 44 px before the front door and ends 52 px after the big door.
- **upper-staircase** (the landing, 320 px wide, flat): warm beige wall, three black wire-cage pendants with blinking warm bulbs, the user's sunset-and-wagon picture (IMG_4740), the bedroom doorway on the left with the white door open, a white door, and it ends right at the second light switch (user: "cut the scene right at the switch, no need for a second door"); no banister, no gates, no stool or console, no platforms, no second doorway (user: "too much walking"). He starts at the far left; the exit is the room's right end.
- **bedroom** (752 px wide): grey-taupe wall, a **double door** at the left (both leaves open, each toward its own side, the landing between them), white crib, white platform bed with a diamond duvet, cushions and a folded peach throw, a shelf of little houses over the bed, a black bedside table, the night window hanging on the wall with a sheer curtain on **each** side, with sharp, straight edges and straight pleats (no dither, no wobble: user 2026-12-08; no radiator cover under it any more); the furniture starts 44 px after the door; route crib rail (2) -> bed (2) -> table (3) -> floor in front of the window (the exit); the shelf is an optional ledge.
- **playroom**: polka-dot wall decals, a ceiling fan with four glowing bulbs, the night window with curtains, a blinking string of Christmas lights across it with five shiny stars hanging on threads (two with the colourful glow) and a Santa Claus sticker on the glass (2026-12-08; two pieces drawn over the window, `room_playroom_window_lights.c` / `_sticker.c`), a rainbow arch over a cubby unit with coloured bins, a plush pile, the play kitchen, the toy piano, a dolls' house, a robot, a fire truck, a block pyramid; the toys are the steps; exit = a white door (an addition). The racetrack and loose toys were left out as clutter.
- **kitchen** (656 px wide): white arched-panel cabinets starting at the very left edge, grey stone backsplash, black sink set flat in the counter (no visible inside) with a gooseneck faucet; the wall cabinets run unbroken from the left edge to the tall pantry, dishwasher, air fryer, coffee maker, blender, and the sliding glass door at the right (dark reflection of another kitchen on one pane, the snowy night through the open one) as the exit, 20 px before the end of the room. **He walks on the floor in front of the base cabinets** (scenery) and can also jump up through the counter onto it: it is a one-way tile row (`TILE_SHELF`, '=': solid only from above, 3 tiles = 48 px up; the jump is 50.4 px) so there is no head bump; he walks off its right end; a tall pantry cabinet (arched top door, a floor-length door below) stands behind the wooden learning tower, which he must jump over (it is solid from the floor to its platform). No fridge or bin any more.

**Rooms narrower than the screen and what is in front of him** (2026-12-07): a room may end where its walls do: it is at least 256 px wide, and one narrower than the screen is centred with black on both sides (`draw_room` shifts the picture in; side walls are drawn only outdoors). A `RoomPiece` with `front` set (`ROOM_FRONT(...)`) is painted in a second picture (`RoomArt.front`, transparent where nothing is) that `draw_room_front` draws after Bernie and his things, so he walks behind it (the staircase's banisters). These rooms are fixed hand-made scenes: nothing in them is random.

### The world map

START GAME opens a **map** to choose the level to play, in the spirit of Super Mario
World's overworld: a snowy island floating in a dithered arctic sea (the sea fills the
whole screen, whatever its width; the island is a 256 px board in the middle), with a
landmark for each of the twenty stages (an ice cave, gingerbread houses, the elf
workshop, a frozen wreck, a clocktower, a frozen waterfall, a keep, Santa's tower in
the middle ...). Each stage is a flat **marker** on a sand road: green with a red flag
when it is open, a dim stone disc when it is not yet; roads draw themselves in when a
stage is cleared. Bernie is shown as a **mini Bernie, half his size** (12x12,
`render/map_bernie.c`), seen from the front, back or side according to the way he walks,
with a walk cycle, and a hop when he is cheering. He **walks** along the roads with the
arrow keys (a free-roaming graph: the world is a list of nodes and paths). A road in
the direction pressed walks him there at `MAP_WALK_SPEED`; pressing the other way turns
him round mid-road; a closed road bumps him back with a low bleep. A **bend** (a node
with no stage and exactly two roads) is walked through without stopping, like a corner
in SMW. Enter, jump or punch **plays the stage** he stands on: he hops for joy, the
screen fades (`MAP_LEAVE_SECONDS`, `MAP_FADE_SECONDS`) and the stage starts. A caption
panel at the bottom shows the number and name of the stage he is on, CLEARED once done,
and COMING SOON in grey for a stage not built yet. Esc goes back to the start menu.
Cleared stages can be played again.

**Only stage 1 is built.** The other nineteen are on the map (`coming_soon` in their
`stage.c` row): he can walk to them, but Enter only plays the low "not yet" bleep. To
build one, give its row a real difficulty and drop `coming_soon`.

**The map is alive** (the 2026-12-09 revamp, all in the render layer: `render_worldmap.c` only sequences it, each thing is its own
`draw_map_<thing>.c`): **northern lights** drift over sea and island (three curtains, green / ice blue / violet, painted once by
`map_aurora.c`, Bayer-dithered into four faint steps of alpha, then slid in two layers at different speeds, swaying and breathing:
`draw_map_aurora.c`); the sea's **wave crests** roll to and fro with a shadow under each, among the blinking glints (`draw_map_waves.c`);
**glints of light run along every open road**; a cleared stage's **flag waves**, a stage still to play has a **ring of light**
that swells and fades, and a **golden arrow bobs over Bernie's head** on the stage he stands on, over everything
(`draw_map_marker.c`); the title sits on an arcade **ribbon** with two stars that take turns to blaze and a **glint that sweeps
the letters** every 5 s (`draw_map_banner.c`); the caption panel has a round **medallion with the stage's number**, the name, its
state and **five snowflakes for how hard it is** (`draw_map_caption.c`); the pines wear blinking fairy lights, the gingerbread
houses smoke, the cave's mouth flickers with embers (Ember Caverns), the wreck rocks on the swell, the clouds drift wider; the
corners fall into the polar night (a baked, dithered vignette in `map_land.c`). Its flag sprite is gone (`MAP_PROP_FLAG`): the flag
is drawn.

**The map is busy** (the user, 2026-12-09, "much improved ... busier ... more animated ... WOW factor x1000"; all render-only, one file per
thing): **gulls** in V formations cross it on three lanes, each with a shadow on the ground (`draw_map_birds.c`); in the sea
(the wide screen's margins; `map_land.c` picks up to `MAP_SEA_SPOTS` = 16 spots of open water 34 px apart) a **whale** surfaces, spouts and
dives with its tail, a **dolphin** leaps in an arc, a **penguin** waddles about a drifting floe, a **polar bear** paces its floe and sniffs the
ice, all with rings of ripples (`draw_map_sea_life.c`); two **skaters**, an elf and a penguin, glide in figures of eight on the frozen lake
leaving scratches that fade (`draw_map_skaters.c`, the lake's place is `MAP_LAKE_*` in `map_land.h`); an **elf, a penguin in a scarf
or a reindeer with a red nose** trots up and down every second open road (`draw_map_walkers.c`); **stars of light** flash on the ice, the
crystals, the peaks and the plain snow (`draw_map_glints.c`); a **shooting star** falls every 6.5 s from somewhere new
(`draw_map_comet.c`); **cloud shadows** drift over everything on the ground (`draw_map_cloud_shadows.c`); a **pillar of golden light** with
rising motes stands over every open stage still to play but the one he is on (`draw_map_beacon.c`); he kicks up **puffs of snow**
behind him while he walks (`draw_map_dust.c`); and the top-left corner holds a **gold star and "3/20"**, the stages cleared out of all of them,
facing the money counter (`draw_map_tally.c`, the one HUD thing added to the map; remove the line in `render_worldmap.c` to lose it). A third pass (2026-12-10, "go nuts, improve 1000 times"): a striped **hot-air balloon** drifts across the
sky every 70 s with a swinging basket and a flaring burner (`draw_map_balloon.c`), **gusts of blown snow** race across the island every 9 s (`draw_map_gusts.c`), and
warm **sky lanterns** rise from the sea on both sides of the island (`draw_map_lanterns.c`, never over the island). All render-only, each one line in `render_worldmap.c`.

The map's art is all code: `map_land.c` paints the island, sea, cliff, surf and ground
patches once; `map_props.c` is an atlas of procedural props and markers (one painter
each, with an automatic outline pass); `map_scenery.c` places them (only where no road
or marker is, a landmark standing on a node owns it); `render_worldmap.c` sorts props,
markers and Bernie by their feet and draws them with the snowfall, banner and caption.

- **Stages:** a stage is a name, a difficulty and (later) a theme (`stage.c`), **not
  one fixed level**: the game is always random, so every time a stage is entered a
  fresh seed is rolled and the generator builds a different level from the same
  construction elements, familiar but new on every play. The first stage is FROZEN
  FOREST (difficulty 0.5), the game's original kind of level (the other nineteen
  are `coming_soon` placeholders at difficulty 0.5 until each is built). The seed
  of each entry is printed as `level seed:`, so a level can be replayed with
  `--seed N` (an endless run that starts on it). Touching its goal pole does not build another level: the fanfare
  (`SOUND_STAGE_CLEAR`) plays, fireworks go off, he hops for joy while penguins and
  snowmen can no longer hurt him (`STAGE_CLEAR_SECONDS`), the screen fades out and
  the map comes back: the new path draws itself in and a coin "bling" marks it.
  In a stage the pause menu has MAP to leave for the map. **Choosing the stage he is already in goes back into that game exactly where he left it** (the user, 2026-12-13: "DO NOT start a new game at that stage"): the game is kept while the map is open (`Session` in `main.c`) and run on, no fade, no new level; choosing any other stage, the main menu, or quitting lets it go.
- **Worlds:** `worlds.c` holds the table of worlds (one, NORTH POLE, so far: one
  screen, 256 px wide, centred on wider displays with the scenery around it);
  adding a world is a new entry, adding a stage to it is a node and a path.
  `world_valid` checks a world (no stage twice, nothing off the board, one path
  per direction at a node). A stage opens when a path leads to it from a cleared
  stage; a crossing (a node with no stage) is passed through.
- **Progress** is kept in `.bernie-max.json` next to the executable (found with
  `SDL_GetBasePath`), written after each stage is cleared (to a temporary file,
  then renamed, so a crash cannot leave half a file):
  `{ "world_map": true, "progress": { "last_stage": "...", "cleared": ["..."] } }`.
  Stages are kept by key, so reordering the table loses nothing. A damaged file is
  moved aside as `.bernie-max.json.bad` and a new one begun; unknown keys are not
  kept when the file is rewritten.
- **The flag:** `"world_map": false` in that file (or `--no-map`) turns the map
  off: START GAME then plays the endless run of random levels, exactly as before.
  `--map` forces it on for one run. `--seed N` plays an endless run of that seed
  and never uses the map.
- **Sounds:** every map action has its own: a step and an arrival (soft, high
  bleeps), a bump on a closed path (low), choosing a stage (the pickup chime), going
  back, and a path unlocking (a coin "bling"); all reuse existing voices at other
  pitches. They have not been heard by anyone yet; expect tweaks.
- `make shots` writes `92_map_*` (at 256 and 1920 px: start, cleared, walking,
  walking, the fork, the far east, the reveal, every stage open).

### Gingerbread Village (stage 5, 2026-12-11)

The user: "now, let's build the Gingerbread Village" with a long design brief (Bernie follows Santa's peppermint-crumb trail into a candy hamlet; the Sugar Plum Baron froze the gingerbread folk and is melting Santa's sleigh runners for a candy cannon), and "make sure the design is congruent with the existing visuals of the game". Parts of the brief the user struck out mid-turn: the "Technical Specs" section, the cannon's 12-shot limit (**no ammo at all**), the Crusher "can't be stomped" sentence (it is struck like every creature), the Sniper's 0.5 s telegraph, and the thaw / recovered runner / results tally ending (**the level ends as every stage does**: the boss falls, `game_finish_stage`, fanfare, fireworks, hops, fade, then the next stage starts at once).

- **A new theme** (`LEVEL_THEME_VILLAGE`, `world/level_village.[ch]`, key `gingerbread-village`, `make stage STAGE=gingerbread-village`): a candy street under gingerbread roofs, shares of the level: the Frosted Gate (first 18%), Main Street Rooftops (to 45%), the Licorice Underpass (45-60%: a roofed tunnel on the street with a rooftop route above it), Syrup Falls (to the foundry: **syrup pits** that reuse the lava-field machinery, double stones, Crushers) and the **Baron's Foundry**, the last 48 columns (a gate of 14, then the arena of 34): **the street simply goes on to the boss, with no ceiling, no cut and no change of scene**; the music turns heavier before the gate and the backdrop darkens, and when he crosses the line three columns into the arena **an iron door grows out of the ground behind him**, row by row (`TANK_DOOR_ROW_TIME`, a rumble, dust and sparks, a thud when it is whole; it waits while he stands in its column), shutting the arena (`game_tank.c`). **The camera never jumps when he crosses the line** (the user, twice: "THE BOSS SHOULD BE IN THE SAME STAGE, SAME SCENE"; the first fix left the camera snapping about 100 px forward to the arena's start in one frame, which read as a cut): it keeps following him, and what it may not show of the street behind him (`Game.arena_camera_floor`) starts where the camera was and glides on to the arena's start at `ARENA_CAMERA_GLIDE_SPEED`; `test_crossing_into_the_arena_never_jumps_the_camera` fails on any frame that moves it more than a run's pace, at four view widths. `has_goal` is false: the boss replaces the pole. Syrup (`game_syrup.c`) sends him back to the nearest bank like lava, holding what he held.
- **Gumdrop Grunts** (`npc/grunt.[ch]`, `draw_grunts`): amble along the street, shove on touch, flattened by a somersault, flung by fist, boomerang or fireball; frozen by the Icy Sword. **Icing Snipers** (`npc/sniper.[ch]`): stand on roofs and lob an arcing pink icing blob; a blob that lands on him leaves a sticky patch (`Player.sticky_timer`, half speed for `STICKY_TIME`); no telegraph. **Candy Cane Crushers** (`npc/crusher.[ch]`): giant striped canes that pogo along the syrup banks, **tough: two hits**, each hop's landing sends a shockwave along the street. The crowd thickens along the stage like everywhere else (`enemy_ramp`).
- **The Peppermint Pop Cannon** (`FireLanternPickup.cannon`, `FireballKind`, `player_lantern.c`, `draw_cannon.c`): a red gift box with a mint ribbon, **up on a sky ledge** (see springs below), takes the Fire Lantern's slot (Shift, Ctrl or Alt); **a tap fires a spinning peppermint disc** that bounces off the first wall once (`CANNON_DISC_BOUNCES`) and passes through every foe it meets; **holding for `CANNON_CHARGE_TIME` (1 s) and releasing fires the swirl**, which burns presents, and is the only thing that cracks the villagers' icing. No ammo. It is carried across stages and put back where he fell like every item (`Carry.lantern_is_cannon`).
- **The Cannon Tank** (`npc/tank.[ch]`, `game_tank.[ch]`, `draw_tank.[ch]`): the Baron's boss at the end of the foundry. The iron door grows behind him (`arena_locked`, the camera holds). Nine hits in three phases: it lobs gumball shells, vents its core (the only moment the core takes a hit: every other blow clangs), in phase 2 backs up and charges (a crash also opens the core), in phase 3 sweeps a fan of shells. Frozen by the Icy Sword; a somersault stomp bounces him off the hull. Defeating it clears the stage. **Redesign pass (2026-12-11, the user: the Baron "looks very rough... very unfinished", "improve the cannon tank as well, as you did with the plane", a retro 90s platformer with details):** the Baron (`draw_tank_baron.[ch]`) is now hand-drawn from bitmaps, like the sprites, not built from shapes: a tall plum top hat with a gold-buckled band and a pink quill, grey hair, a red-ringed scowling eye, a hooked nose, a cream handlebar moustache with curled tips and a goatee, a ruffled cravat, a raspberry coat with a high dark collar, gold buttons and a gloved hand on the hatch's rim. He has seven faces chosen from what the tank does (`TankFace`: scowl, blink every 3 s, roar while it charges, alarm with a drop of sweat while the core is open, pain when hit, dizzy while it blows apart with his hat jumping, asleep with a Z before the fight) and shows the damage by phase (a bruise, a plaster, a dented hat and a broken quill). The tank (`draw_tank.c`) got a five-wheel gumdrop undercarriage whose bolts turn and whose tread runs as it moves, an icing skirt with drips, a hull with a caramel stripe, seams, rivets, a peppermint emblem, an access hatch, a glowing engine vent and headlamp (lit only while awake), a gun shield, a candy-cane barrel with a gold collar and a mint muzzle brake, a hooked candy-cane exhaust stack and a radio mast with a flashing beacon and a fluttering pennant; the turret and the Baron shudder with the engine, sway forward in a charge and back when it backs up; the reactor (`draw_tank_core.[ch]`) is a copper boiler dome on a hazard collar with a valve wheel, folding into two plates round a molten core that throws sparks while it vents; and it scorches, chips and cracks by phase. Unchanged: the 56 x 34 px hit box, the 22 x 14 px core box, modes, shells, sounds (only the picture's `TANK_REACH_UP` grew, 52 to 56, to hold the taller Baron).
- **Trapped villagers** (`npc/villager.[ch]`, `game_villagers.[ch]`, `draw_villagers.[ch]`): five gingerbread folk in blocks of icing along each village; only the cannon's swirl cracks the block (0.5 s), the villager hops for joy; **freeing all five rains coins** (`VILLAGER_REWARD_BURSTS`) and a fanfare. No lives exist in this game, so that is the reward I chose.
- **Gumdrop springs and rock-candy spikes** (`world/spring.[ch]`, `world/spikes.[ch]`, `draw_constructs.c`): landing on a spring flings him up (green `SPRING_LOW_BOOST_PERCENT` 145 = about 6.5 tiles, red 175 = about 9.5; springs with a ledge are always red); **nearly every spring that has room has a sky ledge over it, and is made red so that it throws him up to it** (`world/level_village_sky.[ch]`: a one-way waffle platform `SKY_PLATFORM_ROWS_UP` = 8 tiles above the street, 7 wide, with presents on its outer tiles, some stacked, that break for coins (the middle three tiles are clear to land in); he rises through it and lands on it). Where the street is open and no ledge is within `SKY_FILL_GAP_COLS`, a red spring and its ledge are added: 12 to 26 ledges in a level (measured over 60 levels, at least 12), about one a screen and a half (the user, 2026-12-11: "I was expecting to see more platforms at the top", after the first pass gave two or three). **The Pop Cannon's gift box stands on the ledge nearest the underpass**: every village has at least one ledge (one, with its red spring, is added where the street is flat and the sky open when none had room). A spike cluster, one or two tiles wide, shoves him back like a penguin (he jumps it).
- **Look**: the village's own backdrop (`backdrop_village.c`, three parallax layers of gingerbread roofs, going dark toward the foundry), tiles (`sprite_village_tiles.c`: gingerbread brick, waffle ledges, licorice), syrup, the game's usual pixel rules, light from the upper right.
- **Music and sounds** (net new, as for every stage): `Sleigh Bells` (`music_village.c`, a jaunty sleigh-bell tune) turns into `Foundry` (`music_foundry.c`, minor and heavier) `VILLAGE_FOUNDRY_MUSIC_LEAD_COLS` before the foundry gate (`game_foundry.c`); voices for every verb of every new creature and item (`grunt_*`, `sniper_*`, `blob_*`, `crusher_*`, `tank_*`, `cannon_*`, `villager_*`, `villagers_freed`, `spring_boing`, `spike_clink`, `syrup_*`, `arena_door_rise` and `arena_door_shut` for the iron door).
- **Not built** (said plainly): crumbling cookie bridges, sinking marshmallow stones, gumball boulders, warp chimneys / coin rooms / the pole swing, and the foreground scenery of the brief (swaying fences, beat-blinking gumdrop lights, sprinkles, foundry steam). The underpass is a roofed tunnel but its interior is not darker than the street.
- Judgement calls to confirm: zones as shares of the level; the cannon is a Fire Lantern-slot variant; villagers can only be freed with the swirl; snipers stand on brick roofs; the arena door sits one column inside the arena; entering the village carrying the flame lantern leaves the cannon pickup lying (he can swap); the Tank's hull is not a platform (it shoves unless he is rising over it).

#### Planned stages (twenty, each its own theme; only the first three exist)

Each has its own difficulty, tile set, backdrop and music variation (and, like every
level in the game, a new random level on each play), to be added as `stage.c` rows plus nodes in `worlds.c`; the order is the
order of play (difficulty climbing):

| # | Stage | Theme |
| --- | --- | --- |
| 1 | Frozen Forest | moonlit pines, the level that exists |
| 2 | Ember Caverns | **built** (key `ember-caverns`): a brown and grey cave with glowing cracks, lakes of lava, bats and worms, and the Fire Lantern |
| 3 | Glimmer Lake | **built** (key `glimmer-lake`): a frozen lake on a sunny day in a snowstorm: slippery ice, thin ice that cracks and breaks, evil gulls and sealions, the Icy Sword |
| 4 | Aurora Ridge | **flying, evil birds and a witch built** (key `aurora-ridge`, 2026-12-10/11): Bernie flies the red biplane high in a sunny blue sky under a mild aurora; birds throw him out of the sky, a witch cackles past at the end (weapons and the rest to come) |
| 5 | Gingerbread Village | **built** (key `gingerbread-village`, 2026-12-11): a candy street with gumdrop grunts, icing snipers, candy-cane crushers, syrup pits, springs, spikes, trapped villagers, the Peppermint Pop Cannon and the Sugar Plum Baron's Cannon Tank; crumbling bridges, marshmallow stones and foreground scenery not built |
| 6 | Elf Workshop | **built** (key `elf-workshop`, 2026-12-11): Santa's toy factory with conveyor belts, rolling toys, steam vents, stamping presses, valves, catwalks and lifts, tin soldiers, jack-in-the-boxes, toy locomotives, five caged elves and the Clockwork Yo-Yo; the pole is the last belt; chute warps, a hidden loft, gear platforms, wall gears and a tinsel ceiling added 2026-12-12 |
| 7 | Blizzard Pass | a mountain gap in a whiteout: gusts push Bernie, low visibility (moved later, 2026-12-10) |
| 8 | Icebound Wreck | a pirate ship frozen in the ice: decks, rigging, barrels |
| 9 | Abandoned Mine | rails and minecarts, wooden scaffolds, lanterns |
| 10 | Glacier Slide | steep ice slopes to slide down, blue-white walls |
| 11 | Reindeer Stables | a hay-and-timber barn, bells, a night of warm lamplight |
| 12 | Snow Fort | a penguin army's ramparts: crenellations, many penguins |
| 13 | Frozen Falls | a waterfall caught mid-fall: climbing icicle ladders |
| 14 | Clocktower | gears, pendulums and moving platforms inside a giant clock |
| 15 | Hot Springs | steaming pools and geysers: the one warm place, fog and puffs |
| 16 | Snow Queen's Halls | a mirrored ice palace: reflections, chandeliers |
| 17 | Cloud Run | a sleigh-ride in the sky: floating islands, cloud platforms |
| 18 | Midnight Churchyard | spooky bare trees, fog, will-o'-the-wisps, a thin moon |
| 19 | Krampus Keep | the villain's fortress: iron, red torchlight, the most penguins |
| 20 | Santa's Cell | the summit tower where Santa is held: the last level |

### The Elf Workshop and the Clockwork Yo-Yo (stage 6, 2026-12-11)

The user: "ok, let's implement this. remember to link this stage to the end of the previous one, transitioning without going to the map first as always", with a brief ("Level: Elf Workshop": Santa's trail leads into the North Pole toy factory, where the Sugar Plum Baron has taken the assembly lines to make wind-up soldiers and is stamping Santa's sleigh runners into toy-cannon parts) and an AI art prompt pack (not used: nothing is an asset file here; its "light from the upper left" lost to the project's rule, light from the upper right). Key `elf-workshop`, `make stage STAGE=elf-workshop`. **It follows Gingerbread Village at once, through the one fade, no map in between** (`stage_next`; it is the last built stage, so the map appears after it).

- **A new theme** (`LEVEL_THEME_WORKSHOP`, `world/level_workshop.[ch]`, `world/workshop.h`): five parts as shares of the level (`WORKSHOP_*_FROM_SHARE`): Loading Dock, Assembly Line Alley (belts both ways, rolling toys, presses), Pipe Loft (a climb of lifts and shelves, vents and valves), the **Paint and Packing Hall** (one flat hall `WORKSHOP_HALL_COLS` wide with a **gallery** above it reached by a ladder at each end: caged elves, presents and the Yo-Yo's gift box) and the **Boiler Hall Gantry** (the densest vents, catwalks, locomotives). **It ends at the standard pole, standing on the last belt** (the user, 2026-12-12: "just like the other stages that don't have a boss"; `has_goal` is false only in the village, which has the Cannon Tank): the belt runs on to `goal_col + 2`, so he can ride up to it, and the machinery winds down at the clear. The workshop has no snow (`Player.snowless`).
- **Things**: conveyor belts (`world/belt`, `game_belts`: carry him and everything on them; some stop with a shudder and take up the other way), moving catwalks and lifts (`world/mover`, named so because SDL owns `Platform`; a lift always has a shelf of presents at the top of its travel), steam vents with a visible cycle and a hiss before every burst (`world/steam`; some shut by a valve; a cuckoo clock beside some signals the burst), stamping presses in sequence (`world/press`: shudder, slam, rise), valves (`world/valve`: spun by the Yo-Yo, shutting their group's vents for `VALVE_SHUT_TIME`; only placed before the boiler hall's vents), and rolling toys dropped from toy-chute pipes (`world/roller`). A floor route always exists: a bot finishes every generated level at every difficulty.
- **Tin Soldier Trundlers** (`npc/trundler`: red or blue, march about their home, turn at ledges and walls, the belt's speed adds to theirs; flung by a blow, tipped by a somersault, which bounces him), **Jack-in-the-Box Jumpers** (`npc/jumper`: rattle 0.5 s, burst up on a spring; the spring shoves, only the head is struck) and **Choo-Choo Chuggers** (`npc/chugger`: tough, whistle 0.7 s and charge their rail; while one charges any part shoves him, while it stands only the cowcatcher spikes do; the roof and stack are the weak points, a blow on the body clanks). All three are painted per pixel, frozen by the Icy Sword like every creature, and thicken along the stage (`enemy_ramp`).
- **The Clockwork Yo-Yo** (`items/yoyo`, `game_yoyo`, `draw_yoyo`): a Fire Lantern-slot item (`FireLanternPickup.yoyo`, `Player.lantern_is_yoyo`, in `Carry`, put back where he fell): Shift, Ctrl or Alt **tap = throw it about four tiles out and snap it back**; **keep holding for `YOYO_SPIN_HOLD` (0.3 s) after the throw and it becomes a spin round him** that winds down after `YOYO_SPIN_MAX_TIME` (3 s) or when fire is released. No ammo, a short cooldown. It strikes everything a fist does (soldiers, jumpers, chuggers, rolling toys, penguins, snowballs, every older creature), turns valves, and opens elf cages. **It breaks presents** like the fist, the cane, the boomerang and the fireball (`game_yoyo.c` calls `player_break_tiles` on its blow's box; fixed 2026-12-12). **When it is not striking, it drops and winds back up on its string over and over** (`draw_yoyo.c`, purely visual and deterministic: `IDLE_RATE`, a 3 to 11 px drop under the hand, since the floor is about 12 px below it).
- **Second feedback round (2026-12-12)**: (1) **belts**: the tread and the chevrons now run the way the belt carries him (the picture ran against it; `draw_belts.c`); (2) **a struck creature never vanishes on screen**: soldiers, grunts, crushers, jack-in-the-boxes and locomotives are **thrown at the instant of the blow** (never after a pause: the first version made a stomped soldier or grunt, a knocked jack-in-the-box and a beaten locomotive lie there for 0.45-1 s first, which the user rejected: nowhere else in the game does a struck creature wait) on the penguin's arc through everything until they are off the screen (`npc/fling.[ch]`, `world/game_fling.[ch]`, `FLING_*` in `tuning.h`, the same numbers as the banished penguin); a stomped soldier or grunt is thrown on its back / flat and turns over in the first frames of the flight; a knocked jack-in-the-box flies away from the blow with its whole crate; a beaten locomotive tips as it flies (`test_fling.c` asserts each is in the air within three ticks); the snipers first kept their in-place crumble, but later the same day the user asked that **every struck enemy goes off screen spinning** ("the spring clown should go off screen spinning when hit. every enemy should"), so a struck sniper is now thrown away from the blow like the rest (`SNIPER_FLUNG`; the cookie-crack sound stays as the hit cue) and **every flung creature tumbles in quarter turns, `FLING_TUMBLE_RATE` 13 a second, the way a thrown penguin does** (`render/tumble.[ch]`: between `tumble_begin` and `tumble_end` `fill_square`/`fill_row` put every rectangle where the whole picture lands when turned about its middle; whole pixels, nothing resampled; a flung soldier, grunt, crusher, clown, locomotive or sniper is *not* given a lying-down or squashed pose on top: it flies in its normal thrown pose and only turns; the first pass also tipped them over, the user said it "has NOTHING to do with" the penguin's animation and I removed the tipping as my reading of why, not confirmed); (3) **steam** plumes are 8 tiles tall in the picture, spreading and swaying as they climb, dissolving through a 64-level ordered dither (a Bayer inside a Bayer: one 4x4 matrix showed as steps), with no flat top while the part that burns stays `STEAM_JET_ROWS` = 3: the grains thin out with the height, in colour too (white to blue-white), the head rises thin and the whole column fades at the end of the burst; (4) **ladders** are as wide as the forest's (`LADDER_SPRITE_W` 20 px, drawn with the overhang), the pipe ladder repainted for it; the unused rivet-plate sprites were deleted; (5) the Yo-Yo breaks presents; (6) it bobs when idle; (7) the pole at the end. **Third pass (same day):** the gallery's **ladders** could be climbed but not left (the step-off at the top only accepted a solid ledge, the gallery is a one-way shelf: `player_climb.c` now uses `tilemap_is_support`); **walking off a lift onto the shelf at the top of its travel dropped him through it** (a lift is never exactly level with its shelf, and the shelf held him only within 0.01 px: `game_movers.c` `step_onto_shelf`, `MOVER_STEP_OFF_SNAP_PX` 5 px, both ways tested at five lift heights); and the grey **sleigh-runner rail that rolled out of the last belt when he crossed the pole is removed** (the cheering elves in the windows stay).
- **Five caged elves** (`draw_elves`, the villagers' rules): any blow opens a workshop cage (the village's only the swirl); freeing all five rains coins (the game has no lives, the user's choice 2026-12-12: the same reward as the village) **and swings open the hidden loft's hatch**. The ending: the machinery winds down (`SOUND_WORKSHOP_WIND_DOWN`, and now **seen**: from the clear tick the belts' treads, the backdrop's gears and the garlands' chase slow to a standstill over `WORKSHOP_WIND_DOWN_SECONDS` 2.4 s and the lamps go out one by one: `presentation/wind_down.[ch]`), the freed elves cheer from four lit windows along the last belt (`draw_workshop_exit`; the sleigh-runner rail that used to roll off was removed on the user's word, 2026-12-12), then the fade.
- **The last stretch is a gauntlet** (the user, 2026-12-12: "too easy... add a bunch of those little soldiers there... different colors. and a train. and make it a conveyor belt going backwards really, really fast"; the count went 500, then "500 was a typo. I only wanted 50, but now I think I only really want 25", then "put them in random locations and walking either left or right at random"; `world/level_gauntlet.[ch]`): the final belt now runs **against him** at `BELT_FINAL_SPEED` 85 px/s (the other belts top out at 56; he runs at 100, so running on it gains only about 15 px/s and a jump gains the full pace while it lasts: hard, never impossible), and on it stand **`WORKSHOP_GAUNTLET_SOLDIERS` = 25 tin soldiers at random places** from 3 columns in to 3 short of the pole, **in six coats** (red, blue, green, gold, violet, orange: `TRUNDLER_COATS`; the soldiers along the rest of the level keep red and blue, `TRUNDLER_STREET_COATS`), each **marching left or right at random** about its place (the usual patrol), and **one train** (a Choo-Choo Chugger on a 12-column rail starting 6 columns in). Their patrol is not dragged by the belt (`Trundler.parade`: the street soldiers' patrols are, and left alone the parade would march off the belt's end into a heap before he came). `MAX_TRUNDLERS` rose from 96 to 160. Judgement calls: the belt speed (85) is my choice for "really, really fast"; one train; "25" taken as the final count.
- **Look**: three parallax layers (`backdrop_workshop.c`: windows, pipes, gauges and cogs, the shelves and presses of the near hall), brass, cherry red, teal and warm wood, amber lamp light, white steam; a front layer of sagging garlands with chasing bulbs and dust motes (`draw_workshop_front`). Music: `Clockwork Carol` (`music_workshop`, C major, music box and ticking woodblock) into `Boiler Room` (`music_boiler`, C minor, a driving industrial beat) `WORKSHOP_BOILER_MUSIC_LEAD_COLS` before the boiler hall (`game_boiler`). 41 new voices (35 first, six in the second round: warp enter and exit, a cog's clack, the tinsel's jingle, a gear notch, the loft hatch): every verb of belts, steam, cuckoo, presses, valves, movers, chutes, soldiers, jumpers, chuggers, the Yo-Yo (pickup, throw, spin, catch, hit), the cages and the elves.
- **The second round** (2026-12-12, the user: "you must build these concepts from the brief"; each is its own file pair, numbers in `tuning.h`, measured over 40 seeds x 3 difficulties in `test_workshop_level.c`):
  - **Toy-chute warps** (`world/warp`, `game_warps`, `draw_warps`, `fx_warps`, `sfx_warps`): teal tin pipes with a brass lip, two tiles wide and tall, written into the map as bricks (he can stand on them, creatures never stand in their way). **Down while standing in the middle of a pipe's top** drops him in; the one dithered fade (`housewalk.h` `Way.by_warp`, no new fade) puts him on top of the other pipe, 28-52 columns on, in a spray of `WARP_COINS` coins. Placed last, where nothing else stands: 1-3 ordinary pairs a level (0 of 120 levels have none), 2-4 warps counting the loft's secret chute (average 2.8). Pipes stand on plain floor, not on belts, and may be 28 or more columns long in a skip. **No separate coin-room scene**: the exit pipe sprays the coins (the user's lives were declined, so no 1-up room either).
  - **The hidden loft = the hidden side route** (`world/attic`, `game_attic`, `draw_attic`, `fx_attic`, `sfx_attic`): a boxed plank loft with a skylight, a lantern and three gift boxes hangs over the gallery's middle; a ladder stub climbs to a shut trap door. **Freeing the fifth elf swings the hatch open** (0.9 s) and the ladder goes through. **The Clockwork Yo-Yo's gift box stands in this loft** (the user, 2026-12-12: "put the yoyo inside the locked part, so that Bernie has to release all elves for the trap to open and allow Bernie through to pick up the yoyo"; `WORKSHOP_YOYO_ATTIC_COLS` 2 columns in from the hatch, on the loft's floor): it used to stand on the gallery, in the open. He lifts it by crouching in front of it like any item; with one elf still caged the hatch is a wall and the Yo-Yo cannot be had (`test_the_yo_yo_waits_in_the_loft_until_every_elf_is_free`). A flush brass **secret chute** in its floor drops him out of a pipe about 26 columns past the hall: 120 of 120 levels have the loft and its chute. (The loft is only 2 tiles tall, so the chute has no pipe.)
  - **Rotating gear platforms** (`MOVER_GEAR` in `world/mover`, `draw_movers`, `SOUND_GEAR_TICK`): a big brass-rimmed wheel on the wall with an arm to a 3-tile one-way plank circling its rim (`MOVER_GEAR_PERIOD` 11 s, radius 40 px), with a shelf of presents one hop above the top of the turn; the plank's low swing is one hop over the floor. In the loft and boiler hall, 0-7 a level (average 2.7).
  - **Wall gear teeth** (`world/cog`, `game_cogs`, `draw_wall_cogs`): a brass gear on the face of a wall (a step up of 2+ rows with 3 flat tiles before it) turning at `COG_SPIN`; **only the six teeth hurt** (the very boxes that are painted, and only on the open side): a shove like a penguin's, no damage. 0-5 a level (average 1.0). Mounted on a floor-step face, not a free-standing wall.
  - **The tangled tinsel ceiling** (`world/tinsel`, `game_tinsel`, `draw_tinsel`): curtains of foil hanging 9 tiles from the roof over plain floor; walking under is free, **a high jump tangles him: slowed like icing for `TINSEL_TANGLE_TIME` 1.5 s**. Never over a pit, ladder, shelf, press, valve or lift. 0-12 a level, 119 of 120 levels have one (average 5.6).
  - Not built (said plainly): lives (declined), a separate coin-room scene, shortcut shutters, a piston placement, foreground heat shimmer, and the spring toy-drum repaint (springs are not placed here). The art prompt pack's upper-left light lost to the project's upper-right rule (the user chose to keep it).
- Judgement calls to confirm: the Yo-Yo's "hold = spin" (a throw, then holding 0.3 s turns it into a spin); no lives, so a coin shower for the five elves; touching a chugger shoves him from any part while it charges; the hall as the "Paint and Packing" part; the workshop is snowless; the density numbers (measured over 40 seeds x 3 difficulties in `test_workshop_level.c`); light from the upper right, not the pack's upper left.

### The Ember Caverns, the Fire Lantern, bats and worms (stage 2, 2026-12-09)

`make stage STAGE=ember-caverns` plays it at once; from the map it opens when the Frozen Forest is cleared (past the finish pole of a
forest level there is the scary brown mouth of the cave: scenery only, `draw_cave_mouth.c`). **The end of a cave level is a big arched opening in the far wall behind the pole** (`draw_cave_exit.c`, 2026-12-10: "a little peek into the stage that's to come next"): through it you see Glimmer Lake's own sunny day (the lake's backdrop itself, clipped to the arch), flakes drifting in the light, snow drifted over the sill and fangs of rock round the top. A cave level is the same generator with
`LevelParams.theme = LEVEL_THEME_CAVE` (`level_cave.c`): the same flat runs and pits, no terraces, trees, canes or snowmen, and a roof of
`TILE_ROCK` (`CAVE_ROOF_ROWS`, unbreakable, never snowy) over all of it. **No snow in the cave or in the house**: `Player.snowless` (set
each tick by `game_update`) means no snow cycle can start, so Shift throws no snowball there.

- **Look:** brown and grey rock, cracks with a discreet lava glow, stalactites, a dark brown backdrop with a faint red haze (`sprite_cave_tiles.c`,
  `backdrop_cave.c`, `draw_tiles.c`).
- **Lava** (`game_lava.c`, `draw_lava.c`, `fx_lava.c`, `sfx_lava.c`): every pit is a lake of moving hot lava (surface `LAVA_SURFACE_Y`) with mild
  semi-transparent smoke. It is drawn *in front of* Bernie, so he sinks into it; the fall is exactly a forest pit's (countdown, respawn on firm
  ground, money kept, what was in his hand lost and put back where it was; **the Fire Lantern is put back on the nearest bank beside the pit he fell in**, `game_begin_lava_fall`, `ITEM_PIT_REACH_COLS`, so it is easy to pick up again). **An airborne somersault knocks a bat out** like it does every other enemy (`game_bats.c`: the spinning body, and the box under his feet while he falls). He drops in from above the screen after the countdown, **through the roof**
  (`Player.dropping_in`, `physics_move_dropping`: rock does not stop a body coming in from above, until he first lands). Splash of embers and `SOUND_LAVA_PLUNGE` on the fall, embers rising and
  a bubble now and then (`SOUND_LAVA_BUBBLE`) off a lake that is on screen.
  **There is way more of it** (cave pit weight 16..22 against the forest's 3..6, floors of only 4..10 columns between, and 5..8 of the wide fields), and a few **much wider lava fields**
  (`HAZARD_LAVA_FIELD`, `emit_lava_field` in `level_hazards.c`, cave only; `lava_field_*` / `lava_gap_*` in `LevelParams`): 9..28 columns of nothing but
  lava, crossed on **double** brick stones (`LAVA_STONE_COLS` = 2 wide, never a single) standing one row above the floor (`LAVA_STONE_RISE_ROWS`: clear of the lava, not half sunk in it), 2 to 3 (up to 4 at the top difficulty)
  empty columns apart, **never fewer than two** (`LAVA_GAP_FLOOR_COLS`; also from the bank to the first stone, and from the last stone to the far bank it is nothing or two or more, never one). No presents in a field any more (a present in a gap cut it into one-column gaps): the bricks are
  the only way across, and the test bot, which brakes in the air to land on a stone, crosses every one. **The lakes throw fire up** (`world/lava_spit.c`, `game_lava_spits.c`, `draw_lava_spits.c`):
  at random (`LAVA_SPIT_PERCENT_PER_TICK`, its own RNG stream, but **never two throws less than `LAVA_SPIT_MIN_GAP` = 1 s apart**, anywhere on screen, so there is always a window to cross) a lake on screen throws a blob of fire up at `LAVA_SPIT_SPEED_MIN..MAX` (an apex of
  about 40..100 px), which slows, turns and falls back; **touching one shoves him like any enemy** (it is a hazard: a fist or a fireball does not stop it).
  `SOUND_LAVA_SPIT` (a hot rising "fwoomp"), a puff of sparks at the lake, embers shed on the way.
- **The Fire Lantern** (`items/fire_lantern.c`, `items/fireball.c`, `player_lantern.c`, `game_fireball.c`): one lies on flat floor 10-30% into every cave level
  (`LANTERN_FIRST_SHARE`, `LANTERN_LAST_SHARE`). Ducking in front of it takes it into his one hand, swapping with a cane or the boomerang (a boomerang
  brought from the forest stays in his hand until he swaps). It is a brass lantern with glass sides and a real moving flame inside (a teardrop of fire that
  sways and breathes), hung from his fist while he holds it. **Shift, Ctrl and Alt all cast a fireball** from his fist (a punch's pose, nothing struck by the fist):
  `FIREBALL_SIZE` 6 (a snowball's), `FIREBALL_SPEED` 240 px/s, dead level, with a fire sheath, a glow and a long fire trail with embers. It goes on
  through enemies (knocking each out) and burns presents open, until it leaves the screen or meets something unbreakable (a flare). **Only one
  fireball may exist at a time.** The lantern is carried to the next stage like the boomerang (`Carry.has_lantern`) and a fall puts it back where it was.
- **Worms** replace the penguins in the cave (`Penguin.species`): the same placing, patrol, chase, strike, daze and banish, drawn as segmented
  worms that are **caterpillars** (`draw_worms.c`; a serpent design was tried on 2026-12-09 and dropped: the user preferred the caterpillar): fat round segments in near-black outlines, a pale ring across every other one and a tuft of bristles on the back of the others, a dark spot on their sides, a pair of little legs under each segment (lifted by the hump as it passes), a head with two feelers ending in pale bulbs, a scowling red eye with a glint and pale mandibles. They crawl like inchworms: a hump runs along the body with the distance walked, with their own cry (`SOUND_WORM_HIT`). **Their colour is random**, rolled once per worm: mostly
  green (`WORM_GREEN_PERCENT`, 65), the rest orange, purple, blue, pink or yellow (`npc/worm_colour.c`; the burrowing worms too).
- **Bats** (`npc/bat.c`, `game_bats.c`, `draw_bats.c`, redesigned 2026-12-09): small furry brown bats with big pink-lined ears, a pale chest and muzzle, ember
  eyes and wings of plum membrane on a bony arm with three fingers. **Asleep they are sunk head-down in the roof so only their ears show below the rock**
  (an ear flicks now and then; `BAT_ROOST_INSET_PX`). They wake by the snowman's rules (`npc/wake.c`: its own distance, some never wake, late risers by touch or by
  a timer, **a late riser's timer is 5 s: `BAT_LATE_DELAY`, the snowmen's is still 10**); waking, the ears flick and the eyes ignite, then the bat pushes out of the
  rock, turns over, unwraps and drops. Awake: they flutter in a loop, dive in a curve at where he stands, sweep past, flap
  back up, circle, and dive again. A touch shoves him like a penguin; a punch, the boomerang or a fireball knocks the bat out of the screen **for good**.
  Sounds: wake, screech, wing flaps, "eek" when hit.
- **Worms in the floor** (`npc/burrower.c`, `game_burrowers.c`): spots on flat floor. Each time he walks into one's reach it rolls
  `BURROWER_AMBUSH_PERCENT` (10): on a hit the soil trembles, the upper body of a worm bursts out (`BURROWER_RISE_PX`), snaps at him (a shove) and
  goes back in; a blow while it is out makes it recoil. It is armed again once he has walked out of its reach.

### Glimmer Lake, the Icy Sword, gulls and sealions (stage 3, 2026-12-09; revised 2026-12-10)

`make stage STAGE=glimmer-lake` plays it at once; from the map it opens when Ember Caverns is cleared. A lake level is the same generator with
`LevelParams.theme = LEVEL_THEME_LAKE` (`level_lake.c`): **100% of the ground is one flat frozen lake** (`TILE_ICE`, from the spawn to the plane, no steps, no blocks, no rocks standing on it),
**no pits** (`TILE_THIN_ICE` and holes of water instead), no trees and no snowmen. A sunny day painted in **the Frozen Forest's own style** (2026-12-10, the user: "100% consistent design, no exceptions"):
the same seven layers as the forest's night backdrop built from the same painters (`backdrop_parts.c`: sky, orb, clouds, mountains, mist, pine ridges) in a day palette, **the forest's real pine sprites**
(`tree_paint`, with a little more snow) on both ridges, a few yetis walking far off (`backdrop_lake.c`), and **a snowstorm** (`Fx.storm`: `FLAKE_STORM_GAIN` = 6 times the calm flakes, `FLAKE_STORM_WIND` blown
7 times harder; it builds up over about 2 s on a lake level, a calm sky elsewhere, `fx_set_storm`).

- **Slippery ice** (`Player.on_ice`, `ICE_*` in `tuning.h`): the whole floor slides, and **very** much (2026-12-10, "make the ground even more slippery"): his run speeds up slowly (`ICE_GROUND_ACCEL` 45, about 2 s to full
  speed), when he lets go he keeps sliding for a long way (`ICE_GROUND_FRICTION` 14: some 350 px from a full run), and turning round brakes him slowly too (`ICE_TURN_DECEL` 45).
- **Floating stones and presents** (`world/level_floaters.c`): the only things in a lake level that are not flat ice; they hang over it in clusters and cover at most `LAKE_FLOATER_MAX_PERCENT` = 35% of the columns (about 30% in
  practice). A cluster is a staircase of slabs, **always starting at the first tier and at most one tier (`LAKE_TIER_ROWS` = 2 tiles) above the slab beside it**, up to tier 4 (2026-12-10: "stones too high are fine, but there must be stones at lower
  levels first so Bernie can go up"); tier 2 is a two-row "big rock" where a sealion may sleep; or a row hung overhead with a present or two to bump. Presents never sit at the ends of a slab. Not slippery.
- **Thin ice** (`world/thin_ice.c`, `game_thin_ice.c`, `draw_thin_cracks.c`, `fx_thin_ice.c`, `sfx_ice.c`): **about half the ground** (`LAKE_THIN_SHARE_PERCENT` 50, measured 49-54%; "way more parts of the ground cracking, 50%", 2026-12-10) is cracking ice, in fields of 3-6 patches (`LAKE_THIN_PATCHES_*`) each `LAKE_THIN_PATCH_COLS` = 4 wide with `LAKE_THIN_RIB_COLS` = 2 columns of ice that holds between them, and a little plain ice between fields (`flat_min/max_cols`). Each patch **breaks `THIN_ICE_BREAK_SECONDS` = 5 s after the first
  step** on it (his, or a sealion's); the ribs keep a broken field crossable (each hole is a jump he can make). Judgement call: a hole is never wider than a jump, so lingering costs him, crossing at once does not. **It is the very same ice as the rest** (no different colour): cracks spread out across it from the step, more and more of them, jagged and branching, with chips flying and a ringing "tik-krrk"
  at each stage (`THIN_ICE_CRACK_STAGES` 6), until the tiles go and a hole opens to the water. A patch that breaks behind him is harmless; patches are jumpable.
- **Water** (`game_water.c`, `draw_water.c`, `fx_water.c`): in a hole the water slops at `WATER_SURFACE_Y` with waves, foam and bobbing ice chunks, drawn *in front of* Bernie. Falling in is a pit fall exactly
  (countdown, respawn on firm ground, money kept, what was in his hand put back, see "Items he loses").
- **Gulls** (`npc/gull.c`, `game_gulls.c`, `draw_gulls.c`): evil seagulls redesigned 2026-12-10 at 1.5 times the size: white, a grey mantle, long slender crooked wings with black tips and a white mirror, a hooked yellow beak, a red scowling eye; they cruise at height, notice him (`GULL_NOTICE_RANGE`), stalk, dive at where he stands, peck
  (a shove) and climb away. A punch, the boomerang or a fireball knocks one out of the screen for good.
- **Sealions** (`npc/sealion.c`, `game_sealions.c`, `draw_sealions.c`, `fx_sealions.c`, `sfx_sealions.c`): redesigned 2026-12-10 ("WAY better") as a real sea lion: a sleek wet dark brown-grey coat with a gleam along the back, a long spindle of a body, a slender
  neck held up in an arc, a small head with a long muzzle and a brow bump, a curled ear flap, long whiskers, broad paddle flippers, propped up on its front flippers when it charges; red-eyed and fanged. **Many sleep on the floating big rocks** (`SEALION_ROCK_PERCENT` 55, it was 40), snoring; they wake by the snowman's rules (`npc/wake.c`), roar and **charge**; a blow sets one back and stuns it for a moment,
  but **it never goes away for good**. **Under 10% of the cracking patches one lurks** (`SEALION_AMBUSH_PERCENT` 10, it was 45 and then 20: "way too many sealions jumping out"; the rest of the cracking ice is plain, and sealions on the surface are fine): when he is over the patch the ice swells and creaks (`SEALION_WARN_TIME`),
  a dark shape slides about under it, then it **breaks through in a burst of ice shards and spray** (`SEALION_EVENT_BURST`) and comes at him (the breach shoves him). One that falls in the water lurks again and comes up again after `SEALION_RETURN_TIME`.
- **Penguins** (2026-12-10): the Frozen Forest's very own penguins walk the ice, at half the density there (`LAKE_PENGUIN_GAP_PERCENT` 200).
- **The Icy Sword** (`items/icy_sword.c`, `game_icy_sword.c`, `sprite_icy_sword.c`, `draw_icy_plasma.c`): one lies on open ice 10-30% into each lake level. A blade of ice with a lit fuller, a swept crossguard, a wrapped
  hilt and a glowing gem, wrapped in a faint blue glow, with only a few sparks of plasma playing round it. It is a cane that **never wears** (`ICY_SWORD_HITS`) and cannot be thrown; a swing still smashes presents, and
  **what it hits freezes for `FREEZE_SECONDS` = 5 s**: penguins, worms, bats, gulls, sealions and the worms in the floor stand harmless where they are (a sealion in the air still falls) until it thaws; a blow breaks the ice at once.
  **It is the creature itself that goes ice** (2026-12-10, "I don't want a giant ice cube round it"; `render/frost.c`): its own pixels turn light blue keeping their shading (deep blue outline, white where it was light), white snow settles on it, a glossy sheen runs across it in slanting streaks and a gleam
  sweeps over it now and then, with a few twinkling glints and frost dust at its feet (`draw_frozen.c`); in the thaw the frost gives way pixel by pixel and drops of water run off. The penguins have frozen twin sprites in the atlas. `Carry` takes the sword to the next stage like the cane.
- **The red biplane** (2026-12-10; `sprite_biplane.c`, `draw_biplane.c`): where the other stages have the goal pole, the lake ends at **a red biplane facing right**. Redesigned the same day after the user's reference (see "Aurora Ridge"): a round gold cowling with a red band and cream studs, a long red body with light streaks that narrows to the tail, two gold wings on slanted red struts, an open cockpit (empty here), a striped tail fin and one big wheel on a leg.
  Reaching it ends the stage as the pole does (the tail is the goal line); its **propeller is running from the first** (the user, 2026-12-10: "as if it is ready to take off"; the idle blade is gone), a **faint white smoke** streams from its tail tip while it stands on the ice (`fx_plane.c`, only while it is near the screen; the same smoke as the plane in the sky, blown back a little harder by the propeller: `PLANE_PARKED_WASH`), and it is **the same aeroplane as the one Bernie flies**: the same sprite, wheel hub and cowl gleam (`draw_plane_trim.c`, shared), its middle fixed by `plane_parked_middle` (`PLANE_PARKED_MIDDLE_DX/DY`, checked against the sprite's constants by `tests/sdl`). Judgement call: the plane is only the goal, it does not fly off. (The user asked for the new design for the plane Bernie flies; replacing the lake's parked one with it too keeps them one plane: confirm.)
- **The plane takes off with him, into Aurora Ridge** (2026-12-10, the user: "yea do that", about the lake's plane flying him "straight into the sky stage"; `world/game_takeoff.[ch]`, `housewalk.c` `k_flights`): touching the plane still wins the lake (and the fanfare and fireworks play), but he no longer cheers: **he hops over an arc into the cockpit** (`TAKEOFF_BOARD_SECONDS` 0.45 s, `TAKEOFF_HOP_PX` 20), **the plane runs along the ice** with the engine wide open (`TAKEOFF_ROLL_ACCEL`), **the wheels leave it** after `TAKEOFF_LIFT_SECONDS` 0.8 s and it **climbs with its nose up** (`TAKEOFF_CLIMB_ACCEL`, `TAKEOFF_NOSE_STEPS`), the camera going with it, and at `TAKEOFF_LEAVE_SECONDS` 1.8 s the game's one dithered fade carries him into `aurora-ridge` (the plane still flying on as the screen goes dark: `HouseWalk.by_air`), with his money and what he holds. It is the same plane as the one he flies there: the sprite, propeller, smoke, scarf wind and engine sound are the flying stage's own, so the engine catches once when he touches it and runs on into the sky. To give it ice to run on the lake's plane stands `LAKE_RUNWAY_COLS` = 14 tiles further from the end of the level than a pole would (`levelgen.c`; a lake is 14 tiles shorter to play, its stones, gulls and sealions end before the plane as before). The lake counts as cleared the moment he takes off (`main.c`: the stage he leaves from is saved when the one he ended in is another), whatever he does in the sky; with nobody to carry him (a game with no walk) the stage ends as any stage does. Only a lake stage does this (`k_flights` is the table to add a row to for another). `make stage STAGE=glimmer-lake` flies on into the sky too.
- **Items he loses** (2026-12-10, the user's rule for EVERY item): what he held when he fell into a pit, the lava or the water (the Icy Sword, a candy cane with the wear it had, the Fire Lantern, the golden boomerang) is put back on **the nearest free floor to where he fell** (within `ITEM_PIT_REACH_COLS`, on ice too), not where it first appeared; with no floor in reach the lantern and boomerang go back where they were taken from, a cane at the level's start. This replaced "a worn cane is lost for good" in the forest.
- **Music:** `Glimmer`, the fifth soundtrack (see "The soundtrack").

Judgement calls (the user has not confirmed them): the storm is a dense, wind-slanted snowfall under a sunny sky; freezing works on every enemy; the Icy Sword is a cane variant; a sealion's ambush breach shoves him rather than
killing him; no scenery for the way into the lake was drawn (the map is the only way: nothing marks the end of the cave).

### Aurora Ridge: Bernie flies the red biplane (stage 4, mechanics 2026-12-10)

The user: "let's change the order a bit. Blizzard Pass will come later. the immediate next stage ... will be called Aurora Ridge. in this stage, Bernie will be flying an airplane (the same one he found at the end of the lake) ... the game plays in a side platformer view ... the game still flows left-to-right, Bernie has the same size he has today, but he is inside of the plane with only his head sticking out ... the biplane is flying high up in the sky, and can go up, down, forwards, and backwards. the sky is sunny blue, and with occasional clouds. nice and mild aurora borealis too ... let's first get these mechanics down, then we'll work out the rest (enemies, etc)". Key `aurora-ridge`, `make stage STAGE=aurora-ridge`; it is stage 4 on the map (Gingerbread Village moved to 5, Blizzard Pass to 7). **Only the flying is built: no enemies, weapons or pickups yet.**

- **A new theme and rule.** `LEVEL_THEME_SKY` is an empty level (`world/level_sky.c`: no tiles, `SKY_LENGTH_COLS` = 1000 columns wide, the plane's start, a goal column `SKY_GOAL_FROM_END_COLS` from the end). `game_flying` (`world/game_flight.c`) hands the whole tick to the flight rule; Bernie's body is **seated at the cockpit neck every tick** so his animation, scarf, tuft and fireworks follow the plane with no special cases, and he is `snowless` (Shift throws nothing; fire, snow and punch do nothing yet).
- **Flight** (`world/plane.c`, knobs `PLANE_*` in `tuning.h`): **an aeroplane never flies backwards or stops** (the user, 2026-12-10, correcting the first build: "airplanes dont fly backwards... pressing the LEFT key should NOT move the plane backwards, it should just move the sprite towards the left edge of the screen, but the rest of the scene continues to move forward, albeit much slower"). It always flies forward at `Plane.speed` and the scene scrolls by at that speed (`Plane.scroll`, which the camera shows; the camera no longer follows the sprite): `PLANE_CRUISE_SPEED` 120 px/s with nothing pressed, Right `PLANE_FORWARD_SPEED` 180, Left `PLANE_SLOW_SPEED` 60 (half the pace, still forwards), easing between them (`PLANE_THROTTLE_ACCEL`). On top of that the sprite **slides across the screen**: Right to the right edge (`PLANE_SLIDE_RIGHT_SPEED` 74), Left to the left edge (`PLANE_SLIDE_LEFT_SPEED` 46, deliberately less than the slow flow less the weave, so the sprite never moves backwards past the scenery), with a little inertia, and it **stays where it is left** (it does not drift back). Up/Down climb and dive as before (`PLANE_CLIMB_SPEED` 88, `PLANE_DIVE_SPEED` 104 px/s); the plane always faces right. Fences: the screen's top and bottom (`PLANE_MIN_Y`..`PLANE_MAX_Y`) and its left and right (`PLANE_EDGE_MARGIN`, `PLANE_SCREEN_RIGHT_MARGIN`); at the end of the sky the scene stops and the plane flies on to the last screen's right margin. The **smoke** is left where it was made, so on the screen it flows left at the scene's speed: slowly with Left held, faster with no key, fastest at full throttle (`test_fx.c`).
- **Never static** (the user, mid-turn): with no input the plane floats about on its own, two sines per axis with periods that never repeat (`PLANE_DRIFT_SPEED_X/Y` 10/14 px/s), added to its position.
- **The nose follows the motion** (the user: "when it goes down, the biplane rotates slightly clockwise ... when it goes up, it slightly rotates counter-clockwise", "nicely animated transitions"): a lightly underdamped **spring** (`PLANE_PITCH_STIFFNESS`, `PLANE_PITCH_DAMPING`) chases a target tilt from the vertical speed (up to `PLANE_PITCH_STEPS` = 4 steps of `PLANE_PITCH_STEP_DEGREES` = 3 deg = 12 deg), so it eases in, overshoots a hair and settles; **nine pre-rendered sprites** (`SPRITE_BIPLANE_0..8`, each painted from the shapes sampled through the turn, so a tilted plane is as clean as a level one). The head, tuft, propeller, wheel hub and exhaust are put where the same turn puts them (`plane_turn`).
- **The plane** (`sprite_biplane.c`, `draw_flight.c`): the user's reference, mirrored to face right, **red where it was blue**, sized to Bernie (only his 14 px head comes out of the 18 px cockpit; the wing is 16 px over it). Alive: the engine shudders a pixel (more under power, `flight_shudder`), the propeller is a blur disc, the wheel hub spins faster with the throttle, a **faint white smoke** streams out of the tail tip (the user, 2026-12-10: "a faint but visible white smoke comes out of the back of the biplane"; `PARTICLE_CONTRAIL`, `fx_plane.c`: a puff every `PLANE_SMOKE_TICKS`, 7 to 9 px across, `CONTRAIL_ALPHA` 150 of 255 thinning in four steps over about 1.3 s, left behind where it was made so a fast plane draws a long ribbon; it replaced the old short exhaust puffs under the cowling), thin **wind streaks** slide past when it flies fast (`draw_wind_streaks.c`), and **Bernie's scarf blows straight back** (`fx_plane_wind`: `PLANE_SCARF_WIND` + more at full throttle + gusts; tail-first it eases but never goes over his head).
- **The sky** (`backdrop_sky.c`, built from the same painters as the forest's and the lake's): sunny blue, a sun with a halo, high clouds drifting, **a sea of cloud far below with the ridge's snowy peaks poking out of it**, and **a mild aurora** (the forest's curtains moved into `backdrop_aurora.c`, byte-identical, drawn at about a third of the forest's strength). No snow here.
- **Clouds in front of the plane** (2026-12-10, the user: "make it so that some cloud pass by layered in front of the plane"; `SkyBackdrop.front`, `backdrop_sky_draw_front`, drawn last in `render_flight`, after the plane, Bernie and the particles; `backdrop_build_clouds_sized` is the shared cloud painter at 170% size): three big, mostly solid clouds a strip, in the band the plane flies in, moving faster than every layer behind (`FRONT_SPEED_PERCENT` 175 of the camera, plus `FRONT_DRIFT` 36 px/s so they still pass while it hovers). One crossing the plane hides part of it for a moment and it shows faintly through. Judgement call: they are a little see-through, not opaque, so Bernie never vanishes.
- **The plane's art, second pass** (2026-12-10, "the airplane looks great, but let's see how you can improve it more"): wing ribs, aileron hinge lines and red tip caps, a cream roundel with a red heart, a headrest behind the cockpit, cowl vents, a bigger spinner, a bigger windscreen with a reflection, a denser propeller disc, and a gleam that slides over the cowling every 2.6 s (`draw_cowl_gleam`).
- **The propeller, third pass** (2026-12-10, "the propeller can be substantially improved. it also stays flat while the biplane's angle changes"; `draw_propeller.c`, shared by both planes): the disc **now turns with the plane's tilt** (`plane_turn` with the sprite's own step: nose down leans its top forward, nose up leans it back; level for the lake's parked plane, whose propeller now always runs), and it is a proper blur: a translucent dithered veil dense by the hub and thinning to yellow tips, a bright rim, the red spinner showing through the middle, and one crisp blade that seems to swing through the blur (the wagon-wheel look, `propeller_blade_reach`). There is no idle blade any more: both planes' propellers run. `tests/sdl/test_draw.c` measures the lean (about -0.10 of its height nose up, +0.10 nose down, mirror images).
- **The finish** (`draw_sky_gate.c`): the pole's place is a gate in the open sky, a shimmering column of gold light the height of the screen between two chequered caps, with gold sparkles (`fx_goal.c`). Flying through it starts the stage-clear (`game_finish_stage`): the fanfare and fireworks, his hands come off the stick (input is ignored) and the plane flies on to the right out of the picture.
- **Sound** (net new, as every stage): `SOUND_PLANE_ENGINE` (a loop, 75 Hz drone chopped 25 times a second by the cylinders; **pitch and loudness follow the throttle**), `SOUND_PLANE_WIND` (a loop; louder with speed and in a dive), `SOUND_PLANE_START` (the engine catching as the stage begins), `SOUND_PLANE_CLIMB` (the note sweeps up as the nose lifts), `SOUND_PLANE_DIVE` (a falling whistle), `SOUND_PLANE_BACKFIRE` (a pop and crackles when full throttle is let go); `sfx_plane.c` (a direction's sound does not repeat within `SFX_PLANE_GAP_TICKS`). `AUDIO_MAX_LOOPS` is now 3, and `audio_silence_loops` really silences every loop on pause and leaving (the old call named a sound that is no loop and did nothing).
- **Music** (net new): **Afterburner** (`music_sky.c`, track `SKY`), upbeat rock with a Top Gun feel, an original tune in E minor, 16 bars at 140 BPM = 27.4 s: two overdriven guitars double-tracked left and right (`kit_guitar_tone`: sawtooth power chords through a clipper), palm-muted eighths opening into ringing chords in the chorus, a picked bass, a soaring lead synth, a kick and snare backbeat with running hats, crashes on the section downbeats and a tom fill, a pad underneath; Em Em C D | Em Em C D | C G D Em | C G D D and round again.

Judgement calls (the user has not confirmed them): the lake's plane flies him straight into the sky (the lake is saved as cleared at take-off; back on the map he stands at the lake's node, not at Aurora Ridge's; the lake's plane stands 14 tiles earlier for the runway; the hop, the roll and the 1.8 s are my numbers); Left throttles back and slides the sprite left rather than flying backwards (the user's correction), and the sprite stays where it is slid to; the speeds (120 cruise, 180 full, 60 slow) and the slide speeds (74 right, 46 left: slow, because the sprite must never move backwards past the scenery); the jump keys do nothing in the sky (Up is the climb key, and it is also a jump key elsewhere); the gate's look; Aurora Ridge is stage 4, Gingerbread Village 5 and Blizzard Pass 7; the lake's parked plane now has the new design; the idle drift (about 10 and 14 px/s) and the 12 degrees of tilt; the aurora's strength. Not heard by Claude: the engine, wind and music were checked numerically (levels, seams, pitch classes, beats), never by ear.

#### Evil birds, being thrown out of the sky, and the witch (Aurora Ridge, 2026-12-11)

The user: "let's add evil birds of varying sizes and colors... birds are pretty much just flying by, but they attack the biplane if it gets too close. being hit by a bird throws the biplane off screen (same animation as enemies when hit), but it then comes back into scene from the left (blinking like when Bernie respawns). also add a witch flying on her broom at the very end. she passes by, gives her evil laugh, and flies off, not attacking Bernie." Then, after the first pictures: "bird are cool in concept, but are missing some details, look unfinished. also, some are just way too big relative to the plane" and "polish them up, give them some dimension so they dont look so flat... an overall aesthetic pass".

- **The birds** (`npc/bird.[ch]`, `world/game_birds.[ch]`, `render/draw_birds.[ch]`, placed by `level_sky.c` from their own RNG stream, `birds_place`): about 38 a sky (`BIRD_GAP_MIN_COLS` 26 .. `MAX` 52 tiles apart, a gang of 2 or 3 one time in five, thickening to +50% at the end like every enemy: `enemy_ramp.h`). Each is rolled once at its making: a **size** (`BIRD_SIZE_MIN` 0.8 .. `MAX` 1.5, squared so small ones are common; the biggest is about a third of the plane's length), one of **eight plumages** (raven, crimson, emerald, violet, amber with a white head, cobalt, bone with a red beak, ember), a pace, which way it flies (`BIRD_TOWARD_PERCENT` 62 at the plane's face) and whether it is **the vicious kind** (`BIRD_ATTACK_PERCENT` 40: "pretty much just flying by"). A bird waits as a place in the sky until the screen reaches it, then comes in at the right edge. Only a vicious one that has not yet had its go and is within `BIRD_NOTICE_RANGE` 140 of a plane that can be hurt notices it: it **hangs there, wings flared, screaming** for `BIRD_WARN_TIME` 0.5 s, then **lunges** (`BIRD_LUNGE_SPEED` 215, turning no faster than `BIRD_LUNGE_TURN` 120 degrees a second, for at most `BIRD_LUNGE_TIME` 0.85 s) with its wings folded and talons out, and flies on for good. The hit box follows the size (`BIRD_WIDTH` x `BIRD_HEIGHT`). Painted per pixel from shapes (`render/shape_canvas.[ch]`: the same ink-the-whole-and-between-parts rule as the plane's sprites, plus a rim of light on the top edges): a raptor's hooked beak with nostril and lit ridge, a scowling brow over a glowing red eye with a glint, a spiked crest, a ruff, a scalloped breast shaded top to bottom in warm light and indigo shadow, a feathered thigh, talons, a barred pale-edged fan tail and wings of seven fingered feathers whose upper side is lit and lower side shaded, with coverts, quills and dark pale-edged tips; the far wing is darker. Drawn in front of the plane.
- **Thrown out of the sky** (`world/plane.c`: `PlaneState` FLYING / KNOCKED / AWAY / RETURNING): **any bird that touches the plane** (`plane_rect`) throws it up and to the left (`PLANE_KNOCK_SPEED_X` 250, `_Y` -150, `PLANE_KNOCK_SPIN` 540 degrees a second: the same arc and spin as a struck gull), tumbling (`render/draw_plane_tumble.c`: the same shapes as the nine tilts sampled at the tumble's angle; Bernie's head turns with it), the engine dead and trailing black smoke; once it is off the screen (or after `PLANE_KNOCK_MAX_SECONDS` 1.6) it waits out of sight `PLANE_AWAY_SECONDS` 0.7, then **glides back in from the left edge** at the height it was hit (`PLANE_RETURN_SECONDS` 0.9, up and down are his from the first tick), **blinking** with Bernie's respawn flicker for `PLANE_INVULNERABLE_TIME` 2.5 s, during which no bird can hurt it or take it for prey. The scene keeps flowing the whole time and the gate still works (a bird can never spoil a win). Measured on the bot test: a plane that never moves is thrown about 18 times in a whole sky, one that dodges naively about 10; the sky is always finished.
- **The witch** (`npc/witch.[ch]`, `world/game_witch.[ch]`, `render/draw_witch.[ch]`): when the screen's right edge comes `WITCH_LEAD_PX` 560 (about five seconds) before the gate she sets off, once, on a script in the **screen's own coordinates** (the same whatever the throttle): in from beyond the right edge, small and far, swooping down towards the camera, **a loop-the-loop right in front of the plane** as she cackles, and away up and out at the left (`WITCH_SECONDS` 6.4, size `WITCH_SCALE_FAR` 0.62 .. `NEAR` 1.55). She never touches the plane (no hit box). Painted per pixel at any size and any turn (and, after the user's "don't want the witch looking so flat... add dimension, details, make it scarier but not messy", 2026-12-11, **lit like the birds**: the same warm-light/indigo-shadow tone ramp, `render/shape_tone`, with the light fixed on the screen so it stays above her through the loop-the-loop): a straw-bristled broom with a round wooden handle, knots and a double red twine binding, a purple robe with folds, a leather belt and a gold buckle under a tattered black-violet cape with a blood-red lining on its lower edges and a high pointed collar, striped stockings and curled buckled boots, a head 20% bigger than before (`HEAD_SCALE`) so the face reads: a heavy scowling brow, a glowing yellow slit-pupilled eye burning in a dark socket with a halo, a long hooked nose with a wart, a gaunt cheek, a pointed ear, a long up-curled chin, and a wide jagged grin with fangs, one missing tooth, a tongue and dark lips that opens with the laugh; claws with dark nails round the broom; wavy streaming orange hair, darker at the roots; a tall bent hat with a curled ragged brim that shades her brow, a wine band, a gold buckle and three stars. The head now tips back at most about 32 degrees in a full "ha" (it was 48 and turned the face to the sky). `tools/witch_shots.h` has a face close-up (`131b_witch_face`: calm, mid-laugh, full ha). While she laughs (`WITCH_LAUGH_FROM` 0.26 of the pass, `WITCH_LAUGH_SECONDS` 2.7) her head is thrown back and her shoulders heave with every "ha" (`WITCH_HA_HZ` 5.2, about seven of them), each with a burst of green, pink and violet sparks at her head; a trail of sparks and embers streams from her bristles. She is drawn last of all, over the clouds too.
- **Sounds** (net new, each verb its own): `SOUND_BIRD_CAW` (the scream at the notice: two falling syllables), `SOUND_BIRD_FLAP` (a wing beat), `SOUND_BIRD_LUNGE` (a falling shriek), `SOUND_BIRD_BUMP` (the thump and squawk of the hit), all pitched down for a bigger bird; `SOUND_PLANE_CRASH` (the plane struck: crunch, sputter, falling whine); `SOUND_WITCH_WHOOSH` (her coming in, and a deeper one passing close) and `SOUND_WITCH_LAUGH` (a wail, seven "ha"s and a rising screech, as long as her laugh). The engine and wind fall silent while the plane is thrown and away, and the engine catches again (`SOUND_PLANE_START`) as it glides back in. Heard by Claude: never; checked numerically (pitch contours, levels, no clicks).
- Judgement calls to confirm: any bird touching the plane hurts it, not only one lunging; the plane is always thrown up and to the left; 40% of the birds are the vicious kind; the witch is a pure cameo with a script in screen space and no hit box; her trigger at 560 px before the gate; `FX_MAX_PARTICLES` raised from 160 to 256; the restart sound on the plane's return reuses `SOUND_PLANE_START`. Least sure of: the birds' wings at game scale (they read as fans of feathers, a little like capes when raised), the witch's face at her smallest, and how hard the sky is to fly untouched.


### Gold coins and money

Every present Bernie breaks (a punch, a head bump, a sword, a thrown snowball
or cane, the boomerang, a somersault landing) throws out a random number of
**gold coins, 0 to 5** (`COIN_MAX_PER_PRESENT`, uniform), `coins.[ch]`.

- **Burst:** like the present's debris they explode out of it in a fan, up and to
  the sides (`COIN_POP_SPEED_*`, `COIN_FAN_DEGREES`), never straight down, rising
  about 60 px before they fall under the world's gravity.
- **Bounce:** they land on any solid thing (ground, platform, brick) and bounce
  a couple of times (`COIN_BOUNCE` 0.55 of the landing speed: 2 to 4 bounces,
  each lower, skidding a little sideways) before lying still. Walls bounce them
  back; a coin that falls out of the world is forgotten.
- **Stay:** they lie there `COIN_STAY_TIME` (10 s) and then **blink**, faster and
  faster (6 to 14 times a second, `COIN_BLINK_TIME` 2.5 s), and are gone. **From
  the moment they land until they vanish or are taken they keep spinning**
  (`COIN_SPIN_REST`).
- **Size:** the box is `COIN_SIZE` = 11 px, half of Bernie's 22.
- **Taking:** he only has to walk (or run, or duck, or jump) into one; it counts
  `COIN_VALUE` ($1) toward his money straight away, whatever he is doing and
  whatever he holds. Not within `COIN_PICKUP_DELAY` (0.35 s) of leaving the
  present, so the burst is seen. Money is kept through falls into pits and from
  level to level (and, with the map, from stage to stage and back: see "What he carries" below); the coins are not (a new level starts with none; a fall does
  not touch them).
- **The counter:** `$ <amount>`, top-right of the screen, in the same 5x7
  arcade digits as the countdown, at their native size (`HUD_SCALE` 1: 7 px
  tall, half what it first was), swelling by half again (`HUD_SWELL` 1.5, so each
  bitmap pixel is 1 or 2 px wide in turn) for a moment as each coin lands, the
  swell kept in proportion to the smaller size (`hud.[ch]` is its layout, shared with `fx_coins.c`).
  It reads the money the coins have *delivered*: a coin taken bursts into
  sparkles and **flies, spinning, in an arc up to the counter** with a gold
  streak behind it, and only when it lands does the number tick up, the
  counter swelling and flashing white for a moment with glints orbiting
  the `$` (`MoneyFlyer`, `fx_flyer_position`; presentation only: the real
  `Game.money` is counted at once).
- **Look:** `sprite_coin.c: paint_coin`, 16 frames of a real little cylinder turning
  about its upright axis: a bevelled face lit from the top left with an embossed
  slot that narrows as it turns, a milled rim (light and dark rows) showing its
  thickness, a thin edge-on frame, its back, a diagonal glint sweeping the
  face, a four-point twinkle each time it comes round (`draw_coins` in
  `draw_coins.c`), a warm glow, and a shadow on whatever it will land on that
  shrinks and fades with its height (so each bounce reads as depth). In the
  air they trail glitter; each bounce kicks up a glint and a puff; one that
  times out goes with a little pop. `make shots` writes `76_coin_sheet.bmp`
  (every frame), `76_coins_*` (the burst) and `77_flight_*` (flying to the counter).
- **Sound:** each coin taken makes a "bling" like Sonic's rings (`SOUND_COIN`):
  a G6 note, then a fifth higher (D7) that rings on, with a detuned twin that
  shimmers and a quick tinkle two octaves up (0.42 s). Heard in alternate
  ears, left, right, left, as the rings are, so a handful sounds like a handful.
- **In the code:** `debris_burst_tile` also writes where a present broke into a
  small log (`debris_take_present_breaks`), which `game_update` empties each tick
  into `coins_burst`; no breaker needs to know about coins.

**What he carries** (2026-12-07, "do not reset Bernie's money or items he's carrying upon navigating through the map"): money, the cane in his hand
(with its hits left) and the golden boomerang go with him from stage to stage, back to the map and into the next stage or the same one again (also through the
pause menu's MAP), and from level to level in the endless run (`carry.[ch]`: `carry_of` reads it from a game, `carry_apply` gives it to the next; `main.c` keeps one
`Carry` for the map session). Position, timers, snowballs and canes in flight, coins on the ground and the level's own canes stay behind; a cane already thrown is gone; a boomerang in
the air comes back to his hand. The golden boomerang is one item: while it is his, the new level's own is not standing (it is again if he loses his in a pit). A pit still
costs him the cane or the boomerang, not the money. It lives for the session only (not in the save file); MAIN MENU then START starts empty-handed.

### Evil penguins

`penguin.[ch]`, with the shove in `game_penguins.c` and the hits in `game_penguins.c`/`player_punch.c`.

- **The crowd thickens as the stage goes on** (the user, 2026-12-09: "the game starts with the current quantity, and the quantity linearly
  increases to 50% more enemies as the player reaches the end of the stage"): the gap between one enemy and the next is divided by
  `1 + ENEMY_END_GAIN * progress` (`npc/enemy_ramp.c`), progress being 0 where they begin and 1 at the end of their stretch, so the density is
  today's at the start, 25% up half way and 50% up at the end, in a straight line. Penguins and worms, bats and floor worms place themselves
  by it; **the snowmen do not** (my reading: they were left out of the doubling and "the number is good"; one line each to include them).
- **Where:** scattered over flat open ground every 15 to 35 tiles at the start, closing up to 10 to 23 by the end (twice as many as before 2026-12-09, when the user asked to double the enemies
  except the snowmen: `PENGUIN_GAP_MIN/MAX_COLS` were 30 and 70; the bats' `BAT_GAP_*` were 36..70 and the floor worms' `BURROWER_GAP_*`
  16..34, now halved too; the pools `MAX_PENGUINS` 128, `MAX_BATS` 128, `MAX_BURROWERS` 160 so none of it is cut off, even at the thick end of a stage; the snowmen are as they were) (never within
  26 of the start or 10 of the goal), from a random stream of their own, so
  they never change a level's tiles and a level always has the same ones.
- **Size:** each one gets a random height from 0.7 to 1.3 times Bernie's (seven
  steps; the middle one is exactly his height), so some are shorter than him and
  some taller. Every size is painted as its own whole-pixel sprite, never scaled.
- **Behaviour:** they waddle about near where they stand (turning at walls and
  ledges, never walking off one). Once Bernie is in sight (160 px sideways, 64
  up or down) they come after him at 68 px/s, which is slower than his 100, and
  stop and glare when they reach him. A chaser stops at a ledge instead of
  following him into a pit. Far from him (over 640 px) they simply wait.
- **Struck:** a punch, a sword swing (it counts as a hit, and reaches 16 px), a
  somersault landing, a snowball or a thrown cane throws a penguin out of the
  screen: a high arc past the edge of whatever the camera shows, in the
  direction of the blow, tumbling. It does not die. It lands out of sight, is
  dazed for 1.8 s (stars, harmless), then walks back for him. If the throw drops
  it into a pit it is put back where it last stood, unless there is ground in
  reach beyond the pit: a throw aimed at a pit (the cave's lava lakes) is bent
  to land on the first ground past it (`aim_throw` in `penguin.c`,
  `PENGUIN_LAND_SEARCH_PX`), so a worm sent off-screen really is out of sight.
- **Struck again while dazed:** the second blow banishes it. It is sent off the
  screen in the same arc, through walls, with a bigger burst of sparks, and is
  gone for good: it does not land and does not come back. (Falling in a pit does
  not rebuild the level, so it stays gone.) The 1.8 s of
  stun is what gives Bernie time to run up to one that landed half a screen
  away; a sword hit on the finishing blow counts toward the cane's five.
- **Touching:** a walking penguin that touches Bernie shoves him up and away and
  he blinks for 1.2 s, during which he cannot be shoved again. For 0.3 s he
  cannot steer, and a snow throw in progress is cut short.
- **Not yet:** they do not hurt or kill him, and difficulty does not change how
  many there are. The generated-level bot test plays without them: it only
  runs and jumps, so it proves the terrain can be crossed, not that penguins
  can be fought.

`make shots` writes `55_penguin_sheet` (every sprite beside Bernie),
`56`/`57_penguin_sizes`, `58_penguin_patrol`, `59_penguin_chase`,
`60`-`65_throw_*` (the blow, the arc, gone), `66_penguin_states` and
`67`-`72_banish_*` (the finishing blow).

### Candy canes

Every cane sprite is painted from one description in `sprite_cane.c` (the planted
one in eleven leans, 3 degrees apart, each painted at its angle rather than
turned afterwards, so the stripes stay clean): a path (a
straight shaft ending in a crook) swept 4 px wide, with red and white stripes
that run diagonally along it, a dark outline and a shaded side away from the
moon. The variants (planted in a little heap of snow, carried, wound back for a
throw, held out as a sword, tumbling through the air, and a plain length the
broken pieces are cut from) only change where the path starts and which way it
points, so a cane looks the same everywhere. Planted canes are drawn after
Bernie, so he walks behind them; the one in his hand is drawn over his frame at
a grip point `bernie_held_cane()` gives for each frame. A sword strike is drawn, not just held out: `sword_strike()` (in
`bernie_anim.c`) gives the blade's angle and the hand's shift for every moment
of the 0.3 s punch. It snaps back over his shoulder (drawn behind him), holds a
breath, cuts down through the fist's height in a few ticks, landing exactly as
the fist box goes live (0.08 s), then follows through and recovers. The
blade is one of 15 sprites painted 15 degrees apart (`SPRITE_CANE_SLASH_*`),
the cut leaves a dithered white-to-blue streak, and a star flashes at the moment
of impact. All of it is drawn from the time alone, and the hit itself is still
the engine's fist box. `make shots` writes it tick by tick as
`54_motion_sword_strike`. A broken cane splits
into 2x6 pieces of 4 px (`debris_burst_cane`) and throws red-and-white glints.

### The golden boomerang

Every level has exactly one, stuck in a stone of a snowman's platform, two
tiles to one side of a random snowman (evil or not; one tile if there is no
room), somewhere between 10% and 30% of the way through the level
(`boomerang_pickup_place_by_snowman`, from its own random stream so it never
changes where anything else goes). It is always there: if chance gave no
snowman with room beside it in that stretch, `place_boomerang` in `level_boomerang.c`
builds a terrace on a random flat stretch of it (also from streams of its own).
Only with terraces switched off (`terrace_percent` 0, so no snowmen) does it
fall back to the snow of the ground, in the same stretch. Checked over 2000
generated levels: always beside a snowman, always between 10% and 30%. Duck in
front of it to pick it up; from then on Shift throws it
instead of snow or a cane, over and over, and it always comes back to his hand.
Falling into a pit loses it: it reappears in the snow where he collected it.
It can be
thrown in **mid-air** as well (the wind-up without the crouch, over the legs of a
jump, `PF_BOOM_AIR_*`); a throw begun in the air never plants him.

#### Swapping items

He holds one thing in his hand: a cane (a sword) or the boomerang. Ducking in
front of an item stuck in the ground takes it, and if his hand is full that is a
**swap**: what he holds is stuck back in the ground exactly where the other one
stood (a cane keeps the wear it had, `Cane.hits_left`), and the other is his.
Ducking again, in front of what he just put down, swaps back. It is one act per
duck (`pickup_lock`: Down must be let go before the next), so holding Down does
not flip back and forth. Nothing is swapped in the middle of an action (a punch
or a throw), nor while the boomerang is in the air, since his hand cannot put it
down; and if what he holds has nowhere to go (a full cane field) nothing
happens. The logic is the same for every kind of item and lives in one place
(`player_try_pick_up` in `player_hands.c`): a new kind of item needs only its three lines
(`held_item_of`, `put_down`, `take_up`).

The flight is closed-form (`boomerang.c`), from where it left his hand:
`x = range * sin(pi u)`, `y = -lift * sin(pi u^1.6)`, with `u` running 0 to 1
over 1.8 s. The range is exactly a thrown cane's (`SNOWBALL_SPEED *
SNOWBALL_FLIGHT_TIME`, about ten tiles); the 1.6 power makes the rise come late,
so it goes out flat and straight, bends up at the far end and comes home along a
higher line: a slanted ellipse, which is how a real one looks from the side.
It is fastest as it leaves and as it comes in, nearly still at the turn. He is
free to move the moment it leaves his hand, so the curve is drawn ever more
strongly (`u^3`) toward wherever his hand is *now*: the outward half does not
depend on him, and at `u = 1` it is exactly in his hand (it is caught early if
it comes within reach in the last third). A brick on the way out turns it back
at once, easing onto the return; presents on the way are broken, a penguin it
meets is knocked out like by a snowball (hit again while dazed: banished), and a
snowman's ball it meets bursts. It spins 1350 degrees a second, one of 16
sprite steps per tick.

The throw is a cycle (`PLAYER_BOOM_*` in `tuning.h`), planted for the first
0.3 s then free: a crouch into it (0.09 s) with the boomerang low behind his
knee, a wind-up with it cocked behind his head, spinning up and glowing
brighter as he nears the release, the snap at 0.20 s as it leaves (a burst of
gold sparks and a fan of snow kicked up at his feet), a follow-through, and when
it lands a catch pose with a burst of sparks. The sprites (`paint_boomerang`) are
painted at any angle from one description, in golds with a dark outline, lit from
the upper right; the one in the snow leans a little and twinkles now and then.
`make shots` writes it as `56_motion_boomerang_throw` and `60`-`70_boomerang_*`.

Sounds: the throw (a charge climbing for the wind-up, a crack, a whoosh and a
golden bell at the snap), the catch (a slap and a two-note chime) and the
**whirr**, a seamless 0.8 s loop (`synth_is_loop`) for as long as it is in the
air, played by `audio_set_loop`: it follows the boomerang's place, is louder
when it is near, and is higher in pitch coming towards him and lower going
away, a little Doppler (`sfx_boomerang.c`).

### Bernie's animation

Bernie is built from parts (head, torso, legs, arm) and 37 frames
(`player_frames.h`), so one head can blink, squint or gasp and the legs can be
mirrored for the other step. `bernie_anim.c` picks the frame every tick:

- **Standing**: he breathes (head and shoulders a pixel lower, once a second),
  blinks at random, and taps a foot in bursts if left waiting.
- **Walking**: an 8-frame gait (passing, push-off, contact, down, and the same
  again on the other leg) driven by the distance walked, so his feet never
  slide. Letting go in mid-stride eases into standing instead of snapping.
- **Jumping**: five frames chosen by vertical speed (push-off, rise, apex,
  fall, reaching for the ground), then a short knees-bent squash on a hard
  landing (not while running, so a run stays smooth).
- **Somersault**: eight frames of one tucked-up Bernie turned an eighth of a
  turn at a time (pixel-exact at the quarter turns, nearest-pixel at the
  diagonals), a full turn every 0.3 s; the scarf is tied to the spinning ball
  and whips round it, and a few glints mark the start.
- **Skidding**: turning against his momentum braces his feet and throws up
  snow.
- **Scarf**: a seven-link chain pulled through the air (Verlet integration), so
  it streams behind a run, sags when he stops and swings round when he turns.
  It is drawn as square pixels, pixel-snapped. It ends in a frayed fringe, and
  the same gusty wind that blows the snowmen's scarves (`fx_wind`, at
  `BERNIE_WIND_SHARE` of its strength) stirs it even when he stands still.
- **Cowlick**: a small curl of hair on his crown, drawn over the head from a
  spring in `bernie_anim` (`bernie_tuft`): it streams back from his speed and the
  wind, flattens as he rises, stands up as he falls, is pressed by each footfall
  and slapped flat by a landing, then bounces back. Not shown while he is tucked
  in a somersault.
- **Cold**: left standing for `SHIVER_AFTER_S` (7 s) he shivers in short bursts
  (a 1px shake of him and his scarf, `shake_x`), and any movement stops it.
- **Details**: a shadow under his fringe, and a faint knit pattern on the
  sweater, painted into every frame (`sprite_bernie.c`); the moonlit finish (coloured
  outlines, rim light) already applied to all of it.

`make shots` writes `100_bernie_sheet.bmp` (every frame, enlarged) and `40_motion_*.bmp` strips (idle, run, jump, skid, stop)
sampled over time, which is the quickest way to judge a change to the motion.

All of it is presentation: `fx` and `bernie_anim` only read the game state and has its own
random generator, so it cannot change how the game plays. Tune the look in the
constants at the top of each file (`backdrop.c` palettes, `lighting.c` glow
specs, `fx.c` amounts).

## Sound

There are no audio files: `synth.c` builds each effect from a few oscillators
and noise, the way the arcade and console chips did, once at start-up, so the
game stays a single binary and every effect is the same on every run. `sfx.c`
watches the game after each tick (like `fx.c`, read-only and unit-tested without
a sound card) and reports what happened; `audio.c` mixes it out through SDL.
Without a sound card the game simply runs silent.
(Money is kept across stages and the map, and written to the save file's `"money"` key whenever play is left.)

The output is never exact digital silence: `audio.c` mixes in a whisper of
dither (about -86 dBFS, `KEEP_ALIVE_LSB`). Some speaker amplifiers and codecs
mute or power down on pure silence and fade in the next sound, which on a game
that is quiet until the first jump made that jump seem to have no sound.

| Event | Sound |
| --- | --- |
| Jump (from the ground or off a ladder; not the double jump) | a pulse wave sliding up an octave and a half in steps, in the spirit of Super Mario Bros |
| Double jump (the second press in the air) | a higher, quicker chirp: a pulse sliding up nearly two octaves in 0.13 s with a flutter like the spin and a glassy fifth above it (`SOUND_DOUBLE_JUMP`, `voice_double_jump.c`) |
| Punch or sword swing starts | a crack of noise, a falling blip and a low thump, in the spirit of Alex Kidd |
| A snowman wakes | three electric eye-zaps, a cracked bell (two clashing rings) and an evil, gargling growl |
| A present breaks | paper crunch, a pop, then a five-note sparkle |
| A candy cane breaks | a dry snap and eight glassy tinkles |
| Bernie or a snowman scoops up snow | a mild scrape: grainy, band-passed noise swelling and fading over a fifth of a second |
| Bernie or a snowman throws a snowball | an arcade "bwip" shot: a pulse wave zipping up and dropping away in steps while its width sweeps, with a quieter echo trailing it |
| A snowball hits something (the ground, a wall, a present, a penguin, Bernie or another ball; not when it just times out) | a mild, soft "fump": a dull puff, a small low thump and a few fine flakes |
| A candy cane is thrown (grabbed from the snow or wielded as a sword) | a whoosh of air with a thin, spinning whistle and a tiny candy "tick" as it leaves his hand |
| A penguin is hit the first time (it tumbles and comes back) | a hollow "bonk" with a click and a short, indignant squawk |
| A penguin is hit again while dazed (banished off the screen for good) | a heavier whack, a higher yell, a whistle sailing away and a little star twinkle |
| The golden boomerang is thrown | the throw cycle begins: a rising charge (sliding sines, a swell of air, a rumble) for the wind-up, then at the snap a crack, a thump, a whoosh that sinks as it flies off and a struck golden bell |
| The golden boomerang lands in his hand | a leathery slap and a quick two-note chime, G6-D7, with a glitter |
| The golden boomerang is in the air (a loop, not an event) | a 7.5 Hz chopping hum of its two blades with a rush of air and a thin gold shimmer; louder near him, a little Doppler in the pitch |
| An item is picked up (a planted candy cane or the boomerang; one chime for every kind of item) | a bright three-note "got it" chime, G-C-E |
| A coin is taken (one for each; alternate ears) | a Sonic-ring "bling": a G6 note then D7 that rings on, with a shimmering detuned twin and a quick high tinkle (`SOUND_COIN`, `observe_coins` in `sfx.c`) |
| A number of the countdown after a fall appears (5, 4, 3, 2, 1; the 5 the instant he falls) | a short, clean arcade "bleep": a C6 square wave with a quieter octave-below square, 0.13 s, always from the middle of the screen at full volume (`SOUND_COUNTDOWN`, `observe_countdown` in `sfx.c`). The fall itself also plays the "hurt" sound, since the flashing grace period begins then |
| A stage from the map is won (Bernie touches the goal pole) | a short arcade victory fanfare, 1.9 s: pulse-wave notes G4 C5 E5 G5, then E5 G5 and a held high C over an E-G chord, with a slight shake (`SOUND_STAGE_CLEAR`, `voice_stage_clear.c`, `sfx_stage_clear.c`) |
| Bernie is hit (a penguin's shove or a snowman's ball) | a crunch and thud, then a wobbling square wave sagging from a yelp to a groan |

| The Fire Lantern is taken | a warm "whump" of flame catching and a rising A-C-E fire-chord (`SOUND_LANTERN_PICKUP`) |
| A fireball is cast | a hot whoosh with a zipping pulse and crackle (`SOUND_FIREBALL_THROW`) |
| A fireball meets rock or knocks an enemy out | a sizzling pop (`SOUND_FIREBALL_HIT`) |
| Bernie falls into the lava | a heavy wet "gloop" and a long hiss of steam (`SOUND_LAVA_PLUNGE`); a soft "blup" now and then off a lake on screen (`SOUND_LAVA_BUBBLE`) |
| A lake throws a blob of fire up | a hot, rising "fwoomp" with a crackle (`SOUND_LAVA_SPIT`) |
| A bat wakes / dives / beats its wings / is knocked out | an eerie rising squeal / a shrill falling shriek / a soft leathery flutter / a sharp "eek" (`SOUND_BAT_WAKE`, `_SCREECH`, `_FLAP`, `_HIT`) |
| A worm is struck / bursts out of the floor | a wet "splut" / dirt crunching apart with a rumble (`SOUND_WORM_HIT`, `SOUND_WORM_BURST`) |
| A gull sees him / beats its wings / pecks / is struck | a harsh laughing "kee-ah-ah" / an airy "fwup" / a hard "tok" and a cut-off squawk / a high "eek" (`SOUND_GULL_SCREECH`, `_FLAP`, `_PECK`, `_HIT`) |
| A sealion snores / roars as it wakes / takes a heavy step / is struck | a long wet rumbling breath / a huge hoarse bellow that breaks in the middle / a deep "thwump" / an angry honking grunt (`SOUND_SEALION_SNORE`, `_ROAR`, `_STEP`, `_HIT`) |
| The ice bulges over a lurking sealion / it breaks through | a long, rising, groaning creak (`SOUND_SEALION_WARN`) / a thunderous crash with glassy shards and a wall of water (`SOUND_ICE_BREAKTHROUGH`) |
| A new crack in the thin ice / the thin ice breaks / something goes into the water | a sharp ringing "tik-krrk" / a splintering crunch and a drop (`SOUND_ICE_CRACK`, `SOUND_ICE_BREAK`) / a heavy "sploosh" (`SOUND_WATER_SPLASH`) |
| The Icy Sword freezes a foe / it thaws | a bright crystalline "ting" up into a crackle / a soft crumble and a trickle of drops (`SOUND_ICE_FREEZE`, `SOUND_ICE_THAW`) |
| The Icy Sword is taken / swung | a deep ring and a rising frost shimmer (`SOUND_ICY_SWORD_PICKUP`) / a clean rising "shing" of ice with a frosty hiss, instead of the punch (`SOUND_ICY_SWORD_SWING`) |

| The biplane's engine / the wind past it (loops, Aurora Ridge) | a rattling 75 Hz radial drone chopped by the cylinders, higher and louder with the throttle (`SOUND_PLANE_ENGINE`) / a rush of airy tones, louder with speed and in a dive (`SOUND_PLANE_WIND`) |
| The flight begins / the nose lifts / the nose drops / full throttle is let go | the engine coughing and catching (`SOUND_PLANE_START`) / its note sweeping up with a rush of air (`_CLIMB`) / a falling whistle (`_DIVE`) / a pop and crackles (`_BACKFIRE`) |
| A bird screams at the plane / beats its wings / lunges / hits it | two falling syllables, higher for a small bird (`SOUND_BIRD_CAW`) / a soft flap (`_FLAP`) / a falling shriek (`_LUNGE`) / a thump and squawk (`_BUMP`) |
| The plane is struck out of the sky | crunch, sputter and a falling whine (`SOUND_PLANE_CRASH`); the engine and wind go silent until it glides back in |
| The witch comes in / passes close / laughs | a whoosh (`SOUND_WITCH_WHOOSH`), a deeper one / a wail, seven "ha"s and a rising screech (`SOUND_WITCH_LAUGH`) |

Sounds pan toward where they happen and fade once off screen; the breaking
sounds and the punch vary slightly in pitch so a run of them is not mechanical.
`make sounds` writes the effects as WAV files to audition or edit. Tune a sound
in its `voice_<sound>.c`, the level in the `specs[]` row of `synth.c`, and the pan / pitch spread in `sfx_place` (`sfx.c`) and its `sfx_<thing>.c`.
A new kind of item only needs its "was there, now taken" line in
`sfx_observe_pickups` (`sfx_pickups.c`) to get the pickup chime.

### The soundtrack

**Six loops, one for each place** (2026-12-09; the mixer, `platform/audio.c`, renders all six on its thread, begun by the first `audio_set_music`, the track asked for first and then the rest, and `audio_set_music` brings the one asked for in over 0.1 s, `MUSIC_FADE_IN_SECONDS` (as the user chose) as the one before fades out under it over 0.3 s, `MUSIC_FADE_OUT_SECONDS` (2026-12-09: the cave music "took a few seconds to begin" with a 1.5 s crossfade, a bare opening bar and the cave rendered last); `main.c` asks: the menus and the
forest (and the endless run) **Winter Magic**, the world map **Over the Snowfields**, anywhere in the house **Sunday Morning**, Ember
Caverns **Beneath the Embers**, Glimmer Lake **Glimmer**, Aurora Ridge **Afterburner**, Gingerbread Village **Sleigh Bells** (then **Foundry** at the boss), the Elf Workshop **Clockwork Carol** (then **Boiler Room** before the boiler hall; ten loops in all); `music_track_for_game` picks by `Game.indoors` and the level's theme). Each is a whole number of bars
of a whole number of samples, written circularly, so the seam is as inaudible as Winter Magic's (below). `music_kit.c` holds what they
share (the bus, tones, noise and drum tones, the pad, the reverb, the master; `music.c` was moved onto it **byte-identically**: the
same samples), each track its own file:

- **Over the Snowfields** (`music_map.c`): the overworld theme, D major, 24 bars of 4/4 at 100 BPM = 57.6 s. A marimba tune over a
  plucked bass and backbeat guitar stabs (A); the tune again with a pad, a bell counter-line, snare and shakers (B); the first tune
  again with the bells doubling it an octave up (A). A drum fill ends each eight, and each ends on A7, so it leaps back to D.
- **Sunday Morning** (`music_house.c`): calm and warm, **G major and nothing minor in it** (the user asked for nothing sad or
  melancholic; `tests/test_music_tracks.c` measures that B flat, E flat, A flat, C sharp and F never sound), 16 bars of 4/4 at 80 BPM
  = 48 s: a kalimba tune with a soft echo, felt-piano broken chords, a round bass, a warm pad, brushes and a frame drum.
- **Beneath the Embers** (`music_cave.c`): mysterious and a tad scary, D minor with the dark notes kept (the flat second E flat, the
  flat fifth A flat, the dominant's flat ninth), 12 bars of 4/4 at 50 BPM = 57.6 s. A drone on D built from sines of a whole number of
  cycles in the loop; cold chords over it, a glass music box with a sparse four-note figure and its echoes, drops of water far off, a
  heartbeat that comes in for the second third, a rumble that swells like something turning over, a far metal clang, and a cluster
  of high ghostly voices on the three tensest chords.
- **Glimmer** (`music_lake.c`): bright and sparkling, a clear blue day on the ice, D major, 16 bars of 4/4 at 112 BPM = 34.3 s: a glockenspiel
  tune with a twinkling octave-up echo, harp-like broken chords rippling across the stereo field, a pizzicato bass, a pad on D, A, B minor and
  G, a soft kick and shakers on the off-beats (the glide of the ice); it builds through the loop and comes back to D from A.
- **Afterburner** (`music_sky.c`): upbeat rock, a Top Gun feel, E minor (natural: nothing outside the scale), 16 bars of 4/4 at 140 BPM = 27.4 s: double-tracked overdriven guitars
  (`kit_guitar_tone` in the kit), a driving picked bass, a soaring lead synth, kick and snare with running hats, crashes and tom fills, a pad; opens at full band on a crash.
- **Verified numerically, not by ear** (Claude cannot hear): the length, the level (about -20 dBFS RMS, peaks under full scale), the
  seam, determinism, and the pitch classes present and absent per key. Expect tweaks: gains and notes are named tables at the top of
  each file. `make sounds` writes `soundtrack_map.wav`, `soundtrack_house.wav`, `soundtrack_cave.wav`, `soundtrack_lake.wav`, `soundtrack_sky.wav` (and the `_two_loops` ones).

**Winter Magic** is one minute of looping music, composed and mixed in code
(`music.c`, rendered once at start-up on its own thread in about a second, so the
game does not wait for it; it fades in when it is the one asked for).

- **Piece:** a hushed music-box waltz in E minor, 24 bars of 3/4 at 72 BPM, which
  is exactly 60.000 s (36750 samples a beat). Bars 1-8 are the *frost*: a celesta
  lullaby (a rocking figure on B, a rising arpeggio, a glittering climb through
  the leading tone of B7) over a warm string pad, a soft bass, sleigh-bell
  shimmer, wind and falling stars. Bars 9-16 are the *lift*: G major, a choir, a
  cello line, a frost-drum heartbeat, an octave of shimmer on the tune, and a harp
  sweep up into it. Bars 17-24 are the *hush*: the frost idea again, thinner and
  quieter, a harp sweep falling out of the lift, a cello-less return that ends on
  B7. The tune is original.
- **Mix:** each layer is its own function and gain (`MusicLayer`, `GAIN_*`);
  stereo placement (the arpeggio drifts left to right, the choir fans out), a long
  bright reverb (a pre-delayed comb/allpass hall, about 3.4 s) fed by a send per
  layer, an "air" shelf above 5.5 kHz, a gentle linked compressor and a soft
  limiter, levelled to about -20 dBFS RMS with no clipping.
- **The seam:** nothing in it is faded or stopped, so the end meets the start. The
  length is a whole number of bars; every note, echo, reverb tail and gust of wind
  is written circularly (what rings past the last sample is what is ringing at the
  first); the reverb, filters, and compressor are run twice round the loop and
  only the second pass kept, so their state at the end is their state at the
  start; the harmony ends on the dominant (B7) and falls into the E minor it
  begins on, the last note (A) steps up to the first (B), and bar 24 has bar 1's
  energy. The mixer wraps by an exact frame count with no crossfade.
  `tests/test_music.c` checks all of it: the length, the step in the waveform and
  in loudness across the join against the other bar lines, the wind alone, a note
  ringing over the end, and that the harmony (D# in bar 7, G natural in bar 1) is
  the one written.
- **Hear it:** `make sounds` writes `soundtrack.wav` and `soundtrack_two_loops.wav`
  (the loop twice in a row, the join at 60 s, to listen for the seam).

## Suggested next steps

Enemies and damage/lives (the fist hitbox and `rect_overlaps` are ready for
it), a death animation, a full bitmap font and HUD
(level time and deaths are already tracked; only the countdown's digits exist), more sound (landings, footsteps, ladders, the goal), gamepad input, a title
screen, and more hazard types for the generator.
