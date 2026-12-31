---
name: menu-and-ui-design
description: Design menus, the pause menu, the title logo, the HUD, bitmap fonts and text rendering for Bernie Max. Use for any start/pause/options screen, HUD element, text style, logo, or screen transition.
---

# Menu and UI design

## What exists

- **Start menu** (`ui/menu`, `render/render_menu.c`): a *real* `Game` world (`game_init_blank` → drawn by `render_world`) with a
  brick-slab staircase (rows `MENU_FIRST_SLAB_ROW` 7 + 2 per step) whose slabs carry the entries START GAME, OPTIONS, HOW TO PLAY, QUIT
  (four fill the height: the lowest slab is set into the ground; a fifth needs another layout).
  **Bernie is an autopilot pressing real buttons** (drops in from above onto the lowest slab, hops up to the chosen entry;
  down = walk off the edge). Scenery: presents + tree + cane (only where there is room), a friendly snowman on the top slab.
  Selected slab: breathing gold wash, glow, blinking arrowheads. No caption panel (removed by the user: entries are self-explanatory).
- **Title logo** (`ui/title`): "BERNIE MAX" in a bespoke display face (rounded-box/stroke letters rasterised at 28/34/38 px),
  chrome face (hard horizon, bevel), extrusion (crimson under ice BERNIE, blue under fire MAX), snow caps, icicles, ink
  outline, dithered halo, diagonal shine sweep every 5 s, twinkling glints, letters rain in with bounce and snow bursts.
  Subtitle "AND THE RESCUE OF SANTA CLAUS" in the 5x7 font sheared (`TextStyle.slant`), gold chrome, climbing slightly right.
- **Pause menu** (`ui/pause`): Esc → CONTINUE / (MAP) / OPTIONS / MAIN MENU over the dimmed frozen game; game/fx not advanced, boomerang whirr
  silenced, music continues; Esc again = Continue; closing the window quits.
- **Options** (`ui/options`, `render/render_options`; 2026-12-29): one list opened by the start menu and the pause menu alike (`Menu.options`, `Pause.options`). A new option is a row in `OptionsItem` + its label + its page.
- **Items** (`ui/items_page`, `render/render_items`): the wardrobe's layout (both are on `ui/squares` + `render/draw_squares`: change the look there, once), every item (the fan shown open, the user 2026-12-30) of `items/stage_item.h` after a square for his bare hands, grey and refused (the map's low bleep) until found, its name over the squares. The pictures are the game's own held items (`render/item_icons`).
- **Wardrobe** (`ui/wardrobe`, `render/render_wardrobe`): squares, **5 to a row, scrolling** (the user), a section per piece; each square is the real Bernie trying that garment on with the rest of what he wears; choosing wears and saves it at once.
  A new colour is one line in `player/outfit.c` (exact tones, no layout to touch); a new *shape* of garment needs art, not only a dye (`render/outfit_dye`).
  Hats are such art (nine, 2026-12-29; the first square is no hat). A new one, approved on `make art-sheet STAGE=wardrobe` first: a row in `Hat` + `k_hats` (`player/outfit`), its side and back in `render/sprite_hat.c`, its small one in `render/map_hat.c`, at most 10 px above his head (the squares are sized for that).
  **Costumes** (2026-12-30, the user: items "only available after the player beats the game", the first "a shiny knight armor"): the last section, `OUTFIT_COSTUME`. Grey and refused until `game_beaten` (`world/unlocks`: the last stage is cleared), worn whole over hat, shirt, pants and shoes (the scarf stays; choosing one of those takes it off), saved like any garment. A new one: a row in `Costume` + `k_costumes`, its headpiece as a `Hat` after `HAT_CHOICES`, its pictures as `render/sprite_armor` does it, its little one as `render/map_armor`.
  Whatever draws Bernie's head draws what is on it with `render/draw_hat` (`draw_headwear`: the hat, or his tuft): a new vehicle or pose has to as well.
- **Screen transitions between places** (room/room, house/stage, every stage to come) are ONE thing: the dithered fade in `world/housewalk.c` + `render/draw_transition.c` (see `interior-design`, "Linking places"); the plain `render_fade` is only for a game starting and a stage cleared. Do not add a third.
- **How to play** page (controls), fade overlay (`render_fade`), main loop menu → game → (Main menu) → menu in `src/main.c`
  (`--no-menu` skips; new game after Main menu gets a fresh seed unless `--seed`).
- **HUD** (`ui/hud`): "$ amount" top-right (`HUD_SCALE` 1.0, swell `HUD_SWELL` 1.5 as coins land), respawn countdown digits
  mid-screen (`draw_respawn_countdown`); both are drawn by `render_game`, after `render_world`.
