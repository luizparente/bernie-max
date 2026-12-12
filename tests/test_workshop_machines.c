/*
 * test_workshop_machines.c - The Elf Workshop's machines: conveyor belts (world/belt.h), moving platforms (mover.h), steam vents (steam.h), stamping presses (press.h),
 * valves and levers (valve.h) and the rolling toys with their chutes (roller.h).
 */
#include <math.h>
#include <stddef.h>

#include "core/config.h"
#include "core/tuning.h"
#include "world/belt.h"
#include "world/mover.h"
#include "world/press.h"
#include "world/roller.h"
#include "world/steam.h"
#include "world/tilemap.h"
#include "world/valve.h"
#include "test.h"

#define COLS 120
#define VALVE_AHEAD_COLS 3          /* valve.c: how far before its first vent a valve stands */

/* A flat street: floor on rows 12 and 13, open air above. */
static void flat_map(TileMap *map)
{
    CHECK(tilemap_init(map, COLS, 14));
    for (int col = 0; col < COLS; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
        tilemap_set(map, col, 13, TILE_GROUND);
    }
}

static void tick_n(void (*step)(void *), void *what, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        step(what);
    }
}

static void step_belts(void *what) { belts_update((BeltField *)what); }
static void step_steams(void *what) { steams_update((SteamField *)what); }
static void step_presses(void *what) { presses_update((PressField *)what); }

/* ---- belts ---- */

static void test_a_belt_turns_the_floor_into_belt_tiles_and_runs_one_way(void)
{
    TileMap map;
    flat_map(&map);
    BeltField belts;
    belts_clear(&belts);
    CHECK(belts_count(&belts) == 0);
    CHECK(!belts_lay(&belts, &map, 12, 20, 19, 1, BELT_SPEED_SLOW, false));           /* an empty run */
    CHECK(belts_lay(&belts, &map, 12, 10, 20, 1, BELT_SPEED_MEDIUM, false));
    CHECK(belts_count(&belts) == 1);
    CHECK(tilemap_get(&map, 10, 12) == TILE_BELT && tilemap_get(&map, 20, 12) == TILE_BELT);
    CHECK(tilemap_get(&map, 9, 12) == TILE_GROUND && tilemap_get(&map, 21, 12) == TILE_GROUND);
    CHECK(tile_type_is_solid(TILE_BELT));
    CHECK(belts_at(&belts, 15) == 0 && belts_at(&belts, 9) == -1 && belts_at(&belts, 21) == -1);
    const Belt *belt = &belts.items[0];
    CHECK(belt_direction(belt) == 1 && !belt_stopped(belt));
    CHECK_NEAR(belt_velocity(belt), BELT_SPEED_MEDIUM, 0.001);
    tick_n(step_belts, &belts, 1000);                                                 /* a plain belt never reverses or stops */
    CHECK(belt_direction(belt) == 1 && belt->flips == 0 && belt->events == 0);
    tilemap_free(&map);
}

static void test_a_belt_laid_leftwards_runs_left(void)
{
    TileMap map;
    flat_map(&map);
    BeltField belts;
    belts_clear(&belts);
    CHECK(belts_lay(&belts, &map, 12, 10, 20, -1, BELT_SPEED_FAST, false));
    CHECK(belt_direction(&belts.items[0]) == -1);
    CHECK_NEAR(belt_velocity(&belts.items[0]), -BELT_SPEED_FAST, 0.001);
    tilemap_free(&map);
}

static void test_the_belt_field_fills_up(void)
{
    TileMap map;
    flat_map(&map);
    BeltField belts;
    belts_clear(&belts);
    for (int i = 0; i < MAX_BELTS; i++) {
        CHECK(belts_lay(&belts, &map, 12, 5, 6, 1, BELT_SPEED_SLOW, false));
    }
    CHECK(!belts_lay(&belts, &map, 12, 5, 6, 1, BELT_SPEED_SLOW, false));
    CHECK(belts_count(&belts) == MAX_BELTS);
    tilemap_free(&map);
}

static void test_a_switching_belt_shudders_to_a_stop_then_runs_the_other_way(void)
{
    TileMap map;
    flat_map(&map);
    BeltField belts;
    belts_clear(&belts);
    CHECK(belts_lay(&belts, &map, 12, 10, 20, 1, BELT_SPEED_MEDIUM, true));
    const Belt *belt = &belts.items[0];
    int halts = 0;
    int flips = 0;
    bool stopped_for_warn = true;
    int stopped_ticks = 0;
    for (int i = 0; i < (int)((BELT_SWITCH_PERIOD * 2.0f + 0.5f) / TICK_DT); i++) {
        belts_update(&belts);
        halts += (belt->events & BELT_EVENT_HALT) ? 1 : 0;
        flips += (belt->events & BELT_EVENT_FLIP) ? 1 : 0;
        if (belt_stopped(belt)) {
            stopped_ticks++;
            stopped_for_warn = stopped_for_warn && belt_velocity(belt) == 0.0f;
        }
    }
    CHECK(halts == 2 && flips == 2);                                                  /* two periods: two stops, two reversals */
    CHECK(stopped_for_warn);
    CHECK(fabsf((float)stopped_ticks * TICK_DT - 2.0f * BELT_SWITCH_WARN) < 0.1f);    /* it stands still for the warning each time */
    CHECK(belt_direction(belt) == 1);                                                 /* back where it began after two reversals */
    belts_update(&belts);
    belts_update(&belts);
    tilemap_free(&map);
}

