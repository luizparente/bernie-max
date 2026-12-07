---
name: sprite-animation
description: Design or change animation: Bernie's poses and gait, throws, strikes, climbing, creature motion, secondary motion (scarf, tuft), timing/keyframes, smoothing. Use whenever something should move better, feel more epic or look smoother, or a frame looks wrong mid-motion.
---

# Sprite animation

Animation is **presentation only**. The engine decides what Bernie is *doing*
(`player_pose()` in `src/player/player_pose.c`: derived from `on_ground`, `ducking`, `climbing`, timers, held item);
`src/presentation/bernie_anim.c` turns that into a frame and smooth extras and reads the Player only.
Frames are `PF_*` ids in `include/player/player_frames.h`, composed in `src/render/sprite_bernie.c`.

## What exists (reuse it)

- The frame list is `PlayerFrame` in `include/player/player_frames.h` (`PF_COUNT` frames, all 24x24): idle (2 breathing
  frames, 2 blink, foot-tap); an 8-frame gait `PF_WALK_0..7` (running is the same gait driven faster: there are no separate
  run frames); skid; jump rise/apex/fall chosen by vertical speed; landing squash; uppercut; duck + duck-walk; punch (stand,
  walk, air, duck variants); snow cycle (bend, scoop, wind, swing, throw); cane wind/swing and air variants; boomerang
  coil/wind/snap/follow/catch and `PF_BOOM_AIR_*`; `PF_THROW_AIR`; 8-frame somersault; 4-frame back-view climb.
  Being hurt has no frame of its own: the renderer blinks him while `invulnerable_timer` runs (`render_world`).
- Secondary motion: the Verlet scarf chain (`presentation/scarf`, `SCARF_NODES` 7, red-and-white stripes, a frayed fringe,
  wind from `fx_wind` at `BERNIE_WIND_SHARE`; on a ladder only `CLIMB_SCARF_NODES` 5 show and it sways with hands and feet),
  the cowlick spring (`bernie_tuft`), idle breathing (`BREATH_PERIOD_S`), the 7 s shiver (`shake_x`), and particles from
  `fx_player.c`/`fx_*.c`: breath vapour, dust puffs, snow flecks, sparkles (a somersault starts with a ring of glints), smoke.
- Keyframed moves: `sword_strike(seconds)` in `bernie_anim.c` (snap back, hold, cut, follow-through; the blade is one of 15
  pre-painted `SPRITE_CANE_SLASH_*` angles, drawn with a dithered streak and an impact star in `draw_held_cane.c`); the snowman's
  `snowman_pose(sm, clock, &pose)` (squash, lean, two-bone IK arms, hat pop, ball in hand, eye glow) is a **pure function**
  shared by renderer, fx and engine (the ball's release position).

## Principles (from the user's feedback)

1. **Every pose is the same body.** Gait/jump/climb frames use the same leg, torso, head layers as the standing frame.
   Compare standing vs mid-stride side by side; legs must be solid khaki with boots, never thin sticks (reported twice).
2. **Proportions at game scale**: arms are small and thin (user: "cut by half, not as thick", "20% shorter"), attached under
   the shoulder; resting arms must not read as a T-rex; during a punch the non-punching arms must not show at the shoulder.
3. **Motion reads in strips.** Render a horizontal strip of the frames in order and look for pops, mirrored lighting,
   frozen poses (a bug once froze him in the passing pose after stopping mid-stride).
4. **Smooth, not floaty**: ease with springs/blends (`climb_blend` for the scarf tie, settle easing). Pops between side
   and back view are a known weakness; add in-betweens if asked.
5. **Anticipation, snap, follow-through, impact** for anything "epic" (sword, throw, boomerang): wind-up pose, a fast
   action pose, overshoot, then a flash/streak/star at the hit (there is no screen shake). Time the key so the visible hit lands on the engine's
   hit tick (sword blade lands at 0.08 s of the 0.30 s punch).
6. **Don't change engine timing for a look.** Animation speed ≠ rate of fire. Keep timings in `core/tuning.h`
   (`PLAYER_PUNCH_*`, `PLAYER_SNOW_*`, `PLAYER_BOOM_*`, `SNOWMAN_*_TIME`); the animation adapts.
7. Body wiggle is small: head wobble was reduced 50% on request; torso/arm sway is "a bit, not much".
8. **Presentation-only means engine files byte-identical** (`git diff` them).
9. Tests in `tests/test_bernie_anim.c`: the right frame for each state, determinism, scarf behaviour. Use `game_init` with a
   generated level (`game_init(game, view_w, seed, &params)`), not the test room (wall at ~34 px).

## Procedure

1. Write down the states and transitions the motion touches (including airborne, ducking, holding items, climbing).
2. Add/modify frames (`sprite-design`), then selection logic in `bernie_anim.c` (`choose_frame`).
3. Add strips to `tools/render_shots.c` (`shoot_motion_strips`, files `40_motion_*`..`59_motion_*`: idle, run (the gait at speed), jump,
   skid, stop, somersault smash, cane throw/sword/breaks, sword strike, boomerang throw, air boomerang/cane, swap items) and the frame sheet `100_bernie_sheet`. View them zoomed.
4. Check mirrored direction and both sides of symmetric actions; check ladder/air variants.
5. For NPCs: build a `*_pose()` pure function from state + clock, drive sprites and fx from it.

## Where it goes

| Change | Files |
| --- | --- |
| a new Bernie frame id | `include/player/player_frames.h`, composed in `src/render/sprite_bernie.c` |
| which frame/offset/blend now | `src/presentation/bernie_anim.c` / `include/presentation/bernie_anim.h` |
| the state it reads (new flag/timer) | `include/player/player.h`, the matching `src/player/player_<ability>.c` (+ `core/tuning.h` for timings) |
| secondary motion (scarf, particles, shake) | `src/presentation/scarf.c`, `src/presentation/fx_<thing>.c` |
| drawing the overlays (tuft, streak, scarf) | `src/render/draw_tuft.c`, `draw_held_cane.c`, `draw_scarf.c` |
| NPC pose function | `src/npc/snowman.c` / `src/npc/penguin.c` |
| strips | `tools/render_shots.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every new frame, pose and timing branch is hit by `tests/test_bernie_anim.c` / `test_player.c` (engine side) and a shot (draw side).
