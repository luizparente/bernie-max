/*
 * test_clock_creatures.c - The Clocktower's three: the Cog Beetle, the Cuckoo Sentry and the Chime Gargoyle.
 */
#include <math.h>
#include <string.h>

#include "test.h"

#include "core/config.h"
#include "core/tuning.h"
#include "npc/cog_beetle.h"
#include "npc/cuckoo.h"
#include "npc/gargoyle.h"

#define FLOOR_Y (12.0f * (float)TILE_SIZE)
#define FAR_AWAY ((Rect){ -5000.0f, 0.0f, 12.0f, 22.0f })
#define NOWHERE ((Vec2){ 0.0f, 0.0f })

static void street(TileMap *map)
{
    CHECK(tilemap_init(map, 80, 14));
    for (int col = 10; col < 30; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
    }
    for (int col = 30; col < 80; col++) {
        tilemap_set(map, col, 12, TILE_GROUND);
    }
    tilemap_set(map, 30, 11, TILE_BRICK);
}

static Rect him_at(float x, float feet)
{
    return (Rect){ x - 6.0f, feet - 22.0f, 12.0f, 22.0f };
}

static void test_a_beetle_walks_ticks_turns_at_ledges_and_walls_and_idles(void)
{
    TileMap map;
    street(&map);
    static CogBeetleField field;
    cog_beetles_clear(&field);
    CHECK(cog_beetles_add(&field, (Vec2){ 20.0f * TILE_SIZE, FLOOR_Y }, FACING_LEFT, 1));
    CogBeetle *beetle = &field.items[0];
    bool left = false;
    bool right = false;
    bool idled = false;
    int ticks = 0;
    for (int i = 0; i < 60 * 40; i++) {
        cog_beetles_update(&field, &map, NULL, FAR_AWAY);
        left |= beetle->facing < 0;
        right |= beetle->facing > 0;
        idled |= beetle->state == BEETLE_IDLING;
        ticks += (beetle->events & BEETLE_EVENT_TICK) ? 1 : 0;
        CHECK(beetle->body.pos.x >= 10.0f * TILE_SIZE - 2.0f && beetle->body.pos.x + beetle->body.size.x <= 30.0f * TILE_SIZE + 0.5f);
    }
    CHECK(left && right && idled && ticks > 10);
    tilemap_free(&map);
}

static void test_a_beetle_rears_nips_and_rests(void)
{
    TileMap map;
    street(&map);
    static CogBeetleField field;
    cog_beetles_clear(&field);
    CHECK(cog_beetles_add(&field, (Vec2){ 20.0f * TILE_SIZE, FLOOR_Y }, FACING_RIGHT, 0));
    CogBeetle *beetle = &field.items[0];
    const Rect him = him_at(20.0f * TILE_SIZE + 26.0f, FLOOR_Y);
    CHECK(cog_beetles_touching(&field, him) < 0);
    int events = 0;
    bool nipped = false;
    for (int i = 0; i < 90; i++) {
        cog_beetles_update(&field, &map, NULL, him);
        events |= beetle->events;
        nipped |= beetle->state == BEETLE_NIPPING && cog_beetles_touching(&field, him_at(beetle->body.pos.x + beetle->body.size.x + 12.0f, FLOOR_Y)) == 0;
    }
    CHECK((events & BEETLE_EVENT_REAR) && (events & BEETLE_EVENT_NIP) && nipped);
    CHECK(beetle->rest > 0.0f);
    beetle->state = BEETLE_NIPPING;
    beetle->facing = -1;
    CHECK(cog_beetles_touching(&field, him_at(beetle->body.pos.x - 12.0f, FLOOR_Y)) == 0);
    tilemap_free(&map);
}