static void test_a_belt_reverses_after_one_period(void)
{
    TileMap map;
    flat_map(&map);
    BeltField belts;
    belts_clear(&belts);
    CHECK(belts_lay(&belts, &map, 12, 10, 20, 1, BELT_SPEED_SLOW, true));
    tick_n(step_belts, &belts, (int)((BELT_SWITCH_PERIOD + 0.2f) / TICK_DT));
    CHECK(belt_direction(&belts.items[0]) == -1 && belts.items[0].flips == 1);
    CHECK_NEAR(belt_velocity(&belts.items[0]), -BELT_SPEED_SLOW, 0.001);
    tilemap_free(&map);
}

static void test_belts_are_placed_on_long_flat_runs_only(void)
{
    TileMap map;
    flat_map(&map);
    BeltField belts;
    belts_clear(&belts);
    CHECK(belts_place(&belts, &map, 5u, 10, 100, 0) == 0);                            /* none wanted */
    CHECK(belts_count(&belts) == 0);
    const int placed = belts_place(&belts, &map, 5u, 10, 100, 100);
    CHECK(placed == 1 && belts_count(&belts) == 1);                                   /* one long run: one belt, with plain ends */
    CHECK(belts.items[0].first_col == 10 + BELT_END_MARGIN_COLS && belts.items[0].last_col == 100 - BELT_END_MARGIN_COLS);
    CHECK(tilemap_get(&map, 10, 12) == TILE_GROUND && tilemap_get(&map, 100, 12) == TILE_GROUND);
    belts_clear(&belts);
    for (int col = 10; col < 100; col += BELT_MIN_COLS - 1) {                         /* runs a column too short each: a pit between */
        tilemap_set(&map, col, 12, TILE_EMPTY);
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    for (int col = 10; col < 100; col++) {
        if (tilemap_get(&map, col, 12) == TILE_BELT) {
            tilemap_set(&map, col, 12, TILE_GROUND);
        }
    }
    CHECK(belts_place(&belts, &map, 5u, 10, 100, 100) == 0);
    tilemap_free(&map);
}

static void test_belts_are_not_laid_under_a_roof_or_on_a_step(void)
{
    TileMap map;
    flat_map(&map);
    for (int col = 10; col < 40; col++) {
        tilemap_set(&map, col, 10, TILE_BRICK);                                       /* a roof two rows over the floor: less than three rows of air */
    }
    for (int col = 40; col < 50; col++) {
        tilemap_set(&map, col, 11, TILE_BRICK);                                       /* a ledge: a surface one row higher */
    }
    for (int col = 50; col < 60; col++) {
        tilemap_set(&map, col, 11, TILE_LADDER);                                      /* a ladder over the floor does not stop a belt */
    }
    BeltField belts;
    belts_clear(&belts);
    const int placed = belts_place(&belts, &map, 9u, 10, 60, 100);
    CHECK(placed >= 0);
    for (int col = 10; col < 40; col++) {
        CHECK(tilemap_get(&map, col, 12) != TILE_BELT);
    }
    tilemap_free(&map);
}

static void test_a_belt_carries_what_stands_on_it_and_walls_stop_it(void)
{
    TileMap map;
    flat_map(&map);
    BeltField belts;
    belts_clear(&belts);
    CHECK(belts_lay(&belts, &map, 12, 10, 30, 1, BELT_SPEED_FAST, false));
    Body body = { { 16.0f * TILE_SIZE, 12.0f * TILE_SIZE - 20.0f }, { 12.0f, 20.0f }, { 0.0f, 0.0f } };
    CHECK_NEAR(belts_velocity_under(&belts, &map, body_rect(&body)), BELT_SPEED_FAST, 0.001);
    const float x0 = body.pos.x;
    CHECK_NEAR(belts_carry(&belts, &map, &body), BELT_SPEED_FAST, 0.001);
    CHECK_NEAR(body.pos.x - x0, BELT_SPEED_FAST * TICK_DT, 0.01);
    const float x1 = body.pos.x;
    CHECK_NEAR(belts_carry_dx(&belts, &map, &body), BELT_SPEED_FAST * TICK_DT, 0.01);
    CHECK(body.pos.x > x1);

    tilemap_set(&map, 18, 11, TILE_BRICK);                                            /* a wall in his way */
    tilemap_set(&map, 18, 10, TILE_BRICK);
    body.pos.x = 18.0f * TILE_SIZE - body.size.x;
    CHECK_NEAR(belts_carry_dx(&belts, &map, &body), 0.0f, 0.001);

    Body off = { { 50.0f * TILE_SIZE, 12.0f * TILE_SIZE - 20.0f }, { 12.0f, 20.0f }, { 0.0f, 0.0f } };      /* plain ground */
    CHECK_NEAR(belts_velocity_under(&belts, &map, body_rect(&off)), 0.0f, 0.001);
    CHECK_NEAR(belts_carry(&belts, &map, &off), 0.0f, 0.001);
    CHECK_NEAR(belts_carry_dx(&belts, &map, &off), 0.0f, 0.001);

    BeltField none;                                                                   /* a belt tile that no belt owns carries nothing */
    belts_clear(&none);
    CHECK_NEAR(belts_velocity_under(&none, &map, body_rect(&body)), 0.0f, 0.001);
    tilemap_free(&map);
}

static void test_a_stopped_belt_carries_nothing(void)
{
    TileMap map;
    flat_map(&map);
    BeltField belts;
    belts_clear(&belts);
    CHECK(belts_lay(&belts, &map, 12, 10, 30, 1, BELT_SPEED_FAST, true));
    belts.items[0].timer = BELT_SWITCH_PERIOD - BELT_SWITCH_WARN / 2.0f;
    Body body = { { 16.0f * TILE_SIZE, 12.0f * TILE_SIZE - 20.0f }, { 12.0f, 20.0f }, { 0.0f, 0.0f } };
    CHECK_NEAR(belts_carry_dx(&belts, &map, &body), 0.0f, 0.001);
    tilemap_free(&map);
}

/* ---- movers ---- */

static void test_a_mover_travels_between_its_ends_on_a_sine_and_turns_round(void)
{
    MoverField movers;
    movers_clear(&movers);
    CHECK(movers_count(&movers) == 0);
    const Vec2 from = { 100.0f, 150.0f };
    const Vec2 to = { 200.0f, 90.0f };
    CHECK(movers_add(&movers, MOVER_LIFT, from, to, 32.0f, 0.0f));
    CHECK(movers_count(&movers) == 1);
    const Mover *mover = &movers.items[0];
    CHECK_NEAR(mover->pos.x, from.x, 0.01);                                           /* it starts at its first end */
    CHECK_NEAR(mover->pos.y, from.y, 0.01);
    int reverses = 0;
    float most_x = from.x;
    float fastest_mid = 0.0f;
    float fastest_end = 1000.0f;
    for (int i = 0; i < (int)(MOVER_LIFT_PERIOD * 2.25f / TICK_DT); i++) {
        movers_update(&movers);
        reverses += (mover->events & MOVER_EVENT_REVERSE) ? 1 : 0;
        most_x = fmaxf(most_x, mover->pos.x);
        CHECK(mover->pos.x >= from.x - 0.01f && mover->pos.x <= to.x + 0.01f);
        CHECK(mover->pos.y <= from.y + 0.01f && mover->pos.y >= to.y - 0.01f);
        const float speed = hypotf(mover->delta.x, mover->delta.y);
        const float u = (mover->pos.x - from.x) / (to.x - from.x);
        if (u > 0.45f && u < 0.55f) {
            fastest_mid = fmaxf(fastest_mid, speed);
        }
        if (u < 0.02f || u > 0.98f) {
            fastest_end = fminf(fastest_end, speed);
        }
    }
    CHECK(reverses == 4);                                                             /* two periods and a bit: a turn at every half period */
    CHECK(most_x > to.x - 1.0f);
    CHECK(fastest_mid > fastest_end);                                                 /* it slows at the ends */
    const Rect rect = mover_rect(mover);
    CHECK_NEAR(rect.w, 32.0f, 0.001);
    CHECK_NEAR(rect.h, MOVER_THICK, 0.001);
}

static void test_every_kind_of_mover_has_its_own_period_and_the_field_fills_up(void)
{
    MoverField movers;
    movers_clear(&movers);
    const Vec2 a = { 0.0f, 100.0f };
    const Vec2 b = { 50.0f, 100.0f };
    CHECK(movers_add(&movers, MOVER_CATWALK, a, b, 48.0f, 0.0f));
    CHECK(movers_add(&movers, MOVER_LIFT, a, b, 32.0f, 0.0f));
    CHECK(movers_add(&movers, MOVER_PISTON, a, b, 32.0f, 100.0f));
    CHECK_NEAR(movers.items[0].period, MOVER_CATWALK_PERIOD, 0.001);
    CHECK_NEAR(movers.items[1].period, MOVER_LIFT_PERIOD, 0.001);
    CHECK_NEAR(movers.items[2].period, MOVER_PISTON_PERIOD, 0.001);
    CHECK(movers.items[2].phase < MOVER_PISTON_PERIOD);                               /* a phase is taken round the period */
    for (int i = 3; i < MAX_MOVERS; i++) {
        CHECK(movers_add(&movers, MOVER_PISTON, a, b, 32.0f, 0.0f));
    }
    CHECK(!movers_add(&movers, MOVER_PISTON, a, b, 32.0f, 0.0f));
    movers_update(&movers);
}

static void test_a_mover_lands_him_from_above_and_not_from_beside_or_below(void)
{
    MoverField movers;
    movers_clear(&movers);
    CHECK(movers_add(&movers, MOVER_CATWALK, (Vec2){ 100.0f, 100.0f }, (Vec2){ 100.0f, 100.0f }, 48.0f, 0.0f));
    const Rect on_top = { 110.0f, 100.0f - 22.0f + 1.0f, 12.0f, 22.0f };              /* his feet a pixel into the slab */
    CHECK(movers_landed_on(&movers, on_top, 100.0f - 3.0f) == 0);                     /* a tick ago he was just above */
    const Rect beside = { 160.0f, 100.0f - 22.0f + 1.0f, 12.0f, 22.0f };
    CHECK(movers_landed_on(&movers, beside, 100.0f - 3.0f) == -1);
    const Rect below = { 110.0f, 100.0f + 20.0f, 12.0f, 22.0f };
    CHECK(movers_landed_on(&movers, below, 100.0f + 40.0f) == -1);                    /* under it: no */
    const Rect through = { 110.0f, 100.0f + 6.0f, 12.0f, 22.0f };
    CHECK(movers_landed_on(&movers, through, 100.0f + 20.0f) == -1);                  /* he was already below its top a tick ago */
    MoverField none;
    movers_clear(&none);
    CHECK(movers_landed_on(&none, on_top, 90.0f) == -1);
}

/* ---- steam ---- */

static void test_a_vent_rests_hisses_then_bursts_on_its_clock(void)
{
    SteamField steams;
    steams_clear(&steams);
    CHECK(steams_count(&steams) == 0);
    CHECK(steams_add(&steams, (Vec2){ 200.0f, 192.0f }, 0.0f, true));
    const Steam *steam = &steams.items[0];
    CHECK(steam->clock && steam->group == -1 && steam_state(steam) == STEAM_REST);
    int hisses = 0;
    int bursts = 0;
    int ends = 0;
    int hiss_ticks = 0;
    int burst_ticks = 0;
    for (int i = 0; i < (int)(STEAM_PERIOD * 3.0f / TICK_DT); i++) {
        steams_update(&steams);
        hisses += (steam->events & STEAM_EVENT_HISS) ? 1 : 0;
        bursts += (steam->events & STEAM_EVENT_BURST) ? 1 : 0;
        ends += (steam->events & STEAM_EVENT_END) ? 1 : 0;
        hiss_ticks += steam_state(steam) == STEAM_HISS ? 1 : 0;
        burst_ticks += steam_state(steam) == STEAM_BURST ? 1 : 0;
    }
    CHECK(hisses == 3 && bursts == 3 && ends >= 2);
    CHECK(fabsf((float)hiss_ticks * TICK_DT - 3.0f * STEAM_HISS_TIME) < 0.15f);
    CHECK(fabsf((float)burst_ticks * TICK_DT - 3.0f * STEAM_BURST_TIME) < 0.15f);
}

static void test_a_jet_shoves_him_only_while_it_bursts(void)
{
    SteamField steams;
    steams_clear(&steams);
    CHECK(steams_add(&steams, (Vec2){ 200.0f, 192.0f }, 0.0f, false));
    Steam *steam = &steams.items[0];
    const Rect in_jet = { 195.0f, 192.0f - 22.0f, 12.0f, 22.0f };
    const Rect beside = { 240.0f, 192.0f - 22.0f, 12.0f, 22.0f };
    CHECK(steams_touching(&steams, in_jet) == -1);                                    /* resting: harmless */
    CHECK_NEAR(steam_jet_rect(steam).h, 0.0f, 0.001);
    steam->phase = STEAM_PERIOD - STEAM_HISS_TIME / 2.0f - STEAM_BURST_TIME;          /* hissing: still harmless (the warning) */
    CHECK(steam_state(steam) == STEAM_HISS && steams_touching(&steams, in_jet) == -1);
    steam->phase = STEAM_PERIOD - STEAM_BURST_TIME / 2.0f;
    CHECK(steam_state(steam) == STEAM_BURST);
    CHECK(steams_touching(&steams, in_jet) == 0 && steams_touching(&steams, beside) == -1);
    const Rect jet = steam_jet_rect(steam);
    CHECK_NEAR(jet.h, STEAM_JET_ROWS * TILE_SIZE, 0.001);
    CHECK_NEAR(jet.w, STEAM_JET_WIDTH, 0.001);
    CHECK_NEAR(jet.y + jet.h, 192.0f, 0.001);
}

static void test_a_valve_group_is_shut_for_a_while(void)
{
    SteamField steams;
    steams_clear(&steams);
    CHECK(steams_add(&steams, (Vec2){ 100.0f, 192.0f }, 0.0f, false));
    CHECK(steams_add(&steams, (Vec2){ 300.0f, 192.0f }, 0.0f, false));
    CHECK(steams_add(&steams, (Vec2){ 500.0f, 192.0f }, 0.0f, false));
    steams.items[0].group = 4;
    steams.items[1].group = 4;
    steams.items[2].group = 5;
    CHECK(steams_shut(&steams, -1) == 0);                                             /* no group is not a group */
    CHECK(steams_shut(&steams, 4) == 2);
    CHECK(steam_state(&steams.items[0]) == STEAM_SHUT && steam_state(&steams.items[2]) == STEAM_REST);
    steams.items[0].phase = STEAM_PERIOD - 0.1f;                                      /* where it would be bursting */
    CHECK(steam_state(&steams.items[0]) == STEAM_SHUT);
    CHECK(steams_touching(&steams, (Rect){ 95.0f, 170.0f, 12.0f, 22.0f }) == -1);
    tick_n(step_steams, &steams, (int)(VALVE_SHUT_TIME / TICK_DT) + 2);
    CHECK(steam_state(&steams.items[0]) != STEAM_SHUT && steams.items[0].shut == 0.0f);
    CHECK(steams_shut(&steams, 9) == 0);
}

static void test_the_steam_field_fills_up(void)
{
    SteamField steams;
    steams_clear(&steams);
    for (int i = 0; i < MAX_STEAMS; i++) {
        CHECK(steams_add(&steams, (Vec2){ (float)i, 192.0f }, 0.0f, false));
    }
    CHECK(!steams_add(&steams, (Vec2){ 0.0f, 192.0f }, 0.0f, false));
}

static void test_vents_are_placed_on_open_floor_a_gap_apart_and_denser_when_asked(void)
{
    TileMap map;
    flat_map(&map);
    SteamField steams;
    steams_clear(&steams);
    const int usual = steams_place(&steams, &map, 3u, 10, 110, 100);
    CHECK(usual >= 100 / STEAM_GAP_MAX_COLS - 1 && usual <= 100 / STEAM_GAP_MIN_COLS + 1);
    for (int i = 1; i < MAX_STEAMS; i++) {
        if (steams.items[i].active) {
            CHECK(steams.items[i].base.x - steams.items[i - 1].base.x >= (float)(STEAM_GAP_MIN_COLS * TILE_SIZE) - 1.0f);
            CHECK_NEAR(steams.items[i].base.y, 12.0f * TILE_SIZE, 0.001);
        }
    }
    SteamField dense;
    steams_clear(&dense);
    CHECK(steams_place(&dense, &map, 3u, 10, 110, 55) > usual);                       /* a smaller gap percent packs more */
    tilemap_free(&map);
}

static void test_no_vent_stands_under_a_roof_or_beside_a_step_or_over_a_pit(void)
{
    TileMap map;
    flat_map(&map);
    for (int col = 0; col < COLS; col++) {
        tilemap_set(&map, col, 10, TILE_BRICK);                                       /* a low roof everywhere: not STEAM_AIR_ROWS of air */
    }
    SteamField steams;
    steams_clear(&steams);
    CHECK(steams_place(&steams, &map, 3u, 10, 110, 100) == 0);
    for (int col = 0; col < COLS; col++) {
        tilemap_set(&map, col, 10, TILE_EMPTY);
        tilemap_set(&map, col, 0, TILE_BRICK);                                        /* a roof so high that the air rows are open: this is fine... */
    }
    for (int col = 0; col < COLS; col += 2) {
        tilemap_set(&map, col, 12, TILE_EMPTY);                                       /* ...but pits every other column leave no three-wide floor */
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    steams_clear(&steams);
    CHECK(steams_place(&steams, &map, 3u, 10, 110, 100) == 0);
    for (int col = 0; col < COLS; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);                                       /* no floor at all: a column with no surface */
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    steams_clear(&steams);
    CHECK(steams_place(&steams, &map, 3u, 10, 110, 100) == 0);
    tilemap_free(&map);
}

static void test_steam_placement_stops_when_the_field_is_full(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 2000, 14));
    for (int col = 0; col < 2000; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
        tilemap_set(&map, col, 13, TILE_GROUND);
    }
    SteamField steams;
    steams_clear(&steams);
    CHECK(steams_place(&steams, &map, 3u, 10, 1990, 100) == MAX_STEAMS);
    tilemap_free(&map);
}

