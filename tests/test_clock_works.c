/*
 * test_clock_works.c - The Clocktower's works on their own: the machines (their motion, footholds and teeth), the lever boxes and winding keys, the brass panels.
 */
#include <math.h>
#include <string.h>

#include "test.h"

#include "core/config.h"
#include "core/tuning.h"
#include "world/clock_machines.h"
#include "world/clock_panels.h"
#include "world/clock_switches.h"

#define FLOOR_Y 192.0f
#define NOWHERE ((Vec2){ 0.0f, 0.0f })

static Rect him_at(float x, float feet)
{
    return (Rect){ x - 6.0f, feet - 22.0f, 12.0f, 22.0f };
}

static ClockMachine one(ClockMachineKind kind, float x, float y, float size)
{
    return (ClockMachine){ .active = true, .kind = kind, .x = x, .y = y, .size = size, .dir = 1 };
}

static void test_footholds_of_every_kind_and_their_travel(void)
{
    static ClockMachineField machines;
    static MoverField movers;
    clock_machines_clear(&machines);
    movers_clear(&movers);
    ClockMachine wall = one(CMACH_PENDULUM, 100.0f, 4.0f, 165.0f);
    wall.dir = 0;
    ClockMachine bare = one(CMACH_GEAR, 100.0f, 180.0f, 14.0f);
    bare.bare = true;
    ClockMachine pit = one(CMACH_GEAR, 300.0f, 206.0f, 20.0f);
    pit.rocks = true;
    pit.dir = -1;
    const ClockMachine all[] = { one(CMACH_GEAR, 500.0f, 120.0f, 26.0f), pit, bare, one(CMACH_PENDULUM, 700.0f, 4.0f, 72.0f), wall,
                                 one(CMACH_RAIL, 900.0f, 160.0f, 44.0f), one(CMACH_LIFT, 1100.0f, 122.0f, 40.0f), one(CMACH_RACK, 1300.0f, 152.0f, 48.0f),
                                 one(CMACH_HAND, 1500.0f, 100.0f, 80.0f), one(CMACH_PAWL, 1700.0f, FLOOR_Y, 16.0f), one(CMACH_WEIGHT, 1800.0f, 6.0f, 160.0f),
                                 one(CMACH_SPIKES, 1900.0f, FLOOR_Y, 32.0f) };
    const int expect[] = { 1, 1, 0, 1, 0, 1, 1, 1, CLOCK_HAND_STEPS, 0, 0, 0 };
    const int count = (int)(sizeof all / sizeof all[0]);
    for (int i = 0; i < count; i++) {
        CHECK(clock_machines_add(&machines, all[i]));
        Rect at[CLOCK_HAND_STEPS];
        CHECK(clock_machine_footholds(&machines.items[i], at) == expect[i]);
    }
    clock_machines_attach(&machines, &movers);
    CHECK(movers_count(&movers) == 9);
    for (int tick = 0; tick < 60 * 20; tick++) {                        /* twenty seconds: every foothold stays inside the travel it was given */
        clock_machines_update(&machines, &movers, NOWHERE, 0.0f);
        for (int i = 0; i < movers_count(&movers); i++) {
            const Mover *m = &movers.items[i];
            CHECK(m->kind == MOVER_DRIVEN);
            CHECK(m->pos.x >= m->from.x - 0.1f && m->pos.x <= m->to.x + 0.1f && m->pos.y >= m->from.y - 0.1f && m->pos.y <= m->to.y + 0.1f);
        }
    }
    movers_update(&movers);                                             /* a driven foothold is nobody else's to move */
    const Vec2 kept = movers.items[0].pos;
    movers_update(&movers);
    CHECK_NEAR(movers.items[0].pos.x, kept.x, 0.001f);
}

static void test_the_footholds_run_out_when_the_movers_are_full(void)
{
    static ClockMachineField machines;
    static MoverField movers;
    clock_machines_clear(&machines);
    movers_clear(&movers);
    for (int i = 0; i < MAX_MOVERS - 1; i++) {
        CHECK(movers_add(&movers, MOVER_LIFT, (Vec2){ 0.0f, 0.0f }, (Vec2){ 0.0f, 8.0f }, 32.0f, 0.0f));
    }
    CHECK(clock_machines_add(&machines, one(CMACH_HAND, 100.0f, 100.0f, 60.0f)));
    clock_machines_attach(&machines, &movers);
    CHECK(machines.items[0].footholds == 1);
}