static void test_a_beetle_rides_a_platform_and_stays_on_it_even_frozen(void)
{
    TileMap map;
    street(&map);
    static ClockMachineField machines;
    static MoverField movers;
    clock_machines_clear(&machines);
    movers_clear(&movers);
    CHECK(clock_machines_add(&machines, (ClockMachine){ .kind = CMACH_RAIL, .x = 300.0f, .y = 100.0f, .size = 44.0f }));
    CHECK(clock_machines_add(&machines, (ClockMachine){ .kind = CMACH_PAWL, .x = 500.0f, .y = FLOOR_Y }));
    static CogBeetleField field;
    cog_beetles_clear(&field);
    CHECK(!cog_beetles_add_on(NULL, &machines, 0, 0));
    CHECK(!cog_beetles_add_on(&field, NULL, 0, 0));
    CHECK(!cog_beetles_add_on(&field, &machines, 1, 0));                /* nothing to stand on */
    CHECK(!cog_beetles_add_on(&field, &machines, -1, 0));
    CHECK(!cog_beetles_add_on(&field, &machines, MAX_CLOCK_MACHINES, 0));
    CHECK(cog_beetles_add_on(&field, &machines, 0, 2));
    CogBeetle *beetle = &field.items[0];
    CHECK(beetle->carried && beetle->state == BEETLE_RIDING);
    bool turned[2] = { false, false };
    for (int i = 0; i < 60 * 20; i++) {
        clock_machines_update(&machines, &movers, NOWHERE, 0.0f);
        cog_beetles_update(&field, &map, &machines, FAR_AWAY);
        const Vec2 deck = clock_deck(&machines.items[0]);
        CHECK(beetle->body.pos.x >= deck.x - 0.1f && beetle->body.pos.x + beetle->body.size.x <= deck.x + 44.1f);
        CHECK_NEAR(beetle->body.pos.y + beetle->body.size.y, deck.y, 0.01f);
        turned[beetle->facing > 0] = true;
    }
    CHECK(turned[0] && turned[1]);
    CHECK(cog_beetles_freeze(&field, body_rect(&beetle->body)) == 1);
    clock_machines_update(&machines, &movers, NOWHERE, 0.0f);
    cog_beetles_update(&field, &map, &machines, FAR_AWAY);
    CHECK_NEAR(beetle->body.pos.y + beetle->body.size.y, clock_deck(&machines.items[0]).y, 0.01f);
    CHECK(cog_beetles_touching(&field, body_rect(&beetle->body)) < 0);
    int events = 0;
    for (int i = 0; i < 60 * 8; i++) {
        cog_beetles_update(&field, &map, &machines, FAR_AWAY);
        events |= beetle->events;
    }
    CHECK(events & BEETLE_EVENT_THAWED);
    machines.items[0].active = false;                                  /* its platform gone, it falls to the floor */
    for (int i = 0; i < 180; i++) {
        cog_beetles_update(&field, &map, &machines, FAR_AWAY);
    }
    CHECK(beetle->body.pos.y > 100.0f);
    tilemap_free(&map);
}

static void test_a_struck_beetle_is_flung_off_the_screen(void)
{
    TileMap map;
    street(&map);
    static CogBeetleField field;
    cog_beetles_clear(&field);
    CHECK(cog_beetles_add(&field, (Vec2){ 320.0f, FLOOR_Y }, FACING_LEFT, 0));
    field.screen = (FlingScreen){ 120.0f, 520.0f, 224.0f };
    CHECK(cog_beetles_strike(&field, FAR_AWAY, 1) == 0);
    CHECK(cog_beetles_strike(&field, body_rect(&field.items[0].body), 1) == 1);
    CHECK(field.items[0].state == BEETLE_FLUNG && (field.items[0].events & BEETLE_EVENT_STRUCK));
    CHECK(cog_beetles_strike(&field, body_rect(&field.items[0].body), 1) == 0);
    CHECK(cog_beetles_touching(&field, body_rect(&field.items[0].body)) < 0);
    int flew = 0;
    while (field.items[0].active && flew < 60 * 8) {
        cog_beetles_update(&field, &map, NULL, FAR_AWAY);
        flew++;
    }
    CHECK(!field.items[0].active && flew > 30);
    tilemap_free(&map);
}

