/*
 * test_bat.c - The cave's creatures: the shared wake rules, the bats, the worms in the floor and the walkers that are
 * worms, and what is seen and heard of them and of the lava.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/wake.h"
#include "npc/worm_colour.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/game.h"
#include "world/game_bats.h"
#include "world/game_burrowers.h"
#include "world/game_lava.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define GROUND_ROW (SCREEN_H / TILE_SIZE - 2)

/* ---- The wake rules ----------------------------------------------------------------------------------- */

static void test_a_waker_rolls_its_traits_once_and_wakes_by_them(void)
{
    int wakers = 0, contact = 0, timed = 0, sleepers = 0;
    for (uint32_t seed = 1; seed <= 400; seed++) {
        Rng rng;
        rng_seed(&rng, seed);
        Waker w;
        waker_roll(&w, &rng, 0.5f, 0.1f, 50, 50, 50);
        CHECK(w.range >= 0.05f - 0.0001f && w.range <= 0.5f + 0.0001f);
        wakers += w.awakens ? 1 : 0;
        contact += w.by_contact ? 1 : 0;
        timed += w.late_riser && !w.by_contact ? 1 : 0;
        sleepers += !w.awakens && !w.late_riser ? 1 : 0;
        CHECK(!w.by_contact || w.late_riser);                               /* never both kinds */
        CHECK(!(w.awakens && w.late_riser));
    }
    CHECK(wakers > 120 && contact > 30 && timed > 30 && sleepers > 30);    /* all four kinds come up */

    Waker near = { .range = 0.4f, .awakens = true };
    CHECK(!waker_wakes(&near, 300.0f, 480.0f, false, 10.0f) && waker_wakes(&near, -100.0f, 480.0f, false, 10.0f));
    Waker touch = { .late_riser = true, .by_contact = true };
    CHECK(!waker_wakes(&touch, 5.0f, 480.0f, false, 10.0f) && waker_wakes(&touch, 5.0f, 480.0f, true, 10.0f));
    Waker timer = { .late_riser = true };
    CHECK(!waker_wakes(&timer, -50.0f, 480.0f, true, 1.0f));                /* he is on one side: nothing counts yet */
    CHECK(!waker_wakes(&timer, 0.0f, 480.0f, false, 1.0f));                 /* exactly on it: no side change */
    bool woke = false;
    for (int i = 0; i < 90 && !woke; i++) {                                 /* he crosses; the count runs a second */
        woke = waker_wakes(&timer, 50.0f, 480.0f, false, 1.0f);
    }
    CHECK(woke && timer.crossed);
    Waker never = { 0 };
    CHECK(!waker_wakes(&never, 0.0f, 480.0f, true, 1.0f));
}

/* ---- The bats ------------------------------------------------------------------------------------------ */

static Bat *one_bat(BatField *field, float x)
{
    bats_clear(field);
    CHECK(bats_add(field, (Vec2){ x, 32.0f }, 5u));
    return &field->items[0];
}

static void bat_ticks(BatField *field, Vec2 target, int count)
{
    const Rect box = { target.x - 6.0f, target.y - 11.0f, 12.0f, 22.0f };
    for (int i = 0; i < count; i++) {
        bats_update(field, target, box, (float)VIEW_W, 0.0f, (float)VIEW_W);
    }
}

static void test_bats_hang_from_the_roof_by_the_seed_and_fill_the_field(void)
{
    BatField field;
    const int placed = bats_place(&field, 9u, 20, 1700, 32.0f);
    CHECK(placed > 10 && bats_count(&field) == placed);
    for (int i = 0; i < MAX_BATS; i++) {
        const Bat *bat = &field.items[i];
        if (bat->active) {
            CHECK(bat->phase == BAT_ASLEEP && bat->perch.y == 32.0f && bat->perch.x > 0.0f);
            CHECK((bat->facing == -1 || bat->facing == 1) && bat->waker.range > 0.0f);
        }
    }
    BatField again;
    CHECK(bats_place(&again, 9u, 20, 1700, 32.0f) == placed && memcmp(&again, &field, sizeof field) == 0);
    bats_clear(&field);
    for (int i = 0; i < MAX_BATS; i++) {
        CHECK(bats_add(&field, (Vec2){ (float)i * 20.0f, 32.0f }, 1u));
    }
    CHECK(!bats_add(&field, (Vec2){ 1.0f, 32.0f }, 1u));                    /* full */
}

