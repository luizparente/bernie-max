/*
 * test_cave.c - The cave: the level built for the cave theme (roof, no snow), the lava in its pits and the fall
 * into it (world/level_cave.h, world/game_lava.h), and the rule that there is no snowball in it.
 */
#include <math.h>
#include <stddef.h>
#include <stdlib.h>

#include "alloc_fault.h"
#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "world/game.h"
#include "world/game_fall.h"
#include "world/game_lava.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480

static const Stage *cave_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "ember-caverns"));
}

/* The first column of the cave level that is a lava lake, or -1. */
static int first_lava_column(const TileMap *map)
{
    for (int col = 0; col < map->cols; col++) {
        if (lava_in_column(map, col)) {
            return col;
        }
    }
    return -1;
}

static void test_the_cave_stage_is_built_and_its_levels_are_caves(void)
{
    const Stage *stage = cave_stage();
    CHECK(stage != NULL && stage->theme == LEVEL_THEME_CAVE && !stage->coming_soon);
    const LevelParams cave = stage_params(stage);
    CHECK(cave.theme == LEVEL_THEME_CAVE);
    const LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, stage->difficulty);
    const LevelParams plain = level_params_for_difficulty(stage->difficulty);
    CHECK(forest.theme == LEVEL_THEME_FOREST && forest.pit_weight == plain.pit_weight);
    CHECK(cave.pit_weight > plain.pit_weight && cave.terrace_percent == 0);   /* more lava, no snowy ledges */
}

static void test_a_cave_level_has_a_roof_of_rock_over_all_of_it_and_no_snow(void)
{
    for (uint32_t seed = 1; seed <= 6; seed++) {
        Level level;
        const LevelParams params = level_params_for_theme(LEVEL_THEME_CAVE, 0.5f);
        CHECK(level_generate(&level, &params, seed * 31u));
        CHECK(level.theme == LEVEL_THEME_CAVE);
        int rocks = 0;
        for (int row = 0; row < level.map.rows; row++) {
            for (int col = 0; col < level.map.cols; col++) {
                const bool rock = tilemap_get(&level.map, col, row) == TILE_ROCK;
                CHECK(rock == (row < CAVE_ROOF_ROWS));          /* exactly the roof, and all of it */
                rocks += rock ? 1 : 0;
            }
        }
        CHECK(rocks == CAVE_ROOF_ROWS * level.map.cols);
        CHECK(tile_type_is_solid(TILE_ROCK) && !tile_type_is_breakable(TILE_ROCK));
        CHECK(!level.boomerang.active && trees_count(&level.trees) == 0);
        for (int i = 0; i < MAX_SNOWMEN; i++) {
            CHECK(!level.snowmen.items[i].active);
        }
        for (int i = 0; i < MAX_CANES; i++) {
            CHECK(!level.canes.items[i].active);
        }
        level_free(&level);
    }
    /* A forest level has none of it. */
    Level forest;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(level_generate(&forest, &params, 5u) && forest.theme == LEVEL_THEME_FOREST);
    for (int col = 0; col < forest.map.cols; col++) {
        CHECK(tilemap_get(&forest.map, col, 0) != TILE_ROCK);
    }
    level_free(&forest);
}

static void test_the_same_cave_is_built_from_the_same_seed(void)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_CAVE, 0.7f);
    Level a, b;
    CHECK(level_generate(&a, &params, 99u) && level_generate(&b, &params, 99u));
    for (int i = 0; i < a.map.cols * a.map.rows; i++) {
        CHECK(a.map.tiles[i] == b.map.tiles[i]);
    }
    level_free(&a);
    level_free(&b);
}

static void test_lava_fills_the_pits_and_nothing_else(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, cave_stage(), 7u));
    const TileMap *map = &game.map;
    int lakes = 0;
    for (int col = 0; col < map->cols; col++) {
        const bool floor = tilemap_is_solid(map, col, map->rows - 1);
        CHECK(lava_in_column(map, col) == !floor);              /* a lake wherever the floor is missing */
        lakes += lava_in_column(map, col) ? 1 : 0;
    }
    CHECK(lakes > 0);
    CHECK(!lava_in_column(map, -1) && !lava_in_column(map, map->cols));
    CHECK(LAVA_SURFACE_Y > (float)((map->rows - 2) * TILE_SIZE) && LAVA_SURFACE_Y < (float)(map->rows * TILE_SIZE));
    game_free(&game);
}

