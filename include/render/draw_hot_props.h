/*
 * draw_hot_props.[ch] - The Hot Springs' furniture and ground detail (world/hot_props.h), from hot_prop_art.h and hot_house_art.h, with their little lives: the lanterns glow, the spout pours
 * a jade thread into a splash, the cave's veil of steam rolls across its mouth, the bun coins and charms bob and glint. Drawn behind the creatures.
 */
#ifndef BERNIE_DRAW_HOT_PROPS_H
#define BERNIE_DRAW_HOT_PROPS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"
#include "world/hot_props.h"

/* One with its anchor at screen pixel (sx, sy). */
void draw_hotsprings_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, const HotProp *prop, int sx, int sy, float time);

void draw_hot_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HOT_PROPS_H */
