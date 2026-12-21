/*
 * test_fort_creatures.c - The Snow Fort's three creatures (npc/snowling.h, kite_scout.h, ice_knight.h) and the Holly Shield (player/player_shield.h, game_shield.h): each creature's states,
 * events and poses on their own, in the running game (blows, shoves, the sword, sounds), and the shield's raise, dash, glance and smash, its pickup, its carry and its respawn.
 */
#include <math.h>
#include <string.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/fire_lantern.h"
#include "player/player_hands.h"
#include "player/player_shield.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_fall.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define SHIFT ((uint32_t)(BUTTON_FIRE | BUTTON_SNOW))   /* Shift: snow and fire at once; it raises the Holly Shield (Ctrl and Alt are fire and punch: they punch) */
#define FLOOR_ROW (SCREEN_H / TILE_SIZE - 2)
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))

typedef struct Rig {
    Game game;
    Sfx sfx;
    Input input;
    int heard[SOUND_COUNT];
} Rig;

static void rig_tick(Rig *rig, uint32_t buttons)
{
    input_update(&rig->input, buttons);
    game_update(&rig->game, &rig->input);
    sfx_update(&rig->sfx, &rig->game);
    for (int i = 0; i < rig->sfx.count; i++) {
        rig->heard[rig->sfx.events[i].sound]++;
    }
}

static void rig_ticks(Rig *rig, uint32_t buttons, int count)
{
    for (int i = 0; i < count; i++) {
        rig_tick(rig, buttons);
    }
}

static void rig_init(Rig *rig)
{
    static StageList list;
    list = stage_list();
    memset(rig, 0, sizeof *rig);
    CHECK(game_init_stage(&rig->game, VIEW_W, stage_at(&list, stage_find(&list, "snow-fort")), 21u));
    Game *game = &rig->game;
    sfx_init(&rig->sfx, 1);
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= FLOOR_ROW ? TILE_GROUND : TILE_EMPTY);
        }
    }
    snowlings_clear(&game->fort.snowlings);
    kite_scouts_clear(&game->fort.kites);
    ice_knights_clear(&game->fort.knights);
    icicles_clear(&game->fort.icicles);
    catapults_clear(&game->fort.catapults);
    drawbridges_clear(&game->fort.bridges);
    portcullises_clear(&game->fort.gates);
    movers_clear(&game->workshop.movers);
    spikes_clear(&game->spikes);
    game->lantern_item.active = false;
    game->boomerang_item.active = false;
    game->claire.present = false;
    player_init(&game->player, (Vec2){ 400.0f, FLOOR_Y });
    game->camera.x = 200.0f;
    rig_ticks(rig, 0, 30);
    game->player.facing = FACING_RIGHT;
}

static Rect person_at(float x)
{
    return (Rect){ x, FLOOR_Y - 22.0f, 12.0f, 22.0f };
}

/* ---- The Bucket-Helm Snowling ---------------------------------------------------- */

static TileMap flat_map(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 120, 14));
    for (int c = 0; c < 120; c++) {
        tilemap_set(&map, c, 12, TILE_GROUND);
        tilemap_set(&map, c, 13, TILE_GROUND);
    }
    return map;
}

static void test_a_snowling_patrols_clanks_pauses_turns_and_jabs_when_he_is_close_ahead(void)
{
    TileMap map = flat_map();
    SnowlingField field;
    snowlings_clear(&field);
    CHECK(snowlings_add(&field, (Vec2){ 60.0f * TILE_SIZE, 12.0f * TILE_SIZE }, FACING_RIGHT, 7u));
    Snowling *s = &field.items[0];
    const Rect far = person_at(10.0f);
    float lo = s->home_x;
    float hi = s->home_x;
    int steps = 0;
    bool paused = false;
    bool turned = false;
    for (int i = 0; i < 1200; i++) {
        const int facing = s->facing;
        snowlings_update(&field, &map, far);
        const float x = s->body.pos.x + s->body.size.x / 2.0f;
        lo = fminf(lo, x);
        hi = fmaxf(hi, x);
        steps += (s->events & SNOWLING_EVENT_STEP) ? 1 : 0;
        paused = paused || s->state == SNOWLING_PAUSED;
        turned = turned || s->facing != facing;
    }
    CHECK(steps >= 10 && paused && turned);
    CHECK(hi - lo <= 2.0f * (float)SNOWLING_PATROL_PX + 12.0f && hi - lo > (float)SNOWLING_PATROL_PX);       /* it keeps to its beat */
    CHECK(snowlings_touching(&field, (Rect){ 0, 0, 4, 4 }) == -1);
    /* He stands close ahead and level: the spoon is drawn back (a telegraph), thrust, then it must wait. */
    s->state = SNOWLING_MARCHING;
    s->cooldown = 0.0f;
    const float cx = s->body.pos.x + s->body.size.x / 2.0f;
    const Rect ahead = { cx + (float)s->facing * 20.0f - 6.0f, 12.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f };
    snowlings_update(&field, &map, ahead);
    CHECK(s->state == SNOWLING_WINDUP && (s->events & SNOWLING_EVENT_WINDUP));
    SnowlingPose pose = snowling_pose(s);
    CHECK(pose.jab >= 0.0f && pose.jab <= 1.0f && pose.thrust == 0.0f);
    bool thrust = false;
    for (int i = 0; i < 60 && s->state != SNOWLING_MARCHING; i++) {
        snowlings_update(&field, &map, ahead);
        thrust = thrust || (s->events & SNOWLING_EVENT_THRUST);
        if (s->state == SNOWLING_THRUST) {
            pose = snowling_pose(s);
            CHECK(pose.thrust >= 0.0f && pose.thrust <= 1.0f);
        }
    }
    CHECK(thrust && s->cooldown > 0.0f);
    snowlings_update(&field, &map, ahead);
    CHECK(s->state != SNOWLING_WINDUP);                                         /* the cooldown: no second jab at once */
    CHECK(snowlings_touching(&field, snowling_hurt_rect(s)) == 0);
    tilemap_free(&map);
}