- **Fonts/text**: 5x7 font `ui/font` (A–Z, 0–9, marks), `render/text` with `TextStyle` (face rows gradient, top edge, outline,
  extrusion depth, alpha, slant). The 5x7 font is for labels and counters; the **title deserves its own special face** (user: "the
  game title has to be flashy and special").

## Principles from the user's feedback

1. **Reuse real game assets; don't recreate.** A reference mock is "only a reference, NOT a requirement". Santa-in-a-cage from the
   draft was added and then removed; HIGH SCORES/CREDITS were omitted because nothing backs them. Do not add entries, art or panels
   that don't exist in the game.
2. **Esc/Enter semantics are fixed**: Esc pauses in game (never quits), closes the how-to page, in the main menu quits;
   Enter, the jump keys (Z/Space) and the punch keys (X/J/Ctrl/Alt) choose; Up/W and Down/S move. Keys are data in `platform/keymap.c`; no new keys unasked.
3. **Judge at both ends**: 256 px (`MIN_SCREEN_W`) and 1920x1080 (480 wide, scale 4). Title + subtitle end by y≈64 so Bernie's head
   on the top slab (y≈74) is clear; nothing may touch (subtitle words need a gap; info panels must not hide labels).
4. "Flashy and special / wow x1000" for hero UI: big, animated, layered (face, extrusion, outline, halo, shine, particles), not just a font swap.
5. Menu sounds reuse existing sounds (countdown bleep to move, pickup chime to choose); new menu sounds only if asked, via `sound-fx`.
6. Menus are *worlds*: everything alive (snow, Bernie, snowman), nothing static-looking.
7. Time-based animation uses the menu's tick clock (`menu->ticks`), deterministic.

## Procedure for a new screen/HUD element

1. Define purpose and entries (only ones the game supports). Decide inputs (existing buttons: up/down/confirm/back) and outcomes.
2. Logic in `include/ui/<screen>.h` + `src/ui/<screen>.c` (SDL-free, ticks, selected, events, outcome; test in `tests/test_<screen>.c`).
3. Drawing in `src/render/render_menu.c` (or `draw_money.c` / `draw_countdown.c` for the HUD, one `draw_<thing>.c` per element) reading the struct, using `text.c` helpers and existing palette/panel styles
   (red/navy/gold borders). SDL textures built once (e.g. `MenuArt` for the logo) and destroyed after.
4. Wire into `src/main.c` flow; make sure pause/menu never advance the game; silence loops.
5. Shots `90_menu_*` / `91_pause_*` at 256 and 1920; view each state (entries, selected, transitions, how-to).
6. Memory (README Controls only if the keys change).

## Where it goes

| Part | Files |
| --- | --- |
| screen logic | `include/ui/*.h`, `src/ui/*.c` |
| logo / big text pixels | `src/ui/title.c` (generator), textures + animation in `src/render/render_menu.c` |
| text drawing | `include/render/text.h`, `src/render/text.c` |
| HUD layout (shared by render and fx) | `include/ui/hud.h`, `src/ui/hud.c` |
| flow, loops, fades | `src/main.c`, `src/render/render_menu.c` |
| input for menus | `include/core/input.h` (`BUTTON_CONFIRM`), `src/platform/keymap.c`, `src/platform/platform.c` (`escape`/`quit` events) |

## The world map's show (2026-12-09)

The map is the showpiece screen: each living thing is its own `draw_map_<thing>.c` (`aurora`, `waves`, `marker`, `banner`, `caption`),
`render_worldmap.c` only sequences them (back to front: land, aurora, waves, roads with glints, props/markers/Bernie by their feet, the
bobbing arrow, particles/snow, money, banner, caption, fade). Rules kept: whole pixels, quantised alpha steps and Bayer dither
(`map_aurora.c`, the baked vignette in `map_land.c`), nothing smoothed; everything is a function of the map's clock (`fx.time`), so
a shot at a time is reproducible. Add life = a new file + one line. Check at 256 and 1920 wide. The user's own display is the **1920 one** (480 px
logical): ~110 px of sea on each side, so sea life matters most there (`MapSeaSpot`s from `map_land`; none fit at 256). Busy layers
(2026-12-09): gulls, sea life, skaters, road walkers, ice glints, comet, cloud shadows, beacons, dust, tally. Write them so every line runs at any
clock time (sizes and alphas go to 0, no `if (visible)` around drawing) or a shot may never reach it: `render_shots` takes the map at 0, +4.5, +9, +13.5 s
(`92_map_*_i/j/k_later`). Dark art on the dark sea is invisible: outline white-on-white (polar bears) and light-rim dark things (whales).

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every new menu/HUD state and key path is run by `test_menu.c`/`test_pause.c`/`test_worldmap.c`; every draw branch by a shot (blink on and off, open and closed).
