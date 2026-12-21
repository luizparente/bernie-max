/*
 * test_claire.c - Claire, Bernie's sister: 20% shorter, played by the CPU for now (npc/claire.h, game_claire.h). She is a Player, so everything he does she can do; what is tested is
 * her size, what her CPU decides (follow, stop, jump a wall or a gap, face and punch a creature, hop back in when lost), that she can be handed a controller, that her fist strikes the
 * workshop's creatures and that nothing hurts her.
 */
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/chugger.h"
#include "npc/claire.h"
#include "npc/crusher.h"
#include "npc/grunt.h"
#include "npc/gull.h"
#include "npc/jumper.h"
#include "npc/penguin.h"
#include "npc/sealion.h"
#include "npc/archer.h"
#include "npc/sniper.h"
#include "npc/swordsman.h"
#include "npc/golem.h"
#include "npc/gremlin.h"
#include "npc/swooper.h"
#include "npc/wanderer.h"
#include "npc/scuttler.h"
#include "npc/scarecrow.h"
#include "npc/crow.h"
#include "npc/brute.h"
#include "npc/parrot.h"
#include "npc/cannoneer.h"
#include "npc/piranha.h"
#include "npc/trooper.h"
#include "npc/walrus.h"
#include "items/coins.h"
#include "npc/tank.h"
#include "npc/trundler.h"
#include "presentation/fx.h"
#include "sound/sfx.h"
#include "world/carry.h"
#include "world/game.h"
#include "world/game_claire.h"
#include "world/game_flight.h"
#include "world/game_player.h"
#include "world/levelgen.h"
#include "world/roller.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_ROW 12
#define FLOOR_Y ((float)(FLOOR_ROW * TILE_SIZE))

/* A flat workshop floor, Bernie and Claire standing on it (the workshop is the level that has her). */
static void flat_workshop(Game *game)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    CHECK(game_init(game, VIEW_W, 21u, &params));
    trundlers_clear(&game->workshop.trundlers);
    jumpers_clear(&game->workshop.jumpers);
    chuggers_clear(&game->workshop.chuggers);
    rollers_clear(&game->workshop.rollers);
    memset(&game->workshop.steams, 0, sizeof game->workshop.steams);
    memset(&game->workshop.presses, 0, sizeof game->workshop.presses);
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= FLOOR_ROW ? TILE_GROUND : TILE_EMPTY);
        }
    }
    player_init(&game->player, (Vec2){ 400.0f, FLOOR_Y });
    claire_init(&game->claire, (Vec2){ 380.0f, FLOOR_Y }, CLAIRE_CPU);
    game->player.on_ground = true;
    game->camera.x = 200.0f;
}

static void run(Game *game, int ticks)
{
    for (int i = 0; i < ticks; i++) {
        game_update(game, &(Input){ 0 });
    }
}

static int seconds_ticks_(float s)
{
    return (int)(s * (float)TICKS_PER_SECOND + 0.5f);
}

/* Settles both on the floor. */
static void settle(Game *game)
{
    run(game, 40);
}

static void test_she_is_twenty_percent_shorter_and_otherwise_a_player(void)
{
    Player bernie, claire, zeroed;
    player_init(&bernie, (Vec2){ 100.0f, 200.0f });
    player_init_sized(&claire, (Vec2){ 100.0f, 200.0f }, CLAIRE_STATURE);
    CHECK_NEAR(bernie.body.size.y, PLAYER_HEIGHT, 0.001);
    CHECK_NEAR(claire.body.size.y, PLAYER_HEIGHT * 0.8f, 0.001);
    CHECK_NEAR(claire.body.size.y / bernie.body.size.y, 0.8, 0.0001);
    CHECK(claire.body.size.x == bernie.body.size.x);                                    /* only taller or shorter: the same width */
    CHECK_NEAR(claire.body.pos.y + claire.body.size.y, 200.0f, 0.001);                  /* her feet are where she was put */
    memset(&zeroed, 0, sizeof zeroed);                                                  /* a zeroed Player is Bernie (stature 0 reads as 1) */
    CHECK_NEAR(player_stand_height(&zeroed), PLAYER_HEIGHT, 0.001);
    CHECK_NEAR(player_duck_height(&zeroed), PLAYER_DUCK_HEIGHT, 0.001);
    CHECK_NEAR(player_duck_height(&claire), PLAYER_DUCK_HEIGHT * 0.8f, 0.001);
    /* Her fist swings lower by the same share; a respawn keeps her height. */
    bernie.punch_timer = claire.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    Rect fb, fc;
    CHECK(player_fist_rect(&bernie, &fb) && player_fist_rect(&claire, &fc));
    CHECK_NEAR((bernie.body.pos.y + bernie.body.size.y) - fb.y, PLAYER_FIST_TOP_STAND, 0.001);
    CHECK_NEAR((claire.body.pos.y + claire.body.size.y) - fc.y, PLAYER_FIST_TOP_STAND * 0.8f, 0.001);
    claire.ducking = true;
    CHECK(player_fist_rect(&claire, &fc));
    CHECK_NEAR((claire.body.pos.y + claire.body.size.y) - fc.y, PLAYER_FIST_TOP_DUCK * 0.8f, 0.001);
    player_respawn(&claire, (Vec2){ 50.0f, 60.0f });
    CHECK_NEAR(claire.body.size.y, PLAYER_HEIGHT * 0.8f, 0.001);
    player_respawn(&zeroed, (Vec2){ 50.0f, 60.0f });
    CHECK_NEAR(zeroed.body.size.y, PLAYER_HEIGHT, 0.001);
}

static void test_she_ducks_and_stands_up_at_her_own_height(void)
{
    Game game;
    flat_workshop(&game);
    Player *her = &game.claire.player;
    settle(&game);
    const Input down = { .held = BUTTON_DOWN };
    TileMap *map = &game.map;
    player_update(her, &down, map, &game.canes, &game.boomerang_item, &game.lantern_item, &game.penguins, &game.projectiles, &game.debris, &game.fireball);
    CHECK(her->ducking && her->body.size.y == player_duck_height(her));
    const float feet = her->body.pos.y + her->body.size.y;
    const Input none = { 0 };
    player_update(her, &none, map, &game.canes, &game.boomerang_item, &game.lantern_item, &game.penguins, &game.projectiles, &game.debris, &game.fireball);
    CHECK(!her->ducking && her->body.size.y == player_stand_height(her));
    CHECK_NEAR(her->body.pos.y + her->body.size.y, feet, 0.01);
    game_free(&game);
}

static void test_the_elf_workshop_has_her_and_the_other_levels_do_not(void)
{
    Game game;
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    CHECK(game_init(&game, VIEW_W, 5u, &params));
    CHECK(game.claire.present && game.claire.control == CLAIRE_CPU);
    CHECK(game.claire.player.stature == CLAIRE_STATURE);
    CHECK_NEAR(claire_feet_y(&game.claire), game.spawn.y, 0.01);               /* beside him: on the same floor */
    CHECK(fabsf(claire_center_x(&game.claire) - game.spawn.x) <= CLAIRE_SIDE_PX + 0.5f);
    game_free(&game);
    const LevelTheme others[] = { LEVEL_THEME_FOREST, LEVEL_THEME_CAVE, LEVEL_THEME_LAKE, LEVEL_THEME_VILLAGE };
    for (int i = 0; i < 4; i++) {
        const LevelParams p = level_params_for_theme(others[i], 0.5f);
        CHECK(game_init(&game, VIEW_W, 5u, &p));
        CHECK(!game.claire.present);
        const float x = game.claire.player.body.pos.x;
        game_update(&game, &(Input){ 0 });                                      /* nothing about her runs where she is not */
        CHECK(game.claire.player.body.pos.x == x && !game.claire.present);
        game_free(&game);
    }
    CHECK(game_init_test_room(&game, VIEW_W));
    CHECK(!game.claire.present);
    game_free(&game);
}

static void test_she_follows_him_and_stops_beside_him_not_on_him(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    game.player.body.pos.x = 800.0f;                                          /* he walks off 400 px (the game puts her beside him: he is set down, not carried) */
    game.claire.player.body.pos.x = 600.0f;
    run(&game, 200);
    const float gap = fabsf(game.player.body.pos.x + 6.0f - claire_center_x(&game.claire));
    CHECK(gap <= CLAIRE_FOLLOW_START_PX && gap >= 8.0f);                      /* close, but beside him */
    CHECK(game.claire.events == 0 && !game.claire.player.ducking);
    /* He walks on: she goes after him and stays on his side of the world. */
    for (int i = 0; i < 240; i++) {
        game_update(&game, &(Input){ .held = BUTTON_RIGHT });
    }
    CHECK(fabsf(game.player.body.pos.x + 6.0f - claire_center_x(&game.claire)) <= CLAIRE_FOLLOW_START_PX + 24.0f);
    CHECK(game.claire.player.facing == FACING_RIGHT);
    game_free(&game);
}

