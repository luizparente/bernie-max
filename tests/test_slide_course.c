/*
 * test_slide_course.c - Glacier Slide's mountain (world/slide_course.h) and the sledge that rides it (world/sledge.h): the brief's numbers (terminal speeds, hop
 * heights and airtimes, the slopes), that the course is a pure function of its seed, its ramps (3..5, the finale last, every flight landing clean), the fairness
 * of what stands on it, the surfaces, and the sledge's three modes, its blow and its blink.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "world/levelgen.h"
#include "world/sledge.h"
#include "world/slide_course.h"
#include "test.h"

#define DEG (3.14159265f / 180.0f)

static SlideCourse *build(uint32_t seed, int density)
{
    SlideCourse *course = slide_course_build(seed, density);
    CHECK(course != NULL);
    return course;
}

static void test_the_brief_gives_these_speeds_and_hops(void)
{
    /* 16.2 / 17.2 / 18.2 / 19.0 / 19.7 m/s on snow at 35..55 degrees */
    static const float k_terminal[5] = { 16.2f, 17.2f, 18.2f, 19.0f, 19.7f };
    static const float k_air[5] = { 1.0f, 1.06f, 1.15f, 1.27f, 1.42f };
    for (int i = 0; i < 5; i++) {
        const float theta = (float)(35 + 5 * i) * DEG;
        CHECK_NEAR(sledge_terminal_speed(theta, SURFACE_SNOW), k_terminal[i], 0.1);
        CHECK(sledge_terminal_speed(theta, SURFACE_ICE) > sledge_terminal_speed(theta, SURFACE_SNOW));       /* ice is faster... */
        CHECK(sledge_terminal_speed(theta, SURFACE_POWDER) < sledge_terminal_speed(theta, SURFACE_SNOW));    /* ...powder slower */
        CHECK_NEAR(sledge_hop_air_time(theta), k_air[i], 0.03);
        CHECK_NEAR(sledge_hop_height(theta), k_air[i], 0.03);                                                /* (height and airtime share a number at the brief's 4 m/s) */
        CHECK(sledge_hop_clearance(theta) > sledge_hop_height(theta));                                       /* the picture lifts it more than the normal's height */
        CHECK(sledge_accel(theta, SURFACE_SNOW, 0.0f) > 5.0f);
        CHECK(sledge_accel(theta, SURFACE_SNOW, sledge_terminal_speed(theta, SURFACE_SNOW)) < 0.01f);        /* and none left at the terminal speed */
    }
    CHECK_NEAR(sledge_terminal_speed(0.9f, SURFACE_CHUTE), 24.2, 0.3);                                       /* the packed-ice chute: about 25 m/s */
    CHECK(sledge_terminal_speed(0.0f, SURFACE_SNOW) == 0.0f);                                                /* where it would not move */
    CHECK(slide_gravity() > 9.0f);
}

static void test_the_slope_keyframes_and_the_drawn_angle(void)
{
    CHECK_NEAR(slide_base_theta(0.0f), 35.0f * DEG, 0.001);
    CHECK_NEAR(slide_base_theta(1.0f), 55.0f * DEG, 0.001);
    float last = slide_base_theta(0.0f);
    for (int i = 0; i <= 200; i++) {
        const float theta = slide_base_theta((float)i / 200.0f);
        CHECK(theta >= 34.9f * DEG && theta <= 55.1f * DEG);                    /* the brief: 35 to 55 degrees */
        CHECK(fabsf(theta - last) < 4.0f * DEG);                                /* eased, never a step */
        last = theta;
    }
    CHECK(slide_base_theta(-1.0f) == slide_base_theta(0.0f) && slide_base_theta(2.0f) == slide_base_theta(1.0f));
    CHECK(slide_display_angle(0.0f) == 0.0f);
    for (int d = 35; d <= 55; d += 5) {
        const float shown = slide_display_angle((float)d * DEG);
        CHECK(shown > 0.0f && shown < (float)d * DEG);                          /* drawn gentler than it is */
        CHECK_NEAR(tanf(shown), SLIDE_DISPLAY_SLOPE * tanf((float)d * DEG), 0.001);
    }
}

