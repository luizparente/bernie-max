/*
 * draw_falls_peek.[ch] - The way into Arctic Falls, past the finish pole of the Snow Fort (the user, 2026-12-21: "at the very end of the stage that comes before Arctic Falls, as a glimpse of
 * Arctic Falls so that the transition shows some continuity"). On the keep's roof, a little way past the pole: a cliff of blue glacier ice with a snow crown and the falls themselves coming
 * down it in three frozen tiers (a ledge with a fringe of icicles between each, the ribbon widening and shifting as it falls, a glint running down it), drifts and a rising mist at its foot,
 * and a wooden signpost, ARCTIC FALLS, planted in the snow in front. Painted in the falls' own ramp (backdrop_falls.c's glacier blues, the camp's wood and snow), lit from the upper right. Scenery
 * only: the pole is still the end of the fort and the falls start as every next stage does. Drawn behind Bernie with the other scenery, and only in the fort. Nothing floats: the post stands
 * on the floor line and the cliff stands on it too.
 */
#ifndef BERNIE_DRAW_FALLS_PEEK_H
#define BERNIE_DRAW_FALLS_PEEK_H

#include <SDL.h>

#include "render/sprites.h"
#include "world/game.h"

/* The box it is painted in: it begins FALLS_PEEK_COLS_AFTER_POLE tiles past the pole, is FALLS_PEEK_WIDTH px wide and FALLS_PEEK_HEIGHT tall, its last row on the floor (a border test checks
 * nothing is painted past it). */
#define FALLS_PEEK_COLS_AFTER_POLE 1
#define FALLS_PEEK_WIDTH           80
#define FALLS_PEEK_HEIGHT          88      /* (the keep's roof is only ~96 px under the top of the screen: nothing taller fits) */

void draw_falls_peek(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w, float time);

#endif /* BERNIE_DRAW_FALLS_PEEK_H */
