---
name: stage-design
description: Build a whole new playable stage of Bernie Max (the third stage onward: Frozen Lake etc.) end to end - the stage row and key, the theme, the generator part, hazards, enemies, weapon or item, look, music, the way in from the stage before and the map node, testing flags, saves and carry, and the checks that make it fair. Use when the user says "let's do the next stage/level", names a planned stage, or asks for a new theme.
---

# Stage design (level creation, end to end)

Ember Caverns (2026-12-09) was the first stage built this way; this is what it taught. `scenario-design` explains the generator and the
scenery rules, `character-design`, `items-and-weapons`, `music-track`, `sound-fx` and `visual-effects` cover the parts. **This skill is the order of
work and the list of things that were forgotten or refused the first time.** Read it before the first line of a new stage, and read the
"What the user rejected" table: each row cost a round of the user's time.

## 0. Before building: write the stage down (in the plan, then the report)

One line each, no gaps: the **key and name** (kebab-case key, ALL-CAPS name on the map; the user renames: `crystal-cave` became `ember-caverns`, check the README
"Planned stages" table first and avoid two names that say the same thing, e.g. "frozen" twice), the **mood and palette**, the **new constructs** (hazards or tile
kinds the forest does not have), the **new enemies**, the **new item or weapon**, the **music** (its mood, its key), the **way in** (what the stage before shows near
its end), the **difficulty** and the **one thing it does to the player's hands** (is there snow? what do Shift/Ctrl/Alt do?). When the user's brief is
already this list (it was), restate it back as the checklist you will tick; do not ask what is answered.

The user asks for **net new** things for every stage ("net new scenario constructs, net new enemies, one net new weapon"). Do not reskin the forest.
A stage is judged on whether it plays and looks like a different place.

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
   Clearing it saves by key and returns to the map.
9. **What he carries**: money is **always kept** (across stages, the map and sessions: `Carry`, the save file's `"money"`), his hand's item rides in `Carry`; a fall
   puts back what he lost (a Lantern lost in lava goes on the bank beside the pit; the forest's pit puts things back where found). Add a new held item to `Carry`.
10. **Docs and skills in the same change**: README (mechanics + layout + planned table), CLAUDE.md (module tables, stage notes), the skills this touched,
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
| the player's JSON save vanished on rebuild ("keep the JSON file when you rebuild") | The save lives beside the executable: tests must never share it (the SDL test has its own folder), `make clean` keeps it. Never delete it; if it is lost, recreate it as the user states. |

## 3. Fairness and playability checks (do them, then report the numbers)

- The bot finishes every generated level at difficulty 0, 0.5, 1 (`test_levelgen.c`), cave and forest.
- A fall costs no money and puts his items back: the respawn rule is the forest's.
- A level is the same length (`LEVEL_LENGTH_COLS`) but a **different feel**: pit weight, floor between hazards, enemy density in `level_params_for_theme`.
- Enemy and hazard counts per level over 40 seeds (average, max) are in the report, so the user can judge density without playing.
- `make stage STAGE=<key>` starts without a crash under `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 4`.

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
| music | `src/sound/music_<place>.[ch]`, `music_tracks.c` |
| tests | `tests/test_levelgen.c`, `tests/test_<thing>.c`, `tests/sdl/test_sdl.c` (play it from the map), `tools/render_shots.c` scenes |