static void test_a_snowling_is_flung_when_struck_and_frozen_by_the_sword(void)
{
    TileMap map = flat_map();
    SnowlingField field;
    snowlings_clear(&field);
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        CHECK(snowlings_add(&field, (Vec2){ (float)(10 + i) * TILE_SIZE, 12.0f * TILE_SIZE }, i % 2 ? FACING_LEFT : FACING_RIGHT, (uint32_t)i));
    }
    CHECK(!snowlings_add(&field, (Vec2){ 5.0f, 5.0f }, FACING_LEFT, 1u));
    CHECK(snowlings_count(&field) == MAX_SNOWLINGS);
    snowlings_clear(&field);
    CHECK(snowlings_add(&field, (Vec2){ 60.0f * TILE_SIZE, 12.0f * TILE_SIZE }, FACING_LEFT, 7u));
    Snowling *s = &field.items[0];
    const Rect on = snowling_rect(s);
    CHECK(snowlings_freeze(&field, on) == 1 && (s->events & SNOWLING_EVENT_FROZEN) && s->frozen > 0.0f);
    const float x = s->body.pos.x;
    for (int i = 0; i < 30; i++) {
        snowlings_update(&field, &map, person_at(10.0f));
    }
    CHECK(s->body.pos.x == x);                                                  /* nothing moves in the ice */
    CHECK(snowlings_touching(&field, on) == -1);                                /* and it does not hurt */
    CHECK(snowling_pose(s).frozen > 0.0f);
    bool thawed = false;
    for (int i = 0; i < 400 && s->frozen > 0.0f; i++) {
        snowlings_update(&field, &map, person_at(10.0f));
        thawed = thawed || (s->events & SNOWLING_EVENT_THAWED);
    }
    CHECK(thawed || s->frozen == 0.0f);
    CHECK(snowlings_strike(&field, (Rect){ 0, 0, 2, 2 }, 1) == 0);
    CHECK(snowlings_strike(&field, on, 1) == 1 && s->state == SNOWLING_FLUNG && (s->events & SNOWLING_EVENT_STRUCK));
    CHECK(snowlings_strike(&field, on, 1) == 0 && snowlings_freeze(&field, on) == 0);        /* a flung one is past hitting */
    CHECK(snowlings_touching(&field, on) == -1);
    for (int i = 0; i < 600 && s->active; i++) {
        snowlings_update(&field, &map, person_at(10.0f));
    }
    CHECK(!s->active);                                                          /* gone only once it is out of the screen */
    tilemap_free(&map);
}

static void test_snowlings_are_placed_apart_on_flat_floor_and_thicken_along_the_level(void)
{
    TileMap map = flat_map();
    SnowlingField field;
    const int n = snowlings_place(&field, &map, 5u, 10, 110, 100);
    CHECK(n >= 3 && n == snowlings_count(&field));
    float last = -1000.0f;
    for (int i = 0; i < MAX_SNOWLINGS; i++) {
        if (field.items[i].active) {
            CHECK(field.items[i].body.pos.x - last >= (float)(SNOWLING_GAP_MIN_COLS / 2 * TILE_SIZE));
            last = field.items[i].body.pos.x;
        }
    }
    SnowlingField sparse;
    CHECK(snowlings_place(&sparse, &map, 5u, 10, 110, 200) < n);                 /* a bigger gap, fewer of them */
    tilemap_free(&map);
}

static void test_a_snowling_in_the_game_shoves_him_and_clanks_and_dies_to_a_punch(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(snowlings_add(&game->fort.snowlings, (Vec2){ game->player.body.pos.x + 30.0f, FLOOR_Y }, FACING_LEFT, 3u));
    game->camera.x = 300.0f;
    rig_ticks(&rig, 0, 90);
    CHECK(rig.heard[SOUND_SNOWLING_WINDUP] >= 1 && rig.heard[SOUND_SNOWLING_JAB] >= 1);
    rig_ticks(&rig, 0, 100);
    CHECK(rig.heard[SOUND_SNOWLING_CLANK] >= 1);
    Snowling *s = &game->fort.snowlings.items[0];
    s->state = SNOWLING_MARCHING;
    s->body.pos.x = game->player.body.pos.x + 18.0f;
    s->facing = FACING_LEFT;
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 8);
    CHECK(s->state == SNOWLING_FLUNG && rig.heard[SOUND_SNOWLING_HIT] >= 1);
    game_free(game);
}