static void test_the_course_is_a_pure_function_of_its_seed(void)
{
    SlideCourse *a = build(11u, 100);
    SlideCourse *b = build(11u, 100);
    SlideCourse *c = build(12u, 100);
    SlideCourse *thin = build(11u, 60);
    SlideCourse *thick = build(11u, 150);
    CHECK(a != NULL && b != NULL && c != NULL && thin != NULL && thick != NULL);
    CHECK(memcmp(a, b, sizeof *a) == 0);
    CHECK(memcmp(a, c, sizeof *a) != 0);
    CHECK(a->seed == 11u && a->density_percent == 100);
    CHECK(thin->obstacle_count < a->obstacle_count && a->obstacle_count < thick->obstacle_count);           /* the density scales the obstacles... */
    CHECK(thin->ramp_count >= SLIDE_RAMP_MIN_PICKS && thick->ramp_count >= SLIDE_RAMP_MIN_PICKS);
    slide_course_free(a);
    slide_course_free(b);
    slide_course_free(c);
    slide_course_free(thin);
    slide_course_free(thick);
    slide_course_free(NULL);        /* safe */
}

static void test_the_sections_follow_the_brief_in_order(void)
{
    SlideCourse *course = build(3u, 100);
    CHECK(course->section_x[0] <= course->start_x);
    for (int i = 0; i < SLIDE_SECTION_COUNT; i++) {
        CHECK(course->section_x[i + 1] > course->section_x[i]);
        CHECK(slide_section_at(course, course->section_x[i] + 1.0f) == (SlideSection)i);
    }
    CHECK(slide_section_at(course, course->start_x - 500.0f) == SLIDE_SUMMIT);
    CHECK(slide_section_at(course, course->end_x + 500.0f) == SLIDE_AVALANCHE_RUN);
    CHECK_NEAR(course->avalanche_x, course->section_x[SLIDE_AVALANCHE_RUN], 0.01);
    CHECK(course->finish_x > course->avalanche_x && course->end_x > course->finish_x);
    CHECK_NEAR(slide_progress(course, course->start_x), 0.0, 0.001);
    CHECK_NEAR(slide_progress(course, course->finish_x), 1.0, 0.001);
    CHECK(slide_progress(course, course->start_x - 100.0f) == 0.0f && slide_progress(course, course->end_x) == 1.0f);
    /* 3.4 km of arc, 3.5 minutes at about 16 m/s */
    CHECK(course->samples > 1000 && course->samples <= SLIDE_MAX_SAMPLES);
    slide_course_free(course);
}

static void test_the_ground_is_a_smooth_falling_height_field(void)
{
    SlideCourse *course = build(5u, 100);
    CHECK(slide_ground_y(course, course->start_x - 1000.0f) == slide_ground_y(course, 0.0f));      /* it holds its end values past either end */
    CHECK(slide_ground_y(course, course->end_x + 1.0e6f) == course->y[course->samples - 1]);
    float below = slide_ground_y(course, course->start_x);
    for (float x = course->start_x; x < course->end_x - 4.0f; x += 4.0f) {
        const float y = slide_ground_y(course, x);
        CHECK(y > below - 60.0f);                                                  /* it falls (a ramp's hump aside) */
        CHECK(fabsf(y - slide_ground_y(course, x + 2.0f)) < 14.0f);                 /* and never in a cliff */
        if (slide_ramp_at(course, x) == NULL && slide_ground_surface(course, x) != SURFACE_CREVASSE) {
            CHECK(slide_ground_theta(course, x) > 0.0f);                            /* the real slope falls to the right (a kicker climbs) */
            CHECK(slide_ground_angle(course, x) <= slide_ground_theta(course, x) + 0.001f);
        }
        below = y;
    }
    CHECK(slide_ground_theta(course, course->start_x - 500.0f) == slide_ground_theta(course, course->start_x - 1000.0f));
    CHECK(slide_ground_surface(course, course->start_x - 500.0f) == slide_ground_surface(course, course->start_x));
    CHECK(slide_ground_surface(course, course->finish_x + 60.0f) == SURFACE_CHUTE);                        /* the packed-ice chute past the finale's ramp */
    slide_course_free(course);
}

