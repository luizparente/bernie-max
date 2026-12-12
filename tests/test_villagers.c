/*
 * test_villagers.c - The trapped gingerbread folk (npc/villager.h, world/game_villagers.h, fx_villagers, sfx_villagers): where they stand, that only the Pop Cannon's swirl
 * frees one, the cracking and the cheer, the shower of coins for the last one, and what is seen and heard.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/coins.h"
#include "items/fireball.h"
#include "npc/grunt.h"
#include "npc/villager.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/game.h"
#include "world/game_villagers.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480

static void test_five_villagers_stand_spread_along_every_village_on_flat_ground_clear_of_grunts(void)
{
    for (int d = 0; d < 3; d++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_VILLAGE, (float)d * 0.5f);
        for (uint32_t seed = 1; seed <= 20; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed * 19u));
            CHECK(villagers_count(&level.villagers) == VILLAGER_COUNT && villagers_freed(&level.villagers) == 0 && !villagers_all_freed(&level.villagers));
            float last_x = 0.0f;
            for (int i = 0; i < MAX_VILLAGERS; i++) {
                const Villager *v = &level.villagers.items[i];
                if (!v->active) {
                    continue;
                }
                const int col = (int)(v->feet.x / (float)TILE_SIZE);
                const int row = (int)(v->feet.y / (float)TILE_SIZE);
                CHECK(tilemap_is_solid(&level.map, col, row) && tilemap_get(&level.map, col, row - 1) == TILE_EMPTY);
                CHECK(v->feet.x > last_x + (float)(8 * TILE_SIZE) && v->state == VILLAGER_ICED && v->variant >= 0 && v->variant < VILLAGER_VARIANTS);
                last_x = v->feet.x;
                CHECK(col > SPAWN_COL + VILLAGER_FIRST_MARGIN_COLS - 1 && col < level.village.gate_first - VILLAGER_END_MARGIN_COLS);
                for (int g = 0; g < MAX_GRUNTS; g++) {
                    const Grunt *grunt = &level.grunts.items[g];
                    CHECK(!grunt->active || fabsf(grunt->body.pos.x + grunt->body.size.x / 2.0f - v->feet.x) >= VILLAGER_CLEAR_PX);
                }
            }
            Level again;
            CHECK(level_generate(&again, &params, seed * 19u));
            CHECK(again.villagers.items[0].feet.x == level.villagers.items[0].feet.x);       /* a pure function of the seed */
            level_free(&again);
            level_free(&level);
        }
    }
    Level forest;
    const LevelParams plain = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(level_generate(&forest, &plain, 3u) && villagers_count(&forest.villagers) == 0);
    level_free(&forest);
}

static void test_placing_where_there_is_no_room_or_nothing_to_place_gives_none(void)
{
    TileMap map = { 0 };
    CHECK(tilemap_init(&map, 100, 14));
    VillagerField field;
    CHECK(villagers_place(&field, &map, 1u, 5, 90, 5) == 0 && villagers_count(&field) == 0);          /* no ground */
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
    }
    CHECK(villagers_place(&field, &map, 1u, 5, 90, 5) == 5);
    CHECK(villagers_place(&field, &map, 1u, 5, 90, 0) == 0);                                          /* none asked for */
    CHECK(villagers_place(&field, &map, 1u, 5, 7, 5) == 0);                                           /* no room for five in three columns */
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, 8, TILE_BRICK);                                                        /* a roof all along: they stand on it */
    }
    CHECK(villagers_place(&field, &map, 1u, 5, 90, 5) == 5 && field.items[0].feet.y == 8.0f * (float)TILE_SIZE);
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, 8, TILE_EMPTY);
        tilemap_set(&map, col, 2, TILE_BRICK);                                                        /* under the top of the screen: no air above */
        tilemap_set(&map, col, 12, TILE_EMPTY);
    }
    CHECK(villagers_place(&field, &map, 1u, 5, 90, 5) == 0);
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, 2, TILE_EMPTY);
        tilemap_set(&map, col, 12, TILE_GROUND);
    }
    /* A part whose middle is a pit but whose edge is not still gets its one. */
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, 8, TILE_EMPTY);
    }
    for (int col = 20; col < 30; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);
    }
    CHECK(villagers_place(&field, &map, 1u, 0, 49, 2) == 2);
    /* A full field takes no more. */
    villagers_clear(&field);
    for (int i = 0; i < MAX_VILLAGERS; i++) {
        CHECK(villagers_add(&field, (Vec2){ 100.0f + (float)i, 100.0f }, i));
    }
    CHECK(!villagers_add(&field, (Vec2){ 5.0f, 5.0f }, 0));
    tilemap_free(&map);
}

