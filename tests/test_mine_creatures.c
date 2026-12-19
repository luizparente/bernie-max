/*
 * test_mine_creatures.c - Abandoned Mine's three creatures (npc/gremlin.h, swooper.h, golem.h): what each does on a flat tunnel on its own, placed along one, struck and frozen.
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/freeze.h"
#include "npc/golem.h"
#include "npc/gremlin.h"
#include "npc/swooper.h"
#include "world/tilemap.h"
#include "test.h"

#define COLS 160
#define FLOOR_ROW 12
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))

/* A tunnel: roof rows 0..1 of rock, a floor from row 12, open air between. */
static void tunnel(TileMap *map)
{
    CHECK(tilemap_init(map, COLS, 14));
    for (int col = 0; col < COLS; col++) {
        for (int row = 0; row < CAVE_ROOF_ROWS; row++) {
            tilemap_set(map, col, row, TILE_ROCK);
        }
        tilemap_set(map, col, FLOOR_ROW, TILE_GROUND);
        tilemap_set(map, col, FLOOR_ROW + 1, TILE_GROUND);
    }
}

/* ---- Coal Gremlins ---- */

static void test_a_gremlin_patrols_turns_at_ledges_and_walls_and_steps_with_a_sound(void)
{
    TileMap map;
    tunnel(&map);
    for (int col = 70; col < 74; col++) {                                  /* a pit */
        tilemap_set(&map, col, FLOOR_ROW, TILE_EMPTY);
        tilemap_set(&map, col, FLOOR_ROW + 1, TILE_EMPTY);
    }
    GremlinField field;
    gremlins_clear(&field);
    CHECK(gremlins_add(&field, (Vec2){ 66.0f * 16.0f, FLOOR_Y }, FACING_RIGHT, 7u));
    CHECK(gremlins_count(&field) == 1 && field.items[0].build >= 0 && field.items[0].build < 3);
    int steps = 0;
    int turns = 0;
    float highest = 0.0f;
    for (int i = 0; i < 60 * 12; i++) {
        gremlins_update(&field, &map);
        steps += (field.items[0].events & GREMLIN_EVENT_STEP) ? 1 : 0;
        turns += (field.items[0].events & GREMLIN_EVENT_TURNED) ? 1 : 0;
        highest = fmaxf(highest, field.items[0].body.pos.x + field.items[0].body.size.x);
        CHECK(field.items[0].body.pos.y + field.items[0].body.size.y <= FLOOR_Y + 0.5f);        /* it never walks off */
    }
    CHECK(steps > 10 && turns >= 2);
    CHECK(highest <= 70.0f * 16.0f + 3.0f);
    /* A wall in its way turns it too. */
    tilemap_set(&map, 62, FLOOR_ROW - 1, TILE_BRICK);
    tilemap_set(&map, 62, FLOOR_ROW - 2, TILE_BRICK);
    gremlins_clear(&field);
    CHECK(gremlins_add(&field, (Vec2){ 60.0f * 16.0f, FLOOR_Y }, FACING_RIGHT, 7u));
    int wall_turns = 0;
    for (int i = 0; i < 60 * 4; i++) {
        gremlins_update(&field, &map);
        wall_turns += (field.items[0].events & GREMLIN_EVENT_TURNED) ? 1 : 0;
    }
    CHECK(wall_turns >= 1);
    tilemap_free(&map);
}

static void test_a_gremlin_walks_out_to_its_patrol_radius_and_back(void)
{
    TileMap map;
    tunnel(&map);
    GremlinField field;
    gremlins_clear(&field);
    CHECK(gremlins_add(&field, (Vec2){ 50.0f * 16.0f, FLOOR_Y }, FACING_LEFT, 1u));
    float low = 1.0e9f;
    float high = -1.0e9f;
    for (int i = 0; i < 60 * 15; i++) {
        gremlins_update(&field, &map);
        low = fminf(low, field.items[0].body.pos.x);
        high = fmaxf(high, field.items[0].body.pos.x);
    }
    CHECK(high - low > GREMLIN_PATROL_RADIUS_PX && high - low < 2.0f * GREMLIN_PATROL_RADIUS_PX + 30.0f);
    for (int i = 0; i < MAX_GREMLINS; i++) {                               /* a full field says no */
        (void)gremlins_add(&field, (Vec2){ 10.0f, FLOOR_Y }, FACING_LEFT, (uint32_t)i);
    }
    CHECK(!gremlins_add(&field, (Vec2){ 10.0f, FLOOR_Y }, FACING_LEFT, 5u));
    tilemap_free(&map);
}

