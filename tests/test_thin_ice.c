/*
 * test_thin_ice.c - The lake's thin ice: patches found in the map, their clock, the cracks, the hole at 5 s, and
 * what the hole does to him (world/thin_ice.h, game_thin_ice.h, game_water.h).
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "world/game.h"
#include "world/game_thin_ice.h"
#include "world/game_water.h"
#include "world/level_builder.h"
#include "world/thin_ice.h"
#include "test.h"

#define VIEW_W 480

/* A floor of ground with thin ice at columns 20..24 and 40..41 (both rows). */
static void ice_map(TileMap *map)
{
    CHECK(tilemap_init(map, 80, LEVEL_ROWS));
    for (int col = 0; col < map->cols; col++) {
        const bool thin = (col >= 20 && col <= 24) || (col >= 40 && col <= 41);
        tilemap_set(map, col, LEVEL_ROWS - 2, thin ? TILE_THIN_ICE : TILE_ICE);
        tilemap_set(map, col, LEVEL_ROWS - 1, thin ? TILE_THIN_ICE : TILE_GROUND);
    }
}

static void test_the_patches_are_found_in_the_map(void)
{
    TileMap map;
    ice_map(&map);
    ThinIceField field;
    CHECK(thin_ice_scan(&field, &map) == 2);
    CHECK(field.items[0].col == 20 && field.items[0].cols == 5 && field.items[1].col == 40 && field.items[1].cols == 2);
    CHECK(field.items[0].clock < 0.0f && !field.items[0].broken && field.items[0].cracks == 0);
    CHECK(thin_ice_at(&field, 22) == 0 && thin_ice_at(&field, 41) == 1 && thin_ice_at(&field, 25) == -1 && thin_ice_at(&field, -3) == -1);
    CHECK(thin_ice_progress(&field.items[0]) == 0.0f);
    tilemap_free(&map);
}

static void test_a_patch_starts_when_stepped_on_cracks_by_stages_and_breaks_at_five_seconds(void)
{
    TileMap map;
    ice_map(&map);
    ThinIceField field;
    (void)thin_ice_scan(&field, &map);
    CHECK(!thin_ice_step(&field, 30));                          /* no patch there */
    CHECK(thin_ice_step(&field, 21) && field.items[0].clock == 0.0f && (field.items[0].events & THIN_ICE_EVENT_STEP));
    CHECK(!thin_ice_step(&field, 22));                          /* already running: a second step does not restart it */
    const int total = (int)(THIN_ICE_BREAK_SECONDS * (float)TICKS_PER_SECOND);
    int cracks_seen = 0;
    int last = 0;
    int broke_at = -1;
    for (int tick = 1; tick <= total + 5; tick++) {
        thin_ice_begin_tick(&field);
        thin_ice_update(&field, &map);
        if (field.items[0].events & THIN_ICE_EVENT_CRACK) {
            cracks_seen++;
            CHECK(field.items[0].cracks == last + 1);           /* one at a time */
            last = field.items[0].cracks;
        }
        if (field.items[0].events & THIN_ICE_EVENT_BREAK) {
            broke_at = tick;
            CHECK(!(field.items[0].events & THIN_ICE_EVENT_SHATTER));
        }
        if (tick == total / 2) {
            CHECK(!field.items[0].broken && tilemap_get(&map, 22, LEVEL_ROWS - 2) == TILE_THIN_ICE);   /* half way: still whole, half cracked */
            CHECK(field.items[0].cracks >= THIN_ICE_CRACK_STAGES / 2 - 1 && field.items[0].cracks <= THIN_ICE_CRACK_STAGES / 2);
            CHECK_NEAR(thin_ice_progress(&field.items[0]), 0.5f, 0.02f);
        }
    }
    CHECK(broke_at >= total - 1 && broke_at <= total + 1);       /* five seconds */
    CHECK(cracks_seen >= THIN_ICE_CRACK_STAGES - 1);             /* (the last stage is the break itself) */
    CHECK(field.items[0].broken && field.items[0].cracks == THIN_ICE_CRACK_STAGES);
    for (int col = 20; col <= 24; col++) {
        CHECK(tilemap_get(&map, col, LEVEL_ROWS - 2) == TILE_EMPTY && tilemap_get(&map, col, LEVEL_ROWS - 1) == TILE_EMPTY);   /* a hole */
    }
    CHECK(tilemap_get(&map, 40, LEVEL_ROWS - 1) == TILE_THIN_ICE && !field.items[1].broken);   /* the other patch is untouched */
    CHECK(!thin_ice_step(&field, 22));                          /* nothing to start on a hole */
    CHECK(!thin_ice_shatter(&field, &map, 22));
    CHECK(thin_ice_progress(&field.items[0]) == 1.0f);
    tilemap_free(&map);
}

static void test_a_patch_broken_from_below_goes_at_once(void)
{
    TileMap map;
    ice_map(&map);
    ThinIceField field;
    (void)thin_ice_scan(&field, &map);
    thin_ice_begin_tick(&field);
    CHECK(thin_ice_shatter(&field, &map, 40));
    CHECK(field.items[1].broken && (field.items[1].events & THIN_ICE_EVENT_BREAK) && (field.items[1].events & THIN_ICE_EVENT_SHATTER));
    CHECK(tilemap_get(&map, 41, LEVEL_ROWS - 1) == TILE_EMPTY);
    CHECK(!thin_ice_shatter(&field, &map, 5));                  /* ordinary ice cannot be */
    thin_ice_begin_tick(&field);
    CHECK(field.items[1].events == 0);
    tilemap_free(&map);
}

