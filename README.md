# Bernie Max and the Rescue of Santa Claus

An 80's-arcade-style platformer in C11 + SDL2, with Super Mario Bros / Alex Kidd
mechanics. This is the **engine milestone**: one flat, non-scrolling test room
where every core mechanic can be exercised and tuned.

## Build & run

Requires a C11 compiler, `make`, `pkg-config` and SDL2 development files.

```sh
make run          # build and play
make test         # engine unit tests (headless, no display needed)
make shots        # render reference screenshots to build/shots/*.bmp
make SAN=1 test   # same, under AddressSanitizer + UBSan
```

## Controls

| Action | Keys |
| --- | --- |
| Move | Left / Right, A / D |
| Duck | Down, S |
| Jump (hold = higher) | Z, Space, Up, W |
| Punch forward (breaks presents) | X, J, Ctrl, Alt, Shift (either side) |
| Throw snowball (max 2 in flight) | C, K |
| Hitbox / grid overlay | F1 |
| Quit | Esc |

The game always runs fullscreen. The picture is scaled by a whole number (every
game pixel is an exact square, nothing is stretched or blurred) and the logical
width grows to fill the screen: a 16:9 display shows 480x224 game pixels at
1080p instead of black bars beside a 256x224 box. The room is built to that
width (centred, floor running to the edges), and the background is painted at
it. See `view.h`.

## Mechanics in this milestone

- **Fixed 60 Hz simulation**, decoupled from the display refresh rate.
- **Tile collision**: axis-separated AABB sweep (X then Y), flush snapping,
  contact flags, no tunnelling even at very high speed. World sides are walls;
  the top and bottom are open.
- **Movement**: acceleration, friction, and braking when reversing.
- **Real gravity**: one constant acceleration acts on everything, so a jump is
  a symmetric parabola. `tuning.h` derives gravity and take-off speed from the
  jump height (50.4 px, about 3 tiles) and the time to the apex (0.35 s), and
  the simulation integrates it exactly (velocity Verlet), so the apex matches
  the tuned height at any tick rate.
- **Air control**: momentum is kept in the air (no drag) and Left/Right steer
  while airborne.
- **Variable-height jump** (release early to cut it), **coyote time** and
  **jump buffering**.
- **Ducking**: smaller hitbox (exactly one tile high), short slide, can't walk
  while holding Down; if there's no headroom Bernie stays ducked and can crawl
  out.
- **Punch**: a short-lived fist hitbox in front of Bernie; feet are planted on
  the ground. A standing fist hits floor-level blocks, so reaching higher ones
  needs a jump. Breaks present blocks with the same shatter as a head bump.
- **Head bumps**: jumping into a present from underneath breaks it (bricks and
  ground stay solid, and the jump is cut short as usual). When a present is
  overhead and within reach (32 px) Bernie throws an arm up while rising so it
  reads as an uppercut; the arm stays up for 0.2 s after the break. Without a
  present above him he jumps normally, and a brick in the way means no arm.
- **Shattering**: a broken present bursts into 16 fragments cut from its own
  art. They pop up and outward, tumble in quarter turns and fall under the
  same gravity as everything else (`debris.[ch]`, tuned in `tuning.h`).
- **Snowballs**: arc forward, bounce along the floor like Mario's fireballs,
  burst on walls/ceilings, two at a time.
- Falling out of the world respawns Bernie at the start.

## Layout

```
src/
  config.h       screen size, tile size, tick rate
  tuning.h       every gameplay-feel constant (edit this to tune)
  --- engine (pure C, no SDL, unit-tested) ---
  geometry.h     Vec2, Rect, Facing
  mathutil.h     clamp / approach helpers
  input.[ch]     button bitmask + pressed/released edges
  tilemap.[ch]   tile grid, ASCII level loader, collision queries
  physics.[ch]   Body + physics_move() tile collision
  player.[ch]    Bernie: movement, jump, duck, punch, throw
  projectile.[ch] snowball pool
  debris.[ch]    fragments of broken blocks (visual only)
  levels.[ch]    level data (the test room, built to any width)
  view.[ch]      fits the logical screen to the display (whole-number scale)
  game.[ch]      whole simulation state; game_update(input) per tick
  --- platform (SDL2) ---
  platform.[ch]  window, event loop, keyboard -> buttons
  sprites.[ch]   ASCII pixel art -> texture atlas, procedural background
  render.[ch]    draws a Game
  main.c         fixed-timestep loop
tests/           unit tests (one suite per module)
tools/           render_shots.c: headless screenshots of scripted scenes
```

The simulation never touches SDL: `game_update(&game, &input)` is a pure
function of state and input, which is what makes it testable and keeps replays,
netplay or a different frontend possible later.

## Art

All art is authored as ASCII bitmaps in `src/sprites.c` (one glyph per palette
colour) and packed into an atlas at start-up, so there are no asset files.
Bernie's frames are composed from shared head / torso / leg layers so every
pose stays consistent. `make shots` writes `build/shots/atlas.bmp` to review
every sprite.

## Suggested next steps

Scrolling camera and larger levels, enemies and damage/lives (the fist hitbox
and `rect_overlaps` are ready for it), pits and respawn rules, sound, a bitmap
font and HUD, gamepad input, a title screen.