static void test_ramps_are_three_to_five_and_the_finale_is_always_last(void)
{
    for (uint32_t seed = 1; seed <= 40; seed++) {
        for (int density = 60; density <= 140; density += 40) {
            SlideCourse *course = build(seed, density);
            CHECK(course->ramp_count >= SLIDE_RAMP_MIN_PICKS && course->ramp_count <= SLIDE_RAMP_MAX_PICKS);
            int finales = 0;
            for (int i = 0; i < course->ramp_count; i++) {
                const SlideRamp *ramp = &course->ramps[i];
                finales += ramp->finale ? 1 : 0;
                CHECK(ramp->bench_x < ramp->lip_x && ramp->lip_x < ramp->land_x && ramp->land_x < ramp->end_x);
                CHECK(ramp->banner_x < ramp->bench_x);                                          /* the banner announces it from ahead of the bench */
                CHECK(ramp->alpha >= 24.0f * DEG && ramp->alpha <= 41.0f * DEG);                /* 25 to 40 degrees over the horizontal */
                CHECK(ramp->apex_m > 1.0f && ramp->range_m > 10.0f && ramp->air_s > 0.8f);
                CHECK(ramp->kind < RAMP_KIND_COUNT);
                if (i > 0) {
                    CHECK(ramp->banner_x > course->ramps[i - 1].end_x);                         /* the minimum spacing: one ends before the next is announced */
                }
            }
            CHECK(finales == 1 && course->ramps[course->ramp_count - 1].finale);
            CHECK(course->ramps[course->ramp_count - 1].lip_x > course->avalanche_x);           /* the avalanche's last ramp is in its run */
            CHECK(course->ramps[course->ramp_count - 1].end_x < course->finish_x);
            slide_course_free(course);
        }
    }
}

static void test_the_ramp_lookups(void)
{
    SlideCourse *course = build(2u, 100);
    const SlideRamp *first = &course->ramps[0];
    CHECK(slide_ramp_at(course, first->bench_x - 5.0f) == NULL);
    CHECK(slide_ramp_at(course, (first->bench_x + first->lip_x) / 2.0f) == first);
    CHECK(slide_ramp_at(course, first->lip_x + 1.0f) == NULL);
    CHECK(slide_ramp_ahead(course, course->start_x) == first);
    CHECK(slide_ramp_ahead(course, first->lip_x + 1.0f) == &course->ramps[1]);
    CHECK(slide_ramp_ahead(course, course->end_x) == NULL);
    CHECK(slide_first_obstacle_from(course, course->start_x - 1000.0f) == 0);
    CHECK(slide_first_obstacle_from(course, course->end_x + 1000.0f) == course->obstacle_count);
    const int mid = course->obstacle_count / 2;
    const int at = slide_first_obstacle_from(course, course->obstacles[mid].x);
    CHECK(at <= mid && course->obstacles[at].x >= course->obstacles[mid].x);
    slide_course_free(course);
}

