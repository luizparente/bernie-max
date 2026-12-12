/*
 * test_cannon.c - The Peppermint Pop Cannon: its gift box at the end of the village underpass, the disc (ricochets once, chains through everything,
 * burns nothing) and the charged swirl (shatters candy blocks), a tap against a held and released fire, no ammo, swapping it with the lantern, carrying it
 * and losing it in the syrup, and what is seen and heard of it.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/fire_lantern.h"
#include "items/fireball.h"
#include "npc/grunt.h"
#include "player/player_hands.h"
#include "player/player_lantern.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_fall.h"
#include "world/game_grunts.h"
#include "world/level_builder.h"
#include "world/levelgen.h"
#include "world/spring.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define GROUND_ROW (SCREEN_H / TILE_SIZE - 2)

/* ---- The gift box ----------------------------------------------------------------------------------- */

static void test_every_village_has_its_cannon_up_on_a_ledge_over_a_spring(void)
{
    for (int d = 0; d < 3; d++) {
        const LevelParams params = level_params_for_theme(LEVEL_THEME_VILLAGE, (float)d * 0.5f);
        for (uint32_t seed = 1; seed <= 12; seed++) {
            Level level;
            CHECK(level_generate(&level, &params, seed * 13u));
            const FireLanternPickup *box = &level.lantern;
            CHECK(box->active && box->cannon);
            const int col = (int)(box->base.x / (float)TILE_SIZE);
            const int row = (int)(box->base.y / (float)TILE_SIZE);
            /* On a waffle ledge, in the open (standing on the ledge's top), not on the street... */
            CHECK(tilemap_get(&level.map, col, row) == TILE_SHELF && tilemap_get(&level.map, col, row - 1) == TILE_EMPTY);
            /* ...over a spring that throws him up to it. */
            bool over_spring = false;
            for (int i = 0; i < MAX_SPRINGS; i++) {
                const Spring *spring = &level.springs.items[i];
                over_spring = over_spring || (spring->active && abs((int)(spring->feet.x / (float)TILE_SIZE) - col) <= SKY_PLATFORM_HALF_COLS &&
                                              (int)(spring->feet.y / (float)TILE_SIZE) == row + SKY_PLATFORM_ROWS_UP);
            }
            CHECK(over_spring);
            level_free(&level);
        }
    }
    Level cave;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_CAVE, 0.5f);
    CHECK(level_generate(&cave, &params, 3u) && cave.lantern.active && !cave.lantern.cannon);       /* the cave's is the flame lantern */
    level_free(&cave);
}

/* ---- The disc and the swirl ------------------------------------------------------------------------- */

static TileMap flat_room(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, 14));
    for (int col = 0; col < map.cols; col++) {
        tilemap_set(&map, col, GROUND_ROW, TILE_GROUND);
        tilemap_set(&map, col, GROUND_ROW + 1, TILE_GROUND);
    }
    return map;
}

static void run(Fireball *ball, TileMap *map, DebrisPool *debris, int ticks)
{
    for (int i = 0; i < ticks && fireball_present(ball); i++) {
        fireball_update(ball, map, debris, 0.0f, 960.0f);
    }
}

