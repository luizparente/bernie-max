/*
 * test_finale_creatures.c - The finale's own creatures: the Grave Crawler, the ghost and the Witch's two fights.
 */
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/ghost.h"
#include "npc/witch_boss.h"
#include "npc/zombie.h"
#include "world/game_fling.h"
#include "foes.h"
#include "test.h"

#define SECOND TICKS_PER_SECOND

/* Runs the crawlers `ticks` times toward `him`, gathering what they told of. */
static uint8_t haul(ZombieField *field, const TileMap *map, Vec2 him, int ticks)
{
    uint8_t told = 0;
    for (int i = 0; i < ticks; i++) {
        zombies_update(field, map, him);
        for (int k = 0; k < MAX_ZOMBIES; k++) {
            told |= field->items[k].active ? field->items[k].events : 0u;
        }
    }
    return told;
}

static void test_a_crawler_comes_up_and_hauls_to_him(void)
{
    static Game game;
    foe_world(&game, FOE_ZOMBIE);
    ZombieField *field = &game.finale.zombies;
    zombies_clear(field);
    field->screen = game_fling_screen(&game);
    const Vec2 him = { 400.0f, FOE_FLOOR_Y };
    CHECK(zombies_add(field, (Vec2){ 300.0f, FOE_FLOOR_Y }, FACING_RIGHT));
    Zombie *z = &field->items[0];
    CHECK(z->events == ZOMBIE_EVENT_RISE);
    zombies_update(field, &game.map, him);
    CHECK((z->events & ZOMBIE_EVENT_RISE) != 0);
    zombies_update(field, &game.map, him);
    CHECK((z->events & ZOMBIE_EVENT_RISE) == 0);
    CHECK(z->state == ZOMBIE_RISING);
    CHECK(zombie_rect(z).h < ZOMBIE_HEIGHT);
    CHECK(zombies_strike(field, zombie_rect(z), 1) == 0);               /* still only heaving earth */
    CHECK(zombies_touching(field, zombie_rect(z)) == -1);
    const uint8_t told = haul(field, &game.map, him, 4 * SECOND);
    CHECK(z->state == ZOMBIE_CRAWLING);
    CHECK((told & ZOMBIE_EVENT_GROAN) != 0);
    CHECK((told & ZOMBIE_EVENT_HAUL) != 0);
    CHECK(z->body.pos.x + z->body.size.x / 2.0f > 300.0f);
    CHECK(z->facing == 1);
    CHECK(zombies_touching(field, zombie_rect(z)) == 0);

    /* It stops when it reaches him, and at a ledge. */
    const float at = z->body.pos.x;
    haul(field, &game.map, (Vec2){ at + z->body.size.x / 2.0f, FOE_FLOOR_Y }, SECOND);
    CHECK_NEAR(z->body.pos.x, at, 0.001);
    for (int col = 0; col < game.map.cols; col++) {
        if ((float)(col * TILE_SIZE) > at + z->body.size.x) {
            for (int row = FOE_FLOOR_ROW; row < game.map.rows; row++) {
                tilemap_set(&game.map, col, row, TILE_EMPTY);
            }
        }
    }
    haul(field, &game.map, (Vec2){ 2000.0f, FOE_FLOOR_Y }, 8 * SECOND);
    CHECK(z->body.pos.x + z->body.size.x < at + z->body.size.x + 2.0f * TILE_SIZE);
    game_free(&game);
}

