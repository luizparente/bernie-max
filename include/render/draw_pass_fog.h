/*
 * draw_pass_fog.[ch] - The fog of Blizzard Pass (the user, 2026-12-14: "also add some fog"): banks of cold mist rolling to the left on the headwind, in three depths. The far
 * bank hangs low among the mountains (it fades them), the middle bank rolls over the slopes behind the terrain, and the low bank lies along the whole of the ground and thickens
 * in a gust. All of it is Bayer-dithered (a few pale levels, never a smooth blend), is placed in the world (it slides with the camera, a little slower than the ground the
 * farther it is) and is drawn UNDER the tiles and the creatures, so nothing that matters is ever hidden: platforms and enemies stay as legible as without it. Render only.
 */
#ifndef BERNIE_DRAW_PASS_FOG_H
#define BERNIE_DRAW_PASS_FOG_H

#include <SDL.h>

#include "world/game.h"

#define PASS_FOG_BANKS 3

void draw_pass_fog(SDL_Renderer *renderer, const Game *game, int camera_px, int view_w, float time);

/* How dense bank `bank` is at screen column x (0 none .. 1): the sum of slow waves along the world, for the tests and the shots. */
float pass_fog_density(int bank, float world_x, float time);

#endif /* BERNIE_DRAW_PASS_FOG_H */