/* The user, 2026-12-20: "you again forgot to make snowballs hurt enemies". A thrown snowball strikes every creature of the fort like any other blow: the ball bursts on it, a snowling and a scout are flung, a knight takes it as one of its two blows. */
static void test_a_thrown_snowball_hurts_every_creature_of_the_fort(void)
{
    for (int kind = 0; kind < 3; kind++) {
        Rig rig;
        rig_init(&rig);
        Game *game = &rig.game;
        const float x = game->player.body.pos.x;
        game->camera.x = x - 200.0f;
        const Vec2 feet = { x + 70.0f, FLOOR_Y };
        if (kind == 0) {
            CHECK(snowlings_add(&game->fort.snowlings, feet, FACING_LEFT, 3u));
        } else if (kind == 1) {
            CHECK(kite_scouts_add(&game->fort.kites, feet.x, game->player.body.pos.y + 6.0f + KITE_ALTITUDE_PX + KITE_HEIGHT / 2.0f, 5u));   /* flying at the height of a ball thrown from his hand */
        } else {
            CHECK(ice_knights_add(&game->fort.knights, feet, FACING_LEFT));
        }
        game->player.facing = FACING_RIGHT;
        const float ball_y = kind == 1 ? game->fort.kites.items[0].body.pos.y + KITE_HEIGHT / 2.0f : game->player.body.pos.y + 6.0f;
        CHECK(projectile_spawn(&game->projectiles, &game->map, &game->debris, (Vec2){ x + 20.0f, ball_y }, FACING_RIGHT));
        for (int i = 0; i < 90; i++) {
            rig_tick(&rig, 0);
        }
        CHECK(projectile_pool_flying_count(&game->projectiles) == 0);              /* it burst on the creature (or at least is gone) */
        if (kind == 0) {
            CHECK(game->fort.snowlings.items[0].state == SNOWLING_FLUNG);
        } else if (kind == 1) {
            CHECK(game->fort.kites.items[0].state == KITE_FLUNG);
        } else {
            CHECK(game->fort.knights.items[0].hits_left == 1);                      /* the first of its two blows */
        }
        game_free(game);
    }
}

/* ---- The Kite Scout -------------------------------------------------------------- */

static void test_a_kite_scout_sweeps_rocks_and_drops_a_bomb_that_bursts_on_the_floor(void)
{
    TileMap map = flat_map();
    KiteScoutField field;
    kite_scouts_clear(&field);
    CHECK(kite_scouts_add(&field, 60.0f * TILE_SIZE, 12.0f * TILE_SIZE, 9u));
    KiteScout *k = &field.items[0];
    const Rect under = { 60.0f * TILE_SIZE, 12.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f };
    bool rocked = false;
    bool dropped = false;
    for (int i = 0; i < 900 && !dropped; i++) {
        kite_scouts_update(&field, &map, under);
        if (k->events & KITE_EVENT_ROCK) {
            rocked = true;
            CHECK(k->state == KITE_ROCKING);
            CHECK(fabsf(kite_pose(k).rock) <= 1.0f);
        }
        dropped = dropped || (k->events & KITE_EVENT_DROP);
    }
    CHECK(rocked && dropped);
    KiteBomb *bomb = &field.bombs[0];
    CHECK(bomb->active && !bomb->burst);
    bool burst = false;
    for (int i = 0; i < 200 && !burst; i++) {
        kite_scouts_update(&field, &map, (Rect){ 0, 0, 1, 1 });
        burst = bomb->events & KITE_BOMB_EVENT_BURST;
    }
    CHECK(burst && bomb->burst);
    for (int i = 0; i < 40; i++) {
        kite_scouts_update(&field, &map, (Rect){ 0, 0, 1, 1 });
    }
    CHECK(!bomb->active);                                                       /* the puff is over */
    float lo = 1e9f;                                                            /* with him far away it only sweeps, and the cloth snaps at each end */
    float hi = -1e9f;
    int flaps = 0;
    for (int i = 0; i < 1500; i++) {
        kite_scouts_update(&field, &map, person_at(10.0f));
        lo = fminf(lo, k->body.pos.x);
        hi = fmaxf(hi, k->body.pos.x);
        flaps += (k->events & KITE_EVENT_FLAP) ? 1 : 0;
    }
    CHECK(hi - lo > KITE_SWEEP_PX && flaps >= 2);                               /* it swept to and fro */
    tilemap_free(&map);
}

