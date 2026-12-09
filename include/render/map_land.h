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
    MAP_SEA_SPARKLES = 96,      /* where the sea glints */
    MAP_SEA_SPOTS = 16          /* where things live in the sea: whales, dolphins, penguins and bears on floes */
};

/* The frozen lake of the north pole, in board pixels (its ground is painted by map_land, the skaters glide on it). */
enum {
    MAP_LAKE_X = 96,
    MAP_LAKE_Y = 138,
    MAP_LAKE_RX = 27,
    MAP_LAKE_RY = 13
};

/* A place in the open sea, well clear of the coast and of the others; x < 0 where there was no room for one. */
typedef struct MapSeaSpot {
    int x;
    int y;
    float phase;                /* 0..1: where in its own cycle whatever lives there is */
} MapSeaSpot;

typedef struct MapSparkle {
    int x;                      /* screen position, and where in its blink cycle it is */
    int y;
    float phase;
} MapSparkle;

/*
 * Paints the sea and the island into `surface` (view_w x MAP_LAND_H) with the
 * board's left edge at `offset_x`, and picks where the sea sparkles
 * (MAP_SEA_SPARKLES of them, all on open water) and the spots of sea life (MAP_SEA_SPOTS at most: a screen with no sea
 * to spare has none).
 */
void map_land_paint(SDL_Surface *surface, int view_w, int offset_x,
                    MapSparkle sparkles[MAP_SEA_SPARKLES], MapSeaSpot spots[MAP_SEA_SPOTS]);

#endif /* BERNIE_MAP_LAND_H */
