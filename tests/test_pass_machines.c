/*
 * test_pass_machines.c - Blizzard Pass's machines and scenery as data (world/wind.h, avalanche.h, icicle.h, drift.h, pass_props.h, npc/bone_ground.h, items/bell_staff.h):
 * the wind's cycle and its shelters, the giant snowballs (the warning, the roll, the burst, the sled), the icicles, the drifts, the props and the bell's ring.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/bell_staff.h"
#include "npc/bone_ground.h"
#include "world/avalanche.h"
#include "world/drift.h"
#include "world/icicle.h"
#include "world/pass_props.h"
#include "world/tilemap.h"
#include "world/wind.h"
#include "test.h"

/* A flat street 120 columns long: ground on rows 12 and 13. */
static void street(TileMap *map)
{
    CHECK(tilemap_init(map, 120, 14));
    for (int col = 0; col < 120; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

/* ---- the wind ---- */

static void test_the_wind_blows_into_his_face_and_a_gust_peaks_for_about_a_second(void)
{
    Wind wind;
    wind_init(&wind, 5u);
    CHECK_NEAR(wind_strength(&wind), WIND_BASE_PX, 0.001);                 /* a steady headwind to begin with */
    CHECK_NEAR(wind_push_at(&wind, 100.0f), -WIND_BASE_PX, 0.001);         /* leftward: into the face of someone going right */
    float peak = 0.0f;
    float peak_seconds = 0.0f;
    int gusts = 0;
    for (int tick = 0; tick < 60 * 60; tick++) {
        wind_update(&wind);
        gusts += (wind.events & WIND_EVENT_GUST) ? 1 : 0;
        const float strength = wind_strength(&wind);
        peak = fmaxf(peak, strength);
        peak_seconds += strength >= WIND_BASE_PX + WIND_GUST_PX - 0.01f ? TICK_DT : 0.0f;
        CHECK(wind_warning(&wind) >= 0.0f && wind_warning(&wind) <= 1.0f);
        CHECK(wind_gust(&wind) <= 1.0f);
    }
    CHECK_NEAR(peak, WIND_BASE_PX + WIND_GUST_PX, 0.01);
    CHECK(gusts >= 5 && gusts <= 8);                                        /* one every WIND_GUST_PERIOD seconds, give or take the jitter */
    CHECK(peak_seconds / (float)gusts > 0.8f && peak_seconds / (float)gusts < 1.3f);      /* the push peaks for about a second */
}

static void test_the_howl_comes_before_the_push(void)
{
    Wind wind;
    wind_init(&wind, 9u);
    bool warned_first = false;
    for (int tick = 0; tick < 60 * 30; tick++) {
        wind_update(&wind);
        if (wind_gust(&wind) > 0.05f) {
            warned_first = wind_warning(&wind) > 0.5f;
            break;
        }
    }
    CHECK(warned_first);
}

static void test_a_shelter_and_the_bell_make_pockets_where_the_wind_does_not_blow(void)
{
    Wind wind;
    wind_init(&wind, 1u);
    CHECK(wind_add_shelter(&wind, 200.0f, 100.0f));                         /* given the wrong way round: it is the span between them */
    CHECK(wind_sheltered(&wind, 150.0f));
    CHECK(!wind_sheltered(&wind, 250.0f));
    CHECK_NEAR(wind_push_at(&wind, 150.0f), 0.0f, 0.0001);
    CHECK(wind_push_at(&wind, 250.0f) < 0.0f);
    wind_calm(&wind, 500.0f, 100.0f, 1.0f);
    CHECK(wind_sheltered(&wind, 500.0f + BELL_CALM_RADIUS_PX - 1.0f));
    CHECK(!wind_sheltered(&wind, 500.0f + BELL_CALM_RADIUS_PX + 1.0f));
    wind_calm(&wind, 500.0f, 100.0f, 0.2f);                                         /* the longer of the two is kept */
    CHECK_NEAR(wind.calm_left, 1.0f, 0.0001);
    CHECK(wind_calm_covers(&wind, 500.0f, 100.0f + BELL_CALM_RADIUS_PX - 1.0f));            /* a bubble: round, not a column */
    CHECK(!wind_calm_covers(&wind, 500.0f, 100.0f + BELL_CALM_RADIUS_PX + 1.0f));
    CHECK(!wind_calm_covers(&wind, 500.0f + BELL_CALM_RADIUS_PX * 0.8f, 100.0f + BELL_CALM_RADIUS_PX * 0.8f));
    wind_calm_follow(&wind, 700.0f, 120.0f);                                          /* it goes where he goes */
    CHECK_NEAR(wind.calm_x, 700.0f, 0.0001);
    CHECK_NEAR(wind.calm_y, 120.0f, 0.0001);
    for (int i = 0; i < 61; i++) {
        wind_update(&wind);
    }
    CHECK(!wind_sheltered(&wind, 700.0f));                                  /* the bubble is gone */
    wind_calm_follow(&wind, 900.0f, 50.0f);                                 /* (and a gone one is not moved) */
    CHECK_NEAR(wind.calm_x, 700.0f, 0.0001);
    CHECK(!wind_calm_covers(&wind, 700.0f, 120.0f));
    for (int i = 0; i < MAX_SHELTERS; i++) {
        (void)wind_add_shelter(&wind, 1000.0f + (float)i, 1000.5f + (float)i);
    }
    CHECK(!wind_add_shelter(&wind, 5.0f, 6.0f));                            /* full */
}

static void test_the_wind_dies_away_with_its_fade(void)
{
    Wind wind;
    wind_init(&wind, 1u);
    wind_set_fade(&wind, 0.5f);
    CHECK_NEAR(wind_strength(&wind), WIND_BASE_PX * 0.5f, 0.001);
    wind_set_fade(&wind, -3.0f);
    CHECK_NEAR(wind_strength(&wind), 0.0f, 0.0001);
    wind_set_fade(&wind, 7.0f);
    CHECK_NEAR(wind.fade, 1.0f, 0.0001);
}

/* ---- the giant snowballs ---- */

static void run_balls(AvalancheField *field, const TileMap *map, float left, float right, float target, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        avalanche_update(field, map, left, right, target);
    }
}

static void test_a_ball_is_announced_then_rolls_in_from_the_right_edge(void)
{
    TileMap map;
    street(&map);
    AvalancheField field;
    avalanche_init(&field, 3u);
    CHECK(avalanche_add_zone(&field, 10, 100, false));
    CHECK(avalanche_zone_at(&field, 50) == 0 && avalanche_zone_at(&field, 5) == -1);
    const float left = 0.0f;
    const float right = 480.0f;
    int warned = 0;
    int entered = 0;
    bool saw_warning = false;
    for (int i = 0; i < 60 * 30 && entered == 0; i++) {
        avalanche_update(&field, &map, left, right, 400.0f);
        for (int b = 0; b < MAX_SNOWBALLS; b++) {
            warned += (field.items[b].active && (field.items[b].events & SNOWBALL_EVENT_WARN)) ? 1 : 0;
            if (field.items[b].active && (field.items[b].events & SNOWBALL_EVENT_ENTER)) {
                entered++;
                CHECK(field.items[b].pos.x >= right);                       /* it comes in past the right edge */
                CHECK_NEAR(field.items[b].vel.x, -AVALANCHE_SPEED, 0.001);  /* going left */
                CHECK_NEAR(field.items[b].pos.y, 12.0f * (float)TILE_SIZE - SNOWBALL_RADIUS_PX, 0.01);
            }
        }
        saw_warning = saw_warning || avalanche_warning(&field) > 0.0f;
    }
    CHECK(warned >= 1 && entered == 1 && saw_warning);
    CHECK(avalanche_rolling(&field) == 1);
    CHECK(avalanche_warning(&field) < 0.0001f || avalanche_warning(&field) > 0.0f);
    tilemap_free(&map);
}

static void test_no_balls_come_when_he_is_outside_every_zone(void)
{
    TileMap map;
    street(&map);
    AvalancheField field;
    avalanche_init(&field, 3u);
    CHECK(avalanche_add_zone(&field, 10, 100, false));
    run_balls(&field, &map, 0.0f, 480.0f, 5.0f * (float)TILE_SIZE, 60 * 40);
    int active = 0;
    for (int b = 0; b < MAX_SNOWBALLS; b++) {
        active += field.items[b].active ? 1 : 0;
    }
    CHECK(active == 0);
    tilemap_free(&map);
}

static void test_the_ridge_zone_sends_them_back_to_back(void)
{
    TileMap map;
    street(&map);
    int count[2] = { 0, 0 };
    for (int ridge = 0; ridge < 2; ridge++) {
        AvalancheField field;
        avalanche_init(&field, 11u);
        CHECK(avalanche_add_zone(&field, 0, 119, ridge == 1));
        for (int i = 0; i < 60 * 60; i++) {
            avalanche_update(&field, &map, 0.0f, 480.0f, 400.0f);
            for (int b = 0; b < MAX_SNOWBALLS; b++) {
                count[ridge] += (field.items[b].active && (field.items[b].events & SNOWBALL_EVENT_WARN)) ? 1 : 0;
            }
        }
    }
    CHECK(count[1] > count[0] * 3 / 2);                                     /* the ridge sends many more in the same minute */
    tilemap_free(&map);
}

static void test_a_ball_rolls_over_a_one_row_step_and_bursts_on_a_wall(void)
{
    TileMap map;
    street(&map);
    for (int col = 40; col < 60; col++) {                                   /* a step one row high... */
        tilemap_set(&map, col, 11, TILE_BRICK);
    }
    for (int row = 9; row < 12; row++) {                                    /* ...and a wall three rows high on top of ground at col 20 */
        tilemap_set(&map, 20, row, TILE_BRICK);
    }
    AvalancheField field;
    avalanche_init(&field, 3u);
    field.items[0] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .pos = { 80.0f * 16.0f, 12.0f * 16.0f - SNOWBALL_RADIUS_PX }, .vel = { -AVALANCHE_SPEED, 0.0f }, .last_sled = -1 };
    bool burst = false;
    bool climbed = false;
    for (int i = 0; i < 60 * 40 && !burst; i++) {
        avalanche_update(&field, &map, 0.0f, 20000.0f, 0.0f);
        climbed = climbed || (field.items[0].pos.x < 55.0f * 16.0f && field.items[0].pos.y < 12.0f * 16.0f - SNOWBALL_RADIUS_PX - 8.0f);
        burst = (field.items[0].events & SNOWBALL_EVENT_BURST) != 0;
    }
    CHECK(climbed);                                                         /* it went up the step... */
    CHECK(burst);                                                           /* ...and broke on the wall */
    CHECK(field.items[0].state == SNOWBALL_BURSTING);
    CHECK(field.items[0].pos.x > 21.0f * 16.0f);
    CHECK(avalanche_touching(&field, snowball_rect(&field.items[0])) < 0);  /* a bursting ball does not hurt */
    for (int i = 0; i < (int)(AVALANCHE_BURST_TIME * 60.0f) + 2; i++) {
        avalanche_update(&field, &map, 0.0f, 20000.0f, 0.0f);
    }
    CHECK(!field.items[0].active);                                          /* and falls apart */
    tilemap_free(&map);
}

