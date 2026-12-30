/*
 * test_gap_rules.c - The corners of the game's rules no other suite reaches: each creature's and hazard's bump on him, the watch holding everything at once, the reins' swing let go, a
 * cane breaking a frost wall, the fan hurrying a log back, the Halls' lights held by the watch.
 */
#include <math.h>
#include <string.h>

#include "test.h"

#include "core/config.h"
#include "core/geometry.h"
#include "core/input.h"
#include "player/player_hands.h"
#include "world/game.h"
#include "world/game_archers.h"
#include "world/game_breaks.h"
#include "world/game_catapults.h"
#include "world/game_clocktower_snowballs.h"
#include "world/game_fan.h"
#include "world/game_geysers.h"
#include "world/game_halls_beams.h"
#include "world/game_halls_chandeliers.h"
#include "world/game_kite_scouts.h"
#include "world/game_parrots.h"
#include "world/game_piranhas.h"
#include "world/game_rings.h"
#include "world/game_time_stop.h"
#include "world/game_walruses.h"

#define FLOOR_ROW 12
#define FLOOR_Y_ ((float)(FLOOR_ROW * TILE_SIZE))

static Game g;

/* A bare game: a floor, and him standing on it at x = 200. */
static void fresh(void)
{
    tilemap_free(&g.map);
    memset(&g, 0, sizeof g);
    CHECK(tilemap_init(&g.map, 80, 14));
    for (int col = 0; col < g.map.cols; col++) {
        tilemap_set(&g.map, col, FLOOR_ROW, TILE_GROUND);
    }
    g.player.body.size = (Vec2){ 12.0f, 22.0f };
    g.player.body.pos = (Vec2){ 200.0f, FLOOR_Y_ - 22.0f };
    g.player.facing = FACING_RIGHT;
}

/* He stands in the middle of `box`, a little to its right: the rule knocks him back. */
static void into(Rect box)
{
    g.player.body.pos = (Vec2){ box.x + box.w / 2.0f - 5.0f, box.y + box.h / 2.0f - 11.0f };
}

#define BUMPS(shove, box) do { into(box); g.player.stagger_timer = 0.0f; g.player.invulnerable_timer = 0.0f; shove(&g); CHECK(g.player.stagger_timer > 0.0f); } while (0)
#define SPARES(shove) do { g.player.body.pos = (Vec2){ 1000.0f, 0.0f }; g.player.stagger_timer = 0.0f; shove(&g); CHECK(g.player.stagger_timer == 0.0f); } while (0)

static void test_what_he_walks_into_bumps_him(void)
{
    const Vec2 feet = { 300.0f, FLOOR_Y_ };
    fresh();
    CHECK(archers_add(&g.pass.archers, feet, FACING_LEFT, 1u));
    SPARES(game_shove_player_from_archers);
    BUMPS(game_shove_player_from_archers, archer_rect(&g.pass.archers.items[0]));
    fresh();
    CHECK(parrots_add(&g.wreck.parrots, (Vec2){ 300.0f, 80.0f }, FACING_LEFT));
    g.wreck.parrots.items[0].state = PARROT_DIVING;
    BUMPS(game_shove_player_from_parrots, parrot_rect(&g.wreck.parrots.items[0]));
    fresh();
    CHECK(piranhas_add(&g.falls.piranhas, 300.0f, FLOOR_Y_, 0.0f));
    g.falls.piranhas.items[0].state = PIRANHA_LEAPING;
    g.falls.piranhas.items[0].timer = 0.3f;
    BUMPS(game_shove_player_from_piranhas, piranha_rect(&g.falls.piranhas.items[0]));
    fresh();
    Geyser *geyser = &g.falls.geysers.items[0];
    *geyser = (Geyser){ .active = true, .state = GEYSER_ERUPTING, .x = 300.0f, .floor_y = FLOOR_Y_, .timer = 0.3f };
    BUMPS(game_shove_player_from_geysers, geyser_rect(geyser));
    fresh();
    CHECK(kite_scouts_add(&g.fort.kites, 300.0f, FLOOR_Y_, 1u));
    BUMPS(game_shove_player_from_kite_scouts, kite_scout_rect(&g.fort.kites.items[0]));
    fresh();
    Catapult *machine = &g.fort.catapults.items[0];
    *machine = (Catapult){ .active = true, .x = 420.0f, .target_x = 300.0f, .target_y = FLOOR_Y_, .burst = 0.1f };
    BUMPS(game_shove_player_from_catapults, ((Rect){ 296.0f, FLOOR_Y_ - 8.0f, 8.0f, 8.0f }));
}

