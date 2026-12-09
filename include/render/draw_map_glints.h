/*
 * draw_map_glints.[ch] - Stars of light that flash on the ice and the snow of the world map: on its crystals, glaciers,
 * peaks, falls and palace, and here and there on the plain snow, each a four-pointed star that opens and closes in
 * its own time. `scenery` is what map_scenery placed (board coordinates), `offset_x` where the board starts on the screen.
 * Read-only.
 */
#ifndef BERNIE_DRAW_MAP_GLINTS_H
#define BERNIE_DRAW_MAP_GLINTS_H

#include <SDL.h>

#include "render/map_props.h"
#include "render/map_scenery.h"

void draw_map_glints(SDL_Renderer *renderer, const MapPropRect props[MAP_PROP_COUNT],
                     const MapPlacement scenery[], int scenery_count, int offset_x, float time);

#endif /* BERNIE_DRAW_MAP_GLINTS_H */