/* ---- presses ---- */

static void test_a_press_waits_warns_slams_and_rises(void)
{
    PressField presses;
    presses_clear(&presses);
    CHECK(presses_count(&presses) == 0);
    CHECK(presses_add(&presses, (Vec2){ 200.0f, 192.0f }, 0.0f));
    const Press *press = &presses.items[0];
    CHECK(press_state(press) == PRESS_WAITING);
    int warns = 0;
    int slams = 0;
    int rises = 0;
    bool seen[4] = { false, false, false, false };
    for (int i = 0; i < (int)(PRESS_PERIOD * 2.0f / TICK_DT) + 2; i++) {
        presses_update(&presses);
        warns += (press->events & PRESS_EVENT_WARN) ? 1 : 0;
        slams += (press->events & PRESS_EVENT_SLAM) ? 1 : 0;
        rises += (press->events & PRESS_EVENT_RISE) ? 1 : 0;
        seen[press_state(press)] = true;
    }
    CHECK(warns == 2 && slams == 2 && rises == 2);
    CHECK(seen[0] && seen[1] && seen[2] && seen[3]);
}

static void test_the_plate_comes_down_to_the_floor_and_shoves_only_when_low(void)
{
    PressField presses;
    presses_clear(&presses);
    CHECK(presses_add(&presses, (Vec2){ 200.0f, 192.0f }, 0.0f));
    Press *press = &presses.items[0];
    const float raised = 192.0f - (float)(PRESS_RAISED_ROWS * TILE_SIZE);
    const Rect under = { 194.0f, 192.0f - 22.0f, 12.0f, 22.0f };
    CHECK_NEAR(press_plate_bottom(press), raised, 0.001);
    CHECK(presses_touching(&presses, under) == -1);                                   /* up: he walks under it */
    press->phase = PRESS_WAIT_TIME + PRESS_WARN_TIME * 0.5f;
    CHECK(press_state(press) == PRESS_WARNING);
    CHECK(press_plate_bottom(press) > raised && press_plate_bottom(press) < raised + 12.0f);     /* it only dips */
    CHECK(presses_touching(&presses, under) == -1);
    press->phase = PRESS_WAIT_TIME + PRESS_WARN_TIME + PRESS_SLAM_HOLD * 0.5f;
    CHECK(press_state(press) == PRESS_SLAMMED);
    CHECK_NEAR(press_plate_bottom(press), 192.0f, 0.001);
    CHECK(presses_touching(&presses, under) == 0);
    CHECK(presses_touching(&presses, (Rect){ 300.0f, 170.0f, 12.0f, 22.0f }) == -1);
    const Rect plate = press_plate_rect(press);
    CHECK_NEAR(plate.w, PRESS_WIDTH, 0.001);
    CHECK_NEAR(plate.y + plate.h, 192.0f, 0.001);
    press->phase = PRESS_PERIOD - PRESS_RISE_TIME * 0.5f;
    CHECK(press_state(press) == PRESS_RISING);
    CHECK(press_plate_bottom(press) < 192.0f && press_plate_bottom(press) > raised);
    press->phase = PRESS_PERIOD - 0.0001f;
    CHECK(press_plate_bottom(press) <= 192.0f);
}