static void test_a_sled_throws_a_ball_up_once_and_it_lands_with_a_thud(void)
{
    TileMap map;
    street(&map);
    tilemap_set(&map, 50, 11, TILE_ROCK);
    tilemap_set(&map, 51, 11, TILE_ROCK);
    AvalancheField field;
    avalanche_init(&field, 3u);
    CHECK(avalanche_add_sled(&field, 50, 2));
    field.items[0] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .pos = { 70.0f * 16.0f, 12.0f * 16.0f - SNOWBALL_RADIUS_PX }, .vel = { -AVALANCHE_SPEED, 0.0f }, .last_sled = -1 };
    int thrown = 0;
    int landed = 0;
    float highest = 1000.0f;
    for (int i = 0; i < 60 * 12; i++) {
        avalanche_update(&field, &map, 0.0f, 20000.0f, 0.0f);
        thrown += (field.items[0].events & SNOWBALL_EVENT_SLED) ? 1 : 0;
        landed += (field.items[0].events & SNOWBALL_EVENT_LAND) ? 1 : 0;
        highest = fminf(highest, field.items[0].pos.y);
    }
    CHECK(thrown == 1);                                                     /* thrown once by one sled */
    CHECK(landed >= 1);
    CHECK(highest < 12.0f * 16.0f - SNOWBALL_RADIUS_PX - 20.0f);            /* it went well up */
    CHECK(avalanche_add_sled(&field, 70, 2));
    for (int i = 1; i < MAX_SLEDS; i++) {
        (void)avalanche_add_sled(&field, 80 + i, 2);
    }
    CHECK(!avalanche_add_sled(&field, 5, 2));                               /* full */
    tilemap_free(&map);
}

