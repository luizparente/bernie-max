---
name: character-design
description: Design or redesign a character: Bernie Max (the player), evil penguins, snowmen, or any new creature/NPC (look, proportions, palette, states, expressions, sizes, personality). Use when a request introduces a new character or changes how an existing one looks.
---

# Character design

**One style across stages (2026-12-10):** every creature is judged at game scale beside the Frozen Forest's penguin and the approved bat (same outline, tones, red scowling eyes). Real animals are drawn from their real silhouette (a sea lion propped on stiff front flippers with a long neck, a gull with long crooked wings), not a generic furry blob; the first Glimmer Lake sealion read as a wolf and the gulls as blobs. A frozen creature turns ice blue itself (`render/frost.c`). See `art-style-consistency`.

**Before any creature is shown: `first-try-quality` gate B (references and five defining features, two self-critique rounds at game scale beside the approved neighbours), gate C (the picture box covers the farthest pixel of every pose: border test) and gate E (a redesign keeps size, hitbox, counts and sounds unless named).** The Glimmer Lake sealion and gull each came back for a full redesign, then for being cut off at the box edge, then (gull) for being too big: all three were checkable before the user saw them.

## Bernie Max (player) — the canon

- Resembles Alex Kidd: **white skin, brown hair, brown eyes**. Green knit shirt (slightly darker green than first tried, with
  stitches), **khaki pants**, **black/dark-grey belt**, big dark boots with soles, a **red-and-white striped scarf with live
  Verlet physics** (7 links, frayed fringe, wind), a cowlick that springs (`bernie_tuft`), a shadow under his fringe, blush,
  breath vapour in the cold.
- Body 12x22 px (duck 16 = exactly one tile), frames 24x24 (`SPRITE_PLAYER_SIZE`), head a 14x12 bitmap over a 12 px body
  (cute, big-head proportions).
- Hands are small; arms thin; legs solid khaki with boots in *every* pose.
- Personality in the animation: idle breathing, blink, foot-tap, a shiver after 7 s of standing in the cold; skid; landing
  squash; epic throws and strikes; blinking when hurt.
- User escalation history: "redesign him", then "take it to the next level", then "was this the best you could do?... AAAA
  neo-retro... WOW x10000". Bernie is the hero: invest.

## Evil penguins

- About Bernie's size with **random size within a threshold** (`PENGUIN_SIZES` 7 steps, 0.7x–1.3x Bernie's height: some shorter,
  some taller). Evil look, own outline (outside `wants_polish`); 4 frames per size (stand, two waddle steps, hurt/dazed). Patrol, then chase; struck → thrown off screen, **does not die**;
  struck again while dazed → banished for good (`PENGUIN_DAZE_TIME` 1.8 s). Touching shoves Bernie (no damage, grace period).

## Snowmen

- Two snowballs (bottom biggest), top hat with a gold buckle, two black coal eyes, carrot nose, rosy cheek, coal smile and
  buttons, twig arms ("gravels" read as twigs), per-snowman **random solid-colour scarf** (`SNOWMAN_SCARF_COLOURS` 8) with the
  same Verlet physics and gusty wind. Size
  `SNOWMAN_SCALE` 1.35 x the biggest penguin (~39 px). Friendly face by default; **evil face with glowing red flickering eyes**
  when awake; throws snowballs at Bernie with an aimed arc; stands on terrace platforms; ball flies through its own platform.
- Moon-lit balls with bounce light and a chin shadow (README Art section has the finished description).

## New character procedure

1. **Brief**: role (foe / friend / prop), size relative to Bernie, behaviour states, how it is hit, how it dies or doesn't.
2. **Design**: silhouette, 3–5 tone ramps per material from the palette, face/expressions (neutral + angry/evil/hurt),
   one memorable accessory, personality gag. Winter/Christmas theme.
3. **Pose list** (idle, move, attack wind-up/release, hurt, stunned, thrown/flying) built from **shared layers** so poses match.
4. **Sizes/variants** randomised per entity (fixed at spawn, own RNG stream; `randomness-and-params`).
5. **Engine**: a `*Field` pool struct with add/update/query functions, placement in the generator, strike hooks; tests.
6. **Presentation**: sprite sheet shot, pose function, fx (glow, dust, stars), sounds for each verb (`sound-fx`), draw order.
7. **Consistency check**: put the new character in a scene beside Bernie, a penguin and a snowman; same light, outline
   treatment and saturation? Standing vs moving frames the same body?
8. Record judgement calls in memory (what the user has not confirmed).

## Where it goes

| Part | File |
| --- | --- |
| creature data/AI/placement/pose function | `include/npc/<name>.h`, `src/npc/<name>.c` |
| generator hook (own RNG stream) | `src/world/level_<part>.c` (+ `LevelParams` fields in `levelgen.h`) |
| player-side look/pose | `include/player/player_frames.h`, `src/presentation/bernie_anim.c` |
| sprites, parts | `src/render/sprite_<thing>.c` |
| drawing | `src/render/draw_<thing>.c` (+ a line in `render_world`) |
| effects | `src/presentation/fx_<thing>.c` |
| sounds | `src/sound/voice_<sound>.c`, `src/sound/sfx_<thing>.c` |
| tests | `tests/test_<name>.c` |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): a new creature ships with its unit tests (every state and transition), its `fx_`/`sfx_` observers tested in `test_fx.c`/`test_sfx.c`, and its shots.

