/*
 * test_clocktower.c - The Clocktower's standing-up: every field clears, adds what it is given where it was asked, and refuses when full, missing or given a kind that is not one.
 */
#include "test.h"

#include <string.h>

#include "world/clocktower.h"

static void test_creatures(void)
{
    static Clocktower tower;
    memset(&tower, 0, sizeof tower);
    cog_beetles_clear(&tower.beetles);
    cuckoos_clear(&tower.cuckoos);
    gargoyles_clear(&tower.gargoyles);
    cog_beetles_clear(NULL);
    cuckoos_clear(NULL);
    gargoyles_clear(NULL);
    CHECK(!cog_beetles_add(NULL, (Vec2){ 0.0f, 0.0f }, FACING_LEFT, 0));
    CHECK(!cuckoos_add(NULL, (Vec2){ 0.0f, 0.0f }, FACING_LEFT));
    CHECK(!gargoyles_add(NULL, (Vec2){ 0.0f, 0.0f }, FACING_LEFT));
    for (int i = 0; i < MAX_COG_BEETLES; i++) {
        CHECK(cog_beetles_add(&tower.beetles, (Vec2){ 100.0f, 200.0f }, FACING_LEFT, i == 0 ? -1 : i));
    }
    CHECK(!cog_beetles_add(&tower.beetles, (Vec2){ 100.0f, 200.0f }, FACING_LEFT, 0));
    CHECK(tower.beetles.items[0].variant == 0);
    CHECK(tower.beetles.items[1].variant == 1 % COG_BEETLE_VARIANTS);
    CHECK_NEAR(tower.beetles.items[0].body.pos.y + tower.beetles.items[0].body.size.y, 200.0f, 0.01f);
    for (int i = 0; i < MAX_CUCKOOS; i++) {
        CHECK(cuckoos_add(&tower.cuckoos, (Vec2){ 50.0f, 80.0f }, FACING_RIGHT));
    }
    CHECK(!cuckoos_add(&tower.cuckoos, (Vec2){ 50.0f, 80.0f }, FACING_RIGHT));
    CHECK_NEAR(tower.cuckoos.items[0].door.x, 50.0f, 0.01f);
    for (int i = 0; i < MAX_GARGOYLES; i++) {
        CHECK(gargoyles_add(&tower.gargoyles, (Vec2){ 70.0f, 192.0f }, FACING_LEFT));
    }
    CHECK(!gargoyles_add(&tower.gargoyles, (Vec2){ 70.0f, 192.0f }, FACING_LEFT));
    CHECK(tower.gargoyles.items[0].hits_left == GARGOYLE_HITS);
}

static void test_works_and_props(void)
{
    static Clocktower tower;
    memset(&tower, 0, sizeof tower);
    clock_props_clear(&tower.props);
    clock_machines_clear(&tower.machines);
    clock_props_clear(NULL);
    clock_machines_clear(NULL);
    CHECK(!clock_props_add(NULL, CPROP_COGS, 0.0f, 0.0f, 0));
    CHECK(!clock_props_add(&tower.props, CPROP_KIND_COUNT, 0.0f, 0.0f, 0));
    CHECK(!clock_machines_add(NULL, (ClockMachine){ .kind = CMACH_GEAR }));
    CHECK(!clock_machines_add(&tower.machines, (ClockMachine){ .kind = CMACH_KIND_COUNT }));
    for (int i = 0; i < MAX_CLOCK_PROPS; i++) {
        CHECK(clock_props_add(&tower.props, CPROP_LEVER, 16.0f, 192.0f, 1));
    }
    CHECK(!clock_props_add(&tower.props, CPROP_LEVER, 16.0f, 192.0f, 1));
    CHECK(tower.props.items[0].kind == CPROP_LEVER && tower.props.items[0].state == 1);
    for (int i = 0; i < MAX_CLOCK_MACHINES; i++) {
        CHECK(clock_machines_add(&tower.machines, (ClockMachine){ .kind = CMACH_PENDULUM, .x = 32.0f, .size = 90.0f }));
    }
    CHECK(!clock_machines_add(&tower.machines, (ClockMachine){ .kind = CMACH_PENDULUM }));
    CHECK(tower.machines.items[0].active);
    CHECK_NEAR(tower.machines.items[0].size, 90.0f, 0.01f);
}

void test_clocktower(void)
{
    test_creatures();
    test_works_and_props();
}