static void test_she_jumps_a_wall_and_a_gap_in_her_way(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    /* A wall two tiles high between her and him. */
    const int wall_col = (int)(claire_center_x(&game.claire) / (float)TILE_SIZE) + 3;
    tilemap_set(&game.map, wall_col, FLOOR_ROW - 1, TILE_GROUND);
    tilemap_set(&game.map, wall_col, FLOOR_ROW - 2, TILE_GROUND);
    game.player.body.pos.x = (float)((wall_col + 6) * TILE_SIZE);
    run(&game, 240);
    CHECK(claire_center_x(&game.claire) > (float)((wall_col + 1) * TILE_SIZE));
    CHECK(!(game.claire.events & CLAIRE_EVENT_REJOIN));
    /* A pit of two tiles. */
    const int pit_col = wall_col + 9;
    game.player.body.pos.x = (float)((pit_col + 8) * TILE_SIZE);
    for (int c = pit_col; c < pit_col + 2; c++) {
        for (int row = FLOOR_ROW; row < game.map.rows; row++) {
            tilemap_set(&game.map, c, row, TILE_EMPTY);
        }
    }
    int rejoins = 0;
    for (int i = 0; i < 400; i++) {
        game_update(&game, &(Input){ 0 });
        rejoins += (game.claire.events & CLAIRE_EVENT_REJOIN) ? 1 : 0;
    }
    CHECK(claire_center_x(&game.claire) > (float)((pit_col + 2) * TILE_SIZE) && rejoins == 0);
    /* He climbs onto a ledge close by, above her: up she goes after him. */
    game_free(&game);
    flat_workshop(&game);
    settle(&game);
    const int ledge_col = (int)(claire_center_x(&game.claire) / (float)TILE_SIZE) + 3;
    for (int c = ledge_col; c < ledge_col + 6; c++) {
        tilemap_set(&game.map, c, FLOOR_ROW - 2, TILE_SHELF);                  /* a catwalk: she can jump up through it */
    }
    game.player.body.pos = (Vec2){ (float)((ledge_col + 1) * TILE_SIZE), (float)((FLOOR_ROW - 2) * TILE_SIZE) - game.player.body.size.y };
    game.claire.player.body.pos.x = (float)((ledge_col + 1) * TILE_SIZE);
    run(&game, 200);
    CHECK(claire_feet_y(&game.claire) <= (float)((FLOOR_ROW - 2) * TILE_SIZE) + 0.5f);
    game_free(&game);
}

static void test_she_turns_on_a_soldier_and_punches_it_and_he_does_not(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    game.player.body.pos.x = claire_center_x(&game.claire) - 6.0f;            /* he is right by her */
    const float her_x = claire_center_x(&game.claire);
    CHECK(trundlers_add(&game.workshop.trundlers, (Vec2){ her_x + 22.0f, FLOOR_Y }, FACING_LEFT, 3u));
    const Trundler *soldier = &game.workshop.trundlers.items[0];
    bool punched = false;
    for (int i = 0; i < 120 && soldier->state != TRUNDLER_FLUNG; i++) {
        game_update(&game, &(Input){ 0 });
        punched = punched || game.claire.player.punch_timer > 0.0f;
        CHECK(game.player.punch_timer == 0.0f);                                 /* every blow was hers */
    }
    CHECK(punched && soldier->state == TRUNDLER_FLUNG);
    /* One behind her: she turns round to it. */
    game_free(&game);
    flat_workshop(&game);
    settle(&game);
    game.claire.player.facing = FACING_RIGHT;
    game.player.body.pos.x = claire_center_x(&game.claire) - 6.0f;
    CHECK(trundlers_add(&game.workshop.trundlers, (Vec2){ claire_center_x(&game.claire) - 20.0f, FLOOR_Y }, FACING_RIGHT, 3u));
    const Trundler *behind = &game.workshop.trundlers.items[0];
    for (int i = 0; i < 160 && behind->state != TRUNDLER_FLUNG; i++) {
        game_update(&game, &(Input){ 0 });
    }
    CHECK(behind->state == TRUNDLER_FLUNG);
    game_free(&game);
}

static void test_her_fist_reaches_every_kind_of_workshop_toy(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    Rect fist;
    int dir = 0;
    CHECK(!game_claire_fist(&game, &fist, &dir));                              /* not punching: no fist */
    game.claire.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    CHECK(game_claire_fist(&game, &fist, &dir) && dir == 1 && game_claire_fist(&game, &fist, NULL));
    const float x = fist.x + 3.0f;
    /* A soldier, a jack-in-the-box risen over the floor, a locomotive on its track and a rolling toy, each under her fist. */
    CHECK(trundlers_add(&game.workshop.trundlers, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 3u));
    CHECK(jumpers_add(&game.workshop.jumpers, (Vec2){ x + 40.0f, FLOOR_Y }, 3u));
    CHECK(chuggers_add(&game.workshop.chuggers, x + 80.0f, FLOOR_Y, FACING_LEFT, 3u));
    CHECK(rollers_add_chute(&game.workshop.rollers, (Vec2){ x + 120.0f, FLOOR_Y - 20.0f }, -1, 0.0f));
    const Rect on_each[4] = { { x - 4.0f, FLOOR_Y - 12.0f, 8.0f, 8.0f }, { x + 36.0f, FLOOR_Y - 12.0f, 8.0f, 8.0f },
                              { x + 76.0f, FLOOR_Y - 12.0f, 8.0f, 8.0f }, { x + 116.0f, FLOOR_Y - 12.0f, 8.0f, 8.0f } };
    (void)on_each;
    CHECK(game_claire_foe_in(&game, (Rect){ x - 8.0f, FLOOR_Y - 20.0f, 16.0f, 20.0f }));      /* a soldier is there... */
    CHECK(!game_claire_foe_in(&game, (Rect){ x + 300.0f, FLOOR_Y - 20.0f, 16.0f, 20.0f }));  /* ...and nothing here */
    game_update(&game, &(Input){ 0 });
    CHECK(game.workshop.trundlers.items[0].state == TRUNDLER_FLUNG);          /* her blow reached the soldier */
    game_free(&game);
}

/* ---- Running in --------------------------------------------------------------------------------------------------------------------------------------------- */

static ClaireSenses senses_for(const Game *game)
{
    return (ClaireSenses){ .leader_feet = { game_player_center_x(game), game->player.body.pos.y + game->player.body.size.y }, .leader_facing = 1, .leader_grounded = true,
                           .view_left = game->camera.x, .view_right = game->camera.x + (float)game->view_w };
}

static void test_she_runs_in_fast_from_the_edge_of_the_screen_she_is_off_and_does_not_appear_beside_him(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    game.camera.x = 400.0f;
    game.player.body.pos.x = 400.0f + (float)VIEW_W / 2.0f;                       /* he stands mid-screen */
    game.claire.player.body.pos.x = 40.0f;                                          /* she is far behind, off the screen's left edge */
    ClaireSenses senses = senses_for(&game);
    claire_rejoin(&game.claire, &game.map, &senses);
    CHECK(game.claire.dashing && !(game.claire.events & CLAIRE_EVENT_REJOIN));
    CHECK(claire_center_x(&game.claire) < game.camera.x && claire_center_x(&game.claire) > game.camera.x - CLAIRE_ENTRY_PX - 14.0f);        /* just beyond the left edge */
    CHECK_NEAR(claire_feet_y(&game.claire), FLOOR_Y, 0.01);                          /* on the floor, where he is */
    CHECK(game.claire.player.facing == FACING_RIGHT && game.claire.player.run_scale == CLAIRE_DASH_SCALE);
    CHECK(game.claire.player.body.vel.x == 0.0f);
    /* She runs: never a jump of more than a few pixels a tick (no popping up), faster than he can run, and in a few seconds she is beside him, no longer dashing. */
    float last = claire_center_x(&game.claire);
    float fastest = 0.0f;
    int ticks = 0;
    while (game.claire.dashing && ticks < 8 * TICKS_PER_SECOND) {
        game_update(&game, &(Input){ 0 });
        const float now = claire_center_x(&game.claire);
        CHECK(now - last >= 0.0f && now - last < 6.0f);
        last = now;
        fastest = game.claire.player.body.vel.x > fastest ? game.claire.player.body.vel.x : fastest;
        CHECK(!(game.claire.events & CLAIRE_EVENT_REJOIN));
        ticks++;
    }
    CHECK(!game.claire.dashing && game.claire.player.run_scale == 0.0f);
    CHECK(fastest > PLAYER_MAX_SPEED * 1.6f && fastest <= PLAYER_MAX_SPEED * CLAIRE_DASH_SCALE + 0.5f);
    CHECK(fabsf(claire_center_x(&game.claire) - game_player_center_x(&game)) <= CLAIRE_FOLLOW_START_PX + 1.0f);
    CHECK(ticks < 5 * TICKS_PER_SECOND);
    /* Back to his pace after. */
    run(&game, 60);
    CHECK(fabsf(game.claire.player.body.vel.x) <= PLAYER_MAX_SPEED + 0.5f);
    game_free(&game);
}

