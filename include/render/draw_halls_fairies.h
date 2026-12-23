/*
 * draw_halls_fairies.[ch] - The captive snow-fairies of the Snow Queen's Halls: each in a six-sided prism lantern on a silver foot, hands clasped, looking up and hoping; freed, the lantern's cap is
 * off and she flutters up out of it in a trail of light. Five gowns.
 */
#ifndef BERNIE_DRAW_HALLS_FAIRIES_H
#define BERNIE_DRAW_HALLS_FAIRIES_H

#include <SDL.h>
#include <stdbool.h>

#include "render/sprites.h"
#include "world/game.h"

#define FAIRY_GOWNS 5

/* One lantern standing on the floor at screen (sx, sy): `gown` 0 .. FAIRY_GOWNS - 1, `freed` once she is out. */
void draw_fairy_at(SDL_Renderer *renderer, const SpriteSheet *sheet, int gown, bool freed, int sx, int sy, float time);

/* The captives of the stage: the villagers of the halls, each drawn as a fairy in her lantern. */
void draw_halls_captives(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

/* Every lantern of the halls (the QPROP_FAIRY props: `variant` the gown, `state` 1 freed). */
void draw_halls_fairies(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_HALLS_FAIRIES_H */
