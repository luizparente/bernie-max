/*
 * levels.h - Level data.
 */
#ifndef BERNIE_LEVELS_H
#define BERNIE_LEVELS_H

#include <stdbool.h>

#include "core/geometry.h"
#include "world/tilemap.h"

/* Width of the hand-made test room, in tiles (the minimum screen width). */
#define TEST_ROOM_COLS 16

/*
 * Single-screen room used to develop and tune the engine: flat floor, floating
 * platforms, stairs, a low bar to jump over or duck under, and a stack of
 * breakable presents blocking the way to the stairs.
 *
 * The room is built `cols` tiles wide (at least TEST_ROOM_COLS) so it can fill
 * a widescreen display: the original layout is centred and the floor runs on
 * to both edges. `spawn` receives the position of Bernie's feet.
 */
bool levels_load_test_room(TileMap *map, Vec2 *spawn, int cols);

#endif /* BERNIE_LEVELS_H */
