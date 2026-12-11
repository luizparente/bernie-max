/*
 * test_sky.c - Aurora Ridge, the stage flown in the red biplane: its place on the map's order, the sky level the generator builds (empty, as wide
 * as every level, the plane's start and the finish gate), and the flight rule (world/game_flight.h): the plane steers, the camera follows, Bernie
 * sits in the cockpit, the gate ends the stage and the plane flies on.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "test.h"
#include "world/game.h"
#include "world/game_flight.h"
#include "world/game_stage_clear.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/stage.h"

#define VIEW_W 480

static const Stage *sky_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "aurora-ridge"));
}

static void test_aurora_ridge_comes_right_after_the_lake_and_blizzard_pass_later(void)
{
    const StageList list = stage_list();
    const int lake = stage_find(&list, "glimmer-lake");
    const int ridge = stage_find(&list, "aurora-ridge");
    CHECK(ridge == lake + 1);
    CHECK(stage_find(&list, "blizzard-pass") > ridge + 1);
    const Stage *stage = sky_stage();
    CHECK(stage != NULL && stage->theme == LEVEL_THEME_SKY && !stage->coming_soon && stage->name[0] == 'A');
}

static void test_a_sky_level_is_open_air_as_wide_as_the_sky_with_a_gate_at_its_end(void)
{
    for (int step = 0; step <= 2; step++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_SKY, 0.5f * (float)step);
        for (uint32_t seed = 1; seed <= 8; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed));
            CHECK(level.theme == LEVEL_THEME_SKY);
            CHECK(level.map.cols == SKY_LENGTH_COLS && level.map.rows == LEVEL_ROWS);
            int solid = 0;
            for (int col = 0; col < level.map.cols; col++) {
                for (int row = 0; row < level.map.rows; row++) {
                    solid += tilemap_is_solid(&level.map, col, row);
                }
            }
            CHECK(solid == 0);                                                                     /* no ground, no stone, no present */
            CHECK(canes_count(&level.canes) == 0 && penguins_count(&level.penguins) == 0 && snowmen_count(&level.snowmen) == 0);
            CHECK(gulls_count(&level.gulls) == 0 && bats_count(&level.bats) == 0 && sealions_count(&level.sealions) == 0);
            CHECK(burrowers_count(&level.burrowers) == 0 && !level.boomerang.active && !level.lantern.active);
            CHECK_NEAR(level.spawn.x, PLANE_START_X, 0.001f);
            CHECK_NEAR(level.spawn.y, PLANE_START_Y, 0.001f);
            CHECK(level.goal_col == SKY_LENGTH_COLS - SKY_GOAL_FROM_END_COLS && level.goal_row == LEVEL_ROWS / 2);
            level_free(&level);
        }
    }
}

static Game start(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, sky_stage(), 7u));
    birds_clear(&game.birds);                   /* an empty sky: these are about the way it flies (test_birds.c has the birds) */
    return game;
}

static void tick(Game *game, uint32_t held, int ticks)
{
    Input input = { held, 0, 0 };
    for (int i = 0; i < ticks; i++) {
        game_update(game, &input);
    }
}

static void test_the_game_starts_flying_with_bernie_in_the_cockpit(void)
{
    Game game = start();
    CHECK(game_flying(&game) && game.single_stage && game.has_goal);
    CHECK_NEAR(game.plane.pos.x, PLANE_START_X, 0.001f);
    CHECK_NEAR(game.plane.pos.y, PLANE_START_Y, 0.001f);
    CHECK(game.player.on_ground && game.player.facing == FACING_RIGHT && game.player.snowless);
    CHECK_NEAR(game.camera.x, 0.0f, 0.001f);
    game_free(&game);
}

static void test_bernies_head_follows_the_neck_through_every_tilt(void)
{
    Game game = start();
    static const uint32_t moves[] = { BUTTON_UP, BUTTON_DOWN, 0u, BUTTON_RIGHT | BUTTON_UP, BUTTON_LEFT | BUTTON_DOWN };
    for (size_t m = 0; m < sizeof moves / sizeof moves[0]; m++) {
        for (int i = 0; i < 45; i++) {
            tick(&game, moves[m], 1);
            const Vec2 neck = plane_neck(&game.plane);
            CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f, neck.x - 1.0f, 0.001f);
            CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, neck.y + 12.0f, 0.001f);
            CHECK(game.player.body.vel.x == 0.0f && game.player.body.vel.y == 0.0f);
        }
    }
    game_free(&game);
}

/* How far the scene (the camera) flows in `seconds` of holding `held`, after a second to settle into it. */
static float flow(Game *game, uint32_t held, int seconds)
{
    tick(game, held, 60);
    const float from = game->camera.x;
    tick(game, held, 60 * seconds);
    return (game->camera.x - from) / (float)seconds;
}

