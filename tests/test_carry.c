/*
 * test_carry.c - What Bernie takes from one level to the next (world/carry.h):
 * his money and whatever is in his hand, through a stage chosen on the map, back to
 * the map and into the next stage, and what stays behind.
 */
#include <math.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "presentation/fx.h"
#include "presentation/fx_bow.h"
#include "presentation/fx_stables.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_fall.h"
#include "world/game_lanterns.h"
#include "world/game_player.h"
#include "world/game_stage_clear.h"
#include "world/mine_light.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480

static void tick(Game *game, uint32_t buttons, int count)
{
    static Input input;
    for (int i = 0; i < count; i++) {
        input_update(&input, buttons);
        game_update(game, &input);
    }
}

static const Stage *first_stage(void)
{
    static StageList list;
    list = stage_list();
    return stage_at(&list, 0);
}

static void stand_before_the_pole(Game *game)
{
    game->player.body.pos = (Vec2){ game_goal_x(game) - 12.0f,
                                    (float)(game->goal_row * TILE_SIZE) -
                                    game->player.body.size.y };
}

/* Wins the stage he is in: the goal pole, and the whole finish. */
static void win_the_stage(Game *game)
{
    stand_before_the_pole(game);
    for (int i = 0; i < 30 && !game_stage_cleared(game); i++) {
        tick(game, BUTTON_RIGHT, 1);
    }
    CHECK(game_stage_cleared(game));
    for (int i = 0; i < 20 * TICKS_PER_SECOND && !game_stage_over(game); i++) {
        tick(game, 0, 1);
    }
    CHECK(game_stage_over(game));
}

static void test_he_carries_nothing_to_begin_with(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, first_stage(), 3u));
    const Carry carry = carry_of(&game);
    CHECK(carry.money == 0 && carry.sword_hits == 0 && !carry.has_boomerang);
    const Carry none = carry_of(NULL);
    CHECK(none.money == 0 && none.sword_hits == 0 && !none.has_boomerang);
    game_free(&game);
}

static void test_it_reads_his_money_his_cane_and_his_boomerang(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, first_stage(), 3u));
    game.money = 14;
    game.player.sword_hits = 2;
    Carry carry = carry_of(&game);
    CHECK(carry.money == 14 && carry.sword_hits == 2 && !carry.has_boomerang);

    /* The boomerang, in the air, is his all the same. */
    game.player.sword_hits = 0;
    game.player.has_boomerang = true;
    game.player.boomerang.flying = true;
    carry = carry_of(&game);
    CHECK(carry.has_boomerang && carry.sword_hits == 0);

    /* A cane taken from the ground and being wound up for a throw is still his,
     * with the wear it had; once it has left his hand it is gone. */
    game.player.has_boomerang = false;
    game.player.snow_active = true;
    game.player.cane_throw = true;
    game.player.cane_grabbed = true;
    game.player.grabbed_hits = 4;
    carry = carry_of(&game);
    CHECK(carry.sword_hits == 4 && !carry.has_boomerang);
    game.player.snow_thrown = true;
    carry = carry_of(&game);
    CHECK(carry.sword_hits == 0);
    game_free(&game);
}

static void test_a_new_stage_starts_with_what_he_carried(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, first_stage(), 3u));
    CHECK(game.boomerang_item.active);
    const BoomerangPickup home = game.boomerang_item;
    const Carry cane = { 25, 3, false, false, false, false, false, false, false, false, false, false, false, false, false, false };
    carry_apply(&game, &cane);
    CHECK(game.money == 25);
    CHECK(game.player.sword_hits == 3 && !game.player.has_boomerang);
    CHECK(game.boomerang_item.active);                  /* he has no boomerang of his own */

    const Carry boom = { 40, 0, true, false, false, false, false, false, false, false, false, false, false, false, false, false };
    carry_apply(&game, &boom);
    CHECK(game.money == 40);
    CHECK(player_boomerang_in_hand(&game.player));
    CHECK(!game.boomerang_item.active);                 /* one boomerang, and it is his... */
    CHECK_NEAR(game.boomerang_item.base.x, home.base.x, 0.001f);   /* ...its place is kept */

    /* Nothing of the level he left comes along: he stands at the start, still. */
    CHECK(game.player.boomerang.flying == false && !game.player.boom_active);
    CHECK(game.player.invulnerable_timer == 0.0f);
    CHECK(game.respawn_ticks == 0 && game.level_ticks == 0);

    carry_apply(NULL, &cane);                           /* nobody to give it to... */
    carry_apply(&game, NULL);                           /* ...or nothing to give */
    CHECK(game.money == 40);
    game_free(&game);
}

