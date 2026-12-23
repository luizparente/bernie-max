/*
 * draw_night_snowman.[ch] - A snowman standing in the town: the forest's own, from its parts and its friendly resting pose (sprite_snowman.h, npc/snowman.h), with a scarf.
 */
#ifndef BERNIE_DRAW_NIGHT_SNOWMAN_H
#define BERNIE_DRAW_NIGHT_SNOWMAN_H

#include <SDL.h>

/* Its foot on (x, base), facing `dir` (+1 right, -1 left). `time` breathes it. */
void draw_night_snowman(SDL_Renderer *renderer, int x, int base, int dir, float time);

#endif /* BERNIE_DRAW_NIGHT_SNOWMAN_H */