static void test_the_disc_bounces_off_the_first_wall_only_and_burns_nothing(void)
{
    TileMap map = flat_room();
    DebrisPool debris;
    debris_pool_clear(&debris);
    const float y = (float)((GROUND_ROW - 2) * TILE_SIZE);
    tilemap_set(&map, 12, GROUND_ROW - 2, TILE_PRESENT);             /* a candy block in its way: the disc leaves it be... */
    tilemap_set(&map, 20, GROUND_ROW - 2, TILE_BRICK);
    tilemap_set(&map, 4, GROUND_ROW - 2, TILE_BRICK);                /* ...and a wall behind */
    Fireball ball;
    fireball_clear(&ball);
    CHECK(fireball_launch_kind(&ball, (Vec2){ 100.0f, y }, 1, FIREBALL_DISC));
    CHECK(!fireball_launch_kind(&ball, (Vec2){ 0.0f, 0.0f }, 1, FIREBALL_SWIRL));      /* one at a time, whatever kind */
    CHECK(ball.kind == FIREBALL_DISC && fireball_rect(&ball).w == FIREBALL_SIZE);
    fireball_update(&ball, &map, &debris, 0.0f, 960.0f);                              /* (the launch tick) */
    /* The candy block at column 12 is to its left: it goes the other way first, to the right, to the brick at 20. */
    bool bounced = false;
    for (int i = 0; i < 400 && fireball_present(&ball) && !bounced; i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 960.0f);
        bounced = (ball.events & FIREBALL_EVENT_BOUNCED) != 0;
    }
    CHECK(bounced && ball.dir == -1 && ball.bounces == 1 && ball.state == FIREBALL_FLYING);
    CHECK(!tilemap_rect_is_blocked(&map, fireball_rect(&ball)));                      /* backed out of the wall */
    /* On to the left: the candy block is not burned, but the disc is stopped by it (it is solid), a second wall ends it. */
    bool flared = false;
    for (int i = 0; i < 400 && fireball_present(&ball) && !flared; i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 960.0f);
        CHECK(!(ball.events & FIREBALL_EVENT_BURNED));
        flared = (ball.events & FIREBALL_EVENT_FLARED) != 0;
    }
    CHECK(flared && ball.state == FIREBALL_FLARE && ball.bounces == 1 && tilemap_get(&map, 12, GROUND_ROW - 2) == TILE_PRESENT);
    run(&ball, &map, &debris, 60);
    CHECK(!fireball_present(&ball));
    /* Out in the open it goes on to the edge of the screen like any shot. */
    CHECK(fireball_launch_kind(&ball, (Vec2){ 300.0f, y - 40.0f }, 1, FIREBALL_DISC));
    for (int i = 0; i < 600 && fireball_present(&ball); i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 480.0f);                          /* (the screen ends well before the world does) */
    }
    CHECK(!fireball_present(&ball) && (ball.events & FIREBALL_EVENT_GONE) && ball.bounces == 0);
    tilemap_free(&map);
}

static void test_the_swirl_is_bigger_burns_candy_blocks_and_stops_at_a_wall(void)
{
    TileMap map = flat_room();
    DebrisPool debris;
    debris_pool_clear(&debris);
    const float y = (float)((GROUND_ROW - 2) * TILE_SIZE) + 3.0f;
    tilemap_set(&map, 12, GROUND_ROW - 2, TILE_PRESENT);
    tilemap_set(&map, 30, GROUND_ROW - 2, TILE_BRICK);
    Fireball ball;
    fireball_clear(&ball);
    CHECK(fireball_launch_kind(&ball, (Vec2){ 100.0f, y }, 1, FIREBALL_SWIRL));
    const Rect box = fireball_rect(&ball);
    CHECK(box.w == CANNON_SWIRL_SIZE && box.h == CANNON_SWIRL_SIZE);
    CHECK_NEAR(box.x + box.w / 2.0f, 100.0f + FIREBALL_SIZE / 2.0f, 0.01);            /* it grows round the middle of the shot... */
    CHECK_NEAR(box.y + box.h / 2.0f, y + FIREBALL_SIZE / 2.0f, 0.01);                 /* ...the way the flame's box would sit */
    bool burned = false;
    for (int i = 0; i < 200 && fireball_present(&ball); i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 960.0f);
        burned = burned || (ball.events & FIREBALL_EVENT_BURNED);
    }
    CHECK(burned && tilemap_get(&map, 12, GROUND_ROW - 2) == TILE_EMPTY);             /* the candy block is shattered */
    /* The other way, into a brick: no bounce, it ends. */
    CHECK(fireball_launch_kind(&ball, (Vec2){ 300.0f, y }, 1, FIREBALL_SWIRL));
    bool flared = false;
    for (int i = 0; i < 200 && fireball_present(&ball) && !flared; i++) {
        fireball_update(&ball, &map, &debris, 0.0f, 960.0f);
        flared = (ball.events & FIREBALL_EVENT_FLARED) != 0;
    }
    CHECK(flared && ball.bounces == 0 && !(ball.events & FIREBALL_EVENT_BOUNCED));
    tilemap_free(&map);
}

