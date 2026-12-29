/*
 * map_hat.[ch] - The hats at the size of the world map's little Bernie (map_bernie.h), hand-drawn again rather than shrunk, in the
 * colours of the big ones (sprite_hat.h). Painted over his frames once his clothes are dyed: a hat keeps its own colours.
 */
#ifndef BERNIE_MAP_HAT_H
#define BERNIE_MAP_HAT_H

#include "player/outfit.h"
#include "render/map_bernie.h"

enum {
    MINI_HAT_UP = 6,            /* how far a hat reaches above his frame, at most... */
    MINI_HAT_ASIDE = 2          /* ...and to each side of it */
};

/* Paints it on the frame whose corner is at (x, y); nothing for HAT_NONE. */
void mini_hat_paint(SDL_Surface *surface, int x, int y, Hat hat, MiniFrame frame);

#endif /* BERNIE_MAP_HAT_H */