static void test_what_stands_on_the_mountain_is_sorted_sized_and_fair(void)
{
    int kinds[OBSTACLE_KIND_COUNT] = { 0 };
    int hats[3] = { 0 };
    int total = 0;
    for (uint32_t seed = 1; seed <= 40; seed++) {
        SlideCourse *course = build(seed, 100);
        CHECK(course->obstacle_count >= 60 && course->obstacle_count <= SLIDE_MAX_OBSTACLES);
        CHECK(course->coin_count > 40 && course->coin_count <= SLIDE_MAX_COINS);
        CHECK(course->prop_count > 100 && course->prop_count <= SLIDE_MAX_PROPS);
        CHECK(course->zone_count > 2 && course->zone_count <= SLIDE_MAX_ZONES);
        float last = -1.0e9f;
        for (int i = 0; i < course->obstacle_count; i++) {
            const SlideObstacle *ob = &course->obstacles[i];
            CHECK(ob->x >= last && ob->x > course->start_x + 40.0f && ob->x < course->finish_x);
            CHECK(ob->w > 0.0f && ob->h > 0.0f && ob->state == OBSTACLE_STANDING);
            CHECK(ob->kind < OBSTACLE_KIND_COUNT && ob->hat < 3);
            CHECK(slide_ramp_at(course, ob->x) == NULL);                                         /* none on a ramp's bench */
            CHECK(slide_ground_surface(course, ob->x) != SURFACE_PIPE && slide_ground_surface(course, ob->x) != SURFACE_CREVASSE);
            if (ob->kind != OBSTACLE_SNOWMAN) {
                /* a hop at the local slope clears it with a quarter to spare */
                CHECK(ob->h * 1.2f <= sledge_hop_clearance(slide_ground_theta(course, ob->x)) * SLIDE_PX_PER_M);
            } else {
                hats[ob->hat]++;
            }
            if (ob->kind == OBSTACLE_STONE) {
                CHECK(ob->h <= 0.5f * SLIDE_PX_PER_M);                                           /* 0.4 m */
            } else if (ob->kind == OBSTACLE_ROCK) {
                CHECK(ob->h >= 0.7f * SLIDE_PX_PER_M && ob->h <= 1.5f * SLIDE_PX_PER_M);         /* 0.8..1.4 m */
            } else if (ob->kind == OBSTACLE_ICE) {
                CHECK_NEAR(ob->h, 0.8f * SLIDE_PX_PER_M, 1.5);
            }
            kinds[ob->kind]++;
            last = ob->x;
            total++;
        }
        last = -1.0e9f;
        for (int i = 0; i < course->prop_count; i++) {
            CHECK(course->props[i].x >= last);
            last = course->props[i].x;
            CHECK(course->props[i].kind == PROP_PINE || course->props[i].kind == PROP_SIGNPOST);     /* no lift posts, no outcrops: nothing hangs in the air */
            if (course->props[i].kind == PROP_PINE) {
                CHECK(course->props[i].lift >= SLIDE_PINE_FACE_MIN && course->props[i].lift <= SLIDE_PINE_FACE_MAX);      /* in the snow of the hillside */
            } else {
                CHECK(course->props[i].lift == 0.0f);                                                                       /* on the run itself */
            }
        }
        for (int i = 0; i < course->coin_count; i++) {
            CHECK(!course->coins[i].taken && course->coins[i].x > course->start_x && course->coins[i].x < course->end_x);
        }
        slide_course_free(course);
    }
    for (int k = 0; k < OBSTACLE_KIND_COUNT; k++) {
        CHECK(kinds[k] * 100 / total >= 5);                         /* every kind is a real share of the course */
    }
    CHECK(hats[0] > 0 && hats[1] > 0 && hats[2] > 0);               /* some snowmen wear a top hat, some the red Baron's cap, some none */
}