static void test_a_kite_bomb_bursts_on_him_and_a_scout_is_struck_frozen_and_flung(void)
{
    TileMap map = flat_map();
    KiteScoutField field;
    kite_scouts_clear(&field);
    CHECK(kite_scouts_add(&field, 60.0f * TILE_SIZE, 12.0f * TILE_SIZE, 9u));
    KiteScout *k = &field.items[0];
    field.bombs[0] = (KiteBomb){ .active = true, .pos = { 100.0f, 100.0f } };
    CHECK(kite_bombs_touching(&field, (Rect){ 0, 0, 5, 5 }) == -1);
    CHECK(kite_bombs_touching(&field, (Rect){ 98.0f, 98.0f, 12.0f, 22.0f }) == 0 && field.bombs[0].burst);
    CHECK(kite_bombs_touching(&field, (Rect){ 98.0f, 98.0f, 12.0f, 22.0f }) == -1);                   /* a burst one is only a puff */
    for (int i = 0; i < MAX_KITE_BOMBS; i++) {
        field.bombs[i] = (KiteBomb){ .active = true, .pos = { 5.0f, 5.0f } };
    }
    k->drop_in = 0.0f;
    k->state = KITE_ROCKING;
    k->timer = KITE_ROCK_TIME;
    kite_scouts_update(&field, &map, person_at(10.0f));                          /* every bomb is out: the drop finds none free and still goes on */
    CHECK(k->state == KITE_GLIDING);
    const Rect on = kite_scout_rect(k);
    CHECK(kite_scouts_touching(&field, on) == 0);
    CHECK(kite_scouts_freeze(&field, on) == 1 && (k->events & KITE_EVENT_FROZEN));
    CHECK(kite_scouts_touching(&field, on) == -1 && kite_pose(k).frozen > 0.0f);
    const float x = k->body.pos.x;
    kite_scouts_update(&field, &map, person_at(10.0f));
    CHECK(k->body.pos.x == x);
    k->frozen = 0.01f;
    bool thawed = false;
    for (int i = 0; i < 10; i++) {
        kite_scouts_update(&field, &map, person_at(10.0f));
        thawed = thawed || (k->events & KITE_EVENT_THAWED);
    }
    CHECK(thawed);
    CHECK(kite_scouts_strike(&field, (Rect){ 0, 0, 2, 2 }, -1) == 0);
    CHECK(kite_scouts_strike(&field, kite_scout_rect(k), -1) == 1 && k->state == KITE_FLUNG && (k->events & KITE_EVENT_STRUCK));
    CHECK(kite_scouts_strike(&field, on, 1) == 0 && kite_scouts_freeze(&field, on) == 0 && kite_scouts_touching(&field, on) == -1);
    for (int i = 0; i < 600 && k->active; i++) {
        kite_scouts_update(&field, &map, person_at(10.0f));
    }
    CHECK(!k->active);
    KiteScoutField placed;
    CHECK(kite_scouts_place(&placed, &map, 4u, 10, 110, 100) >= 2 && kite_scouts_count(&placed) >= 2);
    CHECK(!kite_scouts_add(&placed, 5.0f, 5.0f, 1u) || kite_scouts_count(&placed) <= MAX_KITE_SCOUTS);
    tilemap_free(&map);
}

static void test_a_kite_scout_in_the_game_drops_on_him_and_is_heard(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(kite_scouts_add(&game->fort.kites, game->player.body.pos.x, FLOOR_Y, 5u));
    game->camera.x = 300.0f;
    rig_ticks(&rig, 0, 400);
    CHECK(rig.heard[SOUND_KITE_FLAP] >= 1 && rig.heard[SOUND_KITE_ROCK] >= 1 && rig.heard[SOUND_KITE_DROP] >= 1 && rig.heard[SOUND_KITE_BOMB_BURST] >= 1);
    KiteScout *k = &game->fort.kites.items[0];
    game->fort.kites.bombs[0] = (KiteBomb){ .active = true, .pos = { game->player.body.pos.x, game->player.body.pos.y - 4.0f } };
    rig_tick(&rig, 0);
    CHECK(game->player.stagger_timer > 0.0f || game->player.invulnerable_timer > 0.0f);          /* the bomb bursting on him bumps him */
    k->body.pos = (Vec2){ game->player.body.pos.x, game->player.body.pos.y };
    rig_tick(&rig, 0);
    k->state = KITE_GLIDING;
    k->body.pos = (Vec2){ game->player.body.pos.x + 10.0f, game->player.body.pos.y - 4.0f };
    game->player.stagger_timer = 0.0f;
    game->player.invulnerable_timer = 0.0f;
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 8);
    game_free(game);
}

/* ---- The Ice Knight --------------------------------------------------------------- */

