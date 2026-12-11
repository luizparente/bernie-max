/*
 * test_bird.c - Aurora Ridge's evil birds (npc/bird.h): where they are placed and how they thicken, the traits each is rolled once at its making, how they
 * come in, fly by, notice the plane, warn, lunge and are done, what touches what, and the poses the painter needs.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/bird.h"
#include "test.h"

#define PLANE_AT ((Vec2){ 300.0f, 100.0f })

static BirdField g_field;

static int place(uint32_t seed)
{
    const int first = BIRD_START_MARGIN_COLS;
    const int last = SKY_LENGTH_COLS - SKY_GOAL_FROM_END_COLS - BIRD_END_MARGIN_COLS;
    return birds_place(&g_field, seed, first, last);
}

static void test_birds_are_placed_along_the_sky_apart_and_thicken_to_the_end(void)
{
    const int first = BIRD_START_MARGIN_COLS;
    const int last = SKY_LENGTH_COLS - SKY_GOAL_FROM_END_COLS - BIRD_END_MARGIN_COLS;
    int total = 0;
    int first_half = 0;
    int second_half = 0;
    for (uint32_t seed = 1; seed <= 40; seed++) {
        const int placed = place(seed);
        CHECK(placed == birds_count(&g_field) && placed > 20 && placed < MAX_BIRDS);          /* the field is never anywhere near full */
        total += placed;
        for (int i = 0; i < MAX_BIRDS; i++) {
            const Bird *bird = &g_field.items[i];
            if (!bird->active) {
                continue;
            }
            const float col = bird->station.x / (float)TILE_SIZE;
            CHECK(col >= (float)first - (float)BIRD_GANG_SPREAD_X / (float)TILE_SIZE - 0.01f && col <= (float)last + (float)BIRD_GANG_SPREAD_X / (float)TILE_SIZE + 1.0f);
            CHECK(bird->station.y >= BIRD_Y_MIN && bird->station.y <= BIRD_Y_MAX);
            if (col < (float)(first + last) / 2.0f) {
                first_half++;
            } else {
                second_half++;
            }
        }
    }
    CHECK(total / 40 >= 35 && total / 40 <= 80);                    /* about fifty a sky */
    CHECK(second_half > first_half * 11 / 10);                      /* the crowd thickens along it (enemy_ramp.h) */
    CHECK(place(3) == place(3));                                    /* a pure function of the seed... */
    const int a = place(3);
    CHECK(place(4) != a || g_field.items[0].station.x != 0.0f);
    CHECK(place(3) == a);
}

static void test_each_bird_is_rolled_once_with_its_own_size_plumage_and_pace(void)
{
    int palettes[BIRD_PALETTES] = { 0 };
    float smallest = 99.0f;
    float biggest = 0.0f;
    int toward = 0;
    int vicious = 0;
    int count = 0;
    for (uint32_t seed = 1; seed <= 40; seed++) {
        (void)place(seed);
        for (int i = 0; i < MAX_BIRDS; i++) {
            const Bird *bird = &g_field.items[i];
            if (!bird->active) {
                continue;
            }
            CHECK(bird->size >= BIRD_SIZE_MIN && bird->size <= BIRD_SIZE_MAX);
            CHECK(bird->palette >= 0 && bird->palette < BIRD_PALETTES);
            CHECK(bird->speed >= BIRD_SPEED_MIN && bird->speed <= BIRD_SPEED_MAX);
            CHECK((bird->dir == -1 || bird->dir == 1) && bird->facing == bird->dir);
            CHECK(!bird->entered && !bird->attacked && bird->phase == BIRD_CRUISE);
            palettes[bird->palette]++;
            smallest = fminf(smallest, bird->size);
            biggest = fmaxf(biggest, bird->size);
            toward += bird->dir < 0 ? 1 : 0;
            vicious += bird->aggressive ? 1 : 0;
            count++;
        }
    }
    for (int p = 0; p < BIRD_PALETTES; p++) {
        CHECK(palettes[p] > count / (BIRD_PALETTES * 3));           /* every plumage turns up, none rare to nothing */
    }
    CHECK(smallest < BIRD_SIZE_MIN + 0.1f && biggest > BIRD_SIZE_MAX - 0.4f);                 /* the whole range of sizes is seen... */
    CHECK(biggest > 1.5f * smallest);                                                         /* ...a big one is half as big again as a small one */
    const int percent = toward * 100 / count;
    CHECK(percent > BIRD_TOWARD_PERCENT - 8 && percent < BIRD_TOWARD_PERCENT + 8);
    CHECK(vicious * 100 / count > BIRD_ATTACK_PERCENT - 8 && vicious * 100 / count < BIRD_ATTACK_PERCENT + 8);      /* most only fly by */             /* about this share fly at the plane's face */
    /* Small ones are the common ones (the roll is squared). */
    int small = 0;
    for (uint32_t seed = 1; seed <= 40; seed++) {
        (void)place(seed);
        for (int i = 0; i < MAX_BIRDS; i++) {
            small += g_field.items[i].active && g_field.items[i].size < (BIRD_SIZE_MIN + BIRD_SIZE_MAX) / 2.0f ? 1 : 0;
        }
    }
    CHECK(small * 100 / count > 55);
}