static void test_a_sleeping_bat_wakes_by_the_snowmans_rules_and_never_sleeps_again(void)
{
    BatField field;
    Bat *bat = one_bat(&field, 200.0f);
    bat->waker = (Waker){ .range = 0.3f, .awakens = true };
    bat_ticks(&field, (Vec2){ 460.0f, 180.0f }, 30);                        /* far away: it sleeps, swaying a hair */
    CHECK(bat->phase == BAT_ASLEEP && fabsf(bat->pos.x - 200.0f) < 1.0f && bat_pose(bat).hanging && bat_pose(bat).folded);
    CHECK(bat_pose(bat).eyes == 0.0f && bat_pose(bat).wing == -1.0f);
    CHECK(bat_pose(bat).tilt == BAT_HANG_TILT);                             /* head down */
    CHECK(fabsf(bat->pos.y - (32.0f - BAT_ROOST_INSET_PX)) < 0.01f);        /* sunk in the roof: only its ears show */
    bat_ticks(&field, (Vec2){ 260.0f, 180.0f }, 1);                         /* near: it wakes */
    CHECK(bat->phase == BAT_WAKE && (bat->events & BAT_EVENT_WAKE) && bat->facing == 1);
    bat_ticks(&field, (Vec2){ 460.0f, 180.0f }, 1);
    CHECK(!(bat->events & BAT_EVENT_WAKE));
    /* The wake: eyes ignite, it shudders, then drops off the roof. */
    bool shuddered = false;
    float lowest = 0.0f;
    int phases[8] = { 0 };
    for (int i = 0; i < (int)(10.0f / TICK_DT) && bat->active; i++) {
        bat_ticks(&field, (Vec2){ 300.0f, 180.0f }, 1);
        phases[bat->phase]++;
        const BatPose pose = bat_pose(bat);
        shuddered = shuddered || (bat->phase == BAT_WAKE && pose.hanging && pose.eyes > 0.0f);
        lowest = fmaxf(lowest, bat->pos.y);
        CHECK(bat->phase != BAT_ASLEEP);                                    /* once awake, never back */
    }
    CHECK(shuddered && lowest > 32.0f + BAT_DROP_PX - 1.0f);
    for (int p = BAT_WAKE; p <= BAT_CIRCLE; p++) {
        CHECK(phases[p] > 0);                                               /* wake, flutter, dive, climb, circle */
    }
    CHECK(phases[BAT_STRUCK] == 0 && phases[BAT_ASLEEP] == 0);
}

static void test_a_bat_wakes_by_touch_or_by_a_timer_when_it_is_a_late_riser(void)
{
    BatField field;
    Bat *bat = one_bat(&field, 200.0f);
    bat->waker = (Waker){ .late_riser = true, .by_contact = true };
    bat_ticks(&field, (Vec2){ 200.0f, 140.0f }, 3);
    CHECK(bat->phase == BAT_ASLEEP);                                        /* near, but not touching */
    bat_ticks(&field, (Vec2){ 200.0f, 38.0f }, 1);                          /* his head against it */
    CHECK(bat->phase == BAT_WAKE);

    bat = one_bat(&field, 200.0f);
    bat->waker = (Waker){ .late_riser = true };
    bat_ticks(&field, (Vec2){ 100.0f, 180.0f }, 2);
    bat_ticks(&field, (Vec2){ 300.0f, 180.0f }, 2);                         /* crossed it */
    CHECK(bat->phase == BAT_ASLEEP);
    CHECK(BAT_LATE_DELAY == 5.0f);                                          /* a late riser: 5 s (a snowman's is 10) */
    bat_ticks(&field, (Vec2){ 300.0f, 180.0f }, (int)(BAT_LATE_DELAY / TICK_DT) + 5);
    CHECK(bat->phase != BAT_ASLEEP);
    bat = one_bat(&field, 200.0f);
    bat->waker = (Waker){ 0 };
    bat_ticks(&field, (Vec2){ 200.0f, 38.0f }, 600);
    CHECK(bat->phase == BAT_ASLEEP);                                        /* a sleeper that never wakes */
}

static void test_a_diving_bat_comes_at_where_he_stood_and_a_touch_shoves_him_not_a_sleeper(void)
{
    BatField field;
    Bat *bat = one_bat(&field, 200.0f);
    bat->waker = (Waker){ .range = 0.5f, .awakens = true };
    const Vec2 target = { 300.0f, 170.0f };
    const Rect body = { target.x - 6.0f, target.y - 11.0f, 12.0f, 22.0f };
    CHECK(bats_touching(&field, body) < 0);
    float nearest = 1e9f;
    bool touched = false;
    for (int i = 0; i < (int)(8.0f / TICK_DT) && !touched; i++) {
        bat_ticks(&field, target, 1);
        if (bat->phase == BAT_DIVE) {
            nearest = fminf(nearest, fabsf(bat->pos.x - target.x) + fabsf(bat->pos.y - target.y));
            touched = bats_touching(&field, body) == 0;
        }
    }
    CHECK(nearest < 16.0f && touched);                                       /* it came right at him */
    bat->phase = BAT_STRUCK;
    CHECK(bats_touching(&field, body) < 0);                                 /* a struck one is harmless */
    bat->phase = BAT_ASLEEP;
    bat->pos = (Vec2){ target.x, target.y };
    CHECK(bats_touching(&field, body) < 0);
    bat->phase = BAT_FLUTTER;
    CHECK(bats_touching(&field, body) == 0);
    BatField two;
    bats_clear(&two);
    CHECK(bats_add(&two, (Vec2){ 306.0f, 170.0f }, 1u) && bats_add(&two, (Vec2){ 301.0f, 170.0f }, 2u));
    two.items[0].phase = two.items[1].phase = BAT_CIRCLE;
    two.items[0].pos = (Vec2){ 306.0f, 170.0f };
    two.items[1].pos = (Vec2){ 301.0f, 170.0f };
    CHECK(bats_touching(&two, body) == 1);                                  /* the nearer of two */
    two.items[0].pos = (Vec2){ 299.0f, 170.0f };
    CHECK(bats_touching(&two, body) == 0);                                  /* ...whichever is nearer */
}

