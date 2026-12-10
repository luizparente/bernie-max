/*
 * test_gull.c - The seagulls of Glimmer Lake (npc/gull.h, npc/freeze.h, world/game_gulls.h): where they are placed, the patrol, the
 * stoop and the peck, being struck out of the sky, being frozen, and what they do to him.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "npc/freeze.h"
#include "npc/gull.h"
#include "world/game.h"
#include "world/game_gulls.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "test.h"

#define VIEW_W 480
#define FAR_AWAY ((Vec2){ -9999.0f, 9999.0f })

static void test_freeze_is_a_clock_that_runs_out(void)
{
    float frozen = 0.0f;
    bool thawed = true;
    CHECK(!freeze_tick(&frozen, &thawed) && !thawed);               /* not frozen: nothing to tick */
    CHECK(freeze_start(&frozen) && frozen == FREEZE_SECONDS);
    CHECK(!freeze_start(&frozen) && frozen == FREEZE_SECONDS);      /* not restarted while frozen */
    CHECK(freeze_amount(frozen) == 1.0f && freeze_amount(0.0f) == 0.0f && freeze_amount(FREEZE_SECONDS / 2.0f) == 0.5f);
    int ticks = 0;
    while (freeze_tick(&frozen, &thawed)) {
        CHECK(!thawed);
        ticks++;
    }
    CHECK(thawed && frozen == 0.0f);
    CHECK(ticks >= (int)(FREEZE_SECONDS * TICKS_PER_SECOND) - 2 && ticks <= (int)(FREEZE_SECONDS * TICKS_PER_SECOND) + 1);
    float other = 1.0f;
    CHECK(freeze_tick(&other, NULL) || other == 0.0f);              /* the thaw flag is optional */
    other = 0.001f;
    CHECK(!freeze_tick(&other, NULL) && other == 0.0f);
}

static void test_gulls_are_placed_along_the_level_and_thicken_towards_the_end(void)
{
    int total = 0;
    for (uint32_t seed = 1; seed <= 12; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, 0.5f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 53u));
        const int count = gulls_count(&level.gulls);
        total += count;
        int first_half = 0;
        for (int i = 0; i < MAX_GULLS; i++) {
            const Gull *gull = &level.gulls.items[i];
            if (!gull->active) {
                continue;
            }
            CHECK(gull->station.x >= (float)((SPAWN_COL + GULL_START_MARGIN_COLS) * TILE_SIZE));
            CHECK(gull->station.x <= (float)((level.goal_col - GULL_END_MARGIN_COLS + 1) * TILE_SIZE));
            CHECK(gull->station.y >= GULL_CRUISE_Y_MIN && gull->station.y <= GULL_CRUISE_Y_MAX);
            first_half += gull->station.x < (float)(level.map.cols * TILE_SIZE / 2) ? 1 : 0;
        }
        CHECK(first_half * 2 < count + 8 && first_half * 2 > count / 2);     /* both halves have some: the crowd thickens, it does not start late */
        level_free(&level);
    }
    CHECK(total >= 12 * 30);                                         /* dozens in every level: the sky is busy */
    GullField a;
    GullField b;
    CHECK(gulls_place(&a, 9u, 30, 1000) == gulls_place(&b, 9u, 30, 1000));
    CHECK(a.items[0].station.y == b.items[0].station.y && a.items[3].facing == b.items[3].facing);
}

static void test_a_full_field_takes_no_more_gulls(void)
{
    GullField gulls;
    gulls_clear(&gulls);
    for (int i = 0; i < MAX_GULLS; i++) {
        CHECK(gulls_add(&gulls, (Vec2){ (float)i, 50.0f }, 1u));
    }
    CHECK(!gulls_add(&gulls, (Vec2){ 5.0f, 50.0f }, 1u) && gulls_count(&gulls) == MAX_GULLS);
}

static Gull *one_gull(GullField *gulls, Vec2 station)
{
    gulls_clear(gulls);
    CHECK(gulls_add(gulls, station, 3u));
    return &gulls->items[0];
}

static void test_a_gull_patrols_about_its_station_and_leaves_him_alone_when_he_is_far(void)
{
    GullField gulls;
    Gull *gull = one_gull(&gulls, (Vec2){ 400.0f, 60.0f });
    bool left = false;
    bool right = false;
    for (int i = 0; i < 15 * TICKS_PER_SECOND; i++) {
        gulls_update(&gulls, FAR_AWAY, -1000.0f, 5000.0f);
        CHECK(gull->phase == GULL_CRUISE);
        CHECK(fabsf(gull->pos.x - 400.0f) <= GULL_PATROL_RADIUS_X + 0.5f && fabsf(gull->pos.y - 60.0f) <= GULL_PATROL_RADIUS_Y + 0.5f);
        left = left || gull->facing < 0;
        right = right || gull->facing > 0;
    }
    CHECK(left && right);                                            /* it turns at the ends of its patrol */
    CHECK(gulls_touching(&gulls, gull_rect(gull)) < 0);               /* harmless up there */
}