static void test_money_and_hand_go_from_one_stage_to_the_next_and_to_the_same_one_again(void)
{
    Game first;
    CHECK(game_init_stage(&first, VIEW_W, first_stage(), 3u));
    first.money = 18;
    first.player.sword_hits = 4;
    win_the_stage(&first);
    Carry carry = carry_of(&first);
    game_free(&first);
    CHECK(carry.money == 18 && carry.sword_hits == 4);

    /* Out to the map and into another level (another seed, or the same one again). */
    Game second;
    CHECK(game_init_stage(&second, VIEW_W, first_stage(), 77u));
    carry_apply(&second, &carry);
    CHECK(second.money == 18 && second.player.sword_hits == 4);
    second.player.sword_hits = 0;
    second.player.has_boomerang = true;                 /* he swapped the cane for the boomerang here */
    second.money += 5;
    win_the_stage(&second);
    carry = carry_of(&second);
    game_free(&second);

    Game third;
    CHECK(game_init_stage(&third, VIEW_W, first_stage(), 3u));
    carry_apply(&third, &carry);
    CHECK(third.money == 23 && player_boomerang_in_hand(&third.player));
    CHECK(third.player.sword_hits == 0 && !third.boomerang_item.active);
    game_free(&third);
}

static void test_coins_he_takes_in_the_next_stage_add_to_what_he_brought(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, first_stage(), 3u));
    const Carry carry = { .money = 10 };
    carry_apply(&game, &carry);
    const Rect box = body_rect(&game.player.body);
    /* A coin just come out of a present, right where he stands. */
    Coin *coin = &game.coins.items[0];
    coin->active = true;
    coin->age = 1.0f;
    coin->body.size = (Vec2){ COIN_SIZE, COIN_SIZE };
    coin->body.pos = (Vec2){ box.x + 2.0f, box.y + 6.0f };
    tick(&game, 0, 1);
    CHECK(game.money == 10 + COIN_VALUE);
    game_free(&game);
}

static void test_a_fall_in_the_next_level_costs_what_is_in_his_hand_not_his_money(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, first_stage(), 3u));
    const BoomerangPickup home = game.boomerang_item;
    const Carry carry = { 30, 0, true, false, false, false, false, false, false, false, false, false, false, false, false, false };
    carry_apply(&game, &carry);
    const float fell_at = game_player_center_x(&game);
    game.player.body.pos.y = tilemap_pixel_height(&game.map) + 200.0f;
    tick(&game, 0, 1);
    CHECK(game.deaths == 1);
    CHECK(game.money == 30);
    CHECK(!game.player.has_boomerang);
    CHECK(game.boomerang_item.active);                  /* it stands again, on the ground nearest where he fell (not where the level has it) */
    CHECK_NEAR(game.boomerang_item.base.x, fell_at, 2.0f * (float)TILE_SIZE);
    (void)home;
    game_free(&game);
}