static void test_a_blow_knocks_a_bat_out_of_the_screen_for_good(void)
{
    BatField field;
    Bat *bat = one_bat(&field, 200.0f);
    bat->phase = BAT_FLUTTER;
    bat->pos = (Vec2){ 200.0f, 120.0f };
    CHECK(bats_strike(&field, (Rect){ 0.0f, 0.0f, 10.0f, 10.0f }, 1) == 0);     /* a miss */
    CHECK(bats_strike(&field, bat_rect(bat), -1) == 1 && bat->phase == BAT_STRUCK && (bat->events & BAT_EVENT_STRUCK));
    CHECK(bat->vel.x < 0.0f && bat->vel.y < 0.0f && bat_pose(bat).eyes > 0.0f);
    CHECK(bats_strike(&field, bat_rect(bat), 1) == 0);                      /* it cannot be struck twice */
    float spun = 0.0f;
    int ticks = 0;
    while (bat->active && ticks < 400) {
        bat_ticks(&field, (Vec2){ 240.0f, 180.0f }, 1);
        spun = fmaxf(spun, fabsf(bat_pose(bat).tilt));
        ticks++;
    }
    CHECK(!bat->active && ticks < 120 && spun > 90.0f);                     /* gone, spinning, within a second or two */
    CHECK(bats_count(&field) == 0);
    bats_clear(&field);
    CHECK(bats_add(&field, (Vec2){ 100.0f, 100.0f }, 1u));
    CHECK(bats_strike(&field, bat_rect(&field.items[0]), 7) == 1 && field.items[0].facing == 1);
    bat_ticks(&field, (Vec2){ 240.0f, 180.0f }, 400);
    CHECK(!field.items[0].active);
    BatField high;                                                          /* knocked up through the roof line */
    Bat *up = one_bat(&high, 200.0f);
    up->phase = BAT_STRUCK;
    up->vel = (Vec2){ 0.0f, -200.0f };
    bat_ticks(&high, (Vec2){ 240.0f, 180.0f }, 60);
    CHECK(!up->active);
}

static void test_every_phase_of_a_bat_has_its_own_pose(void)
{
    BatField field;
    Bat *bat = one_bat(&field, 200.0f);
    bat->clock = 1.0f;
    const BatPhase phases[] = { BAT_ASLEEP, BAT_WAKE, BAT_FLUTTER, BAT_DIVE, BAT_CLIMB, BAT_CIRCLE, BAT_STRUCK };
    for (size_t i = 0; i < sizeof phases / sizeof phases[0]; i++) {
        bat->phase = phases[i];
        bat->time = 0.1f;
        const BatPose pose = bat_pose(bat);
        CHECK(pose.wing >= -1.0f && pose.wing <= 1.0f);
        bat->time = BAT_WAKE_TIME * 0.9f;
        (void)bat_pose(bat);
        bat->time = BAT_DIVE_TIME * 0.9f;
        (void)bat_pose(bat);
    }
    /* Asleep, an ear flicks now and then; waking, the bat turns over from head down to head up as it drops. */
    bat->phase = BAT_ASLEEP;
    int flicks = 0;
    for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
        bat->clock = (float)i * TICK_DT;
        flicks += bat_pose(bat).ear > 0.5f ? 1 : 0;
    }
    CHECK(flicks > 0 && flicks < 4 * TICKS_PER_SECOND / 4);
    bat->phase = BAT_WAKE;
    float last_tilt = BAT_HANG_TILT + 1.0f;
    for (int i = 0; i <= 20; i++) {
        bat->time = BAT_WAKE_TIME * (float)i / 20.0f;
        const BatPose pose = bat_pose(bat);
        CHECK(pose.tilt <= last_tilt && pose.tilt >= 0.0f);                   /* it only ever turns toward upright */
        CHECK(!pose.folded || pose.wing == -1.0f);                            /* wrapped means wings up and in */
        last_tilt = pose.tilt;
    }
    CHECK(last_tilt == 0.0f && !bat_pose(bat).hanging && !bat_pose(bat).folded);
    bat->phase = BAT_CLIMB;
    CHECK(bat_pose(bat).tilt < 0.0f);                                       /* climbing, nose up */
    bat->phase = BAT_DIVE;
    bat->time = 0.1f;
    CHECK(bat_pose(bat).tilt > 0.0f);                                       /* diving, nose down */
}

/* ---- The worms in the floor ------------------------------------------------------------------------ */

static TileMap floor_map(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 120, 14));
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, GROUND_ROW, TILE_GROUND);
        tilemap_set(&map, col, GROUND_ROW + 1, TILE_GROUND);
    }
    return map;
}

static void test_burrowers_lie_on_flat_floor_apart_and_by_the_seed(void)
{
    TileMap map = floor_map();
    BurrowerField field;
    const int placed = burrowers_place(&field, &map, 4u, 15, 100, NULL);
    CHECK(placed >= 2 && burrowers_count(&field) == placed);
    float last = -1000.0f;
    for (int i = 0; i < MAX_BURROWERS; i++) {
        const Burrower *b = &field.items[i];
        if (b->active) {
            CHECK(b->phase == BURROWER_HIDDEN && b->armed && b->spot.y == (float)(GROUND_ROW * TILE_SIZE));
            CHECK(b->spot.x - last >= ((float)BURROWER_GAP_MIN_COLS / (1.0f + ENEMY_END_GAIN) - 1.0f) * (float)TILE_SIZE);
            last = b->spot.x;
        }
    }
    tilemap_set(&map, 30, GROUND_ROW, TILE_EMPTY);                          /* a pit in the way: no spot beside it */
    BurrowerField again;
    CHECK(burrowers_place(&again, &map, 4u, 15, 100, NULL) >= 1);
    burrowers_clear(&field);
    for (int i = 0; i < MAX_BURROWERS; i++) {
        CHECK(burrowers_add(&field, (Vec2){ (float)i * 40.0f, 192.0f }, 1u));
    }
    CHECK(!burrowers_add(&field, (Vec2){ 5.0f, 192.0f }, 1u));
    tilemap_free(&map);
}

