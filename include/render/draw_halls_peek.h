/*
 * draw_halls_peek.[ch] - The way into the Snow Queen's Halls, shown at the end of the stage before them so the change of stage has some continuity: the front of the palace of ice, two silver doors
 * standing ajar with the light of the chandeliers behind them, a pointed gable with its snowflake, a slender spire at either side, and a small signpost SNOW QUEEN'S HALLS planted beside the doors, to their left. Lit from the
 * upper right. Scenery only; all of it stands on the floor line.
 */
#ifndef BERNIE_DRAW_HALLS_PEEK_H
#define BERNIE_DRAW_HALLS_PEEK_H

#include <SDL.h>

#include "render/sprites.h"

/* The box it is painted in: HALLS_PEEK_WIDTH px from `left_x`, HALLS_PEEK_HEIGHT tall, its last row on floor_y - 1. */
#define HALLS_PEEK_WIDTH   80
#define HALLS_PEEK_HEIGHT  88

void draw_halls_peek(SDL_Renderer *renderer, const SpriteSheet *sheet, int left_x, int floor_y, float time);

#endif /* BERNIE_DRAW_HALLS_PEEK_H */