static void test_the_boomerang_he_brought_can_be_swapped_for_a_cane_on_the_ground(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, first_stage(), 3u));
    const Carry carry = { 0, 0, true, false, false, false, false, false, false, false, false, false, false, false, false, false };
    carry_apply(&game, &carry);
    tick(&game, 0, 10);
    CHECK(game.player.on_ground);
    const Body *body = &game.player.body;
    const Vec2 foot = { body->pos.x + body->size.x / 2.0f, body->pos.y + body->size.y };
    canes_clear(&game.canes);
    CHECK(canes_add(&game.canes, foot, false));
    tick(&game, BUTTON_DOWN, 10);
    CHECK(game.player.sword_hits > 0 && !game.player.has_boomerang);
    CHECK(game.boomerang_item.active);                  /* stuck where the cane stood */
    CHECK_NEAR(game.boomerang_item.base.x, foot.x, 0.01f);
    game_free(&game);
}

/* ---- What the new stage has of its own is there, whatever he brings (the user, 2026-12-23) ---- */

static bool same_item(const FireLanternPickup *a, const FireLanternPickup *b)
{
    return a->cannon == b->cannon && a->yoyo == b->yoyo && a->bell == b->bell && a->bow == b->bow && a->torch == b->torch && a->harpoon == b->harpoon &&
           a->shield == b->shield && a->reins == b->reins && a->watch == b->watch && a->fan == b->fan && a->mirror == b->mirror;
}

static void stand_at(Game *game, Vec2 feet)
{
    const Body *body = &game->player.body;
    game->player.body.pos = (Vec2){ feet.x - body->size.x / 2.0f, feet.y - body->size.y };
    game->player.body.vel = (Vec2){ 0.0f, 0.0f };
    game->player.on_ground = true;
}

static void test_a_fall_with_a_brought_item_leaves_every_stages_own_where_it_is(void)
{
    const StageList stages = stage_list();
    int seen = 0;
    for (int i = 0; i < stages.count; i++) {
        static Game game;
        if (!game_init_stage(&game, VIEW_W, stage_at(&stages, i), 4242u)) {
            continue;                                   /* (one that is not built) */
        }
        const FireLanternPickup own = game.lantern_item;
        if (own.active) {
            seen++;
            const Carry carry = { .has_lantern = true, .lantern_is_cannon = !own.cannon, .lantern_is_yoyo = own.cannon };
            carry_apply(&game, &carry);
            for (int fall = 0; fall < 3; fall++) {      /* again and again: he takes up what he lost, and falls with it */
                game_begin_fall(&game);
                CHECK(game.lantern_item.active && same_item(&game.lantern_item, &own));
                CHECK_NEAR(game.lantern_item.base.x, own.base.x, 0.001);
                CHECK(game.lost_item.active && game.lost_item.cannon == !own.cannon && game.lost_item.yoyo == own.cannon);
                CHECK(fabsf(game.lost_item.base.x - own.base.x) >= (float)TILE_SIZE * 0.75f || fabsf(game.lost_item.base.y - own.base.y) >= 4.0f);
                game.lost_item.active = false;
                game.player.has_lantern = true;
                game.player.lantern_is_cannon = carry.lantern_is_cannon;
                game.player.lantern_is_yoyo = carry.lantern_is_yoyo;
            }
        }
        game_free(&game);
    }
    CHECK(seen >= 11);
}

/* A flat room with the stage's own Fan standing far off, and his Cannon in his hand. */
static void fan_room(Game *game)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, 14));
    for (int col = 0; col < 60; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
    }
    game_init_blank(game, VIEW_W, &map, (Vec2){ 100.0f, 12.0f * TILE_SIZE });
    game->claire.present = false;
    fire_lantern_pickup_set(&game->lantern_item, (Vec2){ 600.0f, 12.0f * TILE_SIZE });
    game->lantern_item.fan = true;
    game->player.has_lantern = true;
    game->player.lantern_is_cannon = true;
    tick(game, 0, 10);
}

