/*
 * draw_ghost.[ch] - The Cold Cemetery's ghost: a pale sheet of mist with hollow eyes, seen through, drifting and swooping with its tail streaming behind.
 */
#ifndef BERNIE_DRAW_GHOST_H
#define BERNIE_DRAW_GHOST_H

#include <SDL.h>

typedef struct GhostRig {
    float clock;
    float lunge;        /* 0 drifting .. 1 flung at him: arms out, mouth wide */
} GhostRig;

/* Paints it with its middle at screen pixel (x, y), facing `dir`. */
void draw_ghost(SDL_Renderer *renderer, const GhostRig *ghost, int x, int y, int dir);

#endif /* BERNIE_DRAW_GHOST_H */
