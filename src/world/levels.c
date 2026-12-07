#include "world/levels.h"

#include <stddef.h>

#include "core/config.h"

/* The room must exactly fill one screen: 16 x 14 tiles. */
static const char *const k_test_room[] = {
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "...BBBB.........",
    "................",
    "...........X....",
    ".......BBBB....B",
    "....BB......X.BB",
    ".P..........XBBB",
    "################",
    "################",
};

#define TEST_ROOM_ROWS ((int)(sizeof k_test_room / sizeof k_test_room[0]))

_Static_assert(TEST_ROOM_ROWS == SCREEN_H / TILE_SIZE,
               "test room must be exactly one screen tall");
_Static_assert(TEST_ROOM_COLS * TILE_SIZE == MIN_SCREEN_W,
               "test room must be exactly the minimum screen width");

static int clamp_int(int value, int low, int high)
{
    return value < low ? low : (value > high ? high : value);
}

bool levels_load_test_room(TileMap *map, Vec2 *spawn, int cols)
{
    map->cols = 0;
    map->rows = 0;
    map->tiles = NULL;
    if (cols < TEST_ROOM_COLS) {
        return false;
    }

    TileMap room;
    Vec2 room_spawn;
    if (!tilemap_load_ascii(&room, k_test_room, TEST_ROOM_ROWS, &room_spawn)) {
        return false;
    }
    if (!tilemap_init(map, cols, room.rows)) {
        tilemap_free(&room);
        return false;
    }

    /* The room sits in the middle; beyond it only the floor carries on. */
    const int pad = (cols - room.cols) / 2;
    for (int row = 0; row < room.rows; row++) {
        for (int col = 0; col < cols; col++) {
            const bool inside = col >= pad && col < pad + room.cols;
            const TileType type =
                tilemap_get(&room, clamp_int(col - pad, 0, room.cols - 1), row);
            if (inside || type == TILE_GROUND) {
                tilemap_set(map, col, row, type);
            }
        }
    }
    *spawn = (Vec2){ room_spawn.x + (float)(pad * TILE_SIZE), room_spawn.y };

    tilemap_free(&room);
    return true;
}
