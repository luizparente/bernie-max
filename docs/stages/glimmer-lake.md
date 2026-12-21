# `glimmer-lake`: how it was built and what the user said

(Moved from CLAUDE.md on 2026-12-21. Read before touching this; add new decisions here, not to CLAUDE.md.)

- **The third stage, `glimmer-lake`** (2026-12-09, the user: "the best stage yet"; revised 2026-12-10; README "Glimmer Lake"): a frozen lake on a sunny day in a snowstorm (`LEVEL_THEME_LAKE`,
  `world/level_lake.c`). **100% of the ground is one flat frozen lake** that slides a great deal (`TILE_ICE`, `Player.on_ice`, `ICE_*`); **no rocks standing on it, only floating ones** (`world/level_floaters.c`: staircases that start at the first tier and climb one tier at a time, at most 35% of the level); **no pits**: **thin ice** (`TILE_THIN_ICE`, about half the ground in fields of 4-wide patches with 2-wide ribs that hold,
  `world/thin_ice.c`) looks exactly like the rest, cracks (`render/draw_thin_cracks.c`) and breaks **5 s after the first step** into a hole to the water (`game_water.c`). Enemies: **evil gulls** (`npc/gull.c`), **sealions** (`npc/sealion.c`: on floating big rocks or ambushing under thin ice,
  never go away for good) and the forest's **penguins**. **The Icy Sword** (`items/icy_sword.c`, a cane that never wears) **freezes what it hits for 5 s** (`npc/freeze.c`): the creature itself goes ice blue with snow and sheen (`render/frost.c`, `draw_frozen.c` for the glints), never a block round it. The stage ends at **a red biplane** (`sprite_biplane.c`, `draw_biplane.c`) instead of the pole. Art: **the forest's own painters and pine sprites in a day palette** (`backdrop_parts.c`, `backdrop_lake.c`), `Fx.storm`, music `Glimmer` (`music_lake.c`).
  Judgement calls to confirm: the snowstorm is dense wind-slanted snow under a sunny sky; freezing works on every enemy; a breach shoves him rather than killing him; the plane is only the goal.

- **Snowballs and thrown canes strike gulls and sealions** (2026-12-21): they flew through until `make checks` found it (`world/game_lake_snowballs`).
