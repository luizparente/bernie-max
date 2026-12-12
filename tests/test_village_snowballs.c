/*
 * test_village_snowballs.c - Snowballs and thrown canes against the village's creatures (world/game_village_snowballs.h; reported 2026-12-11: "enemies are insensitive
 * to snowballs"): each reaches a grunt, a sniper, a crusher and the Cannon Tank like a punch would, and is spent on it; the tank is only hurt through its open core.
 */
#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "npc/crusher.h"
#include "npc/grunt.h"
#include "npc/sniper.h"
#include "npc/tank.h"
#include "player/projectile.h"
#include "world/game.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define GROUND ((float)(12 * TILE_SIZE))

static Game *village(Game *game)
{
    StageList list = stage_list();
    CHECK(game_init_stage(game, VIEW_W, stage_at(&list, stage_find(&list, "gingerbread-village")), 11u));
    grunts_clear(&game->grunts);
    snipers_clear(&game->snipers);
    crushers_clear(&game->crushers);
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= 12 ? TILE_GROUND : TILE_EMPTY);       /* a flat street: no pit, nothing in the way */
        }
    }
    return game;
}

/* A snowball (or a cane) thrown at `target` from 24 px to its left, travelling right; plays until it is spent or `ticks` pass. True when it was spent. */
static bool throw_at(Game *game, bool cane, Rect target, int ticks)
{
    const float half = cane ? CANE_THROWN_SIZE / 2.0f : SNOWBALL_SIZE / 2.0f;
    const Vec2 from = { target.x - 24.0f, target.y + target.h / 2.0f - half };
    CHECK(cane ? projectile_spawn_cane(&game->projectiles, &game->map, &game->debris, from, FACING_RIGHT)
               : projectile_spawn(&game->projectiles, &game->map, &game->debris, from, FACING_RIGHT));
    Input in = { 0, 0, 0 };
    for (int t = 0; t < ticks; t++) {
        input_update(&in, 0);
        game_update(game, &in);
        if (projectile_pool_flying_count(&game->projectiles) == 0) {
            return true;
        }
    }
    return false;
}

static void test_a_snowball_or_a_cane_flings_a_grunt_and_crumbles_a_sniper(void)
{
    for (int cane = 0; cane < 2; cane++) {
        Game game;
        village(&game);
        CHECK(grunts_add(&game.grunts, (Vec2){ 400.0f, GROUND }, FACING_LEFT, 3u));
        const Rect box = grunt_rect(&game.grunts.items[0]);
        CHECK(throw_at(&game, cane != 0, box, 60));
        CHECK(game.grunts.items[0].state == GRUNT_FLUNG || !game.grunts.items[0].active);
        CHECK(game.grunts.items[0].body.vel.x > 0.0f || !game.grunts.items[0].active);          /* thrown the way the ball was going */
        game_free(&game);
        village(&game);
        CHECK(snipers_add(&game.snipers, (Vec2){ 400.0f, GROUND }, FACING_LEFT, 3u));
        CHECK(throw_at(&game, cane != 0, sniper_rect(&game.snipers.items[0]), 60));
        CHECK(game.snipers.items[0].state == SNIPER_CRUMBLING || !game.snipers.items[0].active);
        game_free(&game);
    }
}

static void test_a_crusher_takes_one_hit_from_each_snowball_and_breaks_on_the_second(void)
{
    Game game;
    village(&game);
    CHECK(crushers_add(&game.crushers, (Vec2){ 400.0f, GROUND }, FACING_LEFT));
    Crusher *crusher = &game.crushers.items[0];
    CHECK(throw_at(&game, false, crusher_rect(crusher), 40) && crusher->hp == CRUSHER_HP - 1 && crusher->state != CRUSHER_FLUNG);
    Input in = { 0, 0, 0 };
    for (int t = 0; t < 60; t++) {                                      /* the hit flash passes */
        input_update(&in, 0);
        game_update(&game, &in);
    }
    CHECK(throw_at(&game, false, crusher_rect(crusher), 40) && crusher->state == CRUSHER_FLUNG);
    game_free(&game);
}

