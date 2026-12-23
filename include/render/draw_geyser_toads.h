/*
 * draw_geyser_toads.[ch] - The Hot Springs' Geyser Toads: hand-shaded frames (geyser_toad_art.h), one drawing per pose: breathing in the water with a blink (4), the throat swelling and at last
 * flushing hot (4: the warning), the gaping spit (4), the hop from pool to pool (5), and reeling (2). Painted through the shape canvas (flung and frozen like every creature); the box is
 * TOAD_RADIUS px (border-tested). The arc of scalding water, the splash where it lands and the rings round a sitting toad are painters of their own.
 */
#ifndef BERNIE_DRAW_GEYSER_TOADS_H
#define BERNIE_DRAW_GEYSER_TOADS_H

#include <SDL.h>

#include "npc/geyser_toad.h"
#include "render/sprites.h"
#include "world/game.h"


/* One toad with its waterline at screen pixel (sx, sy). */
void draw_geyser_toad_at(SDL_Renderer *renderer, const GeyserToad *toad, int sx, int sy);

void draw_geyser_toads(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

/* The foam and rings where each sits in the water, the globs in the air with the arc trailing them, and the splashes: drawn after the toads. */
void draw_geyser_toad_water(SDL_Renderer *renderer, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_GEYSER_TOADS_H */
