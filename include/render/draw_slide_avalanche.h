/*
 * draw_slide_avalanche.[ch] - The avalanche: a powder cloud that rolls down the mountain behind him, painted per frame from its scripted front (slide.h
 * `avalanche_front`). It is built of lobes, spheres of snow that are sorted by depth in a buffer so they heap over one another like a real cloud, each lit from the upper
 * right with a rim of sun on its lit edge, bluer and darker the deeper it lies, and a one pixel indigo ink round the whole. The cloud follows the slope (a lobe stands so far
 * behind the front and so far above the run, wherever the run is there); it is low at its tip and rises behind it; its head leans out ahead of the foot (far ahead at the first
 * rumble, which is how it first shows at the top left of the screen, then the foot catches up); a dense flow of small bright lobes churns along the ground, blocks of ice
 * tumble in it, and puffs run ahead of the tip. When the front runs past the held camera at the end the cloud covers the screen.
 */
#ifndef BERNIE_DRAW_SLIDE_AVALANCHE_H
#define BERNIE_DRAW_SLIDE_AVALANCHE_H

#include <SDL.h>

#include "render/slide_view.h"
#include "world/game.h"

void draw_slide_avalanche(SDL_Renderer *renderer, const Game *game, const SlideView *view, float time);

/* The blown snow of the rumble alone: streaks that run down the slope's way across the whole screen, more of them as it goes on, and a faint veil (drawn over the whole scene, the sledge included: dust in the air is in front of him). */
void draw_slide_haze(SDL_Renderer *renderer, const Game *game, const SlideView *view);

#endif /* BERNIE_DRAW_SLIDE_AVALANCHE_H */
