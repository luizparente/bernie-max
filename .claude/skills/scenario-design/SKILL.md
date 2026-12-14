---
name: scenario-design
description: Design levels and scenery for Bernie Max: the random level generator, hazards, terraces and ladders, trees, snowmen platforms, item/creature placement, backdrop and mood. Use when adding level features, scenery, new tiles, or changing how levels are laid out or look.
---

# Scenario design

**One style across stages (2026-12-10, the user: "100% consistent design, no exceptions"):** a stage's backdrop is the forest's layers (`backdrop_parts.c`) in its own palette, its pines the forest's real tree sprites, never a second design; read `art-style-consistency`. A flat single-material floor (the lake) puts its climbing in floating clusters whose every height has a lower stone beside it (`level_floaters.c`).

World: a **snowy winter night near Christmas**, moonlit, aurora, falling snow, a cabin and pine forests in parallax; cool blues with
warm accents. Platformer-fair, generated at random, always the same length (`LEVEL_LENGTH_COLS`).

**A whole new stage** (a new theme, enemies, item, music, map node) follows the `stage-design` skill; this one is the generator and the scenery.

## Level structure (`src/world/levelgen.c` sequences it; the parts are `level_hazards.c`, `level_terraces.c`, `level_boomerang.c`, `level_cave.c`, `level_builder.c`, `level_limits.c`, `level_params.c`)

run-in flat → repeated (hazard + flat recovery to land) → finish flat with the **goal pole** (a candy cane pole; touching builds a
new level from a derived seed). 14 rows (`LEVEL_ROWS`), base surface row 12, terrain up to 3 rows high, 1700 columns.

| Hazard | Rule |
| --- | --- |
| pit | gap in the base floor only; falling = respawn countdown |
| step | floor rises/drops a few tiles |
| block | mesa of bricks or breakable presents |
| bar | low brick bar: duck under or jump on top |
| floating bricks/presents | on long flats, to bump from below |

Sizes are **clamped by what the jump can do** (`level_limit_pit_cols`, `level_limit_climb_rows`, `level_limit_recovery_cols`).

## Terraces (more levels above the ground)

After the path is built, `carve_terraces` adds one-tile-thick **stone-brick** rows (not dirt: the user wanted "stones and presents")
with ~22% presents (`TERRACE_PRESENT_PERCENT`; 35% on the upper level), top 5 tiles above the path, a **ladder** beside one end (20 px wide, rungs every 8 px; the user cut the steps by
50% and the width by 20%), sometimes a second level 2 tiles higher over a 1–2 tile gap reached by jumping. Ends the player steps
on are bricks (never presents). A **snowman stands on every terrace platform** (clear rows required, `snowman_rows()`).
The boomerang sits beside a snowman. Canes, trees and penguins are on the ground path only.

## Scenery

- **Pine trees** (`src/world/tree.c`): random snowy pines at the player's level, 8 sizes 36–72 px, some Bernie walks in front of,
  some behind; bases blend into the ground with a dithered fade so Bernie's shadow does not show.
- **Presents**: red, green and blue wrappings (`PRESENT_VARIANTS` 3); floating ones hover, glow and smoke in their own colour and dip under weight (`presentation/fx_presents.c`).
- **Backdrop** (`src/render/backdrop.c`): sky gradient with stars, aurora, moon, and `BACKDROP_LAYERS` 7 parallax layers far to near (clouds, far mountains, far mist,
  near mountains, far forest with a cabin and its lit window, low mist, near pines; each strip must tile seamlessly and
  colour-match where it wraps); `lighting.c` for glows and the vignette (under the action only).
- Menu uses the *real* world pieces (`menu-and-ui-design`).

## Procedure for a new scenery element or level feature