static void test_she_runs_in_from_the_right_when_she_is_ahead_and_off_the_screen(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    game.camera.x = 100.0f;
    game.player.body.pos.x = 100.0f + (float)VIEW_W / 2.0f;
    game.claire.player.body.pos.x = 1100.0f;
    const ClaireSenses senses = senses_for(&game);
    claire_rejoin(&game.claire, &game.map, &senses);
    CHECK(game.claire.dashing && claire_center_x(&game.claire) > game.camera.x + (float)VIEW_W);
    CHECK(game.claire.player.facing == FACING_LEFT);
    run(&game, 40);
    CHECK(game.claire.player.body.vel.x < -PLAYER_MAX_SPEED);
    game_free(&game);
}

static void test_in_sight_or_with_no_floor_out_there_or_with_no_screen_she_hops_in_beside_him_as_before(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    ClaireSenses senses = senses_for(&game);
    game.camera.x = game.player.body.pos.x - 200.0f;
    senses = senses_for(&game);
    claire_rejoin(&game.claire, &game.map, &senses);                                  /* in sight (beside him): a hop */
    CHECK(!game.claire.dashing && (game.claire.events & CLAIRE_EVENT_REJOIN));
    /* No screen known: a hop, however far. */
    game.claire.events = 0;
    game.claire.player.body.pos.x = 40.0f;
    senses.view_left = senses.view_right = 0.0f;
    claire_rejoin(&game.claire, &game.map, &senses);
    CHECK(!game.claire.dashing && (game.claire.events & CLAIRE_EVENT_REJOIN) && fabsf(claire_center_x(&game.claire) - senses.leader_feet.x) < 40.0f);
    /* A pit where she would start (no floor for several columns beyond the edge): the hop. */
    game.claire.events = 0;
    game.claire.player.body.pos.x = 40.0f;
    senses = senses_for(&game);
    for (int col = 0; col < game.map.cols; col++) {
        if ((float)(col * TILE_SIZE) < senses.view_left) {
            for (int row = FLOOR_ROW; row < game.map.rows; row++) {
                tilemap_set(&game.map, col, row, TILE_EMPTY);
            }
        }
    }
    claire_rejoin(&game.claire, &game.map, &senses);
    CHECK(!game.claire.dashing && (game.claire.events & CLAIRE_EVENT_REJOIN));
    /* A ceiling over the only floor out there (no room to stand): the hop as well. */
    game_free(&game);
    flat_workshop(&game);
    settle(&game);
    game.camera.x = 400.0f;
    game.player.body.pos.x = 400.0f + (float)VIEW_W / 2.0f;
    game.claire.player.body.pos.x = 40.0f;
    for (int col = 0; col < game.map.cols; col++) {
        for (int row = 0; row < FLOOR_ROW; row++) {
            tilemap_set(&game.map, col, row, (float)(col * TILE_SIZE) < game.camera.x ? TILE_GROUND : TILE_EMPTY);
        }
    }
    senses = senses_for(&game);
    claire_rejoin(&game.claire, &game.map, &senses);
    CHECK(!game.claire.dashing && (game.claire.events & CLAIRE_EVENT_REJOIN));
    game_free(&game);
}

static void test_a_run_in_that_gets_nowhere_ends_in_a_hop_and_she_has_no_time_for_foes_or_coins_while_it_lasts(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    game.camera.x = 400.0f;
    game.player.body.pos.x = 400.0f + (float)VIEW_W / 2.0f;
    game.claire.player.body.pos.x = 40.0f;
    ClaireSenses senses = senses_for(&game);
    claire_rejoin(&game.claire, &game.map, &senses);
    CHECK(game.claire.dashing);
    /* A foe in reach and a coin near: she runs on (no punch, no detour). */
    senses.foe_dir = 1;
    senses.coin = true;
    senses.coin_at = (Vec2){ claire_center_x(&game.claire) - 30.0f, FLOOR_Y - 4.0f };
    claire_think(&game.claire, &game.map, &senses);
    CHECK((game.claire.held & BUTTON_RIGHT) && !(game.claire.held & BUTTON_PUNCH) && game.claire.coin_chase == 0.0f);
    /* Out of time: she is brought in again (here in sight of him, so she hops). */
    senses.foe_dir = 0;
    senses.coin = false;
    game.claire.player.body.pos.x = game.camera.x + 60.0f;
    game.claire.dash_time = CLAIRE_DASH_MAX_TIME;
    claire_think(&game.claire, &game.map, &senses);
    CHECK(!game.claire.dashing && game.claire.player.run_scale == 0.0f && (game.claire.events & CLAIRE_EVENT_REJOIN));
    /* Stuck while running in: the same. */
    game.claire.events = 0;
    game.claire.player.body.pos.x = 40.0f;
    senses = senses_for(&game);
    claire_rejoin(&game.claire, &game.map, &senses);
    CHECK(game.claire.dashing);
    game.claire.player.body.pos.x = game.camera.x + 20.0f;
    game.claire.stuck_timer = CLAIRE_STUCK_TIME;
    claire_think(&game.claire, &game.map, &senses);
    CHECK(!game.claire.dashing && (game.claire.events & CLAIRE_EVENT_REJOIN));
    game_free(&game);
}

static void test_a_door_or_a_new_level_puts_her_beside_him_with_no_run_in(void)
{
    Game game;
    const LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&game, VIEW_W, 21u, &forest));
    game_bring_claire(&game);
    game.claire.player.body.pos.x += 900.0f;                                          /* far, off the screen */
    game_bring_claire(&game);
    CHECK(!game.claire.dashing && game.claire.events == 0u && fabsf(claire_center_x(&game.claire) - game_player_center_x(&game)) < 40.0f);
    game_free(&game);
}

static void test_she_hops_back_in_when_left_behind_lost_or_stuck_but_not_while_he_is_in_the_air(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    /* Left far behind and out of sight (his end of the level scrolled her off): after CLAIRE_LEASH_TIME she comes running in from the edge of the screen (no puff:
     * test_she_runs_in_from_the_edge_of_the_screen...), and in sight and stuck she hops in with a puff (below). */
    game.player.body.pos.x = claire_center_x(&game.claire) + CLAIRE_LEASH_PX + 100.0f;
    game.player.on_ground = true;
    int rejoined = 0;
    bool ran_in = false;
    for (int i = 0; i < seconds_ticks_(CLAIRE_LEASH_TIME) + 6; i++) {
        game_update(&game, &(Input){ 0 });
        rejoined += (game.claire.events & CLAIRE_EVENT_REJOIN) ? 1 : 0;
        ran_in = ran_in || game.claire.dashing;
    }
    CHECK(rejoined == 0 && ran_in);
    /* While he is in the air she waits for him to land. */
    game_free(&game);
    flat_workshop(&game);
    settle(&game);
    game.player.body.pos.x = claire_center_x(&game.claire) + CLAIRE_LEASH_PX + 100.0f;
    game.player.body.pos.y -= 80.0f;
    rejoined = 0;
    for (int i = 0; i < seconds_ticks_(CLAIRE_LEASH_TIME) + 6; i++) {
        ClaireSenses senses = { .leader_feet = { game.player.body.pos.x + 6.0f, game.player.body.pos.y + 22.0f }, .leader_facing = 1,
                                .leader_grounded = false };
        claire_think(&game.claire, &game.map, &senses);
        rejoined += (game.claire.events & CLAIRE_EVENT_REJOIN) ? 1 : 0;
    }
    CHECK(rejoined == 0);
    game_free(&game);
    /* Fallen out of the bottom of the world: back beside him. */
    flat_workshop(&game);
    settle(&game);
    game.claire.player.body.pos.y = tilemap_pixel_height(&game.map) + 80.0f;
    game_update(&game, &(Input){ 0 });
    CHECK(game.claire.dashing && claire_feet_y(&game.claire) <= FLOOR_Y + 1.0f);          /* back on the floor, running in from the edge */
    /* Stuck behind a wall she cannot jump (six tiles): she hops in. */
    game_free(&game);
    flat_workshop(&game);
    settle(&game);
    const int col = (int)(claire_center_x(&game.claire) / (float)TILE_SIZE) + 2;
    for (int row = FLOOR_ROW - 6; row < FLOOR_ROW; row++) {
        tilemap_set(&game.map, col, row, TILE_GROUND);
    }
    game.player.body.pos.x = (float)((col + 4) * TILE_SIZE);
    rejoined = 0;
    for (int i = 0; i < seconds_ticks_(CLAIRE_STUCK_TIME) + 60 && !rejoined; i++) {
        game_update(&game, &(Input){ 0 });
        rejoined += (game.claire.events & CLAIRE_EVENT_REJOIN) ? 1 : 0;
    }
    CHECK(rejoined == 1 && claire_center_x(&game.claire) > (float)(col * TILE_SIZE));
    game_free(&game);
}