/* ---- In his hand ------------------------------------------------------------------------------------- */

typedef struct Rig {
    Game game;
    Sfx sfx;
    Fx fx;
    Input input;
    int heard[SOUND_COUNT];
    int events;
} Rig;

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    fx_update(&rig->fx, &rig->game);
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->heard[rig->sfx.events[i].sound]++;
    }
    rig->events |= rig->game.fireball.events;
}

static void rig_ticks(Rig *rig, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        rig_tick(rig, buttons);
    }
}

static void rig_init(Rig *rig)
{
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_test_room(&rig->game, VIEW_W));
    sfx_init(&rig->sfx, 1);
    fx_init(&rig->fx, VIEW_W, 1);
    for (int col = 0; col < rig->game.map.cols; col++) {
        for (int row = 0; row < GROUND_ROW; row++) {
            tilemap_set(&rig->game.map, col, row, TILE_EMPTY);
        }
    }
    rig->game.boomerang_item.active = false;
    rig->game.canes = (CaneField){ 0 };
    rig_ticks(rig, 0, 30);
    CHECK(rig->game.player.on_ground);
    rig->game.player.has_lantern = true;
    rig->game.player.lantern_is_cannon = true;
    rig->game.player.facing = FACING_RIGHT;
}

static void test_a_tap_fires_the_disc_and_a_held_fire_the_swirl_with_no_ammo_ever(void)
{
    Rig rig;
    rig_init(&rig);
    /* A tap: the press only starts the charge, the release fires. */
    rig_ticks(&rig, BUTTON_FIRE, 1);
    CHECK(rig.game.player.cannon_charging && !fireball_present(&rig.game.fireball) && !rig.game.player.lantern_cast);
    rig_ticks(&rig, 0, 1);
    CHECK(!rig.game.player.cannon_charging && rig.game.player.lantern_cast);
    rig_ticks(&rig, 0, (int)(PLAYER_LANTERN_RELEASE / TICK_DT) + 2);
    CHECK(fireball_present(&rig.game.fireball) && rig.game.fireball.kind == FIREBALL_DISC && rig.game.fireball.dir == 1);
    CHECK(rig.heard[SOUND_CANNON_DISC] == 1 && rig.heard[SOUND_FIREBALL_THROW] == 0 && rig.heard[SOUND_CANNON_CHARGED] == 0);
    CHECK(projectile_pool_flying_count(&rig.game.projectiles) == 0 && !rig.game.player.snow_active);
    rig_ticks(&rig, 0, 300);
    CHECK(!fireball_present(&rig.game.fireball));
    /* Held for a full charge: the 'ting' once as it fills, a glow at the muzzle, and the swirl when it is let go. */
    rig_ticks(&rig, BUTTON_FIRE, (int)(CANNON_CHARGE_TIME * (float)TICKS_PER_SECOND) + 6);
    CHECK(rig.game.player.cannon_charging && rig.game.player.cannon_charge >= CANNON_CHARGE_TIME && rig.heard[SOUND_CANNON_CHARGED] == 1);
    CHECK(!fireball_present(&rig.game.fireball));                       /* it waits for the release */
    rig_ticks(&rig, 0, (int)(PLAYER_LANTERN_RELEASE / TICK_DT) + 4);
    CHECK(fireball_present(&rig.game.fireball) && rig.game.fireball.kind == FIREBALL_SWIRL && rig.heard[SOUND_CANNON_SWIRL] == 1);
    CHECK(rig.game.player.cannon_charge == 0.0f && !rig.game.player.cannon_charging);
    rig_ticks(&rig, 0, 300);
    /* Just short of a full charge is still the disc. */
    rig_ticks(&rig, BUTTON_FIRE, (int)(CANNON_CHARGE_TIME * (float)TICKS_PER_SECOND) - 8);
    rig_ticks(&rig, 0, (int)(PLAYER_LANTERN_RELEASE / TICK_DT) + 4);
    CHECK(fireball_present(&rig.game.fireball) && rig.game.fireball.kind == FIREBALL_DISC);
    rig_ticks(&rig, 0, 300);
    /* No ammo: a dozen shots in a row all leave. */
    int shots = 0;
    for (int i = 0; i < 12; i++) {
        rig_ticks(&rig, BUTTON_FIRE, 1);
        rig_ticks(&rig, 0, (int)(PLAYER_LANTERN_RELEASE / TICK_DT) + 3);
        shots += fireball_present(&rig.game.fireball) ? 1 : 0;
        rig_ticks(&rig, 0, 300);
    }
    CHECK(shots == 12 && rig.game.player.has_lantern && rig.game.player.lantern_is_cannon);
    CHECK(rig.fx.last_syrup_falls == 0 && rig.events != 0);
    game_free(&rig.game);
}

