/*
 * test_rockfall.c - Abandoned Mine's falling rock (world/rockfall.h, game_rockfall.h): stalactites that shake and drop as he passes, cave-in zones (pebbles, then a rock on a rhythm with dust first), boulders on the ramp.
 */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "presentation/fx.h"
#include "presentation/fx_rockfall.h"
#include "world/stage.h"
#include "world/game.h"
#include "world/game_rockfall.h"
#include "world/rockfall.h"
#include "test.h"

#define COLS 160
#define FLOOR_ROW 12
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))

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

static int rocks_of(const RockfallField *field, RockKind kind)
{
    int n = 0;
    for (int i = 0; i < MAX_ROCKS; i++) {
        n += field->items[i].active && field->items[i].kind == kind ? 1 : 0;
    }
    return n;
}

static void test_a_stalactite_that_drops_shakes_as_he_passes_under_then_falls_and_shatters(void)
{
    TileMap map;
    tunnel(&map);
    RockfallField field;
    rockfall_clear(&field, 1u);
    CHECK(rockfall_add_stalactite(&field, 80.0f * 16.0f, (float)(CAVE_ROOF_ROWS * TILE_SIZE), true, 1));
    CHECK(rockfall_add_stalactite(&field, 100.0f * 16.0f, (float)(CAVE_ROOF_ROWS * TILE_SIZE), false, 2));        /* one that only hangs */
    CHECK(rockfall_count(&field) == 2);
    const Rect fang = rock_rect(&field.items[0]);
    CHECK(rockfall_touching(&field, fang) == 0);                                                                  /* hanging, it is a thorn */
    CHECK(rockfall_touching(&field, (Rect){ 0.0f, 100.0f, 4.0f, 4.0f }) == -1);
    for (int i = 0; i < 90; i++) {
        rockfall_update(&field, &map, (Vec2){ 80.0f * 16.0f + 400.0f, FLOOR_Y - 10.0f }, true);                  /* far off: nothing */
        rockfall_update(&field, &map, (Vec2){ 80.0f * 16.0f, FLOOR_Y - 10.0f }, false);                           /* down: nothing */
    }
    CHECK(field.items[0].state == ROCK_HANGING && field.items[1].state == ROCK_HANGING);
    rockfall_update(&field, &map, (Vec2){ 100.0f * 16.0f, FLOOR_Y - 10.0f }, true);                               /* under the one that only hangs */
    CHECK(field.items[1].state == ROCK_HANGING);
    rockfall_update(&field, &map, (Vec2){ 80.0f * 16.0f + 10.0f, FLOOR_Y - 10.0f }, true);
    CHECK(field.items[0].state == ROCK_WARNING && (field.items[0].events & ROCK_EVENT_CREAK));
    CHECK(rockfall_touching(&field, fang) == 0);                                                                  /* shaking, still a thorn */
    int drops = 0;
    int lands = 0;
    for (int i = 0; i < 200; i++) {
        rockfall_update(&field, &map, (Vec2){ 80.0f * 16.0f + 10.0f, FLOOR_Y - 10.0f }, true);
        drops += (field.items[0].events & ROCK_EVENT_DROP) ? 1 : 0;
        lands += (field.items[0].events & ROCK_EVENT_LAND) ? 1 : 0;
        if (field.items[0].state == ROCK_DROPPING) {
            CHECK(rockfall_touching(&field, rock_rect(&field.items[0])) == 0);
        }
    }
    CHECK(drops == 1 && lands == 1 && !field.items[0].active && rockfall_count(&field) == 1);
    tilemap_free(&map);
}

/* ---- It blows up in pieces (the user, 2026-12-18) ---- */

