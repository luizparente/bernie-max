/*
 * test_plane.c - The red biplane Bernie flies (world/plane.h): how the stick moves it (it never flies backwards: LEFT only slows it and slides it left), that it never sits still, how its nose follows where it is
 * going (the user, 2026-12-10: clockwise going down, counter-clockwise going up, nicely animated), its fences and where Bernie's head is.
 */
#include <math.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "test.h"
#include "world/plane.h"

#define VIEW       480.0f           /* the screen, and a sky far longer than any of these flights */
#define WORLD      100000.0f

/* Where on the screen (px from its left edge) the plane's middle is. */
static float screen_x(const Plane *plane)
{
    return plane->pos.x - plane->scroll;
}

/* A plane well into a long sky, its middle 150 px in from the left of the screen. */
static Plane fresh(void)
{
    Plane plane;
    plane_init(&plane, (Vec2){ 5000.0f, 100.0f });
    plane.scroll = 5000.0f - 150.0f;
    return plane;
}

/* One low in the sky, with room to climb a good while before the fence. */
static Plane low(void)
{
    Plane plane = fresh();
    plane.pos.y = PLANE_MAX_Y;
    return plane;
}

/* Flies `seconds` holding `held`, in a long sky. */
static void fly(Plane *plane, uint32_t held, float seconds)
{
    Input input = { held, 0, 0 };
    for (int i = 0; i < (int)(seconds * (float)TICKS_PER_SECOND); i++) {
        plane_update(plane, &input, VIEW, WORLD, false);
    }
}

static void test_it_floats_about_in_all_directions_with_no_input(void)
{
    Plane plane = fresh();
    const Vec2 start = { screen_x(&plane), plane.pos.y };
    float min_x = start.x, max_x = start.x, min_y = start.y, max_y = start.y;
    bool nose_up = false, nose_down = false;
    int moved_left = 0, moved_right = 0, moved_up = 0, moved_down = 0;
    Input none = { 0, 0, 0 };
    for (int i = 0; i < 60 * 40; i++) {
        const Vec2 before = { screen_x(&plane), plane.pos.y };
        plane_update(&plane, &none, VIEW, WORLD, false);
        const float sx = screen_x(&plane);
        min_x = fminf(min_x, sx);
        max_x = fmaxf(max_x, sx);
        min_y = fminf(min_y, plane.pos.y);
        max_y = fmaxf(max_y, plane.pos.y);
        moved_left += sx < before.x;
        moved_right += sx > before.x;
        moved_up += plane.pos.y < before.y;
        moved_down += plane.pos.y > before.y;
        nose_up |= plane_pitch_step(&plane) > 0;
        nose_down |= plane_pitch_step(&plane) < 0;
    }
    CHECK(moved_left > 300 && moved_right > 300 && moved_up > 300 && moved_down > 300);      /* all four ways across the screen, for a good while each */
    CHECK(max_x - min_x > 6.0f && max_y - min_y > 6.0f);                                      /* it really wanders... */
    CHECK(max_x - min_x < 30.0f && max_y - min_y < 30.0f);                                    /* ...but only a little */
    CHECK(nose_up && nose_down);                                                              /* and its nose rocks with it, both ways */
    CHECK(plane.vel.x == 0.0f && plane.vel.y == 0.0f);                                        /* (the stick did none of it) */
    CHECK_NEAR(plane.speed, PLANE_CRUISE_SPEED, 0.001f);                                      /* and it flies on at cruising speed: it never stops */
    CHECK_NEAR(plane.scroll, 5000.0f - 150.0f + PLANE_CRUISE_SPEED * 40.0f, 0.5f);           /* the scene flowed by all the while */
}

static void test_the_weave_does_not_repeat_over_a_minute(void)
{
    Plane a = fresh();
    Plane b = fresh();
    Input none = { 0, 0, 0 };
    for (int i = 0; i < 60 * 8; i++) {
        plane_update(&a, &none, VIEW, WORLD, false);
    }
    for (int i = 0; i < 60 * 17; i++) {
        plane_update(&b, &none, VIEW, WORLD, false);
    }
    CHECK(fabsf(a.drift.x - b.drift.x) > 0.01f || fabsf(a.drift.y - b.drift.y) > 0.01f);
}

