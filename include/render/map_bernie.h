/*
 * map_bernie.[ch] - The little Bernie of the world map: half his size (12x12
 * where the game's Bernie is 24x24), hand-drawn in the game's palette, seen from
 * the front, the back and the side like a Super Mario World overworld walker.
 * Only the map uses him; the side frames face right (the map mirrors them).
 */
#ifndef BERNIE_MAP_BERNIE_H
#define BERNIE_MAP_BERNIE_H

#include <SDL.h>
#include <stdbool.h>

#include "render/sprite_art.h"

enum {
    MINI_W = 12,
    MINI_H = 12
};

typedef enum MiniFrame {
    MINI_FRONT_IDLE,
    MINI_FRONT_STEP_A,
    MINI_FRONT_STEP_B,
    MINI_BACK_IDLE,
    MINI_BACK_STEP_A,
    MINI_BACK_STEP_B,
    MINI_SIDE_IDLE,
    MINI_SIDE_STEP_0,           /* four frames of the side walk */
    MINI_SIDE_STEP_1,
    MINI_SIDE_STEP_2,
    MINI_SIDE_STEP_3,
    MINI_CHEER,                 /* both arms up: the hop for joy */
    MINI_FRAMES
} MiniFrame;

/* Paints one frame with its top-left cell at (x, y). False if the art is malformed. */
bool mini_bernie_paint(SDL_Surface *surface, int x, int y, MiniFrame frame);

/* ...which is this, for one bitmap (public so that the SDL test can hand it a malformed one). */
bool mini_bernie_blit(SDL_Surface *surface, int x, int y, const Bitmap *bitmap);

#endif /* BERNIE_MAP_BERNIE_H */