static void test_the_watch_stops_what_its_ring_touches_and_nothing_jumps_after(void)
{
    static ClockMachineField machines;
    static MoverField movers;
    clock_machines_clear(&machines);
    movers_clear(&movers);
    CHECK(clock_machines_add(&machines, one(CMACH_RAIL, 100.0f, 160.0f, 44.0f)));
    CHECK(clock_machines_add(&machines, one(CMACH_RAIL, 900.0f, 160.0f, 44.0f)));
    CHECK(clock_machines_add(&machines, one(CMACH_WEIGHT, 130.0f, 6.0f, 160.0f)));           /* its pulley far above the ring, its weight inside it */
    CHECK(clock_machines_add(&machines, one(CMACH_PAWL, 60.0f, 192.0f, 0.0f)));
    CHECK(clock_machines_add(&machines, one(CMACH_GEAR, 190.0f, 160.0f, 40.0f)));            /* only its rim reaches in */
    CHECK(clock_machines_add(&machines, one(CMACH_SPIKES, 100.0f, 192.0f, 32.0f)));
    ClockMachine wall = one(CMACH_PENDULUM, 100.0f, 60.0f, 90.0f);
    wall.dir = 0;
    CHECK(clock_machines_add(&machines, wall));
    clock_machines_attach(&machines, &movers);
    const Vec2 ring = { 100.0f, 160.0f };
    for (int tick = 0; tick < 100; tick++) {
        clock_machines_update(&machines, &movers, ring, 64.0f);
        if (machines.items[2].clock > 2.6f) {
            break;
        }
    }
    CHECK_NEAR(machines.items[0].clock, 0.0f, 0.0001f);
    CHECK(machines.items[0].stopped && !machines.items[1].stopped && machines.items[1].clock > 1.0f);
    CHECK(machines.items[3].stopped && machines.items[4].stopped && !machines.items[5].stopped && machines.items[6].stopped);
    CHECK_NEAR(movers.items[machines.items[0].mover].delta.x, 0.0f, 0.0001f);
    CHECK(movers.items[machines.items[1].mover].delta.x != 0.0f);
    const Vec2 bob = clock_pendulum_bob(&machines.items[6]);
    CHECK(!clock_machine_hurts(&machines.items[6], (Rect){ bob.x - 6.0f, bob.y - 11.0f, 12.0f, 22.0f }));
    CHECK(clock_machine_hurts(&machines.items[5], (Rect){ 94.0f, 170.0f, 12.0f, 22.0f }));    /* spikes are spikes, stopped or not */
    const Vec2 was = movers.items[machines.items[0].mover].pos;
    clock_machines_update(&machines, &movers, ring, 0.0f);                                   /* time runs: one tick's step from where it stood */
    CHECK(!machines.items[0].stopped && fabsf(movers.items[machines.items[0].mover].pos.x - was.x) <= CLOCK_RAIL_RUN * CLOCK_RAIL_RATE * TICK_DT + 0.01f);
    CHECK(clock_machine_hurts(&machines.items[6], (Rect){ clock_pendulum_bob(&machines.items[6]).x - 6.0f, clock_pendulum_bob(&machines.items[6]).y - 11.0f, 12.0f, 22.0f }));
    const Rect box = { 8.0f, -4.0f, 4.0f, 8.0f };
    CHECK(clock_in_ring(box, (Vec2){ 0.0f, 0.0f }, 9.0f));
    CHECK(!clock_in_ring(box, (Vec2){ 0.0f, 0.0f }, 7.0f));
    CHECK(!clock_in_ring(box, (Vec2){ 10.0f, 0.0f }, 0.0f));
}

static void test_the_events_of_pendulum_pawl_and_weight(void)
{
    static ClockMachineField machines;
    static MoverField movers;
    clock_machines_clear(&machines);
    movers_clear(&movers);
    CHECK(clock_machines_add(&machines, one(CMACH_PENDULUM, 100.0f, 4.0f, 165.0f)));
    CHECK(clock_machines_add(&machines, one(CMACH_PAWL, 300.0f, FLOOR_Y, 16.0f)));
    CHECK(clock_machines_add(&machines, one(CMACH_WEIGHT, 500.0f, 6.0f, 160.0f)));
    int seen[3] = { 0, 0, 0 };
    for (int tick = 0; tick < 60 * 12; tick++) {
        clock_machines_update(&machines, &movers, NOWHERE, 0.0f);
        for (int i = 0; i < 3; i++) {
            seen[i] |= machines.items[i].events;
        }
    }
    CHECK(seen[0] == CMACH_EVENT_TICK);
    CHECK(seen[1] == (CMACH_EVENT_WARN | CMACH_EVENT_SNAP));
    CHECK(seen[2] == (CMACH_EVENT_DROP | CMACH_EVENT_THUD));
}