static void test_a_cuckoo_chimes_dives_at_him_goes_home_and_shuts_its_door(void)
{
    static CuckooField field;
    cuckoos_clear(&field);
    CHECK(cuckoos_add(&field, (Vec2){ 320.0f, FLOOR_Y - CUCKOO_DOOR_UP_PX }, FACING_LEFT));
    Cuckoo *cuckoo = &field.items[0];
    CHECK(!cuckoo_is_out(cuckoo));
    CHECK(cuckoos_strike(&field, cuckoo_rect(cuckoo), 1) == 0);                 /* behind its door: out of reach */
    cuckoos_update(&field, FAR_AWAY);
    CHECK(cuckoo->state == CUCKOO_HOUSED);
    const Rect him = him_at(370.0f, FLOOR_Y);
    int events = 0;
    bool low = false;
    bool perched = false;
    bool went = false;
    for (int i = 0; i < 60 * 6; i++) {
        cuckoos_update(&field, him);
        events |= cuckoo->events;
        went |= cuckoo->state == CUCKOO_DIVING;
        low |= cuckoo->state == CUCKOO_DIVING && cuckoos_touching(&field, him) == 0;
        perched |= cuckoo->state == CUCKOO_PERCHED;
        if (went && cuckoo->state == CUCKOO_HOUSED) {
            break;
        }
    }
    const int all = CUCKOO_EVENT_CHIME | CUCKOO_EVENT_LAUNCH | CUCKOO_EVENT_CLACK | CUCKOO_EVENT_SHUT;
    CHECK((events & all) == all && low && perched);
    CHECK(cuckoo->state == CUCKOO_HOUSED && cuckoo->rest > 0.0f);
}

static void test_a_cuckoo_out_can_be_frozen_and_struck(void)
{
    static CuckooField field;
    cuckoos_clear(&field);
    CHECK(cuckoos_add(&field, (Vec2){ 320.0f, 130.0f }, FACING_LEFT));
    Cuckoo *cuckoo = &field.items[0];
    cuckoo->state = CUCKOO_DIVING;
    cuckoo->target = (Vec2){ 370.0f, 180.0f };
    cuckoo->from = cuckoo->body.pos;
    CHECK(cuckoos_freeze(&field, cuckoo_rect(cuckoo)) == 1);
    CHECK(cuckoos_touching(&field, cuckoo_rect(cuckoo)) < 0);
    int events = 0;
    for (int i = 0; i < 60 * 8; i++) {
        cuckoos_update(&field, FAR_AWAY);
        events |= cuckoo->events;
    }
    CHECK(events & CUCKOO_EVENT_THAWED);
    cuckoo->state = CUCKOO_RETURNING;
    field.screen = (FlingScreen){ 120.0f, 520.0f, 224.0f };
    CHECK(cuckoos_strike(&field, cuckoo_rect(cuckoo), -1) == 1);
    CHECK(cuckoo->state == CUCKOO_FLUNG && (cuckoo->events & CUCKOO_EVENT_STRUCK));
    for (int i = 0; i < 60 * 8 && cuckoo->active; i++) {
        cuckoos_update(&field, FAR_AWAY);
    }
    CHECK(!cuckoo->active);
    CHECK(cuckoo->clock);                                                       /* its clock stays where it was... */
    CHECK(cuckoos_add(&field, (Vec2){ 100.0f, 130.0f }, FACING_LEFT));
    CHECK(cuckoo->door.x > 100.0f);                                             /* ...and its place is not handed to another */
}

static void test_a_gargoyle_rears_slams_and_its_ring_spreads_and_can_be_stopped(void)
{
    TileMap map;
    street(&map);
    static GargoyleField field;
    gargoyles_clear(&field);
    CHECK(gargoyles_add(&field, (Vec2){ 320.0f, FLOOR_Y }, FACING_LEFT));
    Gargoyle *gargoyle = &field.items[0];
    float from = 0.0f;
    const Rect him = him_at(390.0f, FLOOR_Y);
    CHECK(!gargoyles_ring_hits(&field, him, &from));
    int events = 0;
    bool hit = false;
    float widest = 0.0f;
    for (int i = 0; i < 60 * 3; i++) {
        gargoyles_update(&field, &map, him);
        events |= gargoyle->events;
        hit |= gargoyles_ring_hits(&field, him, &from);
        widest = gargoyle->ring > widest ? gargoyle->ring : widest;
    }
    CHECK((events & (GARGOYLE_EVENT_REAR | GARGOYLE_EVENT_SLAM)) == (GARGOYLE_EVENT_REAR | GARGOYLE_EVENT_SLAM));
    CHECK(hit && fabsf(from - 320.0f) < 1.0f && widest > 100.0f);
    CHECK(!gargoyles_ring_hits(&field, him_at(390.0f, FLOOR_Y - 40.0f), &from));       /* jumped */
    gargoyle->state = GARGOYLE_PERCHED;
    gargoyle->ring = 20.0f;
    gargoyle->ring_at = (Vec2){ 320.0f, FLOOR_Y };
    field.stop_at = (Vec2){ 320.0f, FLOOR_Y };
    field.stop_radius = 64.0f;
    gargoyles_update(&field, &map, FAR_AWAY);
    CHECK(gargoyle->ring_stopped);
    CHECK_NEAR(gargoyle->ring, 20.0f, 0.001f);
    CHECK(!gargoyles_ring_hits(&field, him_at(340.0f, FLOOR_Y), &from));               /* a ring that stands still does nothing to him */
    field.stop_at = (Vec2){ 440.0f, FLOOR_Y };                                         /* only the ring's right front reaches into this one */
    field.stop_radius = 90.0f;
    gargoyle->ring = 60.0f;
    gargoyles_update(&field, &map, FAR_AWAY);
    CHECK(gargoyle->ring_stopped);
    field.stop_radius = 0.0f;
    gargoyles_update(&field, &map, FAR_AWAY);
    CHECK(!gargoyle->ring_stopped);
    CHECK_NEAR(gargoyle->ring, 60.0f + CHIME_RING_SPEED * TICK_DT, 0.01f);
    tilemap_free(&map);
}