static void test_each_key_is_a_speed_and_a_slide_and_none_of_them_goes_backwards(void)
{
    Plane plane = fresh();
    fly(&plane, BUTTON_RIGHT, 2.0f);
    CHECK_NEAR(plane.speed, PLANE_FORWARD_SPEED, 0.001f);               /* full throttle... */
    CHECK_NEAR(plane.vel.x, PLANE_SLIDE_RIGHT_SPEED, 0.001f);          /* ...and the sprite slides right */
    CHECK_NEAR(plane_throttle(&plane), 1.0f, 0.001f);
    fly(&plane, 0u, 2.0f);
    CHECK_NEAR(plane.speed, PLANE_CRUISE_SPEED, 0.001f);               /* let go: cruising speed, not a stop */
    CHECK_NEAR(plane_throttle(&plane), 0.0f, 0.001f);
    fly(&plane, BUTTON_LEFT, 2.0f);
    CHECK_NEAR(plane.speed, PLANE_SLOW_SPEED, 0.001f);                 /* throttled right back: half the pace, still forwards */
    CHECK_NEAR(plane.vel.x, -PLANE_SLIDE_LEFT_SPEED, 0.001f);          /* the sprite slides left */
    CHECK_NEAR(plane_throttle(&plane), -1.0f, 0.001f);
    CHECK(plane.cmd_x == -1 && plane.speed > 0.0f);
    CHECK(PLANE_SLOW_SPEED < PLANE_CRUISE_SPEED && PLANE_CRUISE_SPEED < PLANE_FORWARD_SPEED);
    CHECK(PLANE_SLOW_SPEED <= 0.5f * PLANE_CRUISE_SPEED + 0.001f);     /* "much slower" */
    /* Not once, however long LEFT is held, does the plane go back through the sky, even riding the weave the wrong way... */
    Plane back = fresh();
    Input left = { BUTTON_LEFT, 0, 0 };
    float least = 1000.0f;
    for (int i = 0; i < 60 * 30; i++) {
        const float before = back.pos.x;
        plane_update(&back, &left, VIEW, WORLD, false);
        least = fminf(least, back.pos.x - before);
    }
    CHECK(least > 0.0f);
    CHECK(PLANE_SLOW_SPEED - PLANE_SLIDE_LEFT_SPEED - PLANE_DRIFT_SPEED_X > 0.0f);   /* (that is why: the slow flow beats the slide and the weave together) */
    /* ...and the scene keeps flowing on by, more slowly, while it slides to the left edge and stays there. */
    CHECK_NEAR(screen_x(&back), PLANE_EDGE_MARGIN, 0.001f);
    const float scroll = back.scroll;
    fly(&back, BUTTON_LEFT, 2.0f);
    CHECK_NEAR(back.scroll - scroll, PLANE_SLOW_SPEED * 2.0f, 0.5f);
}

static void test_the_speed_eases_between_throttles(void)
{
    Plane plane = fresh();
    Input fwd = { BUTTON_RIGHT, 0, 0 };
    float last = plane.speed;
    float biggest = 0.0f;
    int ticks = 0;
    while (plane.speed < PLANE_FORWARD_SPEED) {
        plane_update(&plane, &fwd, VIEW, WORLD, false);
        biggest = fmaxf(biggest, plane.speed - last);
        last = plane.speed;
        ticks++;
    }
    CHECK(biggest <= PLANE_THROTTLE_ACCEL * TICK_DT + 0.0001f);         /* never a jump */
    CHECK(ticks > 20 && ticks < 60);                                    /* about half a second from cruising to full throttle */
}