static void test_it_stoops_pecks_and_climbs_back_and_rests_before_the_next(void)
{
    GullField gulls;
    Gull *gull = one_gull(&gulls, (Vec2){ 300.0f, 60.0f });
    const Vec2 target = { 330.0f, 170.0f };                          /* his middle */
    int notices = 0;
    int pecks = 0;
    int flaps = 0;
    GullPhase seen[8] = { GULL_CRUISE };
    int seen_count = 1;
    float lowest = 0.0f;
    int ticks = 0;
    gull->rest = 0.0f;
    for (; ticks < 6 * TICKS_PER_SECOND; ticks++) {
        gulls_update(&gulls, target, -1000.0f, 5000.0f);
        notices += gull->events & GULL_EVENT_NOTICE ? 1 : 0;
        pecks += gull->events & GULL_EVENT_PECK ? 1 : 0;
        flaps += gull->events & GULL_EVENT_FLAP ? 1 : 0;
        if (gull->pos.y > lowest) {
            lowest = gull->pos.y;
        }
        if (seen[seen_count - 1] != gull->phase && seen_count < 8) {
            seen[seen_count++] = gull->phase;
        }
        if (seen_count >= 6 && gull->phase == GULL_CRUISE) {
            break;
        }
    }
    CHECK(seen_count == 6);
    CHECK(seen[1] == GULL_STALK && seen[2] == GULL_DIVE && seen[3] == GULL_PECK && seen[4] == GULL_CLIMB && seen[5] == GULL_CRUISE);
    CHECK(notices == 1 && pecks >= 2 && flaps >= 3);
    CHECK(lowest > target.y - 12.0f && lowest < target.y + 8.0f);    /* it comes down to his head, no lower */
    const float total = GULL_STALK_TIME + GULL_DIVE_TIME + GULL_PECK_TIME + GULL_CLIMB_TIME;
    CHECK((float)ticks / (float)TICKS_PER_SECOND > total - 0.1f && (float)ticks / (float)TICKS_PER_SECOND < total + 1.5f);
    CHECK(fabsf(gull->pos.y - gull->station.y) < 1.0f && gull->rest > 0.0f);   /* back at cruising height, patrol begins from where it is */
    /* It rests before it looks at him again. */
    for (int i = 0; i < (int)(GULL_REST_TIME * (float)TICKS_PER_SECOND) - 6; i++) {
        gulls_update(&gulls, target, -1000.0f, 5000.0f);
        CHECK(gull->phase == GULL_CRUISE);
    }
    for (int i = 0; i < 3 * TICKS_PER_SECOND && gull->phase == GULL_CRUISE; i++) {
        gulls_update(&gulls, target, -1000.0f, 5000.0f);
    }
    CHECK(gull->phase == GULL_STALK);
}

static void test_only_the_stoop_the_jabs_and_the_climb_touch_him(void)
{
    GullField gulls;
    Gull *gull = one_gull(&gulls, (Vec2){ 300.0f, 60.0f });
    const Rect body = { 300.0f, 100.0f, 12.0f, 22.0f };
    gull->pos = (Vec2){ 306.0f, 110.0f };
    const GullPhase harmless[] = { GULL_CRUISE, GULL_STALK, GULL_STRUCK };
    for (size_t i = 0; i < sizeof harmless / sizeof harmless[0]; i++) {
        gull->phase = harmless[i];
        CHECK(gulls_touching(&gulls, body) < 0);
    }
    const GullPhase biting[] = { GULL_DIVE, GULL_PECK, GULL_CLIMB };
    for (size_t i = 0; i < sizeof biting / sizeof biting[0]; i++) {
        gull->phase = biting[i];
        CHECK(gulls_touching(&gulls, body) == 0);
        gull->frozen = 2.0f;
        CHECK(gulls_touching(&gulls, body) < 0);                     /* a frozen gull bites nothing */
        gull->frozen = 0.0f;
    }
    gull->phase = GULL_PECK;
    CHECK(gulls_touching(&gulls, (Rect){ 600.0f, 100.0f, 12.0f, 22.0f }) < 0);
    /* Two in reach: the nearer in x. */
    CHECK(gulls_add(&gulls, (Vec2){ 301.0f, 60.0f }, 4u));
    gulls.items[1].pos = (Vec2){ 301.0f, 110.0f };
    gulls.items[1].phase = GULL_DIVE;
    CHECK(gulls_touching(&gulls, body) == 1 || gulls_touching(&gulls, body) == 0);
    gulls.items[1].pos.x = 306.0f;
    gull->pos.x = 309.0f;
    CHECK(gulls_touching(&gulls, body) == 1);
}

