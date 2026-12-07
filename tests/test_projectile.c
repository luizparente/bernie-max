#include <math.h>

#include "core/config.h"
#include "player/projectile.h"
#include "test.h"
#include "world/tilemap.h"

static DebrisPool k_debris;     /* cleared with every room */

/* 16x4 room with a floor at row 3 and a wall at column 10. */
static void make_room(TileMap *map)
{
    debris_pool_clear(&k_debris);
    static const char *const rows[] = {
        "................",
        "..........B.....",
        "..........B.....",
        "################",
    };
    CHECK(tilemap_load_ascii(map, rows, 4, NULL));
}

static int count_state(const ProjectilePool *pool, ProjectileState state)
{
    int count = 0;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        count += pool->items[i].state == state;
    }
    return count;
}

/* A long, flat room: floor at row 3 (y = 48), 40 tiles wide. */
static void make_field(TileMap *map)
{
    static const char *const rows[] = {
        "........................................",
        "........................................",
        "........................................",
        "########################################",
    };
    debris_pool_clear(&k_debris);
    CHECK(tilemap_load_ascii(map, rows, 4, NULL));
}

static void test_leaves_at_ten_degrees_then_splats_on_landing(void)
{
    TileMap map;
    make_field(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    /* Thrown from hand height: its bottom is 9 px above the floor. */
    CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 4.0f, 33.0f },
                           FACING_RIGHT));
    CHECK(projectile_pool_flying_count(&pool) == 1);

    /* It leaves 10 degrees above the horizontal, in either direction. */
    const Vec2 v = pool.items[0].body.vel;
    CHECK_NEAR(atan2((double)-v.y, (double)v.x) * 180.0 / 3.14159265358979,
               10.0, 0.01);
    CHECK_NEAR(v.x, SNOWBALL_SPEED, 0.001);
    CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 300.0f, 33.0f },
                           FACING_LEFT));
    CHECK(pool.items[1].body.vel.x < 0.0f);
    CHECK_NEAR(pool.items[1].body.vel.y, v.y, 0.001);
    pool.items[1].state = PROJECTILE_INACTIVE;

    int airborne_ticks = 0;
    float highest = pool.items[0].body.pos.y;
    float previous_y = highest;
    bool rising = true;
    bool rose_after_falling = false;
    while (airborne_ticks < 300 && pool.items[0].state == PROJECTILE_FLYING) {
        projectile_pool_update(&pool, &map, &k_debris);
        airborne_ticks++;
        const float y = pool.items[0].body.pos.y;
        if (y > previous_y) {
            rising = false;                             /* now on the way down */
        } else if (y < previous_y && !rising) {
            rose_after_falling = true;
        }
        previous_y = y;
        highest = y < highest ? y : highest;
    }

    CHECK(pool.items[0].state == PROJECTILE_BURST);     /* splat, no bounce */
    CHECK(!rose_after_falling);                         /* up once, then down */
    CHECK(highest < 33.0f - 3.0f && highest > 33.0f - 8.0f);   /* a small rise */
    CHECK_NEAR(pool.items[0].body.pos.y + SNOWBALL_SIZE, 48.0, 0.01);
    /* It was in the air for about a second and flew some ten tiles. */
    CHECK(airborne_ticks >= 52 && airborne_ticks <= 62);
    CHECK(pool.items[0].body.pos.x > 4.0f + 8.0f * TILE_SIZE);
    CHECK(pool.items[0].body.pos.x < 4.0f + 14.0f * TILE_SIZE);

    /* Once burst it stays put and then disappears: no second hop. */
    for (int tick = 0; tick < 30; tick++) {
        projectile_pool_update(&pool, &map, &k_debris);
        CHECK(pool.items[0].state != PROJECTILE_FLYING);
    }
    CHECK(pool.items[0].state == PROJECTILE_INACTIVE);
    tilemap_free(&map);
}

static void test_bursts_on_wall_then_frees_slot(void)
{
    TileMap map;
    make_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);
    projectile_spawn(&pool, &map, &k_debris, (Vec2){ 100.0f, 36.0f }, FACING_RIGHT);

    for (int tick = 0; tick < 30; tick++) {
        projectile_pool_update(&pool, &map, &k_debris);
        if (pool.items[0].state == PROJECTILE_BURST) {
            break;
        }
    }
    CHECK(pool.items[0].state == PROJECTILE_BURST);
    CHECK(projectile_pool_flying_count(&pool) == 0);

    for (int tick = 0; tick < 30; tick++) {
        projectile_pool_update(&pool, &map, &k_debris);
    }
    CHECK(pool.items[0].state == PROJECTILE_INACTIVE);
    tilemap_free(&map);
}

static void test_spawn_inside_wall_bursts(void)
{
    TileMap map;
    make_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 160.0f, 20.0f }, FACING_RIGHT));
    CHECK(count_state(&pool, PROJECTILE_BURST) == 1);
    tilemap_free(&map);
}

static void test_pool_capacity(void)
{
    TileMap map;
    make_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    for (int i = 0; i < MAX_PROJECTILES; i++) {
        CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 4.0f, 8.0f },
                               FACING_RIGHT));
    }
    CHECK(!projectile_spawn(&pool, &map, &k_debris, (Vec2){ 4.0f, 8.0f }, FACING_RIGHT));
    tilemap_free(&map);
}

