#include "core/config.h"
#include "test.h"
#include "world/tilemap.h"

static void test_loading(void)
{
    static const char *const rows[] = {
        "....",
        ".P.X",
        "#B##",
    };
    static const char *const with_ladder[] = { ".H.", "PH.", "###" };
    TileMap map;
    Vec2 spawn = { 0.0f, 0.0f };

    CHECK(tilemap_load_ascii(&map, rows, 3, &spawn));
    CHECK(map.cols == 4 && map.rows == 3);
    CHECK(tilemap_get(&map, 0, 2) == TILE_GROUND);
    CHECK(tilemap_get(&map, 1, 2) == TILE_BRICK);
    CHECK(tilemap_get(&map, 3, 1) == TILE_PRESENT);
    CHECK(tilemap_get(&map, 1, 1) == TILE_EMPTY);
    CHECK_NEAR(spawn.x, 1.5 * TILE_SIZE, 0.001);    /* bottom-centre of 'P' */
    CHECK_NEAR(spawn.y, 2.0 * TILE_SIZE, 0.001);
    tilemap_free(&map);
    CHECK(map.tiles == NULL);

    /* A ladder is a tile of its own: there to climb, not to stand against. */
    CHECK(tilemap_load_ascii(&map, with_ladder, 3, &spawn));
    CHECK(tilemap_get(&map, 1, 0) == TILE_LADDER);
    CHECK(tilemap_get(&map, 1, 1) == TILE_LADDER);
    CHECK(!tile_type_is_solid(TILE_LADDER));
    CHECK(!tile_type_is_breakable(TILE_LADDER));
    CHECK(!tilemap_is_solid(&map, 1, 0));
    tilemap_free(&map);
}

static void test_rejects_bad_input(void)
{
    static const char *const ragged[] = { "....", "..." };
    static const char *const unknown[] = { "..?.", ".P.." };
    static const char *const no_spawn[] = { "....", "####" };
    TileMap map;
    Vec2 spawn;

    CHECK(!tilemap_load_ascii(&map, ragged, 2, &spawn));
    CHECK(!tilemap_load_ascii(&map, unknown, 2, &spawn));
    CHECK(!tilemap_load_ascii(&map, no_spawn, 2, &spawn));
    CHECK(!tilemap_load_ascii(&map, no_spawn, 0, &spawn));
    /* A spawn is optional when the caller does not ask for one. */
    CHECK(tilemap_load_ascii(&map, no_spawn, 2, NULL));
    tilemap_free(&map);
}

static void test_world_bounds(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 4, 4));

    CHECK(tilemap_is_solid(&map, -1, 0));   /* side walls are solid */
    CHECK(tilemap_is_solid(&map, 4, 0));
    CHECK(!tilemap_is_solid(&map, 0, -1));  /* open above ... */
    CHECK(!tilemap_is_solid(&map, 0, 4));   /* ... and below (pits) */
    CHECK(tilemap_get(&map, 99, 99) == TILE_EMPTY);
    tilemap_set(&map, 99, 99, TILE_GROUND); /* silently ignored */

    tilemap_free(&map);
}

static void test_rect_queries(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 4, 4));
    tilemap_set(&map, 1, 1, TILE_GROUND);   /* occupies x 16..32, y 16..32 */

    CHECK(tilemap_rect_is_blocked(&map, (Rect){ 20, 20, 4, 4 }));
    CHECK(tilemap_rect_is_blocked(&map, (Rect){ 10, 10, 8, 8 }));
    /* Merely touching an edge is not a collision. */
    CHECK(!tilemap_rect_is_blocked(&map, (Rect){ 0, 16, 16, 16 }));
    CHECK(!tilemap_rect_is_blocked(&map, (Rect){ 32, 16, 16, 16 }));
    CHECK(!tilemap_rect_is_blocked(&map, (Rect){ 16, 0, 16, 16 }));
    CHECK(!tilemap_rect_is_blocked(&map, (Rect){ 16, 32, 16, 16 }));

    tilemap_free(&map);
}

static void test_breaking(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 4, 2));
    tilemap_set(&map, 1, 0, TILE_PRESENT);
    tilemap_set(&map, 2, 0, TILE_PRESENT);
    tilemap_set(&map, 3, 0, TILE_BRICK);

    /* Hits only the first present; bricks are never destroyed. */
    CHECK(tilemap_break_in_rect(&map, (Rect){ 18, 4, 8, 8 }, NULL, 0) == 1);
    CHECK(tilemap_get(&map, 1, 0) == TILE_EMPTY);
    CHECK(tilemap_get(&map, 2, 0) == TILE_PRESENT);
    CHECK(tilemap_break_in_rect(&map, (Rect){ 48, 4, 8, 8 }, NULL, 0) == 0);
    CHECK(tilemap_get(&map, 3, 0) == TILE_BRICK);
    /* A rect spanning two cells breaks both. */
    tilemap_set(&map, 1, 0, TILE_PRESENT);
    TileCell cells[4];
    CHECK(tilemap_break_in_rect(&map, (Rect){ 28, 4, 8, 8 }, cells, 4) == 2);
    CHECK(cells[0].col == 1 && cells[0].row == 0);
    CHECK(cells[0].type == TILE_PRESENT);
    CHECK(cells[1].col == 2);

    /* A small buffer still destroys everything and reports the full count. */
    tilemap_set(&map, 1, 0, TILE_PRESENT);
    tilemap_set(&map, 2, 0, TILE_PRESENT);
    CHECK(tilemap_break_in_rect(&map, (Rect){ 28, 4, 8, 8 }, cells, 1) == 2);
    CHECK(tilemap_get(&map, 2, 0) == TILE_EMPTY);

    tilemap_free(&map);
}