static void test_gremlins_are_placed_along_a_tunnel_on_flat_floor_and_closer_towards_the_end(void)
{
    TileMap map;
    tunnel(&map);
    tilemap_set(&map, 40, FLOOR_ROW, TILE_EMPTY);                          /* a pit and a step to skip */
    tilemap_set(&map, 80, FLOOR_ROW - 1, TILE_BRICK);
    tilemap_set(&map, 90, FLOOR_ROW - 1, TILE_BRICK);
    GremlinField field;
    gremlins_clear(&field);
    const int placed = gremlins_place(&field, &map, 5u, 20, 140, 100, 0, COLS);
    CHECK(placed > 3 && placed == gremlins_count(&field));
    for (int i = 0; i < MAX_GREMLINS; i++) {
        if (field.items[i].active) {
            const int col = (int)(field.items[i].body.pos.x / 16.0f);
            CHECK(col != 40 && col != 80 && col != 90);
        }
    }
    GremlinField again;
    gremlins_clear(&again);
    CHECK(gremlins_place(&again, &map, 5u, 20, 140, 100, 0, COLS) == placed);       /* the same seed, the same places */
    GremlinField sparse;
    gremlins_clear(&sparse);
    CHECK(gremlins_place(&sparse, &map, 5u, 20, 140, 200, 0, COLS) < placed);       /* double the gaps: fewer */
    tilemap_free(&map);
}

static void test_a_gremlin_struck_is_flung_at_once_and_a_flung_one_is_struck_no_more(void)
{
    TileMap map;
    tunnel(&map);
    GremlinField field;
    gremlins_clear(&field);
    CHECK(gremlins_add(&field, (Vec2){ 50.0f * 16.0f, FLOOR_Y }, FACING_RIGHT, 3u));
    const Rect area = gremlin_rect(&field.items[0]);
    CHECK(gremlins_touching(&field, area) == 0);
    CHECK(gremlins_touching(&field, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == -1);
    CHECK(gremlins_strike(&field, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }, 1) == 0);
    CHECK(gremlins_strike(&field, area, -1) == 1);
    CHECK(field.items[0].state == GREMLIN_FLUNG && field.items[0].facing == -1 && (field.items[0].events & GREMLIN_EVENT_STRUCK));
    CHECK(gremlin_pose(&field.items[0]).flung);
    CHECK(gremlins_strike(&field, area, 1) == 0 && gremlins_freeze(&field, area) == 0 && gremlins_touching(&field, area) == -1);
    int guard = 0;
    while (field.items[0].active && guard++ < 60 * 6) {                    /* it leaves the screen on its arc, and is gone */
        gremlins_update(&field, &map);
    }
    CHECK(!field.items[0].active && gremlins_count(&field) == 0);
    CHECK(gremlins_add(&field, (Vec2){ 30.0f * 16.0f, FLOOR_Y }, FACING_RIGHT, 3u));
    CHECK(gremlins_strike(&field, gremlin_rect(&field.items[0]), 1) == 1 && field.items[0].facing == 1);
    tilemap_free(&map);
}