static void test_a_full_field_takes_no_more_birds_and_a_clear_one_takes_them_again(void)
{
    birds_clear(&g_field);
    for (int i = 0; i < MAX_BIRDS; i++) {
        CHECK(birds_add(&g_field, (Vec2){ 1000.0f + (float)i, 80.0f }, 5u));
    }
    CHECK(!birds_add(&g_field, (Vec2){ 5.0f, 5.0f }, 5u) && birds_count(&g_field) == MAX_BIRDS);
    birds_clear(&g_field);
    CHECK(birds_count(&g_field) == 0 && birds_add(&g_field, (Vec2){ 5.0f, 5.0f }, 5u));
}

static Bird *one_bird(float station_x, float y, int dir)
{
    birds_clear(&g_field);
    CHECK(birds_add(&g_field, (Vec2){ station_x, y }, 11u));
    Bird *bird = &g_field.items[0];
    bird->dir = dir;
    bird->facing = dir;
    bird->speed = 50.0f;
    bird->bob_phase = 0.0f;
    bird->aggressive = true;
    return bird;
}

static void test_a_bird_waits_in_the_sky_until_the_screen_reaches_it_then_comes_in_at_the_right_edge(void)
{
    Bird *bird = one_bird(2000.0f, 60.0f, -1);
    birds_update(&g_field, PLANE_AT, true, 0.0f, 480.0f);
    CHECK(!bird->entered && bird->events == 0);                       /* the screen is far from it: still only a place in the sky */
    birds_update(&g_field, PLANE_AT, true, 1600.0f, 2080.0f);
    CHECK(bird->entered && (bird->events & BIRD_EVENT_ENTER) != 0);
    CHECK(bird->pos.x > 2080.0f && bird->pos.x < 2080.0f + BIRD_ENTER_MARGIN + 5.0f);          /* just outside the right edge */
    CHECK_NEAR(bird->pos.y, 60.0f, 3.0f);
    birds_update(&g_field, PLANE_AT, true, 1600.0f, 2080.0f);
    CHECK((bird->events & BIRD_EVENT_ENTER) == 0);                    /* (it came in once) */
    for (int i = 0; i < 120; i++) {
        birds_update(&g_field, (Vec2){ -9999.0f, 9999.0f }, true, 1600.0f, 2080.0f);
    }
    CHECK(bird->active && bird->vel.x < 0.0f && bird->facing == -1 && bird->pos.x < 2080.0f);   /* it flies in towards the left */
}