static void test_an_ice_knight_marches_plants_its_feet_charges_pants_and_goes_back_on_guard(void)
{
    TileMap map = flat_map();
    IceKnightField field;
    ice_knights_clear(&field);
    CHECK(ice_knights_add(&field, (Vec2){ 60.0f * TILE_SIZE, 12.0f * TILE_SIZE }, FACING_RIGHT));
    IceKnight *k = &field.items[0];
    const Rect far = person_at(10.0f);
    int steps = 0;
    for (int i = 0; i < 600; i++) {
        ice_knights_update(&field, &map, far);
        steps += (k->events & KNIGHT_EVENT_STEP) ? 1 : 0;
        CHECK(k->state == KNIGHT_GUARD);
    }
    CHECK(steps >= 3);
    const Rect near = { k->body.pos.x + k->body.size.x + 60.0f, 12.0f * TILE_SIZE - 22.0f, 12.0f, 22.0f };
    ice_knights_update(&field, &map, near);
    CHECK(k->state == KNIGHT_WINDUP && (k->events & KNIGHT_EVENT_WINDUP) && k->facing == 1);
    float last_shield = -1.0f;
    for (int i = 0; i < (int)(KNIGHT_WINDUP_TIME * 60.0f) - 2; i++) {
        const float x = k->body.pos.x;
        ice_knights_update(&field, &map, near);
        if (i >= 10) {
            CHECK(k->body.pos.x == x);                                          /* the feet are planted (after the march's last steps die away) */
        }
        const float shield = knight_pose(k).shield;
        CHECK(shield >= last_shield);                                           /* the shield goes down smoothly */
        last_shield = shield;
    }
    bool charged = false;
    for (int i = 0; i < 30 && !charged; i++) {
        ice_knights_update(&field, &map, near);
        charged = k->events & KNIGHT_EVENT_CHARGE;
    }
    CHECK(charged && k->state == KNIGHT_CHARGE);
    const float x0 = k->body.pos.x;
    for (int i = 0; i < 15; i++) {
        ice_knights_update(&field, &map, near);
    }
    CHECK(k->body.pos.x > x0 && k->body.vel.x > (float)KNIGHT_MARCH_SPEED * 2.0f);        /* it rushes much faster than it marches */
    CHECK(knight_pose(k).charge > 0.0f);
    for (int i = 0; i < 120 && k->state == KNIGHT_CHARGE; i++) {
        ice_knights_update(&field, &map, near);
    }
    CHECK(k->state == KNIGHT_RECOVER && knight_pose(k).mist >= 0.0f);
    for (int i = 0; i < 120 && k->state == KNIGHT_RECOVER; i++) {
        ice_knights_update(&field, &map, far);
    }
    CHECK(k->state == KNIGHT_GUARD);
    tilemap_free(&map);
}

static void test_an_ice_knight_stops_at_a_ledge_and_takes_two_blows_and_is_frozen_by_the_sword(void)
{
    TileMap map = flat_map();
    for (int c = 66; c < 120; c++) {                                            /* a drop 6 columns past it */
        tilemap_set(&map, c, 12, TILE_EMPTY);
        tilemap_set(&map, c, 13, TILE_EMPTY);
    }
    IceKnightField field;
    ice_knights_clear(&field);
    CHECK(ice_knights_add(&field, (Vec2){ 62.0f * TILE_SIZE, 12.0f * TILE_SIZE }, FACING_RIGHT));
    IceKnight *k = &field.items[0];
    k->state = KNIGHT_CHARGE;
    k->timer = 0.0f;
    for (int i = 0; i < 120 && k->state == KNIGHT_CHARGE; i++) {
        ice_knights_update(&field, &map, person_at(10.0f));
    }
    CHECK(k->state == KNIGHT_RECOVER && k->body.pos.x < 66.0f * TILE_SIZE);      /* it does not charge off the edge */
    k->state = KNIGHT_GUARD;
    k->facing = FACING_LEFT;
    for (int i = 0; i < 400; i++) {
        ice_knights_update(&field, &map, person_at(10.0f));
        CHECK(k->body.pos.x < 66.0f * TILE_SIZE);                               /* nor march off it */
    }
    const Rect on = ice_knight_rect(k);
    CHECK(ice_knights_strike(&field, (Rect){ 0, 0, 2, 2 }, 1) == 0);
    CHECK(ice_knights_strike(&field, on, 1) == 1 && k->state == KNIGHT_STAGGERED && (k->events & KNIGHT_EVENT_CRACKED) && k->hits_left == KNIGHT_HITS - 1);
    CHECK(knight_pose(k).cracked);
    CHECK(ice_knights_strike(&field, on, 1) == 0 && k->state == KNIGHT_STAGGERED);          /* the same swing does not strike it twice */
    for (int i = 0; i < (int)(KNIGHT_STAGGER_TIME * 60.0f) + 2; i++) {
        ice_knights_update(&field, &map, person_at(10.0f));
        if (i == 5) {
            CHECK(knight_pose(k).stagger > 0.0f);
        }
    }
    CHECK(k->state == KNIGHT_GUARD);
    const Rect at = ice_knight_rect(k);                                         /* (it has marched on a little since) */
    CHECK(ice_knights_freeze(&field, at) == 1 && (k->events & KNIGHT_EVENT_FROZEN));
    CHECK(ice_knights_touching(&field, at) == -1 && knight_pose(k).frozen > 0.0f);
    const float x = k->body.pos.x;
    ice_knights_update(&field, &map, person_at(10.0f));
    CHECK(k->body.pos.x == x);
    CHECK(ice_knights_strike(&field, at, -1) == 1 && k->state == KNIGHT_FLUNG && (k->events & KNIGHT_EVENT_STRUCK) && k->frozen == 0.0f);   /* a blow breaks the ice and the second flings it */
    CHECK(ice_knights_strike(&field, at, -1) == 0 && ice_knights_freeze(&field, at) == 0);
    for (int i = 0; i < 600 && k->active; i++) {
        ice_knights_update(&field, &map, person_at(10.0f));
    }
    CHECK(!k->active);
    k->active = true;
    k->state = KNIGHT_GUARD;
    k->frozen = 0.01f;
    bool thawed = false;
    for (int i = 0; i < 10; i++) {
        ice_knights_update(&field, &map, person_at(10.0f));
        thawed = thawed || (k->events & KNIGHT_EVENT_THAWED);
    }
    CHECK(thawed);
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        field.items[i].active = false;
    }
    for (int i = 0; i < MAX_ICE_KNIGHTS; i++) {
        CHECK(ice_knights_add(&field, (Vec2){ (float)(10 + i) * TILE_SIZE, 12.0f * TILE_SIZE }, FACING_LEFT));
    }
    CHECK(!ice_knights_add(&field, (Vec2){ 5.0f, 5.0f }, FACING_LEFT) && ice_knights_count(&field) == MAX_ICE_KNIGHTS);
    tilemap_free(&map);
    TileMap flat = flat_map();
    IceKnightField placed;
    CHECK(ice_knights_place(&placed, &flat, 4u, 10, 110, 100) >= 1);
    tilemap_free(&flat);
}