static void test_a_crawler_freezes_is_flung_and_sinks(void)
{
    static Game game;
    foe_world(&game, FOE_ZOMBIE);
    ZombieField *field = &game.finale.zombies;
    zombies_clear(field);
    field->screen = game_fling_screen(&game);
    const Vec2 him = { 400.0f, FOE_FLOOR_Y };
    CHECK(zombies_add(field, (Vec2){ 340.0f, FOE_FLOOR_Y }, FACING_RIGHT));
    Zombie *z = &field->items[0];
    haul(field, &game.map, him, 2 * SECOND);
    CHECK(zombies_freeze(field, zombie_rect(z)) == 1);
    CHECK((z->events & ZOMBIE_EVENT_FROZEN) != 0);
    CHECK(zombies_freeze(field, zombie_rect(z)) == 0);
    const float at = z->body.pos.x;
    zombies_update(field, &game.map, him);
    CHECK_NEAR(z->body.pos.x, at, 0.001);
    CHECK(zombies_touching(field, zombie_rect(z)) == -1);
    CHECK((haul(field, &game.map, him, 7 * SECOND) & ZOMBIE_EVENT_THAWED) != 0);

    CHECK(zombies_strike(field, zombie_rect(z), 1) == 1);
    CHECK(z->state == ZOMBIE_FLUNG);
    CHECK((z->events & ZOMBIE_EVENT_STRUCK) != 0);
    CHECK(zombies_strike(field, zombie_rect(z), 1) == 0);
    zombies_sink(field);
    CHECK(z->state == ZOMBIE_FLUNG);                                    /* one in the air is not taken back */
    haul(field, &game.map, him, 10 * SECOND);
    CHECK(zombies_count(field) == 0);

    for (int i = 0; i < MAX_ZOMBIES; i++) {
        CHECK(zombies_add(field, (Vec2){ 100.0f, FOE_FLOOR_Y }, FACING_LEFT));
    }
    CHECK(!zombies_add(field, (Vec2){ 100.0f, FOE_FLOOR_Y }, FACING_LEFT));
    CHECK(zombies_count(field) == MAX_ZOMBIES);
    zombies_sink(field);
    CHECK((field->items[0].events & ZOMBIE_EVENT_SINK) != 0);
    haul(field, &game.map, him, 2 * SECOND);
    CHECK(zombies_count(field) == 0);
    game_free(&game);
}

/* Runs the ghosts `ticks` times with `him` as his body, gathering what they told of. */
static uint8_t haunt(GhostField *field, Rect him, int ticks)
{
    uint8_t told = 0;
    for (int i = 0; i < ticks; i++) {
        ghosts_update(field, him);
        told |= field->items[0].active ? field->items[0].events : 0u;
    }
    return told;
}

static void test_a_ghost_moans_lunges_and_goes_home(void)
{
    static GhostField field;
    ghosts_clear(&field);
    field.screen = (FlingScreen){ 0 };
    CHECK(ghosts_add(&field, (Vec2){ 100.0f, 100.0f }));
    Ghost *g = &field.items[0];
    const Rect far_off = { 600.0f, 100.0f, 12.0f, 22.0f }, near = { 130.0f, 120.0f, 12.0f, 22.0f };
    CHECK(haunt(&field, far_off, SECOND) == 0);
    CHECK(g->state == GHOST_DRIFT);
    CHECK_NEAR(ghost_lunge_amount(g), 0.0, 0.001);
    CHECK((haunt(&field, near, 1) & GHOST_EVENT_MOAN) != 0);
    CHECK(g->state == GHOST_WARN);
    haunt(&field, near, 6);
    CHECK(ghost_lunge_amount(g) > 0.0f);
    CHECK((haunt(&field, near, SECOND) & GHOST_EVENT_LUNGE) != 0);
    CHECK(g->state == GHOST_LUNGE);
    CHECK_NEAR(ghost_lunge_amount(g), 1.0, 0.001);
    haunt(&field, far_off, SECOND);
    CHECK(g->state == GHOST_RETURN);
    haunt(&field, far_off, 6 * SECOND);
    CHECK(g->state == GHOST_DRIFT);

    /* Right on top of it when it goes: it still goes somewhere (down). */
    g->rest = 0.0f;
    haunt(&field, near, 1);
    CHECK(g->state == GHOST_WARN);
    g->timer = GHOST_WARN_TIME;
    const Rect on_it = { g->body.pos.x, g->body.pos.y, g->body.size.x, g->body.size.y };
    ghosts_update(&field, on_it);
    CHECK(g->state == GHOST_LUNGE);
    CHECK(g->body.vel.y > 0.0f);
}

