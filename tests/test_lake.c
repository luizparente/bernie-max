/*
 * test_lake.c - Glimmer Lake: the level built for the lake theme (ice floor, thin ice, crystal rocks, no pits), and
 * what the ice does to him: he gets going slowly and slides on after he stops (world/level_lake.h, player_run.c).
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "world/game.h"
#include "world/level_builder.h"
#include "world/level_floaters.h"
#include "world/level_lake.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "world/thin_ice.h"
#include "test.h"

#define VIEW_W 480

static const Stage *lake_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "glimmer-lake"));
}

static void test_the_lake_stage_is_built_and_its_levels_are_lakes(void)
{
    const Stage *stage = lake_stage();
    CHECK(stage != NULL && stage->theme == LEVEL_THEME_LAKE && !stage->coming_soon);
    CHECK(stage != NULL && stage->name[0] == 'G');
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, stage, 5u));
    CHECK(game.params.theme == LEVEL_THEME_LAKE && game.single_stage);
    game_free(&game);
}

static void test_the_lake_turns_its_own_hazards_on_and_nothing_else_does(void)
{
    const LevelParams lake = level_params_for_theme(LEVEL_THEME_LAKE, 0.5f);
    CHECK(lake.pit_weight == 0 && lake.thin_ice_weight > 0 && lake.terrace_percent == 0);
    CHECK(lake.step_weight == 0 && lake.block_weight == 0 && lake.bar_weight == 0);        /* a lake is flat: nothing stands on its ice */
    LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    forest.thin_ice_weight = 9;
    level_params_sanitize(&forest);
    CHECK(forest.thin_ice_weight == 0);
    LevelParams wild = lake;
    wild.thin_ice_weight = 99999;
    level_params_sanitize(&wild);
    CHECK(wild.thin_ice_weight <= 1000);
}

/* The topmost solid row of a column, or -1. */
static int top_row(const TileMap *map, int col)
{
    for (int row = 0; row < map->rows; row++) {
        if (tilemap_is_solid(map, col, row)) {
            return row;
        }
    }
    return -1;
}

/* Is something floating over the ice of this column (a solid tile above the surface)? */
static bool has_floater(const TileMap *map, int col, int surface)
{
    for (int row = 0; row < surface; row++) {
        if (tilemap_is_solid(map, col, row)) {
            return true;
        }
    }
    return false;
}

static void test_a_lake_level_is_one_flat_sheet_of_ice_with_stones_only_floating(void)
{
    int levels_with_thin_ice = 0;
    int tall_slabs = 0;
    float thin_share_sum = 0.0f;
    float floater_share_max = 0.0f;
    for (uint32_t seed = 1; seed <= 20; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, (float)(seed % 3) / 2.0f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 337u));
        CHECK(level.theme == LEVEL_THEME_LAKE);
        const TileMap *map = &level.map;
        const int surface = level.goal_row;
        int thin = 0;
        int floating = 0;
        for (int col = 0; col < map->cols; col++) {
            CHECK(tilemap_is_solid(map, col, map->rows - 1));                  /* no pit: the floor never ends */
            const TileType floor_tile = tilemap_get(map, col, surface);
            CHECK(floor_tile == TILE_ICE || floor_tile == TILE_THIN_ICE);      /* 100% of the ground is the lake, one level, no steps */
            CHECK(!tilemap_is_solid(map, col, surface - 1));                   /* nothing stands on it */
            thin += floor_tile == TILE_THIN_ICE ? 1 : 0;
            if (floor_tile == TILE_THIN_ICE) {
                CHECK(tilemap_get(map, col, map->rows - 1) == TILE_THIN_ICE);   /* both its rows: it leaves a hole to the water */
            }
            if (has_floater(map, col, surface)) {
                floating++;
                CHECK(col >= SPAWN_COL + LAKE_FLOATER_MARGIN_COLS && col <= level.goal_col - LAKE_FLOATER_MARGIN_COLS);
                tall_slabs += top_row(map, col) <= surface - 2 * LAKE_TIER_ROWS ? 1 : 0;
            }
        }
        floater_share_max = fmaxf(floater_share_max, (float)floating / (float)map->cols);
        thin_share_sum += (float)thin / (float)map->cols;
        CHECK(tilemap_get(map, level.goal_col, level.goal_row) == TILE_ICE);
        levels_with_thin_ice += thin > 0 ? 1 : 0;
        level_free(&level);
    }
    CHECK(levels_with_thin_ice == 20);
    const float thin_share = thin_share_sum / 20.0f;
    CHECK(thin_share > 0.45f && thin_share < 0.58f);                            /* "50% of the ground must crack" */
    CHECK(LAKE_THIN_PATCH_COLS <= level_limit_pit_cols());                      /* a patch that has broken is a hole he can jump */
    CHECK(floater_share_max <= (float)LAKE_FLOATER_MAX_PERCENT / 100.0f);       /* "about 35% of the level, never more" */
    CHECK(floater_share_max > 0.10f && tall_slabs > 0);
}