static void test_the_presses_of_a_line_slam_in_sequence(void)
{
    TileMap map;
    flat_map(&map);
    PressField presses;
    presses_clear(&presses);
    const int placed = presses_place(&presses, &map, 11u, 10, 110, 100);
    CHECK(placed >= 3 && placed % 3 == 0);
    for (int i = 0; i + 2 < MAX_PRESSES && presses.items[i + 2].active; i += 3) {
        CHECK_NEAR(presses.items[i + 1].base.x - presses.items[i].base.x, PRESS_LINE_SPACING_COLS * TILE_SIZE, 0.001);
        CHECK_NEAR(presses.items[i + 2].base.x - presses.items[i + 1].base.x, PRESS_LINE_SPACING_COLS * TILE_SIZE, 0.001);
        const float d = fmodf(presses.items[i + 1].phase - presses.items[i].phase + PRESS_PERIOD, PRESS_PERIOD);
        CHECK_NEAR(d, PRESS_STAGGER, 0.001);                                          /* each a beat after the one before */
    }
    tick_n(step_presses, &presses, 100);
    PressField none;
    presses_clear(&none);
    tilemap_free(&map);
}

static void test_presses_need_open_floor_and_there_are_never_too_many(void)
{
    TileMap map;
    flat_map(&map);
    for (int col = 0; col < COLS; col++) {
        tilemap_set(&map, col, 9, TILE_BRICK);                                        /* a roof three rows up: less than the plate's four */
    }
    PressField presses;
    presses_clear(&presses);
    CHECK(presses_place(&presses, &map, 11u, 10, 110, 100) == 0);
    for (int col = 0; col < COLS; col++) {
        tilemap_set(&map, col, 9, TILE_EMPTY);
    }
    tilemap_set(&map, 10 + PRESS_LINE_SPACING_COLS, 12, TILE_EMPTY);                  /* a pit under the middle of the first possible line */
    tilemap_set(&map, 10 + PRESS_LINE_SPACING_COLS, 13, TILE_EMPTY);
    tilemap_set(&map, 20 + 2 * PRESS_LINE_SPACING_COLS, 11, TILE_BRICK);              /* a step under the last of another */
    CHECK(presses_place(&presses, &map, 11u, 10, 110, 100) >= 0);
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 3000, 14));
    for (int col = 0; col < 3000; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
        tilemap_set(&map, col, 13, TILE_GROUND);
    }
    presses_clear(&presses);
    CHECK(presses_place(&presses, &map, 11u, 10, 2990, 100) == MAX_PRESSES);
    CHECK(!presses_add(&presses, (Vec2){ 0.0f, 192.0f }, 0.0f));
    tilemap_free(&map);
}