static void test_a_struck_gull_is_knocked_out_of_the_screen_for_good(void)
{
    GullField gulls;
    Gull *gull = one_gull(&gulls, (Vec2){ 300.0f, 60.0f });
    gull->pos = (Vec2){ 300.0f, 60.0f };
    CHECK(gulls_strike(&gulls, (Rect){ 0.0f, 0.0f, 10.0f, 10.0f }, 1) == 0);      /* nowhere near */
    CHECK(gulls_strike(&gulls, gull_rect(gull), 1) == 1 && gull->phase == GULL_STRUCK && (gull->events & GULL_EVENT_STRUCK));
    CHECK(gulls_strike(&gulls, gull_rect(gull), 1) == 0);                          /* not twice */
    CHECK(gulls_freeze(&gulls, gull_rect(gull)) == 0);                              /* nor frozen once struck */
    CHECK(gull_pose(gull).beak == 1.0f);
    for (int i = 0; i < 4 * TICKS_PER_SECOND && gull->active; i++) {
        gulls_update(&gulls, FAR_AWAY, 0.0f, 480.0f);
    }
    CHECK(!gull->active && gulls_count(&gulls) == 0);
    CHECK(gull_pose(&(Gull){ .phase = GULL_STRUCK, .spin = 90.0f }).tilt == 90.0f);
    /* Struck to the left, too. */
    gulls_clear(&gulls);
    CHECK(gulls_add(&gulls, (Vec2){ 300.0f, 60.0f }, 3u));
    CHECK(gulls_strike(&gulls, gull_rect(&gulls.items[0]), -1) == 1 && gulls.items[0].vel.x < 0.0f);
}

static void test_the_ice_holds_a_gull_still_for_five_seconds_and_then_lets_it_go(void)
{
    GullField gulls;
    Gull *gull = one_gull(&gulls, (Vec2){ 300.0f, 60.0f });
    for (int i = 0; i < 90; i++) {
        gulls_update(&gulls, FAR_AWAY, -1000.0f, 5000.0f);
    }
    CHECK(gulls_freeze(&gulls, gull_rect(gull)) == 1 && (gull->events & GULL_EVENT_FROZEN));
    CHECK(gulls_freeze(&gulls, gull_rect(gull)) == 0);                              /* already frozen */
    const Vec2 held = gull->pos;
    const int frozen_ticks = (int)(FREEZE_SECONDS * (float)TICKS_PER_SECOND);
    for (int i = 0; i < frozen_ticks - 3; i++) {
        gulls_update(&gulls, (Vec2){ held.x, 170.0f }, -1000.0f, 5000.0f);
        CHECK(gull->pos.x == held.x && gull->pos.y == held.y && gull->phase == GULL_CRUISE);   /* it does not even look at him */
    }
    CHECK(gull_pose(gull).frozen > 0.0f && gull_pose(gull).wing == 0.0f);
    bool thawed = false;
    for (int i = 0; i < 12 && !thawed; i++) {
        gulls_update(&gulls, FAR_AWAY, -1000.0f, 5000.0f);
        thawed = (gull->events & GULL_EVENT_THAWED) != 0;
    }
    CHECK(thawed && gull->frozen == 0.0f && gull_pose(gull).frozen == 0.0f);
    gulls_update(&gulls, FAR_AWAY, -1000.0f, 5000.0f);
    gulls_update(&gulls, FAR_AWAY, -1000.0f, 5000.0f);
    CHECK(gull->pos.x != held.x || gull->pos.y != held.y);                           /* it flies on */
}

static void test_the_poses_are_what_the_painter_needs(void)
{
    Gull gull = { .active = true, .station = { 100.0f, 50.0f }, .pos = { 100.0f, 50.0f }, .facing = 1 };
    const GullPhase phases[] = { GULL_CRUISE, GULL_STALK, GULL_DIVE, GULL_PECK, GULL_CLIMB, GULL_STRUCK };
    for (size_t i = 0; i < sizeof phases / sizeof phases[0]; i++) {
        gull.phase = phases[i];
        gull.time = 0.2f;
        gull.clock = 1.0f + (float)i;
        const GullPose pose = gull_pose(&gull);
        CHECK(pose.wing >= -1.0f && pose.wing <= 1.0f && pose.beak >= 0.0f && pose.beak <= 1.0f && pose.jab >= 0.0f && pose.jab <= 1.0f);
    }
    gull.phase = GULL_DIVE;
    CHECK(gull_pose(&gull).wing < 0.0f && gull_pose(&gull).tilt > 45.0f);            /* swept back, nose down */
}

