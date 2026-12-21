#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "player/player.h"
#include "player/player_recoil.h"
#include "player/player_snow.h"
#include "test.h"
#include "core/tuning.h"

/*
 * A small world for exercising Bernie:
 *   - flat floor (rows 12-13)
 *   - a ledge at columns 0-3 (row 8, top y = 128) he can walk off
 *   - a low bar (row 10, columns 8-9) leaving a one-tile gap above the floor
 *   - a stack of two presents at column 12 (rows 10-11)
 *   - a floating present at column 14 (row 8) to bump from underneath
 */
static const char *const k_world[] = {
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "BBBB..........X.",
    "................",
    "........BB..X...",
    ".P..........X...",
    "################",
    "################",
};
#define WORLD_ROWS ((int)(sizeof k_world / sizeof k_world[0]))

typedef struct Fixture {
    TileMap map;
    Vec2 spawn;
    Player player;
    CaneField canes;
    PenguinField penguins;
    ProjectilePool projectiles;
    DebrisPool debris;
    Input input;
} Fixture;

static void fixture_init(Fixture *fx)
{
    CHECK(tilemap_load_ascii(&fx->map, k_world, WORLD_ROWS, &fx->spawn));
    player_init(&fx->player, fx->spawn);
    canes_clear(&fx->canes);
    penguins_clear(&fx->penguins);
    projectile_pool_clear(&fx->projectiles);
    debris_pool_clear(&fx->debris);
    fx->input = (Input){ 0, 0, 0 };
}

static void fixture_free(Fixture *fx)
{
    tilemap_free(&fx->map);
}

static void tick(Fixture *fx, uint32_t buttons)
{
    input_update(&fx->input, buttons);
    player_update(&fx->player, &fx->input, &fx->map, &fx->canes, NULL, NULL, &fx->penguins,
                  &fx->projectiles, &fx->debris, NULL);
    projectile_pool_update(&fx->projectiles, &fx->map, &fx->debris);
    debris_pool_update(&fx->debris);
}

static void ticks(Fixture *fx, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        tick(fx, buttons);
    }
}

static float feet(const Fixture *fx)
{
    return fx->player.body.pos.y + fx->player.body.size.y;
}

/* Spawns Bernie on the floor and lets him settle. */
static void settle(Fixture *fx)
{
    ticks(fx, 0, 5);
}

/* ---- Tests -------------------------------------------------------------- */

static void test_stands_on_floor(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    CHECK(fx.player.on_ground);
    CHECK_NEAR(feet(&fx), 12.0 * TILE_SIZE, 0.001);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_IDLE);
    fixture_free(&fx);
}

static void test_walk_accelerates_and_stops(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    const float start_x = fx.player.body.pos.x;

    ticks(&fx, BUTTON_RIGHT, 8);
    CHECK(fx.player.body.vel.x > 0.0f);
    CHECK(fx.player.body.vel.x < PLAYER_MAX_SPEED);   /* still accelerating */
    CHECK(player_pose(&fx.player) == PLAYER_POSE_WALK);

    ticks(&fx, BUTTON_RIGHT, 30);
    CHECK_NEAR(fx.player.body.vel.x, PLAYER_MAX_SPEED, 0.001);
    CHECK(fx.player.body.pos.x > start_x);
    CHECK(fx.player.facing == FACING_RIGHT);

    ticks(&fx, 0, 30);
    CHECK_NEAR(fx.player.body.vel.x, 0.0, 0.001);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_IDLE);

    ticks(&fx, BUTTON_LEFT, 5);
    CHECK(fx.player.facing == FACING_LEFT);
    fixture_free(&fx);
}

static void test_turning_brakes_before_reversing(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    ticks(&fx, BUTTON_RIGHT, 40);

    float previous = fx.player.body.vel.x;
    bool crossed_zero = false;
    for (int i = 0; i < 20 && !crossed_zero; i++) {
        tick(&fx, BUTTON_LEFT);
        CHECK(fx.player.body.vel.x < previous);     /* monotonic braking */
        previous = fx.player.body.vel.x;
        crossed_zero = previous <= 0.0f;
    }
    CHECK(crossed_zero);
    fixture_free(&fx);
}

static void test_wall_blocks_walking(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_LEFT, 120);
    CHECK_NEAR(fx.player.body.pos.x, 0.0, 0.001);   /* left edge of the world */
    fixture_free(&fx);
}

/* Highest point reached (as feet height gained) by jumping, in pixels. */
static float jump_peak(uint32_t held_buttons, int hold_ticks)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 6.0f * TILE_SIZE;    /* clear of the ledge */
    settle(&fx);
    const float ground = feet(&fx);

    float peak = 0.0f;
    for (int i = 0; i < 90; i++) {
        tick(&fx, i < hold_ticks ? held_buttons : 0u);
        if (ground - feet(&fx) > peak) {
            peak = ground - feet(&fx);
        }
    }
    CHECK(fx.player.on_ground);     /* and he comes back down */
    fixture_free(&fx);
    return peak;
}

static void test_variable_jump_height(void)
{
    const float full = jump_peak(BUTTON_JUMP, 90);
    const float tap = jump_peak(BUTTON_JUMP, 2);

    /* Held: the tuned jump height (allowing for per-tick integration). */
    CHECK_NEAR(full, PLAYER_JUMP_HEIGHT, 0.5f);
    /* A tap is a short hop, clearly lower than a full jump. */
    CHECK(tap > 4.0f);
    CHECK(tap < full * 0.5f);
}

/* Jumps from `column` (starting at its left edge + 2 px) and returns after 40
 * ticks of holding jump. */
static void jump_under_column(Fixture *fx, int column)
{
    fx->player.body.pos.x = (float)(column * TILE_SIZE) + 2.0f;
    settle(fx);
    ticks(fx, BUTTON_JUMP, 40);
}

static void test_head_bump_breaks_present(void)
{
    Fixture fx;
    fixture_init(&fx);
    CHECK(tilemap_get(&fx.map, 14, 8) == TILE_PRESENT);

    jump_under_column(&fx, 14);

    CHECK(tilemap_get(&fx.map, 14, 8) == TILE_EMPTY);
    CHECK(debris_pool_active_count(&fx.debris) > 0);
    CHECK(fx.player.body.vel.y >= 0.0f);    /* bonked, so no longer rising */
    fixture_free(&fx);
}

static void test_head_bump_creates_all_pieces_and_stops_the_jump(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 14.0f * TILE_SIZE + 2.0f;
    settle(&fx);

    int pieces = 0;
    float lowest_head = 1000.0f;
    for (int i = 0; i < 40; i++) {
        tick(&fx, BUTTON_JUMP);
        const int active = debris_pool_active_count(&fx.debris);
        pieces = active > pieces ? active : pieces;
        lowest_head = fx.player.body.pos.y < lowest_head
                          ? fx.player.body.pos.y : lowest_head;
    }
    CHECK(pieces == DEBRIS_GRID * DEBRIS_GRID);
    /* The head stopped flush under the block (bottom edge y = 144). */
    CHECK_NEAR(lowest_head, 9.0f * TILE_SIZE, 0.01f);
    fixture_free(&fx);
}

static void test_head_bump_spares_bricks(void)
{
    Fixture fx;
    fixture_init(&fx);

    jump_under_column(&fx, 1);      /* the ledge above the spawn is brick */

    CHECK(tilemap_get(&fx.map, 1, 8) == TILE_BRICK);
    CHECK(debris_pool_active_count(&fx.debris) == 0);
    fixture_free(&fx);
}

static void test_punch_also_shatters_presents(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 12.0f * TILE_SIZE - PLAYER_WIDTH;
    settle(&fx);

    tick(&fx, BUTTON_PUNCH);
    ticks(&fx, 0, 15);

    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_EMPTY);
    /* Exactly the shatter a head bump gives: one block, all its pieces. */
    CHECK(debris_pool_active_count(&fx.debris) == DEBRIS_GRID * DEBRIS_GRID);
    fixture_free(&fx);
}

/* Jumps from `column` with jump held and reports which poses were shown. */
typedef struct PoseLog {
    bool saw_jump;
    bool saw_uppercut;
    PlayerPose first_airborne;
} PoseLog;

static PoseLog jump_and_log_poses(Fixture *fx, int column, int tick_count)
{
    PoseLog log = { false, false, PLAYER_POSE_IDLE };
    bool first = true;

    fx->player.body.pos.x = (float)(column * TILE_SIZE) + 2.0f;
    settle(fx);
    for (int i = 0; i < tick_count; i++) {
        tick(fx, BUTTON_JUMP);
        if (fx->player.on_ground) {
            continue;
        }
        const PlayerPose pose = player_pose(&fx->player);
        if (first) {
            log.first_airborne = pose;
            first = false;
        }
        log.saw_jump |= pose == PLAYER_POSE_JUMP;
        log.saw_uppercut |= pose == PLAYER_POSE_UPPERCUT;
    }
    return log;
}

/* With nothing breakable overhead Bernie jumps normally: no arm. */
static void test_no_uppercut_without_a_present(void)
{
    Fixture fx;
    fixture_init(&fx);

    const PoseLog log = jump_and_log_poses(&fx, 6, 60);

    CHECK(log.first_airborne == PLAYER_POSE_JUMP);
    CHECK(log.saw_jump);
    CHECK(!log.saw_uppercut);
    fixture_free(&fx);
}

/* Directly under a present the arm goes up as soon as he leaves the ground. */
static void test_uppercut_under_a_present(void)
{
    Fixture fx;
    fixture_init(&fx);

    const PoseLog log = jump_and_log_poses(&fx, 14, 3);

    CHECK(log.first_airborne == PLAYER_POSE_UPPERCUT);
    fixture_free(&fx);
}

/* A present far above only raises the arm once it is within reach. */
static void test_uppercut_waits_until_the_present_is_in_reach(void)
{
    Fixture fx;
    fixture_init(&fx);
    tilemap_set(&fx.map, 6, 5, TILE_PRESENT);   /* bottom edge at y = 96 */

    const PoseLog log = jump_and_log_poses(&fx, 6, 60);

    CHECK(log.first_airborne == PLAYER_POSE_JUMP);  /* 74 px away at take-off */
    CHECK(log.saw_uppercut);                        /* within reach near apex */
    CHECK(tilemap_get(&fx.map, 6, 5) == TILE_PRESENT);  /* never reached it */
    fixture_free(&fx);
}

/* A brick below a present shields it: he would hit the brick, so no arm. */
static void test_brick_in_the_way_means_no_uppercut(void)
{
    Fixture fx;
    fixture_init(&fx);
    tilemap_set(&fx.map, 1, 6, TILE_PRESENT);   /* above the brick ledge */

    const PoseLog log = jump_and_log_poses(&fx, 1, 40);

    CHECK(!log.saw_uppercut);
    CHECK(fx.player.uppercut_timer == 0.0f);
    CHECK(tilemap_get(&fx.map, 1, 8) == TILE_BRICK);
    fixture_free(&fx);
}

/* Walking off a ledge is just a fall. */
static void test_walking_off_a_ledge_is_a_plain_fall(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos = (Vec2){ 2.0f * TILE_SIZE, 8.0f * TILE_SIZE -
                                 PLAYER_HEIGHT - 20.0f };
    for (int i = 0; i < 90 && !(!fx.player.on_ground &&
                                 fx.player.body.vel.y > 0.0f); i++) {
        tick(&fx, BUTTON_RIGHT);
    }
    CHECK(!fx.player.on_ground);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_JUMP);
    fixture_free(&fx);
}

/* After breaking a present the fist stays up briefly, then relaxes. */
static void test_arm_stays_up_after_breaking_a_present(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 14.0f * TILE_SIZE + 2.0f;
    settle(&fx);

    for (int i = 0; i < 40 && fx.player.uppercut_timer <= 0.0f; i++) {
        tick(&fx, BUTTON_JUMP);
    }
    CHECK(fx.player.uppercut_timer > 0.0f);
    CHECK(fx.player.body.vel.y >= 0.0f);        /* already falling... */
    CHECK(player_pose(&fx.player) == PLAYER_POSE_UPPERCUT);   /* ...fist up */

    ticks(&fx, 0, (int)(PLAYER_UPPERCUT_HOLD * (float)TICKS_PER_SECOND) + 2);
    CHECK(!fx.player.on_ground);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_JUMP);
    fixture_free(&fx);
}

/* Gravity is one constant: the rise and the fall take equal time (parabola). */
static void test_jump_is_a_symmetric_parabola(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 6.0f * TILE_SIZE;
    settle(&fx);
    const float ground = feet(&fx);

    int rise_ticks = 0;
    int fall_ticks = 0;
    bool peaked = false;
    for (int i = 0; i < 120 && !(peaked && fx.player.on_ground); i++) {
        tick(&fx, i < 100 ? BUTTON_JUMP : 0u);
        if (!fx.player.on_ground && fx.player.body.vel.y < 0.0f) {
            rise_ticks++;
        } else if (!fx.player.on_ground) {
            peaked = true;
            fall_ticks++;
        }
    }
    CHECK(peaked && fx.player.on_ground);
    CHECK_NEAR(feet(&fx), ground, 0.01f);
    CHECK_NEAR((float)rise_ticks * TICK_DT, PLAYER_JUMP_APEX_TIME, 0.05f);
    CHECK(abs(rise_ticks - fall_ticks) <= 2);
    fixture_free(&fx);
}

/* Momentum is conserved in the air, and the player can still steer. */
static void test_air_control(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 4.0f * TILE_SIZE;
    settle(&fx);

    for (int i = 0; i < 20; i++) {          /* run up to speed */
        tick(&fx, BUTTON_RIGHT);
    }
    tick(&fx, BUTTON_RIGHT | BUTTON_JUMP);
    CHECK(!fx.player.on_ground);

    const float launch_speed = fx.player.body.vel.x;
    CHECK(launch_speed > 0.0f);
    for (int i = 0; i < 5; i++) {           /* hands off: no drag in the air */
        tick(&fx, BUTTON_JUMP);
    }
    CHECK_NEAR(fx.player.body.vel.x, launch_speed, 0.01f);

    for (int i = 0; i < 10; i++) {          /* steer back against the motion */
        tick(&fx, BUTTON_LEFT | BUTTON_JUMP);
    }
    CHECK(fx.player.body.vel.x < launch_speed - 20.0f);
    fixture_free(&fx);
}