static void test_up_and_down_and_a_dive_is_faster_than_a_climb(void)
{
    Plane plane = fresh();
    const float y0 = plane.pos.y;
    fly(&plane, BUTTON_UP, 0.5f);
    CHECK_NEAR(plane.vel.y, -PLANE_CLIMB_SPEED, 0.001f);
    CHECK(plane.pos.y < y0 - 15.0f && plane.cmd_y == -1);
    fly(&plane, BUTTON_DOWN, 1.0f);
    CHECK_NEAR(plane.vel.y, PLANE_DIVE_SPEED, 0.001f);
    CHECK(plane.cmd_y == 1);
    CHECK(PLANE_DIVE_SPEED > PLANE_CLIMB_SPEED);
}

static void test_both_of_a_pair_asks_for_nothing_and_letting_go_glides_to_a_stop(void)
{
    Plane plane = fresh();
    fly(&plane, BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN, 1.0f);
    CHECK(plane.vel.x == 0.0f && plane.vel.y == 0.0f && plane.cmd_x == 0 && plane.cmd_y == 0);
    CHECK_NEAR(plane.speed, PLANE_CRUISE_SPEED, 0.001f);
    fly(&plane, BUTTON_RIGHT, 1.0f);
    fly(&plane, 0u, 0.2f);
    CHECK(plane.vel.x > 0.0f && plane.vel.x < PLANE_SLIDE_RIGHT_SPEED);      /* the slide glides: no instant stop */
    fly(&plane, 0u, 1.2f);
    CHECK(plane.vel.x == 0.0f);                                              /* and is at rest well within the time its drag allows */
}

static void test_turning_round_is_crisper_than_gliding_to_a_stop(void)
{
    Plane glide = fresh();
    Plane turn = fresh();
    fly(&glide, BUTTON_RIGHT, 0.7f);
    fly(&turn, BUTTON_RIGHT, 0.7f);
    int to_rest = 0, to_reverse = 0;
    Input none = { 0, 0, 0 };
    Input back = { BUTTON_LEFT, 0, 0 };
    while (glide.vel.x > 0.0f) {
        plane_update(&glide, &none, VIEW, WORLD, false);
        to_rest++;
    }
    while (turn.vel.x > 0.0f) {
        plane_update(&turn, &back, VIEW, WORLD, false);
        to_reverse++;
    }
    CHECK(to_reverse < to_rest);        /* the engine and the air together stop it sooner than the air alone */
}

static void test_the_sky_has_fences_and_the_plane_loses_the_speed_it_ran_into(void)
{
    Plane plane = fresh();
    fly(&plane, BUTTON_UP, 5.0f);
    CHECK(plane.pos.y >= PLANE_MIN_Y - 0.001f && plane.pos.y <= PLANE_MIN_Y + 2.0f);     /* (the weave may lift it a hair off the fence between two pushes) */
    CHECK(plane.vel.y > -20.0f);                                                          /* the speed it had is gone */
    fly(&plane, BUTTON_DOWN, 5.0f);
    CHECK(plane.pos.y <= PLANE_MAX_Y + 0.001f && plane.pos.y >= PLANE_MAX_Y - 2.0f);

    /* The screen's fences: the sprite slides to the left edge and the right edge and stays inside them, the scene flowing on under it. */
    Plane left = fresh();
    fly(&left, BUTTON_LEFT, 10.0f);
    CHECK_NEAR(screen_x(&left), PLANE_EDGE_MARGIN, 0.001f);
    CHECK(left.vel.x == 0.0f || left.vel.x < 0.0f);
    Plane right = fresh();
    fly(&right, BUTTON_RIGHT, 10.0f);
    CHECK_NEAR(screen_x(&right), VIEW - PLANE_SCREEN_RIGHT_MARGIN, 0.001f);
    fly(&right, 0u, 10.0f);
    CHECK_NEAR(screen_x(&right), VIEW - PLANE_SCREEN_RIGHT_MARGIN, 8.0f);               /* let go and it stays where it is: it does not drift back */

    /* The end of the sky: the scene stops there, the plane flies on to the right fence of the last screen (and no further). */
    Plane end;
    plane_init(&end, (Vec2){ 4900.0f, 100.0f });
    end.scroll = 4900.0f - 150.0f;
    Input none = { 0, 0, 0 };
    for (int i = 0; i < 60 * 20; i++) {
        plane_update(&end, &none, VIEW, 5300.0f, false);
    }
    CHECK_NEAR(end.scroll, 5300.0f - VIEW, 0.001f);                                     /* the screen reached the end of the sky... */
    CHECK_NEAR(end.pos.x, 5300.0f - PLANE_SCREEN_RIGHT_MARGIN, 0.001f);               /* ...and the plane flew on to the right fence of that last screen */
    /* Leaving: the won stage's plane flies on out of the screen and the sky. */
    Plane out = end;
    Input fwd = { BUTTON_RIGHT, 0, 0 };
    for (int i = 0; i < 60 * 20; i++) {
        plane_update(&out, &fwd, VIEW, 5300.0f, true);
    }
    CHECK_NEAR(out.pos.x, 5300.0f + PLANE_EXIT_MARGIN, 0.001f);
}

