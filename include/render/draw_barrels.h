/*
 * draw_barrels.[ch] - The Icebound Wreck's rolling cargo: a rum cask (iron hoops, a frost cap), an iron cannonball, a slatted crate tumbling end over end. A barrel about to come is only heard (a rumble: the dark patch once painted at the
 *   right edge of the screen looked like a glitch and is gone); one smashed bursts into staves and splinters. Rolling spins by Barrel.spin.
 */
#ifndef BERNIE_DRAW_BARRELS_H
#define BERNIE_DRAW_BARRELS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The box a barrel is painted in: this many pixels either side of its middle (a cask is BARREL_SIZE_PX wide; border-tested). */
#define BARREL_DRAW_RADIUS 10

void draw_barrels(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_BARRELS_H */
