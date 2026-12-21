/*
 * draw_fort_props.[ch] - What is scattered over the Snow Fort (world/fort_props.h), painted pixel by pixel in the fort's twilight palette with the light from the upper right: snowball pyramids,
 * shovels, buckets, sleds, a snow sculpture of a knight, the KEEP OUT sign, a prisoner's tally marks, the Baron's heraldry on the wall, footprints and drag marks, training dummies, weapon racks and
 * wall torches (each with its own flame light, flickering). Everything is a picture he walks in front of; the torches and the heraldry hang on the wall, so they are lifted off the floor.
 */
#ifndef BERNIE_DRAW_FORT_PROPS_H
#define BERNIE_DRAW_FORT_PROPS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* How far from its floor point a prop's pixels may reach (the torch's cross of light and rising embers are the widest and the highest: 22 and 61), plus 2: border-tested. */
#define FORT_PROP_REACH_X 24
#define FORT_PROP_REACH_UP 63

/* One prop of kind `kind` standing at screen (sx, sy) (sy the floor): `time` moves the torches' flames. */
void draw_fort_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, FortPropKind kind, int variant, int sx, int sy, float time);

/* Every prop on screen. */
void draw_fort_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_FORT_PROPS_H */
