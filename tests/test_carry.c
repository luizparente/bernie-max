/*
 * test_carry.c - What Bernie takes from one level to the next (world/carry.h):
 * his money and whatever is in his hand, through a stage chosen on the map, back to
 * the map and into the next stage, and what stays behind.
 */
#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_player.h"
#include "world/game_stage_clear.h"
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

void test_carry(void)
{
    test_he_carries_nothing_to_begin_with();
    test_it_reads_his_money_his_cane_and_his_boomerang();
    test_a_new_stage_starts_with_what_he_carried();
    test_money_and_hand_go_from_one_stage_to_the_next_and_to_the_same_one_again();
    test_coins_he_takes_in_the_next_stage_add_to_what_he_brought();
    test_a_fall_in_the_next_level_costs_what_is_in_his_hand_not_his_money();
    test_the_boomerang_he_brought_can_be_swapped_for_a_cane_on_the_ground();
}
