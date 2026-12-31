/*
 * draw_barney.[ch] - Barney (npc/barney.h): him in the world, one of his frames on the ground, and him shut in one of the Snow Fort's cells (the pups' cell, draw_pups.h).
 */
#ifndef BERNIE_DRAW_BARNEY_H
#define BERNIE_DRAW_BARNEY_H

#include <SDL.h>
#include <stdbool.h>

#include "npc/barney_frame.h"
#include "render/sprites.h"
#include "world/game.h"

/* His frame with the middle of his feet at screen pixel (sx, sy). */
void draw_barney_frame(SDL_Renderer *renderer, const SpriteSheet *sheet, BarneyFrame frame, int sx, int sy, bool left);

/* Him behind the bars; `crack` 0..1 as the cell breaks. */
void draw_barney_captive_at(SDL_Renderer *renderer, const SpriteSheet *sheet, int sx, int sy, float crack, float time);

/* Him in the world, when he is there to be seen (not in the sky or on the sledge). `time`: the effects' clock. */
void draw_barney(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, float time);

#endif /* BERNIE_DRAW_BARNEY_H */