static void test_cull_removes_only_far_projectiles(void)
{
    TileMap map;
    make_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 4.0f, 8.0f }, FACING_RIGHT));
    CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 100.0f, 8.0f }, FACING_RIGHT));
    CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 250.0f, 8.0f }, FACING_RIGHT));

    projectile_pool_cull(&pool, 50.0f, 200.0f);
    CHECK(pool.items[0].state == PROJECTILE_INACTIVE);      /* left of the span */
    CHECK(pool.items[1].state != PROJECTILE_INACTIVE);      /* inside */
    CHECK(pool.items[2].state == PROJECTILE_INACTIVE);      /* right of it */
    tilemap_free(&map);
}

static void test_has_room_until_the_pool_is_full(void)
{
    TileMap map;
    make_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    CHECK(projectile_pool_has_room(&pool));
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        CHECK(projectile_pool_has_room(&pool));
        CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 4.0f, 8.0f },
                               FACING_RIGHT));
    }
    CHECK(!projectile_pool_has_room(&pool));
    tilemap_free(&map);
}

/* A room like the other, but its wall is made of presents (one brick). */
static void make_present_room(TileMap *map)
{
    static const char *const rows[] = {
        "................",
        "..........X.....",
        "..........X.....",
        "..........B.....",
        "################",
    };
    debris_pool_clear(&k_debris);
    CHECK(tilemap_load_ascii(map, rows, 5, NULL));
}

static void test_ball_breaks_the_present_it_hits(void)
{
    TileMap map;
    make_present_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 140.0f, 44.0f },
                           FACING_RIGHT));
    for (int tick = 0; tick < 60 && pool.items[0].state == PROJECTILE_FLYING;
         tick++) {
        projectile_pool_update(&pool, &map, &k_debris);
    }
    CHECK(pool.items[0].state == PROJECTILE_BURST);
    CHECK(tilemap_get(&map, 10, 2) == TILE_EMPTY);          /* it hit this one */
    CHECK(tilemap_get(&map, 10, 1) == TILE_PRESENT);        /* only that one */
    CHECK(debris_pool_active_count(&k_debris) > 0);
    CHECK(tilemap_get(&map, 10, 3) == TILE_BRICK);          /* bricks stay */
    tilemap_free(&map);
}

static void test_ball_does_not_break_bricks(void)
{
    TileMap map;
    make_present_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    /* Aimed low: it hits the brick under the presents. */
    CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 140.0f, 58.0f },
                           FACING_RIGHT));
    for (int tick = 0; tick < 60 && pool.items[0].state == PROJECTILE_FLYING;
         tick++) {
        projectile_pool_update(&pool, &map, &k_debris);
    }
    CHECK(pool.items[0].state == PROJECTILE_BURST);
    CHECK(tilemap_get(&map, 10, 3) == TILE_BRICK);
    CHECK(tilemap_get(&map, 10, 2) == TILE_PRESENT);        /* not touched */
    CHECK(debris_pool_active_count(&k_debris) == 0);
    tilemap_free(&map);
}

static void test_ball_made_inside_a_present_breaks_it(void)
{
    TileMap map;
    make_present_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    /* Thrown from point blank, the ball starts inside the block. */
    CHECK(projectile_spawn(&pool, &map, &k_debris, (Vec2){ 158.0f, 18.0f },
                           FACING_RIGHT));
    CHECK(pool.items[0].state == PROJECTILE_BURST);
    CHECK(tilemap_get(&map, 10, 1) == TILE_EMPTY);
    CHECK(debris_pool_active_count(&k_debris) > 0);
    tilemap_free(&map);
}

static void test_a_thrown_cane_meeting_a_snowmans_ball_shatters_and_the_ball_bursts(void)
{
    TileMap map;
    make_field(&map);
    debris_pool_clear(&k_debris);
    ProjectilePool mine;
    ProjectilePool theirs;
    projectile_pool_clear(&mine);
    projectile_pool_clear(&theirs);
    CHECK(projectile_spawn_foe_ball(&theirs, (Vec2){ 100.0f, 20.0f }, (Vec2){ -50.0f, 0.0f },
                                    (PassBand){ false, 0, 0, 0 }));
    CHECK(projectile_spawn_cane(&mine, &map, &k_debris, (Vec2){ 102.0f, 22.0f }, FACING_RIGHT));
    CHECK(projectile_clash(&mine, &theirs, &k_debris) == 1);
    CHECK(count_state(&mine, PROJECTILE_FLYING) == 0 && count_state(&theirs, PROJECTILE_FLYING) == 0);
    int pieces = 0;
    for (int i = 0; i < MAX_DEBRIS; i++) {
        pieces += k_debris.items[i].active;
    }
    CHECK(pieces > 0);                                  /* the cane is in pieces */
    tilemap_free(&map);
}

void test_projectile(void)
{
    test_leaves_at_ten_degrees_then_splats_on_landing();
    test_bursts_on_wall_then_frees_slot();
    test_spawn_inside_wall_bursts();
    test_pool_capacity();
    test_has_room_until_the_pool_is_full();
    test_ball_breaks_the_present_it_hits();
    test_ball_does_not_break_bricks();
    test_ball_made_inside_a_present_breaks_it();
    test_cull_removes_only_far_projectiles();
    test_a_thrown_cane_meeting_a_snowmans_ball_shatters_and_the_ball_bursts();
}