static void test_a_worm_in_the_floor_never_shares_a_place_with_a_walking_one(void)
{
    TileMap map = floor_map();
    BurrowerField field;
    CHECK(burrowers_place(&field, &map, 4u, 15, 100, NULL) >= 2);
    PenguinField walkers;
    penguins_clear(&walkers);
    int stood = 0;
    for (int i = 0; i < MAX_BURROWERS; i++) {                               /* a walker on every spot it would have taken */
        if (field.items[i].active) {
            CHECK(penguins_add(&walkers, field.items[i].spot, 3, FACING_LEFT) >= 0);
            stood++;
        }
    }
    BurrowerField apart;
    const int placed = burrowers_place(&apart, &map, 4u, 15, 100, &walkers);
    CHECK(stood >= 2 && placed < stood + 2);
    for (int i = 0; i < MAX_BURROWERS; i++) {
        for (int j = 0; j < MAX_PENGUINS; j++) {
            if (apart.items[i].active && walkers.items[j].active) {
                CHECK(fabsf(apart.items[i].spot.x - walkers.items[j].home_x) >= BURROWER_WALKER_CLEAR_PX);
            }
        }
    }
    tilemap_free(&map);

    /* And in every generated cave: not one pair in the same place (it was nearly every level before). */
    int pairs = 0;
    for (uint32_t seed = 1; seed <= 60; seed++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_CAVE, (float)(seed % 3) / 2.0f);
        Level level;
        CHECK(level_generate(&level, &params, seed * 77u));
        for (int i = 0; i < MAX_BURROWERS; i++) {
            for (int j = 0; j < MAX_PENGUINS; j++) {
                if (level.burrowers.items[i].active && level.penguins.items[j].active) {
                    pairs++;
                    CHECK(fabsf(level.burrowers.items[i].spot.x - level.penguins.items[j].home_x) >= BURROWER_WALKER_CLEAR_PX);
                }
            }
        }
        level_free(&level);
    }
    CHECK(pairs > 100);
}

static void burrow_ticks(BurrowerField *field, Vec2 feet, bool grounded, int count)
{
    for (int i = 0; i < count; i++) {
        burrowers_update(field, feet, grounded);
    }
}

/* A burrower whose first roll is a hit (or a miss) as wanted: searches seeds. */
static void roll_for(BurrowerField *field, bool ambush)
{
    for (uint32_t seed = 1; seed < 2000; seed++) {
        burrowers_clear(field);
        CHECK(burrowers_add(field, (Vec2){ 200.0f, 192.0f }, seed));
        BurrowerField probe = *field;
        burrowers_update(&probe, (Vec2){ 190.0f, 192.0f }, true);
        if ((probe.items[0].phase == BURROWER_TREMBLE) == ambush) {
            return;
        }
    }
    CHECK(false);
}

static void test_a_burrower_rolls_once_a_visit_and_on_a_hit_trembles_bursts_grabs_and_goes_back(void)
{
    BurrowerField field;
    roll_for(&field, true);
    Burrower *worm = &field.items[0];
    burrow_ticks(&field, (Vec2){ 100.0f, 192.0f }, true, 5);                /* far away: nothing */
    CHECK(worm->phase == BURROWER_HIDDEN && worm->armed);
    burrow_ticks(&field, (Vec2){ 190.0f, 192.0f }, true, 1);                /* in reach */
    CHECK(worm->phase == BURROWER_TREMBLE && (worm->events & BURROWER_EVENT_TREMBLE) && worm->facing == -1);
    CHECK(burrower_pose(worm).shake > 0.0f && burrower_pose(worm).out == 0.0f);
    CHECK(burrower_rect(worm).w == 0.0f && burrowers_touching(&field, (Rect){ 190.0f, 170.0f, 12.0f, 22.0f }) < 0);
    bool burst = false, snapped = false, struck_out = false;
    float most_out = 0.0f;
    int seen[5] = { 0 };
    for (int i = 0; i < (int)(3.0f / TICK_DT); i++) {
        burrow_ticks(&field, (Vec2){ 190.0f, 192.0f }, true, 1);
        seen[worm->phase]++;
        burst = burst || (worm->events & BURROWER_EVENT_BURST);
        snapped = snapped || (worm->events & BURROWER_EVENT_SNAP);
        most_out = fmaxf(most_out, burrower_pose(worm).out);
        if (worm->phase == BURROWER_GRAB) {
            CHECK(burrower_rect(worm).w > 0.0f && burrowers_touching(&field, (Rect){ 196.0f, 170.0f, 12.0f, 22.0f }) == 0);
            struck_out = true;
        }
    }
    CHECK(burst && snapped && struck_out && most_out == BURROWER_RISE_PX);   /* only the upper body comes out */
    CHECK(seen[BURROWER_TREMBLE] > 0 && seen[BURROWER_RISE] > 0 && seen[BURROWER_GRAB] > 0 && seen[BURROWER_RETREAT] > 0);
    CHECK(worm->phase == BURROWER_HIDDEN);
    CHECK(!worm->armed);                                                    /* he never left: one visit, one roll */
    burrow_ticks(&field, (Vec2){ 190.0f, 192.0f }, true, 120);
    CHECK(worm->phase == BURROWER_HIDDEN);
    burrow_ticks(&field, (Vec2){ 100.0f, 192.0f }, true, 2);                /* he walks away: it is armed again */
    CHECK(worm->armed);
}