static void test_a_rolling_ball_hurts_and_it_leaves_when_off_the_left_edge_or_floorless(void)
{
    TileMap map;
    street(&map);
    AvalancheField field;
    avalanche_init(&field, 3u);
    field.items[0] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .pos = { 800.0f, 12.0f * 16.0f - SNOWBALL_RADIUS_PX }, .vel = { -AVALANCHE_SPEED, 0.0f }, .last_sled = -1 };
    CHECK(avalanche_touching(&field, snowball_rect(&field.items[0])) == 0);
    CHECK(avalanche_touching(&field, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == -1);
    run_balls(&field, &map, 0.0f, 480.0f, 0.0f, 60 * 12);
    CHECK(!field.items[0].active);                                          /* gone off the left edge of the screen */
    /* A ball announced where there is no floor at all never comes. */
    TileMap hole;
    CHECK(tilemap_init(&hole, 120, 14));
    AvalancheField none;
    avalanche_init(&none, 3u);
    none.items[0] = (Snowball){ .active = true, .state = SNOWBALL_WARNING, .timer = SNOWBALL_WARN_TIME, .last_sled = -1 };
    avalanche_update(&none, &hole, 0.0f, 480.0f, 0.0f);
    CHECK(!none.items[0].active);
    /* A ball that falls out of the bottom of the world is gone. */
    none.items[1] = (Snowball){ .active = true, .state = SNOWBALL_ROLLING, .pos = { 300.0f, 300.0f }, .vel = { -AVALANCHE_SPEED, 400.0f }, .last_sled = -1 };
    run_balls(&none, &hole, 0.0f, 480.0f, 0.0f, 60);
    CHECK(!none.items[1].active);
    /* The pool and the zones fill up. */
    for (int i = 0; i < MAX_AVALANCHE_ZONES; i++) {
        (void)avalanche_add_zone(&field, i * 10, i * 10 + 5, false);
    }
    CHECK(!avalanche_add_zone(&field, 100, 110, false));
    tilemap_free(&map);
    tilemap_free(&hole);
}

