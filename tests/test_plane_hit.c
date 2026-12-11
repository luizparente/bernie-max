/*
 * test_plane_hit.c - The plane and the birds (world/plane.h, world/game_birds.h, world/game_flight.h): a bird that touches it throws it off the screen
 * to the left, tumbling; it waits out of sight and glides back in from the left, blinking and safe, steerable up and down from the first; a blinking or
 * thrown plane cannot be hit; Bernie rides it through all of it; a whole sky of birds can still be flown to the gate.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "npc/bird.h"
#include "test.h"
#include "world/game.h"
#include "world/game_birds.h"
#include "world/game_flight.h"
#include "world/game_stage_clear.h"
#include "world/levelgen.h"
#include "world/plane.h"
#include "world/stage.h"

#define VIEW_W 480

static Game start(uint32_t seed, bool empty_sky)
{
    Game game;
    StageList list = stage_list();
    CHECK(game_init_stage(&game, VIEW_W, stage_at(&list, stage_find(&list, "aurora-ridge")), seed));
    if (empty_sky) {
        birds_clear(&game.birds);
    }
    return game;
}

static void tick(Game *game, uint32_t held, int count)
{
    static Input input;
    for (int i = 0; i < count; i++) {
        input_update(&input, held);
        game_update(game, &input);
    }
}

/* A bird already in view on top of the plane, on its way at it. */
static Bird *bird_on_the_plane(Game *game)
{
    birds_clear(&game->birds);
    CHECK(birds_add(&game->birds, (Vec2){ game->plane.pos.x, game->plane.pos.y }, 4u));
    Bird *bird = &game->birds.items[0];
    bird->entered = true;
    bird->aggressive = true;
    bird->size = 1.0f;
    bird->pos = game->plane.pos;
    bird->phase = BIRD_LUNGE;
    bird->vel = (Vec2){ -100.0f, 0.0f };
    return bird;
}

static void test_a_bird_that_touches_the_plane_throws_it_off_to_the_left_spinning(void)
{
    Game game = start(5u, true);
    tick(&game, 0u, 30);
    CHECK(game.plane.state == PLANE_FLYING && plane_hurtable(&game.plane));
    const float hit_y = game.plane.pos.y;
    Bird *bird = bird_on_the_plane(&game);
    tick(&game, 0u, 1);
    CHECK(game.plane.state == PLANE_KNOCKED && (game.plane.events & PLANE_EVENT_KNOCKED) != 0);
    CHECK((bird->events & BIRD_EVENT_BUMP) != 0 && bird->attacked && bird->phase == BIRD_CRUISE);
    CHECK_NEAR(game.plane.hit_y, hit_y, 3.0f);
    CHECK(game.plane.knock_vel.x < 0.0f && game.plane.knock_vel.y < 0.0f);               /* up and to the left, like a struck gull */
    float spin = 0.0f;
    float left = game.plane.pos.x - game.camera.x;
    int ticks = 0;
    while (game.plane.state == PLANE_KNOCKED && ticks < 120) {
        tick(&game, BUTTON_RIGHT | BUTTON_UP, 1);                                        /* the stick does nothing now */
        CHECK(game.plane.pos.x - game.camera.x <= left + 0.01f || game.plane.state != PLANE_KNOCKED);
        left = game.plane.pos.x - game.camera.x;
        if (game.plane.state == PLANE_KNOCKED) {
            CHECK(game.plane.spin >= spin);
            spin = game.plane.spin;
        }
        ticks++;
    }
    CHECK(game.plane.state == PLANE_AWAY && !plane_visible(&game.plane));
    CHECK((float)ticks * TICK_DT <= PLANE_KNOCK_MAX_SECONDS + 0.05f && ticks > 10);
    CHECK(spin > 200.0f && game.plane.spin == 0.0f);                                     /* it tumbled; and the tumble is cleared once it is out of sight */
    CHECK(game.plane.pos.x - game.camera.x < 0.0f || game.plane.pos.y < 0.0f);          /* it is outside the screen */
    game_free(&game);
}

