/*
 * draw_shadow.[ch] - Blob shadows on the ground under Bernie and the penguins.
 */
#ifndef BERNIE_DRAW_SHADOW_H
#define BERNIE_DRAW_SHADOW_H

#include "render/sprites.h"
#include "world/game.h"

/*
 * A flat blob on whatever Bernie would land on, small and faint the higher
 * he is. It tells where a jump will end, and it ties him to the ground. It is
 * cropped to the stretch of solid floor, so it never hangs over a pit.
 */
/* The blob shadow on the floor under something standing or flying at
 * (`feet_x`, `feet_y`), if there is floor within reach below it. */
void draw_shadow_under(SDL_Renderer *renderer, const SpriteSheet *sheet,
                       const TileMap *map, float feet_x, float feet_y,
                       int origin_x);

void draw_player_shadow(SDL_Renderer *renderer,
                        const SpriteSheet *sheet, const Game *game,
                        int origin_x);

#endif /* BERNIE_DRAW_SHADOW_H */
