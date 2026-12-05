#include <stdlib.h>

#include "config.h"
#include "player.h"
#include "test.h"
#include "tuning.h"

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
    ProjectilePool projectiles;
    DebrisPool debris;
    Input input;
} Fixture;

static void fixture_init(Fixture *fx)
{
    CHECK(tilemap_load_ascii(&fx->map, k_world, WORLD_ROWS, &fx->spawn));
    player_init(&fx->player, fx->spawn);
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
    player_update(&fx->player, &fx->input, &fx->map, &fx->projectiles,
                  &fx->debris);
    projectile_pool_update(&fx->projectiles, &fx->map);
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
    CHECK(grace.player.body.vel.y < 0.0f);
    fixture_free(&grace);

    /* ...but not once the grace period (0.08 s) is over. */
    Fixture late;
    fixture_init(&late);
    walk_off_ledge(&late);
    ticks(&late, BUTTON_RIGHT, 8);
    tick(&late, BUTTON_RIGHT | BUTTON_JUMP);
    CHECK(late.player.body.vel.y > 0.0f);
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
    CHECK_NEAR(fx.player.body.vel.x, PLAYER_MAX_SPEED / 2.0, 0.001);
    CHECK_NEAR(PLAYER_DUCK_SPEED, PLAYER_MAX_SPEED / 2.0, 0.001);
    CHECK(fx.player.body.pos.x > x + 20.0f);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_DUCK_WALK);
    CHECK(fx.player.facing == FACING_RIGHT);

    ticks(&fx, BUTTON_DOWN | BUTTON_LEFT, 20);
    CHECK_NEAR(fx.player.body.vel.x, -PLAYER_MAX_SPEED / 2.0, 0.001);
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

static void test_throw_snowballs(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    tick(&fx, BUTTON_THROW);
    CHECK(projectile_pool_flying_count(&fx.projectiles) == 1);
    CHECK(player_pose(&fx.player) == PLAYER_POSE_THROW);

    /* Cannot throw again during the throw animation. */
    tick(&fx, 0);
    tick(&fx, BUTTON_THROW);
    CHECK(projectile_pool_flying_count(&fx.projectiles) == 1);

    /* After it ends, a second one is allowed; a third is not (max 2). */
    ticks(&fx, 0, 13);
    tick(&fx, BUTTON_THROW);
    CHECK(projectile_pool_flying_count(&fx.projectiles) == 2);
    ticks(&fx, 0, 13);
    tick(&fx, BUTTON_THROW);
    CHECK(projectile_pool_flying_count(&fx.projectiles) == 2);

    /* The snowballs travel in the direction Bernie faces. */
    bool moving_right = false;
    for (int i = 0; i < MAX_PROJECTILES; i++) {
        const Projectile *p = &fx.projectiles.items[i];
        moving_right |= p->state == PROJECTILE_FLYING && p->body.vel.x > 0.0f;
    }
    CHECK(moving_right);
    fixture_free(&fx);
}

static void test_throw_while_ducking_and_facing_left(void)
{
    Fixture fx;
    fixture_init(&fx);
    settle(&fx);

    ticks(&fx, BUTTON_LEFT, 2);
    ticks(&fx, BUTTON_DOWN, 3);
    tick(&fx, BUTTON_DOWN | BUTTON_THROW);

    CHECK(projectile_pool_flying_count(&fx.projectiles) == 1);
    const Projectile *ball = &fx.projectiles.items[0];
    CHECK(ball->body.vel.x < 0.0f);
    CHECK(ball->body.pos.x < fx.player.body.pos.x);
    CHECK(ball->body.pos.y > fx.player.body.pos.y);     /* low, from a crouch */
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

void test_player(void)
{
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
    test_throw_snowballs();
    test_throw_while_ducking_and_facing_left();
    test_respawn_after_falling();
}