static void test_it_waits_out_of_sight_then_glides_in_from_the_left_blinking_at_the_height_it_was_hit(void)
{
    Game game = start(5u, true);
    tick(&game, 0u, 30);
    (void)bird_on_the_plane(&game);
    const float hit_y = game.plane.pos.y;
    tick(&game, 0u, 1);
    while (game.plane.state != PLANE_AWAY) {
        tick(&game, 0u, 1);
    }
    birds_clear(&game.birds);
    const float scroll = game.plane.scroll;
    tick(&game, 0u, (int)(PLANE_AWAY_SECONDS / TICK_DT) - 2);
    CHECK(game.plane.state == PLANE_AWAY && game.plane.scroll > scroll);                /* the scene flows on while it is away */
    CHECK(game.plane.pos.x - game.camera.x < 0.0f);
    int guard = 0;
    while (game.plane.state == PLANE_AWAY && guard++ < 10) {
        tick(&game, 0u, 1);
    }
    CHECK(game.plane.state == PLANE_RETURNING && (game.plane.events & PLANE_EVENT_BACK) != 0);
    CHECK_NEAR(game.plane.invulnerable, PLANE_INVULNERABLE_TIME, 0.05f);
    CHECK(game.plane.pos.x - game.camera.x < 0.0f && fabsf(game.plane.pos.y - hit_y) < 40.0f);   /* at the left edge, at about the height it was hit */
    bool saw_blink_off = false;
    bool saw_blink_on = false;
    float x = game.plane.pos.x - game.camera.x;
    int steps = 0;
    while (game.plane.state == PLANE_RETURNING && steps < 200) {
        tick(&game, BUTTON_RIGHT | BUTTON_DOWN, 1);                                      /* RIGHT does nothing yet, DOWN is his from the first */
        const float now = game.plane.pos.x - game.camera.x;
        CHECK(now >= x - 0.01f);
        x = now;
        saw_blink_off = saw_blink_off || plane_blink_off(&game.plane);
        saw_blink_on = saw_blink_on || !plane_blink_off(&game.plane);
        steps++;
    }
    CHECK(game.plane.state == PLANE_FLYING && saw_blink_off && saw_blink_on);
    CHECK_NEAR(x, PLANE_RETURN_X, 1.0f);                                                 /* it settles at its place on the screen */
    CHECK(game.plane.pos.y > hit_y + 4.0f);                                              /* and the stick's DOWN moved it on the way in */
    CHECK_NEAR((float)steps * TICK_DT, PLANE_RETURN_SECONDS, 0.05f);
    game_free(&game);
}

static void test_a_blinking_or_thrown_plane_cannot_be_hit_again_until_the_blinking_stops(void)
{
    Game game = start(5u, true);
    tick(&game, 0u, 30);
    (void)bird_on_the_plane(&game);
    tick(&game, 0u, 1);
    CHECK(!plane_hurtable(&game.plane) && !plane_knock(&game.plane));                    /* thrown: not again */
    while (game.plane.state != PLANE_RETURNING) {
        tick(&game, 0u, 1);
    }
    tick(&game, 0u, (int)(PLANE_RETURN_SECONDS / TICK_DT) + 2);
    CHECK(game.plane.state == PLANE_FLYING && game.plane.invulnerable > 0.0f && !plane_hurtable(&game.plane));
    Bird *bird = bird_on_the_plane(&game);
    tick(&game, 0u, 5);
    CHECK(game.plane.state == PLANE_FLYING && !bird->attacked);                          /* a bird goes right through a blinking plane, and does not take it for prey */
    CHECK(!game_knock_plane_with_birds(&game));
    tick(&game, 0u, (int)(PLANE_INVULNERABLE_TIME / TICK_DT));
    CHECK(game.plane.invulnerable == 0.0f && plane_hurtable(&game.plane));
    (void)bird_on_the_plane(&game);
    tick(&game, 0u, 1);
    CHECK(game.plane.state == PLANE_KNOCKED);                                            /* once it stops, it can be hit again */
    game_free(&game);
}

static void test_the_plane_blinks_like_his_respawn_and_is_gone_while_away(void)
{
    Plane plane;
    plane_init(&plane, (Vec2){ 100.0f, 100.0f });
    CHECK(!plane_blink_off(&plane) && plane_visible(&plane));
    int off = 0;
    plane.invulnerable = PLANE_INVULNERABLE_TIME;
    for (int i = 0; i < 100; i++) {
        plane.invulnerable = PLANE_INVULNERABLE_TIME - (float)i * TICK_DT;
        off += plane_blink_off(&plane) ? 1 : 0;
    }
    CHECK(off > 35 && off < 65);                                                         /* about half the ticks, a quick flicker */
    plane.invulnerable = 0.0f;
    plane.state = PLANE_AWAY;
    CHECK(!plane_visible(&plane) && !plane_blink_off(&plane));
    plane.state = PLANE_KNOCKED;
    CHECK(plane_visible(&plane));
}

static void test_bernie_rides_the_plane_through_the_tumble_and_the_return(void)
{
    Game game = start(5u, true);
    tick(&game, 0u, 30);
    (void)bird_on_the_plane(&game);
    tick(&game, 0u, 1);
    int seated = 0;
    int ticks = 0;
    while (ticks < 60 * 4) {
        tick(&game, 0u, 1);
        const Vec2 neck = plane_neck(&game.plane);
        const float head_x = game.player.body.pos.x + 1.0f + game.player.body.size.x / 2.0f;
        seated += fabsf(head_x - neck.x) < 0.01f ? 1 : 0;
        ticks++;
    }
    CHECK(seated == ticks);                                                              /* his body is on the neck every tick, tumbling or away */
    /* The neck moves with the tumble: upside down it is below the middle. */
    Plane plane;
    plane_init(&plane, (Vec2){ 200.0f, 100.0f });
    const Vec2 level = plane_neck(&plane);
    plane.spin = 180.0f;
    const Vec2 upside = plane_neck(&plane);
    CHECK(level.y < plane.pos.y && upside.y > plane.pos.y);
    CHECK_NEAR(plane_angle_degrees(&plane), plane_pitch_degrees(plane_pitch_step(&plane)) + 180.0f, 0.001f);
    game_free(&game);
}

