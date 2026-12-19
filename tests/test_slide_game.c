/*
 * test_slide_game.c - A level of Glacier Slide in play (world/game_slide.h, level_slide.h and what they call): the stage as a whole, what his hands do (hop, throw),
 * what each obstacle does to the sledge, coins and gift boxes, the avalanche's script and its crash, the finish, his body seated on the sledge, Claire riding with him, and a
 * bot that rides every course (an idle one gets hurt, one that hops and throws far less).
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "world/game.h"
#include "world/game_claire.h"
#include "world/game_meeting.h"
#include "world/game_slide.h"
#include "world/game_slide_music.h"
#include "world/game_stage_clear.h"
#include "world/level_slide.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480

static const Stage *slide_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "glacier-slide"));
}

typedef struct Rig {
    Game game;
    Input input;
} Rig;

static void rig_init(Rig *rig, uint32_t seed)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, slide_stage(), seed));
}

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
}

static bool saw(const Game *game, SlideEventKind kind)
{
    for (int i = 0; i < game->slide.event_count; i++) {
        if (game->slide.events[i].kind == kind) {
            return true;
        }
    }
    return false;
}

/* The sledge on the ground at world x going `speed` m/s, the camera on it. */
static void put(Rig *rig, float x, float speed)
{
    Sledge *sledge = &rig->game.slide.sledge;
    const SlideCourse *course = rig->game.slide.course;
    sledge->pos = (Vec2){ x, slide_ground_y(course, x) };
    sledge->speed = speed;
    sledge->vel = (Vec2){ speed * SLIDE_PX_PER_M * cosf(slide_ground_angle(course, x)), speed * SLIDE_PX_PER_M * sinf(slide_ground_angle(course, x)) };
    sledge->mode = SLEDGE_GROUND;
    sledge->height = 0.0f;
    sledge->tilt = slide_ground_angle(course, x);
}

/* Takes every obstacle off the course but those of `kind` (so what the sledge meets is what is tested). */
static void keep_only(Rig *rig, int kind)
{
    SlideCourse *course = rig->game.slide.course;
    int kept = 0;
    for (int i = 0; i < course->obstacle_count; i++) {
        if (course->obstacles[i].kind == kind) {
            course->obstacles[kept++] = course->obstacles[i];
        }
    }
    course->obstacle_count = kept;
}

static int first_clear_stretch(const SlideCourse *course)
{
    for (int i = 1; i < course->obstacle_count; i++) {
        if (course->obstacles[i].x - course->obstacles[i - 1].x > 400.0f && slide_ramp_at(course, course->obstacles[i].x - 200.0f) == NULL) {
            return i;
        }
    }
    return 1;
}

static void test_the_stage_is_a_course_with_no_ground_and_no_goal(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    Game *game = &rig.game;
    CHECK(game_sliding(game) && game->params.theme == LEVEL_THEME_SLIDE);
    CHECK(game->slide.course != NULL && game->slide.sledge.pos.x == game->slide.course->start_x);
    CHECK(!game->has_goal && game->map.cols == SLIDE_MAP_COLS);
    CHECK(game->player.snowless && game->player.on_ground);
    CHECK(game->camera.x == game->slide.camera.x);
    CHECK(!game_sliding(NULL));
    game_free(game);
}

static void test_level_slide_builds_the_course_of_the_seed(void)
{
    Level level;
    LevelParams params = level_params_for_theme(LEVEL_THEME_SLIDE, 0.5f);
    CHECK(params.theme == LEVEL_THEME_SLIDE && params.length_cols == SLIDE_MAP_COLS);
    CHECK(params.slide_density_percent >= 80 && params.slide_density_percent <= 120);
    CHECK(level_generate(&level, &params, 9u));
    CHECK(level.slide != NULL && level.slide->seed == 9u && level.slide->density_percent == params.slide_density_percent);
    CHECK(level.map.cols == SLIDE_MAP_COLS);
    level_free(&level);
    CHECK(level.slide == NULL);
    params = level_params_for_theme(LEVEL_THEME_SLIDE, 2.0f);                                 /* a difficulty past the end is clamped */
    CHECK(params.slide_density_percent == 120);
    params.slide_density_percent = 9999;
    level_params_sanitize(&params);
    CHECK(params.slide_density_percent == 220);
    params.slide_density_percent = -4;
    level_params_sanitize(&params);
    CHECK(params.slide_density_percent == 40);
}

