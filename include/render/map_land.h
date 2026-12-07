/*
 * map_land.[ch] - The ground of the world map: a sea, and in it an island of snow
 * with a cliff face on its south side like the plateaus of a Super Mario World
 * overworld, painted once into a surface as wide as the screen. The island is
 * the MAP_BOARD_W wide board the nodes are laid out on, centred; a wider screen
 * just has more sea with ice floes in it. Parts of the island take the look of
 * what stands there: the pines' dark floor, a frozen lake, the rock round the
 * cave, a candy-pink village, the gravel of the churchyard. Everything is
 * quantised and Bayer-dithered (paint.h): no smoothing.
 */
#ifndef BERNIE_MAP_LAND_H
#define BERNIE_MAP_LAND_H

#include <SDL.h>

enum {
    MAP_LAND_H = 224,           /* the logical screen height (config.h SCREEN_H) */
    MAP_SEA_SPARKLES = 96       /* where the sea glints */
};

typedef struct MapSparkle {
    int x;                      /* screen position, and where in its blink cycle it is */
    int y;
    float phase;
} MapSparkle;

/*
 * Paints the sea and the island into `surface` (view_w x MAP_LAND_H) with the
 * board's left edge at `offset_x`, and picks where the sea sparkles
 * (MAP_SEA_SPARKLES of them, all on open water).
 */
void map_land_paint(SDL_Surface *surface, int view_w, int offset_x,
                    MapSparkle sparkles[MAP_SEA_SPARKLES]);

#endif /* BERNIE_MAP_LAND_H */
