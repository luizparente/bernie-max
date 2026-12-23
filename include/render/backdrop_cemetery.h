/*
 * backdrop_cemetery.[ch] - The night behind the Cold Cemetery: a torn sky with a great cold moon, hills crowded with far headstones and bare trees, and the fog that lies over everything.
 */
#ifndef BERNIE_BACKDROP_CEMETERY_H
#define BERNIE_BACKDROP_CEMETERY_H

#include <SDL.h>

void draw_cemetery_backdrop(SDL_Renderer *renderer, int camera, int view_w, float time);

/* The fog, laid over the world: drifting banks, thickest at the ground. `thick` 0..1. */
void draw_grave_fog(SDL_Renderer *renderer, int camera, int view_w, float time, float thick);

#endif /* BERNIE_BACKDROP_CEMETERY_H */
