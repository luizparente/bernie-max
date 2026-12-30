/*
 * test_carry.c - What Bernie takes from one level to the next (world/carry.h):
 * his money and whatever is in his hand, through a stage chosen on the map, back to
 * the map and into the next stage, and what stays behind.
 */
#include <math.h>

#include "core/config.h"
#include "core/input.h"
#include "core/tuning.h"
#include "items/icy_sword.h"
#include "player/player_hands.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_fall.h"
#include "world/game_items.h"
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
    CHECK(carry.money == 0 && carry.sword_hits == 0 && carry.items.found == 0u && carry.items.held == STAGE_ITEM_NONE);
    const Carry none = carry_of(NULL);
    CHECK(none.money == 0 && none.sword_hits == 0 && none.items.found == 0u);
    game_free(&game);
}

static void test_it_reads_his_money_his_cane_and_his_boomerang(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, first_stage(), 3u));
    game.money = 14;
    game.player.sword_hits = 2;
    Carry carry = carry_of(&game);
    CHECK(carry.money == 14 && carry.sword_hits == 2 && carry.items.held == STAGE_ITEM_NONE);

    /* The boomerang, in the air, is his all the same. */
    game.player.sword_hits = 0;
    game.player.has_boomerang = true;
    game.player.boomerang.flying = true;
    carry = carry_of(&game);
    CHECK(carry.items.held == STAGE_ITEM_BOOMERANG && carry.sword_hits == 0);

    /* A cane taken from the ground and being wound up for a throw is still his,
     * with the wear it had; once it has left his hand it is gone. */
    game.player.has_boomerang = false;
    game.player.snow_active = true;
    game.player.cane_throw = true;
    game.player.cane_grabbed = true;
    game.player.grabbed_hits = 4;
    carry = carry_of(&game);
    CHECK(carry.sword_hits == 4 && carry.items.held == STAGE_ITEM_NONE);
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
    const Carry cane = { .money = 25, .sword_hits = 3 };
    carry_apply(&game, &cane);
    CHECK(game.money == 25);
    CHECK(game.player.sword_hits == 3 && !game.player.has_boomerang);
    CHECK(game.boomerang_item.active);                  /* he has no boomerang of his own */

    const Carry boom = { .money = 40, .items = { .held = STAGE_ITEM_BOOMERANG } };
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
    second.player.has_boomerang = true;                 /* he took the boomerang here */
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

static void test_a_fall_in_the_next_level_costs_neither_his_money_nor_his_item(void)
{
    Game game;
    CHECK(game_init_stage(&game, VIEW_W, first_stage(), 3u));
    const Carry carry = { .money = 30, .items = { .found = 1u << STAGE_ITEM_BOOMERANG, .held = STAGE_ITEM_BOOMERANG } };
    carry_apply(&game, &carry);
    game.player.body.pos.y = tilemap_pixel_height(&game.map) + 200.0f;
    tick(&game, 0, 1);
    CHECK(game.deaths == 1);
    CHECK(game.money == 30);
    CHECK(player_boomerang_in_hand(&game.player) && !game.boomerang_item.active);
    game_free(&game);
}

/* ---- What he has found is his, in every stage ---- */

/* Each item brought in his hand into every stage: the stage's own lies there unless it is that very one, and a fall changes nothing of either. */
static void test_every_stages_own_item_lies_there_unless_it_is_the_one_in_his_hand(void)
{
    const StageList stages = stage_list();
    int seen = 0;
    for (int i = 0; i < stages.count; i++) {
        for (int held = STAGE_ITEM_NONE; held < STAGE_ITEM_COUNT; held++) {
            static Game game;
            if (!game_init_stage(&game, VIEW_W, stage_at(&stages, i), 4242u)) {
                continue;                               /* (one that is not built) */
            }
            const bool lantern = game.lantern_item.active;
            const bool boomerang = game.boomerang_item.active;
            const StageItem own = player_item_lying(&game.lantern_item);
            const Carry carry = { .items = { .found = 1u << STAGE_ITEM_TORCH, .held = (StageItem)held } };
            carry_apply(&game, &carry);
            CHECK(player_item(&game.player) == (StageItem)held);
            for (int fall = 0; fall < 2; fall++) {
                CHECK(game.lantern_item.active == (lantern && (int)own != held));
                CHECK(game.boomerang_item.active == (boomerang && held != STAGE_ITEM_BOOMERANG));
                for (int c = 0; c < MAX_CANES; c++) {
                    CHECK(held != STAGE_ITEM_ICY_SWORD || !game.canes.items[c].active || !cane_is_icy(&game.canes.items[c]));
                }
                game_begin_fall(&game);
                CHECK(player_item(&game.player) == (StageItem)held);
            }
            seen += lantern && (int)own == held ? 1 : 0;
            const ItemBag bag = carry_of(&game).items;
            CHECK(item_bag_has(&bag, STAGE_ITEM_TORCH) && item_bag_has(&bag, held));
            game_free(&game);
        }
    }
    CHECK(seen >= 11);
}