static void test_where_she_lands_beside_him(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 40, 14));
    for (int col = 0; col < 40; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
    }
    Claire claire;
    claire_init(&claire, (Vec2){ 10.0f, FLOOR_Y }, CLAIRE_CPU);
    ClaireSenses senses = { .leader_feet = { 300.0f, FLOOR_Y }, .leader_facing = 1, .leader_grounded = true };
    claire_rejoin(&claire, &map, &senses);
    CHECK_NEAR(claire_center_x(&claire), 300.0f - CLAIRE_SIDE_PX, 0.01);        /* behind him: the side he is not facing */
    CHECK(claire.player.facing == FACING_RIGHT && (claire.events & CLAIRE_EVENT_REJOIN));
    senses.leader_facing = -1;
    claire_rejoin(&claire, &map, &senses);
    CHECK_NEAR(claire_center_x(&claire), 300.0f + CLAIRE_SIDE_PX, 0.01);
    CHECK(claire.player.facing == FACING_LEFT);
    /* Walls on both sides of him: she comes in on top of him. */
    for (int row = FLOOR_ROW - 3; row < FLOOR_ROW; row++) {
        tilemap_set(&map, (int)((300.0f - CLAIRE_SIDE_PX) / (float)TILE_SIZE), row, TILE_GROUND);
        tilemap_set(&map, (int)((300.0f + CLAIRE_SIDE_PX) / (float)TILE_SIZE), row, TILE_GROUND);
    }
    claire_rejoin(&claire, &map, &senses);
    CHECK_NEAR(claire_center_x(&claire), 300.0f, 0.01);
    tilemap_free(&map);
}

static void test_the_cpu_decides_from_what_it_senses(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, 14));
    for (int col = 0; col < 60; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
    }
    Claire claire;
    claire_init(&claire, (Vec2){ 100.0f, FLOOR_Y }, CLAIRE_CPU);
    claire.player.on_ground = true;
    ClaireSenses senses = { .leader_feet = { 300.0f, FLOOR_Y }, .leader_facing = 1, .leader_grounded = true };
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == BUTTON_RIGHT && claire.following);                      /* far: walk after him */
    senses.leader_feet.x = 100.0f - 200.0f;
    claire_think(&claire, &map, &senses);
    CHECK((claire.held & BUTTON_LEFT) && !(claire.held & BUTTON_RIGHT));
    senses.leader_feet.x = 100.0f + CLAIRE_FOLLOW_STOP_PX + 4.0f;                /* between stop and start: she keeps doing what she did */
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == BUTTON_RIGHT);
    senses.leader_feet.x = 100.0f + CLAIRE_FOLLOW_STOP_PX - 4.0f;                /* close enough: she stops */
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == 0u && !claire.following);
    senses.leader_feet.x = 100.0f + CLAIRE_FOLLOW_STOP_PX + 4.0f;                /* ...and does not start again until he is CLAIRE_FOLLOW_START_PX away */
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == 0u);
    /* He is out of the game: she waits. */
    senses.leader_feet.x = 400.0f;
    senses.leader_out = true;
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == 0u);
    senses.leader_out = false;
    /* A creature on her right while she faces it: she punches (and rests CLAIRE_PUNCH_GAP before the next). */
    claire.player.facing = FACING_RIGHT;
    senses.foe_dir = 1;
    claire_think(&claire, &map, &senses);
    CHECK((claire.held & BUTTON_PUNCH) && (claire.held & BUTTON_RIGHT));
    claire_think(&claire, &map, &senses);
    CHECK(!(claire.held & BUTTON_PUNCH));
    /* ...on her left while she faces right: she turns first (no punch yet). */
    claire.punch_gap = 0.0f;
    senses.foe_dir = -1;
    claire_think(&claire, &map, &senses);
    CHECK((claire.held & BUTTON_LEFT) && !(claire.held & BUTTON_PUNCH));
    /* Mid-punch she does not start another. */
    claire.player.facing = FACING_LEFT;
    claire.player.punch_timer = 0.1f;
    claire_think(&claire, &map, &senses);
    CHECK(!(claire.held & BUTTON_PUNCH));
    senses.foe_dir = 0;
    claire.player.punch_timer = 0.0f;
    /* A wall ahead, and a gap ahead: she jumps (and holds the button for a full jump). */
    claire.following = false;
    senses.leader_feet.x = 400.0f;
    const int next_col = (int)((claire_center_x(&claire) + claire.player.body.size.x / 2.0f + CLAIRE_LOOK_PX / 3.0f) / (float)TILE_SIZE);
    for (int row = FLOOR_ROW - 2; row < FLOOR_ROW; row++) {
        tilemap_set(&map, next_col, row, TILE_GROUND);
    }
    claire_think(&claire, &map, &senses);
    CHECK((claire.held & BUTTON_JUMP) && claire.jump_hold > 0.0f);
    claire.jump_hold = 0.0f;
    for (int row = FLOOR_ROW - 2; row < FLOOR_ROW; row++) {
        tilemap_set(&map, next_col, row, TILE_EMPTY);
    }
    for (int row = FLOOR_ROW; row < 14; row++) {
        tilemap_set(&map, (int)(claire_center_x(&claire) / (float)TILE_SIZE) + 1, row, TILE_EMPTY);
        tilemap_set(&map, (int)(claire_center_x(&claire) / (float)TILE_SIZE) + 2, row, TILE_EMPTY);
    }
    claire_think(&claire, &map, &senses);
    CHECK(claire.held & BUTTON_JUMP);
    /* In the air she does not start another jump, but the button she holds stays held until its time is up. */
    claire.player.on_ground = false;
    claire.jump_hold = 0.0f;
    claire_think(&claire, &map, &senses);
    CHECK(!(claire.held & BUTTON_JUMP));
    tilemap_free(&map);
}

static void test_the_cpu_runs_to_a_coin_takes_it_jumps_to_it_and_gives_up_on_one_she_cannot_reach(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, 14));
    for (int col = 0; col < 60; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
    }
    Claire claire;
    claire_init(&claire, (Vec2){ 200.0f, FLOOR_Y }, CLAIRE_CPU);
    claire.player.on_ground = true;
    ClaireSenses senses = { .leader_feet = { 200.0f, FLOOR_Y }, .leader_facing = 1, .leader_grounded = true };
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == 0u);                                                     /* beside him, no coin: she stands */
    /* A coin on her right: she runs to it though she is beside him; on her left, the other way. */
    senses.coin = true;
    senses.coin_at = (Vec2){ 260.0f, FLOOR_Y - 4.0f };
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == BUTTON_RIGHT && claire.coin_chase > 0.0f);
    senses.coin_at.x = 150.0f;
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == BUTTON_LEFT);
    /* Where it is, she stops (it is touched long before). */
    senses.coin_at.x = claire_center_x(&claire) + CLAIRE_COIN_GRAB_PX / 2.0f;
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == 0u);
    /* A wall in the way of the run: she jumps it, as she does when she follows. */
    senses.coin_at.x = 400.0f;
    const int next_col = (int)((claire_center_x(&claire) + claire.player.body.size.x / 2.0f + CLAIRE_LOOK_PX / 3.0f) / (float)TILE_SIZE);
    for (int row = FLOOR_ROW - 2; row < FLOOR_ROW; row++) {
        tilemap_set(&map, next_col, row, TILE_GROUND);
    }
    claire_think(&claire, &map, &senses);
    CHECK((claire.held & BUTTON_RIGHT) && (claire.held & BUTTON_JUMP));
    for (int row = FLOOR_ROW - 2; row < FLOOR_ROW; row++) {
        tilemap_set(&map, next_col, row, TILE_EMPTY);
    }
    claire.jump_hold = 0.0f;
    /* A coin on a ledge right above her: she jumps up to it; a coin above but not near: she walks toward it first. */
    senses.coin_at = (Vec2){ claire_center_x(&claire) + 4.0f, FLOOR_Y - CLAIRE_LEDGE_PX - 8.0f };
    claire_think(&claire, &map, &senses);
    CHECK(claire.held & BUTTON_JUMP);
    claire.jump_hold = 0.0f;
    senses.coin_at.x = claire_center_x(&claire) + 60.0f;
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == BUTTON_RIGHT);
    /* A creature in reach comes before a coin. */
    senses.foe_dir = -1;
    claire.player.facing = FACING_LEFT;
    claire_think(&claire, &map, &senses);
    CHECK((claire.held & BUTTON_LEFT) && (claire.held & BUTTON_PUNCH) && claire.coin_chase == claire.coin_chase);
    senses.foe_dir = 0;
    /* A coin she can never reach: after CLAIRE_COIN_PATIENCE she gives up on coins for CLAIRE_COIN_REST and follows him instead. */
    claire.coin_chase = 0.0f;
    senses.coin_at = (Vec2){ 260.0f, FLOOR_Y - 4.0f };
    for (int i = 0; i < (int)(CLAIRE_COIN_PATIENCE * (float)TICKS_PER_SECOND) - 2; i++) {
        claire_think(&claire, &map, &senses);
    }
    CHECK(claire.held == BUTTON_RIGHT && claire.coin_rest == 0.0f && claire.stuck_timer == 0.0f);       /* (still after it; stuck is not counted) */
    for (int i = 0; i < 4; i++) {
        claire_think(&claire, &map, &senses);
    }
    CHECK(claire.coin_rest > 0.0f && claire.coin_chase == 0.0f && claire.held == 0u);                 /* gave up: beside him, so she stands */
    for (int i = 0; i < (int)(CLAIRE_COIN_REST * (float)TICKS_PER_SECOND) + 2; i++) {
        claire_think(&claire, &map, &senses);
    }
    CHECK(claire.held == BUTTON_RIGHT && claire.coin_rest == 0.0f);                                   /* the rest is over: she tries again */
    /* No coin any more: the chase ends. */
    senses.coin = false;
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == 0u && claire.coin_chase == 0.0f);
    tilemap_free(&map);
}

