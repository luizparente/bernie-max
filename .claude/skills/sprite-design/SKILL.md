---
name: sprite-design
description: Create or revise a sprite, prop, tile, terrain piece or scenery element (candy cane, tree, ladder, present, coin, boomerang, snowman parts, backdrop pieces). Use when a request needs new pixel art or a change to the look of an existing object.
---

# Sprite design

**One style across stages (2026-12-10):** reuse the forest's sprites/painters (`tree_paint`, the cloud and mountain painters) for anything that exists there; a new thing is judged beside the forest's penguin and tiles. A state change (frozen, cracked) recolours/draws on the thing itself, never a box round it (`render/frost.c`). See `art-style-consistency`.

Everything is drawn in code; no image files exist. Read `art-style-consistency` first, and run `first-try-quality` gate B (references -> draw -> game scale -> side-by-side -> two critique rounds) and gate C (the box covers every pixel of every state: a border test) before showing anything. When the user attaches reference images (the red biplane: six pictures, "the best one despite the angle"), write one line per image on what it is good for, and fix its flaws (angle, colour) in your version; do not copy the angle.

## Two ways to author a sprite (each thing in its own `src/render/sprite_<thing>.c`; `sprite_art.c` holds the palette, `Bitmap`, `SpriteDef`)

1. **ASCII bitmaps** with palette glyphs (hand-drawn pixels: Bernie's layers, penguin, boomerang arms, small props).
   Compose them as `SpriteDef { w, h, layers[MAX_LAYERS=8] { bitmap, x, y, swap_legs } }` so poses share layers.
2. **Procedural painters** (`PaintFn(surface, x, y, arg)`): for anything geometric or parametric: `paint_cane`
   (path + nearest-point distance fill, diagonal stripes by arc length, outline lantern, shaded side, snow mound),
   `paint_tree` (size/snow-look/mirroring), `paint_coin` (16-frame cylinder), `paint_boomerang`, terrain/snow caps.
   Use `arg` for variants (lean, size, angle, frame). Pre-paint every variant needed at runtime.

Sprites are packed into one atlas at start-up, with ids in the `SpriteId` enum (`include/render/sprites.h`).

## Procedure for a new sprite

1. **Silhouette first.** Read at 1x (game scale) and at 4x zoom. It must be recognisable as a 12–40 px shape.
   Sizes seen so far: Bernie 12x22 body in 24x24 frames (`SPRITE_PLAYER_SIZE`), his head a 14x12 bitmap; penguin
   0.7–1.3x Bernie's height; snowman ~39 px (`SNOWMAN_SCALE`); planted cane `CANE_HEIGHT` 24 px (the user once found
   the thrown cane too small, so its hitbox `CANE_THROWN_SIZE` is 12); coin 11 px (`COIN_SPRITE_SIZE`, half Bernie's
   height); tile 16; ladder `LADDER_SPRITE_W` 20 px over a 16 px tile.
2. **Pick colours from `k_palette`** (3–5 tones per material: light, base, shade, outline-shade, accent). Moon-lit from
   the **upper right**; cool shade, warm accent.
3. **Paint**, then decide polish: `wants_polish` is `id < SPRITE_TILE_SNOW_0` (Bernie) or
   `SPRITE_GOAL_TOP..SPRITE_BOOMERANG_STAND_LAST` (goal, snowball, bursts, canes, boomerang). Ids placed after that range
   (coins, penguins, trees, snowman parts, shadows, puffs) are not polished: give them their own outline/shading.
   Never renumber existing ids without checking every sheet (the user reported "missing presents" after a renumbering
   — never proven to be the cause).
4. **Hitbox vs. look**: the picture may be bigger than the collision box, but must not visually contradict it (a thrown
   cane's hitbox is `CANE_THROWN_SIZE` 12 px, smaller than its picture; a planted cane leans up to 15° but its grab box stays vertical).
5. **Mirroring**: only mirror things that are symmetric in lighting/construction. A scarf on the back is *painted in*,
   not mirrored (back-view frames).
6. **Variants** for randomness (tilt, size, snow look, mirrored) are pre-painted and chosen from the entity's own RNG.
7. Add a **sheet shot** to `tools/render_shots.c` (all variants/states in one picture, zoomed) and view it
   (`verify-visuals`). Compare to the closest approved sprite.
8. Add the sprite to the README Art section if it is a new kind of object.

## Quality bar (what the user rewarded or punished)

- Rewarded: rich but readable detail (tone ramps, bounce light, highlights, rim light, small stitches, buckles), characters with personality, snow on everything wintry.
- Punished: "awful" back-view arms; thin "skeleton" legs; "T-rex" arms; too small items; flat, unlit, single-tone shapes.
- "Way better design" / "wow x1000" means a full redo with more tones, volume and detail, not a tweak.

## Edges and boxes

A sprite or painter writes only inside its box. The box is the farthest pixel of the **worst state** (a wing straight up, a splash, a glow, the outline, a tilt) + 2 px, as a named constant. Test: render every state/pose/facing into a larger canvas; the box's outer rows and columns must stay empty. Three cut-off reports in one afternoon (sealion breach, sealion wake, gull) came from skipping this.

## Where it goes

| New thing | Files |
| --- | --- |
| id, size constants | `include/render/sprites.h` |
| bitmap/painter + its `<thing>_sprites_define()` | its own `src/render/sprite_<thing>.c` (+ header, id in `sprites.h`, one line in `define_sprites`) |
| palette glyph | `src/render/sprite_art.c` |
| polish list, atlas | `src/render/sprites.c` |
| drawing it in the world | its own `src/render/draw_<thing>.c` + one line in `render_world` (order per `art-style-consistency`) |
| which variant/frame an entity shows | the entity's struct in its engine module (`npc/`, `items/`, `world/tree`) + presentation state in `presentation/fx_<thing>.c` if it animates |
| shot | `tools/render_shots.c` (unique number prefix) |

## Coverage (project rule: 100%, new code included)

New code is covered 100% in the same change, and `make coverage` must pass (see `code-quality`, "Code coverage"): a new sprite/tile/prop needs a `tools/render_shots.c` scene that paints every branch of its `sprite_<thing>.c` and `draw_<thing>.c` (each size, flip, state), and a failure test if it can fail.
