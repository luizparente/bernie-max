/*
 * draw_pass_props.[ch] - What is scattered over Blizzard Pass (pass_props.h): skulls, ribcages, femurs and spines half-buried in the snow, rusted swords and broken shields in the drifts,
 * footprints and drag marks, piles of bones, sled wrecks, dead trees with bones tangled in their branches, the wind-shelter rocks, lantern posts and the graveyard's headstones and grave
 * markers; and, in front of everything, the tattered banners. All painted pixel by pixel in the pass's palette, the light from the upper right.
 */
#ifndef BERNIE_DRAW_PASS_PROPS_H
#define BERNIE_DRAW_PASS_PROPS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* One prop of kind `kind` standing on the snow at screen (sx, sy): `time` moves what moves (a banner in the wind, the lantern's glow). */
void draw_pass_prop_at(SDL_Renderer *renderer, const SpriteSheet *sheet, PassPropKind kind, int variant, int sx, int sy, float time, float wind);

/* Everything behind Bernie (every kind but the banners), and the banners in front of him. */
void draw_pass_props(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);
void draw_pass_banners(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_PASS_PROPS_H */