static void test_a_sledge_at_rest_runs_down_to_its_speed_and_hops(void)
{
    SlideCourse *course = build(4u, 100);
    Sledge sledge;
    sledge_init(&sledge, course);
    CHECK(sledge.pos.x == course->start_x && sledge.speed == 0.0f && sledge.mode == SLEDGE_GROUND);
    CHECK(slide_ground_y(course, sledge.pos.x) == sledge.pos.y);
    for (int i = 0; i < 6 * TICKS_PER_SECOND; i++) {
        sledge_update(&sledge, course, false);
    }
    CHECK(sledge.speed > 12.0f && sledge.speed < 17.5f);            /* near the first slope's terminal speed after six seconds */
    CHECK(sledge_horizontal_speed(&sledge) > 100.0f);
    CHECK(sledge_clearance_at(&sledge, course, sledge.pos.x + 20.0f) < 0.2f);      /* on the ground: nothing is cleared */

    /* a hop: up, over the airtime the table gives, and down soft */
    float peak = 0.0f;
    int airborne = 0;
    sledge_update(&sledge, course, true);
    CHECK(sledge.mode == SLEDGE_HOP && (sledge.events & SLEDGE_EVENT_HOP));
    for (int i = 0; i < 4 * TICKS_PER_SECOND && sledge.mode == SLEDGE_HOP; i++) {
        peak = sledge.height > peak ? sledge.height : peak;
        airborne++;
        const bool hopped = sledge.mode == SLEDGE_HOP;
        sledge_update(&sledge, course, true);                        /* a press in the air does nothing: there is no second hop */
        CHECK(!hopped || sledge.mode != SLEDGE_GROUND || (sledge.events & SLEDGE_EVENT_LAND));
    }
    CHECK(sledge.mode == SLEDGE_GROUND && sledge.landing == LANDING_SOFT && (sledge.events & SLEDGE_EVENT_LAND));
    CHECK(sledge.squash > 0.0f);
    CHECK(peak > 0.8f);
    CHECK(fabsf((float)airborne * TICK_DT - sledge_hop_air_time(slide_ground_theta(course, sledge.pos.x))) < 0.25f);
    slide_course_free(course);
}

static void test_a_sledge_that_rides_a_ramp_flies_and_lands_clean(void)
{
    for (uint32_t seed = 1; seed <= 12; seed++) {
        SlideCourse *course = build(seed, 100);
        for (int r = 0; r < course->ramp_count; r++) {
            const SlideRamp *ramp = &course->ramps[r];
            Sledge sledge;
            sledge_init(&sledge, course);
            sledge.pos.x = ramp->bench_x - 260.0f;
            sledge.pos.y = slide_ground_y(course, sledge.pos.x);
            sledge.speed = sledge_terminal_speed(slide_ground_theta(course, sledge.pos.x), SURFACE_SNOW);
            sledge.vel = (Vec2){ sledge.speed * SLIDE_PX_PER_M, 0.0f };
            bool launched = false;
            bool landed = false;
            for (int i = 0; i < 12 * TICKS_PER_SECOND && !landed; i++) {
                sledge_update(&sledge, course, false);
                launched = launched || (sledge.events & SLEDGE_EVENT_LAUNCH) != 0;
                landed = landed || (sledge.events & SLEDGE_EVENT_LAND) != 0;
                CHECK(sledge.mode != SLEDGE_FLIGHT || launched);
            }
            CHECK(launched && landed);
            CHECK(sledge.landing == LANDING_CLEAN || sledge.landing == LANDING_SOFT);               /* the authored catch slope: within 10 degrees of the slope */
            CHECK(sledge.landing_off_deg < 10.0f);
            CHECK(sledge.apex_m > 1.0f);
        }
        slide_course_free(course);
    }
}

static void test_a_blow_costs_speed_then_a_moment_of_safety(void)
{
    SlideCourse *course = build(6u, 100);
    Sledge sledge;
    sledge_init(&sledge, course);
    for (int i = 0; i < 3 * TICKS_PER_SECOND; i++) {
        sledge_update(&sledge, course, false);
    }
    const float before = sledge.speed;
    CHECK(sledge_hit(&sledge, 0.5f));
    CHECK_NEAR(sledge.speed, before * 0.5f, 0.01);
    CHECK(sledge.hit_time > 0.0f && sledge.invulnerable > 0.0f && sledge_blinking(&sledge));
    CHECK(!sledge_hit(&sledge, 0.5f));                                                               /* nothing can hurt it for a moment */
    CHECK_NEAR(sledge.speed, before * 0.5f, 0.01);
    for (int i = 0; i < 3 * TICKS_PER_SECOND; i++) {
        sledge_update(&sledge, course, false);
    }
    CHECK(!sledge_blinking(&sledge) && sledge.hit_time == 0.0f);
    CHECK(sledge_hit(&sledge, 0.8f));                                                                /* and it can be hurt again */
    sledge_throw(&sledge);
    CHECK(sledge.throw_time > 0.0f);
    slide_course_free(course);
}