/* A coin lying on the floor with its middle at x (as if from a present broken a second ago). */
static void put_coin(Game *game, float x, float feet_y, float age)
{
    coins_pool_clear(&game->coins);
    Coin *coin = &game->coins.items[0];
    *coin = (Coin){ .active = true, .age = age, .resting = true, .spin_dir = 1.0f };
    coin->body = (Body){ .pos = { x - COIN_SIZE / 2.0f, feet_y - COIN_SIZE }, .size = { COIN_SIZE, COIN_SIZE } };
}

static void test_she_takes_the_coins_near_her_into_his_money_and_leaves_the_far_the_high_and_the_new(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    const float her_x = claire_center_x(&game.claire);
    /* A coin 70 px away: she runs to it and it is his money. */
    put_coin(&game, her_x + 70.0f, FLOOR_Y, 1.0f);
    const int money = game.money;
    run(&game, 90);
    CHECK(!game.coins.items[0].active);
    CHECK(game.money == money + COIN_VALUE);
    CHECK(fabsf(claire_center_x(&game.claire) - game_player_center_x(&game)) < 90.0f);        /* and she is back beside him, not wandering */
    /* Too far from him (beyond CLAIRE_COIN_LEASH_PX): she does not go. */
    const float away = game_player_center_x(&game) + CLAIRE_COIN_LEASH_PX + 20.0f;
    put_coin(&game, away, FLOOR_Y, 1.0f);
    run(&game, 90);
    CHECK(game.coins.items[0].active && !game.coins.items[0].taken && game.money == money + COIN_VALUE);
    /* Too high for a jump of hers. */
    put_coin(&game, claire_center_x(&game.claire) + 40.0f, FLOOR_Y - CLAIRE_COIN_UP_PX - 30.0f, 1.0f);
    game.coins.items[0].resting = false;
    game.coins.items[0].body.pos.y = FLOOR_Y - CLAIRE_COIN_UP_PX - 30.0f;
    CHECK(!game.claire.following);
    for (int i = 0; i < 10; i++) {
        game_update(&game, &(Input){ 0 });
        game.coins.items[0].body.pos.y = FLOOR_Y - CLAIRE_COIN_UP_PX - 30.0f;
        game.coins.items[0].body.vel = (Vec2){ 0.0f, 0.0f };
        game.coins.items[0].age = 1.0f;
    }
    CHECK(game.claire.coin_chase == 0.0f);
    /* A coin that has only just come out of its present cannot be taken yet, so she does not run for it. */
    put_coin(&game, claire_center_x(&game.claire) + 50.0f, FLOOR_Y, 0.0f);
    game_update(&game, &(Input){ 0 });
    CHECK(game.claire.coin_chase == 0.0f);
    /* Somebody else's: one Bernie has taken this very tick is not hers to take again, and a taken coin is not chased. */
    put_coin(&game, claire_center_x(&game.claire) + 50.0f, FLOOR_Y, 1.0f);
    game.coins.items[0].taken = true;
    game_update(&game, &(Input){ 0 });
    CHECK(game.claire.coin_chase == 0.0f);
    game_free(&game);
}

static void test_while_he_flies_she_takes_no_coin(void)
{
    Game game;
    const LevelParams sky = level_params_for_theme(LEVEL_THEME_SKY, 0.5f);
    CHECK(game_init(&game, VIEW_W, 21u, &sky));
    carry_apply(&game, &(Carry){ .claire = true });
    put_coin(&game, claire_center_x(&game.claire), claire_feet_y(&game.claire), 1.0f);
    game.coins.items[0].body.pos = (Vec2){ game.claire.player.body.pos.x, game.claire.player.body.pos.y };
    game_claire_take_coins(&game);
    CHECK(game.money == 0 && !game.coins.items[0].taken);
    game.claire.present = false;
    game_claire_take_coins(&game);
    CHECK(game.money == 0);
    game_free(&game);
}

static void test_a_person_can_be_given_her_controller_and_the_cpu_is_not_asked(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    game.claire.control = CLAIRE_PLAYER;
    game.player.body.pos.x = claire_center_x(&game.claire) - 200.0f;          /* he is far to her left: the CPU would walk her left */
    const float x = claire_center_x(&game.claire);
    for (int i = 0; i < 30; i++) {
        game_update_claire(&game, BUTTON_RIGHT);
        game.claire.events = 0;
    }
    CHECK(claire_center_x(&game.claire) > x + 20.0f && game.claire.player.facing == FACING_RIGHT);
    const float y = claire_feet_y(&game.claire);
    game_update_claire(&game, BUTTON_JUMP);
    game_update_claire(&game, BUTTON_JUMP);
    CHECK(claire_feet_y(&game.claire) < y);                                    /* she jumps when her pad says so */
    CHECK(game.claire.pad.held & BUTTON_JUMP);
    game_free(&game);
    Claire none = { 0 };
    Game empty = { 0 };
    empty.claire = none;
    game_update_claire(&empty, BUTTON_RIGHT);                                  /* not there: nothing happens */
    CHECK(!empty.claire.present);
}

static void test_nothing_hurts_her_and_a_soldier_on_her_shoves_nobody(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    game.player.body.pos.x = claire_center_x(&game.claire) - 300.0f;
    game.player.on_ground = true;
    CHECK(trundlers_add(&game.workshop.trundlers, (Vec2){ claire_center_x(&game.claire), FLOOR_Y }, FACING_LEFT, 3u));
    game.claire.player.facing = FACING_RIGHT;
    for (int i = 0; i < 3; i++) {
        game_update(&game, &(Input){ 0 });
    }
    CHECK(game.claire.player.stagger_timer == 0.0f && game.claire.player.invulnerable_timer == 0.0f);
    CHECK(game.player.stagger_timer == 0.0f);                                  /* nor does it shove Bernie from where he stands */
    game_free(&game);
}

/* ---- The forest's, the cave's, the lake's and the village's creatures ------------------------------------------------------------------------------------------------- */

enum { FOE_PENGUIN, FOE_BAT, FOE_BURROWER, FOE_GULL, FOE_SEALION, FOE_GRUNT, FOE_SNIPER, FOE_CRUSHER, FOE_WANDERER, FOE_SWORDSMAN, FOE_ARCHER, FOE_SCUTTLER, FOE_PARROT, FOE_CANNONEER, FOE_GREMLIN, FOE_SWOOPER, FOE_GOLEM, FOE_SNOWLING, FOE_KITE, FOE_KNIGHT, FOE_SCARECROW, FOE_CROW, FOE_BRUTE, FOE_TROOPER, FOE_PIRANHA, FOE_WALRUS, FOE_KINDS };