static void test_the_nose_goes_down_clockwise_when_it_sinks_and_up_when_it_climbs(void)
{
    Plane dive = fresh();
    fly(&dive, BUTTON_DOWN, 0.4f);
    CHECK(dive.pitch < 0.0f && plane_pitch_step(&dive) < 0);
    CHECK(plane_pitch_degrees(plane_pitch_step(&dive)) < 0.0f);        /* negative = clockwise: the front goes down */
    Plane climb = low();
    fly(&climb, BUTTON_UP, 0.4f);
    CHECK(climb.pitch > 0.0f && plane_pitch_step(&climb) > 0);
    CHECK(plane_pitch_degrees(plane_pitch_step(&climb)) > 0.0f);       /* positive = counter-clockwise: the tip goes up */
    fly(&climb, BUTTON_UP, 0.6f);
    CHECK(plane_pitch_step(&climb) == PLANE_PITCH_STEPS);
    CHECK_NEAR(plane_pitch_degrees(PLANE_PITCH_STEPS), 12.0f, 0.001f);
}

static void test_the_nose_eases_in_with_a_little_overshoot_and_never_snaps(void)
{
    Plane plane = low();
    Input up = { BUTTON_UP, 0, 0 };
    float last = plane.pitch;
    float biggest_jump = 0.0f;
    float peak = 0.0f;
    for (int i = 0; i < 60 * 12 / 10; i++) {
        plane_update(&plane, &up, VIEW, WORLD, false);
        biggest_jump = fmaxf(biggest_jump, fabsf(plane.pitch - last));
        const float vy = plane.vel.y + plane.drift.y;
        const float target = fminf(-vy / PLANE_CLIMB_SPEED * (float)PLANE_PITCH_STEPS, (float)PLANE_PITCH_STEPS);
        peak = fmaxf(peak, plane.pitch - target);        /* how far past where it is heading the nose has swung */
        last = plane.pitch;
    }
    CHECK(biggest_jump < 0.35f);                                    /* under a third of a step in a tick: it turns smoothly */
    CHECK(peak > 0.1f);                                             /* it swings a touch past where it is heading... */
    CHECK(peak < 1.0f);                                             /* ...but only a touch */
    CHECK_NEAR(plane.pitch, (float)PLANE_PITCH_STEPS + 0.0f, 0.6f); /* and settles (the weave rocks it a little) */
    /* Letting go brings it back to level the same way: through every step in between. */
    bool seen[2 * PLANE_PITCH_STEPS + 1] = { false };
    Input none = { 0, 0, 0 };
    for (int i = 0; i < 60 * 2; i++) {
        plane_update(&plane, &none, VIEW, WORLD, false);
        seen[plane_pitch_step(&plane) + PLANE_PITCH_STEPS] = true;
    }
    for (int step = 0; step <= PLANE_PITCH_STEPS; step++) {
        CHECK(seen[step + PLANE_PITCH_STEPS]);
    }
}

