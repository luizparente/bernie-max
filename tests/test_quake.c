/*
 * test_quake.c - The mine's earthquake (the user, 2026-12-18: "every 30 seconds, make the whole screen shake like an earthquake. make it a big one. it should interfere with Bernie's movement
 * like a real one"): the clock and its envelope, the push and the bounces on him and Claire, the stage's end calming it, no quakes in any other stage, what is heard and the dust that falls.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "npc/golem.h"
#include "npc/gremlin.h"
#include "npc/swooper.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/game.h"
#include "world/game_player.h"
#include "world/game_quake.h"
#include "world/levelgen.h"
#include "world/quake.h"
#include "world/rockfall.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define TICKS(seconds) ((int)((seconds) * (float)TICKS_PER_SECOND + 0.5f))

static const Stage *mine_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "abandoned-mine"));
}

/* ---- The clock and its envelope ---- */

static void test_a_quake_begins_every_thirty_seconds_lasts_six_and_calls_its_sounds(void)
{
    Quake quake;
    quake_init(&quake, MINE_QUAKE_INTERVAL);
    int begins = 0;
    int ends = 0;
    int rumbles = 0;
    int heaves = 0;
    int first_begin = -1;
    int second_begin = -1;
    int first_end = -1;
    for (int tick = 0; tick < TICKS(97.0f); tick++) {
        quake_update(&quake, false);
        if (quake.events & QUAKE_EVENT_BEGIN) {
            begins++;
            if (first_begin < 0) {
                first_begin = tick;
            } else if (second_begin < 0) {
                second_begin = tick;
            }
        }
        if (quake.events & QUAKE_EVENT_END) {
            ends++;
            first_end = first_end < 0 ? tick : first_end;
        }
        rumbles += (quake.events & QUAKE_EVENT_RUMBLE) ? 1 : 0;
        heaves += (quake.events & QUAKE_EVENT_HEAVE) ? 1 : 0;
        CHECK(quake.shaking == (quake_strength(&quake) > 0.0f || (quake.t < 0.05f && quake.shaking)));       /* strength is 0 only at the very start (and when still) */
    }
    CHECK(begins == 3 && ends == 3 && quake.count == 3);                           /* at 30, 60 and 90 s */
    CHECK(abs(first_begin - TICKS(30.0f)) <= 1);
    CHECK(abs(second_begin - first_begin - TICKS(30.0f)) <= 1);                    /* onset to onset, whatever the quake's length */
    CHECK(abs(first_end - first_begin - TICKS(QUAKE_DURATION)) <= 1);
    CHECK(rumbles >= 3 * 3 && rumbles <= 3 * 4);                                   /* one at the start and one every 2.4 s of the 6 */
    CHECK(heaves >= 3 * 10);                                                       /* about three heaves a second while it is strong */
    CHECK(quake.interval == MINE_QUAKE_INTERVAL);
}

static void test_the_envelope_rises_from_nothing_to_one_and_falls_back_with_every_value_finite(void)
{
    Quake quake;
    quake_init(&quake, MINE_QUAKE_INTERVAL);
    quake.shaking = true;
    float peak = 0.0f;
    for (int i = 0; i <= 600; i++) {
        quake.t = QUAKE_DURATION * (float)i / 600.0f;                               /* sampled at both end points */
        const float strength = quake_strength(&quake);
        const float sway = quake_sway(&quake);
        int dx;
        int dy;
        quake_shake(&quake, &dx, &dy);
        CHECK(isfinite(strength) && isfinite(sway));
        CHECK(strength >= 0.0f && strength <= 1.0f);
        CHECK(fabsf(sway) <= strength + 0.0001f);                                   /* never more than its strength */
        CHECK(abs(dx) <= (int)QUAKE_SHAKE_X_PX && abs(dy) <= (int)QUAKE_SHAKE_Y_PX);
        peak = strength > peak ? strength : peak;
    }
    quake.t = 0.0f;
    CHECK_NEAR(quake_strength(&quake), 0.0f, 0.0001f);
    quake.t = QUAKE_DURATION;
    CHECK_NEAR(quake_strength(&quake), 0.0f, 0.0001f);
    quake.t = QUAKE_ATTACK_TIME + 0.5f;
    CHECK_NEAR(quake_strength(&quake), 1.0f, 0.0001f);                              /* it is at full strength between the build and the fade */
    CHECK_NEAR(peak, 1.0f, 0.0001f);
    quake.shaking = false;                                                          /* still: nothing moves at all */
    int dx = 9;
    int dy = 9;
    quake_shake(&quake, &dx, &dy);
    CHECK(dx == 0 && dy == 0 && quake_strength(&quake) == 0.0f);
}