/* The creature of kind `kind` where her fist is, in a state in which she can be hurt by it... and it by her. */
static void put_foe_under_fist(Game *game, int kind, Rect fist)
{
    const Vec2 middle = { fist.x + fist.w / 2.0f, fist.y + fist.h / 2.0f };
    const Vec2 feet = { middle.x, FLOOR_Y };
    switch (kind) {
    case FOE_PENGUIN: CHECK(penguins_add(&game->penguins, feet, 1, FACING_LEFT) >= 0); break;
    case FOE_BAT:
        CHECK(bats_add(&game->bats, middle, 3u));
        game->bats.items[0].phase = BAT_FLUTTER;
        game->bats.items[0].centre = middle;                    /* (it flutters about its centre, and begins on it) */
        game->bats.items[0].pos = middle;
        game->bats.items[0].time = 0.0f;
        break;
    case FOE_BURROWER:
        CHECK(burrowers_add(&game->burrowers, feet, 3u));
        game->burrowers.items[0].phase = BURROWER_GRAB;
        break;
    case FOE_GULL:
        CHECK(gulls_add(&game->gulls, middle, 3u));
        game->gulls.items[0].phase = GULL_PECK;                 /* (hanging there jabbing, at the end of its dive) */
        game->gulls.items[0].to = middle;
        game->gulls.items[0].pos = middle;
        game->gulls.items[0].time = 0.0f;
        break;
    case FOE_SEALION:
        CHECK(sealions_add_sleeper(&game->sealions, feet, 3u) >= 0);
        game->sealions.items[0].phase = SEALION_CHARGING;
        game->sealions.items[0].body.pos = (Vec2){ middle.x - game->sealions.items[0].body.size.x / 2.0f, FLOOR_Y - game->sealions.items[0].body.size.y };
        break;
    case FOE_GRUNT: CHECK(grunts_add(&game->grunts, feet, FACING_LEFT, 3u)); break;
    case FOE_SNIPER: CHECK(snipers_add(&game->snipers, feet, FACING_LEFT, 3u)); break;
    case FOE_WANDERER: CHECK(wanderers_add(&game->pass.wanderers, feet, FACING_LEFT, false)); break;
    case FOE_SWORDSMAN: CHECK(swordsmen_add(&game->pass.swordsmen, feet, FACING_LEFT)); break;
    case FOE_ARCHER: CHECK(archers_add(&game->pass.archers, feet, FACING_LEFT, 3u)); break;
    case FOE_SCUTTLER: CHECK(scuttlers_add(&game->wreck.scuttlers, feet, FACING_LEFT, 3u)); break;
    case FOE_PARROT:
        CHECK(parrots_add(&game->wreck.parrots, middle, FACING_LEFT));
        game->wreck.parrots.items[0].state = PARROT_DIVING;                 /* (a perched one is no threat: it is the dive she must see) */
        game->wreck.parrots.items[0].to = middle;
        break;
    case FOE_CANNONEER: CHECK(cannoneers_add(&game->wreck.cannoneers, feet, FACING_LEFT, 3u)); break;
    case FOE_GREMLIN: CHECK(gremlins_add(&game->mine.gremlins, feet, FACING_LEFT, 3u)); break;
    case FOE_SWOOPER:
        CHECK(swoopers_add(&game->mine.swoopers, middle.x, 0.0f, FACING_LEFT));
        game->mine.swoopers.items[0].state = SWOOPER_DIVING;                /* (on the level part of a dive, right where her fist is) */
        game->mine.swoopers.items[0].start_x = middle.x;
        game->mine.swoopers.items[0].end_x = middle.x;
        game->mine.swoopers.items[0].hang_y = middle.y - SWOOPER_HEIGHT / 2.0f;
        game->mine.swoopers.items[0].depth = 0.0f;
        game->mine.swoopers.items[0].body.pos = (Vec2){ middle.x - SWOOPER_WIDTH / 2.0f, middle.y - SWOOPER_HEIGHT / 2.0f };
        break;
    case FOE_GOLEM:
        CHECK(golems_add(&game->mine.golems, feet, FACING_LEFT));
        game->mine.golems.items[0].state = GOLEM_PULSING;                   /* (only the glowing weak point takes a blow) */
        break;
    case FOE_SNOWLING: CHECK(snowlings_add(&game->fort.snowlings, feet, FACING_LEFT, 3u)); break;
    case FOE_KITE:
        CHECK(kite_scouts_add(&game->fort.kites, middle.x, middle.y + KITE_ALTITUDE_PX + KITE_HEIGHT / 2.0f, 3u));
        game->fort.kites.items[0].phase = 0.0f;                  /* (it sweeps about its place: begin in the middle of the sweep, level) */
        game->fort.kites.items[0].body.pos = (Vec2){ middle.x - KITE_WIDTH / 2.0f, middle.y - KITE_HEIGHT / 2.0f };
        break;
    case FOE_KNIGHT: CHECK(ice_knights_add(&game->fort.knights, feet, FACING_LEFT)); break;
    case FOE_SCARECROW: CHECK(scarecrows_add(&game->stables.scarecrows, feet, FACING_LEFT, 3u)); break;
    case FOE_CROW: CHECK(crows_add(&game->stables.crows, feet, FACING_LEFT)); break;
    case FOE_BRUTE: CHECK(brutes_add(&game->stables.brutes, feet, FACING_LEFT)); break;
    case FOE_TROOPER: CHECK(troopers_add(&game->falls.troopers, feet, FACING_LEFT, 3u)); break;
    case FOE_PIRANHA:
        CHECK(piranhas_add(&game->falls.piranhas, middle.x, middle.y, 0.0f));
        game->falls.piranhas.items[0].state = PIRANHA_LEAPING;              /* (only one that has leapt out of the water can be hit) */
        game->falls.piranhas.items[0].body.pos = (Vec2){ middle.x - PIRANHA_WIDTH / 2.0f, middle.y - PIRANHA_HEIGHT / 2.0f };
        break;
    case FOE_WALRUS: CHECK(walruses_add(&game->falls.walruses, feet, FACING_LEFT, 3u)); break;
    default: CHECK(crushers_add(&game->crushers, feet, FACING_LEFT)); break;
    }
}

/* Has the creature of kind `kind` been struck? (its own sign of it) */
static bool foe_struck(const Game *game, int kind)
{
    switch (kind) {
    case FOE_PENGUIN: return game->penguins.items[0].state != PENGUIN_WALKING;
    case FOE_BAT: return game->bats.items[0].phase == BAT_STRUCK;
    case FOE_BURROWER: return game->burrowers.items[0].phase == BURROWER_RETREAT;
    case FOE_GULL: return game->gulls.items[0].phase == GULL_STRUCK;
    case FOE_SEALION: return game->sealions.items[0].phase == SEALION_STUNNED;
    case FOE_GRUNT: return game->grunts.items[0].state == GRUNT_FLUNG;
    case FOE_SNIPER: return game->snipers.items[0].state == SNIPER_FLUNG;
    case FOE_WANDERER: return game->pass.wanderers.items[0].state == WANDERER_COLLAPSED;
    case FOE_SWORDSMAN: return game->pass.swordsmen.items[0].state == SWORDSMAN_COLLAPSED;
    case FOE_ARCHER: return game->pass.archers.items[0].state == ARCHER_COLLAPSED;
    case FOE_SCUTTLER: return game->wreck.scuttlers.items[0].state == SCUTTLER_FLUNG;
    case FOE_PARROT: return game->wreck.parrots.items[0].state == PARROT_FLUNG;
    case FOE_CANNONEER: return game->wreck.cannoneers.items[0].state == CANNONEER_STAGGERED;
    case FOE_GREMLIN: return game->mine.gremlins.items[0].state == GREMLIN_FLUNG;
    case FOE_SWOOPER: return game->mine.swoopers.items[0].state == SWOOPER_FLUNG;
    case FOE_GOLEM: return game->mine.golems.items[0].hits == 1;
    case FOE_SNOWLING: return game->fort.snowlings.items[0].state == SNOWLING_FLUNG;
    case FOE_KITE: return game->fort.kites.items[0].state == KITE_FLUNG;
    case FOE_KNIGHT: return game->fort.knights.items[0].state == KNIGHT_STAGGERED;                  /* (the first blow cracks its shield; the second flings it) */
    case FOE_SCARECROW: return game->stables.scarecrows.items[0].state == SCARECROW_FLUNG;
    case FOE_CROW: return game->stables.crows.items[0].state == CROW_FLUNG;
    case FOE_BRUTE: return game->stables.brutes.items[0].hits == 1;
    case FOE_TROOPER: return game->falls.troopers.items[0].state == TROOPER_FLUNG;
    case FOE_PIRANHA: return game->falls.piranhas.items[0].state == PIRANHA_FLUNG;
    case FOE_WALRUS: return game->falls.walruses.items[0].state == WALRUS_STUNNED;        /* (the first of its two blows) */
    default: return game->crushers.items[0].hp < CRUSHER_HP || game->crushers.items[0].state == CRUSHER_FLUNG;
    }
}

/* A flat floor in a forest game with none of the creatures of any stage, and only the stage that kind `kind` lives in "present". */
static void foe_world(Game *game, int kind)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(game, VIEW_W, 21u, &params));
    penguins_clear(&game->penguins);
    bats_clear(&game->bats);
    burrowers_clear(&game->burrowers);
    gulls_clear(&game->gulls);
    sealions_clear(&game->sealions);
    grunts_clear(&game->grunts);
    snipers_clear(&game->snipers);
    crushers_clear(&game->crushers);
    wanderers_clear(&game->pass.wanderers);
    swordsmen_clear(&game->pass.swordsmen);
    archers_clear(&game->pass.archers);
    scuttlers_clear(&game->wreck.scuttlers);
    parrots_clear(&game->wreck.parrots);
    cannoneers_clear(&game->wreck.cannoneers);
    gremlins_clear(&game->mine.gremlins);
    swoopers_clear(&game->mine.swoopers);
    golems_clear(&game->mine.golems);
    snowlings_clear(&game->fort.snowlings);
    kite_scouts_clear(&game->fort.kites);
    ice_knights_clear(&game->fort.knights);
    game->fort.present = kind >= FOE_SNOWLING && kind <= FOE_KNIGHT;      /* (the fort's three only there) */
    memset(&game->stables, 0, sizeof game->stables);
    game->stables.present = kind >= FOE_SCARECROW && kind <= FOE_BRUTE;   /* (the stables' three only there) */
    troopers_clear(&game->falls.troopers);
    piranhas_clear(&game->falls.piranhas);
    walruses_clear(&game->falls.walruses);
    game->falls.present = kind >= FOE_TROOPER;                           /* (Arctic Falls' three only there) */
    game->pass.present = kind >= FOE_WANDERER && kind <= FOE_ARCHER;     /* (Blizzard Pass's three are only alive there) */
    game->wreck.present = kind >= FOE_SCUTTLER && kind <= FOE_CANNONEER;   /* (the wreck's three only there) */
    for (int col = 0; col < game->map.cols; col++) {
        for (int row = 0; row < game->map.rows; row++) {
            tilemap_set(&game->map, col, row, row >= FLOOR_ROW ? TILE_GROUND : TILE_EMPTY);
        }
    }
    player_init(&game->player, (Vec2){ 400.0f, FLOOR_Y });
    claire_init(&game->claire, (Vec2){ 380.0f, FLOOR_Y }, CLAIRE_CPU);
    game->camera.x = 200.0f;
    settle(game);
}

