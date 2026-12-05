#include "config.h"
#include "projectile.h"
#include "test.h"
#include "tilemap.h"

/* 16x4 room with a floor at row 3 and a wall at column 10. */
static void make_room(TileMap *map)
{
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

static void test_bounces_on_floor(void)
{
    TileMap map;
    make_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    CHECK(projectile_spawn(&pool, &map, (Vec2){ 4.0f, 8.0f }, FACING_RIGHT));
    CHECK(projectile_pool_flying_count(&pool) == 1);

    int bounces = 0;
    bool was_rising = false;
    for (int tick = 0; tick < 70 && pool.items[0].state == PROJECTILE_FLYING;
         tick++) {
        projectile_pool_update(&pool, &map);
        const bool rising = pool.items[0].body.vel.y < 0.0f;
        bounces += rising && !was_rising;
        was_rising = rising;
    }
    CHECK(bounces >= 2);
    /* Never sinks into the floor (floor top is y = 48). */
    CHECK(pool.items[0].body.pos.y + SNOWBALL_SIZE <= 48.0f + 0.001f);
    tilemap_free(&map);
}

static void test_bursts_on_wall_then_frees_slot(void)
{
    TileMap map;
    make_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);
    projectile_spawn(&pool, &map, (Vec2){ 100.0f, 24.0f }, FACING_RIGHT);

    for (int tick = 0; tick < 30; tick++) {
        projectile_pool_update(&pool, &map);
        if (pool.items[0].state == PROJECTILE_BURST) {
            break;
        }
    }
    CHECK(pool.items[0].state == PROJECTILE_BURST);
    CHECK(projectile_pool_flying_count(&pool) == 0);

    for (int tick = 0; tick < 30; tick++) {
        projectile_pool_update(&pool, &map);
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

    CHECK(projectile_spawn(&pool, &map, (Vec2){ 160.0f, 20.0f }, FACING_RIGHT));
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
        CHECK(projectile_spawn(&pool, &map, (Vec2){ 4.0f, 8.0f },
                               FACING_RIGHT));
    }
    CHECK(!projectile_spawn(&pool, &map, (Vec2){ 4.0f, 8.0f }, FACING_RIGHT));
    tilemap_free(&map);
}

static void test_cull_removes_only_far_projectiles(void)
{
    TileMap map;
    make_room(&map);
    ProjectilePool pool;
    projectile_pool_clear(&pool);

    CHECK(projectile_spawn(&pool, &map, (Vec2){ 4.0f, 8.0f }, FACING_RIGHT));
    CHECK(projectile_spawn(&pool, &map, (Vec2){ 100.0f, 8.0f }, FACING_RIGHT));
    CHECK(projectile_spawn(&pool, &map, (Vec2){ 250.0f, 8.0f }, FACING_RIGHT));

    projectile_pool_cull(&pool, 50.0f, 200.0f);
    CHECK(pool.items[0].state == PROJECTILE_INACTIVE);      /* left of the span */
    CHECK(pool.items[1].state != PROJECTILE_INACTIVE);      /* inside */
    CHECK(pool.items[2].state == PROJECTILE_INACTIVE);      /* right of it */
    tilemap_free(&map);
}

void test_projectile(void)
{
    test_bounces_on_floor();
    test_bursts_on_wall_then_frees_slot();
    test_spawn_inside_wall_bursts();
    test_pool_capacity();
    test_cull_removes_only_far_projectiles();
}