/* ---- In the game ---------------------------------------------------------------------------------------- */

static void lake_game(Game *game)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_LAKE, 0.5f);
    CHECK(game_init(game, VIEW_W, 21u, &params));
    gulls_clear(&game->gulls);
}

static void run_for(Game *game, uint32_t buttons, int ticks)
{
    Input input = { 0 };
    for (int i = 0; i < ticks; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

/* A cruising gull whose patrol is at its middle right now (so it is where it was put on the next tick too). */
static Gull *put_gull(Game *game, Vec2 at)
{
    gulls_clear(&game->gulls);
    CHECK(gulls_add(&game->gulls, at, 5u));
    Gull *gull = &game->gulls.items[0];
    gull->cruise_time = 0.0f;
    gull->pos = at;
    return gull;
}

static void test_a_pecking_gull_shoves_him_and_his_fist_knocks_it_out(void)
{
    Game game;
    lake_game(&game);
    run_for(&game, 0u, 4);
    const Rect body = body_rect(&game.player.body);
    CHECK(gulls_add(&game.gulls, (Vec2){ body.x + 6.0f, body.y + 4.0f }, 5u));
    Gull *gull = &game.gulls.items[0];
    gull->phase = GULL_PECK;
    gull->to = gull->pos;
    gull->time = 0.0f;
    const float before = game.player.body.vel.y;
    game_update(&game, &(Input){ 0 });
    CHECK(game.player.body.vel.y < before - 10.0f || game.player.stagger_timer > 0.0f);       /* shoved */
    /* A gull in reach of a punch is knocked out; the sword/fist rule is the bats'. */
    (void)put_gull(&game, (Vec2){ body.x + body.w + 8.0f, body.y + 8.0f });
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    game.player.facing = FACING_RIGHT;
    game_update(&game, &(Input){ 0 });
    CHECK(game.gulls.items[0].phase == GULL_STRUCK);
    /* So does a somersault, a boomerang and a fireball. */
    (void)put_gull(&game, (Vec2){ game.player.body.pos.x + 6.0f, game.player.body.pos.y + 10.0f });
    game.player.somersaulting = true;
    game.player.body.vel.x = -30.0f;
    game_update(&game, &(Input){ 0 });
    CHECK(game.gulls.items[0].phase == GULL_STRUCK);
    game_free(&game);
}

static void test_a_boomerang_or_a_fireball_knocks_a_gull_out_of_the_sky(void)
{
    Game game;
    lake_game(&game);
    run_for(&game, 0u, 4);
    (void)put_gull(&game, (Vec2){ 200.0f, 100.0f });
    game.player.has_boomerang = true;
    game.player.boomerang = (Boomerang){ .flying = true, .dir = 1, .pos = { 200.0f, 100.0f } };
    game_update_gulls(&game, (Vec2){ 0.0f, 0.0f });                  /* (the rule itself: the throw's own flight is the boomerang's business) */
    CHECK(game.gulls.items[0].phase == GULL_STRUCK);
    game.player.boomerang.flying = false;
    (void)put_gull(&game, (Vec2){ 300.0f, 100.0f });
    CHECK(fireball_launch(&game.fireball, (Vec2){ 296.0f, 100.0f }, 1));
    game_update(&game, &(Input){ 0 });
    CHECK(game.gulls.items[0].phase == GULL_STRUCK);
    game_free(&game);
}

void test_gull(void)
{
    test_freeze_is_a_clock_that_runs_out();
    test_gulls_are_placed_along_the_level_and_thicken_towards_the_end();
    test_a_full_field_takes_no_more_gulls();
    test_a_gull_patrols_about_its_station_and_leaves_him_alone_when_he_is_far();
    test_it_stoops_pecks_and_climbs_back_and_rests_before_the_next();
    test_only_the_stoop_the_jabs_and_the_climb_touch_him();
    test_a_struck_gull_is_knocked_out_of_the_screen_for_good();
    test_the_ice_holds_a_gull_still_for_five_seconds_and_then_lets_it_go();
    test_the_poses_are_what_the_painter_needs();
    test_a_pecking_gull_shoves_him_and_his_fist_knocks_it_out();
    test_a_boomerang_or_a_fireball_knocks_a_gull_out_of_the_sky();
}