/* One run of thin ice is at least pit_min and at most the widest pit he can jump. */
static void test_thin_patches_are_jumpable(void)
{
    for (uint32_t seed = 1; seed <= 12; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, (float)(seed % 3) / 2.0f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 41u));
        const TileMap *map = &level.map;
        int run = 0;
        for (int col = 0; col <= map->cols; col++) {
            const bool thin = col < map->cols && tilemap_get(map, col, map->rows - 1) == TILE_THIN_ICE;
            if (thin) {
                run++;
            } else if (run > 0) {
                CHECK(run >= params.pit_min_cols && run <= level_limit_pit_cols());
                run = 0;
            }
        }
        level_free(&level);
    }
}

/*
 * Every stone he can see can be got to (the user, 2026-12-10: "there have to be stones at lower levels first so Bernie can go up"): a
 * staircase starts at the lowest tier, beside open ice, and each slab is at most one tier (LAKE_TIER_ROWS) above the one before.
 */
static void test_every_staircase_starts_low_and_climbs_one_tier_at_a_time(void)
{
    int staircases = 0;
    int highest = 0;
    for (uint32_t seed = 1; seed <= 30; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, (float)(seed % 3) / 2.0f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 53u));
        const TileMap *map = &level.map;
        const int surface = level.goal_row;
        int previous_top = surface;                                             /* the ice */
        for (int col = 0; col < map->cols; col++) {
            const int top = has_floater(map, col, surface) ? top_row(map, col) : surface;
            if (top == surface - 3) {                                          /* a row hung overhead: not a staircase */
                previous_top = surface;
                continue;
            }
            if (top < surface) {
                if (previous_top == surface) {
                    staircases++;
                    CHECK(top == surface - LAKE_TIER_ROWS);                    /* it starts on the first tier: one jump from the ice */
                }
                CHECK(previous_top - top <= LAKE_TIER_ROWS);                   /* and climbs one tier at a time */
                highest = surface - top > highest ? surface - top : highest;
            }
            previous_top = top;
        }
        level_free(&level);
    }
    CHECK(staircases > 20 && highest >= 3 * LAKE_TIER_ROWS);                    /* they do go high: three tiers and more */
}