static void test_the_picture_is_thrown_in_different_directions_both_ways_at_full_strength(void)
{
    Quake quake;
    quake_init(&quake, MINE_QUAKE_INTERVAL);
    quake.shaking = true;
    int min_x = 0;
    int max_x = 0;
    int min_y = 0;
    int max_y = 0;
    int jumps = 0;
    int last_x = 0;
    for (int tick = 0; tick < TICKS(2.0f); tick++) {
        quake.t = QUAKE_ATTACK_TIME + 0.2f + (float)tick * TICK_DT;
        int dx;
        int dy;
        quake_shake(&quake, &dx, &dy);
        min_x = dx < min_x ? dx : min_x;
        max_x = dx > max_x ? dx : max_x;
        min_y = dy < min_y ? dy : min_y;
        max_y = dy > max_y ? dy : max_y;
        jumps += dx != last_x ? 1 : 0;
        last_x = dx;
    }
    CHECK(min_x <= -5 && max_x >= 5);                                              /* a big one: most of its 8 px each way... */
    CHECK(min_y <= -4 && max_y >= 4);
    CHECK(jumps > 60);                                                              /* ...and a different jolt on most frames */
}

static void test_a_stage_with_no_quakes_never_has_one_and_a_won_stage_calms_the_one_going(void)
{
    Quake none;
    quake_init(&none, 0.0f);
    for (int tick = 0; tick < TICKS(70.0f); tick++) {
        quake_update(&none, false);
        CHECK(!none.shaking && none.events == 0);
    }
    quake_init(&none, -5.0f);
    CHECK(none.interval == 0.0f);                                                   /* (a negative interval is none) */

    Quake quake;
    quake_init(&quake, 1.0f);
    for (int tick = 0; tick < TICKS(1.0f) + 2; tick++) {
        quake_update(&quake, false);
    }
    CHECK(quake.shaking);
    quake_update(&quake, true);                                                     /* the pole is touched */
    CHECK(!quake.shaking && (quake.events & QUAKE_EVENT_END) && quake_strength(&quake) == 0.0f);
    quake_update(&quake, true);
    CHECK(quake.events == 0);
    for (int tick = 0; tick < TICKS(3.0f); tick++) {
        quake_update(&quake, true);                                                 /* none begins while it is won, however long it waits... */
        CHECK(!quake.shaking);
    }
    quake_update(&quake, false);                                                    /* ...and one is due the moment it is not */
    CHECK(quake.shaking);
}

/* ---- In the game ---- */

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
    Input input;
    int heard[SOUND_COUNT];
    int grit;                   /* particles alive after a tick, the most seen */
} Rig;

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    fx_update(&rig->fx, &rig->game);
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->heard[rig->sfx.events[i].sound]++;
    }
    int alive = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        alive += rig->fx.particles[i].active ? 1 : 0;
    }
    rig->grit = alive > rig->grit ? alive : rig->grit;
}

