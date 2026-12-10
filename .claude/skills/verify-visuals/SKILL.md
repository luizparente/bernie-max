---
name: verify-visuals
description: How to look at the game headlessly: make shots, convert BMPs to PNG, view them zoomed, build strips and before/after comparisons, check widths 256 and 1920. Use after ANY visual or layout change, before telling the user it looks right.
---

# Verifying visuals (Claude cannot see the live game)

The only eyes available are screenshots from the software renderer. Use them every time; never claim "looks great" unseen.

## Workflow

```
make shots                       # SDL_VIDEODRIVER=dummy ./build/render-shots build/shots → ~150 BMPs
python3 - <<'EOF'                # BMP → PNG (Read cannot show BMP), into the session scratchpad
from PIL import Image
im = Image.open('build/shots/90_menu_1920_c_start.bmp').convert('RGB')
im.resize((im.width//2, im.height//2), Image.NEAREST).save('<scratchpad>/x.png')   # or crop()+nearest x4
EOF
```
Then `Read` the PNG. Use the scratchpad directory given in the environment, full absolute paths.

- **Zoom with nearest-neighbour** (x3–x6) on the region of interest; never smooth.
- Use `Image.crop` on the exact area the user circled (their screenshot coordinates may be scaled: "multiply by 1.04").
- **Strips** (`40_motion_*`, `41_motion_*`, ...: one image of consecutive frames) for motion; **sheets** for sprites/variants/states; **scenes** for in-level context; debug overlay shots
  (`*_debug`) for hitboxes.
- **Before/after**: build the previous commit in a temp worktree (`git worktree add`), run the same shots, paste side by side; use
  when the user says "changed/missing/decreased".
- **The rooms of the house** (`interior-design` skill): `render-shots build/room room KEY` for one room; `41_transition_*` is the fade between rooms; look at both ends of a room, Bernie in front of/behind each overlap (banisters), and the walkable route.
- **The living room**: `SDL_VIDEODRIVER=dummy ./build/render-shots build/room room` writes only `35_room_*` (pano at 2x, then Bernie at the window, sofa, tree, table, door at 1920x1080), in seconds; the full `make shots` writes them too.
- Check **both widths**: 256 (narrowest) and 1920x1080 (480 wide). Menu shots exist for both (`90_menu_256_*`, `90_menu_1920_*`).
- **Pixel measurement** with PIL (counts of colours, bounding boxes, alpha) when an artefact is subtle (grey spots, seams, stray pixels).
- **Every draw state must have a shot** (100% coverage rule): `make coverage` fails for a `draw_*` branch no scene
  in `tools/render_shots.c` ever paints (a counter at a given value, a projectile bursting, a menu arrow blinking
  on). A new draw call comes with the scenes that put each of its branches on screen.
- For layering bugs render one shot per overlap pair (`art-style-consistency` draw order).
- For animation: look at consecutive frames for pops, wrong direction, frozen poses, mirrored lighting.

## Adding shots (`tools/render_shots.c`)

- Helpers: `strip_save`, `save_canvas`, `write_scaled`, scene setup with `game_init` + generated level (not the test room) or
  `MenuScene` for menus; `SHOT_SEED 3u` keeps scenes stable.
- **Name with a unique two-digit prefix** (`NN_topic_detail`). Prefixes 01–30 and 40–100 are in use and many are shared by several shots (56–77, 90–91);
  list them (`ls build/shots | cut -c1-2 | sort | uniq -c`) and pick an unused number so no shot is overwritten.
- Put the scene in a function (`shoot_<thing>`, e.g. `shoot_penguin_scenes`), call it from `main`, and keep it deterministic.

## Looking is a loop, not a glance (2026-12-10)

The first look after a build usually finds something; the user's refusals (a wolf-like sealion, blob gulls, an ice-cube box, ragged curtains, a visible sink basin, cut-off sprites) were all visible in a zoom. So:
1. **Sheet of states**: one image with every pose/state of the thing at game scale (1x) *and* 3x, next to the approved neighbour and (for a stage) the Frozen Forest's counterpart (`first-try-quality` A, B).
2. **List three defects you can see**, fix, re-render the *same* sheet, compare. Two rounds minimum, three for "wow".
3. **Border check**: after rendering a creature's every state, assert programmatically that no painted pixel touches its box edge (PIL on a canvas bigger than the box, or a unit test); a strip of the whole breach/wake/dive arc.
4. **Both widths** (256 and 1920) for anything near the screen edge or the map.
5. In the report name the shot numbers you looked at and the **weakest** thing you saw.

## What to report

State exactly which shots you looked at and what you saw (and what you could not see: motion in real time, sounds, feel).
If a shot revealed a defect, say you fixed it and show the check you re-ran.

## Where it goes

| Part | Files |
| --- | --- |
| screenshot tool | `tools/render_shots.c` (links the render + engine modules) |
| ASCII level view | `tools/dump_level.c` (`make dump`) |
| WAVs | `tools/render_sounds.c` (`make sounds`) |