static void test_jump_needs_a_fresh_press(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    /* Holding jump through a landing must not bunny-hop. */
    bool landed_after_jump = false;
    int hops = 0;
    bool was_grounded = true;
    for (int i = 0; i < 150; i++) {
        tick(&fx, BUTTON_JUMP);
        if (was_grounded && !fx.player.on_ground) {
            hops++;
        }
        landed_after_jump |= hops > 0 && fx.player.on_ground;
        was_grounded = fx.player.on_ground;
    }
    CHECK(landed_after_jump);
    CHECK(hops == 1);
    fixture_free(&fx);
}

/* Drops Bernie from `height` px above the floor, in the open (column 6), and
 * returns once he is within `gap` px of it and still falling. */
static void fall_until_near_floor(Fixture *fx, float height, float gap)
{
    fx->player.body.pos = (Vec2){ 6.0f * TILE_SIZE,
                                  12.0f * TILE_SIZE - PLAYER_HEIGHT - height };
    fx->player.body.vel = (Vec2){ 0.0f, 0.0f };
    fx->player.on_ground = false;
    for (int i = 0; i < 300 && 12.0f * TILE_SIZE - feet(fx) > gap; i++) {
        tick(fx, 0);
    }
}

/* True if Bernie leaves the ground again within `window` ticks of landing. */
static bool hops_after_landing(Fixture *fx, int window)
{
    for (int i = 0; i < window; i++) {
        tick(fx, 0);
        if (fx->player.body.vel.y < 0.0f) {
            return true;
        }
    }
    return false;
}

static void test_jump_buffer(void)
{
    /* Pressed a few ticks before touching down: the jump happens on landing. */
    Fixture early;
    fixture_init(&early);
    settle(&early);
    fall_until_near_floor(&early, 60.0f, 14.0f);
    tick(&early, BUTTON_JUMP);
    CHECK(!early.player.on_ground);
    CHECK(early.player.body.vel.y > 0.0f);          /* not a mid-air jump */
    CHECK(hops_after_landing(&early, 20));
    fixture_free(&early);

    /* Pressed far too early: the memory has expired by the time he lands. */
    Fixture too_early;
    fixture_init(&too_early);
    settle(&too_early);
    fall_until_near_floor(&too_early, 100.0f, 90.0f);
    tick(&too_early, BUTTON_JUMP);
    for (int i = 0; i < 300 && !too_early.player.on_ground; i++) {
        tick(&too_early, 0);
    }
    CHECK(too_early.player.on_ground);
    CHECK(!hops_after_landing(&too_early, 10));
    fixture_free(&too_early);
}

/* Puts Bernie on the ledge (top y = 128) and walks him off its right edge.
 * Returns on the first tick he is airborne. */
static void walk_off_ledge(Fixture *fx)
{
    fx->player.body.pos = (Vec2){ 40.0f, 8.0f * TILE_SIZE - PLAYER_HEIGHT };
    ticks(fx, 0, 3);
    CHECK(fx->player.on_ground);
    for (int i = 0; i < 120 && fx->player.on_ground; i++) {
        tick(fx, BUTTON_RIGHT);
    }
    CHECK(!fx->player.on_ground);
}

static void test_coyote_time(void)
{
    /* A moment after leaving the ledge the jump still works... */
    Fixture grace;
    fixture_init(&grace);
    walk_off_ledge(&grace);
    ticks(&grace, BUTTON_RIGHT, 1);
    tick(&grace, BUTTON_RIGHT | BUTTON_JUMP);
    CHECK_NEAR(grace.player.body.vel.y, -PLAYER_JUMP_SPEED, 15.0f);       /* the ledge jump itself */
    fixture_free(&grace);

    /* ...but not once the grace period (0.08 s) is over: in the air it is the second jump, not the first. */
    Fixture late;
    fixture_init(&late);
    walk_off_ledge(&late);
    ticks(&late, BUTTON_RIGHT, 8);
    tick(&late, BUTTON_RIGHT | BUTTON_JUMP);
    CHECK(late.player.somersaulting);
    CHECK_NEAR(late.player.body.vel.y, -sqrtf(2.0f * GRAVITY * PLAYER_DOUBLE_JUMP_HEIGHT), 15.0f);
    fixture_free(&late);
}

static void test_duck_and_stand(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    const float ground = feet(&fx);

    ticks(&fx, BUTTON_DOWN, 3);
    CHECK(fx.player.ducking);
    CHECK_NEAR(fx.player.body.size.y, PLAYER_DUCK_HEIGHT, 0.001);
    CHECK_NEAR(feet(&fx), ground, 0.001);               /* feet stay planted */
    CHECK(player_pose(&fx.player) == PLAYER_POSE_DUCK);

    ticks(&fx, 0, 3);
    CHECK(!fx.player.ducking);
    CHECK_NEAR(fx.player.body.size.y, PLAYER_HEIGHT, 0.001);
    CHECK_NEAR(feet(&fx), ground, 0.001);
    fixture_free(&fx);
}

static void test_ducked_bernie_walks_at_half_speed(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_DOWN, 3);
    const float x = fx.player.body.pos.x;
    ticks(&fx, BUTTON_DOWN | BUTTON_RIGHT, 40);
    CHECK(fx.player.ducking);
    CHECK_NEAR(fx.player.body.vel.x, (double)(PLAYER_MAX_SPEED / 2.0f), 0.001);
    CHECK_NEAR(PLAYER_DUCK_SPEED, (double)(PLAYER_MAX_SPEED / 2.0f), 0.001);
    CHECK(fx.player.body.pos.x > x + 20.0f);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_DUCK_WALK);
    CHECK(fx.player.facing == FACING_RIGHT);

    ticks(&fx, BUTTON_DOWN | BUTTON_LEFT, 20);
    CHECK_NEAR(fx.player.body.vel.x, -(double)(PLAYER_MAX_SPEED / 2.0f), 0.001);
    CHECK(fx.player.facing == FACING_LEFT);

    ticks(&fx, BUTTON_DOWN, 40);
    CHECK_NEAR(fx.player.body.vel.x, 0.0, 0.001);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_DUCK);
    fixture_free(&fx);
}

static void test_ducking_at_a_run_slides_down_to_half_speed(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_RIGHT, 40);
    CHECK_NEAR(fx.player.body.vel.x, PLAYER_MAX_SPEED, 0.001);
    tick(&fx, BUTTON_RIGHT | BUTTON_DOWN);
    CHECK(fx.player.ducking);
    CHECK(fx.player.body.vel.x > PLAYER_DUCK_SPEED);    /* slides, not a snap */

    ticks(&fx, BUTTON_RIGHT | BUTTON_DOWN, 40);
    CHECK_NEAR(fx.player.body.vel.x, PLAYER_DUCK_SPEED, 0.001);
    fixture_free(&fx);
}

static void test_ducked_walk_cycle_runs(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_DOWN | BUTTON_RIGHT, 5);
    bool seen[4] = { false, false, false, false };
    for (int i = 0; i < 120; i++) {
        tick(&fx, BUTTON_DOWN | BUTTON_RIGHT);
        seen[player_walk_step(&fx.player)] = true;
    }
    CHECK(seen[0] && seen[1] && seen[2] && seen[3]);
    fixture_free(&fx);
}

static void test_low_ceiling_forces_duck(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    /* Park Bernie under the bar (columns 8-9, y 160..176), crouched. */
    fx.player.body.pos.x = 8.0f * TILE_SIZE + 2.0f;
    ticks(&fx, BUTTON_DOWN, 3);
    CHECK(fx.player.ducking);
    CHECK(fx.player.body.pos.y >= 176.0f - 0.001f);     /* below the bar */

    /* Releasing DOWN must not stand him up into the ceiling... */
    ticks(&fx, 0, 10);
    CHECK(fx.player.ducking);
    CHECK(fx.player.body.pos.y >= 176.0f - 0.001f);

    /* ...but he can walk out, and then stands up. */
    ticks(&fx, BUTTON_RIGHT, 60);
    CHECK(!fx.player.ducking);
    CHECK_NEAR(fx.player.body.size.y, PLAYER_HEIGHT, 0.001);
    fixture_free(&fx);
}

static void test_punch_breaks_presents(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    /* Stand flush against the stack (column 12, rows 10-11). */
    fx.player.body.pos.x = 12.0f * TILE_SIZE - PLAYER_WIDTH;
    settle(&fx);
    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_PRESENT);
    CHECK(tilemap_get(&fx.map, 12, 10) == TILE_PRESENT);

    /* A standing fist hits the floor-level present only. */
    tick(&fx, BUTTON_PUNCH);
    ticks(&fx, 0, 25);
    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_EMPTY);
    CHECK(tilemap_get(&fx.map, 12, 10) == TILE_PRESENT);

    fixture_free(&fx);
}

static void test_air_punch_breaks_present_at_fist_height(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    /* Hang Bernie in the air next to a present at the height of his fist. */
    tilemap_set(&fx.map, 12, 9, TILE_PRESENT);          /* y 144..160 */
    fx.player.body.pos = (Vec2){ 12.0f * TILE_SIZE - PLAYER_WIDTH,
                                 152.0f - PLAYER_HEIGHT };
    fx.player.on_ground = false;

    tick(&fx, BUTTON_PUNCH);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_PUNCH_AIR);
    ticks(&fx, 0, 12);
    CHECK(tilemap_get(&fx.map, 12, 9) == TILE_EMPTY);
    fixture_free(&fx);
}

static void test_punch_out_of_reach_breaks_nothing(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    /* Two pixels short of the stack: the fist (8 px) is only 8 px long, so
     * stand further back than that. */
    fx.player.body.pos.x = 12.0f * TILE_SIZE - PLAYER_WIDTH - 12.0f;
    settle(&fx);
    tick(&fx, BUTTON_PUNCH);
    ticks(&fx, 0, 25);
    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_PRESENT);

    /* Facing away from the stack never hits it either. */
    fx.player.body.pos.x = 12.0f * TILE_SIZE - PLAYER_WIDTH;
    ticks(&fx, BUTTON_LEFT, 1);
    fx.player.body.vel.x = 0.0f;
    tick(&fx, BUTTON_PUNCH);
    ticks(&fx, 0, 25);
    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_PRESENT);
    fixture_free(&fx);
}

static void test_punch_timing_and_moving_punch(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    ticks(&fx, BUTTON_RIGHT, 40);       /* running */

    tick(&fx, BUTTON_RIGHT | BUTTON_PUNCH);
    CHECK(fx.player.punch_timer > 0.0f);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_PUNCH_WALK);

    Rect fist;
    CHECK(!player_fist_rect(&fx.player, &fist));    /* wind-up: not live yet */

    bool was_live = false;
    for (int i = 0; i < 30; i++) {
        tick(&fx, BUTTON_RIGHT);
        was_live |= player_fist_rect(&fx.player, &fist);
    }
    CHECK(was_live);
    CHECK(fx.player.punch_timer == 0.0f);

    /* He keeps walking through a punch, and the pose shows it. */
    Fixture moving;
    fixture_init(&moving);
    settle(&moving);
    ticks(&moving, BUTTON_RIGHT, 40);
    tick(&moving, BUTTON_RIGHT | BUTTON_PUNCH);
    const float x = moving.player.body.pos.x;
    ticks(&moving, BUTTON_RIGHT, 10);
    CHECK(moving.player.punch_timer > 0.0f);
    CHECK_NEAR(moving.player.body.vel.x, PLAYER_MAX_SPEED, 0.001);
    CHECK(moving.player.body.pos.x > x + 10.0f);
    CHECK(player_pose(&moving.player) == PLAYER_POSE_PUNCH_WALK);

    /* A punch from a standstill is still the plain punch pose. */
    Fixture still;
    fixture_init(&still);
    settle(&still);
    tick(&still, BUTTON_PUNCH);
    CHECK(player_pose(&still.player) == PLAYER_POSE_PUNCH);

    /* Ducked, he punches and shuffles at once. */
    Fixture low;
    fixture_init(&low);
    settle(&low);
    ticks(&low, BUTTON_DOWN | BUTTON_RIGHT, 20);
    tick(&low, BUTTON_DOWN | BUTTON_RIGHT | BUTTON_PUNCH);
    CHECK(player_pose(&low.player) == PLAYER_POSE_PUNCH_DUCK_WALK);
    CHECK_NEAR(low.player.body.vel.x, PLAYER_DUCK_SPEED, 0.001);

    fixture_free(&low);
    fixture_free(&still);
    fixture_free(&moving);
        fixture_free(&fx);
}

static void test_punch_cannot_be_restarted_mid_punch(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    tick(&fx, BUTTON_PUNCH);
    ticks(&fx, 0, 5);
    const float remaining = fx.player.punch_timer;
    tick(&fx, BUTTON_PUNCH);     /* mashing the button */
    CHECK(fx.player.punch_timer < remaining);
    fixture_free(&fx);
}

/* ---- Scooping and throwing snow (hold Shift) ---------------------------- */

/* Ticks it takes to reach a point (in seconds) of the snow cycle. */
static int snow_ticks(float seconds)
{
    return (int)ceilf(seconds / TICK_DT);
}

static int balls_in_flight(const Fixture *fx)
{
    return projectile_pool_flying_count(&fx->projectiles);
}

static void test_snow_phases_are_in_order(void)
{
    CHECK(0.0f < PLAYER_SNOW_BEND_END);
    CHECK(PLAYER_SNOW_BEND_END < PLAYER_SNOW_SCOOP_END);
    CHECK(PLAYER_SNOW_SCOOP_END < PLAYER_SNOW_WIND_END);
    CHECK(PLAYER_SNOW_WIND_END < PLAYER_SNOW_RELEASE);
    CHECK(PLAYER_SNOW_RELEASE < PLAYER_SNOW_DURATION);
}