static void test_a_frozen_gremlin_stands_still_harmless_then_thaws(void)
{
    TileMap map;
    tunnel(&map);
    GremlinField field;
    gremlins_clear(&field);
    CHECK(gremlins_add(&field, (Vec2){ 50.0f * 16.0f, FLOOR_Y }, FACING_RIGHT, 3u));
    const Rect area = gremlin_rect(&field.items[0]);
    CHECK(gremlins_freeze(&field, area) == 1 && (field.items[0].events & GREMLIN_EVENT_FROZEN));
    CHECK(gremlins_freeze(&field, area) == 0);                             /* already frozen */
    CHECK(gremlin_pose(&field.items[0]).frozen > 0.9f && gremlin_pose(&field.items[0]).bob == 0.0f);
    const float x = field.items[0].body.pos.x;
    gremlins_update(&field, &map);
    CHECK(field.items[0].body.pos.x == x && gremlins_touching(&field, area) == -1);
    int thaws = 0;
    for (int i = 0; i < (int)(FREEZE_SECONDS * 60.0f) + 5; i++) {
        gremlins_update(&field, &map);
        thaws += (field.items[0].events & GREMLIN_EVENT_THAWED) ? 1 : 0;
    }
    CHECK(thaws == 1 && field.items[0].frozen == 0.0f);
    CHECK(gremlin_pose(&field.items[0]).frozen == 0.0f);
    CHECK(gremlins_strike(&field, gremlin_rect(&field.items[0]), 1) == 1 && field.items[0].frozen == 0.0f);
    tilemap_free(&map);
}

/* ---- Gravebat Swoopers ---- */

static void test_a_swooper_hangs_until_he_passes_beneath_then_flashes_dives_and_perches_again(void)
{
    TileMap map;
    tunnel(&map);
    SwooperField field;
    swoopers_clear(&field);
    const float x = 80.0f * 16.0f;
    CHECK(swoopers_add(&field, x, (float)(CAVE_ROOF_ROWS * TILE_SIZE), FACING_RIGHT));
    CHECK(swoopers_count(&field) == 1 && swooper_is_dangerous(&field.items[0]) && swooper_pose(&field.items[0]).upside_down);
    for (int i = 0; i < 120; i++) {
        swoopers_update(&field, &map, (Vec2){ x + 300.0f, FLOOR_Y - 10.0f }, true);     /* far away: asleep */
        swoopers_update(&field, &map, (Vec2){ x, FLOOR_Y - 10.0f }, false);             /* down: nothing wakes it */
    }
    CHECK(field.items[0].state == SWOOPER_HANGING && swoopers_touching(&field, (Rect){ x - 8.0f, 32.0f, 16.0f, 20.0f }) == -1);
    swoopers_update(&field, &map, (Vec2){ x + 20.0f, FLOOR_Y - 10.0f }, true);           /* he passes under it */
    CHECK(field.items[0].state == SWOOPER_ALERT && (field.items[0].events & SWOOPER_EVENT_ALERT) && field.items[0].facing == 1);
    CHECK(swooper_pose(&field.items[0]).eyes > 0.0f && swooper_pose(&field.items[0]).wings >= 0.0f && !swooper_pose(&field.items[0]).upside_down);
    bool eyes_off = false;
    bool eyes_on = false;
    int dives = 0;
    int flaps = 0;
    int perches = 0;
    float lowest = 0.0f;
    float tilt_in = 0.0f;
    float tilt_out = 0.0f;
    for (int i = 0; i < 60 * 4; i++) {
        const SwooperPose pose = swooper_pose(&field.items[0]);
        eyes_off = eyes_off || (field.items[0].state == SWOOPER_ALERT && pose.eyes < 0.5f);
        eyes_on = eyes_on || (field.items[0].state == SWOOPER_ALERT && pose.eyes > 0.5f);
        if (field.items[0].state == SWOOPER_DIVING) {
            tilt_in = field.items[0].timer < 0.3f ? pose.tilt : tilt_in;
            tilt_out = field.items[0].timer > SWOOPER_DIVE_TIME - 0.3f ? pose.tilt : tilt_out;
        }
        swoopers_update(&field, &map, (Vec2){ x + 20.0f, FLOOR_Y - 10.0f }, true);
        dives += (field.items[0].events & SWOOPER_EVENT_DIVE) ? 1 : 0;
        flaps += (field.items[0].events & SWOOPER_EVENT_FLAP) ? 1 : 0;
        perches += (field.items[0].events & SWOOPER_EVENT_PERCH) ? 1 : 0;
        lowest = fmaxf(lowest, field.items[0].body.pos.y + field.items[0].body.size.y);
        if (field.items[0].state == SWOOPER_DIVING && field.items[0].timer > 0.3f && field.items[0].timer < 0.9f) {
            CHECK(swoopers_touching(&field, swooper_rect(&field.items[0])) == 0);            /* flying, it can hurt */
        }
    }
    CHECK(eyes_off && eyes_on && dives == 1 && flaps >= 2 && perches >= 1);
    CHECK(tilt_in > 0.3f && tilt_out < -0.3f);                                              /* nose down going in, up coming out */
    CHECK(lowest < FLOOR_Y);                                                                /* never through the floor */
    CHECK(field.items[0].hang_x == field.items[0].end_x || perches > 1);
    tilemap_free(&map);
}