static void test_a_rock_that_lands_lies_in_pieces_for_a_moment_harmless_and_then_is_gone_a_pebble_at_once(void)
{
    TileMap map;
    tunnel(&map);
    RockfallField field;
    rockfall_clear(&field, 1u);
    CHECK(rockfall_add_stalactite(&field, 80.0f * 16.0f, (float)(CAVE_ROOF_ROWS * TILE_SIZE), true, 1));
    const Vec2 under = { 80.0f * 16.0f + 10.0f, FLOOR_Y - 10.0f };
    int landed_at = -1;
    for (int i = 0; i < 200 && landed_at < 0; i++) {
        rockfall_update(&field, &map, under, true);
        landed_at = (field.items[0].events & ROCK_EVENT_LAND) ? i : landed_at;
    }
    const Rock *rock = &field.items[0];
    CHECK(landed_at >= 0 && rock->active && rock->state == ROCK_BROKEN && rock->timer == 0.0f);        /* it burst: it is still there, in pieces */
    CHECK_NEAR(rock->body.pos.y + rock->body.size.y, FLOOR_Y, 0.01f);                                /* ...on the floor it hit */
    CHECK(rockfall_touching(&field, rock_rect(rock)) == -1);                                          /* in pieces it is harmless: he walks through */
    CHECK(rockfall_touching(&field, (Rect){ 0.0f, 0.0f, 4000.0f, 4000.0f }) == -1);
    const int pieces_ticks = (int)(ROCK_SHATTER_TIME / TICK_DT);
    for (int i = 0; i < pieces_ticks - 2; i++) {
        rockfall_update(&field, &map, under, true);
        CHECK(rock->active && rock->state == ROCK_BROKEN && !(rock->events & ROCK_EVENT_LAND));      /* the burst is reported once */
    }
    CHECK(rock->timer > ROCK_SHATTER_TIME - 5.0f * TICK_DT && rockfall_count(&field) == 1);
    for (int i = 0; i < 4; i++) {
        rockfall_update(&field, &map, under, true);
    }
    CHECK(!rock->active && rockfall_count(&field) == 0);
    /* A pebble is dust: it goes the tick after it lands, with no pieces. */
    rockfall_clear(&field, 1u);
    CHECK(rockfall_add_zone(&field, 78, 84));
    int pebbles = 0;
    for (int i = 0; i < 240; i++) {
        rockfall_update(&field, &map, under, true);
        for (int k = 0; k < MAX_ROCKS; k++) {
            if (field.items[k].active && field.items[k].kind == ROCK_PEBBLE && field.items[k].state == ROCK_BROKEN) {
                pebbles++;
                rockfall_update(&field, &map, under, true);
                CHECK(!field.items[k].active);
            }
        }
    }
    CHECK(pebbles >= 1);
    tilemap_free(&map);
}

static int particles_alive(const Fx *fx)
{
    int n = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        n += fx->particles[i].active ? 1 : 0;
    }
    return n;
}

static void test_a_rock_bursting_kicks_up_dust_and_grit_a_big_one_more_a_pebble_only_a_speck(void)
{
    static Game game;
    static Fx fx;
    static StageList list;
    list = stage_list();
    CHECK(game_init_stage(&game, 480, stage_at(&list, stage_find(&list, "abandoned-mine")), 5u));
    fx_init(&fx, 480, 1);
    static const RockKind kinds[4] = { ROCK_PEBBLE, ROCK_STALACTITE, ROCK_FALLING, ROCK_BOULDER };
    int made[4] = { 0, 0, 0, 0 };
    for (int k = 0; k < 4; k++) {
        rockfall_clear(&game.mine.rockfall, 1u);
        Rock *rock = &game.mine.rockfall.items[0];
        rock->active = true;
        rock->kind = kinds[k];
        rock->state = ROCK_BROKEN;
        rock->body.size = (Vec2){ 10.0f, 10.0f };
        rock->body.pos = (Vec2){ 200.0f, 100.0f };
        memset(fx.particles, 0, sizeof fx.particles);
        fx_observe_rockfall(&fx, &game);                                                            /* no event: nothing */
        CHECK(particles_alive(&fx) == 0);
        rock->events = ROCK_EVENT_LAND;
        fx_observe_rockfall(&fx, &game);
        made[k] = particles_alive(&fx);
        rock->events = ROCK_EVENT_DROP;                                                             /* another event is not a burst */
        memset(fx.particles, 0, sizeof fx.particles);
        fx_observe_rockfall(&fx, &game);
        CHECK(particles_alive(&fx) == 0);
    }
    CHECK(made[0] >= 1 && made[0] < made[1] && made[1] < made[2] && made[2] == made[3]);
    rockfall_clear(&game.mine.rockfall, 1u);                                                        /* an empty slot is no burst either */
    game.mine.rockfall.items[0].events = ROCK_EVENT_LAND;
    memset(fx.particles, 0, sizeof fx.particles);
    fx_observe_rockfall(&fx, &game);
    CHECK(particles_alive(&fx) == 0);
    game_free(&game);
}