static void test_snow_cycle_scoops_then_throws(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    /* Poses in order, and the ball only appears once the hand lets go. */
    PlayerPose order[5] = { PLAYER_POSE_SNOW_BEND, PLAYER_POSE_SNOW_SCOOP,
                            PLAYER_POSE_SNOW_WIND, PLAYER_POSE_SNOW_SWING,
                            PLAYER_POSE_SNOW_THROW };
    int next = 0;
    int first_ball_tick = 0;
    for (int i = 1; i < snow_ticks(PLAYER_SNOW_DURATION); i++) {
        tick(&fx, BUTTON_SNOW);
        if (next < 5 && player_pose(&fx.player) == order[next]) {
            next++;
        }
        if (i == 1) {
            CHECK(player_pose(&fx.player) == PLAYER_POSE_SNOW_BEND);
        }
        if (first_ball_tick == 0 && balls_in_flight(&fx) > 0) {
            first_ball_tick = i;
        }
    }
    CHECK(next == 5);
    CHECK(first_ball_tick > snow_ticks(PLAYER_SNOW_WIND_END));
    CHECK(first_ball_tick <= snow_ticks(PLAYER_SNOW_RELEASE) + 1);

    /* It leaves from the fist, in front of him, going forward. */
    const Projectile *ball = &fx.projectiles.items[0];
    CHECK(ball->state == PROJECTILE_FLYING);
    CHECK(ball->body.vel.x > 0.0f);
    CHECK(ball->body.pos.x >= fx.player.body.pos.x + PLAYER_WIDTH - 1.0f);
    fixture_free(&fx);
}

static void test_snow_released_early_aborts(void)
{
    /* All before the ball leaves. */
    const int hold[] = { 3, snow_ticks(PLAYER_SNOW_WIND_END),
                         snow_ticks(PLAYER_SNOW_RELEASE) - 3 };
    for (size_t i = 0; i < sizeof hold / sizeof hold[0]; i++) {
        Fixture fx;
        fixture_init(&fx);
        settle(&fx);

        ticks(&fx, BUTTON_SNOW, hold[i]);
        CHECK(fx.player.snow_active);
        tick(&fx, 0);
        CHECK(!fx.player.snow_active);
        CHECK(player_pose(&fx.player) == PLAYER_POSE_IDLE);
        ticks(&fx, 0, 80);
        CHECK(balls_in_flight(&fx) == 0);
        CHECK(fx.projectiles.items[0].state == PROJECTILE_INACTIVE);
        fixture_free(&fx);
    }
}

static void test_snow_may_be_released_after_the_throw(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_RELEASE) + 4);
    CHECK(fx.player.snow_thrown);
    CHECK(balls_in_flight(&fx) == 1);

    tick(&fx, 0);                               /* let go: follow-through */
    CHECK(fx.player.snow_active);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_SNOW_THROW);

    ticks(&fx, 0, snow_ticks(PLAYER_SNOW_DURATION)); /* it ends, no repeat */
    CHECK(!fx.player.snow_active);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_IDLE);
    fixture_free(&fx);
}

/* Ticks between the start of one throw and the start of the next. */
static int snow_period_ticks(void)
{
    return snow_ticks(PLAYER_SNOW_DURATION) + snow_ticks(PLAYER_SNOW_COOLDOWN);
}

static void test_snow_rate_of_fire_is_half_of_back_to_back(void)
{
    CHECK_NEAR(PLAYER_SNOW_FIRE_RATE, 0.5, 0.0001);
    /* One throw per two animation lengths: the animation itself is the same
     * length as ever, the rest between throws is what halves the rate. */
    CHECK_NEAR(PLAYER_SNOW_DURATION + PLAYER_SNOW_COOLDOWN,
               (double)(PLAYER_SNOW_DURATION / PLAYER_SNOW_FIRE_RATE), 0.001);
    CHECK_NEAR(PLAYER_SNOW_DURATION, 0.58, 0.0001);     /* not slowed down */
    CHECK_NEAR(PLAYER_SNOW_RELEASE, 0.42, 0.0001);
}

static void test_snow_repeats_while_held_at_half_rate(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    int release_ticks[8];
    int throws = 0;
    bool was_thrown = false;
    const int total = 5 * snow_period_ticks() + 5;
    for (int i = 0; i < total; i++) {
        tick(&fx, BUTTON_SNOW);
        const bool thrown_now = fx.player.snow_thrown && fx.player.snow_active;
        if (thrown_now && !was_thrown && throws < 8) {
            release_ticks[throws++] = i;
        }
        was_thrown = thrown_now;
    }
    CHECK(throws >= 5 && throws <= 6);
    for (int i = 1; i < throws; i++) {
        const int gap = release_ticks[i] - release_ticks[i - 1];
        CHECK(gap >= snow_period_ticks() - 1 && gap <= snow_period_ticks() + 1);
        CHECK(gap >= 2 * snow_ticks(PLAYER_SNOW_DURATION) - 2);   /* half rate */
    }
    fixture_free(&fx);
}

static void test_snow_rests_between_throws(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    int length = 0;                             /* the throw takes its 0.58 s */
    do {
        tick(&fx, BUTTON_SNOW);
        length++;
    } while (fx.player.snow_active && length < 200);
    CHECK(length >= snow_ticks(PLAYER_SNOW_DURATION) &&
          length <= snow_ticks(PLAYER_SNOW_DURATION) + 2);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_IDLE);

    /* With Shift still held, nothing starts until the rest is up. */
    ticks(&fx, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_COOLDOWN) - 4);
    CHECK(!fx.player.snow_active);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_IDLE);
    ticks(&fx, BUTTON_SNOW, 6);
    CHECK(fx.player.snow_active);
    fixture_free(&fx);
}

static void test_tapping_shift_does_not_beat_the_rate(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_RELEASE) + 2);
    CHECK(fx.player.snow_thrown);
    ticks(&fx, 0, snow_ticks(PLAYER_SNOW_DURATION));    /* let go, it ends */
    CHECK(!fx.player.snow_active);

    /* Pressing again straight away still has to wait out the rest. */
    ticks(&fx, BUTTON_SNOW, 5);
    CHECK(!fx.player.snow_active);
    tick(&fx, 0);
    ticks(&fx, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_COOLDOWN));
    CHECK(fx.player.snow_active);
    fixture_free(&fx);
}

static void test_aborted_throw_costs_no_rest(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_SNOW, 10);
    tick(&fx, 0);                               /* aborted: no ball thrown */
    CHECK(!fx.player.snow_active);
    tick(&fx, BUTTON_SNOW);                     /* he can start again at once */
    CHECK(fx.player.snow_active);
    fixture_free(&fx);
}

static void test_snow_plants_him_on_the_spot(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    ticks(&fx, BUTTON_RIGHT, 15);
    CHECK_NEAR(fx.player.body.vel.x, PLAYER_MAX_SPEED, 0.001);

    /* Running, then Shift: he brakes to a halt... */
    tick(&fx, BUTTON_RIGHT | BUTTON_SNOW);
    CHECK(fx.player.body.vel.x < PLAYER_MAX_SPEED);
    ticks(&fx, BUTTON_RIGHT | BUTTON_SNOW, 20);
    CHECK_NEAR(fx.player.body.vel.x, 0.0, 0.001);

    /* ...and no direction moves him for as long as it is held. */
    const float x = fx.player.body.pos.x;
    ticks(&fx, BUTTON_RIGHT | BUTTON_SNOW, 40);
    ticks(&fx, BUTTON_LEFT | BUTTON_SNOW, 40);
    CHECK_NEAR(fx.player.body.pos.x, x, 0.001);

    /* Let go, and he walks again. */
    ticks(&fx, BUTTON_RIGHT, 15);
    CHECK_NEAR(fx.player.body.vel.x, PLAYER_MAX_SPEED, 0.001);
    CHECK(fx.player.body.pos.x > x + 10.0f);
    fixture_free(&fx);
}

static void test_snow_plants_a_ducked_bernie_too(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_DOWN | BUTTON_RIGHT, 20);
    CHECK_NEAR(fx.player.body.vel.x, (double)(PLAYER_MAX_SPEED / 2.0f), 0.001);
    ticks(&fx, BUTTON_DOWN | BUTTON_RIGHT | BUTTON_SNOW, 40);
    CHECK_NEAR(fx.player.body.vel.x, 0.0, 0.001);
    fixture_free(&fx);
}

static void test_snow_forbids_jumping(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_JUMP | BUTTON_SNOW, 20);
    CHECK(fx.player.on_ground);
    CHECK_NEAR(fx.player.body.vel.y, 0.0, 0.001);

    /* A press during the snow is not saved up for when Shift is let go. */
    tick(&fx, BUTTON_JUMP | BUTTON_SNOW);
    ticks(&fx, 0, 10);
    CHECK(fx.player.on_ground);

    /* Mid-cycle, the jump press does not abandon the cycle either. */
    ticks(&fx, BUTTON_SNOW, 10);
    tick(&fx, BUTTON_SNOW | BUTTON_JUMP);
    tick(&fx, BUTTON_SNOW);
    CHECK(fx.player.on_ground);
    CHECK(fx.player.snow_active);

    /* Without Shift he jumps as always. */
    ticks(&fx, 0, 50);
    tick(&fx, BUTTON_JUMP);
    CHECK(!fx.player.on_ground);
    fixture_free(&fx);
}

static void test_snow_keeps_the_facing_until_the_next_cycle(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    fx.player.body.pos.x = 70.0f;               /* room to throw both ways */
    settle(&fx);

    const int cycle = snow_ticks(PLAYER_SNOW_DURATION);
    ticks(&fx, BUTTON_SNOW, 5);
    ticks(&fx, BUTTON_SNOW | BUTTON_LEFT, cycle - 7);
    CHECK(fx.player.facing == FACING_RIGHT);    /* the swing is committed */

    ticks(&fx, BUTTON_SNOW | BUTTON_LEFT, 8);   /* the throw ends: he may turn */
    CHECK(!fx.player.snow_active);
    CHECK(fx.player.facing == FACING_LEFT);

    ticks(&fx, BUTTON_SNOW | BUTTON_LEFT, snow_ticks(PLAYER_SNOW_COOLDOWN) + 2);
    CHECK(fx.player.snow_active);               /* second throw, turned round */

    bool going_left = false;                    /* and its ball goes left */
    for (int i = 0; i < snow_ticks(PLAYER_SNOW_RELEASE) + 5; i++) {
        tick(&fx, BUTTON_SNOW | BUTTON_LEFT);
        for (int j = 0; j < MAX_PROJECTILES; j++) {
            const Projectile *p = &fx.projectiles.items[j];
            going_left |= p->state == PROJECTILE_FLYING &&
                          p->body.vel.x < 0.0f;
        }
    }
    CHECK(going_left);
    fixture_free(&fx);
}

static void test_snow_needs_the_ground(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    tick(&fx, BUTTON_JUMP);                     /* Shift pressed in mid-air */
    ticks(&fx, BUTTON_SNOW, 5);
    CHECK(!fx.player.on_ground);
    CHECK(!fx.player.snow_active);
    CHECK(balls_in_flight(&fx) == 0);

    ticks(&fx, BUTTON_SNOW, 30);                /* lands, and starts scooping */
    CHECK(fx.player.on_ground);
    CHECK(fx.player.snow_active);
    fixture_free(&fx);
}

/* Thrown from right up against a stack of presents, the ball breaks one. */
static void test_snow_ball_breaks_a_present(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 12.0f * TILE_SIZE - PLAYER_WIDTH;   /* flush */
    settle(&fx);

    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_PRESENT);
    ticks(&fx, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_RELEASE) + 5);
    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_EMPTY);
    CHECK(debris_pool_active_count(&fx.debris) > 0);

    /* The next balls fly through the gap, rising a little as they go, and
     * take the block above. */
    ticks(&fx, BUTTON_SNOW, snow_period_ticks() + 5);
    CHECK(tilemap_get(&fx.map, 12, 10) == TILE_EMPTY);
    fixture_free(&fx);
}

static void test_snow_excludes_punch_and_ducking(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_SNOW, 5);
    tick(&fx, BUTTON_SNOW | BUTTON_PUNCH);
    CHECK(fx.player.punch_timer == 0.0f);
    CHECK(fx.player.snow_active);

    tick(&fx, BUTTON_SNOW | BUTTON_DOWN);       /* crouching drops the snow */
    CHECK(fx.player.ducking);
    CHECK(!fx.player.snow_active);
    ticks(&fx, BUTTON_SNOW | BUTTON_DOWN, 60);
    CHECK(!fx.player.snow_active);
    CHECK(balls_in_flight(&fx) == 0);
    fixture_free(&fx);
}

static void test_snow_waits_while_a_punch_is_busy(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    tick(&fx, BUTTON_SNOW | BUTTON_PUNCH);      /* the punch comes first */
    CHECK(fx.player.punch_timer > 0.0f);
    CHECK(!fx.player.snow_active);
    ticks(&fx, BUTTON_SNOW, 25);                /* then the snow takes over */
    CHECK(fx.player.snow_active);
    fixture_free(&fx);
}

static void test_snow_waits_for_a_free_slot(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        CHECK(projectile_spawn(&fx.projectiles, &fx.map, &fx.debris,
                               (Vec2){ 100.0f, 20.0f }, FACING_RIGHT));
    }

    ticks(&fx, BUTTON_SNOW, 5);
    CHECK(!fx.player.snow_active);              /* nowhere to put the ball */

    projectile_pool_clear(&fx.projectiles);
    tick(&fx, BUTTON_SNOW);
    CHECK(fx.player.snow_active);
    fixture_free(&fx);
}

/* Shift only works on snowy ground: the brick ledge (columns 0-3, top y =
 * 128) and the stack of presents (column 12, top y = 160) have no snow. */