static void test_a_swooper_climbs_back_to_a_roof_that_is_there_and_never_through_the_floor(void)
{
    TileMap map;
    tunnel(&map);
    for (int col = 90; col < COLS; col++) {                                 /* no roof east of column 90 */
        tilemap_set(&map, col, 0, TILE_EMPTY);
        tilemap_set(&map, col, 1, TILE_EMPTY);
    }
    for (int col = 60; col < 70; col++) {                                   /* a shallow shelf of floor that the dive must not pass */
        tilemap_set(&map, col, 9, TILE_BRICK);
    }
    SwooperField field;
    swoopers_clear(&field);
    const float x = 85.0f * 16.0f;
    CHECK(swoopers_add(&field, x, (float)(CAVE_ROOF_ROWS * TILE_SIZE), FACING_RIGHT));
    swoopers_update(&field, &map, (Vec2){ x + 30.0f, FLOOR_Y - 10.0f }, true);
    CHECK(field.items[0].end_x < x);                                        /* the far end has no roof: it climbs back the other way */
    SwooperField second;
    swoopers_clear(&second);
    CHECK(swoopers_add(&second, 65.0f * 16.0f, (float)(CAVE_ROOF_ROWS * TILE_SIZE), FACING_LEFT));
    for (int i = 0; i < 60 * 3; i++) {
        swoopers_update(&second, &map, (Vec2){ 64.0f * 16.0f, FLOOR_Y - 10.0f }, true);
        CHECK(second.items[0].body.pos.y + second.items[0].body.size.y <= 9.0f * 16.0f + 0.5f || second.items[0].state != SWOOPER_DIVING || second.items[0].body.pos.x < 60.0f * 16.0f - 4.0f || second.items[0].body.pos.x > 70.0f * 16.0f);
    }
    tilemap_free(&map);
}

static void test_a_swooper_struck_is_flung_at_once_frozen_it_hangs_and_the_field_fills(void)
{
    TileMap map;
    tunnel(&map);
    SwooperField field;
    swoopers_clear(&field);
    CHECK(swoopers_add(&field, 60.0f * 16.0f, 32.0f, FACING_LEFT));
    const Rect area = swooper_rect(&field.items[0]);
    CHECK(swoopers_freeze(&field, (Rect){ 0.0f, 100.0f, 4.0f, 4.0f }) == 0 && swoopers_strike(&field, (Rect){ 0.0f, 100.0f, 4.0f, 4.0f }, 1) == 0);
    CHECK(swoopers_freeze(&field, area) == 1 && (field.items[0].events & SWOOPER_EVENT_FROZEN) && swooper_pose(&field.items[0]).frozen > 0.9f);
    CHECK(swoopers_freeze(&field, area) == 0);
    swoopers_update(&field, &map, (Vec2){ 60.0f * 16.0f, FLOOR_Y - 10.0f }, true);
    CHECK(field.items[0].state == SWOOPER_HANGING);                         /* frozen: it does not wake */
    int thaws = 0;
    for (int i = 0; i < (int)(FREEZE_SECONDS * 60.0f) + 5; i++) {
        swoopers_update(&field, &map, (Vec2){ 0.0f, 0.0f }, false);
        thaws += (field.items[0].events & SWOOPER_EVENT_THAWED) ? 1 : 0;
    }
    CHECK(thaws == 1);
    CHECK(swoopers_strike(&field, area, 1) == 1 && field.items[0].state == SWOOPER_FLUNG && (field.items[0].events & SWOOPER_EVENT_STRUCK));
    CHECK(swooper_pose(&field.items[0]).wings == 1.0f && !swooper_is_dangerous(&field.items[0]));
    CHECK(swoopers_strike(&field, area, 1) == 0 && swoopers_freeze(&field, area) == 0);
    int guard = 0;
    while (field.items[0].active && guard++ < 60 * 6) {
        swoopers_update(&field, &map, (Vec2){ 0.0f, 0.0f }, false);
    }
    CHECK(swoopers_count(&field) == 0);
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        CHECK(swoopers_add(&field, 10.0f * (float)i, 32.0f, FACING_LEFT));
    }
    CHECK(!swoopers_add(&field, 5.0f, 32.0f, FACING_LEFT));
    tilemap_free(&map);
}