static void test_both_items_lie_there_and_either_is_taken(void)
{
    static Game game;
    fan_room(&game);
    const Vec2 here = { 100.0f, 12.0f * TILE_SIZE };
    /* Swapped for a cane: the Cannon stands where the cane stood, the Fan where it was. */
    canes_clear(&game.canes);
    CHECK(canes_add(&game.canes, here, false));
    tick(&game, BUTTON_DOWN, 10);
    CHECK(game.player.sword_hits > 0 && !game.player.has_lantern);
    CHECK(game.lantern_item.active && game.lantern_item.fan && !game.lantern_item.cannon);
    CHECK(game.lost_item.active && game.lost_item.cannon && !game.lost_item.fan);
    CHECK_NEAR(game.lost_item.base.x, here.x, 0.01);
    /* The Cannon taken back from its own place, with its chime. */
    static Sfx sfx;
    sfx_init(&sfx, 3u);
    sfx_update(&sfx, &game);
    game.player.sword_hits = 0;
    tick(&game, 0, 10);
    bool chimed = false;
    for (int i = 0; i < 10; i++) {
        tick(&game, BUTTON_DOWN, 1);
        sfx_update(&sfx, &game);
        for (int k = 0; k < sfx.count; k++) {
            chimed = chimed || sfx.events[k].sound == SOUND_CANNON_PICKUP;
        }
    }
    CHECK(chimed && game.player.lantern_is_cannon && !game.lost_item.active && game.lantern_item.active);
    /* The Fan, for the Cannon: they change places. */
    tick(&game, 0, 10);
    stand_at(&game, game.lantern_item.base);
    tick(&game, BUTTON_DOWN, 10);
    CHECK(game.player.has_lantern && game.player.lantern_is_fan && !game.player.lantern_is_cannon);
    CHECK(game.lantern_item.active && game.lantern_item.cannon && !game.lost_item.active);
    game_free(&game);
}

static void test_the_place_his_hand_deals_with_is_the_nearest_or_the_free_one(void)
{
    static Game game;
    fan_room(&game);
    canes_clear(&game.canes);
    CHECK(game_lantern_for_hand(&game) == &game.lost_item);                 /* nothing before him: the free one */
    CHECK(game_lantern_place(&game, 0) == &game.lantern_item && game_lantern_place(&game, 1) == &game.lost_item);
    stand_at(&game, (Vec2){ 602.0f, 12.0f * TILE_SIZE });
    CHECK(game_lantern_for_hand(&game) == &game.lantern_item);
    game.player.has_lantern = false;                                        /* both on the ground, side by side: the nearer */
    fire_lantern_pickup_set(&game.lost_item, (Vec2){ 603.0f, 12.0f * TILE_SIZE });
    CHECK(game_lantern_for_hand(&game) == &game.lost_item);
    stand_at(&game, (Vec2){ 600.0f, 12.0f * TILE_SIZE });
    CHECK(game_lantern_for_hand(&game) == &game.lantern_item);
    game.lost_item.active = false;
    stand_at(&game, (Vec2){ 603.0f, 12.0f * TILE_SIZE });
    CHECK(canes_add(&game.canes, (Vec2){ 604.0f, 12.0f * TILE_SIZE }, false));      /* a cane nearer than the Fan: that is what he takes, and the Fan's place is not to be touched */
    CHECK(game_lantern_for_hand(&game) == &game.lost_item);
    canes_clear(&game.canes);
    boomerang_pickup_set(&game.boomerang_item, (Vec2){ 604.0f, 12.0f * TILE_SIZE }, false, 0.0f);
    CHECK(game_lantern_for_hand(&game) == &game.lost_item);
    /* And were it handed a place with something in it, nothing is lost: he keeps what he has. */
    game.player.has_lantern = true;
    game.player.lantern_is_cannon = true;
    game.boomerang_item.active = false;
    CHECK(canes_add(&game.canes, (Vec2){ 100.0f, 12.0f * TILE_SIZE }, false));
    stand_at(&game, (Vec2){ 100.0f, 12.0f * TILE_SIZE });
    Input down = { 0, 0, 0 };
    input_update(&down, BUTTON_DOWN);
    player_update(&game.player, &down, &game.map, &game.canes, &game.boomerang_item, &game.lantern_item, &game.penguins, &game.projectiles, &game.debris, &game.fireball);
    CHECK(game.player.ducking && game.player.lantern_is_cannon && game.player.sword_hits == 0 && game.lantern_item.fan && canes_touching(&game.canes, body_rect(&game.player.body)) >= 0);
    game_free(&game);
}