static void test_a_rock_that_misses_the_floor_falls_out_of_the_level_and_a_full_field_makes_no_more(void)
{
    TileMap map;
    tunnel(&map);
    tilemap_set(&map, 50, FLOOR_ROW, TILE_EMPTY);
    tilemap_set(&map, 50, FLOOR_ROW + 1, TILE_EMPTY);
    RockfallField field;
    rockfall_clear(&field, 1u);
    CHECK(rockfall_add_stalactite(&field, 50.0f * 16.0f + 8.0f, (float)(CAVE_ROOF_ROWS * TILE_SIZE), true, 0));
    field.items[0].body.size.x = 6.0f;
    field.items[0].body.pos.x = 50.0f * 16.0f + 5.0f;
    int guard = 0;
    while (field.items[0].active && guard++ < 60 * 6) {
        rockfall_update(&field, &map, (Vec2){ 50.0f * 16.0f, FLOOR_Y - 10.0f }, true);
    }
    CHECK(!field.items[0].active);
    CHECK(guard < 60 * 6);
    for (int i = 0; i < MAX_ROCKS; i++) {
        CHECK(rockfall_add_stalactite(&field, 100.0f + (float)i, 32.0f, false, 0));
    }
    CHECK(!rockfall_add_stalactite(&field, 100.0f, 32.0f, false, 0));
    CHECK(rockfall_add_zone(&field, 20, 30));                                                                      /* a zone with the pool full spawns nothing, and does not fail */
    for (int i = 0; i < 60 * 8; i++) {
        rockfall_update(&field, &map, (Vec2){ 25.0f * 16.0f, FLOOR_Y - 10.0f }, true);
    }
    CHECK(rockfall_count(&field) == MAX_ROCKS);
    rockfall_set_ramp(&field, 40.0f * 16.0f, FLOOR_Y);
    for (int i = 0; i < (int)(BOULDER_GAP * 60.0f) + 5; i++) {
        rockfall_update(&field, &map, (Vec2){ 40.0f * 16.0f, FLOOR_Y - 10.0f }, true);
    }
    CHECK(rocks_of(&field, ROCK_BOULDER) == 0);
    tilemap_free(&map);
}

static void test_a_cave_in_sheds_pebbles_then_rocks_on_a_rhythm_each_with_dust_first(void)
{
    TileMap map;
    tunnel(&map);
    RockfallField field;
    rockfall_clear(&field, 4u);
    for (int i = 0; i < MAX_CAVEIN_ZONES; i++) {
        CHECK(rockfall_add_zone(&field, 20 + i * 12, 30 + i * 12));
    }
    CHECK(!rockfall_add_zone(&field, 5, 8));
    const Vec2 inside = { 25.0f * 16.0f, FLOOR_Y - 10.0f };
    int creaks = 0;
    int patters = 0;
    int rocks_warned = 0;
    int rocks_dropped = 0;
    int rocks_landed = 0;
    int pebbles_harmless = 0;
    for (int tick = 0; tick < (int)((CAVEIN_PEBBLE_TIME + 3.0f * CAVEIN_ROCK_GAP + 1.0f) * 60.0f); tick++) {
        rockfall_update(&field, &map, inside, true);
        creaks += (field.events & ROCK_EVENT_CREAK) ? 1 : 0;
        patters += (field.events & ROCK_EVENT_PATTER) ? 1 : 0;
        for (int i = 0; i < MAX_ROCKS; i++) {
            const Rock *rock = &field.items[i];
            if (!rock->active) {
                continue;
            }
            if (rock->kind == ROCK_PEBBLE) {
                pebbles_harmless += rockfall_touching(&field, rock_rect(rock)) == -1 ? 1 : 0;
            }
            if (rock->kind == ROCK_FALLING) {
                rocks_dropped += (rock->events & ROCK_EVENT_DROP) ? 1 : 0;
                rocks_landed += (rock->events & ROCK_EVENT_LAND) ? 1 : 0;
                if (rock->state == ROCK_WARNING) {
                    rocks_warned++;
                    CHECK(rockfall_touching(&field, rock_rect(rock)) == -1);                                      /* dust only: it cannot hurt yet */
                }
                CHECK(rock->body.pos.x >= 20.0f * 16.0f && rock->body.pos.x + rock->body.size.x <= 31.0f * 16.0f);
            }
        }
    }
    CHECK(creaks == 1 && patters >= 3 && pebbles_harmless > 20);                                                      /* it creaks once as he comes in */
    CHECK(rocks_warned >= (int)(CAVEIN_ROCK_WARN * 60.0f) && rocks_dropped >= 2 && rocks_landed >= 2);
    for (int i = 0; i < MAX_ROCKS; i++) {                                                                             /* a falling rock hurts */
        field.items[i].active = false;
    }
    CHECK(rockfall_add_stalactite(&field, 0.0f, 0.0f, false, 0));
    field.items[0].kind = ROCK_FALLING;
    field.items[0].state = ROCK_DROPPING;
    CHECK(rockfall_touching(&field, rock_rect(&field.items[0])) == 0);
    field.items[0].kind = ROCK_PEBBLE;
    CHECK(rockfall_touching(&field, rock_rect(&field.items[0])) == -1);
    field.items[0].kind = ROCK_FALLING;
    field.items[0].state = ROCK_WARNING;
    CHECK(rockfall_touching(&field, rock_rect(&field.items[0])) == -1);
    /* He leaves the zone and the whole thing starts over when he comes back. */
    rockfall_update(&field, &map, (Vec2){ 150.0f * 16.0f, FLOOR_Y - 10.0f }, true);
    CHECK(field.zones[0].timer < 0.0f && !field.zones[0].woke);
    rockfall_update(&field, &map, inside, true);
    CHECK(field.zones[0].woke && (field.events & ROCK_EVENT_CREAK) && field.zones[0].timer > 0.0f);
    rockfall_update(&field, &map, inside, false);                                                                     /* down in a zone: it stops too */
    CHECK(field.zones[0].timer < 0.0f);
    tilemap_free(&map);
}