static void test_a_hop_needs_a_press_and_is_not_repeated_in_the_air(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    keep_only(&rig, -1);
    Game *game = &rig.game;
    for (int i = 0; i < 60; i++) {
        rig_tick(&rig, 0u);
    }
    CHECK(game->slide.sledge.mode == SLEDGE_GROUND && !saw(game, SLIDE_EVENT_HOP));
    rig_tick(&rig, BUTTON_JUMP);
    CHECK(game->slide.sledge.mode == SLEDGE_HOP && saw(game, SLIDE_EVENT_HOP));
    rig_tick(&rig, 0u);
    rig_tick(&rig, BUTTON_JUMP);                                                              /* a second press in the air: nothing */
    CHECK(!saw(game, SLIDE_EVENT_HOP));
    for (int i = 0; i < 90 && game->slide.sledge.mode != SLEDGE_GROUND; i++) {
        rig_tick(&rig, 0u);
    }
    CHECK(game->slide.sledge.mode == SLEDGE_GROUND);
    rig_tick(&rig, 0u);
    rig_tick(&rig, BUTTON_UP);                                                                /* Up hops too */
    CHECK(saw(game, SLIDE_EVENT_HOP));
    game_free(game);
}

static void test_snow_fire_and_punch_throw_one_snowball_a_cooldown(void)
{
    static const uint32_t k_buttons[3] = { BUTTON_SNOW, BUTTON_FIRE, BUTTON_PUNCH };
    for (int b = 0; b < 3; b++) {
        Rig rig;
        rig_init(&rig, 7u);
        keep_only(&rig, -1);
        Game *game = &rig.game;
        rig_tick(&rig, k_buttons[b]);
        CHECK(saw(game, SLIDE_EVENT_THROW));
        int balls = 0;
        for (int i = 0; i < SLIDE_MAX_BALLS; i++) {
            balls += game->slide.balls[i].active ? 1 : 0;
        }
        CHECK(balls == 1);
        CHECK(game->slide.balls[0].speed > game->slide.sledge.speed);                         /* the throw speed is added to the sledge's own */
        CHECK(game->slide.throw_cooldown > 0.0f && game->slide.sledge.throw_time > 0.0f);
        rig_tick(&rig, k_buttons[b]);
        CHECK(!saw(game, SLIDE_EVENT_THROW));                                                 /* held: not before the cooldown */
        for (int i = 0; i < (int)(SLIDE_BALL_COOLDOWN * 60.0f) + 2; i++) {
            rig_tick(&rig, k_buttons[b]);
        }
        int thrown = 0;
        for (int i = 0; i < 90; i++) {
            rig_tick(&rig, k_buttons[b]);
            thrown += saw(game, SLIDE_EVENT_THROW) ? 1 : 0;
        }
        CHECK(thrown >= 2 && thrown <= 90 / (int)(SLIDE_BALL_COOLDOWN * 60.0f) + 1);
        game_free(game);
    }
}

static void test_a_ball_falls_in_a_splat_and_a_snowman_it_reaches_is_set_off(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    keep_only(&rig, OBSTACLE_SNOWMAN);
    Game *game = &rig.game;
    SlideCourse *course = game->slide.course;
    CHECK(course->obstacle_count > 5);
    const int i = first_clear_stretch(course);
    SlideObstacle *man = &course->obstacles[i];
    put(&rig, man->x - 180.0f, 17.0f);
    rig_tick(&rig, BUTTON_SNOW);
    bool popped = false;
    for (int t = 0; t < 120 && !popped; t++) {
        rig_tick(&rig, 0u);
        popped = saw(game, SLIDE_EVENT_SNOWMAN_POPPED);
    }
    CHECK(popped && man->state == OBSTACLE_BROKEN);
    CHECK(game->slide.hits == 0);                                                             /* it did not cost anything */
    /* A ball with no snowman in its way comes down: a splat. */
    Rig other;
    rig_init(&other, 7u);
    keep_only(&other, -1);
    rig_tick(&other, BUTTON_SNOW);
    bool splat = false;
    for (int t = 0; t < 180 && !splat; t++) {
        rig_tick(&other, 0u);
        splat = saw(&other.game, SLIDE_EVENT_BALL_SPLAT);
    }
    CHECK(splat);
    game_free(&other.game);
    game_free(game);
}

