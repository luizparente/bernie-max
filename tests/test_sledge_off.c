/*
 * test_sledge_off.c - The end of the Icebound Wreck (world/game_sledge_off.h, sound/sfx_sledge_off.h): crossing the pole, Bernie and Claire hop onto the sledge that waits
 * past it, it is shoved off and runs to the right out of the screen, and the finish lasts long enough for that before the fade into Glacier Slide.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "sound/sfx.h"
#include "test.h"
#include "world/game.h"
#include "world/game_claire.h"
#include "world/game_sledge_off.h"
#include "world/game_stage_clear.h"
#include "world/stage.h"

#define VIEW_W 480

static const Stage *stage_named(const char *key)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, key));
}

static int ticks_of(float seconds)
{
    return (int)lroundf(seconds * (float)TICKS_PER_SECOND);
}

/* A game of `key` with Bernie just touching its pole (and Claire beside him if `claire`): the next tick wins the stage. */
static void at_the_goal(Game *game, const char *key, bool claire)
{
    CHECK(game_init_stage(game, VIEW_W, stage_named(key), 5u));
    game_place_player(game, (Vec2){ game_goal_x(game) + 1.0f, (float)(game->goal_row * TILE_SIZE) - 22.0f }, FACING_RIGHT);
    if (claire) {
        game_bring_claire(game);
    }
}

static void test_the_timing_leaves_room_for_the_ride_and_the_fade(void)
{
    CHECK(SLEDGE_OFF_BOARD_SECONDS + SLEDGE_OFF_SHOVE_SECONDS < SLEDGE_OFF_SECONDS - STAGE_CLEAR_FADE_SECONDS);   /* it is shoved off before the fade begins */
    CHECK(SLEDGE_OFF_CLAIRE_LAG < SLEDGE_OFF_BOARD_SECONDS);
    CHECK(SLEDGE_OFF_SECONDS > STAGE_CLEAR_SECONDS);                                                              /* a ride takes longer than a hop for joy */
}

static void test_only_a_wreck_with_a_pole_ends_with_the_sledge(void)
{
    const char *const keys[] = { "frozen-forest", "glimmer-lake", "blizzard-pass", "abandoned-mine", "glacier-slide" };
    for (int i = 0; i < 5; i++) {
        Game game;
        CHECK(game_init_stage(&game, VIEW_W, stage_named(keys[i]), 5u));
        CHECK(!game_leaves_by_sledge(&game) && !game_sledge_departing(&game) && !game_sledge_off_aboard(&game));
        game.clear_ticks = 40;                                                      /* (even a stage that was won is no ride) */
        CHECK(!game_sledge_departing(&game));
        const Vec2 body = game.player.body.pos;
        game_update_sledge_off(&game);                                              /* (changes nothing) */
        CHECK(game.player.body.pos.x == body.x && game.player.body.pos.y == body.y);
        game_free(&game);
    }
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, stage_named("icebound-wreck"), 5u));
    CHECK(game_leaves_by_sledge(&game) && !game_sledge_departing(&game));          /* the wreck: yes, but only once the pole is crossed */
    game.single_stage = false;                                                      /* the endless run reuses no ride */
    CHECK(!game_leaves_by_sledge(&game));
    game.single_stage = true;
    game.indoors = true;
    CHECK(!game_leaves_by_sledge(&game));
    game_free(&game);
    CHECK(!game_leaves_by_sledge(NULL) && !game_sledge_departing(NULL) && !game_sledge_off_aboard(NULL));
}

static void test_the_finish_is_a_ride_not_hops_for_joy_and_lasts_as_long_as_it_takes(void)
{
    Game game;
    at_the_goal(&game, "icebound-wreck", false);
    Input input = { 0, 0, 0 };
    game_update(&game, &input);
    CHECK(game_sledge_departing(&game) && game_stage_cleared(&game));
    for (int t = 0; t < ticks_of(SLEDGE_OFF_SECONDS) - 2; t++) {
        const Input hands = game_clear_input(&game);
        CHECK(hands.held == 0u && hands.pressed == 0u);                            /* no hop for joy: he has somewhere to be */
        CHECK(!game_stage_over(&game));
        game_update(&game, &input);
    }
    for (int t = 0; t < 6; t++) {
        game_update(&game, &input);
    }
    CHECK(game_stage_over(&game));
    const int fade_from = ticks_of(SLEDGE_OFF_SECONDS) - ticks_of(STAGE_CLEAR_FADE_SECONDS);
    game.clear_ticks = fade_from;
    CHECK(game_stage_fade(&game) == 0.0f);                                          /* the fade is the last of the ride, as the finish's always is */
    game.clear_ticks = fade_from + ticks_of(STAGE_CLEAR_FADE_SECONDS) / 2;
    CHECK(game_stage_fade(&game) > 0.3f && game_stage_fade(&game) < 0.7f);
    game_free(&game);
}

