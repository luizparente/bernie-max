---
name: art-style-consistency
description: The visual rules every Bernie Max asset must follow (pixel rules, palette, outline/rim light, dithering, draw order, seams, overlays). Use before and after creating or changing ANY sprite, tile, backdrop, effect, menu art or draw call, to keep the game looking like one coherent "modern pixel art, 80's arcade" game.
---

# Art style consistency

**Goal (the user's words):** "modern, while still preserving the retro pixel-art arcade style".
Winter / Christmas night, moonlit, cool blues with warm accents (gold, red, khaki, carrot).

## One art style across every stage, no exceptions (the user's rule, 2026-12-10)

The user, after Glimmer Lake's first backdrop, pines, clouds, creatures and ice came out as another game: **"we go for 100% consistent design, no exceptions"**. A new stage may change the palette, the weather and the things in it, never the *style*.
- **Reuse the painters, not just the colours**: a new backdrop is the forest's layers built by the shared parts (`backdrop_parts.c`) with a new palette; pines are the forest's real tree sprites (`tree_paint`) with more snow; clouds, mountains, mist, orb come from the same functions. If a part is hard-coded to the night forest, **extract it first** (a pure move, forest shots byte-identical), then reuse it.
- **A creature is judged next to the Frozen Forest's penguin and the approved bat**: the same outline weight and darkness, the same 3-4 tone shading with a lit top, the same eye language (red eyes, a scowling brow), a readable silhouette at game scale. Before showing it, put it in a shot beside those and look.
- **Limbs (the user, 2026-12-23, twice refused)**: every arm, leg and wing **keeps** its outline; only the stretch where it connects to the body is left open, a small gap, its side lines running a little into the torso (`shape_joint`, `toon_gap`; in the hand-shaded Python art, `limb_line`, in the outline's own colour: a darker shade of the skin is not a line). Never strip a creature's inner lines. In a 3/4 view the arm whose shoulder is on the side the creature faces is the far one: paint it **behind** the torso; the trailing arm is the near one, in front.
- **Tiles that change state keep their colour** (thin ice is the same ice, only cracked; a frozen creature is its own pixels turned blue, not a box round it).
- **Make the match sheet** (`first-try-quality` gate A): one shot with each forest asset beside its new counterpart (tree, cloud, mountain, ground, creature, snow, goal), and criticise it before the report. The lake's first pass shipped without one and every part of it was refused.
- In the plan and the report, say which forest asset each new asset was matched against. Never invent a second way to draw a thing that already has one.

## Hard pixel rules

1. Every pixel is a **square**; the screen is integer-scaled (`core/view`); logical height 224, width
   256..1024. Nothing is stretched, rotated by arbitrary angle, smoothed or alpha-feathered.
2. **Limited palette**: use `k_palette` glyphs in `src/render/sprite_art.c` (outline `K`, hair `H/h/j`, skin `S/s`,
   shirt `N/n/m/q` green, belt `L` dark grey, pants `T/t/U` khaki, boots `B/b/F/f/u`, snow `w/c`, ice brick `i/I/J`,
   dirt `d/D/e`, red `R/r`, yellow `Y/y`, cast shadow `z`...). Add a new glyph only when a colour is truly new, and
   keep it in the same hue family and value range as neighbours.
3. Soft things (glow, fog, smoke, vignette, halo, shadow fades) are **quantised to a few levels and Bayer-dithered**
   **Light is the exception (the user, 2026-12-23)**: a glow is `render/soft_glow.h` only, one smooth additive curve in steps of 4/255, dithered between them, with no band, ring or checker to be seen.
   (`src/render/paint.c`), the way 8/16-bit hardware did. Never blur.
4. **Sprites are painted at the size they are drawn** (per size/frame, never scaled at runtime). Variants
   (leans, sizes, angles) are pre-painted: 11 cane leans, 15 blade angles, 16 coin spin frames, 8 tree sizes.
5. Visuals stay inside their tile so they match collision (no icicles overhanging into the duck-under gap).

## Light and finish

- The **moon is the key light, upper right**: cool blue-white rim light on edges facing it, a warm rim on top, edges facing away
  sink toward violet. This comes automatically from `polish_sprite` in `src/render/sprites.c` (the atlas builder) ("selective outlining": the
  outline takes a dark shade of the neighbouring colour, not flat black). It runs only on ids selected by `wants_polish`:
  all of Bernie's frames, the goal, snowball and burst sprites, the candy canes, the boomerang. It is limited to sprites
  up to `POLISH_MAX` (32 px).
- Tiles, coins, penguins, trees, snowmen parts, shadows and puffs are **not** polished: they carry their own shading/outline.
  Check `wants_polish` when adding ids (the new id lands in or out of the range by its position in the `SpriteId` enum).
- Glows are tinted to the object's own colour (present glow/smoke = box colour) and **faint** unless asked.

## Draw order (back to front; see `render_world` in `src/render/render.c`; each step is one `src/render/draw_<thing>.c`)

backdrop → vignette (scenery, *under* the action) → shooting star → back snowfall → side walls → goal → present glows →
**back trees** → tiles (+ ladders) → snowmen → Bernie's shadow → penguins → projectiles (his, then foe balls) → held cane,
*first pass only* (`draw_held_cane(..., behind=true)`: a blade pointing back over his shoulder) → **Bernie** → debris → coins →
held cane, second pass (everything else, so the blade cuts through the debris) + **held boomerang (always in front of him
and the cane)** → boomerang in flight → **planted canes (in front of Bernie *and* of the cane in his hand)** → boomerang
in the snow → **front trees (cover everything of his, held cane and debris included)** → particles → goal glow → front
snowfall. `render_game` then adds the respawn countdown and the money counter (the HUD); the menu uses `render_world` alone.

When something new is drawn, decide its slot *explicitly* and render a shot for each overlap with Bernie, a held item, a
planted cane, a tree (both depths), a ladder and a platform. Past bugs: held cane over a pine; held cane over a planted cane;
tree base exposing Bernie's shadow (fixed with a dithered base blended into the ground, Bernie's shadow untouched).

## Things that must never happen

- **Screen-anchored patterns drawn over characters** (the vignette's fixed dither looked like grey spots on Bernie's face).
- **Visible seams** in repeating art (mountain parallax must colour-match where it wraps; check by rendering two periods).
- Different construction for the same body part in different poses (walking legs vs standing legs: build every pose from the
  same layers, `character-design`).
- Flat black outlines on coloured art; pure-white highlights except snow/sparkle; saturated colours outside the palette family.
- Overly busy effects when the user asked "subtle"; timid effects when they asked "wow".
- Re-creating an asset that exists (menus reuse the real tiles, snowman, trees, cane, presents).

## Style references that were approved

Bernie's current design (green knit shirt with stitches, khaki pants, dark belt, scarf with live physics, cowlick); the
snow-capped brick terraces; pines with snow and blended bases; floating presents with box-coloured glow; golden coins as
16-frame cylinders with a milled rim; the chrome title logo. When in doubt, look at the matching `make shots` sheet and match it.

## Where it goes

| Change | File |
| --- | --- |
| palette glyph, `Bitmap`, `SpriteDef` | `src/render/sprite_art.c` |
| a sprite bitmap/painter | its own `src/render/sprite_<thing>.c` (+ id in `include/render/sprites.h`, one line in `define_sprites`) |
| polish pass, atlas | `src/render/sprites.c` |
| dither/colour helpers | `src/render/paint.c`, `include/render/paint.h` |
| tile variants (which cosmetic variant a cell takes) | `include/presentation/tilestyle.h` |
| sky, mountains, stars, aurora, parallax | `src/render/backdrop.c` |
| glows, vignette | `src/render/lighting.c` |
| a draw call | its own `src/render/draw_<thing>.c` (shared helpers in `draw_util.c`) |
| draw order | `render_world` in `src/render/render.c` |
| moving/effect state behind the visuals | `src/presentation/fx_<thing>.c` (state fields in `fx.h`) |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): every new draw branch has a shot that paints it.