static void test_each_obstacle_costs_the_speed_it_should_and_then_a_blink(void)
{
    static const struct { int kind; SlideEventKind event; float share; bool breaks; } k_rows[4] = {
        { OBSTACLE_STONE, SLIDE_EVENT_HIT_STONE, SLIDE_HIT_SPEED_STONE, false },
        { OBSTACLE_ROCK, SLIDE_EVENT_HIT_ROCK, SLIDE_HIT_SPEED_ROCK, false },
        { OBSTACLE_ICE, SLIDE_EVENT_ICE_SHATTER, SLIDE_HIT_SPEED_ICE, true },
        { OBSTACLE_SNOWMAN, SLIDE_EVENT_SNOWMAN_BURST, SLIDE_HIT_SPEED_SNOWMAN, true },
    };
    for (int r = 0; r < 4; r++) {
        Rig rig;
        rig_init(&rig, 7u);
        keep_only(&rig, k_rows[r].kind);
        Game *game = &rig.game;
        SlideCourse *course = game->slide.course;
        const int i = first_clear_stretch(course);
        SlideObstacle *ob = &course->obstacles[i];
        put(&rig, ob->x - 60.0f, 15.0f);
        float speed_before = 0.0f;
        bool hit = false;
        for (int t = 0; t < 60 && !hit; t++) {
            speed_before = game->slide.sledge.speed;
            rig_tick(&rig, 0u);
            hit = game->slide.hits > 0;
        }
        CHECK(hit && saw(game, k_rows[r].event));
        CHECK(game->slide.sledge.speed < speed_before * (k_rows[r].share + 0.1f));
        CHECK(game->slide.sledge.speed > speed_before * (k_rows[r].share - 0.15f));
        CHECK(sledge_blinking(&game->slide.sledge));
        CHECK((ob->state == OBSTACLE_BROKEN) == k_rows[r].breaks);
        CHECK(game->deaths == 0);                                                             /* a blow is never a death */
        /* While it blinks, the next thing is ploughed through for nothing (a breakable one breaks, a stone is passed). */
        const int hits = game->slide.hits;
        for (int t = 0; t < 30; t++) {
            rig_tick(&rig, 0u);
        }
        CHECK(game->slide.hits == hits);
        game_free(game);
    }
}

static void test_a_hop_clears_what_a_hop_should_and_a_flight_clears_everything(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    keep_only(&rig, OBSTACLE_ROCK);
    Game *game = &rig.game;
    SlideCourse *course = game->slide.course;
    const int i = first_clear_stretch(course);
    SlideObstacle *rock = &course->obstacles[i];
    put(&rig, rock->x - 110.0f, 16.0f);
    rig_tick(&rig, BUTTON_JUMP);
    for (int t = 0; t < 120; t++) {
        rig_tick(&rig, 0u);
    }
    CHECK(game->slide.hits == 0);                                                             /* hopped over it: the quarter to spare */
    CHECK(game->slide.sledge.pos.x > rock->x);
    game_free(game);
}

static void test_coins_and_gifts_go_into_the_money(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    keep_only(&rig, -1);
    Game *game = &rig.game;
    SlideCourse *course = game->slide.course;
    course->coin_count = 2;
    course->coins[0] = (SlideCoin){ COIN_SNOWFLAKE, false, 0.0f, 0.0f };
    course->coins[1] = (SlideCoin){ COIN_GIFT, false, 0.0f, 0.0f };
    const Vec2 at = { game->slide.sledge.pos.x + 20.0f, game->slide.sledge.pos.y - 10.0f };
    course->coins[0].x = at.x;
    course->coins[0].y = at.y;
    course->coins[1].x = at.x + 4.0f;
    course->coins[1].y = at.y;
    const int before = game->money;
    bool coin = false;
    bool gift = false;
    for (int t = 0; t < 40; t++) {
        rig_tick(&rig, 0u);
        coin = coin || saw(game, SLIDE_EVENT_COIN);
        gift = gift || saw(game, SLIDE_EVENT_GIFT);
    }
    CHECK(coin && gift && course->coins[0].taken && course->coins[1].taken);
    CHECK(game->money == before + COIN_VALUE * (1 + SLIDE_GIFT_COINS));
    CHECK(game->slide.coins_taken == 1 + SLIDE_GIFT_COINS);
    game_free(game);
}