static void test_the_head_comes_out_where_the_tilt_puts_it(void)
{
    Plane plane = fresh();
    plane.drift = (Vec2){ 0.0f, 0.0f };
    Vec2 level = plane_neck(&plane);
    CHECK_NEAR(level.x, plane.pos.x + PLANE_NECK_DX, 0.001f);
    CHECK_NEAR(level.y, plane.pos.y + PLANE_NECK_DY, 0.001f);
    plane.pitch = (float)PLANE_PITCH_STEPS;                          /* nose up: what is ahead of the middle rises */
    const Vec2 up = plane_neck(&plane);
    CHECK(up.y < level.y);
    plane.pitch = -(float)PLANE_PITCH_STEPS;
    const Vec2 down = plane_neck(&plane);
    CHECK(down.y > level.y);
    const float turn = 12.0f * 3.14159265f / 180.0f;
    CHECK_NEAR(up.y, plane.pos.y - PLANE_NECK_DX * sinf(turn) + PLANE_NECK_DY * cosf(turn), 0.001f);
}

static void test_throttle_and_the_hitbox(void)
{
    Plane plane = fresh();
    plane.speed = PLANE_FORWARD_SPEED;
    CHECK_NEAR(plane_throttle(&plane), 1.0f, 0.001f);
    plane.speed = PLANE_SLOW_SPEED;
    CHECK_NEAR(plane_throttle(&plane), -1.0f, 0.001f);
    plane.speed = PLANE_CRUISE_SPEED;
    CHECK_NEAR(plane_throttle(&plane), 0.0f, 0.001f);
    const Rect box = plane_rect(&plane);
    CHECK_NEAR(box.x + box.w / 2.0f, plane.pos.x, 0.001f);
    CHECK_NEAR(box.y + box.h / 2.0f, plane.pos.y, 0.001f);
    CHECK_NEAR(box.w, 2.0f * PLANE_HALF_W, 0.001f);
}

static void test_the_parked_plane_stands_on_the_ice_beside_its_goal_tile(void)
{
    const Vec2 middle = plane_parked_middle(40, 12);
    CHECK_NEAR(middle.x, 40.0f * (float)TILE_SIZE + (float)TILE_SIZE / 2.0f + PLANE_PARKED_MIDDLE_DX, 0.001f);
    CHECK_NEAR(middle.y, 12.0f * (float)TILE_SIZE + PLANE_PARKED_MIDDLE_DY, 0.001f);
    CHECK(middle.y < 12.0f * (float)TILE_SIZE);                 /* above the ice it stands on... */
    CHECK(middle.x > 40.0f * (float)TILE_SIZE);                 /* ...with its tail at the goal line and the rest of it in front */
    const Vec2 further = plane_parked_middle(41, 11);
    CHECK_NEAR(further.x - middle.x, (float)TILE_SIZE, 0.001f);
    CHECK_NEAR(middle.y - further.y, (float)TILE_SIZE, 0.001f);
}

void test_plane(void)
{
    test_the_parked_plane_stands_on_the_ice_beside_its_goal_tile();
    test_it_floats_about_in_all_directions_with_no_input();
    test_the_weave_does_not_repeat_over_a_minute();
    test_each_key_is_a_speed_and_a_slide_and_none_of_them_goes_backwards();
    test_the_speed_eases_between_throttles();
    test_up_and_down_and_a_dive_is_faster_than_a_climb();
    test_both_of_a_pair_asks_for_nothing_and_letting_go_glides_to_a_stop();
    test_turning_round_is_crisper_than_gliding_to_a_stop();
    test_the_sky_has_fences_and_the_plane_loses_the_speed_it_ran_into();
    test_the_nose_goes_down_clockwise_when_it_sinks_and_up_when_it_climbs();
    test_the_nose_eases_in_with_a_little_overshoot_and_never_snaps();
    test_the_head_comes_out_where_the_tilt_puts_it();
    test_throttle_and_the_hitbox();
}