static void stand_on_ledge(Fixture *fx)
{
    fx->player.body.pos = (Vec2){ 20.0f, 128.0f - PLAYER_HEIGHT };
    settle(fx);
    CHECK(fx->player.on_ground);
    CHECK_NEAR(feet(fx), 128.0, 0.001);
}

static void test_snow_is_scooped_only_from_snowy_ground(void)
{
    Fixture floor;
    fixture_init(&floor);
    settle(&floor);
    CHECK(floor.player.on_snow);

    Fixture ledge;
    fixture_init(&ledge);
    stand_on_ledge(&ledge);
    CHECK(!ledge.player.on_snow);               /* ice bricks: no snow */
    ticks(&ledge, BUTTON_SNOW, 60);
    CHECK(!ledge.player.snow_active);
    CHECK(balls_in_flight(&ledge) == 0);
    CHECK(player_pose(&ledge.player) == PLAYER_POSE_IDLE);

    Fixture present;
    fixture_init(&present);
    present.player.body.pos = (Vec2){ 12.0f * TILE_SIZE + 2.0f,
                                      160.0f - PLAYER_HEIGHT };
    settle(&present);
    CHECK(feet(&present) < 12.0f * TILE_SIZE);  /* on top of the stack */
    CHECK(!present.player.on_snow);
    ticks(&present, BUTTON_SNOW, 60);
    CHECK(!present.player.snow_active);
    CHECK(balls_in_flight(&present) == 0);

    fixture_free(&present);
    fixture_free(&ledge);
    fixture_free(&floor);
}

static void test_shift_is_useless_without_snow(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_on_ledge(&fx);

    /* He walks and jumps as if it were not pressed at all. */
    const float x = fx.player.body.pos.x;
    ticks(&fx, BUTTON_RIGHT | BUTTON_SNOW, 10);
    CHECK_NEAR(fx.player.body.vel.x, PLAYER_MAX_SPEED, 0.001);
    CHECK(fx.player.body.pos.x > x + 5.0f);
    tick(&fx, BUTTON_SNOW | BUTTON_JUMP);
    CHECK(!fx.player.on_ground);
    CHECK(fx.player.body.vel.y < 0.0f);
    fixture_free(&fx);
}

static void test_walking_onto_snow_makes_shift_work(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_on_ledge(&fx);

    ticks(&fx, BUTTON_RIGHT, 80);               /* off the ledge, to the floor */
    ticks(&fx, 0, 30);
    CHECK(fx.player.on_ground);
    CHECK(fx.player.on_snow);
    ticks(&fx, BUTTON_SNOW, 5);
    CHECK(fx.player.snow_active);
    fixture_free(&fx);
}

static void test_respawn_after_falling(void)
{
    /* Covered at game level; here: a body in free fall keeps its spawn data. */
    Fixture fx;
    fixture_init(&fx);
    CHECK_NEAR(fx.spawn.y, 12.0 * TILE_SIZE, 0.001);
    CHECK_NEAR(fx.player.body.pos.x + PLAYER_WIDTH / 2.0f, fx.spawn.x, 0.001);
    fixture_free(&fx);
}

static void test_he_drops_in_from_above_and_is_a_dropper_only_until_he_lands(void)
{
    Fixture fx;
    fixture_init(&fx);
    CHECK(!fx.player.dropping_in);
    player_respawn(&fx.player, (Vec2){ fx.spawn.x, -4.0f });
    CHECK(fx.player.dropping_in);
    for (int i = 0; i < 400 && fx.player.dropping_in; i++) {
        tick(&fx, 0);
    }
    CHECK(!fx.player.dropping_in && fx.player.on_ground);
    tick(&fx, 0);
    CHECK(!fx.player.dropping_in);
    fixture_free(&fx);
}

/* ---- Somersault ---------------------------------------------------------- */

/* Puts Bernie in the open air, centred over `col`, `height` px above the
 * floor, standing still: ready for a press. */
static void hang_over(Fixture *fx, int col, float height)
{
    fx->player.body.pos = (Vec2){ (float)col * TILE_SIZE + TILE_SIZE / 2.0f -
                                      PLAYER_WIDTH / 2.0f,
                                  12.0f * TILE_SIZE - PLAYER_HEIGHT - height };
    fx->player.body.vel = (Vec2){ 0.0f, 0.0f };
    fx->player.on_ground = false;
    fx->player.coyote_timer = 0.0f;
    tick(fx, 0);
}

static void test_a_second_press_in_the_air_starts_a_somersault(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    tick(&fx, BUTTON_JUMP);                     /* the jump itself */
    CHECK(!fx.player.on_ground);
    CHECK(!fx.player.somersaulting);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_JUMP);

    ticks(&fx, BUTTON_JUMP, 4);                 /* holding is not a press */
    CHECK(!fx.player.somersaulting);
    ticks(&fx, 0, 3);
    tick(&fx, BUTTON_JUMP);                     /* the second press */
    CHECK(fx.player.somersaulting);
    CHECK(fx.player.somersault_used);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_SOMERSAULT);

    for (int i = 0; i < 300 && !fx.player.on_ground; i++) {
        tick(&fx, 0);
        if (!fx.player.on_ground) {
            CHECK(player_pose(&fx.player) == PLAYER_POSE_SOMERSAULT);
        }
    }
    CHECK(fx.player.on_ground);                 /* landing ends it... */
    CHECK(!fx.player.somersaulting);
    CHECK(!fx.player.somersault_used);          /* ...and re-arms it */
    CHECK(player_pose(&fx.player) == PLAYER_POSE_IDLE);

    tick(&fx, BUTTON_JUMP);                     /* a fresh jump, a fresh one */
    ticks(&fx, 0, 4);
    tick(&fx, BUTTON_JUMP);
    CHECK(fx.player.somersaulting);
    fixture_free(&fx);
}

/* A shelf (one-way tile) over the floor, 3 tiles up (row 9, columns 4-9): he walks under it upright, jumps up through it
 * with no head bump and stands on it; ducking on it keeps his feet where they are; and a press just before landing on it is
 * an early press for the next jump, not a somersault. */
static void put_under_the_shelf(Fixture *fx, int col)
{
    for (int c = 4; c <= 9; c++) {
        tilemap_set(&fx->map, c, 9, TILE_SHELF);
    }
    fx->player.body.pos = (Vec2){ (float)(col * TILE_SIZE + 2), 12.0f * TILE_SIZE - PLAYER_HEIGHT };
    fx->player.body.vel = (Vec2){ 0.0f, 0.0f };
    tick(fx, 0);
}

static void test_a_shelf_is_walked_under_jumped_up_through_and_stood_on(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    put_under_the_shelf(&fx, 6);
    ticks(&fx, BUTTON_RIGHT, 8);                    /* upright under it: 22 px in 32 */
    CHECK(fx.player.on_ground && !fx.player.ducking && fabsf(feet(&fx) - 12.0f * TILE_SIZE) < 0.01f);
    ticks(&fx, 0, 10);
    float highest = feet(&fx);
    bool bumped = false;
    tick(&fx, BUTTON_JUMP);
    for (int i = 0; i < 90 && !(fx.player.on_ground && i > 5); i++) {
        tick(&fx, i < 30 ? BUTTON_JUMP : 0);
        highest = fminf(highest, feet(&fx));
        bumped = bumped || (fx.player.body.vel.y == 0.0f && !fx.player.on_ground && i < 10);
    }
    CHECK(!bumped);
    CHECK(highest < 9.0f * TILE_SIZE - 1.0f);       /* he went right up through it */
    CHECK(fx.player.on_ground && fabsf(feet(&fx) - 9.0f * TILE_SIZE) < 0.01f);      /* and stands on top of it */
    ticks(&fx, BUTTON_DOWN, 10);                    /* ducking keeps his feet on it */
    CHECK(fx.player.ducking && fx.player.on_ground && fabsf(feet(&fx) - 9.0f * TILE_SIZE) < 0.01f);
    ticks(&fx, 0, 10);
    CHECK(!fx.player.ducking && fabsf(feet(&fx) - 9.0f * TILE_SIZE) < 0.01f);
    ticks(&fx, BUTTON_RIGHT, 120);                  /* he walks off its end and falls to the floor */
    CHECK(fx.player.on_ground && fabsf(feet(&fx) - 12.0f * TILE_SIZE) < 0.01f);
    fixture_free(&fx);
}

static void test_a_press_just_before_landing_on_a_shelf_is_a_buffered_jump(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    put_under_the_shelf(&fx, 6);
    ticks(&fx, 0, 10);
    tick(&fx, BUTTON_JUMP);
    for (int i = 0; i < 60 && fx.player.body.vel.y <= 0.0f; i++) {      /* up to the apex, 2 px over the shelf's top */
        tick(&fx, BUTTON_JUMP);
    }
    tick(&fx, 0);
    tick(&fx, BUTTON_JUMP);                         /* a press as he is about to land on it */
    CHECK(!fx.player.somersaulting);
    bool jumped_again = false;
    for (int i = 0; i < 20 && !jumped_again; i++) {
        tick(&fx, 0);
        jumped_again = fx.player.body.vel.y < -100.0f;
    }
    CHECK(jumped_again);
    fixture_free(&fx);
}

static void test_a_press_on_the_ground_is_only_a_jump(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    tick(&fx, BUTTON_JUMP);
    CHECK(fx.player.body.vel.y < 0.0f);
    CHECK(!fx.player.somersaulting && !fx.player.somersault_used);
    fixture_free(&fx);
}

/* A full jump from the floor of column 6, then a second press `wait` ticks after the apex (negative: before it) with the button held `hold`
 * ticks: how high the first jump went, and how far above where he pressed the second one carried him. */
typedef struct DoubleJump {
    float first_rise;           /* px above the floor at the first apex */
    float second_rise;          /* px above the place of the second press at the second apex */
    bool somersaulting;
} DoubleJump;

static DoubleJump double_jump(int wait, int hold)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 6.0f * TILE_SIZE;
    settle(&fx);
    const float ground = feet(&fx);
    DoubleJump out = { 0 };
    tick(&fx, BUTTON_JUMP);
    float apex = ground;
    int since_apex = -1;                                /* ticks since the apex (-1: not there yet) */
    for (int i = 0; i < 200; i++) {
        tick(&fx, BUTTON_JUMP);
        apex = fminf(apex, feet(&fx));
        const float vy = fx.player.body.vel.y;
        if (wait < 0 && vy < 0.0f && vy > -PLAYER_JUMP_SPEED * 0.5f) {
            break;                                      /* still rising, past half way: press now */
        }
        if (vy >= 0.0f) {
            since_apex++;
        }
        if (since_apex >= wait && wait >= 0) {
            break;
        }
    }
    out.first_rise = ground - apex;
    tick(&fx, 0);                                       /* the button up: the next press is a press */
    const float press_y = feet(&fx);
    float second_apex = press_y;
    for (int i = 0; i < 120; i++) {
        tick(&fx, i < hold ? BUTTON_JUMP : 0u);
        if (i == 0) {
            out.somersaulting = fx.player.somersaulting;
        }
        second_apex = fminf(second_apex, feet(&fx));
    }
    out.second_rise = press_y - second_apex;
    fixture_free(&fx);
    return out;
}

static void test_the_second_jump_in_the_air_is_half_the_first_so_the_whole_is_one_and_a_half_times(void)
{
    /* Pressed at the apex of the first jump, button held: the second goes half as high as the first did (the user,
     * 2026-12-10: "50% the height of the first one, so the total height jumped would be 1.5x overall")... */
    const DoubleJump at_apex = double_jump(0, 120);
    CHECK_NEAR(at_apex.first_rise, PLAYER_JUMP_HEIGHT, 0.6f);
    CHECK_NEAR(at_apex.second_rise, PLAYER_DOUBLE_JUMP_HEIGHT, 1.0f);
    CHECK_NEAR(at_apex.second_rise / at_apex.first_rise, 0.5f, 0.03f);
    CHECK_NEAR(PLAYER_DOUBLE_JUMP_HEIGHT, 0.5f * PLAYER_JUMP_HEIGHT, 0.001f);
    CHECK_NEAR((at_apex.first_rise + at_apex.second_rise) / at_apex.first_rise, 1.5f, 0.03f);   /* 1.5x overall */
    CHECK(at_apex.somersaulting);                       /* and it is the somersault */
    /* ...the same wherever in the air it is pressed: rising, falling, nearly down */
    const DoubleJump rising = double_jump(-1, 120);
    CHECK(rising.second_rise > PLAYER_DOUBLE_JUMP_HEIGHT - 1.0f && rising.second_rise < PLAYER_DOUBLE_JUMP_HEIGHT + 1.0f);
    const DoubleJump falling = double_jump(6, 120);
    CHECK_NEAR(falling.second_rise, PLAYER_DOUBLE_JUMP_HEIGHT, 1.0f);
}

static void test_the_second_jump_is_cut_short_by_letting_go_as_the_first_is(void)
{
    const DoubleJump held = double_jump(0, 120);
    const DoubleJump tapped = double_jump(0, 2);
    CHECK(tapped.second_rise > 4.0f);
    CHECK(tapped.second_rise < held.second_rise * 0.8f);      /* (the cut caps the upward speed at PLAYER_JUMP_CUT_SPEED, 140: 18 px against 25) */
}