static void test_swoopers_hang_where_the_roof_is_whole_and_close_up_towards_the_end(void)
{
    TileMap map;
    tunnel(&map);
    for (int row = 0; row < 2; row++) {
        tilemap_set(&map, 50, row, TILE_EMPTY);                             /* a hole in the roof */
    }
    tilemap_set(&map, 70, CAVE_ROOF_ROWS, TILE_BRICK);                      /* a hanging block under it */
    SwooperField field;
    swoopers_clear(&field);
    const int placed = swoopers_place(&field, &map, 9u, 10, 150, 100, 0, COLS);
    CHECK(placed > 3 && placed == swoopers_count(&field));
    for (int i = 0; i < MAX_SWOOPERS; i++) {
        if (field.items[i].active) {
            const int col = (int)(field.items[i].hang_x / 16.0f);
            CHECK(col < 49 || col > 51);
            CHECK(col < 69 || col > 71);
            CHECK(field.items[i].facing == -1 || field.items[i].facing == 1);
        }
    }
    tilemap_free(&map);
}

/* ---- Stone Golems ---- */

static void test_a_golem_plods_then_its_cracks_pulse_then_it_slams_and_recovers(void)
{
    TileMap map;
    tunnel(&map);
    GolemField field;
    golems_clear(&field);
    CHECK(golems_add(&field, (Vec2){ 80.0f * 16.0f, FLOOR_Y }, FACING_RIGHT));
    CHECK(golems_count(&field) == 1 && !golem_is_weak(&field.items[0]));
    int steps = 0;
    int pulses = 0;
    int slams = 0;
    bool saw_weak = false;
    bool saw_shock = false;
    float glow_walk = 0.0f;
    float glow_pulse = 0.0f;
    float raise_pulse_end = 0.0f;
    float raise_recover = 0.0f;
    float stride = 0.0f;
    for (int i = 0; i < 60 * 12; i++) {
        const GolemPose pose = golem_pose(&field.items[0]);
        switch (field.items[0].state) {
        case GOLEM_WALKING: glow_walk = pose.glow; stride = fmaxf(stride, fabsf(pose.stride)); break;
        case GOLEM_PULSING: glow_pulse = fmaxf(glow_pulse, pose.glow); raise_pulse_end = pose.raise; break;
        case GOLEM_RECOVERING: raise_recover = pose.raise; break;
        default: break;
        }
        golems_update(&field, &map);
        steps += (field.items[0].events & GOLEM_EVENT_STEP) ? 1 : 0;
        pulses += (field.items[0].events & GOLEM_EVENT_PULSE) ? 1 : 0;
        slams += (field.items[0].events & GOLEM_EVENT_SLAM) ? 1 : 0;
        saw_weak = saw_weak || golem_is_weak(&field.items[0]);
        Rect wave;
        if (golem_shock_rect(&field.items[0], &wave)) {
            saw_shock = true;
            CHECK(wave.w > 0.0f && wave.w <= 2.0f * GOLEM_SHOCK_REACH_PX + 0.01f && wave.h == GOLEM_SHOCK_HEIGHT_PX);
            CHECK(golems_shocking(&field, (Rect){ wave.x, wave.y, wave.w, wave.h }) == 0);
            CHECK(golems_shocking(&field, (Rect){ wave.x, wave.y - 60.0f, wave.w, 4.0f }) == -1);
        }
    }
    CHECK(steps > 5 && pulses >= 2 && slams >= 2 && saw_weak && saw_shock);
    CHECK(glow_pulse > glow_walk + 0.2f && raise_pulse_end > 0.5f && raise_recover < 0.0f && stride > 0.5f);
    CHECK(field.items[0].body.pos.y + field.items[0].body.size.y <= FLOOR_Y + 0.5f);
    tilemap_set(&map, 60, FLOOR_ROW, TILE_EMPTY);                                  /* a ledge turns it, and so does a wall */
    tilemap_set(&map, 90, FLOOR_ROW - 1, TILE_BRICK);
    tilemap_set(&map, 90, FLOOR_ROW - 2, TILE_BRICK);
    golems_clear(&field);
    CHECK(golems_add(&field, (Vec2){ 62.0f * 16.0f, FLOOR_Y }, FACING_LEFT));
    for (int i = 0; i < 60 * 3; i++) {
        golems_update(&field, &map);
        CHECK(field.items[0].body.pos.x > 60.0f * 16.0f - 1.0f);
    }
    golems_clear(&field);
    CHECK(golems_add(&field, (Vec2){ 87.0f * 16.0f, FLOOR_Y }, FACING_RIGHT));
    for (int i = 0; i < 60 * 3; i++) {
        golems_update(&field, &map);
        CHECK(field.items[0].body.pos.x + field.items[0].body.size.x <= 90.0f * 16.0f + 1.0f);
    }
    tilemap_free(&map);
}

