---
name: visual-effects
description: Add or tune visual effects (particles, glows, smoke, hover, trails, coin flyers, sparkles, snow, impact streaks and stars). Use when a request asks for juice, "epic movement", "nice animation of X breaking", glow/smoke, or other non-sprite visual feedback.
---

# Visual effects

Effects are the **presentation observer** `src/presentation/fx.c` (`Fx` state, `fx_update`), made of one `fx_<thing>.c` per thing
that has effects: after each `game_update`, `fx_update(fx, game)` runs the `fx_observe_<thing>` functions that detect events by *edges in Game state* and spawn particles/springs. It owns its RNG, only reads
`Game`, and is unit-tested (`tests/test_fx.c`). Drawing is one `src/render/draw_<thing>.c` each (`draw_particles.c`, `draw_snowfall.c`, …) and glows in
`src/render/lighting.c`.

## Principles

1. **Match the requested intensity.** "Subtle / mild / very slightly / nothing radical" (floating presents: ±1.4 px hover over
   3.4 s, faint dithered glow, thin smoke, ~2 px dip) vs "epic / wow" (coins, sword strike, title). Make strengths named constants
   (`HOVER_AMPLITUDE_PX`, `DIP_WEIGHT_PX` in `fx_presents.c`; `PRESENT_GLOW_STRENGTH` in `draw_present_glows.c`).
2. **Tint to the source**: glow and smoke take the object's colour.
3. **Pixel-art effects**: square particles, palette colours, Bayer-dithered soft glows (`render/paint.c`). Existing particle
   kinds (`ParticleKind` in `include/presentation/fx.h`): `PUFF` (snow dust), `BREATH` (cold vapour), `SPARKLE` (a twinkling
   cross, tinted by `Tint`: snow/gold/red/green/ice), `FLECK` (snow bits that fall), `SMOKE` (a wisp off a floating present).
   Other state in `Fx`: falling snow layers, a shooting star, present dips/hover, money flyers. Render-side drawings: the sword
   streak and impact star (`draw_sword_strike`, private to `draw_held_cane.c`), penguin daze stars (`draw_daze_stars`, private to `draw_penguins.c`). No blur, no smooth alpha gradients.
4. **Break/destroy effects reuse the debris system** (`world/debris`: pieces cut from the sprite, rotated in quarter turns,
   exploding outward with gravity). Coins explode "like the debris"; canes and presents break the same way.
5. **Impact grammar**: anticipation → hit flash/streak (a few ticks) → particles → settle (the sword's cut is timed so the blade
   lands on the engine's 0.08 s fist tick; a finishing blow on a dazed penguin throws more pieces, 16 vs 9). Make every
   action that has a sound also have a visual accent, and vice versa. There is no screen shake: `shake_x` is only Bernie's
   idle shiver.
6. **Feedback to HUD**: coins fly in an arc to the counter; the number lags and swells as each lands (`HUD_SWELL`); if you scale
   the text, scale the swell too.
7. **Observers resync** on `deaths`/`levels_completed` (pit fall / new level): clear pools so a new world isn't read as events.
   Per-slot detection (pools, canes) must survive slots being reused (item swaps plant into a different slot).
8. **Never over a character**: no screen-fixed patterns over sprites; scenery overlays go under the action.
9. **Performance**: bounded pools (fixed-size arrays), no allocation per tick.
10. Everything deterministic: same seed → same effects (tested).

## Procedure

1. List the events (spawn, hit, land, pick up, break, wake, throw, catch) and what each looks like.
2. Add state to `Fx` (`include/presentation/fx.h`), the `fx_observe_<thing>` in its **own** `fx_<thing>.c` (+ header; emit with `fx_emit*`), call it from `fx_update`.
3. Drawing in its own `draw_<thing>.c` + one line in `render_world`, at the right slot in the order (`art-style-consistency`); glow in `lighting.c` if it lights the scene.
4. Test spawn/expiry/determinism in `tests/test_fx.c`; shot of each phase (`verify-visuals`).
5. Sound accent in `sound/sfx_<thing>.c` for the same event.

## Where it goes

| Part | Files |
| --- | --- |
| effect state | `include/presentation/fx.h` (`Fx`), sequence in `src/presentation/fx.c` |
| an observer | its own `src/presentation/fx_<thing>.c` (+ header; shared spawning in `fx_emit.c`) |
| draw | its own `src/render/draw_<thing>.c` (shared helpers `draw_util.c`) |
| glows/vignette | `src/render/lighting.c` |
| dither/colour helpers | `src/render/paint.c` |
| debris pieces | `include/world/debris.h`, `src/world/debris.c` |
| tests | `tests/test_fx.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every new particle/glow branch (spawn, expiry, each trigger) is run by `test_fx.c`, and its draw by a shot.

## Fire, embers and dirt (2026-12-09)

`PARTICLE_EMBER` (rises, cools yellow-orange-red-gone, added to the background), tints `TINT_FLAME/EMBER/DIRT/PLUM`. The fireball's tail is the ring buffer
`Fx.fire_trail` drawn as touching blobs (>= 4 px apart-sized so it reads as one tongue). A fall is a CUT for the effects (particles are cleared before the
observers run), so an effect started by the fall itself must be emitted by an observer, and any "seen last tick" counter must not be reset in the cut block.
