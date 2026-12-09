/*
 * draw_map_caption.[ch] - The panel at the foot of the map that says which stage Bernie stands on: a round
 * medallion with its number, the name, its state (ENTER > PLAY blinking, CLEARED, COMING SOON) and, for a stage
 * that can be played, how hard it is in five snowflakes. A bend of the road shows the world's name alone.
 */
#ifndef BERNIE_DRAW_MAP_CAPTION_H
#define BERNIE_DRAW_MAP_CAPTION_H

#include <SDL.h>

#include "ui/worldmap.h"

void draw_map_caption(SDL_Renderer *renderer, const WorldMap *map, float time);

#endif /* BERNIE_DRAW_MAP_CAPTION_H */