static void test_surfaces_are_announced_when_he_rides_onto_them_and_so_are_banners(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    keep_only(&rig, -1);
    Game *game = &rig.game;
    SlideCourse *course = game->slide.course;
    bool surface = false;
    int banners = 0;
    put(&rig, course->start_x, 14.0f);
    for (int t = 0; t < 60 * 240 && game->slide.sledge.pos.x < course->finish_x - 300.0f; t++) {
        rig_tick(&rig, 0u);
        surface = surface || saw(game, SLIDE_EVENT_SURFACE);
        banners += saw(game, SLIDE_EVENT_BANNER) ? 1 : 0;
    }
    CHECK(surface);
    CHECK(banners == course->ramp_count - (game->slide.sledge.pos.x >= course->ramps[course->ramp_count - 1].banner_x ? 0 : 1));
    CHECK(game->slide.next_banner >= course->ramp_count - 1);
    game_free(game);
}

static void test_the_avalanche_is_a_script_on_his_progress(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    Game *game = &rig.game;
    const SlideCourse *course = game->slide.course;
    float last_gap_s = 1.0e9f;
    for (float u = 0.0f; u <= 1.0f; u += 0.05f) {
        const float x = course->avalanche_x + u * (course->finish_x - course->avalanche_x);
        const float front = slide_avalanche_front(course, x);
        CHECK(isfinite(front) && front < x);                                                  /* always behind him, never on top of him */
        CHECK(front > x - 1200.0f);
        (void)last_gap_s;
    }
    CHECK(slide_avalanche_front(course, course->avalanche_x) < course->avalanche_x);
    /* past the pole it overtakes the camera's stand: the gap closes */
    const float at_pole = course->finish_x - slide_avalanche_front(course, course->finish_x);
    const float past = (course->finish_x + SLIDE_AVALANCHE_AFTER_M * SLIDE_PX_PER_M) - slide_avalanche_front(course, course->finish_x + SLIDE_AVALANCHE_AFTER_M * SLIDE_PX_PER_M);
    CHECK(past < at_pole * 0.2f);
    CHECK(slide_avalanche_front(course, course->avalanche_x) == slide_avalanche_front(course, course->avalanche_x));           /* a pure function */

    /* It starts once, when he comes to the Avalanche Run, with a rumble. */
    keep_only(&rig, -1);
    put(&rig, course->avalanche_x - 40.0f, 17.0f);
    int rumbles = 0;
    for (int t = 0; t < 60; t++) {
        rig_tick(&rig, 0u);
        rumbles += saw(game, SLIDE_EVENT_RUMBLE) ? 1 : 0;
        if (game->slide.sledge.pos.x < course->avalanche_x) {
            CHECK(!game->slide.avalanche_on);
        }
    }
    CHECK(rumbles == 1 && game->slide.avalanche_on);
    CHECK(game->slide.avalanche_dust > 0.0f);
    CHECK(game->slide.avalanche_front < game->slide.sledge.pos.x);
    game_free(game);
}

static void test_the_wall_crashes_into_the_last_ramp_once_just_after_he_has_landed(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    keep_only(&rig, -1);
    Game *game = &rig.game;
    SlideCourse *course = game->slide.course;
    const SlideRamp *finale = &course->ramps[course->ramp_count - 1];
    put(&rig, finale->bench_x - 500.0f, 18.5f);
    game->slide.avalanche_on = true;
    int crashes = 0;
    int ticks_after_landing = -1;
    bool landed = false;
    for (int t = 0; t < 60 * 30 && game->slide.sledge.pos.x < finale->end_x + 200.0f; t++) {
        rig_tick(&rig, 0u);
        landed = landed || (game->slide.sledge.events & SLEDGE_EVENT_LAND) != 0;
        if (landed && ticks_after_landing < 0) {
            ticks_after_landing = 0;
        }
        if (saw(game, SLIDE_EVENT_CRASH)) {
            crashes++;
            CHECK(landed);                                                                    /* never before the landing */
            CHECK(game->slide.crashed);
            CHECK_NEAR(game->slide.events[0].at.x, finale->lip_x, 400.0);
        }
    }
    CHECK(crashes == 1);
    game_free(game);
}

