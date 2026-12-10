---
name: tweak-requests
description: Handle the user's small adjustment requests ("cut it by half", "20% shorter", "a bit higher", "only this part, don't change anything else", "bring it in a little", annotated screenshots). Use whenever a request modifies something that already exists rather than adding a feature.
---

# Tweak requests

Roughly half of all user messages are tweaks. They are precise and literal. Doing them well is
what makes the project feel responsive.

## Rules

1. **Apply the stated number to the named thing.** "Reduce by 50%" → multiply by 0.5. "20%
   shorter" → ×0.8. "35% bigger" → ×1.35. "Cut jump by 30%" → ×0.7 (and re-derive what depends on
   it). Then tell the user the knob name and the old → new value.
2. **Scope is literal.** "Only this part, dont change anything else" means no collateral
   changes: no retuning neighbours, no refactors, no "while I was there". Verify with `git diff`.
3. **Proportional siblings.** If an element is scaled, scale every effect tied to it by the same
   proportion (money counter text halved → its coin-pickup swell too: `HUD_SCALE` and `HUD_SWELL`).
   If a value is derived (gravity from jump height + apex time), change the source, not the derived.
4. **Which dimension?** "Firing speed" = the rate between throws, not the animation speed.
   "Size" of a thrown thing = sprite and hitbox together (the cane: sprite plus `CANE_THROWN_SIZE`).
   "Too far from his hand" = position offset, not scale. If two readings are plausible, choose the
   gameplay-meaningful one and say so.
5. **Both variants of a symmetric thing.** Arm length applies to *both* the horizontal and the
   vertical punch; a wall/ladder change applies to both sides; mirrored sprites change together.
6. **Screenshots are the spec.** The user annotates what is wrong. Reproduce *that exact frame*
   (same pose, same position) with `make shots`, crop and zoom it, find the cause in the pixels
   (`verify-visuals`), fix, re-render the same crop, compare before/after yourself.
7. **Small visual steps need several looks.** Position nudges (arm in, arm up, arm x) were
   iterated 5+ times. Cut the loop: render a zoomed strip of the candidate with the approved
   reference frame beside it before replying.
8. **Don't undo the approved parts.** "This is great, just X" → X changes, nothing else does.
   Check that other frames in the same sheet are unchanged.
9. **If a tweak implies a rule change** ("the candy cane is dropped and the boomerang picked up"
   then "no, swap"), replace the old rule everywhere (code, tests, README, memory).

## Typical knobs (where to find them)

Gameplay numbers are in `include/core/tuning.h`; art is in `src/render/sprite_<thing>.c`; effects in
`src/presentation/fx_<thing>.c`. A tweak never moves files; if one seems to need a new file, re-read the
request.

| Request | Where |
| --- | --- |
| jump height / apex | `PLAYER_JUMP_HEIGHT`, `PLAYER_JUMP_APEX_TIME` in `core/tuning.h` (gravity is derived) |
| move / duck / air speeds | `PLAYER_*_SPEED`, `*_ACCEL` in `core/tuning.h` |
| snowball arc, speed, rate | `SNOWBALL_*`, `PLAYER_SNOW_FIRE_RATE` (rate), launch angle 10° in `core/tuning.h` |
| arm/leg/torso art | layers/bitmaps in `src/render/sprite_bernie.c`; offsets in `src/presentation/bernie_anim.c`; frame list `include/player/player_frames.h` |
| sizes of props/creatures | `*_SCALE`, `*_SIZE` in `core/tuning.h` and the paint function's size arg in its `render/sprite_<thing>.c` |
| glow/smoke/hover strength | `HOVER_AMPLITUDE_PX`, `HOVER_PERIOD_S`, `DIP_WEIGHT_PX` in `src/presentation/fx_presents.c`; `PRESENT_GLOW_STRENGTH` in `src/render/draw_present_glows.c` |
| music loudness / fade | `MUSIC_VOLUME`, `MUSIC_FADE_IN_SECONDS` in `src/platform/audio.c`; music balance `GAIN_*` in `src/sound/music.c` |
| a sound | its `src/sound/voice_<sound>.c` (level in the `specs[]` row of `synth.c`); pan in `sfx_place` (`sfx.c`), pitch spread in its `sfx_<thing>.c` |
| HUD size | `HUD_SCALE`, `HUD_SWELL` in `include/ui/hud.h` |
| title logo | `src/ui/title.c` (shape/colour), placement and animation in `src/render/render_menu.c` |
| probabilities | `LevelParams` (`include/world/levelgen.h`) + `*_PERCENT` defaults in `core/tuning.h` |
| countdown/respawn | `RESPAWN_*` in `core/tuning.h`; logic in `src/world/game.c` / `game_fall.c` |

After the change: rebuild, update the test that encoded the old number, README/memory numbers. A tweak is still a change:
`make coverage` must pass (the 100% rule), even when the edit is one number; a tweak that adds a branch adds its test.

## More rules from 2026-12-09

10. **Numbered feedback lists are answered by number.** Do every item, in order, and report each ("1 done, 2 done, 3 ... judgement call"). An item left out is the most common complaint.
11. **"At least N" / "no less than" is a rule, not a default**: make it a named constant, clamp the parameter that could undercut it and assert it on every instance in a test (the lava gaps: "at least a double").
12. **"Double / half the enemies"** halves the gap or doubles the count of exactly the named kinds ("except snowmen"), then **measure the real count over many seeds** and quote it; resize any pool that the new count can fill.
13. **A new rule on top of a just-approved number** ("the number is good now, but add a ramp") starts from that number: the base stays exactly as it was and the new rule is a multiplier with its own knob (`ENEMY_END_GAIN`).
14. **"Keep X when you rebuild"** means a build or a clean must never remove it, and a test must never share it. Fix the cause (a separate test folder, a clean that keeps the file), and re-create it from the user's words if it was lost.

## More rules from 2026-12-10 (the lake)

15. **"Same as before" is a frozen list.** A fix or redesign changes only the named aspect: size, hitbox, counts, speed, sounds and approved knobs are written down first and compared after (`first-try-quality` E). The gull's redesign came out too big.
16. **A percentage names its base.** "50% of the ground", "20% of it with a sealion", "down to 10%": state what it is a percentage of, change only the named knob, **measure the realised figure over 40 seeds** and quote it. "In addition" is a second independent knob.
17. **A rule given for one item is for every item** ("the rule for EVERY item in this game"): grep the siblings and fix them all in the same change (`first-try-quality` D).
18. **Cut-off art** ("cut off around all edges", "the top of the seagulls is getting cut") is never fixed by looking at one pose: size the box from the worst pose of *every* state and add the border test (`first-try-quality` C), then look at the strip.
19. **Messages that arrive mid-work are part of the request**; tick each in the report by number.
20. **"Higher / lower / more" on generated things must stay playable**: stones may go higher only if lower ones lead up to them (reachability assert); more sealions needs a bigger pool and a measured count.
