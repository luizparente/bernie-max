---
name: stage-design
description: Build a whole new playable stage of Bernie Max (the sixth stage onward; Ember Caverns, Glimmer Lake and the flying Aurora Ridge are built) end to end - the stage row and key, the theme, the generator part, hazards, enemies, weapon or item, look, music, the way in from the stage before and the map node, testing flags, saves and carry, and the checks that make it fair. Use when the user says "let's do the next stage/level", names a planned stage, or asks for a new theme.
---

**Art consistency is a hard rule (2026-12-10):** a new stage reuses the Frozen Forest's painters and sprites (backdrop parts, `tree_paint`, the same cloud/mountain functions, the same creature style), changing only palette and content; see `art-style-consistency` "One art style across every stage, no exceptions". **Items he loses always go back to the nearest free floor to where he fell** (`game_fall.c`); a new carried item joins that rule and `Carry`. A stage's ground may be a single flat material (the lake is 100% ice): floating things provide the vertical play, **each height reachable from a lower one**.

# Stage design (level creation, end to end)

**Read `first-try-quality` first.** Glimmer Lake needed a second round of eight fixes because its first pass skipped gates A-L there (a second art style, creatures
redrawn, sprites cut off, ground read wrongly, stones unreachable, items not generalised). Its gates are part of this skill's definition of done.

## Standing class rules (each was stated by the user for one thing and means *all*; a new stage, creature or item is reviewed against every line before the report)

