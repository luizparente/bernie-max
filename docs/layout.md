# Source layout in full

(Moved from CLAUDE.md on 2026-12-21.)

## Source layout (headers and implementations are separate, one directory per module)

Headers live in `include/<module>/name.h`, implementations in `src/<module>/name.c`, and code
includes a header as `#include "<module>/name.h"` (compiler flag `-Iinclude`; never use
relative `../` includes or bare `#include "name.h"`). Only `src/main.c` is outside a module.
Tests are flat in `tests/test_<name>.c` (plus `alloc_fault.*`, the allocation-failure helper); the headless SDL game test is in
`tests/sdl/` (`test_sdl.c`, `test_draw.c`, `test_map_draw.c`, `test_room_draw.c`, `sdl_harness.*`); tools in `tools/` (`coverage.py` is the gate).

| Module | Holds | SDL? |
| --- | --- | --- |
| `core` | `config.h`, `tuning.h`, `geometry.h`, `mathutil.h`, `rng`, `input`, `padmap` (what a USB controller's inputs mean), `camera`, `view`, `json` | no |
| `world` | `tilemap`, `physics`, `levels`, `tree`, `debris`; the generator `levelgen` + `level_*`; the rules between things `game` + `game_*`; stages and the world map as data: `stage`, `worlds`, `progress`, `unlocks` (what beating the game gives), `savefile`; the house as data: `house` (the list of rooms) + `roompiece.h` + `livingroom` and `room_<name>` (one file each); what he takes to the next level: `carry`; the Elf Workshop's machines `belt`, `mover` (also the gear platforms), `warp` + `cog` + `tinsel` + `attic` (toy-chute warps, wall gear teeth, tangled tinsel, the hidden loft) (not `Platform`: SDL owns it), `steam`, `press`, `valve`, `roller`, its layout struct `workshop.h`, `level_workshop` and `game_belts/movers/machines/valves/rollers/workshop/boiler/yoyo`; the mine's earthquake `quake` + `game_quake` (+ `fx_quake`, `sfx_quake`, `render/draw_quake`); Reindeer Stables' `stables` + `level_stables` + `ring` (the paddock's iron rings and the swing) + `game_stables/scarecrows/crows/brutes/rings` + `game_stables_music`; the sky stage's flight: `plane` (the biplane's physics) + `game_flight` (the rule) + `level_sky`; Glacier Slide's ride: `slide_course` (the mountain as data) + `sledge` (the physics) + `slide.h` (its state and events) + `game_slide` (the rule) + `game_slide_music` + `level_slide` | no |
| `player` | `player` + one `player_<ability>` per thing he does (`player_attack`: the controller's one A button picks item, snow or punch), `player_frames.h`, `projectile`, `outfit` (what he wears: the garments' table) | no |
| `npc` | `scarecrow`, `crow`, `brute` (Reindeer Stables'), `fling` (the arc every struck creature leaves the screen on), `penguin` (also the cave's worms: `species`), `snowman`, `bat`, `burrower`, `gull`, `bird` (Aurora Ridge's evil birds), `witch` (her cameo), `sealion` (the lake's), `trundler`, `jumper`, `chugger` (the Elf Workshop's), `freeze` (the Icy Sword's ice clock every creature carries), `enemy_ramp` (the crowd thickening along a stage), `wake` (the snowmen's wake rules, shared by the bats) — anything that acts on its own | no |
| `items` | `candycane`, `boomerang`, `coins`, `fire_lantern` + `fireball` (the Fire Lantern: the pickup and its one fireball), `icy_sword` (the lake's sword, a cane that never wears), `yoyo` (the workshop's Clockwork Yo-Yo, a Fire Lantern-slot item) — anything picked up or collected | no |
| `sound` | `synth` + `chip` + one `voice_<sound>` each; `sfx` + one `sfx_<thing>` each; the soundtracks: `music` (Winter Magic), `music_kit` (the shared bus/tones/pad/reverb/master), `music_tracks` (registry + which plays where), one `music_<place>` per further track (map, house, cave, lake, sky, slide); `dsp.h` — samples and decisions, no output | no |
| `ui` | `font`, `hud`, `menu`, `pause`, `options` + `wardrobe` + `items_page`, on the shared `squares` (opened by both menus), `title`, `worldmap` — menu/HUD/logo/map *logic and pixels*, no SDL calls | no |
| `presentation` | `fx` + one `fx_<thing>` each, `wind_down` (the workshop's machinery winding down), `bernie_anim`, `scarf`, `tilestyle.h` — read-only observers of the game | no |
| `render` | `sprites` + one `sprite_<thing>` each; `render` + one `draw_<thing>` each; `render_menu` (+ shared `menu_style`), `render_options` + `render_wardrobe` + `render_items` (on the shared `draw_squares`; `item_icons` paints the items with `draw_held_things`, the painters of what he holds), `outfit_dye` (the clothes on every picture of Bernie), `sprite_armor` + `map_armor` (the knight armor), `sprite_hat` + `draw_hat` (his hats, laid over him), `render_worldmap` (+ `map_land`, `map_props`, `map_scenery`, `map_bernie`, `map_hat`, `map_aurora`: the map's island, prop atlas, placements, mini Bernie, his hats and northern lights; the map's animated things are `draw_map_aurora/waves/marker/banner/caption/birds/sea_life/skaters/walkers/glints/comet/cloud_shadows/beacon/dust/tally`), `room_art` + `room_pen` + `room_colors.h` + one `room_<thing>` painter each (the living room) and `room_<name>_<thing>` each (the other rooms, table in `room_<name>_art.c`) + `draw_room` (the rooms), `backdrop`, `lighting`, `paint`, `text` | **yes** |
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