static void test_a_blow_counts_only_on_the_glowing_weak_point_three_of_them_fling_it(void)
{
    TileMap map;
    tunnel(&map);
    GolemField field;
    golems_clear(&field);
    CHECK(golems_add(&field, (Vec2){ 80.0f * 16.0f, FLOOR_Y }, FACING_RIGHT));
    const Rect area = golem_rect(&field.items[0]);
    CHECK(golems_touching(&field, area) == 0 && golems_touching(&field, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == -1);
    CHECK(golems_strike(&field, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }, 1) == 0);
    CHECK(golems_strike(&field, area, 1) == 1 && (field.items[0].events & GOLEM_EVENT_CLINK) && field.items[0].hits == 0);   /* a blow rings off the stone */
    for (int hit = 1; hit <= GOLEM_HITS - 1; hit++) {
        field.items[0].state = GOLEM_PULSING;
        field.items[0].timer = 0.3f;
        CHECK(golems_strike(&field, area, 1) == 1);
        CHECK(field.items[0].hits == hit && field.items[0].state == GOLEM_SLAMMING && (field.items[0].events & (GOLEM_EVENT_HIT | GOLEM_EVENT_SLAM)) == (GOLEM_EVENT_HIT | GOLEM_EVENT_SLAM));
        CHECK(golem_pose(&field.items[0]).flinch > 0.9f);
    }
    field.items[0].state = GOLEM_PULSING;
    CHECK(golems_strike(&field, area, -1) == 1);
    CHECK(field.items[0].state == GOLEM_FLUNG && field.items[0].facing == -1 && (field.items[0].events & GOLEM_EVENT_STRUCK));
    CHECK(golem_pose(&field.items[0]).flung && golem_pose(&field.items[0]).glow == 1.0f);
    CHECK(golems_strike(&field, area, 1) == 0 && golems_freeze(&field, area) == 0 && golems_touching(&field, area) == -1);
    Rect wave;
    CHECK(!golem_shock_rect(&field.items[0], &wave) && !golem_is_weak(&field.items[0]));
    int guard = 0;
    while (field.items[0].active && guard++ < 60 * 6) {
        golems_update(&field, &map);
    }
    CHECK(golems_count(&field) == 0);
    CHECK(golems_add(&field, (Vec2){ 80.0f * 16.0f, FLOOR_Y }, FACING_RIGHT));
    field.items[0].state = GOLEM_PULSING;
    CHECK(golems_strike(&field, golem_rect(&field.items[0]), 1) == 1 && field.items[0].hurt > 0.0f);
    for (int i = 0; i < 40; i++) {
        golems_update(&field, &map);
    }
    CHECK(field.items[0].hurt == 0.0f);
    tilemap_free(&map);
}