static void test_a_shot_that_cannot_leave_and_a_charge_that_is_stopped_do_nothing(void)
{
    Rig rig;
    rig_init(&rig);
    /* A disc already in the air: the press starts nothing. */
    CHECK(fireball_launch_kind(&rig.game.fireball, (Vec2){ 300.0f, 20.0f }, 1, FIREBALL_DISC));
    rig_ticks(&rig, BUTTON_FIRE, 2);
    CHECK(!rig.game.player.cannon_charging);
    fireball_clear(&rig.game.fireball);
    rig_ticks(&rig, 0, 2);
    /* One appears while he charges: at the release he fires nothing. */
    rig_ticks(&rig, BUTTON_FIRE, 4);
    CHECK(rig.game.player.cannon_charging);
    CHECK(fireball_launch_kind(&rig.game.fireball, (Vec2){ 300.0f, 20.0f }, 1, FIREBALL_DISC));
    rig_ticks(&rig, 0, 3);
    CHECK(!rig.game.player.lantern_cast && !rig.game.player.cannon_charging && rig.game.player.cannon_charge == 0.0f);
    fireball_clear(&rig.game.fireball);
    /* Knocked while charging: the charge is lost. */
    rig_ticks(&rig, BUTTON_FIRE, 5);
    CHECK(rig.game.player.cannon_charging);
    CHECK(player_bump(&rig.game.player, -1));
    rig_ticks(&rig, BUTTON_FIRE, 2);
    CHECK(!rig.game.player.cannon_charging && rig.game.player.cannon_charge == 0.0f);
    rig_ticks(&rig, 0, 30);
    CHECK(!fireball_present(&rig.game.fireball) && rig.game.player.cannon_charge == 0.0f);
    /* A press while reeling does not even start one. */
    rig.game.player.invulnerable_timer = 0.0f;
    CHECK(player_bump(&rig.game.player, 1));
    rig_ticks(&rig, BUTTON_FIRE, 2);
    CHECK(!rig.game.player.cannon_charging);
    rig_ticks(&rig, 0, 60);
    /* Putting the cannon away (no hand) ends a charge. */
    rig_ticks(&rig, BUTTON_FIRE, 6);
    CHECK(rig.game.player.cannon_charging);
    rig.game.player.has_lantern = false;
    rig_ticks(&rig, BUTTON_FIRE, 2);
    CHECK(!rig.game.player.cannon_charging && rig.game.player.cannon_charge == 0.0f);
    game_free(&rig.game);
}

static void test_the_lantern_still_fires_a_flame_at_once_on_a_press(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.lantern_is_cannon = false;
    rig_ticks(&rig, BUTTON_FIRE, 1);
    CHECK(rig.game.player.lantern_cast && !rig.game.player.cannon_charging);
    rig_ticks(&rig, 0, (int)(PLAYER_LANTERN_RELEASE / TICK_DT) + 2);
    CHECK(fireball_present(&rig.game.fireball) && rig.game.fireball.kind == FIREBALL_FLAME && rig.heard[SOUND_FIREBALL_THROW] == 1);
    game_free(&rig.game);
}