/* Everything in the watch's ring stands for the tick and is put back as it was. */
static void test_the_watch_holds_a_crowd_a_shot_and_the_cracking_ice(void)
{
    fresh();
    g.clocktower.present = true;
    g.clocktower.stop_left = 2.0f;
    g.clocktower.pulse_wide = true;
    g.clocktower.pulse_at = g.player.body.pos;
    const float x = g.player.body.pos.x;
    const float y = g.player.body.pos.y;
    CHECK(archers_add(&g.pass.archers, (Vec2){ x, y + 22.0f }, FACING_LEFT, 1u));
    g.pass.archers.arrows[0] = (Arrow){ .active = true, .pos = { x, y } };
    g.thin_ice.count = 1;
    g.thin_ice.items[0] = (ThinPatch){ .col = (int)(x / TILE_SIZE), .cols = 1 };
    g.spikes.items[0] = (Spike){ .active = true, .feet = { x, y }, .tiles = 1 };
    g.tank.present = true;
    g.tank.mode = TANK_LOBBING;
    g.tank.pos = g.player.body.pos;
    g.finale.witch.move = BOSS_HOVER;
    g.finale.witch.pos = g.player.body.pos;
    const Body crowd = { .pos = g.player.body.pos, .size = { 16.0f, 16.0f } };
    static TimeHold hold;
    game_time_stop_begin(&g, &hold);
    CHECK(!g.pass.archers.arrows[0].active);
    CHECK(g.tank.frozen > 0.0f);
    game_time_stop_end(&hold);
    CHECK(g.pass.archers.arrows[0].active && g.tank.frozen == 0.0f);
    /* a crowd too big for the hold: it takes what it can, and puts all of it back */
    for (int i = 0; i < MAX_WANDERERS; i++) {
        g.finale.skeletons.items[i] = (Wanderer){ .active = true, .body = crowd };
    }
    for (int i = 0; i < MAX_ZOMBIES; i++) {
        g.finale.zombies.items[i] = (Zombie){ .active = true, .body = crowd };
    }
    for (int i = 0; i < MAX_GHOSTS; i++) {
        g.finale.ghosts.items[i] = (Ghost){ .active = true, .body = crowd };
    }
    for (int i = 0; i < MAX_CROWS; i++) {
        g.finale.crows.items[i] = (Crow){ .active = true, .body = crowd };
    }
    for (int i = 0; i < MAX_GLASS_SENTINELS; i++) {
        g.halls.sentinels.items[i] = (GlassSentinel){ .active = true, .body = crowd };
    }
    for (int i = 0; i < MAX_COURTIERS; i++) {
        g.halls.courtiers.items[i] = (Courtier){ .active = true, .body = crowd };
    }
    game_time_stop_begin(&g, &hold);
    CHECK(hold.kept_count > 0 && hold.kept_count <= (int)(sizeof hold.kept_things / sizeof hold.kept_things[0]) && hold.kept_used <= TIME_HOLD_BYTES);
    game_time_stop_end(&hold);
    CHECK(g.finale.zombies.items[0].frozen == 0.0f);
    /* one struck while it was held keeps its blow and is let go; one taken by the Icy Sword stays taken */
    game_time_stop_begin(&g, &hold);
    g.finale.skeletons.items[0].events = 1u;
    g.finale.skeletons.items[1].frozen = 3.0f;
    game_time_stop_end(&hold);
    CHECK(g.finale.skeletons.items[0].events == 1u && g.finale.skeletons.items[0].frozen == 0.0f);
    CHECK(g.finale.skeletons.items[1].frozen == 3.0f);
}

static void test_a_jump_lets_go_of_the_rope_flying(void)
{
    fresh();
    g.stables.present = true;
    player_hold_item(&g.player, STAGE_ITEM_REINS);
    CHECK(rings_add(&g.stables.rings, (Vec2){ 200.0f, 60.0f }, 200.0f, FLOOR_Y_));
    CHECK(rings_latch(&g.stables.rings, 0, (Vec2){ 180.0f, 100.0f }, (Vec2){ 90.0f, 0.0f }));
    Input input = { 0 };
    input_update(&input, 0u);
    game_update_rings(&g, &input);
    CHECK(g.stables.rings.latched && !g.player.on_ground);
    input_update(&input, BUTTON_JUMP);
    game_update_rings(&g, &input);
    CHECK(!g.stables.rings.latched);
    CHECK(g.player.body.vel.y < 0.0f);
}

/* Another item chosen on the ITEMS page as he swings: he is off the rope at once. */
static void test_another_item_in_his_hand_lets_go_of_the_rope(void)
{
    fresh();
    g.stables.present = true;
    player_hold_item(&g.player, STAGE_ITEM_REINS);
    CHECK(rings_add(&g.stables.rings, (Vec2){ 200.0f, 60.0f }, 200.0f, FLOOR_Y_));
    CHECK(rings_latch(&g.stables.rings, 0, (Vec2){ 180.0f, 100.0f }, (Vec2){ 90.0f, 0.0f }));
    g.player.swinging = true;
    Input input = { 0 };
    input_update(&input, 0u);
    game_update_rings(&g, &input);
    CHECK(g.stables.rings.latched && g.player.swinging);
    player_hold_item(&g.player, STAGE_ITEM_FAN);
    game_update_rings(&g, &input);
    CHECK(!g.stables.rings.latched && !g.player.swinging);
}