static void test_a_ghost_freezes_and_is_flung(void)
{
    static Game game;
    foe_world(&game, FOE_GHOST);
    GhostField *field = &game.finale.ghosts;
    ghosts_clear(field);
    field->screen = game_fling_screen(&game);
    CHECK(ghosts_add(field, (Vec2){ 340.0f, FOE_FLOOR_Y - 30.0f }));
    Ghost *g = &field->items[0];
    const Rect far_off = { 900.0f, 100.0f, 12.0f, 22.0f };
    CHECK(ghosts_touching(field, ghost_rect(g)) == 0);
    CHECK(ghosts_freeze(field, ghost_rect(g)) == 1);
    CHECK(ghosts_freeze(field, ghost_rect(g)) == 0);
    CHECK(ghosts_touching(field, ghost_rect(g)) == -1);
    CHECK((haunt(field, far_off, 7 * SECOND) & GHOST_EVENT_THAWED) != 0);
    CHECK(ghosts_strike(field, far_off, 1) == 0);
    CHECK(ghosts_strike(field, ghost_rect(g), -1) == 1);
    CHECK(g->state == GHOST_FLUNG);
    CHECK(g->facing == 1);
    CHECK(ghosts_strike(field, ghost_rect(g), -1) == 0);
    CHECK(ghosts_touching(field, ghost_rect(g)) == -1);
    haunt(field, far_off, 10 * SECOND);
    CHECK(ghosts_count(field) == 0);
    for (int i = 0; i < MAX_GHOSTS; i++) {
        CHECK(ghosts_add(field, (Vec2){ 100.0f, 60.0f }));
    }
    CHECK(!ghosts_add(field, (Vec2){ 100.0f, 60.0f }));
    CHECK(ghosts_count(field) == MAX_GHOSTS);
    game_free(&game);
}

#define LEFT 0.0f
#define RIGHT 400.0f
#define FLOOR 200.0f

static const Rect k_him = { 90.0f, FLOOR - 22.0f, 12.0f, 22.0f };

/* Runs her `ticks` times, gathering what she told of. */
static uint32_t fight(WitchBoss *b, int ticks)
{
    uint32_t told = 0;
    for (int i = 0; i < ticks; i++) {
        witch_boss_update(b, k_him);
        told |= b->events;
    }
    return told;
}

/* Runs her until she is in `move` (within a minute). */
static uint32_t until(WitchBoss *b, BossMove move)
{
    uint32_t told = 0;
    for (int i = 0; i < 60 * SECOND && b->move != move; i++) {
        witch_boss_update(b, k_him);
        told |= b->events;
    }
    CHECK(b->move == move);
    return told;
}