static void test_falling_into_the_lava_is_a_fall_like_any_pit_and_he_keeps_his_money(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, cave_stage(), 7u));
    game.lava_spits.percent = 0;                                 /* (no fire thrown up to shove him on the way down) */
    const int col = first_lava_column(&game.map);
    CHECK(col >= 0);
    game.money = 250;
    game_place_player(&game, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)((game.map.rows - 2) * TILE_SIZE) - 4.0f },
                      FACING_RIGHT);
    CHECK(!game_in_lava(&game));                                 /* above the lake: not yet */
    Input input = { 0 };
    for (int i = 0; i < 120 && game.lava_falls == 0; i++) {
        input_update(&input, 0u);
        game_update(&game, &input);
    }
    CHECK(game.lava_falls == 1 && game.deaths == 1 && game_player_down(&game));
    CHECK(fabsf(game.lava_x - ((float)col + 0.5f) * (float)TILE_SIZE) < 1.0f);
    CHECK(game.money == 250);
    CHECK(game.respawn_feet.y > 100.0f && game.respawn_feet.y <= (float)(game.map.rows * TILE_SIZE));   /* lands on the floor, not on the roof */
    CHECK(tilemap_is_solid(&game.map, (int)(game.respawn_feet.x / (float)TILE_SIZE),
                           (int)(game.respawn_feet.y / (float)TILE_SIZE)));
    /* The countdown runs out and he drops in again, alive and on his feet. */
    for (int i = 0; i < (RESPAWN_COUNTDOWN_SECONDS + 4) * TICKS_PER_SECOND; i++) {
        input_update(&input, 0u);
        game_update(&game, &input);
    }
    CHECK(!game_player_down(&game) && game.player.on_ground && game.lava_falls == 1);
    /* ...through the roof: below it, on the floor he was to land on (not on top of the roof, off the screen). */
    CHECK(game.player.body.pos.y >= (float)(CAVE_ROOF_ROWS * TILE_SIZE));
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, game.respawn_feet.y, 1.0f);
    CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f, game.respawn_feet.x, 1.0f);
    CHECK(!game.player.dropping_in);
    game_free(&game);
}

static void test_a_lantern_lost_in_the_lava_is_put_back_on_the_bank_beside_the_pit(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, cave_stage(), 7u));
    game.lava_spits.percent = 0;
    const int col = first_lava_column(&game.map);
    const float floor_y = (float)((game.map.rows - 1) * TILE_SIZE);
    /* It was taken from far away (by the finish), and he falls into the lake holding it. */
    const Vec2 home = { (float)(game.map.cols - 3) * (float)TILE_SIZE + 8.0f, floor_y };
    CHECK(home.x - (float)(col * TILE_SIZE) > 100.0f);
    fire_lantern_pickup_set(&game.lantern_item, home);
    game.lantern_item.active = false;
    game.player.has_lantern = true;
    game.player.has_boomerang = true;                   /* and the boomerang, from far away too */
    game.boomerang_item.active = false;
    game.boomerang_item.base = home;
    game_place_player(&game, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)((game.map.rows - 2) * TILE_SIZE) - 4.0f },
                      FACING_RIGHT);
    Input input = { 0 };
    for (int i = 0; i < 120 && game.lava_falls == 0; i++) {
        input_update(&input, 0u);
        game_update(&game, &input);
    }
    CHECK(game.lava_falls == 1 && !game.player.has_lantern && !game.player.has_boomerang);
    CHECK(game.boomerang_item.active && fabsf(game.boomerang_item.base.x - ((float)col + 0.5f) * (float)TILE_SIZE) <= (float)(6 * TILE_SIZE));   /* beside the lake too */
    CHECK(!lava_in_column(&game.map, (int)(game.boomerang_item.base.x / (float)TILE_SIZE)));
    const FireLanternPickup *item = &game.lantern_item;
    const int at = (int)(item->base.x / (float)TILE_SIZE);
    CHECK(item->active && item->base.x != home.x);                              /* not where it was found... */
    CHECK(!lava_in_column(&game.map, at) && tilemap_is_solid(&game.map, at, (int)(item->base.y / (float)TILE_SIZE)));
    CHECK(abs(at - col) <= 4);                                                  /* ...but right beside the pit he fell in */

    /* A ground fall (the world's bottom) still puts it back where it was taken from. */
    game.player.has_lantern = true;
    game.lantern_item.active = false;
    game_begin_fall(&game);
    CHECK(game.lantern_item.active && game.lantern_item.base.x == item->base.x);

    /* No bank anywhere in reach (an empty world): as it was. */
    for (int c = 0; c < game.map.cols; c++) {
        for (int r = 0; r < game.map.rows; r++) {
            tilemap_set(&game.map, c, r, TILE_EMPTY);
        }
    }
    fire_lantern_pickup_set(&game.lantern_item, home);
    game.lantern_item.active = false;
    game.player.has_lantern = true;
    game_begin_lava_fall(&game, 200.0f);
    CHECK(game.lantern_item.active && game.lantern_item.base.x == home.x && game.lantern_item.base.y == home.y);
    /* Empty-handed: nothing to put back. */
    game.lantern_item.active = false;
    game_begin_lava_fall(&game, 200.0f);
    CHECK(!game.lantern_item.active);
    game_free(&game);
}

