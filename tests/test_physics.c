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

/* 8x6 room with a shelf on row 3 (columns 2-4) and the floor on row 5: his feet land on it from above only. */
static void make_shelf_room(TileMap *map)
{
    static const char *const rows[] = {
        "........",
        "........",
        "........",
        "..===...",
        "........",
        "########",
    };
    CHECK(tilemap_load_ascii(map, rows, 6, NULL));
}

static void test_a_shelf_holds_a_body_coming_down_onto_it(void)
{
    TileMap map;
    make_shelf_room(&map);
    Body body = make_body(36.0f, 2.0f, 12.0f, 22.0f);         /* above the shelf, over its middle */
    bool landed = false;
    for (int tick = 0; tick < 120 && !landed; tick++) {
        body.vel.y += 1000.0f * TICK_DT;
        landed = physics_move(&map, &body, TICK_DT).bottom;
    }
    CHECK(landed);
    CHECK_NEAR(body.pos.y + body.size.y, 3.0f * TILE_SIZE, 0.0001);        /* flush on its top */
    CHECK_NEAR(body.vel.y, 0.0, 0.0001);
    /* It stays there, tick after tick, with gravity on: standing. */
    for (int tick = 0; tick < 30; tick++) {
        body.vel.y += 1000.0f * TICK_DT;
        CHECK(physics_move(&map, &body, TICK_DT).bottom);
    }
    CHECK_NEAR(body.pos.y + body.size.y, 3.0f * TILE_SIZE, 0.0001);
    /* A fast fall does not tunnel through it either. */
    body = make_body(36.0f, 0.0f, 12.0f, 22.0f);
    body.vel.y = 2000.0f;
    CHECK(physics_move(&map, &body, 0.1f).bottom);
    CHECK_NEAR(body.pos.y + body.size.y, 3.0f * TILE_SIZE, 0.0001);
    /* A body half over its edge is held too; one just off it falls past. */
    body = make_body(2.0f * TILE_SIZE - 6.0f, 10.0f, 12.0f, 22.0f);
    body.vel.y = 400.0f;
    CHECK(physics_move(&map, &body, TICK_DT).bottom || physics_move(&map, &body, TICK_DT).bottom ||
          physics_move(&map, &body, TICK_DT).bottom);
    CHECK_NEAR(body.pos.y + body.size.y, 3.0f * TILE_SIZE, 0.0001);
    body = make_body(5.0f * TILE_SIZE, 10.0f, 12.0f, 22.0f);
    body.vel.y = 400.0f;
    for (int tick = 0; tick < 120; tick++) {
        body.vel.y += 1000.0f * TICK_DT;
        (void)physics_move(&map, &body, TICK_DT);
    }
    CHECK_NEAR(body.pos.y + body.size.y, 5.0f * TILE_SIZE, 0.0001);        /* on the floor, the shelf was not under him */
    tilemap_free(&map);
}

static void test_a_shelf_lets_a_body_through_from_below_and_the_sides(void)
{
    TileMap map;
    make_shelf_room(&map);
    /* Rising from the floor through it, head and all: no bump, and it keeps its speed. */
    Body body = make_body(36.0f, 5.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f);
    body.vel.y = -300.0f;
    Contacts contacts = physics_move(&map, &body, 0.1f);
    CHECK(!contacts.top && !contacts.bottom);
    CHECK_NEAR(body.vel.y, -300.0, 0.0001);
    CHECK_NEAR(body.pos.y, 5.0f * TILE_SIZE - 22.0f - 30.0f, 0.0001);          /* its head is above the shelf's row */
    body = make_body(36.0f, 3.0f * TILE_SIZE + 2.0f - 22.0f, 12.0f, 22.0f);     /* feet inside the shelf, rising */
    body.vel.y = -50.0f;
    CHECK(!physics_move(&map, &body, TICK_DT).bottom);
    /* Falling with his feet already inside it (he came up through it): no catch, he drops on to the floor. */
    body = make_body(36.0f, 3.0f * TILE_SIZE + 6.0f - 22.0f, 12.0f, 22.0f);
    body.vel.y = 10.0f;
    for (int tick = 0; tick < 120; tick++) {
        body.vel.y += 1000.0f * TICK_DT;
        (void)physics_move(&map, &body, TICK_DT);
    }
    CHECK_NEAR(body.pos.y + body.size.y, 5.0f * TILE_SIZE, 0.0001);
    /* Walking into its side, at the height of the tile: nothing stops him. */
    body = make_body(0.0f, 3.0f * TILE_SIZE - 22.0f + 8.0f, 12.0f, 22.0f);       /* his body overlaps the shelf's row */
    body.vel.x = 200.0f;
    contacts = physics_move(&map, &body, 0.5f);
    CHECK(!contacts.right && body.pos.x > 80.0f);
    tilemap_free(&map);
}

static void test_a_body_walks_off_the_edge_of_a_shelf(void)
{
    TileMap map;
    make_shelf_room(&map);
    Body body = make_body(36.0f, 3.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f);
    body.vel.x = 60.0f;
    bool fell = false;
    for (int tick = 0; tick < 120 && !fell; tick++) {
        body.vel.y += 1000.0f * TICK_DT;
        (void)physics_move(&map, &body, TICK_DT);
        fell = body.pos.x > 5.0f * TILE_SIZE && body.pos.y + body.size.y > 3.0f * TILE_SIZE + 4.0f;
    }
    CHECK(fell);
    tilemap_free(&map);
}

/* A body that is up on one-way tiles (physics_move_on_steps) meets their sides as walls: the riser of a step; a body standing on one
 * (his rows are above it) walks along it, lands on it, jumps up through it and walks off its end all the same. */