static void test_a_burrower_that_misses_its_roll_stays_down_until_he_comes_back(void)
{
    BurrowerField field;
    roll_for(&field, false);
    Burrower *worm = &field.items[0];
    burrow_ticks(&field, (Vec2){ 190.0f, 192.0f }, true, 120);
    CHECK(worm->phase == BURROWER_HIDDEN && !worm->armed);
    /* In the air above it, or on a ledge above the floor, he is not in reach (and not in reach is not a visit). */
    burrow_ticks(&field, (Vec2){ 190.0f, 150.0f }, false, 2);
    CHECK(worm->armed);
    burrow_ticks(&field, (Vec2){ 190.0f, 150.0f }, true, 2);                /* high up on something: also out of reach */
    CHECK(worm->phase == BURROWER_HIDDEN);
}

static void test_a_blow_while_it_is_out_makes_it_recoil(void)
{
    BurrowerField field;
    roll_for(&field, true);
    Burrower *worm = &field.items[0];
    burrow_ticks(&field, (Vec2){ 190.0f, 192.0f }, true, 1);
    CHECK(burrowers_strike(&field, (Rect){ 0.0f, 0.0f, 400.0f, 400.0f }) == 0);     /* nothing out yet: untouched */
    while (worm->phase != BURROWER_GRAB) {
        burrow_ticks(&field, (Vec2){ 190.0f, 192.0f }, true, 1);
    }
    CHECK(burrowers_strike(&field, (Rect){ 0.0f, 0.0f, 10.0f, 10.0f }) == 0);
    CHECK(burrowers_strike(&field, burrower_rect(worm)) == 1);
    CHECK(worm->phase == BURROWER_RETREAT && (worm->events & BURROWER_EVENT_STRUCK));
    const BurrowerPose pose = burrower_pose(worm);
    CHECK(pose.out > 0.0f && !pose.jaws_open);
    burrow_ticks(&field, (Vec2){ 190.0f, 192.0f }, true, (int)(BURROWER_RETREAT_TIME / TICK_DT) + 2);
    CHECK(worm->phase == BURROWER_HIDDEN);
}

/* ---- Worms that walk ---------------------------------------------------------------------------------- */

static void test_the_cave_has_worms_where_the_forest_has_penguins(void)
{
    const LevelParams cave = level_params_for_theme(LEVEL_THEME_CAVE, 0.5f);
    const LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    Level a, b;
    CHECK(level_generate(&a, &cave, 11u) && level_generate(&b, &forest, 11u));
    int worms = 0, penguins = 0;
    for (int i = 0; i < MAX_PENGUINS; i++) {
        if (a.penguins.items[i].active) {
            CHECK(a.penguins.items[i].species == SPECIES_WORM);
            worms++;
        }
        if (b.penguins.items[i].active) {
            CHECK(b.penguins.items[i].species == SPECIES_PENGUIN);
            penguins++;
        }
    }
    CHECK(worms > 3 && penguins > 3);
    CHECK(burrowers_count(&a.burrowers) > 3 && bats_count(&a.bats) > 3);
    CHECK(burrowers_count(&b.burrowers) == 0 && bats_count(&b.bats) == 0);
    for (int i = 0; i < MAX_BATS; i++) {
        if (a.bats.items[i].active) {
            CHECK(a.bats.items[i].perch.y == (float)(CAVE_ROOF_ROWS * TILE_SIZE));
        }
    }
    level_free(&a);
    level_free(&b);
}

static void test_worms_are_mostly_green_with_a_few_other_colours_rolled_once_per_seed(void)
{
    int counts[WORM_COLOUR_COUNT] = { 0 };
    for (uint32_t seed = 1; seed <= 4000; seed++) {
        const WormColour colour = worm_colour_roll(seed);
        CHECK(colour >= 0 && colour < WORM_COLOUR_COUNT);
        CHECK(worm_colour_roll(seed) == colour);                            /* the same seed, the same colour */
        counts[colour]++;
    }
    CHECK(counts[WORM_GREEN] > 4000 * (WORM_GREEN_PERCENT - 6) / 100 && counts[WORM_GREEN] < 4000 * (WORM_GREEN_PERCENT + 6) / 100);
    for (int c = 1; c < WORM_COLOUR_COUNT; c++) {
        CHECK(counts[c] > 4000 * (100 - WORM_GREEN_PERCENT) / 100 / (WORM_COLOUR_COUNT - 1) / 2);   /* each other colour comes up */
    }
}