static void test_the_witch_only_takes_a_blow_when_dizzy(void)
{
    static WitchBoss b;
    witch_boss_init(&b, 5u, LEFT, RIGHT, FLOOR, 0, false);
    CHECK(b.rounds == 1);
    witch_boss_init(&b, 5u, LEFT, RIGHT, FLOOR, 99, false);
    CHECK(b.rounds == FINAL_ROUNDS);
    CHECK(!witch_boss_present(&b));
    CHECK(fight(&b, 5) == 0);
    CHECK(witch_boss_strike(&b, witch_boss_rect(&b)) == 0);
    witch_boss_enter(&b);
    CHECK((b.events & BOSS_EVENT_ENTER) != 0);
    CHECK(witch_boss_present(&b));
    fight(&b, (int)(FINALE_ARRIVE_TIME * SECOND) + 2);
    CHECK_NEAR(b.pos.y, FLOOR - BOSS_HOVER_HEIGHT, 1.0);
    witch_boss_fight(&b);
    CHECK(witch_boss_fighting(&b));

    CHECK(witch_boss_strike(&b, witch_boss_rect(&b)) == 1);             /* her ward rings it off... */
    CHECK((b.events & BOSS_EVENT_SHIELD) != 0);
    b.events = 0;
    CHECK(witch_boss_strike(&b, witch_boss_rect(&b)) == 1);
    CHECK((b.events & BOSS_EVENT_SHIELD) == 0);                         /* ...once a blow */
    CHECK(b.hits == 0);
    CHECK(witch_boss_strike(&b, (Rect){ -500.0f, 0.0f, 4.0f, 4.0f }) == 0);

    CHECK(witch_boss_freeze(&b, witch_boss_rect(&b)) == 1);
    CHECK((b.events & BOSS_EVENT_FROZEN) != 0);
    CHECK(witch_boss_freeze(&b, witch_boss_rect(&b)) == 0);
    CHECK(witch_boss_freeze(&b, (Rect){ -500.0f, 0.0f, 4.0f, 4.0f }) == 0);
    float from_x = 0.0f;
    CHECK(!witch_boss_catches(&b, witch_boss_rect(&b), &from_x));       /* held, she harms nothing */
    const Vec2 held = b.pos;
    fight(&b, 1);
    CHECK_NEAR(b.pos.x, held.x, 0.001);
    CHECK((fight(&b, 8 * SECOND) & BOSS_EVENT_THAWED) != 0);

    until(&b, BOSS_DIZZY);
    CHECK(!witch_boss_catches(&b, witch_boss_rect(&b), &from_x));
    const uint32_t shook = until(&b, BOSS_HOVER);                       /* left alone she shakes it off */
    CHECK((shook & BOSS_EVENT_LAUGH) != 0);
    until(&b, BOSS_DIZZY);
    CHECK(witch_boss_freeze(&b, witch_boss_rect(&b)) == 1);             /* the cold blade counts too */
    CHECK(b.hits == 1);
    CHECK(b.move == BOSS_HURT);
    CHECK(witch_boss_strike(&b, witch_boss_rect(&b)) == 0);             /* not twice over */
    until(&b, BOSS_HOVER);
}

/* Beats her round by round, gathering every word of the fight. */
static uint32_t beat(WitchBoss *b)
{
    uint32_t told = 0;
    for (int i = 0; i < 600 * SECOND && !witch_boss_defeated(b); i++) {
        witch_boss_update(b, k_him);
        told |= b->events;
        if (b->move == BOSS_DIZZY) {
            (void)witch_boss_strike(b, witch_boss_rect(b));
            told |= b->events;
        }
    }
    return told;
}

/* The user, 2026-12-22: "it's also not clear where I have to hit the witch... I dont seem to be inflicting any damage": what the meter on screen is told. */
static void test_what_is_left_of_her_is_counted(void)
{
    static WitchBoss b;
    witch_boss_init(&b, 7u, LEFT, RIGHT, FLOOR, 2, false);
    witch_boss_enter(&b);
    fight(&b, (int)(FINALE_ARRIVE_TIME * SECOND) + 2);
    witch_boss_fight(&b);
    CHECK(witch_boss_hits_left(&b) == 2 * BOSS_ROUND_HITS);
    CHECK(!witch_boss_open(&b));
    for (int taken = 1; taken <= 2 * BOSS_ROUND_HITS; taken++) {
        until(&b, BOSS_DIZZY);
        CHECK(witch_boss_open(&b));
        CHECK(witch_boss_strike(&b, witch_boss_rect(&b)) == 1);
        CHECK(witch_boss_open(&b));                                     /* still open while she reels */
        fight(&b, (int)(BOSS_HURT_TIME * SECOND) + 2);
        CHECK(witch_boss_hits_left(&b) == 2 * BOSS_ROUND_HITS - taken);
    }
    CHECK(witch_boss_defeated(&b));
    CHECK(!witch_boss_open(&b));
}