static void test_a_knight_in_the_game_charges_into_him_and_is_cracked_then_flung(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    CHECK(ice_knights_add(&game->fort.knights, (Vec2){ game->player.body.pos.x + 100.0f, FLOOR_Y }, FACING_LEFT));
    game->camera.x = 300.0f;
    rig_ticks(&rig, 0, 160);
    CHECK(rig.heard[SOUND_KNIGHT_SCRAPE] >= 1 && rig.heard[SOUND_KNIGHT_CHARGE] >= 1);
    IceKnight *k = &game->fort.knights.items[0];
    k->state = KNIGHT_GUARD;
    k->body.pos.x = game->player.body.pos.x + 18.0f;
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 8);
    CHECK(rig.heard[SOUND_KNIGHT_CRACK] >= 1 && k->state == KNIGHT_STAGGERED);
    rig_ticks(&rig, 0, 80);
    CHECK(rig.heard[SOUND_KNIGHT_STEP] >= 1);
    game_free(game);
}

/* ---- The Holly Shield ------------------------------------------------------------- */

static void give_the_shield(Rig *rig)
{
    rig->game.player.has_lantern = true;
    rig->game.player.lantern_is_shield = true;
}

static void test_the_shield_is_taken_from_its_rack_with_its_own_sound_and_casts_nothing(void)
{
    Rig rig;
    rig_init(&rig);
    Player *p = &rig.game.player;
    fire_lantern_pickup_set(&rig.game.lantern_item, (Vec2){ p->body.pos.x + 14.0f, FLOOR_Y });
    rig.game.lantern_item.shield = true;
    rig_ticks(&rig, BUTTON_RIGHT, 14);
    rig_ticks(&rig, BUTTON_DOWN, 12);
    CHECK(!rig.game.lantern_item.active && p->has_lantern && p->lantern_is_shield && rig.heard[SOUND_SHIELD_PICKUP] >= 1);
    CHECK(!p->lantern_is_bow && !p->lantern_is_torch && !p->lantern_is_cannon);
    rig_ticks(&rig, 0, 20);
    rig_tick(&rig, SHIFT);
    rig_ticks(&rig, SHIFT, 10);
    CHECK(!fireball_present(&rig.game.fireball));                               /* holding fire raises it: no fireball */
    CHECK(p->shield_up && rig.heard[SOUND_SHIELD_RAISE] == 1);
    rig_ticks(&rig, 0, 4);
    CHECK(!p->shield_up);                                                       /* let go: it lowers */
    /* Ducking or climbing keeps it down. */
    rig_ticks(&rig, SHIFT | BUTTON_DOWN, 10);
    CHECK(!p->shield_up);
    game_free(&rig.game);
}

/* The user, 2026-12-20: "the shield should still let Bernie punch. Shift remains the action key for the shield, but Ctrl should still punch." Ctrl and Alt press punch + fire: with the shield in hand they punch
 * (a swing starts, a present in reach breaks) and do not raise it; Shift (snow + fire) raises it and does not punch; X and J punch with it raised. */