static void test_a_thrown_cane_takes_a_frost_wall_with_it(void)
{
    fresh();
    tilemap_set(&g.map, 20, FLOOR_ROW - 1, TILE_FROST_WALL);
    Projectile *cane = &g.projectiles.items[0];
    cane->state = PROJECTILE_FLYING;
    cane->kind = PROJECTILE_CANE;
    cane->body.pos = (Vec2){ 20.0f * TILE_SIZE - 9.0f, FLOOR_Y_ - 12.0f };
    cane->body.size = (Vec2){ 8.0f, 8.0f };
    cane->body.vel = (Vec2){ 240.0f, 0.0f };
    game_update_breaks(&g);
    CHECK((g.break_events & BREAK_EVENT_CRACKED) && cane->state == PROJECTILE_INACTIVE && tilemap_get(&g.map, 20, FLOOR_ROW - 1) == TILE_EMPTY);
}

static void test_a_snowball_is_spent_on_a_cog_beetle(void)
{
    fresh();
    g.clocktower.present = true;
    CHECK(cog_beetles_add(&g.clocktower.beetles, (Vec2){ 300.0f, FLOOR_Y_ }, FACING_LEFT, 0));
    Projectile *ball = &g.projectiles.items[0];
    ball->state = PROJECTILE_FLYING;
    ball->kind = PROJECTILE_SNOWBALL;
    ball->body.pos = g.clocktower.beetles.items[0].body.pos;
    ball->body.size = (Vec2){ 6.0f, 6.0f };
    ball->body.vel.x = 100.0f;
    game_strike_clocktower_with_projectiles(&g);
    CHECK(ball->state != PROJECTILE_FLYING);
}

static void test_the_fans_wind_holds_a_log_back(void)
{
    fresh();
    g.hotsprings.present = true;
    g.hotsprings.gust = (FanGust){ .active = true, .pos = { 200.0f, 100.0f }, .dir = 1, .age = 0.1f };
    Mover *log = &g.hotsprings.movers.items[0];
    *log = (Mover){ .active = true, .kind = MOVER_CATWALK, .pos = { 216.0f, 104.0f }, .width = 32.0f, .period = 4.0f, .delta = { -1.0f, 0.0f } };
    game_update_fan(&g);
    CHECK(log->phase > 3.9f && log->phase < 4.0f);      /* it ran against the wind: put back, round the end of its beat */
}

static void test_the_watch_holds_the_halls_lights(void)
{
    fresh();
    g.halls.present = true;
    g.clocktower.stop_left = 2.0f;
    g.clocktower.pulse_wide = true;
    g.clocktower.pulse_at = (Vec2){ 200.0f, 80.0f };
    g.halls.beam_count = 1;
    g.halls.beams[0] = (HallsBeam){ .x = 200.0f, .y = 80.0f, .length = 32, .pulsing = true, .phase = 0.5f };
    game_update_halls_beams(&g);
    CHECK_NEAR(g.halls.beams[0].phase, 0.5f - TICK_DT, 0.001f);       /* the clock runs on: the beam's own place in it does not */
    g.halls.sweep_count = 1;
    g.halls.sweeps[0] = (HallsSweep){ .prop = 0, .phase = 0.5f };
    g.halls.props.items[0] = (HallsProp){ .active = true, .x = 200.0f, .y = 80.0f };
    game_update_halls_chandeliers(&g);
    CHECK_NEAR(g.halls.sweeps[0].phase, 0.5f, 0.001f);
}

static void test_the_walrus_breaks_the_thin_ice_under_its_slam(void)
{
    fresh();
    g.falls.present = true;
    for (int col = 16; col < 26; col++) {
        tilemap_set(&g.map, col, FLOOR_ROW, TILE_THIN_ICE);
    }
    g.thin_ice.count = 1;
    g.thin_ice.items[0] = (ThinPatch){ .col = 16, .cols = 10 };
    CHECK(walruses_add(&g.falls.walruses, (Vec2){ 21.0f * TILE_SIZE, FLOOR_Y_ }, FACING_LEFT, 1u));
    g.falls.walruses.items[0].state = WALRUS_REARING;
    g.falls.walruses.items[0].timer = WALRUS_REAR_TIME;
    g.player.body.pos.x = 900.0f;
    game_update_walruses(&g);
    CHECK(tilemap_get(&g.map, 20, FLOOR_ROW) != TILE_THIN_ICE);
}

void test_gap_rules(void)
{
    test_what_he_walks_into_bumps_him();
    test_the_watch_holds_a_crowd_a_shot_and_the_cracking_ice();
    test_a_jump_lets_go_of_the_rope_flying();
    test_another_item_in_his_hand_lets_go_of_the_rope();
    test_a_thrown_cane_takes_a_frost_wall_with_it();
    test_a_snowball_is_spent_on_a_cog_beetle();
    test_the_fans_wind_holds_a_log_back();
    test_the_watch_holds_the_halls_lights();
    test_the_walrus_breaks_the_thin_ice_under_its_slam();
    tilemap_free(&g.map);
}