static void test_lava_is_only_in_the_cave(void)
{
    Game game;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&game, VIEW_W, 7u, &params));
    game.player.body.pos.y = LAVA_SURFACE_Y + 40.0f;
    CHECK(!game_in_lava(&game) && !game_fall_into_lava(&game) && game.lava_falls == 0);
    game_free(&game);
}

static void test_he_is_not_in_the_lava_on_the_floor_beside_it_or_above_the_surface(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, cave_stage(), 7u));
    CHECK(!game_in_lava(&game) && !game_fall_into_lava(&game));  /* on the floor at the start */
    const int col = first_lava_column(&game.map);
    game.player.body.pos = (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE - 6.0f, LAVA_SURFACE_Y };
    CHECK(!game_in_lava(&game));                                 /* his head at the surface: not yet under it */
    game.player.body.pos.y = LAVA_SURFACE_Y + LAVA_SINK_MARGIN_PX + 1.0f;
    CHECK(game_in_lava(&game));
    game.player.body.pos.x = 8.0f;                               /* the same depth over solid floor is no lava */
    CHECK(!game_in_lava(&game));
    game_free(&game);
}

static void test_there_is_no_snow_in_the_cave_so_no_snowball(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, cave_stage(), 7u));
    Input input = { 0 };
    bool scooped = false;
    for (int i = 0; i < 2 * TICKS_PER_SECOND; i++) {
        input_update(&input, i < 20 ? 0u : BUTTON_SNOW);
        game_update(&game, &input);
        scooped = scooped || game.player.snow_active || projectile_pool_flying_count(&game.projectiles) > 0;
    }
    CHECK(!scooped && game.player.snowless && !game.player.on_snow);
    game_free(&game);
}

static void building_body(void *arg, int failed)
{
    (void)arg;
    Level level;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_CAVE, 0.5f);
    if (!level_generate(&level, &params, 3u)) {
        CHECK(failed);
        return;
    }
    level_free(&level);
}

static void test_a_cave_that_cannot_be_built_owns_nothing(void)
{
    CHECK(alloc_sweep(building_body, NULL, 0) >= 1);
}

void test_cave(void)
{
    test_the_cave_stage_is_built_and_its_levels_are_caves();
    test_a_cave_level_has_a_roof_of_rock_over_all_of_it_and_no_snow();
    test_the_same_cave_is_built_from_the_same_seed();
    test_lava_fills_the_pits_and_nothing_else();
    test_falling_into_the_lava_is_a_fall_like_any_pit_and_he_keeps_his_money();
    test_a_lantern_lost_in_the_lava_is_put_back_on_the_bank_beside_the_pit();
    test_lava_is_only_in_the_cave();
    test_he_is_not_in_the_lava_on_the_floor_beside_it_or_above_the_surface();
    test_there_is_no_snow_in_the_cave_so_no_snowball();
    test_a_cave_that_cannot_be_built_owns_nothing();
}
