/*
 * test_stage_snowballs.c - Snowballs and thrown canes against the creatures of Glimmer Lake, Blizzard Pass and Arctic Falls (world/game_lake_snowballs.h,
 * game_pass_snowballs.h, game_falls_snowballs.h; found by `make checks`, 2026-12-21): each strikes like a punch and is spent. The creatures come from foes.c.
 */
#include "core/config.h"
#include "core/tuning.h"
#include "player/projectile.h"
#include "foes.h"
#include "test.h"

/* A snowball (or a cane) thrown from the left at the creature standing in `box`; true when it has struck something and is spent. */
static bool throw_at(Game *game, bool cane, Rect box)
{
    const float half = cane ? CANE_THROWN_SIZE / 2.0f : SNOWBALL_SIZE / 2.0f;
    const Vec2 from = { box.x - 24.0f, box.y + box.h / 2.0f - half };
    CHECK(cane ? projectile_spawn_cane(&game->projectiles, &game->map, &game->debris, from, FACING_RIGHT)
               : projectile_spawn(&game->projectiles, &game->map, &game->debris, from, FACING_RIGHT));
    for (int tick = 0; tick < 30; tick++) {
        game_update(game, &(Input){ 0 });
        if (projectile_pool_flying_count(&game->projectiles) == 0) {
            return true;
        }
    }
    return false;
}

static const Rect k_box = { 300.0f, FOE_FLOOR_Y - 18.0f, 10.0f, 10.0f };

static void stand_up(Game *game, int kind)
{
    foe_world(game, kind);
    put_foe_under_fist(game, kind, k_box);
}

static void test_a_snowball_or_a_cane_strikes_each_of_them_and_is_spent(void)
{
    static const int k_kinds[] = { FOE_GULL, FOE_SEALION, FOE_WANDERER, FOE_SWORDSMAN, FOE_ARCHER, FOE_TROOPER, FOE_PIRANHA, FOE_WALRUS };
    for (size_t i = 0; i < sizeof k_kinds / sizeof k_kinds[0]; i++) {
        for (int cane = 0; cane < 2; cane++) {
            Game game;
            stand_up(&game, k_kinds[i]);
            CHECK(throw_at(&game, cane != 0, k_box));
            CHECK(foe_struck(&game, k_kinds[i]));
            game_free(&game);
        }
    }
}

static void test_a_heap_of_bones_lets_the_ball_by(void)
{
    Game game;
    stand_up(&game, FOE_WANDERER);
    CHECK(throw_at(&game, false, k_box));
    CHECK(!throw_at(&game, false, k_box));
    game_free(&game);
}

static void test_a_walrus_takes_two_balls(void)
{
    Game game;
    stand_up(&game, FOE_WALRUS);
    CHECK(throw_at(&game, false, k_box));
    const Walrus *walrus = &game.falls.walruses.items[0];
    CHECK(walrus->state == WALRUS_STUNNED);
    for (int tick = 0; tick < 600 && walrus->state == WALRUS_STUNNED; tick++) {
        game_update(&game, &(Input){ 0 });
    }
    CHECK(throw_at(&game, false, walrus_rect(walrus)));
    CHECK(walrus->state == WALRUS_FLUNG);
    game_free(&game);
}

void test_stage_snowballs(void)
{
    test_a_snowball_or_a_cane_strikes_each_of_them_and_is_spent();
    test_a_heap_of_bones_lets_the_ball_by();
    test_a_walrus_takes_two_balls();
}