/* ---- valves ---- */

static void test_only_a_strike_turns_a_valve_and_it_cannot_be_turned_while_spinning(void)
{
    ValveField valves;
    valves_clear(&valves);
    CHECK(valves_count(&valves) == 0);
    CHECK(valves_add(&valves, (Vec2){ 100.0f, 176.0f }, 3, true));
    const Valve *valve = &valves.items[0];
    CHECK(valve->lever && valve->group == 3 && valve->spin == 0.0f);
    const Rect box = valve_rect(valve);
    CHECK_NEAR(box.w, VALVE_SIZE, 0.001);
    CHECK(valves_strike(&valves, (Rect){ 300.0f, 176.0f, 10.0f, 10.0f }) == 0);       /* a blow elsewhere */
    CHECK(valves_strike(&valves, (Rect){ 95.0f, 170.0f, 10.0f, 10.0f }) == 1);
    CHECK((valve->events & VALVE_EVENT_TURN) != 0 && valve->spin > 0.0f);
    valves_update(&valves);
    CHECK(valve->events == 0);                                                        /* an event lasts a tick */
    CHECK(valves_strike(&valves, (Rect){ 95.0f, 170.0f, 10.0f, 10.0f }) == 0);       /* it is spinning: not turned again */
    for (int i = 0; i < (int)(VALVE_SPIN_TIME / TICK_DT) + 2; i++) {
        valves_update(&valves);
    }
    CHECK(valve->spin <= 0.0f);
    CHECK(valves_strike(&valves, (Rect){ 95.0f, 170.0f, 10.0f, 10.0f }) == 1);        /* and again once it has stopped */
    for (int i = 1; i < MAX_VALVES; i++) {
        CHECK(valves_add(&valves, (Vec2){ 0.0f, 0.0f }, i, false));
    }
    CHECK(!valves_add(&valves, (Vec2){ 0.0f, 0.0f }, 99, false));
}