static void test_floaters_keep_to_their_budget_their_stream_and_the_ice(void)
{
    TileMap a;
    TileMap b;
    CHECK(tilemap_init(&a, 400, LEVEL_ROWS) && tilemap_init(&b, 400, LEVEL_ROWS));
    for (int col = 0; col < 400; col++) {
        tilemap_set(&a, col, LEVEL_ROWS - 2, TILE_ICE);
        tilemap_set(&b, col, LEVEL_ROWS - 2, TILE_ICE);
    }
    const int one = lake_place_floaters(&a, 9u, 14, 385, 35);
    const int two = lake_place_floaters(&b, 9u, 14, 385, 35);
    CHECK(one == two && one > 0 && one <= 400 * 35 / 100);
    for (int col = 0; col < 400; col++) {
        for (int row = 0; row < LEVEL_ROWS; row++) {
            CHECK(tilemap_get(&a, col, row) == tilemap_get(&b, col, row));
        }
    }
    TileMap none;
    CHECK(tilemap_init(&none, 400, LEVEL_ROWS));
    for (int col = 0; col < 400; col++) {
        tilemap_set(&none, col, LEVEL_ROWS - 2, TILE_ICE);
    }
    CHECK(lake_place_floaters(&none, 9u, 14, 385, 0) == 0);                     /* a budget of nothing */
    CHECK(lake_place_floaters(&none, 9u, 14, 385, 250) <= 400 * LAKE_FLOATER_TARGET_PERCENT / 100 + 30);    /* a budget past 100% is clamped */
    /* Over thin ice they are laid like over any ice; over a map with no floor at all, nothing is. */
    TileMap thin;
    CHECK(tilemap_init(&thin, 400, LEVEL_ROWS));
    for (int col = 0; col < 400; col++) {
        tilemap_set(&thin, col, LEVEL_ROWS - 2, TILE_THIN_ICE);
    }
    CHECK(lake_place_floaters(&thin, 9u, 14, 385, 35) > 0);                    /* half the lake is thin: the stones float over it too */
    TileMap empty;
    CHECK(tilemap_init(&empty, 400, LEVEL_ROWS));
    CHECK(lake_place_floaters(&empty, 9u, 14, 385, 35) == 0);
    /* A range that runs off the end of the map lays nothing past it (the columns beyond are not ice). */
    TileMap shorter;
    CHECK(tilemap_init(&shorter, 70, LEVEL_ROWS));
    for (int col = 0; col < 70; col++) {
        tilemap_set(&shorter, col, LEVEL_ROWS - 2, TILE_ICE);
    }
    for (uint32_t seed = 1; seed <= 40; seed++) {
        CHECK(lake_place_floaters(&shorter, seed, 40, 400, 100) <= 70);
    }
    tilemap_free(&shorter);
    CHECK(lake_freeze_floor(&empty) == 0);
    tilemap_free(&a);
    tilemap_free(&b);
    tilemap_free(&none);
    tilemap_free(&thin);
    tilemap_free(&empty);
}

/* About one cracking patch in ten hides a sealion (the user: "way too many sealions jumping out"). */
static void test_one_cracking_patch_in_ten_has_a_sealion_under_it(void)
{
    int patches = 0;
    int ambushers = 0;
    for (uint32_t seed = 1; seed <= 30; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, (float)(seed % 3) / 2.0f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 61u));
        ThinIceField field;
        patches += thin_ice_scan(&field, &level.map);
        int tracked = 0;
        int thin_cols = 0;
        for (int i = 0; i < field.count; i++) {
            tracked += field.items[i].cols;
        }
        for (int col = 0; col < level.map.cols; col++) {
            thin_cols += tilemap_get(&level.map, col, level.map.rows - 1) == TILE_THIN_ICE ? 1 : 0;
        }
        CHECK(tracked == thin_cols);                                            /* every cracking column belongs to a patch that is tracked */
        for (int i = 0; i < MAX_SEALIONS; i++) {
            ambushers += level.sealions.items[i].active && level.sealions.items[i].patch_cols > 0 ? 1 : 0;
        }
        level_free(&level);
    }
    const float share = (float)ambushers / (float)patches;
    CHECK(patches > 300 && share > 0.05f && share < 0.16f);
}

static void test_the_lake_is_deterministic(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, 0.5f);
    Level a;
    Level b;
    CHECK(level_generate(&a, &params, 77u));
    CHECK(level_generate(&b, &params, 77u));
    for (int col = 0; col < a.map.cols; col++) {
        for (int row = 0; row < a.map.rows; row++) {
            CHECK(tilemap_get(&a.map, col, row) == tilemap_get(&b.map, col, row));
        }
    }
    level_free(&a);
    level_free(&b);
}

/* ---- Slippery ------------------------------------------------------------------------------------------- */

/* A blank game on a floor of `tile` from end to end (and a bank of snow at the left end to start from, if `bank_first`). */
static void floor_game(Game *game, TileType tile)
{
    TileMap map;
    CHECK(tilemap_init(&map, 120, LEVEL_ROWS));
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, LEVEL_ROWS - 2, tile);
        tilemap_set(&map, col, LEVEL_ROWS - 1, TILE_GROUND);
    }
    game_init_blank(game, VIEW_W, &map, (Vec2){ 200.0f, (float)((LEVEL_ROWS - 2) * TILE_SIZE) });
}

