/*
 * draw_hot_cave.[ch] - The Hidden Cave Spring: the glowing inside of the rock (the monkeys' chamber and the coin room), the steam curtain over its mouth that the fan blows apart, and the bamboo gate
 * its lever draws up into the rock. The barriers' tiles are solid but unpainted: this is their picture.
 */
#ifndef BERNIE_DRAW_HOT_CAVE_H
#define BERNIE_DRAW_HOT_CAVE_H

#include <SDL2/SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* Before the tiles: the walls behind the chamber and the room. */
void draw_hot_cave_back(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);
/* At the lookout, once the pole is his: the sun breaking through over the valley and the monkeys splashing in the pool below. */
void draw_hot_finish(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);
/* After the props and the captives: the curtain and the gate. */
void draw_hot_cave_front(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HOT_CAVE_H */