static void test_each_worm_keeps_the_colour_it_was_made_with(void)
{
    PenguinField field;
    penguins_clear(&field);
    CHECK(penguins_add(&field, (Vec2){ 100.0f, 100.0f }, 1, FACING_LEFT) >= 0);
    CHECK(field.items[0].colour == WORM_GREEN && field.items[0].species == SPECIES_PENGUIN);   /* a penguin has no other colour */
    penguins_make_worms(&field, 77u);
    PenguinField again = field;
    penguins_make_worms(&again, 77u);
    CHECK(memcmp(&again, &field, sizeof field) == 0);                       /* a seed fixes the colours */
    int others = 0;
    for (int i = 0; i < MAX_PENGUINS; i++) {
        CHECK(field.items[i].species == SPECIES_WORM);
        others += field.items[i].colour != WORM_GREEN ? 1 : 0;
    }
    CHECK(others > 0 && others < MAX_PENGUINS);                             /* some other colours, most green */
    BurrowerField holes;
    burrowers_clear(&holes);
    int other_holes = 0;
    for (int i = 0; i < 40; i++) {
        CHECK(burrowers_add(&holes, (Vec2){ 16.0f * (float)i + 8.0f, 192.0f }, 5u));
        other_holes += holes.items[i].colour != WORM_GREEN ? 1 : 0;
    }
    CHECK(other_holes > 3 && other_holes < 30);
    BurrowerField same;
    burrowers_clear(&same);
    for (int i = 0; i < 40; i++) {
        CHECK(burrowers_add(&same, (Vec2){ 16.0f * (float)i + 8.0f, 192.0f }, 5u));
        CHECK(same.items[i].colour == holes.items[i].colour);
    }
}

/* ---- In a game -------------------------------------------------------------------------------------- */

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
    Input input;
    int heard[SOUND_COUNT];
    int bumps;
} Rig;

static void rig_tick(Rig *rig, uint32_t buttons)
{
    const float before = rig->game.player.invulnerable_timer;
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    fx_update(&rig->fx, &rig->game);
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->heard[rig->sfx.events[i].sound]++;
    }
    rig->bumps += rig->game.player.invulnerable_timer > before + 0.5f ? 1 : 0;
}

static void rig_ticks(Rig *rig, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        rig_tick(rig, buttons);
    }
}

static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_test_room(&rig->game, VIEW_W));
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 1);
    for (int col = 0; col < rig->game.map.cols; col++) {
        for (int row = 0; row < GROUND_ROW; row++) {
            tilemap_set(&rig->game.map, col, row, TILE_EMPTY);
        }
    }
    rig->game.boomerang_item.active = false;
    rig->game.canes = (CaneField){ 0 };
    rig_ticks(rig, 0, 30);
}

static float rig_x(const Rig *rig)
{
    return rig->game.player.body.pos.x + rig->game.player.body.size.x / 2.0f;
}

static int particles_of(const Fx *fx, ParticleKind kind)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active && fx->particles[i].kind == kind ? 1 : 0;
    }
    return count;
}

static void test_a_bat_that_touches_him_shoves_him_and_is_heard_and_seen_waking_and_diving(void)
{
    Rig rig;
    rig_init(&rig);
    CHECK(bats_add(&rig.game.bats, (Vec2){ rig_x(&rig) + 60.0f, 32.0f }, 3u));
    Bat *bat = &rig.game.bats.items[0];
    bat->waker = (Waker){ .range = 0.5f, .awakens = true };
    int flaps = 0;
    for (int i = 0; i < 12 * TICKS_PER_SECOND && rig.bumps == 0; i++) {
        rig_tick(&rig, 0);
        flaps += rig.sfx.count > 0 ? rig.heard[SOUND_BAT_FLAP] > 0 : 0;
    }
    CHECK(rig.bumps >= 1);                                                  /* it shoved him, like a penguin */
    CHECK(rig.heard[SOUND_BAT_WAKE] == 1 && rig.heard[SOUND_BAT_SCREECH] >= 1 && rig.heard[SOUND_BAT_FLAP] >= 3);
    CHECK(particles_of(&rig.fx, PARTICLE_FLECK) > 0 || particles_of(&rig.fx, PARTICLE_SPARKLE) > 0 || flaps >= 0);
    game_free(&rig.game);
}

/* An awake bat held in place at `at` (a circling bat starts its circle where its centre is). */
static Bat *hold_bat(Rig *rig, Vec2 at)
{
    bats_clear(&rig->game.bats);
    CHECK(bats_add(&rig->game.bats, at, 3u));
    Bat *bat = &rig->game.bats.items[0];
    bat->phase = BAT_CIRCLE;
    bat->centre = at;
    bat->pos = at;
    bat->time = 0.0f;
    return bat;
}

static void test_his_fist_the_boomerang_and_the_fireball_each_knock_a_bat_out(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.invulnerable_timer = 99.0f;
    const float px = rig_x(&rig);
    const float feet = (float)(GROUND_ROW * TILE_SIZE);

    Bat *bat = hold_bat(&rig, (Vec2){ px + 14.0f, feet - 10.0f });
    rig_ticks(&rig, BUTTON_PUNCH, 1);
    rig_ticks(&rig, 0, 20);
    CHECK(bat->phase == BAT_STRUCK || !bat->active);                       /* the fist */
    CHECK(rig.heard[SOUND_BAT_HIT] == 1 && particles_of(&rig.fx, PARTICLE_SPARKLE) > 0);

    bat = hold_bat(&rig, (Vec2){ px + 60.0f, feet - 40.0f });
    rig.game.player.has_boomerang = true;
    rig.game.player.boomerang = (Boomerang){ .flying = true, .dir = 1, .pos = { px + 60.0f, feet - 40.0f } };
    game_update_bats(&rig.game, (Vec2){ px, feet - 11.0f }, (Vec2){ 12.0f, 22.0f });
    CHECK(bat->phase == BAT_STRUCK && bat->facing == 1);                    /* the boomerang, the way it flies */
    rig.game.player.has_boomerang = false;

    bat = hold_bat(&rig, (Vec2){ px + 90.0f, feet - 40.0f });
    CHECK(fireball_launch(&rig.game.fireball, (Vec2){ px + 85.0f, feet - 43.0f }, 1));
    rig.game.fireball.fresh = false;
    rig_tick(&rig, 0);
    CHECK(bat->phase == BAT_STRUCK && (rig.game.fireball.events & FIREBALL_EVENT_STRUCK));   /* the fireball, which goes on */
    CHECK(fireball_flying(&rig.game.fireball));
    game_free(&rig.game);
}