static void test_what_hurts_and_what_does_not(void)
{
    ClockMachine wall = one(CMACH_PENDULUM, 100.0f, 4.0f, 160.0f);
    wall.dir = 0;
    CHECK(clock_machine_hurts(&wall, him_at(100.0f, 176.0f)));
    CHECK(!clock_machine_hurts(&wall, him_at(200.0f, FLOOR_Y)));
    wall.dir = 1;
    CHECK(!clock_machine_hurts(&wall, him_at(100.0f, 176.0f)));

    ClockMachine teeth = one(CMACH_GEAR, 100.0f, FLOOR_Y - 14.0f, 14.0f);
    teeth.bare = true;
    CHECK(clock_machine_hurts(&teeth, him_at(100.0f, FLOOR_Y)));
    teeth.harmless = true;
    CHECK(!clock_machine_hurts(&teeth, him_at(100.0f, FLOOR_Y)));
    teeth.harmless = false;
    teeth.halted = true;
    CHECK(!clock_machine_hurts(&teeth, him_at(100.0f, FLOOR_Y)));
    ClockMachine high = one(CMACH_GEAR, 100.0f, 80.0f, 20.0f);              /* a wheel on the wall with a ledge: never */
    CHECK(!clock_machine_hurts(&high, him_at(100.0f, 90.0f)));

    ClockMachine pit = one(CMACH_GEAR, 100.0f, FLOOR_Y + 14.0f, 20.0f);
    pit.rocks = true;
    CHECK(clock_machine_hurts(&pit, him_at(100.0f, FLOOR_Y + 12.0f)));     /* down among the teeth... */
    Rect ledge[CLOCK_HAND_STEPS];
    CHECK(clock_machine_footholds(&pit, ledge) == 1);
    CHECK(!clock_machine_hurts(&pit, him_at(ledge[0].x + ledge[0].w / 2.0f, ledge[0].y)));     /* ...but never on its ledge */

    ClockMachine pawl = one(CMACH_PAWL, 100.0f, FLOOR_Y, 16.0f);
    CHECK(!clock_machine_hurts(&pawl, him_at(104.0f, FLOOR_Y)));
    pawl.clock = CLOCK_PAWL_SNAP_AT + 0.05f;
    CHECK(clock_machine_hurts(&pawl, him_at(104.0f, FLOOR_Y)));

    ClockMachine weight = one(CMACH_WEIGHT, 100.0f, 6.0f, 160.0f);          /* at the start of its beat it is right down */
    CHECK(clock_machine_hurts(&weight, him_at(100.0f, FLOOR_Y)));
    weight.clock = CLOCK_WEIGHT_HAUL;
    CHECK(!clock_machine_hurts(&weight, him_at(100.0f, FLOOR_Y)));

    ClockMachine drum = one(CMACH_SPIKES, 100.0f, FLOOR_Y, 32.0f);
    CHECK(clock_machine_hurts(&drum, him_at(100.0f, FLOOR_Y)));
    drum.y = (float)SCREEN_H - 1.0f;                                        /* at the bottom of a gap: scenery */
    CHECK(!clock_machine_hurts(&drum, him_at(100.0f, (float)SCREEN_H - 2.0f)));
    const ClockMachine rail = one(CMACH_RAIL, 100.0f, 160.0f, 44.0f);
    CHECK(!clock_machine_hurts(&rail, him_at(100.0f, 165.0f)));
}

