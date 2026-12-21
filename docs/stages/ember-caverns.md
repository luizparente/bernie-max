# `ember-caverns`: how it was built and what the user said

(Moved from CLAUDE.md on 2026-12-21. Read before touching this; add new decisions here, not to CLAUDE.md.)

- **The second stage, `ember-caverns`** (2026-12-09, the user): a brown and grey cave (`LEVEL_THEME_CAVE`: roof of `TILE_ROCK`, lava in every pit that he falls
  into like a forest pit, drawn in front of him), with **no snow** (and none in the house: `Player.snowless`, so Shift throws no snowball there), a **Fire Lantern**
  pickup (a brass lantern with a moving flame in it; **Shift, Ctrl and Alt** cast one fireball at a time (Ctrl/Alt still punch with no lantern in hand); it pierces enemies, burns presents, stops on unbreakable tiles or the screen edge), **worms** (drawn as caterpillars: `render/draw_worms.c`) instead of penguins
  (`Penguin.species`; each worm a random colour, mostly green: `npc/worm_colour.c`), **bats** in the roof (asleep only their ears show below the rock; wake by the
  snowmen's rules, `npc/wake.c`, but a late riser's timer is 5 s; struck = gone for good) and **worms that burst from the floor** (10% per visit). **Way more lava** (pit weight 16..22),
  including a few much wider fields crossed on **double** brick stones (`LAVA_STONE_COLS`) with gaps of two or more (`LAVA_GAP_FLOOR_COLS`), no presents (2026-12-09, the user: "blocks above it are doubles... the gap at least a double too"; `HAZARD_LAVA_FIELD`, `level_hazards.c`), and **the lakes throw fire up**
  (`world/lava_spit.c`: arcs up and down, touching one shoves him; never two within `LAVA_SPIT_MIN_GAP` = 1 s; a lantern lost in the lava and a boomerang lost in any pit are put back on the bank beside the pit; an airborne somersault knocks a bat out; `LAVA_SPIT_*`). Past the forest's pole there is its mouth (scenery). **Money is always kept**: across stages and the map, and written to the save file's
  `"money"` key whenever play is left (`main.c` `store_save`; the map shows the top-right counter).
