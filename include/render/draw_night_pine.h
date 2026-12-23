/*
 * draw_night_pine.[ch] - The town's Christmas pines: the forest's own snowy tree (sprite_tree.h), and on the near ones strings of blinking bulbs along the boughs and a star on the tip
 * (the user, 2026-12-23: "these snowmen and pinetrees can be much improved").
 */
#ifndef BERNIE_DRAW_NIGHT_PINE_H
#define BERNIE_DRAW_NIGHT_PINE_H

#include <SDL.h>
#include <stdbool.h>

/* A tree of size step `size` (world/tree.h) and pattern `look`, its trunk's foot on (mid, base). `dressed` hangs the bulbs and the star. */
void draw_night_pine(SDL_Renderer *renderer, int mid, int base, int size, int look, int haze, bool dressed, float time);

#endif /* BERNIE_DRAW_NIGHT_PINE_H */