static void test_valves_are_placed_before_each_cluster_of_three_vents(void)
{
    TileMap map;
    flat_map(&map);
    SteamField steams;
    steams_clear(&steams);
    for (int i = 0; i < 7; i++) {
        CHECK(steams_add(&steams, (Vec2){ ((float)(20 + i * 12) + 0.5f) * (float)TILE_SIZE, 12.0f * TILE_SIZE }, 0.0f, false));
    }
    ValveField valves;
    CHECK(valves_place(&valves, &steams, &map, 10, 110) == 3);                        /* 7 vents: three, three and one */
    CHECK(valves_count(&valves) == 3);
    CHECK(steams.items[0].group == 0 && steams.items[2].group == 0 && steams.items[3].group == 1 && steams.items[6].group == 2);
    CHECK(!valves.items[0].lever && valves.items[1].lever && !valves.items[2].lever);   /* a wheel, a lever, a wheel */
    CHECK(valves.items[0].pos.x < steams.items[0].base.x);                            /* a few tiles before its first vent */
    CHECK_NEAR(steams.items[0].base.x - valves.items[0].pos.x, VALVE_AHEAD_COLS * TILE_SIZE, 0.001);
    CHECK_NEAR(valves.items[0].pos.y, 12.0f * TILE_SIZE - 16.0f, 0.001);
    tilemap_free(&map);
}

