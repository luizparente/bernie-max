/*
 * test_takeoff.c - The end of Glimmer Lake (world/game_takeoff.h, housewalk.h): touching the plane, he hops in, it runs along the ice, lifts off and
 * climbs, and the same flight goes on into Aurora Ridge through the game's one dithered fade, nothing but his money lost on the way.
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
#include "world/game_takeoff.h"
#include "world/housewalk.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/plane.h"
#include "world/stage.h"

#define VIEW_W 480

static const Stage *stage_named(const char *key)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, key));
}

/* One tick as main.c plays it. */
static void tick(Game *game, HouseWalk *walk, Input *input)
{
    input_update(input, 0);
    (void)housewalk_update(walk, game, input);
    if (!housewalk_frozen(walk)) {
        game_update(game, input);
    }
}

/* A game of `key` with Bernie just touching its goal: the next tick wins the stage. */
static void at_the_goal(Game *game, const char *key)
{
    CHECK(game_init_stage(game, VIEW_W, stage_named(key), 5u));
    game_place_player(game, (Vec2){ game_goal_x(game) + 1.0f, (float)(game->goal_row * TILE_SIZE) }, FACING_RIGHT);
}

static int ticks_of(float seconds)
{
    return (int)lroundf(seconds * (float)TICKS_PER_SECOND);
}

static void test_the_timing_leaves_room_for_the_fade_before_the_stage_would_end(void)
{
    CHECK(TAKEOFF_BOARD_SECONDS < TAKEOFF_LEAVE_SECONDS);
    CHECK(TAKEOFF_LIFT_SECONDS + TAKEOFF_BOARD_SECONDS < TAKEOFF_LEAVE_SECONDS);                       /* it is in the air before it goes */
    CHECK(TAKEOFF_LEAVE_SECONDS < STAGE_CLEAR_SECONDS - STAGE_CLEAR_FADE_SECONDS);                      /* before the plain fade would begin... */
    CHECK(TAKEOFF_LEAVE_SECONDS + HOUSEWALK_FADE_SECONDS < STAGE_CLEAR_SECONDS);                        /* ...and the swap before the stage would end */
    CHECK(TAKEOFF_NOSE_STEPS <= PLANE_PITCH_STEPS);
}

static void test_only_the_lake_has_a_plane_that_takes_him_away(void)
{
    const char *const keys[] = { "frozen-forest", "ember-caverns", "aurora-ridge" };
    for (int i = 0; i < 3; i++) {
        Game game;
        at_the_goal(&game, keys[i]);
        Input input = { 0, 0, 0 };
        for (int t = 0; t < 4; t++) {
            game_update(&game, &input);
        }
        CHECK(game_stage_cleared(&game) || game_flying(&game));
        CHECK(!game_taking_off(&game) && !game_takeoff_aboard(&game) && !game_takeoff_ready(&game));
        const Plane plane = game.plane;
        const Vec2 body = game.player.body.pos;
        game_update_takeoff(&game);                                     /* (not the lake's: it changes nothing) */
        CHECK(game.plane.pos.x == plane.pos.x && game.plane.pos.y == plane.pos.y && game.plane.age == plane.age);
        CHECK(game.player.body.pos.x == body.x && game.player.body.pos.y == body.y);
        game_free(&game);
    }
    /* the lake, before and after the finish; and nothing to ask of nothing */
    Game game;
    at_the_goal(&game, "glimmer-lake");
    CHECK(!game_taking_off(&game));
    Input input = { 0, 0, 0 };
    game_update(&game, &input);
    CHECK(game_stage_cleared(&game) && game_taking_off(&game) && !game_takeoff_aboard(&game) && !game_takeoff_ready(&game));
    CHECK(game_taking_off(&game) && game.clear_ticks == 1);
    game_free(&game);
    CHECK(!game_taking_off(NULL) && !game_takeoff_aboard(NULL) && !game_takeoff_ready(NULL));
}