static void test_a_plane_flown_through_the_gate_cannot_be_knocked_and_a_hit_at_the_gate_waits(void)
{
    Game game = start(5u, true);
    game.plane.pos.x = (float)(game.goal_col * TILE_SIZE) - 60.0f;
    game.plane.scroll = game.plane.pos.x - 150.0f;
    tick(&game, BUTTON_RIGHT, 5);
    (void)bird_on_the_plane(&game);
    game.plane.state = PLANE_RETURNING;                                                  /* not flying: it cannot be said to have crossed the line */
    game.plane.pos.x = (float)(game.goal_col * TILE_SIZE) + 20.0f;
    tick(&game, 0u, 1);
    CHECK(!game_stage_cleared(&game));
    game.plane.state = PLANE_FLYING;
    game.plane.invulnerable = 0.0f;
    game.plane.pos.x = (float)(game.goal_col * TILE_SIZE) + 20.0f;
    birds_clear(&game.birds);
    tick(&game, BUTTON_RIGHT, 1);
    CHECK(game_stage_cleared(&game));
    const uint8_t before = game.plane.state;
    (void)bird_on_the_plane(&game);
    tick(&game, BUTTON_RIGHT, 10);
    CHECK(game.plane.state == before);                                                   /* a bird cannot spoil a win */
    game_free(&game);
}

static int hits_on_the_way(uint32_t seed, bool dodge)
{
    Game game = start(seed, false);
    int hits = 0;
    int ticks = 0;
    PlaneState last = PLANE_FLYING;
    while (!game_stage_cleared(&game) && ticks < 60 * 200) {
        uint32_t held = BUTTON_RIGHT;
        if (dodge) {
            /* The dodge: away from the nearest bird in range, up if it is below, down if above. */
            for (int i = 0; i < MAX_BIRDS; i++) {
                const Bird *b = &game.birds.items[i];
                if (b->active && b->entered && fabsf(b->pos.x - game.plane.pos.x) < 150.0f && fabsf(b->pos.y - game.plane.pos.y) < 70.0f) {
                    held |= b->pos.y > game.plane.pos.y ? BUTTON_UP : BUTTON_DOWN;
                    break;
                }
            }
        } else {
            held = 0u;
        }
        tick(&game, held, 1);
        hits += (last != PLANE_KNOCKED && game.plane.state == PLANE_KNOCKED) ? 1 : 0;
        last = game.plane.state;
        ticks++;
    }
    CHECK(game_stage_cleared(&game));                                                    /* however many hits, the sky is always finished */
    game_free(&game);
    return hits;
}

static void test_a_sky_full_of_birds_is_always_finished_and_a_dodging_plane_is_hit_less(void)
{
    int idle = 0;
    int dodger = 0;
    for (uint32_t seed = 1; seed <= 4; seed++) {
        idle += hits_on_the_way(seed, false);
        dodger += hits_on_the_way(seed, true);
    }
    CHECK(idle >= 4 && idle <= 80);                                                      /* a plane that just sits there is hit now and then... */
    CHECK(dodger < idle);                                                                /* ...one that steers away is hit less */
}

static void test_a_point_of_the_plane_turns_with_its_tilt_and_its_tumble(void)
{
    const Vec2 level = plane_turn(0, 10.0f, 0.0f);
    CHECK_NEAR(level.x, 10.0f, 0.001f);
    CHECK_NEAR(level.y, 0.0f, 0.001f);
    const Vec2 up = plane_turn(PLANE_PITCH_STEPS, 10.0f, 0.0f);                          /* nose up is counter-clockwise: the nose rises (y grows downwards) */
    CHECK(up.y < -0.5f && up.x < 10.0f);
    const Vec2 same = plane_turn_degrees(plane_pitch_degrees(PLANE_PITCH_STEPS), 10.0f, 0.0f);
    CHECK_NEAR(up.x, same.x, 0.0001f);
    CHECK_NEAR(up.y, same.y, 0.0001f);
    const Vec2 over = plane_turn_degrees(180.0f, 10.0f, 4.0f);                           /* upside down: the nose is behind and the belly above */
    CHECK_NEAR(over.x, -10.0f, 0.001f);
    CHECK_NEAR(over.y, -4.0f, 0.001f);
}

void test_plane_hit(void)
{
    test_a_point_of_the_plane_turns_with_its_tilt_and_its_tumble();
    test_a_bird_that_touches_the_plane_throws_it_off_to_the_left_spinning();
    test_it_waits_out_of_sight_then_glides_in_from_the_left_blinking_at_the_height_it_was_hit();
    test_a_blinking_or_thrown_plane_cannot_be_hit_again_until_the_blinking_stops();
    test_the_plane_blinks_like_his_respawn_and_is_gone_while_away();
    test_bernie_rides_the_plane_through_the_tumble_and_the_return();
    test_a_plane_flown_through_the_gate_cannot_be_knocked_and_a_hit_at_the_gate_waits();
    test_a_sky_full_of_birds_is_always_finished_and_a_dodging_plane_is_hit_less();
}