/* The mine's flat start, with nothing in it that could move him but the quake, and him standing there. */
static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, mine_stage(), 21u));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 1);
    for (int col = 0; col < game->map.cols; col++) {                                   /* a flat, empty tunnel from end to end: only the quake can move him */
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= SCREEN_H / TILE_SIZE - 2 ? TILE_GROUND : (row < CAVE_ROOF_ROWS ? TILE_ROCK : TILE_EMPTY));
        }
    }
    game->mine.layout.rail_first = 0;
    game->thin_ice.count = 0;
    memset(&game->spikes, 0, sizeof game->spikes);
    game->lantern_item.active = false;
    player_init(&game->player, (Vec2){ 400.0f, (float)(SCREEN_H / TILE_SIZE - 2) * (float)TILE_SIZE });
    game->camera.x = 200.0f;
    gremlins_clear(&game->mine.gremlins);
    swoopers_clear(&game->mine.swoopers);
    golems_clear(&game->mine.golems);
    rockfall_clear(&game->mine.rockfall, 3u);
    game->claire.present = false;
    for (int i = 0; i < 40; i++) {
        rig_tick(rig, 0u);
    }
    CHECK(game->player.on_ground);
}

static void test_the_mine_has_a_clock_from_its_first_tick_and_the_forest_has_none(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(rig.game.quake.interval == MINE_QUAKE_INTERVAL && !rig.game.quake.shaking);
    Game forest;
    const LevelParams params = level_params_for_difficulty(0.5f);
    CHECK(game_init(&forest, VIEW_W, 7u, &params));
    CHECK(forest.quake.interval == 0.0f);
    Input input = { 0 };
    for (int tick = 0; tick < TICKS(65.0f); tick++) {                                    /* two quakes' worth of time: none */
        input_update(&input, 0u);
        game_update(&forest, &input);
        CHECK(!forest.quake.shaking && forest.player.wind_push == 0.0f);
    }
    CHECK(forest.quake.count == 0);
    game_free(&forest);
}

static void test_for_thirty_seconds_nothing_shakes_then_it_does_and_he_is_thrown_about_and_bounced(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    float start_x = game->player.body.pos.x;
    for (int tick = 0; tick < TICKS(29.0f); tick++) {
        rig_tick(&rig, 0u);
    }
    CHECK(!game->quake.shaking);
    CHECK_NEAR(game->player.body.pos.x, start_x, 0.001f);                                /* standing still means standing still until it begins */
    CHECK(game->player.wind_push == 0.0f);

    float min_x = game->player.body.pos.x;
    float max_x = game->player.body.pos.x;
    float highest = 0.0f;
    float floor_y = game->player.body.pos.y;
    float max_speed = 0.0f;
    bool both_ways = false;
    float last_push = 0.0f;
    for (int tick = 0; tick < TICKS(8.0f); tick++) {
        rig_tick(&rig, 0u);
        const float x = game->player.body.pos.x;
        min_x = x < min_x ? x : min_x;
        max_x = x > max_x ? x : max_x;
        highest = floor_y - game->player.body.pos.y > highest ? floor_y - game->player.body.pos.y : highest;
        max_speed = fabsf(game->player.body.vel.x) > max_speed ? fabsf(game->player.body.vel.x) : max_speed;
        both_ways = both_ways || (last_push * game->player.wind_push < 0.0f);
        last_push = game->player.wind_push;
    }
    CHECK(game->quake.count == 1);
    CHECK(max_x - min_x > 12.0f);                                                       /* he is thrown about: more than a step each way */
    CHECK(max_speed > 50.0f);
    CHECK(both_ways);                                                                    /* the push changes sign: a shudder, not a gale */
    CHECK(highest > 2.0f && highest < 14.0f);                                            /* bounced off the floor, never a jump */
    CHECK(rig.heard[SOUND_QUAKE_RUMBLE] >= 3 && rig.heard[SOUND_QUAKE_HEAVE] >= 10);     /* a rumble at the start and every 2.4 s, a thud at each heave */
    CHECK(rig.grit > 30);                                                                /* dust rains from the roof */
    for (int tick = 0; tick < TICKS(1.0f); tick++) {
        rig_tick(&rig, 0u);
    }
    CHECK(!game->quake.shaking && game->player.wind_push == 0.0f);                       /* it is over: no push left in him */
    CHECK(game->player.on_ground && fabsf(game->player.body.vel.x) < 1.0f);              /* and he stands still again */
}