static void test_snowy_surfaces(void)
{
    static const char *const rows[] = {
        "........",
        "..X.B...",
        "..#.#...",
        "########",
        "########",
    };
    TileMap map;
    CHECK(tilemap_load_ascii(&map, rows, 5, NULL));

    CHECK(tilemap_is_snowy(&map, 0, 3));        /* open-topped ground */
    CHECK(tilemap_is_snowy(&map, 2, 2));        /* under a present: still */
    CHECK(tilemap_is_snowy(&map, 4, 2));        /* under a brick: still */
    CHECK(!tilemap_is_snowy(&map, 0, 4));       /* under more ground */
    CHECK(!tilemap_is_snowy(&map, 2, 3));
    CHECK(!tilemap_is_snowy(&map, 2, 1));       /* a present is not snowy */
    CHECK(!tilemap_is_snowy(&map, 4, 1));       /* nor is a brick */
    CHECK(!tilemap_is_snowy(&map, 1, 1));       /* nor air */
    CHECK(!tilemap_is_snowy(&map, -1, 3));      /* nor outside the map */
    CHECK(!tilemap_is_snowy(&map, 0, 99));
    tilemap_free(&map);
}

/* A shelf is a tile of its own: not solid for anything that asks, but a floor from above (see physics.h). */
static void test_a_shelf_is_a_one_way_tile(void)
{
    static const char *const rows[] = { "....", ".P==", "####" };
    TileMap map;
    Vec2 spawn;
    CHECK(tilemap_load_ascii(&map, rows, 3, &spawn));
    CHECK(tilemap_get(&map, 2, 1) == TILE_SHELF && tilemap_get(&map, 3, 1) == TILE_SHELF);
    CHECK(tile_type_is_one_way(TILE_SHELF) && !tile_type_is_one_way(TILE_GROUND) && !tile_type_is_one_way(TILE_LADDER));
    CHECK(!tile_type_is_one_way((TileType)-1) && !tile_type_is_one_way(TILE_TYPE_COUNT));
    CHECK(!tile_type_is_solid(TILE_SHELF) && !tile_type_is_breakable(TILE_SHELF));
    CHECK(!tilemap_is_solid(&map, 2, 1) && !tilemap_is_snowy(&map, 2, 1));
    CHECK(!tilemap_rect_is_blocked(&map, (Rect){ 2.0f * TILE_SIZE, 1.0f * TILE_SIZE, 8.0f, 8.0f }));
    /* It holds a body up from above: solid ground does, a shelf does, the open air does not, a side wall does. */
    CHECK(tilemap_is_support(&map, 2, 1) && tilemap_is_support(&map, 0, 2) && !tilemap_is_support(&map, 1, 1));
    CHECK(tilemap_is_support(&map, -1, 0) && tilemap_is_support(&map, 4, 0));
    /* A landing seen coming: the shelf counts only while its top is not above the rect's top edge (not once passed). */
    const float top = 1.0f * TILE_SIZE;
    CHECK(tilemap_rect_has_support(&map, (Rect){ 2.0f * TILE_SIZE, top - 4.0f, 8.0f, 8.0f }));       /* feet above it */
    CHECK(tilemap_rect_has_support(&map, (Rect){ 2.0f * TILE_SIZE, top, 8.0f, 8.0f }));             /* feet on it */
    CHECK(!tilemap_rect_has_support(&map, (Rect){ 2.0f * TILE_SIZE, top + 4.0f, 8.0f, 4.0f }));      /* already inside it */
    CHECK(tilemap_rect_has_support(&map, (Rect){ 2.0f * TILE_SIZE, top + 4.0f, 8.0f, 20.0f }));     /* ...but the ground is below */
    CHECK(!tilemap_rect_has_support(&map, (Rect){ 0.0f, 0.0f, 8.0f, 8.0f }));
    tilemap_free(&map);
}

static void test_a_map_with_no_size_is_refused(void)
{
    TileMap map;
    CHECK(!tilemap_init(&map, 0, 10));
    CHECK(map.tiles == NULL && map.cols == 0 && map.rows == 0);
    CHECK(!tilemap_init(&map, 10, 0));
    CHECK(!tilemap_init(&map, -3, 4));
    CHECK(!tilemap_init(&map, 4, -3));
}

void test_tilemap(void)
{
    test_loading();
    test_rejects_bad_input();
    test_world_bounds();
    test_rect_queries();
    test_breaking();
    test_snowy_surfaces();
    test_a_shelf_is_a_one_way_tile();
    test_a_map_with_no_size_is_refused();
}