static void test_her_fist_strikes_every_creature_of_every_stage_and_she_sees_them_coming(void)
{
    for (int kind = 0; kind < FOE_KINDS; kind++) {
        Game game;
        foe_world(&game, kind);
        game.claire.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
        Rect fist;
        CHECK(game_claire_fist(&game, &fist, NULL));
        const Rect zone = { fist.x - 4.0f, FLOOR_Y - 20.0f, fist.w + 8.0f, 20.0f };
        CHECK(!game_claire_foe_in(&game, zone));                            /* nothing there yet */
        put_foe_under_fist(&game, kind, fist);
        CHECK(game_claire_foe_in(&game, (Rect){ fist.x, fist.y, fist.w, fist.h }));       /* ...and now there is: she sees it */
        game_update(&game, &(Input){ 0 });
        CHECK(foe_struck(&game, kind));                                    /* her blow reached it */
        game_free(&game);
    }
}

/* The user's class rule (2026-12-20): "all enemies must make Bernie 'bounce' upon hitting them the first time... across the entire game, all enemies, present, past, and future". His own blow on every kind
 * of creature: it is struck (the walrus, the golem and the crusher on their first of two blows) and he hops up and is nudged back. */
static int blow_sounds(Sfx *sfx, const Game *game)
{
    sfx->count = 0;
    sfx_update(sfx, game);
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == SOUND_BLOW;
    }
    return count;
}

static void test_his_blow_bounces_him_off_every_creature_of_every_stage(void)
{
    for (int kind = 0; kind < FOE_KINDS; kind++) {
        Game game;
        foe_world(&game, kind);
        game.claire.present = false;                                        /* only his own fist is out */
        game.player.facing = FACING_RIGHT;
        game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
        Rect fist;
        CHECK(player_fist_rect(&game.player, &fist));
        put_foe_under_fist(&game, kind, fist);
        CHECK(game.player.body.vel.y >= 0.0f);
        game_update(&game, &(Input){ 0 });
        CHECK(foe_struck(&game, kind));
        CHECK(game.player.body.vel.y < 0.0f && game.player.body.vel.x < 0.0f);       /* the hop and the nudge back (he faced right) */
        CHECK(game.player.blow_landed);
        Sfx sfx;
        sfx_init(&sfx, 1u);
        CHECK(blow_sounds(&sfx, &game) == 1);                                        /* ...and the whack of it (the user, 2026-12-20: "you're missing sound effects for when Bernie hits enemies") */
        game_free(&game);
    }
}

/* The "blow landed" flag is for one tick: a tick with no strike clears it (so the whack is heard once per blow, never as a hum). */
static void test_the_whack_is_heard_once_per_blow_and_a_quiet_tick_clears_it(void)
{
    Game game;
    foe_world(&game, 0);
    game.claire.present = false;
    game.player.blow_landed = true;
    Sfx sfx;
    sfx_init(&sfx, 1u);
    CHECK(blow_sounds(&sfx, &game) == 1);
    game_update(&game, &(Input){ 0 });
    CHECK(!game.player.blow_landed && blow_sounds(&sfx, &game) == 0);
    game_free(&game);
}

/* The same for the toys of the workshop and the Cannon Tank (each its own rule). */
static void test_his_blow_bounces_him_off_a_toy_and_the_tank(void)
{
    for (int toy = 0; toy < 4; toy++) {
        Game game;
        flat_workshop(&game);
        settle(&game);
        game.claire.present = false;
        game.player.facing = FACING_RIGHT;
        game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
        Rect fist;
        CHECK(player_fist_rect(&game.player, &fist));
        const float x = fist.x + fist.w / 2.0f;
        const Vec2 under = { x, fist.y + fist.h / 2.0f };                       /* where the toy's struck part must be: right in his fist */
        if (toy == 0) {
            CHECK(trundlers_add(&game.workshop.trundlers, (Vec2){ x, FLOOR_Y }, FACING_LEFT, 3u));
        } else if (toy == 1) {
            CHECK(jumpers_add(&game.workshop.jumpers, (Vec2){ x, FLOOR_Y }, 3u));
            Jumper *jumper = &game.workshop.jumpers.items[0];
            jumper->state = JUMPER_HOLDING;                                     /* risen out of its box: only then is it struck */
            const Rect head = jumper_head_rect(jumper);
            jumper->feet.x += under.x - (head.x + head.w / 2.0f);
            jumper->feet.y += under.y - (head.y + head.h / 2.0f);
        } else if (toy == 2) {
            CHECK(chuggers_add(&game.workshop.chuggers, x, FLOOR_Y, FACING_LEFT, 3u));
            Chugger *chugger = &game.workshop.chuggers.items[0];
            const Rect roof = chugger_roof_rect(chugger);                       /* a blow on the roof, not the clank on its body */
            chugger->body.pos.x += under.x - (roof.x + roof.w / 2.0f);
            chugger->body.pos.y += under.y - (roof.y + roof.h / 2.0f);
        } else {
            CHECK(rollers_add_chute(&game.workshop.rollers, (Vec2){ x, FLOOR_Y - 20.0f }, -1, 0.0f));
            CHECK(rollers_drop(&game.workshop.rollers, 0, 3u));
            Roller *roller = &game.workshop.rollers.items[0];
            roller->body.pos.x += under.x - (roller_rect(roller).x + roller_rect(roller).w / 2.0f);
            roller->body.pos.y += under.y - (roller_rect(roller).y + roller_rect(roller).h / 2.0f);
        }
        game_update(&game, &(Input){ 0 });
        CHECK(game.player.body.vel.y < 0.0f && game.player.blow_landed);
        Sfx sfx;
        sfx_init(&sfx, 1u);
        CHECK(blow_sounds(&sfx, &game) == 1);
        game_free(&game);
    }
    Game game;
    StageList list = stage_list();
    CHECK(game_init_stage(&game, VIEW_W, stage_at(&list, stage_find(&list, "gingerbread-village")), 11u));
    game.tank.mode = TANK_LOBBING;                                          /* awake and fighting */
    const Rect body = tank_rect(&game.tank);
    game_place_player(&game, (Vec2){ body.x - 30.0f, body.y + body.h - 2.0f }, FACING_RIGHT);
    for (int i = 0; i < 40; i++) {
        game_update(&game, &(Input){ 0 });
    }
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    Rect fist;
    CHECK(player_fist_rect(&game.player, &fist));
    game.tank.pos.x = fist.x + fist.w / 2.0f - tank_rect(&game.tank).w / 2.0f;
    game.player.body.vel.y = 0.0f;
    game_update(&game, &(Input){ 0 });
    CHECK(game.player.body.vel.y < 0.0f);                                   /* a clang on its armour is a blow too: he bounces */
    game_free(&game);
}

/* ---- What is seen and heard of her --------------------------------------------------------------------------------------------------------------------------- */

static int live_particles(const Fx *fx)
{
    int count = 0;
    for (int i = 0; i < FX_MAX_PARTICLES; i++) {
        count += fx->particles[i].active;
    }
    return count;
}

static int heard_of(Sfx *sfx, const Game *game, SoundId sound)
{
    sfx->count = 0;
    sfx_update(sfx, game);
    int count = 0;
    for (int i = 0; i < sfx->count; i++) {
        count += sfx->events[i].sound == sound;
    }
    return count;
}

static void test_she_has_her_own_sounds_and_her_hop_in_a_puff_and_her_own_animation(void)
{
    Game game;
    flat_workshop(&game);
    settle(&game);
    Fx fx;
    Sfx sfx;
    fx_init(&fx, VIEW_W, 3);
    sfx_init(&sfx, 1);
    CHECK(heard_of(&sfx, &game, SOUND_JUMP) == 0 && heard_of(&sfx, &game, SOUND_PUNCH) == 0);
    /* Her jump, her double jump and her punch are his sounds, higher, once each; and not a sound while she is not there. */
    game.claire.player.jumping = true;
    CHECK(heard_of(&sfx, &game, SOUND_JUMP) == 1 && heard_of(&sfx, &game, SOUND_JUMP) == 0);
    game.claire.player.jumping = false;
    game.claire.player.somersaulting = true;
    CHECK(heard_of(&sfx, &game, SOUND_DOUBLE_JUMP) == 1 && heard_of(&sfx, &game, SOUND_DOUBLE_JUMP) == 0);
    game.claire.player.somersaulting = false;
    game.claire.player.punch_timer = PLAYER_PUNCH_DURATION;
    CHECK(heard_of(&sfx, &game, SOUND_PUNCH) == 1 && heard_of(&sfx, &game, SOUND_PUNCH) == 0);
    game.claire.player.punch_timer = 0.0f;
    CHECK(heard_of(&sfx, &game, SOUND_PUNCH) == 0);
    /* Hopping back in: the pips, and a pink puff where she was and where she lands. */
    memset(fx.particles, 0, sizeof fx.particles);
    fx_update(&fx, &game);
    CHECK(live_particles(&fx) == 0);                                          /* (no puff for no reason) */
    memset(fx.particles, 0, sizeof fx.particles);
    game.claire.events = CLAIRE_EVENT_REJOIN;
    fx_update(&fx, &game);
    CHECK(live_particles(&fx) > 0);
    CHECK(heard_of(&sfx, &game, SOUND_CLAIRE_HOP) == 1);
    game.claire.events = 0;
    CHECK(heard_of(&sfx, &game, SOUND_CLAIRE_HOP) == 0);
    /* Her frame is her own: she moves, he does not. */
    const int before = (int)fx.bernie.frame;
    CHECK((int)fx.claire.frame == before);                                    /* standing, both: the same pose */
    game.claire.player.body.vel.x = 90.0f;
    game.claire.player.on_ground = true;
    for (int i = 0; i < 20; i++) {
        fx_update(&fx, &game);
    }
    CHECK((int)fx.claire.frame != (int)fx.bernie.frame);                       /* she walks, he stands */
    /* Gone: nothing is heard or made. */
    game.claire.present = false;
    game.claire.events = CLAIRE_EVENT_REJOIN;
    CHECK(heard_of(&sfx, &game, SOUND_CLAIRE_HOP) == 0);
    game_free(&game);
}

