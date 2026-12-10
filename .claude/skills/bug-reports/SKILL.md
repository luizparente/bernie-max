---
name: bug-reports
description: Investigate and fix bugs the user reports from playing ("jitter", "stuck", "presents are gone", "sound doesn't play", "music stopped", "sprite looks wrong", "Bernie goes through X"). Use whenever the user says something is broken, missing, flickering or wrong.
---

# Bug reports

The user finds real bugs by playing. Past reports and how they ended:

| Report | Cause / outcome |
| --- | --- |
| Grey semi-transparent spots on Bernie's face | screen-fixed dithered vignette was drawn over sprites → moved under the action |
| Ladder top: Up+Right makes Bernie flicker between side/back and not leave | input combination at a state transition → `climb_lock` + smoothed step-off |
| First jump has no sound | output hardware fades in after exact digital silence → dither keep-alive in `src/platform/audio.c` |
| Held cane drawn in front of a pine / planted cane | draw order → see `art-style-consistency` |
| Tree base shows Bernie's shadow | base repainted over the footprint with a dithered fade |
| Walking legs look nothing like standing legs (twice) | gait frames not built from the standing leg layers |
| "Presents are gone" (three times) | **never reproduced**; generator and backdrop unchanged; asked for seed |
| "Music stopped after ~9 min, effects continue" | **never reproduced**; N key was suspected and removed; suspect music state corruption |
| Boomerang not found in a whole level | placement too random → guaranteed, beside a snowman, 10–30% |
| Snowball thrown at the ground first | spawn position/angle: it must leave the hand at 10° and just fly |

## Procedure

1. **Restate the symptom** in one line and decide what a fix must make true.
2. **Reproduce it in code before changing anything**:
   - logic bug → a unit test or a bot/script that drives `game_update` with the exact held keys
     (use `game_init` with a generated level, fixed seed; the test room has a wall near spawn);
   - visual bug → the same frame via `make shots` (add a scene to `tools/render_shots.c`), crop
     and zoom the user's region; measure pixels with PIL if needed;
   - audio bug → render with `make sounds`, check peak/DC/clicks/seam numerically;
     think about *hardware* effects (fades, silence detection) too.
3. **Find the cause, not a symptom patch.** Say what it was in the report.
4. **Fix and guard**: add a regression test (or a shot) that fails without the fix; the fixed lines must be covered
   (`make coverage`, the 100% rule: a fix that adds an untested branch is not a fix). Input bugs:
   test every combination of held keys across the transition (mount, top, step-off, jump-off).
5. **Check neighbours**: same bug class elsewhere (mirrored side, other items, other states,
   other level widths 256..1024, after a pit respawn, after pause).
6. **If it cannot be reproduced**: do not guess a third time. Report what was measured (counts,
   renders of the old and new build, what is unchanged in `git diff`), and ask for the seed (printed
   as `level seed: N` in the terminal), the launch command and a screenshot. Compare against the
   previous commit (`git stash`/worktree build, `make dump`, `make shots`) when the user says
   "decreased/gone/changed".
7. Report: cause, fix, what test covers it, what could not be verified.

## Where to look (by symptom)

| Symptom | Start in |
| --- | --- |
| movement, jump, climb, punch, throw, item swap | the matching `src/player/player_<ability>.c` (`run`, `jump`, `climb`, `duck`, `punch`, `snow`, `boomerang`, `hands`), order in `player.c`, `core/tuning.h` |
| collision, tiles, falling through | `src/world/physics.c`, `src/world/tilemap.c` |
| level contents, counts, placement | `src/world/level_*.c` (`hazards`, `terraces`, `boomerang`), sequence in `levelgen.c` (+ `make dump`) |
| respawn, money, goal, update order | `src/world/game.c`; the rules in `game_fall.c`, `game_penguins.c`, `game_snowballs.c`, `game_coins.c` |
| penguins / snowmen | `src/npc/penguin.c`, `src/npc/snowman.c` |
| cane, boomerang, coins | `src/items/*.c` |
| wrong frame / pose / scarf | `src/presentation/bernie_anim.c`, `include/player/player_frames.h` |
| particles, glow, observers | `src/presentation/fx_<thing>.c`, sequence in `fx.c` |
| pixels, draw order, atlas | `src/render/sprite_<thing>.c`, `src/render/draw_<thing>.c`, `src/render/render.c`, `src/render/sprites.c`, `src/render/backdrop.c`, `src/render/lighting.c` |
| menus, pause, title | `src/ui/`, `src/render/render_menu.c`, `src/main.c` |
| sound events / the sounds / mixer | `src/sound/sfx_<thing>.c` / `src/sound/voice_<sound>.c` / `src/platform/audio.c` |
| keys | `src/platform/keymap.c`, `src/platform/platform.c` |