static void test_ctrl_and_alt_still_punch_with_the_shield_and_only_shift_raises_it(void)
{
    const uint32_t ctrl = (uint32_t)(BUTTON_PUNCH | BUTTON_FIRE);
    for (int which = 0; which < 4; which++) {
        Rig rig;
        rig_init(&rig);
        give_the_shield(&rig);
        Player *p = &rig.game.player;
        rig_ticks(&rig, 0, 20);
        const uint32_t keys = which == 0 ? ctrl : (which == 1 ? (uint32_t)BUTTON_PUNCH : (which == 2 ? SHIFT : (uint32_t)(SHIFT | BUTTON_PUNCH)));
        float swing = 0.0f;
        bool raised = false;
        rig_tick(&rig, keys);
        for (int i = 0; i < 6; i++) {
            swing = fmaxf(swing, p->punch_timer);
            raised = raised || p->shield_up;
            rig_tick(&rig, keys);
        }
        CHECK(!fireball_present(&rig.game.fireball));                           /* the shield casts nothing, ever */
        if (which == 0 || which == 1) {
            CHECK(swing > 0.0f && !raised);                                     /* Ctrl / Alt / X punch and do not raise it */
        } else if (which == 2) {
            CHECK(swing == 0.0f && raised);                                     /* Shift raises it and does not punch */
        } else {
            CHECK(swing > 0.0f && raised);                                      /* Shift and a punch key: both */
        }
        game_free(&rig.game);
    }
    /* A punch with Ctrl breaks a present in reach, with the shield in hand. */
    Rig rig;
    rig_init(&rig);
    give_the_shield(&rig);
    Player *p = &rig.game.player;
    rig_ticks(&rig, 0, 20);
    const int col = (int)((p->body.pos.x + p->body.size.x + 4.0f) / (float)TILE_SIZE);
    tilemap_set(&rig.game.map, col, FLOOR_ROW - 1, TILE_PRESENT);
    p->facing = FACING_RIGHT;
    for (int i = 0; i < 40 && tilemap_get(&rig.game.map, col, FLOOR_ROW - 1) == TILE_PRESENT; i++) {
        rig_tick(&rig, (uint32_t)(BUTTON_PUNCH | BUTTON_FIRE));
        rig_tick(&rig, 0);
    }
    CHECK(tilemap_get(&rig.game.map, col, FLOOR_ROW - 1) != TILE_PRESENT);
    game_free(&rig.game);
}

static void test_a_fresh_press_forward_with_the_shield_up_is_a_dash_with_a_cooldown_that_flings_what_it_meets(void)
{
    Rig rig;
    rig_init(&rig);
    give_the_shield(&rig);
    Player *p = &rig.game.player;
    const float x0 = p->body.pos.x;
    CHECK(snowlings_add(&rig.game.fort.snowlings, (Vec2){ x0 + 50.0f, FLOOR_Y }, FACING_LEFT, 3u));
    rig_ticks(&rig, SHIFT, 6);
    CHECK(p->shield_up && p->shield_dash == 0.0f);
    rig_tick(&rig, SHIFT | BUTTON_RIGHT);
    CHECK(p->shield_dash > 0.0f && player_shield_dashing(p) && rig.heard[SOUND_SHIELD_DASH] == 1);
    int ticks = 0;
    while (player_shield_dashing(p) && ticks < 60) {
        rig_tick(&rig, SHIFT | BUTTON_RIGHT);
        ticks++;
    }
    CHECK(ticks >= (int)(SHIELD_DASH_TIME * 60.0f) - 2 && ticks <= (int)(SHIELD_DASH_TIME * 60.0f) + 2);
    CHECK(p->body.pos.x - x0 > 30.0f);                                          /* he travelled */
    CHECK(rig.game.fort.snowlings.items[0].state == SNOWLING_FLUNG);            /* the bash is a blow */
    CHECK(p->shield_cooldown > 0.0f);
    const int dashes = rig.heard[SOUND_SHIELD_DASH];
    rig_tick(&rig, SHIFT);                                                /* the same press again at once: the recovery refuses */
    rig_tick(&rig, SHIFT | BUTTON_RIGHT);
    CHECK(rig.heard[SOUND_SHIELD_DASH] == dashes);
    rig_ticks(&rig, SHIFT, (int)(SHIELD_DASH_COOLDOWN * 60.0f) + 4);
    rig_tick(&rig, SHIFT | BUTTON_RIGHT);
    CHECK(rig.heard[SOUND_SHIELD_DASH] == dashes + 1);
    /* Holding forward before raising it is not a dash. */
    rig_ticks(&rig, 0, 40);
    rig_ticks(&rig, BUTTON_RIGHT, 5);
    rig_tick(&rig, SHIFT | BUTTON_RIGHT);
    CHECK(!player_shield_dashing(&rig.game.player));
    game_free(&rig.game);
}