static void test_a_body_up_on_steps_cannot_walk_into_the_side_of_a_shelf(void)
{
    TileMap map;
    make_shelf_room(&map);
    Body body = make_body(0.0f, 3.0f * TILE_SIZE - 22.0f + 8.0f, 12.0f, 22.0f);     /* his rows overlap the shelf's row */
    body.vel.x = 200.0f;
    Contacts contacts = physics_move_on_steps(&map, &body, 0.5f);
    CHECK(contacts.right && !contacts.left);
    CHECK_NEAR(body.pos.x, 2.0f * TILE_SIZE - 12.0f, 0.0001);                  /* flush against its left side */
    CHECK_NEAR(body.vel.x, 0.0, 0.0001);
    body = make_body(6.0f * TILE_SIZE, 3.0f * TILE_SIZE - 22.0f + 8.0f, 12.0f, 22.0f);
    body.vel.x = -200.0f;
    contacts = physics_move_on_steps(&map, &body, 0.5f);
    CHECK(contacts.left && !contacts.right);
    CHECK_NEAR(body.pos.x, 5.0f * TILE_SIZE, 0.0001);                          /* flush against its right side */
    /* A body whose feet are on its top is above its row: it walks the whole length. */
    body = make_body(2.0f * TILE_SIZE + 2.0f, 3.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f);
    body.vel.x = 100.0f;
    for (int tick = 0; tick < 120 && body.pos.x < 6.0f * TILE_SIZE; tick++) {
        body.vel.y += 1000.0f * TICK_DT;
        contacts = physics_move_on_steps(&map, &body, TICK_DT);
        CHECK(!contacts.right);                                                /* along it and off its right end, falling past its side */
    }
    CHECK(body.pos.x >= 6.0f * TILE_SIZE);
    /* Coming down onto it he is held, as always, and the same body through physics_move is not stopped by the side. */
    body = make_body(36.0f, 2.0f, 12.0f, 22.0f);
    bool landed = false;
    for (int tick = 0; tick < 120 && !landed; tick++) {
        body.vel.y += 1000.0f * TICK_DT;
        landed = physics_move_on_steps(&map, &body, TICK_DT).bottom;
    }
    CHECK(landed);
    CHECK_NEAR(body.pos.y + body.size.y, 3.0f * TILE_SIZE, 0.0001);
    body = make_body(0.0f, 3.0f * TILE_SIZE - 22.0f + 8.0f, 12.0f, 22.0f);
    body.vel.x = 200.0f;
    CHECK(!physics_move(&map, &body, 0.5f).right);
    tilemap_free(&map);
}

/* A roof of rock two tiles thick over a floor: the cave. */
static void test_a_body_dropping_in_falls_through_the_roof_and_lands_on_the_floor(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 8, 8));
    for (int col = 0; col < 8; col++) {
        tilemap_set(&map, col, 0, TILE_ROCK);
        tilemap_set(&map, col, 1, TILE_ROCK);
        tilemap_set(&map, col, 7, TILE_GROUND);
    }
    /* An ordinary body coming from above is stopped by the roof and stands on it. */
    Body plain = make_body(40.0f, -30.0f, 12.0f, 22.0f);
    bool stood = false;
    for (int i = 0; i < 120 && !stood; i++) {
        plain.vel.y += 600.0f * (1.0f / 60.0f);
        stood = physics_move(&map, &plain, 1.0f / 60.0f).bottom;
    }
    CHECK(stood && plain.pos.y + plain.size.y == 0.0f);
    /* One dropping in goes through the rock and is stopped by the floor. */
    Body drop = make_body(40.0f, -30.0f, 12.0f, 22.0f);
    bool landed = false;
    float deepest_in_roof = 0.0f;
    for (int i = 0; i < 240 && !landed; i++) {
        drop.vel.y += 600.0f * (1.0f / 60.0f);
        const Contacts contacts = physics_move_dropping(&map, &drop, 1.0f / 60.0f);
        landed = contacts.bottom;
        deepest_in_roof = drop.pos.y + drop.size.y > deepest_in_roof ? drop.pos.y + drop.size.y : deepest_in_roof;
        CHECK(!contacts.top);
    }
    CHECK(landed && drop.pos.y + drop.size.y == (float)(7 * TILE_SIZE) && deepest_in_roof > 2.0f * TILE_SIZE);
    /* Rock is not a wall to it sideways either; ground still is. */
    Body side = make_body(2.0f, 4.0f, 12.0f, 10.0f);
    side.vel.x = -120.0f;
    (void)physics_move_dropping(&map, &side, 1.0f / 60.0f);
    CHECK(side.pos.x < 2.0f);
    tilemap_set(&map, 0, 0, TILE_GROUND);
    Body wall = make_body(2.0f, 4.0f, 12.0f, 10.0f);
    wall.vel.x = -120.0f;
    (void)physics_move_dropping(&map, &wall, 1.0f / 60.0f);
    CHECK(wall.pos.x == (float)TILE_SIZE);
    tilemap_free(&map);
}

void test_physics(void)
{
    test_a_body_dropping_in_falls_through_the_roof_and_lands_on_the_floor();
    test_a_shelf_holds_a_body_coming_down_onto_it();
    test_a_shelf_lets_a_body_through_from_below_and_the_sides();
    test_a_body_up_on_steps_cannot_walk_into_the_side_of_a_shelf();
    test_a_body_walks_off_the_edge_of_a_shelf();
    test_rect_overlap();
    test_lands_flush_on_floor();
    test_walls_stop_and_report();
    test_side_of_world_is_a_wall();
    test_ceiling();
    test_no_tunnelling();
    test_exact_fit_gap();
}