static void test_a_bird_flying_the_other_way_looks_that_way_and_a_far_plane_is_ignored(void)
{
    Bird *bird = one_bird(2000.0f, 60.0f, 1);
    bird->pos = (Vec2){ 1700.0f, 60.0f };
    bird->entered = true;
    for (int i = 0; i < 90; i++) {
        birds_update(&g_field, (Vec2){ 100.0f, 200.0f }, true, 1600.0f, 2080.0f);
    }
    CHECK(bird->vel.x > 0.0f && bird->facing == 1 && bird->phase == BIRD_CRUISE && !bird->attacked);
    int flaps = 0;
    Bird *other = one_bird(2000.0f, 60.0f, -1);
    other->entered = true;
    other->pos = (Vec2){ 1900.0f, 60.0f };
    for (int i = 0; i < 180; i++) {
        birds_update(&g_field, (Vec2){ 100.0f, 200.0f }, true, 1600.0f, 2080.0f);
        flaps += (other->events & BIRD_EVENT_FLAP) != 0 ? 1 : 0;
    }
    CHECK(flaps >= 2 && flaps <= 40);                                   /* it beats its wings now and then (the sound and the feathers follow) */
}

/* Runs a bird in view at the plane's face: how long to the notice, the warning, the strike and the end of it. */
static void test_a_bird_that_comes_close_warns_lunges_once_and_flies_on(void)
{
    Bird *bird = one_bird(2000.0f, 100.0f, -1);
    bird->entered = true;
    bird->pos = (Vec2){ 1900.0f, 100.0f };
    const Vec2 plane = { 1760.0f, 100.0f };
    int notices = 0;
    int lunges = 0;
    float warned_at = -1.0f;
    float lunged_at = -1.0f;
    float done_at = -1.0f;
    for (int i = 0; i < 60 * 8; i++) {
        birds_update(&g_field, plane, true, 1600.0f, 2080.0f);
        const float t = (float)(i + 1) * TICK_DT;
        if ((bird->events & BIRD_EVENT_NOTICE) != 0) {
            notices++;
            warned_at = t;
        }
        if ((bird->events & BIRD_EVENT_LUNGE) != 0) {
            lunges++;
            lunged_at = t;
        }
        if (bird->attacked && done_at < 0.0f) {
            done_at = t;
        }
    }
    CHECK(notices == 1 && lunges == 1);                                 /* it screams once and strikes once... */
    CHECK(warned_at > 0.0f && lunged_at - warned_at >= BIRD_WARN_TIME - 0.05f && lunged_at - warned_at <= BIRD_WARN_TIME + 0.05f);   /* ...half a second after it saw it */
    CHECK(done_at > lunged_at && done_at - lunged_at <= BIRD_LUNGE_TIME + 0.05f);
    CHECK(bird->attacked && bird->phase == BIRD_CRUISE);                /* then it flies by, for good */
    /* A bird that has had its go does not go again, however close the plane. */
    birds_update(&g_field, bird->pos, true, 1600.0f, 2080.0f);
    CHECK(bird->phase == BIRD_CRUISE && (bird->events & BIRD_EVENT_NOTICE) == 0);
}

static void test_the_warning_hangs_wings_flared_and_the_strike_homes_with_a_limited_turn(void)
{
    Bird *bird = one_bird(2000.0f, 100.0f, -1);
    bird->entered = true;
    bird->pos = (Vec2){ 1900.0f, 100.0f };
    const Vec2 plane = { 1800.0f, 100.0f };
    float cruise_speed = fabsf(bird->vel.x);
    bird->vel.x = -bird->speed;
    cruise_speed = bird->speed;
    while (bird->phase != BIRD_WARN) {
        birds_update(&g_field, plane, true, 1600.0f, 2080.0f);
    }
    for (int i = 0; i < 20; i++) {
        birds_update(&g_field, plane, true, 1600.0f, 2080.0f);
    }
    CHECK(fabsf(bird->vel.x) < cruise_speed * 0.6f);                    /* it hangs there, slowing */
    const BirdPose warn = bird_pose(bird);
    CHECK(warn.spread > 0.99f && warn.glare > 0.5f && warn.beak > 0.0f && warn.fold == 0.0f);
    while (bird->phase != BIRD_LUNGE) {
        birds_update(&g_field, plane, true, 1600.0f, 2080.0f);
    }
    CHECK(fabsf(hypotf(bird->vel.x, bird->vel.y) - BIRD_LUNGE_SPEED) < 1.0f);
    const BirdPose lunge = bird_pose(bird);
    CHECK(lunge.fold == 1.0f && lunge.glare > 0.5f && lunge.spread == 0.0f);
    /* Dodged by a plane that darts to the other side: the strike can only turn so fast. */
    const float before = bird->heading;
    birds_update(&g_field, (Vec2){ 1900.0f, 400.0f }, true, 1600.0f, 2080.0f);
    CHECK(fabsf(bird->heading - before) <= BIRD_LUNGE_TURN * 3.14159265f / 180.0f * TICK_DT + 0.0001f);
}