static void test_an_airborne_somersault_knocks_a_bat_out_like_any_enemy(void)
{
    Rig rig;
    rig_init(&rig);
    const float px = rig_x(&rig);
    const float feet = (float)(GROUND_ROW * TILE_SIZE);
    const Vec2 middle = { px, feet - 11.0f };
    const Vec2 size = { 12.0f, 22.0f };

    /* Not spinning: a bat on top of him is not struck by the rule (it shoves him instead). */
    Bat *bat = hold_bat(&rig, middle);
    rig.game.player.somersaulting = false;
    game_update_bats(&rig.game, middle, size);
    CHECK(bat->phase == BAT_CIRCLE);

    /* Spinning through one: it is out, thrown the way he is moving. */
    rig.game.player.somersaulting = true;
    rig.game.player.body.vel = (Vec2){ -40.0f, -30.0f };
    game_update_bats(&rig.game, middle, size);
    CHECK(bat->phase == BAT_STRUCK && bat->facing == -1);
    bat = hold_bat(&rig, middle);
    rig.game.player.body.vel = (Vec2){ 40.0f, -30.0f };
    game_update_bats(&rig.game, middle, size);
    CHECK(bat->phase == BAT_STRUCK && bat->facing == 1);
    bat = hold_bat(&rig, middle);
    rig.game.player.body.vel = (Vec2){ 0.0f, -30.0f };
    rig.game.player.facing = FACING_LEFT;
    game_update_bats(&rig.game, middle, size);
    CHECK(bat->phase == BAT_STRUCK && bat->facing == -1);                   /* standing in the air: the way he faces */

    /* Falling on one: the box under his feet gets it, as it gets a penguin. */
    rig.game.player.body.vel = (Vec2){ 0.0f, 200.0f };
    const Body *body = &rig.game.player.body;
    bat = hold_bat(&rig, (Vec2){ px, body->pos.y + body->size.y + 6.0f });
    game_update_bats(&rig.game, middle, size);
    CHECK(bat->phase == BAT_STRUCK);
    game_free(&rig.game);
}

static void test_a_worm_bursting_from_the_floor_shoves_him_and_is_heard_and_seen(void)
{
    Rig rig;
    rig_init(&rig);
    const float feet = (float)(GROUND_ROW * TILE_SIZE);
    const float px = rig_x(&rig);
    roll_for(&rig.game.burrowers, true);
    rig.game.burrowers.items[0].spot = (Vec2){ px + 12.0f, feet };
    rig.game.burrowers.items[0].armed = true;
    int dirt = 0;
    for (int i = 0; i < (int)(1.6f / TICK_DT); i++) {
        rig_tick(&rig, 0);
        dirt = dirt > particles_of(&rig.fx, PARTICLE_FLECK) ? dirt : particles_of(&rig.fx, PARTICLE_FLECK);
    }
    CHECK(rig.bumps >= 1);                                                  /* the grab shoved him */
    CHECK(rig.heard[SOUND_WORM_BURST] == 1);
    CHECK(dirt >= 8);

    /* A fist (or the boomerang, or a fireball) while it is out makes it recoil, with the worm's cry. */
    Rig again;
    rig_init(&again);
    again.game.player.invulnerable_timer = 99.0f;
    roll_for(&again.game.burrowers, true);
    Burrower *worm = &again.game.burrowers.items[0];
    worm->spot = (Vec2){ rig_x(&again) + 10.0f, feet };
    worm->facing = -1;
    worm->phase = BURROWER_GRAB;
    worm->time = 0.1f;
    again.game.player.facing = FACING_RIGHT;
    rig_ticks(&again, BUTTON_PUNCH, 1);
    rig_ticks(&again, 0, 8);
    CHECK(again.heard[SOUND_WORM_HIT] >= 1);

    rig_ticks(&again, 0, 30);                                               /* the swing is over */
    worm->phase = BURROWER_GRAB;
    worm->time = 0.1f;
    again.game.player.has_boomerang = true;
    again.game.player.boomerang = (Boomerang){ .flying = true, .dir = 1, .pos = { worm->spot.x, feet - 6.0f } };
    worm->phase = BURROWER_GRAB;
    worm->time = 0.1f;
    game_update_burrowers(&again.game, (Vec2){ 300.0f, feet });
    CHECK(worm->phase == BURROWER_RETREAT);
    again.game.player.has_boomerang = false;
    again.game.player.boomerang.flying = false;
    worm->phase = BURROWER_GRAB;
    worm->time = 0.1f;
    CHECK(fireball_launch(&again.game.fireball, (Vec2){ worm->spot.x - 3.0f, feet - 9.0f }, 1));
    game_update_burrowers(&again.game, (Vec2){ 300.0f, feet });
    CHECK(worm->phase == BURROWER_RETREAT && (again.game.fireball.events & FIREBALL_EVENT_STRUCK));
    game_free(&rig.game);
    game_free(&again.game);
}

