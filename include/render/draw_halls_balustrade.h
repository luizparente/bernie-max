/*
 * draw_halls_balustrade.[ch] - The balustrade of the halls' sweeping staircases: a sloping marble handrail capped in gold, turned balusters standing on every tread and a newel post with a crystal ball at
 * either end. Scenery behind whoever climbs: nothing of it is stood on.
 */
#ifndef BERNIE_DRAW_HALLS_BALUSTRADE_H
#define BERNIE_DRAW_HALLS_BALUSTRADE_H

#include <SDL.h>

#include "world/halls_props.h"

typedef HallsRun BalustradeRun;
#define BALUSTRADE_UP       BALUSTRADE_RUN_UP
#define BALUSTRADE_DOWN     BALUSTRADE_RUN_DOWN
#define BALUSTRADE_LEVEL    BALUSTRADE_RUN_LEVEL

/* Its left end at screen x, `floor_y` the line its low end stands on (the landing's surface when level), `run` px long, climbing `rise` px in 16 px treads (run == rise for a stair of them). */
void draw_halls_balustrade(SDL_Renderer *renderer, int x, int floor_y, int run, int rise, BalustradeRun way);

#endif /* BERNIE_DRAW_HALLS_BALUSTRADE_H */