static void test_a_peaceful_bird_flies_by_however_close_the_plane_is(void)
{
    Bird *bird = one_bird(2000.0f, 100.0f, -1);
    bird->aggressive = false;
    bird->entered = true;
    bird->pos = (Vec2){ 1900.0f, 100.0f };
    for (int i = 0; i < 120; i++) {
        birds_update(&g_field, (Vec2){ bird->pos.x - 20.0f, bird->pos.y }, true, 1600.0f, 2080.0f);
        CHECK(bird->phase == BIRD_CRUISE && !bird->attacked);
    }
}

static void test_a_plane_that_cannot_be_hurt_is_not_gone_for_and_neither_is_one_off_screen(void)
{
    Bird *bird = one_bird(2000.0f, 100.0f, -1);
    bird->entered = true;
    bird->pos = (Vec2){ 1900.0f, 100.0f };
    for (int i = 0; i < 60; i++) {
        birds_update(&g_field, (Vec2){ 1850.0f, 100.0f }, false, 1600.0f, 2080.0f);         /* thrown, away or blinking */
    }
    CHECK(bird->phase == BIRD_CRUISE && !bird->attacked);
    bird = one_bird(2000.0f, 100.0f, 1);
    bird->entered = true;
    bird->pos = (Vec2){ 2120.0f, 100.0f };                                                    /* beyond the screen's edge, though close to it */
    birds_update(&g_field, (Vec2){ 2080.0f, 100.0f }, true, 1600.0f, 2080.0f);
    CHECK(bird->phase == BIRD_CRUISE);
}

static void test_a_bird_far_outside_the_screen_is_gone(void)
{
    Bird *bird = one_bird(2000.0f, 100.0f, 1);
    bird->entered = true;
    bird->pos = (Vec2){ 2080.0f + BIRD_LEAVE_MARGIN + 20.0f, 100.0f };
    birds_update(&g_field, PLANE_AT, true, 1600.0f, 2080.0f);
    CHECK(!bird->active && birds_count(&g_field) == 0);
    bird = one_bird(2000.0f, 100.0f, -1);
    bird->entered = true;
    bird->pos = (Vec2){ 1600.0f - BIRD_LEAVE_MARGIN - 20.0f, 100.0f };
    birds_update(&g_field, PLANE_AT, true, 1600.0f, 2080.0f);
    CHECK(!bird->active);
    bird = one_bird(2000.0f, 100.0f, -1);
    bird->entered = true;
    bird->pos = (Vec2){ 1800.0f, (float)SCREEN_H + BIRD_LEAVE_MARGIN + 20.0f };
    birds_update(&g_field, PLANE_AT, true, 1600.0f, 2080.0f);
    CHECK(!bird->active);
    bird = one_bird(2000.0f, 100.0f, -1);
    bird->entered = true;
    bird->pos = (Vec2){ 1800.0f, -BIRD_LEAVE_MARGIN - 20.0f };
    birds_update(&g_field, PLANE_AT, true, 1600.0f, 2080.0f);
    CHECK(!bird->active);
}