static void test_boulders_are_let_go_at_the_top_of_the_ramp_while_he_is_near_and_smash_at_its_foot(void)
{
    TileMap map;
    tunnel(&map);
    for (int col = 40; col < 60; col++) {                                                                             /* a wall at the foot of the ramp */
        tilemap_set(&map, col, FLOOR_ROW - 1, TILE_EMPTY);
    }
    tilemap_set(&map, 30, FLOOR_ROW - 1, TILE_BRICK);
    tilemap_set(&map, 30, FLOOR_ROW - 2, TILE_BRICK);
    tilemap_set(&map, 30, FLOOR_ROW - 3, TILE_BRICK);
    RockfallField field;
    rockfall_clear(&field, 7u);
    rockfall_set_ramp(&field, 50.0f * 16.0f, FLOOR_Y);
    const Vec2 near = { 48.0f * 16.0f, FLOOR_Y - 10.0f };
    for (int i = 0; i < (int)(BOULDER_GAP * 60.0f) - 5; i++) {
        rockfall_update(&field, &map, (Vec2){ 50.0f * 16.0f + BOULDER_TRIGGER_PX + 30.0f, FLOOR_Y - 10.0f }, true);    /* far: the clock stays full */
    }
    CHECK(rocks_of(&field, ROCK_BOULDER) == 0);
    int rolls = 0;
    int smashes = 0;
    for (int i = 0; i < (int)(BOULDER_GAP * 60.0f) + 10; i++) {
        rockfall_update(&field, &map, near, true);
        rolls += (field.events & ROCK_EVENT_ROLL) ? 1 : 0;
    }
    CHECK(rolls == 1 && rocks_of(&field, ROCK_BOULDER) == 1);
    int boulder = -1;
    for (int i = 0; i < MAX_ROCKS; i++) {
        boulder = field.items[i].active && field.items[i].kind == ROCK_BOULDER ? i : boulder;
    }
    CHECK(boulder >= 0 && rockfall_touching(&field, rock_rect(&field.items[boulder])) == boulder);
    for (int i = 0; i < 60 * 10; i++) {
        rockfall_update(&field, &map, (Vec2){ 49.0f * 16.0f, FLOOR_Y - 10.0f }, false);                              /* (down: no more let go) */
        smashes += (field.items[boulder].events & ROCK_EVENT_LAND) ? 1 : 0;
    }
    CHECK(smashes == 1 && !field.items[boulder].active);                                                              /* it ends at the wall */
    /* One that rolls off the floor into a pit is gone too. */
    tilemap_set(&map, 45, FLOOR_ROW, TILE_EMPTY);
    tilemap_set(&map, 45, FLOOR_ROW + 1, TILE_EMPTY);
    tilemap_set(&map, 46, FLOOR_ROW, TILE_EMPTY);
    tilemap_set(&map, 46, FLOOR_ROW + 1, TILE_EMPTY);
    tilemap_set(&map, 47, FLOOR_ROW, TILE_EMPTY);
    tilemap_set(&map, 47, FLOOR_ROW + 1, TILE_EMPTY);
    rockfall_clear(&field, 7u);
    rockfall_set_ramp(&field, 50.0f * 16.0f, FLOOR_Y);
    for (int i = 0; i < 60 * 12; i++) {
        rockfall_update(&field, &map, near, true);
    }
    CHECK(rockfall_count(&field) <= 2);
    tilemap_free(&map);
}