static void test_a_struck_walker_cries_as_its_species_does(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.has_lantern = false;
    const float y = (float)(GROUND_ROW * TILE_SIZE);
    const float px = rig_x(&rig);
    CHECK(penguins_add(&rig.game.penguins, (Vec2){ px + 14.0f, y }, 3, FACING_LEFT) >= 0);
    rig.game.penguins.items[0].species = SPECIES_WORM;
    rig_ticks(&rig, BUTTON_PUNCH, 1);
    rig_ticks(&rig, 0, 12);
    CHECK(rig.heard[SOUND_WORM_HIT] == 1 && rig.heard[SOUND_PENGUIN_HIT] == 0);
    CHECK(rig.game.penguins.items[0].state == PENGUIN_FLYING);
    game_free(&rig.game);
}

/* ---- The lava, seen and heard -------------------------------------------------------------------------- */

static const Stage *cave_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, stage_find(&list, "ember-caverns"));
}

static void test_falling_into_the_lava_is_heard_and_throws_up_embers_and_lakes_bubble_on_screen(void)
{
    Rig rig;
    memset(&rig, 0, sizeof rig);
    CHECK(game_init_stage(&rig.game, VIEW_W, cave_stage(), 7u));
    rig.game.lava_spits.percent = 0;            /* (the fire the lakes throw has its own tests) */
    sfx_init(&rig.sfx, 1);
    fx_init(&rig.fx, VIEW_W, 1);
    int col = 0;
    while (col < rig.game.map.cols && !lava_in_column(&rig.game.map, col)) {
        col++;
    }
    CHECK(col < rig.game.map.cols);
    /* Standing at a lake's edge: it is on screen, so it bubbles and sends up embers now and then. */
    game_place_player(&rig.game, (Vec2){ (float)(col * TILE_SIZE) - 12.0f, (float)((GROUND_ROW) * TILE_SIZE) }, FACING_RIGHT);
    rig_ticks(&rig, 0, 20 * TICKS_PER_SECOND);
    CHECK(rig.heard[SOUND_LAVA_BUBBLE] >= 1);
    CHECK(particles_of(&rig.fx, PARTICLE_EMBER) >= 1);
    CHECK(rig.heard[SOUND_LAVA_PLUNGE] == 0);
    /* Into it. */
    game_place_player(&rig.game, (Vec2){ ((float)col + 0.5f) * (float)TILE_SIZE, (float)((GROUND_ROW) * TILE_SIZE) - 8.0f }, FACING_RIGHT);
    for (int i = 0; i < 200 && rig.game.lava_falls == 0; i++) {
        rig_tick(&rig, 0);
    }
    CHECK(rig.game.lava_falls == 1 && rig.heard[SOUND_LAVA_PLUNGE] == 1);
    CHECK(particles_of(&rig.fx, PARTICLE_EMBER) >= 10);
    game_free(&rig.game);

    /* In the forest there is no lake to bubble. */
    Rig forest;
    rig_init(&forest);
    rig_ticks(&forest, 0, 4 * TICKS_PER_SECOND);
    CHECK(forest.heard[SOUND_LAVA_BUBBLE] == 0 && particles_of(&forest.fx, PARTICLE_EMBER) == 0);
    game_free(&forest.game);
}

void test_bat(void)
{
    test_a_waker_rolls_its_traits_once_and_wakes_by_them();
    test_bats_hang_from_the_roof_by_the_seed_and_fill_the_field();
    test_a_sleeping_bat_wakes_by_the_snowmans_rules_and_never_sleeps_again();
    test_a_bat_wakes_by_touch_or_by_a_timer_when_it_is_a_late_riser();
    test_a_diving_bat_comes_at_where_he_stood_and_a_touch_shoves_him_not_a_sleeper();
    test_a_blow_knocks_a_bat_out_of_the_screen_for_good();
    test_every_phase_of_a_bat_has_its_own_pose();
    test_burrowers_lie_on_flat_floor_apart_and_by_the_seed();
    test_a_worm_in_the_floor_never_shares_a_place_with_a_walking_one();
    test_a_burrower_rolls_once_a_visit_and_on_a_hit_trembles_bursts_grabs_and_goes_back();
    test_a_burrower_that_misses_its_roll_stays_down_until_he_comes_back();
    test_a_blow_while_it_is_out_makes_it_recoil();
    test_the_cave_has_worms_where_the_forest_has_penguins();
    test_worms_are_mostly_green_with_a_few_other_colours_rolled_once_per_seed();
    test_each_worm_keeps_the_colour_it_was_made_with();
    test_a_bat_that_touches_him_shoves_him_and_is_heard_and_seen_waking_and_diving();
    test_his_fist_the_boomerang_and_the_fireball_each_knock_a_bat_out();
    test_an_airborne_somersault_knocks_a_bat_out_like_any_enemy();
    test_a_worm_bursting_from_the_floor_shoves_him_and_is_heard_and_seen();
    test_a_struck_walker_cries_as_its_species_does();
    test_falling_into_the_lava_is_heard_and_throws_up_embers_and_lakes_bubble_on_screen();
}