static void test_he_hops_into_the_cockpit_and_the_plane_runs_lifts_off_and_climbs(void)
{
    Game game;
    at_the_goal(&game, "glimmer-lake");
    HouseWalk walk;
    housewalk_init(&walk, 1u);
    Input input = { 0, 0, 0 };
    tick(&game, &walk, &input);                                         /* the finish */
    const Vec2 parked = plane_parked_middle(game.goal_col, game.goal_row);
    const Vec2 from = game.clear_pos;
    CHECK(from.x > 0.0f && game_taking_off(&game));

    /* Climbing in: the plane stands, he goes over an arc and is not on the ground */
    float highest = from.y;
    const int board = ticks_of(TAKEOFF_BOARD_SECONDS);
    for (int t = 1; t < board - 1; t++) {
        tick(&game, &walk, &input);
        CHECK(!game_takeoff_aboard(&game) && !game.player.on_ground);
        CHECK_NEAR(game.plane.pos.x, parked.x, 0.001);                    /* (standing, its propeller running) */
        CHECK_NEAR(game.plane.pos.y, parked.y, 0.001);
        highest = fminf(highest, game.player.body.pos.y);
    }
    CHECK(highest < from.y - TAKEOFF_HOP_PX / 2.0f);                    /* he went UP before he came down into it */

    /* Aboard: the plane is the moving one, his head at its neck, wherever it goes */
    float last_x = parked.x;
    bool lifted = false;
    int ready_at = -1;
    for (int t = board; t < ticks_of(TAKEOFF_LEAVE_SECONDS) + 2; t++) {
        tick(&game, &walk, &input);
        if (t >= board + 2) {
            CHECK(game_takeoff_aboard(&game));
        }
        if (game_takeoff_aboard(&game)) {
            CHECK(game.plane.pos.x >= last_x);
            last_x = game.plane.pos.x;
            Game seated = game;
            game_flight_seat_player(&seated);
            CHECK_NEAR(game.player.body.pos.x, seated.player.body.pos.x, 0.001);       /* in the seat of the flying stage */
            CHECK_NEAR(game.player.body.pos.y, seated.player.body.pos.y, 0.001);
            CHECK(game.plane.pos.x > game.camera.x && game.plane.pos.x < game.camera.x + (float)VIEW_W);   /* the camera has not lost it */
            if (game.plane.pos.y < parked.y - 1.0f) {
                lifted = true;
            } else {
                CHECK_NEAR(game.plane.pos.y, parked.y, 1.0);           /* on the ice until the wheels leave it */
            }
        }
        if (ready_at < 0 && game_takeoff_ready(&game)) {
            ready_at = t;
        }
    }
    CHECK(lifted && game.plane.pos.x > parked.x + 60.0f);
    CHECK(plane_pitch_step(&game.plane) == TAKEOFF_NOSE_STEPS);        /* the nose is up */
    CHECK(plane_throttle(&game.plane) > 0.99f);                         /* full throttle: the engine of the flying stage sounds so */
    CHECK(ready_at >= ticks_of(TAKEOFF_LEAVE_SECONDS) - 1 && ready_at <= ticks_of(TAKEOFF_LEAVE_SECONDS) + 1);
    game_free(&game);
}

static void test_the_lake_ends_in_a_runway_of_open_ice_longer_than_the_run(void)
{
    const float run = 0.5f * TAKEOFF_ROLL_ACCEL * (TAKEOFF_LEAVE_SECONDS - TAKEOFF_BOARD_SECONDS) * (TAKEOFF_LEAVE_SECONDS - TAKEOFF_BOARD_SECONDS);
    for (int step = 0; step <= 2; step++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, 0.5f * (float)step);
        for (uint32_t seed = 1; seed <= 10; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed));
            CHECK(level.map.cols - level.goal_col == 6 + LAKE_RUNWAY_COLS);
            const Vec2 parked = plane_parked_middle(level.goal_col, level.goal_row);
            const float end = (float)(level.map.cols * TILE_SIZE);
            CHECK(parked.x + run + 48.0f < end);                         /* the nose is still inside the world where it takes off from */
            for (int col = level.goal_col - 2; col < level.map.cols; col++) {
                CHECK(tilemap_is_solid(&level.map, col, level.goal_row));         /* ice all the way... */
                for (int row = level.goal_row - 6; row < level.goal_row; row++) {
                    CHECK(!tilemap_is_solid(&level.map, col, row));               /* ...and the sky over it open */
                }
            }
            level_free(&level);
        }
    }
}