static void test_stalactites_hang_where_there_is_roof_over_open_air_in_their_stretch_only(void)
{
    TileMap map;
    tunnel(&map);
    for (int col = 60; col < 70; col++) {
        tilemap_set(&map, col, 0, TILE_EMPTY);
        tilemap_set(&map, col, 1, TILE_EMPTY);
    }
    tilemap_set(&map, 80, CAVE_ROOF_ROWS, TILE_BRICK);
    RockfallField field;
    rockfall_clear(&field, 3u);
    const int placed = rockfall_place_stalactites(&field, &map, 3u, 20, 120);
    CHECK(placed >= 4 && placed <= 10 && placed == rockfall_count(&field));
    int droppers = 0;
    for (int i = 0; i < MAX_ROCKS; i++) {
        if (field.items[i].active) {
            const int col = (int)(field.items[i].body.pos.x / 16.0f);
            CHECK(col >= 20 && col <= 120 && (col < 60 || col >= 70) && col != 80);
            droppers += field.items[i].drops ? 1 : 0;
        }
    }
    CHECK(droppers > 0 && droppers < placed);
    RockfallField again;
    rockfall_clear(&again, 3u);
    CHECK(rockfall_place_stalactites(&again, &map, 3u, 20, 120) == placed);
    tilemap_free(&map);
}

static void test_the_game_moves_the_rock_and_shoves_him_from_it(void)
{
    Game game;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_MINE, 0.5f);
    CHECK(game_init(&game, 480, 5u, &params));
    rockfall_clear(&game.mine.rockfall, 1u);
    game_shove_player_from_rockfall(&game);                                                                           /* nothing touches him */
    CHECK(game.player.stagger_timer == 0.0f);
    const Body *body = &game.player.body;
    CHECK(rockfall_add_stalactite(&game.mine.rockfall, body->pos.x + body->size.x / 2.0f + 6.0f, body->pos.y, false, 0));
    game_shove_player_from_rockfall(&game);
    CHECK(game.player.stagger_timer > 0.0f && game.player.body.vel.x < 0.0f);                                          /* it is to his right: he is thrown left */
    rockfall_clear(&game.mine.rockfall, 1u);
    CHECK(rockfall_add_stalactite(&game.mine.rockfall, game.player.body.pos.x - 2.0f, game.player.body.pos.y, false, 0));
    game.player.stagger_timer = 0.0f;
    game.player.invulnerable_timer = 0.0f;
    game_shove_player_from_rockfall(&game);
    CHECK(game.player.body.vel.x > 0.0f);
    rockfall_clear(&game.mine.rockfall, 1u);
    CHECK(rockfall_add_zone(&game.mine.rockfall, 0, 400));
    game_update_rockfall(&game);
    CHECK(game.mine.rockfall.zones[0].timer > 0.0f);
    game_free(&game);
}

void test_rockfall(void)
{
    test_a_stalactite_that_drops_shakes_as_he_passes_under_then_falls_and_shatters();
    test_a_rock_that_lands_lies_in_pieces_for_a_moment_harmless_and_then_is_gone_a_pebble_at_once();
    test_a_rock_bursting_kicks_up_dust_and_grit_a_big_one_more_a_pebble_only_a_speck();
    test_a_rock_that_misses_the_floor_falls_out_of_the_level_and_a_full_field_makes_no_more();
    test_a_cave_in_sheds_pebbles_then_rocks_on_a_rhythm_each_with_dust_first();
    test_boulders_are_let_go_at_the_top_of_the_ramp_while_he_is_near_and_smash_at_its_foot();
    test_stalactites_hang_where_there_is_roof_over_open_air_in_their_stretch_only();
    test_the_game_moves_the_rock_and_shoves_him_from_it();
}