static void test_the_dash_smashes_cracked_walls_that_no_fist_can_break(void)
{
    Rig rig;
    rig_init(&rig);
    Game *game = &rig.game;
    give_the_shield(&rig);
    const int col = (int)(game->player.body.pos.x / (float)TILE_SIZE) + 3;
    tilemap_set(&game->map, col, FLOOR_ROW - 1, TILE_CRACKED);
    tilemap_set(&game->map, col, FLOOR_ROW - 2, TILE_CRACKED);
    rig_tick(&rig, BUTTON_PUNCH);                                               /* a fist does nothing to it */
    rig_ticks(&rig, BUTTON_RIGHT, 6);
    game->player.has_lantern = false;
    game->player.lantern_is_shield = false;
    game->player.body.pos.x = (float)((col - 1) * TILE_SIZE) - 3.0f;
    rig_ticks(&rig, 0, 4);
    rig_tick(&rig, BUTTON_PUNCH);
    rig_ticks(&rig, 0, 12);
    CHECK(tilemap_get(&game->map, col, FLOOR_ROW - 1) == TILE_CRACKED);
    give_the_shield(&rig);
    game->player.body.pos.x = (float)((col - 3) * TILE_SIZE);
    game->player.facing = FACING_RIGHT;
    rig_ticks(&rig, SHIFT, 6);
    rig_tick(&rig, SHIFT | BUTTON_RIGHT);
    rig_ticks(&rig, SHIFT | BUTTON_RIGHT, 20);
    CHECK(tilemap_get(&game->map, col, FLOOR_ROW - 1) == TILE_EMPTY && tilemap_get(&game->map, col, FLOOR_ROW - 2) == TILE_EMPTY);
    CHECK(rig.heard[SOUND_SHIELD_SMASH] >= 1);
    game_free(game);
}

static void test_a_raised_shield_turns_a_projectile_from_the_front_only(void)
{
    Rig rig;
    rig_init(&rig);
    give_the_shield(&rig);
    Player *p = &rig.game.player;
    CHECK(!player_shield_blocks(p, -1));                                        /* down: it blocks nothing */
    rig_ticks(&rig, SHIFT, 4);
    p->facing = FACING_RIGHT;
    CHECK(player_shield_blocks(p, -1) && !player_shield_blocks(p, 1));          /* it faces right: stops what pushes him left */
    CHECK(!player_bump_projectile(p, -1) && (p->shield_events & SHIELD_EVENT_GLANCE) && p->shield_glance > 0.0f);
    CHECK(rig.heard[SOUND_SHIELD_GLANCE] == 0);
    rig_tick(&rig, SHIFT);
    CHECK(player_bump_projectile(p, 1));                                        /* from behind it is a hit */
    p->has_lantern = false;
    p->lantern_is_shield = false;
    CHECK(!player_shield_blocks(p, -1));
    game_free(&rig.game);
}

static void test_the_glance_is_heard_and_the_shield_is_carried_and_put_back_where_he_fell(void)
{
    Rig rig;
    rig_init(&rig);
    give_the_shield(&rig);
    rig_ticks(&rig, SHIFT, 4);
    rig.game.player.shield_events |= SHIELD_EVENT_GLANCE;
    sfx_update(&rig.sfx, &rig.game);
    int glance = 0;
    for (int i = 0; i < rig.sfx.count; i++) {
        glance += rig.sfx.events[i].sound == SOUND_SHIELD_GLANCE ? 1 : 0;
    }
    CHECK(glance == 1);
    const Carry carry = carry_of(&rig.game);
    CHECK(carry.lantern_is_shield);
    Game next;
    static StageList list;
    list = stage_list();
    CHECK(game_init_stage(&next, VIEW_W, stage_at(&list, stage_find(&list, "frozen-forest")), 3u));
    carry_apply(&next, &carry);
    CHECK(next.player.has_lantern && next.player.lantern_is_shield);             /* he takes it to the next stage */
    game_free(&next);
    /* Falling puts it back on the floor where he fell (not on the rack where it first stood). */
    Game *game = &rig.game;
    game->lantern_item.active = false;
    game_begin_fall(game);
    CHECK(!game->player.has_lantern || !game->player.lantern_is_shield);
    CHECK(game->lantern_item.active && game->lantern_item.shield);
    game_free(game);
}

void test_fort_creatures(void)
{
    test_a_snowling_patrols_clanks_pauses_turns_and_jabs_when_he_is_close_ahead();
    test_a_snowling_is_flung_when_struck_and_frozen_by_the_sword();
    test_snowlings_are_placed_apart_on_flat_floor_and_thicken_along_the_level();
    test_a_snowling_in_the_game_shoves_him_and_clanks_and_dies_to_a_punch();
    test_a_kite_scout_sweeps_rocks_and_drops_a_bomb_that_bursts_on_the_floor();
    test_a_kite_bomb_bursts_on_him_and_a_scout_is_struck_frozen_and_flung();
    test_a_kite_scout_in_the_game_drops_on_him_and_is_heard();
    test_an_ice_knight_marches_plants_its_feet_charges_pants_and_goes_back_on_guard();
    test_an_ice_knight_stops_at_a_ledge_and_takes_two_blows_and_is_frozen_by_the_sword();
    test_a_knight_in_the_game_charges_into_him_and_is_cracked_then_flung();
    test_the_shield_is_taken_from_its_rack_with_its_own_sound_and_casts_nothing();
    test_ctrl_and_alt_still_punch_with_the_shield_and_only_shift_raises_it();
    test_a_fresh_press_forward_with_the_shield_up_is_a_dash_with_a_cooldown_that_flings_what_it_meets();
    test_the_dash_smashes_cracked_walls_that_no_fist_can_break();
    test_a_thrown_snowball_hurts_every_creature_of_the_fort();
    test_a_raised_shield_turns_a_projectile_from_the_front_only();
    test_the_glance_is_heard_and_the_shield_is_carried_and_put_back_where_he_fell();
}