static void test_there_is_only_one_second_jump_and_landing_brings_it_back(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 6.0f * TILE_SIZE;
    settle(&fx);
    tick(&fx, BUTTON_JUMP);
    ticks(&fx, BUTTON_RIGHT, 9);
    const float run = fx.player.body.vel.x;
    tick(&fx, BUTTON_RIGHT | BUTTON_JUMP);              /* the second jump (steering is not touched by it) */
    CHECK(run > 0.0f && fx.player.body.vel.x >= run);
    CHECK(fx.player.somersaulting && fx.player.body.vel.y < -0.5f * PLAYER_JUMP_SPEED);        /* thrown up, slower than the first */
    CHECK_NEAR(fx.player.body.vel.y, -sqrtf(2.0f * GRAVITY * PLAYER_DOUBLE_JUMP_HEIGHT), 15.0f);       /* (less the tick of gravity that has already run) */
    while (fx.player.body.vel.y < 0.0f) {
        tick(&fx, 0);
    }
    tick(&fx, BUTTON_JUMP);                             /* a third: nothing, he is falling */
    CHECK(fx.player.body.vel.y > 0.0f);
    for (int i = 0; i < 300 && !fx.player.on_ground; i++) {
        tick(&fx, 0);
    }
    CHECK(fx.player.on_ground);
    tick(&fx, BUTTON_JUMP);                             /* the next jump... */
    CHECK_NEAR(fx.player.body.vel.y, -PLAYER_JUMP_SPEED, 15.0f);
    ticks(&fx, 0, 8);
    tick(&fx, BUTTON_JUMP);                             /* ...and its second one again */
    CHECK(fx.player.somersaulting && fx.player.body.vel.y < -0.5f * PLAYER_JUMP_SPEED);
    fixture_free(&fx);
}

static void test_early_and_ledge_presses_stay_ordinary_jumps(void)
{
    /* A press just after leaving a ledge is the usual coyote jump. */
    Fixture grace;
    fixture_init(&grace);
    walk_off_ledge(&grace);
    ticks(&grace, BUTTON_RIGHT, 1);
    tick(&grace, BUTTON_RIGHT | BUTTON_JUMP);
    CHECK(grace.player.body.vel.y < 0.0f);
    CHECK(!grace.player.somersaulting);
    fixture_free(&grace);

    /* ...and a press a moment before landing is remembered for the next jump,
     * not spent on a somersault. */
    Fixture early;
    fixture_init(&early);
    settle(&early);
    fall_until_near_floor(&early, 60.0f, 14.0f);
    tick(&early, BUTTON_JUMP);
    CHECK(!early.player.somersaulting);
    CHECK(hops_after_landing(&early, 20));
    fixture_free(&early);

    /* A press with time to spare is a somersault, and leaves no jump behind. */
    Fixture spare;
    fixture_init(&spare);
    settle(&spare);
    fall_until_near_floor(&spare, 100.0f, 70.0f);
    tick(&spare, BUTTON_JUMP);
    CHECK(spare.player.somersaulting);
    while (spare.player.body.vel.y < 0.0f) {
        tick(&spare, 0);                        /* (it throws him up first: the double jump) */
    }
    CHECK(!hops_after_landing(&spare, 120));
    fixture_free(&spare);
}

static int present_tiles_at(const Fixture *fx, int col, int row_lo, int row_hi)
{
    int count = 0;
    for (int row = row_lo; row <= row_hi; row++) {
        count += tilemap_get(&fx->map, col, row) == TILE_PRESENT;
    }
    return count;
}

static void test_a_somersault_smashes_what_it_falls_on(void)
{
    /* Over the stack of two presents (column 12): both go, he lands on the
     * floor beneath them. */
    Fixture fx;
    fixture_init(&fx);
    hang_over(&fx, 12, 60.0f);
    CHECK(present_tiles_at(&fx, 12, 10, 11) == 2);
    tick(&fx, BUTTON_JUMP);
    CHECK(fx.player.somersaulting);
    while (fx.player.body.vel.y < 0.0f) {
        tick(&fx, 0);                           /* up first (the double jump), then down on the stack */
    }
    for (int i = 0; i < 300 && !fx.player.on_ground; i++) {
        tick(&fx, 0);
    }
    CHECK(fx.player.on_ground);
    CHECK(present_tiles_at(&fx, 12, 10, 11) == 0);
    CHECK_NEAR(feet(&fx), 12.0 * TILE_SIZE, 0.001);
    CHECK(debris_pool_active_count(&fx.debris) > 0);
    fixture_free(&fx);

    /* Without the somersault the same fall just lands on the stack. */
    Fixture plain;
    fixture_init(&plain);
    hang_over(&plain, 12, 60.0f);
    for (int i = 0; i < 300 && !plain.player.on_ground; i++) {
        tick(&plain, 0);
    }
    CHECK(present_tiles_at(&plain, 12, 10, 11) == 2);
    CHECK_NEAR(feet(&plain), 10.0 * TILE_SIZE, 0.001);
    fixture_free(&plain);
}

static void test_a_somersault_spares_bricks_and_ends_on_them(void)
{
    Fixture fx;
    fixture_init(&fx);
    hang_over(&fx, 8, 50.0f);                   /* over the bar (row 10) */
    fx.player.body.pos.x += TILE_SIZE / 2.0f;   /* ...across both its tiles */
    tick(&fx, BUTTON_JUMP);
    CHECK(fx.player.somersaulting);
    for (int i = 0; i < 300 && !fx.player.on_ground; i++) {
        tick(&fx, 0);
    }
    CHECK(fx.player.on_ground);
    CHECK(!fx.player.somersaulting);
    CHECK(tilemap_get(&fx.map, 8, 10) == TILE_BRICK);
    CHECK(tilemap_get(&fx.map, 9, 10) == TILE_BRICK);
    CHECK_NEAR(feet(&fx), 10.0 * TILE_SIZE, 0.001);
    fixture_free(&fx);
}

static void test_only_a_falling_somersault_smashes(void)
{
    Rect box;
    Fixture fx;
    fixture_init(&fx);
    hang_over(&fx, 12, 60.0f);
    CHECK(!player_stomp_rect(&fx.player, &box));        /* not spinning */
    tick(&fx, BUTTON_JUMP);
    CHECK(!player_stomp_rect(&fx.player, &box));        /* spinning, but thrown up: not falling yet */
    while (fx.player.body.vel.y < 0.0f) {
        tick(&fx, 0);
    }
    CHECK(player_stomp_rect(&fx.player, &box));         /* falling and spinning */
    CHECK_NEAR(box.x, fx.player.body.pos.x, 0.001);
    CHECK_NEAR(box.y, feet(&fx), 0.001);
    CHECK(box.h > PLAYER_SOMERSAULT_REACH);

    fx.player.body.vel.y = -100.0f;                     /* rising: nothing */
    CHECK(!player_stomp_rect(&fx.player, &box));
    fixture_free(&fx);

    /* A somersault that rises into a present uses his head, as a jump does. */
    Fixture up;
    fixture_init(&up);
    up.player.body.pos = (Vec2){ 14.0f * TILE_SIZE + 2.0f,
                                 12.0f * TILE_SIZE - PLAYER_HEIGHT };
    settle(&up);
    ticks(&up, BUTTON_JUMP, 5);                 /* nearly at the present */
    tick(&up, 0);
    tick(&up, BUTTON_JUMP);
    CHECK(up.player.somersaulting);
    for (int i = 0; i < 60; i++) {
        tick(&up, 0);
    }
    CHECK(tilemap_get(&up.map, 14, 8) == TILE_EMPTY);   /* his head broke it */
    fixture_free(&up);
}

static void test_a_somersault_replaces_a_punch(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    tick(&fx, BUTTON_JUMP);
    ticks(&fx, 0, 3);
    tick(&fx, BUTTON_PUNCH);
    CHECK(fx.player.punch_timer > 0.0f);
    tick(&fx, BUTTON_JUMP);                     /* the somersault cancels it */
    CHECK(fx.player.somersaulting);
    CHECK(fx.player.punch_timer == 0.0f);
    tick(&fx, BUTTON_PUNCH);                    /* and he cannot punch in it */
    CHECK(fx.player.punch_timer == 0.0f);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_SOMERSAULT);
    fixture_free(&fx);
}

/* ---- Candy canes ---------------------------------------------------------- */

/* Plants one cane in front of column `col` and puts Bernie in front of it
 * (with the world's low bar taken away, so nothing is in the way of a throw). */
static void stand_at_cane(Fixture *fx, int col)
{
    tilemap_set(&fx->map, 8, 10, TILE_EMPTY);
    tilemap_set(&fx->map, 9, 10, TILE_EMPTY);
    canes_clear(&fx->canes);
    CHECK(canes_add(&fx->canes,
                    (Vec2){ ((float)col + 0.5f) * TILE_SIZE, 12.0f * TILE_SIZE },
                    false));
    fx->player.body.pos.x = ((float)col + 0.5f) * TILE_SIZE - PLAYER_WIDTH / 2.0f;
    settle(fx);
    CHECK(fx->player.on_ground && fx->player.on_snow);
}

static int flying_of_kind(const Fixture *fx, ProjectileKind kind)
{
    int count = 0;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &fx->projectiles.items[i];
        count += p->state == PROJECTILE_FLYING && p->kind == kind;
    }
    return count;
}

static int cane_pieces(const Fixture *fx)
{
    int count = 0;
    for (int i = 0; i < MAX_DEBRIS; i++) {
        count += fx->debris.items[i].active &&
                 fx->debris.items[i].source == DEBRIS_FROM_CANE;
    }
    return count;
}

static void test_shift_in_front_of_a_cane_throws_the_cane_not_snow(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    CHECK(canes_count(&fx.canes) == 1);

    bool wind = false, swing = false;
    int grabbed_tick = 0, flight_tick = 0;
    for (int i = 1; i < snow_ticks(PLAYER_SNOW_DURATION); i++) {
        tick(&fx, BUTTON_SNOW);
        wind = wind || player_pose(&fx.player) == PLAYER_POSE_CANE_WIND;
        swing = swing || player_pose(&fx.player) == PLAYER_POSE_CANE_SWING;
        if (i == 1) {
            CHECK(player_pose(&fx.player) == PLAYER_POSE_SNOW_BEND);
            CHECK(canes_count(&fx.canes) == 1);         /* not yet in his hand */
        }
        if (grabbed_tick == 0 && canes_count(&fx.canes) == 0) {
            grabbed_tick = i;
        }
        if (flight_tick == 0 && flying_of_kind(&fx, PROJECTILE_CANE) > 0) {
            flight_tick = i;
        }
        CHECK(flying_of_kind(&fx, PROJECTILE_SNOWBALL) == 0);   /* no snow */
    }
    CHECK(wind && swing);
    CHECK(grabbed_tick >= snow_ticks(PLAYER_SNOW_SCOOP_END) - 1);
    CHECK(grabbed_tick <= snow_ticks(PLAYER_SNOW_SCOOP_END) + 2);
    CHECK(flight_tick > grabbed_tick);
    CHECK(flight_tick <= snow_ticks(PLAYER_SNOW_RELEASE) + 1);
    CHECK(!player_has_sword(&fx.player));
    fixture_free(&fx);

    /* Away from the cane, Shift still scoops snow as it always did. */
    Fixture away;
    fixture_init(&away);
    settle(&away);
    canes_clear(&away.canes);
    CHECK(canes_add(&away.canes, (Vec2){ 7.5f * TILE_SIZE, 12.0f * TILE_SIZE }, false));
    ticks(&away, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_RELEASE) + 2);
    CHECK(flying_of_kind(&away, PROJECTILE_SNOWBALL) == 1);
    CHECK(canes_count(&away.canes) == 1);
    fixture_free(&away);
}

static void test_letting_go_before_the_grab_leaves_the_cane(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    ticks(&fx, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_SCOOP_END) - 4);
    tick(&fx, 0);
    CHECK(!fx.player.snow_active);
    CHECK(canes_count(&fx.canes) == 1);                 /* still standing */
    ticks(&fx, 0, 40);
    CHECK(flying_of_kind(&fx, PROJECTILE_CANE) == 0);
    fixture_free(&fx);

    /* Once it is in his hand the throw goes ahead, Shift or not. */
    Fixture held;
    fixture_init(&held);
    stand_at_cane(&held, 7);
    ticks(&held, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_SCOOP_END) + 2);
    CHECK(canes_count(&held.canes) == 0);
    bool thrown = false;
    for (int i = 0; i < 40; i++) {
        tick(&held, 0);
        thrown = thrown || flying_of_kind(&held, PROJECTILE_CANE) > 0;
    }
    CHECK(thrown);
    fixture_free(&held);
}

static void test_a_thrown_cane_shatters_like_a_present(void)
{
    /* Into the stack of presents at column 12: it breaks one and itself. */
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_PRESENT);
    ticks(&fx, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_RELEASE) + 2);
    for (int i = 0; i < 60 && flying_of_kind(&fx, PROJECTILE_CANE) > 0; i++) {
        tick(&fx, 0);
    }
    CHECK(flying_of_kind(&fx, PROJECTILE_CANE) == 0);
    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_EMPTY);
    CHECK(cane_pieces(&fx) == CANE_PIECE_COLS * CANE_PIECE_ROWS);
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        CHECK(fx.projectiles.items[i].state != PROJECTILE_BURST);   /* no poof */
    }
    fixture_free(&fx);

    /* Against nothing but the wall and floor it breaks all the same. */
    Fixture wall;
    fixture_init(&wall);
    stand_at_cane(&wall, 7);
    tick(&wall, BUTTON_LEFT);                           /* face the open side */
    wall.player.body.pos.x = 7.5f * TILE_SIZE - PLAYER_WIDTH / 2.0f;
    ticks(&wall, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_RELEASE) + 2);
    for (int i = 0; i < 90 && flying_of_kind(&wall, PROJECTILE_CANE) > 0; i++) {
        tick(&wall, 0);
    }
    CHECK(wall.player.facing == FACING_LEFT);
    CHECK(flying_of_kind(&wall, PROJECTILE_CANE) == 0);
    CHECK(cane_pieces(&wall) == CANE_PIECE_COLS * CANE_PIECE_ROWS);
    fixture_free(&wall);
}

