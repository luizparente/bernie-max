/*
 * backdrop_catacombs.[ch] - What is behind the play in the catacombs: far arches falling away into black, old brick between the pillars, niches with their bones, cobwebs, roots and chains.
 * Painted by where the camera is, at a slower pace than the floor. The secret chamber is the same stone with a tall carved arch in its middle.
 */
#ifndef BERNIE_BACKDROP_CATACOMBS_H
#define BERNIE_BACKDROP_CATACOMBS_H

#include <SDL.h>
#include <stdbool.h>

/* `camera` in world px, `time` in seconds (water drips). `chamber` paints the secret chamber's grander wall. */
#define CATACOMB_NO_ARCH (-100000)

/* `arch_x` is where the secret chamber's great arch stands on the screen (its middle), or CATACOMB_NO_ARCH. */
void draw_catacomb_backdrop(SDL_Renderer *renderer, int camera, int view_w, float time, int arch_x);

#endif /* BERNIE_BACKDROP_CATACOMBS_H */
