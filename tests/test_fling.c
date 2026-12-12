/*
 * test_fling.c - A struck creature leaves the screen the way a banished penguin does (npc/fling.h): the same arc, never switched off where it can be seen.
 *
 * The user's report was "enemies disappear suddenly once hit": the soldiers, grunts, crushers, jack-in-the-boxes and locomotives were switched off after a timer, in the middle of the
 * screen. Every one of them is tested the same way: strike it, tick it, and when it stops being active it must be out of sight (past the edge of the screen by its width, or fallen
 * out of the level), after a flight that lasted long enough to be seen.
 */
#include <math.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/chugger.h"
#include "npc/fling.h"
#include "npc/grunt.h"
#include "npc/crusher.h"
#include "npc/jumper.h"
#include "npc/trundler.h"
#include "test.h"
#include "world/physics.h"
#include "world/tilemap.h"

#define SCREEN_LEFT   800.0f
#define SCREEN_RIGHT  1280.0f
#define LEVEL_H       224.0f
#define MIDDLE_X      1040.0f
#define FLOOR_Y       (12.0f * (float)TILE_SIZE)
#define MIN_FLIGHT_TICKS 40                                     /* at least two thirds of a second in the air */

static const FlingScreen k_screen = { SCREEN_LEFT, SCREEN_RIGHT, LEVEL_H };