static void test_more_patches_than_the_field_holds_are_left_whole(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 4 * MAX_THIN_PATCHES, LEVEL_ROWS));
    for (int col = 0; col < map.cols; col += 2) {                /* a patch of one column every other column */
        tilemap_set(&map, col, LEVEL_ROWS - 1, TILE_THIN_ICE);
    }
    ThinIceField field;
    CHECK(thin_ice_scan(&field, &map) == MAX_THIN_PATCHES);
    tilemap_free(&map);
}

/* ---- In the game ---------------------------------------------------------------------------------------- */

static void lake_game(Game *game, float start_x)
{
    TileMap map;
    ice_map(&map);
    game_init_blank(game, VIEW_W, &map, (Vec2){ start_x, (float)((LEVEL_ROWS - 2) * TILE_SIZE) });
    game->params.theme = LEVEL_THEME_LAKE;
    (void)thin_ice_scan(&game->thin_ice, &game->map);
}

static void run_for(Game *game, uint32_t buttons, int ticks)
{
    Input input = { 0 };
    for (int i = 0; i < ticks; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

static void test_standing_on_thin_ice_starts_it_and_it_drops_him_in_the_water_at_five_seconds(void)
{
    Game game;
    lake_game(&game, 22.5f * (float)TILE_SIZE);
    run_for(&game, 0u, 10);
    CHECK(game.player.on_ground && game.thin_ice.items[0].clock >= 0.0f);   /* he stepped on it by standing */
    CHECK(game.thin_ice.items[1].clock < 0.0f);
    run_for(&game, 0u, 4 * TICKS_PER_SECOND);                    /* four seconds: cracking, he still stands */
    CHECK(game.deaths == 0 && !game.thin_ice.items[0].broken && game.thin_ice.items[0].cracks >= THIN_ICE_CRACK_STAGES - 3);
    run_for(&game, 0u, 2 * TICKS_PER_SECOND);                    /* the fifth: the hole opens and he goes in */
    CHECK(game.thin_ice.items[0].broken);
    CHECK(game.deaths == 1 && game.water_falls == 1);
    CHECK(fabsf(game.water_x - 22.5f * (float)TILE_SIZE) < 2.0f * (float)TILE_SIZE);
    CHECK(game_player_down(&game) || game.player.body.pos.y < 100.0f);       /* the countdown, then he drops in on firm ground */
    game_free(&game);
}

static void test_crossing_at_once_is_safe_but_the_patch_still_goes(void)
{
    Game game;
    lake_game(&game, 17.0f * (float)TILE_SIZE);
    run_for(&game, BUTTON_RIGHT, 300);                           /* across and well beyond */
    CHECK(game.player.body.pos.x > 30.0f * (float)TILE_SIZE);
    CHECK(game.thin_ice.items[0].clock >= 0.0f);                 /* it was started by his feet */
    run_for(&game, 0u, 6 * TICKS_PER_SECOND);
    CHECK(game.thin_ice.items[0].broken && game.deaths == 0 && game.water_falls == 0);
    game_free(&game);
}

static void test_in_the_air_he_does_not_start_it_and_ordinary_ice_is_nothing_to_it(void)
{
    Game game;
    lake_game(&game, 10.0f * (float)TILE_SIZE);
    run_for(&game, 0u, 10);
    CHECK(game.thin_ice.items[0].clock < 0.0f && game.thin_ice.items[1].clock < 0.0f);
    game.player.body.pos = (Vec2){ 22.0f * (float)TILE_SIZE, 100.0f };      /* above the patch, falling */
    game.player.on_ground = false;
    game_update_thin_ice(&game);
    CHECK(game.thin_ice.items[0].clock < 0.0f);                  /* (the rule looks at where he stands, not where he is) */
    game_free(&game);
}

static void test_the_water_only_takes_him_in_a_lake_over_a_hole(void)
{
    Game game;
    lake_game(&game, 10.0f * (float)TILE_SIZE);
    game.player.body.pos.y = WATER_SURFACE_Y + 30.0f;
    CHECK(!game_in_water(&game) || water_in_column(&game.map, 10));    /* over firm floor: that is the floor's business */
    game.params.theme = LEVEL_THEME_FOREST;
    game.player.body.pos = (Vec2){ 22.0f * (float)TILE_SIZE, WATER_SURFACE_Y + 30.0f };
    CHECK(!game_in_water(&game) && !game_fall_into_water(&game) && game.water_falls == 0);   /* not a lake */
    game.params.theme = LEVEL_THEME_LAKE;
    CHECK(!water_in_column(&game.map, 22) && !water_in_column(&game.map, -1) && !water_in_column(&game.map, 9999));
    (void)thin_ice_shatter(&game.thin_ice, &game.map, 22);
    CHECK(water_in_column(&game.map, 22));
    game.player.body.pos.y = WATER_SURFACE_Y - 40.0f;
    CHECK(!game_in_water(&game));                                /* not under the surface yet */
    game.player.body.pos.y = WATER_SURFACE_Y + 30.0f;
    CHECK(game_in_water(&game) && game_fall_into_water(&game) && game.water_falls == 1);
    game_free(&game);
}

void test_thin_ice(void)
{
    test_the_patches_are_found_in_the_map();
    test_a_patch_starts_when_stepped_on_cracks_by_stages_and_breaks_at_five_seconds();
    test_a_patch_broken_from_below_goes_at_once();
    test_more_patches_than_the_field_holds_are_left_whole();
    test_standing_on_thin_ice_starts_it_and_it_drops_him_in_the_water_at_five_seconds();
    test_crossing_at_once_is_safe_but_the_patch_still_goes();
    test_in_the_air_he_does_not_start_it_and_ordinary_ice_is_nothing_to_it();
    test_the_water_only_takes_him_in_a_lake_over_a_hole();
}