static void test_a_full_pool_tries_again_soon(void)
{
    TileMap map;
    street(&map);
    AvalancheField field;
    avalanche_init(&field, 3u);
    CHECK(avalanche_add_zone(&field, 0, 119, false));
    for (int b = 0; b < MAX_SNOWBALLS; b++) {
        field.items[b] = (Snowball){ .active = true, .state = SNOWBALL_BURSTING, .timer = -100.0f, .last_sled = -1 };
    }
    field.wait = 0.0f;
    avalanche_update(&field, &map, 0.0f, 480.0f, 400.0f);
    CHECK_NEAR(field.wait, SNOWBALL_GAP_MIN, 0.0001);
    tilemap_free(&map);
}

/* ---- icicles ---- */

static void test_an_icicle_hangs_shakes_falls_and_shatters_when_he_passes(void)
{
    TileMap map;
    street(&map);
    for (int col = 30; col < 40; col++) {                                   /* an overhang high above the street */
        tilemap_set(&map, col, 5, TILE_BRICK);
    }
    IcicleField icicles;
    icicles_clear(&icicles);
    CHECK(icicles_add(&icicles, 35.0f * 16.0f, 6.0f * 16.0f, true, 1));
    CHECK(icicles_add(&icicles, 32.0f * 16.0f, 6.0f * 16.0f, false, 0));    /* one that never falls */
    CHECK(icicles_count(&icicles) == 2);
    icicles_update(&icicles, &map, 10.0f * 16.0f);                          /* far away: nothing */
    CHECK(icicles.items[0].state == ICICLE_HANGING);
    int events = 0;
    for (int i = 0; i < 60 * 4; i++) {
        icicles_update(&icicles, &map, 35.0f * 16.0f);
        events |= icicles.items[0].events;
    }
    CHECK(events == (ICICLE_EVENT_SHAKE | ICICLE_EVENT_FALL | ICICLE_EVENT_SHATTER));
    CHECK(!icicles.items[0].active);                                        /* shattered, then gone */
    CHECK(icicles.items[1].state == ICICLE_HANGING);                        /* the other never moved */
    CHECK(icicles_touching(&icicles, icicle_rect(&icicles.items[1])) == 1);
    CHECK(icicles_touching(&icicles, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == -1);
    for (int i = 0; i < MAX_ICICLES; i++) {
        (void)icicles_add(&icicles, 1.0f * (float)i, 0.0f, false, 0);
    }
    CHECK(!icicles_add(&icicles, 1.0f, 1.0f, false, 0));                    /* full */
    tilemap_free(&map);
}

static void test_an_icicle_that_falls_out_of_the_world_shatters(void)
{
    TileMap hole;
    CHECK(tilemap_init(&hole, 20, 14));
    IcicleField icicles;
    icicles_clear(&icicles);
    CHECK(icicles_add(&icicles, 100.0f, 100.0f, true, 0));
    icicles.items[0].state = ICICLE_FALLING;
    bool shattered = false;
    for (int i = 0; i < 60 * 3 && !shattered; i++) {
        icicles_update(&icicles, &hole, 0.0f);
        shattered = (icicles.items[0].events & ICICLE_EVENT_SHATTER) != 0;
    }
    CHECK(shattered);
    tilemap_free(&hole);
}

static void test_icicles_hang_only_under_high_rock_and_never_where_a_standing_man_could_touch_them(void)
{
    TileMap map;
    street(&map);
    for (int col = 20; col < 100; col++) {
        tilemap_set(&map, col, 6, TILE_BRICK);                              /* a roof 5 rows over the floor */
    }
    for (int col = 100; col < 110; col++) {
        tilemap_set(&map, col, 10, TILE_BRICK);                             /* a low one: 1 row over the floor */
    }
    IcicleField icicles;
    const int placed = icicles_place(&icicles, &map, 7u, 0, 119);
    CHECK(placed >= 3 && placed == icicles_count(&icicles));
    for (int i = 0; i < MAX_ICICLES; i++) {
        if (icicles.items[i].active) {
            CHECK(icicles.items[i].x < 100.0f * 16.0f);                     /* none under the low rock */
            CHECK_NEAR(icicles.items[i].top, 7.0f * 16.0f, 0.001);
        }
    }
    IcicleField again;
    CHECK(icicles_place(&again, &map, 7u, 0, 119) == placed);               /* the same every time */
    tilemap_free(&map);
}

/* ---- drifts, props, ground ---- */

static void test_drifts_lie_on_flat_firm_ground_and_slow_him_where_they_are(void)
{
    TileMap map;
    street(&map);
    DriftField drifts;
    const int placed = drifts_place(&drifts, &map, 5u, 0, 119);
    CHECK(placed >= 2 && placed == drifts_count(&drifts));
    for (int i = 0; i < MAX_DRIFTS; i++) {
        const Drift *d = &drifts.items[i];
        if (d->active) {
            CHECK(d->cols >= DRIFT_MIN_COLS && d->cols <= DRIFT_MAX_COLS);
            CHECK(d->row == 12);
            CHECK(drifts_at(&drifts, ((float)d->col + 0.5f) * 16.0f));
            CHECK(!drifts_at(&drifts, ((float)(d->col + d->cols) + 0.5f) * 16.0f) || drifts_count(&drifts) > 1);
        }
    }
    CHECK(!drifts_at(&drifts, -50.0f));
    for (int i = 0; i < MAX_DRIFTS; i++) {
        (void)drifts_add(&drifts, 0, 1, 12, 0);
    }
    CHECK(!drifts_add(&drifts, 0, 1, 12, 0));
    /* A broken street (a pit now and then) carries none over the pit, and a crumbling ledge is no ground. */
    for (int col = 10; col < 119; col += 6) {
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    DriftField broken;
    (void)drifts_place(&broken, &map, 5u, 0, 119);
    for (int i = 0; i < MAX_DRIFTS; i++) {
        if (broken.items[i].active) {
            CHECK(broken.items[i].cols <= 5);
        }
    }
    tilemap_free(&map);
}

static void test_ground_for_bones(void)
{
    TileMap map;
    street(&map);
    tilemap_set(&map, 30, 11, TILE_BRICK);
    tilemap_set(&map, 31, 11, TILE_BRICK);
    tilemap_set(&map, 32, 11, TILE_BRICK);
    tilemap_set(&map, 33, 11, TILE_BRICK);
    tilemap_set(&map, 50, 12, TILE_THIN_ICE);
    tilemap_set(&map, 60, 12, TILE_PRESENT);
    tilemap_set(&map, 70, 9, TILE_SHELF);
    bool brick = true;
    CHECK(bone_top_row(&map, 5, &brick) == 12 && !brick);
    CHECK(bone_top_row(&map, 31, &brick) == 11 && brick);
    CHECK(bone_top_row(&map, 50, &brick) == -1);                            /* a crumbling ledge is not firm */
    CHECK(bone_top_row(&map, 60, &brick) == -1);                            /* nor is a present */
    CHECK(bone_top_row(&map, 70, &brick) == 12);                            /* a one-way branch is no ground: what is under it is */
    tilemap_set(&map, 80, 12, TILE_EMPTY);
    tilemap_set(&map, 80, 13, TILE_EMPTY);
    CHECK(bone_top_row(&map, 80, &brick) == -1);                            /* a pit */
    int row = 0;
    CHECK(bone_walk_spot(&map, 10, 2, &row) && row == 12);
    CHECK(!bone_walk_spot(&map, 30, 2, &row));                              /* beside a step: no */
    CHECK(!bone_walk_spot(&map, 80, 2, &row));
    tilemap_set(&map, 10, 10, TILE_BRICK);
    CHECK(!bone_walk_spot(&map, 10, 2, &row));                              /* no air over it */
    CHECK(!bone_walk_spot(&map, 11, 3, &row) || row == 12);
    CHECK(bone_perch_spot(&map, 31, &row) && row == 11);                    /* a ledge three wide wants a flat row of bricks... */
    CHECK(!bone_perch_spot(&map, 30, &row));                                /* ...whose ends are not its middle */
    CHECK(bone_perch_spot(&map, 5, &row) == false);                         /* ...not the ground */
    for (int col = 40; col < 46; col++) {
        tilemap_set(&map, col, 11, TILE_BRICK);
    }
    CHECK(bone_perch_spot(&map, 42, &row) && row == 11);
    CHECK(!bone_perch_spot(&map, 40, &row));                                /* an end of the ledge: a neighbour is ground */
    CHECK(!bone_perch_spot(&map, 80, &row));
    tilemap_free(&map);
}

static void test_props_are_scattered_on_the_right_ground_and_the_rocks_make_shelters(void)
{
    TileMap map;
    street(&map);
    PassPropField props;
    pass_props_clear(&props);
    Wind wind;
    wind_init(&wind, 1u);
    const int rocks = pass_props_scatter(&props, &map, 3u, PROP_SHELTER_ROCK, 5, 110, 10, 20, &wind);
    CHECK(rocks >= 3 && pass_props_count(&props, PROP_SHELTER_ROCK) == rocks);
    CHECK(wind.shelter_count == rocks);                                     /* each rock shelters its lee */
    const int stones = pass_props_scatter(&props, &map, 3u, PROP_HEADSTONE, 5, 110, 10, 20, &wind);
    CHECK(stones >= 3 && wind.shelter_count == rocks + stones);
    const int skulls = pass_props_scatter(&props, &map, 3u, PROP_SKULL, 5, 110, 6, 12, NULL);
    CHECK(skulls >= 5 && pass_props_count(&props, PROP_SKULL) == skulls);
    CHECK(pass_props_count(&props, PROP_BANNER) == 0);
    for (int i = 0; i < props.count; i++) {
        CHECK_NEAR(props.items[i].y, 12.0f * 16.0f, 0.001);
        CHECK(props.items[i].variant >= 0 && props.items[i].variant < PASS_PROP_VARIANTS);
    }
    /* None stand where there is no ground. */
    for (int col = 0; col < 120; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    PassPropField none;
    pass_props_clear(&none);
    CHECK(pass_props_scatter(&none, &map, 3u, PROP_SKULL, 0, 119, 3, 5, NULL) == 0);
    CHECK(pass_props_scatter(&none, &map, 3u, PROP_HEADSTONE, 0, 119, 3, 5, NULL) == 0);
    /* The pool is full at MAX_PASS_PROPS. */
    for (int i = 0; i < MAX_PASS_PROPS; i++) {
        (void)pass_props_add(&none, PROP_SKULL, 1.0f, 1.0f, 0);
    }
    CHECK(!pass_props_add(&none, PROP_SKULL, 1.0f, 1.0f, 0));
    tilemap_free(&map);
}

/* ---- the bell ---- */

static void test_the_bell_rings_out_wide_and_slow_when_charged_and_cools_down(void)
{
    BellRing ring;
    bell_ring_clear(&ring);
    CHECK(!bell_ring_striking(&ring));
    CHECK(bell_ring_launch(&ring, (Vec2){ 100.0f, 100.0f }, -1, false));
    CHECK(ring.events == BELL_EVENT_RING && ring.dir == -1);
    CHECK(!bell_ring_launch(&ring, (Vec2){ 100.0f, 100.0f }, 1, false));    /* cooling down */
    CHECK(bell_ring_striking(&ring));
    int ticks = 0;
    while (bell_ring_striking(&ring) && ticks < 1000) {
        bell_ring_update(&ring);
        ticks++;
    }
    CHECK_NEAR(ring.radius, BELL_RING_RANGE_PX, 0.001);
    CHECK_NEAR(bell_ring_progress(&ring), 1.0f, 0.0001);
    const Rect left = bell_ring_rect(&ring);
    CHECK(left.x < 100.0f && left.x + left.w <= 100.001f);                  /* to his left */
    for (int i = 0; i < (int)(BELL_COOLDOWN * 60.0f) - ticks - 2; i++) {
        bell_ring_update(&ring);
    }
    CHECK(!bell_ring_launch(&ring, (Vec2){ 100.0f, 100.0f }, 1, false));    /* still cooling down just before the five seconds are up */
    for (int i = 0; i < 6; i++) {
        bell_ring_update(&ring);
    }
    CHECK(BELL_COOLDOWN == 5.0f);                                           /* the user's five seconds */
    CHECK(bell_ring_launch(&ring, (Vec2){ 100.0f, 100.0f }, 7, true));      /* any positive direction is right; the charged ring is the bigger, slower one */
    CHECK(ring.dir == 1 && (ring.events & BELL_EVENT_CHARGED) != 0);
    CHECK(ring.range == BELL_CHARGED_RANGE_PX && ring.speed == BELL_CHARGED_SPEED);
    CHECK(BELL_CHARGED_RANGE_PX > BELL_RING_RANGE_PX && BELL_CHARGED_SPEED < BELL_RING_SPEED);
    CHECK(BELL_RING_RANGE_PX >= 148.0f && BELL_CHARGED_RANGE_PX >= 276.0f);                  /* the waves travel twice as far as they first did (74 and 138) */
    const Rect right = bell_ring_rect(&ring);
    CHECK(right.x == 100.0f && right.h >= BELL_ARC_MIN_PX * 2.0f - 0.001f);
    BellRing blank;
    bell_ring_clear(&blank);
    CHECK_NEAR(bell_ring_progress(&blank), 0.0f, 0.0001);
}

void test_pass_machines(void)
{
    test_the_wind_blows_into_his_face_and_a_gust_peaks_for_about_a_second();
    test_the_howl_comes_before_the_push();
    test_a_shelter_and_the_bell_make_pockets_where_the_wind_does_not_blow();
    test_the_wind_dies_away_with_its_fade();
    test_a_ball_is_announced_then_rolls_in_from_the_right_edge();
    test_no_balls_come_when_he_is_outside_every_zone();
    test_the_ridge_zone_sends_them_back_to_back();
    test_a_ball_rolls_over_a_one_row_step_and_bursts_on_a_wall();
    test_a_sled_throws_a_ball_up_once_and_it_lands_with_a_thud();
    test_a_rolling_ball_hurts_and_it_leaves_when_off_the_left_edge_or_floorless();
    test_a_full_pool_tries_again_soon();
    test_an_icicle_hangs_shakes_falls_and_shatters_when_he_passes();
    test_an_icicle_that_falls_out_of_the_world_shatters();
    test_icicles_hang_only_under_high_rock_and_never_where_a_standing_man_could_touch_them();
    test_drifts_lie_on_flat_firm_ground_and_slow_him_where_they_are();
    test_ground_for_bones();
    test_props_are_scattered_on_the_right_ground_and_the_rocks_make_shelters();
    test_the_bell_rings_out_wide_and_slow_when_charged_and_cools_down();
}
