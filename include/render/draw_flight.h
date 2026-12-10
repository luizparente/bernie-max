/*
 * draw_flight.[ch] - The red biplane Bernie flies in Aurora Ridge, alive: the picture of the tilt the engine says (plane.h), his head out of the
 *   cockpit with his tuft and his scarf streaming back in the wind, a propeller that is a blur, an engine that shudders (more under power), a
 *   wheel that turns and a gleam on the cowling. The wheel, propeller and hub are put where the sprite's own tilt puts them (sprite_biplane.h).
 *
 * Order: his head and tuft, then the plane over them (its rim hides his neck), the wheel's spin, the propeller, and last the scarf, which lies
 * over the body as it blows back.
 */
#ifndef BERNIE_DRAW_FLIGHT_H
#define BERNIE_DRAW_FLIGHT_H

#include "presentation/fx.h"
#include "render/sprites.h"
#include "world/game.h"

void draw_flight(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, const Fx *fx, int origin_x, float time);

/* The sideways-and-up shudder of the airframe at `time` for a throttle share `thrust` (0..1): 0 or 1 px down. Exposed for the tests. */
int flight_shudder(float time, float thrust);

#endif /* BERNIE_DRAW_FLIGHT_H */
