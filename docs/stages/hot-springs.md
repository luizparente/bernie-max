# `hot-springs`: how it was built and what the user said

Read before touching this; add new decisions here, not to CLAUDE.md.

- Stage 15, chained after the Clocktower (glimpse `draw_hotsprings_peek`); `make stage STAGE=hot-springs`. Art approved, the fixed version (2026-12-21).
- The user's decision: the Silver Crane Fan glides (hold jump in the air, `player/player_glide.c`); climbs stay within one screen.
- Code: `world/level_hotsprings.c`, `world/game_hot*.c`, `game_fan.c`, `npc/{steam_macaque,kettle_wisp,geyser_toad}.c`, `render/draw_hot_*`, `music_hotsprings.c` (two tracks), art sources in `tools/hotsprings_art/`. Tests `test_hotsprings.c`.
- The steam curtain and the bamboo gate are `TILE_GATE`, not breakable walls: any blow parts the curtain (2026-12-23), the lever draws the gate up.
- After playing it (2026-12-21): the gliding sprite "looks dissimilar to him" and was redrawn (awaiting approval).
- 2026-12-23: the Geyser Toad's legs got their own line in the outline's colour, open at the hip, heel and shoulder (the user: "missing some outlines around the limbs"); `limb_line` in `tools/hotsprings_art/engine.py`.
- Fixed 2026-12-21: the baby snow monkeys could not be freed by anything but the cannon (the stage was missing from the list of stages whose captives open; the list is gone).
- Judgement calls to confirm: the toad takes two blows (one if frozen); the extra life is a coin shower; the hidden room is the cave chamber; geyser-lifted platforms are pistons; no sloped ground.

## Changes

- 2026-12-22: the plank galleries have rope ladders (they were built out of reach); the coin-ledge ladders were a tile short, so he could not step off them.

- **Removed 2026-12-23**: the sleigh runner that fell from the sky after the pole (it was in the stage brief; the user: "that's a glitch, shouldn't happen"). Nothing arrives after the pole.

- 2026-12-23, the user: "the gate to free the prisioners in the hot springs stage doesnt work. Bernie strikes there, but nothing breaks". The steam curtain before the five monkeys opened to the Crane Fan alone, and the fan could be missing (see `map-and-flow.md`, two places for items). Now any blow or weapon parts it (`game_hot_scenery.c`, `HOT_CURTAIN_BILLOW_PX`), Claire's fist included. The bamboo gate deeper in only shuts off two charms and still has its lever.