static void test_with_nobody_to_take_him_on_the_stage_ends_as_every_stage_does(void)
{
    Game game;
    at_the_goal(&game, "glimmer-lake");
    Input input = { 0, 0, 0 };
    int ticks = 0;
    while (!game_stage_over(&game) && ticks < 10 * TICKS_PER_SECOND) {
        game_update(&game, &input);
        ticks++;
    }
    CHECK(game_stage_over(&game) && game.stage == stage_named("glimmer-lake"));
    CHECK(ticks >= ticks_of(STAGE_CLEAR_SECONDS) - 1 && ticks <= ticks_of(STAGE_CLEAR_SECONDS) + 1);
    game_free(&game);
}

static void test_the_same_flight_goes_on_into_the_sky_through_the_one_fade(void)
{
    Game game;
    at_the_goal(&game, "glimmer-lake");
    game.money = 7;
    HouseWalk walk;
    housewalk_init(&walk, 3u);
    Input input = { 0, 0, 0 };
    float flown_in_the_dark = 0.0f;
    float x_when_dark = 0.0f;
    int swapped_at = -1;
    for (int t = 0; t < 6 * TICKS_PER_SECOND && swapped_at < 0; t++) {
        const bool dark = housewalk_darkness(&walk) > 0.0f && game.stage == stage_named("glimmer-lake");
        if (dark && x_when_dark == 0.0f) {
            x_when_dark = game.plane.pos.x;
            CHECK(walk.by_air && !housewalk_frozen(&walk) && game_takeoff_aboard(&game));      /* the plane flies on into the dark */
        }
        if (dark) {
            flown_in_the_dark = game.plane.pos.x - x_when_dark;
        }
        tick(&game, &walk, &input);
        if (game.stage == stage_named("aurora-ridge")) {
            swapped_at = t;
        }
    }
    CHECK(swapped_at >= ticks_of(TAKEOFF_LEAVE_SECONDS));
    CHECK(swapped_at <= ticks_of(TAKEOFF_LEAVE_SECONDS + HOUSEWALK_FADE_SECONDS) + 2);
    CHECK(flown_in_the_dark > 0.0f);                                    /* it did not stop for the fade */

    /* The sky: the flying stage, from its start, with his money; the screen coming up out of the dark */
    CHECK(game_flying(&game) && game.single_stage && !game_stage_cleared(&game) && !game_taking_off(&game));
    CHECK(game.money == 7 && game.room_entries == 1);
    CHECK(game.plane.scroll < 5.0f);                                    /* (its first tick or two of flying) */
    CHECK(housewalk_darkness(&walk) > 0.9f && walk.phase == HOUSEWALK_PHASE_IN);
    for (int t = 0; t < ticks_of(HOUSEWALK_FADE_SECONDS) + 2; t++) {
        tick(&game, &walk, &input);
    }
    CHECK(housewalk_darkness(&walk) == 0.0f && walk.phase == HOUSEWALK_PHASE_WALK);
    CHECK(game_flying(&game) && !game_stage_cleared(&game));            /* he flies: the stage is not over, nor does anything lead on from its start */
    game_free(&game);
}

static void test_a_stage_with_no_plane_to_take_him_goes_nowhere_with_a_walk_too(void)
{
    Game game;
    at_the_goal(&game, "ember-caverns");
    HouseWalk walk;
    housewalk_init(&walk, 3u);
    Input input = { 0, 0, 0 };
    for (int t = 0; t < 3 * TICKS_PER_SECOND; t++) {
        tick(&game, &walk, &input);
        CHECK(housewalk_darkness(&walk) == 0.0f);
    }
    CHECK(game_stage_over(&game) && game.stage == stage_named("ember-caverns"));
    game_free(&game);
}

void test_takeoff(void)
{
    test_the_timing_leaves_room_for_the_fade_before_the_stage_would_end();
    test_only_the_lake_has_a_plane_that_takes_him_away();
    test_he_hops_into_the_cockpit_and_the_plane_runs_lifts_off_and_climbs();
    test_the_lake_ends_in_a_runway_of_open_ice_longer_than_the_run();
    test_with_nobody_to_take_him_on_the_stage_ends_as_every_stage_does();
    test_the_same_flight_goes_on_into_the_sky_through_the_one_fade();
    test_a_stage_with_no_plane_to_take_him_goes_nowhere_with_a_walk_too();
}