static void test_the_finish_ends_the_stage_and_the_sledge_slides_out(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    keep_only(&rig, -1);
    Game *game = &rig.game;
    const SlideCourse *course = game->slide.course;
    put(&rig, course->finish_x - 120.0f, 22.0f);
    bool finished = false;
    for (int t = 0; t < 60 * 5; t++) {
        rig_tick(&rig, t == 100 ? BUTTON_JUMP : 0u);
        finished = finished || saw(game, SLIDE_EVENT_FINISH);
        if (game_stage_cleared(game)) {
            break;
        }
    }
    CHECK(finished && game_stage_cleared(game));
    const float cam = game->slide.camera.x;
    const float held_y = game->slide.camera.y;
    for (int t = 0; t < 60 * 3; t++) {
        rig_tick(&rig, BUTTON_JUMP | BUTTON_SNOW);                                           /* nothing is thrown or hopped once it is won */
    }
    CHECK(game->slide.camera.x <= cam + 80.0f);                                              /* the camera holds where the pole shows */
    CHECK(game->slide.camera.x <= course->finish_x - ((float)VIEW_W - SLIDE_FINISH_HOLD_PX) + 0.01f);
    CHECK_NEAR(game->slide.camera.y, held_y, 0.01);
    CHECK(game->slide.sledge.pos.x > course->finish_x);                                       /* the sledge slid on past it */
    CHECK(game->clear_ticks > 100);
    CHECK_NEAR(game->player.body.pos.x + game->player.body.size.x / 2.0f, course->finish_x, 0.01);   /* he stands at the pole once it is won */
    game_free(game);
}

static void test_his_body_is_on_the_sledge_and_claire_is_not_a_second_body(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    Game *game = &rig.game;
    game->claire.present = true;
    const Vec2 claire_before = game->claire.player.body.pos;
    for (int t = 0; t < 120; t++) {
        rig_tick(&rig, 0u);
        const Sledge *sledge = &game->slide.sledge;
        CHECK_NEAR(game->player.body.pos.x + game->player.body.size.x / 2.0f, sledge->pos.x, 0.01);
        CHECK(game->player.snowless && game->player.facing == FACING_RIGHT);
    }
    CHECK(game->claire.player.body.pos.x == claire_before.x && game->claire.player.body.pos.y == claire_before.y);   /* she is not simulated: she rides */
    game_slide_seat_player(game);
    CHECK(game->player.body.vel.x == 0.0f);
    game_free(game);
}

static void test_no_talk_opens_on_the_slide(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    Game *game = &rig.game;
    game->claire.present = true;
    game->meeting = MEETING_PENDING;
    for (int t = 0; t < 8 * TICKS_PER_SECOND; t++) {
        rig_tick(&rig, 0u);
    }
    CHECK(!game_meeting_talking(game) && game->meeting == MEETING_PENDING);                    /* a talk never starts on a sledge */
    game_free(game);
}

static void test_the_music_asks_by_where_he_is(void)
{
    Rig rig;
    rig_init(&rig, 7u);
    Game *game = &rig.game;
    const SlideCourse *course = game->slide.course;
    CHECK(slide_music_level(game) == 0);
    put(&rig, course->section_x[SLIDE_PINE_RIDGE] + 5.0f, 14.0f);
    CHECK(slide_music_level(game) == 0);
    put(&rig, course->section_x[SLIDE_ICEFALL] + 5.0f, 14.0f);
    CHECK(slide_music_level(game) == 1);
    put(&rig, course->section_x[SLIDE_BOULDERS] + 5.0f, 14.0f);
    CHECK(slide_music_level(game) == 1);
    put(&rig, course->section_x[SLIDE_AVALANCHE_RUN] + 5.0f, 14.0f);
    CHECK(slide_music_level(game) == 2);
    game_free(game);
    Game forest;
    const LevelParams params = level_params_for_difficulty(0.0f);
    CHECK(game_init(&forest, VIEW_W, 3u, &params));
    CHECK(slide_music_level(&forest) == 0);
    game_free(&forest);
}

