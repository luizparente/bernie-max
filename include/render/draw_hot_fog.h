/*
 * draw_hot_fog.[ch] - The patchy fog banks (world/hot_pools.h): layers of round, dithered billows that drift (no straight side anywhere), thick enough to hide what waits ahead, never the whole screen; inside one, the lip of every
 * floor and ledge keeps a faint outline so it can still be read. The fan's gust parts them.
 */
#ifndef BERNIE_DRAW_HOT_FOG_H
#define BERNIE_DRAW_HOT_FOG_H

#include <SDL.h>

#include "world/game.h"

void draw_hot_fog(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HOT_FOG_H */