static void test_ducking_in_front_of_a_cane_takes_it_as_a_sword(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    tick(&fx, BUTTON_DOWN);
    CHECK(fx.player.ducking);
    CHECK(player_has_sword(&fx.player));
    CHECK(fx.player.sword_hits == PLAYER_SWORD_HITS);
    CHECK(canes_count(&fx.canes) == 0);
    CHECK(!fx.player.snow_active);

    ticks(&fx, 0, 20);                                  /* he keeps it */
    CHECK(player_has_sword(&fx.player));
    fixture_free(&fx);

    /* Ducking anywhere else takes nothing. */
    Fixture away;
    fixture_init(&away);
    settle(&away);
    canes_clear(&away.canes);
    CHECK(canes_add(&away.canes, (Vec2){ 7.5f * TILE_SIZE, 12.0f * TILE_SIZE }, false));
    ticks(&away, BUTTON_DOWN, 10);
    CHECK(!player_has_sword(&away.player));
    CHECK(canes_count(&away.canes) == 1);
    fixture_free(&away);
}

static void test_only_one_cane_at_a_time(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    CHECK(canes_add(&fx.canes, (Vec2){ 7.5f * TILE_SIZE + 3.0f, 12.0f * TILE_SIZE },
                    false));
    tick(&fx, BUTTON_DOWN);
    CHECK(player_has_sword(&fx.player));
    CHECK(canes_count(&fx.canes) == 1);                 /* the other is left */

    ticks(&fx, BUTTON_DOWN, 10);                        /* ducking again: no */
    ticks(&fx, 0, 5);
    ticks(&fx, BUTTON_DOWN, 10);
    CHECK(canes_count(&fx.canes) == 1);
    CHECK(fx.player.sword_hits == PLAYER_SWORD_HITS);

    /* With a hand full Shift throws the sword rather than scooping snow. */
    ticks(&fx, 0, 5);
    ticks(&fx, BUTTON_SNOW, 3);
    CHECK(fx.player.snow_active && fx.player.cane_throw);
    CHECK(canes_count(&fx.canes) == 1);                 /* the other stays put */
    fixture_free(&fx);

    /* Nor can he grab one in the middle of throwing another. */
    Fixture busy;
    fixture_init(&busy);
    stand_at_cane(&busy, 7);
    CHECK(canes_add(&busy.canes, (Vec2){ 7.5f * TILE_SIZE + 3.0f, 12.0f * TILE_SIZE },
                    false));
    ticks(&busy, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_SCOOP_END) + 2);
    CHECK(canes_count(&busy.canes) == 1);               /* one taken, one left */
    CHECK(!player_has_sword(&busy.player));
    fixture_free(&busy);
}

static void test_shift_throws_the_sword_in_his_hand(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    tick(&fx, BUTTON_DOWN);
    CHECK(player_has_sword(&fx.player));
    ticks(&fx, 0, 20);                                  /* stands up, lets go */
    CHECK(!fx.player.snow_active);
    CHECK(player_has_sword(&fx.player));

    /* A press starts a throw: no bend, no scoop, a cane flies and the hand is
     * empty again. It is a cane, not a snowball. */
    tick(&fx, BUTTON_SNOW);
    CHECK(fx.player.cane_throw && fx.player.snow_active);
    CHECK(player_has_sword(&fx.player));                /* until it leaves */
    CHECK(player_pose(&fx.player) == PLAYER_POSE_CANE_WIND);
    tick(&fx, BUTTON_SNOW);
    CHECK(fx.player.body.vel.x == 0.0f);                /* planted while he winds up */
    ticks(&fx, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_RELEASE));
    CHECK(flying_of_kind(&fx, PROJECTILE_CANE) == 1);
    CHECK(flying_of_kind(&fx, PROJECTILE_SNOWBALL) == 0);
    CHECK(!player_has_sword(&fx.player));
    CHECK(canes_count(&fx.canes) == 0);                 /* nothing came out of the snow */

    /* With the hand empty again, Shift goes back to scooping snow. */
    ticks(&fx, 0, 60);
    tick(&fx, BUTTON_SNOW);
    CHECK(fx.player.snow_active && !fx.player.cane_throw);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_SNOW_BEND);
    fixture_free(&fx);
}

static void test_the_thrown_sword_must_be_a_fresh_press(void)
{
    /* Shift held down while he picks the cane up does not throw it at once. */
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    ticks(&fx, BUTTON_DOWN | BUTTON_SNOW, 3);
    CHECK(player_has_sword(&fx.player));
    CHECK(!fx.player.snow_active);
    ticks(&fx, BUTTON_SNOW, 30);                        /* up, still holding it */
    CHECK(!fx.player.snow_active);
    CHECK(player_has_sword(&fx.player));
    fixture_free(&fx);
}

static void test_a_thrown_sword_keeps_its_hits_if_the_throw_is_cut_short(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    tick(&fx, BUTTON_DOWN);
    ticks(&fx, 0, 20);
    fx.player.sword_hits = 2;

    tick(&fx, BUTTON_SNOW);                             /* begins to throw it... */
    CHECK(fx.player.snow_active);
    tick(&fx, BUTTON_DOWN);                             /* ...ducks: still his */
    CHECK(!fx.player.snow_active);
    CHECK(player_has_sword(&fx.player));
    CHECK(fx.player.sword_hits == 2);                   /* not made new again */
    CHECK(flying_of_kind(&fx, PROJECTILE_CANE) == 0);
    fixture_free(&fx);
}

static void test_a_thrown_sword_shatters_and_breaks_a_present(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    tick(&fx, BUTTON_DOWN);
    ticks(&fx, 0, 20);
    fx.player.body.pos.x = 11.0f * TILE_SIZE - 20.0f;   /* before the stack */
    settle(&fx);
    CHECK(tilemap_get(&fx.map, 12, 11) == TILE_PRESENT);
    tick(&fx, BUTTON_SNOW);
    ticks(&fx, BUTTON_SNOW, 90);
    CHECK(flying_of_kind(&fx, PROJECTILE_CANE) == 0);   /* it has broken up */
    CHECK(tilemap_get(&fx.map, 12, 11) != TILE_PRESENT);
    fixture_free(&fx);
}

static void test_ducking_after_the_grab_keeps_the_cane_as_a_sword(void)
{
    Fixture fx;
    fixture_init(&fx);
    stand_at_cane(&fx, 7);
    ticks(&fx, BUTTON_SNOW, snow_ticks(PLAYER_SNOW_SCOOP_END) + 2);
    CHECK(canes_count(&fx.canes) == 0);
    tick(&fx, BUTTON_SNOW | BUTTON_DOWN);
    CHECK(!fx.player.snow_active);
    CHECK(fx.player.sword_hits == PLAYER_SWORD_HITS);
    ticks(&fx, 0, 40);
    CHECK(flying_of_kind(&fx, PROJECTILE_CANE) == 0);   /* nothing is thrown */
    CHECK(player_has_sword(&fx.player));
    fixture_free(&fx);
}

/* Throws a punch and waits it out. */
static void swing(Fixture *fx)
{
    tick(fx, BUTTON_PUNCH);
    ticks(fx, 0, 25);
}

static void test_a_sword_reaches_further_than_a_fist(void)
{
    /* The stack of presents at column 12 is 12px beyond his body. */
    Fixture fist;
    fixture_init(&fist);
    settle(&fist);
    fist.player.body.pos.x = 12.0f * TILE_SIZE - 12.0f - PLAYER_WIDTH;
    settle(&fist);
    swing(&fist);
    CHECK(tilemap_get(&fist.map, 12, 11) == TILE_PRESENT);
    fixture_free(&fist);

    Fixture sword;
    fixture_init(&sword);
    settle(&sword);
    sword.player.body.pos.x = 12.0f * TILE_SIZE - 12.0f - PLAYER_WIDTH;
    sword.player.sword_hits = PLAYER_SWORD_HITS;
    settle(&sword);
    Rect box;
    tick(&sword, BUTTON_PUNCH);
    ticks(&sword, 0, 6);
    CHECK(player_fist_rect(&sword.player, &box) || sword.player.punch_timer > 0.0f);
    swing(&sword);
    CHECK(tilemap_get(&sword.map, 12, 11) == TILE_EMPTY);
    CHECK(sword.player.sword_hits == PLAYER_SWORD_HITS - 1);
    fixture_free(&sword);
}

static void test_a_sword_breaks_on_the_fifth_hit(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    fx.player.body.pos.x = 7.0f * TILE_SIZE;
    fx.player.sword_hits = PLAYER_SWORD_HITS;
    settle(&fx);

    /* Swings that smash nothing cost nothing: air, then a brick. */
    swing(&fx);
    CHECK(fx.player.sword_hits == PLAYER_SWORD_HITS);
    tilemap_set(&fx.map, 8, 11, TILE_BRICK);
    swing(&fx);
    CHECK(tilemap_get(&fx.map, 8, 11) == TILE_BRICK);
    CHECK(fx.player.sword_hits == PLAYER_SWORD_HITS);

    for (int hit = 1; hit <= PLAYER_SWORD_HITS; hit++) {
        tilemap_set(&fx.map, 8, 11, TILE_PRESENT);
        swing(&fx);
        CHECK(tilemap_get(&fx.map, 8, 11) == TILE_EMPTY);
        CHECK(fx.player.sword_hits == PLAYER_SWORD_HITS - hit);
        CHECK(player_has_sword(&fx.player) == (hit < PLAYER_SWORD_HITS));
        if (hit < PLAYER_SWORD_HITS) {
            CHECK(cane_pieces(&fx) == 0);               /* intact until the last */
        }
    }
    /* The fifth broke it, in a shower of pieces like a present's. */
    CHECK(cane_pieces(&fx) == CANE_PIECE_COLS * CANE_PIECE_ROWS);

    /* A plain fist again: reach is back to a fist's. */
    Rect box;
    tick(&fx, BUTTON_PUNCH);
    for (int i = 0; i < 10 && !player_fist_rect(&fx.player, &box); i++) {
        tick(&fx, 0);
    }
    CHECK(player_fist_rect(&fx.player, &box));
    CHECK_NEAR(box.w, PLAYER_FIST_REACH, 0.001);
    fixture_free(&fx);
}

static void test_a_sword_swing_hits_once_however_many_blocks_it_breaks(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    fx.player.body.pos.x = 7.0f * TILE_SIZE;
    fx.player.sword_hits = PLAYER_SWORD_HITS;
    settle(&fx);
    tilemap_set(&fx.map, 8, 11, TILE_PRESENT);
    tilemap_set(&fx.map, 8, 10, TILE_PRESENT);          /* a pair, one swing */
    swing(&fx);
    CHECK(tilemap_get(&fx.map, 8, 11) == TILE_EMPTY);
    CHECK(fx.player.sword_hits == PLAYER_SWORD_HITS - 1);
    fixture_free(&fx);
}

static void test_a_somersault_or_head_bump_does_not_wear_the_sword(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    fx.player.body.pos = (Vec2){ 14.0f * TILE_SIZE + 2.0f,
                                 12.0f * TILE_SIZE - PLAYER_HEIGHT };
    fx.player.sword_hits = PLAYER_SWORD_HITS;
    settle(&fx);
    ticks(&fx, BUTTON_JUMP, 8);                         /* bumps the present */
    ticks(&fx, 0, 60);
    CHECK(tilemap_get(&fx.map, 14, 8) == TILE_EMPTY);
    CHECK(fx.player.sword_hits == PLAYER_SWORD_HITS);
    fixture_free(&fx);
}

/* ---- Penguins ------------------------------------------------------------ */

/* A penguin of `size` standing on the floor with its near edge `gap` px from
 * Bernie's front edge (ahead of him if `ahead`, behind him otherwise). */
static int penguin_beside(Fixture *fx, float gap, bool ahead, int size)
{
    const Body *body = &fx->player.body;
    const float width = penguin_width(size);
    const bool right = (fx->player.facing == FACING_RIGHT) == ahead;
    const float centre = right ? body->pos.x + body->size.x + gap + width / 2.0f
                               : body->pos.x - gap - width / 2.0f;
    return penguins_add(&fx->penguins, (Vec2){ centre, 12.0f * TILE_SIZE }, size,
                       FACING_LEFT);
}

static void punch_through(Fixture *fx)
{
    tick(fx, BUTTON_PUNCH);
    ticks(fx, 0, (int)(PLAYER_PUNCH_DURATION * TICKS_PER_SECOND) + 2);
}

static void test_a_punch_throws_a_penguin_in_reach(void)
{
    for (int size = 0; size < PENGUIN_SIZES; size++) {    /* short and tall alike */
        Fixture fx;
        fixture_init(&fx);
        settle(&fx);
        fx.player.body.pos.x = 4.0f * TILE_SIZE;
        settle(&fx);
        const int near = penguin_beside(&fx, 3.0f, true, size);
        const int far = penguin_beside(&fx, 20.0f, true, size);
        const int behind = penguin_beside(&fx, 3.0f, false, size);
        punch_through(&fx);
        CHECK(fx.penguins.items[near].state == PENGUIN_FLYING);
        CHECK(fx.penguins.items[near].body.vel.x > 0.0f);        /* the way he faced */
        CHECK(fx.penguins.items[far].state == PENGUIN_WALKING);    /* out of reach */
        CHECK(fx.penguins.items[behind].state == PENGUIN_WALKING); /* behind him */
        fixture_free(&fx);
    }

    /* Facing left it goes left, and a ducked fist reaches as well. */
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 6.0f * TILE_SIZE;
    settle(&fx);
    tick(&fx, BUTTON_LEFT);
    CHECK(fx.player.facing == FACING_LEFT);
    ticks(&fx, BUTTON_DOWN, 4);
    CHECK(fx.player.ducking);
    const int hit = penguin_beside(&fx, 3.0f, true, 0);         /* the smallest */
    punch_through(&fx);
    CHECK(fx.penguins.items[hit].state == PENGUIN_FLYING);
    CHECK(fx.penguins.items[hit].body.vel.x < 0.0f);
    fixture_free(&fx);
}