static void test_both_fights_can_be_won(void)
{
    static WitchBoss b;
    for (int showdown = 0; showdown < 2; showdown++) {
        witch_boss_init(&b, 7u, LEFT, RIGHT, FLOOR, FINAL_ROUNDS, showdown != 0);
        witch_boss_enter(&b);
        fight(&b, (int)(FINALE_ARRIVE_TIME * SECOND) + 2);
        witch_boss_fight(&b);
        const uint32_t told = beat(&b);
        CHECK(witch_boss_defeated(&b));
        CHECK(b.move == BOSS_GLARE);
        CHECK((told & BOSS_EVENT_CAST) != 0);
        CHECK((told & BOSS_EVENT_HEX) != 0);
        CHECK((told & BOSS_EVENT_HEX_BURST) != 0);
        CHECK((told & BOSS_EVENT_SWOOP) != 0);
        CHECK((told & BOSS_EVENT_SHAKE) != 0);
        CHECK((told & BOSS_EVENT_SKULL_FALL) != 0);
        CHECK((told & BOSS_EVENT_SKULL_BREAK) != 0);
        CHECK((told & BOSS_EVENT_DIZZY) != 0);
        CHECK((told & BOSS_EVENT_ROUND_WON) != 0);
        CHECK((told & BOSS_EVENT_DEFEATED) != 0);
        CHECK(((told & BOSS_EVENT_SUMMON) != 0) == (showdown != 0));
        fight(&b, SECOND);
        CHECK(b.facing == (k_him.x + k_him.w / 2.0f < b.pos.x ? -1 : 1));   /* she glares at him */
    }
}

static void test_what_she_throws_catches_him(void)
{
    static WitchBoss b;
    witch_boss_init(&b, 9u, LEFT, RIGHT, FLOOR, 1, false);
    witch_boss_enter(&b);
    fight(&b, (int)(FINALE_ARRIVE_TIME * SECOND) + 2);
    witch_boss_fight(&b);
    float from_x = 0.0f;
    b.hexes[0] = (Hex){ .active = true, .pos = { 96.0f, FLOOR - 10.0f }, .vel = { -50.0f, 0.0f } };
    CHECK(witch_boss_catches(&b, k_him, &from_x));
    CHECK(!b.hexes[0].active);
    CHECK_NEAR(from_x, 146.0, 0.001);
    b.skulls[0] = (BossSkull){ .active = true, .x = 96.0f, .y = FLOOR - 10.0f };
    CHECK(witch_boss_catches(&b, k_him, &from_x));
    CHECK(!b.skulls[0].active);
    b.pos = (Vec2){ 96.0f, FLOOR - 10.0f };
    CHECK(witch_boss_catches(&b, k_him, &from_x));                      /* herself */
    b.move = BOSS_SWOOP;
    CHECK(witch_boss_swoop_rect(&b).w > 0.0f);
    (void)witch_boss_catches(&b, k_him, &from_x);
    b.pos = (Vec2){ 300.0f, 40.0f };
    b.move = BOSS_HOVER;
    CHECK(!witch_boss_catches(&b, k_him, &from_x));

    /* With every hex already in the air she throws no other. */
    until(&b, BOSS_CAST);
    for (int i = 0; i < MAX_BOSS_HEXES; i++) {
        b.hexes[i] = (Hex){ .active = true, .pos = { 200.0f, 20.0f } };
    }
    b.events = 0;
    CHECK((until(&b, BOSS_HURL) & BOSS_EVENT_HEX) == 0);

    witch_boss_fall(&b);
    CHECK(witch_boss_defeated(&b));
    CHECK((until(&b, BOSS_FALLEN) & BOSS_EVENT_FELL) != 0);
    fight(&b, 10);
    CHECK_NEAR(b.pos.y, FLOOR, 0.001);
    witch_boss_flee(&b);
    CHECK((b.events & BOSS_EVENT_FLEE) != 0);
    until(&b, BOSS_GONE);
    CHECK(!witch_boss_present(&b));
}

void test_finale_creatures(void)
{
    test_a_crawler_comes_up_and_hauls_to_him();
    test_a_crawler_freezes_is_flung_and_sinks();
    test_a_ghost_moans_lunges_and_goes_home();
    test_a_ghost_freezes_and_is_flung();
    test_the_witch_only_takes_a_blow_when_dizzy();
    test_what_is_left_of_her_is_counted();
    test_both_fights_can_be_won();
    test_what_she_throws_catches_him();
}