static void test_his_own_run_cannot_hold_a_line_in_a_quake(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    game->quake.clock = game->quake.interval - 0.01f;
    float fastest = 0.0f;
    float slowest = 200.0f;
    for (int tick = 0; tick < TICKS(1.5f); tick++) {                                     /* the first tremors build up while he runs right */
        rig_tick(&rig, BUTTON_RIGHT);
    }
    for (int tick = 0; tick < TICKS(3.0f); tick++) {
        rig_tick(&rig, BUTTON_RIGHT);
        const float vx = game->player.body.vel.x;
        fastest = vx > fastest ? vx : fastest;
        slowest = vx < slowest ? vx : slowest;
    }
    CHECK(game->quake.count == 1);
    CHECK(fastest > 115.0f);                                                             /* thrown along faster than he can run... */
    CHECK(slowest < 60.0f);                                                              /* ...and held back, holding the same key */
}

/* A heave at full strength, made to arrive on the next tick. */
static void arm_a_heave(Game *game)
{
    game->quake.shaking = true;
    game->quake.t = 5.0f / 3.0f - TICK_DT / 2.0f;
}

static void test_a_heave_bounces_whoever_stands_but_not_a_climber_and_claire_is_shaken_too(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    game->claire.present = true;
    game->claire.player = game->player;
    game->claire.player.body.pos.x += 30.0f;
    CHECK(game->player.on_ground && game->claire.player.on_ground);
    arm_a_heave(game);
    game_update_quake(game);
    CHECK(game->quake.events & QUAKE_EVENT_HEAVE);
    CHECK_NEAR(game->player.body.vel.y, -QUAKE_HOP_SPEED_PX, 0.001f);
    CHECK(!game->player.on_ground);
    CHECK_NEAR(game->claire.player.body.vel.y, -QUAKE_HOP_SPEED_PX, 0.001f);              /* his sister too */
    CHECK(game->claire.player.wind_push == game->player.wind_push && fabsf(game->player.wind_push) > 1.0f);
    CHECK(fabsf(game->player.wind_push) <= QUAKE_PUSH_PX);

    game->player.on_ground = true;                                                       /* a heave in the air changes nothing... */
    game->player.body.vel.y = -30.0f;
    game->player.on_ground = false;
    arm_a_heave(game);
    game_update_quake(game);
    CHECK_NEAR(game->player.body.vel.y, -30.0f, 0.001f);
    game->player.on_ground = true;                                                       /* ...nor does one under a climber */
    game->player.climbing = true;
    game->player.body.vel.y = 0.0f;
    arm_a_heave(game);
    game_update_quake(game);
    CHECK(game->player.body.vel.y == 0.0f && game->player.on_ground);
    game->claire.present = false;                                                        /* and without her there is nothing of hers to shake */
    game->claire.player.wind_push = 0.0f;
    arm_a_heave(game);
    game_update_quake(game);
    CHECK(game->claire.player.wind_push == 0.0f);
}

/* The pole touched in the middle of one: it stops at once (the lift cage's picture is not thrown about). */
static void test_touching_the_pole_in_the_middle_of_one_stops_it(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    arm_a_heave(game);
    game->clear_ticks = 1;
    game_update_quake(game);
    CHECK(!game->quake.shaking && (game->quake.events & QUAKE_EVENT_END));
    game->player.wind_push = 99.0f;
    game_update_quake(game);
    CHECK(game->player.wind_push == 0.0f);
}

void test_quake(void)
{
    test_a_quake_begins_every_thirty_seconds_lasts_six_and_calls_its_sounds();
    test_the_envelope_rises_from_nothing_to_one_and_falls_back_with_every_value_finite();
    test_the_picture_is_thrown_in_different_directions_both_ways_at_full_strength();
    test_a_stage_with_no_quakes_never_has_one_and_a_won_stage_calms_the_one_going();
    test_the_mine_has_a_clock_from_its_first_tick_and_the_forest_has_none();
    test_for_thirty_seconds_nothing_shakes_then_it_does_and_he_is_thrown_about_and_bounced();
    test_his_own_run_cannot_hold_a_line_in_a_quake();
    test_a_heave_bounces_whoever_stands_but_not_a_climber_and_claire_is_shaken_too();
    test_touching_the_pole_in_the_middle_of_one_stops_it();
}