| Rule (date) | Applies to |
| --- | --- |
| "apply the same effect to all of them": the Cold Cemetery moon's glow (2026-12-23) | every sun, moon, flame, lamp, lit window, bulb and beam: `render/soft_glow.h` (`soft_glow_orb` for a sun or moon, `soft_glow_lit` for windows painted on a surface, `soft_glow_draw` or `lighting_glow` at run time, `pen_pool`/`pen_lamp` in rooms) |
| "every weapon should work across ALL stages the same way, no exceptions" (2026-12-21) | every weapon against every creature and every enemy shot of every stage; its picture and sound too. `make checks` (`watch-*`, `with-*`), `test_breaks.c` |
| "anything that simply disappears is weird and should never exist" (2026-12-21) | everything that ends: shots, ledges, ropes, mounds, houses, doors. A burst, a shatter, a glint, or it stays |
| "places that are too high should have some blocks, or ladders, or something that let them go up there" (2026-12-22) | every ledge, platform, coin and captive: a single jump or a ladder, no puzzle solved. `tests/test_reach.c` (add the stage's theme to it); a ladder stands one tile above its ledge |
| "All items (weapons) that bernie finds still allow him to break NPCs free... and also break breakable walls and blocks" (2026-12-21) | every weapon, current and future, in every stage it can be carried to; any captive (the village's too), present block, frost wall and cracked wall. Gates, panels and curtains worked by a lever or tool are not walls (`TILE_GATE`). `test_breaks.c` |
| "ALL items must also engage with ... levers, and... santa's cage" (2026-12-23) | every lever, valve, switch, cage, ornament and machine is struck through `world/game_thing_blows.h`, never through a weapon list of its own; a new one gets its row in `test_breaks.c` |
| "be at least consistent" (2026-12-23): a fight aid given to one boss goes to every boss | every boss: the same bar (`render/draw_boss_meter`), no added rings or arrows round the creature |
| Nothing arrives after the pole (2026-12-23, "that's a glitch") | every stage ending, even when a brief asked for a set piece there: ask first |
| Far scenery never snaps back (2026-12-23): no `% span` on a parallax offset unless the pattern repeats exactly at that span | every backdrop; `test_finale_draw.c` `test_nothing_far_away_jumps_back` is the model |
| A creature drawn per pixel from shapes is judged at game scale beside the thing it meets (the plane, Bernie) for **size** and for **form**: warm lit side, indigo shadow side, a rim light, contrasting parts, details (the birds were "unfinished", "flat", "way too big", 2026-12-11) | every flying creature, the witch, anything painted through `render/shape_canvas` |
| **A ground tile shows its top (snow, icing, strip, rock top) unless more ground lies directly above it** (2026-12-18, "some parts of the ground dont have snow on them when they're under a box or blocks"): a theme's tile chooser uses `tilemap_is_snowy`, never "is the tile above open"; a block, crate or present standing on the ground does not strip it; a draw test renders the same ground with and without a block over it | every theme's tile sprite chooser (`draw_tiles.c`, `pass_tiles.c`, `wreck_tiles.c`) |
| **Every enemy makes Bernie bounce when his blow lands** (2026-12-20, "all enemies, present, past, and future": no feedback otherwise): a new creature's rule calls `game_recoil_from_blow` where his fist/sword strikes it (or goes through `game_apply_blows`), and gets its row in `test_his_blow_bounces_him_off_every_creature_of_every_stage` | every creature, every stage |
| **Every landed blow of his is heard and, on a creature that survives the first, throws it back** (2026-12-20): the whack (`SOUND_BLOW`) comes free from `game_recoil_from_blow`; a two-blow creature's first blow sets a short, edge-safe knock-back (the walrus ~17 px, "sealions only a little") and its own pain cry | every creature that takes more than one blow |
| **A moving platform never overlaps the floor or any tile, ever** (2026-12-20): catwalks/booms inside the pit's columns, lifts resting ON the floor, floes a row lower; `tests/test_mover_floor.c` sweeps every theme's movers (add the new theme to its loop) | every stage with movers |
| **A scenery prop stands on the floor line, never in a parallax backdrop** (2026-12-20, the floating hut): huts, racks, crates and lamps are world props placed on flat floor (`world/falls_props`) and drawn from the base line up; a draw test proves nothing is painted on or under the line; **nothing is stretched or sheared at run time** (the troopers and walruses are hand-pixelled frames, one drawing per pose) | every stage's scenery and creatures |
| **What the engine lets him stand on or touch is painted** (2026-12-18, the wreck's hoists, booms and icicles were simulated and invisible: he "floated"): a stage that reuses another stage's machines (movers, icicles, belts...) calls a painter for them in `render.c`, and a draw test proves each field is painted; a warning that is a screen-edge shape is a glitch to the user, use a sound or an effect at the thing | every stage that borrows a field from another |
| **Claire joins every fight** (2026-12-13): a new creature gets her fist wired in its `game_<creature>.c` (`game_claire_fist`, one block after Bernie's) and its touching probe added to `game_claire_foe_in`, plus a row in `test_claire.c`'s creature table; a new stage works with her present (`carry_apply` brings her; she is hidden and not updated while the plane flies) | every creature, every stage |
| **Nothing floats and nothing hangs** (2026-12-20, the Snow Fort's wall heraldry, hanging banner and wall lamps): a lamp stands on a wooden pole planted in the ground, a banner on a pole, a board on posts; scenery props stand on the floor with a footing and no two overlap (`FORT_PROP_APART_COLS`) | every stage's props and backdrop |
| **Snowballs and thrown canes hurt every creature** (2026-12-20, "you again forgot to make snowballs hurt enemies"): the projectile pool strikes each new creature (`game_strike_<stage>_with_projectiles`), with a test per creature | every creature, every stage |
| **A moving platform never overlaps the ground and is painted where he can see it** (2026-12-20, the fort's sliding blocks went into the banks and under the water): its whole rect (slab + hanging body) is checked against the tile map over two cycles on every seed; it sits flush with the banks at the ends and is drawn after the water | every `Mover` a stage lays |
| **A held item sits on his body, not beside it** (2026-12-20, the shield): the shield's centre is on his torso, half of it over him; a shield that is raised breaks presents like a fist | every item in the lantern slot |
| **A door, gate or machine part that goes away moves out of sight, it never pops** (2026-12-20, the portcullis "simply vanishes... should retract back up towards the ceiling"); **a thrown thing breaks up where it hits** (a wall, the floor, him or his shield), and **an effect is clipped to the object it belongs to** (cracks past a ledge) | every gate, bridge, lift, projectile and crack/stress effect |
| **What stands on the ground has no ink line under it** (2026-12-20, "everything that's stuck to the ground has this black line under it"): its outline is cut at the floor line so the snow shows under the footing; a draw test asserts no ink on or under the floor row | every prop, machine and cell that stands on a floor |
| **A boss never vanishes** (2026-12-13, "nothing ever just vanishes here"): when it dies it stays where it died, painted behind Bernie, scorched and still, with no hit box, no shove and nothing to stop him: he walks past it, in front of it. Its last mode is `WRECKED`, never `GONE` | every boss (the Cannon Tank now; the Baron's wreck, any boss to come) |
| **The ground is drawn the same whatever stands on it** (2026-12-19, the user twice, angry: bay ground went dark deep-ice after he broke the crates on it; the mine's too): a tile's picture comes from its place, never from a breakable block over or beside it; `tests/sdl/test_tile_uniformity.c` removes every present in every built stage and compares every ground tile | every stage's tile reader (`*_tiles.c`, `draw_tiles.c`), every new breakable block |
| Money is always kept: across stages, the map, sessions, falls (2026-12-09) | every stage, every hazard, every transition; the map shows the counter |
| **Every item** he finds is his for good: no swap, no loss in a fall, in OPTIONS > ITEMS and in the save file (2026-12-29); only a candy cane is put back on the nearest free floor | any future item: a row in `items/stage_item.c` and in `k_kinds` (`player/player_hands.c`), its place in `k_at` (`render/item_icons.c`) |
| Net new music, net new sounds per enemy verb, net new sounds for the item (2026-12-09) | every stage |
| No snow thrown in the house or the cave: `Player.snowless` (2026-12-09) | every indoor or non-snow place |
| Every striker handles every creature: fist, boomerang, fireball, sword, Yo-Yo, airborne somersault (2026-12-09; the Yo-Yo joined 2026-12-11: `game_yoyo_blow` + `game_yoyo_landed` in every `game_<creature>` rule) | every creature, every weapon |
| A struck creature stays gone until its own comeback rule; none placed on another (2026-12-09) | every placer |
| A fixed random roll at spawn (colour, size, wake delay) is rolled in the `*_add` function (2026-12-07) | every creature |
| 100% the forest's art style (painters, outline, tones, eye language); only palette, weather and content change (2026-12-10) | every backdrop, tile, creature, effect |
| A state of a creature is drawn on the creature itself, never a box round it (2026-12-10) | frozen, burning, hurt, any new status |
| Hazards keep a window to cross; breakables are never the only way; gaps >= 2 columns, stones >= 2 wide (2026-12-09) | every generated hazard |
| Every placed platform is reachable from a lower one (2026-12-10) | floating stones, stairs of stones |
| Enemy density ramps +50% along a stage and restarts each level, snowmen excepted (2026-12-09) | every new placer calls `enemy_ramp_gap` |
| Every stage has a key and `make stage STAGE=<key>`, ids never change (2026-12-08) | every stage |
| One transition (the dithered fade) for every change of place (2026-12-08) | every link |
| A picture box covers the farthest pixel of every pose (2026-12-10) | every painter of a creature: see `first-try-quality` gate C |

**Art gate before the report**: the style match sheet (forest asset next to each new asset) and the pose sheet of every creature at game scale, looked at and criticised twice (`first-try-quality` gates A, B).

Ember Caverns (2026-12-09) was the first stage built this way; this is what it taught. `scenario-design` explains the generator and the
scenery rules, `character-design`, `items-and-weapons`, `music-track`, `sound-fx` and `visual-effects` cover the parts. **This skill is the order of
work and the list of things that were forgotten or refused the first time.** Read it before the first line of a new stage, and read the
"What the user rejected" table: each row cost a round of the user's time.

## Art first, approved before anything is built (2026-12-21, the user)

The order for a new stage is **art -> the user's OK -> behaviour**. Do not write levels, AI, sounds or music until the art is approved.

1. Set the stage's row and theme in `world/stage.c`.
2. For every creature, prop, pickup and captive write only what is needed to paint it: the struct and `*_add` it takes to stand one up, and its painter.
3. Register them: `tests/foes.[ch]` (enum, `k_foes`, the put/struck cases), `tests/checks/painters.c`, `tests/checks/catalogue.c`.
4. `make art-sheet STAGE=<key>` writes `build/art/<key>.bmp`: the approved art on top (penguin, bat, bird, pine, Bernie), the new art below, each at 3x on a light and a dark ground.
5. Look at it yourself and fix what you would be told to fix (two rounds, `first-try-quality` gate B). Then give the user the sheet's full path, name the one or two weakest pieces, and **stop until they say OK**.
6. After the OK the art is frozen: build the rest, and `make checks` must pass with no new line in `known_failures.txt`.

The sheet shows each thing alone, still. Animation, scenery and how it reads in the level still need shots (`verify-visuals`).

## 0. Before building: write the stage down (in the plan, then the report)

One line each, no gaps: the **key and name** (kebab-case key, ALL-CAPS name on the map; the user renames: `crystal-cave` became `ember-caverns`, check the README
"Planned stages" table first and avoid two names that say the same thing, e.g. "frozen" twice), the **mood and palette**, the **new constructs** (hazards or tile
kinds the forest does not have), the **new enemies**, the **new item or weapon**, the **music** (its mood, its key), the **way in** (what the stage before shows near
its end), the **difficulty** and the **one thing it does to the player's hands** (is there snow? what do Shift/Ctrl/Alt do?). When the user's brief is
already this list (it was), restate it back as the checklist you will tick; do not ask what is answered.

The user asks for **net new** things for every stage ("net new scenario constructs, net new enemies, one net new weapon"). Do not reskin the forest.
A stage is judged on whether it plays and looks like a different place.

**The audio checklist is not optional (the user's standing rule, 2026-12-09, asked after Glimmer Lake):** every new stage has (1) its own **net new music track**, (2) **net new sound effects for each enemy** (every verb: notice/wake, move, attack, hurt) and hazard, and (3) **net new sound effects for its new item/weapon** (pickup, swing/use, effect on a foe). Write all three into the plan in step 0 and tick them in the report; never reuse the generic pickup/punch or another creature's voice.

## 1. The order (each step ends with its tests green; the full `make` gate takes minutes, so run it after every few steps and always before the report)

1. **Plumbing and the test flag first**: a `world/stage.c` row (key, name, difficulty, `coming_soon` dropped, `StageTheme`), `LevelParams.theme` through
   `Level.theme`/`Game.params.theme` (`level_params_for_theme(theme, difficulty)` is where a theme's numbers live, never in `level_params_for_difficulty`), and
   `make stage STAGE=<key>`. Then every later step is playable the minute it exists. The user asks for the flag in the first brief ("dont forget to add the stage flags").
2. **Generator**: `level_generate` branches on the theme and the forest path must stay **byte-identical** (`make dump` before/after for several seeds and difficulties; do
   it in the first step and keep the script). New parts are `level_<part>.c` with **their own RNG stream** (`rng_hash(seed ^ CONSTANT)`), placed so that adding
   one never reshuffles another. Things that look for `TILE_GROUND` from the top of a column (placers) must run before a ceiling or anything that covers the ground.
3. **Hazards** (pits, fields, spits...): sizes are clamped by what the jump can do (`level_limit_*`), every hazard keeps **a window to cross** (the lava spits never come
   closer than 1 s: the user asked), and the **bot test** (`test_levelgen.c`) must finish every generated level at every difficulty, with the hazards that
   the bot cannot dodge switched off *in the test* (`lava_spits.percent = 0`). Presents are never the only way across (they break); a gap he must jump is never under
   two columns wide and a stone he must land on is never a single (see the table).
4. **Enemies** (`npc/`): placement by gap (`col += gap`), counts per level **measured over 40 seeds and reported** (never "about"), their pools sized so the thickest end of a
   level is not cut off (`MAX_*`), no two on the same spot, every striker handles them (fist, boomerang, fireball, somersault), a struck one **stays gone** until it is
   legitimately back (a banished enemy must not come back stunned where it was hit), and the density knobs live in `tuning.h`.
   The crowd thickens along the stage by `enemy_ramp_gap` (+50% at the end, **starting over at the base density in every level**, snowmen excepted): a new
   placer calls it too.
5. **Weapon or item**: `items-and-weapons` (the one-hand rules). Decide **every key** it answers to in the brief's words (Shift, Ctrl and Alt all fire the Lantern) and
   what stays (Ctrl/Alt still punch without it), and where **no snow** applies (`Player.snowless`: the house and the cave).
6. **Look**: tiles in their own `sprite_<theme>_tiles.c`, a backdrop file, glow through the cracks etc.; the fall hazard drawn **in front of Bernie** when he falls into it
   (`draw_lava`); effects `fx_<thing>`; every new thing gets a sound in the same change (`sound-fx`). Shots, then LOOK (`verify-visuals`).
7. **Music**: its own track on `music_kit` (`music-track`); it must open at full presence (the user found the cave music slow to begin), the fades are 0.1 s in / 0.3 s out,
   and the house stays in a major key.
8. **The way in, on both sides**: the stage before **shows** where this one begins (the forest has a scary cave mouth after its pole: `draw_cave_mouth.c`, scenery,
   forest theme only), and the **map** gets the node and its landmark (`worlds.c`, `render/map_scenery.c`); the stage is **locked until the one before is cleared**.
   Clearing it saves by key and **starts the next built stage at once** (`stage_next`; the map only from the pause menu or after the last built stage).
9. **What he carries**: money is **always kept** (across stages, the map and sessions: `Carry`, the save file's `"money"`), every item he has found rides in `Carry` and the save file, and a fall
   costs him none. Make a new one a `StageItem` (`items/stage_item.h`): the rest follows from it.
10. **Docs and skills in the same change**: README (only the stage list), memory note (mechanics), `docs/stages/<key>.md` (stage notes and decisions), `docs/layout.md` (module tables), the skills this touched,
   memory (decisions with dates and the judgement calls). Superseded rules are replaced, not kept beside the new ones.

## 2. What the user rejected (each is now a rule)

| Said | Rule |
| --- | --- |
| "Fire Ring" -> "make it a Lantern" ("makes more sense with him holding a lantern") | Name a thing for what he *holds*; a rename touches code, tests, docs, memory, sounds and shots together. |
| bats "look terrible... like a vampire head flying around... redesign from the ground up" (but keep the ears hanging out of the ceiling) | A creature is judged **at game scale in every frame**. Redesign = new silhouette, keep the idea the user praised. Look at asleep, waking and diving frames side by side before showing. |
| snake: "I'm not sure I like this new snake design. The previous concept was better (like a caterpillar)... slightly better" | **Revamp keeps the old concept** and improves it; never swap the concept for a new one. When the user says "revamp X", keep what they did not name. |
| two snakes spawned at the exact same place | Placers check each other's columns and a minimum spacing; test the placement over many seeds. |
| a struck snake sent off-screen came back stunned where it was hit | Banished stays banished until its own comeback rule; test the state after the screen edge. |
| the respawn drop stayed above the ceiling | A dropping body comes through a roof (`dropping_in`); test a respawn under every ceiling shape. |
| "make sure there's at least a 1 second window between the flames" | A hazard that fires on a clock has a minimum gap, as a constant, tested. |
| wide lava: "blocks above it are doubles, not singles... gap at least a double too" (2026-12-09, after "single blocks and/or presents") | Stones are 2 wide (`LAVA_STONE_COLS`), gaps >= 2 (`LAVA_GAP_FLOOR_COLS`), the last gap never exactly 1, and no present inside a field (it cuts a gap into singles). Test every length x every gap range, not 12 seeds. |
| "frozen forest should always start inside the house, not only on first play" | A rule that depends on progress (`!cleared`) must be asked about: say the reading, make it one line. |
| "the music for the caverns take a few seconds to begin" | Measure the time to the first note: render order, fade length, and a bare first bar all count. |
| "the map can still be much improved... WOW x1000" | Go bold, but **say which additions the user did not name** (the stars tally was one) and keep each in its own file so it can go. |
| "number of enemies is good now" then "starts as is, +50% at the end, linear... DOES NOT continue to increase... counter resets" | Restate the rule with its edge cases (start, end, next level, snowmen) in the plan; prove each edge with a test (`test_enemy_ramp.c`). |
| lake: stones "too high... stones at lower levels first so Bernie can go up" | A stone is placed only if a lower reachable one is within his jump; assert reachability of every floating thing, not only that the bot finishes (`first-try-quality` G). |
| lake: "50% of the ground must crack, AND IN ADDITION 20% with a sealion", then "down to 10%" | Name what each percentage is *of*, measure it over 40 seeds x 3 difficulties and quote it; a correction changes only the named knob (`SEALION_AMBUSH_PERCENT`). Raise pools (`MAX_*`) with it. |
| lake: sealion breach and wake "cut off around all edges", then the gull's top | Box >= farthest pixel of every pose + 2 px, plus a border test over every state x phase x facing (`first-try-quality` C). |
| lake: "the seagull is way too big, same size as before" | A redesign freezes size, hitbox, counts and sounds unless named (`first-try-quality` E). |
| lake: the whole look "sucks", ice cube round frozen foes, new clouds/pines | Reuse the forest painters, show the match sheet, a frozen creature is the creature itself turned blue (`art-style-consistency`). |
| "the rule for EVERY item": lantern, then boomerang, then sword respawn where he fell | A rule stated for one item is a class rule: grep every sibling, one test each, add to the class-rules table above (`first-try-quality` D). |
| "I hope you didn't forget: music, enemy sounds, item sounds" | Section 0's audio checklist is ticked in the plan, by SOUND_* id, before the first line of code. |
| the player's JSON save vanished on rebuild ("keep the JSON file when you rebuild") | The save lives beside the executable: tests must never share it (the SDL test has its own folder), `make clean` keeps it. Never delete it; if it is lost, recreate it as the user states. |

## 2b. What Glimmer Lake (stage 3, 2026-12-09) added to the method

- **A new surface rule is a `Player` fact, not a state**: `on_ice` (from the tile under his feet) switches the run's accel/friction numbers (`ICE_*` in `tuning.h`); every
  tile kind that is "solid but different" needs its row in the physics, `draw_tiles`, `dump_level` and the bot test.
- **A hazard with a clock** (`world/thin_ice.c`) keeps its clock in a `*Field` found from the map at load (`thin_ice_scan`) and exposes per-tick `events` that the fx and sfx observers read; the *rule* that
  starts the clock is its own `game_<rule>.c`.
- **A status that every creature can have** (`frozen`) is one shared clock (`npc/freeze.[ch]`) plus one painter (`draw_frozen.c`) that takes a box: a new creature gets it with three lines (`freeze_tick` in its
  update, `*_freeze`, `draw_frozen` after its painter) and an `FROZEN`/`THAWED` event; `fx_frozen.c` and `sfx_ice.c` are the one place that listens.
- **A big creature is built per pixel at draw time** (`draw_sealions.c`, `draw_gulls.c`: capsules and ellipses in a skeleton frame, outline by distance) from a `*_pose()` struct, like the bats: states
  stay clean at every angle. Judge it at game scale in every state against the approved ones; the first sealion read as a wolf (pointy ears, long muzzle) and needed a round head, blunt whiskered muzzle and light flippers.
- **An item variant that reuses a slot** (the Icy Sword is a cane with `hits_left >= ICY_SWORD_HITS`) means the *sprite id* is chosen at draw time (`sprite_icy_*` in the cane's slots and grips) and every
  wear/throw rule gets one `player_sword_is_icy` guard; do not add a second pickup system.
- **Storm weather** is `Fx.storm` easing 0..1 from the theme (`fx_set_storm`); raise `FX_MAX_FLAKES`, keep the calm stream's flakes exactly as they were (a storm's extra flakes come from their own RNG stream).

## 2c. What Aurora Ridge (stage 4, 2026-12-10) added: a stage that is not a walk

- **A stage can change the genre.** The sky stage is a **theme with its own rule**: `LEVEL_THEME_SKY` builds an empty level and `game_update` hands the whole tick to `game_update_flight` (`game_flying`), so none of the ground rules (physics, penguins, items) run. Everything the presentation reads
  keeps working because **Bernie's body is seated** at the cockpit every tick (`game_flight_seat_player`): his anim, scarf, tuft and the stage-clear fireworks needed no special cases. Reuse this trick for any vehicle or mount.
- **Vehicle feel is a few named knobs and a spring**: `steer()` approaches a target speed (accel against the motion, drag with no input), an idle **weave** of two non-repeating sines keeps it alive, and tilt is an underdamped **spring** whose rounded value picks one of N **pre-rendered rotated sprites** (paint by sampling the shapes through the rotation, never by rotating a bitmap). Test it numerically (overshoot, steps visited, per-tick jump) as well as by shot.
- **A loop that follows a state needs a slot**: engine and wind are `SoundLoop`s in `Sfx`, `AUDIO_MAX_LOOPS` was raised, and anything left sounding must be silenced when play is left (`audio_silence_loops`). Loops are built from sines at whole cycles of the loop so the join cannot click.
- **A rock track needs the kit, not a copy**: the guitar went into `music_kit` (`kit_guitar_tone`, with its DC blocker) and the drum DC offset into `mix_remove_dc`; both tested in `test_music_kit.c`.
- **Moving a painter between files is a pure move**: the forest's aurora went to `backdrop_aurora.c` with a byte-identical `make shots` before/after; the sky then calls it with a lower alpha.
- **Order changes touch the map**: inserting a stage moves the later ones (`stage.c` rows, `worlds.c` comments, `map_scenery.c` props); grep the keys in `tests/` too.

## 2d. What the Elf Workshop (stage 6, 2026-12-11) added

- **Machines are fields with a clock and `events`** like thin ice: `belt`, `mover`, `steam`, `press`, `valve`, `roller`, each a `world/` pair, each stepped by its own `game_<rule>.c`, each with an `fx_`/`sfx_` observer reading its per-tick `events`.
- **Never name a type after an SDL one** (`Platform` clashes): moving platforms are `Mover`.
- **A brief's "must" items come back**: the Elf Workshop first shipped without chute warps, lives, gear platforms, the tinsel ceiling and the hidden route, and the user answered "you must build these concepts from the brief" (2026-12-12). Build every named construct, or ask once (the lives question) and record the answer; never ship a stage with named constructs "not built" without the user having said so. Things placed last (warps) take the free spots with a callback so the earlier densities do not move (measure before/after).
- **A brief's warp = the one fade**: an in-stage teleport is a `Way.by_warp` of the house walk, never a new transition.
- **A stage with no boss ends at the standard pole** (the user, 2026-12-12: the workshop first ended at a belt and the pole was "nowhere to be seen"): `has_goal` is false only where a boss replaces it (the village). The ending (windows, runner, wind-down) is part of the stage but never replaces the pole.
- **A struck creature never vanishes where it can be seen** (2026-12-12, "enemies disappear suddenly once hit... all of them"): a class rule. It is thrown **at the instant of the blow** (no lying down first: that was rejected too) on the penguin's arc (`npc/fling.[ch]`) and switched off only once off screen; new creatures use `fling_launch`/`fling_step` and a test like `tests/test_fling.c`'s.
- **Every way onto and off something is walked by a bot** (2026-12-12): the workshop's gallery ladders could be climbed but not left (one-way shelf vs `tilemap_is_solid`), and a lift's shelf dropped him through (a mover is never exactly level with it). New climbs, lifts and ledges get a real-physics test that climbs or walks off at several heights.
- **A weapon in the Fire Lantern slot** (cannon, Yo-Yo) means: a flag on the pickup and the player, a `Carry` field, a respawn path in `game_fall.c`, a branch in the pickup sound, and a hit hook in *every* creature rule.
- **A stage following another is one `stage.c` row**: `stage_next` chains it; add a test in `test_worlds.c` (the previous stage's next is this one) and a `--stage` run in `tests/sdl/test_sdl.c`.
- **Brief-vs-project conflicts** (the art pack's light from the upper left) are reported, the project rule wins.

## 2e. What Abandoned Mine (stage 8, 2026-12-18) added

- **A new creature gets the Icy Sword's cue too**: `sfx_ice.c` has a freeze/thaw sound per creature kind and the mine's three had none until a test found it. Every new creature joins `sfx_ice` and its `FROZEN`/`THAWED` events.
- **A diving creature's reach is a number against Bernie's standing height** (the swooper's dive could not touch him: `SWOOPER_DIVE_MAX_DEPTH_PX` 120 -> 150). Test that every attacker can hit a standing Bernie at its trigger distance.
- **A ladder through a floor stands one tile above it** (the user, 2026-12-18: "the ladders dont come all the way up, so Bernie ends up trapped"): `ladder_top_feet` ends at the bottom of the topmost ladder tile, so the top tile sits over the floor row; a one-way plank may lie in the ladder's column. Climb it in a test with real physics at every end.
- **Lights never hang over the player**: a stage's lamps hang from the roof and are drawn behind him and the creatures; their pool still cuts the dark away, so they show.
- **A stage's floor feel is a stage rule** (no sliding in the mine: no `TILE_ICE` there); a hazard share is a named ceiling (`MINE_CRUMBLE_MAX_PERCENT`) pinned by a test over 40 seeds x 3 difficulties.
- **The way in is scenery of the stage before** (`draw_mine_mouth` past the pass's pole) plus the `stage_next` row; both, not one.
- **Light for a per-pixel creature is in screen space**: build the shape in the creature's own frame, light it with the frame mirrored about each form's middle when it faces left (`draw_golems.c` `lit`), so the light is from the upper right either way.
- **Anything spawned starts in free air** (the user, 2026-12-18: coins from the freed miners "enter through the ceiling and stay inside it"): a burst's start goes through `coins_free_centre`, and a coin found inside solid is moved out or expired (`unstick`); a new spawner under a low roof gets a test with the real level (`test_mine_level.c`).
- **Every rider gets the vehicle** (2026-12-18: "both Bernie and Claire must get on the wagon"): a ride (the mine cart) is drawn and moved for Claire too (`game_cart_claire_riding`, `ClaireSenses.cart`, her own tub a tub's length behind), never only for him.
- **One ladder is one ladder**: a plank inside a ladder's column is drawn as a rung (`mine_tiles.c` `ladder_plank`), not as a shelf with a cap; test the drawn column for gaps.
- **A surprise that shoves him** (the earthquake, 2026-12-18) rides the existing `Player.wind_push` and a hop, ends when the stage is cleared (a lift viewport would cancel the shake), and its clock is disabled in the bot test (`quake.interval = 0`); detune its frequencies from the hop rate or it drifts him (the first values sent him 140 px into a pit).
- **The way out of a stage shows the next one** (`draw_mine_opening`: a rock arch with the next stage's backdrop through it, like the caverns' `draw_cave_exit`); the way in is the previous stage's scenery, big enough to read from the pole (`draw_mine_mouth`, with a MINE sign).

## 2f. What Glacier Slide (stage 10, 2026-12-19) added: a stage that is a course, not a map

- **A vehicle stage can be pure data**: the mountain is a `SlideCourse` (height field every 2 px, real slope `theta` for the physics and a gentler drawn angle, obstacles/coins/props sorted by x, six authored ramp sites) built from `(seed, density)` with one RNG stream per part; the stub tile map only keeps the engine's invariants. Reuse the Aurora Ridge pattern (`game_sliding`, seat the body every tick, `has_goal` false, own `game_finish_stage`) and guard Claire and the meeting talk with it.
- **Name types for the thing, not the word** (`SledgeLanding`, not `Landing`: a test file already had a `Landing`); and group placers must stop at what blocks them (a group of snowmen spilled into a half-pipe: the placer now cuts it where the zone begins; measured by a test over 40 seeds).
- **A sprite cell is as wide as the widest pose + outline + 2 px**: the fused-lump rocks were cut off at the sides at the big sizes until `SLIDE_ROCK_W` became 56; the border test (`tests/sdl/test_slide_draw.c`) lets only the foot row touch the bottom.
- **A rider is the character's own sprite, never new art** (2026-12-19, the user: "you created new sprites for bernie and claire... completely different... that really sucks"): a vehicle/mount stage builds the seated pose from the SAME bitmaps (`sprite_seated.c`: head, eyes, torso, arms, legs of `sprite_bernie.c`/`sprite_claire.c`, in new places, turned by sampling the grid), then looks at the standing sprite beside it. Never paint a character from shapes unless the user asks. Same day: **nothing in a scene hangs in the air** (posts, outcrops, boughs removed; props stand in the thing they stand on) and **every layer reaches the bottom of the screen**: assert it with a magenta-background test over the whole course.
- **Several loops from one score**: one D-major track rendered at three intensities (`music_slide_render(out, level)`), picked per tick from where he is (`slide_music_level`); all three have the same length so they can follow each other.
- **The vehicle's loops reuse the sky's `Sfx.engine`/`Sfx.wind` slots** (audio loops are keyed by sample) and hand them back when the stage is left.

## 2g. What Reindeer Stables (stage 11, 2026-12-20) added

- **A new lantern-slot item is a checklist, not a guess** (the Golden Reins were the fifth after the cannon, Yo-Yo, staff, bow, torch): `FireLanternPickup.<item>`, `Player.lantern_is_<item>`, `Carry.lantern_is_<item>` **at the end of the struct** (tests init `Carry` positionally and a field in the middle silently shifts `claire`), `carry.c`, `game_fall.c`, `player_hands.c` (`put_down`/`take_up` flags), `player_lantern.c` (`FireballKind`), the `fire_lantern.c` copy-list, `sfx_pickups.c`, `draw_fire_lantern.c` skip lists, the `sfx_fireball.c` kind tables. `fire_lantern_pickup_set` keeps the pickup's old flags: a test that re-sets one must clear the others.
- **A stage can reuse a field and a painter pair** (the calves are the villagers: `villagers_place`, sound set `k_*[6]` in `sfx_villagers`, `fx_villagers` wrap tint, `render.c` branch, the cage-opening rule in `game_villagers.c` listing the stage). A new stage that frees things adds its row to all of those.
- **A random hazard the brief names must be guaranteed** (rotted boards came out as 0 columns in 7 of 40 levels): top up from its own function (`lay_rotted`), name the minimum in `tuning.h`, and test every seed. The same went for rings (`lay_rings` scans the finished floor, so it follows the hazards).
- **A box constant is a measured number**: the scarecrow's fork touched the edge of `SCARECROW_RADIUS` 30 in 201 states, the border test found it at once (now 38).
- **A swing / mount mode** (`Player.swinging`) is an early return in `player_update` plus a game rule that moves the body to the hands every tick; every way off it (jump, down, blow, wall) is a test.
- **Filtered runs**: `TESTS=<substring> build/run-tests` and `SDL_TESTS=<substring> build/sdltest/run-sdl-tests` (from `build/sdltest`) run only the suites you touched; the gate itself stays on GitHub.

- **Feedback round one (2026-12-20, "horrible, many issues... you keep repeating the same design mistakes"):** (1) **a creature painted through `shape_canvas` with one group per body part gets ink between the parts** (the calf's black neck line): stamp one group for the whole creature, or the parts that must read as one body; (2) **hand-typed ASCII art is drawn by a generator and previewed** (`tools/stables_art.py preview|emit`): parts with a tone ramp lit from the upper right, looked at 3x before it is emitted; (3) **a backdrop building stands on a foundation that goes down to the bottom of the strip** (nothing floats over a pit; mist never crosses a base); (4) **every new striker/creature pair is tested by throwing a snowball at it** (`game_<family>_snowballs.c`: Bernie's snowballs live in `game->projectiles` and each creature family needs its own rule: the stables' had none and they passed through); (5) **a stage that reuses a hazard look reuses the other stage's sprites** (the rotted boards are the mine's timber, not a new blue one); (6) **a plank in a ladder column is a rung** in every theme's tile reader; (7) **an item he holds is a named thing with its own art in three places** (pickup, held, in use): the Golden Reins became a Whip; (8) **a creature's box is measured from its worst pose** (the brute's whirling hook needs 56 px; the border test caught the new art).

## 3. Fairness and playability checks (do them, then report the numbers)

- The bot finishes every generated level at difficulty 0, 0.5, 1 (`test_levelgen.c`), cave and forest.
- A fall costs no money and puts his items back: the respawn rule is the forest's.
- A level is the same length (`LEVEL_LENGTH_COLS`) but a **different feel**: pit weight, floor between hazards, enemy density in `level_params_for_theme`.
- Enemy and hazard counts per level over 40 seeds (average, max) are in the report, so the user can judge density without playing.
- `make stage STAGE=<key>` starts without a crash under `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 4`.

- Every floating stone/stair/platform is reachable from a lower reachable one (assert it over all seeds, not only that the bot finishes).
- Every percentage in the brief is **measured** and quoted (what it is of, 40 seeds x 3 difficulties), and pools are not full at the thickest seed.
- Every creature painter has a border test (nothing painted on the box edge in any state/pose/facing) and its frame strip was looked at.
- The style match sheet and the creature pose sheets were made, looked at and criticised twice; the report names the one or two weakest pieces.
- Messages the user typed while you worked are in the ledger and ticked.

## 4. What Claude cannot verify here (say so every time)

Audio is never heard; the live feel of jumps, density and difficulty is untested; the map's sea life shows only on wide (1920) layouts. The report lists the
judgement calls the user has not confirmed (each is one line to change) and the coverage figures.

## Where it goes

| Thing | Files |
| --- | --- |
| stage row, key, theme | `src/world/stage.c`, `include/world/stage.h` |
| map node and landmark | `src/world/worlds.c`, `src/render/map_scenery.c`, `map_props.c` |
| theme numbers | `level_params_for_theme` in `src/world/level_params.c` |
| generator parts | `src/world/level_<part>.c`, theme branch in `levelgen.c` (`level_cave.c` is the model) |
| look | `src/render/sprite_<theme>_tiles.c`, `backdrop_<theme>.c`, `draw_<hazard>.c` |
| music (always a new track) | `src/sound/music_<place>.[ch]`, `music_tracks.c` |
| sounds (always new, per enemy verb and per item verb) | `src/sound/voice_<thing>_<verb>.c`, `sfx_<thing>.c` |
| tests | `tests/test_levelgen.c`, `tests/test_<thing>.c`, `tests/sdl/test_sdl.c` (play it from the map), `tools/render_shots.c` scenes |
