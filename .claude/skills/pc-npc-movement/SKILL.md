---
name: pc-npc-movement
description: Player-character and NPC movement/behaviour: physics, jumping, ducking, climbing, punching, throwing, somersault, penguin patrol/chase/being struck, snowman state machine. Use when adding or changing how anything moves, collides or reacts.
---

# PC and NPC movement and behaviour

All of this is **engine** code (no SDL), deterministic, fixed 60 Hz, pixels and seconds.

## Physics (`src/world/physics.c`, `src/world/tilemap.c`)

- AABB `Body` moved by `physics_move(map, body, dt)`: axis-separated (X then Y), sub-steps ≤ 8 px (no tunnelling), snaps flush
  to tile edges, `COLLISION_EPSILON` 0.001 (touching ≠ overlapping). It **zeroes blocked velocity**, so save impact velocity
  *before* the move if you need it (coins' bounce does).
- World sides solid; top and bottom open (falling below the map ⇒ pit fall).
- **One constant gravity** for rise and fall (symmetric parabola): `g = 2h/t²`, `v = 2h/t` from
  `PLAYER_JUMP_HEIGHT` 50.4 and `PLAYER_JUMP_APEX_TIME` 0.35 (user: "follow actual laws of physics", with air control).
  Do not add special gravity; tune height/time instead.

## One-way tiles and the stairs "plane" (2026-12-08)

`TILE_SHELF` ('=' in the ASCII maps) is solid only from above: he lands on it falling onto it with his feet at or above its top (`SHELF_LAND_SLACK`),
and passes it going up, sideways or from below. Only `physics_move` treats it as a floor; penguins, snowballs, the camera and the level generator
ignore it (`tilemap_is_support` / `tilemap_rect_has_support` are "solid or shelf", used by the jump buffer and the shadow). Used by the kitchen counter and
the staircase's steps and gallery.

Stairs need risers, but the floor under them must stay walkable: `Player.on_steps` is set when he lands on a one-way tile and cleared when he lands on solid
ground (it stays set in the air after jumping off a step; a new room starts with it off). While it is set `physics_move_on_steps` makes every one-way tile that
overlaps his rows also block sideways like a wall: from step k he cannot walk into step k+1, he must hop (blocked only until his feet clear its top), while
walking left drops him down a step. On the floor the flag is off: he walks under the whole staircase and floor jumps pass through the tiles (a jump from the floor
under steps 1-3, or forward over them, lands on a step: "jump at the entrance to climb"). The banisters (`ROOM_FRONT`) are over him exactly while `on_steps`
(`fx_front_layer.c`). Test every cell: floor / each step / gallery x walking, jumping, hopping with the key held, ducking, walking off either end.
**This is the method for any new mode that changes how he moves** (stairs, ladders, one-way tiles, ice, a door): before showing it, write the matrix *position x action x mode flag x direction* and one bot test per cell, **both routes of a fork** (past the stairs and up them), and the layering (banisters) per cell. The stairs shipped with one route working and cost five user reports (could not pass, fell through a step, handrails over him underneath, jumping in front of the stairs...). Holding a key through a transition (a fade, a mount, a landing) is part of every cell: the first border touch of a room did not always trigger because a key was already down when the fade started; a bounce-back guard exists only for arrivals on the side he left by (`first-try-quality` J).

## Player (`include/player/player.h`; `src/player/player.c` sequences one `player_<ability>.c` per thing he does)

- **No state machine.** Behaviour derives from facts + timers (`on_ground`, `ducking`, `jumping`, `climbing`, `punch_timer`,
  `snow_*`, held item, `invulnerable_timer`, `pickup_lock`...). `player_pose()` maps them for the animator.
  `player_update(player, input, map, canes, boomerang_item, penguins, projectiles, debris)` runs: `tick_timers` →
  `player_update_ducking` (`player_duck.c`) → `player_update_climb` (`player_climb.c`; returns early while on a ladder) →
  `player_try_pick_up` (`player_hands.c`) → `player_snow_advance` (`player_snow.c`) → `player_boom_advance`
  (`player_boomerang.c`) → facing → `player_update_horizontal` (`player_run.c`) → `player_update_jump` (`player_jump.c`) →
  gravity → somersault stomp → `physics_move` → ground/snow/overhead flags → `player_try_punch` (`player_punch.c`) →
  `player_snow_try_start` → `player_boom_try_start`. (`player_update_boomerang` runs separately, from `game_update`.)
  Shared facts (`player_feet_y`, `player_is_busy`, `player_has_headroom`, ...) are in `player_body.c`; `player_pose()` is in `player_pose.c`.
  A new ability = a new `player_<ability>.c` + one call in `player_update`.
- Feel features: variable jump (cut on release), coyote 0.08 s, jump buffer 0.10 s, turn braking, duck slide, air steering.
- Ducking: starts on the ground with Down held; hitbox 16 px (`PLAYER_DUCK_HEIGHT`); walking allowed at `PLAYER_DUCK_SPEED`
  (50% of top speed); he only stands up once released *and* there is headroom (`player_has_headroom`), so a duck under a bar stays a duck.
- Punching: allowed while moving (`player_update_horizontal`: "punching never stops him"); fist live 0.08–0.22 s of 0.30 s; hits
  breakable tiles and penguins; the *upward* arm (`PF_UPPERCUT`) shows only while he is **airborne** with a present within
  `PLAYER_UPPERCUT_REACH` overhead (`player_present_overhead`, also the `present_overhead` flag), i.e. when a jump would break it; X/J/Ctrl/Alt punch forward.
- Snow (Shift): needs **snowy ground** (`on_snow`), planted for the whole cycle (`player_snow_key_down` zeroes ground speed and clears the
  jump buffer), the ball leaves at 10° (`SNOWBALL_LAUNCH_SLOPE`) from hand height (`PLAYER_SNOW_HAND_TOP`); releasing early aborts;
  the rate-of-fire rest (`PLAYER_SNOW_FIRE_RATE`, `PLAYER_SNOW_COOLDOWN`) is separate from the animation time; balls do not bounce.
  The boomerang throw also plants his feet until `PLAYER_BOOM_PLANTED_END` (`player_boom_planted`), then he may move.
- Somersault = the double jump (2026-12-10, the user: "50% higher in somersaults"): second jump press in the air, once per jump, throws him up `PLAYER_DOUBLE_JUMP_HEIGHT` (the second jump is 50% of the first, 1.5x overall; the user corrected my first reading, 1.5x for the second jump alone) with its own sound; smashes breakables/penguins under him (`player_stomp_rect`).
- Ladders: Up/W grabs and climbs (still jumps when no ladder), Down descends, Z/Space jumps off; **mount hop at the top**; a
  `climb_lock` for a few ticks prevents jitter when Up+direction is held at the top.
- Items: see `items-and-weapons`. Airborne throws allowed for cane and boomerang.
- After a pit fall: `player_respawn` (empty hands), drops from the top, flashing grace 2.5 s, input ignored during the countdown.

**Input rules**: a press can be consumed by only one system; test combinations (Up+Right, Down+Shift, Shift held while
picking up, jump+punch). Keys are data in `src/platform/keymap.c`; **do not add keys unprompted**.

## NPCs

- Pools/fields with `*_add`, `*_update`, and queries (`src/npc/penguin.c`, `src/npc/snowman.c`). They own an `Rng` seeded from
  their position/seed. Placement from the generator uses its own stream (`randomness-and-params`).
- **Penguins**: `PenguinState` is WALKING (patrol; chase when Bernie is within `PENGUIN_SIGHT_PX`), FLYING (thrown ballistically
  out of the screen; also the state of a banished one, flagged `Penguin.banished`, which leaves and is removed) and DAZED (stun after
  landing, `PENGUIN_DAZE_TIME`, the window for the second blow). The game tells the field what the camera shows
  (`penguins_set_screen`) so a hit clears the screen edge anywhere. Struck by punch, sword, snowball, cane, boomerang, somersault.
- **Snowmen**: `SnowmanPhase` CALM (friendly) → wake (distance random per snowman 10–100% of `SNOWMAN_WAKE_RANGE`, activation
  chance, late risers by timer *or* by contact, never both) → WAKE/GLARE/SCOOP/WINDUP/THROW/RECOVER; **once awake never deactivates**; throws
  every ~2.5 s with aim lead 60%; foe balls (`PROJECTILE_FOE_BALL`) shove Bernie, don't break presents, burst on his balls.
  `snowman_pose(sm, clock, &pose)` is pure and shared by the renderer, fx and the engine (ball release position).
- Penguins don't climb; canes, trees and penguins are placed on the ground path only.

## Procedure for new movement/behaviour

1. List the **state matrix** (grounded/airborne/ducking/climbing/holding item/boomerang flying/invulnerable/down) and decide
   each cell's behaviour before coding.
2. Constants into `core/tuning.h`; record the rule in memory (README only if the controls change).
3. Tests: timing in ticks, distance, with/without the held item, mirrored direction, at a wall/ledge/ladder, after respawn.
4. Check the **generated-level bot test** still passes and `level_limit_*` functions still describe what the jump can do.
5. Animation + sound + fx for the new action (`sprite-animation`, `sound-fx`, `visual-effects`).

## Where it goes

| Change | Files |
| --- | --- |
| player state/timers, the update order | `include/player/player.h`, `src/player/player.c`, `include/core/tuning.h` |
| a player ability | its own `src/player/player_<ability>.c` (+ header; shared facts in `player_body`) |
| thrown things | `include/player/projectile.h`, `src/player/projectile.c` |
| collision/physics | `src/world/physics.c`, `src/world/tilemap.c` |
| orchestration, order of updates | `src/world/game.c`; a rule between two things is its own `src/world/game_<rule>.c` |
| creature AI | `src/npc/*.c` |
| input buttons/keys | `include/core/input.h`, `src/platform/keymap.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every new movement/AI branch (each state, each held-key combination, each edge) is run by a unit test; no unreachable defensive `default:`.
