/*
 * draw_steam.[ch] - The Elf Workshop's steam vents: a brass nozzle on the floor that rattles and breathes thin wisps in its warning, a roaring plume of dithered steam while it bursts, a red cap when a valve has shut it; and the cuckoo clock on the wall beside some, whose bird pops out as the hiss begins.
 */
#ifndef BERNIE_DRAW_STEAM_H
#define BERNIE_DRAW_STEAM_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The nozzles and the cuckoo clocks: behind him. */
void draw_steam(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

/* The plumes: in front of him (he is seen to stand in it). */
void draw_steam_jets(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_STEAM_H */
