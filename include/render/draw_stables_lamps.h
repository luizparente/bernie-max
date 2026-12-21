/*
 * draw_stables_lamps.[ch] - Reindeer Stables' lamp posts: iron posts with a scrolled arm and a glowing lantern that stand in the FOREGROUND, over Bernie and the creatures (the user, 2026-12-20), and always on the real floor, its foot sunk into the snow the way a front pine's trunk is (draw_plant_in_snow). Where they stand
 * is a pure function of the map's ground (never of what stands on it, so breaking a present moves nothing): about every 26 columns outdoors (the yard and the paddock), on a flat stretch of TILE_GROUND, never over a pit or a rotted board.
 */
#ifndef BERNIE_DRAW_STABLES_LAMPS_H
#define BERNIE_DRAW_STABLES_LAMPS_H

#include <SDL.h>
#include <stdbool.h>

#include "presentation/fx.h"
#include "render/sprites.h"
#include "world/game.h"

#define STABLES_LAMP_SPACING_COLS 26
#define STABLES_LAMP_FOOT_HALF    8     /* the snow that is drawn over a post's foot reaches this far either side of it (the drift is 7) */

/* The lamp of segment `segment` (0, 1, 2...): its column and the row of the floor it stands on, or false when this segment has none (it would be indoors or over no flat ground). */
bool stables_lamp_in_segment(const TileMap *map, int segment, int *col, int *floor_row);

void draw_stables_lamps(SDL_Renderer *renderer, const SpriteSheet *sheet, const Game *game, int origin_x, int view_w);

#endif /* BERNIE_DRAW_STABLES_LAMPS_H */