static void test_a_vent_with_no_room_for_a_valve_stays_unguarded(void)
{
    TileMap map;
    flat_map(&map);
    SteamField steams;
    steams_clear(&steams);
    CHECK(steams_add(&steams, (Vec2){ 12.5f * TILE_SIZE, 12.0f * TILE_SIZE }, 0.0f, false));     /* its valve would stand off the first column */
    tilemap_set(&map, 40 - VALVE_AHEAD_COLS, 11, TILE_BRICK);                         /* a block where the second one's valve would stand */
    CHECK(steams_add(&steams, (Vec2){ 40.5f * TILE_SIZE, 12.0f * TILE_SIZE }, 0.0f, false));
    CHECK(steams_add(&steams, (Vec2){ 200.5f * TILE_SIZE, 12.0f * TILE_SIZE }, 0.0f, false));    /* outside the range asked for */
    ValveField valves;
    CHECK(valves_place(&valves, &steams, &map, 10, 110) == 0);
    CHECK(steams.items[0].group == -1 && steams.items[1].group == -1 && steams.items[2].group == -1);
    ValveField full;
    valves_clear(&full);
    for (int i = 0; i < MAX_VALVES; i++) {
        CHECK(valves_add(&full, (Vec2){ 0.0f, 0.0f }, i, false));
    }
    tilemap_free(&map);
}

/* ---- rolling toys ---- */

static void test_a_chute_drops_a_toy_that_rolls_and_bounces_off_a_wall(void)
{
    TileMap map;
    flat_map(&map);
    tilemap_set(&map, 40, 11, TILE_BRICK);
    tilemap_set(&map, 40, 10, TILE_BRICK);
    RollerField rollers;
    rollers_clear(&rollers);
    CHECK(rollers_chutes(&rollers) == 0 && rollers_count(&rollers) == 0);
    CHECK(rollers_add_chute(&rollers, (Vec2){ 30.5f * TILE_SIZE, 8.0f * TILE_SIZE }, 1, 0.0f));
    CHECK(rollers_chutes(&rollers) == 1);
    CHECK(!rollers_drop(&rollers, 5, 1u) && !rollers_drop(&rollers, -1, 1u) && !rollers_drop(&rollers, 1, 1u));    /* no such chute */
    CHECK(rollers_drop(&rollers, 0, 9u));
    CHECK(rollers_count(&rollers) == 1);
    const Roller *roller = &rollers.items[0];
    CHECK(roller->kind >= 0 && roller->kind < ROLLER_KINDS && roller->dir == 1);
    bool bounced = false;
    for (int i = 0; i < 600 && !bounced; i++) {
        rollers_update(&rollers, &map, 0.0f, 100000.0f, 5u);
        bounced = (roller->events & ROLLER_EVENT_BOUNCE) != 0;
    }
    CHECK(bounced && roller->dir == -1);                                              /* it came to the wall and turned back */
    CHECK(roller->spin != 0.0f);
    CHECK(roller_rect(roller).w >= 7.0f && roller_rect(roller).w <= 14.0f);
    tilemap_free(&map);
}