static void test_a_second_punch_on_a_dazed_penguin_sends_it_off_for_good(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 4.0f * TILE_SIZE;
    settle(&fx);
    const int p = penguin_beside(&fx, 3.0f, true, 3);
    penguins_set_screen(&fx.penguins, 0.0f, 256.0f);
    punch_through(&fx);                                 /* the first blow */
    CHECK(fx.penguins.items[p].state == PENGUIN_FLYING && !fx.penguins.items[p].banished);

    /* It lands dazed in front of him again (as if he had run up to it). */
    fx.penguins.items[p].state = PENGUIN_DAZED;
    fx.penguins.items[p].timer = 1.0f;
    fx.penguins.items[p].body.vel = (Vec2){ 0.0f, 0.0f };
    fx.penguins.items[p].body.pos = (Vec2){ fx.player.body.pos.x + fx.player.body.size.x + 3.0f,
                                           12.0f * TILE_SIZE - fx.penguins.items[p].body.size.y };
    punch_through(&fx);                                 /* the second */
    CHECK(fx.penguins.items[p].state == PENGUIN_FLYING && fx.penguins.items[p].banished);
    fixture_free(&fx);

    /* A sword's hit on the finishing blow counts like any other. */
    Fixture armed;
    fixture_init(&armed);
    armed.player.body.pos.x = 4.0f * TILE_SIZE;
    armed.player.sword_hits = 3;
    settle(&armed);
    const int q = penguin_beside(&armed, 3.0f, true, 3);
    armed.penguins.items[q].state = PENGUIN_DAZED;
    armed.penguins.items[q].timer = 1.0f;
    punch_through(&armed);
    CHECK(armed.penguins.items[q].banished);
    CHECK(armed.player.sword_hits == 2);
    fixture_free(&armed);
}

static void test_a_sword_reaches_a_penguin_and_it_counts_as_a_hit(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 4.0f * TILE_SIZE;
    fx.player.sword_hits = 3;
    settle(&fx);
    const int out_of_fist_reach = penguin_beside(&fx, 13.0f, true, 3);
    punch_through(&fx);
    CHECK(fx.penguins.items[out_of_fist_reach].state == PENGUIN_FLYING);
    CHECK(fx.player.sword_hits == 2);                   /* a hit, so it wears */

    /* A swing at nothing costs nothing. */
    punch_through(&fx);
    CHECK(fx.player.sword_hits == 2);

    /* The last hit breaks the cane in the usual shower of pieces. */
    fx.player.sword_hits = 1;
    penguin_beside(&fx, 3.0f, true, 3);
    punch_through(&fx);
    CHECK(fx.player.sword_hits == 0 && !player_has_sword(&fx.player));
    CHECK(cane_pieces(&fx) == CANE_PIECE_COLS * CANE_PIECE_ROWS);
    fixture_free(&fx);

    /* Without a sword a hit on a penguin leaves no sword to wear. */
    Fixture plain;
    fixture_init(&plain);
    plain.player.body.pos.x = 4.0f * TILE_SIZE;
    settle(&plain);
    const int p = penguin_beside(&plain, 3.0f, true, 3);
    punch_through(&plain);
    CHECK(plain.penguins.items[p].state == PENGUIN_FLYING);
    CHECK(plain.player.sword_hits == 0 && cane_pieces(&plain) == 0);
    fixture_free(&plain);
}

static void test_a_somersault_landing_throws_the_penguin_under_it(void)
{
    Fixture fx;
    fixture_init(&fx);
    hang_over(&fx, 6, 60.0f);
    const Vec2 under = { 6.0f * TILE_SIZE + TILE_SIZE / 2.0f, 12.0f * TILE_SIZE };
    const int tall = penguins_add(&fx.penguins, under, PENGUIN_SIZES - 1, FACING_LEFT);
    const int other = penguins_add(&fx.penguins,
        (Vec2){ under.x + 80.0f, under.y }, 2, FACING_LEFT);
    tick(&fx, BUTTON_JUMP);
    CHECK(fx.player.somersaulting);
    for (int i = 0; i < 300 && fx.penguins.items[tall].state == PENGUIN_WALKING; i++) {
        tick(&fx, 0);
    }
    CHECK(fx.penguins.items[tall].state == PENGUIN_FLYING);
    CHECK(fx.penguins.items[other].state == PENGUIN_WALKING);
    fixture_free(&fx);

    /* The same fall without the somersault does not hurt it. */
    Fixture plain;
    fixture_init(&plain);
    hang_over(&plain, 6, 60.0f);
    const int safe = penguins_add(&plain.penguins, under, 2, FACING_LEFT);
    for (int i = 0; i < 120; i++) {
        tick(&plain, 0);
    }
    CHECK(plain.penguins.items[safe].state == PENGUIN_WALKING);
    fixture_free(&plain);
}

static void test_a_shove_sends_him_back_and_he_cannot_steer_it(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 6.0f * TILE_SIZE;
    settle(&fx);
    CHECK(fx.player.invulnerable_timer == 0.0f);

    CHECK(player_bump(&fx.player, -1));
    CHECK_NEAR(fx.player.body.vel.x, -PLAYER_BUMP_SPEED, 0.001);
    CHECK_NEAR(fx.player.body.vel.y, -PLAYER_BUMP_HOP, 0.001);
    CHECK(fx.player.invulnerable_timer > 0.0f && fx.player.stagger_timer > 0.0f);
    CHECK(!player_bump(&fx.player, 1));                 /* not twice in a row */
    CHECK_NEAR(fx.player.body.vel.x, -PLAYER_BUMP_SPEED, 0.001);

    /* Holding the other way does not stop the slide while he reels. */
    const int reeling = (int)(PLAYER_STAGGER_TIME * TICKS_PER_SECOND) - 2;
    ticks(&fx, BUTTON_RIGHT, reeling);
    CHECK_NEAR(fx.player.body.vel.x, -PLAYER_BUMP_SPEED, 0.5);
    CHECK(!fx.player.on_ground);
    /* ...but once he has recovered he steers again. */
    ticks(&fx, BUTTON_RIGHT, 8);
    CHECK(fx.player.stagger_timer == 0.0f);
    CHECK(fx.player.body.vel.x > -PLAYER_BUMP_SPEED + 20.0f || fx.player.on_ground);

    /* He can be shoved again once the grace has run out. */
    ticks(&fx, 0, (int)(PLAYER_INVULNERABLE_TIME * TICKS_PER_SECOND));
    CHECK(fx.player.invulnerable_timer == 0.0f);
    CHECK(player_bump(&fx.player, 1));
    CHECK(fx.player.body.vel.x > 0.0f);
    fixture_free(&fx);
}

static void test_a_shove_cuts_a_snow_throw_short(void)
{
    Fixture fx;
    fixture_init(&fx);
    fx.player.body.pos.x = 6.0f * TILE_SIZE;
    settle(&fx);
    ticks(&fx, BUTTON_SNOW, 8);
    CHECK(fx.player.snow_active);
    CHECK(player_bump(&fx.player, -1));
    ticks(&fx, BUTTON_SNOW, 10);                        /* still holding Shift */
    CHECK(fx.player.stagger_timer > 0.0f);
    CHECK(!fx.player.snow_active);                      /* cut short: no new one */
    CHECK(flying_of_kind(&fx, PROJECTILE_SNOWBALL) == 0);
    /* Back on his feet with Shift still down he scoops again, as usual. */
    bool scooped_again = false;
    for (int i = 0; i < 80; i++) {
        tick(&fx, BUTTON_SNOW);
        scooped_again = scooped_again || fx.player.snow_active ||
                        flying_of_kind(&fx, PROJECTILE_SNOWBALL) > 0;
    }
    CHECK(fx.player.stagger_timer == 0.0f);
    CHECK(scooped_again);
    fixture_free(&fx);
}

/* ---- Ladders -------------------------------------------------------------- */

/*
 * A ledge five tiles over the floor (rows 7-8, columns 5-12) with a ladder
 * beside it in column 4, rows 6-11: its top tile stands one above the ledge.
 */
static const char *const k_ladder_world[] = {
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "....H...........",
    "....H########...",
    "....H########...",
    "....H...........",
    "....H...........",
    ".P..H...........",
    "################",
    "################",
};
#define LADDER_ROWS ((int)(sizeof k_ladder_world / sizeof k_ladder_world[0]))
#define LEDGE_TOP_Y (7.0f * TILE_SIZE)

static void ladder_fixture(Fixture *fx)
{
    fixture_init(fx);
    tilemap_free(&fx->map);
    CHECK(tilemap_load_ascii(&fx->map, k_ladder_world, LADDER_ROWS, &fx->spawn));
    player_init(&fx->player, fx->spawn);
    fx->player.body.pos.x = 4.0f * TILE_SIZE + 2.0f;     /* at the foot of it */
    settle(fx);
}

static void test_up_grabs_a_ladder_and_climbs_it(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    CHECK(fx.player.on_ground && !fx.player.climbing);

    /* The Up key also jumps; on a ladder it must only climb. */
    ticks(&fx, BUTTON_UP | BUTTON_JUMP, 1);
    CHECK(fx.player.climbing);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_CLIMB);
    const float start = feet(&fx);
    ticks(&fx, BUTTON_UP | BUTTON_JUMP, 30);
    CHECK(fx.player.climbing);
    CHECK_NEAR(start - feet(&fx), PLAYER_CLIMB_SPEED * 0.5f, 3.0);
    CHECK_NEAR(fx.player.body.pos.x + fx.player.body.size.x / 2.0f,
               4.5f * TILE_SIZE, 0.01);             /* drawn onto the middle */
    CHECK(fx.player.climb_distance > 20.0f);
    CHECK(player_climb_step(&fx.player) == 0 || player_climb_step(&fx.player) == 1);

    /* All the way up he stops at the ledge's height, and stays there. */
    ticks(&fx, BUTTON_UP, 200);
    CHECK(fx.player.climbing);
    CHECK_NEAR(feet(&fx), LEDGE_TOP_Y, 0.001);
    ticks(&fx, BUTTON_UP, 20);
    CHECK_NEAR(feet(&fx), LEDGE_TOP_Y, 0.001);
    fixture_free(&fx);
}

static void test_a_ladder_holds_him_without_gravity(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 40);
    const float held = feet(&fx);
    ticks(&fx, 0, 60);                                  /* hands off the keys */
    CHECK(fx.player.climbing);
    CHECK_NEAR(feet(&fx), held, 0.001);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_CLIMB);
    fixture_free(&fx);
}

static void test_he_steps_off_the_top_onto_the_ledge(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 200);
    CHECK_NEAR(feet(&fx), LEDGE_TOP_Y, 0.001);

    ticks(&fx, BUTTON_RIGHT, 60);
    CHECK(!fx.player.climbing);
    CHECK(fx.player.on_ground);
    CHECK_NEAR(feet(&fx), LEDGE_TOP_Y, 0.001);          /* up on the ledge */
    CHECK(fx.player.body.pos.x > 5.0f * TILE_SIZE);
    fixture_free(&fx);
}

static void test_a_sideways_press_part_way_up_does_not_step_off(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 60);
    CHECK(feet(&fx) > LEDGE_TOP_Y + 20.0f);
    ticks(&fx, BUTTON_RIGHT, 10);
    CHECK(fx.player.climbing);
    CHECK(fx.player.facing == FACING_RIGHT);
    fixture_free(&fx);
}

static void test_down_climbs_back_and_lets_go_on_the_ground(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 80);
    const float top = feet(&fx);
    ticks(&fx, BUTTON_DOWN, 20);
    CHECK(fx.player.climbing);
    CHECK(feet(&fx) > top);
    ticks(&fx, BUTTON_DOWN, 200);
    CHECK(!fx.player.climbing);
    CHECK(fx.player.on_ground);
    CHECK_NEAR(feet(&fx), 12.0 * TILE_SIZE, 0.001);
    /* Still holding Down on the floor he only ducks: no grabbing it again. */
    ticks(&fx, BUTTON_DOWN, 10);
    CHECK(!fx.player.climbing);
    fixture_free(&fx);
}

static void test_a_jump_key_leaves_the_ladder(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 60);
    const float at = feet(&fx);
    ticks(&fx, 0, 2);
    tick(&fx, BUTTON_JUMP | BUTTON_LEFT);
    CHECK(!fx.player.climbing);
    CHECK(fx.player.body.vel.y < 0.0f);
    CHECK(fx.player.body.vel.x < 0.0f);
    ticks(&fx, BUTTON_LEFT, 10);
    CHECK(feet(&fx) < at);
    ticks(&fx, 0, 120);
    CHECK(fx.player.on_ground);                         /* and down he comes */
    fixture_free(&fx);
}

static void test_a_ladder_is_only_grabbed_on_purpose(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_RIGHT, 6);                        /* walks into it */
    ticks(&fx, BUTTON_LEFT, 20);
    ticks(&fx, BUTTON_JUMP, 3);                         /* jumps past it */
    ticks(&fx, 0, 80);
    CHECK(!fx.player.climbing);
    fixture_free(&fx);
}

static void test_he_cannot_fight_from_a_ladder(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 40);
    ticks(&fx, BUTTON_PUNCH, 10);
    CHECK(fx.player.climbing);
    CHECK(fx.player.punch_timer == 0.0f);
    ticks(&fx, BUTTON_SNOW, 20);
    CHECK(fx.player.climbing);
    CHECK(!fx.player.snow_active);
    CHECK(flying_of_kind(&fx, PROJECTILE_SNOWBALL) == 0);
    fixture_free(&fx);
}

static void test_a_shove_knocks_him_off_the_ladder(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 60);
    CHECK(player_bump(&fx.player, 1));
    CHECK(!fx.player.climbing);
    ticks(&fx, 0, 120);
    CHECK(fx.player.on_ground);
    CHECK_NEAR(feet(&fx), 12.0 * TILE_SIZE, 0.001);
    fixture_free(&fx);
}

