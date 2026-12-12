/*
 * test_workshop_strikers.c - The Clockwork Yo-Yo meets every older creature and thing (the class rule: every striker handles every creature), the elves' cages open to every blow,
 * the Yo-Yo leaves his fist when the cast releases, and a flung soldier is thrown back with its arms out.
 */
#include <string.h>

#include "core/config.h"
#include "core/tuning.h"
#include "items/boomerang.h"
#include "items/fireball.h"
#include "items/yoyo.h"
#include "npc/bat.h"
#include "npc/burrower.h"
#include "npc/crusher.h"
#include "npc/grunt.h"
#include "npc/gull.h"
#include "npc/penguin.h"
#include "npc/sealion.h"
#include "npc/sniper.h"
#include "npc/tank.h"
#include "npc/trundler.h"
#include "npc/villager.h"
#include "player/player_lantern.h"
#include "world/game.h"
#include "world/game_bats.h"
#include "world/game_burrowers.h"
#include "world/game_crushers.h"
#include "world/game_grunts.h"
#include "world/game_gulls.h"
#include "world/game_sealions.h"
#include "world/game_snipers.h"
#include "world/game_snowballs.h"
#include "world/game_tank.h"
#include "world/game_villagers.h"
#include "world/game_yoyo.h"
#include "world/levelgen.h"
#include "world/stage.h"
#include "test.h"

#define VIEW_W 480
#define FLOOR_Y (12.0f * (float)TILE_SIZE)

static void flat_workshop(Game *game)
{
    const LevelParams params = level_params_for_theme(LEVEL_THEME_WORKSHOP, 0.5f);
    CHECK(game_init(game, VIEW_W, 21u, &params));
    penguins_clear(&game->penguins);
    bats_clear(&game->bats);
    burrowers_clear(&game->burrowers);
    gulls_clear(&game->gulls);
    sealions_clear(&game->sealions);
    grunts_clear(&game->grunts);
    snipers_clear(&game->snipers);
    crushers_clear(&game->crushers);
    memset(&game->villagers, 0, sizeof game->villagers);
    for (int col = 0; col < 100; col++) {
        for (int row = 0; row < 12; row++) {
            tilemap_set(&game->map, col, row, TILE_EMPTY);
        }
        tilemap_set(&game->map, col, 12, TILE_GROUND);
        tilemap_set(&game->map, col, 13, TILE_GROUND);
    }
}

static Vec2 centre(Rect r)
{
    return (Vec2){ r.x + r.w / 2.0f, r.y + r.h / 2.0f };
}

static void yoyo_at(Game *game, Rect target)
{
    game->player.has_lantern = true;
    game->player.lantern_is_yoyo = true;
    const Vec2 at = centre(target);
    game->yoyo = (Yoyo){ .state = YOYO_OUT, .pos = at, .hand = at, .dir = 1 };
}

static bool landed(const Game *game)
{
    return (game->yoyo.events & YOYO_EVENT_HIT) != 0;
}

static void test_the_yoyo_strikes_every_older_creature_and_the_tank(void)
{
    Game game;
    flat_workshop(&game);

    CHECK(penguins_add(&game.penguins, (Vec2){ 300.0f, FLOOR_Y }, 3, FACING_LEFT) >= 0);
    yoyo_at(&game, penguin_rect(&game.penguins.items[0]));
    game_strike_penguins_with_yoyo(&game);
    CHECK(landed(&game) && !penguin_can_be_struck(&game.penguins.items[0]));

    game.yoyo.events = 0;
    CHECK(projectile_spawn_foe_ball(&game.foe_balls, (Vec2){ 380.0f, 120.0f }, (Vec2){ 0.0f, 0.0f }, (PassBand){ 0 }));
    yoyo_at(&game, (Rect){ 380.0f, 120.0f, SNOWBALL_SIZE, SNOWBALL_SIZE });
    game_burst_snowballs_with_yoyo(&game);
    CHECK(landed(&game) && game.foe_balls.items[0].state != PROJECTILE_FLYING);

    game.yoyo.events = 0;
    CHECK(bats_add(&game.bats, (Vec2){ 420.0f, 40.0f }, 3u));
    game.bats.items[0].phase = BAT_CIRCLE;
    for (int tries = 0; tries < 8 && !landed(&game); tries++) {                       /* (it moves as it is struck at: aim again) */
        yoyo_at(&game, bat_rect(&game.bats.items[0]));
        game_update_bats(&game, (Vec2){ 3000.0f, 3000.0f }, (Vec2){ 12.0f, 22.0f });
    }
    CHECK(landed(&game) && game.bats.items[0].phase == BAT_STRUCK);

    game.yoyo.events = 0;
    CHECK(burrowers_add(&game.burrowers, (Vec2){ 460.0f, FLOOR_Y }, 4u));
    game.burrowers.items[0].phase = BURROWER_GRAB;
    for (int tries = 0; tries < 60 && !landed(&game); tries++) {
        yoyo_at(&game, burrower_rect(&game.burrowers.items[0]));
        game_update_burrowers(&game, (Vec2){ 3000.0f, FLOOR_Y });
    }
    CHECK(landed(&game));

    game.yoyo.events = 0;
    CHECK(gulls_add(&game.gulls, (Vec2){ 500.0f, 60.0f }, 3u));
    for (int tries = 0; tries < 8 && !landed(&game); tries++) {
        yoyo_at(&game, gull_rect(&game.gulls.items[0]));
        game_update_gulls(&game, (Vec2){ 3000.0f, 3000.0f });
    }
    CHECK(landed(&game));

    game.yoyo.events = 0;
    CHECK(sealions_add_sleeper(&game.sealions, (Vec2){ 540.0f, FLOOR_Y }, 5u) >= 0);
    game.sealions.items[0].phase = SEALION_ASLEEP;
    yoyo_at(&game, sealion_rect(&game.sealions.items[0]));
    game_update_sealions(&game);
    CHECK(landed(&game));

    game.yoyo.events = 0;
    CHECK(grunts_add(&game.grunts, (Vec2){ 600.0f, FLOOR_Y }, FACING_LEFT, 3u));
    yoyo_at(&game, grunt_rect(&game.grunts.items[0]));
    game_update_grunts(&game);
    CHECK(landed(&game));

    game.yoyo.events = 0;
    CHECK(snipers_add(&game.snipers, (Vec2){ 660.0f, FLOOR_Y }, FACING_LEFT, 5u));
    yoyo_at(&game, sniper_rect(&game.snipers.items[0]));
    game_update_snipers(&game);
    CHECK(landed(&game));

    game.yoyo.events = 0;
    CHECK(crushers_add(&game.crushers, (Vec2){ 720.0f, FLOOR_Y }, FACING_LEFT));
    yoyo_at(&game, crusher_rect(&game.crushers.items[0]));
    game_update_crushers(&game);
    CHECK(landed(&game));
    game_free(&game);

    StageList list = stage_list();
    CHECK(game_init_stage(&game, VIEW_W, stage_at(&list, stage_find(&list, "gingerbread-village")), 11u));
    CHECK(game.tank.present);
    game.tank.mode = TANK_VENTING;
    game.tank.timer = 0.0f;
    yoyo_at(&game, tank_core_rect(&game.tank));
    game_update_tank(&game);
    CHECK(landed(&game));
    game_free(&game);
}