static void test_levers_stop_and_start_a_train_and_a_key_winds_once(void)
{
    static ClockSwitchField switches;
    static ClockMachineField machines;
    static ClockPropField props;
    clock_switches_clear(&switches);
    clock_switches_clear(NULL);
    clock_machines_clear(&machines);
    clock_props_clear(&props);
    CHECK(!clock_switches_add(NULL, &props, NOWHERE, 1, false));
    CHECK(!clock_switches_add(&switches, NULL, NOWHERE, 1, false));
    CHECK(clock_switches_add(&switches, &props, (Vec2){ 100.0f, FLOOR_Y }, 1, false));
    CHECK(clock_switches_add(&switches, &props, (Vec2){ 300.0f, FLOOR_Y }, 2, true));
    ClockMachine a = one(CMACH_GEAR, 150.0f, 178.0f, 14.0f);
    a.train = 1;
    ClockMachine b = one(CMACH_LIFT, 350.0f, 150.0f, 40.0f);
    b.train = 2;
    b.halted = true;
    CHECK(clock_machines_add(&machines, a));
    CHECK(clock_machines_add(&machines, b));
    const Rect lever = clock_switch_rect(&switches.items[0]);
    const Rect key = clock_switch_rect(&switches.items[1]);
    CHECK(clock_switches_strike(&switches, &machines, &props, him_at(600.0f, FLOOR_Y)) == 0);
    CHECK(clock_switches_strike(&switches, &machines, &props, lever) == 1);
    CHECK(machines.items[0].halted && props.items[0].state == 1 && (switches.items[0].events & CSWITCH_EVENT_LEVER));
    CHECK(clock_switches_strike(&switches, &machines, &props, lever) == 0);              /* still swinging */
    for (int i = 0; i < 60; i++) {
        clock_switches_update(&switches);
    }
    CHECK(clock_switches_strike(&switches, &machines, &props, lever) == 1);
    CHECK(!machines.items[0].halted && props.items[0].state == 0);
    CHECK(clock_switches_strike(&switches, &machines, &props, key) == 1);
    CHECK(!machines.items[1].halted && props.items[1].state == 1 && (switches.items[1].events & CSWITCH_EVENT_WIND));
    for (int i = 0; i < 60; i++) {
        clock_switches_update(&switches);
    }
    CHECK(clock_switches_strike(&switches, &machines, &props, key) == 0);                /* wound is wound */
    for (int i = 2; i < MAX_CLOCK_SWITCHES; i++) {
        CHECK(clock_switches_add(&switches, &props, NOWHERE, 3, false));
    }
    CHECK(!clock_switches_add(&switches, &props, NOWHERE, 3, false));
    clock_switches_clear(&switches);
    while (clock_props_add(&props, CPROP_COGS, 0.0f, 0.0f, 0)) {
    }
    CHECK(!clock_switches_add(&switches, &props, NOWHERE, 3, false));
}

static void test_a_panel_slides_up_at_a_blow_and_the_inner_one_only_for_the_mice(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    static ClockPanelField panels;
    clock_panels_clear(&panels);
    clock_panels_clear(NULL);
    CHECK(!clock_panels_add(NULL, &map, 5, 9, false));
    CHECK(!clock_panels_add(&panels, NULL, 5, 9, false));
    CHECK(clock_panels_add(&panels, &map, 5, 9, false));
    CHECK(clock_panels_add(&panels, &map, 20, 9, true));
    CHECK(tilemap_get(&map, 5, 9) == TILE_GATE && tilemap_get(&map, 6, 11) == TILE_GATE);
    CHECK(clock_panels_strike(&panels, clock_panel_rect(&panels.items[1])) == 0);
    CHECK(clock_panels_strike(&panels, clock_panel_rect(&panels.items[0])) == 1);
    CHECK(panels.items[0].state == CPANEL_SLIDING && (panels.items[0].events & CPANEL_EVENT_SLIDE));
    bool opened = false;
    for (int i = 0; i < 120; i++) {
        clock_panels_update(&panels, &map, false);
        opened |= (panels.items[0].events & CPANEL_EVENT_OPEN) != 0;
    }
    CHECK(opened && panels.items[0].state == CPANEL_OPEN && tilemap_get(&map, 6, 11) == TILE_EMPTY);
    CHECK(panels.items[1].state == CPANEL_SHUT);
    for (int i = 0; i < 120; i++) {
        clock_panels_update(&panels, &map, true);
    }
    CHECK(panels.items[1].state == CPANEL_OPEN && tilemap_get(&map, 20, 9) == TILE_EMPTY);
    for (int i = 2; i < MAX_CLOCK_PANELS; i++) {
        CHECK(clock_panels_add(&panels, &map, 30, 9, false));
    }
    CHECK(!clock_panels_add(&panels, &map, 30, 9, false));
    tilemap_free(&map);
}

void test_clock_works(void)
{
    test_footholds_of_every_kind_and_their_travel();
    test_the_footholds_run_out_when_the_movers_are_full();
    test_the_watch_stops_what_its_ring_touches_and_nothing_jumps_after();
    test_the_events_of_pendulum_pawl_and_weight();
    test_what_hurts_and_what_does_not();
    test_levers_stop_and_start_a_train_and_a_key_winds_once();
    test_a_panel_slides_up_at_a_blow_and_the_inner_one_only_for_the_mice();
}
