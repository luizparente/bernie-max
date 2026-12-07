#include "core/config.h"
#include "world/levels.h"
#include "test.h"
#include "world/tilemap.h"

#define ROWS (SCREEN_H / TILE_SIZE)
#define FLOOR_ROW 12

static int count_tiles(const TileMap *map, TileType type)
{
    int count = 0;
    for (int row = 0; row < map->rows; row++) {
        for (int col = 0; col < map->cols; col++) {
            count += tilemap_get(map, col, row) == type ? 1 : 0;
        }
    }
    return count;
}

static void test_design_width_is_the_original_room(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(levels_load_test_room(&map, &spawn, TEST_ROOM_COLS));

    CHECK(map.cols == TEST_ROOM_COLS && map.rows == ROWS);
    CHECK_NEAR(spawn.x, 24.0f, 0.01f);          /* column 1, centred */
    CHECK_NEAR(spawn.y, 12.0f * TILE_SIZE, 0.01f);
    CHECK(tilemap_get(&map, 11, 8) == TILE_PRESENT);
    tilemap_free(&map);
}

static void test_wider_rooms_are_centred_and_keep_the_floor(void)
{
    TileMap narrow;
    TileMap wide;
    Vec2 narrow_spawn;
    Vec2 wide_spawn;
    const int cols = 30;                        /* 7 extra tiles per side */
    const int pad = (cols - TEST_ROOM_COLS) / 2;

    CHECK(levels_load_test_room(&narrow, &narrow_spawn, TEST_ROOM_COLS));
    CHECK(levels_load_test_room(&wide, &wide_spawn, cols));
    CHECK(wide.cols == cols && wide.rows == ROWS);

    /* Same room, shifted to the middle. */
    CHECK_NEAR(wide_spawn.x, narrow_spawn.x + (float)(pad * TILE_SIZE), 0.01f);
    CHECK_NEAR(wide_spawn.y, narrow_spawn.y, 0.01f);
    for (int row = 0; row < ROWS; row++) {
        for (int col = 0; col < TEST_ROOM_COLS; col++) {
            CHECK(tilemap_get(&wide, col + pad, row) ==
                  tilemap_get(&narrow, col, row));
        }
    }

    /* Nothing but floor outside it: the floor runs unbroken to both edges. */
    for (int col = 0; col < cols; col++) {
        CHECK(tilemap_get(&wide, col, FLOOR_ROW) == TILE_GROUND);
        CHECK(tilemap_get(&wide, col, FLOOR_ROW + 1) == TILE_GROUND);
        if (col < pad || col >= pad + TEST_ROOM_COLS) {
            for (int row = 0; row < FLOOR_ROW; row++) {
                CHECK(tilemap_get(&wide, col, row) == TILE_EMPTY);
            }
        }
    }
    CHECK(count_tiles(&wide, TILE_PRESENT) == count_tiles(&narrow, TILE_PRESENT));
    CHECK(count_tiles(&wide, TILE_BRICK) == count_tiles(&narrow, TILE_BRICK));

    tilemap_free(&narrow);
    tilemap_free(&wide);
}

static void test_odd_widths_work(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(levels_load_test_room(&map, &spawn, 27));     /* uneven padding */
    CHECK(map.cols == 27);
    /* Bernie still starts on the floor. */
    const int col = (int)(spawn.x / (float)TILE_SIZE);
    CHECK(tilemap_get(&map, col, 11) == TILE_EMPTY);
    CHECK(tilemap_get(&map, col, FLOOR_ROW) == TILE_GROUND);
    tilemap_free(&map);
}

static void test_too_narrow_is_rejected(void)
{
    TileMap map;
    Vec2 spawn;
    CHECK(!levels_load_test_room(&map, &spawn, TEST_ROOM_COLS - 1));
    CHECK(map.tiles == NULL && map.cols == 0);
    CHECK(!levels_load_test_room(&map, &spawn, 0));
}

void test_levels(void)
{
    test_design_width_is_the_original_room();
    test_wider_rooms_are_centred_and_keep_the_floor();
    test_odd_widths_work();
    test_too_narrow_is_rejected();
}