static void run_for(Game *game, uint32_t buttons, int ticks)
{
    Input input = { 0 };
    for (int i = 0; i < ticks; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

static void test_he_gets_going_slowly_on_ice_and_at_once_on_a_bank(void)
{
    Game ice;
    Game bank;
    floor_game(&ice, TILE_ICE);
    floor_game(&bank, TILE_GROUND);
    run_for(&ice, 0u, 4);
    run_for(&bank, 0u, 4);
    run_for(&ice, BUTTON_RIGHT, 12);                    /* a fifth of a second */
    run_for(&bank, BUTTON_RIGHT, 12);
    CHECK(ice.player.on_ice && !bank.player.on_ice);
    CHECK(bank.player.body.vel.x > 0.6f * PLAYER_MAX_SPEED);
    CHECK(ice.player.body.vel.x > 0.0f && ice.player.body.vel.x < 0.3f * PLAYER_MAX_SPEED);   /* the foot slips */
    run_for(&ice, BUTTON_RIGHT, 150);                   /* but he gets there */
    CHECK_NEAR(ice.player.body.vel.x, PLAYER_MAX_SPEED, 0.01f);
    game_free(&ice);
    game_free(&bank);
}

static void test_he_slides_on_after_he_stops_walking_and_stops_at_once_on_a_bank(void)
{
    Game ice;
    Game bank;
    floor_game(&ice, TILE_ICE);
    floor_game(&bank, TILE_GROUND);
    run_for(&ice, BUTTON_RIGHT, 130);
    run_for(&bank, BUTTON_RIGHT, 130);
    const float ice_at = ice.player.body.pos.x;
    const float bank_at = bank.player.body.pos.x;
    run_for(&ice, 0u, 30);                              /* hands off: half a second */
    run_for(&bank, 0u, 30);
    CHECK(bank.player.body.vel.x == 0.0f && bank.player.body.pos.x - bank_at < 8.0f);
    CHECK(ice.player.body.vel.x > 0.4f * PLAYER_MAX_SPEED);                     /* still going, the body stopped trying */
    CHECK(ice.player.body.pos.x - ice_at > 30.0f);
    run_for(&ice, 0u, 500);
    CHECK(ice.player.body.vel.x == 0.0f);                                       /* it does stop in the end */
    CHECK(ice.player.body.pos.x - ice_at > 250.0f && ice.player.body.pos.x - ice_at < 450.0f);  /* a very long slide: "even more slippery" */
    game_free(&ice);
    game_free(&bank);
}

static void test_turning_round_on_ice_takes_longer_than_on_a_bank_and_thin_ice_slides_too(void)
{
    Game ice;
    Game bank;
    floor_game(&ice, TILE_ICE);
    floor_game(&bank, TILE_GROUND);
    run_for(&ice, BUTTON_RIGHT, 130);
    run_for(&bank, BUTTON_RIGHT, 130);
    run_for(&ice, BUTTON_LEFT, 10);
    run_for(&bank, BUTTON_LEFT, 10);
    CHECK(ice.player.body.vel.x > bank.player.body.vel.x + 40.0f);              /* the bank has turned him, the ice has not yet */
    game_free(&ice);
    game_free(&bank);
    Game thin;
    floor_game(&thin, TILE_THIN_ICE);
    run_for(&thin, BUTTON_RIGHT, 20);
    CHECK(thin.player.on_ice && thin.player.body.vel.x < 0.5f * PLAYER_MAX_SPEED);
    game_free(&thin);
}

static void test_in_the_air_the_ice_does_not_matter(void)
{
    Game game;
    floor_game(&game, TILE_ICE);
    run_for(&game, 0u, 4);
    game.player.body.pos.y -= 60.0f;
    game.player.on_ground = false;
    run_for(&game, BUTTON_RIGHT, 5);
    CHECK(!game.player.on_ice);
    game_free(&game);
}

void test_lake(void)
{
    test_the_lake_stage_is_built_and_its_levels_are_lakes();
    test_the_lake_turns_its_own_hazards_on_and_nothing_else_does();
    test_a_lake_level_is_one_flat_sheet_of_ice_with_stones_only_floating();
    test_thin_patches_are_jumpable();
    test_every_staircase_starts_low_and_climbs_one_tier_at_a_time();
    test_floaters_keep_to_their_budget_their_stream_and_the_ice();
    test_one_cracking_patch_in_ten_has_a_sealion_under_it();
    test_the_lake_is_deterministic();
    test_he_gets_going_slowly_on_ice_and_at_once_on_a_bank();
    test_he_slides_on_after_he_stops_walking_and_stops_at_once_on_a_bank();
    test_turning_round_on_ice_takes_longer_than_on_a_bank_and_thin_ice_slides_too();
    test_in_the_air_the_ice_does_not_matter();
}