static void test_walking_off_the_ledge_toward_the_ladder_can_grab_it(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 200);
    ticks(&fx, BUTTON_RIGHT, 60);                       /* up on the ledge */
    CHECK(fx.player.on_ground && !fx.player.climbing);
    ticks(&fx, BUTTON_LEFT, 41);                        /* back to its edge */
    CHECK(fx.player.on_ground);
    /* Down to start the way back: he lowers himself onto the rungs. */
    bool grabbed = false;
    for (int i = 0; i < 90 && !grabbed; i++) {
        tick(&fx, BUTTON_LEFT | BUTTON_DOWN);
        grabbed = fx.player.climbing;
    }
    CHECK(grabbed);
    ticks(&fx, BUTTON_DOWN, 250);
    CHECK(fx.player.on_ground);
    CHECK_NEAR(feet(&fx), 12.0 * TILE_SIZE, 0.001);
    fixture_free(&fx);
}

/* The second level: a row of stones TERRACE_STEP_ROWS higher over the widest gap
 * the generator leaves must be a jump he can make from the end of the first. */
static void test_he_can_jump_from_one_platform_up_to_the_next(void)
{
    static const char *const k_rows[] = {
        "................................",
        "................................",
        "................................",
        "................................",
        "................................",
        "............BBBBBB..............",   /* row 5: the second level */
        "................................",
        ".....BBBBBB.....................",   /* row 7: the first */
        "................................",
        "................................",
        "................................",
        ".P..............................",
        "################################",
        "################################",
    };
    for (int gap = TERRACE_STEP_GAP_MIN; gap <= TERRACE_STEP_GAP_MAX; gap++) {
        /* The upper row starts `gap` columns after the first one's end (col 10). */
        char upper[33];
        memset(upper, '.', 32);
        upper[32] = '\0';
        for (int c = 11 + gap; c < 11 + gap + 6; c++) {
            upper[c] = 'B';
        }
        const char *rows[14];
        for (int r = 0; r < 14; r++) {
            rows[r] = k_rows[r];
        }
        rows[5] = upper;

        Fixture fx;
        fixture_init(&fx);
        tilemap_free(&fx.map);
        CHECK(tilemap_load_ascii(&fx.map, rows, 14, &fx.spawn));
        player_init(&fx.player, fx.spawn);
        fx.player.body.pos = (Vec2){ 6.0f * TILE_SIZE, 7.0f * TILE_SIZE -
                                     fx.player.body.size.y };
        settle(&fx);
        CHECK(fx.player.on_ground && feet(&fx) == 7.0f * TILE_SIZE);

        /* Runs to the end of the first row and jumps from its very last pixels. */
        bool jumped = false;
        for (int i = 0; i < 240; i++) {
            const float edge = 11.0f * TILE_SIZE;
            const bool go = !jumped && fx.player.body.pos.x + fx.player.body.size.x >=
                                           edge - 4.0f;
            jumped = jumped || go;
            tick(&fx, i < 90 ? (BUTTON_RIGHT | (jumped ? BUTTON_JUMP : 0)) : 0);
        }
        CHECK(fx.player.on_ground);
        CHECK_NEAR(feet(&fx), 5.0 * TILE_SIZE, 0.001);          /* up on the second level */
        CHECK(fx.player.body.pos.x > (float)((11 + gap) * TILE_SIZE) - 12.0f);
        fixture_free(&fx);
    }
}

/*
 * Holding Up and the way to the platform all the way up (the keys really held
 * together: Up is also a jump key) climbs and steps off in one smooth motion:
 * the climbing pose ends exactly once and he does not grab the ladder again
 * while he is still over it, with Up still down.
 */
static void climb_out_holding(Fixture *fx, int dir)
{
    const uint32_t keys = BUTTON_UP | BUTTON_JUMP |
                          (dir > 0 ? BUTTON_RIGHT : BUTTON_LEFT);
    int pose_changes = 0;
    int since_leaving = -1;
    bool was_climbing = false;
    for (int i = 0; i < 400 && since_leaving < 20; i++) {
        tick(fx, keys);
        const bool now = fx->player.climbing;
        pose_changes += now != was_climbing ? 1 : 0;
        if (since_leaving >= 0) {
            since_leaving++;
            CHECK(!now);                                /* never back on it */
            /* Straight out, not into the side of the platform: no lost speed. */
            if (since_leaving <= 8) {
                CHECK(fabsf(fx->player.body.vel.x) >= PLAYER_CLIMB_MOUNT_SPEED - 1.0f);
            }
        } else if (was_climbing && !now) {
            since_leaving = 0;
        }
        was_climbing = now;
    }
    CHECK(since_leaving >= 0);
    CHECK(pose_changes == 2);                           /* on once, off once */
    CHECK(!fx->player.climbing);
    CHECK(fx->player.on_ground);
    CHECK_NEAR(feet(fx), LEDGE_TOP_Y, 0.001);           /* up on the platform */
}

static void test_up_and_the_way_out_climb_out_without_flicker(void)
{
    Fixture fx;
    ladder_fixture(&fx);                                /* ladder on the left */
    climb_out_holding(&fx, 1);
    CHECK(fx.player.body.pos.x > 5.0f * TILE_SIZE + 4.0f);   /* and on his way along it */
    fixture_free(&fx);

    /* The same with the ladder on the right of the platform. */
    static const char *const k_mirror[] = {
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "...........H....",
        "...########H....",
        "...########H....",
        "...........H....",
        "...........H....",
        "..P........H....",
        "################",
        "################",
    };
    fixture_init(&fx);
    tilemap_free(&fx.map);
    CHECK(tilemap_load_ascii(&fx.map, k_mirror, 14, &fx.spawn));
    player_init(&fx.player, fx.spawn);
    fx.player.body.pos.x = 11.0f * TILE_SIZE + 2.0f;
    settle(&fx);
    climb_out_holding(&fx, -1);
    CHECK(fx.player.body.pos.x < 10.0f * TILE_SIZE);
    fixture_free(&fx);
}

static void test_the_lock_after_stepping_off_lifts_so_he_can_grab_again(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 200);
    tick(&fx, BUTTON_UP | BUTTON_RIGHT);                /* steps off, Up held */
    CHECK(!fx.player.climbing);
    CHECK(fx.player.climb_lock);                        /* Up still down, still over it */
    ticks(&fx, 0, 1);                                   /* hands off: free again */
    CHECK(!fx.player.climb_lock);
    fixture_free(&fx);
}

static void test_scooping_needs_no_canes_to_look_at(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);
    fx.player.on_snow = true;
    input_update(&fx.input, BUTTON_SNOW);
    player_snow_try_start(&fx.player, &fx.input, NULL, &fx.projectiles);   /* no cane field at all */
    CHECK(fx.player.snow_active && !fx.player.cane_throw);
    fixture_free(&fx);
}

static void test_a_ladder_that_goes_from_under_him_lets_him_go(void)
{
    Fixture fx;
    ladder_fixture(&fx);
    ticks(&fx, BUTTON_UP, 20);
    CHECK(fx.player.climbing);
    for (int row = 6; row <= 11; row++) {               /* the whole ladder is taken away */
        tilemap_set(&fx.map, 4, row, TILE_EMPTY);
    }
    ticks(&fx, 0, 1);
    CHECK(!fx.player.climbing);
    ticks(&fx, 0, 240);
    CHECK(fx.player.on_ground && !fx.player.climbing); /* and gravity has him again */
    fixture_free(&fx);
}

static void test_a_blow_that_lands_bounces_him_up_and_back_unless_he_is_on_a_ladder(void)
{
    Player player;
    player_init(&player, (Vec2){ 100.0f, 100.0f });
    player.facing = FACING_RIGHT;
    player_recoil_from_blow(&player);
    CHECK_NEAR(player.body.vel.y, -BLOW_RECOIL_HOP, 0.001f);
    CHECK_NEAR(player.body.vel.x, -BLOW_RECOIL_BACK, 0.001f);              /* he faced right: he is nudged left */
    player.facing = FACING_LEFT;
    player.body.vel = (Vec2){ 0.0f, 0.0f };
    player_recoil_from_blow(&player);
    CHECK(player.body.vel.x > 0.0f && player.body.vel.y < 0.0f);
    player.climbing = true;                                                 /* a ladder holds him */
    player.body.vel = (Vec2){ 0.0f, 0.0f };
    player.blow_landed = false;
    player_recoil_from_blow(&player);
    CHECK(player.body.vel.x == 0.0f && player.body.vel.y == 0.0f);
    CHECK(player.blow_landed);                                              /* ...but the blow was struck, and is heard */
    player_recoil_from_blow(NULL);                                          /* and nobody is nobody */
}

void test_player(void)
{
    test_a_blow_that_lands_bounces_him_up_and_back_unless_he_is_on_a_ladder();
    test_up_and_the_way_out_climb_out_without_flicker();
    test_the_lock_after_stepping_off_lifts_so_he_can_grab_again();
    test_he_can_jump_from_one_platform_up_to_the_next();
    test_up_grabs_a_ladder_and_climbs_it();
    test_a_ladder_holds_him_without_gravity();
    test_he_steps_off_the_top_onto_the_ledge();
    test_a_sideways_press_part_way_up_does_not_step_off();
    test_down_climbs_back_and_lets_go_on_the_ground();
    test_a_jump_key_leaves_the_ladder();
    test_a_ladder_is_only_grabbed_on_purpose();
    test_he_cannot_fight_from_a_ladder();
    test_a_shove_knocks_him_off_the_ladder();
    test_walking_off_the_ledge_toward_the_ladder_can_grab_it();
    test_a_punch_throws_a_penguin_in_reach();
    test_a_second_punch_on_a_dazed_penguin_sends_it_off_for_good();
    test_a_sword_reaches_a_penguin_and_it_counts_as_a_hit();
    test_a_somersault_landing_throws_the_penguin_under_it();
    test_a_shove_sends_him_back_and_he_cannot_steer_it();
    test_a_shove_cuts_a_snow_throw_short();
    test_stands_on_floor();
    test_walk_accelerates_and_stops();
    test_turning_brakes_before_reversing();
    test_wall_blocks_walking();
    test_variable_jump_height();
    test_jump_is_a_symmetric_parabola();
    test_no_uppercut_without_a_present();
    test_uppercut_under_a_present();
    test_uppercut_waits_until_the_present_is_in_reach();
    test_brick_in_the_way_means_no_uppercut();
    test_walking_off_a_ledge_is_a_plain_fall();
    test_arm_stays_up_after_breaking_a_present();
    test_head_bump_breaks_present();
    test_head_bump_creates_all_pieces_and_stops_the_jump();
    test_head_bump_spares_bricks();
    test_punch_also_shatters_presents();
    test_air_control();
    test_jump_needs_a_fresh_press();
    test_jump_buffer();
    test_a_second_press_in_the_air_starts_a_somersault();
    test_a_shelf_is_walked_under_jumped_up_through_and_stood_on();
    test_a_press_just_before_landing_on_a_shelf_is_a_buffered_jump();
    test_a_press_on_the_ground_is_only_a_jump();
    test_the_second_jump_in_the_air_is_half_the_first_so_the_whole_is_one_and_a_half_times();
    test_the_second_jump_is_cut_short_by_letting_go_as_the_first_is();
    test_there_is_only_one_second_jump_and_landing_brings_it_back();
    test_early_and_ledge_presses_stay_ordinary_jumps();
    test_a_somersault_smashes_what_it_falls_on();
    test_a_somersault_spares_bricks_and_ends_on_them();
    test_only_a_falling_somersault_smashes();
    test_a_somersault_replaces_a_punch();
    test_shift_in_front_of_a_cane_throws_the_cane_not_snow();
    test_letting_go_before_the_grab_leaves_the_cane();
    test_a_thrown_cane_shatters_like_a_present();
    test_ducking_in_front_of_a_cane_takes_it_as_a_sword();
    test_only_one_cane_at_a_time();
    test_shift_throws_the_sword_in_his_hand();
    test_the_thrown_sword_must_be_a_fresh_press();
    test_a_thrown_sword_keeps_its_hits_if_the_throw_is_cut_short();
    test_a_thrown_sword_shatters_and_breaks_a_present();
    test_ducking_after_the_grab_keeps_the_cane_as_a_sword();
    test_a_sword_reaches_further_than_a_fist();
    test_a_sword_breaks_on_the_fifth_hit();
    test_a_sword_swing_hits_once_however_many_blocks_it_breaks();
    test_a_somersault_or_head_bump_does_not_wear_the_sword();
    test_coyote_time();
    test_duck_and_stand();
    test_ducked_bernie_walks_at_half_speed();
    test_ducking_at_a_run_slides_down_to_half_speed();
    test_ducked_walk_cycle_runs();
    test_low_ceiling_forces_duck();
    test_punch_breaks_presents();
    test_air_punch_breaks_present_at_fist_height();
    test_punch_out_of_reach_breaks_nothing();
    test_punch_timing_and_moving_punch();
    test_punch_cannot_be_restarted_mid_punch();
    test_snow_phases_are_in_order();
    test_snow_cycle_scoops_then_throws();
    test_snow_released_early_aborts();
    test_snow_may_be_released_after_the_throw();
    test_snow_rate_of_fire_is_half_of_back_to_back();
    test_snow_repeats_while_held_at_half_rate();
    test_snow_rests_between_throws();
    test_tapping_shift_does_not_beat_the_rate();
    test_aborted_throw_costs_no_rest();
    test_snow_plants_him_on_the_spot();
    test_snow_plants_a_ducked_bernie_too();
    test_snow_forbids_jumping();
    test_snow_keeps_the_facing_until_the_next_cycle();
    test_snow_needs_the_ground();
    test_snow_ball_breaks_a_present();
    test_snow_excludes_punch_and_ducking();
    test_snow_waits_while_a_punch_is_busy();
    test_snow_waits_for_a_free_slot();
    test_snow_is_scooped_only_from_snowy_ground();
    test_shift_is_useless_without_snow();
    test_walking_onto_snow_makes_shift_work();
    test_respawn_after_falling();
    test_he_drops_in_from_above_and_is_a_dropper_only_until_he_lands();
    test_scooping_needs_no_canes_to_look_at();
    test_a_ladder_that_goes_from_under_him_lets_him_go();
}