static void test_a_gargoyle_takes_two_blows_is_never_knocked_off_and_freezes(void)
{
    TileMap map;
    street(&map);
    static GargoyleField field;
    gargoyles_clear(&field);
    CHECK(gargoyles_add(&field, (Vec2){ 10.0f * TILE_SIZE + GARGOYLE_WIDTH / 2.0f + 1.0f, FLOOR_Y }, FACING_RIGHT));
    Gargoyle *gargoyle = &field.items[0];
    field.screen = (FlingScreen){ 0.0f, 400.0f, 224.0f };
    CHECK(gargoyles_touching(&field, gargoyle_rect(gargoyle)) == 0);
    CHECK(gargoyles_freeze(&field, gargoyle_rect(gargoyle)) == 1);
    CHECK(gargoyles_touching(&field, gargoyle_rect(gargoyle)) < 0);
    int events = 0;
    for (int i = 0; i < 60 * 8; i++) {
        gargoyles_update(&field, &map, FAR_AWAY);
        events |= gargoyle->events;
    }
    CHECK(events & GARGOYLE_EVENT_THAWED);
    CHECK(gargoyles_strike(&field, gargoyle_rect(gargoyle), -1) == 1);                  /* toward the drop on its left */
    CHECK(gargoyle->state == GARGOYLE_STAGGERED && (gargoyle->events & GARGOYLE_EVENT_HURT));
    CHECK(gargoyles_strike(&field, gargoyle_rect(gargoyle), -1) == 0);                  /* one blow at a time */
    for (int i = 0; i < 60; i++) {
        gargoyles_update(&field, &map, FAR_AWAY);
    }
    CHECK(gargoyle->state == GARGOYLE_PERCHED);
    CHECK_NEAR(gargoyle->body.pos.y + gargoyle->body.size.y, FLOOR_Y, 0.5f);
    CHECK(gargoyle->body.pos.x >= 10.0f * TILE_SIZE - 3.0f);
    CHECK(gargoyles_strike(&field, gargoyle_rect(gargoyle), 1) == 1);
    CHECK(gargoyle->state == GARGOYLE_FLUNG && (gargoyle->events & GARGOYLE_EVENT_STRUCK));
    for (int i = 0; i < 60 * 8 && gargoyle->active; i++) {
        gargoyles_update(&field, &map, FAR_AWAY);
    }
    CHECK(!gargoyle->active);
    tilemap_free(&map);
}

void test_clock_creatures(void)
{
    test_a_beetle_walks_ticks_turns_at_ledges_and_walls_and_idles();
    test_a_beetle_rears_nips_and_rests();
    test_a_beetle_rides_a_platform_and_stays_on_it_even_frozen();
    test_a_struck_beetle_is_flung_off_the_screen();
    test_a_cuckoo_chimes_dives_at_him_goes_home_and_shuts_its_door();
    test_a_cuckoo_out_can_be_frozen_and_struck();
    test_a_gargoyle_rears_slams_and_its_ring_spreads_and_can_be_stopped();
    test_a_gargoyle_takes_two_blows_is_never_knocked_off_and_freezes();
}
