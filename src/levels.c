#include "levels.h"

#include "config.h"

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

bool levels_load_test_room(TileMap *map, Vec2 *spawn)
{
    return tilemap_load_ascii(map, k_test_room, TEST_ROOM_ROWS, spawn);
}