static void test_the_swirl_cracks_the_icing_and_sets_one_free_who_hops_for_joy(void)
{
    VillagerField field;
    villagers_clear(&field);
    CHECK(villagers_add(&field, (Vec2){ 100.0f, 192.0f }, 1) && villagers_add(&field, (Vec2){ 300.0f, 192.0f }, 2));
    Villager *v = &field.items[0];
    const Rect box = villager_rect(v);
    CHECK(box.w == VILLAGER_WIDTH && box.h == VILLAGER_HEIGHT && box.y + box.h == 192.0f);
    CHECK(villagers_swirl(&field, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == 0);
    CHECK(villagers_swirl(&field, box) == 1 && v->state == VILLAGER_CRACKING && (v->events & VILLAGER_EVENT_CRACK));
    CHECK(villagers_swirl(&field, box) == 0);                                                          /* once */
    CHECK(villagers_freed(&field) == 1 && !villagers_all_freed(&field));
    float last = -1.0f;
    for (int i = 0; i < (int)(VILLAGER_CRACK_TIME * (float)TICKS_PER_SECOND) - 2; i++) {
        villagers_update(&field);
        const float crack = villager_pose(v).crack;
        CHECK(v->state == VILLAGER_CRACKING && crack >= last);
        last = crack;
    }
    CHECK(last > 0.8f);
    bool freed = false;
    for (int i = 0; i < 6 && !freed; i++) {
        villagers_update(&field);
        freed = (v->events & VILLAGER_EVENT_FREED) != 0;
    }
    CHECK(freed && v->state == VILLAGER_FREE && villager_pose(v).crack == 0.0f);
    CHECK(villagers_swirl(&field, box) == 0 && v->state == VILLAGER_FREE);                              /* free stays free */
    int cheers = 0;
    float highest = 0.0f;
    for (int i = 0; i < 6 * TICKS_PER_SECOND; i++) {
        villagers_update(&field);
        cheers += (v->events & VILLAGER_EVENT_CHEER) ? 1 : 0;
        highest = fmaxf(highest, villager_pose(v).hop);
    }
    CHECK(cheers >= 3 && cheers <= 5 && highest > 1.0f);
    CHECK(villager_pose(&field.items[1]).state == VILLAGER_ICED && villager_pose(&field.items[1]).hop == 0.0f && villager_pose(&field.items[1]).variant == 2);
}

static Game *village(Game *game)
{
    StageList list = stage_list();
    CHECK(game_init_stage(game, VIEW_W, stage_at(&list, stage_find(&list, "gingerbread-village")), 11u));
    grunts_clear(&game->grunts);
    snipers_clear(&game->snipers);
    crushers_clear(&game->crushers);
    villagers_clear(&game->villagers);
    return game;
}

static void test_only_the_swirl_frees_them_and_the_last_one_rains_coins_once(void)
{
    Game game;
    village(&game);
    for (int i = 0; i < 3; i++) {
        CHECK(villagers_add(&game.villagers, (Vec2){ 300.0f + (float)i * 40.0f, 192.0f }, i));
    }
    Villager *first = &game.villagers.items[0];
    /* A flame or a disc through it does nothing. */
    const Rect box = villager_rect(first);
    CHECK(fireball_launch_kind(&game.fireball, (Vec2){ box.x + 4.0f, box.y + 4.0f }, 1, FIREBALL_DISC));
    game_update_villagers(&game);
    CHECK(first->state == VILLAGER_ICED);
    fireball_clear(&game.fireball);
    CHECK(fireball_launch(&game.fireball, (Vec2){ box.x + 4.0f, box.y + 4.0f }, 1));
    game_update_villagers(&game);
    CHECK(first->state == VILLAGER_ICED);
    fireball_clear(&game.fireball);
    /* The swirl crosses all three in one go. */
    CHECK(fireball_launch_kind(&game.fireball, (Vec2){ 290.0f, 180.0f }, 1, FIREBALL_SWIRL));
    int coins_before = coins_pool_active_count(&game.coins);
    for (int t = 0; t < 40; t++) {
        game.fireball.pos.x += 3.0f;
        game_update_villagers(&game);
    }
    CHECK(villagers_freed(&game.villagers) == 3 && villagers_all_freed(&game.villagers) && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    CHECK(game.villagers.rewarded && coins_pool_active_count(&game.coins) > coins_before + 4);
    const int coins = coins_pool_active_count(&game.coins);
    for (int t = 0; t < 120; t++) {
        game_update_villagers(&game);
    }
    CHECK(!game.villagers.reward_event && coins_pool_active_count(&game.coins) <= coins);               /* once, not every tick */
    game_free(&game);
}

static int live(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active;
    }
    return count;
}

static int heard(const Sfx *sfx, SoundId sound)
{
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

static void test_each_villager_event_has_a_look_and_its_own_sound(void)
{
    static const struct { unsigned event; SoundId sound; } k_events[] = {
        { VILLAGER_EVENT_CRACK, SOUND_VILLAGER_CRACK }, { VILLAGER_EVENT_FREED, SOUND_VILLAGER_FREED }, { VILLAGER_EVENT_CHEER, SOUND_VILLAGER_CHEER },
    };
    Game game;
    Fx fx;
    Sfx sfx;
    village(&game);
    for (int col = 0; col < game.map.cols; col++) {
        tilemap_set(&game.map, col, game.map.rows - 1, TILE_GROUND);                  /* no pit bubbling in view */
        tilemap_set(&game.map, col, game.map.rows - 2, TILE_GROUND);
    }
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    CHECK(villagers_add(&game.villagers, (Vec2){ game.camera.x + 100.0f, 192.0f }, 0));
    Villager *v = &game.villagers.items[0];
    v->events = 0;
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(live(&fx) == 0 && sfx.count == 0);
    for (size_t i = 0; i < sizeof k_events / sizeof k_events[0]; i++) {
        v->events = (uint8_t)k_events[i].event;
        memset(fx.particles, 0, sizeof fx.particles);
        fx_update(&fx, &game);
        CHECK(live(&fx) > 0);
        sfx_update(&sfx, &game);
        CHECK(heard(&sfx, k_events[i].sound) == 1);
    }
    v->events = 0;
    game.villagers.reward_event = true;
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    sfx_update(&sfx, &game);
    CHECK(live(&fx) > 30 && heard(&sfx, SOUND_VILLAGERS_FREED) == 1);
    game_free(&game);
}

void test_villagers(void)
{
    test_five_villagers_stand_spread_along_every_village_on_flat_ground_clear_of_grunts();
    test_placing_where_there_is_no_room_or_nothing_to_place_gives_none();
    test_the_swirl_cracks_the_icing_and_sets_one_free_who_hops_for_joy();
    test_only_the_swirl_frees_them_and_the_last_one_rains_coins_once();
    test_each_villager_event_has_a_look_and_its_own_sound();
}
