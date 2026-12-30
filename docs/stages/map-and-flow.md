# The map, stage flow, saves, controller and rules that cross stages

(Moved from CLAUDE.md on 2026-12-21. Read before touching this; add new decisions here, not to CLAUDE.md.)

- **Nothing ever just vanishes: a dead boss stays** (2026-12-13, the user: "once we kill a boss, he doesn't just vanish... they stay where they died, without disappearing from the screen... Bernie just walks past them (in front of them), without touching them"): the Cannon Tank's last mode is `TANK_WRECKED` (was `TANK_GONE`), drawn scorched and still for as long as the level lasts (`draw_tank.c`, `WRECK_SCORCH`; its lights out, the core open, no animation), behind Bernie (`render.c` draws it before him), with no hit box, shove, strike or freeze (`tank_touching`/`tank_strike`/`tank_freeze` ignore it). Rule for every boss to come (`stage-design` class rules). Judgement call to confirm: only bosses were named; ordinary creatures still leave the screen as the user's earlier rules say (struck creatures are flung off; `game_fling`).
- **Every item he finds is his for good** (2026-12-29, the user: "bernie will never exchange one item for another anymore ... he will just pick up the new one, which is automatically activated. if the player wants the old item back, he can go to Options -> Items"; "this does not apply to candycanes"; it superseded 2026-12-10's "put back where he fell" and 2026-12-23's two places for a lying item):
  the fourteen of `items/stage_item.h` go in his bag as they are picked up (`Game.items_found`, `Carry.items`) and are written to the save file at that moment (`"items": { "found": ["boomerang", ...], "held": "boomerang" }`, by key). OPTIONS > ITEMS (`ui/items_page`, in the start and pause menus) shows all of them, grey until found, and puts one in his hand (`game_take_in_hand`).
  A candy cane is not one of them: it is stuck in the ground where the thing he takes stood, beside him when he takes an item from the menu, or beside the pit he fell in.
  Judgement calls to confirm: the Icy Sword counts as an item; the first square is his bare hands (for snowballs); a fall no longer costs him the item; the one in his hand is saved, so a new session starts with it; items found before 2026-12-29 were never recorded and have to be picked up again.
- **The stage's own item is always there, whatever he brings** (2026-12-23, the user: "if bernie carries an item from a previous stage onto the next one, the new stage's item never appears"), except the very one that is in his hand (`carry_apply`). One he has found but does not hold lies there all the same, and taking it activates it.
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
- **What Bernie wears goes with him everywhere** (2026-12-29, the user: "select what Bernie wears throughout the game, across every stage ... at any point in time ... store the player's selections in the JSON file"): OPTIONS > WARDROBE is in the
  start menu and in every pause menu. `closet_wear` (`main.c`) repaints him and writes the save the moment a garment is chosen (`"wardrobe": { "shirt": "blue", "hat": "crown" }`, by key, only what is not his own); the map's little Bernie is dressed each time
  the map opens. The map itself has no menu: Esc there goes to the start menu, which has it. In the options the controller's Start goes back a page (it has no Esc).
- **What beating the game gives** (2026-12-30): the wardrobe's COSTUME section, first the knight armor (visor up and a mustard plume, both the user's choice). "Beaten" is the last stage cleared (`world/unlocks.c`), so nothing new is saved for it and games beaten before count;
  a stage played with `make stage` clears nothing in the save, so it unlocks nothing. The costume he wears is in the save like his other clothes (`"costume": "knight"`), and is dropped on reading if the game is not beaten.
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