/* ---- Pickup, swap, carry, fall ------------------------------------------------------------------------- */

static void test_ducking_over_the_box_takes_the_cannon_and_it_swaps_with_the_lantern(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.player.has_lantern = false;
    rig.game.player.lantern_is_cannon = false;
    const float x = rig.game.player.body.pos.x + rig.game.player.body.size.x / 2.0f;
    const float floor_y = (float)(GROUND_ROW * TILE_SIZE);
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ x, floor_y });
    rig.game.lantern_item.cannon = true;
    rig_ticks(&rig, 0, 3);                                              /* (the box is seen standing first) */
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_lantern && rig.game.player.lantern_is_cannon && !rig.game.lantern_item.active);
    CHECK(rig.heard[SOUND_CANNON_PICKUP] == 1 && rig.heard[SOUND_LANTERN_PICKUP] == 0);
    Carry carry = carry_of(&rig.game);
    CHECK(carry.has_lantern && carry.lantern_is_cannon);
    /* With the cannon in hand, over a fire lantern: swap; then back. */
    rig.game.player.pickup_lock = false;
    rig_ticks(&rig, 0, 3);
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ x, floor_y });
    rig.game.lantern_item.cannon = false;
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.has_lantern && !rig.game.player.lantern_is_cannon && rig.game.lantern_item.active && rig.game.lantern_item.cannon);
    rig_ticks(&rig, 0, 3);
    rig_ticks(&rig, BUTTON_DOWN, 6);
    CHECK(rig.game.player.lantern_is_cannon && rig.game.lantern_item.active && !rig.game.lantern_item.cannon);
    game_free(&rig.game);
}

static void test_the_cannon_goes_with_him_to_the_next_level_and_stands_again_where_he_fell(void)
{
    Rig rig;
    rig_init(&rig);
    /* Carried into a level whose own pickup is the same kind: his is the one. Another kind lies on, to swap. */
    Carry carry = { .money = 7, .has_lantern = true, .lantern_is_cannon = true };
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ 200.0f, (float)(GROUND_ROW * TILE_SIZE) });
    rig.game.player.has_lantern = false;
    rig.game.player.lantern_is_cannon = false;
    rig.game.lantern_item.cannon = true;
    carry_apply(&rig.game, &carry);
    CHECK(rig.game.player.has_lantern && rig.game.player.lantern_is_cannon && !rig.game.lantern_item.active && rig.game.money == 7);
    rig.game.player.has_lantern = false;
    rig.game.player.lantern_is_cannon = false;
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ 200.0f, (float)(GROUND_ROW * TILE_SIZE) });
    rig.game.lantern_item.cannon = false;
    carry_apply(&rig.game, &carry);
    CHECK(rig.game.player.lantern_is_cannon && rig.game.lantern_item.active);
    carry.lantern_is_cannon = false;
    rig.game.player.lantern_is_cannon = true;
    carry_apply(&rig.game, &carry);
    CHECK(rig.game.player.has_lantern && !rig.game.player.lantern_is_cannon && !rig.game.lantern_item.active);
    /* A fall puts back the kind he held, charge and all let go. */
    rig.game.player.lantern_is_cannon = true;
    rig.game.player.cannon_charging = true;
    rig.game.player.cannon_charge = 0.5f;
    rig.game.lantern_item.cannon = false;
    game_begin_fall(&rig.game);
    CHECK(rig.game.lantern_item.active && rig.game.lantern_item.cannon);
    CHECK(!rig.game.player.has_lantern && !rig.game.player.lantern_is_cannon && !rig.game.player.cannon_charging && rig.game.player.cannon_charge == 0.0f);
    game_free(&rig.game);
}

/* ---- What it does to creatures; what is seen and heard ------------------------------------------------------ */