static void test_every_blow_opens_a_workshop_cage_and_only_the_swirl_opens_the_villages(void)
{
    Game game;
    flat_workshop(&game);
    game.player.facing = FACING_RIGHT;
    game.player.punch_timer = PLAYER_PUNCH_DURATION - (PLAYER_PUNCH_ACTIVE_START + PLAYER_PUNCH_ACTIVE_END) / 2.0f;
    Rect fist;
    CHECK(player_fist_rect(&game.player, &fist));
    CHECK(villagers_add(&game.villagers, (Vec2){ fist.x + fist.w / 2.0f, fist.y + fist.h }, 0));
    game_update_villagers(&game);
    CHECK(game.villagers.items[0].state == VILLAGER_CRACKING);                         /* the fist */
    game.player.punch_timer = 0.0f;

    memset(&game.villagers, 0, sizeof game.villagers);
    CHECK(villagers_add(&game.villagers, (Vec2){ 300.0f, FLOOR_Y }, 1));
    game.player.has_boomerang = true;
    game.player.boomerang.flying = true;
    game.player.boomerang.pos = centre(villager_rect(&game.villagers.items[0]));
    game.player.boomerang.pos.x -= BOOMERANG_SIZE / 2.0f;
    game.player.boomerang.pos.y -= BOOMERANG_SIZE / 2.0f;
    game_update_villagers(&game);
    CHECK(game.villagers.items[0].state == VILLAGER_CRACKING);                         /* the boomerang */
    game.player.boomerang.flying = false;

    memset(&game.villagers, 0, sizeof game.villagers);
    CHECK(villagers_add(&game.villagers, (Vec2){ 340.0f, FLOOR_Y }, 2));
    fireball_clear(&game.fireball);
    CHECK(fireball_launch(&game.fireball, (Vec2){ 340.0f, FLOOR_Y - 10.0f }, 1));
    game_update_villagers(&game);
    CHECK(game.villagers.items[0].state == VILLAGER_CRACKING && (game.fireball.events & FIREBALL_EVENT_STRUCK));
    fireball_clear(&game.fireball);

    memset(&game.villagers, 0, sizeof game.villagers);
    CHECK(villagers_add(&game.villagers, (Vec2){ 380.0f, FLOOR_Y }, 3));
    yoyo_at(&game, villager_rect(&game.villagers.items[0]));
    game_update_villagers(&game);
    CHECK(game.villagers.items[0].state == VILLAGER_CRACKING && landed(&game));         /* the Yo-Yo */
    game_free(&game);
}

static void test_the_cast_hands_the_yoyo_to_the_throw_and_a_flung_soldier_leans_back(void)
{
    Player player = { 0 };
    player.lantern_cast = true;
    player.lantern_is_yoyo = true;
    player.punch_timer = PLAYER_PUNCH_DURATION;                                       /* the cast has only just begun: nothing leaves his fist yet */
    player_lantern_advance(&player, NULL);
    CHECK(!player.yoyo_throw && !player.lantern_released);
    player.punch_timer = PLAYER_PUNCH_DURATION - PLAYER_LANTERN_RELEASE - 0.01f;
    player_lantern_advance(&player, NULL);
    CHECK(player.yoyo_throw && player.lantern_released);

    Trundler flung = { .active = true, .state = TRUNDLER_FLUNG };
    CHECK_NEAR(trundler_pose(&flung).lean, 1.0, 0.001);
}

void test_workshop_strikers(void)
{
    test_the_yoyo_strikes_every_older_creature_and_the_tank();
    test_every_blow_opens_a_workshop_cage_and_only_the_swirl_opens_the_villages();
    test_the_cast_hands_the_yoyo_to_the_throw_and_a_flung_soldier_leans_back();
}
