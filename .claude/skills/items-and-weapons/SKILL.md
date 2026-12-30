---
name: items-and-weapons
description: Add or change anything Bernie can pick up, hold, throw, swing or collect (candy cane, golden boomerang, snowballs, coins, future items), including the one-hand and bag rules, planting, airborne throws and pit-fall behaviour. Use for any new weapon/pickup/collectible request.
---

# Items and weapons

The user said the item logic "applies to all future items" and "think deeply and make no mistakes". Treat items as a *system*.

## Existing items

| Item | Where from | Use | Notes |
| --- | --- | --- | --- |
| Snowball | scoop from **snowy** ground (hold Shift) | thrown 10°, no bounce, breaks presents, hits penguins | unlimited, rate-limited |
| Candy cane | planted in snow every 28–64 tiles (own RNG stream) | Shift in front: grab+throw (breaks on contact); Down in front: take as sword (5 smashing hits, then breaks); in hand + Shift: throw | planted canes lean 0–15°, drawn in front of Bernie |
| Golden boomerang | exactly one per level, **beside a random snowman on its platform (`BOOMERANG_BESIDE_COLS` 2), 10–30% into the level, guaranteed** | Down picks up, Shift throws; range `BOOMERANG_RANGE` = `SNOWBALL_SPEED * SNOWBALL_FLIGHT_TIME` (the user asked for "the same distance as the candycane"); slanted-ellipse flight returns to his hand wherever he is; breaks presents, knocks penguins; whirr loop | his for good once found |
| Coin | 0–`COIN_MAX_PER_PRESENT` (5) per broken present, explode like debris, bounce, rotate, `COIN_STAY_TIME` 10 s then blink 2.5 s | walk past to collect (after `COIN_PICKUP_DELAY`); "$ amount" top-right | `COIN_VALUE` $1; money survives pit falls and new levels |

## The one-hand rules (do not break)

- **One thing in hand, the rest in the bag** (2026-12-29). Ducking at an item **takes** it and it is active at once; the item he held goes in
  his bag and **nothing is left on the ground**. OPTIONS > ITEMS puts any found one back in his hand (`world/game_items.h`). The bag is saved.
  Only a **candy cane** is not an item of the bag: it is stuck back in the ground where the other stood, with its wear (`Cane.hits_left`). When he is in front of two items the nearer one is taken. One action per duck (`Player.pickup_lock` until Down is released). Nothing is taken while the boomerang is flying
  or Bernie is mid-action, nor when his candy cane has nowhere to go.
- Machinery in `src/player/player_hands.c`: `player_try_pick_up`, `player_item`, `player_hold_item` (the one way to change what he holds: it ends whatever he was doing with the last one) (+ `canes_plant(..., avoid)` so the put-down
  cane lands in a different slot than the one just freed, which matters to the observers' per-slot edge detection).
- **Airborne throws**: a held cane/boomerang can be thrown while jumping/falling (`throw_airborne`: never planted; `PF_*_AIR`
  frames). Scooping snow and grabbing a planted cane still need the ground.
- **Pit fall**: he drops back in with his item in his hand (2026-12-29). A candy cane goes on the **nearest ground beside the pit he fell in**
  (`game_put_cane_back`, `bank_spot_near`, `ITEM_PIT_REACH_COLS`), or at the level's start with none in reach.
- Shift pressed *while* picking up does not throw (a fresh press is required).
- Nothing in the item system advances while paused or in the menu.

## New item checklist

1. **Spec in rules**: where it appears (guaranteed? how often? own RNG stream?), how it is taken, how it is used, what hits it
   does, what breaks, what it does mid-air, on pit fall, on a new level, with the hand full.
2. **Engine**: `include/items/<item>.h` + `src/items/<item>.c` (planted struct + field/pool, placement function, flight/use
   update, rect for pickup/hit). Constants in `core/tuning.h`. Make it a `StageItem` (`items/stage_item.[ch]`: key, name) and a row of
   `k_kinds` in `src/player/player_hands.c`; end its actions in `empty_hands` there; its place in its square is a row of `k_at` in `render/item_icons.c`.
3. **Matrix tests** (`tests/test_lantern.c`, `tests/test_carry.c`): every held × lying pair and every menu change go through them by themselves; add the new flag to `lay_down`.
4. **Sprites**: planted, held (several poses), thrown/airborne, break animation; Bernie's wind-up/throw/air frames
   (`sprite-design`, `sprite-animation`). Draw order: planted in front of everything of Bernie's; held boomerang always in front.
5. **Sound**: pickup chime line in `sfx_observe_pickups` (`src/sound/sfx_pickups.c`), plus a throw sound, hit/break sound, catch, loop if it
   stays in the air (`sound-fx`). Do not forget any verb (the user had to ask twice).
6. **FX**: pickup sparkle, trail, impact sparks, break debris (its own `presentation/fx_<item>.c`).
7. **Interaction with hits**: which `strike_*` hooks (`projectile_strike`, `game_strike_penguins_with_projectiles` in `game_penguins.c`...) apply; debris source.
8. Memory (README Controls table only if the keys change).

## Where it goes

| Part | Files |
| --- | --- |
| the item | `include/items/*.h`, `src/items/*.c` |
| hold/take/throw logic | `src/player/player_hands.c`, `player_snow.c`, `player_boomerang.c`, `src/player/projectile.c` (a new item's own `player_<item>.c` if it has its own cycle) |
| placement | its own `src/world/level_<item>.c` (see `level_boomerang.c`; own stream; forced fallback so it is guaranteed) |
| pit-fall/new-level handling | `src/world/game.c`, `src/world/game_fall.c` |
| pickup sound / fx | `src/sound/sfx_<item>.c`, `src/presentation/fx_<item>.c` |
| drawing | `src/render/draw_<item>.c`, `src/render/sprite_<item>.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every new item verb (take, throw, plant, break, land, pit-fall) and its failure case (no free slot, NULL field) is run by a unit test.

## The Fire Lantern (2026-12-09)

- A third kind of one-hand item (`TARGET_LANTERN` in `player_hands.c`; the ones after it are flags on it, `k_kinds`). `Player.has_lantern`,
  `Carry.items`, and it stays his in a fall.
- Shift with it casts (`player_lantern.c`): a punch's pose and timer with `lantern_cast` set (the fist strikes nothing), the fireball leaves at
  `PLAYER_LANTERN_RELEASE`. The fireball (`items/fireball.c`) is ONE struct in `Game`, not a pool: the one-at-a-time rule is `fireball_present`. It passes through
  enemies (`game_strike_*` rules knock each out) and burns presents; only an unbreakable tile or the screen edge ends it.
- Every new enemy (bat, burrower, penguin) must be added to the three strikers: fist (`player_fist_rect`), boomerang (`boomerang_rect`) and fireball (`fireball_rect`).
- No snow in the house or the cave: `Player.snowless`; a new snow-less place sets it in `game_update`.

## Standing rule: a new item or weapon has its own sounds (2026-12-09)

Pickup chime, swing/use sound and the sound of its effect on a foe are all **new voices** (the generic pickup and punch are not enough): Icy Sword = `SOUND_ICY_SWORD_PICKUP`, `SOUND_ICY_SWORD_SWING`, `SOUND_ICE_FREEZE`/`_THAW`.