static void test_the_tank_clangs_off_a_snowball_unless_its_core_is_open(void)
{
    Game game;
    village(&game);
    Tank *tank = &game.tank;
    CHECK(tank->present);
    game.player.body.pos = (Vec2){ tank->pos.x - 300.0f, GROUND - game.player.body.size.y };      /* the camera is where the fight is: a ball far from it is let go */
    game.camera.x = tank->pos.x - 380.0f;
    /* Asleep: nothing to hit, the ball flies on. */
    tank->mode = TANK_ASLEEP;
    Input in = { 0, 0, 0 };
    CHECK(projectile_spawn(&game.projectiles, &game.map, &game.debris, (Vec2){ tank->pos.x - 24.0f, tank->pos.y + 20.0f }, FACING_RIGHT));
    bool clanged = false;
    for (int t = 0; t < 20; t++) {
        tank->mode = TANK_ASLEEP;                                   /* (the player stands past the wake line: keep it asleep) */
        input_update(&in, 0);
        game_update(&game, &in);
        clanged = clanged || (tank->events & TANK_EVENT_CLANG) != 0;
    }
    CHECK(tank->hp == TANK_HP && !clanged);
    projectile_pool_cull(&game.projectiles, 1.0e9f, 1.0e9f);
    /* Awake with the core shut: a clang, the ball spent, no harm. */
    tank->mode = TANK_LOBBING;
    CHECK(!tank_exposed(tank));
    clanged = false;
    const Vec2 from = { tank->pos.x - 24.0f, tank->pos.y + 20.0f };
    CHECK(projectile_spawn(&game.projectiles, &game.map, &game.debris, from, FACING_RIGHT));
    for (int t = 0; t < 30 && !clanged; t++) {
        tank->mode = TANK_LOBBING;
        input_update(&in, 0);
        game_update(&game, &in);
        clanged = (tank->events & TANK_EVENT_CLANG) != 0;
    }
    CHECK(clanged && tank->hp == TANK_HP && projectile_pool_flying_count(&game.projectiles) == 0);
    /* Venting: the core takes the hit. */
    tank->mode = TANK_VENTING;
    tank->timer = 0.0f;
    CHECK(tank_exposed(tank));
    const Rect core = tank_core_rect(tank);
    CHECK(projectile_spawn(&game.projectiles, &game.map, &game.debris, (Vec2){ core.x - 20.0f, core.y }, FACING_RIGHT));
    bool hit = false;
    for (int t = 0; t < 30 && !hit; t++) {
        tank->mode = tank->hp == TANK_HP ? TANK_VENTING : tank->mode;
        input_update(&in, 0);
        game_update(&game, &in);
        hit = (tank->events & TANK_EVENT_HIT) != 0;
    }
    CHECK(hit && tank->hp == TANK_HP - 1);
    game_free(&game);
}

static void test_spending_a_projectile_needs_a_flying_one_in_range(void)
{
    ProjectilePool pool = { 0 };
    DebrisPool debris = { 0 };
    TileMap map = { 0 };
    CHECK(tilemap_init(&map, 20, 14));
    CHECK(!projectile_spend(&pool, -1, &debris) && !projectile_spend(&pool, MAX_PROJECTILES, &debris) && !projectile_spend(&pool, 0, &debris));    /* none flying */
    CHECK(projectile_spawn(&pool, &map, &debris, (Vec2){ 50.0f, 50.0f }, FACING_RIGHT) && projectile_pool_flying_count(&pool) == 1);
    CHECK(projectile_spend(&pool, 0, &debris) && projectile_pool_flying_count(&pool) == 0 && !projectile_spend(&pool, 0, &debris));            /* a ball bursts, once */
    CHECK(projectile_spawn_cane(&pool, &map, &debris, (Vec2){ 50.0f, 50.0f }, FACING_RIGHT) && projectile_spend(&pool, 1, &debris) && projectile_pool_flying_count(&pool) == 0);
    tilemap_free(&map);
}

void test_village_snowballs(void)
{
    test_spending_a_projectile_needs_a_flying_one_in_range();
    test_a_snowball_or_a_cane_flings_a_grunt_and_crumbles_a_sniper();
    test_a_crusher_takes_one_hit_from_each_snowball_and_breaks_on_the_second();
    test_the_tank_clangs_off_a_snowball_unless_its_core_is_open();
}