1. Decide where it occurs (path / terrace / sky), frequency, size variety, what it blocks (nothing unless it's a tile), and its
   depth relative to Bernie.
2. Placement: scan columns for valid ground (`TILE_GROUND`, flat, open air above: see how `candycane.c`, `tree.c` and `penguin.c` do it), use **its own RNG stream**,
   keep out of the start/goal zones, make it a pure function of seed.
3. Never change existing level shapes: new features must not consume the path builder's random numbers.
4. Tile kinds: add to `include/world/tilemap.h` (glyph for ASCII levels, solidity), cosmetic variant in `include/presentation/tilestyle.h`,
   painter in its own `src/render/sprite_<thing>.c`, collision/climb rules in physics/player.
5. Solvability: the bot test must still finish every level; limits updated if the feature changes what's reachable.
6. Check at widths 256 and 1920 and at the level start/end.
7. `make dump SEED=n DIFFICULTY=d` for a quick ASCII look (before/after); `make shots` scene for the picture.
8. Memory note for the stage (the README only lists stages).

## Where it goes

| Thing | Files |
| --- | --- |
| generator sequence, API | `include/world/levelgen.h`, `src/world/levelgen.c` |
| a hazard / terrace / item placement / limits / params | its own `src/world/level_<part>.c` (+ header; shared `level_builder`) |
| tile types / loader | `include/world/tilemap.h`, `src/world/tilemap.c` |
| trees | `include/world/tree.h`, `src/world/tree.c` |
| test room | `src/world/levels.c` |
| backdrop/lighting | `src/render/backdrop.c`, `src/render/lighting.c` |
| tile art | `src/render/sprite_tiles.c`, `include/presentation/tilestyle.h` |
| level tests | `tests/test_levelgen.c`, `tests/test_tree.c`, `tests/test_levels.c` |

## Stages and their keys (2026-12-08)

Each generated level family is a **stage** with a kebab-case key in `world/stage.c` (the first is `frozen-forest`; the same naming for all the stages to come).
`make stage STAGE=<key>` plays only that stage (a new random level of it), to test it as it is built. In the game the first stage is reached through the
kitchen door of the house and its far left leads back (`housewalk.c`); a new stage's way in is a door or a map node, decided with the user.

## The house (hand-made rooms): see the `interior-design` skill

The rooms, their pieces, scale, one-way platforms, narrow rooms, the foreground layer and the `--stage house` links are covered there; the paragraph
below is the first room, kept for its history.

## The living room (hand-made, 2026-12-07, design in progress)

Not generated: `world/livingroom.c` holds the solid blocks (ASCII) and `k_pieces`, the list of what stands where (pixels, back to front);
`render/room_art.c` paints every piece with its own `room_<thing>.c` painter into one 1024x224 texture; `draw_room.c` shows it and blinks
the lights. It is one room of the house: `make stage STAGE=house`. The look is a flat platformer view of the user's real room (two photos), in the
game's style; Bernie is toy-sized, so furniture is platforms (tile-aligned: a seat 2 tiles up, the table 4 up). Keep the art and the blocks in
agreement (`tests/test_livingroom.c`), keep the walk from the window to the door possible for a bot that only runs and jumps, and look at
`35_room_*` after every change (`SDL_VIDEODRIVER=dummy ./build/render-shots build/room room`).

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every generator part and every parameter extreme (weights 0, empty ranges, edge of world) is run by `test_levelgen.c` / `test_game.c`.

## The cave theme (2026-12-09)

`LevelParams.theme` / `Level.theme` / `Game.params.theme` (`LEVEL_THEME_CAVE`). `level_generate` lays out the same floor and pits, then `carve_cave` places the
Fire Lantern, the worms (`penguins_make_worms`), burrowers and bats from streams of their own, and puts the roof (`TILE_ROCK`) LAST (the placers look for
`TILE_GROUND` from the top of a column). Lava is not a tile: a pit column is lava (`lava_in_column`) and `draw_lava` paints it in front of Bernie. Forest
levels must stay byte-identical (`make dump`; `make dump ... THEME=cave` prints a cave). The cave has **way more pits** and a few **wide lava fields**
(`HAZARD_LAVA_FIELD`, weight 0 outside the cave: `emit_lava_field`): **double** brick stones (`LAVA_STONE_COLS`) one row above the floor (`LAVA_STONE_RISE_ROWS`, clear of the lava) with gaps of two or more (`LAVA_GAP_FLOOR_COLS`)
the bot can jump (`lava_gap_*`, each at most `level_limit_pit_cols()`), and no presents in a field (they cut a gap into singles). The lakes throw fire (`world/lava_spit.c`; the bot test sets `lava_spits.percent = 0` because it
does not dodge). A tile-free hazard still needs the bot test: it brakes in the air (`lands_ahead`) to hit a stone (a double since 2026-12-09).

### Rules learned from the cave (the user's feedback, 2026-12-09)

- **A wide hazard is crossed on doubles**: stones `LAVA_STONE_COLS` (2) wide, gaps never under `LAVA_GAP_FLOOR_COLS` (2), the last gap to the bank nothing or 2+ (never 1),
  no breakable present in the way. The user's words were "doubles, not singles... the gap at least a double too". Test **every field length x every gap range**
  (`test_every_wide_field_is_crossed_on_doubles_with_gaps_of_two_or_more`), not a handful of seeds: the single-column leftover only appears at some lengths.
- **A rule stated as "at least N" is a named constant, clamped in `level_params_sanitize` and asserted on every instance**, never a default that a parameter can undercut.
- **Hazards on a clock keep a window** (`LAVA_SPIT_MIN_GAP`, 1 s): there is always time to cross.
- **Enemy density** is gap-based in `tuning.h` (`PENGUIN_GAP_*`, `BAT_GAP_*`, `BURROWER_GAP_*`; snowmen unchanged), halved once at the user's request ("double the enemies except snowmen"),
  then divided by `1 + ENEMY_END_GAIN * progress` through `enemy_ramp_gap` (`npc/enemy_ramp.[ch]`): the crowd thickens linearly to +50% at the end of the placement stretch and
  **starts over at the base density in every level** (a new level has its own stretch; `test_every_level_starts_over_at_the_ordinary_density`). Measure the count per level over
  40 seeds after any change (about 68 forest-penguins/worms, 79 bats, 85 floor worms, 25 snowmen) and size the pools (`MAX_PENGUINS` 128, `MAX_BATS` 128, `MAX_BURROWERS` 160) above the
  maximum seen; a pool that fills silently truncates the thick end of the level.
- Placers that look for `TILE_GROUND` run before the roof; two enemy kinds never share a column.

## Lessons from Glimmer Lake's generator (2026-12-10)

- **Read the surface rule literally**: "100% of the ground is one flat frozen lake, no rocks standing on it, only floating ones, about 35% of the level at most" means a flat ground with *no* steps, floaters in their own file and a hard cap tested; the first pass kept terraces and a mixed ground and was rejected.
- **A tile that changes state keeps its colour**: thin ice looks identical to ice; only its crack animation differs (the first pass recoloured it).
- **Reachability is asserted, not hoped for**: floating stairs start at the first tier and climb one tier at a time; assert every floater is reachable from a lower reachable one.
- **Percentages are measured** (`first-try-quality` F): "50% cracks" came out 49-54% over the seeds and that is what the report said; sealion shares are per patch/per rock, each with its own knob and a pool cap above the thickest seed.
- **A level's end shows what is next** (the cave's arched opening onto the lake's sunny day, the forest's cave mouth): scenery only, theme-gated.