/* A flat room with nothing in it but him. */
static void flat_room(Game *game)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, 14));
    for (int col = 0; col < 60; col++) {
        tilemap_set(&map, col, 12, TILE_GROUND);
    }
    game_init_blank(game, VIEW_W, &map, (Vec2){ 100.0f, 12.0f * TILE_SIZE });
    game->claire.present = false;
    canes_clear(&game->canes);
    tick(game, 0, 10);
}

static void test_the_items_page_puts_any_item_he_has_found_in_his_hand(void)
{
    static Game game;
    flat_room(&game);
    CHECK(!game_take_in_hand(&game, STAGE_ITEM_BOW));                       /* not found yet */
    CHECK(player_item(&game.player) == STAGE_ITEM_NONE);
    game.items_found = (1u << STAGE_ITEM_COUNT) - 2u;
    for (int from = 0; from < STAGE_ITEM_COUNT; from++) {
        for (int to = 0; to < STAGE_ITEM_COUNT; to++) {
            CHECK(game_take_in_hand(&game, (StageItem)from) && game_take_in_hand(&game, (StageItem)to));
            CHECK(player_item(&game.player) == (StageItem)to);
            tick(&game, 0, 2);
            CHECK(player_item(&game.player) == (StageItem)to);
        }
    }
    CHECK(canes_count(&game.canes) == 0 && !game.boomerang_item.active && !game.lantern_item.active);     /* and nothing is left about */
    CHECK(game.items_found == (1u << STAGE_ITEM_COUNT) - 2u);

    /* What he holds is noted as found by the tick, whatever put it there. */
    game.items_found = 0u;
    tick(&game, 0, 1);
    CHECK(game.items_found == 1u << STAGE_ITEM_MIRROR);

    /* A candy cane in his hand is stuck in the ground beside him, as worn as it was. */
    CHECK(game_take_in_hand(&game, STAGE_ITEM_NONE));
    game.player.sword_hits = 2;
    CHECK(game_take_in_hand(&game, STAGE_ITEM_MIRROR));
    CHECK(!player_has_sword(&game.player) && canes_count(&game.canes) == 1 && game.canes.items[0].hits_left == 2);
    CHECK_NEAR(game.canes.items[0].base.x, game_player_center_x(&game), (float)TILE_SIZE);
    game_free(&game);
}

/* In the plane there is no ground to stick a cane in: he lets go of it. */
static void test_a_cane_is_let_go_of_in_the_air(void)
{
    static Game game;
    const StageList stages = stage_list();
    CHECK(game_init_stage(&game, VIEW_W, stage_at(&stages, stage_find(&stages, "aurora-ridge")), 5u));
    const int canes = canes_count(&game.canes);
    game.items_found = 1u << STAGE_ITEM_FAN;
    game.player.sword_hits = 2;
    CHECK(game_take_in_hand(&game, STAGE_ITEM_FAN));
    CHECK(game.player.lantern_is_fan && !player_has_sword(&game.player) && canes_count(&game.canes) == canes);
    game_free(&game);
}

void test_carry(void)
{
    test_he_carries_nothing_to_begin_with();
    test_it_reads_his_money_his_cane_and_his_boomerang();
    test_a_new_stage_starts_with_what_he_carried();
    test_money_and_hand_go_from_one_stage_to_the_next_and_to_the_same_one_again();
    test_coins_he_takes_in_the_next_stage_add_to_what_he_brought();
    test_a_fall_in_the_next_level_costs_neither_his_money_nor_his_item();
    test_every_stages_own_item_lies_there_unless_it_is_the_one_in_his_hand();
    test_the_items_page_puts_any_item_he_has_found_in_his_hand();
    test_a_cane_is_let_go_of_in_the_air();
}