A fix belongs in the module that owns the cause; do not patch it in a layer above. Put the regression
test in the matching `tests/test_<module file>.c`.

## Typical suspects

- Sprite enum renumbered when sprites were added → atlas cells shift; compare atlas dumps.
- Presentation state keyed to slots that move (pools): resync observers on `deaths` / `levels_completed`.
- Anything drawn with `SDL_RenderSetViewport`/lift not restored.
- A flag that lives one tick (events) read at the wrong time.
- Two systems both consuming the same press (Up = jump *and* climb; Shift = snow *and* cane *and* throw).
- Ordering inside `game_update` (`src/world/game.c`): player → player boomerang → safe-ground note → penguins →
  snowmen → projectile pools → ball clash → boomerang bursts balls → foe balls hit Bernie → balls strike
  penguins → penguins shove Bernie → debris → coins from broken presents → coin pool → coin pickup → camera → cull →
  pit fall / goal check.

## Reports from 2026-12-09 (stage 2)

| Report | Cause / outcome |
| --- | --- |
| Respawn drop stayed above the ceiling off-screen | a body dropping in from above must pass through the roof until it first lands (`Player.dropping_in`) |
| Snowballs thrown inside the house | no snow in the house or the cave: `Player.snowless` set per place |
| A worm knocked off-screen came back stunned where it was hit | the banished state was reset by the screen-edge rule; banished stays until its own comeback; test the state after the edge |
| Two worms on the same spot | placers did not share spacing across the worm and burrower streams; minimum spacing, tested over many seeds |
| Cave music slow to begin | render order (cave last), a 1.5 s crossfade and a bare first bar; measured, fixed three ways, tested (`test_every_loop_starts_at_once`) |
| The player's save file vanished on rebuild | the SDL test binary sat next to the game and shared its `.bernie-max.json`; it now runs from `build/sdltest/`, and `make clean` keeps the save |

## Reports from 2026-12-08 .. 2026-12-10 (house, lake)

| Report | Cause / outcome | Check to run next time |
| --- | --- | --- |
| Cannot walk past the stairs; falls through a step; handrails stay in front when he is under the stairs; jumping in front of the stairs must do nothing | one route of the stairs "plane" tested at a time | the full position x action x mode matrix (`pc-npc-movement`, `first-try-quality` J) |
| The first border touch of a room sometimes does not transition (worse when keys were pressed before the fade ended) | held keys were swallowed by a post-fade release guard | test holding the key *before* and *through* the fade; the guard only when arriving on the side he left by |
| Sealion breach/wake and the gull's top cut off at the box edge | painter box smaller than the worst pose's reach | border test over every state x phase x facing (`first-try-quality` C) |
| Seagull "way too big" after its redesign | scale changed with the redesign | frozen list (`first-try-quality` E) |
| Stones too high to reach | generator placed tiers without a reachable lower tier | assert every floating thing reachable (`first-try-quality` G) |
| Wide-lava singles, 1-column gaps, presents cutting gaps | a range rule not enforced on every instance | named constant + test on every length x gap |
| Sealions/thin patches: pools filled | raised percentages without raising `MAX_*` | assert the thickest seed stays below the cap |
| Item came back at its first spot instead of where he fell | the rule was written for one item | one rule for every item, table test (`first-try-quality` D) |
| Kitchen: head bumps on the counter when jumping | the counter was solid instead of a one-way tile | scenery vs solid vs one-way chosen per piece (`interior-design`) |
