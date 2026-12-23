/*
 * draw_sleigh.[ch] - Santa's sleigh with its sack, in two halves so the riders stand inside it: the far side and the sack first, then (after the riders) the near side and the runners.
 * (x, y) is the middle of the runners' foot on the screen; the sleigh faces right.
 */
#ifndef BERNIE_DRAW_SLEIGH_H
#define BERNIE_DRAW_SLEIGH_H

#include <SDL.h>

#define SLEIGH_HALF 58      /* from the middle to its ends */
#define SLEIGH_FLOOR 14     /* the riders' feet, px above (x, y) */

void draw_sleigh_back(SDL_Renderer *renderer, int x, int y, float time);
void draw_sleigh_front(SDL_Renderer *renderer, int x, int y, float time);

/* A wrapped present tumbling, its middle at (x, y): `look` picks its papers, `spin` radians turned. */
void draw_gift(SDL_Renderer *renderer, int x, int y, int look, float spin);

#endif /* BERNIE_DRAW_SLEIGH_H */