static void test_a_disc_chains_through_every_creature_in_its_line_and_pops(void)
{
    Game game;
    StageList list = stage_list();
    CHECK(game_init_stage(&game, VIEW_W, stage_at(&list, stage_find(&list, "gingerbread-village")), 11u));
    grunts_clear(&game.grunts);
    snipers_clear(&game.snipers);
    crushers_clear(&game.crushers);
    const float floor_y = 12.0f * (float)TILE_SIZE;
    for (int i = 0; i < 3; i++) {
        CHECK(grunts_add(&game.grunts, (Vec2){ game.player.body.pos.x + 60.0f + (float)i * 24.0f, floor_y }, FACING_RIGHT, 2u + (uint32_t)i));
        game.grunts.items[i].body.pos.y = floor_y - game.grunts.items[i].body.size.y;
    }
    CHECK(fireball_launch_kind(&game.fireball, (Vec2){ game.player.body.pos.x + 20.0f, floor_y - 9.0f }, 1, FIREBALL_DISC));
    Fx fx;
    Sfx sfx;
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    int pops = 0;
    for (int t = 0; t < 90 && fireball_present(&game.fireball); t++) {
        game_update(&game, &(Input){ 0 });
        sfx_update(&sfx, &game);
        fx_update(&fx, &game);
        for (int i = 0; i < sfx.count; i++) {
            pops += sfx.events[i].sound == SOUND_CANNON_POP ? 1 : 0;
        }
    }
    int flung = 0;
    for (int i = 0; i < 3; i++) {
        flung += game.grunts.items[i].state == GRUNT_FLUNG ? 1 : 0;
    }
    CHECK(flung == 3 && pops >= 1);                                     /* all three, one after the other, the disc flying on */
    game_free(&game);
}

static void test_the_cannons_shots_have_their_own_sparkle_and_bounce_sound(void)
{
    Rig rig;
    rig_init(&rig);
    rig.game.fireball = (Fireball){ .state = FIREBALL_FLYING, .dir = 1, .pos = { 100.0f, 100.0f }, .events = FIREBALL_EVENT_BOUNCED, .kind = FIREBALL_DISC };
    rig.sfx.count = 0;
    memset(rig.fx.particles, 0, sizeof rig.fx.particles);
    sfx_update(&rig.sfx, &rig.game);
    fx_update(&rig.fx, &rig.game);
    int heard = 0;
    for (int i = 0; i < rig.sfx.count; i++) {
        heard += rig.sfx.events[i].sound == SOUND_CANNON_BOUNCE ? 1 : 0;
    }
    int live = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        live += rig.fx.particles[i].active;
    }
    CHECK(heard == 1 && live > 6);
    rig.game.fireball.events = FIREBALL_EVENT_FLARED;
    rig.game.fireball.kind = FIREBALL_SWIRL;
    rig.sfx.count = 0;
    sfx_update(&rig.sfx, &rig.game);
    CHECK(rig.sfx.count >= 1 && rig.sfx.events[0].sound == SOUND_CANNON_POP);
    game_free(&rig.game);
}

void test_cannon(void)
{
    test_every_village_has_its_cannon_up_on_a_ledge_over_a_spring();
    test_the_disc_bounces_off_the_first_wall_only_and_burns_nothing();
    test_the_swirl_is_bigger_burns_candy_blocks_and_stops_at_a_wall();
    test_a_tap_fires_the_disc_and_a_held_fire_the_swirl_with_no_ammo_ever();
    test_a_shot_that_cannot_leave_and_a_charge_that_is_stopped_do_nothing();
    test_the_lantern_still_fires_a_flame_at_once_on_a_press();
    test_ducking_over_the_box_takes_the_cannon_and_it_swaps_with_the_lantern();
    test_the_cannon_goes_with_him_to_the_next_level_and_stands_again_where_he_fell();
    test_a_disc_chains_through_every_creature_in_its_line_and_pops();
    test_the_cannons_shots_have_their_own_sparkle_and_bounce_sound();
}