/* A flight that touches the ground at `off_deg` degrees off the slope's angle, in one tick. */
static SledgeLanding land_at(const SlideCourse *course, float off_deg, float *share_out)
{
    Sledge sledge;
    sledge_init(&sledge, course);
    const float x = course->start_x + 400.0f;
    const float angle = slide_ground_angle(course, x);
    const float a = angle + off_deg * DEG;
    sledge.mode = SLEDGE_FLIGHT;
    sledge.ramp = 0;
    sledge.pos = (Vec2){ x, slide_ground_y(course, x) - 0.2f };
    sledge.launch_pos = sledge.pos;
    sledge.launch_vel = (Vec2){ 300.0f * cosf(a), 300.0f * sinf(a) };
    sledge.flight_time = 0.0f;
    sledge_update(&sledge, course, false);
    CHECK(sledge.mode == SLEDGE_GROUND && (sledge.events & SLEDGE_EVENT_LAND));
    CHECK_NEAR(sledge.landing_off_deg, off_deg, 3.0);
    *share_out = sledge.speed;
    return sledge.landing;
}

static void test_the_landing_is_graded_by_the_angle_it_touches_at(void)
{
    SlideCourse *course = build(8u, 100);
    float clean = 0.0f;
    float rough = 0.0f;
    float hard = 0.0f;
    CHECK(land_at(course, 4.0f, &clean) == LANDING_CLEAN);
    CHECK(land_at(course, 17.0f, &rough) == LANDING_ROUGH);
    CHECK(land_at(course, 35.0f, &hard) == LANDING_HARD);
    CHECK(hard / cosf(35.0f * DEG) < rough / cosf(17.0f * DEG) * 1.01f || hard < rough);      /* the worse the landing, the more speed it costs */
    slide_course_free(course);
}

static void test_a_hop_that_reaches_the_lip_takes_off_with_its_height(void)
{
    SlideCourse *course = build(8u, 100);
    const SlideRamp *ramp = &course->ramps[0];
    Sledge sledge;
    sledge_init(&sledge, course);
    sledge.pos = (Vec2){ ramp->lip_x - 3.0f, slide_ground_y(course, ramp->lip_x - 3.0f) };
    sledge.speed = ramp->v_design;
    sledge.vel = (Vec2){ ramp->v_design * SLIDE_PX_PER_M, 0.0f };
    sledge.mode = SLEDGE_HOP;
    sledge.height = 0.5f;
    sledge.normal_speed = 1.0f;
    bool launched = false;
    for (int i = 0; i < 10 && !launched; i++) {
        sledge_update(&sledge, course, false);
        launched = (sledge.events & SLEDGE_EVENT_LAUNCH) != 0;
    }
    CHECK(launched && sledge.mode == SLEDGE_FLIGHT && sledge.ramp == 0);
    CHECK(sledge.launch_pos.y < ramp->lip_y);                                       /* it leaves from the hop's height, over the lip */
    slide_course_free(course);
}

void test_slide_course(void)
{
    test_the_brief_gives_these_speeds_and_hops();
    test_the_slope_keyframes_and_the_drawn_angle();
    test_the_course_is_a_pure_function_of_its_seed();
    test_the_sections_follow_the_brief_in_order();
    test_the_ground_is_a_smooth_falling_height_field();
    test_ramps_are_three_to_five_and_the_finale_is_always_last();
    test_the_ramp_lookups();
    test_what_stands_on_the_mountain_is_sorted_sized_and_fair();
    test_a_sledge_at_rest_runs_down_to_its_speed_and_hops();
    test_a_sledge_that_rides_a_ramp_flies_and_lands_clean();
    test_a_blow_costs_speed_then_a_moment_of_safety();
    test_the_landing_is_graded_by_the_angle_it_touches_at();
    test_a_hop_that_reaches_the_lip_takes_off_with_its_height();
}
