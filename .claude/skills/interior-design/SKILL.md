---
name: interior-design
description: Recreate or change an indoor place (a room of the user's house, a house, any interior) as a flat platformer scene in Bernie Max: reading photos, scale, tidying, furniture as platforms, pieces and painters, narrow rooms, the foreground layer, one-way platforms, linking rooms, and how to check them. Use for any request about a room, furniture, decor, doors, windows, or the house.
---

# Interior design for Bernie Max (rooms of the house)

The first stage is the user's real home recreated room by room from their photos (`~/Downloads/IMG_47xx.jpeg`; the mapping photo -> room is in the README "The house"). Rooms: living-room, staircase, upper-staircase, bedroom, playroom, kitchen, linked into one house by `make stage STAGE=house` (`--stage house`, `world/housewalk.c`; the first stage always begins there, in the playroom, cleared or not: START GAME opens the map, Enter on stage 1). Rooms are **fixed hand-made scenes: no randomness, ever** (user, 2026-12-07).

**Run `first-try-quality` gates H (compactness), I (every piece traces to a photo), J (traversal matrix and held keys) before showing a room.** The house's first pass drew rooms too wide and too empty (`bring everything closer`, four times), invented things (a radiator cover, a piano, a second door), left ragged curtain ends and a visible sink basin, and shipped stairs that could not be walked past.

## How to read a photo

1. Look at every photo of the room (Read tool) and list what is *there*, then decide what is *clutter*: the user asks for rooms **tidied** ("some of these rooms are a mess"): no toys on the floor, no laundry, a made bed; keep the things that make the room itself (the door with its sidelights, the banister, the cabinets, the window, the picture).
2. Pictures on walls: redraw them by hand in the game's style from the better photo the user sends (a few readable shapes, never a high-resolution copy).
3. A thing the user says "does not exist" or "remove" is removed completely: painter, kind, piece, solid blocks, tests (no dead code: the 100% coverage rule). When a phrase is ambiguous (a "big something under the window" = the radiator cover I had added), say how you read it in the report.
4. Flat classic platformer side view: never realistic, never isometric, "modern pixel art" in the game's palette/outline/dither rules (`art-style-consistency`).

## Scale and what Bernie does in it

- Bernie is 22 px (12 wide); the room is 224 px tall (14 rows of 16 px tiles, floor top y=192). Furniture is drawn at about **two thirds** of real size (a door is 103 px, not 154): the user chose "about 65%". All rooms use the same scale. `RoomPiece` has `w,h` (shown) and `dw,dh` (the size the painter lays it out at); the pen maps one to the other.
- Furniture is **platforms**, with tile-aligned heights: 1 tile = a hop, 2 = a jump, 3 = barely (his jump is 50.4 px; 48 px is the highest tile top he can reach, by 2.4 px). Measure the real jump from the physics (`PLAYER_JUMP_HEIGHT`), never guess.
- What he can walk in front of (a dresser, base cabinets, the steps seen from the floor) is **scenery**, not solid. What is a ledge he lands on from above but passes from below or the side is a one-way tile (`TILE_SHELF`, '=': kitchen counter, staircase steps and gallery). Never make him bump his head on a counter ("he should walk freely in front of it, but if he jumps he should go through it and stay over it").
- Stairs need risers: while he is up on the steps the steps block him sideways (he must jump to the next one), on the floor he walks under them; see `pc-npc-movement` ("planes").
- A bot that only runs and jumps must reach the room's exit; a pure walker must not reach it unless the room is meant to be walked. Every solid is painted, every painted platform solid (`tests/test_room_<name>.c`).

## The pieces

A room is data: `src/world/room_<name>.c` (ASCII solids: '#' floor, 'B' furniture, '=' one-way, 'P' start; and `RoomPiece`s in painting order, back to front, in pixels) exported by a small accessor `room_<name>()` (gcov cannot measure a data-only file). Painters: `src/render/room_<name>_<thing>.c` (one per thing), listed in `room_<name>_art.c`'s table, kinds from `ROOM_KIND_<NAME>` + n (100 per room). New decor = new kind + painter + table row + piece + tests (`tests/test_room_<name>.c`, `tests/sdl/test_room_<name>_draw.c`) + a view in `tools/room_views_<name>.h`. Reuse the shared painters (wall, floor, door, window...) before adding a one.
- **Where the room ends**: a room may be narrower than the screen (>= 256 px): centred with black on both sides; the walls, skirting and floor run to the edge so the end looks intended. "The scene ends right after the door/switch/cabinets" means shorten `cols` and re-lay the pieces (all inside the room: `test_house`).
- **In front of Bernie**: `ROOM_FRONT(...)` pieces are painted in a second picture drawn after him (banisters). Whether they are over him depends on where he stands (`fx_front_layer.c`): over him on the stairs, behind him on the floor.
- **Numbers the user accepted** (start from them): scene ends <= ~20-25 px after the last door/switch/cabinet; the room begins ~50 px after the door; neighbours <= ~16 px apart; upper staircase 20 cols, kitchen 41, staircase 38. The upper staircase was cut by about 30% on request and then again twice: do that walk-through and cut yourself before showing.
- **Plan table: piece -> evidence in the photo.** No evidence, no piece. Cloth, cabinet runs and handrails end clean and straight; nothing may show the inside of a sink; a run of cabinets has no gaps.
- **A mode he can enter (stairs) is a matrix**, not a rule: floor / each step / gallery x walk, jump, hop with the key held, duck, walk off either end, both routes of a fork. The bugs the user found one by one (cannot walk past; falls through a step; handrails over him underneath; jumping in front of the stairs must do nothing, jumping at the entrance climbs) were all cells of it.
- **Closing the gaps**: "bring everything closer", "no gap between the cabinets": the user counts walking and bare wall as defects; check neighbours' spacing (a few px to ~16 px) and that an end has only a short bit of wall.
- Doorways that lead somewhere are links (`housewalk.c` tables: sides and doors), not decor; a door the user says "doesn't exist" has no link.

## Linking places: the one transition (2026-12-08, the user: "we'll use that one transition throughout the whole game")

Every move between two places is `world/housewalk.c`: the screen fades out to black in a Bayer-dithered fade (`HOUSEWALK_FADE_SECONDS`, `render/draw_transition.c`), the next place is built (`game_enter_room` / `game_enter_stage`, `game_enter.c`), it fades back in, with `SOUND_ROOM_SHIFT`, and money/cane/boomerang go along (`Carry`). **Never write another fade or another way to change place**: add a row.
- a **side** of a room: a row of `k_exits` (which side leads where, the side he appears on, the height of his feet);
- a **door**: a row of `k_doors` (Up in front of the doorway piece; `trim_left`/`trim_right` when only part of the piece is the way through, like the kitchen's open leaf, with its pixel numbers as shared `#define`s that the painter `_Static_assert`s);
- a **stage**: a door with `to_stage` (a key of `world/stage.c`); the same row is the way back (the stage's far left leads to that door, in front of it, looking into the room). A level cannot be told apart from a room by `game->room` (0 is a real room): use `game->indoors`/`game->stage`.
- Entering a place is a **cut** for the observers (`fx_update`, `sfx_update` resync on `room_entries`), or the old place's canes and penguins make a burst of ghost sounds: a new kind of place must not skip this.
- Keys held through the fade count; only a link that arrives on the side he left by, and coming out of a door with Up held, wait for a release. State every entry side in the report: they are the user's wiring, and the upstairs ones were a judgement call.
- Test it as the bot does: `tests/test_housewalk.c` (walks the links), `tests/sdl/test_sdl.c` (the whole flow with the harness steps `STEP_ENTER_ROOM` / `STEP_PLACE`).

## Checking (never say "looks great" unseen)

`make stage STAGE=house` to play the whole house (rooms are no longer started alone; `render-shots` still takes a room key to look at one); `SDL_VIDEODRIVER=dummy ./build/render-shots build/room room [KEY]` -> `3x_<room>_*.bmp` (pano at 2x, then Bernie at each view) -> PNG with PIL (`python3 -I`) and look, zoomed. Look at: each new piece in context, Bernie in front of/behind each overlap pair, both ends of the room, the route. Sounds/feel of play cannot be verified by Claude: say so.
