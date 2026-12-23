/*
 * draw_cage.[ch] - The Witch's cage round Santa: iron bars under a pointed roof, held shut by her great padlock. It is painted in two halves so that he sits inside it: the back before him
 * and the front after. `broken` is how far open it has burst, 0 shut .. 1 the door off and the bars bent.
 */
#ifndef BERNIE_DRAW_CAGE_H
#define BERNIE_DRAW_CAGE_H

#include <SDL.h>

#define CAGE_WIDTH 68
#define CAGE_HEIGHT 80

/* (x, y) is the middle of the cage's floor on the screen. `clock` makes the lock's spell glimmer; `shake` is a sideways jolt in px (a blow on it). */
void draw_cage_back(SDL_Renderer *renderer, int x, int y, float broken, int shake);
void draw_cage_front(SDL_Renderer *renderer, int x, int y, float broken, float clock, int shake);

#endif /* BERNIE_DRAW_CAGE_H */