static void flat_map(TileMap *map)
{
    CHECK(tilemap_init(map, 120, 14));
    for (int col = 0; col < 120; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

static bool out_of_sight(const Body *body)
{
    const float cx = body->pos.x + body->size.x / 2.0f;
    return cx < SCREEN_LEFT - body->size.x || cx > SCREEN_RIGHT + body->size.x || body->pos.y > LEVEL_H + body->size.y;
}

static void test_the_launch_aims_the_arc_past_the_edge_of_the_screen(void)
{
    const float flight = 2.0f * FLING_SPEED_Y / FLING_GRAVITY;
    Vec2 right = fling_launch(MIDDLE_X, 1, k_screen);
    CHECK_NEAR(right.x * flight, SCREEN_RIGHT - MIDDLE_X + FLING_MARGIN_PX, 0.01f);          /* it lands the margin past the edge it was struck toward */
    CHECK(right.y == -FLING_SPEED_Y);
    Vec2 left = fling_launch(MIDDLE_X, -1, k_screen);
    CHECK_NEAR(left.x * flight, -(MIDDLE_X - SCREEN_LEFT + FLING_MARGIN_PX), 0.01f);
    CHECK(fling_launch(MIDDLE_X, 0, k_screen).x > 0.0f && fling_launch(MIDDLE_X, 5, k_screen).x > 0.0f && fling_launch(MIDDLE_X, -7, k_screen).x < 0.0f);   /* only the side counts */
    const Vec2 close = fling_launch(SCREEN_RIGHT + 500.0f, 1, k_screen);                       /* already past the edge: still at least the minimum range */
    CHECK_NEAR(close.x * flight, FLING_MIN_RANGE_PX, 0.01f);
    const Vec2 nowhere = fling_launch(MIDDLE_X, 1, (FlingScreen){ 0.0f, 0.0f, 0.0f });          /* no screen known */
    CHECK_NEAR(nowhere.x * flight, FLING_DEFAULT_RANGE_PX, 0.01f);
}

static void test_the_flight_goes_through_everything_and_ends_only_out_of_sight(void)
{
    Body body = { .pos = { MIDDLE_X, 100.0f }, .size = { 12.0f, 16.0f }, .vel = fling_launch(MIDDLE_X + 6.0f, 1, k_screen) };
    float timer = 0.0f;
    int ticks = 0;
    const float y0 = body.pos.y;
    bool rose = false;
    while (fling_step(&body, &timer, k_screen) && ticks < 400) {
        rose = rose || body.pos.y < y0 - 10.0f;
        CHECK(!out_of_sight(&body));                                                            /* every tick it is still there it can be seen... */
        ticks++;
    }
    CHECK(rose && ticks >= MIN_FLIGHT_TICKS && out_of_sight(&body));                            /* ...and it is gone only once it cannot */
    CHECK(body.pos.x > SCREEN_RIGHT - 20.0f);                                                   /* it went the way it was sent */

    Body fell = { .pos = { MIDDLE_X, LEVEL_H + 30.0f }, .size = { 12.0f, 16.0f }, .vel = { 0.0f, 0.0f } };
    float t2 = 0.0f;
    CHECK(!fling_step(&fell, &t2, k_screen));                                                    /* fallen out of the bottom of the level */

    Body slow = { .pos = { MIDDLE_X, 100.0f }, .size = { 12.0f, 16.0f }, .vel = { 0.0f, -FLING_SPEED_Y } };
    float t3 = FLING_MAX_TIME;
    CHECK(!fling_step(&slow, &t3, k_screen));                                                    /* the longest flight there is */

    Body open = { .pos = { MIDDLE_X, 100.0f }, .size = { 12.0f, 16.0f }, .vel = fling_launch(MIDDLE_X, 1, (FlingScreen){ 0.0f, 0.0f, 0.0f }) };
    float t4 = 0.0f;
    int n = 0;
    while (fling_step(&open, &t4, (FlingScreen){ 0.0f, 0.0f, 0.0f }) && n < 400) {               /* no screen and no bottom: the one arc, as a penguin flies */
        n++;
    }
    CHECK(n >= MIN_FLIGHT_TICKS && n < (int)(FLING_MAX_TIME / TICK_DT));
}

/* Ticks a flung creature until it is switched off, checking it is out of sight then; returns the ticks it lasted. */
#define FLY_UNTIL_GONE(ticks, active_expr, body_expr, update_call)                              \
    do {                                                                                          \
        const float start_y = (body_expr).pos.y;                                                  \
        for (int warm = 0; warm < 3; warm++) {                                                    \
            update_call;                                                                          \
        }                                                                                         \
        CHECK((active_expr) && (body_expr).pos.y < start_y - 8.0f);                               /* in the air within three ticks of the blow: it never lies there first */ \
        (ticks) = 3;                                                                              \
        while ((active_expr) && (ticks) < 400) {                                                  \
            update_call;                                                                          \
            (ticks)++;                                                                            \
        }                                                                                         \
        CHECK(!(active_expr) && out_of_sight(&(body_expr)));                                      \
    } while (0)

static void test_a_soldier_hit_or_stomped_flies_out_of_the_screen_whichever_way_and_is_never_switched_off_in_sight(void)
{
    TileMap map;
    flat_map(&map);
    for (int variant = 0; variant < 4; variant++) {                      /* a blow to the right, a blow to the left, a stomp facing right, a stomp facing left */
        TrundlerField field;
        trundlers_clear(&field);
        field.screen = k_screen;
        CHECK(trundlers_add(&field, (Vec2){ MIDDLE_X, FLOOR_Y }, variant < 3 && variant != 1 ? FACING_RIGHT : FACING_LEFT, 5u));
        Trundler *t = &field.items[0];
        if (variant < 2) {
            CHECK(trundlers_strike(&field, trundler_rect(t), variant == 0 ? 1 : -1) == 1);
        } else {
            CHECK(trundlers_stomp(&field, trundler_rect(t)) == 1);
        }
        int ticks;
        FLY_UNTIL_GONE(ticks, t->active, t->body, trundlers_update(&field, &map));
        CHECK(ticks >= MIN_FLIGHT_TICKS);
        CHECK((variant == 0 || variant == 2) ? t->body.pos.x > SCREEN_RIGHT : t->body.pos.x < SCREEN_LEFT);
    }
    tilemap_free(&map);
}

static void test_a_grunt_hit_or_stomped_flies_out_of_the_screen_and_is_never_switched_off_in_sight(void)
{
    TileMap map;
    flat_map(&map);
    for (int variant = 0; variant < 3; variant++) {
        GruntField field;
        grunts_clear(&field);
        field.screen = k_screen;
        CHECK(grunts_add(&field, (Vec2){ MIDDLE_X, FLOOR_Y }, FACING_RIGHT, 3u));
        Grunt *g = &field.items[0];
        if (variant == 2) {
            CHECK(grunts_stomp(&field, grunt_rect(g)) == 1);
        } else {
            CHECK(grunts_strike(&field, grunt_rect(g), variant == 0 ? 1 : -1) == 1);
        }
        int ticks;
        FLY_UNTIL_GONE(ticks, g->active, g->body, grunts_update(&field, &map));
        CHECK(ticks >= MIN_FLIGHT_TICKS);
    }
    tilemap_free(&map);
}

static void test_a_broken_crusher_flies_out_of_the_screen_and_is_never_switched_off_in_sight(void)
{
    TileMap map;
    flat_map(&map);
    for (int dir = -1; dir <= 1; dir += 2) {
        CrusherField field;
        crushers_clear(&field);
        field.screen = k_screen;
        CHECK(crushers_add(&field, (Vec2){ MIDDLE_X, FLOOR_Y }, FACING_RIGHT));
        Crusher *c = &field.items[0];
        c->hp = 1;
        CHECK(crushers_hit(&field, crusher_rect(c), dir) == 1 && c->state == CRUSHER_FLUNG);
        int ticks;
        FLY_UNTIL_GONE(ticks, c->active, c->body, crushers_update(&field, &map, 0.0f));
        CHECK(ticks >= MIN_FLIGHT_TICKS);
        CHECK(dir > 0 ? c->body.pos.x > SCREEN_RIGHT : c->body.pos.x < SCREEN_LEFT);
    }
    tilemap_free(&map);
}

static void test_a_knocked_jack_in_the_box_is_flung_away_from_the_blow_and_never_switched_off_in_sight(void)
{
    for (int side = 0; side < 2; side++) {
        JumperField field;
        jumpers_clear(&field);
        field.screen = k_screen;
        CHECK(jumpers_add(&field, (Vec2){ MIDDLE_X, FLOOR_Y }, 4u));
        Jumper *j = &field.items[0];
        j->state = JUMPER_HOLDING;
        const Rect head = jumper_head_rect(j);
        const float blow_x = side == 0 ? head.x : head.x + head.w;                              /* a blow on its left edge, or on its right */
        CHECK(jumpers_strike(&field, (Rect){ blow_x - 1.0f, head.y, 2.0f, head.h }) == 1);
        CHECK(j->dir == (side == 0 ? 1 : -1));                                                  /* away from the blow */
        const float y0 = j->fly.pos.y;
        for (int i = 0; i < 3; i++) {
            jumpers_update(&field, MIDDLE_X);
        }
        CHECK(j->active && j->fly.pos.y < y0 - 8.0f);                                           /* in the air within three ticks of the blow: no lying about first */
        int ticks;
        FLY_UNTIL_GONE(ticks, j->active, j->fly, jumpers_update(&field, MIDDLE_X));
        CHECK(ticks >= MIN_FLIGHT_TICKS);
        CHECK(fabsf(j->feet.x - (j->fly.pos.x + JUMPER_BOX_WIDTH / 2.0f)) < 0.01f);           /* the picture follows the flying crate */
    }
}

static void test_a_beaten_locomotive_is_flung_off_the_way_it_faced_and_never_switched_off_in_sight(void)
{
    for (int facing = 0; facing < 2; facing++) {
        ChuggerField field;
        chuggers_clear(&field);
        field.screen = k_screen;
        CHECK(chuggers_add(&field, MIDDLE_X - 40.0f, FLOOR_Y, facing == 0 ? FACING_RIGHT : FACING_LEFT, 6u));
        Chugger *c = &field.items[0];
        c->hits_left = 1;
        CHECK(chuggers_strike(&field, (Rect){ c->body.pos.x, c->body.pos.y, c->body.size.x, 4.0f }) == 1 && c->state == CHUGGER_DOWN);
        const float y0 = c->body.pos.y;
        for (int i = 0; i < 3; i++) {
            chuggers_update(&field);
        }
        CHECK(c->active && c->body.pos.y < y0 - 8.0f);                                           /* in the air within three ticks of the blow: no lying about first */
        int ticks;
        FLY_UNTIL_GONE(ticks, c->active, c->body, chuggers_update(&field));
        CHECK(ticks >= MIN_FLIGHT_TICKS);
    }
}

void test_fling(void)
{
    test_the_launch_aims_the_arc_past_the_edge_of_the_screen();
    test_the_flight_goes_through_everything_and_ends_only_out_of_sight();
    test_a_soldier_hit_or_stomped_flies_out_of_the_screen_whichever_way_and_is_never_switched_off_in_sight();
    test_a_grunt_hit_or_stomped_flies_out_of_the_screen_and_is_never_switched_off_in_sight();
    test_a_broken_crusher_flies_out_of_the_screen_and_is_never_switched_off_in_sight();
    test_a_knocked_jack_in_the_box_is_flung_away_from_the_blow_and_never_switched_off_in_sight();
    test_a_beaten_locomotive_is_flung_off_the_way_it_faced_and_never_switched_off_in_sight();
}
