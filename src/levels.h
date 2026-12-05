/*
 * levels.h - Level data.
 */
#ifndef BERNIE_LEVELS_H
#define BERNIE_LEVELS_H

#include <stdbool.h>

#include "geometry.h"
#include "tilemap.h"

/*
 * Single-screen room used to develop and tune the engine: flat floor, floating
 * platforms, stairs, a low bar to jump over or duck under, and a stack of
 * breakable presents blocking the way to the stairs.
 * `spawn` receives the position of Bernie's feet.
 */
bool levels_load_test_room(TileMap *map, Vec2 *spawn);

#endif /* BERNIE_LEVELS_H */
