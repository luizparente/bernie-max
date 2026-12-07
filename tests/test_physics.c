#include "core/config.h"
#include "world/physics.h"
#include "test.h"
#include "world/tilemap.h"

/* 8x6 room: floor on row 5, a pillar at column 4 (rows 3-4). */
static void make_room(TileMap *map)
{
    static const char *const rows[] = {
        "........",
        "........",
        "........",
        "....B...",
        "....B...",
        "########",
    };
    CHECK(tilemap_load_ascii(map, rows, 6, NULL));
}

static Body make_body(float x, float y, float w, float h)
{
    Body body = { { x, y }, { w, h }, { 0.0f, 0.0f } };
    return body;
}

static void test_lands_flush_on_floor(void)
{
    TileMap map;
    make_room(&map);
    Body body = make_body(8.0f, 20.0f, 12.0f, 22.0f);
    const float floor_top = 5.0f * TILE_SIZE;
    bool landed = false;

    for (int tick = 0; tick < 120 && !landed; tick++) {
        body.vel.y += 1000.0f * TICK_DT;
        landed = physics_move(&map, &body, TICK_DT).bottom;
    }
    CHECK(landed);
    CHECK_NEAR(body.pos.y + body.size.y, floor_top, 0.0001);
    CHECK_NEAR(body.vel.y, 0.0, 0.0001);

    /* Resting: the gravity push is re-detected every single tick. */
    for (int tick = 0; tick < 10; tick++) {
        body.vel.y += 1000.0f * TICK_DT;
        CHECK(physics_move(&map, &body, TICK_DT).bottom);
    }
    tilemap_free(&map);
}

static void test_walls_stop_and_report(void)
{
    TileMap map;
    make_room(&map);

    Body right = make_body(40.0f, 52.0f, 12.0f, 22.0f);  /* pillar at x=64 */
    right.vel.x = 200.0f;
    Contacts c = { false, false, false, false };
    for (int tick = 0; tick < 30 && !c.right; tick++) {
        c = physics_move(&map, &right, TICK_DT);
    }
    CHECK(c.right && !c.left);
    CHECK_NEAR(right.pos.x + right.size.x, 4.0 * TILE_SIZE, 0.0001);
    CHECK_NEAR(right.vel.x, 0.0, 0.0001);

    Body left = make_body(90.0f, 52.0f, 12.0f, 22.0f);   /* pillar ends x=80 */
    left.vel.x = -200.0f;
    c = (Contacts){ false, false, false, false };
    for (int tick = 0; tick < 30 && !c.left; tick++) {
        c = physics_move(&map, &left, TICK_DT);
    }
    CHECK(c.left && !c.right);
    CHECK_NEAR(left.pos.x, 5.0 * TILE_SIZE, 0.0001);

    tilemap_free(&map);
}

static void test_side_of_world_is_a_wall(void)
{
    TileMap map;
    make_room(&map);
    Body body = make_body(4.0f, 52.0f, 12.0f, 22.0f);
    body.vel.x = -300.0f;

    CHECK(physics_move(&map, &body, TICK_DT).left);
    CHECK_NEAR(body.pos.x, 0.0, 0.0001);
    tilemap_free(&map);
}

static void test_ceiling(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 4, 4));
    for (int col = 0; col < 4; col++) {
        tilemap_set(&map, col, 0, TILE_GROUND);
    }
    Body body = make_body(20.0f, 20.0f, 12.0f, 22.0f);
    body.vel.y = -500.0f;     /* ~8 px this tick: reaches the ceiling at y=16 */

    Contacts c = physics_move(&map, &body, TICK_DT);
    CHECK(c.top && !c.bottom);
    CHECK_NEAR(body.pos.y, TILE_SIZE, 0.0001);
    CHECK_NEAR(body.vel.y, 0.0, 0.0001);
    tilemap_free(&map);
}

static void test_no_tunnelling(void)
{
    TileMap map;
    make_room(&map);

    /* 6000 px/s is 100 px in one tick: far more than a tile, a 6 px body. */
    Body fast = make_body(8.0f, 60.0f, 6.0f, 6.0f);
    fast.vel.x = 6000.0f;
    CHECK(physics_move(&map, &fast, TICK_DT).right);
    CHECK_NEAR(fast.pos.x + fast.size.x, 4.0 * TILE_SIZE, 0.0001);

    Body falling = make_body(8.0f, 0.0f, 6.0f, 6.0f);
    falling.vel.y = 6000.0f;
    CHECK(physics_move(&map, &falling, TICK_DT).bottom);
    CHECK_NEAR(falling.pos.y + falling.size.y, 5.0 * TILE_SIZE, 0.0001);
    tilemap_free(&map);
}

static void test_exact_fit_gap(void)
{
    /* A body exactly as tall as the gap must slide through without snagging. */
    TileMap map;
    CHECK(tilemap_init(&map, 6, 3));
    for (int col = 0; col < 6; col++) {
        tilemap_set(&map, col, 0, TILE_GROUND);
        tilemap_set(&map, col, 2, TILE_GROUND);
    }
    Body body = make_body(0.0f, 16.0f, 12.0f, 16.0f);
    body.vel.x = 120.0f;
    Contacts c = { false, false, false, false };
    for (int tick = 0; tick < 20; tick++) {
        body.vel.y = 30.0f;     /* constant pressure on the floor */
        c = physics_move(&map, &body, TICK_DT);
        if (c.left || c.top) {
            break;
        }
    }
    CHECK(!c.left && !c.top);
    CHECK(body.pos.x > 30.0f);
    tilemap_free(&map);
}

static void test_rect_overlap(void)
{
    const Rect a = { 0.0f, 0.0f, 10.0f, 10.0f };

    CHECK(rect_overlaps(a, (Rect){ 5.0f, 5.0f, 10.0f, 10.0f }));
    CHECK(rect_overlaps(a, (Rect){ 2.0f, 2.0f, 2.0f, 2.0f }));     /* inside */
    CHECK(!rect_overlaps(a, (Rect){ 10.0f, 0.0f, 5.0f, 5.0f }));   /* touching */
    CHECK(!rect_overlaps(a, (Rect){ 0.0f, 10.0f, 5.0f, 5.0f }));
    CHECK(!rect_overlaps(a, (Rect){ 20.0f, 20.0f, 5.0f, 5.0f }));
}

void test_physics(void)
{
    test_rect_overlap();
    test_lands_flush_on_floor();
    test_walls_stop_and_report();
    test_side_of_world_is_a_wall();
    test_ceiling();
    test_no_tunnelling();
    test_exact_fit_gap();
}