static void test_the_nearest_bird_touching_a_box_is_found_and_a_bump_ends_its_strike(void)
{
    birds_clear(&g_field);
    CHECK(birds_add(&g_field, (Vec2){ 100.0f, 100.0f }, 1u) && birds_add(&g_field, (Vec2){ 100.0f, 100.0f }, 2u) && birds_add(&g_field, (Vec2){ 100.0f, 100.0f }, 3u));
    for (int i = 0; i < 3; i++) {
        g_field.items[i].entered = true;
        g_field.items[i].size = 1.0f;
    }
    g_field.items[0].pos = (Vec2){ 100.0f, 100.0f };
    g_field.items[1].pos = (Vec2){ 130.0f, 100.0f };
    g_field.items[2].pos = (Vec2){ 400.0f, 100.0f };
    const Rect body = { 110.0f, 90.0f, 40.0f, 20.0f };                 /* middle x 130 */
    CHECK(birds_touching(&g_field, body) == 1);
    g_field.items[1].entered = false;                                   /* a bird not yet in is not there to touch */
    CHECK(birds_touching(&g_field, body) == 0);
    g_field.items[0].active = false;
    CHECK(birds_touching(&g_field, body) == -1);
    const Rect r = bird_rect(&g_field.items[2]);
    CHECK_NEAR(r.w, BIRD_WIDTH, 0.001f);
    CHECK_NEAR(r.h, BIRD_HEIGHT, 0.001f);
    g_field.items[2].size = 2.0f;
    CHECK_NEAR(bird_rect(&g_field.items[2]).w, 2.0f * BIRD_WIDTH, 0.001f);                   /* the hit box follows the size */
    Bird *hit = &g_field.items[2];
    hit->phase = BIRD_LUNGE;
    bird_bump(hit);
    CHECK((hit->events & BIRD_EVENT_BUMP) != 0 && hit->attacked && hit->phase == BIRD_CRUISE && hit->ruffled == BIRD_RUFFLE_TIME);
    const BirdPose ruffled = bird_pose(hit);
    CHECK(ruffled.beak == 1.0f && ruffled.fold == 0.0f && ruffled.tilt < 0.0f);               /* squawking, wings up */
}

static void test_the_wing_beat_is_slower_for_a_bigger_bird_and_the_pose_follows_it(void)
{
    Bird small = { .size = BIRD_SIZE_MIN };
    Bird big = { .size = BIRD_SIZE_MAX };
    CHECK(bird_flap_seconds(&big) > bird_flap_seconds(&small));
    float least = 9.0f;
    float most = -9.0f;
    for (int i = 0; i < 100; i++) {
        small.clock = (float)i * 0.01f;
        const BirdPose pose = bird_pose(&small);
        least = fminf(least, pose.flap);
        most = fmaxf(most, pose.flap);
        CHECK(pose.spread == 0.0f && pose.fold == 0.0f && pose.beak == 0.0f && pose.glare == 0.0f);
    }
    CHECK(least < -0.4f && most > 0.4f);                                 /* the wings go right up and right down */
    small.vel = (Vec2){ -40.0f, 200.0f };
    CHECK(bird_pose(&small).tilt == 14.0f);                              /* leans into a dive, but not past the limit */
}

void test_bird(void)
{
    test_birds_are_placed_along_the_sky_apart_and_thicken_to_the_end();
    test_each_bird_is_rolled_once_with_its_own_size_plumage_and_pace();
    test_a_full_field_takes_no_more_birds_and_a_clear_one_takes_them_again();
    test_a_bird_waits_in_the_sky_until_the_screen_reaches_it_then_comes_in_at_the_right_edge();
    test_a_bird_flying_the_other_way_looks_that_way_and_a_far_plane_is_ignored();
    test_a_bird_that_comes_close_warns_lunges_once_and_flies_on();
    test_the_warning_hangs_wings_flared_and_the_strike_homes_with_a_limited_turn();
    test_a_peaceful_bird_flies_by_however_close_the_plane_is();
    test_a_plane_that_cannot_be_hurt_is_not_gone_for_and_neither_is_one_off_screen();
    test_a_bird_far_outside_the_screen_is_gone();
    test_the_nearest_bird_touching_a_box_is_found_and_a_bump_ends_its_strike();
    test_the_wing_beat_is_slower_for_a_bigger_bird_and_the_pose_follows_it();
}