static void test_they_hop_onto_the_seat_together_and_the_sledge_runs_off_the_screen(void)
{
    Game game;
    at_the_goal(&game, "icebound-wreck", true);
    CHECK(game.claire.present);
    Input input = { 0, 0, 0 };
    game_update(&game, &input);                                                     /* the finish */
    const Vec2 parked = game_sledge_off_pos(&game);
    CHECK_NEAR(parked.x, game_goal_x(&game) + SLEDGE_OFF_PARKED_PX, 0.01);
    CHECK_NEAR(parked.y, (float)(game.goal_row * TILE_SIZE) - 1.0f, 0.01);
    CHECK(game_sledge_off_speed(&game) == 0.0f);
    CHECK(game.clear_pos.x > 0.0f && game.clear_claire_pos.x > 0.0f);

    float bernie_high = game.clear_pos.y;
    float claire_high = game.clear_claire_pos.y;
    const int board = ticks_of(SLEDGE_OFF_BOARD_SECONDS);
    for (int t = 1; t < board - 1; t++) {                                           /* climbing on: both in the air on an arc, sledge standing */
        game_update(&game, &input);
        CHECK(!game_sledge_off_aboard(&game) && !game.player.on_ground && !game.claire.player.on_ground);
        CHECK(game_sledge_off_pos(&game).x == parked.x && game.player.facing == FACING_RIGHT);
        bernie_high = fminf(bernie_high, game.player.body.pos.y);
        claire_high = fminf(claire_high, game.claire.player.body.pos.y);
    }
    CHECK(bernie_high < game.clear_pos.y - SLEDGE_OFF_HOP_PX * 0.5f);              /* he rose over his own start... */
    CHECK(claire_high < game.clear_claire_pos.y - SLEDGE_OFF_HOP_PX * 0.5f);       /* ...and so did she */

    for (int t = 0; t < 4; t++) {
        game_update(&game, &input);
    }
    CHECK(game_sledge_off_aboard(&game));                                           /* both on the seat... */
    CHECK(game.player.on_ground && game.claire.player.on_ground);
    const Vec2 sledge = game_sledge_off_pos(&game);
    CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f, sledge.x + 3.0f, 0.5);
    CHECK_NEAR(game.claire.player.body.pos.x + game.claire.player.body.size.x / 2.0f, sledge.x - 11.0f, 0.5);
    CHECK_NEAR(game.player.body.pos.y + game.player.body.size.y, sledge.y - 6.0f, 0.5);

    float last_x = sledge.x;
    float last_speed = 0.0f;
    int moving = 0;
    while (!game_stage_over(&game)) {                                               /* ...and then it runs, faster and faster, to the right */
        game_update(&game, &input);
        const Vec2 here = game_sledge_off_pos(&game);
        CHECK(here.x >= last_x && game_sledge_off_speed(&game) >= last_speed);
        CHECK_NEAR(game.player.body.pos.x + game.player.body.size.x / 2.0f, here.x + 3.0f, 0.5);     /* they go with it */
        CHECK(game.player.body.vel.x == game_sledge_off_speed(&game));
        moving += here.x > last_x ? 1 : 0;
        last_x = here.x;
        last_speed = game_sledge_off_speed(&game);
    }
    CHECK(moving > ticks_of(1.0f));
    /* The camera went with it and by the time the fade begins the sledge is off the screen, with room to spare. */
    CHECK(last_x - game.camera.x > (float)VIEW_W + 26.0f);
    game_free(&game);
}

static void test_without_claire_he_rides_alone(void)
{
    Game game;
    at_the_goal(&game, "icebound-wreck", false);
    CHECK(!game.claire.present);
    Input input = { 0, 0, 0 };
    const Vec2 her = game.claire.player.body.pos;
    for (int t = 0; t < ticks_of(SLEDGE_OFF_BOARD_SECONDS) + 6; t++) {
        game_update(&game, &input);
    }
    CHECK(game_sledge_off_aboard(&game) && game.player.on_ground);
    CHECK(game.claire.player.body.pos.x == her.x && game.claire.player.body.pos.y == her.y);       /* nobody to move */
    game_free(&game);
}

static int heard(const Sfx *sfx, SoundId sound)
{
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

static void test_the_landing_and_the_shove_are_each_heard_once(void)
{
    Game game;
    at_the_goal(&game, "icebound-wreck", true);
    Sfx sfx;
    sfx_init(&sfx, 3);
    Input input = { 0, 0, 0 };
    int landed = 0;
    int shoved = 0;
    int just_landed = 0;
    int just_shoved = 0;
    for (int t = 0; t < ticks_of(SLEDGE_OFF_SECONDS); t++) {
        game_update(&game, &input);
        sfx_update(&sfx, &game);
        landed += heard(&sfx, SOUND_SLIDE_HOP);
        shoved += heard(&sfx, SOUND_SLIDE_LAUNCH);
        just_landed += game_sledge_off_just_landed(&game) ? 1 : 0;
        just_shoved += game_sledge_off_just_shoved(&game) ? 1 : 0;
    }
    CHECK(just_landed == 1 && just_shoved == 1);
    CHECK(landed == 1 && shoved == 1);
    game_free(&game);
}

void test_sledge_off(void)
{
    test_the_timing_leaves_room_for_the_ride_and_the_fade();
    test_only_a_wreck_with_a_pole_ends_with_the_sledge();
    test_the_finish_is_a_ride_not_hops_for_joy_and_lasts_as_long_as_it_takes();
    test_they_hop_onto_the_seat_together_and_the_sledge_runs_off_the_screen();
    test_without_claire_he_rides_alone();
    test_the_landing_and_the_shove_are_each_heard_once();
}