static void test_with_no_floor_in_reach_it_stands_beside_the_stages_own_or_at_the_start(void)
{
    static Game game;
    fan_room(&game);
    for (int col = 4; col < 30; col++) {
        tilemap_set(&game.map, col, 12, TILE_EMPTY);
    }
    stand_at(&game, (Vec2){ 270.0f, 12.0f * TILE_SIZE });
    game_begin_fall(&game);
    CHECK(game.lantern_item.fan && game.lost_item.active && game.lost_item.cannon);
    CHECK(fabsf(game.lost_item.base.x - 600.0f) >= 12.0f && fabsf(game.lost_item.base.x - 600.0f) <= 4.0f * TILE_SIZE);
    game.lantern_item = game.lost_item = (FireLanternPickup){ 0 };          /* a stage with none of its own */
    game.spawn = (Vec2){ 24.0f, 12.0f * TILE_SIZE };
    game.player.has_lantern = true;
    game.player.lantern_is_cannon = true;
    stand_at(&game, (Vec2){ 270.0f, 12.0f * TILE_SIZE });
    game_begin_fall(&game);
    CHECK(game.lantern_item.active && game.lantern_item.cannon && !game.lost_item.active);
    CHECK_NEAR(game.lantern_item.base.x, 24.0f, 0.01);
    game_free(&game);
}

/* The Bow's wisps, the Reins' glint and the Torch's light are as they are, in whichever place it lies. */
static void test_a_lost_item_is_seen_as_it_was(void)
{
    static Game game;
    static Fx fx;
    fan_room(&game);
    for (int bow = 0; bow < 2; bow++) {
        game.lost_item = (FireLanternPickup){ .active = true, .base = { 140.0f, 12.0f * TILE_SIZE }, .bow = bow == 1, .reins = bow == 0 };
        fx_init(&fx, VIEW_W, 3u);
        for (int i = 0; i < 4 * TICKS_PER_SECOND; i++) {
            fx.time += TICK_DT;
            if (bow == 1) {
                fx_observe_bow(&fx, &game);
            } else {
                fx_observe_stables(&fx, &game);
            }
        }
        CHECK(fx_particle_count(&fx) > 0);
    }
    game.mine.present = true;
    MineLight lights[64];
    game.lost_item = (FireLanternPickup){ .base = { 140.0f, 12.0f * TILE_SIZE }, .torch = true };
    const int without = mine_lights(&game, 0.0f, lights, 64);
    game.lost_item.active = true;
    CHECK(mine_lights(&game, 0.0f, lights, 64) == without + 1);
    game_free(&game);
}

void test_carry(void)
{
    test_a_fall_with_a_brought_item_leaves_every_stages_own_where_it_is();
    test_both_items_lie_there_and_either_is_taken();
    test_the_place_his_hand_deals_with_is_the_nearest_or_the_free_one();
    test_with_no_floor_in_reach_it_stands_beside_the_stages_own_or_at_the_start();
    test_a_lost_item_is_seen_as_it_was();
    test_he_carries_nothing_to_begin_with();
    test_it_reads_his_money_his_cane_and_his_boomerang();
    test_a_new_stage_starts_with_what_he_carried();
    test_money_and_hand_go_from_one_stage_to_the_next_and_to_the_same_one_again();
    test_coins_he_takes_in_the_next_stage_add_to_what_he_brought();
    test_a_fall_in_the_next_level_costs_what_is_in_his_hand_not_his_money();
    test_the_boomerang_he_brought_can_be_swapped_for_a_cane_on_the_ground();
}
