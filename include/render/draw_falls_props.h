/*
 * draw_falls_props.[ch] - The Fishing Camp's furniture (world/falls_props.h), painted per pixel standing ON the floor line: a fishing hut (plank walls with a lit right edge, a snowy pitched roof over red shingles, a door,
 * a warm window with its glow, a chimney with smoke that rises), a drying rack with a row of swaying fish, a stack of crates, a hoop-banded barrel and a lamp post with a glowing lantern. Light from the upper right.
 * Every one is drawn from its base line up, so none can float; nothing is solid.
 */
#ifndef BERNIE_DRAW_FALLS_PROPS_H
#define BERNIE_DRAW_FALLS_PROPS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* How far a prop's picture reaches from the middle of its base: sideways (the hut's eaves) and up (the hut's chimney smoke). A border test checks it. */
#define FALLS_PROP_REACH_X 36
#define FALLS_PROP_REACH_UP 80

void draw_falls_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_FALLS_PROPS_H */