static void test_the_scene_flows_by_at_the_planes_speed_and_it_never_flies_backwards(void)
{
    Game game = start();
    const float screen_start = game.plane.pos.x - game.camera.x;
    CHECK_NEAR(game.plane.speed, PLANE_CRUISE_SPEED, 0.001f);
    const float cruise = flow(&game, 0u, 3);                                    /* nothing pressed: the scene still flows... */
    CHECK_NEAR(cruise, PLANE_CRUISE_SPEED, 1.0f);
    CHECK(game.camera.x == game.plane.scroll);                                  /* ...it is the plane's scroll the camera shows */
    CHECK(fabsf(game.plane.pos.x - game.camera.x - screen_start) < 40.0f);      /* (the plane keeps its place on the screen) */
    const float fast = flow(&game, BUTTON_RIGHT, 6);
    CHECK_NEAR(fast, PLANE_FORWARD_SPEED, 1.0f);
    const float screen_right = game.plane.pos.x - game.camera.x;
    CHECK_NEAR(screen_right, (float)VIEW_W - PLANE_SCREEN_RIGHT_MARGIN, 0.01f); /* the sprite is at the right edge of the screen */
    /* LEFT: the sprite slides to the left edge, the scene flows on at half the pace and the plane goes on forwards, never back. */
    float least = 1000.0f;
    for (int i = 0; i < 60 * 12; i++) {
        const float before = game.plane.pos.x;
        tick(&game, BUTTON_LEFT, 1);
        least = fminf(least, game.plane.pos.x - before);
    }
    CHECK(least > 0.0f);
    CHECK_NEAR(game.plane.pos.x - game.camera.x, PLANE_EDGE_MARGIN, 0.01f);    /* at the left edge of the screen */
    const float slow = flow(&game, BUTTON_LEFT, 3);
    CHECK_NEAR(slow, PLANE_SLOW_SPEED, 1.0f);
    CHECK(slow > 0.0f && slow < cruise && cruise < fast);
    CHECK(game.plane.pos.x - game.camera.x >= PLANE_EDGE_MARGIN - 0.01f);
    game_free(&game);
}

static void test_doing_nothing_at_all_still_flies_to_the_gate_and_wins(void)
{
    Game game = start();
    int ticks = 0;
    while (!game_stage_cleared(&game) && ticks < 60 * 160) {                  /* cruising speed carries it through the whole sky */
        tick(&game, 0u, 1);
        ticks++;
    }
    CHECK(game_stage_cleared(&game));
    CHECK(ticks > 60 * 100);                                                  /* (it is a flight of a couple of minutes, not a dash) */
    game_free(&game);
}

static void test_the_walking_buttons_do_nothing_in_the_sky_and_no_snow_is_thrown(void)
{
    Game game = start();
    tick(&game, BUTTON_JUMP | BUTTON_PUNCH | BUTTON_SNOW | BUTTON_FIRE | BUTTON_CONFIRM, 120);
    int flying_snow = 0;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        flying_snow += game.projectiles.items[i].state != PROJECTILE_INACTIVE;
    }
    CHECK(flying_snow == 0);
    CHECK(game.money == 0 && !game_stage_cleared(&game) && game.deaths == 0 && !game_player_down(&game));
    CHECK(game.plane.cmd_x == 0 && game.plane.cmd_y == 0);
    game_free(&game);
}

static void test_it_never_leaves_the_sky(void)
{
    Game game = start();
    tick(&game, BUTTON_LEFT | BUTTON_UP, 60 * 30);
    CHECK(game.plane.pos.x >= PLANE_EDGE_MARGIN - 0.001f && game.plane.pos.y >= PLANE_MIN_Y - 0.001f);
    tick(&game, BUTTON_DOWN, 60 * 6);
    CHECK(game.plane.pos.y <= PLANE_MAX_Y + 0.001f);
    game_free(&game);
}

static void test_flying_through_the_gate_wins_and_the_plane_flies_on_out_of_the_sky(void)
{
    Game game = start();
    const float gate = game_goal_x(&game);
    game.plane.pos.x = gate - 30.0f;
    game.plane.scroll = game.plane.pos.x - 150.0f;
    tick(&game, BUTTON_RIGHT, 60);
    CHECK(game_stage_cleared(&game));
    CHECK(game.clear_ticks > 0);
    const float world_w = (float)(game.map.cols * TILE_SIZE);
    /* Hands off the stick: holding left changes nothing, the plane roars on forward until it is clear of the sky. */
    tick(&game, BUTTON_LEFT | BUTTON_DOWN, 60 * 2);
    CHECK(game.plane.pos.x > gate + 150.0f);
    CHECK(game.plane.pos.x <= world_w + PLANE_EXIT_MARGIN + 0.001f);
    CHECK(game.plane.pos.x - game.camera.x > (float)VIEW_W - 60.0f || game.plane.pos.x > world_w);
    while (!game_stage_over(&game)) {
        tick(&game, 0u, 1);
    }
    CHECK(game_stage_over(&game));
    game_free(&game);
}

static void test_holding_forward_always_reaches_the_gate_in_time(void)
{
    for (int step = 0; step <= 2; step++) {
        for (uint32_t seed = 1; seed <= 6; seed++) {
            Game game;
            const LevelParams params = level_params_for_theme(LEVEL_THEME_SKY, 0.5f * (float)step);
            CHECK(game_init(&game, VIEW_W, seed, &params));
            const int limit = (int)((float)(SKY_LENGTH_COLS * TILE_SIZE) / PLANE_FORWARD_SPEED * 1.3f) * TICKS_PER_SECOND;
            int ticks = 0;
            while (!game_stage_cleared(&game) && ticks < limit) {
                tick(&game, BUTTON_RIGHT, 1);
                ticks++;
            }
            CHECK(game.clear_ticks > 0);
            CHECK(ticks < limit);
            game_free(&game);
        }
    }
}

void test_sky(void)
{
    test_aurora_ridge_comes_right_after_the_lake_and_blizzard_pass_later();
    test_a_sky_level_is_open_air_as_wide_as_the_sky_with_a_gate_at_its_end();
    test_the_game_starts_flying_with_bernie_in_the_cockpit();
    test_bernies_head_follows_the_neck_through_every_tilt();
    test_the_scene_flows_by_at_the_planes_speed_and_it_never_flies_backwards();
    test_doing_nothing_at_all_still_flies_to_the_gate_and_wins();
    test_the_walking_buttons_do_nothing_in_the_sky_and_no_snow_is_thrown();
    test_it_never_leaves_the_sky();
    test_flying_through_the_gate_wins_and_the_plane_flies_on_out_of_the_sky();
    test_holding_forward_always_reaches_the_gate_in_time();
}
