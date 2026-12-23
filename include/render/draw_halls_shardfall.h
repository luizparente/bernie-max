/*
 * draw_halls_shardfall.[ch] - Crystal shards coming down in the Snow Queen's Halls (off a shaken chandelier or a breaking mirror): they drop tumbling, and break into chips and a glint where they strike the floor.
 * Drawn from the age of the fall alone, so it holds nothing and changes nothing.
 */
#ifndef BERNIE_DRAW_HALLS_SHARDFALL_H
#define BERNIE_DRAW_HALLS_SHARDFALL_H

#include <SDL.h>

#define HALLS_SHARDFALL_SHARDS 5

/* `age` seconds after they broke loose at height `top_y` about `cx`; `floor_y` is where they strike. Nothing is drawn before 0 or after the last chip has gone. */
void draw_halls_shardfall(SDL_Renderer *renderer, int cx, int top_y, int floor_y, float age);

#endif /* BERNIE_DRAW_HALLS_SHARDFALL_H */