static void test_a_toy_rolls_left_off_a_ledge_and_is_gone(void)
{
    TileMap map;
    flat_map(&map);
    for (int col = 20; col < 24; col++) {
        tilemap_set(&map, col, 12, TILE_EMPTY);                                       /* a pit */
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    RollerField rollers;
    rollers_clear(&rollers);
    CHECK(rollers_add_chute(&rollers, (Vec2){ 30.5f * TILE_SIZE, 8.0f * TILE_SIZE }, -1, 0.0f));
    CHECK(rollers_drop(&rollers, 0, 1u));
    for (int i = 0; i < 900 && rollers_count(&rollers) > 0; i++) {
        rollers_update(&rollers, &map, 0.0f, 100000.0f, 5u);
    }
    CHECK(rollers_count(&rollers) == 0);
    tilemap_free(&map);
}

static void test_a_chute_drops_every_period_while_the_screen_is_near_and_not_when_far(void)
{
    TileMap map;
    flat_map(&map);
    RollerField rollers;
    rollers_clear(&rollers);
    CHECK(rollers_add_chute(&rollers, (Vec2){ 90.0f * TILE_SIZE, 8.0f * TILE_SIZE }, -1, 0.0f));
    for (int i = 0; i < (int)(ROLLER_PERIOD * 3.0f / TICK_DT); i++) {
        rollers_update(&rollers, &map, 0.0f, 400.0f, 5u);                             /* the screen is at the other end */
    }
    CHECK(rollers_count(&rollers) == 0 && rollers.chutes[0].timer == 0.0f);
    int drops = 0;
    for (int i = 0; i < (int)(ROLLER_PERIOD * 2.2f / TICK_DT); i++) {
        rollers_update(&rollers, &map, 1000.0f, 1500.0f, 5u);
        drops += (rollers.chutes[0].events & CHUTE_EVENT_DROP) ? 1 : 0;
    }
    CHECK(drops == 2);
    RollerField full;                                                                 /* no room for another toy: the drop does not happen */
    rollers_clear(&full);
    CHECK(rollers_add_chute(&full, (Vec2){ 90.0f * TILE_SIZE, 8.0f * TILE_SIZE }, 1, ROLLER_PERIOD - 0.01f));
    for (int i = 0; i < MAX_ROLLERS; i++) {
        CHECK(rollers_drop(&full, 0, (uint32_t)i));
    }
    CHECK(!rollers_drop(&full, 0, 1u));
    rollers_update(&full, &map, 1000.0f, 1500.0f, 5u);
    CHECK((full.chutes[0].events & CHUTE_EVENT_DROP) == 0);
    for (int i = 1; i < MAX_CHUTES; i++) {
        CHECK(rollers_add_chute(&full, (Vec2){ 0.0f, 0.0f }, 1, 0.0f));
    }
    CHECK(!rollers_add_chute(&full, (Vec2){ 0.0f, 0.0f }, 1, 0.0f));
    tilemap_free(&map);
}

static void test_a_blow_pops_a_toy_which_shoves_him_only_until_then(void)
{
    TileMap map;
    flat_map(&map);
    RollerField rollers;
    rollers_clear(&rollers);
    CHECK(rollers_add_chute(&rollers, (Vec2){ 30.5f * TILE_SIZE, 8.0f * TILE_SIZE }, 1, 0.0f));
    CHECK(rollers_drop(&rollers, 0, 1u));
    for (int i = 0; i < 90; i++) {
        rollers_update(&rollers, &map, 0.0f, 100000.0f, 5u);
    }
    const Roller *roller = &rollers.items[0];
    const Rect at = roller_rect(roller);
    CHECK(rollers_touching(&rollers, at) == 0);
    CHECK(rollers_touching(&rollers, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == -1);
    CHECK(rollers_strike(&rollers, (Rect){ 0.0f, 0.0f, 4.0f, 4.0f }) == 0);
    CHECK(rollers_strike(&rollers, at) == 1);
    CHECK((roller->events & ROLLER_EVENT_POP) != 0);
    CHECK(rollers_touching(&rollers, at) == -1);                                      /* popped: harmless */
    CHECK(rollers_strike(&rollers, at) == 0);                                         /* and cannot be popped twice */
    for (int i = 0; i < 30; i++) {
        rollers_update(&rollers, &map, 0.0f, 100000.0f, 5u);
    }
    CHECK(rollers_count(&rollers) == 0);                                              /* the pop is over: it is gone */
    tilemap_free(&map);
}

static void test_chutes_are_placed_over_a_flat_run_with_open_air(void)
{
    TileMap map;
    flat_map(&map);
    RollerField rollers;
    rollers_clear(&rollers);
    const int placed = rollers_place(&rollers, &map, 7u, 10, 110, 100);
    CHECK(placed >= 2 && placed == rollers_chutes(&rollers));
    for (int i = 0; i < MAX_CHUTES; i++) {
        if (rollers.chutes[i].active) {
            CHECK_NEAR(rollers.chutes[i].mouth.y, 8.0f * TILE_SIZE, 0.001);
            CHECK(rollers.chutes[i].dir == 1 || rollers.chutes[i].dir == -1);
        }
    }
    for (int col = 0; col < COLS; col++) {
        tilemap_set(&map, col, 9, TILE_BRICK);                                        /* a low roof: no room for the pipe */
    }
    RollerField none;
    rollers_clear(&none);
    CHECK(rollers_place(&none, &map, 7u, 10, 110, 100) == 0);
    for (int col = 0; col < COLS; col++) {
        tilemap_set(&map, col, 9, TILE_EMPTY);
        tilemap_set(&map, col, 12, TILE_EMPTY);                                       /* no floor */
        tilemap_set(&map, col, 13, TILE_EMPTY);
    }
    CHECK(rollers_place(&none, &map, 7u, 10, 110, 100) == 0);
    for (int col = 0; col < COLS; col += 3) {
        tilemap_set(&map, col, 12, TILE_GROUND);                                      /* floor in scraps: no run of five */
    }
    CHECK(rollers_place(&none, &map, 7u, 10, 110, 100) == 0);
    tilemap_free(&map);
    CHECK(tilemap_init(&map, 3000, 14));
    for (int col = 0; col < 3000; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
        tilemap_set(&map, col, 13, TILE_GROUND);
    }
    rollers_clear(&none);
    CHECK(rollers_place(&none, &map, 7u, 10, 2990, 100) == MAX_CHUTES);
    tilemap_free(&map);
}

void test_workshop_machines(void)
{
    test_a_belt_turns_the_floor_into_belt_tiles_and_runs_one_way();
    test_a_belt_laid_leftwards_runs_left();
    test_the_belt_field_fills_up();
    test_a_switching_belt_shudders_to_a_stop_then_runs_the_other_way();
    test_a_belt_reverses_after_one_period();
    test_belts_are_placed_on_long_flat_runs_only();
    test_belts_are_not_laid_under_a_roof_or_on_a_step();
    test_a_belt_carries_what_stands_on_it_and_walls_stop_it();
    test_a_stopped_belt_carries_nothing();
    test_a_mover_travels_between_its_ends_on_a_sine_and_turns_round();
    test_every_kind_of_mover_has_its_own_period_and_the_field_fills_up();
    test_a_mover_lands_him_from_above_and_not_from_beside_or_below();
    test_a_vent_rests_hisses_then_bursts_on_its_clock();
    test_a_jet_shoves_him_only_while_it_bursts();
    test_a_valve_group_is_shut_for_a_while();
    test_the_steam_field_fills_up();
    test_vents_are_placed_on_open_floor_a_gap_apart_and_denser_when_asked();
    test_no_vent_stands_under_a_roof_or_beside_a_step_or_over_a_pit();
    test_steam_placement_stops_when_the_field_is_full();
    test_a_press_waits_warns_slams_and_rises();
    test_the_plate_comes_down_to_the_floor_and_shoves_only_when_low();
    test_the_presses_of_a_line_slam_in_sequence();
    test_presses_need_open_floor_and_there_are_never_too_many();
    test_only_a_strike_turns_a_valve_and_it_cannot_be_turned_while_spinning();
    test_valves_are_placed_before_each_cluster_of_three_vents();
    test_a_vent_with_no_room_for_a_valve_stays_unguarded();
    test_a_chute_drops_a_toy_that_rolls_and_bounces_off_a_wall();
    test_a_toy_rolls_left_off_a_ledge_and_is_gone();
    test_a_chute_drops_every_period_while_the_screen_is_near_and_not_when_far();
    test_a_blow_pops_a_toy_which_shoves_him_only_until_then();
    test_chutes_are_placed_over_a_flat_run_with_open_air();
}
