/*
 * fx_rockfall.[ch] - A rock bursting (see rockfall.h): when a stalactite, a cave-in's rock or a boulder hits the ground (ROCK_EVENT_LAND) a puff of grey dust rolls out along the floor and a spray of
 * grit leaps from where it hit, under the pieces the painter flies (render/draw_rock_shards). A pebble kicks up only a speck. Read-only (fx.h).
 */
#ifndef BERNIE_FX_ROCKFALL_H
#define BERNIE_FX_ROCKFALL_H

#include "presentation/fx.h"

void fx_observe_rockfall(Fx *fx, const Game *game);

#endif /* BERNIE_FX_ROCKFALL_H */
