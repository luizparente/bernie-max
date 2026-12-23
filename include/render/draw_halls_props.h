/*
 * draw_halls_props.[ch] - What stands and lies on the floor of the Snow Queen's Halls (world/halls_props.h): silver candelabras with blue flames, crystal spikes, frozen rose petals, crystal shards,
 * a dropped mask, fan and glove, the ice sculptures, lever boxes, prism sockets, and the silver crystal coin. Lit from the upper right; all of it rests on the floor line.
 */
#ifndef BERNIE_DRAW_HALLS_PROPS_H
#define BERNIE_DRAW_HALLS_PROPS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* One standing prop with its foot at screen (sx, sy): `state` as in halls_props.h; `time` moves flames and glints. Hung and wall kinds paint nothing here. */
void draw_halls_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, HallsPropKind kind, int state, int sx, int sy, float time);

/* Every standing prop on screen (the fairies' lanterns are draw_halls_fairies'). */
void draw_halls_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HALLS_PROPS_H */