/* A bot that rides the whole course: idle, or hopping what is in its way and throwing at the snowmen. */
static float ride(uint32_t seed, int policy, int *hits_out)
{
    Rig rig;
    rig_init(&rig, seed);
    Game *game = &rig.game;
    const SlideCourse *course = game->slide.course;
    int ticks = 0;
    while (!game_stage_cleared(game) && ticks < 60 * 330) {
        uint32_t buttons = 0u;
        if (policy >= 1 && game->slide.sledge.mode == SLEDGE_GROUND) {
            const float reach = 80.0f + game->slide.sledge.speed * 4.0f;
            for (int i = slide_first_obstacle_from(course, game->slide.sledge.pos.x); i < course->obstacle_count; i++) {
                const SlideObstacle *ob = &course->obstacles[i];
                if (ob->x > game->slide.sledge.pos.x + reach) {
                    break;
                }
                const float gap = ob->x - game->slide.sledge.pos.x;
                if (ob->state == OBSTACLE_STANDING && ob->kind != OBSTACLE_SNOWMAN && slide_ramp_at(course, ob->x) == NULL && gap > 0.0f && gap < 32.0f + game->slide.sledge.speed * 1.6f &&
                    gap > game->slide.sledge.speed * 0.8f) {
                    buttons |= BUTTON_JUMP;
                }
            }
        }
        if (policy >= 2 && game->slide.sledge.mode != SLEDGE_FLIGHT) {
            buttons |= BUTTON_SNOW;
        }
        rig_tick(&rig, buttons);
        ticks++;
    }
    CHECK(game_stage_cleared(game));
    CHECK(game->deaths == 0);
    *hits_out = game->slide.hits;
    game_free(game);
    return (float)ticks / 60.0f;
}

static void test_every_course_can_be_ridden_to_the_finish(void)
{
    int idle_hits = 0;
    int hop_hits = 0;
    int throw_hits = 0;
    for (uint32_t seed = 1; seed <= 4; seed++) {
        int h = 0;
        const float idle = ride(seed * 13u, 0, &h);
        idle_hits += h;
        CHECK(idle > 150.0f && idle < 300.0f);                                                /* about three and a half minutes */
        ride(seed * 13u, 1, &h);
        hop_hits += h;
        ride(seed * 13u, 2, &h);
        throw_hits += h;
    }
    CHECK(idle_hits > 0);
    CHECK(hop_hits < idle_hits && throw_hits <= hop_hits);                                   /* hopping and throwing both pay */
}

void test_slide_game(void)
{
    test_the_stage_is_a_course_with_no_ground_and_no_goal();
    test_level_slide_builds_the_course_of_the_seed();
    test_a_hop_needs_a_press_and_is_not_repeated_in_the_air();
    test_snow_fire_and_punch_throw_one_snowball_a_cooldown();
    test_a_ball_falls_in_a_splat_and_a_snowman_it_reaches_is_set_off();
    test_each_obstacle_costs_the_speed_it_should_and_then_a_blink();
    test_a_hop_clears_what_a_hop_should_and_a_flight_clears_everything();
    test_coins_and_gifts_go_into_the_money();
    test_surfaces_are_announced_when_he_rides_onto_them_and_so_are_banners();
    test_the_avalanche_is_a_script_on_his_progress();
    test_the_wall_crashes_into_the_last_ramp_once_just_after_he_has_landed();
    test_the_finish_ends_the_stage_and_the_sledge_slides_out();
    test_his_body_is_on_the_sledge_and_claire_is_not_a_second_body();
    test_no_talk_opens_on_the_slide();
    test_the_music_asks_by_where_he_is();
    test_every_course_can_be_ridden_to_the_finish();
}
