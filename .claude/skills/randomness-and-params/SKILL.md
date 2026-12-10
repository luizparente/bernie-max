---
name: randomness-and-params
description: How randomness and tunable parameters work in Bernie Max: per-feature RNG streams, values rolled once at spawn and fixed forever, probabilities as named parameters, determinism. Use whenever a request says "random", "chance", "sometimes", "between X and Y", "configurable", or adds anything placed or varied per level/entity.
---

# Randomness and parameters

The user wants variety *and* control: "all of these elements must have some randomicity... including the number of trees,
where they appear", "all probabilities should be configurable parameters".

## Rules

1. **Levels are a pure function of (seed, `LevelParams`)**. Same seed + params ⇒ same level, byte for byte
   (`tests/test_levelgen.c` checks determinism).
2. **One RNG stream per feature**: `rng_seed(&rng, rng_hash(seed ^ CONSTANT))` (e.g. canes `0xCA4E5EED`, trees
   `0x7BEE5EED`, penguins `0xBE9C01A5`, boomerang `0xB00AE4A9`, snowmen `0x5A0B7A11`). A new feature gets a **new random 32-bit
   constant**; it must never consume numbers from another feature's stream, so adding/changing it never reshuffles existing
   levels (the user noticed "presents decreased" after changes: guard with `make dump` before/after).
3. **"Random but fixed for that entity" = roll once at spawn, store on the entity, never re-roll.** The snowman's wake distance,
   whether it awakens, whether it is a late riser and of which kind are all drawn in `snowmen_add(...)` and stored
   (`wake_range`, `awakens`, `late_riser`, `by_contact`; `snowmen_add(..., activate_percent, late_percent, contact_percent)`). A first attempt rolled the chance on each approach; the user corrected
   it. Penguin size, tree size/snow look/mirroring/in-front, cane lean, snowman scarf colour: same pattern.
4. **Probabilities, ranges, counts and delays are parameters**: a `*_PERCENT` / `*_MIN` / `*_MAX` / `*_SECONDS` default in
   `include/core/tuning.h` and, when they vary by difficulty, a `LevelParams` field in `include/world/levelgen.h`
   (`snowman_activate_percent`, `snowman_late_percent`, `snowman_contact_percent`, `snowman_mirrored_percent`,
   `terrace_percent`...). Pass them down to the `*_add` function; no literals in logic.
5. **Presentation randomness is separate**: fx/sfx/anim own their own `Rng`, are deterministic, and never feed back
   into the simulation. Sound variation (pitch spread) comes from `sound/sfx.c`'s RNG (spreads defined in each `sfx_<thing>.c`).
6. **Tests force the interesting branch**: percent 100 / upper range so a snowman wakes, etc. Also test distribution bounds
   (e.g. 0–5 coins uniform, range respected) over many seeds.
7. **Guarantees beat luck** for important things: the boomerang is guaranteed (forced terrace fallback); coin count 0 is allowed
   but bounded; level length is constant.
8. State assumptions in the report: "uniform", "per spawn", "per approach".

## Known distributions

| Thing | Rule |
| --- | --- |
| level length | exactly 1700 tiles |
| canes | 28–64 tiles apart on flat snowy open ground, away from start/goal; lean 0–15° |
| trees | per-level density, 8 sizes 36–72 px, 3 snow looks, mirrored, 45% in front |
| penguins | 7 size steps 0.7x–1.3x Bernie |
| terraces | `terrace_percent` (32→22 by difficulty), 4–10 cols, ~22% presents (35% upper level), ladder at one end, 55% second level |
| snowman | wake range 10–100% of `SNOWMAN_WAKE_RANGE`; 50% awaken; of the rest 50% late risers (50/50 timer 10 s / contact) |
| boomerang | beside a random snowman, at 10–30% of the level |
| coins | 0–5 per present, uniform |

## Where it goes

| Change | Files |
| --- | --- |
| defaults/ranges | `include/core/tuning.h` |
| per-difficulty parameters | `include/world/levelgen.h`, `src/world/level_params.c` (`level_params_for_difficulty`) |
| per-entity rolls | the entity's `*_add` in `src/npc/` or `src/items/` |
| streams | `src/world/level_*.c`, `src/world/tree.c`, `src/items/*.c`, `src/npc/*.c` |
| helpers | `include/core/rng.h`, `src/core/rng.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every probability branch is run by a test that forces it (parameter at 0 and at 1, a seed that rolls each outcome).

## Placement counts and ramps (2026-12-09)

- Enemy placement is gap-based (`col += rng_range(MIN, MAX)`); to change a density change the gap, and **measure the count per level over 40 seeds** (average and maximum) before and after.
  A pool smaller than the maximum silently cuts the end of a level: raise `MAX_*` above the maximum seen.
- A rule that changes along a level (the +50% crowd) is a **pure function of the column inside that level's own stretch** (`enemy_ramp_gap(gap, col, first, last)`), so a new level starts over by construction.
  Test it across three consecutive levels of the endless run (`level_next_seed`).
- A parameter that must stay in a range is clamped in `level_params_sanitize` and tested with absurd inputs (min 50, max 999, 1/1), so a sloppy `LevelParams` cannot break a guarantee.