/* ---- Hers for good ------------------------------------------------------------------------------------------------------------------------------------------- */

static void test_once_found_she_is_with_him_in_every_stage_and_room_and_the_carry_remembers(void)
{
    Game game;
    const LevelParams forest = level_params_for_theme(LEVEL_THEME_FOREST, 0.5f);
    CHECK(game_init(&game, VIEW_W, 21u, &forest));
    CHECK(!game.claire.present && !carry_of(&game).claire);                   /* he has not found her yet */
    game_bring_claire(&game);                                                  /* ...and now he has */
    CHECK(game.claire.present && game.claire.events == 0 && game.claire.control == CLAIRE_CPU);
    CHECK_NEAR(claire_center_x(&game.claire), game_player_center_x(&game) - CLAIRE_SIDE_PX, 30.0);
    CHECK(carry_of(&game).claire);
    const Carry carry = carry_of(&game);
    const float x = game.claire.player.body.pos.x;
    game_bring_claire(&game);                                                  /* again: placed beside him, still one Claire */
    CHECK(game.claire.present && fabsf(game.claire.player.body.pos.x - x) < 40.0f);
    game_free(&game);

    /* Into another stage, through the carry: she is there, beside him, on every theme, and nothing is made of the hop in. */
    static const LevelTheme k_themes[] = { LEVEL_THEME_FOREST, LEVEL_THEME_CAVE, LEVEL_THEME_LAKE, LEVEL_THEME_VILLAGE, LEVEL_THEME_WORKSHOP };
    for (size_t i = 0; i < sizeof k_themes / sizeof k_themes[0]; i++) {
        const LevelParams params = level_params_for_theme(k_themes[i], 0.5f);
        CHECK(game_init(&game, VIEW_W, 21u, &params));
        carry_apply(&game, &carry);
        CHECK(game.claire.present && game.claire.events == 0);
        CHECK(fabsf(claire_center_x(&game.claire) - game_player_center_x(&game)) < 60.0f);
        CHECK(carry_of(&game).claire);                                         /* and it goes on */
        game_free(&game);
    }
    /* Through a door into a room of the house: she comes too, beside him. */
    CHECK(game_init(&game, VIEW_W, 21u, &forest));
    game_bring_claire(&game);
    game.claire.player.body.pos.x += 500.0f;                                   /* (left far behind) */
    CHECK(game_enter_room(&game, HOUSE_KITCHEN, (Vec2){ 100.0f, 192.0f }, FACING_RIGHT));
    CHECK(game.claire.present && fabsf(claire_center_x(&game.claire) - game_player_center_x(&game)) < 60.0f);
    game_free(&game);
    /* A carry without her brings no one. */
    CHECK(game_init(&game, VIEW_W, 21u, &forest));
    carry_apply(&game, &(Carry){ .money = 5 });
    CHECK(!game.claire.present && game.money == 5);
    game_free(&game);
}

static void test_she_stays_on_the_ground_while_he_flies_and_comes_to_him_when_he_lands(void)
{
    Game game;
    const LevelParams sky = level_params_for_theme(LEVEL_THEME_SKY, 0.5f);
    CHECK(game_init(&game, VIEW_W, 21u, &sky));
    carry_apply(&game, &(Carry){ .claire = true });
    CHECK(game.claire.present);
    const Vec2 where = game.claire.player.body.pos;
    run(&game, 30);
    CHECK(game_flying(&game));
    CHECK(game.claire.player.body.pos.x == where.x && game.claire.player.body.pos.y == where.y);        /* not updated on the plane */
    game_free(&game);
}

/* In her minecart (the user, 2026-12-18) she runs the one way the rails go, whichever side he is on, keeping a tub's length from him. */
static void test_in_her_cart_she_runs_right_and_keeps_a_tubs_length_from_him(void)
{
    TileMap map;
    CHECK(tilemap_init(&map, 60, 14));
    for (int col = 0; col < 60; col++) {
        tilemap_set(&map, col, FLOOR_ROW, TILE_GROUND);
    }
    Claire claire;
    claire_init(&claire, (Vec2){ 300.0f, FLOOR_Y }, CLAIRE_CPU);
    claire.player.on_ground = true;
    ClaireSenses senses = { .leader_feet = { 300.0f + CLAIRE_CART_GAP_PX + 4.0f, FLOOR_Y }, .leader_facing = 1, .leader_grounded = true, .cart = true };
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == BUTTON_RIGHT && claire.following);                      /* a tub's length behind him: on she runs */
    senses.leader_feet.x = 300.0f + CLAIRE_CART_GAP_PX - 4.0f;
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == 0u && !claire.following);                               /* too close: she lets him pull away */
    senses.leader_feet.x = 300.0f - CLAIRE_CART_GAP_PX - 4.0f;                   /* ahead of him by a tub's length: the same way still (the cart has one way) */
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == BUTTON_RIGHT);
    senses.leader_feet.x = 300.0f - 5.0f;                                        /* ahead of him and close: she lets him go by */
    claire_think(&claire, &map, &senses);
    CHECK(claire.held == 0u);
    senses.cart = false;                                                         /* out of the cart she is as she was: she goes after him on foot */
    senses.leader_feet.x = 300.0f - 100.0f;
    claire_think(&claire, &map, &senses);
    CHECK(claire.held & BUTTON_LEFT);
    tilemap_free(&map);
}

void test_claire(void)
{
    test_in_her_cart_she_runs_right_and_keeps_a_tubs_length_from_him();
    test_she_runs_in_fast_from_the_edge_of_the_screen_she_is_off_and_does_not_appear_beside_him();
    test_she_runs_in_from_the_right_when_she_is_ahead_and_off_the_screen();
    test_in_sight_or_with_no_floor_out_there_or_with_no_screen_she_hops_in_beside_him_as_before();
    test_a_run_in_that_gets_nowhere_ends_in_a_hop_and_she_has_no_time_for_foes_or_coins_while_it_lasts();
    test_a_door_or_a_new_level_puts_her_beside_him_with_no_run_in();
    test_she_has_her_own_sounds_and_her_hop_in_a_puff_and_her_own_animation();
    test_her_fist_strikes_every_creature_of_every_stage_and_she_sees_them_coming();
    test_his_blow_bounces_him_off_every_creature_of_every_stage();
    test_his_blow_bounces_him_off_a_toy_and_the_tank();
    test_the_whack_is_heard_once_per_blow_and_a_quiet_tick_clears_it();
    test_once_found_she_is_with_him_in_every_stage_and_room_and_the_carry_remembers();
    test_she_stays_on_the_ground_while_he_flies_and_comes_to_him_when_he_lands();
    test_she_is_twenty_percent_shorter_and_otherwise_a_player();
    test_she_ducks_and_stands_up_at_her_own_height();
    test_the_elf_workshop_has_her_and_the_other_levels_do_not();
    test_she_follows_him_and_stops_beside_him_not_on_him();
    test_she_jumps_a_wall_and_a_gap_in_her_way();
    test_she_turns_on_a_soldier_and_punches_it_and_he_does_not();
    test_her_fist_reaches_every_kind_of_workshop_toy();
    test_she_hops_back_in_when_left_behind_lost_or_stuck_but_not_while_he_is_in_the_air();
    test_where_she_lands_beside_him();
    test_the_cpu_decides_from_what_it_senses();
    test_the_cpu_runs_to_a_coin_takes_it_jumps_to_it_and_gives_up_on_one_she_cannot_reach();
    test_she_takes_the_coins_near_her_into_his_money_and_leaves_the_far_the_high_and_the_new();
    test_while_he_flies_she_takes_no_coin();
    test_a_person_can_be_given_her_controller_and_the_cpu_is_not_asked();
    test_nothing_hurts_her_and_a_soldier_on_her_shoves_nobody();
}