## The cave's creatures (2026-12-09)

- **Worms** are `Penguin.species == SPECIES_WORM`: same behaviour, drawn as **caterpillars** by `draw_worms.c` (round segments with a pale ring/bristle tuft alternating, side spots, little legs, feelers, glinting scowl, mandibles; the hump runs along it with `walk_distance`; `draw_burrowers.c` reuses `draw_worm_segment`/`draw_worm_face`). A snake/serpent redesign (2026-12-09, a per-pixel tube with fangs and a forked tongue) was tried and the user preferred the caterpillar: keep the concept, refine it. Look at `89`..`92b` and `99`..`102`.
- **Bats** (`npc/bat.c`): painted from `bat_pose` in `draw_bats.c`: a small furry brown bat (big pink-lined ears, pale chest and muzzle, ember eyes that glow once awake,
  plum membrane on a three-fingered bony arm), NOT a vampire head (the first design was refused: "looks like a vampire head flying around"). It is painted per
  screen pixel through the inverse turn of its picture, so any tilt leaves no holes; asleep it is head down *inside the roof*, clipped at the rock's edge so only
  the ears show (`BAT_ROOST_INSET_PX`), and it turns over as it pushes out on waking. Wake rules are `npc/wake.c`, the snowmen's, with a 5 s late timer
  (`BAT_LATE_DELAY`). Flight is a script of curves per phase, not physics. Worms (`penguin.species`) have a random colour per worm, mostly green
  (`npc/worm_colour.c`, palettes in `draw_worms.c`); look at `92b_cave_worm_colours`.
- **Burrowers** (`npc/burrower.c`): the worm's upper body bursts out of the floor, clipped at the floor line (`draw_burrowers.c`).
- Painted per frame from poses with whole pixels: nothing scaled, every angle clean.

## Designing and redesigning a creature (what the user taught on 2026-12-09)

- **Judge it at game scale, in every state, before showing it**: asleep, waking, moving, struck, and the worst angle of a turn. A render that reads as "a vampire head" at game size is a
  refusal, however good the zoomed art. Put the candidate beside the previous one and beside a creature the user approved (the bat is the bar for new designs: "on par in design quality").
- **"Revamp X" keeps X's concept.** The snake redesign was refused for the caterpillar the user had. Improve the same animal (silhouette, segments, face, motion); do not replace it.
  When the user praises a part ("I do like only their ears hanging off the ceiling"), that part is frozen.
- **"Redesign from the ground up" means a new silhouette**, not a recolour or a bigger head: change the construction (proportions, limbs, wings) and show a before/after strip.
- A creature is **never placed on top of another**: placers keep a minimum spacing across species (two worms once spawned on the same spot) and a test checks it over many seeds.
- **A banished enemy stays banished** until its own comeback rule runs (a worm knocked off-screen came back stunned where it was hit: the state must be tested after the screen edge).
- Every new creature is handled by **every striker**: fist, boomerang, fireball, airborne somersault (the user asked for the bats to take the somersault "like every other enemy").
- Wake rules are shared (`npc/wake.c`, the snowmen's), with the numbers the user states (the bat's late timer 5 s, not 10 s).

## Lessons from Glimmer Lake's creatures (2026-12-10)

- **Reference first**: write the animal's five defining features (see `first-try-quality` B) and check each shows at game scale. The first sealion lacked the long raised neck and stiff propped flippers and read as a wolf; the first gulls were blobs without long crooked wings.
- **A big creature built per pixel from a pose struct needs its extent computed**: `*_REACH` = farthest pixel of the worst pose (wing up, breach arc, head thrown back) + outline + 2 px; the sealion's breach and wake and the gull's top were cut off because the box was smaller. A border test guards it for ever.
- **A status is the creature turned**: frozen = its own pixels light blue, white snow, a sheen and glints (`render/frost.c`); the first version was a giant ice square and was refused ("I want the enemy itself to go frozen").
- **Redesign does not resize**: the gull came out larger and the user asked for "the same size as before". Freeze `*_SCALE`, hitbox and counts; show the numbers before/after.
- **Density is a knob per placement** (`SEALION_ROCK_PERCENT`, `SEALION_AMBUSH_PERCENT`): the user adjusts them by saying "down to 10%" or "a few more on platforms": measure the per-level count over 40 seeds and keep the pool above it.

## Standing rule: a new creature has its own sounds (2026-12-09)

Every verb (notice/wake, move, attack, hurt, roar...) gets a new `voice_<creature>_<verb>.c` and an observer line in `sfx_<creature>.c`; never borrow another creature's sound (gulls and sealions each have their own).
