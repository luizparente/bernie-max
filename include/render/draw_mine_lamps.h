/*
 * draw_mine_lamps.[ch] - The lamps of Abandoned Mine: every lamp hangs on a chain from the roof (the user, 2026-12-18). Each is a small cage of iron round a flame that flickers
 * (`mine_lamp_flicker`); the flame and a warm bloom round it are the only warm colour of the stage. The lamp itself is drawn behind the creatures and Bernie, under the dark (its pool cuts the dark away, so it shows; nothing of it is ever in front of him), the bloom over it
 * (draw_mine_lamp_bloom: the flame light of draw_flame_light.h, the same as the Miner's Torch gives off, 2026-12-18). Render only.
 */
#ifndef BERNIE_DRAW_MINE_LAMPS_H
#define BERNIE_DRAW_MINE_LAMPS_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

void draw_mine_lamps(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

/* The flame of a lamp, shared with every stage that lights a caged flame (the Fishing Camp's lamp posts): a teardrop in three tones wavering with `flicker` (about 1.0), centred at cx, cy.
 * The light round it is `flame_light_under`/`flame_light_over` of draw_flame_light.h. */
void mine_lamp_paint_flame(SDL_Renderer *renderer, int cx, int cy, float flicker, float time);

/* The amber bloom of every lamp on screen, drawn over the dark. */
void draw_mine_lamp_bloom(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_MINE_LAMPS_H */