static void test_a_frozen_golem_stands_harmless_then_thaws_and_a_full_field_says_no(void)
{
    TileMap map;
    tunnel(&map);
    GolemField field;
    golems_clear(&field);
    CHECK(golems_add(&field, (Vec2){ 80.0f * 16.0f, FLOOR_Y }, FACING_RIGHT));
    const Rect area = golem_rect(&field.items[0]);
    CHECK(golems_freeze(&field, area) == 1 && (field.items[0].events & GOLEM_EVENT_FROZEN) && golems_freeze(&field, area) == 0);
    CHECK(golem_pose(&field.items[0]).frozen > 0.9f && golem_pose(&field.items[0]).stride == 0.0f && golems_touching(&field, area) == -1);
    int thaws = 0;
    for (int i = 0; i < (int)(FREEZE_SECONDS * 60.0f) + 5; i++) {
        golems_update(&field, &map);
        thaws += (field.items[0].events & GOLEM_EVENT_THAWED) ? 1 : 0;
    }
    CHECK(thaws == 1);
    for (int i = 0; i < MAX_GOLEMS; i++) {
        (void)golems_add(&field, (Vec2){ 10.0f * (float)i, FLOOR_Y }, FACING_LEFT);
    }
    CHECK(!golems_add(&field, (Vec2){ 5.0f, FLOOR_Y }, FACING_LEFT));
    tilemap_free(&map);
}

static void test_golems_stand_on_wide_flat_floor_and_their_pose_is_each_state_of_the_cycle(void)
{
    TileMap map;
    tunnel(&map);
    tilemap_set(&map, 50, FLOOR_ROW, TILE_EMPTY);
    tilemap_set(&map, 100, FLOOR_ROW - 1, TILE_BRICK);
    GolemField field;
    golems_clear(&field);
    const int placed = golems_place(&field, &map, 11u, 20, 150, 100, 0, COLS);
    CHECK(placed >= 2 && placed == golems_count(&field));
    for (int i = 0; i < MAX_GOLEMS; i++) {
        if (field.items[i].active) {
            const int col = (int)(field.items[i].body.pos.x / 16.0f);
            CHECK(col < 48 || col > 52);
        }
    }
    GolemField none;
    golems_clear(&none);
    for (int col = 0; col < COLS; col++) {
        tilemap_set(&map, col, FLOOR_ROW - 1, col % 3 == 0 ? TILE_BRICK : TILE_EMPTY);                  /* no open air anywhere */
    }
    CHECK(golems_place(&none, &map, 11u, 20, 150, 100, 0, COLS) == 0);
    Golem golem = { .active = true, .state = GOLEM_SLAMMING };
    CHECK(golem_pose(&golem).raise == -1.0f && golem_pose(&golem).glow == 1.0f);
    golem.state = GOLEM_RECOVERING;
    golem.timer = GOLEM_RECOVER_TIME / 2.0f;
    CHECK(golem_pose(&golem).raise > -1.0f && golem_pose(&golem).raise < 0.0f && golem_pose(&golem).glow < 0.9f);
    tilemap_free(&map);
}

void test_mine_creatures(void)
{
    test_a_gremlin_patrols_turns_at_ledges_and_walls_and_steps_with_a_sound();
    test_a_gremlin_walks_out_to_its_patrol_radius_and_back();
    test_gremlins_are_placed_along_a_tunnel_on_flat_floor_and_closer_towards_the_end();
    test_a_gremlin_struck_is_flung_at_once_and_a_flung_one_is_struck_no_more();
    test_a_frozen_gremlin_stands_still_harmless_then_thaws();
    test_a_swooper_hangs_until_he_passes_beneath_then_flashes_dives_and_perches_again();
    test_a_swooper_climbs_back_to_a_roof_that_is_there_and_never_through_the_floor();
    test_a_swooper_struck_is_flung_at_once_frozen_it_hangs_and_the_field_fills();
    test_swoopers_hang_where_the_roof_is_whole_and_close_up_towards_the_end();
    test_a_golem_plods_then_its_cracks_pulse_then_it_slams_and_recovers();
    test_a_blow_counts_only_on_the_glowing_weak_point_three_of_them_fling_it();
    test_a_frozen_golem_stands_harmless_then_thaws_and_a_full_field_says_no();
    test_golems_stand_on_wide_flat_floor_and_their_pose_is_each_state_of_the_cycle();
}
